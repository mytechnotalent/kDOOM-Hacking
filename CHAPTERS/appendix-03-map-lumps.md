# Appendix 3 - The Map Lumps

> **Part of:** the appendices, after [Appendix 2 - The WAD Format](appendix-02-wad-format.md)
>
> **Purpose:** the byte layout of every record of the ten map lumps, cited from id Software's `doomdata.h`, with the kDOOM `map.c` function that parses each one and what kDOOM does with `REJECT` and `BLOCKMAP`.

---

## Words used in this appendix

- **Map unit** - the unit of distance in a Doom map. Coordinates in the map lumps are
  whole map units; a 64 x 64 flat covers 64 x 64 map units.
- **Record** - one fixed-size entry of a lump. A lump of records is an array: record
  `i` starts at byte `i * record_size`.
- **Index** - a record number used to point at another record. A linedef names its two
  vertices by their indices in `VERTEXES`.
- **Vertex** - a point (x, y) on the map.
- **Linedef** - a line between two vertices: a wall or the edge between two areas.
- **Sidedef** - one side of a linedef: its textures and the sector it faces.
- **Sector** - an area of the map with one floor height, one ceiling height and one
  light level.
- **Thing** - something placed in the map: the player start, a monster, an item.
- **BSP** - binary space partitioning: the map is cut again and again by lines
  (partitions) until every piece is convex. A **node** is one cut; a **subsector** is
  one final convex piece; a **seg** is the part of a linedef that borders one subsector.
  The node builder in your editor makes `SEGS`, `SSECTORS` and `NODES`.
- **Tag** - a number that links a linedef to the sectors it acts on.
- **Special** - an action number: what a linedef does when used or crossed (Appendix 5),
  or what a sector does (light flicker, damage).

## Types

All fields are little-endian (Appendix 2). The id structures use these C types:

| id type | Bytes | kDOOM reader | Range |
|---------|-------|--------------|-------|
| `short` | 2 | `wad_i16` `[kDOOM src/wad.c:110]` | -32768..32767 |
| `short` used as an index | 2 | `u16` `[kDOOM src/map.c:50]` | 0..65535 |
| `unsigned short` | 2 | `u16` | 0..65535 |
| `char[8]` | 8 | `wad_name` `[kDOOM src/wad.c:102-108]` | name, NUL-padded |

kDOOM reads indices with `u16`, `wad_i16(p) & 0xFFFF`, so a map may have up to 65535
vertices or sides; the value `0xFFFF` (which is -1 as a `short`) means "none".

## How kDOOM loads every lump

One generic loader reads all eight lumps it uses `[kDOOM src/map.c:183-191]`:

