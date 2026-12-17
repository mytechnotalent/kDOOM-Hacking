# Chapter 6 - Animations, Switches and Sprites

> **Before you start:** [Chapter 5 - Patches and Textures](chapter-05-patches-and-textures.md)
>
> **Goal:** finish `src/gfx.c`: animated textures and flats, switch pairs, the sprite
> lookup and the public start-up function `gfx_init`, then see real Doom textures in a
> raylib window.
>
> **Files:** `src/gfx.c` lines 264-429, 426-438, 449-464 and 482-497

## What you'll build

Chapter 5 wrote the part of `gfx.c` that turns lumps into pictures. This chapter
writes everything else in the file:

- `init_xlat`, `add_anim`, `parse_animated`, `load_anims`, `animate_one` and the public
  `gfx_animate`: textures and flats that cycle through several pictures;
- `pair_switch`, `pair_by_name`, `parse_switches`, `load_switches` and the public
  `gfx_switch`: the on and off pictures of wall switches;
- `sprite_hash`, `sprite_match`, `sprite_search` and the public `gfx_sprite`: finding
  the right sprite lump for a monster seen from a given angle;
- `load_all` and the public `gfx_init`, which set it all up, and `gfx_flat`.

Then you will build `CHAPTERS/examples/ch06`, a small raylib program that uses
`wad.c` and `gfx.c` to show every wall texture of `doom1.wad` in a window, converted
to real colours through `PLAYPAL`.

## New idea: translation tables

Nukage bubbles because the floor flat changes every 8 ticks: `NUKAGE1`, `NUKAGE2`,
`NUKAGE3`, `NUKAGE1`, ... The map never changes; a sector still says "my floor is
`NUKAGE1`". The trick is one level of indirection: a **translation table**. Every
picture number `i` has an entry `xlat[i]`. The renderer never draws picture `i`
directly; it draws `xlat[i]`. At start-up `xlat[i] = i` for every `i` (the
**identity**). Every tick, for each animation, the entries of its pictures are
rewritten to point at the current frame.

The original does exactly this with `texturetranslation` and `flattranslation`
`[DOOM r_data.c:154]` `[DOOM r_data.c:155]`. It fills them with the identity
(`texturetranslation[i] = i;` `[DOOM r_data.c:573]`,
`flattranslation[i] = i;` `[DOOM r_data.c:593]`), and every tick `P_UpdateSpecials`
rewrites them:

```c
    for (anim = anims ; anim < lastanim ; anim++)
    {
	for (i=anim->basepic ; i<anim->basepic+anim->numpics ; i++)
	{
	    pic = anim->basepic + ( (leveltime/anim->speed + i)%anim->numpics );
	    if (anim->istexture)
		texturetranslation[i] = pic;
	    else
		flattranslation[i] = pic;
	}
    }
```

`[DOOM p_spec.c:1100]` to `[DOOM p_spec.c:1110]`.

### What an animation range is

An animation is given only by its first and last picture. Everything **between** them
is part of the cycle, in the order the pictures were stored. For flats that is the
order of lumps in the WAD; for wall textures it is the order of the texture list. The
original says so in the comment above its table: "The full animation sequence is given
using all the flats between the start and end entry, in the order found in the WAD
file." `[DOOM p_spec.c:96]` to `[DOOM p_spec.c:99]`.

Real data: in `doom1.wad` the flats `NUKAGE1`, `NUKAGE2`, `NUKAGE3` are lumps 1258,
1259 and 1260. The wall textures `SLADRIP1`, `SLADRIP2`, `SLADRIP3` are texture
indices 61, 62 and 63. Those are the only two of the 22 built-in animations whose
pictures exist in the shareware WAD (checked by resolving each name against
`doom1.wad`); kDOOM skips the other 20, exactly as the original skips a missing
cycle with `continue` `[DOOM p_spec.c:160]` `[DOOM p_spec.c:168]`.

### A worked frame

Take the nukage range: `first = 1258`, `last = 1260`, so `n = 3` pictures, and
`speed = 8`. At tick 20, `20 / 8 = 2` (integer division drops the fraction
`[C11 6.5.5p6]`). kDOOM computes, for each `i` in the range,
`xlat[i] = first + (i - first + tic / speed) % n`:

| `i` | `i - first` | `+ 2` | `% 3` | `xlat[i]` |
|-----|-------------|-------|-------|-----------|
| 1258 | 0 | 2 | 2 | 1260 |
| 1259 | 1 | 3 | 0 | 1258 |
| 1260 | 2 | 4 | 1 | 1259 |

A sector with floor `NUKAGE1` (1258) shows `NUKAGE3` at tick 20. At tick 24,
`24 / 8 = 3`, so it shows `1258 + 3 % 3 = 1258` again: one full cycle every 24 ticks.

One honest difference from the original: the original adds `i` itself, not `i - first`
(see `[DOOM p_spec.c:1104]` above). Both cycle through the same pictures in the same
order at the same speed; they can only differ in which frame is showing at a given
tick.

## Boom's ANIMATED lump

The original's list is compiled into the program. **Boom**, a 1998 enhanced source
port whose extensions most later ports and editors support, let a WAD add its own
animations in a lump named `ANIMATED`. It is not part of the id source, so the layout
below is the layout **kDOOM's code reads** (`parse_animated`, lines 284-289):

| Offset | Size | Meaning |
|--------|------|---------|
| 0 | 1 | type: kDOOM tests bit 0; 0 means flat, 1 means wall texture; 255 (0xFF) ends the list |
| 1 | 9 | name of the **last** picture, NUL-padded |
| 10 | 9 | name of the **first** picture, NUL-padded |
| 19 | 4 | ticks per frame, 32-bit little-endian |

Each record is 1 + 9 + 9 + 4 = 23 bytes. The "last, first" order is the same as the
original's `animdef_t` (`endname` before `startname` `[DOOM p_spec.c:76]`
`[DOOM p_spec.c:77]`). Note one detail of kDOOM's code: it computes "is a flat" as
`!(r[0] & 1)`, looking only at bit 0 of the type byte. So any even type is treated as
a flat and any odd type as a texture.

A hand-made example, the record for the `SLADRIP` animation at 8 ticks per frame:

```text
01                            type 1: wall texture
53 4c 41 44 52 49 50 33 00    "SLADRIP3" + NUL  (last)
53 4c 41 44 52 49 50 31 00    "SLADRIP1" + NUL  (first)
08 00 00 00                   8 ticks per frame
```

followed by a single `ff` byte to end the list. `doom1.wad` has no `ANIMATED` lump;
PWADs such as texture packs often do.

## Switches

A wall switch is a texture with two states, off and on. In the original the pairs are
a table, `alphSwitchList` `[DOOM p_switch.c:48]`, of records like
`{"SW1BRCOM", "SW2BRCOM", 1},` `[DOOM p_switch.c:51]`. The third number is the
episode set the pair belongs to: 1 shareware, 2 registered, 3 Doom II. At start-up
`P_InitSwitchList` keeps the pairs whose episode is not above the current game
(`if (alphSwitchList[i].episode <= episode)` `[DOOM p_switch.c:130]`), stops at the
entry whose episode is 0 (`if (!alphSwitchList[i].episode)`
`[DOOM p_switch.c:123]`), and stores both texture numbers
(`[DOOM p_switch.c:144]` `[DOOM p_switch.c:145]`). The record type is:

```c
typedef struct
{
    char	name1[9];
    char	name2[9];
    short	episode;
    
} switchlist_t;
```

`[DOOM p_spec.h:209]` to `[DOOM p_spec.h:215]`.

