# Toolchain

| Tool | Version | Source |
|---|---|---|
| CL.EXE | 12.00.8804 | OmniBlade `msvc6.6.tar.gz` (VC6 SP6) |
| C1/C1XX/C2 | 12.00.9782 | same |
| LINK.EXE / LIB.EXE | 6.00.8447 | same |
| Headers, LIBCD.LIB, Win32 import libs | VC98 (SP6 CRT) | github.com/itsmattkc/MSVC600 |

The PE header gives linker 6.0. The CRT code in the original is
byte-identical to VC6 SP6 `LIBCD.LIB` (all 250 linked functions match after
masking addresses, see `tools/gen_crt_annotations.py`), which confirms SP6.

## Flags

```
cl -Gr -MLd -W3 -Gm -ZI -Od -GZ -DWIN32 -D_DEBUG -D_WINDOWS -D_MBCS
link -subsystem:windows -incremental:yes -debug -machine:I386
```

| Flag | Evidence |
|---|---|
| `-Od` | no optimisation anywhere; every local lives on the stack |
| `-ZI` | 0x40-byte extra frame with `0xCCCCCCCC` fill, hot-patch padding between functions |
| `-GZ` | `__chkesp` after calls through `__imp_` pointers; stack fill |
| `-Gr` | game functions take their first two integer args in ECX/EDX; variadics and `main` are cdecl |
| `-MLd` | single-threaded debug static CRT (LIBCD) is linked |
| `-incremental:yes` | 1538-entry jump-thunk table (ILT) at 0x401005 |
| `-debug` | implies `/OPT:NOREF`, so library objects are linked whole |
| `-W3 -Gm`, defines | VC6 AppWizard Win32 Debug defaults (no binary evidence either way) |

### Per-object exceptions

Not every object used the same settings. A /Gr function saves ECX around
the stack fill (`push ecx` … `rep stosd` … `pop ecx`) even when it has no
parameters. Without /Gr that pair is missing. Objects built without /Gr are
listed in `NOGR_OBJECTS` in `src/objects.mk` (so far: dongle.c). Their
prototypes in `abh.h` carry an explicit `__cdecl`.

## Codegen notes (VC6, /Od)

- Fastcall register parameters are spilled first (ECX to `[ebp-4]`, EDX to
  `[ebp-8]`). The first declared local comes next and later ones go down.
- Arguments are evaluated right to left, register ones included. So the
  point where a call site loads EDX gives that parameter's position among
  the stack (float) arguments: `mov edx, cb` before all the pushes means
  the pointer is the *last* parameter (`f(a, float, float, cb)`), and
  EDX loaded between two pushes puts it between those two floats.
- A register argument that has to survive a call made while evaluating
  another argument is kept in ESI: `SoundPlay3D(Unk4977F0(n) + 0xE0, -1, ...)`
  gives `or esi,-1` before the inner call and `mov edx,esi` after it.
- A float assigned in one statement and used first in the next stays on
  the FPU stack: `x = a + a; x = x / b;` gives `fst x` / `fdiv b`, not
  `fstp`/`fld`. `x * 2` compiles to `fadd st, st`. `0.5f` is a dword
  constant, `0.5` a qword one, so the constant size shows the literal type.
- Temporaries the compiler spills around a call inside an FPU expression
  are 8-byte slots below the declared locals.
- Switch temporaries take the lowest slots, after all declared locals.
- Unused locals still get a slot, so their declaration order matters.
- `c += x` on a `char` adds bytes (`mov al,c; add al,x`); `c = c + x`
  widens both to int first (`and 0FFh`, `movzx`/`xor`+`mov`).
- `return (a & b) != 0;` compiles to `neg/sbb/neg`; the
  `test; jz; mov eax,1; jmp; xor eax,eax` form is `if (a & b) return 1; return 0;`.
- The last `break` of a `switch` emits no `jmp`.
- `switch` case bodies are emitted in source order, so the order of the
  bodies in the binary gives the order of the `case` labels.
- A `for` loop puts its increment right after the init, behind a `jmp`
  over it to the test. A loop whose step sits at the bottom of the body
  (`init; while (c) { ...; step; }`) has no such `jmp`.
- An `(unsigned char)` cast passed to an `unsigned short` parameter gives
  `xor dx,dx; mov dl,al` (and warning C4761).
- `x = (double)a; x = x / b;` emits `fstp`/`fld`; `fst` means the value
  stayed on the FPU stack, i.e. a single expression.
- Only calls through `__imp_` pointers (DECLSPEC_IMPORT) get a `__chkesp`
  check. Whether a header uses DECLSPEC_IMPORT therefore shows in the code:
  win32.c needs `winsock2.h`, because `winsock.h` gives plain thunk calls.
  HID functions are declared without DECLSPEC_IMPORT.
- VC98 `stdlib.h` declares `exit()` `__declspec(noreturn)`. Then VC6 drops
  the `add esp,4` after the call and any code after it. Where the original
  keeps them (gs.c `GsShutdown`), stdlib.h was not included. A full
  `windows.h` includes it through `rpcndr.h`, so such files use
  `WIN32_LEAN_AND_MEAN`; glut.h then declares `exit()` without noreturn.
- `static` functions defined in headers (glut.h's `glutInit_ATEXIT_HACK`,
  `glutCreateWindow_ATEXIT_HACK`) are emitted only when referenced, placed
  right after the function that references them (one case so far). They are annotated
  `LIBRARY` in the file that uses them.

## reccmp

Pinned to isledecomp/reccmp `a0f494c` with three patches:

- `tools/patches/reccmp-empty-string.patch`. Without it reccmp never
  matches the literal `""`, because the match routine skips empty text.
- `tools/patches/reccmp-ilt-thunks.patch`. VC6 puts int3 padding before the
  incremental-link table at the start of .text, and reccmp's thunk scan stopped
  at the first byte, so it found no thunks in either image. Calls and pushes
  still compared (both become placeholders), but a function pointer compared
  with `cmp` is only replaced when it has a name, so `if (fn == MenuGamma)`
  showed as a mismatch.
- `tools/patches/reccmp-reloc-immediates.patch`. Both images have a
  relocation table, so every address in an immediate operand is relocated.
  Without the patch reccmp also treated any immediate that fell inside a known
  variable as its address, so once the 72 MB memory banks existed, colours
  such as 0xAAAAAA and sizes such as 0x2400000 became `g_permMem[...]` on
  whichever side had the symbol there. With it, a non-relocated immediate is
  compared as a number (also in `cmp`).

reccmp already handles VC6 PDBs. The MSVC 6 limitations met so far are all
in library code, which `--nolib` excludes from the score:

- `strchr` falls through into `___from_strstr_to_strchr`. reccmp sizes the
  original by the next annotation, so it shows 4.55 %.
- The jump tables inside `memcpy`/`memmove` have the same label names in two
  objects and stay unnamed.
- The libm wrappers (`atan2`, `fmod`, ...) are identical 0x14-byte stubs
  apart from a table address, so the byte match in
  `tools/gen_crt_annotations.py` cannot place them. Such cases go in its
  `KNOWN` table with the evidence. Library members are not linked in the same
  order in both images, so position does not settle it either.
- Literals made only of NULs (`"\0"`, `L"\0"`) are not found by its string
  scan. `""` and `"\x00"` work through STRING annotations; `L"\x00"` doesn't yet.
