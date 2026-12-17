# Appendix 4 - Graphics Formats

> **Part of:** the appendices, after [Appendix 3 - The Map Lumps](appendix-03-map-lumps.md)
>
> **Purpose:** the byte layout of every graphics lump kDOOM reads (`PLAYPAL`, `COLORMAP`, patches, flats, `PNAMES`, `TEXTURE1`/`TEXTURE2`, sprite names, Boom `ANIMATED` and `SWITCHES`), cited from id Software's source and from the kDOOM lines that read them.

---

## Words used in this appendix

- **Pixel** - one dot of a picture.
- **Palette** - a list of 256 colors. Doom pictures do not store colors; each pixel is
  one byte, a **palette index** 0..255, that says which palette color to use.
- **RGB** - a color given as three bytes: red, green, blue, each 0..255.
- **Colormap** - a table of 256 bytes that maps a palette index to another palette
  index, for example to a darker version of the same color.
- **Patch** - a picture stored in Doom's column format, with transparent holes. Wall
  pieces, sprites, the status bar and menus are patches.
- **Post** - one vertical run of non-transparent pixels in one column of a patch.
- **Flat** - a 64 x 64 floor or ceiling picture with no header.
- **Texture** - a wall picture built from one or more patches placed on a rectangle;
  described in `TEXTURE1`/`TEXTURE2`.
- **Sprite** - a patch that shows a thing (monster, item, effect) from one direction.
- **Row-major / column-major** - the order in which a 2D picture is stored as a line of
  bytes: row by row (flats) or column by column (patches, and kDOOM's `pic_t`).

kDOOM keeps every decoded picture in a `pic_t` `[kDOOM src/gfx.h:43-49]`:

```c
typedef struct {
  char name[9]; // Texture name (empty for patches).
  int w, h;     // Size in pixels.
  int ox, oy;   // Patch left and top offsets.
  uint8_t *px;  // Palette indices, px[x * h + y].
  uint8_t *op;  // Opacity, 1 where a patch post covered the pixel.
} pic_t;
```

Pixel (x, y) is at `px[x * h + y]`: the pixels of one column are next to each other in
memory, which is what a column renderer wants.

---

## PLAYPAL - the palettes

**Layout.** 14 palettes, one after another. Each palette is 256 colors of 3 bytes
(R, G, B), so 768 bytes per palette and `14 * 768 = 10752` bytes in all. doom1.wad's
`PLAYPAL` is exactly 10752 bytes.

| Offset | Size | Meaning |
|--------|------|---------|
| `p * 768` | 768 | palette `p` (0..13) |
| `p * 768 + i * 3 + 0` | 1 | red of color `i` |
| `p * 768 + i * 3 + 1` | 1 | green of color `i` |
| `p * 768 + i * 3 + 2` | 1 | blue of color `i` |

id selects a palette as `W_CacheLumpNum (lu_palette, PU_CACHE)+palette*768`
`[DOOM st_stuff.c:1048]`. The meaning of each palette comes from id's constants
`[DOOM st_stuff.c:71-76]`:

| Palette | Use | id constant |
|---------|-----|-------------|
| 0 | normal | |
| 1-8 | red tint, stronger with higher number (pain, berserk) | `STARTREDPALS 1`, `NUMREDPALS 8` |
| 9-12 | gold tint (item pickup) | `STARTBONUSPALS 9`, `NUMBONUSPALS 4` |
| 13 | green tint (radiation suit) | `RADIATIONPAL 13` |

kDOOM's `gfx_init` keeps a pointer to the lump (`g_playpal = wad_lump(pal)->data`
`[kDOOM src/gfx.c:487]`). `hud_palette` picks the palette number with the same ranges
`[kDOOM src/hud.c:223-232]`, and `convert` turns each framebuffer byte into RGBA every
frame `[kDOOM src/main.c:654-655]`:

```c
 * occlusion. If the post-processing shader is unavailable, force it opaque
 * so raylib's default blending cannot discard pixels.
```

