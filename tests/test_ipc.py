import json
import socket
import threading
import unittest

from nova_voice.ipc import CoreClient


class IpcTests(unittest.TestCase):
    def test_json_line_request_and_response(self):
        server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server.bind(("127.0.0.1", 0))
        server.listen(1)
        port = server.getsockname()[1]
        received = {}

        def serve_once():
            conn, _ = server.accept()
            with conn:
                stream = conn.makefile("rb")
                received.update(json.loads(stream.readline()))
                conn.sendall(b'{"type":"health.ready","status":"ok"}\n')
            server.close()

        worker = threading.Thread(target=serve_once, daemon=True)
        worker.start()
        with CoreClient(port=port) as client:
            response = client.request("health.check")
        worker.join(timeout=2)
        self.assertEqual(received["type"], "health.check")
        self.assertTrue(received["request_id"])
        self.assertEqual(response["status"], "ok")

    def test_non_loopback_is_refused(self):
        with self.assertRaisesRegex(ValueError, "127.0.0.1"):
            CoreClient(host="0.0.0.0")


if __name__ == "__main__":
    unittest.main()

