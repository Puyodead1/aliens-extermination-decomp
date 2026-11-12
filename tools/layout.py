"""Recover the original object-file layout of abh.exe.

Evidence used (no disassembler needed):
  * The incremental-link thunk table (ILT) at the start of .text holds one
    `jmp rel32` per function -> gives every function start address.
  * Base relocations in .text give every absolute reference from code into
    .rdata / .data, so each function's referenced strings/globals are known.
  * VC6 emits a module's string literals into .rdata in reverse order of first
    use, and the linker lays out each module's .rdata/.data contributions in
    link order. So, walking functions in address order, string addresses fall
    within an object and jump upward when a new object starts.

Usage:  python -I tools/layout.py orig/abh.exe [--text-end 0xADDR] > layout.txt
"""
import struct
import sys
import argparse


class PE:
    def __init__(self, path):
        self.data = open(path, "rb").read()
        d = self.data
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        nsec = struct.unpack_from("<H", d, pe + 6)[0]
        optsz = struct.unpack_from("<H", d, pe + 20)[0]
        opt = pe + 24
        self.base = struct.unpack_from("<I", d, opt + 28)[0]
        ddir = opt + 96
        self.reloc_rva, self.reloc_size = struct.unpack_from("<II", d, ddir + 5 * 8)
        self.sections = []
        so = opt + optsz
        for i in range(nsec):
            name = d[so:so + 8].rstrip(b"\0").decode()
            vsize, va, rsize, raw = struct.unpack_from("<IIII", d, so + 8)
            self.sections.append((name, self.base + va, vsize, raw, rsize))
            so += 40

    def section(self, name):
        for s in self.sections:
            if s[0] == name:
                return s
        raise KeyError(name)

    def sec_of(self, va):
        for s in self.sections:
            if s[1] <= va < s[1] + max(s[2], s[4]):
                return s[0]
        return None

    def off(self, va):
        for name, sva, vsize, raw, rsize in self.sections:
            if sva <= va < sva + rsize:
                return raw + va - sva
        return None

    def u32(self, va):
        return struct.unpack_from("<I", self.data, self.off(va))[0]

    def cstr(self, va, limit=60):
        o = self.off(va)
        if o is None:
            return None
        end = self.data.find(b"\0", o, o + 512)
        if end < 0:
            return None
        s = self.data[o:end]
        if not s or any(c < 0x20 and c not in (9, 10, 13) or c > 0x7E for c in s):
            return None
        s = s.decode("ascii")
        return s if len(s) <= limit else s[:limit] + "..."

    def relocs(self):
        o = self.off(self.base + self.reloc_rva)
        end = o + self.reloc_size
        while o < end:
            page, size = struct.unpack_from("<II", self.data, o)
            if size == 0:
                break
            for i in range((size - 8) // 2):
                e = struct.unpack_from("<H", self.data, o + 8 + 2 * i)[0]
                if e >> 12 == 3:
                    yield self.base + page + (e & 0xFFF)
            o += size


def ilt(pe):
    """Return the list of (thunk_va, target_va) of the incremental link table."""
    _, tva, _, _, _ = pe.section(".text")
    out = []
    va = tva
    # ILT starts at .text+5 in VC6 incremental images (first 5 bytes: int3 pad)
    while pe.data[pe.off(va)] == 0xCC:
        va += 1
    while pe.data[pe.off(va)] == 0xE9:
        rel = struct.unpack_from("<i", pe.data, pe.off(va) + 1)[0]
        out.append((va, va + 5 + rel))
        va += 5
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("exe")
    ap.add_argument("--start", type=lambda x: int(x, 0), default=0)
    ap.add_argument("--end", type=lambda x: int(x, 0), default=0xFFFFFFFF)
    ap.add_argument("--ilt", action="store_true", help="dump ILT order instead")
    ap.add_argument("--segment", action="store_true",
                    help="propose object boundaries from string-literal order")
    a = ap.parse_args()
    pe = PE(a.exe)
    table = ilt(pe)
    if a.ilt:
        for t, f in table:
            print(f"{t:08x} -> {f:08x}")
        return
    funcs = sorted({f for _, f in table if pe.sec_of(f) == ".text"})
    print(f"# ILT entries: {len(table)}, distinct .text targets: {len(funcs)}")

    import bisect
    refs = {f: [] for f in funcs}
    for r in sorted(pe.relocs()):
        if pe.sec_of(r) != ".text":
            continue
        i = bisect.bisect_right(funcs, r) - 1
        if i < 0:
            continue
        tgt = pe.u32(r)
        refs[funcs[i]].append((r, tgt, pe.sec_of(tgt)))

    if a.segment:
        segment(pe, funcs, refs)
        return

    for f in funcs:
        if not (a.start <= f < a.end):
            continue
        items = []
        for r, tgt, sec in refs[f]:
            if sec == ".rdata":
                s = pe.cstr(tgt)
                items.append(f"R{tgt:x}" + (f'"{s}"' if s is not None else ""))
            elif sec == ".data":
                items.append(f"D{tgt:x}")
        print(f"{f:08x} " + " ".join(items))


def segment(pe, funcs, refs):
    """Split functions into objects.

    Within one object, string literals are allocated downward in order of first
    use; each new object's block lies above every earlier object's block. So a
    function whose first new string lies above the current object's highest
    string starts a new object. Functions without strings are attached to the
    preceding object (their true home is ambiguous up to the next boundary;
    the report marks them).
    """
    objs = []  # each: dict(funcs=[...], hi=, lo=, strs=[...])
    cur = None
    for f in funcs:
        strs = []
        for r, tgt, sec in refs[f]:
            if sec == ".rdata":
                s = pe.cstr(tgt)
                if s is not None and len(s) >= 2:
                    strs.append((tgt, s))
        new = None
        if strs and cur is not None and cur["hi"] is not None:
            first = strs[0][0]
            if first > cur["hi"]:
                new = True
        if cur is None or new:
            cur = dict(funcs=[], hi=None, lo=None, strs=[], tail=0)
            objs.append(cur)
        cur["funcs"].append(f)
        if strs:
            cur["tail"] = 0
            for tgt, s in strs:
                cur["hi"] = tgt if cur["hi"] is None else max(cur["hi"], tgt)
                cur["lo"] = tgt if cur["lo"] is None else min(cur["lo"], tgt)
                if len(cur["strs"]) < 3 and s not in cur["strs"]:
                    cur["strs"].append(s)
        else:
            cur["tail"] += 1
    print(f"# {len(objs)} objects (by string evidence)")
    print("# first     last      nfunc  ambiguous_tail  rdata_lo-hi        sample strings")
    for o in objs:
        lo = f"{o['lo']:x}-{o['hi']:x}" if o["lo"] is not None else "-"
        print(f"{o['funcs'][0]:08x}  {o['funcs'][-1]:08x}  {len(o['funcs']):5d}  {o['tail']:5d}  "
              f"{lo:18s} {' | '.join(o['strs'])}")


if __name__ == "__main__":
    main()