**Worked example** (doom1.wad). The first 12 bytes of `PLAYPAL` are
`00 00 00 1f 17 0b 17 0f 07 4b 4b 4b`: color 0 is (0, 0, 0) black, color 1 is
(31, 23, 11), color 2 is (23, 15, 7), color 3 is (75, 75, 75). Color 4 in several
palettes:

| Palette | Color 4 (R, G, B) |
|---------|-------------------|
| 0 normal | (255, 255, 255) |
| 1 light red | (255, 227, 227) |
| 8 strongest red | (255, 29, 29) |
| 9 light gold | (250, 247, 232) |
| 13 radiation green | (224, 255, 224) |

---

## COLORMAP - the light tables

**Layout.** 34 tables of 256 bytes = 8704 bytes (doom1.wad's `COLORMAP` is 8704 bytes).
Table `m` maps palette index `i` to `COLORMAP[m * 256 + i]`.

| Table | Meaning | Source |
|-------|---------|--------|
| 0 | full brightness (identity for most colors) | |
| 1..31 | darker and darker; 31 is darkest | `NUMCOLORMAPS 32` `[DOOM r_main.h:87]` |
| 32 | invulnerability (inverted grey) | `INVERSECOLORMAP 32` `[DOOM p_user.c:41]` |
| 33 | all black in doom1.wad (bytes 0..7 of table 33 are all 0) | measured |

id loads the lump as-is `[DOOM r_data.c:639-643]` and, for a "fixed" colormap, uses
`colormaps + player->fixedcolormap*256*sizeof(lighttable_t)` `[DOOM r_main.c:849-851]`.

kDOOM keeps a pointer (`g_colormap` `[kDOOM src/gfx.c:487]`) and picks a table in
`render_shade` `[kDOOM src/render.c:2402-2419]`:

```c
const uint8_t *render_shade(int light, float z) {
  if (light == RENDER_FUZZ)
    return NULL;
  if (fixed_cm >= 0)
    return g_colormap + fixed_cm * 256;
  if (light < 0)
    return g_colormap;
  if (light_mode != RENDER_LIGHT_SOFTWARE &&
      light_mode != RENDER_LIGHT_VANILLA) {
    shade_t s = make_shade(light, z);
    if (s.cm)
      return s.cm;
    int row = clampi((int)((1.0f - s.mul) * 31.0f + 0.5f), 0, 31);
    return g_colormap + row * 256;
  }
  int level = (15 - light) * 4 - (int)fminf(1280.0f / z, 23.0f);
  return g_colormap + clampi(level, 0, 31) * 256;
}
```

`light` is the sector light divided by 16 (`s->light >> 4` `[kDOOM src/render.c:1817]`),
so 0..15; `z` is the distance. The fixed table is 32 while invulnerable and 0 with the
light amplification visor (`hud_colormap` `[kDOOM src/hud.c:234-238]`; id uses table 1
for the visor `[DOOM p_user.c:377]`). The fuzz effect of spectres darkens with table 6
(`g_colormap[6 * 256 + ...]` `[kDOOM src/render.c:1660]`).

**Worked example** (doom1.wad). Palette index 4 (white) through several tables:

| Table | 0 | 8 | 16 | 24 | 31 | 32 | 33 |
|-------|---|---|----|----|----|----|----|
| `COLORMAP[t * 256 + 4]` | 4 | 87 | 97 | 106 | 8 | 0 | 0 |

White stays white at full light, becomes darker greys, and turns into black (index 0)
in the inverse table 32.

---

## Patches (the picture format)

**Header** `[DOOM r_defs.h:356-364]`:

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

| Offset | Size | Type | id field | Meaning | kDOOM |
|--------|------|------|----------|---------|-------|
| 0 | 2 | short | `width` | width in pixels | `p->w` `[kDOOM src/gfx.c:438]` |
| 2 | 2 | short | `height` | height in pixels | `p->h` `[kDOOM src/gfx.c:438]` |
| 4 | 2 | short | `leftoffset` | x of the picture's origin (hot spot) | `p->ox` `[kDOOM src/gfx.c:439]` |
| 6 | 2 | short | `topoffset` | y of the origin | `p->oy` `[kDOOM src/gfx.c:439]` |
| 8 | 4 * width | int32[] | `columnofs` | offset of each column's data, from the start of the lump | `wad_i32(d + 8 + x * 4)` `[kDOOM src/gfx.c:441]` |

**Columns and posts** `[DOOM r_defs.h:284-292]`:

```c
// posts are runs of non masked source pixels
typedef struct
{
    byte		topdelta;	// -1 is the last post in a column
    byte		length; 	// length data bytes follows
} post_t;

// column_t is a list of 0 or more post_t, (byte)-1 terminated
typedef post_t	column_t;
```

A column is a list of posts. Each post is:

| Offset in post | Size | Meaning |
|----------------|------|---------|
| 0 | 1 | `topdelta`: row of the first pixel; `0xFF` instead ends the column |
| 1 | 1 | `length`: number of pixels |
| 2 | 1 | unused byte |
| 3 | `length` | the pixels (palette indices), top to bottom |
| 3 + `length` | 1 | unused byte |

So the next post starts `length + 4` bytes later. id's patch drawer shows all of this:
it reads pixels from `(byte *)column + 3`, stops at `topdelta != 0xff`, and steps with
`column->length + 4` `[DOOM v_video.c:245-260]`. The sprite drawer does the same
`[DOOM r_things.c:359-384]`.

**kDOOM's decoder**, `decode_patch` `[kDOOM src/gfx.c:436-443]` and `decode_column`
`[kDOOM src/gfx.c:141-148]`:

```c
static void decode_column(pic_t *p, int x, const uint8_t *post) {
  for (; post[0] != 0xFF; post += post[1] + 4)
    for (int j = 0; j < post[1]; ++j)
      if (post[0] + j < p->h) {
        p->px[x * p->h + post[0] + j] = post[3 + j];
        p->op[x * p->h + post[0] + j] = 1;
      }
}
```

`post[0]` is `topdelta`, `post[1]` is `length`, `post[3 + j]` is pixel `j`. Every pixel
a post covers gets opacity 1 in `op`; the rest stay 0 (transparent) from `calloc` in
`pic_alloc` `[kDOOM src/gfx.c:127-132]`. Patches are decoded on first use and cached by
lump index (`gfx_patch` `[kDOOM src/gfx.c:470-475]`).

### Worked example: the whole patch STKEYS0

`STKEYS0` (a status bar graphic) is only 104 bytes in doom1.wad. Hex dump:

```
0000: 07 00 05 00 00 00 ff ff 24 00 00 00 2c 00 00 00
0010: 35 00 00 00 3f 00 00 00 49 00 00 00 53 00 00 00
0020: 5d 00 00 00 01 03 c6 c6 c8 cf cf ff 00 04 c6 c6
0030: ca cb cf cf ff 00 05 c6 c6 00 ca cd cf cf ff 00
0040: 05 c6 c6 ca ca cb cf cf ff 00 05 c8 c8 00 ca cb
0050: cf cf ff 00 05 c8 c8 ca ca cb cf cf ff 00 05 c8
0060: c8 00 ca cb cf cf ff 00
```

Header: width `07 00` = 7, height `05 00` = 5, leftoffset `00 00` = 0, topoffset
`ff ff` = -1. Then 7 column offsets: 36, 44, 53, 63, 73, 83, 93 (`0x24`, `0x2c`, ...).
The header is `8 + 7 * 4 = 36` bytes, so column 0 starts right after it.

Column 0 at offset 36: `01 03 c6 c6 c8 cf cf ff`

| Byte | Value | Meaning |
|------|-------|---------|
| `01` | 1 | topdelta: start at row 1 |
| `03` | 3 | length: 3 pixels |
| `c6` | | unused |
| `c6 c8 cf` | 198, 200, 207 | pixels for rows 1, 2, 3 |
| `cf` | | unused |
| `ff` | | end of column |

`8` bytes: the next column starts at `36 + 8 = 44`, matching `columnofs[1]`. Column 1
at 44 is `00 04 c6 c6 ca cb cf cf ff`: one post at row 0 with 4 pixels. Decoding all 7
columns gives this opacity map (`#` = a post covers the pixel, `.` = transparent):

```
.######
#######
#######
#######
..#####
```

### Worked example: the header of TROOA1

The imp's first frame, `TROOA1`, starts `29 00 39 00 13 00 34 00 ac 00 00 00 ...`:
41 x 57 pixels, leftoffset 19, topoffset 52, first column at byte 172 (`0xac`) =
`8 + 41 * 4`. Its first column is `17 01 5a 5a 5a ff`: one 1-pixel post at row 23
(`0x17`).

---

## Flats

**Layout.** 4096 bytes, no header: 64 rows of 64 palette indices, stored row by row.
Pixel (x, y) is byte `y * 64 + x`. id's span drawer computes that index as
`spot = ((yfrac>>(16-6))&(63*64)) + ((xfrac>>16)&63)` `[DOOM r_draw.c:552]`, "start of
a 64*64 tile image" `[DOOM r_draw.c:511]`.

kDOOM's `gfx_flat` returns the lump bytes directly, following any animation
`[kDOOM src/gfx.c:519-521]`. The floor drawer wraps the world position to 0..63 and
reads `fl[fy * 64 + fx]` `[kDOOM src/render.c:1785-1793]`:

```c
  deriv_t d = {dtxdx, -dtydx, dtxdy, -dtydy};
  shade_t sh = make_shade(light, z);
  float dl[3];
  const float *dyn = NULL;
  if (dlights_on && num_dlights > 0) {
    dyn_at(tx, ty, h, dl);
    dyn = dl;
  }
  float rgb[3];
```

One flat pixel covers one map unit. Every flat in doom1.wad between `F1_START` and
`F1_END` is 4096 bytes (for example `FLOOR0_1`, `FLOOR0_3`). The ceiling flat `F_SKY1`
is not drawn as a flat: a sector whose ceiling is `F_SKY1` gets `sky = true`
`[kDOOM src/map.c:77]` and shows the sky texture.

---

## PNAMES - the patch name list

**Layout.**

| Offset | Size | Type | Meaning |
|--------|------|------|---------|
| 0 | 4 | int32 | number of names `n` |
| 4 + 8 * i | 8 | char[8] | name of patch `i`, NUL-padded |

id reads it into `patchlookup`: the count with `LONG ( *((int *)names) )`, the names
from `names+4` in steps of 8 `[DOOM r_data.c:448-457]`. Texture definitions refer to
patches by their number in this list.

kDOOM does not copy the list. Wherever it needs patch `k`, it takes the name directly
from the lump bytes at `pnames + 4 + k * 8` and looks it up with `wad_find` or
`gfx_patch_named` (`patches_exist` `[kDOOM src/gfx.c:200]`, `compose_texture`
`[kDOOM src/gfx.c:183-186]`). `wad_name` reads at most 8 characters, so the missing NUL
of an 8-character name is not a problem.

**Worked example** (doom1.wad). `PNAMES` is 2804 bytes and starts
`5e 01 00 00 57 41 4c 4c 30 30 5f 33 57 31 33 5f 31 00 00 00`: count `0x15e` = 350,
then `WALL00_3`, `W13_1`, ... `4 + 350 * 8 = 2804`, the exact lump size.

---

## TEXTURE1 and TEXTURE2 - wall texture definitions

**Lump layout.**

| Offset | Size | Type | Meaning |
|--------|------|------|---------|
| 0 | 4 | int32 | number of textures `n` |
| 4 + 4 * i | 4 | int32 | offset of texture `i`'s record, from the start of the lump |
| (at each offset) | 22 + 10 * patchcount | | a `maptexture_t` record |

id reads the count with `LONG(*maptex)` and the offsets from `maptex+1`
`[DOOM r_data.c:463-466]`, then `mtexture = (maptexture_t *) ( (byte *)maptex + offset)`
`[DOOM r_data.c:517-522]`.

**Texture record** `[DOOM r_data.c:84-93]`:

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

`boolean` is an `enum` in C `[DOOM doomtype.h:34]`, and in the file both it and the
obsolete pointer take 4 bytes, which gives these offsets:

| Offset | Size | Type | id field | Meaning | kDOOM reads it in |
|--------|------|------|----------|---------|-------------------|
| 0 | 8 | char[8] | `name` | texture name | `add_texture` `[kDOOM src/gfx.c:220]`, `compose_texture` `[kDOOM src/gfx.c:180]` |
| 8 | 4 | int32 | `masked` | flag; id's `R_InitTextures` does not copy it `[DOOM r_data.c:529-533]` | not read |
| 12 | 2 | short | `width` | width in pixels | `compose_texture`, `wad_i16(t + 12)` `[kDOOM src/gfx.c:181]` |
| 14 | 2 | short | `height` | height in pixels | `compose_texture`, `wad_i16(t + 14)` `[kDOOM src/gfx.c:181]` |
| 16 | 4 | | `columndirectory` | obsolete | not read |
| 20 | 2 | short | `patchcount` | number of patch records | `wad_i16(t + 20)` `[kDOOM src/gfx.c:182]`, `[kDOOM src/gfx.c:198]` |
| 22 | 10 each | `mappatch_t[]` | `patches` | the patches | see below |

**Patch record** `[DOOM r_data.c:69-76]`:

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

| Offset | Size | Type | id field | Meaning | kDOOM reads it in |
|--------|------|------|----------|---------|-------------------|
| 0 | 2 | short | `originx` | x of the patch's top-left corner in the texture | `wad_i16(r)` `[kDOOM src/gfx.c:187]` |
| 2 | 2 | short | `originy` | y of the patch's top-left corner | `wad_i16(r + 2)` `[kDOOM src/gfx.c:187]` |
| 4 | 2 | short | `patch` | index into `PNAMES` | `wad_i16(r + 4)` `[kDOOM src/gfx.c:183]`, `[kDOOM src/gfx.c:200]` |
| 6 | 2 | short | `stepdir` | unused | not read |
| 8 | 2 | short | `colormap` | unused | not read |

id copies `originx`, `originy` and `patchlookup[patch]` and stops with "Missing patch in
texture" if a patch is not found `[DOOM r_data.c:537-547]`.

**kDOOM's texture pipeline.**

1. `load_texture_lumps` visits every lump named `TEXTURE1` or `TEXTURE2` in every WAD
   `[kDOOM src/gfx.c:257-262]` (id reads only one `TEXTURE1` and one `TEXTURE2`
   `[DOOM r_data.c:463-473]`).
2. `pnames_for` pairs it with the `PNAMES` of the same WAD, or else the last `PNAMES`
   before it `[kDOOM src/gfx.c:247-252]`.
3. `load_textures` walks the offset table `[kDOOM src/gfx.c:230-237]` and
   `add_texture` registers each record `[kDOOM src/gfx.c:215-222]`, skipping any texture
   with a missing patch (`patches_exist` `[kDOOM src/gfx.c:197-203]`) instead of
   stopping the game.
4. `gfx_tex` composes a texture the first time it is drawn `[kDOOM src/gfx.c:506-515]`:
   `compose_texture` allocates `width x height` transparent pixels and copies each patch
   at its origin with `blit_patch` `[kDOOM src/gfx.c:158-165]`, `[kDOOM src/gfx.c:177-188]`.
5. `gfx_texture` finds a texture by name, searching from the last one registered, so a
   PWAD's texture replaces an IWAD texture of the same name `[kDOOM src/gfx.c:497-504]`.

**Worked example** (doom1.wad). `TEXTURE1` is 9234 bytes and starts
`7d 00 00 00 f8 01 00 00 22 02 00 00`: 125 textures (`0x7d`), texture 0 at offset 504
(`0x1f8` = `4 + 125 * 4`), texture 1 at offset 546. The record at 504:

```
41 41 53 54 49 4e 4b 59  00 00 00 00  18 00  48 00  00 00 00 00  02 00
00 00 00 00 00 00 01 00 00 00
```

| Bytes | Field | Value |
|-------|-------|-------|
| `41 41 53 54 49 4e 4b 59` | name | `AASTINKY` |
| `00 00 00 00` | masked | 0 |
| `18 00` | width | 24 |
| `48 00` | height | 72 |
| `00 00 00 00` | columndirectory | 0 |
| `02 00` | patchcount | 2 |
| `00 00 00 00 00 00 01 00 00 00` | patch 0 | originx 0, originy 0, patch 0 (`WALL00_3`), stepdir 1, colormap 0 |

Patch 1 (the next 10 bytes) is originx 12, originy -6, patch 0 again: the same patch
`WALL00_3` drawn twice, the second copy 12 pixels right and 6 pixels up.
`22 + 2 * 10 = 42` bytes, and `504 + 42 = 546`, the offset of texture 1.

---

## Sprite names

A sprite lump name has 6 or 8 characters `[DOOM r_defs.h:412-425]`:

```
NNNNFR      or      NNNNFRFR
```

| Characters | Meaning |
|------------|---------|
| 0-3 `NNNN` | sprite name, for example `TROO` (imp), `PLAY` (player) |
| 4 `F` | frame letter: `A` is frame 0, `B` frame 1, ... id accepts frames below 29 `[DOOM r_things.c:114]` |
| 5 `R` | rotation: `0` = one picture for every view, `1`-`8` = seen from one direction |
| 6-7 `FR` (optional) | a second frame and rotation that use the same picture **mirrored** left-to-right |

id parses them in `R_InitSpriteDefs`: `frame = lumpinfo[l].name[4] - 'A'`,
`rotation = lumpinfo[l].name[5] - '0'` `[DOOM r_things.c:221-222]`, and for an 8-letter
name `name[6]` and `name[7]` with `flipped = true` `[DOOM r_things.c:231-235]`.
Rotation 0 fills all 8 views with the same lump `[DOOM r_things.c:121-138]`.

**Which rotation is drawn.** Rotation 1 shows the thing's front (it faces the viewer),
rotation 5 its back. id computes `rot = (ang-thing->angle+(unsigned)(ANG45/2)*9)>>29`
`[DOOM r_things.c:523]`. kDOOM does the same in degrees in `sprite_pic`
`[kDOOM src/render.c:2176-2181]`:

```c
  float a = (atan2f(dy, dx) - mo->angle) * 180.0f / (float)M_PI + 202.5f;
  int rot = (int)floorf((a - 360.0f * floorf(a / 360.0f)) / 45.0f) + 1;
```

Worked example: looking straight at a monster's face, the direction from the eye to
the monster is the monster's angle + 180, so `a = 180 + 202.5 = 382.5`, which wraps to
22.5, and `rot = floor(22.5 / 45) + 1 = 1`. Looking at its back, `a = 202.5`,
`rot = floor(202.5 / 45) + 1 = 5`.

**Examples from doom1.wad.** The `S_START`/`S_END` range holds 483 lumps with 61
different 4-letter prefixes; 128 of them have 8-letter (mirrored) names. The imp's
frame A:

```
TROOA1  TROOA2A8  TROOA3A7  TROOA4A6  TROOA5
```

Five pictures make all eight views: `TROOA2A8` is rotation 2, and mirrored it is
rotation 8. Pickups and weapons use rotation 0: `CHGGA0`, `PISGA0`, `SAWGA0`.

**kDOOM's lookup.** `gfx_sprite` builds a 6-character key (sprite, upper-case frame
letter, rotation digit) and caches the result in a 4096-slot table
`[kDOOM src/gfx.c:527-539]`, `[kDOOM src/gfx.c:394-399]`. On a miss, `sprite_search`
scans every lump from the last one backwards `[kDOOM src/gfx.c:423-428]` with
`sprite_match` `[kDOOM src/gfx.c:409-414]`:

