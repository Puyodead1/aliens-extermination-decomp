"""Compact disassembly of original functions, for writing matching source.

Function starts come from the incremental-link table (see layout.py). Calls
through ILT thunks are resolved to their targets. Targets and globals are
named from the reccmp annotations in src/ (FUNCTION/STUB/GLOBAL/LIBRARY),
and operands that point at .rdata are shown as the string or the float/double
value stored there.

usage: python -I tools/disasm.py orig/abh.exe START [END]
  START alone dumps the one function starting there; START END dumps every
  function whose start lies in [START, END).
"""
import bisect
import glob
import os
import re
import struct
import sys

import capstone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from layout import PE, ilt  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def load_names():
    """Address -> name from the annotations in src/ and include/."""
    names = {}
    ann = re.compile(r"//\s*(FUNCTION|STUB|GLOBAL|LIBRARY|STRING):\s*ABH\s+(0x[0-9a-fA-F]+)\s*(.*)")
    ident = re.compile(r"[A-Za-z_]\w*(?=\s*(\(|\[|;|=|$))")
    files = glob.glob(os.path.join(ROOT, "src", "**", "*.[ch]"), recursive=True)
    for path in files:
        with open(path, errors="replace") as f:
            lines = f.read().splitlines()
        for i, line in enumerate(lines):
            m = ann.search(line)
            if not m:
                continue
            addr = int(m.group(2), 16)
            rest = m.group(3).strip()
            if rest == "SYMBOL" and i + 1 < len(lines):
                # libcd.h: the symbol name is on the next comment line.
                rest = lines[i + 1].lstrip("/ ").strip()
            if rest:
                names.setdefault(addr, rest)
                continue
            # The declaration follows; skip further annotation lines.
            for nxt in lines[i + 1:i + 4]:
                if nxt.lstrip().startswith("//"):
                    continue
                decl = nxt.split("(")[0] if "(" in nxt else nxt.split("[")[0].split("=")[0]
                ids = re.findall(r"[A-Za-z_]\w*", decl)
                if ids:
                    names.setdefault(addr, ids[-1])
                break
    return names


def main():
    exe = sys.argv[1]
    start = int(sys.argv[2], 16)
    end = int(sys.argv[3], 16) if len(sys.argv) > 3 else None
    pe = PE(exe)
    table = ilt(pe)
    thunk = dict(table)
    funcs = sorted({f for _, f in table if pe.sec_of(f) == ".text"})
    names = load_names()

    def name(va):
        if va in names:
            return names[va]
        if va in thunk:
            t = thunk[va]
            return names.get(t, f"f_{t:x}")
        return None

    def describe(va):
        n = name(va)
        if n:
            return n
        sec = pe.sec_of(va)
        if sec == ".rdata":
            s = pe.cstr(va)
            if s is not None and len(s) >= 2:
                return f'"{s}"'
            o = pe.off(va)
            fv = struct.unpack_from("<f", pe.data, o)[0]
            dv = struct.unpack_from("<d", pe.data, o)[0]
            return f"r{va:x}(f={fv!r} d={dv!r})"
        if sec in (".data", ".bss"):
            return f"g_{va:x}"
        return None

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    hexnum = re.compile(r"0x[0-9a-f]{6,8}")

    if end is None:
        sel = [start]
    else:
        sel = [f for f in funcs if start <= f < end]
    for f in sel:
        i = bisect.bisect_right(funcs, f)
        nxt = funcs[i] if i < len(funcs) else f + 0x1000
        code = pe.data[pe.off(f):pe.off(f) + (nxt - f)]
        print(f"=== {f:08x} {name(f) or ''} ({nxt - f:#x} bytes)")
        for ins in md.disasm(code, f):
            if ins.mnemonic == "int3":
                break
            ops = ins.op_str

            def sub(m):
                d = describe(int(m.group(0), 16))
                return d if d else m.group(0)

            ops = hexnum.sub(sub, ops)
            ops = ops.replace("dword ptr ", "").replace("word ptr ", "w:").replace("byte ptr ", "b:")
            print(f"{ins.address:06x} {ins.mnemonic} {ops}".rstrip())
            if ins.mnemonic == "ret" and nxt - (ins.address + ins.size) < 16:
                break


if __name__ == "__main__":
    main()
