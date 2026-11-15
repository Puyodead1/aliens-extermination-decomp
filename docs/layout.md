# Image layout

`orig/abh.exe`, sha256 `036c8508…c301`. Base 0x400000.

| Range | Contents |
|---|---|
| 0x401005.. | incremental-link thunk table, 1538 `jmp` entries |
| ..0x497B70 | game code (objects in link order) |
| 0x497B70..0x4AE8C0+ | LIBCD.LIB objects (first/last annotated CRT function) |
| .rdata (0x51xxxx) | strings, float constants, CRT tables |
| .data / .bss | game and CRT globals, very large (win32.c bss at 0x68F95E4, CRT `__sbh_threshold` at 0x7166FEC) |

Use `python -I tools/layout.py orig/abh.exe` to list each function's
.rdata/.data references, and `--ilt` to list the thunk table.

## Finding object boundaries

The original object files are not known. Signals, from best to worst:

1. **.bss/.data usage**: each object's variables form one contiguous
   block, and its functions reference only that block (plus extern ones).
   win32.c: functions 0x4625B0..0x463670 ↔ bss 0x68F95E4..0x68FAA30.
2. **String literal blocks**: each object's literals are contiguous. Within
   a function the first-used literal gets the *highest* address. Blocks
   ascend across functions and objects, so literal order alone does not
   show where one object ends.
3. Function gaps don't help: /ZI pads every function the same way.
4. The ILT is hash-ordered and carries no layout information.

## Known objects

