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
  The stand-in DLL that LINK writes alongside is a by-product and goes in
  `build/hidstub/`. Left next to abh.exe, it would be loaded instead of
  the system HID.DLL, both by the game and by winmm's joystick code. Every
  `joyGetPosEx` would then fail with JOYERR_PARMS (165), and in `-win` mode
  the screen would show "GUN INPUT n ERROR 165", which the original never
  shows.
- **Dongle / HASP**: abh.exe *does* statically link a dongle library, placed
  after LIBCD at 0x4AF5C0. It is optimised release code: accessors over a
  record at 0xA0A8F8. Its reader (0x4AF7D0) tries two password pairs
  (0xA04BDC/0xA04BE4) through `hasp()` (0x4AF9D0): IsHasp (1) and
  HaspStatus (5) to find a key, then ReadBlock (50) for a 56-byte block
  whose strings it copies into the record: game (+0x01), version (+0x08),
  region (+0x0C) and three fields the game never uses. DongleGetNumber asks
  for the key ID (service 6); the game stores it and never uses it either.
  There is no challenge-response: a key that answers with the right bytes
  passes. The game's `dongle.c` checks game "ALIENS", version "1.0" and
  region US/JP, and repeats the check from a thread every 15 s. While it
  fails, the GLUT display callback (`Display`, zsys.c, 0x496E10) draws only
  the "Checking for Dongle" image (texture 0x37D, `g_dongleImages`) with
  the sound paused; without a key the original stays on that screen.
  `DongleRegionName()` picks the region (`RegionDetect`) and is shown in
  the menus (menu.c).
  The library cannot be obtained and is out of scope. `src/lib/dongle.c`
  stands in for the nine entry points the game calls and fills the record
  as if an Aliens key (region US) were attached. It is built into
  `build/dongle.lib` without /ZI so calls stay direct; LIBRARY annotations
  keep it out of the score. To run the original the same way,
  `tools/patch_dongle.py orig\abh.exe <out.exe> [US|JP]` writes a copy
  whose reader stores the same strings and whose key-ID query returns 0.
- **Sources**: the GLUT 3.7.6 and freealut 1.0.1 source archives are only for
  reference and are not needed to build (prebuilt import libs match). They
  are kept locally in `tools/dl/`, which is not checked in.
