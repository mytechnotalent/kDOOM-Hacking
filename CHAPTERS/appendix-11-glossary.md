# Appendix 11 - Glossary

> **Part of:** the appendices, after [Appendix 10 - Troubleshooting](appendix-10-troubleshooting.md)
>
> **Purpose:** define, in one or two plain sentences, every technical term the book uses.

Terms are in alphabetical order, ignoring case and punctuation. A word in **bold**
inside a definition has its own entry. Where a definition states an exact number or
behaviour, the source is cited as everywhere else in the book.

---

## Symbols and numbers

**`#define`** - A **preprocessor** line that gives a name to a piece of text, for
example `#define SCREEN_W 320` [kDOOM src/render.h:43]; the preprocessor replaces
every later use of the name with the text [C11 6.10.3].

**`#include`** - A **preprocessor** line that pastes the contents of another file,
usually a **header file**, at that point [C11 6.10.2].

**35 Hz** - The fixed rate of Doom's game logic: 35 **tics** per second
(`TICRATE` 35, [DOOM doomdef.h:122], [kDOOM src/game.h:41]).

**8-line rule** - kDOOM's style rule that every function body is at most 8 lines long,
with no blank lines and no comments inside it. See
[Appendix 8 - The Code Style](appendix-08-code-style.md).

---

## A

**Accumulator** - In kDOOM's main loop, the variable `acc` [kDOOM src/main.c:115] that
collects real elapsed time until there is enough for one more 1/35-second **tic**.

**Action special** - See **linedef special**.

**Address** - The number that identifies one byte of **memory**. A **pointer** holds
an address.

**Alias (sound alias)** - A raylib **Sound** that shares the sample data of another
Sound but plays independently, made with `LoadSoundAlias`; kDOOM uses aliases so one
sound can play several times at once [kDOOM src/sound.c:71].

