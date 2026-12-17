#!/usr/bin/env python3
"""Compress the sprite pack for the 1.75C: compress_sprites.py <source dir> <output dir>.

Each file becomes "TPKZ", u32 unpacked size, zlib stream (read by readBlob() in sdmon.cpp).
"""

import struct
import sys
import zlib
from pathlib import Path

src, dst = Path(sys.argv[1]), Path(sys.argv[2])
dst.mkdir(parents=True, exist_ok=True)
names = (
    [f"p{s}{n:03d}.bin" for s in ("", "s") for n in range(1, 494)]
    + ["thumbs.bin"]
    + [f"bg{n}.bin" for n in range(9)]
)
raw_total = packed_total = 0
for name in names:
    raw = (src / name).read_bytes()
    packed = b"TPKZ" + struct.pack("<I", len(raw)) + zlib.compress(raw, 9)
    assert zlib.decompress(packed[8:]) == raw
    (dst / name).write_bytes(packed)
    raw_total += len(raw)
    packed_total += len(packed)
print(f"{len(names)} files: {raw_total} -> {packed_total} bytes")
