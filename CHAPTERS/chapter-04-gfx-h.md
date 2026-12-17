# Chapter 4 - gfx.h

> **Before you start:** [Chapter 3 - wad.c](chapter-03-wad-c.md)
>
> **Goal:** write the header that describes kDOOM's pictures, the two colour tables
> and every graphics function the rest of the game may call.
>
> **Files:** `src/gfx.h` lines 1-146 (the whole file)

## What you'll build

In chapters 2 and 3 you wrote the WAD loader. It can find a lump by name and hand you
its raw bytes. Raw bytes are not pictures. A wall texture in a WAD is a list of
smaller pictures ("patches") glued together, a patch is stored as columns of coloured
runs, and the colours themselves are not red-green-blue values but numbers that point
into a colour table.

The graphics module, `gfx`, turns those bytes into something the renderer can draw.
This chapter writes its header, `src/gfx.h`. A header is the module's public promise:
it lists the types and functions other files may use, and hides everything else.
After this chapter you will know exactly what `gfx` offers:

- one picture type, `pic_t`, used for every wall texture and every patch;
- two global pointers, `g_playpal` and `g_colormap`, to Doom's palette and light
  tables;
- nine functions: `gfx_init`, `gfx_animate`, `gfx_texture`, `gfx_tex`,
  `gfx_switch`, `gfx_flat`, `gfx_patch`, `gfx_patch_named` and `gfx_sprite`.

Chapters 5 and 6 then write `src/gfx.c`, which keeps every promise made here.

## New idea: a picture made of palette indices

### Indexed colour

A screen pixel is normally three numbers: how much red, green and blue light to emit,
each from 0 to 255. Doom does not store pictures like that. Every pixel of every
Doom picture is a single byte, a number from 0 to 255 called a **palette index**. To
find the real colour you look the index up in a table of 256 colours, the
**palette**. Each palette entry is three bytes: red, green, blue.

A worked example with real data. The first 12 bytes of the `PLAYPAL` lump in
`wad/doom1.wad` are:

```text
00 00 00  1f 17 0b  17 0f 07  4b 4b 4b
```

So palette index 0 is red 0, green 0, blue 0 (black); index 1 is red 0x1f = 31,
green 0x17 = 23, blue 0x0b = 11 (a very dark brown); index 3 is 75, 75, 75 (a dark
gray). Index 176 is stored at byte 176 * 3 = 528 and holds `ff 00 00`: pure red.
(These bytes were read from `doom1.wad` with a short Python script; Exercise 1 shows
you how to read them yourself.)

Why bother? One byte per pixel uses a third of the memory, and changing the colour
of the whole screen is as simple as changing the table. Doom uses exactly that trick
to flash the screen red when you are hurt.

### PLAYPAL: fourteen palettes

The `PLAYPAL` lump in `doom1.wad` is 10752 bytes long. One palette is 256 * 3 = 768
bytes, and 10752 / 768 = 14, so the lump holds 14 palettes one after another.
Palette 0 is the normal one. The others are tinted copies. The id source names
them in the status bar code:

```c
#define STARTREDPALS		1
#define STARTBONUSPALS		9
#define NUMREDPALS			8
#define NUMBONUSPALS		4
```

`[DOOM st_stuff.c:71]` to `[DOOM st_stuff.c:74]`, and one line later
`#define RADIATIONPAL 13` `[DOOM st_stuff.c:76]`. So palettes 1 to 8 are the red
"you are hurt" or berserk tints, 9 to 12 the gold "you picked something up" tints,
and 13 the green radiation-suit tint. The palette is chosen by its number times 768:
`pal = (byte *) W_CacheLumpNum (lu_palette, PU_CACHE)+palette*768;`
`[DOOM st_stuff.c:1048]`. kDOOM does the same thing in `main.c`
(`g_playpal + hud_palette() * 768`, chapter 34).

### COLORMAP: light tables

Doom darkens a pixel without any arithmetic on colours. It uses a **colormap**: a
table of 256 bytes that maps each palette index to another palette index that looks
darker. The `COLORMAP` lump in `doom1.wad` is 8704 bytes = 34 tables of 256 bytes.
The renderer has 32 light levels, `#define NUMCOLORMAPS 32` `[DOOM r_main.h:87]`,
using tables 0 (full bright) to 31 (darkest). Table 32 is the inverted gray table
used by the invulnerability power-up: `#define INVERSECOLORMAP 32`
`[DOOM p_user.c:41]`. The original loads the lump in `R_InitColormaps`
`[DOOM r_data.c:633]`, with `lump = W_GetNumForName("COLORMAP");`
`[DOOM r_data.c:639]`.