```c
static bool sprite_match(const char *n, const char *key, bool *flip) {
  if (memcmp(n, key, 4) != 0)
    return false;
  return (*flip = n[6] == key[4] && (n[7] == '0' || n[7] == key[5])) ||
         (n[4] == key[4] && (n[5] == '0' || n[5] == key[5]));
}
```

It first tests the mirrored half (characters 6-7, setting `flip`), then the normal half
(characters 4-5); a rotation digit `0` matches any rotation. The status bar asks for
rotation 0 (`gfx_sprite(spr, frame, 0, &flip)` `[kDOOM src/hud.c:162]`). Because kDOOM
does not use `S_START`/`S_END`, a PWAD's sprites are found wherever they are in the
directory.

---

## ANIMATED (Boom format, 23 bytes per record)

The `ANIMATED` lump is not part of id's Doom; it comes from the Boom source port and is
used by texture packs such as OTEX. The layout below is the one kDOOM reads. It
mirrors the fields of id's built-in table type `animdef_t` `[DOOM p_spec.c:73-79]`:

```c
typedef struct
{
    boolean	istexture;	// if false, it is a flat
    char	endname[9];
    char	startname[9];
    int		speed;
} animdef_t;
```

but packed without padding and with a 1-byte type:

| Offset | Size | Type | Meaning | kDOOM reads it as |
|--------|------|------|---------|-------------------|
| 0 | 1 | byte | type: bit 0 clear = flat, bit 0 set = wall texture; `0xFF` ends the list | `!(r[0] & 1)` = flat; `r[0] != 0xFF` |
| 1 | 9 | char[9] | last name of the cycle, NUL-terminated | `(const char *)r + 1` |
| 10 | 9 | char[9] | first name of the cycle, NUL-terminated | `(const char *)r + 10` |
| 19 | 4 | int32 | ticks per frame | `wad_i32(r + 19)` |

