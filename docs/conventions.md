# Conventions

## Files

- One `src/<name>.c` per original object file. Names are ours; the original
  file names are unknown (paths in strings point to `c:\PC\ALIENS\...`).
- `src/objects.mk` lists objects in original address order.
- A file header comment records the object's original ranges (functions,
  .data/.bss, .rdata strings).
- Functions inside a file are in original address order.

## Annotations (reccmp)

```c
// FUNCTION: ABH 0x462d50        matched function, must be 100 %
// GLOBAL: ABH 0x68fa4a0         followed by the variable definition
// LIBRARY: ABH 0x4984c0 SYMBOL  generated, src/lib/libcd.h only
```

Calls through the incremental-link thunks resolve to the annotated callee.
(While the work was in progress, unmatched callees were `// STUB:`-annotated
placeholders in src/stubs.c; all are gone now.) Data references
compare by name: an unannotated variable shows as `<OFFSETn>`.

## CRT annotations

`src/lib/libcd.h` is generated. Regenerate it after code starts using new
CRT functions:

```
mingw32-make
tools\venv\Scripts\python.exe -I tools\gen_crt_annotations.py build\abh.exe build\abh.pdb orig\abh.exe > src\lib\libcd.h
```

The generator finds each LIBCD object of the rebuild in the original by a
byte match with relocations and rel32 operands masked. It resolves
duplicates through the per-object offset and through paired call targets.
It then maps library data through the relocations of the matched code.

## Writing matching code

- Everything is `__fastcall` (/Gr). Variadics need an explicit `__cdecl`
  (C4096); `main` is always cdecl. Win32 callbacks use `WINAPI`.
- Declare locals in the order of their stack slots, from `[ebp-4]` downwards,
  including unused ones.
- Pick the header the original used: DECLSPEC_IMPORT or not shows as a
  `call [__imp_x]` + `__chkesp` versus a thunk call (see toolchain.md).
- Inline asm is used where the original has it (FPU control word).
- Names are descriptive guesses (`PugThread`, `JoyUpdate`). Rename freely
  when better evidence appears, and keep `include/abh.h` in sync.
