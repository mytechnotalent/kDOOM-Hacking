# Chapter 7 - map.h

> **Before you start:** [Chapter 6 - Animations, Switches and Sprites](chapter-06-animations-switches-sprites.md)
>
> **Goal:** write the header that describes a loaded Doom map in memory: its vertices, sectors, sidedefs, linedefs, BSP segments, subsectors, nodes and things, and the functions that load a map and answer geometric questions about it.
>
> **Files:** `src/map.h` lines 1-227 (the whole file)

## What you'll build

You will write `src/map.h`, the header file of the map module. A header file
(Preamble 13) is the "menu" of a module: it lists the types and functions that
other files may use, without the code that does the work. The code itself lives
in `src/map.c`, which Chapters 8 and 9 write.

When you finish this chapter you will have:

- seven flag constants (`ML_BLOCKING` ... `ML_MAPPED`) that give names to the bits
  of a linedef's `flags` field;
- eight record types: `vertex_t`, `sector_t`, `side_t`, `line_t`, `seg_t`,
  `subsector_t`, `node_t` and `thing_t`;
- one type that holds a whole map, `map_t`, and one global variable of that type,
  `g_map`;
- eight function declarations: `map_load`, `map_node_side`, `map_subsector`,
  `map_sector`, `map_other`, `map_cross`, `map_front` and `map_dist`.

Nothing in this chapter runs by itself: a header only declares things. The
example program at the end of Chapter 9 uses everything declared here to draw
the map E1M1.

## New idea: two shapes of the same data

A Doom map is stored in the WAD file as a group of lumps (Chapter 3). Each lump
is an array of fixed-size *records*: for example every vertex record is 4 bytes,
every linedef record is 14 bytes. That is the **file shape** of the data. It is
compact, it uses 16-bit integers, and records refer to each other by *index*
("this linedef starts at vertex number 0").

A program does not want to work with raw bytes and indices all the time. It
wants numbers it can compute with (`float`) and direct references (pointers) from
one record to another ("this linedef starts at *this* vertex"). That is the
**memory shape** of the data.

The original Doom had exactly this split. The file shapes are declared in
`doomdata.h` (for example `mapvertex_t` at `[DOOM doomdata.h:60]` to
`[DOOM doomdata.h:64]`) and the memory shapes in `r_defs.h` (for example
`vertex_t` ending at `[DOOM r_defs.h:76]`). `p_setup.c` converts one into the
other when a level starts (`P_SetupLevel`, `[DOOM p_setup.c:584]`).

`map.h` declares only the memory shapes. The file shapes never appear as C
types in kDOOM: `map.c` reads the bytes directly with `wad_i16` (Chapter 2),
using byte offsets. Chapter 8 lists every file record byte by byte.

### What a map is made of

Here is a short tour. Every term is explained again where its type is declared.

| Part | What it is | Lump |
|------|-----------|------|
| vertex | a point on the 2D floor plan | `VERTEXES` |
| linedef | a line between two vertices: a wall or a boundary | `LINEDEFS` |
| sidedef | one side of a linedef: its textures and which sector it faces | `SIDEDEFS` |
| sector | an area of the floor plan with one floor height, ceiling height and light | `SECTORS` |
| thing | a monster, item, decoration or player start placed in the map | `THINGS` |
| seg | a piece of a linedef, cut by the node builder | `SEGS` |
| subsector | a convex area made of segs | `SSECTORS` |
| node | one split of the BSP tree | `NODES` |

The original lump order inside a map is fixed by an enum in `doomdata.h`
`[DOOM doomdata.h:45]` to `[DOOM doomdata.h:55]`:

```c
  ML_LABEL,		// A separator, name, ExMx or MAPxx
  ML_THINGS,		// Monsters, items..
  ML_LINEDEFS,		// LineDefs, from editing
  ML_SIDEDEFS,		// SideDefs, from editing
  ML_VERTEXES,		// Vertices, edited and BSP splits generated
  ML_SEGS,		// LineSegs, from LineDefs split by BSP
  ML_SSECTORS,		// SubSectors, list of LineSegs
  ML_NODES,		// BSP nodes
  ML_SECTORS,		// Sectors, from editing
  ML_REJECT,		// LUT, sector-sector visibility
  ML_BLOCKMAP		// LUT, motion clipping, walls/grid element
```

In the shareware `doom1.wad` the map marker `E1M1` is lump number 6 and the ten
lumps after it are exactly in this order: `THINGS` (7), `LINEDEFS` (8),
`SIDEDEFS` (9), `VERTEXES` (10), `SEGS` (11), `SSECTORS` (12), `NODES` (13),
`SECTORS` (14), `REJECT` (15), `BLOCKMAP` (16). kDOOM does not use `REJECT` or
`BLOCKMAP`.

### Fixed point in Doom, float in kDOOM

The original Doom stored positions as `fixed_t`, a 32-bit integer
(`typedef int fixed_t;` at `[DOOM m_fixed.h:38]`) whose low 16 bits are a
fraction (`#define FRACBITS 16` at `[DOOM m_fixed.h:35]`). When it loads a vertex
it shifts the 16-bit file value left by 16 (`li->x = SHORT(ml->x)<<FRACBITS;` at
`[DOOM p_setup.c:146]`).

kDOOM uses `float` instead. A `float` is a real floating type `[C11 6.2.5]`. Every
16-bit integer from -32768 to 32767 can be stored in a `float` exactly, so
converting a map coordinate to `float` loses nothing (`[C11 6.3.1.4]`: if the
value being converted can be represented exactly, it is unchanged).

## The code

The file is listed in fourteen pieces, in file order.

**Listing 7.1 - `src/map.h` lines 1-28**

```c
/**
 * @file map.h
 * @brief Header for Doom-format map loading API
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

**Listing 7.2 - `src/map.h` lines 29-39**

```c

#ifndef MAP_H
#define MAP_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

