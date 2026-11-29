"""Line-delimited JSON client for NOVA's loopback-only C++ core."""

from __future__ import annotations

import json
import socket
import uuid
from typing import Any


class CoreClient:
    def __init__(self, host: str = "127.0.0.1", port: int = 8765, timeout: float = 3.0) -> None:
        if host != "127.0.0.1":
            raise ValueError("NOVA IPC is restricted to 127.0.0.1.")
        self.host = host
        self.port = port
        self.timeout = timeout
        self._socket: socket.socket | None = None
        self._reader = None

    def __enter__(self) -> "CoreClient":
        self._socket = socket.create_connection((self.host, self.port), timeout=self.timeout)
        self._reader = self._socket.makefile("rb")
        return self

    def __exit__(self, exc_type, exc, traceback) -> None:
        del exc_type, exc, traceback
        if self._reader is not None:
            self._reader.close()
            self._reader = None
        if self._socket is not None:
            self._socket.close()
            self._socket = None

    def request(self, message_type: str, **fields: Any) -> dict[str, Any]:
        if self._socket is None or self._reader is None:
            raise RuntimeError("IPC client is not connected.")
        message = {"type": message_type, "request_id": uuid.uuid4().hex, **fields}
        encoded = json.dumps(message, ensure_ascii=False, separators=(",", ":")).encode("utf-8") + b"\n"
        if len(encoded) > 65536:
            raise ValueError("IPC message exceeds 64 KiB.")
        self._socket.sendall(encoded)
        response = self._reader.readline(65537)
        if not response:
            raise ConnectionError("NOVA core closed the IPC connection.")
        if len(response) > 65536 or not response.endswith(b"\n"):
            raise ConnectionError("NOVA core returned an invalid or oversized IPC frame.")
        return json.loads(response.decode("utf-8"))

