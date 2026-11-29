"""Bounded 16 kHz mono microphone input using sounddevice when installed."""

from __future__ import annotations

import queue
from collections.abc import Iterator


class Microphone:
    def __init__(self, sample_rate: int = 16000, frame_ms: int = 20, queue_frames: int = 100) -> None:
        if sample_rate != 16000 or frame_ms <= 0 or 80 % frame_ms:
            raise ValueError("Microphone expects 16 kHz mono frames that divide 80 ms.")
        self.sample_rate = sample_rate
        self.frame_samples = sample_rate * frame_ms // 1000
        self._queue: queue.Queue[bytes] = queue.Queue(maxsize=queue_frames)
        self._stream = None

    def __enter__(self) -> "Microphone":
        try:
            import sounddevice as sd
        except ImportError as exc:
            raise RuntimeError("Microphone mode needs the optional voice packages. Run setup-voice.ps1.") from exc

        def callback(indata, frames, timing, status) -> None:
            del frames, timing, status
            chunk = bytes(indata)
            try:
                self._queue.put_nowait(chunk)
            except queue.Full:
                try:
                    self._queue.get_nowait()
                except queue.Empty:
                    pass
                try:
                    self._queue.put_nowait(chunk)
                except queue.Full:
                    pass

        self._stream = sd.RawInputStream(
            samplerate=self.sample_rate,
            blocksize=self.frame_samples,
            dtype="int16",
            channels=1,
            callback=callback,
        )
        self._stream.start()
        return self

    def __exit__(self, exc_type, exc, traceback) -> None:
        del exc_type, exc, traceback
        if self._stream is not None:
            self._stream.stop()
            self._stream.close()
            self._stream = None

    def frames(self) -> Iterator[bytes]:
        if self._stream is None:
            raise RuntimeError("Microphone must be opened before reading frames.")
        while True:
            yield self._queue.get()

