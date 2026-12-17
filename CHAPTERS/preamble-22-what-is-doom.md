# Preamble 22 - What Is Doom?

> **Before you start:** [Preamble 21 - Maths for a 3D Game](preamble-21-maths-for-a-3d-game.md)
>
> **Goal:** understand the Doom data kDOOM plays: WAD files and their lumps, the map
> lumps and the BSP tree, the palette and colormaps, the picture formats, the 35 Hz
> tic, thing types and linedef specials, and where a map editor and OTEX fit in.

## Why this matters

kDOOM contains no levels, no pictures and no sounds of its own. Everything you see and
hear comes from a Doom data file. kDOOM is an **engine**: a program that knows how to
read that data and bring it to life. To write the engine you must know the data
formats byte for byte.

The formats come from id Software's Doom. id released the source code of the Linux
version, `linuxdoom-1.10`, and it is the reference this book cites for every data fact
(see [`sources.md`](sources.md)). kDOOM does not copy that code; it reads the same data
in its own, simpler way.

## Doom

### The game

**Doom** is a first-person shooter by id Software. Its source files carry the notice
`// Copyright (C) 1993-1996 by id Software, Inc.` `[DOOM d_main.c:6]`. You walk through
levels, open doors, flip switches and fight monsters, seen through the eyes of the
player. The world looks 3D, but its maps are 2D drawings with heights
(Preamble 21), which is what made it fast enough for the computers of the time.

### Shareware, registered, retail and Doom II

Doom was sold in several versions with different data files. The id source lists them
as "game modes" `[DOOM doomdef.h:36]` - `[DOOM doomdef.h:47]`:

```c
// Game mode handling - identify IWAD version
//  to handle IWAD dependend animations etc.
typedef enum
{
  shareware,	// DOOM 1 shareware, E1, M9
  registered,	// DOOM 1 registered, E3, M27
  commercial,	// DOOM 2 retail, E1 M34
  // DOOM 2 german edition not handled
  retail,	// DOOM 1 retail, E4, M36
  indetermined	// Well, no IWAD found.

} GameMode_t;
```

| Mode | File | Maps | Map names |
|------|------|------|-----------|
| shareware | `doom1.wad` | 1 episode, 9 maps | E1M1 - E1M9 |
| registered | `doom.wad` | 3 episodes, 27 maps | E1M1 - E3M9 |
| retail | `doomu.wad` in the id code | 4 episodes, 36 maps | E1M1 - E4M9 |
| commercial (Doom II) | `doom2.wad` | one long series of maps | MAP01, MAP02, ... |

The file names are the ones the id code looks for, for example
`sprintf(doom1wad, "%s/doom1.wad", doomwaddir);` `[DOOM d_main.c:596]` and
`sprintf(doom2wad, "%s/doom2.wad", doomwaddir);` `[DOOM d_main.c:584]`. Finding
`doom.wad` sets `gamemode = registered;` `[DOOM d_main.c:699]`, `doomu.wad` sets
`gamemode = retail;` `[DOOM d_main.c:692]`, and `doom2.wad` sets
`gamemode = commercial;` `[DOOM d_main.c:671]`. (The Ultimate Doom sold today on Steam
and GOG ships its 4-episode IWAD as `DOOM.WAD`; kDOOM's `README.md` tells you to copy it
to `wad/doom.wad`.)

