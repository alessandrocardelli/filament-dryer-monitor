#!/usr/bin/env python3
"""UI10 integration acceptance: exact approved source and six archived frames."""
import hashlib
from pathlib import Path
import struct
import sys
import zlib
root = Path(__file__).resolve().parents[2]
out = Path(sys.argv[1])
expected = "e5fc378d7e8e0f5efb2ef00e58a7ae189ff35d6936a97bfaf9a0fe12b86ea7ac"
assert hashlib.sha256((root/"firmware/Ui.h").read_bytes()).hexdigest() == expected, "renderer differs from approved overlay"
def pixels(path):
    b = path.read_bytes()
    assert b[:8] == b"\x89PNG\r\n\x1a\n", path
    i, data = 8, bytearray()
    while i < len(b):
        n = struct.unpack(">I", b[i:i+4])[0]
        typ = b[i+4:i+8]
        body = b[i+8:i+8+n]
        if typ == b"IHDR":
            assert struct.unpack(">IIBBBBB", body) == (128,64,8,0,0,0,0), path
        elif typ == b"IDAT":
            data.extend(body)
        i += n+12
    raw = zlib.decompress(data)
    assert len(raw) == 64*129
    assert all(raw[y*129] == 0 for y in range(64)), path
    return b"".join(raw[y*129+1:(y+1)*129] for y in range(64))
names = ("standby", "setup-profile", "settings-3", "drying", "cooling-complete", "complete")
for name in names:
    assert pixels(out/(name+".png")) == pixels(root/"docs/evidence/ui/spatial-study"/(name+".png")), name
    print("PASS approved frame pixel-for-pixel:", name)
report = (out/"layout-report.txt").read_text()
rows = [line.split("\t") for line in report.splitlines() if "\t" in line]
frames = [row for row in rows if len(row) == 3 and row[1].isdigit()]
assert len(frames) == 62 and all(row[2] == "0" for row in frames), "layout audit findings"
print("PASS: exact approved renderer SHA256, six reference frames, 62 audited frames")
with (out/"layout-report.txt").open("a") as f:
    f.write("PASS: exact approved renderer SHA256, six reference frames, 62 audited frames\n")