```c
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

The record count is the lump size divided by the record size, as in id
(`numsegs = W_LumpLength (lump) / sizeof(mapseg_t);` `[DOOM p_setup.c:169]`). The order
of loading matters because records point at each other: vertices and sectors first,
then sidedefs (which point at sectors), then linedefs (which point at vertices and
sidedefs) `[kDOOM src/map.c:234-243]`, then segs, subsectors, nodes and things
`[kDOOM src/map.c:250-258]`. id's order is in `P_SetupLevel` `[DOOM p_setup.c:649-664]`.

## The lumps of E1M1

Sizes from the doom1.wad directory (Appendix 2) divided by the record sizes below. Every
division has remainder 0:

| Lump | Size | Record size | Records |
|------|------|-------------|---------|
| `THINGS` | 1380 | 10 | 138 |
| `LINEDEFS` | 6650 | 14 | 475 |
| `SIDEDEFS` | 19440 | 30 | 648 |
| `VERTEXES` | 1868 | 4 | 467 |
| `SEGS` | 8784 | 12 | 732 |
| `SSECTORS` | 948 | 4 | 237 |
| `NODES` | 6608 | 28 | 236 |
| `SECTORS` | 2210 | 26 | 85 |
| `REJECT` | 904 | - | bit table |
| `BLOCKMAP` | 6922 | - | variable |

The worked examples below are the first record of each lump of E1M1 in doom1.wad,
printed with a Python script (`struct.unpack_from` with the format shown in each
section).

---

## THINGS (10 bytes)

`[DOOM doomdata.h:203-210]`:

```c
typedef struct
{
    short		x;
    short		y;
    short		angle;
    short		type;
    short		options;
} mapthing_t;
```

| Offset | Size | Type | id field | Meaning | kDOOM `thing_t` field |
|--------|------|------|----------|---------|-----------------------|
| 0 | 2 | short | `x` | x position | `x` (float) |
| 2 | 2 | short | `y` | y position | `y` (float) |
| 4 | 2 | short | `angle` | facing in degrees, 0 = east, 90 = north | `angle` (float, degrees) |
| 6 | 2 | short | `type` | DoomEd number (Appendix 6) | `type` |
| 8 | 2 | short | `options` | flags, see below | `flags` |

**Parsed by** `parse_thing` `[kDOOM src/map.c:166-170]`:

```c
static void parse_thing(void *dst, const uint8_t *r) {
  thing_t *t = dst;
  *t = (thing_t){(float)wad_i16(r), (float)wad_i16(r + 2),
                 (float)wad_i16(r + 4), wad_i16(r + 6), wad_i16(r + 8)};
}
```

**Option flags** `[DOOM doomdef.h:139-145]`:

| Bit | Value | id name | Meaning | kDOOM |
|-----|-------|---------|---------|-------|
| 0 | 1 | `MTF_EASY` | present in skills 1 and 2 | used: skill bit 1 when `g_skill <= 2` `[kDOOM src/game.c:82]` |
| 1 | 2 | `MTF_NORMAL` | present in skill 3 | used: bit 2 when `g_skill == 3` |
| 2 | 4 | `MTF_HARD` | present in skills 4 and 5 | used: bit 4 otherwise |
| 3 | 8 | `MTF_AMBUSH` | "Deaf monsters/do not react to sound" | not read |
| 4 | 16 | (no name) | multiplayer only: id skips it when `!netgame` `[DOOM p_mobj.c:740-741]` | used: never spawned `[kDOOM src/game.c:69]` |

id picks the skill bit in `P_SpawnMapThing` `[DOOM p_mobj.c:743-751]`. kDOOM's
`spawn_thing` `[kDOOM src/game.c:65-73]` spawns the player for type 1 (`T_PLAYER`) and
everything else only if `(t->flags & bit) && !(t->flags & 16)`. The angle becomes radians:
`t->angle * (float)M_PI / 180.0f` `[kDOOM src/game.c:72]`. id rounds it down to a
multiple of 45 degrees: `ANG45 * (mthing->angle/45)` `[DOOM p_mobj.c:794]`.

**Worked example**, thing 0 of E1M1:

```
bytes   20 04 e0 f1 5a 00 01 00 07 00
fields  x=1056 y=-3616 angle=90 type=1 options=7
```

`20 04` = `0x0420` = 1056. `e0 f1` = `0xf1e0` = 61920, minus 65536 = -3616. Type 1 is
the player 1 start, facing north (90). Options 7 = 1 + 2 + 4: present in every skill.

---

## LINEDEFS (14 bytes)

`[DOOM doomdata.h:84-93]`:

```c
typedef struct
{
  short		v1;
  short		v2;
  short		flags;
  short		special;
  short		tag;
  // sidenum[1] will be -1 if one sided
  short		sidenum[2];		
} maplinedef_t;
```

| Offset | Size | Type | id field | Meaning | kDOOM `line_t` field |
|--------|------|------|----------|---------|----------------------|
| 0 | 2 | index | `v1` | start vertex | `v1` (pointer into `g_map.verts`) |
| 2 | 2 | index | `v2` | end vertex | `v2` |
| 4 | 2 | short | `flags` | `ML_*` flags, see below | `flags`, and `mapped` from bit 256 |
| 6 | 2 | short | `special` | action number (Appendix 5) | `special` |
| 8 | 2 | short | `tag` | sector tag it acts on | `tag` |
| 10 | 2 | index | `sidenum[0]` | front (right) sidedef | `side[0]`, `front` = its sector |
| 12 | 2 | index | `sidenum[1]` | back (left) sidedef, `0xFFFF` = none | `side[1]` (-1 if none), `back` (NULL if none) |

The front side is the right side when you walk from `v1` to `v2`.

**Parsed by** `parse_line` `[kDOOM src/map.c:111-120]`:

```c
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

