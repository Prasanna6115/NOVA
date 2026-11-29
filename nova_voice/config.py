"""Configuration loading and safe startup validation."""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

PROJECT_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_CONFIG = PROJECT_ROOT / "config" / "nova.example.json"


def load_config(path: str | Path | None = None) -> dict[str, Any]:
    config_path = Path(path).resolve() if path else DEFAULT_CONFIG
    with config_path.open("r", encoding="utf-8") as stream:
        config = json.load(stream)
    validate_config(config)
    return config


def validate_config(config: dict[str, Any]) -> None:
    core = config.get("core", {})
    if core.get("host") != "127.0.0.1":
        raise ValueError("The NOVA local IPC host must remain 127.0.0.1.")
    port = core.get("port")
    if not isinstance(port, int) or not 1024 <= port <= 65535:
        raise ValueError("core.port must be an integer from 1024 through 65535.")

    audio = config.get("audio", {})
    if audio.get("sample_rate") != 16000 or audio.get("channels") != 1:
        raise ValueError("The current wake-word pipeline requires 16 kHz mono audio.")
    frame_ms = audio.get("frame_ms")
    if not isinstance(frame_ms, int) or frame_ms <= 0 or 80 % frame_ms:
        raise ValueError("audio.frame_ms must be a positive divisor of 80 ms.")
    stt = config.get("stt", {})
    if stt.get("device") != "cpu" or stt.get("compute_type") != "int8":
        raise ValueError("This milestone is CPU-only and requires INT8 inference.")
    if config.get("logging", {}).get("record_transcripts", False):
        raise ValueError("Transcript logging is not supported in this milestone.")

