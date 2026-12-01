import importlib.util
import tempfile
import unittest
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "capture_frame.py"
spec = importlib.util.spec_from_file_location("capture_frame", MODULE_PATH)
capture = importlib.util.module_from_spec(spec)
spec.loader.exec_module(capture)


class FakeSerial:
    def __init__(self, chunks):
        self.chunks = list(chunks)
        self.written = bytearray()

    def write(self, data):
        self.written.extend(data)
        return len(data)

    def read(self, count):
        if not self.chunks:
            return b""
        chunk = self.chunks.pop(0)
        if len(chunk) > count:
            self.chunks.insert(0, chunk[count:])
            chunk = chunk[:count]
        return chunk


class CaptureFrameTest(unittest.TestCase):
    def test_fragmented_header_and_payload(self):
        payload = bytes(range(256)) * 6 + bytes(range(64))
        self.assertEqual(len(payload), 1600)
        chunks = [b"Display rotation=0, logical size=240x135\n", b"P", b"4\n16", b"0 ", b"80\n"]
        chunks.extend(payload[i:i + 37] for i in range(0, len(payload), 37))
        serial = FakeSerial(chunks)
        result = capture.request_frame(serial, timeout=0.1)
        self.assertEqual(serial.written, b"FRAME\n")
        self.assertEqual(result, b"P4\n160 80\n" + payload)

    def test_full_screen_240x135_fragmented(self):
        payload = bytes((i * 7) & 0xff for i in range(4050))
        chunks = [b"Display rotation=0, logical size=240x135\n", b"P4\n24", b"0 135\n"]
        chunks.extend(payload[i:i + 37] for i in range(0, len(payload), 37))
        serial = FakeSerial(chunks)
        result = capture.request_frame(serial, timeout=0.1)
        self.assertEqual(serial.written, b"FRAME\n")
        self.assertEqual(result, b"P4\n240 135\n" + payload)

    def test_truncated_frame_is_an_error(self):
        serial = FakeSerial([b"P4\n160 80\n", b"\x00" * 20])
        with self.assertRaises((EOFError, TimeoutError)):
            capture.receive_pbm(serial, timeout=0.01)

    def test_timeout_is_not_mistaken_for_closed_port(self):
        serial = FakeSerial([b"P4\n160 80\n", b"\x00" * 20])
        with self.assertRaises(TimeoutError):
            capture.receive_pbm(serial, timeout=0.01)

    def test_png_and_pbm_are_saved(self):
        pbm = b"P4\n16 2\n" + bytes([0xAA, 0xAA, 0x80, 0x01])
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "frame.png"
            capture.save_png(pbm, output)
            self.assertEqual(output.with_suffix(".pbm").read_bytes(), pbm)
            with Image.open(output) as image:
                self.assertEqual(image.size, (16, 2))


if __name__ == "__main__":
    unittest.main()