```

**Listing 7.3 - `src/map.h` lines 40-54**

```c
// Linedef flag: blocks players and monsters.
#define ML_BLOCKING 1
// Linedef flag: blocks monsters only.
#define ML_BLOCKMONSTERS 2
// Linedef flag: upper texture is anchored to the front ceiling.
#define ML_DONTPEGTOP 8
// Linedef flag: lower/middle texture is anchored to the floor.
#define ML_DONTPEGBOTTOM 16
// Linedef flag: shown as a one-sided wall on the automap.
#define ML_SECRET 32
// Linedef flag: never shown on the automap.
#define ML_DONTDRAW 128
// Linedef flag: shown on the automap from the start.
#define ML_MAPPED 256

```

**Listing 7.4 - `src/map.h` lines 55-61**

```c
/**
 * @brief Map vertex
 */
typedef struct {
  float x, y; // Position in map units.
} vertex_t;

```

**Listing 7.5 - `src/map.h` lines 62-73**

```c
/**
 * @brief Map sector (heights and light change at run time)
 */
typedef struct {
  float floor, ceil;       // Current heights.
  int light, special, tag; // Light level 0..255, special, tag.
  int base_light;          // Light level from the map.
  int fflat, cflat;        // Floor and ceiling flat lumps, -1 if missing.
  bool sky;                // Ceiling is F_SKY1.
  bool busy;               // A mover is moving this sector.
} sector_t;

```

**Listing 7.6 - `src/map.h` lines 74-82**

```c
/**
 * @brief Map sidedef
 */
typedef struct {
  float xoff, yoff;  // Texture offsets.
  int top, bot, mid; // Texture indices, -1 for none.
  sector_t *sector;  // Sector this side faces.
} side_t;

```

**Listing 7.7 - `src/map.h` lines 83-93**

```c
/**
 * @brief Map linedef
 */
typedef struct {
  vertex_t *v1, *v2;       // Endpoints.
  int flags, special, tag; // ML_* flags, action special, sector tag.
  int side[2];             // Front and back sidedef, -1 for none.
  sector_t *front, *back;  // Front and back sectors, back NULL if 1-sided.
  bool mapped;             // Seen by the player (shown on the automap).
} line_t;

```

**Listing 7.8 - `src/map.h` lines 94-103**

```c
/**
 * @brief BSP segment (part of a linedef inside one subsector)
 */
typedef struct {
  vertex_t *v1, *v2; // Endpoints.
  float offset;      // Distance along the linedef to v1.
  line_t *line;      // Parent linedef.
  int side;          // 0 if on the front side of the linedef, 1 if back.
} seg_t;

```

**Listing 7.9 - `src/map.h` lines 104-110**

```c
/**
 * @brief BSP subsector (convex leaf)
 */
typedef struct {
  int count, first; // Seg count and first seg index.
} subsector_t;

```

**Listing 7.10 - `src/map.h` lines 111-118**

```c
/**
 * @brief BSP node
 */
typedef struct {
  float x, y, dx, dy; // Partition line.
  int child[2];       // Front/back child, bit 0x8000 marks a subsector.
} node_t;

```

**Listing 7.11 - `src/map.h` lines 119-126**

```c
/**
 * @brief Map thing as placed in the editor
 */
typedef struct {
  float x, y, angle; // Position and facing in degrees.
  int type, flags;   // DoomEd number and spawn flags.
} thing_t;

```

**Listing 7.12 - `src/map.h` lines 127-145**

```c
/**
 * @brief Whole loaded map
 */
typedef struct {
  vertex_t *verts;
  sector_t *sectors;
  side_t *sides;
  line_t *lines;
  seg_t *segs;
  subsector_t *subs;
  node_t *nodes;
  thing_t *things;
  int num_verts, num_sectors, num_sides, num_lines;
  int num_segs, num_subs, num_nodes, num_things;
} map_t;

// The currently loaded map.
extern map_t g_map;

```

**Listing 7.13 - `src/map.h` lines 146-222**

```c
/**
 * @brief Load a map by marker name (E1M1, MAP01, ...)
 *
 * @param name map marker lump name
 * @return true on success, false if the map or a required lump is missing
 */
bool map_load(const char *name);

/**
 * @brief Which side of a BSP node partition a point is on
 *
 * @param n node
 * @param x point x
 * @param y point y
 * @return 0 for the front child, 1 for the back child
 */
int map_node_side(const node_t *n, float x, float y);

/**
 * @brief Index of the BSP subsector containing a point
 *
 * @param x point x
 * @param y point y
 * @return subsector index
 */
int map_subsector(float x, float y);

/**
 * @brief Find the sector containing a point
 *
 * @param x point x
 * @param y point y
 * @return sector
 */
sector_t *map_sector(float x, float y);

/**
 * @brief Sector on the other side of a linedef
 *
 * @param l linedef
 * @param s sector on one side
 * @return the other sector, or NULL if one-sided or not adjacent
 */
sector_t *map_other(const line_t *l, const sector_t *s);

/**
 * @brief Where a segment crosses a linedef
 *
 * @param ax segment start x
 * @param ay segment start y
 * @param dx segment delta x
 * @param dy segment delta y
 * @param l linedef
 * @return fraction 0..1 along the segment, or -1 if they do not cross
 */
float map_cross(float ax, float ay, float dx, float dy, const line_t *l);

/**
 * @brief Whether a point is on the front (right) side of a linedef
 *
 * @param l linedef
 * @param x point x
 * @param y point y
 * @return true if on the front side
 */
bool map_front(const line_t *l, float x, float y);

/**
 * @brief Distance from a point to a linedef segment
 *
 * @param l linedef
 * @param x point x
 * @param y point y
 * @return distance in map units
 */
float map_dist(const line_t *l, float x, float y);

```

**Listing 7.14 - `src/map.h` lines 223-227**

```c
#ifdef __cplusplus
}
#endif