A real example from `doom1.wad`: palette index 99 (0x63, a light gray) maps to 99 in
table 0, to 108 in table 16 (a darker gray), to 0 (black) in table 31, and to 95 in
table 32.

### Column-major storage

A picture is a grid of `w` columns and `h` rows. In memory the grid must become one
long line of bytes, and there are two common orders:

- **row-major**: all of row 0, then all of row 1, ... The pixel at column `x`, row
  `y` is at `y * w + x`. This is what raylib's `Image` uses.
- **column-major**: all of column 0 (top to bottom), then column 1, ... The pixel at
  `x`, `y` is at `x * h + y`.

Doom draws walls and sprites one vertical column of screen pixels at a time, and
its picture lumps are stored column by column (you will decode them in chapter 5).
So kDOOM keeps its pictures column-major too: one column is `h` bytes in a row in
memory, which is the fastest order for the renderer to read.

Example: a 24 x 72 texture (the first texture in `doom1.wad`, `AASTINKY`). The pixel
at column 2, row 5 is at index `2 * 72 + 5 = 149`.

### Opacity

Some pictures have holes. A sprite of an imp is a rectangle, but only the imp's
pixels should be drawn; the rest must show what is behind it. Doom patches simply do
not store the missing pixels. kDOOM records which pixels exist in a second byte grid,
the **opacity** grid: 1 where a pixel was stored, 0 where it was a hole.

### Flats, textures, patches and sprites

Four kinds of picture appear in this header. Preamble 22 introduced them; here is
the short version:

- a **patch** is one picture lump in Doom's column format, with a width, a height
  and two offsets;
- a **wall texture** is a named rectangle made by pasting one or more patches at
  given positions. The recipes live in the lumps `TEXTURE1` (and `TEXTURE2` in the
  registered game), and the patch names in `PNAMES`
  `[DOOM r_data.c:448]` `[DOOM r_data.c:463]`;
- a **flat** is a floor or ceiling picture: a raw 64 x 64 block of palette indices,
  4096 bytes with no header (the flat `NUKAGE1` in `doom1.wad` is 4096 bytes long).
  Flats sit between the marker lumps `F_START` and `F_END`
  `[DOOM r_data.c:585]` `[DOOM r_data.c:586]`;
- a **sprite** is a patch that shows a monster, item or effect from one angle. Its
  lump name encodes the thing, the animation frame and the viewing angle (chapter 6).

### Animation and switches

Some textures and flats animate: `NUKAGE1`, `NUKAGE2`, `NUKAGE3` cycle to make the
green slime bubble. Doom does this with a **translation table**: an array that says
"when the map asks for picture `i`, draw picture `xlat[i]` instead"
`[DOOM r_data.c:154]` `[DOOM r_data.c:155]`. Switch textures come in pairs, such as
`SW1BRCOM` (off) and `SW2BRCOM` (on) `[DOOM p_switch.c:51]`. The header exposes both
ideas through `gfx_tex`, `gfx_flat`, `gfx_animate` and `gfx_switch`.

## The code

Type this file as `src/gfx.h`. It is shown in five listings that together are the
whole file, in order.

**Listing 4.1 - `src/gfx.h` lines 1-28**

```c
/**
 * @file gfx.h
 * @brief Header for palette, texture, flat and sprite graphics API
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

**Listing 4.2 - `src/gfx.h` lines 29-38**

```c

#ifndef GFX_H
#define GFX_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
```

**Listing 4.3 - `src/gfx.h` lines 39-56**

```c

/**
 * @brief Decoded picture (wall texture or patch), stored column-major
 */
typedef struct {
  char name[9]; // Texture name (empty for patches).
  int w, h;     // Size in pixels.
  int ox, oy;   // Patch left and top offsets.
  uint8_t *px;  // Palette indices, px[x * h + y].
  uint8_t *op;  // Opacity, 1 where a patch post covered the pixel.
} pic_t;