`1 + 9 + 9 + 4 = 23`. The reader is `parse_animated` `[kDOOM src/gfx.c:302-307]`:

```c
static void parse_animated(const lump_t *l) {
  for (const uint8_t *r = l->data;
       r + 23 <= l->data + l->size && r[0] != 0xFF; r += 23)
    add_anim((const char *)r + 10, (const char *)r + 1, !(r[0] & 1),
             wad_i32(r + 19));
}
```

It stops at a type byte `0xFF` or when fewer than 23 bytes remain. `add_anim`
`[kDOOM src/gfx.c:284-292]` keeps the range only if both names exist and the first comes
before the last; a speed of 0 or less becomes 8.

**Built-in animations.** id's table lists 22 cycles, all with speed 8
`[DOOM p_spec.c:101-132]`. kDOOM copies the same list (`default_anims`
`[kDOOM src/gfx.c:106-118]`) and adds them with speed 8 before reading any `ANIMATED`
lump (`load_anims` `[kDOOM src/gfx.c:312-319]`). doom1.wad has no `ANIMATED` lump.

**How a cycle runs.** id: `pic = anim->basepic + ( (leveltime/anim->speed + i)%anim->numpics )`
`[DOOM p_spec.c:1104]`. kDOOM, `animate_one` `[kDOOM src/gfx.c:327-332]`:

```c
  for (int i = a->first; i <= a->last; ++i)
    xlat[i] = a->first + (i - a->first + tic / a->speed) % n;
```

For flats, `first` and `last` are lump indices, so the cycle is every lump between them
in directory order.

**Constructed example** (not from a real lump; doom1.wad has none). A record for the
nukage flats with speed 8:

```
00                              type 0 = flat
4e 55 4b 41 47 45 33 00 00      "NUKAGE3" (last)
4e 55 4b 41 47 45 31 00 00      "NUKAGE1" (first)
08 00 00 00                     8 ticks per frame
```

kDOOM calls `add_anim("NUKAGE1", "NUKAGE3", true, 8)`.

---

## SWITCHES (Boom format, 20 bytes per record)

Also from Boom, not id. Its layout is exactly id's `switchlist_t` `[DOOM p_spec.h:209-215]`
with no padding:

```c
typedef struct
{
    char	name1[9];
    char	name2[9];
    short	episode;

} switchlist_t;
```

| Offset | Size | Type | Meaning | kDOOM reads it as |
|--------|------|------|---------|-------------------|
| 0 | 9 | char[9] | "off" texture name, NUL-terminated | `(const char *)r` |
| 9 | 9 | char[9] | "on" texture name | `(const char *)r + 9` |
| 18 | 2 | int16 | episode; 0 ends the list | `wad_i16(r + 18)` (only tested for 0) |