#endif // MAP_H
```

## Line by line

### The license header (lines 1-28)

```c
/**
 * @file map.h
 * @brief Header for Doom-format map loading API
 * @author Kevin Thomas
 * @date 2026
```

Line 1 opens a C comment with `/**`. A comment starts with `/*` and ends with
the next `*/` `[C11 6.4.9]`; the compiler throws it away. The extra `*` makes it
a *Doxygen* comment: Doxygen is a documentation tool that reads comments that
start with `/**` and the `@` commands inside them (Preamble 23).

- `@file map.h` names the file this comment documents.
- `@brief` is the one-line summary: this is the header for the map loading API.
  API ("application programming interface") means the set of functions and
  types other code is allowed to call.
- `@author` and `@date` record who wrote it and when.

```c
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

Line 6 is an empty comment line (just ` *`), used as spacing. Line 7 names the
license, the MIT License. Line 9 is the copyright line: Kevin Thomas owns the
copyright from 2026.

```c
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
```

The first paragraph of the license *grants* permission: anyone may use, copy,
change, publish and sell the code, for free, as long as the condition that
follows is met.

```c
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
```

The condition: the copyright line and this permission text must stay in every
copy.

```c
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

The disclaimer: the software comes with no warranty, and the authors are not
responsible for damage. Line 28 closes the comment with ` */`. Every source file
of kDOOM starts with this same block; only `@file` and `@brief` change.

### The include guard, includes and C++ wrapper (lines 29-39)

Line 29 is blank, separating the header comment from the code.

```c
#ifndef MAP_H
#define MAP_H
```

This is an *include guard*. `#ifndef MAP_H` means "compile what follows only if
the macro `MAP_H` is not defined yet" `[C11 6.10.1]`. The next line, `#define
MAP_H`, defines it `[C11 6.10.3]`. The first time a `.c` file includes `map.h`,
`MAP_H` is undefined, so the contents are read and `MAP_H` becomes defined. If
the same `.c` file includes `map.h` a second time (for example through another
header), the `#ifndef` is false and the whole file is skipped down to the
matching `#endif` on line 227. Without the guard the types would be declared
twice, and declaring the same `typedef` struct twice is an error.

Line 32 is blank.

```c
#include <stdbool.h>
#include <stdint.h>
```

`#include <name>` pastes in a standard header `[C11 6.10.2]`.

- `<stdbool.h>` defines `bool`, `true` and `false` `[C11 7.18]`. The header
  needs `bool` for the `sky`, `busy` and `mapped` fields and for the return
  types of `map_load` and `map_front`.
- `<stdint.h>` defines fixed-width integer types such as `uint8_t` and
  `int16_t` `[C11 7.20]`. `map.h` itself does not use them, but every kDOOM
  header includes both so the headers look the same, and a file that includes
  `map.h` can rely on them.

Line 35 is blank.

```c
#ifdef __cplusplus
extern "C" {
#endif
```

