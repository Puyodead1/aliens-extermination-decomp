"""Generate reccmp LIBRARY annotations for statically linked library code.

For every .text section contribution of a library module (default: LIBCD.lib)
in the *recompiled* image, take its bytes, mask everything that legitimately
differs between links (absolute addresses covered by base relocations and
rel32 call/jmp displacements), and search for a unique match in the original
image's .text. Matched contributions map each public symbol inside them to
its original address.

The output is a header that only contains annotations; reccmp picks it up
from the source root. Re-run after adding code that pulls in more CRT
functions:

    python -I tools/gen_crt_annotations.py build/abh.exe build/abh.pdb \
        orig/abh.exe > src/lib/libcd.h
"""
import argparse
import bisect
import re
import struct
import subprocess
import sys
from pathlib import Path

import capstone

sys.path.insert(0, str(Path(__file__).resolve().parent))
from layout import PE  # noqa: E402
from reccmp.cvdump import Cvdump  # noqa: E402

# Original addresses of library functions the byte match cannot place on
# its own (see the hand-resolved pass in main). Evidence per entry:
#   _atan2 0x497ca0: game code passes two doubles and uses the result as an
#   angle (0x463A78, ballistic.c); the other copy, 0x498760, is _fmod (FLIRT).
KNOWN = {
    "_atan2": 0x497CA0,
}

LDATA_RE = re.compile(r"S_LDATA32: \[(?P<sec>[0-9A-F]{4}):(?P<off>[0-9A-F]{8})\],"
                      r" Type:\s+\S+, (?P<name>\S+)")


def text_section_index(pe):
    for i, s in enumerate(pe.sections, start=1):
        if s[0] == ".text":
            return i, s
    raise KeyError(".text")


