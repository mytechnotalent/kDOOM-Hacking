# Chapter 5 - Patches and Textures

> **Before you start:** [Chapter 4 - gfx.h](chapter-04-gfx-h.md)
>
> **Goal:** write the half of `src/gfx.c` that decodes Doom patches and builds wall
> textures from `PNAMES`, `TEXTURE1` and `TEXTURE2`.
>
> **Files:** `src/gfx.c` lines 1-263, 412-425, 439-448 and 465-481

## What you'll build

`gfx.h` promised a `pic_t` for every wall texture and patch. This chapter writes the
code that keeps that promise:

- the top of `gfx.c`: license, includes, the four private types and every
  file-scope variable;
- `pic_alloc`, which makes an empty picture;
- `decode_patch` and `decode_column`, which turn a patch lump into a `pic_t`;
- `blit_patch` and `compose_texture`, which paste patches into a wall texture;
- `patches_exist`, `add_texture`, `load_textures`, `pnames_for` and
  `load_texture_lumps`, which register every texture of every loaded WAD;
- the public functions `gfx_patch`, `gfx_patch_named`, `gfx_texture` and `gfx_tex`.

Chapter 6 writes the rest of the file: animations, switches, sprites and
`gfx_init`, and a program that shows every wall texture of `doom1.wad` in a window.

## New idea: pictures built from pictures

A Doom wall texture is not stored as a picture. It is a **recipe**: "make a
rectangle 24 wide and 72 high, paste patch number 0 at (0, 0), then paste patch
number 0 again at (12, -6)". The patches are separate lumps. One patch can appear in
many textures, so the WAD stays small. The renderer needs the finished rectangle, so
somebody has to follow the recipe. In kDOOM that is `compose_texture`.

Three lumps take part:

1. `PNAMES` - a numbered list of patch names;
2. `TEXTURE1` (and `TEXTURE2` in the registered and commercial games) - the recipes;
3. the patch lumps themselves, in Doom's **column format**.

The sections below decode each one with real bytes from `wad/doom1.wad`. All the
bytes were read with a short Python script that walks the WAD directory exactly as
`wad.c` does (chapter 3).

## The patch format

### The header

The id source declares a patch as:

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

`[DOOM r_defs.h:356]` to `[DOOM r_defs.h:364]`. A `short` is 2 bytes and an `int`
4 bytes here, all little-endian (preamble 2). So the header is:

| Offset | Size | Meaning |
|--------|------|---------|
| 0 | 2 | width in pixels |
| 2 | 2 | height in pixels |
| 4 | 2 | left offset |
| 6 | 2 | top offset |
| 8 | 4 * width | byte offset of each column, from the start of the lump |

The `[8]` in the declaration is a trick: the real array has `width` entries (the
comment says "only [width] used").

Real example: the patch `WALL00_3` in `doom1.wad` starts with these 16 bytes:

```text
10 00 90 00 07 00 8b 00 48 00 00 00 e1 00 00 00
```

- `10 00` = 0x0010 = 16: width 16;
- `90 00` = 0x0090 = 144: height 144;
- `07 00` = 7: left offset 7;
- `8b 00` = 139: top offset 139;
- `48 00 00 00` = 0x48 = 72: column 0 starts at byte 72. That is exactly
  `8 + 16 * 4`: right after the 16 column offsets;
- `e1 00 00 00` = 225: column 1 starts at byte 225.

### Columns and posts

A column is a list of **posts**. A post is a vertical run of pixels that are really
there; the gaps between posts are transparent. The id source:

```c
typedef struct
{
    byte		topdelta;	// -1 is the last post in a column
    byte		length; 	// length data bytes follows
} post_t;

// column_t is a list of 0 or more post_t, (byte)-1 terminated
typedef post_t	column_t;
```

`[DOOM r_defs.h:285]` to `[DOOM r_defs.h:292]`. In bytes, one post is:

| Offset in post | Size | Meaning |
|----------------|------|---------|
| 0 | 1 | `topdelta`: row of the first pixel; 0xFF (255, "-1" as a byte) ends the column |
| 1 | 1 | `length`: number of pixels |
| 2 | 1 | unused padding byte |
| 3 | `length` | the pixels (palette indices), top to bottom |
| 3 + `length` | 1 | unused padding byte |

So the next post starts `length + 4` bytes later. The original walks posts exactly
like that in `R_DrawColumnInCache`:

```c
    while (patch->topdelta != 0xff)
    {
	source = (byte *)patch + 3;
	count = patch->length;
	position = originy + patch->topdelta;
```

`[DOOM r_data.c:198]` to `[DOOM r_data.c:202]`, and at the end of the loop body
`patch = (column_t *)(  (byte *)patch + patch->length + 4);`
`[DOOM r_data.c:216]`.

Real example: column 0 of `WALL00_3`, starting at byte 72:

```text
post 1: topdelta 0,   length 128, pixels at bytes 75..202, next post at 72+132 = 204
post 2: topdelta 128, length 16,  pixels at bytes 207..222, next post at 204+20 = 224
byte 224: 0xFF -> end of column
```

128 + 16 = 144 pixels: the whole height. Column 1 begins at byte 225, right after
the 0xFF. Why two posts for a solid column? A `length` byte cannot describe a run
that starts at row 255 or more, and tools that wrote Doom patches split tall columns
into posts of at most 128 pixels. The decoder does not care why; it just follows
the posts. (In this patch the padding byte before each run equals its first pixel,
0x63, and the one after equals its last pixel, 0x62; nothing reads them.)

## The PNAMES lump

`PNAMES` is a 4-byte count followed by that many 8-byte names. The original reads it
in `R_InitTextures`:

```c
    names = W_CacheLumpName ("PNAMES", PU_STATIC);
    nummappatches = LONG ( *((int *)names) );
    name_p = names+4;
```

`[DOOM r_data.c:448]` to `[DOOM r_data.c:450]`, then for each `i` it copies the 8
bytes at `name_p+i*8` (`strncpy (name,name_p+i*8, 8);` `[DOOM r_data.c:455]`) and
looks the name up (`[DOOM r_data.c:456]`).

In `doom1.wad`, `PNAMES` is 2804 bytes: the count is 350, and 4 + 350 * 8 = 2804.
Entry 0 is the 8 bytes `57 41 4c 4c 30 30 5f 33` = `WALL00_3`, entry 1 is
`W13_1` followed by three zero bytes. A name of exactly 8 letters has **no** NUL
byte after it, so it is not a C string. kDOOM always copies names through
`wad_name` (chapter 3), which stops after 8 characters.

## The TEXTURE1 lump

### The directory

`TEXTURE1` starts with a 4-byte count `numtextures1 = LONG(*maptex);`
`[DOOM r_data.c:464]`, followed by one 4-byte offset per texture
(`directory = maptex+1;` `[DOOM r_data.c:466]`, `offset = LONG(*directory);`
`[DOOM r_data.c:517]`). Each offset is counted from the start of the lump.

In `doom1.wad`, `TEXTURE1` is 9234 bytes, the count is 125, and the first offsets are
504, 546, 618, 650. 504 = 4 + 125 * 4: the first record follows the directory.
`doom1.wad` has no `TEXTURE2`; the registered game does.

### One texture record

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

`[DOOM r_data.c:84]` to `[DOOM r_data.c:93]`, and each patch reference:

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

`[DOOM r_data.c:69]` to `[DOOM r_data.c:76]`. In the file, `boolean` and the
obsolete pointer each take 4 bytes, so the layout on disk is:

| Offset | Size | Meaning |
|--------|------|---------|
| 0 | 8 | name |
| 8 | 4 | masked (unused by kDOOM) |
| 12 | 2 | width |
| 14 | 2 | height |
| 16 | 4 | column directory (obsolete) |
| 20 | 2 | patch count |
| 22 | 10 * count | patch references |

