"""Command-line entry point for the NOVA Python voice engine."""

from __future__ import annotations

import argparse
import logging
from logging.handlers import RotatingFileHandler
from pathlib import Path

from nova_voice.config import PROJECT_ROOT, load_config
from nova_voice.service import run_demo, run_listen


def configure_logging(config: dict) -> None:
    log_config = config.get("logging", {})
    level = getattr(logging, log_config.get("level", "INFO").upper(), logging.INFO)
    formatter = logging.Formatter("%(asctime)s %(levelname)s %(name)s %(message)s")
    root = logging.getLogger()
    root.setLevel(level)
    stream = logging.StreamHandler()
    stream.setFormatter(formatter)
    root.addHandler(stream)

    log_path = Path(log_config.get("file", "logs/nova.log"))
    if not log_path.is_absolute():
        log_path = PROJECT_ROOT / log_path
    log_path.parent.mkdir(parents=True, exist_ok=True)
    file_handler = RotatingFileHandler(log_path, maxBytes=2_000_000, backupCount=2, encoding="utf-8")
    file_handler.setFormatter(formatter)
    root.addHandler(file_handler)


def main() -> int:
    parser = argparse.ArgumentParser(description="NOVA Python voice service")
    parser.add_argument("--config", type=Path, help="Path to a NOVA JSON config file")
    parser.add_argument("--demo", action="store_true", help="Check IPC without microphone or model downloads")
    args = parser.parse_args()
    config = load_config(args.config)

    configure_logging(config)
    try:
        return run_demo(config) if args.demo else run_listen(config)
    except (OSError, RuntimeError, ValueError) as exc:
        logging.getLogger("nova.voice").error("Startup or service error: %s", exc)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())