`9 + 9 + 2 = 20`. The reader is `parse_switches` `[kDOOM src/gfx.c:368-372]`:

```c
static void parse_switches(const lump_t *l) {
  for (const uint8_t *r = l->data;
       r + 20 <= l->data + l->size && wad_i16(r + 18); r += 20)
    pair_switch((const char *)r, (const char *)r + 9);
}
```

`pair_switch` makes each texture the other's partner if both exist
`[kDOOM src/gfx.c:340-344]`. id's built-in list `alphSwitchList` uses the same records
`[DOOM p_switch.c:48-96]`, ends at episode 0 `[DOOM p_switch.c:123]`, and loads a pair
only if its episode is not above the game's `[DOOM p_switch.c:130]`. kDOOM does not keep
that list; it pairs every texture named `SW1...` with the same name with `SW2`
(`pair_by_name` `[kDOOM src/gfx.c:351-358]`), then reads every `SWITCHES` lump
(`load_switches` `[kDOOM src/gfx.c:377-386]`). The episode number is ignored except as
the end marker.

**Constructed example** (doom1.wad has no `SWITCHES` lump), the first pair of id's list
`[DOOM p_switch.c:51]`:

```
53 57 31 42 52 43 4f 4d 00      "SW1BRCOM"
53 57 32 42 52 43 4f 4d 00      "SW2BRCOM"
01 00                           episode 1
```

