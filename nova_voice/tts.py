"""Configurable TTS contract with silent and console implementations."""

from __future__ import annotations

from typing import Protocol


class TTSBackend(Protocol):
    def speak(self, text: str) -> None: ...


class SilentTTS:
    def speak(self, text: str) -> None:
        del text


class ConsoleTTS:
    """Development output only; a native Tamil-capable voice is a later adapter."""

    def speak(self, text: str) -> None:
        print(f"NOVA: {text}")


def create_tts(name: str) -> TTSBackend:
    if name == "silent":
        return SilentTTS()
    if name == "console":
        return ConsoleTTS()
    raise ValueError(f"Unsupported TTS backend: {name}")

