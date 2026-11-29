"""openWakeWord adapter for a separately supplied Hey NOVA model."""

from __future__ import annotations

from collections import deque
from pathlib import Path


class WakeWordModelMissing(RuntimeError):
    pass


class OpenWakeWordDetector:
    def __init__(self, model_path: str | Path, threshold: float = 0.65, sample_rate: int = 16000, frame_ms: int = 20) -> None:
        self.model_path = Path(model_path)
        self.threshold = threshold
        if sample_rate != 16000 or frame_ms <= 0 or 80 % frame_ms:
            raise ValueError("openWakeWord expects 16 kHz PCM frames that divide 80 ms.")
        if not self.model_path.is_file():
            raise WakeWordModelMissing(
                f"Hey NOVA model not found at {self.model_path}. See models/README.md; "
                "the bundled Hey-Jarvis model is not substituted."
            )
        try:
            import numpy as np
            from openwakeword.model import Model
        except ImportError as exc:
            raise RuntimeError("Wake-word mode needs openwakeword and numpy. Run setup-voice.ps1.") from exc

        self._np = np
        self._model = Model(wakeword_models=[str(self.model_path)], inference_framework="onnx")
        self._bytes_per_window = sample_rate * 80 // 1000 * 2
        self._pending: deque[bytes] = deque()
        self._pending_bytes = 0

    def feed(self, frame: bytes) -> bool:
        self._pending.append(frame)
        self._pending_bytes += len(frame)
        fired = False
        while self._pending_bytes >= self._bytes_per_window:
            window = bytearray()
            while len(window) < self._bytes_per_window:
                part = self._pending.popleft()
                self._pending_bytes -= len(part)
                needed = self._bytes_per_window - len(window)
                window.extend(part[:needed])
                if len(part) > needed:
                    remainder = part[needed:]
                    self._pending.appendleft(remainder)
                    self._pending_bytes += len(remainder)
            pcm = self._np.frombuffer(window, dtype=self._np.int16)
            scores = self._model.predict(pcm)
            fired = fired or any(float(score) >= self.threshold for score in scores.values())
        return fired

