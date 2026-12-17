# Chapter 8 - Loading a Map

> **Before you start:** [Chapter 7 - map.h](chapter-07-map-h.md)
>
> **Goal:** read the eight map lumps of a Doom map out of the WAD, turn every record into the in-memory types of `map.h`, and link them together with pointers.
>
> **Files:** `src/map.c` lines 1-205 and 228-268

## What you'll build

You will write the first part of `src/map.c`: everything that *loads* a map.

- `parse_fn`, a type for "a function that parses one record";
- `g_map`, the one global map;
- `u16`, a helper that reads an unsigned 16-bit index;
- eight record parsers: `parse_vertex`, `parse_sector`, `parse_side`,
  `parse_line`, `parse_seg`, `parse_sub`, `parse_node`, `parse_thing`, plus the
  helper `texture`;
- `load`, one generic function that allocates an array and runs a parser over
  every record of a lump;
- `free_map`, which frees the previous map;
- `load_geometry` and `load_bsp`, which load the lumps in the right order;
- `map_load`, the public function.

The rest of `map.c` (lines 206-227 and 269-291, the geometry functions) is
Chapter 9. After Chapter 9 you build an example that loads E1M1 with this code
and draws it.

## New idea: one loader, many parsers

Every map lump has the same shape: a flat array of records of one fixed size.
Only two things differ from lump to lump: the record size, and how one record
turns into one C structure. So kDOOM writes the loop *once* (`load`) and passes
it the part that differs as a *function pointer*: the address of a function,
stored in a variable or passed as an argument (Preamble 10). `load` calls that
function once per record.

The original Doom did not do this: it has one hand-written loop per lump,
`P_LoadVertexes` `[DOOM p_setup.c:122]`, `P_LoadSegs` `[DOOM p_setup.c:159]`,
`P_LoadSubsectors` `[DOOM p_setup.c:202]`, `P_LoadSectors`
`[DOOM p_setup.c:231]`, `P_LoadNodes` `[DOOM p_setup.c:264]`, `P_LoadThings`
`[DOOM p_setup.c:301]`, `P_LoadLineDefs` `[DOOM p_setup.c:357]` and
`P_LoadSideDefs` `[DOOM p_setup.c:438]`. Each one computes the record count the
same way, for example

```c
    numvertexes = W_LumpLength (lump) / sizeof(mapvertex_t);
```

at `[DOOM p_setup.c:131]`, allocates an array, and loops. kDOOM's `load` is that
common skeleton, and each `parse_*` is the body of one of those loops.

## The map lump records, byte by byte

Every field in every record is a 16-bit little-endian integer (read with
`wad_i16` from Chapter 2) or an 8-byte name. The byte offsets below are what
`map.c` uses. Each table matches the C structure in `doomdata.h`; since every
field is a `short` (2 bytes) or a `char[8]` (8 bytes), the structures have no
padding and the offsets follow by adding sizes.

### VERTEXES: 4 bytes (`mapvertex_t`, `[DOOM doomdata.h:60]` to `[DOOM doomdata.h:64]`)

| Offset | Size | Field |
|--------|------|-------|
| 0 | 2 | x |
| 2 | 2 | y |

### SECTORS: 26 bytes (`mapsector_t`, `[DOOM doomdata.h:141]` to `[DOOM doomdata.h:150]`)

| Offset | Size | Field |
|--------|------|-------|
| 0 | 2 | floorheight |
| 2 | 2 | ceilingheight |
| 4 | 8 | floorpic (flat name) |
| 12 | 8 | ceilingpic (flat name) |
| 20 | 2 | lightlevel |
| 22 | 2 | special |
| 24 | 2 | tag |

### SIDEDEFS: 30 bytes (`mapsidedef_t`, `[DOOM doomdata.h:69]` to `[DOOM doomdata.h:78]`)

| Offset | Size | Field |
|--------|------|-------|
| 0 | 2 | textureoffset |
| 2 | 2 | rowoffset |
| 4 | 8 | toptexture |
| 12 | 8 | bottomtexture |
| 20 | 8 | midtexture |
| 28 | 2 | sector |

### LINEDEFS: 14 bytes (`maplinedef_t`, `[DOOM doomdata.h:84]` to `[DOOM doomdata.h:93]`)

| Offset | Size | Field |
|--------|------|-------|
| 0 | 2 | v1 |
| 2 | 2 | v2 |
| 4 | 2 | flags |
| 6 | 2 | special |
| 8 | 2 | tag |
| 10 | 2 | sidenum[0] (front) |
| 12 | 2 | sidenum[1] (back, 0xFFFF if none) |

### SEGS: 12 bytes (`mapseg_t`, `[DOOM doomdata.h:163]` to `[DOOM doomdata.h:171]`)

| Offset | Size | Field |
|--------|------|-------|
| 0 | 2 | v1 |
| 2 | 2 | v2 |
| 4 | 2 | angle (not used by kDOOM) |
| 6 | 2 | linedef |
| 8 | 2 | side (0 front, 1 back) |
| 10 | 2 | offset |

### SSECTORS: 4 bytes (`mapsubsector_t`, `[DOOM doomdata.h:153]` to `[DOOM doomdata.h:158]`)

| Offset | Size | Field |
|--------|------|-------|
| 0 | 2 | numsegs |
| 2 | 2 | firstseg |

### NODES: 28 bytes (`mapnode_t`, `[DOOM doomdata.h:180]` to `[DOOM doomdata.h:196]`)

| Offset | Size | Field |
|--------|------|-------|
| 0 | 2 | x |
| 2 | 2 | y |
| 4 | 2 | dx |
| 6 | 2 | dy |
| 8 | 16 | bbox[2][4] (not used by kDOOM) |
| 24 | 2 | children[0] (front) |
| 26 | 2 | children[1] (back) |

### THINGS: 10 bytes (`mapthing_t`, `[DOOM doomdata.h:203]` to `[DOOM doomdata.h:210]`)

| Offset | Size | Field |
|--------|------|-------|
| 0 | 2 | x |
| 2 | 2 | y |
| 4 | 2 | angle |
| 6 | 2 | type |
| 8 | 2 | options (kDOOM: flags) |

### Real records from E1M1

These bytes were read from `wad/doom1.wad` (the `E1M1` marker is lump 6; its
`VERTEXES` lump starts at byte 94972, `LINEDEFS` at 68880, and so on). Each
line shows the first record of a lump in hexadecimal, then its decoded values.