The **shareware** version was free to copy, to let people try the game. That is why
kDOOM can ship `wad/doom1.wad` (its `README.md` calls it "the official shareware IWAD
(v1.9, freely redistributable)"). You can check the shareware map list yourself: the
only map markers in `doom1.wad` are `E1M1` to `E1M9`.

kDOOM looks for `doom.wad`, `doom2.wad`, then `doom1.wad`, first in `wad/` and then in
the current folder `[kDOOM src/main.c:53]` - `[kDOOM src/main.c:57]`, so a purchased
game takes priority over the shareware one.

## WAD files

### The idea: one file, many lumps

All of Doom's data is in one big file, a **WAD**. A WAD is a collection of
**lumps**: named blocks of bytes. A lump might be a picture, a sound, a palette, or one
part of a map. At the end of the file is a **directory**: a list saying where each lump
starts, how long it is, and its name.

### The header

The first 12 bytes of every WAD are the header `[DOOM w_wad.h:35]` - `[DOOM w_wad.h:42]`:

```c
typedef struct
{
    // Should be "IWAD" or "PWAD".
    char		identification[4];
    int			numlumps;
    int			infotableofs;

} wadinfo_t;
```

- `identification`: 4 ASCII letters, `IWAD` or `PWAD`;
- `numlumps`: how many entries the directory has;
- `infotableofs`: the byte offset where the directory starts.

Worked example, `doom1.wad`. Its first 12 bytes (read from the file for this book):

```
49 57 41 44 f0 04 00 00 b4 b7 3f 00
```

| Bytes | Hex | Value |
|-------|-----|-------|
| 0-3 | `49 57 41 44` | ASCII `I` `W` `A` `D`: "IWAD" |
| 4-7 | `f0 04 00 00` | little-endian 0x000004f0 = 1264 lumps |
| 8-11 | `b4 b7 3f 00` | little-endian 0x003fb7b4 = 4175796, directory offset |

The file is 4196020 bytes long. The directory has 1264 entries of 16 bytes = 20224
bytes, and 4175796 + 20224 = 4196020: the directory fills the end of the file exactly.

The id code refuses a file that is neither `IWAD` nor `PWAD` `[DOOM w_wad.c:185]` -
`[DOOM w_wad.c:192]`:

```c
	if (strncmp(header.identification,"IWAD",4))
	{
	    // Homebrew levels?
	    if (strncmp(header.identification,"PWAD",4))
	    {
		I_Error ("Wad file %s doesn't have IWAD "
			 "or PWAD id\n", filename);
	    }
```

### The directory

Each directory entry is 16 bytes `[DOOM w_wad.h:45]` - `[DOOM w_wad.h:51]`:

```c
typedef struct
{
    int			filepos;
    int			size;
    char		name[8];

} filelump_t;
```

- `filepos`: where the lump's bytes start in the file;
- `size`: how many bytes;
- `name`: up to 8 characters, padded with zero bytes (not necessarily NUL-terminated
  when exactly 8 long).

The first entry of `doom1.wad`, at byte 4175796:

```
0c 00 00 00 00 2a 00 00 50 4c 41 59 50 41 4c 00
```

`filepos` = 0x0c = 12 (right after the header), `size` = 0x2a00 = 10752, `name` =
`PLAYPAL` followed by one zero byte.

### IWAD and PWAD

- An **IWAD** ("internal WAD") is a complete game: all graphics, sounds and maps.
- A **PWAD** ("patch WAD") adds to or replaces parts of an IWAD: usually new maps, and
  sometimes new textures. A level you make in a map editor is saved as a PWAD.

When several WADs are loaded, their lumps are all put into one list in load order. A
lookup by name searches the list **from the end**, so a later file wins
`[DOOM w_wad.c:376]` - `[DOOM w_wad.c:379]`:

```c
    // scan backwards so patch lump files take precedence
    lump_p = lumpinfo + numlumps;

    while (lump_p-- != lumpinfo)
```

kDOOM's `wad_find` does the same, looping `for (int i = num_lumps - 1; i >= 0; --i)`
`[kDOOM src/wad.c:131]`. A PWAD containing a lump named `E1M1` replaces the IWAD's
first map.

The original game would not load PWADs with the shareware IWAD
`[DOOM d_main.c:1037]` - `[DOOM d_main.c:1039]`:

```c
	if ( gamemode == shareware)
	    I_Error("\nYou cannot -file with the shareware "
		    "version. Register!");
```

kDOOM has no such rule, so you can test your own maps with `doom1.wad`.

### Markers

Some lumps have size 0. They are **markers**: names that only separate groups of lumps.
The map lump `E1M1` in `doom1.wad` is one (offset 67500, size 0), and so are `S_START`
/ `S_END` (around the sprites), `F_START` / `F_END` (around the flats) and `P_START` /
`P_END` (around the wall patches). In `doom1.wad` these sit at directory indices 552 and
1036 (`S_`), 1206 and 1263 (`F_`), and 1037 and 1205 (`P_`).

## Maps

### The map lumps

A map is a marker lump with the map's name followed by ten lumps in a fixed order
`[DOOM doomdata.h:41]` - `[DOOM doomdata.h:56]`:

```c
// Lump order in a map WAD: each map needs a couple of lumps
// to provide a complete scene geometry description.
enum
{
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
};
```

Here is E1M1 in `doom1.wad`, with the size of one record from the structs below and the
number of records (size / record size):

| Index | Lump | Bytes | Record size | Records |
|-------|------|-------|-------------|---------|
| 6 | `E1M1` | 0 | - | marker |
| 7 | `THINGS` | 1380 | 10 | 138 things |
| 8 | `LINEDEFS` | 6650 | 14 | 475 lines |
| 9 | `SIDEDEFS` | 19440 | 30 | 648 sides |
| 10 | `VERTEXES` | 1868 | 4 | 467 vertices |
| 11 | `SEGS` | 8784 | 12 | 732 segs |
| 12 | `SSECTORS` | 948 | 4 | 237 subsectors |
| 13 | `NODES` | 6608 | 28 | 236 nodes |
| 14 | `SECTORS` | 2210 | 26 | 85 sectors |
| 15 | `REJECT` | 904 | - | 85 x 85 bits |
| 16 | `BLOCKMAP` | 6922 | - | grid |

(Every field in these structs is a 16-bit `short`, or an 8-byte name, so the record
sizes are easy to add up: a vertex is 2 shorts = 4 bytes.)

The comments tell you which lumps a mapper draws ("from editing": THINGS, LINEDEFS,
SIDEDEFS, SECTORS and the original VERTEXES) and which ones a **node builder** program
computes from them (SEGS, SSECTORS, NODES, REJECT, BLOCKMAP, and extra vertices for
"BSP splits").

### Vertices and linedefs

A **vertex** is a corner point: `short x; short y;` (Preamble 21). A **linedef** is a
wall line between two vertices `[DOOM doomdata.h:84]` - `[DOOM doomdata.h:93]`:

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

`v1` and `v2` are vertex numbers; `sidenum` are sidedef numbers for the right (front)
and left (back) side; `-1` means there is no back side: a solid outer wall. `flags` are
bits such as `ML_BLOCKING 1` (solid), `ML_TWOSIDED 4`, `ML_DONTPEGTOP 8`,
`ML_DONTPEGBOTTOM 16`, `ML_SECRET 32` `[DOOM doomdata.h:101]` - `[DOOM doomdata.h:126]`.
`special` and `tag` are explained under "Linedef specials" below.

Worked example, the first linedef of E1M1: `(0, 1, 1, 0, 0, 0, -1)`. It runs from vertex
0 to vertex 1, flags 1 (blocking), no special, no tag, front sidedef 0, no back side.
Vertex 0 is (1088, -3680).

### Sidedefs

A **sidedef** says what one side of a linedef looks like `[DOOM doomdata.h:69]` -
`[DOOM doomdata.h:78]`:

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

Three texture names (upper, lower and middle part of the wall; `-` means none), two
offsets that shift the texture, and the sector this side faces. E1M1's sidedef 0:
offsets (0, 0), upper `-`, lower `-`, middle `DOOR3`, sector 40.

### Sectors

A **sector** is an area of the map with one floor and one ceiling
`[DOOM doomdata.h:141]` - `[DOOM doomdata.h:150]`:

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

E1M1's sector 0: floor 0, ceiling 72, floor flat `FLOOR4_8`, ceiling flat `CEIL3_5`,
light 160, no special, tag 0. Light levels run from 0 (dark) to 255 (bright); the
renderer uses only the top 4 bits (`#define LIGHTSEGSHIFT 4` `[DOOM r_main.h:70]`), so
160 >> 4 = level 10 of 16.

### Things

A **thing** is anything placed on the map that is not a wall: the player start,
monsters, weapons, ammo, health, decorations `[DOOM doomdata.h:203]` -
`[DOOM doomdata.h:210]`:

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

`angle` is in degrees, `type` says what it is, and `options` holds bits such as which
skill levels it appears on: `MTF_EASY 1`, `MTF_NORMAL 2`, `MTF_HARD 4`, `MTF_AMBUSH 8`
`[DOOM doomdef.h:140]` - `[DOOM doomdef.h:145]`. E1M1's first thing is
`(1056, -3616, 90, 1, 7)`: player 1 start, facing north, present on all skills
(1 + 2 + 4 = 7).

### Segs, subsectors and nodes: the BSP

These three lumps form the **BSP tree** (binary space partitioning tree). The problem
they solve: to draw the view, the renderer must know which walls are in front of which,
and drawing near walls first lets it stop as soon as the screen is full. Sorting
hundreds of walls by distance every frame would be slow. Instead, the node builder cuts
the map once, in advance:

1. Pick a line, the **partition**, and split the whole map into the part on its right
   (front) and the part on its left (back). Linedefs that cross the partition are cut
   in two.
2. Do the same to each half, and again, until each piece is **convex** (no wall of the
   piece can hide another wall of the same piece).

The result:

- **Segs**: pieces of linedefs after cutting `[DOOM doomdata.h:163]` -
  `[DOOM doomdata.h:171]` (`v1`, `v2`, `angle`, `linedef`, `side`, `offset`).
- **Subsectors** ("SSECTORS"): the convex pieces. Each is a run of consecutive segs:
  `short numsegs; short firstseg;` `[DOOM doomdata.h:153]` - `[DOOM doomdata.h:158]`.
- **Nodes**: the partitions. Each has a line (`x`, `y`, `dx`, `dy`), a bounding box for
  each side, and two children `[DOOM doomdata.h:180]` - `[DOOM doomdata.h:196]`:

```c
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

A child number with bit 15 set is a subsector, not another node:
`#define NF_SUBSECTOR 0x8000` `[DOOM doomdata.h:178]`. A binary tree whose leaves are
the subsectors has one node fewer than leaves, which is exactly what E1M1 shows: 237
subsectors and 236 nodes.

The **root** of the tree is the last node. Finding the subsector that contains a point
walks from the root, choosing a side at each node with the cross-product test of
Preamble 21 `[DOOM r_main.c:813]` - `[DOOM r_main.c:822]`:

```c
    nodenum = numnodes-1;

    while (! (nodenum & NF_SUBSECTOR) )
    {
	node = &nodes[nodenum];
	side = R_PointOnSide (x, y, node);
	nodenum = node->children[side];
    }

    return &subsectors[nodenum & ~NF_SUBSECTOR];
```

kDOOM's `map_subsector` is the same loop in float `[kDOOM src/map.c:211]` -
`[kDOOM src/map.c:218]`. E1M1's root node (node 235) has partition (2176, -3776) with
direction (0, -32) and children 128 and 234: both are nodes (bit 15 clear), so the walk
continues.

To **draw**, the renderer visits the side of each node that the viewer is on first
("Recursively divide front space"), then the other side only if its bounding box can
be visible `[DOOM r_bsp.c:569]` - `[DOOM r_bsp.c:577]`:

```c
    // Decide which side the view point is on.
    side = R_PointOnSide (viewx, viewy, bsp);

    // Recursively divide front space.
    R_RenderBSPNode (bsp->children[side]);

    // Possibly divide back space.
    if (R_CheckBBox (bsp->bbox[side^1]))
	R_RenderBSPNode (bsp->children[side^1]);
```

This visits subsectors from nearest to farthest without any sorting. Chapter 28 builds
kDOOM's version.

### REJECT and BLOCKMAP

The last two lumps are lookup tables ("LUT" in the comments):

- **REJECT**: "sector-sector visibility", one bit per pair of sectors saying "these two
  can never see each other". E1M1 has 85 sectors: 85 x 85 = 7225 bits, rounded up to
  904 bytes, the lump's size.
- **BLOCKMAP**: "motion clipping, walls/grid element", a grid of 128-unit squares
  (`#define MAPBLOCKUNITS 128` `[DOOM p_local.h:38]`) listing the linedefs in each
  square, to find nearby walls quickly.

kDOOM reads neither. It loads vertices, sectors, sidedefs and linedefs
(`load_geometry`, `[kDOOM src/map.c:234]` - `[kDOOM src/map.c:243]`) and segs,
subsectors, nodes and things (`load_bsp`, `[kDOOM src/map.c:250]` -
`[kDOOM src/map.c:258]`), and does its own simpler checks for sight and collision.

## Colour: PLAYPAL and COLORMAP

### PLAYPAL: 14 palettes

Doom's pictures are 8-bit palette pictures (Preamble 19). The palette is the `PLAYPAL`
lump, the first lump in `doom1.wad`: 10752 bytes = 14 x 768, so **14 palettes** of 256
RGB colours. Palette 0 is normal; the others are tinted for effects, as the status bar
code shows `[DOOM st_stuff.c:70]` - `[DOOM st_stuff.c:76]`:

```c
// For damage/bonus red-/gold-shifts
#define STARTREDPALS		1
#define STARTBONUSPALS		9
#define NUMREDPALS			8
#define NUMBONUSPALS		4
// Radiation suit, green shift.
#define RADIATIONPAL		13
```

So palettes 1-8 are increasingly red (damage), 9-12 gold (the "bonus" flash when you
pick something up) and 13 green (radiation suit). The renderer never changes; only the palette used
to turn bytes into colours does. kDOOM does exactly this in `convert` (Preamble 19).

### COLORMAP: light without new colours

Doom has dark rooms and fades walls with distance, but it cannot invent new colours: it
only has the 256 in the palette. The trick is the `COLORMAP` lump: tables that map each
palette index to the index of a darker colour. In `doom1.wad` it is 8704 bytes =
34 x 256: **34 tables** of 256 bytes. The id code loads it in `R_InitColormaps`
`[DOOM r_data.c:633]` - `[DOOM r_data.c:644]`:

```c
void R_InitColormaps (void)
{
    int	lump, length;

    // Load in the light tables,
    //  256 byte align tables.
    lump = W_GetNumForName("COLORMAP");
    length = W_LumpLength (lump) + 255;
    colormaps = Z_Malloc (length, PU_STATIC, 0);
    colormaps = (byte *)( ((int)colormaps + 255)&~0xff);
    W_ReadLump (lump,colormaps);
}
```

- Tables 0-31 are 32 light levels, from full bright (0) to darkest (31):
  `#define NUMCOLORMAPS 32` `[DOOM r_main.h:87]`. Table 0 is the identity: its first
  bytes in `doom1.wad` are 0, 1, 2, 3, 4, 5, 6, 7 (each colour maps to itself).
- Table 32 is the invulnerability effect, an inverted grey scale:
  `#define INVERSECOLORMAP 32` `[DOOM p_user.c:41]`. Its first bytes are 4, 81, 80, 89,
  ...
- Table 33: in `doom1.wad` every byte of it is 0, so it maps everything to palette
  index 0, black.

Darkening a pixel is then one table lookup: `colormap[level * 256 + index]`. Chapter 27
shows kDOOM's version.

## Pictures

### Patches

Most of Doom's pictures (wall pieces, sprites, the status bar, menus) are **patches**.
A patch starts with a small header `[DOOM r_defs.h:356]` - `[DOOM r_defs.h:364]`:

```c
typedef struct
{
    short		width;		// bounding box size
    short		height;
    short		leftoffset;	// pixels to the left of origin
    short		topoffset;	// pixels below the origin
    int			columnofs[8];	// only [width] used
    // the [0] is &columnofs[width]
} patch_t;
```

followed, for each column, by a list of **posts**: vertical runs of opaque pixels
`[DOOM r_defs.h:284]` - `[DOOM r_defs.h:289]`:

```c
// posts are runs of non masked source pixels
typedef struct
{
    byte		topdelta;	// -1 is the last post in a column
    byte		length; 	// length data bytes follows
} post_t;
```

Gaps between posts are transparent, which is how a sprite can have holes and an
irregular outline. `columnofs[x]` is the byte offset of column `x`'s posts. Chapter 5
decodes them.

### Flats

Floors and ceilings are **flats**: raw 64 x 64 = 4096-byte pictures with no header,
stored between the `F_START` and `F_END` markers `[DOOM r_data.c:585]` -
`[DOOM r_data.c:586]`:

```c
    firstflat = W_GetNumForName ("F_START") + 1;
    lastflat = W_GetNumForName ("F_END") - 1;
```

`FLOOR4_8` in `doom1.wad` is 4096 bytes.

### Sprites

**Sprites** are the patches for things (monsters, items, weapons on the ground), stored
between `S_START` and `S_END` `[DOOM r_data.c:608]` - `[DOOM r_data.c:609]`. Their names
encode four parts: a 4-letter sprite name, a frame letter, and a rotation digit. For
example `TROOA1` (lump 702 in `doom1.wad`) is sprite `TROO` (the imp), frame `A`,
rotation `1` (seen from the front). Chapter 6 explains the full naming.

### Textures

A wall **texture** is not stored as one picture. It is a recipe: a size and a list of
patches to paste at given positions `[DOOM r_data.c:69]` - `[DOOM r_data.c:93]`:

```c
typedef struct
{
    short	originx;
    short	originy;
    short	patch;
    short	stepdir;
    short	colormap;
} mappatch_t;
```

```c
typedef struct
{
    char		name[8];
    boolean		masked;
    short		width;
    short		height;
    void		**columndirectory;	// OBSOLETE
    short		patchcount;
    mappatch_t	patches[1];
} maptexture_t;
```

The recipes are in the `TEXTURE1` lump (and `TEXTURE2`, in the registered and Doom II
IWADs; `doom1.wad` has only `TEXTURE1`). The `patch` field is an index into the
`PNAMES` lump, a list of patch names `[DOOM r_data.c:448]`, `[DOOM r_data.c:463]`,
`[DOOM r_data.c:468]`. Building textures from patches saved a lot of space: one brick
patch can appear in dozens of textures. Chapter 5 composes them.

## Time: the 35 Hz tic

Doom's world advances in steps called **tics**: `#define TICRATE 35`
`[DOOM doomdef.h:122]`, 35 per second. Every duration in the game is a number of tics,
for example `INVULNTICS = (30*TICRATE)` `[DOOM doomdef.h:235]` for the 30-second
invulnerability. kDOOM keeps the same unit (`#define TICRATE 35`
`[kDOOM src/game.h:41]`) and runs exactly 35 tics per second of game time, drawing
between them (Preamble 17).

The screen is `#define SCREENWIDTH 320` and `#define SCREENHEIGHT 200`
`[DOOM doomdef.h:110]` - `[DOOM doomdef.h:112]`; kDOOM's framebuffer is the same size.

## Thing types

The `type` of a map thing is a number chosen by the map editor, called the "doomednum"
(editor number). The game's big table of object kinds, `mobjinfo`, records the editor
number of each kind as its first field `[DOOM info.h:1305]` - `[DOOM info.h:1307]`:

```c
typedef struct
{
    int	doomednum;
```

For example, the monster kind `MT_POSSESSED` `[DOOM info.c:1134]` -
`[DOOM info.c:1135]`:

```c
    {		// MT_POSSESSED
	3004,		// doomednum
	S_POSS_STND,		// spawnstate
```

When a map loads, each thing's type is looked up in the table:
`if (mthing->type == mobjinfo[i].doomednum)` `[DOOM p_mobj.c:755]`. Player starts are
special: types 1-4 are the four players' start spots, recorded and not spawned as
ordinary objects `[DOOM p_mobj.c:729]` - `[DOOM p_mobj.c:732]`. The player's own
`mobjinfo` entry has doomednum -1 `[DOOM info.c:1108]` - `[DOOM info.c:1109]`, meaning
"cannot be placed by number". kDOOM has its own table in `info.c` (Chapter 10), and
Appendix 6 lists every type.

## Linedef specials

A linedef's `special` field makes it do something, and its `tag` field says what it
does it to: every sector with the same `tag` number. For example:

- Special **1** is a door you open by pressing Use on it: in the id code's "use" handler
  it is `case 1: // Vertical Door` `[DOOM p_switch.c:326]`. It needs no tag: it opens
  the sector on its other side.
- Special **11** is the exit switch `[DOOM p_switch.c:359]` - `[DOOM p_switch.c:363]`:

```c
      case 11:
	// Exit level
	P_ChangeSwitchTexture(line,0);
	G_ExitLevel ();
	break;
```

There are specials for doors, lifts, moving floors and ceilings, crushers, stairs,
lights, teleporters and exits, triggered by using, walking over or shooting a line.
Sectors have specials too (blinking lights, damaging floors). kDOOM implements all 141
vanilla line types (its `README.md`); Chapters 20 to 24 build them, and Appendix 5 lists
them.

## Making maps: a map editor and OTEX

You do not write map lumps by hand. You draw them in a **map editor**. kDOOM is designed
to play maps made in **a map editor** (the editor), a free Windows map editor (see
[`sources.md`](sources.md)). The short version from kDOOM's `README.md`:

1. Choose the game configuration **Doom: Doom (Doom format)** or **Doom: Doom 2 (Doom
   format)**.
2. Add your IWAD as a resource.
3. Keep the default node builder (**ZenNode - Normal**) or use **ZDBSP - Normal (no
   reject)**. The node builder is the program that computes SEGS, SSECTORS, NODES,
   REJECT and BLOCKMAP when you save. Do not use the compressed, UDMF or GL node
   builders: kDOOM reads only the classic formats described above.
4. In Testing, set the application to `kdoom.exe` and keep the editor's default parameters;
   press F9 to play the map.

The shareware IWAD only has episode 1's textures. **OTEX** is a free texture pack (2600+
wall textures and 1300+ flats, according to kDOOM's `README.md`) distributed as a WAD
with its own `PNAMES` and `TEXTURE2`. You load it as a PWAD between the IWAD and your
map:

```sh
kdoom -file wad/OTEX_1.1.WAD maps/mymap.wad
```

kDOOM reads each WAD's `TEXTURE1`/`TEXTURE2` with that same WAD's `PNAMES`, so OTEX never
breaks the IWAD's textures. [`../TUTORIAL.md`](../TUTORIAL.md) walks through downloading
the editor and OTEX, setting them up, and building a complete first level. OTEX has its own
licence; read `OTEX_1.1.TXT` before you share a map that uses it (TUTORIAL.md section
3.2 quotes it).

## Try it

This program reads a WAD's header and prints the first 17 directory entries: the
palette, colormap and other lumps, then E1M1 and its ten map lumps.

1. Create `waddir.c` in your experiment folder:

   ```c
   #include <stdint.h>
   #include <stdio.h>
   #include <stdlib.h>
   #include <string.h>

   static int32_t i32(const uint8_t *p) {
     return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                      ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
   }

   int main(int argc, char **argv) {
     FILE *f = fopen(argc > 1 ? argv[1] : "doom1.wad", "rb");
     if (!f)
       return 1;
     fseek(f, 0, SEEK_END);
     long size = ftell(f);
     fseek(f, 0, SEEK_SET);
     uint8_t *w = malloc((size_t)size);
     if (!w || fread(w, 1, (size_t)size, f) != (size_t)size)
       return 1;
     fclose(f);
     int32_t count = i32(w + 4), dir = i32(w + 8);
     printf("id %.4s, %d lumps, directory at %d, file %ld bytes\n",
            (const char *)w, count, dir, size);
     for (int32_t i = 0; i < count && i < 17; ++i) {
       const uint8_t *e = w + dir + i * 16;
       printf("%4d %-8.8s offset %8d size %6d\n", i, (const char *)e + 8,
              i32(e), i32(e + 4));
     }
     free(w);
     return 0;
   }
   ```

   `i32` builds a little-endian 32-bit number from 4 bytes, the same way kDOOM's
   `wad_i32` does (Chapter 3). `%.4s` prints at most 4 characters, because the
   identification is not NUL-terminated; `%-8.8s` prints at most 8 characters of the
   name, left-aligned in 8 columns, because a name of exactly 8 letters has no NUL
   either `[C11 7.21.6.1]`.

2. Compile (the raylib flags are unused here, but harmless):

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra waddir.c -o waddir.exe -I C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/include -L C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
   ```

3. Run it on the shareware IWAD:

   ```sh
   ./waddir.exe C:/Users/you/Desktop/kDOOM/wad/doom1.wad
   ```

   Expected output (as printed for us):

   ```
   id IWAD, 1264 lumps, directory at 4175796, file 4196020 bytes
      0 PLAYPAL  offset       12 size  10752
      1 COLORMAP offset    10764 size   8704
      2 ENDOOM   offset    19468 size   4000
      3 DEMO1    offset    23468 size  20118
      4 DEMO2    offset    43588 size  15358
      5 DEMO3    offset    58948 size   8550
      6 E1M1     offset    67500 size      0
      7 THINGS   offset    67500 size   1380
      8 LINEDEFS offset    68880 size   6650
      9 SIDEDEFS offset    75532 size  19440
     10 VERTEXES offset    94972 size   1868
     11 SEGS     offset    96840 size   8784
     12 SSECTORS offset   105624 size    948
     13 NODES    offset   106572 size   6608
     14 SECTORS  offset   113180 size   2210
     15 REJECT   offset   115392 size    904
     16 BLOCKMAP offset   116296 size   6922
   ```

   Check the numbers against this preamble: 14 x 768 = 10752, 34 x 256 = 8704, the
   E1M1 marker of size 0, and each map lump's size divided by its record size.

4. Change the `17` to `count` and redirect the output to a file
   (`./waddir.exe .../doom1.wad > dir.txt`). Find `DSPISTOL`, `F_START`, `TROOA1` and
   `TEXTURE1` in it.

## Checkpoint

You can now:

- name Doom's game modes and their IWADs, and say what a PWAD is;
- decode a WAD header and a directory entry byte by byte;
- explain why later WADs override earlier ones;
- list the ten map lumps in order, say which the mapper draws and which the node
  builder makes, and give each record's size;
- explain what a BSP tree is, why Doom uses it, and how to walk it;
- explain PLAYPAL's 14 palettes and COLORMAP's 34 tables;
- tell patches, posts, flats, sprites and textures apart;
- explain thing types (doomednums) and linedef specials with tags;
- describe the roles of a map editor, the node builder and OTEX.

## Exercises

1. A WAD starts with `50 57 41 44 0b 00 00 00 40 1f 00 00`. What kind of WAD is it, how
   many lumps does it have, and where is the directory?
2. A directory entry is `9c 1b 01 00 64 05 00 00 54 48 49 4e 47 53 00 00`. Decode it.
3. A map's LINEDEFS lump is 1386 bytes. How many linedefs does it have? Its SSECTORS
   lump has 60 subsectors; how many nodes do you expect?
4. Two WADs are loaded: `doom1.wad`, then `mymap.wad`, which also contains a lump named
   `E1M1`. Which E1M1 is played, and which line of the id source explains why?
5. A pixel has palette index 100 and lies in a sector with light level 31 (of the 32
   levels). How does Doom find its colour, in words?
6. In a node's `children[2]`, the value 0x8005 appears. What does it mean?
7. Why can't kDOOM play a map saved with a GL or UDMF node builder?
8. A thing has `options = 4`. On which skill levels does it appear?

## Answers

1. `PWAD`; 0x0000000b = 11 lumps; directory at 0x00001f40 = 8000. (11 lumps is typical
   of a WAD holding one map: the marker plus ten map lumps.)
2. `filepos` = 0x00011b9c = 72604, `size` = 0x00000564 = 1380, name `THINGS`. 1380 / 10
   = 138 things.
3. 1386 / 14 = 99 linedefs. A binary tree with 60 leaves has 59 nodes, so NODES should
   be 59 x 28 = 1652 bytes.
4. The one in `mymap.wad`: lookups scan the lump list backwards so that "patch lump files
   take precedence" `[DOOM w_wad.c:376]`, and kDOOM's `wad_find` also searches from the
   last lump `[kDOOM src/wad.c:131]`.
5. It uses colormap table 31, the darkest light table: the colour index becomes
   `COLORMAP[31 * 256 + 100]`, a darker palette entry, and that index is looked up in
   the current PLAYPAL palette to get red, green and blue.
6. Bit 15 (0x8000, `NF_SUBSECTOR` `[DOOM doomdata.h:178]`) is set, so the child is not
   a node but subsector 0x8005 & 0x7FFF = 5.
7. Those builders write their results in other, extended formats; kDOOM reads only the
   classic SEGS, SSECTORS and NODES records described here (its `README.md` lists
   "extended, compressed or GL nodes" and UDMF under "Not implemented").
8. Only on the hard skills: 4 is `MTF_HARD` `[DOOM doomdef.h:142]`, and neither
   `MTF_EASY` (1) nor `MTF_NORMAL` (2) is set.

> **Next:** [Preamble 23 - The Code Style](preamble-23-the-code-style.md)
