"""Small dependency-free energy VAD and silence endpointing."""

from __future__ import annotations

import math
import struct
from collections import deque
from collections.abc import Iterable


def rms_level(pcm16: bytes) -> float:
    if len(pcm16) % 2:
        raise ValueError("PCM16 audio must contain an even number of bytes.")
    count = len(pcm16) // 2
    if not count:
        return 0.0
    samples = struct.unpack("<" + "h" * count, pcm16)
    return math.sqrt(sum(sample * sample for sample in samples) / count) / 32768.0


class EnergyVAD:
    """Conservative RMS gate; replaceable with a neural VAD adapter later."""

    def __init__(self, threshold: float = 0.012) -> None:
        if not 0.0 < threshold < 1.0:
            raise ValueError("VAD threshold must be between zero and one.")
        self.threshold = threshold

    def is_speech(self, pcm16: bytes) -> bool:
        return rms_level(pcm16) >= self.threshold


class Endpointing:
    def __init__(
        self,
        *,
        vad: EnergyVAD,
        frame_ms: int = 20,
        silence_ms: int = 700,
        minimum_speech_ms: int = 240,
        maximum_utterance_ms: int = 15000,
        preroll_ms: int = 300,
    ) -> None:
        self.vad = vad
        self.frame_ms = frame_ms
        self.silence_frames = max(1, silence_ms // frame_ms)
        self.minimum_speech_frames = max(1, minimum_speech_ms // frame_ms)
        self.maximum_frames = max(1, maximum_utterance_ms // frame_ms)
        self.preroll_frames = max(1, preroll_ms // frame_ms)

    def capture(self, frames: Iterable[bytes]) -> bytes:
        pre = deque(maxlen=self.preroll_frames)
        captured: list[bytes] = []
        voiced_frames = 0
        silent_frames = 0
        started = False

        for index, frame in enumerate(frames):
            if index >= self.maximum_frames:
                break
            pre.append(frame)
            voiced = self.vad.is_speech(frame)
            if not started:
                voiced_frames = voiced_frames + 1 if voiced else 0
                if voiced_frames >= self.minimum_speech_frames:
                    started = True
                    captured.extend(pre)
                continue

            if not voiced:
                silent_frames += 1
            else:
                silent_frames = 0
            captured.append(frame)
            if silent_frames >= self.silence_frames:
                break

        return b"".join(captured)