id does the same lookup of the front and back sectors from the sidedefs
`[DOOM p_setup.c:417-425]`.

**Flags** `[DOOM doomdata.h:100-135]` and their use in kDOOM (`[kDOOM src/map.h:40-53]`
defines the ones kDOOM uses):

| Value | id name | Meaning | Used in kDOOM |
|-------|---------|---------|---------------|
| 1 | `ML_BLOCKING` | solid for players and monsters | `[kDOOM src/mobj.c:111]` |
| 2 | `ML_BLOCKMONSTERS` | solid for monsters only | `[kDOOM src/mobj.c:112]` |
| 4 | `ML_TWOSIDED` | has a back side | not defined; kDOOM tests `back != NULL` instead |
| 8 | `ML_DONTPEGTOP` | upper texture "unpegged" (anchored at the top) | `[kDOOM src/render.c:1931]` |
| 16 | `ML_DONTPEGBOTTOM` | lower texture unpegged; middle texture anchored to the floor | `[kDOOM src/render.c:1927]`, `[kDOOM src/render.c:1932]`, `[kDOOM src/render.c:2129]` |
| 32 | `ML_SECRET` | automap draws it as a one-sided wall | `[kDOOM src/automap.c:116]` |
| 64 | `ML_SOUNDBLOCK` | sound passes at most one of these | not defined |
| 128 | `ML_DONTDRAW` | never shown on the automap | `[kDOOM src/automap.c:112]` |
| 256 | `ML_MAPPED` | already shown on the automap | `[kDOOM src/map.c:119]` |

**Worked example**, linedef 0 of E1M1:

```
bytes   00 00 01 00 01 00 00 00 00 00 00 00 ff ff
fields  v1=0 v2=1 flags=1 special=0 tag=0 sidenum[0]=0 sidenum[1]=-1
```

A solid (`ML_BLOCKING`), one-sided wall from vertex 0 to vertex 1 with sidedef 0 on its
front. `ff ff` is the "no back side" value; kDOOM stores `side[1] = -1` and `back = NULL`.

---

## SIDEDEFS (30 bytes)

`[DOOM doomdata.h:69-78]`:

```c
typedef struct
{
  short		textureoffset;
  short		rowoffset;
  char		toptexture[8];
  char		bottomtexture[8];
  char		midtexture[8];
  // Front sector, towards viewer.
  short		sector;
} mapsidedef_t;
```

| Offset | Size | Type | id field | Meaning | kDOOM `side_t` field |
|--------|------|------|----------|---------|----------------------|
| 0 | 2 | short | `textureoffset` | texture x offset | `xoff` |
| 2 | 2 | short | `rowoffset` | texture y offset | `yoff` |
| 4 | 8 | char[8] | `toptexture` | upper texture name, `-` = none | `top` (texture index, -1 = none) |
| 12 | 8 | char[8] | `bottomtexture` | lower texture name | `bot` |
| 20 | 8 | char[8] | `midtexture` | middle texture name | `mid` |
| 28 | 2 | index | `sector` | sector this side faces | `sector` (pointer) |

**Parsed by** `parse_side` `[kDOOM src/map.c:98-103]`, which turns each name into a
texture index with `texture` `[kDOOM src/map.c:86-90]` -> `gfx_texture`
`[kDOOM src/gfx.c:497-504]`:

```c
static void parse_side(void *dst, const uint8_t *r) {
  side_t *s = dst;
  *s = (side_t){(float)wad_i16(r), (float)wad_i16(r + 2), texture(r + 4),
                texture(r + 12), texture(r + 20),
                &g_map.sectors[u16(r + 28)]};
}
```

