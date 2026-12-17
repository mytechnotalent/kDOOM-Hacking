# Chapter 35 - The Complete Game

> **Before you start:** [Chapter 34 - main.c](chapter-34-main-c.md)
>
> **Goal:** build the finished kDOOM from a clean folder, run it, check every feature in the game, play your own a map editor map with OTEX, and see the whole architecture at once.
>
> **Files:** no new code. This chapter uses `Makefile`, `kdoom.cfg`, `res/kdoom.rc` and all of `src/` as written in Chapters 1-34.

## What you'll build

Nothing new: every line of kDOOM is now written. In this chapter you build it from
scratch exactly as a new reader would, watch it start, and walk through a checklist that
tests every feature you wrote. Then you play a level of your own, and finally step back
and look at how the 25 source files fit together.

The finished source is 9704 lines:

| Header | Lines | Source | Lines |
|--------|-------|--------|-------|
| `wad.h` | 130 | `wad.c` | 155 |
| `gfx.h` | 146 | `gfx.c` | 539 |
| `map.h` | 227 | `map.c` | 291 |
| `info.h` | 110 | `info.c` | 181 |
| `mobj.h` | 173 | `mobj.c` | 893 |
| `player.h` | 134 | `player.c` | 709 |
| `spec.h` | 88 | `spec.c` | 1354 |
| `sound.h` | 69 | `sound.c` | 132 |
| `render.h` | 187 | `render.c` | 2665 |
| `automap.h` | 57 | `automap.c` | 157 |
| `hud.h` | 68 | `hud.c` | 238 |
| `game.h` | 85 | `game.c` | 181 |
| | | `main.c` | 735 |

## New idea: a clean build

A **clean build** compiles everything from source, with no leftovers from earlier
builds. It proves that the source and the `Makefile` alone are enough to make the game.
If something only works because of an old `kdoom.exe` or `kdoom.res` lying around, a
clean build finds out.

The Makefile has a `clean` target for this (Chapter 1):

```make
# Clean target
clean:
	$(CLEAN)
```

On Windows `CLEAN` is `if exist $(BIN) del /Q $(BIN) & if exist $(RES) del /Q $(RES)`,
run by `cmd.exe`: delete `kdoom.exe` and `kdoom.res` if they exist.

## Build from clean

Open PowerShell in the project folder (Preamble 3) and run the two commands. This is the
real output on the machine this book was checked on (GCC 16.1.0 from WinLibs, GNU Make
4.4.1):

```sh
make clean
```

```
if exist kdoom.exe del /Q kdoom.exe & if exist kdoom.res del /Q kdoom.res
```

```sh
make
```

