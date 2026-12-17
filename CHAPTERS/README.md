# kDOOM Development - The Book

A hands-on course in C and raylib game development. You build **kDOOM**, a Doom-format
WAD engine that plays the original Doom data and levels made in a map editor,
from an empty folder to the finished game. Every line of the game is explained.

> **This book assumes nothing.** If you have never written a program, never opened a
> terminal, or never heard the word "pointer", start at Preamble 0. The preambles teach
> the computer, the C language, the tools and raylib from zero before the build begins.

> **Everything is checked against a source.** Every claim about raylib cites the raylib
> 5.5 source file and line. Every claim about C cites the C11 standard. Every claim about
> Doom's data cites id Software's released source. See [`sources.md`](sources.md).

---

## Before you start

You need:

- **A computer running Windows 10 or 11** (Linux and macOS work too; differences are
  noted)
- **GCC** - the C compiler (the WinLibs build on Windows)
- **Make** - the build tool
- **raylib 5.5** - the game library
- **A text editor** - Notepad works; Visual Studio Code is nicer
- **doom1.wad** - the shareware Doom data, which ships with kDOOM

Preamble 0 installs all of it, step by step.

---

## How the book is organized

The book has four kinds of chapters:

1. **Preambles** - the computer, the C language, the tools, raylib, the maths and the
   Doom data formats. Read these first.
2. **Build chapters** - each one writes one part of kDOOM, in the order the parts
   depend on each other, and explains every line.
3. **The final chapter** - the whole game built, run and checked.
4. **Appendices** - reference tables: every raylib function kDOOM calls, the WAD and
   map formats, the linedef specials, the thing types, the glossary and more.

Every chapter ends with a **Checkpoint** and **Exercises**. Chapters whose code can
run on its own have a complete, buildable program in [`examples/`](examples/).

---

## Preambles - Foundations

| # | Title | What you learn |
|---|-------|----------------|
| 0 | [Setup](preamble-00-setup.md) | Install GCC, Make and raylib; build and run kDOOM |
| 1 | [What Is a Computer?](preamble-01-what-is-a-computer.md) | CPU, memory, storage, programs, the operating system |
| 2 | [Binary and Hexadecimal](preamble-02-binary-and-hexadecimal.md) | Bits, bytes, signed numbers, hex, little-endian |
| 3 | [The Terminal](preamble-03-the-terminal.md) | Folders, paths, PowerShell, running programs |
| 4 | [Your First C Program](preamble-04-your-first-c-program.md) | Source files, the compiler, `main`, `printf` |
| 5 | [Variables and Types](preamble-05-variables-and-types.md) | `int`, `float`, `bool`, `uint8_t`, `int32_t`, sizes |
| 6 | [Operators and Expressions](preamble-06-operators-and-expressions.md) | Arithmetic, comparison, logic, bits, `?:`, the comma |
| 7 | [Control Flow](preamble-07-control-flow.md) | `if`, `for`, `while`, `switch`, `return` |
| 8 | [Functions](preamble-08-functions.md) | Parameters, return values, prototypes, `static` |
| 9 | [Arrays and Strings](preamble-09-arrays-and-strings.md) | Arrays, `char` strings, the NUL byte |
| 10 | [Pointers](preamble-10-pointers.md) | Addresses, `*`, `&`, `->`, `const`, pointer arithmetic |
| 11 | [Structs, Enums and Typedef](preamble-11-structs-enums-typedef.md) | Records, named constants, designated initializers |
| 12 | [Memory](preamble-12-memory.md) | Stack and heap, `malloc`, `calloc`, `realloc`, `free` |
| 13 | [Many Files](preamble-13-many-files.md) | Headers, the preprocessor, `extern`, compiling and linking |
| 14 | [The Standard Library](preamble-14-the-standard-library.md) | `stdio`, `stdlib`, `string`, `math`, `ctype` |
| 15 | [Make](preamble-15-make.md) | Rules, variables, the kDOOM Makefile style |
| 16 | [What Is raylib?](preamble-16-what-is-raylib.md) | Modules, `raylib.h`, GLFW, OpenGL, miniaudio |
| 17 | [The Window and the Game Loop](preamble-17-the-window-and-the-game-loop.md) | `InitWindow`, `WindowShouldClose`, `BeginDrawing`, frame time |
| 18 | [Input](preamble-18-input.md) | `IsKeyDown`, `IsKeyPressed`, the mouse, `DisableCursor` |
| 19 | [Images and Textures](preamble-19-images-and-textures.md) | `Image`, `Texture2D`, `UpdateTexture`, `DrawTexturePro` |
| 20 | [Sound](preamble-20-sound.md) | `InitAudioDevice`, `Wave`, `Sound`, aliases, volume and pan |
| 21 | [Maths for a 3D Game](preamble-21-maths-for-a-3d-game.md) | Angles, radians, `sin`, `cos`, `atan2`, vectors, the cross product |
| 22 | [What Is Doom?](preamble-22-what-is-doom.md) | WADs, maps, BSP trees, the palette, colormaps, 35 Hz |
| 23 | [The Code Style](preamble-23-the-code-style.md) | License header, Doxygen, the 8-line rule, naming |

