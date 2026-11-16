# ABH decompilation

Matching decompilation of `abh.exe`, the December 2006 **debug build** of
*Aliens: Extermination* (Global VR arcade, PC hardware). This is an archival
and preservation project: the aim is C source that builds, with the original
compiler and libraries, into code identical function by function to the
original.

`abhRelease.exe` and `abhBrutal.exe` are HASP dongle-protected and out of
scope. abh.exe links and calls the dongle library too, but the library is
not decompiled; it is replaced by a stand-in that answers as an Aliens key
would (see docs/libraries.md).

## Status

| Object | Functions | Match |
|---|---|---|
| win32.c (0x4625B0..0x463670) | 18 | 100 % |
| ai.c (0x404C20..0x40792F) | 50 | 100 % (ActorTurnTo: effective match, one register differs) |
| apc.c (0x407930..0x407F7F) | 4 | 100 % |
| bursty.c (0x407F80..0x409CDF) | 15 | 100 % |
| ctower.c (0x409CE0..0x40CCDF) | 24 | 100 % |
| dburster.c (0x40CCE0..0x40D6DF) | 9 | 100 % |
| dragon.c (0x40D6E0..0x41068F) | 33 | 100 % |
| egg.c (0x410690..0x41152F) | 9 | 100 % |
| gunbase.c (0x411530..0x4128BF) | 13 | 100 % |
| guntri.c (0x4128C0..0x41332F) | 6 | 100 % |
| hose.c (0x413330..0x41360F) | 4 | 100 % |
| huggy.c (0x413610..0x415B5F) | 16 | 100 % |
| jarhead.c (0x415B60..0x416C6F) | 10 | 100 % |
| playerctl.c (0x416C70..0x4192EF) | 20 | 100 % |
| rover.c (0x4192F0..0x41A69F) | 12 | 100 % |
| slug.c (0x41A6A0..0x41C4BF) | 14 | 100 % |
| synth.c (0x41C4C0..0x41E88F) | 20 | 100 % |
| synthload.c (0x41E890..0x41EBFF) | 6 | 100 % |
| utility_light.c (0x41EC00..0x41EF2F) | 5 | 100 % |
| victim.c (0x41EF30..0x41F9EF) | 9 | 100 % |
| warrior.c (0x41F9F0..0x42310F) | 22 | 100 % |
| game.c (0x423110..0x42746F) | 55 | 100 % |
| collide.c (0x427470..0x42AC5F) | 31 | 100 % |
| chunk.c (0x42AC60..0x42CF7F) | 25 | 100 % |
| debug.c (0x42CF80..0x4303CF) | 34 | 100 % |
| text.c (0x4303D0..0x4312AF) | 11 | 100 % |
| effects.c (0x4312B0..0x431CFF) | 17 | 100 % |
| blood.c (0x431D00..0x43284F) | 8 | 100 % |
| trail.c (0x432850..0x432DFF) | 7 | 100 % |
| blast.c (0x432E00..0x43379F) | 5 | 100 % |
| firering.c (0x4337A0..0x433FAF) | 5 | 100 % |
| flame.c (0x433FB0..0x43540F) | 11 | 100 % |
| piece.c (0x435410..0x435EDF) | 10 | 100 % |
| shard.c (0x435EE0..0x4368DF) | 5 | 100 % |
| muzzle.c (0x4368E0..0x436E0F) | 5 | 100 % |
| pfx.c (0x436E10..0x4378EF) | 11 | 100 % |
| spray.c (0x4378F0..0x43822F) | 8 | 100 % |
| hitfx.c (0x438230..0x43875F) | 4 | 100 % |
| tv.c (0x438760..0x43943F) | 10 | 100 % |
| gameobj.c (0x439440..0x43CC4F) | 48 | 100 % |
| gun.c (0x43CC50..0x43DEDF) | 13 | 100 % |
| hier.c (0x43DEE0..0x43EFCF) | 14 | 100 % |
| hiscore.c (0x43EFD0..0x440F3F) | 19 | 100 % |
| special.c (0x440F40..0x443DAF) | 22 | 100 % |
| light.c (0x443DB0..0x446CEF) | 34 | 100 % |
| mdlload.c (0x446CF0..0x44744F) | 3 | 100 % |
| loader.c (0x447450..0x44AA5F) | 41 | 100 % |
| main.c (0x44AA60..0x44ADFF) | 5 | 100 % |
| math3d.c (0x44AE00..0x45037F) | 76 | 100 % |
| model.c (0x450380..0x45280F) | 13 | 100 % |
| prop.c (0x452810..0x45D3BF) | 52 | 100 % |
| audio.c (0x45D3C0..0x45F48F) | 29 | 100 % |
| dongle.c (0x45F490..0x45F7D0) | 6 | 100 % |
| gs.c (0x45F800..0x46087D) | 17 + 2 glut.h wrappers | 100 % |
| hid.c (0x4608C0..0x462521) | 23 | 100 % |
| ballistic.c (0x4636E0..0x4641A5) | 7 | 100 % |
| player.c (0x464230..0x464E3D) | 17 | 100 % |
| pickup.c (0x464E50..0x465E06) | 11 | 100 % |
| pug.c (0x465E30..0x466A4B) | 7 | 100 % |
| queen.c (0x466A70..0x46A65F) | 54 | 100 % |
| rocket.c (0x46A660..0x46B54C) | 11 | 100 % |
| scene.c (0x46B700..0x46BF48) | 12 | 100 % |
| script.c (0x46BF70..0x46DBF4) | 23 | 100 % |
| select.c (0x46DC10..0x46ED7A) | 6 | 100 % |
| skin.c (0x46EE20..0x46F5CF) | 6 | 100 % |
| draw.c (0x46F5F0..0x47013B) | 7 | 100 % |
| skins.c (0x470190..0x473460) | 14 | 100 % |
| spawn.c (0x473470..0x479858) | 53 | 100 % |
| sprite.c (0x4798A0..0x479F9D) | 7 | 100 % |
| tex.c (0x479FE0..0x47BB45) | 23 | 100 % |
| hud.c (0x47BB80..0x47F0EA) | 19 | 100 % |
| bossbar.c (0x47F2C0..0x47FAA1) | 5 | 100 % |
| settings.c (0x47FAB0..0x4818EF) | 42 | 100 % |
| menu.c (0x481910..0x485EAB) | 46 | 100 % |
| camera.c (0x485EF0..0x489C95) | 54 | 100 % |
| shader.c (0x489D00..0x48E839) | 25 | 100 % |
| zg.c (0x48EB50..0x4930B7) | 39 | 100 % |
| avi.c (0x4930E0..0x493BFF) | 9 | 100 % |
| zio.c (0x493C30..0x495E3F) | 24 | 100 % |
| pool.c (0x495E40..0x49625F) | 7 | 100 % |
| zsys.c (0x496260..0x4979A8) | 14 | 100 % |
| C runtime (LIBCD.LIB, VC6 SP6) | 397 annotated | byte-identical, not compared |

