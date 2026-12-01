import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "capture_color.py"
spec = importlib.util.spec_from_file_location("capture_color", MODULE_PATH)
capture = importlib.util.module_from_spec(spec)
spec.loader.exec_module(capture)


class FakeSerial:
    def __init__(self, chunks):
        self.chunks = list(chunks)

    def read(self, count):
        if not self.chunks:
            return b""
        chunk = self.chunks.pop(0)
        if len(chunk) > count:
            self.chunks.insert(0, chunk[count:])
            chunk = chunk[:count]
        return chunk


class CaptureColorTest(unittest.TestCase):
    def test_header_and_payload_in_one_chunk(self):
        # Regression: a 256-byte read can deliver the header together with
        # payload, so the parser must not bound the window before looking for
        # the magic bytes (the first version trimmed to 64 bytes and timed out).
        payload = bytes((i * 5) & 0xFF for i in range(8 * 8 * 3))
        serial = FakeSerial([b"P6\n8 8\n255\n" + payload])
        width, height, data = capture.receive_ppm(serial, timeout=0.1)
        self.assertEqual((width, height), (8, 8))
        self.assertEqual(data, payload)

    def test_fragmented_header_and_payload(self):
        payload = bytes(range(48))
        chunks = [b"P", b"6\n4 4", b"\n255\n"] + [payload[i:i + 5]
                                                  for i in range(0, len(payload), 5)]
        serial = FakeSerial(chunks)
        width, height, data = capture.receive_ppm(serial, timeout=0.1)
        self.assertEqual((width, height), (4, 4))
        self.assertEqual(data, payload)

    def test_truncated_payload_is_an_error(self):
        serial = FakeSerial([b"P6\n4 4\n255\n", b"\x00" * 10])
        with self.assertRaises(TimeoutError):
            capture.receive_ppm(serial, timeout=0.01)

    def test_bad_maxval_is_rejected(self):
        serial = FakeSerial([b"P6\n4 4\n15\n" + b"\x00" * 48])
        with self.assertRaises(ValueError):
            capture.receive_ppm(serial, timeout=0.1)


if __name__ == "__main__":
    unittest.main()
