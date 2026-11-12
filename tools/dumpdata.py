"""Dump initialized data of the original as dwords, with float and string views.

usage: python -I tools/dumpdata.py orig/abh.exe START END
Each line: address, raw dword, as float, and the ASCII text if printable.
Dwords that hold a relocated address are marked with '->'.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from layout import PE  # noqa: E402


def main():
    pe = PE(sys.argv[1])
    start = int(sys.argv[2], 16)
    end = int(sys.argv[3], 16)
    relocs = set(pe.relocs())
    va = start
    while va < end:
        o = pe.off(va)
        if o is None:
            print(f"{va:08x} (bss)")
            va += 4
            continue
        raw = pe.data[o:o + 4]
        v = struct.unpack("<I", raw)[0]
        f = struct.unpack("<f", raw)[0]
        txt = "".join(chr(c) if 0x20 <= c < 0x7F else "." for c in raw)
        mark = "->" if va in relocs else "  "
        print(f"{va:08x} {mark}{v:08x}  {f:<14.7g} {txt}")
        va += 4


if __name__ == "__main__":
    main()