Every name in the original list follows one pattern: `SW1` + rest for off, `SW2` +
the same rest for on. kDOOM uses the pattern instead of the table: any texture whose
name starts with `SW1` is paired with the texture of the same name with `SW2`. In
`doom1.wad` there are 19 `SW1` textures and all 19 have an `SW2` partner; for example
`SW1BRCOM` is texture 82 and `SW2BRCOM` is texture 101. kDOOM does not filter by
episode: a pair whose textures are loaded is simply usable.

### Boom's SWITCHES lump

Boom also added a `SWITCHES` lump for extra pairs. Again this is not in the id source;
the layout below is what **kDOOM reads** (`parse_switches`, lines 350-354):

| Offset | Size | Meaning |
|--------|------|---------|
| 0 | 9 | off texture name, NUL-padded |
| 9 | 9 | on texture name, NUL-padded |
| 18 | 2 | episode, 16-bit little-endian; 0 ends the list |

9 + 9 + 2 = 20 bytes, the same three fields as `switchlist_t`. kDOOM reads the episode
only to find the end of the list.

## Sprites and their names

A **sprite** is a patch that shows a thing (monster, item, effect) at one animation
frame from one viewing angle. The id source explains the naming rule:

```c
// Sprite lump names are 4 characters for the actor,
//  a letter for the frame, and a number for the rotation.
// A sprite that is flippable will have an additional
//  letter/number appended.
// The rotation character can be 0 to signify no rotations.
```

`[DOOM r_things.c:171]` to `[DOOM r_things.c:175]`. `R_InitSpriteDefs` reads the
fifth and sixth characters (`frame = lumpinfo[l].name[4] - 'A';`,
`rotation = lumpinfo[l].name[5] - '0';` `[DOOM r_things.c:221]`
`[DOOM r_things.c:222]`) and, if there is a seventh, installs the same lump again,
mirrored, for the frame and rotation in characters 7 and 8:

```c
		if (lumpinfo[l].name[6])
		{
		    frame = lumpinfo[l].name[6] - 'A';
		    rotation = lumpinfo[l].name[7] - '0';
		    R_InstallSpriteLump (l, frame, rotation, true);
```

`[DOOM r_things.c:231]` to `[DOOM r_things.c:235]` (the `true` is the "flipped"
argument).

Real lumps from `doom1.wad`, the imp (`TROO`) in frame `A`:

| Lump | Index | Meaning |
|------|-------|---------|
| `TROOA1` | 702 | frame A, rotation 1 (front) |
| `TROOA2A8` | 703 | frame A rotation 2; mirrored, it is also frame A rotation 8 |
| `TROOA3A7` | | rotation 3; mirrored, rotation 7 |
| `TROOA4A6` | | rotation 4; mirrored, rotation 6 |
| `TROOA5` | | rotation 5 (back) |

So 5 lumps give 8 views. Rotation 1 faces the viewer; the digit in the name is the
rotation plus one compared with the original's internal numbering, which subtracts 1
(`rotation--;` `[DOOM r_things.c:149]`). Rotation digit `0` means "the same picture
from every angle" (items such as a medikit).

The original builds a full table of every sprite at start-up. kDOOM instead answers
each question ("which lump is `TROO`, frame `A`, rotation 8?") the first time it is
asked by searching the lump names, and remembers the answer in a small **hash
table**.

### Hashing in one paragraph

A hash table stores answers in an array of slots. A **hash function** turns the
question into a number; that number modulo the array size picks the slot. If the slot
already holds this question, the answer is there; if it holds a different question
(a **collision**), kDOOM simply searches again and overwrites the slot. kDOOM's hash
is the classic "multiply by 31 and add the next character". For `TROOA1`:

| Character | Code | `h = h * 31 + code` |
|-----------|------|---------------------|
| `T` | 84 | 84 |
| `R` | 82 | 2686 |
| `O` | 79 | 83345 |
| `O` | 79 | 2583774 |
| `A` | 65 | 80097059 |
| `1` | 49 | 2483008878 |

and `2483008878 % 4096 = 1390`: `TROOA1` lives in slot 1390. `h` is `unsigned`;
for longer or larger keys the product can exceed the largest `unsigned` value, and
then the result simply wraps around modulo 2 to the power of the number of bits,
which is well defined for unsigned types `[C11 6.2.5p9]`. (Here 2483008878 still fits
in 32 bits.)

## The C you need

- **`malloc(n)`** allocates `n` bytes with unspecified contents `[C11 7.22.3.4]`;
  `realloc` and `calloc` were described in chapter 5.
- **`strncmp(a, b, n)`** compares at most `n` characters `[C11 7.24.4.4p2]`;
  **`memcpy(d, s, n)`** copies `n` bytes `[C11 7.24.2.1p2]`.
- **`toupper`** converts a lower-case letter to upper case; its argument must be
  representable as `unsigned char` (or be `EOF`) `[C11 7.4p1]` `[C11 7.4.2.2]`,
  which is why kDOOM casts through `unsigned char`.
- **Digits are consecutive**: `'0' + 3` is `'3'`, guaranteed by `[C11 5.2.1p3]`.
- **`sizeof array / sizeof array[0]`** is the number of elements of an array
  `[C11 6.5.3.4]`.
- **Unsigned arithmetic wraps** `[C11 6.2.5p9]`; the `u` suffix makes an integer
  constant unsigned `[C11 6.4.4.1]`.
- **Assignment has a value**: `(*flip = expr)` stores `expr` and yields it
  `[C11 6.5.16p3]`.
- Compound literals `[C11 6.5.2.5]`, the comma operator `[C11 6.5.17]` and `?:`
  `[C11 6.5.15]` appear again, as in chapter 5.

## The code

These listings are the lines of `src/gfx.c` that chapter 5 did not cover. Together
with chapter 5's listings they are the whole file.

**Listing 6.1 - `src/gfx.c` lines 264-275**

```c
/**
 * @brief Allocate identity translation tables for animation
 */
static void init_xlat(void) {
  tex_xlat = malloc(sizeof(int) * (size_t)(num_textures + 1));
  flat_xlat = malloc(sizeof(int) * (size_t)wad_count());
  for (int i = 0; i < num_textures; ++i)
    tex_xlat[i] = i;
  for (int i = 0; i < wad_count(); ++i)
    flat_xlat[i] = i;
}

```

**Listing 6.2 - `src/gfx.c` lines 276-293**

```c
/**
 * @brief Add an animation range if both ends exist in the right order
 *
 * @param first first texture or flat name
 * @param last last texture or flat name
 * @param flat true for flats, false for wall textures
 * @param speed ticks per frame (8 if not positive)
 */
static void add_anim(const char *first, const char *last, bool flat,
                     int speed) {
  int a = flat ? wad_find(first) : gfx_texture(first);
  int b = flat ? wad_find(last) : gfx_texture(last);
  if (a < 0 || b <= a)
    return;
  anims = realloc(anims, sizeof(anim_t) * (size_t)(num_anims + 1));
  anims[num_anims++] = (anim_t){a, b, flat, speed > 0 ? speed : 8};
}

```

**Listing 6.3 - `src/gfx.c` lines 294-308**

```c
/**
 * @brief Add the animations of a Boom ANIMATED lump
 *
 * Each 23-byte record is a type (0 flat, 1 texture), the last and first
 * names (9 bytes each) and the ticks per frame; type 255 ends the list.
 *
 * @param l ANIMATED lump
 */
static void parse_animated(const lump_t *l) {
  for (const uint8_t *r = l->data;
       r + 23 <= l->data + l->size && r[0] != 0xFF; r += 23)
    add_anim((const char *)r + 10, (const char *)r + 1, !(r[0] & 1),
             wad_i32(r + 19));
}

```

