# Libraries

Import directory order of the original: KERNEL32 USER32 GDI32 ADVAPI32
WS2_32 OpenAL32 alut WINMM OPENGL32 GLU32 glut32 HID SETUPAPI AVIFIL32
MSVFW32. The link line in the Makefile reproduces it.

Import libraries were identified by their **hint** values. The original's
import table stores the hint each import lib recorded for every name, and
those hints differ between library versions.

| Library | Version | How identified | In repo |
|---|---|---|---|
| LIBCD.LIB | VC6 SP6 | all linked CRT functions byte-identical | from MSVC600 |
| Win32 import libs | VC98 | hints match (SETUPAPI included) | from MSVC600 |
| glut32.lib | GLUT 3.7.6 (Nate Robins, Nov 2001) | hints match | `3rdparty/glut` |
| alut.lib | freealut 1.0.1 | shipped alut.dll is byte-identical to the 1.0.1 release; hints match | `3rdparty/freealut` |
| OpenAL32.lib | Creative OpenAL 1.1 Core SDK | its extra exports `EAXGet`/`EAXSet` explain hints that are +2 against other OpenAL libs | `3rdparty/openal` |
| hid.lib | Windows DDK (XP export list) | hints match; generated from `3rdparty/ddk/lib/hid.def` | `.def` + stand-in source |
| ws2_32.lib | VC98 | imported by ordinal (inet_ntoa = 12) | from MSVC600 |

## Notes

- **OpenAL**: `3rdparty/openal` holds `al.h`, `alc.h` and `OpenAL32.lib`
  copied unchanged from the Creative OpenAL 1.1 Core SDK (installer
  `OpenAL11CoreSDK`, 3.05) that the project owner supplied. Other
  OpenAL 1.1 libs (2009 SDK, source builds) give the wrong hints.
- **HID**: the DDK headers cannot be redistributed. `3rdparty/ddk/include`
  has minimal re-creations (`hidsdi.h`, `hidpi.h`, `hidusage.h`) with only
  what the game uses: HidD_GetAttributes, HidD_GetHidGuid,
  HidD_GetPreparsedData, HidD_FreePreparsedData, HidP_GetCaps. Struct
  layouts follow the DDK (`HIDP_CAPS` 64 bytes, `HIDD_ATTRIBUTES` 12 bytes).
  `build/hid.lib` is generated at build time: `LINK -dll` over
  `hid_exports.c` (empty stdcall stand-ins) with the undecorated `hid.def`.
  This gives "undecorate" import entries, so abh.exe imports
  `HidD_GetAttributes`, not `HidD_GetAttributes@8`. `LIB -def` with
  decorated names produces the same hints but keeps the `@N` in the import
  name, and the exe would then fail to load (HID.DLL exports plain names).
  reccmp shows that difference as a call-target mismatch.
- **Dongle / HASP**: abh.exe *does* statically link a dongle library, placed
  after LIBCD at 0x4AF5C0. It is optimised release code: accessors over a
  record that `hasp()` (0x4AF9D0, services 1/5/50) reads from a HASP4 key.
  The game's `dongle.c` checks game "ALIENS", version "1.0" and region
  US/JP, and repeats the check from a thread every 15 s. The result is used:
  the GLUT display callback (`Display`, zsys.c, 0x496E10) calls`
  `DongleIsValid()` every frame; while it fails, the frame is only a
  full-screen "no dongle" image (texture 0x37D, `g_dongleImages`) with the
  sound paused, and nothing is updated. Whether this build really runs
  without a key, and if so why, depends on the library's `hasp()`, which is
  out of scope. `DongleRegionName()` picks the region (`RegionDetect`) and
  is shown in the menus (menu.c).
  The library cannot be obtained and is out of scope. `src/lib/dongle.c`
  provides empty stand-ins for the nine entry points the game calls, built
  into `build/dongle.lib` without /ZI so calls stay direct. LIBRARY
  annotations keep them out of the score.
- **Sources**: the GLUT 3.7.6 and freealut 1.0.1 source archives are only for
  reference and are not needed to build (prebuilt import libs match). They
  are kept locally in `tools/dl/`, which is not checked in.
