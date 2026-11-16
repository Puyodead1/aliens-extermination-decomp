# Source mods

The `mods` branch holds changes to the game that are not part of the
original. `main` stays a matching build; on `mods`, reccmp reports the
changed functions as differences, which is expected.

Every change is marked with a `/* mod */` comment at the call site, and the
mod code itself lives in its own files (`src/modres.c`, `include/modres.h`),
linked after the original objects.

## Internal resolution (`src/modres.c`)

The original draws everything in a fixed 800x600 frame: the window or
fullscreen mode, the 3D viewport (`SetPerspective`, gs.c) and the 2D
coordinate space for the HUD, menus and movies (`SetOrtho`). The mod keeps
the 800x600 coordinate space, so all game logic and layout are unchanged,
but renders each frame into an off-screen buffer and scales that to the
window at the end of the frame.

- The buffer is **2880x2160** by default: 4K height at the game's 4:3 shape.
  The camera and HUD are built for 4:3, so 3840x2160 would only stretch the
  image. `-ires <height>` picks another height (width = height * 4/3);
  `-ires 600` renders at the original size.
- The window (`-win`) opens 4:3 at three quarters of the screen height and
  can be resized; fullscreen uses the desktop resolution instead of
  switching the display to 800x600. The image keeps its 4:3 shape, with
  black bars on the sides of a wider screen.
- Scaling down to the window starts from the mipmap level closest to the
  window size, so the last bilinear step is at most 2:1 and the extra
  pixels are averaged (supersampling) rather than skipped.
- Mouse positions are mapped from the window back to 800x600.

Things measured in screen pixels rather than in the 800x600 space are
scaled by `height / 600`, so they look the same size as before:

- Particle sizes. Blood, spray and the baked effects are point sprites
  whose size the vertex shaders (`pointSprite.vert`, `smoke.vert`) compute
  in pixels. The shaders are loaded from the game's `shaders` folder, so
  `ShaderReadFile` rewrites each `gl_PointSize = e;` to
  `gl_PointSize = ABH_PX * (e);` as it loads it.
- `gl_FragCoord` in the fragment shaders: the boss x-ray rectangle
  (`scanner.frag`, rectangle passed in 800x600 units) and the scanlines on
  the monitor sprites (`spriteMonitor.frag`). Reads are rewritten to give
  800x600 positions.
- Line widths and the stipple pattern of the beam lines (zg.c).

Requirements: OpenGL framebuffer objects with blitting
(`GL_EXT_framebuffer_object`, `GL_EXT_framebuffer_blit`), which every GPU
from the last fifteen years has. Without them the game stops with a message
at startup.

Not changed: textures, models and 2D images are the original files, so up
close they are as soft as before. What improves is everything computed per
pixel: polygon edges, distant detail, thin geometry, lighting.

Tested in `-win` through the attract loop and the demo. The fullscreen path,
the boss x-ray scanner and the monitor scanlines have not been checked on
screen yet.
