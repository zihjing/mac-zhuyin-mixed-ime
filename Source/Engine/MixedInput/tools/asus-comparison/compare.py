#!/usr/bin/env python3
"""Compares what ASUS typed with what the mixed-input module decides.

Usage:
    python compare.py <asus output .tsv> <comparison output .tsv>

The ASUS file comes from asus_test.ps1. MixedInputTool.exe must have been
built (see ../build-and-test.ps1). A case counts as "same" when the English
text matches and the number of Chinese characters matches the number of
readings: the module does not choose characters.
"""

import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
MODULE = os.path.dirname(os.path.dirname(HERE))
TOOL = os.path.join(MODULE, "build", "MixedInputTool.exe")
BOX = "□"


def shape_mine(out: str) -> str:
    shape = ""
    for m in re.finditer(r"\{([^}]*)\}|\[([^\]]*)\]", out):
        shape += m.group(1) if m.group(1) is not None else BOX
    return shape


def shape_asus(out: str) -> str:
    return re.sub(r"[㐀-鿿]", BOX, out.replace("<NL>", ""))


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2

    rows = []
    with open(sys.argv[1], encoding="utf-8") as f:
        for line in f:
            _, spec, _, after = line.rstrip("\n").split("\t")
            rows.append((spec, after))

    # The test pressed Enter after every case, so the module does the same.
    with tempfile.TemporaryDirectory() as tmp:
        out_path = os.path.join(tmp, "mine.txt")
        specs = [spec + "<enter>" for spec, _ in rows]
        subprocess.run([TOOL, "type", os.path.join(MODULE, "data"), out_path] + specs, check=True)
        mine = {}
        with open(out_path, encoding="utf-8") as f:
            for line in f:
                spec, _, out = line.rstrip("\n").partition(" => ")
                mine[spec] = out

    same = 0
    with open(sys.argv[2], "w", encoding="utf-8", newline="\n") as f:
        for spec, asus in rows:
            m = mine[spec + "<enter>"]
            ok = shape_asus(asus) == shape_mine(m)
            same += ok
            f.write(f"{'same' if ok else 'DIFF'}\t{spec}\t{asus}\t{m}\n")
    print(f"{same} same of {len(rows)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