**Listing 6.4 - `src/gfx.c` lines 309-320**

```c
/**
 * @brief Add vanilla Doom's animations and those of every ANIMATED lump
 */
static void load_anims(void) {
  for (size_t i = 0; i < sizeof(default_anims) / sizeof(default_anims[0]); ++i)
    add_anim(default_anims[i].first, default_anims[i].last,
             default_anims[i].flat, 8);
  for (int i = 0; i < wad_count(); ++i)
    if (strcmp(wad_lump(i)->name, "ANIMATED") == 0)
      parse_animated(wad_lump(i));
}

```

**Listing 6.5 - `src/gfx.c` lines 321-333**

```c
/**
 * @brief Advance one animation cycle
 *
 * @param a animation range
 * @param tic game tick counter
 */
static void animate_one(const anim_t *a, int tic) {
  int *xlat = a->flat ? flat_xlat : tex_xlat;
  int n = a->last - a->first + 1;
  for (int i = a->first; i <= a->last; ++i)
    xlat[i] = a->first + (i - a->first + tic / a->speed) % n;
}

```

**Listing 6.6 - `src/gfx.c` lines 334-345**

```c
/**
 * @brief Make two textures the on and off states of one switch
 *
 * @param a first texture name
 * @param b second texture name
 */
static void pair_switch(const char *a, const char *b) {
  int i = gfx_texture(a), j = gfx_texture(b);
  if (i >= 0 && j >= 0)
    switch_pair[i] = j, switch_pair[j] = i;
}

```

**Listing 6.7 - `src/gfx.c` lines 346-359**

```c
/**
 * @brief Pair a vanilla SW1xxx texture with its SW2xxx partner
 *
 * @param i texture index
 */
static void pair_by_name(int i) {
  char n[9];
  if (strncmp(textures[i].name, "SW1", 3) != 0)
    return;
  memcpy(n, textures[i].name, sizeof(n));
  n[2] = '2';
  pair_switch(textures[i].name, n);
}

```

**Listing 6.8 - `src/gfx.c` lines 360-373**

```c
/**
 * @brief Add the switch pairs of a Boom SWITCHES lump
 *
 * Each 20-byte record is the off and on names (9 bytes each) and an episode
 * number; episode 0 ends the list.
 *
 * @param l SWITCHES lump
 */
static void parse_switches(const lump_t *l) {
  for (const uint8_t *r = l->data;
       r + 20 <= l->data + l->size && wad_i16(r + 18); r += 20)
    pair_switch((const char *)r, (const char *)r + 9);
}

```

**Listing 6.9 - `src/gfx.c` lines 374-387**

```c
/**
 * @brief Pair switch textures by SW1/SW2 name and from every SWITCHES lump
 */
static void load_switches(void) {
  switch_pair = malloc(sizeof(int) * (size_t)(num_textures + 1));
  for (int i = 0; i < num_textures; ++i)
    switch_pair[i] = -1;
  for (int i = 0; i < num_textures; ++i)
    pair_by_name(i);
  for (int i = 0; i < wad_count(); ++i)
    if (strcmp(wad_lump(i)->name, "SWITCHES") == 0)
      parse_switches(wad_lump(i));
}

```

**Listing 6.10 - `src/gfx.c` lines 388-400**

```c
/**
 * @brief Hash a sprite cache key
 *
 * @param key 6-character key
 * @return slot index
 */
static unsigned sprite_hash(const char *key) {
  unsigned h = 0;
  for (int i = 0; i < 6; ++i)
    h = h * 31u + (unsigned char)key[i];
  return h % 4096u;
}

```

**Listing 6.11 - `src/gfx.c` lines 401-415**

```c
/**
 * @brief Test whether a lump name holds a sprite frame and rotation
 *
 * @param n lump name
 * @param key sprite name, frame letter and rotation digit
 * @param flip receives true if the match is the mirrored half of the name
 * @return true on a match
 */
static bool sprite_match(const char *n, const char *key, bool *flip) {
  if (memcmp(n, key, 4) != 0)
    return false;
  return (*flip = n[6] == key[4] && (n[7] == '0' || n[7] == key[5])) ||
         (n[4] == key[4] && (n[5] == '0' || n[5] == key[5]));
}

```

**Listing 6.12 - `src/gfx.c` lines 416-429**

```c
/**
 * @brief Search the lump directory for a sprite frame
 *
 * @param key sprite name, frame letter and rotation digit
 * @param flip receives true if the match is the mirrored half of the name
 * @return lump index or -1
 */
static int sprite_search(const char *key, bool *flip) {
  for (int i = wad_count() - 1; i >= 0; --i)
    if (sprite_match(wad_lump(i)->name, key, flip))
      return i;
  return -1;
}

```

**Listing 6.13 - `src/gfx.c` lines 444-468**

```c

/**
 * @brief Register every texture and set up animation and switch tables
 *
 * @return always true
 */
static bool load_all(void) {
  load_texture_lumps();
  init_xlat();
  load_anims();
  load_switches();
  return true;
}
```

**Listing 6.14 - `src/gfx.c` lines 480-496**

```c
bool gfx_init(void) {
  int pal = wad_find("PLAYPAL"), cmap = wad_find("COLORMAP");
  int pn = wad_find("PNAMES");
  if (pal < 0 || cmap < 0 || pn < 0)
    return false;
  gfx_lock_init();
  g_playpal = wad_lump(pal)->data, g_colormap = wad_lump(cmap)->data;
  patches = calloc((size_t)wad_count(), sizeof(pic_t *));
  return load_all();
}

void gfx_animate(int tic) {
  for (int i = 0; i < num_anims; ++i)
    animate_one(&anims[i], tic);
}
```

**Listing 6.15 - `src/gfx.c` lines 516-539**

```c
int gfx_switch(int index) { return index < 0 ? -1 : switch_pair[index]; }

const uint8_t *gfx_flat(int lump) {
  return lump < 0 ? NULL : wad_lump(flat_xlat[lump])->data;
}

const char *gfx_flat_name(int lump) {
  return lump < 0 ? "" : wad_lump(flat_xlat[lump])->name;
}

int gfx_sprite(const char *sprite, char frame, int rot, bool *flip) {
  char key[7] = {sprite[0], sprite[1], sprite[2], sprite[3],
                 (char)toupper((unsigned char)frame), (char)('0' + rot), 0};
  gfx_lock();
  spritecache_t *c = &sprite_cache[sprite_hash(key)];
  if (memcmp(c->key, key, 7) != 0)
    memcpy(c->key, key, 7), c->lump = sprite_search(key, &c->flip);
  int lump = c->lump;
  bool fl = c->flip;
  gfx_unlock();
  *flip = fl;
  return lump;
}
```

## Line by line

### init_xlat (lines 246-257)

```c
/**
 * @brief Allocate identity translation tables for animation
 */
```

Lines 246-248: the Doxygen block. A function with no parameters and no result needs
only `@brief`.

```c
static void init_xlat(void) {
```

Private (`static` `[C11 6.2.2p3]`), returns nothing, takes nothing
(`(void)` `[C11 6.7.6.3p10]`).

```c
  tex_xlat = malloc(sizeof(int) * (size_t)(num_textures + 1));
```

One `int` per registered texture, plus one so the size is never 0 even with no
textures. `malloc` leaves the contents unspecified `[C11 7.22.3.4]`; the loop below
fills them. For `doom1.wad`: 126 ints.

