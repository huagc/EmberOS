import importlib.util
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "upload_file.py"
spec = importlib.util.spec_from_file_location("upload_file", MODULE_PATH)
uploader = importlib.util.module_from_spec(spec)
spec.loader.exec_module(uploader)


class FakeDevice:
    """Serial double that speaks the block-ACK upload protocol.

    It can drop the first block once (NAK) to prove the host resends it,
    or swallow the first ACK after storing the block (a delayed/lost ACK).
    A duplicate block must be rejected by offset, never written twice.
    """

    def __init__(self, drop_first_block=False, drop_first_ack=False,
                 corrupt_first_payload=False, drop_last_ack=False,
                 silent=False):
        self.command = bytearray()
        self.pending = bytearray()
        self.received = bytearray()
        self.expected = None
        self.awaiting_header = False
        self.drop_first = drop_first_block
        self.dropped = False
        self.drop_ack = drop_first_ack
        self.ack_swallowed = False
        self.corrupt_first = corrupt_first_payload
        self.corrupted = False
        self.drop_last = drop_last_ack
        self.drop_final_confirmation = False
        self.silent = silent
        self.outbox = bytearray()
        self.duplicates_rejected = 0
        self.crc_rejected = 0

    def write(self, data):
        if self.silent:
            return len(data)
        if self.expected is None:
            self.command.extend(data)
            if b"\n" in self.command:
                line, _, rest = bytes(self.command).partition(b"\n")
                self.pending.extend(rest)
                _, path, size = line.decode().split()
                self.expected = int(size)
                self.awaiting_header = True
                self.outbox.extend(b"READY\n")
            return len(data)
        self.pending.extend(data)
        while self.awaiting_header and len(self.pending) >= 16:
            magic, offset, length, crc, _reserved = (
                int.from_bytes(self.pending[0:4], "little"),
                int.from_bytes(self.pending[4:8], "little"),
                int.from_bytes(self.pending[8:12], "little"),
                int.from_bytes(self.pending[12:14], "little"),
                0,
            )
            if magic != uploader.MAGIC or length == 0 or length > 4096:
                self.pending.clear()
                self.outbox.extend(b"UPLOAD NAK\n")
                continue
            if len(self.pending) < 16 + length:
                break
            block = bytearray(self.pending[16:16 + length])
            del self.pending[:16 + length]
            self.awaiting_header = False
            if self.corrupt_first and not self.corrupted:
                self.corrupted = True
                block[0] ^= 0xFF
            body = struct.pack("<II", offset, length) + bytes(block)
            if uploader._crc16(body) != crc:
                self.crc_rejected += 1
                self.awaiting_header = True
                self.outbox.extend(b"UPLOAD NAK\n")
                continue
            if self.drop_first and not self.dropped:
                self.dropped = True
                self.awaiting_header = True
                self.outbox.extend(b"UPLOAD NAK\n")
                break
            if offset != len(self.received):
                # Duplicate/late block: discard it, confirm the real total.
                self.duplicates_rejected += 1
                self.outbox.extend(b"ACK %d\n" % len(self.received))
                self.awaiting_header = True
                continue
            self.received.extend(block)
            last = len(self.received) == self.expected
            if self.drop_final_confirmation and last:
                pass  # neither ACK nor OK was delivered for the last block
            elif self.drop_last and last:
                pass  # device sent ACK+OK; the ACK line is lost in transit
            elif self.drop_ack and self.ack_swallowed is False:
                self.ack_swallowed = True  # store the block, "lose" the ACK
            else:
                self.outbox.extend(b"ACK %d\n" % len(self.received))
            if last and not self.drop_final_confirmation:
                self.outbox.extend(b"UPLOAD OK %d/%d card=%d\n" % (
                    len(self.received), self.expected, len(self.received)))
            self.awaiting_header = True
        return len(data)

    def read(self, count):
        if not self.outbox:
            return b""
        chunk = bytes(self.outbox[:count])
        del self.outbox[:count]
        return chunk


class UploadFileTest(unittest.TestCase):
    def test_blocks_are_acknowledged_and_lossless(self):
        data = bytes((i * 37) & 0xFF for i in range(10000))
        device = FakeDevice()
        uploader.upload(device, data, "/lava/dict/ce.lxd", chunk=4096)
        self.assertEqual(bytes(device.received), data)
        self.assertEqual(device.expected, len(data))

    def test_nak_resends_the_same_block(self):
        data = bytes((i * 11) & 0xFF for i in range(9000))
        device = FakeDevice(drop_first_block=True)
        uploader.upload(device, data, "/lava/dict/ec.lxd", chunk=4096)
        self.assertTrue(device.dropped, "fixture did not drop a block")
        self.assertEqual(bytes(device.received), data)

    def test_lost_ack_does_not_duplicate_the_block(self):
        data = bytes((i * 13) & 0xFF for i in range(9000))
        device = FakeDevice(drop_first_ack=True)
        uploader.upload(device, data, "/lava/dict/ec.lxd", chunk=4096,
                        timeout=0.2)
        self.assertTrue(device.ack_swallowed, "fixture did not lose an ACK")
        self.assertEqual(device.duplicates_rejected, 1,
                         "duplicate block was not rejected by offset")
        self.assertEqual(bytes(device.received), data)

    def test_corrupted_block_is_rejected_and_resent(self):
        data = bytes((i * 17) & 0xFF for i in range(9000))
        device = FakeDevice(corrupt_first_payload=True)
        uploader.upload(device, data, "/lava/dict/ec.lxd", chunk=4096)
        self.assertTrue(device.corrupted, "fixture did not corrupt a block")
        self.assertGreaterEqual(device.crc_rejected, 1,
                                "CRC mismatch was not rejected")
        self.assertEqual(bytes(device.received), data)

    def test_lost_final_ack_still_reports_success(self):
        data = bytes((i * 19) & 0xFF for i in range(9000))
        device = FakeDevice(drop_last_ack=True)
        uploader.upload(device, data, "/lava/dict/ec.lxd", chunk=4096,
                        timeout=0.2)
        self.assertEqual(bytes(device.received), data)

    def test_missing_ready_is_an_error(self):
        device = FakeDevice(silent=True)
        with self.assertRaises(RuntimeError):
            uploader.upload(device, b"abc", "/lava/dict/x.lxd", chunk=4096,
                            timeout=0.05, retries=1)

    def test_unconfirmed_completion_is_an_error(self):
        data = bytes((i * 23) & 0xFF for i in range(9000))
        device = FakeDevice()
        device.drop_final_confirmation = True
        with self.assertRaises(uploader.UploadError):
            uploader.upload(device, data, "/lava/dict/x.lxd", chunk=4096,
                            timeout=0.05, retries=2)


if __name__ == "__main__":
    unittest.main()