---

## The build

| # | Title | What you write |
|---|-------|----------------|
| 1 | [The Project Skeleton](chapter-01-the-project-skeleton.md) | Folders, `Makefile`, `.gitignore`, `kdoom.cfg`, the icon |
| 2 | [wad.h](chapter-02-wad-h.md) | The lump type and the WAD API |
| 3 | [wad.c](chapter-03-wad-c.md) | Reading WAD files and finding lumps |
| 4 | [gfx.h](chapter-04-gfx-h.md) | Pictures, the palette and the graphics API |
| 5 | [Patches and Textures](chapter-05-patches-and-textures.md) | Decoding patches, composing wall textures, `PNAMES` |
| 6 | [Animations, Switches and Sprites](chapter-06-animations-switches-sprites.md) | `ANIMATED`, `SWITCHES`, sprite lookup, `gfx_init` |
| 7 | [map.h](chapter-07-map-h.md) | Vertices, lines, sides, sectors, segs, nodes, things |
| 8 | [Loading a Map](chapter-08-loading-a-map.md) | Parsing the map lumps |
| 9 | [Map Geometry](chapter-09-map-geometry.md) | BSP point lookup, line sides, intersections |
| 10 | [The Thing Table](chapter-10-the-thing-table.md) | `info.h`, `info.c`: every monster, item and effect |
| 11 | [mobj.h](chapter-11-mobj-h.md) | The map object |
| 12 | [Spawning and States](chapter-12-spawning-and-states.md) | Creating objects and animating them |
| 13 | [Movement and Collision](chapter-13-movement-and-collision.md) | Moving, sliding, steps, blocking |
| 14 | [Sight, Shots and Damage](chapter-14-sight-shots-and-damage.md) | Line of sight, hitscans, missiles, splash, damage |
| 15 | [Monster AI](chapter-15-monster-ai.md) | Looking, chasing, attacking, pain and death |
| 16 | [player.h](chapter-16-player-h.md) | The player and the ticcmd |
| 17 | [Player Movement](chapter-17-player-movement.md) | Thrust, friction, jumping, view bob |
| 18 | [Weapons](chapter-18-weapons.md) | Weapon states, firing, ammo, switching |
| 19 | [Pickups, Power-ups and Use](chapter-19-pickups-powerups-use.md) | Items, keys, power-ups, using lines |
| 20 | [spec.h and the Specials Table](chapter-20-specials-table.md) | Every vanilla linedef action as data |
| 21 | [Movers: Doors and Lifts](chapter-21-doors-and-lifts.md) | The mover system, doors, lifts |
| 22 | [Floors, Ceilings, Crushers and Stairs](chapter-22-floors-ceilings-crushers-stairs.md) | Every floor and ceiling action |
| 23 | [Lights and Sector Effects](chapter-23-lights-and-sector-effects.md) | Flicker, glow, damage floors, timed doors |
| 24 | [Triggers](chapter-24-triggers.md) | Use, walk-over and shoot triggers, switches, teleports, exits |
| 25 | [Sound](chapter-25-sound.md) | `sound.h`, `sound.c`: DMX lumps to raylib sounds |
| 26 | [render.h and the Frame](chapter-26-the-frame.md) | The 320x200 framebuffer, the camera |
| 27 | [Columns and Light](chapter-27-columns-and-light.md) | Texels, colormaps, fuzz, drawing a column |
| 28 | [Walls and the BSP Walk](chapter-28-walls-and-the-bsp-walk.md) | Front-to-back traversal, clipping, wall columns |
| 29 | [Floors, Ceilings and the Sky](chapter-29-floors-ceilings-sky.md) | Visplanes, perspective flats, the sky |
| 30 | [Sprites and Masked Walls](chapter-30-sprites-and-masked-walls.md) | Sorting, clipping and drawing things |
| 31 | [The Automap](chapter-31-the-automap.md) | `automap.h`, `automap.c` |
| 32 | [The Status Bar](chapter-32-the-status-bar.md) | `hud.h`, `hud.c`: weapon, face, numbers, tints |
| 33 | [The Game](chapter-33-the-game.md) | `game.h`, `game.c`: ticks, maps, exits, death |
| 34 | [main.c](chapter-34-main-c.md) | Arguments, `kdoom.cfg`, the window, input, the loop |
| 35 | [The Complete Game](chapter-35-the-complete-game.md) | Build, run, verify, play your own map |