The name `-` means "no texture". id returns texture 0 for any name starting with `-`
`[DOOM r_data.c:700-702]`. kDOOM returns -1, because no texture is called `-`
(`gfx_texture` "`-` means no texture" `[kDOOM src/gfx.h:76]`).

**Worked example**, sidedef 0 of E1M1:

```
bytes   00 00 00 00 2d 00 00 00 00 00 00 00 2d 00 00 00 00 00 00 00
        44 4f 4f 52 33 00 00 00 28 00
fields  xoff=0 yoff=0 top="-" bottom="-" mid="DOOR3" sector=40
```

`2d` is the ASCII code of `-`. `44 4f 4f 52 33` spells `DOOR3`. `28 00` = 40.

---

## VERTEXES (4 bytes)

`[DOOM doomdata.h:60-64]`:

```c
typedef struct
{
  short		x;
  short		y;
} mapvertex_t;
```

| Offset | Size | Type | id field | kDOOM `vertex_t` field |
|--------|------|------|----------|------------------------|
| 0 | 2 | short | `x` | `x` (float) |
| 2 | 2 | short | `y` | `y` (float) |

**Parsed by** `parse_vertex` `[kDOOM src/map.c:58-62]`. id converts to fixed point with
`<<FRACBITS` `[DOOM p_setup.c:146-147]`; kDOOM converts to `float`.

The spelling `VERTEXES` (not "vertices") is the real lump name. The lump holds the
editor's vertices plus the extra vertices the node builder creates where it splits a
linedef ("Vertices, edited and BSP splits generated" `[DOOM doomdata.h:49]`).

**Worked example**, vertex 0 of E1M1: bytes `40 04 a0 f1` -> x = `0x0440` = 1088,
y = `0xf1a0` - 65536 = -3680.

---

## SEGS (12 bytes)

`[DOOM doomdata.h:163-171]`:

```c
typedef struct
{
  short		v1;
  short		v2;
  short		angle;		
  short		linedef;
  short		side;
  short		offset;
} mapseg_t;
```

| Offset | Size | Type | id field | Meaning | kDOOM `seg_t` field |
|--------|------|------|----------|---------|---------------------|
| 0 | 2 | index | `v1` | start vertex | `v1` |
| 2 | 2 | index | `v2` | end vertex | `v2` |
| 4 | 2 | short | `angle` | direction, 65536 = full circle | not read |
| 6 | 2 | index | `linedef` | parent linedef | `line` |
| 8 | 2 | short | `side` | 0 = on the linedef's front side, 1 = back | `side` |
| 10 | 2 | short | `offset` | distance along the linedef from its `v1` to this seg's `v1` | `offset` (float) |

**Parsed by** `parse_seg` `[kDOOM src/map.c:128-133]`:

```c
static void parse_seg(void *dst, const uint8_t *r) {
  seg_t *s = dst;
  *s = (seg_t){&g_map.verts[u16(r)], &g_map.verts[u16(r + 2)],
               (float)wad_i16(r + 10), &g_map.lines[u16(r + 6)],
               wad_i16(r + 8)};
}
```

id widens the 16-bit angle to its 32-bit angle type with `<<16` `[DOOM p_setup.c:181]`
and picks the seg's sidedef with `ldef->sidenum[side]` `[DOOM p_setup.c:187]`. kDOOM
does the same lookup when it needs the sector of a seg:
`g_map.sides[s->line->side[s->side]].sector` `[kDOOM src/map.c:222]`.

**Worked example**, seg 0 of E1M1:

```
bytes   7b 00 7c 00 00 40 98 00 00 00 00 00
fields  v1=123 v2=124 angle=16384 linedef=152 side=0 offset=0
```

Angle `0x4000` = 16384 = 65536 / 4: a quarter turn, 90 degrees (north). id's 32-bit
`ANG90` is `0x40000000` `[DOOM tables.h:69]`, which is `0x4000 << 16`.

---

## SSECTORS (4 bytes)

`[DOOM doomdata.h:153-158]`:

```c
typedef struct
{
  short		numsegs;
  // Index of first one, segs are stored sequentially.
  short		firstseg;	
} mapsubsector_t;
```

| Offset | Size | Type | id field | Meaning | kDOOM `subsector_t` field |
|--------|------|------|----------|---------|---------------------------|
| 0 | 2 | count | `numsegs` | number of segs | `count` |
| 2 | 2 | index | `firstseg` | first seg; the rest follow it in `SEGS` | `first` |

**Parsed by** `parse_sub` `[kDOOM src/map.c:141-145]`. The subsector's sector is the
sector of its first seg (`map_sector` `[kDOOM src/map.c:220-223]`).

**Worked example**, subsector 0 of E1M1: `04 00 00 00` -> 4 segs starting at seg 0.

---

## NODES (28 bytes)

`[DOOM doomdata.h:177-196]`:

```c
// Indicate a leaf.
#define	NF_SUBSECTOR	0x8000

typedef struct
{
  // Partition line from (x,y) to x+dx,y+dy)
  short		x;
  short		y;
  short		dx;
  short		dy;

  // Bounding box for each child,
  // clip against view frustum.
  short		bbox[2][4];

  // If NF_SUBSECTOR its a subsector,
  // else it's a node of another subtree.
  unsigned short	children[2];

} mapnode_t;
```

| Offset | Size | Type | id field | Meaning | kDOOM `node_t` field |
|--------|------|------|----------|---------|----------------------|
| 0 | 2 | short | `x` | partition line start x | `x` |
| 2 | 2 | short | `y` | partition line start y | `y` |
| 4 | 2 | short | `dx` | partition direction x | `dx` |
| 6 | 2 | short | `dy` | partition direction y | `dy` |
| 8 | 8 | short[4] | `bbox[0]` | front child's box: top, bottom, left, right | not read |
| 16 | 8 | short[4] | `bbox[1]` | back child's box: top, bottom, left, right | not read |
| 24 | 2 | unsigned short | `children[0]` | front child | `child[0]` |
| 26 | 2 | unsigned short | `children[1]` | back child | `child[1]` |

The box order is `BOXTOP, BOXBOTTOM, BOXLEFT, BOXRIGHT` `[DOOM m_bbox.h:34-37]`. A child
with bit `0x8000` (`NF_SUBSECTOR`) set is a subsector number in its low 15 bits;
otherwise it is another node.

**Parsed by** `parse_node` `[kDOOM src/map.c:153-158]`:

```c
static void parse_node(void *dst, const uint8_t *r) {
  node_t *n = dst;
  *n = (node_t){(float)wad_i16(r), (float)wad_i16(r + 2),
                (float)wad_i16(r + 4), (float)wad_i16(r + 6),
                {u16(r + 24), u16(r + 26)}};
}
```

The **root** of the tree is the last node. id starts at `numnodes-1`
`[DOOM r_main.c:813]` and walks down until it reaches a child with `NF_SUBSECTOR`
`[DOOM r_main.c:815-822]`. kDOOM's `map_subsector` is the same walk
`[kDOOM src/map.c:211-218]`:

```c
int map_subsector(float x, float y) {
  int n = g_map.num_nodes - 1;
  if (n < 0)
    return 0;
  while (!(n & 0x8000))
    n = g_map.nodes[n].child[map_node_side(&g_map.nodes[n], x, y)];
  return n & 0x7FFF;
}
```

id uses the bounding boxes to skip whole subtrees that are outside the view
(`R_CheckBBox (bsp->bbox[side^1])` `[DOOM r_bsp.c:576]`). kDOOM does not read them.

**Worked example**, node 0 of E1M1:

```
bytes   10 06 80 f6 70 00 00 00  80 f6 00 f6 10 06 80 06
        00 f8 c0 f6 40 06 80 06  00 80 01 80
fields  x=1552 y=-2432 dx=112 dy=0
        bbox[0] top=-2432 bottom=-2560 left=1552 right=1664
        bbox[1] top=-2048 bottom=-2368 left=1600 right=1664
        children[0]=0x8000 children[1]=0x8001
```