// PLAYPAL: 14 palettes of 256 RGB triplets (0 normal, 1-8 red, 9-12 gold,
// 13 green).
extern const uint8_t *g_playpal;
// COLORMAP: 34 tables of 256 palette remaps (0 bright .. 31 dark).
extern const uint8_t *g_colormap;

```

**Listing 4.4 - `src/gfx.h` lines 57-141**

```c
/**
 * @brief Load palette, colormaps, wall textures, animations and switches
 *
 * Call once after every WAD has been added with `wad_add()`.
 *
 * @return true on success, false if PLAYPAL, COLORMAP or PNAMES is missing
 */
bool gfx_init(void);

/**
 * @brief Advance animated textures and flats
 *
 * @param tic game tick counter
 */
void gfx_animate(int tic);

/**
 * @brief Look up a wall texture by name
 *
 * @param name texture name, "-" means no texture
 * @return texture index or -1
 */
int gfx_texture(const char *name);

/**
 * @brief Get a wall texture by index, following animation
 *
 * @param index texture index from `gfx_texture()`
 * @return texture or NULL when index is -1
 */
const pic_t *gfx_tex(int index);

/**
 * @brief Get the other state of a switch texture
 *
 * Switches pair SW1xxx with SW2xxx, plus any pairs in Boom SWITCHES lumps.
 *
 * @param index texture index
 * @return texture index of the other state, or -1 if it is not a switch
 */
int gfx_switch(int index);

/**
 * @brief Get a flat by lump index, following animation
 *
 * @param lump flat lump index
 * @return 64x64 flat or NULL when lump is -1
 */
const uint8_t *gfx_flat(int lump);

/**
 * @brief Name of a flat lump, following animation
 *
 * @param lump flat lump index
 * @return 8-character name, or an empty string when lump is -1
 */
const char *gfx_flat_name(int lump);

/**
 * @brief Decode (and cache) a patch lump
 *
 * @param lump lump index
 * @return picture or NULL when lump is -1
 */
const pic_t *gfx_patch(int lump);

/**
 * @brief Decode (and cache) a patch by lump name
 *
 * @param name lump name
 * @return picture or NULL if missing
 */
const pic_t *gfx_patch_named(const char *name);

/**
 * @brief Find the sprite lump for a frame seen from a rotation (cached)
 *
 * @param sprite 4-character sprite name (for example TROO)
 * @param frame frame letter ('A'..), either case
 * @param rot rotation 1..8 (1 = facing the viewer)
 * @param flip receives true when the lump must be mirrored
 * @return lump index or -1
 */
int gfx_sprite(const char *sprite, char frame, int rot, bool *flip);
```

**Listing 4.5 - `src/gfx.h` lines 142-146**

```c
#ifdef __cplusplus
}
#endif

#endif // GFX_H
```

## Line by line

### The license header (lines 1-28)

```c
/**
 * @file gfx.h
```

Line 1 opens a comment with `/**`. To the C compiler `/*` starts a comment and `*/`
ends it; everything between is thrown away before the program is translated
`[C11 6.4.9]`. The second `*` means nothing to C, but it tells **Doxygen** (the
documentation tool the project style follows, preamble 23) that this comment is
documentation. Line 2, `@file gfx.h`, is a Doxygen command naming the file the block
describes. The leading ` * ` on each line is decoration that keeps the block lined up.

```c
 * @brief Header for palette, texture, flat and sprite graphics API
 * @author Kevin Thomas
 * @date 2026
```

`@brief` is the one-line summary of the file: it is the graphics API for the
palette, wall textures, flats and sprites. API means "application programming
interface": the set of functions other code may call. `@author` and `@date` record
who wrote it and when.

```c
 *
 * MIT License
 *
```

Lines 6-8: an empty decorated line, the name of the license, another empty line.
The MIT License is a short permissive license: anyone may use, copy and change the
code as long as the notice stays with it. Every kDOOM source file carries it.

```c
 * Copyright (c) 2026 Kevin Thomas
 *
```

Line 9 states who owns the copyright and from which year. Line 10 is a spacer.

```c
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
```

Lines 11-13 begin the grant: anyone who gets a copy may deal in it freely. Note the
straight quotes `"Software"`; the whole book and code are plain ASCII.

```c
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
```

Lines 14-16 list what "deal in" includes (use, copy, change, merge, publish,
distribute, sublicense, sell) and announce that one condition follows.

```c
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
```

Lines 17-19: the single condition. Keep this notice in every copy.

```c
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
```

Lines 20-22 start the disclaimer: the author promises nothing about the code.

```c
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
```

Lines 23-25 continue it: no promise that it is fit for any purpose, and the authors
are not liable for any damage.

```c
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