| Object | Functions | Data | Notes |
|---|---|---|---|
| win32.c | 0x4625B0..0x463670 | 0x68F95E4..0x68FAA30, g_pugBuf 0x68FDD80 | done |
| game.c (provisional) | 0x423C30, 0x423DA0 | options 0x7163F48..0x7163F58 | part of a large object using 0x7162000..0x7165000 |
| dongle.c | 0x45F490..0x45F7D0 | 0xA05750..0xA05878 | done; compiled **without /Gr** |
| gs.c | 0x45F800..0x46087D | 0x690F098..0x690FE80 | done; DebugPrintf, data files, gamma, GL/GLUT setup, `gs_init` |
| hid.c | 0x4608C0..0x462521 | bss 0x690DD80..0x690F098, .data 0x9E8F40..0x9E9008 | done; USB HID guns/I-O board, trigger-key thread, keyboard mapping, Scroll Lock service sequence |
| ballistic.c | 0x4636E0..0x4641A5 | none | done; launch velocities, intercept time; boundary from the literal at 0x5130B8 and pure float code |
| dongle library | 0x4AF5C0.. (after LIBCD) | 0xA0A8F8.. | prebuilt, optimised; stubbed in src/lib/dongle.c |
| main loop | 0x44AA60 | | `main` |
| player.c | 0x464230..0x464E3D | uses game block 0x7162430..0x7164840 | done; PLAYER records (0x394 bytes), join/continue, statistics. Boundary: the next functions work on actor records instead |
| pickup.c | 0x464E50..0x465E06 | float consts 0x5130F0..; 0x7163A10 (g_pickupSound, in game block) | done; power-up actors (types 0x200A9..0x200AC, 0x20141). 0x670E760 and 0x6910C90 are referenced but owned elsewhere |
| pug.c | 0x465E30..0x466A4B | bss 0x68BFC04, 0x68C95AC..0x68F95E0 | done; debug-link packet framing, ring buffer, command dispatch; the bss is interleaved with other objects' variables |
| queen.c | 0x466A70..0x46A65F | consts 0x5130F8..0x513280, .data 0x9E9030..0x9E97B8, bss 0x68BFB60..0x68BFBE8 | done; Alien Queen boss (main fight with ten stages and two warrior guards, plus a second chase/bite appearance). Unreferenced .data gaps at 0x9E940C (4 bytes) and 0x9E9668..0x9E96A8 (0x40 bytes) belong to unknown variables. 0x520EF8/0x520F08 (colours) and 0xA05728 are referenced but owned elsewhere |
| scene.c | 0x46B700..0x46BF48 | string 0x51328C, bss 0x6880B20 (data pointers), 0x688DB40 (2560 records of 0x50), 0x68BFB40 (count) | done; scene file loader and record lookups. The boundary with the script code after it is a guess: 0x46BF70.. shares no data with scene.c. 0x520E68 (colour) is referenced but owned elsewhere |
| script.c | 0x46BF70..0x46DBF4 | .data 0x9EA000..0x9EA690 (message texts as char arrays, 14 MESSAGE records), bss 0x6880A80..0x6880AF0 | done; .scr command interpreter, lockdowns, waits, mission messages. The texts are in .data (not .rdata), so they are arrays rather than literals; their order differs from the table order. Owned elsewhere: image table 0x9F06C0 and the one at 0x9EA690, float data 0x9E97B8..0x9EA000 |
| select.c | 0x46DC10..0x46ED7A | string 0x5133C4..0x5133E4, .data 0x9EA690..0x9EA9E0 (13 images, 4 level buttons) | done; level select screen. Its state (0x7163A14..0x7163A1C), the level mask 0x71638B8 and the frame counter 0x7162424 sit in the game block. The functions from 0x46EE20 (vertex skinning) start another object |
| skin.c | 0x46EE20..0x46F5CF | none | done; seam vertex copies, bone-weighted skin stream transform (matrices are 64-byte, influences 0x2C bytes), binormal rebuild. No data of its own; the next functions use the view matrix 0x71635BC |
| draw.c | 0x46F5F0..0x47013B | none of its own | done; skinned-actor draw callbacks (LOD mesh from BODY.meshes, extra mesh, shadow volume). Uses game-block variables 0x716345C, 0x71635A0, 0x71637D0 and the colour 0x520E28, all owned elsewhere. The boundary with skin.c is a guess (skin.c has no data; draw.c is the first user of the view matrix) |
| skins.c | 0x470190..0x473460 | .data 0x9EAA90..0x9EEEC8 (59 SKIN records), string 0x5133E4..0x51341C, bss in the game block (0x7163920, 0x716392C, 0x7163930) | skin table, per-level preload switch, staged texture/.mxs loading, attaching meshes to bodies, frustum test (ActorCulled), and three bone transforms (matrix product written out inline, with hit-flash glow, rigid with dominant-bone record). SkinPreload copies an early-return local (`group`) rather than switching twice; one case passes 0x2016D/0x2016F inconsistently in the original. The spawn object starts at 0x473470 |
| spawn.c | 0x473470..0x479858 | bss 0x66C46A8 (g_spawnNext), 0x670E74C..0x6880A64 (count, blank record g_spawnNone, file name, 2048 records, header word); strings 0x51341C.. | .spn load/save/sort, per-level file choice, SpawnActor (the per-type callback table, a 5-level switch on the actor type) and child spawns, player-count filter, SpawnUpdate, PUG editor commands, bone-attached parts, path/keyframe movers. Probably gameobj.c originally (assert string). 0x4798A0 starts a new object (sprite table 0x9EFC70) |
| sprite.c | 0x4798A0..0x479F9D | .data 0x9EFC70 (HUD atlas, texture 1), 0x9F17A0 (texture 0x46 atlas); also reads 0x9F06C0 (texture 0x379 atlas, owner unknown) | IMAGE drawing: plain, colored, scaled, mirrored, rotated+scaled through a 2D matrix. Atlas contents not reproduced yet (1-element placeholders) |
| tex.c | 0x479FE0..0x47BB45 | bss 0x609201C (texture memory), 0x619A6A0 (0x400 TEXTURE slots), 0x61B46A0 (0x2000 GL objects), 0x61C46A0 (unknown, address only), 0x66C46A0/4 (counts), 0xA058C4 (64x64 checkerboard); strings 0x5134xx | texture slots, TGA loading from file or memory (24/32 bit uncompressed only), texture units through glActiveTextureARB (pointer 0x6090BE0, set by the GL setup code at 0x491F17), tracking of GL textures and display lists made while the level pool is current. 0x479FE0 only returns &0x61C46A0 and is placed here by that address. 0x47BB80 starts a new object (player hint popups) |
| hud.c | 0x47BB80..0x47F0EA | .data 0x9F23D0..0x9F261F (hint and end-screen markup texts, radar sweep 0x9F249C, statistics backdrop IMAGE 0x9F25F0; 0x9F2514 is an unused demo-end text); bss 0x71637DC (radar heading history), 0xA0A590/4 | hint boxes, score popups, health/ammo/cursor panels, credit prompt, radar, the per-frame HudDraw, markup text (lower-case letters are colour/sound/layout codes) typing and measuring, GAME OVER, fade-out and the mission statistics screen. 0x47F2C0 starts a new object (0x94-byte records at 0x9F2620, SAT-COM TOWERS) |
| bossbar.c | 0x47F2C0..0x47FAA1 | .data 0x9F2620..0x9F286F (four BOSSBAR records: SAT-COM TOWERS, LOADER, POUGH, QUEEN) | boss health/armour bar with a trailing damage segment and hold timer, the volume bar, and one empty function (0x47FA80). 0x9F2870..0x9F295F is zeros of unknown owner. 0x47FAB0 starts the settings/audit object (vpAdj/Aud, table at 0x9F2960) |
| settings.c | 0x47FAB0..0x4818EF | .data 0x9F2960..0x9F9967 (239 SETTING records of 0x78 bytes: adjustments, audits, system counters, EEPROM values), 0x9F9968..0x9F9D67 (CRC-32 table); bss 0x6091A00 (ABH.ADJ header, with the dirty flag at +0x14), 0x6091B40 (formatter text), 0x6091C60 (values as written); game block 0x7162434, 0x7163A20..0x7163A40 | operator adjustments and bookkeeping: value formatters, get/set/add, per-game averages, the once-a-second clock audits, ABH.ADJ load/save (CRC-32 plus the C: volume serial; any mismatch restores the defaults), resets, per-player start/finish/statistics audits. 0x481840 is an empty function. 0x481910 starts the operator (service) menu object |
| menu.c | 0x481910..0x485EAB | .data 0x9FB4A0..0xA008AF (21 MENU pages of 0x370 bytes, 0xA00040 switch-test lines, 0xA004C0 gun-calibration steps, 0xA00800 colour bars, 0xA00850 key names); bss 0x609188C..0x60919FD; game block 0x716243C (INPUT_STATE g_input[4], 0x318 bytes each), 0x71633C0 (version text), 0x7163E44/0x7163F44 (menu message and its timer) | operator menu: pages of lines with a per-line handler (prev/next/select/draw/back), adjustments edited in place (volume and gamma applied live), audits, resets, sound tests, system info box, switch/gun/video/keyboard tests, two-gun calibration (four edges each, saved to the EEPROM settings), continue and game-time histograms. 0x9F9D68..0x9FB49F and 0xA008B0..0xA0197F are zeros nothing references. 0x485EF0 (a look-at matrix) starts the camera object |
| camera.c | 0x485EF0..0x489C95 | .data 0xA01980 (default up vector); bss 0x60914A0 (render camera), 0x6091520 (main), 0x60915A0 (start), 0x6091620 (free camera), 0x6091760..0x609188B (boss camera); game block 0x71633E8 (free-camera flag), 0x7163578 (seek frame), 0x71635FC..0x71637B8 (view/inverse matrices, focal lengths, screen centre, fov), 0x71638C0 (boss camera time) | cameras: look-at/view/cull/ground matrices, shake, path playback over CAMKEY keyframes with speed ramps, seek/stop/go, the boss close-up (slerp between two orientations, zoom and bounce), free camera move/rotate/zoom for debugging, per-level camera start (c01..c05.scn), screen/world projection. 0x60916A0..0x609175F is unreferenced. 0x489D00 starts the shader object |
| shader.c | 0x489D00..0x48E839 | bss 0x608AB60 (shader source buffer, 0x5000), 0x608FC6C, 0x608FCA0 (path), 0x609013C (abhshad.log), 0x6090160 (current program), 0x6090164 (22 SHADER records of 0x48 bytes), 0x6090794..0x60907B0 (cached vertex format, GL state bits and client-array flags), 0x6090C60 (info log, 0x800). The ARB entry points between 0x6089644 and 0x6091484 belong to the extension loader at 0x491E20 | GLSL programs: compile and link the 22 .vert/.frag pairs from C:\PC\ALIENS\SHADERS (info logs to abhshad.log), look up the gloss/light uniforms, and per draw set the cull/depth/blend/depth-write bits, client arrays, program (samplers tu0/tu1, tangent/binormal/extra attributes), vertex pointers for eight vertex formats and the three scene lights; mesh bind helpers for the clear-black pass. 0x48E83A..0x48EB4F is padding; 0x48EB50 (zg_powerup) starts the next object |
| zg.c | 0x48EB50..0x4930B7 | bss 0x608FB80 (rectangle quad, VTX3[4]), 0x608FC20 (clip triangle, VTX2[3]), 0x60907E0 (extension error text, 0x400), 0x60900C0 (billboard quad), 0x6090C00 (image quad), the 50 ARB entry points between 0x6089644 and 0x6091484; .data 0xA0A59C/0xA0A59E (line stipple patterns); game block 0x7163934, 0x7163F5C (clear colour) | drawing layer: zg_powerup (extensions, shaders, GL caches, projection defaults, clear colour, fog), model draw variants (plain, blinking, tinted, x-ray) and display-list compile/byte accounting, strip and line-strip mesh draws, permanent texture loads, screen-space rectangles (solid, gradient, faded, bordered), triangles, 2D/3D lines (stippled additive beams), textured quads with colour/z/matrix, health bar, billboards, rotated HUD images clipped against a line by recursive triangle splitting, and the HUD atlas blitter. |
| avi.c | 0x4930E0..0x493BFF | bss 0x6089080 (five 0xF4-byte movie slots), 0x6089640 (current movie); game block 0x71633BC (frame advanced) | movie playback through Video for Windows: open a stream and a 512x512 DrawDib target, decode the current frame into texture 0x383, close, powerup (texture set-up and the attract/gun/select/ending/credits movies unless -noavi), select/rewind, loop count, frame advance, and full-screen or letterboxed draw. 0x493C30 starts the zio (input) object |
| zio.c | 0x493C30..0x495E3F | bss 0x6071020 (input recording, 0x800 frames of 0x28 bytes), 0x6089038 (lamp bits), 0x6089040 (mouse), 0x6089070..0x608907C (debug key latches); game block 0x716242C (recording frame), 0x71633F4, 0x7163420, 0x7163450, 0x716357C | input: per-frame player update (gun or joystick, switches, edge and hold histories, aim from calibration), GLUT mouse and keyboard callbacks (debug spawn/camera keys, F-keys toggle debug flags), mouse latch, double-tap test, debug free camera on the third input slot, lamps and score digits, gun axis normalisation, and recording/playback of levelN.zio. 0x495E40 starts the memory pool object |
| pool.c | 0x495E40..0x49625F | .data 0xA019A8 (bank table); bss 0xA0A980 (PERM, 0x2400000), 0x3C71000 (HEAP, 0x800000), 0x4471020 (WAVE, 0x1C00000) | the three memory banks as stack allocators: align to 32, reset WAVE (and free its textures and GL lists), reset HEAP (and its textures), reset all, allocate, release back to an earlier top, bytes used. 0x496260 starts the zsys (main loop, loading screen) object |
| rocket.c | 0x46A660..0x46B54C | consts 0x513280..0x51328C | done; player homing rockets (type 0x2003D) on a cubic Bezier path, rocket-launcher pickup. 0x1B3 bytes of 0xCC padding follow before 0x46B700. The unit axes at 0x520F18..0x520F48 are referenced but owned elsewhere |

## Open questions

- Exact boundaries for most objects; they are settled one object at a time
  as its code gets decompiled.
- IDA misses some functions that are reached only through ILT thunks
  (e.g. FpuSetup at 0x462C50 had to be created by hand). Walk the ILT
  (`layout.py --ilt`) to get the full function list.