```
windres res/kdoom.rc -O coff -o kdoom.res
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c kdoom.res -o kdoom.exe -Lvendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

Read it line by line:

1. `make` wants `kdoom.exe`, which depends on every `.c`, every `.h` and `kdoom.res`.
   `kdoom.res` does not exist, so its rule runs first: `windres` compiles
   `res/kdoom.rc` (the `GLFW_ICON` icon) into a COFF object file.
2. Then one `gcc` command compiles all 13 `.c` files and links them with `kdoom.res`
   and raylib. `$(wildcard src/*.c)` lists the files in alphabetical order. On
   Linux/macOS the Makefile uses `pkg-config` for raylib and passes `-pthread` for
   the renderer's column worker threads and the gfx cache mutex.
3. There is **no warning**. With `-Wall -Wextra -Wpedantic` GCC reports anything
   suspicious, and the code is written to produce none.

The whole build took 2.75 seconds. The result:

| File | Size in bytes |
|------|---------------|
| `kdoom.exe` | 1695232 |
| `kdoom.res` | 19306 |

Your sizes can differ slightly with another GCC version.

### If the build fails

| Message | Cause | Fix |
|---------|-------|-----|
| `make: command not found` / `'make' is not recognized` | Make is not installed or not on `PATH` | Preamble 0; WinLibs also has `mingw32-make` |
| `windres: command not found` | MinGW's `bin` folder is not on `PATH` | Preamble 0 |
| `raylib.h: No such file or directory` | `vendor/raylib-5.5_win64_mingw-w64/` is missing | Chapter 1 |
| `undefined reference to ...` | a function was declared but its `.c` file is missing or misspelled | compare with the chapter that wrote it |
| any `warning:` | a typo that still compiles | compare the line with the book's listing |

Appendix 10 lists more.

## Run it

`make run` builds if needed and then runs `kdoom.exe -iwad wad/doom1.wad -warp 1 1`
(the `run` target, Chapter 1). To capture what it prints and close it automatically
after 8 seconds, this book ran it from Git Bash with `timeout`:

```sh
timeout 8 make run
```

The real output:

```
kdoom.exe -iwad wad/doom1.wad -warp 1 1
INFO: Initializing raylib 5.5
INFO: Platform backend: DESKTOP (GLFW)
INFO: Supported raylib modules:
INFO:     > rcore:..... loaded (mandatory)
INFO:     > rlgl:...... loaded (mandatory)
INFO:     > rshapes:... loaded (optional)
INFO:     > rtextures:. loaded (optional)
INFO:     > rtext:..... loaded (optional)
INFO:     > rmodels:... loaded (optional)
INFO:     > raudio:.... loaded (optional)
INFO: DISPLAY: Trying to enable VSYNC
INFO: DISPLAY: Device initialized successfully
INFO:     > Display size: 3456 x 2160
INFO:     > Screen size:  1280 x 960
INFO:     > Render size:  2304 x 1728
INFO:     > Viewport offsets: 0, 0
INFO: GLAD: OpenGL extensions loaded successfully
INFO: GL: Supported extensions count: 247
INFO: GL: OpenGL device information:
INFO:     > Vendor:   Intel
INFO:     > Renderer: Intel(R) Iris(R) Xe Graphics
INFO:     > Version:  3.3.0 - Build 32.0.101.7088
INFO:     > GLSL:     3.30 - Build 32.0.101.7088
INFO: GL: VAO extension detected, VAO functions loaded successfully
INFO: GL: NPOT textures extension detected, full NPOT textures supported
INFO: GL: DXT compressed textures supported
INFO: GL: ETC2/EAC compressed textures supported
INFO: PLATFORM: DESKTOP (GLFW - Win32): Initialized successfully
INFO: TEXTURE: [ID 1] Texture loaded successfully (1x1 | R8G8B8A8 | 1 mipmaps)
INFO: TEXTURE: [ID 1] Default texture loaded successfully
INFO: SHADER: [ID 1] Vertex shader compiled successfully
INFO: SHADER: [ID 2] Fragment shader compiled successfully
INFO: SHADER: [ID 3] Program shader loaded successfully
INFO: SHADER: [ID 3] Default shader loaded successfully
INFO: RLGL: Render batch vertex buffers loaded successfully in RAM (CPU)
INFO: RLGL: Render batch vertex buffers loaded successfully in VRAM (GPU)
INFO: RLGL: Default OpenGL state initialized successfully
INFO: TEXTURE: [ID 2] Texture loaded successfully (128x128 | GRAY_ALPHA | 1 mipmaps)
INFO: FONT: Default font loaded successfully (224 glyphs)
INFO: SYSTEM: Working Directory: C:\Users\Kevin\Desktop\kDOOM
INFO: AUDIO: Device initialized successfully
INFO:     > Backend:       miniaudio | WASAPI
INFO:     > Format:        32-bit IEEE Floating Point -> 32-bit IEEE Floating Point
INFO:     > Channels:      2 -> 2
INFO:     > Sample rate:   48000 -> 48000
INFO:     > Periods size:  1440
INFO: SHADER: [ID 5] Fragment shader compiled successfully
INFO: SHADER: [ID 6] Program shader loaded successfully
INFO: TEXTURE: [ID 3] Texture loaded successfully (1280x800 | R8G8B8A8 | 1 mipmaps)
make: *** [Makefile:67: run] Error 143
```

Match the lines to the code:

| Output | Printed by |
|--------|------------|
| `kdoom.exe -iwad wad/doom1.wad -warp 1 1` | Make, echoing the `run` recipe |
| `Initializing raylib 5.5` ... `Supported raylib modules` | `InitWindow` `[rcore.c:606-652]` |
| `DISPLAY: Trying to enable VSYNC` | `FLAG_VSYNC_HINT` from `open_window` (Chapter 34) |
| `Screen size: 1280 x 960` | `width` and `height` from `kdoom.cfg` |
| `SHADER: [ID 5/6] ...` | `LoadShaderFromMemory` of the GPU post-processing shader in `open_window` |
| `SYSTEM: Working Directory` | the last line of `InitWindow` `[rcore.c:718]` |
| `AUDIO: Device initialized successfully` | `sound_init` -> `InitAudioDevice` (Chapter 25) |
| `TEXTURE: [ID 3] ... (1280x800 \| R8G8B8A8 ...)` | `LoadTextureFromImage` of the RGBA render target in `open_window` |
| `Error 143` | Make reporting that the program it ran was stopped: `timeout` ended the run after 8 seconds. 143 is 128 + 15, the usual status of a program ended by signal 15 (`SIGTERM`). |

The display, GPU and folder lines describe your own computer and will differ. There is
no `kdoom:` error line, so the IWAD loaded, the graphics were set up and E1M1 started.
Played normally, the game ends when you press **Esc**, and raylib then prints its
shutdown lines, ending with `Window closed successfully` (`CloseWindow`, Chapter 34).

The two error paths are worth seeing once too (they exit before any window opens):

```sh
./kdoom.exe -iwad nothere.wad
```

```
kdoom: no IWAD found, put doom.wad or doom1.wad in wad/
```

```sh
./kdoom.exe -warp 2 1
```

```
kdoom: cannot load the map
```

Both return exit status 1 (`return 1` in `main`). The second fails because the
shareware `doom1.wad` only has E1M1 to E1M9.

## The feature checklist

Play E1M1 (`make run`) and tick off each line. The "Chapter" column says where the code
is, so if something fails you know where to look.

### Startup and settings

| # | Feature | How to test | Expected | Chapter |
|---|---------|-------------|----------|---------|
| 1 | IWAD search | run `kdoom` with no `-iwad` | starts with the best IWAD in `wad/` | 34 |
| 2 | `-warp` | `kdoom -warp 1 3` | starts in E1M3 | 34 |
| 3 | `-skill` | `kdoom -skill 4` | things flagged Hard appear instead of Easy ones | 33, 34 |
| 4 | `-nomonsters` | `kdoom -nomonsters` | no monsters anywhere | 33 |
| 5 | `kdoom.cfg` size | set `width = 1024`, `height = 768` | a 1024x768 window | 34 |
| 6 | `kdoom.cfg` skill | set `skill = 3`, run without `-skill` | Medium things appear | 34 |
| 7 | 4:3 picture | set `width = 1920`, `height = 1080` | black bars left and right | 34 |
| 8 | Window icon | look at the title bar and taskbar | the kDOOM icon, not the default | 1, 34 |

### Moving

| # | Feature | How to test | Expected | Chapter |
|---|---------|-------------|----------|---------|
| 9 | Walk / run | hold W, then Shift+W | Shift is slower | 17, 34 |
| 10 | Strafe | A and D | sideways movement | 17 |
| 11 | Turn | arrows left/right, and the mouse | smooth turning | 17, 34 |
| 12 | Sliding | walk diagonally into a wall | you slide along it | 13 |
| 13 | Steps | walk up any staircase | you climb steps up to 24 units high | 13 |
| 14 | Jump | Space | a short hop | 17 |
| 15 | View bob | walk | the weapon swings in a figure of eight | 17, 32 |
| 16 | Smooth motion | walk with V-Sync at 60 Hz or more | no stutter (interpolation) | 34 |

### The world

| # | Feature | How to test | Expected | Chapter |
|---|---------|-------------|----------|---------|
| 17 | Walls, floors, ceilings | look around | perspective-correct textures and flats | 28, 29 |
| 18 | Sky | look at an outdoor area | the `SKY1` texture (episode 1) | 29, 33 |
| 19 | Light | dark rooms are darker far away | diminishing light | 27 |
| 20 | Animated flats | look at a nukage (green slime) floor | the slime moves | 6, 23 |
| 21 | Sprites | look at items and monsters | rotated sprites | 30 |
| 22 | Doors | press E at a door | it opens, waits, closes | 21, 24 |
| 23 | Lifts | use a lift | it lowers, waits, rises | 21 |
| 24 | Switches | press a switch | the texture flips (and pops back for SR) | 24 |
| 25 | Light effects | find a flickering light | it flickers | 23 |
| 26 | Damage floor | stand on a damaging floor | health drops about once a second | 23 |
| 27 | Sound | fire, open a door | positional sounds, louder when near | 25 |

### Fighting

| # | Feature | How to test | Expected | Chapter |
|---|---------|-------------|----------|---------|
| 28 | Fire | Up arrow or left mouse | the pistol fires, flash drawn full bright | 18, 32 |
| 29 | Weapon keys | 1-7, Down | weapons switch, Down cycles | 18, 34 |
| 30 | Monsters wake | step into a zombieman's view | it chases and shoots | 15 |
| 31 | Pain and death | shoot monsters | pain frames, death animation | 14, 15 |
| 32 | Barrels | shoot a barrel | it explodes, splash damage | 14 |
| 33 | Pickups | walk over ammo or health | gold flash, counters change | 19, 32 |
| 34 | Damage tint | get shot | red flash, stronger with more damage | 32 |

### HUD and status bar

| # | Feature | How to test | Expected | Chapter |
|---|---------|-------------|----------|---------|
| 35 | Numbers | look at the bar | ammo, health %, armor % | 32 |
| 36 | Arms | pick up the shotgun | the 3 turns yellow | 32 |
| 37 | Face | lose health | the face gets bloodier; it glances every 2 s | 32 |
| 38 | Keys | pick up a key card | its icon appears | 32 |
| 39 | Ammo table | look at the right side | counts and limits for 4 ammo types | 32 |

### Power-ups (E1M1 does not have all of them; use other maps)

| # | Feature | How to test | Expected | Chapter |
|---|---------|-------------|----------|---------|
| 40 | Radiation suit | pick one up | green tint, no nukage damage | 19, 32 |
| 41 | Light visor | pick one up | everything full bright | 19, 32 |
| 42 | Invisibility | pick one up | your weapon drawn as fuzz | 19, 32 |
| 43 | Computer map | pick one up, press Tab | unseen walls in gray | 19, 31 |
| 44 | Running out | wait until near the end | the effect blinks | 32 |

### Automap, god mode, flow

| # | Feature | How to test | Expected | Chapter |
|---|---------|-------------|----------|---------|
| 45 | Automap | Tab | seen walls red, brown, yellow; white arrow | 31 |
| 46 | Zoom | hold = and - on the map | doubles or halves per second | 31, 34 |
| 47 | God mode on | Z | power-up chime, `STFGOD0` face, no damage | 32, 34 |
| 48 | God mode off | Z again | switch sound, normal face | 34 |
| 49 | Death | turn god mode off and die | dead face, view drops, weapon gone | 17, 32 |
| 50 | Restart | E while dead | the map restarts with 100 health and a pistol | 33 |
| 51 | Exit | reach the E1M1 exit switch | E1M2 starts, inventory kept | 33 |
| 52 | Secret exit | use a line with action 51 or 124 in an `ExMy` map | map 9 of that episode starts | 33 |
| 53 | Quit | Esc | the window closes | 34 |
| 54 | Screenshot | F12 | raylib saves `screenshot000.png` in the working directory | 34 |

### Graphics, quality settings and scaling

| # | Feature | How to test | Expected | Chapter |
|---|---------|-------------|----------|---------|
| 55 | Resizable window | drag the window edge | the 4:3 frame scales, letterboxed if wider | 34 |
| 56 | High-DPI / explicit scale | run with `-vid_scalefactor 0.5` or `-vid_setsize 1920 1200` | render target changes without changing the window | 34 |
| 57 | Fullscreen | press F11, or use `-fullscreen` | borderless fullscreen at native desktop resolution | 34 |
| 58 | Texture filters | `vid_filter` 0..3 (`-vid_filter`) | nearest, linear, trilinear, anisotropic | 27 |
| 59 | Anisotropic 16x | `vid_aniso = 16` | grazing floor/wall textures stay sharper into the distance | 27 |
| 60 | Sector light modes | try `gl_lightmode = 8`, then `3`, then `2` | software colormap vs smooth/dark classic lighting | 27 |
| 61 | Dynamic lights | fire a rocket or plasma shot near a wall | colored light pools on nearby geometry | 27 |
| 62 | Brightmaps | look at `NUKAGE`/`LAVA`/`LITE` surfaces | bright texels stay glowing in dark sectors | 27 |
| 63 | Post-processing | toggle `vid_fxaa`, `vid_ao`, `vid_bloom` | edges, contact shading and bright blooms change | 27, 34 |
| 64 | Parallel rendering | compare `vid_scalefactor` 1 and 2 at 1280x800 | output remains identical while columns render across CPU cores | 26, 34 |

## Play your own map

`TUTORIAL.md` in the project folder is the full guide to making levels with Ultimate Doom
Builder (the editor) and the OTEX texture pack. Here is the short path from it, with the code
that makes each step work.

### 1. Put the files in place (TUTORIAL.md sections 1-2)

```
kDOOM\
  kdoom.exe
  kdoom.cfg
  wad\
    doom1.wad          (ships with kDOOM)
    OTEX_1.1.WAD       (from otex_1_1.zip)
  maps\
    mymap.wad          (you make this)
```

Download a map editor and OTEX 1.1 in **WAD** format, not PK3: kDOOM reads WAD
files only (`wad_add` checks that bytes 1-3 of the file are `WAD`, as in `IWAD`
and `PWAD` [kDOOM src/wad.c:120], Chapter 3).

### 2. Set up the editor (TUTORIAL.md section 4)

- Game configuration: **Doom: Doom (Doom format)** for `doom1.wad`/`doom.wad`, or
  **Doom: Doom 2 (Doom format)** for `doom2.wad`. kDOOM reads only Doom-format maps
  (Chapter 8).
- Resources: the IWAD first, then `OTEX_1.1.WAD`, with "Exclude this resource from
  testing parameters" unticked.
- Node builder: ZenNode Normal or ZDBSP Normal (no reject). kDOOM reads vanilla `NODES`,
  `SEGS` and `SSECTORS` (Chapter 8); `map_load` refuses a map without them
  [kDOOM src/map.c:262].
- Testing: application `kdoom.exe`, default parameters:

  ```
  -iwad "%WP" -skill "%S" -file "%AP" "%F" -warp %L1 %L2 %NM
  ```

  Every part is handled by `main.c`: `-iwad` by `load_iwad`, `-skill` by `arg_int`,
  `-file` with an empty `"%AP"` skipped by `load_pwads`, `-warp %L1 %L2` by `warp`, and
  `%NM` becomes `-nomonsters` (Chapter 34). Because `kdoom.cfg` is also looked for next to
  `kdoom.exe` (`open_config`), the editor can start kDOOM from any folder.

### 3. Make a room (TUTORIAL.md section 6)

1. **File -> New Map**, level name `E1M1` (or `MAP01` for Doom II).
2. Draw a 512 x 512 room, floor 0, ceiling 128, floor flat `OTECHB01`, ceiling
   `OMETLG01`, walls `OBRCKB01`.
3. Place a **Player 1 start** (thing type 1). Without it `load_map` returns false and
   kDOOM prints `kdoom: cannot load the map` (Chapter 33).
4. Tick the **Easy** skill flag on every monster and item: kDOOM starts on skill 1, which
   spawns only things with bit 1 (Chapter 33).
5. Save as `kDOOM\maps\mymap.wad` and press **F9**.

### 4. Run it by hand

```sh
kdoom -file wad/OTEX_1.1.WAD maps/mymap.wad -warp 1 1
```

Order matters: OTEX first, your map last. `wad_find` searches from the last lump
backward, so a later WAD wins (Chapter 3), and each WAD's `TEXTURE1`/`TEXTURE2` is read
with its own `PNAMES` (Chapter 5).

Then test with the checklist above: Tab shows your map in red, brown and yellow, Z lets
you walk through a monster-filled map to check the geometry, and an exit line (action 11
or 52) takes you to the next map, or back to the first if there is none (Chapter 33).

## The whole architecture

### Modules and their dependencies

An arrow means "includes the header of, and calls or reads". The boxes group the
files into layers; the exact list of includes is in the table after the diagram.

```
+-----------------------------------------------------------------------+
| main.c   arguments, kdoom.cfg, window, input, tick loop, present      |
+-----------------------------------------------------------------------+
     |                 |                    |                 |      |
     |                 |                    |                 |      v
     v                 v                    v                 |  +--------+
+-----------+   +---------------------+   +----------+        |  | raylib |
| render.c  |   | game.c              |   | sound.c  |------------>|        |
| automap.c |-->|  player.c  mobj.c   |-->|          |        |  +--------+
| hud.c     |   |  spec.c             |   +----------+        |
+-----------+   +---------------------+        |              |
     |                 |                       |              |
     v                 v                       v              v
+-----------------------------------------------------------------------+
| map.c   info.c   gfx.c   wad.c      data read from the WAD files       |
| gfx.c caches patches/textures/sprites under a mutex and builds mipmaps |
+-----------------------------------------------------------------------+
```

- **presentation -> simulation:** `automap.c` and `hud.c` read `g_player`; `hud.c` reads
  `g_tic`; `render.c` reads the objects through `mobj.h`/`player.h` and walks the BSP in
  parallel worker threads.
- **simulation -> sound:** `player.c`, `mobj.c` and `spec.c` call `sound_play`.
- **inside the simulation:** `player.c`, `mobj.c` and `spec.c` call each other and
  `game.c` (`g_tic`, `g_skill`, `game_exit`); `game.c` drives all three.
- **into the data layer:** `map.c` uses `gfx.c` and `wad.c`; `gfx.c` uses `wad.c`;
  `info.c` and `wad.c` use nothing else.

The same facts as a table, from the `#include` lines of each `.c` file:

| File | Includes (project headers) |
|------|----------------------------|
| `wad.c` | `wad.h` |
| `gfx.c` | `gfx.h`, `wad.h` |
| `map.c` | `map.h`, `gfx.h`, `wad.h` |
| `info.c` | `info.h` |
| `mobj.c` | `mobj.h`, `game.h`, `player.h`, `sound.h`, `spec.h` |
| `player.c` | `player.h`, `game.h`, `sound.h`, `spec.h` |
| `spec.c` | `spec.h`, `game.h`, `gfx.h`, `player.h`, `sound.h` |
| `sound.c` | `sound.h`, `wad.h`, `raylib.h` |
| `render.c` | `render.h`, `map.h`, `player.h` |
| `automap.c` | `automap.h`, `map.h`, `player.h` |
| `hud.c` | `hud.h`, `game.h`, `gfx.h`, `player.h`, `render.h` |
| `game.c` | `game.h`, `gfx.h`, `map.h`, `mobj.h`, `spec.h`, `wad.h` |
| `main.c` | `automap.h`, `game.h`, `gfx.h`, `hud.h`, `render.h`, `sound.h`, `wad.h`, `raylib.h` |

and the headers that include other headers: `mobj.h` -> `info.h`, `map.h`;
`player.h` -> `map.h`, `mobj.h`; `render.h` -> `gfx.h`, `mobj.h`; `spec.h` -> `map.h`,
`mobj.h`; `automap.h` -> `render.h`; `game.h` -> `player.h`.

Three layers stand out:

1. **Data** - `wad.c` (files and lumps), `gfx.c` (pictures, palette), `map.c` (geometry),
   `info.c` (the thing table). They know nothing about time or the screen.
2. **Simulation** - `mobj.c`, `player.c`, `spec.c`, driven by `game.c` one tick at a
   time. They change the world.
3. **Presentation** - `render.c`, `automap.c`, `hud.c` draw the world into a 32-bit
   RGBA array; `sound.c` plays sounds; `main.c` uploads the array, runs the GLSL
   post-processing shader and presents it in a window.

Only `main.c` and `sound.c` include `raylib.h`. Everything else is plain C11 plus the C
threads API (`pthread` on POSIX, `CreateThread` on Windows) and could be moved to another
library by rewriting those two files.

### One tick (35 times per second)

```
main.c run_ticks
  read_input()            keys held now + latched presses -> ticcmd_t
  prev = eye position
  game_tick(&cmd)                                           (game.c)
    dead && Use && g_tic > 0 ?  restart()  -> player_reset, load_map
    player_tick(cmd)                                        (player.c)
      turn, thrust, jump, weapon frames, fire (hitscan or missile -> mobj.c),
      pick up items, use lines (-> spec_use -> doors, lifts, switches, exits)
      fall, count down power-ups and tints, eye height and bob
    mobj_tick_all()                                         (mobj.c)
      every object: state animation, monster AI (look, chase, attack),
      movement and collision, missiles, crossing lines (-> spec_move)
    spec_tick()                                             (spec.c)
      movers (doors, lifts, floors, ceilings, crushers, stairs), switch timers,
      light effects, scrolling walls, damage floors, texture animation
    ++g_tic
    exiting ?  next_level()  -> load_map(next), inventory kept
  clear latches
```

### One frame (as often as the monitor refreshes)

```
main.c frame
  poll_keys()             latch E, Space, Down, 1-7; Tab toggles map; Z toggles god
  mouse delta -> player angle
  run_ticks(GetFrameTime())          0 or more ticks (above)
  zoom_map()              - and = scale the automap
  draw_world()
    camera()              interpolated eye, sky (game_sky), fixed colormap (hud_colormap)
    sound_listener()
    render_set_palette()  active PLAYPAL entry -> packed RGB/colormap tables
    render_frame(fb)  or  automap_draw(fb)     RGBA pixels, alpha = depth
    hud_draw(fb)          weapon sprite, STBAR, numbers, face, keys
  present()
    UpdateTexture         fb (RGBA + depth alpha) -> GPU texture
    BeginDrawing, ClearBackground(BLACK)
    BeginShaderMode       FXAA + depth AO + bloom (GLSL 330)
    DrawTexturePro        texture -> largest 4:3 rectangle of the window
    EndShaderMode, EndDrawing   swap (V-Sync), measure time, poll input
```

### Where every byte comes from

| On screen | Bytes from | Chapter |
|-----------|------------|---------|
| wall pixel | `TEXTURE1`/`PNAMES` patches, shaded by `COLORMAP` | 5, 27, 28 |
| floor pixel | flat lump between `F_START` and `F_END`, shaded | 5, 29 |
| sky | texture `SKY1`-`SKY4` | 29, 33 |
| monster | sprite lumps `XXXXFR`, shaded or full bright | 6, 30 |
| weapon | sprite lumps such as `PISGA0`, `PISFA0` | 18, 32 |
| status bar | `STBAR`, `STTNUM*`, `STFST*` and the other `ST*` patches | 32 |
| colour of every pixel | `PLAYPAL` palette 0-13 | 4, 32, 34 |
| sound | `DS*` lumps (DMX format) | 25 |

Every one of those bytes comes from the WAD files. kDOOM itself contains only rules.

## Checkpoint

You can now:

- build kDOOM from a clean folder and read every line of the build output;
- run it, read raylib's startup log and connect each line to the code;
- test every feature with a checklist and know which chapter implements it;
- make a map in a map editor with OTEX and play it in your own engine;
- draw the module dependency graph and trace one tick and one frame through the program.

## Exercises

1. Run `make` twice in a row after a clean build. What does the second run print, and
   why?
2. Touch (re-save without changes) `src/hud.h` and run `make`. What gets rebuilt?
3. Change `kdoom.cfg` to `width = 1600` and `height = 1200` and run the game. Which line
   of raylib's log changes?
4. Which modules would you have to change to replace raylib with another library?
5. In your own map, a monster never appears on skill 1. What is the most likely reason?
6. Put the module layers in order from "knows the least" to "knows the most" about the
   rest of the program.

## Answers

1. `make: Nothing to be done for 'all'.` (this is the real output after the clean build
   above): every prerequisite is older than `kdoom.exe`, so no recipe runs.
2. `kdoom.exe` depends on every header (`$(HEADERS)`), so the whole `gcc` command runs
   again. `kdoom.res` does not depend on headers, so `windres` does not run.
3. `INFO:     > Screen size:  1600 x 1200` (and `Render size`).
4. Only `main.c` and `sound.c`: they are the only files that include `raylib.h`.
5. Its **Easy** skill flag is not ticked; skill 1 uses bit 1 (Chapter 33).
6. Data (`wad.c`, `gfx.c`, `map.c`, `info.c`) -> simulation (`mobj.c`, `player.c`,
   `spec.c`, `game.c`) -> presentation (`render.c`, `automap.c`, `hud.c`, `sound.c`)
   -> `main.c`, which knows about everything.

> **Next:** [Appendix 1 - Every raylib Function kDOOM Calls](appendix-01-raylib-functions.md)
