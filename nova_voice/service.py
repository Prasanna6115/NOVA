"""Voice pipeline orchestration; all expensive models load only in listen mode."""

from __future__ import annotations

import logging
from pathlib import Path

from nova_voice.audio.endpointing import EnergyVAD, Endpointing
from nova_voice.audio.microphone import Microphone
from nova_voice.config import PROJECT_ROOT
from nova_voice.ipc import CoreClient
from nova_voice.stt import FasterWhisperSTT
from nova_voice.tts import create_tts
from nova_voice.wakeword import OpenWakeWordDetector

logger = logging.getLogger("nova.voice")


def run_demo(config: dict) -> int:
    """Exercise IPC without accessing the microphone or loading ML models."""
    core = config["core"]
    with CoreClient(core["host"], core["port"], core["connect_timeout_seconds"]) as client:
        health = client.request("health.check")
        reply = client.request("voice.transcript", text="NOVA demo transcript")
    print(health)
    print(reply)
    return 0


def run_listen(config: dict) -> int:
    audio_cfg = config["audio"]
    wake_cfg = config["wakeword"]
    stt_cfg = config["stt"]
    core_cfg = config["core"]
    model_path = Path(wake_cfg["model_path"])
    if not model_path.is_absolute():
        model_path = PROJECT_ROOT / model_path

    detector = OpenWakeWordDetector(
        model_path,
        threshold=float(wake_cfg["threshold"]),
        sample_rate=audio_cfg["sample_rate"],
        frame_ms=audio_cfg["frame_ms"],
    )
    endpoint = Endpointing(
        vad=EnergyVAD(float(audio_cfg["vad_rms_threshold"])),
        frame_ms=audio_cfg["frame_ms"],
        silence_ms=audio_cfg["endpoint_silence_ms"],
        minimum_speech_ms=audio_cfg["minimum_speech_ms"],
        maximum_utterance_ms=audio_cfg["maximum_utterance_ms"],
        preroll_ms=audio_cfg["preroll_ms"],
    )
    logger.info("Voice pipeline ready; say Hey NOVA after supplying its model.")
    tts = create_tts(config.get("tts", {}).get("backend", "silent"))
    stt: FasterWhisperSTT | None = None

    with CoreClient(core_cfg["host"], core_cfg["port"], core_cfg["connect_timeout_seconds"]) as client:
        health = client.request("health.check")
        if health.get("status") != "ok":
            raise RuntimeError("NOVA C++ core did not return a healthy response.")
        with Microphone(audio_cfg["sample_rate"], audio_cfg["frame_ms"]) as microphone:
            frames = microphone.frames()
            try:
                for frame in frames:
                    if not detector.feed(frame):
                        continue
                    logger.info("Wake word detected; listening for speech.")
                    utterance = endpoint.capture(frames)
                    if not utterance:
                        logger.info("No speech endpoint detected.")
                        continue
                    if stt is None:
                        logger.info("Loading multilingual Whisper model on CPU INT8.")
                        stt = FasterWhisperSTT(stt_cfg["model"], stt_cfg.get("language"))
                    text, language = stt.transcribe(utterance, int(stt_cfg["beam_size"]))
                    logger.info("Speech recognized (language=%s, characters=%d).", language, len(text))
                    if not text:
                        continue
                    response = client.request("voice.transcript", text=text)
                    tts.speak(response.get("text", ""))
            except KeyboardInterrupt:
                logger.info("Voice service stopped by the user.")
    return 0