The partition runs east from (1552, -2432) for 112 units. Both children have bit
`0x8000`: the front child is subsector 0 and the back child is subsector 1. The last
node of E1M1 (node 235, the root) has children 128 and 234, both nodes.

---

## SECTORS (26 bytes)

`[DOOM doomdata.h:141-150]`:

```c
typedef	struct
{
  short		floorheight;
  short		ceilingheight;
  char		floorpic[8];
  char		ceilingpic[8];
  short		lightlevel;
  short		special;
  short		tag;
} mapsector_t;
```

| Offset | Size | Type | id field | Meaning | kDOOM `sector_t` field |
|--------|------|------|----------|---------|------------------------|
| 0 | 2 | short | `floorheight` | floor height | `floor` (float) |
| 2 | 2 | short | `ceilingheight` | ceiling height | `ceil` (float) |
| 4 | 8 | char[8] | `floorpic` | floor flat name | `fflat` (lump index, -1 if missing) |
| 12 | 8 | char[8] | `ceilingpic` | ceiling flat name | `cflat`, and `sky` if it is `F_SKY1` |
| 20 | 2 | short | `lightlevel` | light 0..255 | `light` and `base_light` |
| 22 | 2 | short | `special` | sector special (damage, flicker, secret) | `special` |
| 24 | 2 | short | `tag` | tag linedefs refer to | `tag` |

**Parsed by** `parse_sector` `[kDOOM src/map.c:70-78]`:

```c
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

The initializer fills the fields of `sector_t` `[kDOOM src/map.h:65-72]` in order:
`floor`, `ceil`, `light`, `special`, `tag`, `base_light`, `fflat`, `cflat`, `sky`,
`busy`. id stores the flat as a flat number (`R_FlatNumForName` `[DOOM p_setup.c:249-250]`);
kDOOM stores the lump index (Appendix 2, "What kDOOM does with markers").

**Worked example**, sector 0 of E1M1:

```
bytes   00 00 48 00 46 4c 4f 4f 52 34 5f 38 43 45 49 4c
        33 5f 35 00 a0 00 00 00 00 00
fields  floor=0 ceiling=72 floorpic="FLOOR4_8" ceilingpic="CEIL3_5"
        light=160 special=0 tag=0
```

`FLOOR4_8` uses all 8 bytes, so it has no NUL; `CEIL3_5` is 7 characters and one NUL.

---

## REJECT (bit table)

**What it is.** A table of `numsectors * numsectors` bits. Bit number
`s1 * numsectors + s2` is 1 when nothing in sector `s2` can possibly be seen from sector
`s1`. id uses it to skip the line-of-sight test in `P_CheckSight`
`[DOOM p_sight.c:313-320]`:

```c
    s1 = (t1->subsector->sector - sectors);
    s2 = (t2->subsector->sector - sectors);
    pnum = s1*numsectors + s2;
    bytenum = pnum>>3;
    bitnum = 1 << (pnum&7);

    // Check in REJECT table.
    if (rejectmatrix[bytenum]&bitnum)