`__cplusplus` is a macro that a C++ compiler defines. The C standard says a C
compiler must *not* define it `[C11 6.10.8]` (paragraph 3: "The implementation
shall not predefine the macro `__cplusplus`"). So for a C compiler the `#ifdef`
is false and `extern "C" {` disappears. A C++ compiler sees `extern "C" {`,
which tells it that the functions declared inside use C naming, so C++ code can
link with kDOOM's C functions. The opening `{` is closed on line 224. kDOOM is
pure C, so this only matters if someone uses the header from C++.

Line 39 is blank.

### The linedef flags (lines 40-54)

Every linedef has a 16-bit `flags` field. Each *bit* of it switches one option
on or off. A bit is set when the number has a 1 in that binary position
(Preamble 2). The flags are powers of two, so each one is a single bit:

| Name | Value | Binary | Bit |
|------|-------|--------|-----|
| `ML_BLOCKING` | 1 | `0000 0000 0001` | 0 |
| `ML_BLOCKMONSTERS` | 2 | `0000 0000 0010` | 1 |
| `ML_DONTPEGTOP` | 8 | `0000 0000 1000` | 3 |
| `ML_DONTPEGBOTTOM` | 16 | `0000 0001 0000` | 4 |
| `ML_SECRET` | 32 | `0000 0010 0000` | 5 |
| `ML_DONTDRAW` | 128 | `0000 1000 0000` | 7 |
| `ML_MAPPED` | 256 | `0001 0000 0000` | 8 |

The values are the ones in the original source: `ML_BLOCKING` 1
`[DOOM doomdata.h:101]`, `ML_BLOCKMONSTERS` 2 `[DOOM doomdata.h:104]`,
`ML_DONTPEGTOP` 8 `[DOOM doomdata.h:120]`, `ML_DONTPEGBOTTOM` 16
`[DOOM doomdata.h:123]`, `ML_SECRET` 32 `[DOOM doomdata.h:126]`, `ML_DONTDRAW`
128 `[DOOM doomdata.h:132]` and `ML_MAPPED` 256 `[DOOM doomdata.h:135]`.

Two original flags are not defined here. `ML_TWOSIDED` 4 `[DOOM doomdata.h:108]`
says "this line has a back side"; kDOOM does not need it because it decides
two-sidedness from whether the linedef has a second sidedef (Chapter 8).
`ML_SOUNDBLOCK` 64 `[DOOM doomdata.h:129]` limits how far monsters hear the
player; kDOOM does not model sound propagation, so it is not used.

To test a flag you use the bitwise AND operator `&` `[C11 6.5.10]`: the result
has a 1 only where both operands have a 1. For example the automap does
`l->flags & ML_DONTDRAW` (`[kDOOM src/automap.c:112]`). If a linedef has
`flags = 129` (binary `1000 0001`, blocking and don't-draw), then
`129 & 128 = 128`, which is non-zero, so the test is true.

```c
// Linedef flag: blocks players and monsters.
#define ML_BLOCKING 1
```

Line 40 is a comment that starts with `//`, which runs to the end of the line
`[C11 6.4.9]`. Line 41 defines the macro `ML_BLOCKING` as `1` `[C11 6.10.3]`.
Wherever the code writes `ML_BLOCKING`, the preprocessor replaces it with `1`
before compiling. A blocking line stops both players and monsters, even if it is
two-sided (for example a fence). kDOOM tests it in movement
(`[kDOOM src/mobj.c:111]`).

```c
// Linedef flag: blocks monsters only.
#define ML_BLOCKMONSTERS 2
```

`ML_BLOCKMONSTERS` (2) stops monsters but lets the player through. Map makers
use it to keep monsters inside an area. kDOOM tests it at
`[kDOOM src/mobj.c:112]`.

```c
// Linedef flag: upper texture is anchored to the front ceiling.
#define ML_DONTPEGTOP 8
```

`ML_DONTPEGTOP` (8). "Pegging" decides where a wall texture is anchored
vertically. Normally the *upper* texture of a two-sided line (the strip of wall
above an opening) is anchored at its bottom, so it moves with the lower
ceiling. With this flag it is anchored to the top instead. The original comment
explains pegging at `[DOOM doomdata.h:110]` to `[DOOM doomdata.h:117]`. The
renderer uses it at `[kDOOM src/render.c:1931]` (Chapter 28).

```c
// Linedef flag: lower/middle texture is anchored to the floor.
#define ML_DONTPEGBOTTOM 16
```

`ML_DONTPEGBOTTOM` (16) anchors the lower and middle texture to the floor
instead of the ceiling. Door frames use it so their side texture does not move
when the door opens. Used at `[kDOOM src/render.c:1927]`.

```c
// Linedef flag: shown as a one-sided wall on the automap.
#define ML_SECRET 32
```

`ML_SECRET` (32): on the automap, draw this line as a solid one-sided wall even
if it is two-sided, so the map does not give away a secret door
(`[DOOM doomdata.h:125]`: "IT'S A SECRET!"). kDOOM tests it at
`[kDOOM src/automap.c:116]`.

```c
// Linedef flag: never shown on the automap.
#define ML_DONTDRAW 128
```

`ML_DONTDRAW` (128): never draw this line on the automap.

```c
// Linedef flag: shown on the automap from the start.
#define ML_MAPPED 256
```

`ML_MAPPED` (256): the line is already "seen", so the automap shows it from the
start. In the original, the engine sets this bit when the line is drawn on
screen (`[DOOM doomdata.h:134]`: "Set if already seen, thus drawn in automap").
kDOOM copies it into the separate `mapped` field of `line_t` (below).

Line 54 is blank.

### vertex_t (lines 55-61)

A **vertex** (plural *vertices*; the lump is spelled `VERTEXES`) is a point on
the map's floor plan, given by an x and a y coordinate. Doom maps are 2D plans:
x grows to the east (right), y grows to the north (up). Heights come from
sectors, not vertices.

```c
/**
 * @brief Map vertex
 */
```

A Doxygen comment above the type. `@brief Map vertex` is its one-line
description. Every type and function in kDOOM has such a block.

```c
typedef struct {
  float x, y; // Position in map units.
} vertex_t;
```

`typedef struct { ... } vertex_t;` declares a structure type with no tag name
and gives it the name `vertex_t` `[C11 6.7.2.1]` `[C11 6.7.8]`. A structure
(Preamble 11) is a record with named members. Here there are two members, `x`
and `y`, both `float`, declared in one line separated by a comma. On this
compiler `sizeof(vertex_t)` is 8: two 4-byte floats.

The file record has two 16-bit `short` values `x` and `y`
(`mapvertex_t`, `[DOOM doomdata.h:60]` to `[DOOM doomdata.h:64]`). The first
vertex of E1M1 is the 4 bytes `40 04 a0 f1`, which decode (little-endian) to
`x = 0x0440 = 1088` and `y = 0xf1a0 = -3680`. In memory it becomes
`{1088.0f, -3680.0f}`.

The `_t` suffix is a naming convention for types used all through kDOOM (and the
original Doom).

Line 61 is blank.

### sector_t (lines 62-73)

A **sector** is an area of the map with one floor height, one ceiling height,
one light level and one floor and ceiling picture. A room is usually one sector;
a staircase is one sector per step. Sectors are not drawn as polygons in the
file: a sector is "everything the sidedefs that point to it surround".

```c
/**
 * @brief Map sector (heights and light change at run time)
 */
```

The comment says that heights and light change while the game runs: doors move
ceilings, lifts move floors and lights flicker (Chapters 21-23).

```c
typedef struct {
  float floor, ceil;       // Current heights.
```

`floor` and `ceil` are the current floor and ceiling heights in map units, as
`float`. The file has them as `short` `floorheight` and `ceilingheight`
(`[DOOM doomdata.h:143]` and `[DOOM doomdata.h:144]`). The first sector of E1M1
has floor 0 and ceiling 72: a room 72 units tall.

```c
  int light, special, tag; // Light level 0..255, special, tag.
```

Three `int` members on one line:

- `light`: the current light level, 0 (black) to 255 (full bright). The file
  has `lightlevel` (`[DOOM doomdata.h:147]`). The first sector of E1M1 has
  light 160.
- `special`: a number that selects a sector effect: blinking light, damaging
  floor, secret and so on (Chapter 23). File field `special`
  (`[DOOM doomdata.h:148]`).
- `tag`: a number that links the sector to linedefs with the same tag. When the
  player uses a linedef with tag 3, every sector with tag 3 reacts (a door opens,
  a lift lowers). File field `tag` (`[DOOM doomdata.h:149]`).

```c
  int base_light;          // Light level from the map.
```

`base_light` keeps the light level from the map file. `light` may change (a
flicker effect lowers it and raises it again); effects need the original value to
return to, so the loader stores the file value twice (Chapter 8). The original
Doom stored the base level inside each light effect object instead; kDOOM keeps
it in the sector. `[kDOOM src/spec.c:579]` sets both at once:
`s->light = s->base_light = 255;`.

```c
  int fflat, cflat;        // Floor and ceiling flat lumps, -1 if missing.
```

`fflat` and `cflat` are the floor and ceiling *flats*. A flat is a 64x64 pixel
picture used for floors and ceilings (Chapter 6). The file stores the 8-character
names `floorpic` and `ceilingpic` (`[DOOM doomdata.h:145]`,
`[DOOM doomdata.h:146]`); kDOOM looks each name up once when loading and stores
the *lump index* (Chapter 2), or -1 if no lump has that name. Storing a number
instead of a name means the renderer never searches by name again.

```c
  bool sky;                // Ceiling is F_SKY1.
```

`sky` is `true` when the ceiling flat is named `F_SKY1`. In Doom that name does
not mean "draw this flat"; it means "draw the sky here". The original source
names it `SKYFLATNAME` (`#define SKYFLATNAME "F_SKY1"` at
`[DOOM r_sky.h:32]`). Only the ceiling is checked (Chapter 8).

```c
  bool busy;               // A mover is moving this sector.
```

`busy` is `true` while a mover (a door, lift, floor or ceiling action) is
changing this sector. A sector can only have one mover at a time; a second
action on a busy sector does nothing. The original kept a pointer called
`specialdata` for this (`[DOOM r_defs.h:130]`); kDOOM only needs a yes/no. It is
set at `[kDOOM src/spec.c:307]` and cleared at `[kDOOM src/spec.c:350]`.

```c
} sector_t;
```

The closing brace and the type name `sector_t`. With padding the struct is 36
bytes here: eight 4-byte members (32 bytes), two 1-byte `bool`s (34), and two
padding bytes so the next array element starts on a 4-byte boundary. A
structure may contain unnamed padding `[C11 6.7.2.1]`.

Line 73 is blank.

### side_t (lines 74-82)

A **sidedef** is one side of a linedef. A wall seen from a room is the front
sidedef of a one-sided linedef. A two-sided linedef (an opening between two
sectors) has two sidedefs, one facing each sector. A sidedef says which textures
to draw and which sector the side faces.

```c
/**
 * @brief Map sidedef
 */
```

The Doxygen description.

```c
typedef struct {
  float xoff, yoff;  // Texture offsets.
```

`xoff` and `yoff` are the texture offsets in pixels: how far to slide the
texture right (`xoff`) and down (`yoff`) on this wall. File fields
`textureoffset` and `rowoffset` (`[DOOM doomdata.h:71]`, `[DOOM doomdata.h:72]`).

```c
  int top, bot, mid; // Texture indices, -1 for none.
```

`top`, `bot` and `mid` are the three wall textures, as texture indices from
`gfx_texture` (Chapter 5), or -1 for none:

- `top` (upper texture): drawn above an opening, between the two ceilings.
- `bot` (lower texture): drawn below an opening, between the two floors
  (for example the front of a step).
- `mid` (middle texture): the wall itself on a one-sided line, or a see-through
  texture (bars, a fence) in an opening.

In the file they are 8-character names (`toptexture`, `bottomtexture`,
`midtexture`, `[DOOM doomdata.h:73]` to `[DOOM doomdata.h:75]`). The name `-`
means "no texture". The first sidedef of E1M1 has top `-`, bottom `-` and middle
`DOOR3`.

```c
  sector_t *sector;  // Sector this side faces.
```

`sector` is a *pointer* (Preamble 10) to the sector this side faces. `sector_t *`
is "address of a `sector_t`" `[C11 6.7.6.1]`. The file has a 16-bit sector
*number* (`[DOOM doomdata.h:77]`); the loader turns it into an address so code
can write `side->sector->floor` directly. The first sidedef of E1M1 faces sector
40.

```c
} side_t;
```

The struct ends. It is 32 bytes here: two floats and three ints are 20 bytes,
then 4 padding bytes so the 8-byte pointer starts at offset 24, then the
pointer.

Line 82 is blank.

### line_t (lines 83-93)

A **linedef** is a straight line between two vertices. It is a wall when it has
only a front side, and a boundary between two sectors when it has two sides.

```c
/**
 * @brief Map linedef
 */
```

The Doxygen description.

```c
typedef struct {
  vertex_t *v1, *v2;       // Endpoints.
```

`v1` and `v2` are pointers to the start and end vertex. The *direction* from
`v1` to `v2` matters: the **front** side of a linedef is on the **right** when
you stand on `v1` and look towards `v2`. Chapter 9 turns this into arithmetic.
The file stores two vertex numbers (`[DOOM doomdata.h:86]`,
`[DOOM doomdata.h:87]`). The first linedef of E1M1 goes from vertex 0
(1088, -3680) to vertex 1 (1024, -3680): it runs west. Its right-hand side, when
you face west, is the north.

```c
  int flags, special, tag; // ML_* flags, action special, sector tag.
```

- `flags`: the `ML_*` bits above (`[DOOM doomdata.h:88]`).
- `special`: the line's action, for example 1 "door open-wait-close"
  (Chapter 20). 0 means none (`[DOOM doomdata.h:89]`).
- `tag`: which sectors the action affects (`[DOOM doomdata.h:90]`).

```c
  int side[2];             // Front and back sidedef, -1 for none.
```

`side[2]` is an array of two `int`s `[C11 6.7.6.2]`: `side[0]` is the sidedef
number of the front side, `side[1]` of the back side. -1 means "no sidedef". The
file has `sidenum[2]` (`[DOOM doomdata.h:92]`), where the value 0xFFFF (-1 as
a signed short) means "none". kDOOM keeps the numbers (not pointers) because
`map_sector` in Chapter 9 indexes the sidedef array with them.

```c
  sector_t *front, *back;  // Front and back sectors, back NULL if 1-sided.
```

`front` and `back` are pointers to the sectors on each side, copied from the
sidedefs so code does not have to go through `side[]` every time. `back` is
`NULL` for a one-sided line. `NULL` is the null pointer constant from
`<stddef.h>` `[C11 7.19]`: a pointer that points to nothing. The original had
the same two fields, `frontsector` and `backsector` (`[DOOM r_defs.h:207]`,
`[DOOM r_defs.h:208]`).

```c
  bool mapped;             // Seen by the player (shown on the automap).
```

`mapped` is `true` once the player has seen the line, so the automap draws it.
The renderer sets it (`[kDOOM src/render.c:1968]`) and the automap reads it
(`[kDOOM src/automap.c:112]`). It starts as the `ML_MAPPED` bit of the file
flags (Chapter 8).

```c
} line_t;
```

The struct ends: 64 bytes on this compiler.

Line 93 is blank.

### seg_t (lines 94-103)

A **seg** (line segment) is a piece of one side of a linedef. The node builder
(a tool that a map editor runs when you save a map) cuts linedefs into
segs so that every seg lies completely inside one subsector. Each seg belongs to
one side of one linedef. The renderer draws walls seg by seg (Chapter 28).

```c
/**
 * @brief BSP segment (part of a linedef inside one subsector)
 */
```

The Doxygen description: "part of a linedef inside one subsector".

```c
typedef struct {
  vertex_t *v1, *v2; // Endpoints.
```

Start and end vertices. A seg may use vertices that the node builder added
where it split a linedef; that is why the original comment says the `VERTEXES`
lump holds vertices "edited and BSP splits generated"
(`[DOOM doomdata.h:49]`).

```c
  float offset;      // Distance along the linedef to v1.
```

`offset` is the distance, in map units, from the start of the linedef side to
`v1` of this seg. If a 256-unit linedef is cut in the middle, the second seg has
offset 128. The renderer adds it to the texture column so the texture continues
smoothly across the cut. File field `offset` (`[DOOM doomdata.h:170]`).

```c
  line_t *line;      // Parent linedef.
```

`line` points to the linedef this seg is a piece of (`[DOOM doomdata.h:168]`).

```c
  int side;          // 0 if on the front side of the linedef, 1 if back.
```

`side` is 0 if the seg runs along the front side of the linedef and 1 if it runs
along the back side (`[DOOM doomdata.h:169]`). So
`seg->line->side[seg->side]` is the sidedef number of the seg's side. A seg on
the back side runs in the opposite direction to its linedef.

The file record also has an `angle` (`[DOOM doomdata.h:167]`) that kDOOM does
not keep: it can be computed from `v1` and `v2` when needed.

```c
} seg_t;
```

The struct ends (40 bytes here).

Line 103 is blank.

### subsector_t (lines 104-110)

A **subsector** is a convex region of the map: a polygon with no dents, where
every point can see every other point. The node builder cuts the whole map into
subsectors. Each subsector lies inside one sector and is bounded by a run of
consecutive segs.

```c
/**
 * @brief BSP subsector (convex leaf)
 */
```

"convex leaf": the subsectors are the *leaves* of the BSP tree (see `node_t`).

```c
typedef struct {
  int count, first; // Seg count and first seg index.
} subsector_t;
```

`count` is how many segs the subsector has and `first` is the index of its first
seg in the seg array; its segs are `segs[first]` to `segs[first + count - 1]`.
File fields `numsegs` and `firstseg` (`[DOOM doomdata.h:155]`,
`[DOOM doomdata.h:157]`). The first subsector of E1M1 has 4 segs starting at seg
0.

Line 110 is blank.

### node_t (lines 111-118)

A **BSP tree** (binary space partitioning tree) is how Doom finds things fast.
Each **node** holds a *partition line*: an infinite line that splits a part of
the map in two. Each half is either another node (split again) or a subsector (a
leaf). To find which subsector contains a point, start at the root node, ask
"which side of the partition is the point on?", go to that child, and repeat
until you reach a subsector. Preamble 22 introduces the idea; Chapter 9 codes
it.

```c
/**
 * @brief BSP node
 */
```

The Doxygen description.

```c
typedef struct {
  float x, y, dx, dy; // Partition line.
```

The partition line starts at (`x`, `y`) and goes in the direction (`dx`, `dy`).
The original comment: "Partition line from (x,y) to x+dx,y+dy)"
(`[DOOM doomdata.h:182]`).

```c
  int child[2];       // Front/back child, bit 0x8000 marks a subsector.
```

`child[0]` is the front (right) child and `child[1]` the back (left) child. If
bit 15 (the value 0x8000 = 32768) is set, the child is a subsector, and the low
15 bits are its number. Otherwise the child is another node number. This is
`NF_SUBSECTOR` in the original (`#define NF_SUBSECTOR 0x8000` at
`[DOOM doomdata.h:178]`), and the children are `unsigned short`
(`[DOOM doomdata.h:194]`).

A real example: the root node of E1M1 is node 235 (the last one). It is

```text
x = 2176, y = -3776, dx = 0, dy = -32, child[0] = 128, child[1] = 234
```

Both children are nodes (bit 15 clear). Node 100 has children 32871 and 32872.
32871 is `0x8067`: bit 15 is set, and `0x8067 & 0x7FFF = 0x67 = 103`, so the
front child is subsector 103.

The file record also holds two bounding boxes (`bbox[2][4]`,
`[DOOM doomdata.h:190]`) used by the original renderer to skip whole subtrees.
kDOOM does not store them.

```c
} node_t;
```

The struct ends: four floats and two ints, 24 bytes.

Line 118 is blank.

### thing_t (lines 119-126)

A **thing** is anything placed in the map that is not geometry: player starts,
monsters, weapons, ammo, health, keys, lamps, barrels.

```c
/**
 * @brief Map thing as placed in the editor
 */
```

"as placed in the editor": this is the record from the map file, not a live
object. Live objects are `mobj_t` (Chapter 11), created from these records.

```c
typedef struct {
  float x, y, angle; // Position and facing in degrees.
```

`x`, `y` is the position and `angle` the direction the thing faces, in degrees:
0 east, 90 north, 180 west, 270 south. The original converts it with
`ANG45 * (mthing->angle/45)` (`[DOOM p_mobj.c:794]`). Player 1's start in E1M1
is at (1056, -3616) with angle 90: facing north.

```c
  int type, flags;   // DoomEd number and spawn flags.
```

`type` is the *DoomEd number* that says what the thing is: 1 is player 1's
start, 3004 a former human, 2001 a shotgun (Appendix 6). `flags` are the spawn
options: bit 0 (1) easy skills, bit 1 (2) medium, bit 2 (4) hard
(`MTF_EASY`, `MTF_NORMAL`, `MTF_HARD` at `[DOOM doomdef.h:140]` to
`[DOOM doomdef.h:142]`), bit 3 (8) "ambush" (`MTF_AMBUSH`,
`[DOOM doomdef.h:145]`) and bit 4 (16) multiplayer only
(`[DOOM p_mobj.c:740]`). Player 1's start has flags 7: present on all three
skill groups. The file record is `mapthing_t`, five `short`s
(`[DOOM doomdata.h:203]` to `[DOOM doomdata.h:210]`), where the flags field is
called `options`.

```c
} thing_t;
```

The struct ends (20 bytes).

Line 126 is blank.

### map_t and g_map (lines 127-145)

```c
/**
 * @brief Whole loaded map
 */
```

The Doxygen description: one structure that holds the whole loaded map.

```c
typedef struct {
  vertex_t *verts;
  sector_t *sectors;
```

`typedef struct {` starts the type. `verts` is a pointer to the first element of
an array of vertices on the heap (Preamble 12). `sectors` points to the array of
sectors.

```c
  side_t *sides;
  line_t *lines;
  seg_t *segs;
```

The arrays of sidedefs, linedefs and segs.

```c
  subsector_t *subs;
  node_t *nodes;
  thing_t *things;
```

The arrays of subsectors, nodes and things. Each pointer is the start of one
array allocated by `map.c` when the map loads (Chapter 8).

```c
  int num_verts, num_sectors, num_sides, num_lines;
  int num_segs, num_subs, num_nodes, num_things;
```

Eight counters, one per array: `num_verts` is how many elements `verts` has, and
so on. For E1M1: 467 vertices, 85 sectors, 648 sidedefs, 475 linedefs, 732
segs, 237 subsectors, 236 nodes and 138 things. (Each count is the lump size
divided by the record size; for example `LINEDEFS` is 6650 bytes and
6650 / 14 = 475.) These members have no `//` comments; the names say what they
are.

```c
} map_t;
```

The type is named `map_t`.

Line 142 is blank.

```c
// The currently loaded map.
extern map_t g_map;
```

`extern map_t g_map;` *declares* a variable named `g_map` of type `map_t`,
without creating it `[C11 6.7.1]`. `extern` gives it *external linkage*
`[C11 6.2.2]`: every file that includes `map.h` refers to the same single
object. The object itself is *defined* (created) once, in `map.c`
(`map_t g_map;` at `[kDOOM src/map.c:42]`). The `g_` prefix marks a global
variable throughout kDOOM. There is only ever one loaded map, so one global is
the simplest design: the renderer, the physics and the automap all read
`g_map` directly.

Line 145 is blank.

### The function declarations (lines 146-222)

Each declaration is a *prototype*: the return type, the name and the parameter
types `[C11 6.7.6.3]`. The code is in `map.c`. Each one has a Doxygen block that
documents it; the `.c` file repeats no comment for public functions.

```c
/**
 * @brief Load a map by marker name (E1M1, MAP01, ...)
 *
```

`map_load` loads a map, given the name of its marker lump.

```c
 * @param name map marker lump name
 * @return true on success, false if the map or a required lump is missing
```

`@param name` documents the parameter, `@return` the result: `true` if the map
loaded, `false` if the marker or a lump it needs is missing.

```c
 */
bool map_load(const char *name);
```

Line 151 closes the comment. Line 152 is the prototype: it takes a pointer to a
read-only string (`const char *`, `[C11 6.7.3]`) and returns `bool`. `const`
promises the function will not change the characters. Line 153 is blank.

```c
/**
 * @brief Which side of a BSP node partition a point is on
 *
```

`map_node_side` answers "which side of this node's partition line is the point
on?".

```c
 * @param n node
 * @param x point x
 * @param y point y
 * @return 0 for the front child, 1 for the back child
```

The parameters: the node `n` and the point (`x`, `y`). The result is 0 for the
front child and 1 for the back child, so it can be used directly as an index
into `child[]`.

```c
 */
int map_node_side(const node_t *n, float x, float y);
```

The prototype. `const node_t *n` is a pointer to a node the function will not
change. Line 163 is blank.

```c
/**
 * @brief Index of the BSP subsector containing a point
 *
```

`map_subsector` walks the BSP tree from the root to the leaf that contains the
point.

```c
 * @param x point x
 * @param y point y
 * @return subsector index
 */
int map_subsector(float x, float y);
```

It takes the point and returns the subsector *index*. Line 170 closes the
comment and line 171 is the prototype. Line 172 is blank.

```c
/**
 * @brief Find the sector containing a point
 *
```

`map_sector` answers "which sector is this point in?": used to put a monster or
the player into its sector (`[kDOOM src/mobj.c:838]`).

```c
 * @param x point x
 * @param y point y
 * @return sector
 */
sector_t *map_sector(float x, float y);
```

It returns a pointer to the sector, which the caller may change (no `const`):
the game changes sector heights through such pointers. Line 181 is blank.

```c
/**
 * @brief Sector on the other side of a linedef
 *
```

`map_other` returns the sector on the other side of a linedef from a given
sector. Specials use it to visit a sector's neighbours, for example to find the
lowest neighbouring floor for a lift (`[kDOOM src/spec.c:245]`).

```c
 * @param l linedef
 * @param s sector on one side
 * @return the other sector, or NULL if one-sided or not adjacent
 */
sector_t *map_other(const line_t *l, const sector_t *s);
```

The parameters: the linedef `l` and the known sector `s`. The result is the
other sector, or `NULL` if the line is one-sided or does not touch `s` at all.
Line 190 is blank.

```c
/**
 * @brief Where a segment crosses a linedef
 *
```

`map_cross` tests whether a moving point's path crosses a linedef, and where.
Used for movement, shots and walk-over triggers (`[kDOOM src/spec.c:1338]`).

```c
 * @param ax segment start x
 * @param ay segment start y
 * @param dx segment delta x
 * @param dy segment delta y
```

The path is a *segment*: it starts at (`ax`, `ay`) and ends at
(`ax + dx`, `ay + dy`). (`dx`, `dy`) is the *delta*, the change from start to
end.

```c
 * @param l linedef
 * @return fraction 0..1 along the segment, or -1 if they do not cross
 */
float map_cross(float ax, float ay, float dx, float dy, const line_t *l);
```

The linedef to test, and the result: a fraction from 0 to 1 that says how far
along the path the crossing is (0 at the start, 0.5 halfway, 1 at the end), or
-1 if the path does not cross the linedef. Line 201 is the prototype with five
parameters. Line 202 is blank.

```c
/**
 * @brief Whether a point is on the front (right) side of a linedef
 *
```

`map_front` answers "is the point on the front side of the linedef?". The
comment repeats the rule: the front is the right-hand side.

```c
 * @param l linedef
 * @param x point x
 * @param y point y
 * @return true if on the front side
 */
bool map_front(const line_t *l, float x, float y);
```

It returns `true` for the front side. The player can only use a switch from its
front side (`[kDOOM src/player.c:596]`). Line 212 is blank.

```c
/**
 * @brief Distance from a point to a linedef segment
 *
```

`map_dist` returns the shortest distance from a point to the linedef *segment*
(not the infinite line through it).

```c
 * @param l linedef
 * @param x point x
 * @param y point y
 * @return distance in map units
 */
float map_dist(const line_t *l, float x, float y);
```

It is used to stop things walking into walls: a thing of radius 16 must not get
closer than 16 units to a blocking linedef (`[kDOOM src/mobj.c:143]`). Line 222
is blank.

### The closing lines (lines 223-227)

```c
#ifdef __cplusplus
}
#endif
```

The end of the C++ wrapper: for a C++ compiler this closes the `extern "C" {`
of line 37; for a C compiler the `#ifdef` is false and the `}` is skipped.

Line 226 is blank.

```c
#endif // MAP_H
```

`#endif` ends the `#ifndef MAP_H` of line 30 `[C11 6.10.1]`. The comment
`// MAP_H` says which `#if` it closes, which helps in long files.

## How it fits

`map.h` is included by every module that looks at the level:

- `map.c` (Chapters 8 and 9) defines `g_map` and every function declared here.
- `game.c` calls `map_load` when a level starts (`[kDOOM src/game.c:83]`).
- `mobj.c` uses `map_sector`, `map_cross` and `map_dist` for spawning and
  movement (`[kDOOM src/mobj.c:838]`, `[kDOOM src/mobj.c:144]`,
  `[kDOOM src/mobj.c:143]`).
- `render.c` walks the BSP tree with `map_node_side`
  (`[kDOOM src/render.c:2264]`) and uses the `ML_DONTPEG*` flags.
- `spec.c` uses `map_other`, `map_cross`, `map_front` and the `busy` and
  `base_light` fields.
- `automap.c` draws `g_map.lines` using `mapped` and the flags.
- `player.c` uses `map_cross` and `map_front` to use switches.

`map.h` itself includes no other kDOOM header: it depends on nothing. (`map.c`
depends on `wad.h` and `gfx.h`; see Chapter 8.)

## Checkpoint

You can now:

- name the eight kinds of map record and say what each one is for;
- explain the difference between the file shape (`doomdata.h`, 16-bit fields,
  indices) and the memory shape (`map.h`, floats and pointers);
- test a linedef flag with `&`;
- say which side of a linedef is the front (the right side, looking from `v1`
  to `v2`);
- read a BSP child number and tell a node from a subsector by bit 0x8000.

## Exercises

1. A linedef has `flags = 0x0011`. Which `ML_*` flags are set?
2. Why does `line_t` keep both `side[2]` and the `front` / `back` pointers?
3. A BSP child is 32768. Is it a node or a subsector, and which number?
4. The `THINGS` lump of a map is 1380 bytes. How many things does the map have?
   (Use the record size of `mapthing_t`: five 16-bit values.)
5. A thing has `angle = 225`. Which direction does it face?
6. Why can `vertex_t` use `float` without losing precision compared with the
   file?
7. What would go wrong if `map.h` had no include guard and a file included it
   twice?
8. Write the test that is true when linedef `l` blocks monsters but is not
   blocking for everybody.

## Answers

1. `0x0011` = 17 = 16 + 1: `ML_DONTPEGBOTTOM` and `ML_BLOCKING`.
2. `side[]` holds the sidedef numbers, which code needs to reach the textures and
   offsets (and `map_sector` uses them); `front` and `back` are shortcuts to the
   sectors, used very often by movement, rendering and specials.
3. 32768 = 0x8000: bit 15 is set, so it is a subsector, number
   `0x8000 & 0x7FFF = 0`: subsector 0.
4. Each record is 5 x 2 = 10 bytes, so 1380 / 10 = 138 things (this is E1M1).
5. South-west (180 is west, 270 is south; 225 is halfway).
6. The file holds 16-bit integers (-32768 to 32767), and every such integer is
   exactly representable as a `float`, so the conversion is exact
   `[C11 6.3.1.4]`.
7. The `typedef struct ... vertex_t;` and the other types would be declared twice
   in the same file, which the compiler rejects as a redefinition.
8. `(l->flags & ML_BLOCKMONSTERS) && !(l->flags & ML_BLOCKING)`.

> **Next:** [Chapter 8 - Loading a Map](chapter-08-loading-a-map.md)