Lines 26-27 finish the sentence and line 28, ` */`, closes the comment. From here on
the compiler sees real code.

### The include guard and includes (lines 29-38)

```c

#ifndef GFX_H
```

Line 29 is blank; blank lines between top-level items make the file easier to read
and mean nothing to the compiler. Line 30 starts an **include guard**. `#ifndef NAME`
is a preprocessor directive: "keep the following lines only if the macro `NAME` is
not defined" `[C11 6.10.1]`. The **preprocessor** is the first stage of the
compiler; it handles every line starting with `#` before C itself is parsed.

```c
#define GFX_H

```

Line 31 defines the macro `GFX_H` (with an empty replacement) `[C11 6.10.3]`. The
first time a `.c` file includes `gfx.h`, `GFX_H` is not defined, so the lines up to
the matching `#endif` on line 138 are kept and `GFX_H` becomes defined. If the same
`.c` file includes `gfx.h` a second time (directly, or through another header), the
`#ifndef` fails and the whole body is skipped. Without the guard, `pic_t` would be
defined twice and the compiler would stop with an error. Line 32 is blank.

```c
#include <stdbool.h>
#include <stdint.h>
```

`#include <name>` replaces the line with the contents of a standard header
`[C11 6.10.2]`. `<stdbool.h>` defines `bool`, `true` and `false` `[C11 7.18]`; this
header needs `bool` for `gfx_init` and the `flip` parameter. `<stdint.h>` defines
exact-width integer types such as `uint8_t`, an unsigned integer of exactly 8 bits
(one byte, 0 to 255) `[C11 7.20]`. Palette indices are bytes, so `uint8_t` is the
natural type. A header must include what it uses, so any `.c` file can include
`gfx.h` first without preparing anything.

```c

#ifdef __cplusplus
extern "C" {
```

Line 35 is blank. Lines 36-37 matter only if a C++ compiler reads this header. A C
compiler never defines the macro `__cplusplus` `[C11 6.10.8p3]`, so for C these two
lines vanish. A C++ compiler does define it, and then `extern "C" {` tells it to use
C naming for the functions declared inside, so C++ code could link with the C object
files. kDOOM is pure C; the block is a habit every kDOOM header shares.

```c
#endif
```

Line 38 ends the `#ifdef` of line 36 `[C11 6.10.1]`.

### The picture type and the colour tables (lines 39-56)

```c

/**
 * @brief Decoded picture (wall texture or patch), stored column-major
```

Line 39 is blank. Lines 40-42 are the Doxygen comment for the type that follows: a
decoded picture, either a whole wall texture or one patch, stored column by column.

```c
 */
typedef struct {
```

Line 42 closes the comment. Line 43 starts a **structure**: a record that groups
several named values, its **members**, in one object `[C11 6.7.2.1]`. The structure
has no tag name of its own; the `typedef` keyword in front makes the name that
follows the closing brace (`pic_t`) an alias for the whole type `[C11 6.7.8]`. The
`_t` suffix is the project's naming rule for types.

```c
  char name[9]; // Texture name (empty for patches).
```

`name` is an array of 9 `char`: up to 8 letters of a lump-style name plus the NUL
byte (value 0) that ends a C string. The `//` comment explains the member, as the
style requires for every field. For a wall texture this is its name, for example
`AASTINKY`; patches are looked up by lump, not by name, so they leave it empty
(all zero bytes, because `gfx.c` allocates patches with `calloc`, chapter 5).

```c
  int w, h;     // Size in pixels.
```

Two `int` members declared in one line: width `w` (number of columns) and height `h`
(number of rows). `AASTINKY` has `w = 24`, `h = 72`.

```c
  int ox, oy;   // Patch left and top offsets.
```

The patch offsets. A patch header stores how far the picture's origin is from its
left and top edge (`leftoffset` and `topoffset` in `patch_t`
`[DOOM r_defs.h:360]`). For a sprite they say where the feet and centre are; for
the status bar they position the picture. Wall textures do not use them.

```c
  uint8_t *px;  // Palette indices, px[x * h + y].
```