---

## Summary

| Lump | Size rule | id reference | kDOOM reader |
|------|-----------|--------------|--------------|
| `PLAYPAL` | 14 x 768 bytes | `[DOOM st_stuff.c:1048]` | `gfx_init` `[kDOOM src/gfx.c:487]`, `convert` `[kDOOM src/main.c:654-655]` |
| `COLORMAP` | 34 x 256 bytes | `[DOOM r_data.c:633-644]` | `gfx_init` `[kDOOM src/gfx.c:487]`, `render_shade` `[kDOOM src/render.c:2402-2419]` |
| patch | 8 + 4 x width + posts | `[DOOM r_defs.h:284-292]`, `[DOOM r_defs.h:356-364]` | `decode_patch` `[kDOOM src/gfx.c:436-443]` |
| flat | 4096 bytes | `[DOOM r_draw.c:552]` | `gfx_flat` `[kDOOM src/gfx.c:519-521]` |
| `PNAMES` | 4 + 8 x n | `[DOOM r_data.c:448-457]` | `patches_exist`, `compose_texture` `[kDOOM src/gfx.c:177-203]` |
| `TEXTURE1/2` | 4 + 4 x n + records | `[DOOM r_data.c:69-93]`, `[DOOM r_data.c:463-547]` | `load_textures` `[kDOOM src/gfx.c:230-237]` |
| sprite names | `NNNNFR[FR]` | `[DOOM r_defs.h:412-425]`, `[DOOM r_things.c:221-235]` | `sprite_match` `[kDOOM src/gfx.c:409-414]` |
| `ANIMATED` | 23 x n + end byte | (Boom; compare `[DOOM p_spec.c:73-79]`) | `parse_animated` `[kDOOM src/gfx.c:302-307]` |
| `SWITCHES` | 20 x n + end record | (Boom; compare `[DOOM p_spec.h:209-215]`) | `parse_switches` `[kDOOM src/gfx.c:368-372]` |

> **Next:** [Appendix 5 - Linedef Specials](appendix-05-linedef-specials.md)