```c
  flat_xlat = malloc(sizeof(int) * (size_t)wad_count());
```

One `int` per lump. Flats are identified by lump index, and making the table cover
every lump means any lump index is a valid subscript. For `doom1.wad`, 1264 ints.

```c
  for (int i = 0; i < num_textures; ++i)
    tex_xlat[i] = i;
```

The identity: texture `i` shows texture `i`.

```c
  for (int i = 0; i < wad_count(); ++i)
    flat_xlat[i] = i;
}

```

The same for flats. Line 257 is blank.

### add_anim (lines 258-275)

```c
/**
 * @brief Add an animation range if both ends exist in the right order
 *
```

The function turns two names into an `anim_t`, or does nothing if that is not
possible.

```c
 * @param first first texture or flat name
 * @param last last texture or flat name
 * @param flat true for flats, false for wall textures
```

Names, not numbers: this is where they are resolved.

```c
 * @param speed ticks per frame (8 if not positive)
 */
static void add_anim(const char *first, const char *last, bool flat,
                     int speed) {
```

A zero or negative speed would divide by zero in `animate_one` (`tic / a->speed`), so
it is replaced by 8. The parameter list continues on line 267.

```c
  int a = flat ? wad_find(first) : gfx_texture(first);
```

Flats are lumps, so `wad_find` gives their lump index; wall textures are looked up
with `gfx_texture` (chapter 5). The conditional operator calls only one of the two
`[C11 6.5.15p4]`. For `NUKAGE1`: 1258.

```c
  int b = flat ? wad_find(last) : gfx_texture(last);
```

The other end: 1260 for `NUKAGE3`.

```c
  if (a < 0 || b <= a)
    return;
```

Skip the animation if either end is missing (-1), or if the last is not after the
first, which would make an empty or backward range. For the 20 animations whose
pictures are not in `doom1.wad`, `a` is -1 and the function returns here.

```c
  anims = realloc(anims, sizeof(anim_t) * (size_t)(num_anims + 1));
```

Grow the list by one element. The first call passes `NULL` and acts like `malloc`
`[C11 7.22.3.5p3]`.

```c
  anims[num_anims++] = (anim_t){a, b, flat, speed > 0 ? speed : 8};
}

```

Store the new range with a compound literal `[C11 6.5.2.5]`, members in order
`first`, `last`, `flat`, `speed`, and count it. For nukage:
`{1258, 1260, true, 8}`. Line 275 is blank.

### parse_animated (lines 276-290)

```c
/**
 * @brief Add the animations of a Boom ANIMATED lump
 *
```

Reads the lump described in "Boom's ANIMATED lump" above.

```c
 * Each 23-byte record is a type (0 flat, 1 texture), the last and first
 * names (9 bytes each) and the ticks per frame; type 255 ends the list.
 *
```

The record layout, written into the comment so the code can be checked against it.

```c
 * @param l ANIMATED lump
 */
static void parse_animated(const lump_t *l) {
```

`l` is a pointer to the lump's directory entry (`lump_t`, chapter 2).

```c
  for (const uint8_t *r = l->data;
```

`r` points at the current record, starting at the first byte of the lump.

```c
       r + 23 <= l->data + l->size && r[0] != 0xFF; r += 23)
```

Continue while a whole 23-byte record fits inside the lump (so a truncated lump never
makes the code read past its end) and the type byte is not the 0xFF end marker. The
bounds test comes first, so `r[0]` is only read when it is inside the lump
`[C11 6.5.13p4]`. Then step to the next record.

```c
    add_anim((const char *)r + 10, (const char *)r + 1, !(r[0] & 1),
             wad_i32(r + 19));
}

```

The cast binds tighter than `+` `[C11 6.5.4]`, so `(const char *)r + 10` is a `char`
pointer 10 bytes into the record: the **first** name. `r + 1` is the **last** name.
`add_anim` takes first, then last. `r[0] & 1` keeps only bit 0 of the type
`[C11 6.5.10]` and `!` turns 0 into 1 and anything else into 0 `[C11 6.5.3.3]`: so
type 0 gives `flat = true` and type 1 gives `false`. `wad_i32(r + 19)` reads the
speed. Because the names are NUL-padded inside their 9 bytes, `wad_find` and
`gfx_texture` read them as strings. Line 290 is blank.

For the `SLADRIP` example record above: first name at byte 10 is `SLADRIP1`, last at
byte 1 is `SLADRIP3`, `flat = !(1 & 1) = 0`, speed 8.

### load_anims (lines 291-302)

```c
/**
 * @brief Add vanilla Doom's animations and those of every ANIMATED lump
 */
static void load_anims(void) {
```

First the built-in list, then every WAD's own.

```c
  for (size_t i = 0; i < sizeof(default_anims) / sizeof(default_anims[0]); ++i)
```

`sizeof(default_anims)` is the size of the whole array in bytes and
`sizeof(default_anims[0])` the size of one element `[C11 6.5.3.4]`; their quotient is
the element count, 22. `i` is `size_t` because that is the type `sizeof` gives.

```c
    add_anim(default_anims[i].first, default_anims[i].last,
             default_anims[i].flat, 8);
```

Every built-in animation runs at 8 ticks per frame, the value every entry of the
original table has (for example `[DOOM p_spec.c:103]`).

```c
  for (int i = 0; i < wad_count(); ++i)
    if (strcmp(wad_lump(i)->name, "ANIMATED") == 0)
      parse_animated(wad_lump(i));
}

```

Every lump named `ANIMATED`, in every loaded WAD, adds its animations. Line 302 is
blank.

### animate_one (lines 303-315)

```c
/**
 * @brief Advance one animation cycle
 *
```

Rewrites the translation entries of one range for the current tick.

```c
 * @param a animation range
 * @param tic game tick counter
 */
```

The range to update and the time.

```c
static void animate_one(const anim_t *a, int tic) {
  int *xlat = a->flat ? flat_xlat : tex_xlat;
```

Choose which table to write: flats or textures. `xlat` now points at the first
element of that table.

```c
  int n = a->last - a->first + 1;
```

The number of pictures in the cycle: 1260 - 1258 + 1 = 3 for nukage.

```c
  for (int i = a->first; i <= a->last; ++i)
    xlat[i] = a->first + (i - a->first + tic / a->speed) % n;
}

```

For every picture in the range, the worked frame shown earlier: `tic / a->speed` is
how many frame steps have passed, `i - a->first` is the picture's own position, and
`% n` wraps the sum back into 0..n-1 `[C11 6.5.5p6]`. `tic` is never negative, so
the `%` result is never negative either. Line 315 is blank.

### pair_switch (lines 316-327)

```c
/**
 * @brief Make two textures the on and off states of one switch
 *
```

Records one switch pair in both directions.

```c
 * @param a first texture name
 * @param b second texture name
 */
```

Order does not matter; the pairing is symmetric.

```c
static void pair_switch(const char *a, const char *b) {
  int i = gfx_texture(a), j = gfx_texture(b);
```

Look both names up. One declaration can define several variables separated by commas
(this comma is part of the declaration syntax, not the comma operator).

```c
  if (i >= 0 && j >= 0)
    switch_pair[i] = j, switch_pair[j] = i;
}

```

Only if both textures exist: each points at the other. The two assignments are one
statement through the comma operator `[C11 6.5.17p2]`. For `SW1BRCOM` and
`SW2BRCOM` in `doom1.wad`: `switch_pair[82] = 101` and `switch_pair[101] = 82`.
Line 327 is blank.