`px` is a **pointer** to the first of `w * h` bytes on the heap (preamble 12). Each
byte is a palette index. The comment gives the address rule: column-major,
`px[x * h + y]`.

```c
  uint8_t *op;  // Opacity, 1 where a patch post covered the pixel.
} pic_t;
```

`op` points to a second grid of `w * h` bytes in the same order: 1 where the picture
has a pixel, 0 where it has a hole. A "post" is one vertical run of pixels in a patch
column (chapter 5). Line 49 closes the structure and names the type `pic_t`.

```c

// PLAYPAL: 14 palettes of 256 RGB triplets (0 normal, 1-8 red, 9-12 gold,
// 13 green).
```

Line 50 is blank. Lines 51-52 are a two-line comment on the next declaration. It
repeats the facts verified above: 14 palettes, each 256 triplets of red, green, blue;
number 0 normal, 1-8 red, 9-12 gold, 13 green.

```c
extern const uint8_t *g_playpal;
```

This **declares** a global variable without creating it. `extern` says: an object
with this name exists somewhere in the program, and this file may use it
`[C11 6.2.2p4]`. The object itself is defined once, in `gfx.c` (line 70, chapter 5).
Every file that includes `gfx.h` can then read `g_playpal`. The `g_` prefix marks a
global in kDOOM.

Read the type from right to left: `g_playpal` is a pointer (`*`) to `uint8_t` values
that are `const`. `const` here protects the bytes it points to: code using this
pointer may read the palette but not write it `[C11 6.7.3]`. The pointer will point
straight into the WAD buffer, so the palette is never copied.

```c
// COLORMAP: 34 tables of 256 palette remaps (0 bright .. 31 dark).
extern const uint8_t *g_colormap;
```

The same for the light tables: a pointer to the 34 * 256 bytes of `COLORMAP`
(line 56 after it is blank).
`g_colormap[level * 256 + index]` is the palette index to draw for colour `index` at
light table `level`. The renderer uses exactly that expression
(`g_colormap + ... * 256`, chapter 27).

### The functions (lines 57-133)

Each function below is a **prototype**: the return type, the name and the parameter
types, followed by `;` instead of a body `[C11 6.7.6.3]`. A prototype lets other files
call the function; the body lives in `gfx.c`. The project style puts the Doxygen
comment of a public function here, in the header, and none in the `.c` file.

```c
/**
 * @brief Load palette, colormaps, wall textures, animations and switches
 *
```

Lines 57-59 open the comment for `gfx_init` and say what it does: find the palette
and colormap, register every wall texture, and build the animation and switch
tables.

```c
 * Call once after every WAD has been added with `wad_add()`.
 *
 * @return true on success, false if PLAYPAL, COLORMAP or PNAMES is missing
```

Line 60 is the rule for callers: call it once, after the last `wad_add`. The reason
is that `gfx` sizes its tables by the number of lumps and textures loaded at that
moment. Line 62 documents the result: `false` if any of the three required lumps is
missing.

```c
 */
bool gfx_init(void);

```

`bool gfx_init(void);` declares a function with no parameters (`void` in the
parentheses means exactly "no parameters" `[C11 6.7.6.3p10]`) that returns `bool`.
`main.c` calls it after loading the WADs (chapter 34). Line 65 is blank.

```c
/**
 * @brief Advance animated textures and flats
 *
```

The comment for `gfx_animate`: move every animated texture and flat to the frame it
should show now.

```c
 * @param tic game tick counter
 */
void gfx_animate(int tic);
```

`@param` documents one parameter. `tic` is the number of game ticks since the level
started; Doom runs 35 ticks per second (`#define TICRATE 35` `[DOOM doomdef.h:122]`).
The function returns nothing (`void`). `spec.c` calls it every tick (chapter 23).

```c

/**
 * @brief Look up a wall texture by name
```

Line 72 blank; the comment for `gfx_texture`.

```c
 *
 * @param name texture name, "-" means no texture
 * @return texture index or -1
```

In a map, a side that has no texture in some slot stores the name `-`. No texture is
called `-`, so the lookup fails and returns -1, which everywhere in kDOOM means "no
texture". (The original returns 0 for `-` instead: `if (name[0] == '-')` /
`return 0;` `[DOOM r_data.c:701]` `[DOOM r_data.c:702]`; kDOOM's -1 is clearer
because texture 0 is a real texture.)

```c
 */
int gfx_texture(const char *name);

```