def masked_pattern(pe, start, size, relocs):
    """Regex for the bytes at [start, start+size) with variable parts masked."""
    o = pe.off(start)
    code = bytearray(pe.data[o:o + size])
    mask = bytearray(size)
    i = bisect.bisect_left(relocs, start)
    while i < len(relocs) and relocs[i] < start + size:
        r = relocs[i] - start
        for k in range(r, min(r + 4, size)):
            mask[k] = 1
        i += 1
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = True
    for ins in md.disasm(bytes(code), start):
        b0 = ins.bytes[0]
        rel = None
        if b0 in (0xE8, 0xE9) and ins.size == 5:
            rel = 1
        elif b0 == 0x0F and ins.size == 6 and 0x80 <= ins.bytes[1] <= 0x8F:
            rel = 2
        if rel is not None:
            off = ins.address - start + rel
            for k in range(off, off + 4):
                mask[k] = 1
    parts = []
    for b, m in zip(code, mask):
        parts.append(b"." if m else re.escape(bytes([b])))
    return re.compile(b"".join(parts), re.DOTALL), sum(mask)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("recomp_exe")
    ap.add_argument("recomp_pdb")
    ap.add_argument("orig_exe")
    ap.add_argument("--lib", default="LIBCD.lib",
                    help="library file name to annotate (case-insensitive suffix)")
    ap.add_argument("--target", default="ABH")
    a = ap.parse_args()

    recomp = PE(a.recomp_exe)
    orig = PE(a.orig_exe)
    rel_recomp = sorted(recomp.relocs())

    cv = (Cvdump(a.recomp_pdb).publics().globals().symbols()
          .section_contributions().modules().run())
    lib_mods = {m.id for m in cv.modules if m.lib and m.lib.lower().endswith(a.lib.lower())}
    mod_name = {m.id: m.obj for m in cv.modules}
    tsec, (_, rtext, _, _, _) = text_section_index(recomp)
    _, (_, otext, ovsize, oraw, orsize) = text_section_index(orig)
    otext_bytes = orig.data[oraw:oraw + orsize]

    # Function names: publics give the decorated C symbol (annotated with the
    # SYMBOL option); static functions only exist as S_LPROC32 records and
    # are annotated by their plain name, which is what reccmp shows for them.
    names_at = {p.offset: (p.name, True) for p in cv.publics if p.section == tsec}
    for s in cv.symbols:
        if s.type == "S_LPROC32" and s.section == tsec and s.offset not in names_at:
            names_at[s.offset] = (s.name, False)
    publics = sorted((off, n, sym) for off, (n, sym) in names_at.items())
    pub_offs = [p[0] for p in publics]

    results = []  # (orig_va, name, obj)
    unmatched = []
    ambiguous = []
    # Pass 1: unique matches. Remember per module the recomp->orig delta.
    # /DEBUG implies /OPT:NOREF, so a library object is linked whole and its
    # functions keep their relative offsets in both images.
    pending = []
    module_delta = {}
    for c in cv.sizerefs:
        if c.section != tsec or c.module not in lib_mods or c.size == 0:
            continue
        va = rtext + c.offset
        pat, nmask = masked_pattern(recomp, va, c.size, rel_recomp)
        hits = [otext + m.start() for m in pat.finditer(otext_bytes)]
        # finditer does not report overlapping matches; good enough here.
        lo = bisect.bisect_left(pub_offs, c.offset)
        hi = bisect.bisect_left(pub_offs, c.offset + c.size)
        names = publics[lo:hi]
        if len(hits) == 1:
            module_delta.setdefault(c.module, set()).add(hits[0] - va)
        pending.append((c, va, hits, names))

    # Pass 2: resolve ambiguous hits with the delta of their own module.
    for i, (c, va, hits, names) in enumerate(pending):
        if len(hits) > 1:
            deltas = module_delta.get(c.module, set())
            sel = [h for h in hits if h - va in deltas]
            if len(sel) == 1:
                pending[i] = (c, va, sel, names)
    # Identical objects (memcpy.obj and memmove.obj are the same source built
    # twice) match each other's code; a hit owned by a unique match is not a
    # candidate for anyone else. Whatever is left is assigned in link order.
    claimed = {h[0] for _, _, h, _ in pending if len(h) == 1}
    for i, (c, va, hits, names) in enumerate(pending):
        if len(hits) > 1:
            pending[i] = (c, va, [h for h in hits if h not in claimed], names)
    # Call targets: a rel32 call at the same spot of two matched functions
    # pairs the callee's recomp and orig addresses.
    call_map = {}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for c, va, hits, names in pending:
        if len(hits) != 1:
            continue
        o = recomp.off(va)
        for ins in md.disasm(bytes(recomp.data[o:o + c.size]), va):
            if ins.bytes[0] == 0xE8 and ins.size == 5:
                tgt = ins.address + 5 + struct.unpack_from("<i", ins.bytes, 1)[0]
                opos = hits[0] + (ins.address - va)
                otgt = opos + 5 + struct.unpack_from("<i", orig.data, orig.off(opos) + 1)[0]
                call_map.setdefault(tgt, set()).add(otgt)
    for i, (c, va, hits, names) in enumerate(pending):
        if len(hits) > 1:
            sel = [h for h in hits if h in call_map.get(va, ())]
            if len(sel) == 1:
                pending[i] = (c, va, sel, names)
    dup = {}
    for i, (c, va, hits, names) in enumerate(pending):
        if len(hits) > 1:
            dup.setdefault(tuple(hits), []).append(i)
    for hits, idx in dup.items():
        if len(idx) == len(hits):
            idx.sort(key=lambda i: pending[i][0].offset)
            for i, h in zip(idx, hits):
                c, va, _, names = pending[i]
                pending[i] = (c, va, [h], names)
    # Hand-resolved stubs. The libm wrappers are 'mov edx, offset table;
    # jmp __ctrandisp2' and differ only in the table address, so a wrapper
    # matches every other one the original links. Library member order is
    # not the same in both images (LINK pulls members as symbols turn up),
    # so position does not help either.
    for i, (c, va, hits, names) in enumerate(pending):
        if len(hits) > 1:
            sel = [h for h in hits
                   if any(KNOWN.get(n) == h + off - c.offset for off, n, _ in names)]
            if len(sel) == 1:
                pending[i] = (c, va, sel, names)

    matched = []  # (recomp_va, orig_va, size)
    for c, va, hits, names in pending:
        obj = mod_name.get(c.module, "?")
        if not names:
            continue  # static-only contribution, nothing to annotate
        if len(hits) == 1:
            matched.append((va, hits[0], c.size))
            for off, name, sym in names:
                results.append((hits[0] + off - c.offset, name, sym))
        elif not hits:
            unmatched.append((obj, [n for _, n, _ in names], c.size))
        else:
            ambiguous.append((obj, [n for _, n, _ in names], c.size, " ".join(f"{h:#x}" for h in hits)))

    # Data: every base relocation inside a matched function pairs a recomp
    # address with the original one at the same position.
    addr_map = {}
    conflicts = set()
    for rva, ova, size in matched:
        i = bisect.bisect_left(rel_recomp, rva)
        while i < len(rel_recomp) and rel_recomp[i] < rva + size:
            r = rel_recomp[i]
            tr, to = recomp.u32(r), orig.u32(ova + (r - rva))
            if addr_map.setdefault(tr, to) != to:
                conflicts.add(tr)
            i += 1

    # Data symbols owned by library modules (section contributions tell owner).
    sec_va = {i: s[1] for i, s in enumerate(recomp.sections, start=1)}
    contrib = sorted((c.section, c.offset, c.size, c.module) for c in cv.sizerefs)
    def owner(section, offset):
        j = bisect.bisect_right(contrib, (section, offset, 1 << 32, 1 << 32)) - 1
        if j >= 0:
            s, o, sz, m = contrib[j]
            if s == section and o <= offset < o + max(sz, 1):
                return m
        return None

    # Uninitialised (communal) variables are allocated by the linker, whose
    # pseudo-module owns their contributions; accept those as well, as long
    # as a matched library function references them.
    linker_mods = {m.id for m in cv.modules if not m.lib and "linker" in (m.obj or "").lower()
                   or (m.obj or "").strip(' "') == ""}
    # A data contribution moves as a whole, so one referenced address inside
    # it gives the delta for every variable it holds (array elements too).
    contrib_delta = {}
    for tr, to in addr_map.items():
        if tr in conflicts:
            continue
        sec = next((i for i, s in enumerate(recomp.sections, start=1)
                    if s[1] <= tr < s[1] + max(s[2], 1)), None)
        if sec is None or sec == tsec:
            continue
        j = bisect.bisect_right(contrib, (sec, tr - sec_va[sec], 1 << 32, 1 << 32)) - 1
        if j < 0:
            continue
        s, o, sz, m = contrib[j]
        if s != sec or not (o <= tr - sec_va[sec] < o + max(sz, 1)):
            continue
        contrib_delta.setdefault((s, o), set()).add(to - tr)

    def orig_of(section, offset):
        tr = sec_va[section] + offset
        if tr in addr_map and tr not in conflicts:
            return addr_map[tr]
        j = bisect.bisect_right(contrib, (section, offset, 1 << 32, 1 << 32)) - 1
        if j >= 0:
            d = contrib_delta.get(contrib[j][:2], set())
            if len(d) == 1:
                return tr + next(iter(d))
        return None

    # Candidates: global data, static data (S_LDATA32, e.g. the pfn* caches
    # of crtmbox.c) and publics without debug info (assembler modules).
    # reccmp's symbol parser drops file-scope S_LDATA32 records, so read
    # them straight from cvdump.
    data_syms = [(g.section, g.offset, g.name) for g in cv.globals]
    raw = subprocess.run(Cvdump(a.recomp_pdb).symbols().cmd_line(),
                         capture_output=True, text=True, errors="replace").stdout
    for m in LDATA_RE.finditer(raw):
        data_syms.append((int(m["sec"], 16), int(m["off"], 16), m["name"]))
    seen = {(sec, off) for sec, off, _ in data_syms}
    # String literals (??_C@) and float constants (__real@) are matched by
    # reccmp by content.
    data_syms += [(p.section, p.offset, p.name) for p in cv.publics
                  if (p.section, p.offset) not in seen
                  and not p.name.startswith(("??_C@", "__real@"))]
    # ...except literals consisting only of NULs, which its string scan of the
    # original does not detect.
    nul_literals = {"??_C@_00A@?$AA@": '""', "??_C@_01A@?$AA?$AA@": '"\\x00"',
                    "??_C@_13A@?$AA?$AA?$AA?$AA@": 'L"\\x00"'}
    empty_strings = [p for p in cv.publics if p.name in nul_literals]

    variables = {}
    for sec, off, name in data_syms:
        if sec == tsec or sec not in sec_va:
            continue
        if owner(sec, off) not in lib_mods | linker_mods:
            continue
        ova = orig_of(sec, off)
        if ova is not None:
            variables.setdefault(ova, name)

    out = sys.stdout
    out.write("/*\n * Generated by tools/gen_crt_annotations.py - do not edit.\n")
    out.write(f" * {a.lib} functions located in the original by masked byte match,\n")
    out.write(" * library data located through the relocations of those functions.\n")
    out.write(f" * functions: {len(results)}, variables: {len(variables)}, "
              f"unmatched contributions: {len(unmatched)}, ambiguous: {len(ambiguous)}\n */\n")
    out.write("#ifndef LIB_ANNOTATIONS_ONLY\n#error annotation-only file, do not include\n#endif\n\n")
    for va, name, sym in sorted(results):
        opt = " SYMBOL" if sym and not name.startswith("?") else ""
        out.write(f"// LIBRARY: {a.target} 0x{va:x}{opt}\n// {name}\n\n")
    for va in sorted(variables):
        out.write(f"// GLOBAL: {a.target} 0x{va:x}\n// {variables[va]}\n\n")
    # reccmp does not detect the empty literal in the original by itself.
    for p in empty_strings:
        ova = orig_of(p.section, p.offset)
        if ova is not None:
            kind = "WIDECHAR" if nul_literals[p.name].startswith("L") else "STRING"
            out.write(f"// {kind}: {a.target} 0x{ova:x}\n// {nul_literals[p.name]}\n\n")
    for obj, names, size in unmatched:
        sys.stderr.write(f"unmatched: {obj} size {size:#x}: {' '.join(names)}\n")
    for obj, names, size, n in ambiguous:
        sys.stderr.write(f"ambiguous (hits {n}): {obj} size {size:#x}: {' '.join(names)}\n")
    sys.stderr.write(f"{len(results)} symbols matched, {len(unmatched)} unmatched, "
                     f"{len(ambiguous)} ambiguous contributions\n")


if __name__ == "__main__":
    main()
