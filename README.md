![image](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/kDOOM-Hacking.png?raw=true)

## FREE Reverse Engineering Self-Study Course [HERE](https://github.com/mytechnotalent/Reverse-Engineering-Tutorial)

<br>

# kDOOM Hacking

A FREE comprehensive step-by-step course on the kDOOM engine: how a minimal Doom-format WAD engine is built in C and raylib, from the project skeleton through the complete game.

> **Render revision:** the chapters for `render.h`, `render.c` and `main.c` (26-30 and 34) plus build/config references have been updated for kDOOM's current resolution-independent truecolor renderer, mipmapped/anisotropic filtering, dynamic lights, brightmaps, threaded column rasterization and GPU post-processing.

<br>

# FREE Book [Read Online](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/README.md)

<br>

# Required Skills

Students must have a working understanding of the following items:

- **Command Line Interface (CLI):** navigating directories and running make and gcc.

  - Training Link [HERE](https://www.freecodecamp.org/news/command-line-commands-cli-tutorial)

- **C Programming:** variables, control flow, functions, pointers, structs and arrays. Covered in the preambles.

- **Binary and Hexadecimal:** bits, bytes and two's complement. Covered in Preamble 2.

<br>

# Development Environment Setup

Everything installs natively. No VM is required.

### Windows

- **MSYS2** (provides MinGW-w64 gcc and windres). Install from <https://www.msys2.org/>.

- **GNU Make** (shipped with MSYS2 or via Chocolatey).

- **raylib 5.5 MinGW release** (vendored under endor/).

Full setup instructions: [Preamble 0 - Setup](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-00-setup.md).

### Linux / macOS

Install raylib and a C compiler through your package manager, then run make.

<br>

# Datasheets & References

This repository includes the references needed for kDOOM development:

- **Doom WAD format** documentation (see CHAPTERS/appendix-02-wad-format.md)

- **Doom map lumps** reference (see CHAPTERS/appendix-03-map-lumps.md)

- **raylib** function reference (see CHAPTERS/appendix-01-raylib-functions.md)

The book's reference appendices live in [CHAPTERS/](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/README.md).

<br>

# Syllabus

## Preambles - kDOOM Foundations

- **Preamble 0 - Setup** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-00-setup.md) to read.
- **Preamble 1 - What Is a Computer?** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-01-what-is-a-computer.md) to read.
- **Preamble 2 - Binary and Hexadecimal** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-02-binary-and-hexadecimal.md) to read.
- **Preamble 3 - The Terminal** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-03-the-terminal.md) to read.
- **Preamble 4 - Your First C Program** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-04-your-first-c-program.md) to read.
- **Preamble 5 - Variables and Types** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-05-variables-and-types.md) to read.
- **Preamble 6 - Operators and Expressions** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-06-operators-and-expressions.md) to read.
- **Preamble 7 - Control Flow** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-07-control-flow.md) to read.
- **Preamble 8 - Functions** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-08-functions.md) to read.
- **Preamble 9 - Arrays and Strings** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-09-arrays-and-strings.md) to read.
- **Preamble 10 - Pointers** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-10-pointers.md) to read.
- **Preamble 11 - Structs, Enums and Typedef** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-11-structs-enums-typedef.md) to read.
- **Preamble 12 - Memory** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-12-memory.md) to read.
- **Preamble 13 - Many Files** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-13-many-files.md) to read.
- **Preamble 14 - The Standard Library** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-14-the-standard-library.md) to read.
- **Preamble 15 - Make** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-15-make.md) to read.
- **Preamble 16 - What Is raylib?** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-16-what-is-raylib.md) to read.
- **Preamble 17 - The Window and the Game Loop** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-17-the-window-and-the-game-loop.md) to read.
- **Preamble 18 - Input** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-18-input.md) to read.
- **Preamble 19 - Images and Textures** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-19-images-and-textures.md) to read.
- **Preamble 20 - Sound** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-20-sound.md) to read.
- **Preamble 21 - Maths for a 3D Game** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-21-maths-for-a-3d-game.md) to read.
- **Preamble 22 - What Is Doom?** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-22-what-is-doom.md) to read.
- **Preamble 23 - The Code Style** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/preamble-23-the-code-style.md) to read.


## Chapters - Building kDOOM

