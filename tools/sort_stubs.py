"""Sort the stub definitions in src/stubs.c by their original address.

Each stub starts at a '// STUB: ABH 0x...' line and runs until the next
one. Text before the first stub (the file header) is kept as is. New stubs
can be appended at the end of the file and put in place with this script.

usage: python tools/sort_stubs.py src/stubs.c
"""
import re
import sys

path = sys.argv[1]
with open(path, newline="") as f:
    text = f.read()

marker = re.compile(r"^// STUB: ABH (0x[0-9a-fA-F]+)", re.M)
starts = [m.start() for m in marker.finditer(text)]
if not starts:
    sys.exit("no stubs found")
head = text[:starts[0]]
blocks = []
for i, s in enumerate(starts):
    e = starts[i + 1] if i + 1 < len(starts) else len(text)
    block = text[s:e].rstrip() + "\n"
    blocks.append((int(marker.match(text, s).group(1), 16), block))

addrs = [a for a, _ in blocks]
dups = {a for a in addrs if addrs.count(a) > 1}
if dups:
    sys.exit("duplicate stubs: " + ", ".join(hex(a) for a in sorted(dups)))

blocks.sort()
out = head + "\n".join(b for _, b in blocks)
with open(path, "w", newline="") as f:
    f.write(out)
print(f"{len(blocks)} stubs")