### pair_by_name (lines 328-341)

```c
/**
 * @brief Pair a vanilla SW1xxx texture with its SW2xxx partner
 *
 * @param i texture index
 */
```

Applies the naming pattern to one texture.

```c
static void pair_by_name(int i) {
  char n[9];
```

A local 9-byte buffer for the partner's name.

```c
  if (strncmp(textures[i].name, "SW1", 3) != 0)
    return;
```

Compare only the first 3 characters `[C11 7.24.4.4p2]`. Names that do not start with
`SW1` are not switches by name.

```c
  memcpy(n, textures[i].name, sizeof(n));
```

Copy all 9 bytes of the name, NUL padding included `[C11 7.24.2.1p2]`. `sizeof(n)`
is 9, the size of the array.

```c
  n[2] = '2';
```

Change the third character (index 2) from `1` to `2`: `SW1BRCOM` becomes `SW2BRCOM`.

```c
  pair_switch(textures[i].name, n);
}

```

Pair them if the partner exists. Line 341 is blank.

### parse_switches (lines 342-355)

```c
/**
 * @brief Add the switch pairs of a Boom SWITCHES lump
 *
```

Reads the lump described in "Boom's SWITCHES lump" above.

```c
 * Each 20-byte record is the off and on names (9 bytes each) and an episode
 * number; episode 0 ends the list.
 *
```

The layout, in the comment.

```c
 * @param l SWITCHES lump
 */
static void parse_switches(const lump_t *l) {
```

One lump.

```c
  for (const uint8_t *r = l->data;
       r + 20 <= l->data + l->size && wad_i16(r + 18); r += 20)
```

Walk 20-byte records while a whole record fits and its episode (bytes 18-19) is not
0. `&&` yields 1 only if both operands compare unequal to 0 `[C11 6.5.13p3]`, so a
nonzero episode keeps the loop going.

```c
    pair_switch((const char *)r, (const char *)r + 9);
}

```

Off name at byte 0, on name at byte 9. Line 355 is blank.

### load_switches (lines 356-369)

```c
/**
 * @brief Pair switch textures by SW1/SW2 name and from every SWITCHES lump
 */
static void load_switches(void) {
```

Builds `switch_pair`.

```c
  switch_pair = malloc(sizeof(int) * (size_t)(num_textures + 1));
  for (int i = 0; i < num_textures; ++i)
    switch_pair[i] = -1;
```

One entry per texture (plus one, so the size is never 0), all -1: "not a switch".

```c
  for (int i = 0; i < num_textures; ++i)
    pair_by_name(i);
```

Pair every `SW1` texture by name. In `doom1.wad` this makes 19 pairs.

```c
  for (int i = 0; i < wad_count(); ++i)
    if (strcmp(wad_lump(i)->name, "SWITCHES") == 0)
      parse_switches(wad_lump(i));
}

```

Then every `SWITCHES` lump in every WAD. Line 369 is blank.

### sprite_hash (lines 370-382)

```c
/**
 * @brief Hash a sprite cache key
 *
```

Turns a key into a slot number of `sprite_cache`.

```c
 * @param key 6-character key
 * @return slot index
 */
```

Only the 6 meaningful characters are hashed; the seventh is always NUL.

```c
static unsigned sprite_hash(const char *key) {
  unsigned h = 0;
```

`unsigned` is short for `unsigned int`. Using an unsigned type makes overflow wrap
around instead of being undefined `[C11 6.2.5p9]`.

```c
  for (int i = 0; i < 6; ++i)
    h = h * 31u + (unsigned char)key[i];
```

For each character: multiply by 31 and add the character's code. `31u` is an
unsigned constant `[C11 6.4.4.1]`. The cast to `unsigned char` makes sure a character
with a code above 127 adds a positive number even where `char` is signed. The table
in "Hashing in one paragraph" shows the values for `TROOA1`.

```c
  return h % 4096u;
}

```

Keep the remainder modulo 4096, the number of slots: 0..4095. Line 382 is blank.

### sprite_match (lines 383-397)

```c
/**
 * @brief Test whether a lump name holds a sprite frame and rotation
 *
```

Decides whether one lump name answers the key.

```c
 * @param n lump name
 * @param key sprite name, frame letter and rotation digit
 * @param flip receives true if the match is the mirrored half of the name
```

`n` is the 9-byte, NUL-padded name stored in `lump_t`, so reading `n[4]` to `n[7]` is
always inside the array, even for a short name.

```c
 * @return true on a match
 */
static bool sprite_match(const char *n, const char *key, bool *flip) {
```

`flip` is written only when the sprite name matches.

```c
  if (memcmp(n, key, 4) != 0)
    return false;
```

The first 4 characters must be the sprite name, for example `TROO`.

```c
  return (*flip = n[6] == key[4] && (n[7] == '0' || n[7] == key[5])) ||
```

First try the **mirrored** half (characters 7 and 8, indices 6 and 7). `=` has lower
precedence than `&&` and `==`, so this reads
`*flip = ((n[6] == key[4]) && (n[7] == '0' || n[7] == key[5]))`. The frame letter
must match and the rotation must match or be `0`. The result (1 or 0) is stored in
`*flip` and is also the value of the parenthesized assignment `[C11 6.5.16p3]`. If
it is true, `||` stops and the function returns true with `*flip` true
`[C11 6.5.14]`.

```c
         (n[4] == key[4] && (n[5] == '0' || n[5] == key[5]));
}

```

Otherwise `*flip` is now false and the **normal** half (indices 4 and 5) is tried.
For a lump with a 6-character name, `n[6]` is 0, which never equals a frame letter,
so only this half can match. Line 397 is blank.

Example with key `TROOA8` and lump `TROOA2A8`: `n[6] = 'A'` equals `key[4]`, `n[7] =
'8'` equals `key[5]`, so it matches mirrored and `*flip` is true. With key `TROOA2` the
same lump fails the mirrored test (`'8'` is not `'2'`), sets `*flip` false, then
passes the normal test.

### sprite_search (lines 398-411)

```c
/**
 * @brief Search the lump directory for a sprite frame
 *
```

The slow path, run once per key.

```c
 * @param key sprite name, frame letter and rotation digit
 * @param flip receives true if the match is the mirrored half of the name
 * @return lump index or -1
```

Same meaning as in `sprite_match`.

```c
 */
static int sprite_search(const char *key, bool *flip) {
  for (int i = wad_count() - 1; i >= 0; --i)
```

Search from the last lump to the first, so a sprite replaced by a PWAD is found
before the IWAD's copy. kDOOM searches the whole directory, not only between
`S_START` and `S_END` as the original does (`[DOOM r_data.c:608]`); sprite names are
distinctive enough that this works for the Doom data.

```c
    if (sprite_match(wad_lump(i)->name, key, flip))
      return i;
  return -1;
}

```

The first match is returned; `*flip` holds the value `sprite_match` stored for it. If
nothing matches, -1. For key `TROOA8` in `doom1.wad`, searching backwards, the first
match is `TROOA2A8`, lump 703, mirrored. Line 411 is blank (line 412 starts
`decode_patch`, chapter 5).

### load_all (lines 426-438)

```c

/**
 * @brief Register every texture and set up animation and switch tables
```

Line 426 is blank (it follows `decode_patch`, chapter 5). The comment describes a
helper that keeps `gfx_init` within 8 lines.

```c
 *
 * @return always true
 */
```

It returns a value so `gfx_init` can end with `return load_all();`.

```c
static bool load_all(void) {
  load_texture_lumps();
```