```text
VERTEXES  40 04 a0 f1                      x=1088 y=-3680
LINEDEFS  00 00 01 00 01 00 00 00 00 00 00 00 ff ff
                                           v1=0 v2=1 flags=1 special=0 tag=0
                                           side0=0 side1=0xFFFF (none)
SIDEDEFS  00 00 00 00 2d 00 00 00 00 00 00 00 2d 00 00 00
          00 00 00 00 44 4f 4f 52 33 00 00 00 28 00
                                           xoff=0 yoff=0 top="-" bottom="-"
                                           mid="DOOR3" sector=40
SECTORS   00 00 48 00 46 4c 4f 4f 52 34 5f 38 43 45 49 4c
          33 5f 35 00 a0 00 00 00 00 00
                                           floor=0 ceil=72 floorpic="FLOOR4_8"
                                           ceilpic="CEIL3_5" light=160
                                           special=0 tag=0
SEGS      7b 00 7c 00 00 40 98 00 00 00 00 00
                                           v1=123 v2=124 angle=0x4000
                                           linedef=152 side=0 offset=0
SSECTORS  04 00 00 00                      count=4 first=0
THINGS    20 04 e0 f1 5a 00 01 00 07 00    x=1056 y=-3616 angle=90
                                           type=1 flags=7
```

Two details are worth noticing now, because the code handles them:

- The floor name `FLOOR4_8` fills all 8 bytes, so there is **no NUL byte**
  after it: the next byte is the `C` of `CEIL3_5`. A name field is not a C
  string. Code must never pass it to a function that reads until a NUL, such as
  `strcmp`, without first copying it into a 9-byte buffer.
- The back sidedef of the first linedef is `ff ff`. Read as a signed 16-bit
  number that is -1; read as unsigned it is 65535 (0xFFFF). Both mean "no back
  side".

### The loading order matters

Records refer to other records, and kDOOM turns the references into pointers
while parsing. A pointer into an array can only be made once that array exists.
So:

- sidedefs point to sectors: load `SECTORS` before `SIDEDEFS`;
- linedefs point to vertices and read their sidedefs' sectors: load `VERTEXES`
  and `SIDEDEFS` before `LINEDEFS`;
- segs point to vertices and linedefs: load `LINEDEFS` before `SEGS`.

The original makes the same point in `P_SetupLevel` with the comment "note: most
of this ordering is important" before the calls
`[DOOM p_setup.c:650]` to `[DOOM p_setup.c:657]`:

```c
    P_LoadVertexes (lumpnum+ML_VERTEXES);
    P_LoadSectors (lumpnum+ML_SECTORS);
    P_LoadSideDefs (lumpnum+ML_SIDEDEFS);

    P_LoadLineDefs (lumpnum+ML_LINEDEFS);
    P_LoadSubsectors (lumpnum+ML_SSECTORS);
    P_LoadNodes (lumpnum+ML_NODES);
    P_LoadSegs (lumpnum+ML_SEGS);
```

and loads the things last (`[DOOM p_setup.c:664]`). kDOOM uses the order
vertices, sectors, sidedefs, linedefs, then segs, subsectors, nodes, things.

## C ideas used in this chapter

- **Function pointer types.** `void (*f)(void *, const uint8_t *)` declares `f`
  as a pointer to a function taking those two parameters and returning nothing
  `[C11 6.7.6.3]`. `typedef` gives such a type a short name `[C11 6.7.8]`. The
  name of a function, used in an expression, is converted to a pointer to that
  function `[C11 6.3.2.1]` (paragraph 4), and a function can be called through a
  pointer with the normal call syntax `[C11 6.5.2.2]`.
- **`void *`.** A pointer to `void` can be converted to or from a pointer to any
  object type `[C11 6.3.2.3]` (paragraph 1). In C this happens without a cast on
  assignment, so `vertex_t *v = dst;` is valid when `dst` is `void *`.
- **Compound literals.** `(sector_t){a, b, c}` creates an unnamed `sector_t`
  object whose members are set from the list `[C11 6.5.2.5]`. Without
  designators the values go into the members in declaration order
  `[C11 6.7.9]` (paragraph 17), an inner `{...}` initializes an inner array
  (paragraph 20), and members with no value become zero (paragraph 21).
  Assigning the literal to `*s` copies every member at once `[C11 6.5.16.1]`.
- **Integer division** discards the fraction `[C11 6.5.5]` (paragraph 6):
  `6650 / 14` is `475`, and `15 / 14` would be `1`.
- **`calloc` and `free`.** `calloc(n, size)` allocates `n` elements of `size`
  bytes, all bits zero, or returns a null pointer if it cannot
  `[C11 7.22.3.2]`. `free(p)` releases it, and `free(NULL)` does nothing
  `[C11 7.22.3.3]`.

## The code

**Listing 8.1 - `src/map.c` lines 1-29**

```c
/**
 * @file map.c
 * @brief Implementation of Doom-format map loading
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

**Listing 8.2 - `src/map.c` lines 30-43**

```c
#include "map.h"
#include "gfx.h"
#include "wad.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Parser for one map lump record
 */
typedef void (*parse_fn)(void *dst, const uint8_t *r);

map_t g_map;

```

**Listing 8.3 - `src/map.c` lines 44-51**

```c
/**
 * @brief Read an unsigned 16-bit map index
 *
 * @param p pointer to 2 bytes
 * @return value 0..65535
 */
static int u16(const uint8_t *p) { return wad_i16(p) & 0xFFFF; }

```

**Listing 8.4 - `src/map.c` lines 52-63**

```c
/**
 * @brief Parse a VERTEXES record
 *
 * @param dst vertex_t
 * @param r 4-byte record
 */
static void parse_vertex(void *dst, const uint8_t *r) {
  vertex_t *v = dst;
  v->x = (float)wad_i16(r);
  v->y = (float)wad_i16(r + 2);
}

```

**Listing 8.5 - `src/map.c` lines 64-79**

```c
/**
 * @brief Parse a SECTORS record
 *
 * @param dst sector_t
 * @param r 26-byte record
 */
static void parse_sector(void *dst, const uint8_t *r) {
  sector_t *s = dst;
  char cname[9];
  wad_name(cname, (const char *)r + 12);
  *s = (sector_t){(float)wad_i16(r), (float)wad_i16(r + 2), wad_i16(r + 20),
                  wad_i16(r + 22), wad_i16(r + 24), wad_i16(r + 20),
                  wad_find((const char *)r + 4), wad_find(cname),
                  strcmp(cname, "F_SKY1") == 0, false};
}

```

**Listing 8.6 - `src/map.c` lines 80-91**

```c
/**
 * @brief Look up a texture by its raw 8-byte sidedef name
 *
 * @param raw name bytes, not NUL-terminated
 * @return texture index or -1
 */
static int texture(const uint8_t *raw) {
  char name[9];
  wad_name(name, (const char *)raw);
  return gfx_texture(name);
}

```

**Listing 8.7 - `src/map.c` lines 92-104**

```c
/**
 * @brief Parse a SIDEDEFS record
 *
 * @param dst side_t
 * @param r 30-byte record
 */