and each 10-byte patch reference:

| Offset | Size | Meaning |
|--------|------|---------|
| 0 | 2 | x position of the patch in the texture (`originx`) |
| 2 | 2 | y position (`originy`), may be negative |
| 4 | 2 | patch number: an index into `PNAMES` |
| 6 | 2 | `stepdir` (unused) |
| 8 | 2 | `colormap` (unused) |

Real example: the first record of `TEXTURE1`, at byte 504, is 42 bytes:

```text
41 41 53 54 49 4e 4b 59  00 00 00 00  18 00  48 00  00 00 00 00  02 00
00 00 00 00 00 00 01 00 00 00
0c 00 fa ff 00 00 01 00 00 00
```

- name `AASTINKY`; masked 0; width 0x18 = 24; height 0x48 = 72; directory 0;
  patch count 2 (so 22 + 2 * 10 = 42 bytes, as counted);
- patch 1: x 0, y 0, patch number 0 (`WALL00_3`), stepdir 1, colormap 0;
- patch 2: x 0x0c = 12, y 0xfffa = -6 (two's complement, preamble 2), patch
  number 0 again.

So `AASTINKY` is `WALL00_3` (16 x 144) pasted at (0, 0) and pasted again at
(12, -6), cut to 24 x 72. You will follow this recipe by hand in the line-by-line
section.

### How the original composes textures

The original does not build whole textures at load time. `R_InitTextures` only reads
the recipes and stops with an error if a patch is missing:
`I_Error ("R_InitTextures: Missing patch in texture %s",`
`[DOOM r_data.c:544]`. Later, `R_GenerateComposite` `[DOOM r_data.c:228]` walks each
patch of a texture, starting at `x1 = patch->originx;` `[DOOM r_data.c:259]`, finds
each patch column with `realpatch->columnofs[x-x1]` `[DOOM r_data.c:277]`, and
copies its posts with `R_DrawColumnInCache` `[DOOM r_data.c:278]`, which clips each
post to the texture height (`[DOOM r_data.c:204]` to `[DOOM r_data.c:211]`).

kDOOM does the same work with simpler code: it decodes each patch into a `pic_t`
once, then copies pixel by pixel with a bounds check. It also composes each texture
**on first use** rather than at start-up, and it skips (instead of refusing) a
texture whose patch is missing.

## The C you need

- **`calloc`** allocates space for `n` objects of a given size and sets every byte
  to zero `[C11 7.22.3.2p2]`. Zero is exactly "palette index 0, transparent".
- **`realloc`** resizes an allocation, keeping the old contents up to the smaller
  size; given `NULL` it behaves like `malloc` `[C11 7.22.3.5p2]`
  `[C11 7.22.3.5p3]`.
- **`memset(p, 0, n)`** sets `n` bytes to 0 `[C11 7.24.6.1]`; **`memcmp`** compares
  bytes `[C11 7.24.4.1]`; **`strcmp`** compares two strings `[C11 7.24.4.2]`.
- **Compound literal**: `(texsrc_t){def, pnames}` is an unnamed object of type
  `texsrc_t` made on the spot from an initializer list `[C11 6.5.2.5p3]`. Inside a
  function it lives until the end of the enclosing block `[C11 6.5.2.5p5]`; kDOOM
  copies it straight into an array.
- **Comma operator**: `a, b` evaluates `a`, then `b`; the value is `b`
  `[C11 6.5.17p2]`. kDOOM uses it to put two assignments in one statement, which
  keeps short loop bodies free of braces.
- **Conditional operator**: `c ? x : y` evaluates `c`, then only one of `x` or `y`
  `[C11 6.5.15p4]`.
- **`&&` and `||`** evaluate left to right and skip the right side when the left
  already decides the result `[C11 6.5.13p4]` `[C11 6.5.14]`.
- **`static` at file scope** gives a name internal linkage: it is private to this
  `.c` file `[C11 6.2.2p3]`. Such objects live for the whole run and start as zero
  or `NULL` when not initialized `[C11 6.2.4p3]` `[C11 6.7.9p10]`.
- **Pointer arithmetic**: `p + n` points `n` elements after `p` `[C11 6.5.6p8]`. For a
  `const uint8_t *` an element is one byte, so `t + 22` is the byte 22 bytes on.

## The code

The listings below are all the lines of `src/gfx.c` that this chapter covers. The
other lines (246-411, 426-438, 449-464, 482-497) are in chapter 6. Type the
listings in file order; leave room for chapter 6's code where the line numbers jump.

**Listing 5.1 - `src/gfx.c` lines 1-28**

```c
/**
 * @file gfx.c
 * @brief Implementation of palette, texture, flat and sprite graphics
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

**Listing 5.2 - `src/gfx.c` lines 29-49**

```c

#include "gfx.h"
#include "wad.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

```

**Listing 5.3 - `src/gfx.c` lines 50-83**

```c
/**
 * @brief Cached sprite lookup
 */
typedef struct {
  char key[7]; // Sprite name, frame and rotation digit.
  int lump;    // Lump index, -1 if missing.
  bool flip;   // Mirrored.
} spritecache_t;

/**
 * @brief Built-in animated texture or flat range (vanilla Doom's list)
 */
typedef struct {
  const char *last, *first; // Last and first names in the cycle.
  bool flat;                // Flat (lump range) or wall texture.
} animdef_t;

/**
 * @brief Resolved animation range
 */
typedef struct {
  int first, last; // First and last texture index or flat lump index.
  bool flat;       // Flat (lump range) or wall texture.
  int speed;       // Ticks per frame.
} anim_t;

/**
 * @brief Where a wall texture is defined, for composing it on first use
 */
typedef struct {
  const uint8_t *def;    // TEXTUREx record.
  const uint8_t *pnames; // PNAMES lump of the same WAD.
} texsrc_t;

```

**Listing 5.4 - `src/gfx.c` lines 84-119**

```c
const uint8_t *g_playpal = NULL;
const uint8_t *g_colormap = NULL;

// Wall textures from every TEXTURE1 and TEXTURE2, composed on first use.
static pic_t *textures = NULL;
// Definition of each entry in `textures`.
static texsrc_t *tex_src = NULL;
// Number of entries in `textures`.
static int num_textures = 0;
// Animation translation for textures and flats.
static int *tex_xlat, *flat_xlat;
// Decoded patches indexed by lump, filled on first use.
static pic_t **patches = NULL;
// Sprite lookup cache.
static spritecache_t sprite_cache[4096];
// Other state of each switch texture, -1 if it is not a switch.
static int *switch_pair = NULL;
// Animations from the built-in list and every ANIMATED lump.
static anim_t *anims = NULL;
// Number of entries in `anims`.
static int num_anims = 0;
// Vanilla Doom's animated textures and flats, switching every 8 ticks.
static const animdef_t default_anims[] = {
    {"NUKAGE3", "NUKAGE1", 1},   {"FWATER4", "FWATER1", 1},
    {"SWATER4", "SWATER1", 1},   {"LAVA4", "LAVA1", 1},
    {"BLOOD3", "BLOOD1", 1},     {"RROCK08", "RROCK05", 1},
    {"SLIME04", "SLIME01", 1},   {"SLIME08", "SLIME05", 1},
    {"SLIME12", "SLIME09", 1},   {"BLODGR4", "BLODGR1", 0},
    {"SLADRIP3", "SLADRIP1", 0}, {"BLODRIP4", "BLODRIP1", 0},
    {"FIREWALL", "FIREWALA", 0}, {"GSTFONT3", "GSTFONT1", 0},
    {"FIRELAVA", "FIRELAV3", 0}, {"FIREMAG3", "FIREMAG1", 0},
    {"FIREBLU2", "FIREBLU1", 0}, {"ROCKRED3", "ROCKRED1", 0},
    {"BFALL4", "BFALL1", 0},     {"SFALL4", "SFALL1", 0},
    {"WFALL4", "WFALL1", 0},     {"DBRAIN4", "DBRAIN1", 0},
};

```

**Listing 5.5 - `src/gfx.c` lines 120-133**

```c
/**
 * @brief Allocate an empty, fully transparent picture
 *
 * @param p picture to fill in
 * @param w width in pixels
 * @param h height in pixels
 */
static void pic_alloc(pic_t *p, int w, int h) {
  p->w = w;
  p->h = h;
  p->px = calloc((size_t)(w * h) + 1, 1);
  p->op = calloc((size_t)(w * h) + 1, 1);
}

```

**Listing 5.6 - `src/gfx.c` lines 134-149**

```c
/**
 * @brief Decode the posts of one patch column
 *
 * @param p picture being decoded
 * @param x column
 * @param post first post of the column
 */
static void decode_column(pic_t *p, int x, const uint8_t *post) {
  for (; post[0] != 0xFF; post += post[1] + 4)
    for (int j = 0; j < post[1]; ++j)
      if (post[0] + j < p->h) {
        p->px[x * p->h + post[0] + j] = post[3 + j];
        p->op[x * p->h + post[0] + j] = 1;
      }
}

```

**Listing 5.7 - `src/gfx.c` lines 150-166**

```c
/**
 * @brief Copy a patch into a texture at an offset
 *
 * @param tex destination texture
 * @param p patch
 * @param ox x offset in the texture
 * @param oy y offset in the texture
 */
static void blit_patch(pic_t *tex, const pic_t *p, int ox, int oy) {
  for (int x = 0; x < p->w; ++x)
    for (int y = 0; y < p->h; ++y)
      if (p->op[x * p->h + y] && ox + x >= 0 && oy + y >= 0 &&
          ox + x < tex->w && oy + y < tex->h)
        tex->px[(ox + x) * tex->h + oy + y] = p->px[x * p->h + y],
        tex->op[(ox + x) * tex->h + oy + y] = 1;
}

```

**Listing 5.8 - `src/gfx.c` lines 170-189**

```c
/**
 * @brief Build one texture from its TEXTUREx definition
 *
 * @param tex destination texture
 * @param t texture definition record
 * @param pnames PNAMES lump bytes
 */
static void compose_texture(pic_t *tex, const uint8_t *t,
                            const uint8_t *pnames) {
  memset(tex, 0, sizeof(*tex));
  wad_name(tex->name, (const char *)t);
  pic_alloc(tex, wad_i16(t + 12), wad_i16(t + 14));
  for (const uint8_t *r = t + 22; r < t + 22 + wad_i16(t + 20) * 10; r += 10) {
    const pic_t *p = patch_locked(wad_find((const char *)pnames + 4 +
                                           wad_i16(r + 4) * 8));
    if (p)
      blit_patch(tex, p, wad_i16(r), wad_i16(r + 2));
  }
}
```

**Listing 5.9 - `src/gfx.c` lines 190-204**

```c
/**
 * @brief Whether every patch a texture uses is in a loaded WAD
 *
 * @param def texture definition record
 * @param pnames PNAMES lump bytes of the same WAD
 * @return false if any patch is missing
 */
static bool patches_exist(const uint8_t *def, const uint8_t *pnames) {
  const uint8_t *end = def + 22 + wad_i16(def + 20) * 10;
  for (const uint8_t *r = def + 22; r < end; r += 10)
    if (wad_find((const char *)pnames + 4 + wad_i16(r + 4) * 8) < 0)
      return false;
  return true;
}

```

**Listing 5.10 - `src/gfx.c` lines 205-223**

```c
/**
 * @brief Register one texture to be composed on first use
 *
 * Skips textures that use a missing patch (for example the Doom II
 * textures a texture pack carries, when playing with a Doom 1 IWAD), so
 * they never hide a working texture of the same name.
 *
 * @param def texture definition record
 * @param pnames PNAMES lump bytes of the same WAD
 */
static void add_texture(const uint8_t *def, const uint8_t *pnames) {
  if (!patches_exist(def, pnames))
    return;
  pic_t *t = &textures[num_textures];
  memset(t, 0, sizeof(*t));
  wad_name(t->name, (const char *)def);
  tex_src[num_textures++] = (texsrc_t){def, pnames};
}

```

**Listing 5.11 - `src/gfx.c` lines 224-238**

```c
/**
 * @brief Register every texture defined in a TEXTUREx lump
 *
 * @param li TEXTURE1 or TEXTURE2 lump index
 * @param pnames PNAMES lump bytes of the same WAD
 */
static void load_textures(int li, const uint8_t *pnames) {
  const uint8_t *d = wad_lump(li)->data;
  size_t n = (size_t)(num_textures + wad_i32(d));
  textures = realloc(textures, sizeof(pic_t) * n);
  tex_src = realloc(tex_src, sizeof(texsrc_t) * n);
  for (int i = 0; i < wad_i32(d); ++i)
    add_texture(d + wad_i32(d + 4 + i * 4), pnames);
}

```

**Listing 5.12 - `src/gfx.c` lines 239-253**

```c
/**
 * @brief Find the PNAMES a TEXTUREx lump refers to
 *
 * Uses the PNAMES of the same WAD, or else the last one loaded before it.
 *
 * @param li TEXTUREx lump index
 * @return PNAMES lump bytes or NULL
 */
static const uint8_t *pnames_for(int li) {
  int pn = wad_find_in("PNAMES", wad_lump(li)->file);
  for (int i = li; pn < 0 && i >= 0; --i)
    pn = strcmp(wad_lump(i)->name, "PNAMES") == 0 ? i : -1;
  return pn < 0 ? NULL : wad_lump(pn)->data;
}

```

**Listing 5.13 - `src/gfx.c` lines 254-263**

```c
/**
 * @brief Register the textures of every TEXTURE1 and TEXTURE2 in every WAD
 */
static void load_texture_lumps(void) {
  for (int i = 0; i < wad_count(); ++i)
    if ((strcmp(wad_lump(i)->name, "TEXTURE1") == 0 ||
         strcmp(wad_lump(i)->name, "TEXTURE2") == 0) && pnames_for(i))
      load_textures(i, pnames_for(i));
}

```

**Listing 5.14 - `src/gfx.c` lines 430-443**

```c
/**
 * @brief Decode a patch lump
 *
 * @param d patch lump bytes
 * @return new picture
 */
static pic_t *decode_patch(const uint8_t *d) {
  pic_t *p = calloc(1, sizeof(pic_t));
  pic_alloc(p, wad_i16(d), wad_i16(d + 2));
  p->ox = wad_i16(d + 4), p->oy = wad_i16(d + 6);
  for (int x = 0; x < p->w; ++x)
    decode_column(p, x, d + wad_i32(d + 8 + x * 4));
  return p;
}
```

**Listing 5.15 - `src/gfx.c` lines 469-479**

```c
const pic_t *gfx_patch(int lump) {
  gfx_lock();
  const pic_t *p = patch_locked(lump);
  gfx_unlock();
  return p;
}

const pic_t *gfx_patch_named(const char *name) {
  return gfx_patch(wad_find(name));
}
```

**Listing 5.16 - `src/gfx.c` lines 497-515**

```c
int gfx_texture(const char *name) {
  char key[9];
  wad_name(key, name);
  for (int i = num_textures - 1; i >= 0; --i)
    if (memcmp(textures[i].name, key, 9) == 0)
      return i;
  return -1;
}

const pic_t *gfx_tex(int index) {
  if (index < 0)
    return NULL;
  int i = tex_xlat[index];
  gfx_lock();
  if (!textures[i].px)
    compose_texture(&textures[i], tex_src[i].def, tex_src[i].pnames);
  gfx_unlock();
  return &textures[i];
}
```

## Line by line

### The license header (lines 1-28)

```c
/**
 * @file gfx.c
 * @brief Implementation of palette, texture, flat and sprite graphics
```

A Doxygen comment block (`/**` ... `*/`, ignored by the compiler `[C11 6.4.9]`).
`@file` names this file and `@brief` says it implements what `gfx.h` declared.

```c
 * @author Kevin Thomas
 * @date 2026
 *
```

Author, year, and a spacer line.

```c
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
```

The license name and the copyright line, exactly as in every kDOOM file.

```c
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
```

Lines 10-12: spacer, then the start of the grant of permission.

```c
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
```

Lines 13-15: the list of things anyone may do with the code.

```c
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
```

Lines 16-18: the grant ends and the single condition begins.

```c
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
```

Lines 19-21: keep the notice; then the no-warranty disclaimer starts.

```c
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
```

Lines 22-24: no promise of fitness for any purpose; the authors are not liable.

```c
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

Lines 25-27 end the disclaimer and line 28 closes the comment. Chapter 4 explained
each clause of this text in more detail.

### The includes (lines 29-35)

```c

#include "gfx.h"
#include "wad.h"
```

Line 29 is blank. `#include "name"` with quotes searches the folder of the current
file first, then the standard places `[C11 6.10.2]`. The first include is the
module's own header: including it first proves `gfx.h` compiles on its own, and lets
the compiler check every definition below against its prototype. `wad.h` gives
`lump_t`, `wad_find`, `wad_find_in`, `wad_lump`, `wad_count`, `wad_name`, `wad_i16`
and `wad_i32`.

```c
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
```

`<ctype.h>` declares `toupper` `[C11 7.4.2.2]`, used by `gfx_sprite` in chapter 6.
`<stdlib.h>` declares `malloc`, `calloc`, `realloc` and `free` `[C11 7.22.3]`.
`<string.h>` declares `memset`, `memcpy`, `memcmp`, `strcmp` and `strncmp`
`[C11 7.24]`.

```c

```

Line 35 is blank and separates the includes from the types.

### The private types (lines 36-69)

These four types are declared in `gfx.c`, not in `gfx.h`, because no other file
needs them. Three of them serve chapter 6's code; they are explained here because
they sit at the top of the file.

```c
/**
 * @brief Cached sprite lookup
 */
```

The Doxygen comment for the first type: one remembered answer of a sprite search.

```c
typedef struct {
  char key[7]; // Sprite name, frame and rotation digit.
```

A structure with an alias name (`typedef`, `[C11 6.7.8]`). `key` holds the question
that was asked: 4 letters of sprite name, 1 frame letter, 1 rotation digit and a NUL,
for example `TROOA1` plus 0. 4 + 1 + 1 + 1 = 7 bytes.

```c
  int lump;    // Lump index, -1 if missing.
  bool flip;   // Mirrored.
} spritecache_t;
```

`lump` is the answer (the lump to draw, or -1) and `flip` says whether to mirror it.
The alias is `spritecache_t`. Chapter 6 uses an array of 4096 of these.

```c

/**
 * @brief Built-in animated texture or flat range (vanilla Doom's list)
```

Line 44 is blank. The comment says this type describes one entry of the animation
list built into the original game. "Vanilla" means the original id release, without
any later changes.

```c
 */
typedef struct {
  const char *last, *first; // Last and first names in the cycle.
```

Two pointers to constant strings in one declaration: the name of the last picture of
the cycle and the name of the first. The order "last, first" copies the original's
`animdef_t`, which has `endname` before `startname` `[DOOM p_spec.c:76]`
`[DOOM p_spec.c:77]`, so the table below reads like the id table.

```c
  bool flat;                // Flat (lump range) or wall texture.
} animdef_t;
```

`flat` is true for floor and ceiling flats, false for wall textures. The original
stores the opposite question, `boolean istexture; // if false, it is a flat`
`[DOOM p_spec.c:75]`.

```c

/**
 * @brief Resolved animation range
```

Line 52 blank. "Resolved" means the names have been turned into numbers.

```c
 */
typedef struct {
  int first, last; // First and last texture index or flat lump index.
```

`first` and `last` are the numbers of the first and last picture of the cycle: wall
texture indices (positions in `textures`) or flat lump indices (positions in the WAD
directory).

```c
  bool flat;       // Flat (lump range) or wall texture.
  int speed;       // Ticks per frame.
} anim_t;
```

`speed` is how many game ticks each picture stays on screen. The original's
`anim_t` has the same idea in `int speed;` `[DOOM p_spec.c:66]`.

```c

/**
 * @brief Where a wall texture is defined, for composing it on first use
```

Line 61 blank. This type remembers where a texture's recipe is so it can be cooked
later.

```c
 */
typedef struct {
  const uint8_t *def;    // TEXTUREx record.
```

`def` points at the texture's record inside a `TEXTURE1` or `TEXTURE2` lump, for
`AASTINKY` the 42 bytes shown earlier.

```c
  const uint8_t *pnames; // PNAMES lump of the same WAD.
} texsrc_t;

```

`pnames` points at the `PNAMES` lump whose numbering that record uses. A texture
pack and the IWAD each have their own `PNAMES`, and patch number 5 means a different
patch in each, so the pair must travel together. Line 69 is blank.

### The file-scope variables (lines 70-105)

```c
const uint8_t *g_playpal = NULL;
const uint8_t *g_colormap = NULL;
```

These two lines **define** the globals that `gfx.h` declared `extern`. A file-scope
declaration with an initializer is an external definition `[C11 6.9.2p1]`; there must
be exactly one in the program, and this is it. They start as `NULL` and `gfx_init`
(chapter 6) points them at the `PLAYPAL` and `COLORMAP` lump data. Global variables
defined in the header-declared way carry no `//` comment here because their comments
are in `gfx.h`.

```c

// Wall textures from every TEXTURE1 and TEXTURE2, composed on first use.
static pic_t *textures = NULL;
```

Line 72 blank. `textures` is a heap array of `pic_t`, one per registered texture.
`static` at file scope makes the name private to `gfx.c` `[C11 6.2.2p3]`. A
texture's `px` stays `NULL` until it is composed.

```c
// Definition of each entry in `textures`.
static texsrc_t *tex_src = NULL;
```

A parallel array: `tex_src[i]` is the recipe for `textures[i]`. Two arrays with the
same index are called parallel arrays.

```c
// Number of entries in `textures`.
static int num_textures = 0;
```

How many entries of both arrays are in use. In `doom1.wad` it ends up 125.

```c
// Animation translation for textures and flats.
static int *tex_xlat, *flat_xlat;
```

The two translation tables (chapter 6). `tex_xlat[i]` is the texture to draw when
texture `i` is asked for; `flat_xlat[l]` the same for flat lump `l`. There is no
initializer, but a file-scope `static` object without one is initialized to a null
pointer `[C11 6.7.9p10]`.

```c
// Decoded patches indexed by lump, filled on first use.
static pic_t **patches = NULL;
```

A pointer to an array of pointers: `patches[l]` is the decoded picture of lump `l`,
or `NULL` if it has not been decoded yet. This is the patch cache.

```c
// Sprite lookup cache.
static spritecache_t sprite_cache[4096];
```

A fixed array of 4096 cache slots (chapter 6). Being `static` and uninitialized,
every byte starts as zero `[C11 6.7.9p10]`, so every `key` starts empty.

```c
// Other state of each switch texture, -1 if it is not a switch.
static int *switch_pair = NULL;
```

`switch_pair[i]` is the texture index of the other half of switch `i` (chapter 6).

```c
// Animations from the built-in list and every ANIMATED lump.
static anim_t *anims = NULL;
// Number of entries in `anims`.
static int num_anims = 0;
```

The resolved animation list and its length (chapter 6).

```c
// Vanilla Doom's animated textures and flats, switching every 8 ticks.
static const animdef_t default_anims[] = {
```

A `static const` array of `animdef_t`, with its size left out: the compiler counts
the initializers `[C11 6.7.6.2]` `[C11 6.7.9]`. `const` means the table can never
be changed. Every entry switches every 8 ticks, the speed the original gives every
entry in its own table.

```c
    {"NUKAGE3", "NUKAGE1", 1},   {"FWATER4", "FWATER1", 1},
    {"SWATER4", "SWATER1", 1},   {"LAVA4", "LAVA1", 1},
```

Each `{...}` initializes one `animdef_t` in member order: `last`, `first`, `flat`.
A string literal used as a `const char *` points to a static array holding the
characters and a NUL `[C11 6.4.5]`. `1` converted to `bool` is `true`
`[C11 6.3.1.2]`. These are the nukage, water and lava flats. Compare the original:
`{false, "NUKAGE3", "NUKAGE1", 8},` `[DOOM p_spec.c:103]`.

```c
    {"BLOOD3", "BLOOD1", 1},     {"RROCK08", "RROCK05", 1},
    {"SLIME04", "SLIME01", 1},   {"SLIME08", "SLIME05", 1},
```

More flats: blood, and the Doom II rock and slime flats (the original marks them
`// DOOM II flat animations.` `[DOOM p_spec.c:109]`).

```c
    {"SLIME12", "SLIME09", 1},   {"BLODGR4", "BLODGR1", 0},
    {"SLADRIP3", "SLADRIP1", 0}, {"BLODRIP4", "BLODRIP1", 0},
```

The last flat, then the first wall textures (`flat` 0, false): `BLODGR`, `SLADRIP`,
`BLODRIP`.

```c
    {"FIREWALL", "FIREWALA", 0}, {"GSTFONT3", "GSTFONT1", 0},
    {"FIRELAVA", "FIRELAV3", 0}, {"FIREMAG3", "FIREMAG1", 0},
```

Fire walls and the gargoyle fountain. Note `FIREWALA` (first) to `FIREWALL` (last):
the cycle is defined by positions in the texture list, not by the names.

```c
    {"FIREBLU2", "FIREBLU1", 0}, {"ROCKRED3", "ROCKRED1", 0},
    {"BFALL4", "BFALL1", 0},     {"SFALL4", "SFALL1", 0},
```

Blue fire, red rock, and the Doom II blood and slime falls.

```c
    {"WFALL4", "WFALL1", 0},     {"DBRAIN4", "DBRAIN1", 0},
};

```

The water fall and the Doom II boss brain. `};` ends the initializer and the
declaration; line 105 is blank.

How does this compare with the original? The id table `animdefs[]`
`[DOOM p_spec.c:101]` lists the same 22 entries in the same order with the same
names and the same flat or texture kind, every one with speed 8, and ends with
`{-1}` `[DOOM p_spec.c:131]`. kDOOM leaves out the speed (it passes 8 when it uses
the table, chapter 6) and needs no end marker, because it computes the array length
with `sizeof`. Entries whose pictures are not in the loaded WADs (the Doom II ones,
when you play `doom1.wad`) are skipped, as the original skips them with `continue`
`[DOOM p_spec.c:160]` `[DOOM p_spec.c:168]`.

### pic_alloc (lines 106-119)

```c
/**
 * @brief Allocate an empty, fully transparent picture
 *
```

The Doxygen block of a `static` function lives in the `.c` file (project style).
This function gives a picture its size and two zeroed pixel grids.

```c
 * @param p picture to fill in
 * @param w width in pixels
 * @param h height in pixels
```

The three parameters.

```c
 */
static void pic_alloc(pic_t *p, int w, int h) {
```

`static` makes the function private to `gfx.c` `[C11 6.2.2p3]`. It returns nothing
and takes a pointer to the picture to fill and the size.

```c
  p->w = w;
  p->h = h;
```

`p->w` means "the member `w` of the structure `p` points to" `[C11 6.5.2.3]`. The
size is stored first because everything else uses it.

```c
  p->px = calloc((size_t)(w * h) + 1, 1);
```

Allocate `w * h + 1` objects of 1 byte, all zero. The cast `(size_t)` converts the
`int` product to `size_t`, the unsigned type `calloc` expects `[C11 7.19]`
`[C11 6.5.4]`. The `+ 1` makes sure the size is never 0, even for a 0 x 0 picture,
because `calloc(0, 1)` may return `NULL` or a pointer that must not be used
`[C11 7.22.3p1]`. Zero bytes mean "palette index 0" everywhere.

```c
  p->op = calloc((size_t)(w * h) + 1, 1);
}

```

The opacity grid, also all zero: "transparent everywhere". The decoders set a byte
to 1 for every pixel that really exists. For `AASTINKY` (24 x 72) both grids are
1729 bytes. The `}` ends the function; line 119 is blank. The function body has 4
lines; the project limit is 8.

### decode_column (lines 120-135)

```c
/**
 * @brief Decode the posts of one patch column
 *
```

This function copies the posts of one column into the picture.

```c
 * @param p picture being decoded
 * @param x column
 * @param post first post of the column
```

`post` points at the first byte of the column inside the lump.

```c
 */
static void decode_column(pic_t *p, int x, const uint8_t *post) {
```

The pointer is `const`: the WAD bytes are only read.

```c
  for (; post[0] != 0xFF; post += post[1] + 4)
```

A `for` loop with an empty first part, because `post` already starts at the right
place `[C11 6.8.5.3]`. The condition stops at the end marker: `post[0]` is
`topdelta`, and 0xFF ends the column, the same test as the original's
`while (patch->topdelta != 0xff)` `[DOOM r_data.c:198]`. After each post, `post`
moves on by `length + 4` bytes (`post[1]` is `length`), as
`[DOOM r_data.c:216]` does. Adding an integer to a pointer moves it that many
elements `[C11 6.5.6p8]`.

```c
    for (int j = 0; j < post[1]; ++j)
```

For each of the `length` pixels of this post. `j` is the pixel number inside the
post, 0 at the top.

```c
      if (post[0] + j < p->h) {
```

The pixel's row is `topdelta + j`. A broken lump could describe pixels below the
bottom of the picture; this test skips them, so the code never writes outside the
grid. In the original, the equivalent clipping is
`if (position + count > cacheheight)` `[DOOM r_data.c:210]`.

```c
        p->px[x * p->h + post[0] + j] = post[3 + j];
```

Store the palette index. The pixel data starts 3 bytes into the post (after
`topdelta`, `length` and the padding byte), like `source = (byte *)patch + 3;`
`[DOOM r_data.c:200]`. The destination uses the column-major rule
`x * h + y` with `y = topdelta + j`.

```c
        p->op[x * p->h + post[0] + j] = 1;
      }
}

```

Mark the pixel as present. The `}` closes the `if` body (braces are needed because it
holds two statements), and the final `}` closes the function. Line 135 is blank.

Worked example with `WALL00_3` column 0 (`x = 0`, `h = 144`): the first post has
`post[0] = 0`, `post[1] = 128`, so pixels go to indices 0..127 from lump bytes
75..202. Then `post += 128 + 4`, now at byte 204: `post[0] = 128`, `post[1] = 16`,
so pixels go to indices 128..143. Then `post += 20`, now at byte 224 which holds
0xFF, and the loop ends.

### blit_patch (lines 136-152)

```c
/**
 * @brief Copy a patch into a texture at an offset
 *
```

"Blit" is old graphics slang for copying a block of pixels onto another picture.

```c
 * @param tex destination texture
 * @param p patch
 * @param ox x offset in the texture
```

`tex` receives the pixels; `p` is a decoded patch; `ox` is where the patch's left
column lands.

```c
 * @param oy y offset in the texture
 */
static void blit_patch(pic_t *tex, const pic_t *p, int ox, int oy) {
```

`oy` is where its top row lands; it may be negative (the patch starts above the
texture). `p` is `const` because it is only read.

```c
  for (int x = 0; x < p->w; ++x)
    for (int y = 0; y < p->h; ++y)
```

Visit every pixel of the patch, column by column, top to bottom.

```c
      if (p->op[x * p->h + y] && ox + x >= 0 && oy + y >= 0 &&
          ox + x < tex->w && oy + y < tex->h)
```

Five tests joined by `&&`, evaluated left to right, stopping at the first false one
`[C11 6.5.13p4]`. The first test skips holes in the patch (opacity 0), so a patch
pasted over another one never erases what is below with transparency. The other four
check that the destination column `ox + x` and row `oy + y` are inside the texture.
Anything outside is cut off ("clipped").

```c
        tex->px[(ox + x) * tex->h + oy + y] = p->px[x * p->h + y],
```

Copy the palette index. Note the comma at the end of the line, not a semicolon: it is
the comma operator `[C11 6.5.17p2]`. The whole `a = b, c = d` is one expression
statement, so the `if` needs no braces. Note the two different heights: the source
index uses the patch height `p->h`, the destination index the texture height
`tex->h`.

```c
        tex->op[(ox + x) * tex->h + oy + y] = 1;
}

```

Mark the destination pixel as present: wall textures can have holes too (for example
a grating used as a middle texture), so they keep an opacity grid of their own.
Line 152 is blank.

Worked example, `AASTINKY` (24 x 72) from `WALL00_3` (16 x 144):

- First paste, `ox = 0`, `oy = 0`: patch columns 0..15 land on texture columns 0..15.
  Rows 0..71 fit; rows 72..143 fail `oy + y < tex->h` and are dropped.
- Second paste, `ox = 12`, `oy = -6`: patch column 0 lands on texture column 12,
  column 11 on column 23, columns 12..15 would be 24..27 and are dropped. Patch rows
  0..5 would be rows -6..-1 and are dropped; patch rows 6..77 become texture rows
  0..71; the rest are dropped. Columns 12..15 of the texture are painted twice; the
  second paste wins.

The result is the two-stripe picture the chapter 6 example shows on screen.

### compose_texture (lines 153-171)

```c
/**
 * @brief Build one texture from its TEXTUREx definition
 *
```

This function follows one recipe.

```c
 * @param tex destination texture
 * @param t texture definition record
 * @param pnames PNAMES lump bytes
```

`t` points at a texture record such as the 42 bytes of `AASTINKY`.

```c
 */
static void compose_texture(pic_t *tex, const uint8_t *t,
                            const uint8_t *pnames) {
```

The parameter list is split over two lines to stay within 80 columns; the second
line is aligned under the first parameter.

```c
  memset(tex, 0, sizeof(*tex));
```

Clear the whole `pic_t` to zero bytes `[C11 7.24.6.1]`. `sizeof(*tex)` is the size
of the structure `tex` points to `[C11 6.5.3.4]`, so the line is correct even if
`pic_t` grows. After this the offsets are 0 and the pointers are null (on every
platform kDOOM runs on, all-zero bytes are a null pointer).

```c
  wad_name(tex->name, (const char *)t);
```

Copy the name from the first 8 bytes of the record. The cast changes
`const uint8_t *` to `const char *`, the type `wad_name` takes `[C11 6.5.4]`.
`wad_name` (chapter 3) stops after 8 characters, upper-cases them and NUL-pads to
9 bytes, so `AASTINKY` (8 letters, no NUL in the file) is handled safely.

```c
  pic_alloc(tex, wad_i16(t + 12), wad_i16(t + 14));
```

Width at byte 12 and height at byte 14, each a little-endian 16-bit value read with
`wad_i16` (chapter 3). For `AASTINKY`: `18 00` = 24 and `48 00` = 72.

```c
  for (const uint8_t *r = t + 22; r < t + 22 + wad_i16(t + 20) * 10; r += 10)
```

`r` walks the patch references: the first at byte 22, each one 10 bytes, and as many
as the count at byte 20. For `AASTINKY` the count is 2, so `r` takes the values
`t + 22` and `t + 32`, and the loop ends at `t + 42`.

```c
    const pic_t *p = patch_locked(wad_find((const char *)pnames + 4 +
```

The patch number is at byte 4 of the reference. Its name is entry number
`patch` of `PNAMES`: 4 bytes for the count, then 8 bytes per name, so the name
starts at `pnames + 4 + patch * 8`. For patch 0 that is `pnames + 4`, `WALL00_3`.
`gfx_patch_named` (below) decodes the patch, or returns `NULL` if no lump has that
name. The `if` skips a missing patch. `add_texture` already refuses textures with
missing patches, so this test is a second safety net.

```c
    if (p)
      blit_patch(tex, p, wad_i16(r), wad_i16(r + 2));
```

Paste the patch. The second call to `gfx_patch_named` is cheap: the patch was cached
by the first call, so it only repeats a name lookup. The expression is broken over
two lines to stay within 80 columns.

```c
  }
}
```

The position: `originx` at byte 0 and `originy` at byte 2 of the reference, both
signed. `wad_i16` sign-extends, so `fa ff` becomes -6 (chapter 3). The `stepdir` and
`colormap` fields (bytes 6 and 8) are never used, by kDOOM or by the original's
composer. Line 171 is blank.

### patches_exist (lines 172-186)

```c
/**
 * @brief Whether every patch a texture uses is in a loaded WAD
 *
```

A yes/no test run before a texture is registered.

```c
 * @param def texture definition record
 * @param pnames PNAMES lump bytes of the same WAD
 * @return false if any patch is missing
```

The record to check, and the `PNAMES` its numbers refer to.

```c
 */
static bool patches_exist(const uint8_t *def, const uint8_t *pnames) {
```

Returns `bool`.

```c
  const uint8_t *end = def + 22 + wad_i16(def + 20) * 10;
```

The address just after the last patch reference, the same end the loop in
`compose_texture` computes inline. For `AASTINKY`: `def + 42`.

```c
  for (const uint8_t *r = def + 22; r < end; r += 10)
```

Walk the 10-byte references.

```c
    if (wad_find((const char *)pnames + 4 + wad_i16(r + 4) * 8) < 0)
      return false;
```

Look the patch name up in every loaded WAD. `wad_find` returns -1 for a missing
lump; then the answer is `false` at once.

```c
  return true;
}

```

All patches were found. Line 186 is blank.

### add_texture (lines 187-205)

```c
/**
 * @brief Register one texture to be composed on first use
 *
```

"Register" means: add the name and recipe to the tables without composing yet.

```c
 * Skips textures that use a missing patch (for example the Doom II
 * textures a texture pack carries, when playing with a Doom 1 IWAD), so
 * they never hide a working texture of the same name.
```

The reason for the test. A texture pack such as OTEX may define a texture with the
same name as an IWAD texture but built from patches the IWAD lacks. Since lookups
prefer the latest definition, a broken copy would replace a working one. Skipping it
keeps the working one. The original stops the game instead
`[DOOM r_data.c:544]`.

```c
 *
 * @param def texture definition record
 * @param pnames PNAMES lump bytes of the same WAD
```

The two parameters.

```c
 */
static void add_texture(const uint8_t *def, const uint8_t *pnames) {
  if (!patches_exist(def, pnames))
    return;
```

`!` turns `false` into true `[C11 6.5.3.3]`: if a patch is missing, leave without
registering anything.

```c
  pic_t *t = &textures[num_textures];
```

`t` points at the next free slot. `&textures[n]` is the address of element `n`
`[C11 6.5.2.1]` `[C11 6.5.3.2]`. `load_textures` made the array big enough.

```c
  memset(t, 0, sizeof(*t));
```

Clear it: `w`, `h` 0 and `px`, `op` null. `px == NULL` is the "not composed yet"
mark that `gfx_tex` tests.

```c
  wad_name(t->name, (const char *)def);
```

Store the name now, so `gfx_texture` can find the texture by name without composing
it.

```c
  tex_src[num_textures++] = (texsrc_t){def, pnames};
}

```

Store the recipe in the parallel array, then add 1 to the count. `num_textures++` is
a postfix increment: the old value is used as the index, then the variable grows
`[C11 6.5.2.4]`. `(texsrc_t){def, pnames}` is a compound literal `[C11 6.5.2.5p3]`
whose members are set in order; it is copied into the array element. Line 205 is
blank.

### load_textures (lines 206-220)

```c
/**
 * @brief Register every texture defined in a TEXTUREx lump
 *
```

One call handles one `TEXTURE1` or `TEXTURE2` lump.

```c
 * @param li TEXTURE1 or TEXTURE2 lump index
 * @param pnames PNAMES lump bytes of the same WAD
 */
```

`li` is a lump index.

```c
static void load_textures(int li, const uint8_t *pnames) {
  const uint8_t *d = wad_lump(li)->data;
```

`d` points at the lump's first byte. `wad_lump(li)` returns a `const lump_t *`, and
`->data` is its byte pointer (chapter 2).

```c
  size_t n = (size_t)(num_textures + wad_i32(d));
```

The new array size: the textures registered so far plus the count at the start of
this lump. For `doom1.wad`: 0 + 125 = 125. It is an upper bound, because
`add_texture` may skip some.

```c
  textures = realloc(textures, sizeof(pic_t) * n);
  tex_src = realloc(tex_src, sizeof(texsrc_t) * n);
```

Grow both arrays. The first time, both pointers are `NULL` and `realloc` acts like
`malloc` `[C11 7.22.3.5p3]`; later it keeps the existing entries
`[C11 7.22.3.5p2]`. The result is not checked for `NULL`; kDOOM assumes a desktop
computer has a few hundred kilobytes to spare. Note that growing `textures` can move
it in memory, which is why `pic_t` pointers into it are never kept across texture
loading.

```c
  for (int i = 0; i < wad_i32(d); ++i)
    add_texture(d + wad_i32(d + 4 + i * 4), pnames);
}

```

For each texture `i`, its offset is the 4-byte value at `d + 4 + i * 4`, and its
record is at `d + offset`. For `i = 0` in `doom1.wad`: the offset is 504, so the
record is at `d + 504`, `AASTINKY`. Line 220 is blank.

### pnames_for (lines 221-235)

```c
/**
 * @brief Find the PNAMES a TEXTUREx lump refers to
 *
```

A `TEXTUREx` lump's patch numbers only mean something with the right `PNAMES`.

```c
 * Uses the PNAMES of the same WAD, or else the last one loaded before it.
 *
 * @param li TEXTUREx lump index
```

The rule: first a `PNAMES` from the same WAD file; if that WAD has none (a PWAD that
adds textures but reuses the IWAD's patch list), the nearest `PNAMES` that comes
before the `TEXTUREx` lump in the combined lump list.

```c
 * @return PNAMES lump bytes or NULL
 */
static const uint8_t *pnames_for(int li) {
```

Returns a pointer to the lump bytes, or `NULL`.

```c
  int pn = wad_find_in("PNAMES", wad_lump(li)->file);
```

`wad_lump(li)->file` is the number of the WAD the `TEXTUREx` lump came from (0 for
the IWAD). `wad_find_in` (chapter 3) searches only that WAD. For `doom1.wad`'s
`TEXTURE1` (lump 105) it returns 106, the `PNAMES` lump.

```c
  for (int i = li; pn < 0 && i >= 0; --i)
```

Runs only if nothing was found (`pn < 0`). It walks backwards from the `TEXTUREx`
lump towards lump 0 and stops as soon as `pn` becomes valid.

```c
    pn = strcmp(wad_lump(i)->name, "PNAMES") == 0 ? i : -1;
```

`strcmp` returns 0 when two strings are equal `[C11 7.24.4.2]`. If lump `i` is called
`PNAMES`, `pn` becomes `i` and the loop condition stops the loop; otherwise `pn` stays
-1. The conditional operator picks one of the two values `[C11 6.5.15p4]`.

```c
  return pn < 0 ? NULL : wad_lump(pn)->data;
}

```

`NULL` if no `PNAMES` was found anywhere, otherwise the lump's bytes. Line 235 is
blank.

### load_texture_lumps (lines 236-245)

```c
/**
 * @brief Register the textures of every TEXTURE1 and TEXTURE2 in every WAD
 */
```

Unlike the original, which reads exactly one `TEXTURE1` and one `TEXTURE2`
`[DOOM r_data.c:463]` `[DOOM r_data.c:468]`, kDOOM reads every such lump in every
loaded WAD, so an IWAD, a texture pack and a map can all add textures.

```c
static void load_texture_lumps(void) {
  for (int i = 0; i < wad_count(); ++i)
```

Visit every lump in load order (IWAD first, then each PWAD).

```c
    if ((strcmp(wad_lump(i)->name, "TEXTURE1") == 0 ||
         strcmp(wad_lump(i)->name, "TEXTURE2") == 0) && pnames_for(i))
```

The lump must be called `TEXTURE1` or `TEXTURE2` (`||`, either one
`[C11 6.5.14]`), and a matching `PNAMES` must exist. The inner parentheses group the
`||` before the `&&` is applied.

```c
      load_textures(i, pnames_for(i));
}

```

Register the lump's textures. `pnames_for` is called again for the argument; it is a
short search done once per texture lump. Because lumps are visited in load order,
textures from later WADs come later in `textures`, which is what lets them override
(see `gfx_texture` below). Line 245 is blank and ends the part of `gfx.c` that
chapter 6 does not cover until line 411.

### decode_patch (lines 412-425)

```c
/**
 * @brief Decode a patch lump
 *
```

Turns the bytes of one patch lump into a new `pic_t`.

```c
 * @param d patch lump bytes
 * @return new picture
 */
```

`d` points at the lump's first byte; the result is a new heap object.

```c
static pic_t *decode_patch(const uint8_t *d) {
  pic_t *p = calloc(1, sizeof(pic_t));
```

Allocate one `pic_t`, all zero: its name is empty, as `gfx.h` says for patches
`[C11 7.22.3.2p2]`.

```c
  pic_alloc(p, wad_i16(d), wad_i16(d + 2));
```

Width at byte 0 and height at byte 2, the first two fields of `patch_t`
`[DOOM r_defs.h:358]` `[DOOM r_defs.h:359]`. For `WALL00_3`: 16 and 144.

```c
  p->ox = wad_i16(d + 4), p->oy = wad_i16(d + 6);
```

Left offset at byte 4 and top offset at byte 6 (`[DOOM r_defs.h:360]`
`[DOOM r_defs.h:361]`): 7 and 139 for `WALL00_3`. Two assignments joined by the comma
operator make one statement `[C11 6.5.17p2]`.

```c
  for (int x = 0; x < p->w; ++x)
    decode_column(p, x, d + wad_i32(d + 8 + x * 4));
```

For each column, read its 4-byte offset from the table that starts at byte 8
(`columnofs` `[DOOM r_defs.h:362]`) and decode the posts found there. For column 0
of `WALL00_3`, `d + 8` holds 72, so the posts start at `d + 72`; for column 1,
`d + 12` holds 225.

```c
  return p;
}
```

Hand the new picture back. It is never freed: patches stay cached for the whole
run.

### gfx_patch and gfx_patch_named (lines 439-448)

```c

const pic_t *gfx_patch(int lump) {
```

Line 439 is blank. Public functions have no Doxygen block here; it is in `gfx.h`.
They are not `static`, so other files can call them.

```c
  if (lump < 0 || patches[lump])
    return lump < 0 ? NULL : patches[lump];
```

Two cases end early. If `lump` is negative (a failed lookup), return `NULL`. If
`patches[lump]` is already set, return the cached picture. Because `||` stops at the
first true operand `[C11 6.5.14]`, `patches[-1]` is never read. The second line
picks the right one of the two answers with `?:`.

```c
  return patches[lump] = decode_patch(wad_lump(lump)->data);
}
```

Otherwise decode the lump, store the result in the cache and return it. An
assignment expression has the value that was stored `[C11 6.5.16p3]`, so one line
does both. The `patches` array has one slot per lump; `gfx_init` allocates it in
chapter 6.

```c

const pic_t *gfx_patch_named(const char *name) {
  return gfx_patch(wad_find(name));
}
```

Line 445 is blank. `wad_find` gives the lump index of the most recently loaded lump
with that name, or -1, and `gfx_patch` handles both. The name may be a raw 8-byte
`PNAMES` entry: `wad_find` normalizes it with `wad_name` first.

### gfx_texture and gfx_tex (lines 465-481)

```c
int gfx_texture(const char *name) {
  char key[9];
  wad_name(key, name);
```

`key` is a local 9-byte array. `wad_name` fills it with the name in upper case, NUL
padded, the exact form stored in every `textures[i].name`. So `"aastinky"`,
`"AASTINKY"` and a raw 8-byte sidedef name all give the same key.

```c
  for (int i = num_textures - 1; i >= 0; --i)
```

Search from the last registered texture to the first. Later WADs registered their
textures later, so a texture in a PWAD wins over an IWAD texture with the same name.

```c
    if (memcmp(textures[i].name, key, 9) == 0)
      return i;
```

`memcmp` compares 9 bytes and returns 0 when they are all equal `[C11 7.24.4.1]`.
Comparing all 9 bytes (including the padding) works because both sides were made by
`wad_name`. The first match from the end is returned.

```c
  return -1;
}

```

No match: -1, which includes the name `-`. Line 473 is blank.

```c
const pic_t *gfx_tex(int index) {
  if (index < 0)
    return NULL;
```

-1 means "no texture", so the answer is `NULL`.

```c
  int i = tex_xlat[index];
```

Follow animation: `tex_xlat` (built in chapter 6) maps the requested texture to the
frame showing now. For a texture that does not animate, `tex_xlat[index] == index`.

```c
  if (!textures[i].px)
    compose_texture(&textures[i], tex_src[i].def, tex_src[i].pnames);
```

If that texture has not been composed yet (`px` is still `NULL`), compose it now,
from the recipe and `PNAMES` stored in `tex_src[i]`. This is the "composed on first
use" promise. Starting the game therefore only reads names; a texture costs memory
and time only when something actually shows it.

```c
  return &textures[i];
}
```

Return the address of the texture in the array.

## How it fits

- `gfx_init` (chapter 6) calls `load_all`, which calls `load_texture_lumps` first, so
  every texture name is known before animations and switches are resolved by name.
- `map.c` calls `gfx_texture` for every sidedef's three texture names (chapter 8).
- `render.c` calls `gfx_tex` for each wall it draws (chapter 28) and `gfx_patch`
  for sprites (chapter 30). `hud.c` calls `gfx_patch_named` for the status bar
  (chapter 32).
- Everything here reads the WAD only through `wad.h`: `wad_lump`, `wad_find`,
  `wad_find_in`, `wad_count`, `wad_name`, `wad_i16` and `wad_i32`.

## Checkpoint

You can now:

- decode a patch header and walk the posts of a column by hand;
- read `PNAMES` and a `TEXTUREx` record and follow its recipe;
- explain why a texture is registered at start-up but composed on first use;
- explain why later WADs override earlier ones and why textures with missing patches
  are skipped;
- explain the comma operator and compound literals where kDOOM uses them.

## Exercises

1. Column 1 of `WALL00_3` starts at byte 225. Using the post rules, at which byte
   must column 0 end, and why is that consistent with the walk shown above?
2. A patch reference in a `TEXTUREx` record holds the bytes
   `f0 ff 08 00 03 00 01 00 00 00`. Give `originx`, `originy` and the patch number.
3. Where in a `PNAMES` lump does the name of patch number 349 start? How big must
   `PNAMES` be to hold it?
4. In `blit_patch`, what would go wrong if the `p->op[...]` test were removed?
5. Why does `pic_alloc` allocate `w * h + 1` bytes instead of `w * h`?
6. `gfx_tex(5)` is called twice. Describe what happens each time.
7. A PWAD contains `TEXTURE1` but no `PNAMES`. Which `PNAMES` does `pnames_for` use?
8. Rewrite the body of `add_texture` without the compound literal. How many lines does
   it take, and does it still fit the 8-line rule?

## Answers

1. The 0xFF end byte of column 0 is at byte 224, so column 0 occupies bytes 72..224
   and column 1 starts at 225. The walk ended at byte 224 after two posts
   (72 + 132 = 204, 204 + 20 = 224), which matches.
2. `f0 ff` = 0xfff0 = -16; `08 00` = 8; `03 00` = 3. So the patch `PNAMES` entry 3
   is pasted with its left edge 16 columns left of the texture and its top 8 rows down.
3. At byte `4 + 349 * 8 = 2796`, and the lump must be at least `2796 + 8 = 2804`
   bytes: exactly the size of `doom1.wad`'s `PNAMES`.
4. Holes in the patch would be copied as palette index 0 (black) with opacity 1. A
   patch with holes pasted over another patch would wipe out the pixels below with
   black.
5. So that the size is never 0. `calloc` with a total size of 0 may return `NULL` or a
   pointer that must not be dereferenced, and a 0 x 0 patch would then make later
   code misbehave.
6. First call: `tex_xlat[5]` gives the texture to show (5 if it is not animated);
   its `px` is `NULL`, so `compose_texture` builds it; the address is returned. Second
   call: the same `i`, but `px` is set, so it returns the address at once.
7. `wad_find_in` finds none in that WAD, so the loop walks backwards from the
   `TEXTURE1` lump and takes the nearest `PNAMES` before it, normally the IWAD's.
8. For example:
   `tex_src[num_textures].def = def;` `tex_src[num_textures].pnames = pnames;`
   `++num_textures;` replace one line with three, making the body 8 lines (the
   `if`, `return`, the `pic_t *t` line, `memset`, `wad_name` and these three). It
   just fits; the compound literal keeps the function shorter and clearer.

> **Next:** [Chapter 6 - Animations, Switches and Sprites](chapter-06-animations-switches-sprites.md)