First every texture name must be known (chapter 5), because the next steps look
textures up by name.

```c
  init_xlat();
  load_anims();
```

Then the identity tables (which need `num_textures`), then the animations (which
write into those tables later).

```c
  load_switches();
  return true;
}
```

Then the switch pairs.

### gfx_init and gfx_animate (lines 449-464)

```c

bool gfx_init(void) {
```

Line 449 is blank. The public start-up function declared in `gfx.h`.

```c
  int pal = wad_find("PLAYPAL"), cmap = wad_find("COLORMAP");
  int pn = wad_find("PNAMES");
```

Find the three lumps the module cannot work without. In `doom1.wad`: `PLAYPAL` is
lump 0, `COLORMAP` lump 1 and `PNAMES` lump 106.

```c
  if (pal < 0 || cmap < 0 || pn < 0)
    return false;
```

Any missing lump makes start-up fail; `main.c` then reports the problem (chapter 34).

```c
  g_playpal = wad_lump(pal)->data, g_colormap = wad_lump(cmap)->data;
```

Point the two globals straight into the WAD buffer: no copying. The comma operator
joins the two assignments into one statement `[C11 6.5.17p2]`.

```c
  patches = calloc((size_t)wad_count(), sizeof(pic_t *));
```

The patch cache: one pointer per lump, all null at the start (calloc's all-zero bytes;
footnote 296 of `[C11 7.22.3.2]` warns that all bits zero need not be a null
pointer, but it is one on every platform raylib supports). From now on `gfx_patch` can be
called.

```c
  return load_all();
}

```

Do the rest and return its result, `true`. Line 459 is blank.

```c
void gfx_animate(int tic) {
  for (int i = 0; i < num_anims; ++i)
    animate_one(&anims[i], tic);
}

```

Update every animation for this tick. `&anims[i]` is the address of element `i`.
`spec.c` calls `gfx_animate(g_tic)` once per game tick (chapter 23). In `doom1.wad`
`num_anims` is 2. Line 464 is blank.

### gfx_switch, gfx_flat and gfx_sprite (lines 482-497)

```c

int gfx_switch(int index) { return index < 0 ? -1 : switch_pair[index]; }
```

Line 482 is blank. A one-line function: -1 in, -1 out; otherwise the stored partner,
which is itself -1 for a texture that is not a switch.

```c

const uint8_t *gfx_flat(int lump) {
  return lump < 0 ? NULL : wad_lump(flat_xlat[lump])->data;
}
```

Line 484 is blank. For a flat lump, follow the flat translation table and return that
lump's bytes: the 4096 raw bytes of a 64 x 64 flat, straight from the WAD buffer. For
the nukage floor at tick 20, `gfx_flat(1258)` returns the data of lump 1260.

```c

int gfx_sprite(const char *sprite, char frame, int rot, bool *flip) {
```

Line 488 is blank. The public sprite lookup.

```c
  char key[7] = {sprite[0], sprite[1], sprite[2], sprite[3],
                 (char)toupper((unsigned char)frame), (char)('0' + rot), 0};
```

Build the 7-byte key: the 4 letters of the sprite name, the frame letter in upper case
(lump names are stored upper case, chapter 3), the rotation as a digit character and
a NUL. `toupper` needs an argument representable as `unsigned char` `[C11 7.4p1]`,
hence the inner cast; its `int` result is cast back to `char`. `'0' + rot` is the
digit character for `rot` because digits are consecutive `[C11 5.2.1p3]`: rotation 8
gives `'8'`. For `gfx_sprite("TROO", 'a', 8, &f)` the key is `TROOA8`.

```c
  spritecache_t *c = &sprite_cache[sprite_hash(key)];
```

`c` points at the slot for this key: slot 1397 for `TROOA8`.

```c
  if (memcmp(c->key, key, 7) != 0)
    memcpy(c->key, key, 7), c->lump = sprite_search(key, &c->flip);
```

If the slot does not hold this key (it is empty, or holds another key that hashed to
the same slot), search now: store the key, then the lump index, and let
`sprite_search` write the flip flag straight into the slot. Two expressions joined by
the comma operator, so the `if` needs no braces. An empty slot is all zero bytes
`[C11 6.7.9p10]` and a real key never is, so an empty slot never looks like a hit.

```c
  bool fl = c->flip;
  gfx_unlock();
  *flip = fl;
  return lump;
}
```

Copy the cached flip flag to the caller and return the cached lump (possibly -1).
The second call with the same key costs one hash and one 7-byte comparison.

## Try it: the texture viewer

`CHAPTERS/examples/ch06/` holds a complete program built from three files: its own
`main.c` plus `src/wad.c` and `src/gfx.c` from the kDOOM source. `gfx.c` calls only
functions from `wad.c` and the C library, so nothing else is needed; the program
links with no stubs (checked by building it).

### The Makefile

```make
# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build the chapter 6 example of the kDOOM book with GCC and raylib.
#
# BRIEF:
# Compiles src/wad.c and src/gfx.c from the kDOOM source together
# with main.c into one program that shows the wall textures of a
# WAD, converted through PLAYPAL, in a raylib window.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================

# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES

# kDOOM source folder and raylib location (Windows uses the MinGW release)
KSRC := ../../../src
RAYLIB ?= ../../../vendor/raylib-5.5_win64_mingw-w64

# Sources and header dependencies
SRC := main.c $(KSRC)/wad.c $(KSRC)/gfx.c
HEADERS := $(KSRC)/wad.h $(KSRC)/gfx.h

# Default WAD for the run target
IWAD ?= ../../../wad/doom1.wad

# Executable, link flags and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := ch06.exe
  INCLUDES := -I$(KSRC) -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
  RUN := $(BIN)
  CLEAN := if exist $(BIN) del /Q $(BIN)
else
  BIN := ch06
  INCLUDES := -I$(KSRC)
  LDFLAGS := -lraylib -lm
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif

# Phony targets
.PHONY: all clean run

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Run target
run: $(BIN)
	$(RUN) $(IWAD)

# Clean target
clean:
	$(CLEAN)
```

It follows the project `Makefile` (chapter 1) step by step: the same banner, compiler
and flags, the same `ifeq ($(OS),Windows_NT)` split and the same three targets. The
differences: `KSRC` names the kDOOM source folder three levels up, `-I$(KSRC)` lets
`main.c` write `#include "gfx.h"`, the `SRC` list names exactly three files, there is
no icon resource, and `run` passes the WAD path as the program's first argument.

### main.c