static void parse_side(void *dst, const uint8_t *r) {
  side_t *s = dst;
  *s = (side_t){(float)wad_i16(r), (float)wad_i16(r + 2), texture(r + 4),
                texture(r + 12), texture(r + 20),
                &g_map.sectors[u16(r + 28)]};
}

```

**Listing 8.8 - `src/map.c` lines 105-121**

```c
/**
 * @brief Parse a LINEDEFS record
 *
 * @param dst line_t
 * @param r 14-byte record
 */
static void parse_line(void *dst, const uint8_t *r) {
  line_t *l = dst;
  int s0 = u16(r + 10), s1 = u16(r + 12);
  *l = (line_t){&g_map.verts[u16(r)], &g_map.verts[u16(r + 2)],
                wad_i16(r + 4), wad_i16(r + 6), wad_i16(r + 8),
                {s0 == 0xFFFF ? -1 : s0, s1 == 0xFFFF ? -1 : s1},
                g_map.sides[s0].sector,
                s1 == 0xFFFF ? NULL : g_map.sides[s1].sector,
                (wad_i16(r + 4) & ML_MAPPED) != 0};
}

```

**Listing 8.9 - `src/map.c` lines 122-134**

```c
/**
 * @brief Parse a SEGS record
 *
 * @param dst seg_t
 * @param r 12-byte record
 */
static void parse_seg(void *dst, const uint8_t *r) {
  seg_t *s = dst;
  *s = (seg_t){&g_map.verts[u16(r)], &g_map.verts[u16(r + 2)],
               (float)wad_i16(r + 10), &g_map.lines[u16(r + 6)],
               wad_i16(r + 8)};
}

```

**Listing 8.10 - `src/map.c` lines 135-146**

```c
/**
 * @brief Parse an SSECTORS record
 *
 * @param dst subsector_t
 * @param r 4-byte record
 */
static void parse_sub(void *dst, const uint8_t *r) {
  subsector_t *s = dst;
  s->count = u16(r);
  s->first = u16(r + 2);
}

```

**Listing 8.11 - `src/map.c` lines 147-159**

```c
/**
 * @brief Parse a NODES record
 *
 * @param dst node_t
 * @param r 28-byte record
 */
static void parse_node(void *dst, const uint8_t *r) {
  node_t *n = dst;
  *n = (node_t){(float)wad_i16(r), (float)wad_i16(r + 2),
                (float)wad_i16(r + 4), (float)wad_i16(r + 6),
                {u16(r + 24), u16(r + 26)}};
}

```

**Listing 8.12 - `src/map.c` lines 160-171**

```c
/**
 * @brief Parse a THINGS record
 *
 * @param dst thing_t
 * @param r 10-byte record
 */
static void parse_thing(void *dst, const uint8_t *r) {
  thing_t *t = dst;
  *t = (thing_t){(float)wad_i16(r), (float)wad_i16(r + 2),
                 (float)wad_i16(r + 4), wad_i16(r + 6), wad_i16(r + 8)};
}

```

**Listing 8.13 - `src/map.c` lines 172-192**

```c
/**
 * @brief Allocate and parse every record of one map lump
 *
 * @param m map marker lump index
 * @param name lump name
 * @param rec record size in bytes
 * @param elem parsed element size in bytes
 * @param count receives the record count
 * @param parse record parser
 * @return zeroed heap array (at least one element)
 */
static void *load(int m, const char *name, int rec, size_t elem, int *count,
                  parse_fn parse) {
  const lump_t *l = wad_map_lump(m, name);
  *count = l ? l->size / rec : 0;
  uint8_t *out = calloc((size_t)*count + 1, elem);
  for (int i = 0; i < *count; ++i)
    parse(out + elem * (size_t)i, l->data + i * rec);
  return out;
}

```

**Listing 8.14 - `src/map.c` lines 193-205**

```c
/**
 * @brief Free every array of the previous map
 */
static void free_map(void) {
  free(g_map.verts);
  free(g_map.sectors);
  free(g_map.sides);
  free(g_map.lines);
  free(g_map.segs);
  free(g_map.subs);
  free(g_map.nodes);
  free(g_map.things);
}
```

Lines 206-227 (the BSP lookups and `map_other`) are in Chapter 9. The loading
code continues at line 228:

**Listing 8.15 - `src/map.c` lines 228-244**

```c

/**
 * @brief Load vertices, sectors, sidedefs and linedefs
 *
 * @param m map marker lump index
 */
static void load_geometry(int m) {
  g_map.verts = load(m, "VERTEXES", 4, sizeof(vertex_t), &g_map.num_verts,
                     parse_vertex);
  g_map.sectors = load(m, "SECTORS", 26, sizeof(sector_t), &g_map.num_sectors,
                       parse_sector);
  g_map.sides = load(m, "SIDEDEFS", 30, sizeof(side_t), &g_map.num_sides,
                     parse_side);
  g_map.lines = load(m, "LINEDEFS", 14, sizeof(line_t), &g_map.num_lines,
                     parse_line);
}

```

**Listing 8.16 - `src/map.c` lines 245-259**

```c
/**
 * @brief Load segs, subsectors, nodes and things
 *
 * @param m map marker lump index
 */
static void load_bsp(int m) {
  g_map.segs = load(m, "SEGS", 12, sizeof(seg_t), &g_map.num_segs, parse_seg);
  g_map.subs = load(m, "SSECTORS", 4, sizeof(subsector_t), &g_map.num_subs,
                    parse_sub);
  g_map.nodes = load(m, "NODES", 28, sizeof(node_t), &g_map.num_nodes,
                     parse_node);
  g_map.things = load(m, "THINGS", 10, sizeof(thing_t), &g_map.num_things,
                      parse_thing);
}