- **Chapter 1 - The Project Skeleton** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-01-the-project-skeleton.md) to read.
- **Chapter 2 - wad.h** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-02-wad-h.md) to read.
- **Chapter 3 - wad.c** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-03-wad-c.md) to read.
- **Chapter 4 - gfx.h** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-04-gfx-h.md) to read.
- **Chapter 5 - Patches and Textures** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-05-patches-and-textures.md) to read.
- **Chapter 6 - Animations, Switches and Sprites** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-06-animations-switches-sprites.md) to read.
- **Chapter 7 - map.h** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-07-map-h.md) to read.
- **Chapter 8 - Loading a Map** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-08-loading-a-map.md) to read.
- **Chapter 9 - Map Geometry** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-09-map-geometry.md) to read.
- **Chapter 10 - The Thing Table** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-10-the-thing-table.md) to read.
- **Chapter 11 - mobj.h** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-11-mobj-h.md) to read.
- **Chapter 12 - Spawning and States** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-12-spawning-and-states.md) to read.
- **Chapter 13 - Movement and Collision** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-13-movement-and-collision.md) to read.
- **Chapter 14 - Sight, Shots and Damage** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-14-sight-shots-and-damage.md) to read.
- **Chapter 15 - Monster AI** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-15-monster-ai.md) to read.
- **Chapter 16 - player.h** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-16-player-h.md) to read.
- **Chapter 17 - Player Movement** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-17-player-movement.md) to read.
- **Chapter 18 - Weapons** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-18-weapons.md) to read.
- **Chapter 19 - Pickups, Power-ups and Use** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-19-pickups-powerups-use.md) to read.
- **Chapter 20 - spec.h and the Specials Table** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-20-specials-table.md) to read.
- **Chapter 21 - Movers: Doors and Lifts** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-21-doors-and-lifts.md) to read.
- **Chapter 22 - Floors, Ceilings, Crushers and Stairs** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-22-floors-ceilings-crushers-stairs.md) to read.
- **Chapter 23 - Lights and Sector Effects** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-23-lights-and-sector-effects.md) to read.
- **Chapter 24 - Triggers** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-24-triggers.md) to read.
- **Chapter 25 - Sound** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-25-sound.md) to read.
- **Chapter 26 - render.h and the Frame** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-26-the-frame.md) to read.
- **Chapter 27 - Columns and Light** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-27-columns-and-light.md) to read.
- **Chapter 28 - Walls and the BSP Walk** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-28-walls-and-the-bsp-walk.md) to read.
- **Chapter 29 - Floors, Ceilings and the Sky** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-29-floors-ceilings-sky.md) to read.
- **Chapter 30 - Sprites and Masked Walls** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-30-sprites-and-masked-walls.md) to read.
- **Chapter 31 - The Automap** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-31-the-automap.md) to read.
- **Chapter 32 - The Status Bar** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-32-the-status-bar.md) to read.
- **Chapter 33 - The Game** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-33-the-game.md) to read.
- **Chapter 34 - main.c** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-34-main-c.md) to read.
- **Chapter 35 - The Complete Game** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/chapter-35-the-complete-game.md) to read.


## Appendices

- **Appendix 1 - Every raylib Function kDOOM Calls** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-01-raylib-functions.md) to read.
- **Appendix 2 - The WAD Format** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-02-wad-format.md) to read.
- **Appendix 3 - The Map Lumps** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-03-map-lumps.md) to read.
- **Appendix 4 - Graphics Formats** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-04-graphics-formats.md) to read.
- **Appendix 5 - Linedef Specials** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-05-linedef-specials.md) to read.
- **Appendix 6 - Thing Types** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-06-thing-types.md) to read.
- **Appendix 7 - C Operator Precedence** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-07-c-operator-precedence.md) to read.
- **Appendix 8 - The Code Style** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-08-code-style.md) to read.
- **Appendix 9 - Debugging** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-09-debugging.md) to read.
- **Appendix 10 - Troubleshooting** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-10-troubleshooting.md) to read.
- **Appendix 11 - Glossary** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-11-glossary.md) to read.
- **Appendix 12 - Sources** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-12-sources.md) to read.
- **Appendix 13 - Exercises Index** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-13-exercises-index.md) to read.
- **Appendix 14 - Credits** -> Click [HERE](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/CHAPTERS/appendix-14-credits.md) to read.


<br>

# Credits

The engine is based on the original Doom by id Software. The kDOOM implementation and this book are by Kevin Thomas.

<br>

# License

[MIT](https://github.com/mytechnotalent/kDOOM-Hacking/blob/main/LICENSE)