**Angle** - A direction. kDOOM stores angles in **radians**, 0 pointing east and
growing counter-clockwise (`camera_t`'s comment [kDOOM src/render.h:84]); Doom map
things store theirs in degrees.

**ANIMATED** - A **lump** added by the Boom engine that lists animated textures and
flats (first frame, last frame, speed). kDOOM reads it in addition to Doom's built-in
list. See [Appendix 4 - Graphics Formats](appendix-04-graphics-formats.md).

**`argc` / `argv`** - The two parameters of `main`: the number of command-line
arguments and an array of them as **strings** [C11 5.1.2.2.1].

**Array** - A fixed number of values of one type stored one after another in memory,
reached by index starting at 0 [C11 6.2.5].

**ASCII** - The 128-character code that gives each English letter, digit and symbol a
number (for example `'A'` is 65). Doom lump names are ASCII, and this book is written
in ASCII only.

**Automap** - The top-down map of the level that kDOOM shows when you press Tab
(`automap.c`, Chapter 31).

---

## B

**Banner** - The comment block at the top of the `Makefile`, `kdoom.cfg` and
`res/kdoom.rc` that names the file, its purpose and its author
[kDOOM Makefile:1-15].

**Binary** - Base 2: numbers written with only the digits 0 and 1. Every value in a
computer is stored in binary.

**Bit** - One binary digit, 0 or 1. Eight bits make a **byte**.

**Bitwise operator** - An **operator** that works on each **bit** of its operands:
`&`, `|`, `^`, `~`, `<<`, `>>` [C11 6.5.7], [C11 6.5.10-6.5.12]. kDOOM uses them for
**flags**.

**BLOCKMAP** - A **map lump** that divides the map into 128-unit squares
(`MAPBLOCKUNITS` [DOOM p_local.h:38]) listing the lines in each, so the original
engine could find nearby lines fast. See [Appendix 3 - The Map Lumps](appendix-03-map-lumps.md)
for what kDOOM does with it.

**Bob (view bob)** - The up-and-down sway of the view and the weapon while the player
walks; kDOOM stores it in `player_t`'s `bob` field [kDOOM src/player.h:65].

**`bool`** - The C type for true/false values, from `<stdbool.h>` [C11 7.18].

**Boom** - An enhanced Doom engine (a "source port"). Its `ANIMATED` and `SWITCHES` lump
formats are used by texture packs such as **OTEX**, and kDOOM reads them.

**Bounding box** - The smallest axis-aligned rectangle that contains a shape. Every
BSP **node** stores one for each of its two children.

**BSP tree** - Binary space partitioning tree: a tree that splits the map again and
again by lines, so that the renderer can visit walls front to back and the game can
find which **subsector** a point is in. It is stored in the **NODES**, **SEGS** and
**SSECTORS** lumps.

**Buffer** - A block of memory used to hold data, for example the whole WAD file read
into memory, or the **framebuffer**.

**Build** - Turning source code into an **executable**: compiling and linking. In
kDOOM, `make` does it.

**Byte** - Eight **bits**; the smallest addressable unit of memory. One byte holds a
number from 0 to 255 (unsigned).

---

## C

**C11** - The 2011 version of the C language standard, ISO/IEC 9899:2011. kDOOM is
compiled with `-std=c11` [kDOOM Makefile:19]; the book cites its draft **N1570**.

**Cast** - Writing a type in parentheses before a value to convert it, as in
`(float)M_PI` [C11 6.5.4].

**Ceiling** - The top surface of a **sector**; its height and **flat** are stored in
the sector.

**`char`** - The C type for one character; it is one **byte** [C11 6.5.3.4].

**Clipping** - Cutting away the part of a shape that is outside an area. The renderer
clips walls to the screen and to walls already drawn in front of them.

**Colormap** - A 256-byte table that maps each **palette index** to a darker (or
tinted) palette index. The `COLORMAP` lump in doom1.wad is 8704 bytes: 34 tables of
256 bytes. Doom uses 32 of them for light levels (`NUMCOLORMAPS` 32,
[DOOM r_main.h:87]).

**Column** - One vertical strip of pixels, one pixel wide. Doom draws walls and
sprites column by column.

**Column-major** - Storing a picture column after column instead of row after row.
kDOOM's `pic_t` stores pixels as `px[x * h + y]` [kDOOM src/gfx.h:47].

**Command line** - The text you type to start a program, including its arguments,
for example `kdoom -warp 1 3`.

**Comment** - Text in source code that the compiler ignores: `//` to the end of the
line, or between `/*` and `*/` [C11 6.4.9].

**Compiler** - The program that translates C source into machine code. The book uses
**GCC**.

**Compound literal** - An unnamed value of a struct or array type written in place,
such as `(Vector2){0, 0}` [C11 6.5.2.5].

**`const`** - A type qualifier that forbids changing an object through that name
[C11 6.7.3].

**Cross product** - For two 2D vectors (a, b) and (c, d), the number a*d - b*c. Its
sign tells on which side of a line a point lies.

**Crusher** - A ceiling that moves down and up repeatedly and damages anything caught
under it.

**Cursor (disabled)** - raylib's `DisableCursor` hides the mouse pointer and locks it
to the window, so mouse movement can turn the view (Appendix 1).

---

## D

**Debugger** - A program that runs another program step by step and shows its
variables. The book uses **gdb** (Appendix 9).

**Declaration** - A statement that introduces a name and its type, such as a function
**prototype** [C11 6.7].

**Definition** - A declaration that also creates the object or gives the function's
body.

**Delta time** - The time between two displayed frames, in seconds; raylib's
`GetFrameTime` returns it.

**Designated initializer** - An initializer that names the field it sets, such as
`{.use = latch_use}` [kDOOM src/main.c:602], [C11 6.7.9].

**Directory (WAD)** - The table at the end of a WAD file: 16 bytes per **lump**,
giving its offset, size and 8-byte name (`filelump_t` [DOOM w_wad.h:45-51]).

**DMX** - The sound library of the original DOS Doom. Its 8-bit sound format is used
by the `DS...` lumps, which kDOOM converts to raylib sounds (Chapter 25).

**Doom format** - The original map format, made of the ten **map lumps**. kDOOM reads
only this format, not **UDMF** or Hexen format.

**doomednum** - The number that identifies a **thing** type in a map, for example 1
for the Player 1 start. See [Appendix 6 - Thing Types](appendix-06-thing-types.md).

**Door** - A sector whose ceiling rises to open and lowers to close.

**Doxygen** - A tool and comment format for documenting code. kDOOM puts a `/** ...
*/` block with `@brief`, `@param` and `@return` above every function.

---

## E

**Endianness** - The order in which the bytes of a multi-byte number are stored. WAD
files are **little-endian**.

**`enum`** - A C type whose values are named integer constants [C11 6.7.2.2].

**Episode** - A group of maps in Doom 1, named `ExMy` (episode x, map y). The
shareware IWAD has episode 1 only ("DOOM 1 shareware, E1, M9" [DOOM doomdef.h:40]).

**Executable** - A file the operating system can run, such as `kdoom.exe`.

**`extern`** - A storage-class specifier that declares a variable defined in another
file [C11 6.7.1].

---

## F

**Field** - One named member of a **struct**.

**File descriptor / stream** - See **stdout / stderr**.

**Fixed-point** - A way of storing fractions in integers. Doom's `fixed_t` is an `int`
with 16 fraction bits (`FRACBITS` 16, [DOOM m_fixed.h:35-38]), so 65536 means 1.0.

**Flag** - One **bit** in an integer that means yes or no. Thing flags such as
`MF_SOLID` (1) and `MF_SHOOTABLE` (2) are combined with `|` [kDOOM src/info.h:38-40].

**Flat** - A 64x64 floor or ceiling picture: 4096 bytes of palette indices, stored
between `F_START` and `F_END`.

**`float`** - The C type for single-precision floating-point numbers [C11 6.2.5].
kDOOM uses `float` where Doom used **fixed-point**.

**Floor** - The bottom surface of a **sector**.

**Frame (display)** - One picture shown on screen. kDOOM draws as many frames as the
monitor allows (with **VSync**), independent of the 35 Hz **tic** rate.

**Frame (sprite)** - One picture of a thing's animation, named by a letter: `A`, `B`,
`C` ... in the sprite lump name.

**Framebuffer** - The block of memory that holds the picture being drawn. kDOOM's is
320 x 200 bytes of palette indices [kDOOM src/render.h:43-45].

**Function** - A named block of code that takes **parameters** and may return a value
[C11 6.9.1].

**Fuzz** - The shimmering effect used to draw the spectre and the partially invisible
player: each pixel is replaced by a darkened neighbour above or below, taken from a
fixed offset table (`fuzz_tab` [kDOOM src/render.c:229]).

---

## G

**Game loop** - The loop that runs until the window closes: read input, update the
game, draw, repeat [kDOOM src/main.c:728-729].

**GCC** - The GNU Compiler Collection, the C compiler the book uses (WinLibs build on
Windows).

**gdb** - The GNU debugger, included with WinLibs (Appendix 9).

**GLAD** - The library inside raylib that loads OpenGL functions [raylib.h:32].

**GLFW** - The library inside raylib that creates the window and reads the keyboard
and mouse (version 3.4.0 in raylib 5.5).

**God mode** - kDOOM's cheat toggle (Z key) that makes the player take no damage
[kDOOM src/main.c:567-577].

---

## H

**Header file** - A `.h` file holding declarations shared between `.c` files, pulled
in with `#include`.

**Header (WAD)** - The first 12 bytes of a WAD file: 4-byte identification (`IWAD` or
`PWAD`), lump count and directory offset (`wadinfo_t` [DOOM w_wad.h:35-42]).

**Heap** - The memory a program requests at run time with `malloc`, `calloc` and
`realloc`, and returns with `free` [C11 7.22.3].

**Hexadecimal** - Base 16, digits 0-9 and a-f. One hex digit is 4 bits, so a byte is
two hex digits; in C a hex constant starts with `0x` [C11 6.4.4.1].

**Hitscan** - An attack that hits instantly along a line (pistol, shotgun, chaingun)
instead of firing a moving **missile**.

**HUD** - Heads-up display: the information drawn over the game view. In kDOOM that
is the **status bar** and the weapon (`hud.c`, Chapter 32).

---

## I

**IDE** - Integrated development environment, an editor with build and debug tools
built in. The book needs only a plain text editor.

**Include guard** - The `#ifndef NAME_H` / `#define NAME_H` / `#endif` lines around a
header that stop it being pasted twice.

**Integer promotion** - The C rule that small integer types such as `uint8_t` are
converted to `int` before arithmetic [C11 6.3.1.1].

**Interpolation** - Computing a value between two known values. kDOOM moves the camera
smoothly between the last two tics with `lerp` [kDOOM src/main.c:634].

**IWAD** - The main WAD of a game, holding the complete game's data, such as `doom1.wad`; its header
starts with `IWAD`. kDOOM loads exactly one.

---

## K

**Key (keycard)** - A blue, yellow or red card or skull key that opens locked doors.

**Keyword** - A word reserved by C, such as `if`, `static` or `return` [C11 6.4.1].

---

## L

**Latch** - kDOOM's technique of remembering a key press in a variable until the next
tic uses it, so a press between tics is never lost (`latch_use`
[kDOOM src/main.c:117], [kDOOM src/main.c:582]).

**Lift** - A **platform** that lowers, waits and rises again.

**Light level** - A sector's brightness, 0 to 255. Doom groups it into 16 bands
(`LIGHTLEVELS` 16, [DOOM r_main.h:69]).

**Linedef** - A line between two **vertices** in a map. It has one or two **sidedefs**,
**flags** and an optional **special** and **tag**.

**Linedef special** - The number on a linedef that makes it do something when used,
walked over or shot: open a door, lower a lift, end the level. See
[Appendix 5 - Linedef Specials](appendix-05-linedef-specials.md).

**Linker** - The program (`ld`) that joins compiled object code and libraries into
one executable. Its errors mention `undefined reference` or `cannot find`.

**Little-endian** - Storing the least significant byte first. The bytes `f0 04 00 00`
are the number 0x000004f0 = 1264.

**Lower texture** - The wall texture drawn below an opening on a two-sided line, where
the floor on the other side is higher.

**Lower unpegged** - A linedef flag (`ML_DONTPEGBOTTOM` 16, [DOOM doomdata.h:123])
that changes where a texture's vertical alignment starts.

**Lump** - One named piece of data inside a WAD: a map lump, a picture, a sound. Its
name is at most 8 characters (`char name[8]` [DOOM w_wad.h:49]).

---

## M

**Macro** - A name defined with `#define`, replaced by its text before compiling.

**`main`** - The function where every C program starts [C11 5.1.2.2.1].

**Make** - The build tool that reads a **Makefile** and runs only the commands whose
outputs are out of date.

**Makefile** - The file of **rules** that tells Make how to build kDOOM.

**Map** - One level. In a WAD it is a **map marker** followed by its map lumps.

**Map lump** - One of the lumps that follow a map marker, in the fixed order THINGS,
LINEDEFS, SIDEDEFS, VERTEXES, SEGS, SSECTORS, NODES, SECTORS, REJECT, BLOCKMAP
[DOOM doomdata.h:45-55].

**Map marker** - An empty lump named after the map, such as `E1M1` (size 0 in
doom1.wad), that marks where the map's lumps begin.

**Map unit** - The unit of distance in a Doom map. The player's eye is 41 units above
the floor (`VIEWHEIGHT` [DOOM p_local.h:34], [kDOOM src/player.c:40]).

**Marker lump** - An empty lump such as `S_START` / `S_END` or `F_START` / `F_END`
that marks the start or end of a group of lumps (sprites, flats).

**Masked texture** - A middle texture on a two-sided line with transparent holes, such
as a grate, drawn after the walls behind it.

**`memcmp`, `memcpy`** - Standard functions that compare or copy a number of bytes
[C11 7.24].

**Memory** - The RAM where a running program keeps its code and data.

**miniaudio** - The audio library inside raylib that opens the sound device and mixes
sounds (v0.11.21 in raylib 5.5).

**Missile** - A moving projectile such as a rocket or an imp's fireball; a thing with
the `MF_MISSILE` flag (8) [kDOOM src/info.h:44].

**mobj** - "Map object": anything alive or moving in the world, the player included.
kDOOM's `mobj_t` is defined in `mobj.h` [kDOOM src/mobj.h:49-63].

**Momentum** - A mobj's velocity, in map units per tic (`momx`, `momy`, `momz`).

**Mover** - kDOOM's single structure for anything that moves a floor or ceiling over
time: doors, lifts, crushers, stairs (`mover_t` [kDOOM src/spec.c:60-69]).

---

## N

**N1570** - The final public draft of the C11 standard, dated April 12, 2011, cited
as `[C11 X.Y]`.

**Node** - One split in the **BSP tree**: a partition line, two bounding boxes and two
children. Stored in the **NODES** lump.

**Node builder** - The tool that computes the BSP (NODES, SEGS, SSECTORS) when a map
is saved, such as ZenNode or ZDBSP in a map editor.

**NUL byte** - The byte with value 0 that ends a C string [C11 7.1.1]. Lump names
shorter than 8 characters are padded with NUL bytes.

**`NULL`** - The null pointer constant: a pointer that points to nothing [C11 7.19].

---

## O

**Object (C)** - A region of memory that holds a value [C11 3.15].

**Offset** - A distance in bytes from the start of something, such as a lump's
position in the WAD file.

**OpenGL** - The graphics programming interface raylib uses to draw on the graphics
card. kDOOM never calls it directly.

**Operator** - A symbol that computes a value, such as `+`, `==` or `?:`
[C11 6.5].

**Operator precedence** - The rule that decides which operator applies first when no
parentheses are given. See [Appendix 7 - C Operator Precedence](appendix-07-c-operator-precedence.md).

**OTEX** - A free texture pack by Ola Bjorling (ukiro) with 2600+ textures and 1300+
flats, used in the map-making tutorial.

---

## P

**Palette** - The table of 256 colours a Doom picture's bytes refer to; each colour is
3 bytes (red, green, blue). The `PLAYPAL` lump holds 14 palettes of 768 bytes (10752
bytes in doom1.wad): palette 0 is normal, 1-8 are red for pain, 9-12 are bright for
pickups and 13 is for the radiation suit ([DOOM st_stuff.c:71-76]).

**Palette index** - One byte, 0-255, that picks a colour from the palette. Doom's
pictures and kDOOM's framebuffer store palette indices, not colours.

**Parameter** - A variable in a function's definition that receives a value when the
function is called.

**Patch** - A picture in Doom's column-based format: a header, a column offset table
and columns of **posts**. Used for wall-texture pieces, sprites and the status bar.

**PATH** - The environment variable listing the folders a terminal searches for
programs. If `gcc` is "not recognized", its folder is not in PATH.

**Pickup** - A thing the player collects by touching it (a thing with `MF_SPECIAL`
(4) [kDOOM src/info.h:42]): health, armour, ammo, weapons, keys, power-ups.

**Platform** - A sector floor that moves, such as a **lift**.

**Player start** - Thing type 1 (and 2-4 for other players); kDOOM spawns the player
at type 1 [kDOOM src/game.c:67-68].

**PNAMES** - The lump listing the names of the patches that **TEXTURE1** and
**TEXTURE2** refer to by number.

**Pointer** - A variable that holds an **address**. `*p` reads what it points to and
`&x` takes the address of `x` [C11 6.5.3.2].

**Post** - A vertical run of opaque pixels inside a patch column: a start row, a
length and the pixel bytes. A column is a list of posts ended by a post whose start
row is 255 (`0xff`, [DOOM r_data.c:198]).

**Power-up** - A pickup with a timed or special effect: invulnerability, berserk,
invisibility, radiation suit, light amplification, computer map.

**Preprocessor** - The first phase of compiling, which handles `#include`, `#define`
and `#if` lines [C11 6.10].

**Prototype** - A function declaration that gives its parameter types, so the
compiler can check calls [C11 6.7.6.3].

**PWAD** - An add-on WAD that adds to or replaces lumps of the IWAD, such as a
map WAD or OTEX. Its header starts with `PWAD`. kDOOM loads PWADs with `-file`.

---

## R

**Radian** - The unit of angle where a full turn is 2 * pi (about 6.283). C's `sinf`,
`cosf` and `atan2f` use radians [C11 7.12.4].

**raylib** - The C library by Ramon Santamaria (raysan5) that kDOOM uses for the
window, input, the screen texture and sound. The book uses version 5.5.

**Recipe** - The command lines under a **rule** in a Makefile, each starting with a
tab.

**REJECT** - A **map lump** holding a table of which sectors can possibly see which;
the original engine used it to skip sight checks ("uses REJECT Lookup Table",
[DOOM p_sight.c:19-20]).

**Renderer** - The code that turns the map and the camera into a picture
(`render.c`, Chapters 26-30).

**RGBA** - A colour stored as four bytes: red, green, blue and alpha (opacity).
kDOOM converts its palette-index framebuffer to RGBA before uploading it
[kDOOM src/main.c:654-655].

**Rule (Make)** - A target, its prerequisites and a recipe: "to make this, from these,
run that".

---

## S

**Sector** - An area of the map with one floor height, one ceiling height, two flats,
a light level, a special and a tag.

**Seg** - A piece of a linedef that lies in one **subsector**, produced by the node
builder. Stored in the **SEGS** lump.

**Shareware** - Software given away free to try. `doom1.wad` is the shareware IWAD:
episode 1 only.

**Sidedef** - The side of a linedef: its upper, lower and middle textures, its
texture offsets and the sector it faces. Stored in the **SIDEDEFS** lump.

**`sizeof`** - The operator that gives the size of a type or object in bytes
[C11 6.5.3.4].

**Skill** - The difficulty level, 1 to 5. Each map thing has flags saying on which
skills it appears; kDOOM tests bit 1 for skills 1-2, bit 2 for skill 3 and bit 4 for
skills 4-5 [kDOOM src/game.c:82].

**Sky** - The background drawn on ceilings (or floors) with the flat `F_SKY1` (`SKYFLATNAME` [DOOM r_sky.h:32]); it is a
wall texture such as `SKY1` wrapped around the view.

**Sound (raylib)** - raylib's type for a sound loaded into memory and ready to play.

**Special** - See **linedef special**; sectors have specials too (damage floors,
flickering lights, secrets).

**Sprite** - A picture of a thing seen from one direction. Sprite lump names have a
4-letter prefix, a frame letter and a rotation digit, such as `TROOA1`.

**SSECTORS** - The lump of **subsectors**: for each, a seg count and the first seg.

**Stack** - The memory where a function's local variables live while it runs.

**State** - One step of a thing's animation and behaviour: a sprite frame, a
duration in tics, and the next state (Doom's `states` table [DOOM info.c:135]).

**`static`** - At file scope, makes a function or variable private to its `.c` file;
inside a function, makes a variable keep its value between calls [C11 6.2.2],
[C11 6.2.4].

**Status bar** - The 32-pixel-tall panel at the bottom of the screen with ammo,
health, the face, armour and keys (the view above it is 168 pixels tall,
`VIEW_H` [kDOOM src/render.h:47]).

**stdout / stderr** - The two output streams of a program. raylib's `INFO:` lines go
to stdout; kDOOM's `kdoom:` errors go to stderr [C11 7.21.1].

**String** - In C, an array of `char` ending with a **NUL byte** [C11 7.1.1].

**`struct`** - A C type that groups named **fields** of different types
[C11 6.7.2.1].

**Subsector** - A convex area produced by the BSP: a leaf of the tree, made of
**segs**, belonging to one sector.

**Switch** - A wall texture that changes to its "on" picture when used, named in pairs
such as `SW1BRCOM` / `SW2BRCOM` [DOOM p_switch.c:51], or listed in a **SWITCHES** lump.

**SWITCHES** - A Boom lump listing switch texture pairs. See
[Appendix 4 - Graphics Formats](appendix-04-graphics-formats.md).

---

## T

**Tag** - A number on a linedef that matches the tag of the sectors its special acts
on.

**Teleporter** - A linedef special that moves a thing to a teleport destination thing
(type 14) in the tagged sector ([DOOM info.c:2175], [DOOM p_telept.c:91]).

**Terminal** - The text window where you type commands: PowerShell, cmd or Git Bash
on Windows.

**Texel** - One pixel of a texture.

**Texture (raylib)** - `Texture2D`: an image stored on the graphics card. kDOOM has
one, 320 x 200, that it updates every frame.

**Texture (wall)** - A wall picture built from one or more patches, defined in
**TEXTURE1** / **TEXTURE2**.

**TEXTURE1 / TEXTURE2** - Lumps that define wall textures: name, size and the list of
patches with their positions (`maptexture_t`, `mappatch_t` in `r_data.c`).

**Thing** - An object placed in a map: the player start, a monster, an item, a lamp.
Stored in the **THINGS** lump as position, angle, type and flags.

**Tic (tick)** - One step of the game logic, 1/35 of a second. kDOOM runs as many
tics as the elapsed time allows each frame [kDOOM src/main.c:616-624].

**ticcmd** - "Tic command": the player's input for one tic (move, strafe, turn, fire,
use), kDOOM's `ticcmd_t` [kDOOM src/player.h:58].

**TraceLog** - raylib's logging function, which prints the `INFO:` and `WARNING:`
lines [utils.c:105].

**Two-sided line** - A linedef with a sidedef on each side, so you can see or walk
through it into the next sector (`ML_TWOSIDED` 4, [DOOM doomdata.h:108]).

**`typedef`** - Gives a new name to a type, such as `typedef struct {...} lump_t;`
[C11 6.7.8].

---

## U

**the editor** - a map editor, the map editor used in the tutorial.

**UDMF** - Universal Doom Map Format, a text-based map format used by advanced ports.
kDOOM does not read it.

**`uint8_t`, `int16_t`, `int32_t`** - Exact-width integer types from `<stdint.h>`:
unsigned 8-bit, signed 16-bit, signed 32-bit [C11 7.20.1.1].

**Undefined behaviour** - What the C standard calls an operation it gives no meaning
to, such as reading past the end of an array; anything may happen [C11 3.4.3].

**Upper texture** - The wall texture drawn above an opening on a two-sided line,
where the ceiling on the other side is lower.

**Upper unpegged** - A linedef flag (`ML_DONTPEGTOP` 8, [DOOM doomdata.h:120]) that
changes where an upper texture's vertical alignment starts.

---

## V

**Variable** - A named object that holds a value.

**Vector** - A pair (or triple) of numbers giving a direction and length, such as raylib's
`Vector2`.

**Vertex** - A point (x, y) in the map; linedefs join vertices. Stored in the
**VERTEXES** lump (Doom's spelling).

**Visplane** - In the original renderer, a record of the screen area covered by one
floor or ceiling surface (`visplane_t` [DOOM r_defs.h:480]), with a fixed limit
(`MAXVISPLANES` 128, [DOOM r_plane.c:52]). kDOOM has no visplanes: it draws floor and
ceiling pixels column by column as it draws each wall (`draw_planes`
[kDOOM src/render.c:2036]).

**`void`** - The type meaning "no value": a function returning `void` returns nothing,
and `(void)` means "no parameters" [C11 6.2.5].

**VSync** - Waiting for the monitor's refresh before showing a frame, which prevents
tearing; kDOOM asks for it with `FLAG_VSYNC_HINT` [kDOOM src/main.c:368].

---

## W

**WAD** - Doom's archive file format: a **header**, the lumps and a
**directory**. See [Appendix 2 - The WAD Format](appendix-02-wad-format.md).

**Warning** - A compiler message about code that is legal but suspicious. It does not
stop the build. kDOOM compiles with `-Wall -Wextra -Wpedantic` and has none.

**Wave** - raylib's type for sound samples in memory (sample rate, sample size,
channels, data), before they become a **Sound**.

**Window** - The rectangle on the desktop where kDOOM draws, opened by
`InitWindow` [kDOOM src/main.c:369].

**WinLibs** - A free distribution of GCC, GNU Make, gdb and binutils for Windows.

**Working directory** - The folder a program was started in. Relative paths such as
`wad/doom1.wad` are looked up from it; raylib prints it at startup [rcore.c:718].

---

## Z

**Zone memory** - The original Doom's own memory allocator (`z_zone.c`). kDOOM uses
the standard `malloc` and `free` instead.

> **Next:** [Appendix 12 - Sources](appendix-12-sources.md)
