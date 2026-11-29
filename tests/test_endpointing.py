import struct
import unittest

from nova_voice.audio.endpointing import EnergyVAD, Endpointing, rms_level


def frame(sample: int, samples: int = 160) -> bytes:
    return struct.pack("<" + "h" * samples, *([sample] * samples))


class EndpointingTests(unittest.TestCase):
    def test_rms_and_speech_gate(self):
        self.assertEqual(rms_level(frame(0)), 0.0)
        vad = EnergyVAD(0.01)
        self.assertFalse(vad.is_speech(frame(0)))
        self.assertTrue(vad.is_speech(frame(2000)))

    def test_collects_voice_until_silence_and_keeps_preroll(self):
        quiet = frame(0)
        loud = frame(2000)
        endpoint = Endpointing(
            vad=EnergyVAD(0.01),
            frame_ms=20,
            silence_ms=40,
            minimum_speech_ms=40,
            maximum_utterance_ms=200,
            preroll_ms=100,
        )
        result = endpoint.capture([quiet, quiet, loud, loud, loud, quiet, quiet, loud])
        self.assertEqual(result, b"".join([quiet, quiet, loud, loud, loud, quiet, quiet]))

    def test_silence_without_speech_returns_empty(self):
        endpoint = Endpointing(vad=EnergyVAD(0.01), frame_ms=20, maximum_utterance_ms=80)
        self.assertEqual(endpoint.capture([frame(0)] * 4), b"")


if __name__ == "__main__":
    unittest.main()