---

## The appendices

| # | Appendix |
|---|----------|
| 1 | [Every raylib Function kDOOM Calls](appendix-01-raylib-functions.md) |
| 2 | [The WAD Format](appendix-02-wad-format.md) |
| 3 | [The Map Lumps](appendix-03-map-lumps.md) |
| 4 | [Graphics Formats](appendix-04-graphics-formats.md) |
| 5 | [Linedef Specials](appendix-05-linedef-specials.md) |
| 6 | [Thing Types](appendix-06-thing-types.md) |
| 7 | [C Operator Precedence](appendix-07-c-operator-precedence.md) |
| 8 | [The Code Style](appendix-08-code-style.md) |
| 9 | [Debugging](appendix-09-debugging.md) |
| 10 | [Troubleshooting](appendix-10-troubleshooting.md) |
| 11 | [Glossary](appendix-11-glossary.md) |
| 12 | [Sources](appendix-12-sources.md) |
| 13 | [Exercises Index](appendix-13-exercises-index.md) |
| 14 | [Credits](appendix-14-credits.md) |

---

## Conventions

- Code is C11, built with GCC and linked with raylib 5.5.
- Commands are shown in `sh` blocks. On Windows, type them in PowerShell.
- Every listing is copied exactly from the real kDOOM source in [`../src/`](../src/)
  and every line is explained. Each listing names its file and line numbers. Large
  files are taught across several chapters grouped by topic, and every line of every
  file appears in exactly one chapter.
- Every raylib claim cites the raylib 5.5 source, for example `[rcore.c:1234]`.
- Every C claim cites the C11 standard draft N1570, for example `[C11 6.5.15]`.
- Every Doom data claim cites id Software's linuxdoom-1.10 source, for example
  `[DOOM w_wad.c:120]`.
- ASCII only: no em dashes, en dashes or curly quotes.

---

## Companion material

- [`../src/`](../src/) - the finished kDOOM source
- [`examples/`](examples/) - stand-alone programs for the chapters that can run alone
- [`sources.md`](sources.md) - every source the book cites, and where to get it
- [`../TUTORIAL.md`](../TUTORIAL.md) - making your own levels with Ultimate Doom
  Builder and OTEX

---

## Start here

1. [Preamble 0 - Setup](preamble-00-setup.md)
2. [Preamble 1 - What Is a Computer?](preamble-01-what-is-a-computer.md)
3. [Chapter 1 - The Project Skeleton](chapter-01-the-project-skeleton.md)
