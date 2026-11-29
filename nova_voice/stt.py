"""Lazy faster-whisper CPU INT8 adapter with multilingual auto-detection."""

from __future__ import annotations


class FasterWhisperSTT:
    def __init__(self, model_name: str = "base", language: str | None = None) -> None:
        try:
            from faster_whisper import WhisperModel
        except ImportError as exc:
            raise RuntimeError("STT needs faster-whisper. Run setup-voice.ps1.") from exc
        self._language = language
        self._model = WhisperModel(model_name, device="cpu", compute_type="int8")

    def transcribe(self, pcm16: bytes, beam_size: int = 1) -> tuple[str, str | None]:
        try:
            import numpy as np
        except ImportError as exc:
            raise RuntimeError("STT audio conversion needs numpy. Run setup-voice.ps1.") from exc
        audio = np.frombuffer(pcm16, dtype=np.int16).astype(np.float32) / 32768.0
        segments, info = self._model.transcribe(
            audio,
            language=self._language,
            beam_size=beam_size,
            vad_filter=True,
            condition_on_previous_text=False,
        )
        text = "".join(segment.text for segment in segments).strip()
        return text, getattr(info, "language", None)