```c
/**
 * @file main.c
 * @brief Chapter 6 example: show the wall textures of a WAD with raylib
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

#include "gfx.h"
#include "raylib.h"
#include "wad.h"
#include <stdlib.h>
#include <string.h>

// Most texture indices the list can hold.
#define MAX_LIST 8192

// Texture index of every record in every TEXTURE1 and TEXTURE2 lump.
static int tex_list[MAX_LIST];
// Number of entries in `tex_list`.
static int tex_count = 0;
// Position in `tex_list` of the texture on screen.
static int cur = 0;
// GPU copy of the texture on screen (id 0 until the first upload).
static Texture2D shown = {0};

/**
 * @brief Add the texture of every record in one TEXTUREx lump to the list
 *
 * @param l TEXTURE1 or TEXTURE2 lump
 */
static void list_lump(const lump_t *l) {
  for (int i = 0; i < wad_i32(l->data) && tex_count < MAX_LIST; ++i) {
    int t = gfx_texture((const char *)l->data + wad_i32(l->data + 4 + i * 4));
    if (t >= 0)
      tex_list[tex_count++] = t;
  }
}

/**
 * @brief Build the list from every TEXTURE1 and TEXTURE2 lump in load order
 */
static void list_textures(void) {
  for (int i = 0; i < wad_count(); ++i)
    if (strcmp(wad_lump(i)->name, "TEXTURE1") == 0 ||
        strcmp(wad_lump(i)->name, "TEXTURE2") == 0)
      list_lump(wad_lump(i));
}

/**
 * @brief Colour of one picture pixel through PLAYPAL palette 0
 *
 * @param p picture
 * @param x column
 * @param y row
 * @return RGBA colour, alpha 0 where no patch covered the pixel
 */
static Color pixel(const pic_t *p, int x, int y) {
  const uint8_t *c = g_playpal + p->px[x * p->h + y] * 3;
  return (Color){c[0], c[1], c[2], p->op[x * p->h + y] ? 255 : 0};
}

/**
 * @brief Convert a column-major picture into a row-major RGBA image
 *
 * @param p picture
 * @return image whose pixels are on the heap (free with UnloadImage)
 */
static Image to_image(const pic_t *p) {
  Color *rgba = malloc(sizeof(Color) * (size_t)(p->w * p->h));
  for (int y = 0; y < p->h; ++y)
    for (int x = 0; x < p->w; ++x)
      rgba[y * p->w + x] = pixel(p, x, y);
  return (Image){rgba, p->w, p->h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}

/**
 * @brief Make a list entry current and upload its texture to the GPU
 *
 * @param i list position, wrapped around at both ends
 */
static void show(int i) {
  cur = (i + tex_count) % tex_count;
  UnloadTexture(shown);
  Image img = to_image(gfx_tex(tex_list[cur]));
  shown = LoadTextureFromImage(img);
  UnloadImage(img);
}

/**
 * @brief Draw one frame: the texture scaled up and its name, index and size
 */
static void draw(void) {
  const pic_t *p = gfx_tex(tex_list[cur]);
  int s = 440 / p->h < 760 / p->w ? 440 / p->h : 760 / p->w;
  BeginDrawing();
  ClearBackground(DARKGRAY);
  DrawTextureEx(shown, (Vector2){20, 70}, 0.0f, (float)(s > 0 ? s : 1), WHITE);
  DrawText(TextFormat("%d/%d  index %d  %s  %dx%d", cur + 1, tex_count,
                      tex_list[cur], p->name, p->w, p->h), 20, 20, 20, RAYWHITE);
  EndDrawing();
}

/**
 * @brief Run the window until it is closed, or for 3 frames with -shot
 *
 * @param shot true to save ch06.png after 3 frames and stop
 */
static void run(bool shot) {
  for (int f = 0; !WindowShouldClose() && !(shot && f == 3); ++f) {
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_LEFT))
      show(cur + (IsKeyPressed(KEY_RIGHT) ? 1 : -1));
    draw();
  }
  if (shot)
    TakeScreenshot("ch06.png");
}

/**
 * @brief Load the WAD and graphics, then browse the wall textures
 *
 * @param argc argument count
 * @param argv [WAD path] [-shot]
 * @return 0 on success, 1 if the WAD or its graphics could not be loaded
 */
int main(int argc, char **argv) {
  bool shot = argc > 1 && strcmp(argv[argc - 1], "-shot") == 0;
  const char *path = argc > 1 + shot ? argv[1] : "../../../wad/doom1.wad";
  if (!wad_add(path) || !gfx_init() || (list_textures(), tex_count == 0))
    return 1;
  InitWindow(800, 540, "kDOOM chapter 6 - wall textures");
  SetTargetFPS(60);
  show(0);
  return run(shot), CloseWindow(), 0;
}
```

The program follows the kDOOM code style: license header, Doxygen block on every
function, bodies of at most 8 lines with no blank lines or comments inside.

**How many textures are there?** `gfx.h` has no "count" function, and indexing
`gfx_tex` past the last texture would read outside the `textures` array. So the
program builds its own list honestly from the data: it walks every `TEXTURE1` and
`TEXTURE2` lump in load order (`list_textures`), reads the name of every record in
each (`list_lump`, using the directory layout from chapter 5), and asks
`gfx_texture` for that name's index. Names that `gfx.c` skipped (missing patches)
give -1 and are left out. For `doom1.wad` the list has 125 entries, indices 0 to 124.
(If a PWAD redefines a texture, its name appears twice in the list and both entries
show the newest definition; that is harmless for a viewer.)

**From palette indices to colours.** `pixel` reads the palette index at column `x`,
row `y` with the column-major rule `x * h + y`, multiplies it by 3 to find its entry
in palette 0 of `PLAYPAL` (`g_playpal`), and returns a raylib `Color`, the 4-byte
red, green, blue, alpha structure declared at `[raylib.h:247]`. Alpha is 255 where
the opacity grid says a pixel exists and 0 for holes.

**Column-major to row-major.** `to_image` walks rows on the outside and columns on the
inside so it writes the RGBA buffer in raylib's row-major order (`y * w + x`), and
returns an `Image` (`[raylib.h:263]`: data pointer, width, height, mipmap count,
format) made with a compound literal. The format `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8`
(`[raylib.h:840]`) means 4 bytes per pixel in that order, exactly the layout of
`Color`.

**The raylib calls,** each checked in the raylib 5.5 source:

- `InitWindow` opens the window and the OpenGL context, `[raylib.h:968]`, implemented
  at `[rcore.c:604]`; `CloseWindow` closes it, `[raylib.h:969]`, `[rcore.c:722]`.
- `SetTargetFPS(60)` caps the loop at 60 frames per second, `[raylib.h:1074]`,
  `[rcore.c:1645]`.
- `WindowShouldClose` becomes true when Escape is pressed or the window's close button
  is clicked, `[raylib.h:970]`, `[raylib platforms/rcore_desktop_glfw.c:141]`.
- `LoadTextureFromImage` copies an `Image` from RAM to the graphics card and returns a
  `Texture2D`, `[raylib.h:1413]`, `[rtextures.c:4116]`. `UnloadImage` frees the RAM
  copy with `RL_FREE` `[raylib.h:1331]` `[rtextures.c:617]`, which is plain `free` by
  default `[raylib.h:142]`, so it is right for a buffer from `malloc`.
- `UnloadTexture` frees a GPU texture, `[raylib.h:1417]`, `[rtextures.c:4294]`. It
  does nothing for a texture whose id is 0:

```c
void UnloadTexture(Texture2D texture)
{
    if (texture.id > 0)
    {
```

  `[rtextures.c:4294]` to `[rtextures.c:4297]`. That is why `show` can call it on the
  zero-initialized `shown` the first time.
- `BeginDrawing`, `ClearBackground` and `EndDrawing` frame each picture,
  `[raylib.h:1028]` `[rcore.c:870]`, `[raylib.h:1027]` `[rcore.c:863]`,
  `[raylib.h:1029]` `[rcore.c:887]`. `EndDrawing` draws the batched shapes and swaps
  the buffers (`SwapScreenBuffer();` `[rcore.c:937]`) and then polls input
  (`PollInputEvents();` `[rcore.c:958]`).
- `DrawTextureEx(texture, position, rotation, scale, tint)` draws the texture at a
  position, scaled, `[raylib.h:1431]`, `[rtextures.c:4470]`. The scale `s` is the
  largest whole number that fits the texture into a 760 x 440 area (at least 1), so
  the pixels stay square and sharp. `AASTINKY` (24 x 72) is drawn 6 times larger
  (`440 / 72 = 6`).