```

**Listing 8.17 - `src/map.c` lines 260-268**

```c
bool map_load(const char *name) {
  int m = wad_find(name);
  if (m < 0 || !wad_map_lump(m, "SSECTORS") || !wad_map_lump(m, "NODES"))
    return false;
  free_map();
  load_geometry(m);
  load_bsp(m);
  return g_map.num_subs > 0;
}
```

Lines 269-291 (`map_cross`, `map_front`, `map_dist`) are in Chapter 9.

## Line by line

### The license header (lines 1-29)

```c
/**
 * @file map.c
 * @brief Implementation of Doom-format map loading
 * @author Kevin Thomas
 * @date 2026
```

A Doxygen comment `[C11 6.4.9]`: the file is `map.c`, and `@brief` says it is
the implementation of map loading. Same author and date as every kDOOM file.

```c
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

The MIT License and the copyright line, as in Chapter 7.

```c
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
```

The permission grant and its one condition: keep this notice in copies.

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

The no-warranty disclaimer. Line 28 closes the comment. Line 29 is blank.

### Includes, the parser type and g_map (lines 30-43)

```c
#include "map.h"
#include "gfx.h"
#include "wad.h"
```

The kDOOM headers, in quotes so the compiler looks in the file's own folder
first `[C11 6.10.2]`:

- `map.h` comes first: a module includes its own header first, so the compiler
  checks that the header is complete on its own, and the definitions below match
  the declarations.
- `gfx.h` provides `gfx_texture` (Chapter 4), used to turn texture names into
  texture numbers.
- `wad.h` provides `wad_find`, `wad_map_lump`, `wad_name` and `wad_i16`
  (Chapter 2).

So `map.c` cannot be compiled or linked alone: it needs `wad.c` and `gfx.c`
too. The Chapter 9 example compiles all three.

```c
#include <math.h>
#include <stdlib.h>
#include <string.h>
```

Standard headers:

- `<math.h>` `[C11 7.12]` for `fabsf`, `fmaxf` and `hypotf`, which are used by
  the geometry functions in Chapter 9;
- `<stdlib.h>` for `calloc` and `free` `[C11 7.22.3]`;
- `<string.h>` for `strcmp`.

Line 36 is blank.

```c
/**
 * @brief Parser for one map lump record
 */
```

The Doxygen comment for the type on the next line.

```c
typedef void (*parse_fn)(void *dst, const uint8_t *r);
```

Read it from the name outwards. `(*parse_fn)` : `parse_fn` is a pointer.
`(void *dst, const uint8_t *r)` : to a function taking a `void *` and a pointer
to read-only bytes. `void` at the front: the function returns nothing. The
`typedef` in front makes `parse_fn` the name of this pointer type instead of a
variable `[C11 6.7.8]` `[C11 6.7.6.3]`.

Why `void *dst`? Each parser fills a different structure type (`vertex_t`,
`sector_t`, ...). For one pointer type to hold all eight parsers, their first
parameter must have the same type. `void *` is the C type for "pointer to some
object of a type I will name later" `[C11 6.3.2.3]`. Each parser converts it
back to its real type on its first line.

`r` is the address of the first byte of one record inside the WAD buffer.

Line 41 is blank.

```c
map_t g_map;
```

The *definition* of the global map declared `extern` in `map.h`. This line
creates the object. It has static storage duration (it exists for the whole run)
and no initializer, so every member starts as zero: every pointer is a null
pointer and every count is 0 `[C11 6.7.9]` (paragraph 10). That fact matters in
`free_map`. Line 43 is blank.

### u16 (lines 44-51)

```c
/**
 * @brief Read an unsigned 16-bit map index
 *
 * @param p pointer to 2 bytes
 * @return value 0..65535
 */
```

The Doxygen block: read an *unsigned* 16-bit map index, giving 0 to 65535.

```c
static int u16(const uint8_t *p) { return wad_i16(p) & 0xFFFF; }
```

`static` makes `u16` private to `map.c` (internal linkage, `[C11 6.2.2]`), so
its short name cannot clash with another file. The whole body fits on the line.

`wad_i16(p)` reads two bytes as a *signed* 16-bit number and returns it as an
`int` (Chapter 2): bytes `ff ff` give -1, bytes `00 80` give -32768. `& 0xFFFF`
keeps only the low 16 bits `[C11 6.5.10]`. GCC stores `int` in two's
complement, where -1 is all ones (`0xFFFFFFFF`), so `-1 & 0xFFFF` is
`0x0000FFFF` = 65535, and `-32768 & 0xFFFF` is 32768.

Why not just use the signed value? Indices are never negative. A big map (made
in a map editor, for example) can have more than 32767 sidedefs or
vertices, and those indices would read as negative signed numbers. Reading them
unsigned doubles the usable range. The original read them as signed `short`
(for example `li->v1 = &vertexes[SHORT(ml->v1)];` at `[DOOM p_setup.c:178]`),
which limits vanilla maps to 32767.

The same trick gives node children their 0x8000 bit: as unsigned values, a
subsector child such as 32871 stays 32871 instead of becoming -32665.

Line 51 is blank.

### parse_vertex (lines 52-63)

```c
/**
 * @brief Parse a VERTEXES record
 *
 * @param dst vertex_t
 * @param r 4-byte record
 */
```

The Doxygen block: `dst` is a `vertex_t` and `r` a 4-byte record.

```c
static void parse_vertex(void *dst, const uint8_t *r) {
```

The definition has exactly the shape of `parse_fn`, so `parse_vertex` can be
passed where a `parse_fn` is expected.

```c
  vertex_t *v = dst;
```

Converts `dst` back to the real type: `v` now points at the `vertex_t` to fill.
No cast is needed for `void *` `[C11 6.3.2.3]`.

```c
  v->x = (float)wad_i16(r);
  v->y = (float)wad_i16(r + 2);
```

Reads x from bytes 0-1 and y from bytes 2-3 and converts each to `float` with the
cast `(float)` `[C11 6.5.4]`. For the first E1M1 vertex (`40 04 a0 f1`):
`wad_i16(r)` is `0x0440` = 1088, `wad_i16(r + 2)` is `0xf1a0`, which as a signed
16-bit number is 0xf1a0 - 0x10000 = 61856 - 65536 = -3680. So the vertex is
(1088.0, -3680.0). The original does the same with a shift into fixed point:
`li->x = SHORT(ml->x)<<FRACBITS;` `[DOOM p_setup.c:146]`.

```c
}
```

The function ends. Line 63 is blank.

### parse_sector (lines 64-79)

```c
/**
 * @brief Parse a SECTORS record
 *
 * @param dst sector_t
 * @param r 26-byte record
 */
