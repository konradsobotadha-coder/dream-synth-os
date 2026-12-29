#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline, read-only qualification of a COMPUTE device archive.

Layout decoding follows COMPUTE web/recovery.js and web/pxpkg.js at the
pinned source revision. Never prints configuration keys or dumps device data.
This is one part of hardware qualification, not permission to flash.
"""
import argparse
import binascii
import hashlib
import hmac
import json
from pathlib import Path
import struct
import sys

SIZE = 1 << 20
BASELINE = b"COMPUTE|0.9.6|Legacy|LIB6|1.6|3e565ae0a852\0"

def require(condition, message):
    if not condition:
        raise ValueError(message)

def u16(b, offset):
    return struct.unpack_from("<H", b, offset)[0]

def u32(b, offset):
    return struct.unpack_from("<I", b, offset)[0]

def enc(data, key=0xffff):
    result = bytearray(data)
    for i in range(len(result)):
        result[i] ^= key & 255
        key = ((key << 1) ^ (0x1021 if key & 0x8000 else 0)) & 0xffff
    return result

def crc(data):
    return binascii.crc_hqx(data, 0)

def inspect(archive):
    require(len(archive) == SIZE + 44 and archive[:8] == b"CNOR0001", "Invalid archive format")
    require(hmac.compare_digest(hashlib.sha256(archive[:-32]).digest(), archive[-32:]),
            "Archive SHA-256 mismatch")
    jedec = u32(archive, 8)
    require(jedec == 0x856014, "NOR outside the first qualified target profile")
    raw = archive[12:-32]
    entry = enc(raw[96:128])
    require(crc(entry[2:]) == u16(entry, 0) and entry[16:28] == b"app_dir_head",
            "Invalid boot directory")
    start = u32(entry, 4)
    require(start == 0x4000, "Not a Legacy boot layout")
    cfg = u32(enc(raw[64:96]), 4)
    require(160 <= cfg and cfg + 34 <= start, "Invalid configuration bounds")
    key = raw[cfg:cfg+32]
    total = sum(key[:16]) & 255
    total = 170 if total >= 224 else 85 if total <= 16 else total
    seed = sum(1 << i for i in range(16) if (key[16+i] ^ key[15-i]) < total)
    app = bytearray(raw[start:0xa3000])
    for i in range(0, len(app), 32):
        app[i:i+32] = enc(app[i:i+32], seed ^ (i >> 2))
    end = u32(app, 8)
    require(64 <= end <= len(app) and crc(app[32:end]) == u16(app, 2),
            "Application CRC invalid; not an accepted baseline")
    require(BASELINE in app[:end] and u32(app, 40) == 0x4f740 and b"UFS7" in app[:end],
            "Unexpected firmware identity, ABI, or LIB6 storage layout")
    return {"archive_integrity": "pass", "profile": "Legacy", "nor_jedec": "856014",
            "app_start": "0x4000", "firmware": "COMPUTE 0.9.6", "abi": "1.6",
            "layout": "LIB6/UFS7", "upstream": "3e565ae0a852a60b1b897d3ced0fadf62e566c7e",
            "flash_authorized": False, "qualification": "baseline-only"}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    args = parser.parse_args()
    try:
        require(not args.archive.name.endswith(".staged.compute-device"), "Staged backups are not accepted")
        require(args.archive.stat().st_size == SIZE + 44, "Invalid archive size")
        result = inspect(args.archive.read_bytes())
    except (ValueError, OSError) as exc:
        # Never echo paths or device data.
        print(json.dumps({"qualification": "rejected", "reason": str(exc) if isinstance(exc, ValueError)
                          else "Archive could not be read", "flash_authorized": False}))
        return 1
    print(json.dumps(result, indent=2))
    return 0

if __name__ == "__main__":
    sys.exit(main())