The game's own code (0x404C20..0x497B6F, after the incremental-link thunk
table) has 1,538 functions, one per thunk, and all of them are matched:
every one is byte-identical except ActorTurnTo (ai.c), where one register
choice differs. The C runtime and the other libraries are linked as in
the original (see docs/libraries.md).

The initialised data matches as well. `reccmp-datacmp` reports all of the
game's 2,073 annotated variables as matching: the tables, atlases and texts,
and the 3.9 MB of baked particle effects that `tools/gen_pfx.py` generates
into `src/pfxdata.h`. It flags only three menus, whose `arg` fields hold
small integers in a pointer slot (reccmp flags these even though the values
are equal), and four C runtime variables. Every non-zero byte of the game's
.data lies inside an annotated variable.

## Building

```
powershell -ExecutionPolicy Bypass -File tools\setup.ps1
copy <game dir>\abh.exe orig\abh.exe
mingw32-make compare
```

`tools/setup.ps1` fetches the VC6 SP6 compiler, the VC98 headers/libraries,
reccmp (pinned + three patches) and a Python venv. Third-party SDK files the
game links against are checked in under `3rdparty/`.

`mingw32-make compare` builds `build/abh.exe` and runs reccmp with
`--nolib`, so only our own code is scored. To compare the data, run
`..\tools\venv\Scripts\reccmp-datacmp.exe --target ABH` from `build`. For one
function's diff:

```
cd build
..\tools\venv\Scripts\reccmp-reccmp.exe --target ABH --verbose 0x462d50
```

## Running

The game reads everything from the fixed path `C:\PC\ALIENS` (`DATA`,
`AUDIO`, `shaders`); link it to the game files, e.g.
`mklink /J C:\PC\ALIENS <game dir>`. Put `glut32.dll`, `OpenAL32.dll`,
`alut.dll` and `wrap_oal.dll` (from the game's `DATA`) next to the exe. The
movies are DivX 5; without a DivX decoder pass `-noavi`. The game writes
`DATA\ABH.ADJ` (adjustments) on first run.

`build/abh.exe` runs without a key. To compare with the original, write a
key-less copy of it with `tools/patch_dongle.py` (docs/libraries.md).

## Layout

| Path | Contents |
|---|---|
| `src/*.c` | one file per original object, `src/objects.mk` gives link order |
| `src/lib/libcd.h` | generated CRT annotations, never compiled |
| `include/abh.h` | shared prototypes and structures |
| `3rdparty/` | GLUT, freealut, OpenAL, HID headers/libs |
| `tools/` | setup script, helper scripts (`disasm.py`, `dumpdata.py`, `gen_pfx.py`, `layout.py`, `patch_dongle.py`), reccmp patches |
| `docs/` | findings and conventions |

## Documentation

- [docs/toolchain.md](docs/toolchain.md): compiler, flags and the evidence for them
- [docs/libraries.md](docs/libraries.md): every linked library, its version and how it was identified
- [docs/conventions.md](docs/conventions.md): how to write matching code, annotations and naming
- [docs/layout.md](docs/layout.md): image layout, object boundaries, open questions
- [docs/mods.md](docs/mods.md): source mods on the `mods` branch (not matching), such as rendering at 4K

## License

The project's own work is under the MIT license ([LICENSE](LICENSE)). The
game itself is not included and is not covered. Files under `3rdparty/` keep
their own licenses.
