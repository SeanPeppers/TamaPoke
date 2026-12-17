#!/usr/bin/env python3
"""Put the sprite files in one file, to go inside the program: pack.py <folder> <output file>.

u32 number of files; for each one, its name (12 bytes), offset and size; then the files.
"""

import struct
import sys
from pathlib import Path

files = sorted(Path(sys.argv[1]).iterdir())
offset = 4 + 20 * len(files)
index = struct.pack("<I", len(files))
contents = b""
for file in files:
    data = file.read_bytes()
    index += struct.pack("<12sII", file.name.encode(), offset + len(contents), len(data))
    contents += data
Path(sys.argv[2]).write_bytes(index + contents)
