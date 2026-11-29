import unittest

from nova_voice.config import DEFAULT_CONFIG, load_config, validate_config


class ConfigTests(unittest.TestCase):
    def test_example_config_loads_with_safe_loopback(self):
        config = load_config(DEFAULT_CONFIG)
        self.assertEqual(config["core"]["host"], "127.0.0.1")
        self.assertEqual(config["llm"]["provider"], "disabled")
        self.assertFalse(config["logging"]["record_transcripts"])

    def test_non_loopback_binding_is_rejected(self):
        config = load_config(DEFAULT_CONFIG)
        config["core"]["host"] = "0.0.0.0"
        with self.assertRaisesRegex(ValueError, "127.0.0.1"):
            validate_config(config)

    def test_transcript_logging_cannot_be_enabled(self):
        config = load_config(DEFAULT_CONFIG)
        config["logging"]["record_transcripts"] = True
        with self.assertRaisesRegex(ValueError, "not supported"):
            validate_config(config)

    def test_gpu_inference_is_not_enabled_by_default(self):
        config = load_config(DEFAULT_CONFIG)
        config["stt"]["device"] = "cuda"
        with self.assertRaisesRegex(ValueError, "CPU-only"):
            validate_config(config)


if __name__ == "__main__":
    unittest.main()

