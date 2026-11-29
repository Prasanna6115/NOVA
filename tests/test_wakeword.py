import tempfile
import unittest
from pathlib import Path

from nova_voice.wakeword import OpenWakeWordDetector, WakeWordModelMissing


class WakeWordTests(unittest.TestCase):
    def test_missing_hey_nova_model_fails_clearly(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            path = Path(temp_dir) / "hey_nova.onnx"
            with self.assertRaisesRegex(WakeWordModelMissing, "Hey-Jarvis model is not substituted"):
                OpenWakeWordDetector(path)


if __name__ == "__main__":
    unittest.main()