```

The Doxygen block: a 26-byte `SECTORS` record.

```c
static void parse_sector(void *dst, const uint8_t *r) {
  sector_t *s = dst;
```

The definition, and `s`, the `sector_t` to fill.

```c
  char cname[9];
  wad_name(cname, (const char *)r + 12);
```

`cname` is a 9-byte local buffer for the ceiling flat name. `wad_name`
(Chapter 2) copies at most 8 characters from `r + 12`, converts them to upper
case and pads with NUL bytes, so `cname` is always a proper C string. For the
first sector: `CEIL3_5` followed by two NUL bytes.

The cast `(const char *)` is needed because `r + 12` is a `const uint8_t *` and
`wad_name` takes `const char *`; C does not convert between these two pointer
types by itself.

```c
  *s = (sector_t){(float)wad_i16(r), (float)wad_i16(r + 2), wad_i16(r + 20),
```

The start of a compound literal `(sector_t){...}` `[C11 6.5.2.5]` that is
assigned to `*s` in one go. The values go into the members of `sector_t` in
order (`[C11 6.7.9]` paragraph 17):

1. `floor` = `(float)wad_i16(r)`: bytes 0-1, floor height. 0 for the first
   sector.
2. `ceil` = `(float)wad_i16(r + 2)`: ceiling height. 72.
3. `light` = `wad_i16(r + 20)`: light level. 160.

```c
                  wad_i16(r + 22), wad_i16(r + 24), wad_i16(r + 20),
```

4. `special` = `wad_i16(r + 22)`.
5. `tag` = `wad_i16(r + 24)`.
6. `base_light` = `wad_i16(r + 20)` again: the map's light level, kept
   unchanged while `light` varies (Chapter 7).

```c
                  wad_find((const char *)r + 4), wad_find(cname),
```

7. `fflat` = `wad_find((const char *)r + 4)`: the lump index of the floor flat.
   It is safe to pass the raw field here, even though `FLOOR4_8` has no NUL
   after it, because `wad_find` copies the name with `wad_name`, which stops
   after 8 characters (Chapter 3). -1 if no lump has that name.
8. `cflat` = `wad_find(cname)`: the lump index of the ceiling flat.

The original did the same with `R_FlatNumForName`
(`ss->floorpic = R_FlatNumForName(ms->floorpic);` at `[DOOM p_setup.c:249]`),
which looks up the name with `W_CheckNumForName` and returns its distance from
the `F_START` marker (`[DOOM r_data.c:672]` to `[DOOM r_data.c:685]`). It stops
the game with an error if the flat is missing; kDOOM stores -1 and the renderer
skips the flat.

```c
                  strcmp(cname, "F_SKY1") == 0, false};
```

9. `sky` = `strcmp(cname, "F_SKY1") == 0`. `strcmp` returns 0 when the two
   strings are equal; `== 0` turns that into the `int` 1 (equal) or 0
   `[C11 6.5.9]`, which converts to the `bool` `true` or `false`
   `[C11 6.3.1.2]`. Using `cname` (upper-cased, NUL-terminated) makes this safe
   and case-insensitive. For the first sector, `CEIL3_5` is not `F_SKY1`, so
   `sky` is `false`.
10. `busy` = `false`: no mover is running yet.

`};` closes the literal and the statement; the whole 36-byte structure is copied
into `*s` `[C11 6.5.16.1]`.

```c
}
```

The function ends. Line 79 is blank.

### texture (lines 80-91)

```c
/**
 * @brief Look up a texture by its raw 8-byte sidedef name
 *
 * @param raw name bytes, not NUL-terminated
 * @return texture index or -1
 */
```

The Doxygen block: look up a wall texture from the raw 8 name bytes of a
sidedef. "not NUL-terminated" is the warning from the byte tables above.

```c
static int texture(const uint8_t *raw) {
  char name[9];
```

`texture` takes the raw bytes and returns an `int`. `name` is a 9-byte buffer.

```c
  wad_name(name, (const char *)raw);
  return gfx_texture(name);
```

`wad_name` makes a clean, upper-case, NUL-terminated copy; `gfx_texture`
(Chapter 5) returns the texture's index, or -1 if no texture has that name. The
name `-` ("no texture") is not the name of any texture, so it gives -1. The
original instead returned texture 0 for `-` (`if (name[0] == '-') return 0;`,
`[DOOM r_data.c:701]` in `R_CheckTextureNumForName`, which starts at
`[DOOM r_data.c:696]`). kDOOM uses -1, so texture 0 is a normal texture and
"none" is clearly different.

```c
}
```

The function ends. Line 91 is blank.

### parse_side (lines 92-104)

```c
/**
 * @brief Parse a SIDEDEFS record
 *
 * @param dst side_t
 * @param r 30-byte record
 */
```

The Doxygen block: a 30-byte `SIDEDEFS` record.

```c
static void parse_side(void *dst, const uint8_t *r) {
  side_t *s = dst;
```

The definition, and `s`, the `side_t` to fill.

```c
  *s = (side_t){(float)wad_i16(r), (float)wad_i16(r + 2), texture(r + 4),
```

A compound literal in `side_t` member order:

1. `xoff` = bytes 0-1 as `float`;
2. `yoff` = bytes 2-3;
3. `top` = `texture(r + 4)`: upper texture name at bytes 4-11.

```c
                texture(r + 12), texture(r + 20),
```

4. `bot` = `texture(r + 12)`: lower texture, bytes 12-19;
5. `mid` = `texture(r + 20)`: middle texture, bytes 20-27.

```c
                &g_map.sectors[u16(r + 28)]};
```

6. `sector` = `&g_map.sectors[u16(r + 28)]`: the sector number at bytes 28-29,
   turned into the address of that element of the sector array. `&a[i]` is the
   address of element `i` `[C11 6.5.3.2]`. This only works because the sectors
   are already loaded (see "The loading order matters"). There is no range
   check: a sidedef that names a sector that does not exist would point outside
   the array. Node builders and editors produce valid numbers; kDOOM trusts
   them.

For the first sidedef of E1M1: `{0, 0, -1, -1, texture("DOOR3"), &sectors[40]}`.
The original does the same in `P_LoadSideDefs`
(`sd->sector = &sectors[SHORT(msd->sector)];` at `[DOOM p_setup.c:459]`).

```c
}
```

The function ends. Line 104 is blank.

### parse_line (lines 105-121)

```c
/**
 * @brief Parse a LINEDEFS record
 *
 * @param dst line_t
 * @param r 14-byte record
 */