```

| Bit `p` | is stored in |
|---------|--------------|
| byte | `p >> 3` (that is, `p / 8`) |
| bit within the byte | `p & 7` (bit 0 is the lowest bit) |

id loads the lump as raw bytes, without conversion
(`rejectmatrix = W_CacheLumpNum (lumpnum+ML_REJECT,PU_LEVEL);` `[DOOM p_setup.c:659]`).

**Size check, E1M1.** 85 sectors -> `85 * 85 = 7225` bits -> `ceil(7225 / 8) = 904`
bytes, exactly the size of E1M1's `REJECT`.

**What kDOOM does with it: nothing.** A grep for `REJECT` or `reject` in `src/` finds
no match; `map.c` never asks for the lump. kDOOM's sight test checks the line between
the two objects against every linedef that blocks sight (`mobj_sight`
`[kDOOM src/mobj.c:853-859]`). This is also why a node builder setting "no reject" is
fine for kDOOM (`[kDOOM TUTORIAL.md:241-242]`).

---

## BLOCKMAP (variable size)

**What it is.** A grid of 128 x 128 unit blocks over the map (`MAPBLOCKUNITS 128`
`[DOOM p_local.h:38]`), each with the list of linedefs that touch it. id uses it so that
collision tests only check the lines near an object. The lump is an array of `short`
`[DOOM p_setup.c:474-479]`:

| Short index | Meaning | id reads it at |
|-------------|---------|----------------|
| 0 | x of the grid's bottom-left corner (`bmaporgx`) | `[DOOM p_setup.c:481]` |
| 1 | y of the grid's bottom-left corner (`bmaporgy`) | `[DOOM p_setup.c:482]` |
| 2 | number of columns (`bmapwidth`) | `[DOOM p_setup.c:483]` |
| 3 | number of rows (`bmapheight`) | `[DOOM p_setup.c:484]` |
| 4 .. 4 + w*h - 1 | one offset per block, row by row: `blockmap = blockmaplump+4` `[DOOM p_setup.c:475]` | |
| at each offset | a list of linedef numbers ending with -1 | `[DOOM p_maputl.c:489-495]` |

Offsets are counted in `short`s (2-byte units) from the start of the lump, not in
bytes: `list = blockmaplump+offset` `[DOOM p_maputl.c:493]`. The block of column `x`,
row `y` is entry `y*bmapwidth+x` `[DOOM p_maputl.c:489]`.

**Worked example, E1M1.** The first 8 shorts:

```
header        origin=(-776, -4872) columns=36 rows=23
first offsets 832 834 836 838
```

The offset table has `36 * 23 = 828` entries after the 4 header shorts, so it ends at
short `4 + 828 = 832`. The first list starts exactly there.

**What kDOOM does with it: nothing.** A grep for `BLOCKMAP` or `blockmap` in `src/`
finds no match. kDOOM's collision test loops over every linedef and every object
(`blocked` `[kDOOM src/mobj.c:177-185]`). For maps of the size of Doom's levels that is
fast enough at 35 ticks per second.

---

## Summary

| Lump | Bytes per record | id struct | kDOOM parser | kDOOM array |
|------|------------------|-----------|--------------|-------------|
| `THINGS` | 10 | `mapthing_t` `[DOOM doomdata.h:203-210]` | `parse_thing` `[kDOOM src/map.c:166-170]` | `g_map.things` |
| `LINEDEFS` | 14 | `maplinedef_t` `[DOOM doomdata.h:84-93]` | `parse_line` `[kDOOM src/map.c:111-120]` | `g_map.lines` |
| `SIDEDEFS` | 30 | `mapsidedef_t` `[DOOM doomdata.h:69-78]` | `parse_side` `[kDOOM src/map.c:98-103]` | `g_map.sides` |
| `VERTEXES` | 4 | `mapvertex_t` `[DOOM doomdata.h:60-64]` | `parse_vertex` `[kDOOM src/map.c:58-62]` | `g_map.verts` |
| `SEGS` | 12 | `mapseg_t` `[DOOM doomdata.h:163-171]` | `parse_seg` `[kDOOM src/map.c:128-133]` | `g_map.segs` |
| `SSECTORS` | 4 | `mapsubsector_t` `[DOOM doomdata.h:153-158]` | `parse_sub` `[kDOOM src/map.c:141-145]` | `g_map.subs` |
| `NODES` | 28 | `mapnode_t` `[DOOM doomdata.h:180-196]` | `parse_node` `[kDOOM src/map.c:153-158]` | `g_map.nodes` |
| `SECTORS` | 26 | `mapsector_t` `[DOOM doomdata.h:141-150]` | `parse_sector` `[kDOOM src/map.c:70-78]` | `g_map.sectors` |
| `REJECT` | bit table | `byte*` `[DOOM p_setup.c:105]` | not read | - |
| `BLOCKMAP` | variable | `short*` `[DOOM p_setup.c:88-90]` | not read | - |

> **Next:** [Appendix 4 - Graphics Formats](appendix-04-graphics-formats.md)