- `DrawText` draws text with the built-in font, `[raylib.h:1474]`, `[rtext.c:1131]`;
  `TextFormat` formats it like `printf` into a static buffer, `[raylib.h:1504]`,
  `[rtext.c:1409]`.
- `IsKeyPressed(KEY_RIGHT)` is true only in the frame in which the key went down:

```c
        if ((CORE.Input.Keyboard.previousKeyState[key] == 0) && (CORE.Input.Keyboard.currentKeyState[key] == 1)) pressed = true;
```

  `[rcore.c:3125]`, inside `IsKeyPressed` `[rcore.c:3118]`. So holding the key steps
  once, and each press steps one texture. `KEY_RIGHT` and `KEY_LEFT` are 262 and
  263 `[raylib.h:634]` `[raylib.h:635]`.
- `TakeScreenshot("ch06.png")` reads the screen back and saves it as a PNG in the
  working directory, `[raylib.h:1094]`, `[rcore.c:1853]`. It reads an area of the
  window size multiplied by the display's DPI scale
  (`Vector2 scale = GetWindowScaleDPI();` `[rcore.c:1859]`), so on a high-DPI
  display the PNG is larger than the window and the drawing sits in one corner.
- The colours `DARKGRAY`, `WHITE` and `RAYWHITE` are macros at `[raylib.h:177]`,
  `[raylib.h:197]` and `[raylib.h:201]`.

**main.** `shot` is true when the last argument is `-shot`. The WAD path is the first
argument when there is one besides `-shot` (`argc > 1 + shot`: `bool` converts to 0
or 1), else the default `../../../wad/doom1.wad`. Then `wad_add`, `gfx_init` and the
list; `(list_textures(), tex_count == 0)` uses the comma operator to build the list
and then test it, all inside the `if`. The last line closes the window and returns 0
in one expression.

### Build and run

From the example folder:

```sh
cd CHAPTERS/examples/ch06
make
make run
```

`make` prints the one compile command and no warnings:

```text
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -I../../../src -I../../../vendor/raylib-5.5_win64_mingw-w64/include main.c ../../../src/wad.c ../../../src/gfx.c -o ch06.exe -L../../../vendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

`make run` opens an 800 x 540 window titled "kDOOM chapter 6 - wall textures". The
first texture is `AASTINKY`: two gray and dark red vertical stripes, 24 x 72 pixels
drawn 6 times larger, and the caption

```text
1/125  index 0  AASTINKY  24x72
```

Press RIGHT and LEFT to step through all 125 textures (`STARTAN3` is number 71, index
70). Escape closes the window.

To check the program without a person at the keyboard, run it with `-shot`:

```sh
./ch06.exe ../../../wad/doom1.wad -shot
```

It draws 3 frames, saves `ch06.png` and exits. raylib's log ends with lines like:

```text
INFO: TEXTURE: [ID 3] Texture loaded successfully (24x72 | R8G8B8A8 | 1 mipmaps)
INFO: SYSTEM: [C:\Users\...\CHAPTERS\examples\ch06/ch06.png] Screenshot taken successfully
INFO: Window closed successfully
```

When this book was written the program was built with GCC 16.1 and raylib 5.5 on
Windows 11, run with `timeout 5 ./ch06.exe -shot`, and the saved PNG showed the
caption above and the two-stripe `AASTINKY` texture. (The screenshot is not shipped
with the book; delete yours with `make clean` and `del ch06.png`.)

## How it fits

- `main.c` calls `gfx_init` once after every WAD is loaded (chapter 34). `gfx_init`
  calls `load_all`, which runs chapter 5's `load_texture_lumps` and then this chapter's
  `init_xlat`, `load_anims` and `load_switches`, in that order.
- `spec.c` calls `gfx_animate(g_tic)` every tick (chapter 23) and `gfx_switch` when
  the player uses a switch (chapter 24).
- `render.c` calls `gfx_flat` for floors and ceilings (chapter 29) and
  `gfx_patch(gfx_sprite(...))` for things (chapter 30); `hud.c` calls
  `gfx_sprite(spr, frame, 0, &flip)` for the weapon, whose sprites use rotation 0
  (chapter 32).
- `gfx_tex` (chapter 5) reads `tex_xlat`, which `init_xlat` creates and
  `animate_one` updates.

## Checkpoint

You can now:

- explain translation tables and compute which frame an animation shows at a tick;
- read Boom `ANIMATED` (23-byte) and `SWITCHES` (20-byte) records as kDOOM does;
- explain how kDOOM pairs `SW1` and `SW2` textures and how it differs from the
  original's table;
- decode a sprite lump name, including its mirrored half;
- follow a sprite lookup through the hash cache;
- build and run a raylib program that converts Doom pictures to colours.

## Exercises

1. At which tick does the nukage floor (`NUKAGE1`, lumps 1258-1260, speed 8) first
   show `NUKAGE2` in kDOOM?
2. Write the 23 bytes of an `ANIMATED` record for a flat animation `FIRE1` to `FIRE4`
   at 4 ticks per frame. What does kDOOM do if the speed bytes are all zero?
3. An `ANIMATED` record has type byte 3. What does kDOOM treat it as, and why?
4. A PWAD adds a texture `SW1LAVA` but no `SW2LAVA`. What does `gfx_switch` return for
   it?
5. Which lump does `gfx_sprite("TROO", 'A', 7, &f)` return in `doom1.wad`, and what is
   `f`?
6. Compute `sprite_hash("TROOA8")` by continuing the `TROOA1` table (the first five
   characters are the same).
7. In the example, change `show(0)` so the viewer starts at `STARTAN3`. (Hint:
   `gfx_texture` gives the index, but `show` takes a list position.)
8. Why does `parse_animated` test `r + 23 <= l->data + l->size` before `r[0]`?

## Answers

1. `NUKAGE1` (1258, position 0) shows `1258 + (0 + tic / 8) % 3`. That is 1259
   (`NUKAGE2`) when `(tic / 8) % 3 == 1`, first for `tic / 8 == 1`, so at tick 8.
2. `00`, `46 49 52 45 34 00 00 00 00` (`FIRE4`, last), `46 49 52 45 31 00 00 00 00`
   (`FIRE1`, first), `04 00 00 00`. With speed 0, `add_anim` uses 8 instead
   (`speed > 0 ? speed : 8`).
3. As a wall texture: `!(3 & 1)` is `!1`, which is 0, so `flat` is false. kDOOM looks
   only at bit 0.
4. `pair_by_name` builds `SW2LAVA`, `gfx_texture` returns -1 for it, so `pair_switch`
   stores nothing and `switch_pair` stays -1. `gfx_switch` returns -1.
5. The key is `TROOA7`. Searching backwards, `TROOA3A7` matches in its mirrored half
   (`n[6] = 'A'`, `n[7] = '7'`), so it returns the index of `TROOA3A7` (704, the lump
   after `TROOA2A8` at 703) with `f = true`.
6. After `A` the value is 80097059. Then `80097059 * 31 + 56` (`'8'` is 56)
   `= 2483008885`, and `2483008885 % 4096 = 1397`.
7. Find the list position whose entry equals the index, for example with a small helper
   `static int find_pos(int t)` that loops over `tex_list` and returns the position,
   then call `show(find_pos(gfx_texture("STARTAN3")))`. For `doom1.wad` the position is
   70.
8. So `r[0]` is never read past the end of the lump. `&&` evaluates its left side first
   and skips the right side when the left is false `[C11 6.5.13p4]`.

> **Next:** [Chapter 7 - map.h](chapter-07-map-h.md)