Returns an `int` index. `const char *name` is a pointer to characters the function
promises not to change. `map.c` calls it for every sidedef (chapter 8).

```c
/**
 * @brief Get a wall texture by index, following animation
 *
```

The comment for `gfx_tex`. "Following animation" means: if the texture is part of an
animation, return the frame showing now, not necessarily the one asked for.

```c
 * @param index texture index from `gfx_texture()`
 * @return texture or NULL when index is -1
 */
```

`NULL` is the null pointer constant: a pointer value that points to nothing
`[C11 6.3.2.3p3]`, defined in `<stddef.h>` and other headers `[C11 7.19]`. Callers
test for it to skip missing textures.

```c
const pic_t *gfx_tex(int index);

```

The return type `const pic_t *` is a pointer to a picture the caller may read but not
change. The texture belongs to `gfx`. Line 88 is blank.

```c
/**
 * @brief Get the other state of a switch texture
 *
```

The comment for `gfx_switch`. A switch on a wall has two pictures, off and on.

```c
 * Switches pair SW1xxx with SW2xxx, plus any pairs in Boom SWITCHES lumps.
 *
 * @param index texture index
```

The vanilla switch textures are named in pairs, `SW1...` and `SW2...`, for example
`{"SW1BRCOM", "SW2BRCOM", 1},` `[DOOM p_switch.c:51]`. **Boom** is an enhanced Doom
source port from 1998 whose extensions most later ports and map editors support; it
added a `SWITCHES` lump so a WAD can define more pairs. Chapter 6 reads it.

```c
 * @return texture index of the other state, or -1 if it is not a switch
 */
int gfx_switch(int index);
```

Give it the off texture and it returns the on texture, and the other way round. The
trigger code in `spec.c` swaps the texture on the wall with it (chapter 24).

```c

/**
 * @brief Get a flat by lump index, following animation
```

Line 98 blank; the comment for `gfx_flat`. Flats are identified by their lump index,
the number `wad_find` returns.

```c
 *
 * @param lump flat lump index
 * @return 64x64 flat or NULL when lump is -1
```

The result is a pointer to the 4096 raw bytes of the flat (64 * 64 palette indices).

```c
 */
const uint8_t *gfx_flat(int lump);

```

The pointer is `const` because it points into the WAD buffer. The renderer calls it
for every floor and ceiling it draws (chapter 29).

```c
/**
 * @brief Decode (and cache) a patch lump
 *
```

The comment for `gfx_patch`. "Cache" means: decode the lump the first time it is
asked for, keep the result, and return the kept copy every later time.

```c
 * @param lump lump index
 * @return picture or NULL when lump is -1
 */
const pic_t *gfx_patch(int lump);
```

Sprites and status bar pictures are patches; the renderer and HUD ask for them by
lump index.

```c

/**
 * @brief Decode (and cache) a patch by lump name
```

Line 114 blank; the comment for `gfx_patch_named`, the same by name.

```c
 *
 * @param name lump name
 * @return picture or NULL if missing
```

If no lump has that name the result is `NULL`.

```c
 */
const pic_t *gfx_patch_named(const char *name);

```

The status bar uses it for pictures such as digits (chapter 32). Line 122 is blank.

```c
/**
 * @brief Find the sprite lump for a frame seen from a rotation (cached)
 *
```

The comment for `gfx_sprite`. A sprite lump name has four letters for the thing, one
letter for the animation frame and one digit for the angle it is seen from; a second
letter and digit may follow for a mirrored angle `[DOOM r_things.c:171]` to
`[DOOM r_things.c:175]`. Chapter 6 decodes this.

```c
 * @param sprite 4-character sprite name (for example TROO)
 * @param frame frame letter ('A'..), either case
```

`TROO` is the imp. `frame` is a single `char` such as `'A'`; lower case is accepted
because `gfx.c` converts it to upper case.

```c
 * @param rot rotation 1..8 (1 = facing the viewer)
 * @param flip receives true when the lump must be mirrored
```

Rotation 1 shows the front of the thing; 2 to 8 go round it in 45 degree steps.
`flip` is an **output parameter**: the caller passes the address of its own `bool`
and the function writes the answer there (preamble 10).

```c
 * @return lump index or -1
 */
int gfx_sprite(const char *sprite, char frame, int rot, bool *flip);
```

