#!/usr/bin/env python3
"""Join the .ino files into one C++ file, as the Arduino builder does: gather.py <output file>.

TamaPoke.ino goes first, then the rest in order, then desktop/game.ino. Functions may be used
before they are defined in .ino files, so a declaration of each one goes before the first.
"""

import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
main = root / "TamaPoke.ino"
files = [main, *sorted(f for f in root.glob("*.ino") if f != main), root / "desktop" / "game.ino"]
FUNCTION = re.compile(
    r"^((?:static )?(?:inline )?(?:const )?[A-Za-z_][\w:<>]*[ *&]+[*&]?)(\w+)\(([^;{}]*)\) \{", re.M
)

first, *rest = (f'#line 1 "{f}"\n{f.read_text()}' for f in files)
declarations = []
for text in [first, *rest]:
    for kind, name, arguments in FUNCTION.findall(text):
        if kind.startswith(("else", "return")):
            continue
        arguments = re.sub(r"\s*=[^,]*", "", arguments)  # defaults stay in the definition
        declarations.append(f"{kind}{name}({' '.join(arguments.split())});")
start = first.index("void setup() {")
first = first[:start] + "\n".join(declarations) + f"\n#line {first[:start].count(chr(10))}\n" + first[start:]
Path(sys.argv[1]).write_text('#include "game.h"\n' + first + "\n" + "\n".join(rest))