```

The Doxygen block: a 14-byte `LINEDEFS` record.

```c
static void parse_line(void *dst, const uint8_t *r) {
  line_t *l = dst;
```

The definition, and `l`, the `line_t` to fill.

```c
  int s0 = u16(r + 10), s1 = u16(r + 12);
```

Reads the two sidedef numbers, unsigned, into `s0` (front) and `s1` (back). For
the first E1M1 linedef: `s0 = 0`, `s1 = 0xFFFF` = 65535.

```c
  *l = (line_t){&g_map.verts[u16(r)], &g_map.verts[u16(r + 2)],
```

The compound literal begins, in `line_t` member order:

1. `v1` = `&g_map.verts[u16(r)]`: address of the start vertex (vertex 0);
2. `v2` = `&g_map.verts[u16(r + 2)]`: address of the end vertex (vertex 1).

```c
                wad_i16(r + 4), wad_i16(r + 6), wad_i16(r + 8),
```

3. `flags` = bytes 4-5 (1: `ML_BLOCKING`);
4. `special` = bytes 6-7 (0);
5. `tag` = bytes 8-9 (0).

```c
                {s0 == 0xFFFF ? -1 : s0, s1 == 0xFFFF ? -1 : s1},
```

6. `side` = `{...}`: the inner braces initialize the two-element array `side`
   `[C11 6.7.9]` (paragraph 20). Each element uses the conditional operator
   `cond ? a : b` `[C11 6.5.15]`: if the number is 0xFFFF the result is -1
   ("none"), otherwise the number itself. For the first linedef: `{0, -1}`.

```c
                g_map.sides[s0].sector,
```

7. `front` = `g_map.sides[s0].sector`: the sector the front sidedef faces. This
   assumes every linedef has a front sidedef, which every valid Doom map has
   (an editor will not save a linedef without one). For the first linedef that
   is sector 40.

```c
                s1 == 0xFFFF ? NULL : g_map.sides[s1].sector,
```

8. `back` = `NULL` if there is no back sidedef, else the back sidedef's sector.
   The original does exactly this in `P_LoadLineDefs`
   (`ld->frontsector = sides[ld->sidenum[0]].sector;` at `[DOOM p_setup.c:421]`
   and `ld->backsector = sides[ld->sidenum[1]].sector;` at
   `[DOOM p_setup.c:426]`, with `-1` meaning none,
   `[DOOM p_setup.c:418]`).

```c
                (wad_i16(r + 4) & ML_MAPPED) != 0};
```

9. `mapped` = whether bit `ML_MAPPED` (256) is set in the flags. `&` keeps that
   bit; `!= 0` turns "some non-zero number" into 1 or 0 `[C11 6.5.9]`. For the
   first linedef, `1 & 256` is 0, so `mapped` is `false`.

`};` ends the literal and the assignment.

```c
}
```

The function ends. Line 121 is blank.

The first E1M1 linedef becomes: from (1088, -3680) to (1024, -3680), blocking,
no special, front sector 40, no back sector: a one-sided wall.

### parse_seg (lines 122-134)

```c
/**
 * @brief Parse a SEGS record
 *
 * @param dst seg_t
 * @param r 12-byte record
 */
```

The Doxygen block: a 12-byte `SEGS` record.

```c
static void parse_seg(void *dst, const uint8_t *r) {
  seg_t *s = dst;
```

The definition, and `s`, the `seg_t` to fill.

```c
  *s = (seg_t){&g_map.verts[u16(r)], &g_map.verts[u16(r + 2)],
```

1. `v1` = address of vertex `u16(r)` (123 for the first seg);
2. `v2` = address of vertex `u16(r + 2)` (124).

Bytes 4-5, the angle (`0x4000` for the first seg), are skipped.

```c
               (float)wad_i16(r + 10), &g_map.lines[u16(r + 6)],
```

3. `offset` = bytes 10-11 as `float` (0);
4. `line` = address of linedef `u16(r + 6)` (152).

Note the order: in the file the linedef (6) comes before the offset (10), but
in `seg_t` the offset comes first, so the code reads them in the order of the
structure.

```c
               wad_i16(r + 8)};
```

5. `side` = bytes 8-9: 0 if the seg is on the linedef's front side, 1 if on its
   back side (0 here).

`};` ends the literal. The original stores the side's sidedef and sectors in
each seg instead (`li->sidedef = &sides[ldef->sidenum[side]];` at
`[DOOM p_setup.c:187]`); kDOOM keeps just the number and looks them up through
the linedef when needed (Chapter 9).

```c
}
```

The function ends. Line 134 is blank.

### parse_sub (lines 135-146)

```c
/**
 * @brief Parse an SSECTORS record
 *
 * @param dst subsector_t
 * @param r 4-byte record
 */
```

The Doxygen block: a 4-byte `SSECTORS` record.

```c
static void parse_sub(void *dst, const uint8_t *r) {
  subsector_t *s = dst;
```

The definition, and `s`, the `subsector_t` to fill.

```c
  s->count = u16(r);
  s->first = u16(r + 2);
```

`count` from bytes 0-1 and `first` from bytes 2-3, both unsigned. For the first
subsector: 4 segs starting at seg 0. The original:
`ss->numlines = SHORT(ms->numsegs);` and `ss->firstline = SHORT(ms->firstseg);`
(`[DOOM p_setup.c:219]`, `[DOOM p_setup.c:220]`).

```c
}
```

The function ends. Line 146 is blank.

### parse_node (lines 147-159)

```c
/**
 * @brief Parse a NODES record
 *
 * @param dst node_t
 * @param r 28-byte record
 */
```

The Doxygen block: a 28-byte `NODES` record.

```c
static void parse_node(void *dst, const uint8_t *r) {
  node_t *n = dst;
```

The definition, and `n`, the `node_t` to fill.

```c
  *n = (node_t){(float)wad_i16(r), (float)wad_i16(r + 2),
```

The partition line's start: `x` from bytes 0-1 and `y` from bytes 2-3.

```c
                (float)wad_i16(r + 4), (float)wad_i16(r + 6),
```

Its direction: `dx` from bytes 4-5, `dy` from bytes 6-7.

```c
                {u16(r + 24), u16(r + 26)}};
```

The two children, as an inner `{...}` for the `child` array, read unsigned from
bytes 24-25 and 26-27. Bytes 8-23 (the two bounding boxes) are skipped. The
original copies children the same way
(`no->children[j] = SHORT(mn->children[j]);` at `[DOOM p_setup.c:288]`) and
stores them as `unsigned short`, which is why kDOOM reads them with `u16`.

E1M1's root node (the last of 236, node 235) has these 28 bytes:

```text
80 08 40 f1 00 00 e0 ff 00 f8 20 f0 00 fd 80 08
00 f8 00 ed 80 08 e0 0e 80 00 ea 00
```

so `x = 0x0880 = 2176`, `y = 0xf140 = -3776`, `dx = 0`, `dy = 0xffe0 = -32`,
`child[0] = 0x0080 = 128`, `child[1] = 0x00ea = 234`. The partition is a
vertical line at x = 2176, pointing south.

```c
}
```

The function ends. Line 159 is blank.

### parse_thing (lines 160-171)

```c
/**
 * @brief Parse a THINGS record
 *
 * @param dst thing_t
 * @param r 10-byte record
 */