The return value is a lump index that can be passed to `gfx_patch`. Line 133, after
the prototype, is blank. The renderer
does exactly that: `return gfx_patch(gfx_sprite(mo->spr, mo->letter, rot, flip));`
in `render.c` (chapter 30).

### The end of the header (lines 134-138)

```c
#ifdef __cplusplus
}
```

Lines 134-135 close the `extern "C" {` block of line 37, again only for a C++
compiler.

```c
#endif

#endif // GFX_H
```

Line 136 ends that `#ifdef` and line 137 is blank. Line 138 ends the include guard opened on line 30. The
comment `// GFX_H` after it is only a reminder of which `#if` it closes.

## How it fits

- `gfx.h` includes nothing from kDOOM, only two standard headers. It does not even
  need `wad.h`: lump indices are plain `int`s.
- `gfx.c` (chapters 5 and 6) implements every function and defines `g_playpal` and
  `g_colormap`. It uses `wad.c` for everything it reads.
- `map.c` calls `gfx_texture` while loading sidedefs (chapter 8).
- `main.c` calls `gfx_init` once and uses `g_playpal` to convert the 320x200 frame to
  colours (chapter 34).
- `render.c` calls `gfx_tex`, `gfx_flat`, `gfx_patch`, `gfx_sprite` and reads
  `g_colormap` (chapters 27 to 30).
- `spec.c` calls `gfx_animate` every tick and `gfx_switch` when a switch is used
  (chapters 23 and 24).
- `hud.c` calls `gfx_patch_named` and `gfx_sprite` for the status bar and weapon
  (chapter 32).

## Checkpoint

You can now:

- explain why a Doom pixel is one byte and how a palette turns it into a colour;
- say what the 14 palettes of `PLAYPAL` and the 34 tables of `COLORMAP` are for;
- compute the address of pixel (x, y) in a column-major picture;
- read a header: include guard, `extern` globals, prototypes and Doxygen comments;
- list the nine `gfx` functions and say who calls each one.

## Exercises

1. Write a one-line Python (or C) program that prints bytes 528, 529 and 530 of the
   `PLAYPAL` lump. Which colour is palette index 176?
2. A picture is 64 wide and 128 high. Where in `px` is the pixel at column 10, row 3?
   Where would it be in a row-major image of the same size?
3. Which palette number would the game use for the fourth gold "bonus" tint, and at
   what byte offset inside `PLAYPAL` does that palette start?
4. Remove the include guard from a copy of `gfx.h` and include the copy twice in a
   small test file. What does the compiler say, and why?
5. Why is `g_playpal` declared `extern` in the header and not defined there?
6. `gfx_texture("-")` returns -1 in kDOOM. What does the original
   `R_CheckTextureNumForName` return, and why can that be a problem?

## Answers

1. In Python: `d=open('wad/doom1.wad','rb').read()`, find the `PLAYPAL` offset from
   the directory (it is lump 0), then print `d[off+528:off+531].hex()`. It prints
   `ff0000`: palette index 176 is pure red.
2. Column-major: `10 * 128 + 3 = 1283`. Row-major: `3 * 64 + 10 = 202`.
3. The gold tints start at 9 (`STARTBONUSPALS`) and there are 4, so the fourth is
   palette 12. It starts at byte `12 * 768 = 9216` of the lump.
4. GCC 16 prints `error: conflicting types for 'pic_t'; have 'struct <anonymous>'`
   and then the same error for `gfx_tex` and `gfx_patch`. Without the guard the
   second inclusion repeats the `typedef`. Every `struct { ... }` without a tag is a
   new, different type, so the second `pic_t` names a different type from the
   first, and the prototypes that return `const pic_t *` no longer agree either.
5. A definition creates the object. If `gfx.h` defined it, every `.c` file that
   includes `gfx.h` would create its own `g_playpal`, and the linker would find
   several definitions. `extern` only declares it; `gfx.c` defines it once.
6. It returns 0 `[DOOM r_data.c:701]` `[DOOM r_data.c:702]`. Index 0 is a real
   texture (`AASTINKY` in `doom1.wad`), so the caller cannot tell "no texture" from
   "texture 0" by the number alone; Doom relies on other code never drawing it.
   kDOOM's -1 cannot be confused with a real texture.

> **Next:** [Chapter 5 - Patches and Textures](chapter-05-patches-and-textures.md)
