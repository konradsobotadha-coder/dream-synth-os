# SPDX-License-Identifier: GPL-3.0-only
"""Synthetic archive fixtures only; no real user/device dumps."""
import hashlib
import subprocess
import sys
from pathlib import Path
import struct
import unittest
from preflight import SIZE, BASELINE, enc, crc, inspect

def fixture(start=0x4000, jedec=0x856014, identity=BASELINE, corrupt_app=False):
    raw = bytearray(SIZE)
    boot = bytearray(32)
    struct.pack_into("<I", boot, 4, 160)
    raw[64:96] = enc(boot)
    entry = bytearray(32)
    struct.pack_into("<I", entry, 4, start)
    entry[16:28] = b"app_dir_head"
    struct.pack_into("<H", entry, 0, crc(entry[2:]))
    raw[96:128] = enc(entry)
    # All-zero synthetic key produces seed 0xffff by upstream derivation.
    app = bytearray(0xa3000-start)
    struct.pack_into("<I", app, 8, 160)
    struct.pack_into("<I", app, 40, 0x4f740)
    app[64:64+len(identity)] = identity
    app[128:132] = b"UFS7"
    struct.pack_into("<H", app, 2, crc(app[32:160]))
    if corrupt_app:
        app[150] ^= 1
    for i in range(0, len(app), 32):
        app[i:i+32] = enc(app[i:i+32], 0xffff ^ (i >> 2))
    raw[start:0xa3000] = app
    data = b"CNOR0001" + struct.pack("<I", jedec) + raw
    return data + hashlib.sha256(data).digest()

class TestPreflight(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.good = fixture()

    def test_valid(self):
        result = inspect(self.good)
        self.assertEqual(result["profile"], "Legacy")
        self.assertFalse(result["flash_authorized"])

    def test_staged_cli_rejected_without_opening_file(self):
        proc = subprocess.run([sys.executable, str(Path(__file__).with_name("preflight.py")),
                               "synthetic.staged.compute-device"], capture_output=True, text=True)
        self.assertEqual(proc.returncode, 1)
        self.assertIn("Staged backups are not accepted", proc.stdout)

    def test_corrupt_archive(self):
        damaged = bytearray(self.good)
        damaged[-1] ^= 1
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            inspect(damaged)

    def test_truncated(self):
        with self.assertRaisesRegex(ValueError, "format"):
            inspect(self.good[:-1])

    def test_modern_rejected(self):
        with self.assertRaisesRegex(ValueError, "Legacy"):
            inspect(fixture(start=0x6000))

    def test_other_nor_rejected(self):
        with self.assertRaisesRegex(ValueError, "NOR"):
            inspect(fixture(jedec=0xef4014))

    def test_wrong_identity_rejected(self):
        with self.assertRaisesRegex(ValueError, "identity"):
            inspect(fixture(identity=b"OTHER"))

    def test_corrupt_application_rejected(self):
        with self.assertRaisesRegex(ValueError, "Application CRC"):
            inspect(fixture(corrupt_app=True))

if __name__ == "__main__":
    unittest.main()