```

The Doxygen block: a 10-byte `THINGS` record.

```c
static void parse_thing(void *dst, const uint8_t *r) {
  thing_t *t = dst;
```

The definition, and `t`, the `thing_t` to fill.

```c
  *t = (thing_t){(float)wad_i16(r), (float)wad_i16(r + 2),
```

`x` and `y` from bytes 0-3 as `float`.

```c
                 (float)wad_i16(r + 4), wad_i16(r + 6), wad_i16(r + 8)};
```

`angle` (bytes 4-5) as `float` degrees, then `type` (bytes 6-7) and `flags`
(bytes 8-9) as `int`. For the first thing of E1M1: (1056, -3616), 90 degrees,
type 1 (player 1 start), flags 7.

The original `P_LoadThings` also *skips* some things here: Doom II monsters
when playing Doom 1 (`case 68:	// Arachnotron` at `[DOOM p_setup.c:322]`), and
then spawns each thing at once. kDOOM keeps every record; the decision what to
spawn is made later, in `game.c` (Chapter 33).

```c
}
```

The function ends. Line 171 is blank.

### load (lines 172-192)

```c
/**
 * @brief Allocate and parse every record of one map lump
 *
 * @param m map marker lump index
```

The Doxygen block: allocate an array and parse every record of one map lump.

```c
 * @param name lump name
 * @param rec record size in bytes
 * @param elem parsed element size in bytes
 * @param count receives the record count
 * @param parse record parser
 * @return zeroed heap array (at least one element)
```

The six parameters: the marker lump index `m`, the lump `name`, the record size
`rec` in the file, the element size `elem` in memory, `count` (where to store
the number of records), and `parse` (the parser). It returns a zeroed heap array
with at least one element.

```c
 */
```

Line 182 closes the comment.

```c
static void *load(int m, const char *name, int rec, size_t elem, int *count,
                  parse_fn parse) {
```

The definition. It returns `void *` so that the same function can return a
`vertex_t *`, `sector_t *` and so on: the caller assigns the result to a typed
pointer and C converts it `[C11 6.3.2.3]`. `size_t` is the unsigned type of
`sizeof` results `[C11 7.19]`. `parse_fn parse` is a parameter of the function
pointer type from line 40.

```c
  const lump_t *l = wad_map_lump(m, name);
```

`wad_map_lump` (Chapter 3) searches the 11 lumps after the marker for `name` and
returns a pointer to its `lump_t`, or `NULL`. Searching by name rather than by
the fixed `ML_*` position means a map whose lumps are in another order still
loads.

```c
  *count = l ? l->size / rec : 0;
```

The number of records: the lump size divided by the record size, discarding any
leftover bytes `[C11 6.5.5]`. If the lump is missing (`l` is `NULL`), the count
is 0. The `?:` evaluates `l->size / rec` only when `l` is not null
`[C11 6.5.15]` (paragraph 4), so it never reads through a null pointer. For
`LINEDEFS` of E1M1: 6650 / 14 = 475.

```c
  uint8_t *out = calloc((size_t)*count + 1, elem);
```

Allocates `*count + 1` elements of `elem` bytes each, all set to zero
`[C11 7.22.3.2]`. The `+ 1` guarantees at least one element even when the count
is 0, so code that reads `g_map.subs[0]` (Chapter 9) always reads valid, zeroed
memory. The pointer is a `uint8_t *` (a byte pointer) on purpose: adding `n` to
it moves `n` bytes `[C11 6.5.6]`, which is what the next line needs. The result
of `calloc` is not checked for `NULL`; kDOOM assumes a few hundred kilobytes are
always available.

For E1M1 `LINEDEFS`: `calloc(476, 64)`, 30464 bytes.

```c
  for (int i = 0; i < *count; ++i)
    parse(out + elem * (size_t)i, l->data + i * rec);
```

The loop calls the parser once per record. `out + elem * (size_t)i` is the byte
address of element `i` in the new array; `l->data + i * rec` is the address of
record `i` in the WAD buffer. `parse(...)` calls the function the pointer points
to `[C11 6.5.2.2]`. The first argument is a `uint8_t *`, converted to `void *`
for the parameter `[C11 6.3.2.3]`. When the count is 0, the loop body never
runs, so `l->data` is never read through a null `l`.

Worked numbers for record 3 of `LINEDEFS` (the 4th): `elem = 64`, so the element
is at `out + 192`; `rec = 14`, so the record is at `l->data + 42`.

```c
  return out;
}
```

Returns the array (converted to `void *`), and the function ends. Line 192 is
blank.

### free_map (lines 193-205)

```c
/**
 * @brief Free every array of the previous map
 */
```

The Doxygen block: free every array of the previous map.

```c
static void free_map(void) {
  free(g_map.verts);
```

The definition, and the first `free`.

```c
  free(g_map.sectors);
  free(g_map.sides);
  free(g_map.lines);
```

`free` gives each array back to the system `[C11 7.22.3.3]`.

```c
  free(g_map.segs);
  free(g_map.subs);
  free(g_map.nodes);
```

The BSP arrays.

```c
  free(g_map.things);
}
```

The things, and the end of the function.

The first time a map loads, every pointer in `g_map` is still a null pointer
(line 42), and `free(NULL)` does nothing `[C11 7.22.3.3]` ("If ptr is a null
pointer, no action occurs"). So `map_load` can call `free_map` every time without
checking whether a map was loaded before. The pointers are not set back to
`NULL` here, because `map_load` assigns all eight of them again immediately.

The original instead freed the whole level in one call to its memory zone
system (`Z_FreeTags (PU_LEVEL, PU_PURGELEVEL-1);` at `[DOOM p_setup.c:618]`).

Lines 206-227 are in Chapter 9. Line 228 is blank.

### load_geometry (lines 229-244)

```c
/**
 * @brief Load vertices, sectors, sidedefs and linedefs
 *
 * @param m map marker lump index
 */
```

The Doxygen block: load vertices, sectors, sidedefs and linedefs, the map's
*geometry* (what the map maker drew).

```c
static void load_geometry(int m) {
```

`m` is the marker lump index (6 for E1M1 in `doom1.wad`).

```c
  g_map.verts = load(m, "VERTEXES", 4, sizeof(vertex_t), &g_map.num_verts,
                     parse_vertex);
```

Loads `VERTEXES`: 4-byte records, `vertex_t` elements, the count goes into
`g_map.num_verts` (`&` takes its address so `load` can write to it,
`[C11 6.5.3.2]`), parsed by `parse_vertex`. Writing `parse_vertex` without `()`
passes the function's address `[C11 6.3.2.1]`. The result is stored in
`g_map.verts`. For E1M1: 1868 / 4 = 467 vertices.

```c
  g_map.sectors = load(m, "SECTORS", 26, sizeof(sector_t), &g_map.num_sectors,
                       parse_sector);
```

Loads `SECTORS`, 26-byte records: 2210 / 26 = 85 sectors. They are loaded before
the sidedefs because `parse_side` takes addresses inside `g_map.sectors`. The
assignment to `g_map.sectors` finishes before the next statement starts, so the
pointer is set when the sidedefs are parsed.

```c
  g_map.sides = load(m, "SIDEDEFS", 30, sizeof(side_t), &g_map.num_sides,
                     parse_side);
```

Loads `SIDEDEFS`, 30-byte records: 19440 / 30 = 648 sidedefs.

```c
  g_map.lines = load(m, "LINEDEFS", 14, sizeof(line_t), &g_map.num_lines,
                     parse_line);
```

Loads `LINEDEFS`, 14-byte records: 475 linedefs. Last, because `parse_line`
reads `g_map.verts` and `g_map.sides`.

```c
}
```

The function ends. Line 244 is blank.

### load_bsp (lines 245-259)

```c
/**
 * @brief Load segs, subsectors, nodes and things
 *
 * @param m map marker lump index
 */
```

The Doxygen block: the BSP data made by the node builder, and the things.

```c
static void load_bsp(int m) {
  g_map.segs = load(m, "SEGS", 12, sizeof(seg_t), &g_map.num_segs, parse_seg);
```

Loads `SEGS`, 12-byte records: 8784 / 12 = 732 segs. They need `g_map.verts`
and `g_map.lines`, already loaded by `load_geometry`.

```c
  g_map.subs = load(m, "SSECTORS", 4, sizeof(subsector_t), &g_map.num_subs,
                    parse_sub);
```

Loads `SSECTORS`, 4-byte records: 948 / 4 = 237 subsectors.

```c
  g_map.nodes = load(m, "NODES", 28, sizeof(node_t), &g_map.num_nodes,
                     parse_node);
```

Loads `NODES`, 28-byte records: 6608 / 28 = 236 nodes. A map with exactly one
subsector has no nodes at all; Chapter 9 handles that case.

```c
  g_map.things = load(m, "THINGS", 10, sizeof(thing_t), &g_map.num_things,
                      parse_thing);
```

Loads `THINGS`, 10-byte records: 1380 / 10 = 138 things.

```c
}
```

The function ends. Line 259 is blank.

### map_load (lines 260-268)

```c
bool map_load(const char *name) {
  int m = wad_find(name);
```

The public function (no `static`, documented in `map.h`). `wad_find` returns the
index of the most recently loaded lump with this name (Chapter 3), so a map in a
PWAD replaces the IWAD's map of the same name. For `"E1M1"` in `doom1.wad` it
returns 6.

```c
  if (m < 0 || !wad_map_lump(m, "SSECTORS") || !wad_map_lump(m, "NODES"))
    return false;
```

Refuse to load if the marker is missing, or if the map has no `SSECTORS` or no
`NODES` lump. kDOOM has no node builder of its own: without the BSP it could not
draw the map or find which sector a point is in. a map editor writes
these lumps when it saves a map in Doom format. `||` stops at the first true
operand `[C11 6.5.14]`, so `wad_map_lump` is never called with `m = -1`. The
original used `W_GetNumForName`, which stops the program with an error if the map
is missing (`[DOOM p_setup.c:644]`); kDOOM returns `false` instead.

```c
  free_map();
  load_geometry(m);
  load_bsp(m);
```

Free the old map, then load the geometry and the BSP, in the order explained
above.

```c
  return g_map.num_subs > 0;
```

Succeed only if at least one subsector was loaded. A `SSECTORS` lump of size 0
would give `num_subs == 0`, and the renderer could not work. For E1M1 this is
`237 > 0`, which is 1, converted to `true` `[C11 6.5.8]`.

```c
}
```

The function ends.

## How it fits

```text
game.c  load_map()
          -> map_load("E1M1")                       [kDOOM src/game.c:83]
               -> wad_find, wad_map_lump            (Chapter 3)
               -> free_map
               -> load_geometry -> load -> parse_vertex
                                        -> parse_sector -> wad_find, wad_name
                                        -> parse_side   -> texture -> gfx_texture
                                        -> parse_line
               -> load_bsp      -> load -> parse_seg, parse_sub,
                                           parse_node, parse_thing
```

Two dependencies follow from this:

- `gfx_init` (Chapter 6) must run *before* `map_load`, because `parse_side`
  calls `gfx_texture`, which searches the texture list built by `gfx_init`.
  Called earlier, every wall texture would be -1.
- `wad_add` (Chapter 3) must have loaded the WADs before both.

After `map_load` returns, everything else reads `g_map`: Chapter 9 adds the
geometric questions, `game.c` spawns the things (`[kDOOM src/game.c:88]`, Chapter 33), Chapter 28 draws the walls
from the segs.

## Checkpoint

You can now:

- give the record size and every field offset of the eight map lumps;
- decode a real record from hexadecimal bytes by hand;
- explain why `u16` exists and why names are copied with `wad_name` first;
- read a function pointer type and explain how `load` uses one;
- explain why the lumps must be loaded in this order.

## Exercises

1. A `SIDEDEFS` lump is 19440 bytes. How many sidedefs is that, and how many bytes
   does `load` allocate for them on this compiler (where `sizeof(side_t)` is 32)?
2. Decode this `VERTEXES` record: `00 fd 80 08`.
3. Why does `parse_sector` copy the ceiling name into `cname` but pass the floor
   name straight to `wad_find`?
4. What would happen if `load_geometry` loaded `SIDEDEFS` before `SECTORS`?
5. A `LINEDEFS` record ends in `05 00 ff ff`. What are `side[0]`, `side[1]` and
   `back`?
6. Why does `load` allocate `*count + 1` elements?
7. Write a parser `parse_vertex2` with the `parse_fn` shape that stores only the x
   coordinate into a `float`. How would you call `load` with it?
8. A seg record has bytes 4-5 `00 40`. What angle is that in degrees? (In Doom's
   binary angle system 0x10000 is a full turn of 360 degrees.)

## Answers

1. 19440 / 30 = 648 sidedefs; `calloc(649, 32)` allocates 20768 bytes.
2. x = 0xfd00 = 64768 - 65536 = -768; y = 0x0880 = 2176. The vertex is
   (-768, 2176).
3. `wad_find` copies the name with `wad_name` itself, so the raw 8 bytes are
   safe there. The ceiling name is also compared with `strcmp`, which needs a
   NUL-terminated string, so it is copied first.
4. `g_map.sectors` would still be the old (freed) pointer or a null pointer, so
   every `side_t.sector` would point into freed or invalid memory.
5. `side[0] = 5`, `side[1] = -1`, `back = NULL` (a one-sided line).
6. So the array always has at least one zeroed element, even for a missing or
   empty lump, and code that reads element 0 never reads outside the allocation.
7. `static void parse_vertex2(void *dst, const uint8_t *r) { float *x = dst; *x = (float)wad_i16(r); }`
   and `float *xs = load(m, "VERTEXES", 4, sizeof(float), &n, parse_vertex2);`.
8. 0x4000 / 0x10000 = 1/4 of a turn = 90 degrees.

> **Next:** [Chapter 9 - Map Geometry](chapter-09-map-geometry.md)
