# Chapter 31 - The Automap

> **Before you start:** [Chapter 30 - Sprites and Masked Walls](chapter-30-sprites-and-masked-walls.md)
>
> **Goal:** draw a top-down map of every wall the player has seen, in Doom's colours, with a white arrow for the player, into the same 8-bit framebuffer the 3D view uses.
>
> **Files:** `src/automap.h` lines 1-57, `src/automap.c` lines 1-157

## What you'll build

Press **Tab** in kDOOM and the 3D view is replaced by a flat map seen from above. The
player is a white arrow in the middle of the view, pointing the way they face. Walls
appear as coloured lines:

| Colour | Palette index | Meaning |
|--------|---------------|---------|
| red | 176 | a one-sided wall (solid), or a line flagged secret |
| brown | 64 | a two-sided line where the floor height changes (a step) |
| yellow | 231 | a two-sided line where only the ceiling height changes |
| gray | 99 | a wall not seen yet, shown only after picking up the computer area map |
| white | 209 | the player arrow |

The map follows the player: the player always stays in the centre, and the world
slides underneath. The `-` and `=` keys zoom out and in (that part is in `main.c`,
Chapter 34).

The whole module is two files. `automap.h` declares one function, `automap_draw`.
`automap.c` is 140 lines: five colour constants, two file-scope variables and six
small functions.

## New idea: drawing lines into a framebuffer

Up to now every pixel kDOOM drew came from a picture: a wall texture, a flat, a
sprite. The automap is the first place where kDOOM draws pure geometry: straight lines
between two points. There is no picture to copy from, only a colour.

A **framebuffer** (Chapter 26) is an array of bytes, one per pixel, row after row.
kDOOM's framebuffer is 320 pixels wide (`SCREEN_W`) and 200 tall (`SCREEN_H`); the
3D view uses the top 168 rows (`VIEW_H`) and the status bar the bottom 32. Each byte is
a **palette index**: a number 0..255 that chooses one of the 256 colours in the
`PLAYPAL` lump. To "draw a red pixel" at column `x`, row `y`, you store 176 in
`fb[y * 320 + x]`.

To draw a **line** from `(x0, y0)` to `(x1, y1)` you need to decide which pixels lie
on it. kDOOM uses the simplest correct method, sometimes called a *DDA* (digital
differential analyzer):

1. Measure how far the line goes in x and in y. The larger of the two, in pixels, is
   how many steps you need so that no pixel is skipped.
2. Walk from the start to the end in that many equal steps. At each step compute the
   point and set the pixel under it.

Worked example: a line from `(10, 20)` to `(14, 22)`. `dx = 4`, `dy = 2`. The larger
is 4, plus 1 makes `n = 5`. For `i = 0..5` the points are
`x = 10 + 4*i/5` and `y = 20 + 2*i/5`:

| i | x (exact) | y (exact) | pixel |
|---|-----------|-----------|-------|
| 0 | 10.0 | 20.0 | (10, 20) |
| 1 | 10.8 | 20.4 | (10, 20) |
| 2 | 11.6 | 20.8 | (11, 20) |
| 3 | 12.4 | 21.2 | (12, 21) |
| 4 | 13.2 | 21.6 | (13, 21) |
| 5 | 14.0 | 22.0 | (14, 22) |

The conversion to `int` drops the fraction (it truncates toward zero [C11 6.3.1.4]),
so 10.8 becomes 10. Some pixels are set twice, which is harmless. Every column from 10
to 14 gets at least one pixel, so the line has no gaps.

The original Doom draws its automap lines with Bresenham's algorithm, which uses only
integers [DOOM am_map.c:975-1049]. Its comment calls it "Classic Bresenham". kDOOM
works in `float` everywhere, so the floating-point walk above is shorter and just as
gap-free.

## How the original automap works

Doom's automap lives in `am_map.c`. kDOOM keeps its colours and its rules and drops
most of its features (panning, marks, the grid, the cheat that shows everything).

### The colours

Doom defines colour bases as palette indices [DOOM am_map.c:52-65]:

```c
#define REDS		(256-5*16)
...
#define GRAYS		(6*16)
#define GRAYSRANGE	16
#define BROWNS		(4*16)
...
#define YELLOWS		(256-32+7)
...
#define WHITE		(256-47)
```

Work them out: `REDS = 256 - 80 = 176`, `BROWNS = 64`, `YELLOWS = 256 - 32 + 7 = 231`,
`WHITE = 256 - 47 = 209`, `GRAYS = 96`. Doom draws the computer-map walls with
`GRAYS+3`, which is 99 [DOOM am_map.c:1162]. These are exactly the five numbers kDOOM
uses. Doom adds `lightlev` to most colours for a "funky strobing effect"
[DOOM am_map.c:233], but `lightlev` is set to 0 when the map starts
[DOOM am_map.c:468], so the plain base colours are what a player normally sees.

Here are the real RGB values of those indices in palette 0 of `doom1.wad`'s `PLAYPAL`
(read from the file):

| Index | R, G, B | Looks |
|-------|---------|-------|
| 0 | 0, 0, 0 | black background |
| 64 | 191, 123, 75 | brown |
| 99 | 111, 111, 111 | gray |
| 176 | 255, 0, 0 | red |
| 209 | 255, 235, 219 | near white |
| 231 | 255, 255, 0 | yellow |

### Which lines are drawn

Doom's `AM_drawWalls` loops over every linedef [DOOM am_map.c:1117-1165]:

```c
	if (cheating || (lines[i].flags & ML_MAPPED))
	{
	    if ((lines[i].flags & LINE_NEVERSEE) && !cheating)
		continue;
	    if (!lines[i].backsector)
	    {
		AM_drawMline(&l, WALLCOLORS+lightlev);
	    }
```

and then, for two-sided lines, red for secret lines, brown (`FDWALLCOLORS`) when the
floor heights differ, yellow (`CDWALLCOLORS`) when the ceiling heights differ
[DOOM am_map.c:1142-1154]. A line that is not yet mapped is drawn in `GRAYS+3` only
when the player has the computer map power-up (`pw_allmap`) and the line is not
`LINE_NEVERSEE` [DOOM am_map.c:1160-1162]. `LINE_NEVERSEE` is another name for
`ML_DONTDRAW` [DOOM am_map.c:126].

Three linedef flags matter here, all from the map's `LINEDEFS` lump
[DOOM doomdata.h:126-135]:

| Flag | Value | Meaning |
|------|-------|---------|
| `ML_SECRET` | 32 | "don't map as two sided: IT'S A SECRET!" - shown as a solid red wall |
| `ML_DONTDRAW` | 128 | never shown on the automap |
| `ML_MAPPED` | 256 | already seen, start the map with it drawn |

Doom marks a line as seen inside the wall renderer: `linedef->flags |= ML_MAPPED;`
[DOOM r_segs.c:398]. kDOOM does the same thing in its renderer: when a wall segment is
set up for drawing, `s->line->mapped = true;` [kDOOM src/render.c:1968] (Chapter 28).
The map loader starts `mapped` from the `ML_MAPPED` bit in the lump
[kDOOM src/map.c:119] (Chapter 8). So "seen" means "the 3D renderer drew part of this
wall at least once".

### Map space to screen space

The map uses **map units** with y pointing **up** (north). The screen uses pixels with
y pointing **down**. Doom converts with two macros [DOOM am_map.c:122-123]:

```c
#define CXMTOF(x)  (f_x + MTOF((x)-m_x))
#define CYMTOF(y)  (f_y + (f_h - MTOF((y)-m_y)))
```

`MTOF` multiplies by the scale (screen pixels per map unit). The `f_h - ...` flips y.
kDOOM does the same with the player at the centre:

```
screen_x = 160 + (map_x - player_x) * scale
screen_y =  84 - (map_y - player_y) * scale
```

160 is `SCREEN_W / 2` and 84 is `VIEW_H / 2`. The minus sign is the flip.

Doom's starting scale is `INITSCALEMTOF (.2*FRACUNIT)`, that is 0.2 pixels per map
unit [DOOM am_map.c:107]. kDOOM starts at 0.2 too (`map_scale` in `main.c`). Doom zooms
by `M_ZOOMIN` = 1.02 per tick while `=` is held [DOOM am_map.c:113, 661-662]. At 35
ticks per second that is `1.02^35`, about 2.0 per second. kDOOM's zoom doubles the
scale every second the key is held (Chapter 34), which matches.

### The player arrow

Doom's arrow is a set of line segments in map units, "A line drawing of the player
pointing right" [DOOM am_map.c:155-170], rotated by the player's angle with
`AM_rotate` [DOOM am_map.c:1172-1189]:

```c
    tmpx =
	FixedMul(*x,finecosine[a>>ANGLETOFINESHIFT])
	- FixedMul(*y,finesine[a>>ANGLETOFINESHIFT]);
    
    *y   =
	FixedMul(*x,finesine[a>>ANGLETOFINESHIFT])
	+ FixedMul(*y,finecosine[a>>ANGLETOFINESHIFT]);
```

That is the standard 2D rotation from Preamble 21:

```
x' = x * cos(a) - y * sin(a)
y' = x * sin(a) + y * cos(a)
```

kDOOM's arrow has three strokes (a shaft and two head lines) in screen pixels, so it
stays 16 pixels long at every zoom. Doom's has seven strokes in map units, so it
shrinks and grows with the zoom.

## The code

The header:

`src/automap.h` lines 1-57:

```c
/**
 * @file automap.h
 * @brief Header for the automap (Tab), including the computer area map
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

#ifndef AUTOMAP_H
#define AUTOMAP_H

#include "render.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Draw the automap over the 3D view area, centered on the camera
 *
 * Walls the player has seen are drawn in red (one-sided and secret), brown
 * (floor step) and yellow (ceiling step). With the computer area map, walls
 * not yet seen are drawn in gray.
 *
 * @param fb g_fb_w * g_fb_h framebuffer (rows 0..g_view_h-1 drawn)
 * @param cam camera (position and facing of the player arrow)
 * @param scale logical pixels per map unit (scaled to the render target)
 */
void automap_draw(uint32_t *fb, const camera_t *cam, float scale);

#ifdef __cplusplus
}
#endif

#endif // AUTOMAP_H
```

The implementation, in five parts. First the file header, includes, colours and
file-scope variables:

`src/automap.c` lines 1-51:

```c
/**
 * @file automap.c
 * @brief Implementation of the automap (Tab), including the computer area map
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

#include "automap.h"
#include "map.h"
#include "player.h"
#include <math.h>
#include <string.h>

// Palette index of one-sided and secret walls.
#define RED 176
// Palette index of walls between different floor heights.
#define BROWN 64
// Palette index of walls between different ceiling heights.
#define YELLOW 231
// Palette index of walls revealed by the computer area map.
#define GRAY 99
// Palette index of the player arrow.
#define WHITE 209

// Destination framebuffer.
static uint32_t *fb;
// Player arrow in pixels, pointing east: x1, y1, x2, y2 per stroke.
static const float arrow[3][4] = {{-8, 0, 8, 0}, {8, 0, 3, 4}, {8, 0, 3, -4}};
```

Plotting a pixel and drawing a line:

`src/automap.c` lines 52-91:

```c
/**
 * @brief Set a pixel if it lies inside the view area
 *
 * @param x screen column
 * @param y screen row
 * @param c palette index
 */
static void put(int x, int y, int c) {
  if (x >= 0 && y >= 0 && x < g_fb_w && y < g_view_h)
    fb[y * g_fb_w + x] = render_color((uint8_t)c) & 0x00FFFFFFu;
}

/**
 * @brief Line thickness in render pixels for one logical automap pixel
 *
 * @return thickness (at least 1)
 */
static int line_thick(void) {
  int t = (int)lroundf(g_fb_h / (float)SCREEN_H);
  return t < 1 ? 1 : t;
}

/**
 * @brief Draw a straight line in screen space
 *
 * @param x0 start x
 * @param y0 start y
 * @param x1 end x
 * @param y1 end y
 * @param c palette index
 */
static void line(float x0, float y0, float x1, float y1, int c) {
  int n = (int)fmaxf(fabsf(x1 - x0), fabsf(y1 - y0)) + 1, t = line_thick();
  for (int i = 0; i <= n; ++i) {
    int x = (int)(x0 + (x1 - x0) * i / n), y = (int)(y0 + (y1 - y0) * i / n);
    for (int j = 0; j < t; ++j)
      for (int k = 0; k < t; ++k)
        put(x + k - t / 2, y + j - t / 2, c);
  }
}
```

Choosing a line's colour:

`src/automap.c` lines 92-117:

```c

/**
 * @brief Automap color of a two-sided linedef from its height steps
 *
 * @param l linedef with a back sector
 * @return BROWN for a floor step, YELLOW for a ceiling step, -1 for none
 */
static int step_color(const line_t *l) {
  if (l->back->floor != l->front->floor)
    return BROWN;
  return l->back->ceil != l->front->ceil ? YELLOW : -1;
}

/**
 * @brief Automap color of a linedef
 *
 * @param l linedef
 * @return palette index, or -1 to leave it out
 */
static int line_color(const line_t *l) {
  if ((l->flags & ML_DONTDRAW) || (!l->mapped && !g_player.allmap))
    return -1;
  if (!l->mapped)
    return GRAY;
  return !l->back || (l->flags & ML_SECRET) ? RED : step_color(l);
}
```

Drawing one linedef and one stroke of the arrow:

`src/automap.c` lines 118-148:

```c
/**
 * @brief Draw one linedef
 *
 * @param cam camera
 * @param s screen pixels per map unit
 * @param l linedef
 */
static void map_line(const camera_t *cam, float s, const line_t *l) {
  int c = line_color(l);
  float cx = g_fb_w / 2.0f, cy = g_view_h / 2.0f;
  float sx = s * g_fb_w / SCREEN_W, sy = s * g_fb_h / SCREEN_H;
  if (c >= 0)
    line(cx + (l->v1->x - cam->x) * sx, cy - (l->v1->y - cam->y) * sy,
         cx + (l->v2->x - cam->x) * sx, cy - (l->v2->y - cam->y) * sy, c);
}

/**
 * @brief Draw one stroke of the player arrow, rotated to the facing
 *
 * @param a stroke: x1, y1, x2, y2 in pixels
 * @param co cosine of the facing
 * @param si sine of the facing
 */
static void stroke(const float a[4], float co, float si) {
  float cx = g_fb_w / 2.0f, cy = g_view_h / 2.0f;
  float sx = g_fb_w / (float)SCREEN_W, sy = g_fb_h / (float)SCREEN_H;
  line(cx + (a[0] * co - a[1] * si) * sx, cy - (a[0] * si + a[1] * co) * sy,
       cx + (a[2] * co - a[3] * si) * sx,
       cy - (a[2] * si + a[3] * co) * sy, WHITE);
}
```

The public function:

`src/automap.c` lines 149-157:

```c
void automap_draw(uint32_t *out, const camera_t *cam, float scale) {
  fb = out;
  memset(out, 0, (size_t)g_fb_w * (size_t)g_view_h * sizeof(uint32_t));
  for (int i = 0; i < g_map.num_lines; ++i)
    map_line(cam, scale, &g_map.lines[i]);
  for (int i = 0; i < 3; ++i)
    stroke(arrow[i], cosf(cam->angle), sinf(cam->angle));
}
```

## Line by line

### automap.h: the license header (lines 1-28)

```c
/**
 * @file automap.h
 * @brief Header for the automap (Tab), including the computer area map
 * @author Kevin Thomas
 * @date 2026
 *
```

`/**` opens a comment. Any text from `/*` to the next `*/` is a comment and the
compiler ignores it [C11 6.4.9]. The second `*` makes it a *Doxygen* comment: the
Doxygen tool reads such blocks to produce documentation. `@file` names the file,
`@brief` gives a one-line summary, `@author` and `@date` say who wrote it and when.
Every kDOOM file starts this way (Preamble 23).

```c
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

The MIT License heading and the copyright line. The ` *` at the start of each line is
only decoration inside the comment.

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
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

The full text of the MIT License: anyone may use, copy, change and sell the code as
long as this notice stays with it, and the software comes with no warranty. Line 28
`*/` ends the comment.

```c

```

A blank line separating the comment from the code.

### automap.h: the include guard (lines 30-31 and 57)

```c
#ifndef AUTOMAP_H
#define AUTOMAP_H
```

An *include guard*. `#ifndef AUTOMAP_H` means "compile what follows only if the macro
`AUTOMAP_H` is not defined yet" [C11 6.10.1]. The next line defines it
[C11 6.10.3]. The first time a `.c` file includes `automap.h`, the macro is undefined,
so the contents are read and the macro becomes defined. If the header is included a
second time in the same `.c` file, the `#ifndef` is false and everything up to the
matching `#endif` on line 57 is skipped. That prevents duplicate declarations.

```c

```

Blank.

### automap.h: includes (lines 33-35)

```c
#include "render.h"
#include <stdint.h>
```

`#include "render.h"` pastes the renderer's header here [C11 6.10.2]. The automap
needs three things from it: `SCREEN_W` (320), `VIEW_H` (168) and the type
`camera_t`, the struct that holds the eye position `x, y, z` and the view `angle`
(Chapter 26). The quotes mean "look in the project folder first".

`#include <stdint.h>` brings in the exact-width integer types, here `uint8_t`, an
unsigned 8-bit integer [C11 7.20.1.1]. The angle brackets mean "a system header".
`render.h` happens to include it already, but a header should include what it uses
itself.

```c

```

Blank.

### automap.h: C++ guard (lines 36-38 and 53-55)

```c
#ifdef __cplusplus
extern "C" {
#endif
```

`__cplusplus` is defined only by C++ compilers. If this header is ever included from
C++ code, `extern "C" {` tells the C++ compiler that the functions inside use C names
and calling rules, so the linker can find the C function. A C compiler skips these
three lines because `__cplusplus` is not defined. The closing brace is on line 54:

```c
#ifdef __cplusplus
}
#endif
```

`#endif` on line 55 closes the `#ifdef` of line 53.

```c

```

Blank.

### automap.h: automap_draw (lines 40-51)

```c
/**
 * @brief Draw the automap over the 3D view area, centered on the camera
 *
 * Walls the player has seen are drawn in red (one-sided and secret), brown
 * (floor step) and yellow (ceiling step). With the computer area map, walls
 * not yet seen are drawn in gray.
 *
```

The Doxygen block of the only public function. Public functions are documented in the
header (Preamble 23). Line 41 is the summary. Lines 43-45 describe the colour rules you
saw in the table above.

```c
 * @param fb g_fb_w * g_fb_h framebuffer (rows 0..g_view_h-1 drawn)
 * @param cam camera (position and facing of the player arrow)
 * @param scale logical pixels per map unit (scaled to the render target)
 */
```

One `@param` line for each parameter:

- `fb` is a pointer to the 320 * 200 framebuffer. Only rows 0 to 167 are drawn, so the
  status bar rows stay free for `hud_draw` (Chapter 32).
- `cam` is the camera: the map is centred on `cam->x, cam->y` and the arrow points
  along `cam->angle`.
- `scale` is how many screen pixels one map unit covers. At 0.2, a 64-unit wide
  corridor is about 13 pixels wide.

```c
void automap_draw(uint32_t *fb, const camera_t *cam, float scale);
```

The *prototype* (declaration) of the function [C11 6.7.6.3]. It returns nothing
(`void`). `uint8_t *fb` is a pointer the function writes through. `const camera_t *cam`
is a pointer to a camera the function only reads: `const` forbids writing through it
[C11 6.7.3]. `float scale` is passed by value. Because the function is not `static`, it
has external linkage [C11 6.2.2] and `main.c` can call it.

```c

```

Blank.

```c

#endif // AUTOMAP_H
```

Blank, then the `#endif` that closes the include guard of line 30. The comment
`// AUTOMAP_H` says which `#if` it closes.

### automap.c: header and includes (lines 1-35)

```c
/**
 * @file automap.c
 * @brief Implementation of the automap (Tab), including the computer area map
 * @author Kevin Thomas
 * @date 2026
 *
```

The same kind of Doxygen file block as the header, describing this file as the
implementation.

```c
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

The same MIT License text as in `automap.h`.

```c

```

Blank.

```c
#include "automap.h"
```

A `.c` file includes its own header first. If the header forgot an include it needs,
this line fails to compile, so the mistake is found at once. It also brings in
`render.h` (screen sizes, `camera_t`) and `stdint.h`.

```c
#include "map.h"
#include "player.h"
```

`map.h` declares `g_map`, the loaded map with its `lines` array and `num_lines`
count, the `line_t` type, and the flags `ML_SECRET` (32) and `ML_DONTDRAW` (128)
(Chapter 7). `player.h` declares `g_player`, whose `allmap` field says whether the
computer area map was picked up (Chapter 16).

```c
#include <math.h>
#include <string.h>
```

`<math.h>` declares `fmaxf`, `fabsf`, `cosf` and `sinf` [C11 7.12]. `<string.h>`
declares `memset` [C11 7.24.6.1].

```c

```

Blank.

### automap.c: the colours (lines 36-46)

```c
// Palette index of one-sided and secret walls.
#define RED 176
```

`#define RED 176` creates an *object-like macro*: wherever `RED` appears later, the
preprocessor replaces it with `176` before compiling [C11 6.10.3]. 176 is Doom's
`REDS` (256 - 5 * 16). The comment above every macro says what it is for, as the
code style requires.

```c
// Palette index of walls between different floor heights.
#define BROWN 64
```

Brown, 64, Doom's `BROWNS` (4 * 16): floor steps.

```c
// Palette index of walls between different ceiling heights.
#define YELLOW 231
```

Yellow, 231, Doom's `YELLOWS` (256 - 32 + 7): ceiling steps.

```c
// Palette index of walls revealed by the computer area map.
#define GRAY 99
```

Gray, 99, Doom's `GRAYS+3` (6 * 16 + 3): walls revealed by the computer area map but
not seen yet.

```c
// Palette index of the player arrow.
#define WHITE 209
```

White, 209, Doom's `WHITE` (256 - 47): the player arrow.

```c

```

Blank.

### automap.c: file-scope variables (lines 47-51)

```c
// Destination framebuffer.
static uint32_t *fb;
```

A *file-scope* variable: declared outside any function, so it exists for the whole run
of the program. `static` gives it *internal linkage*: it is visible only inside
`automap.c` [C11 6.2.2], so `render.c` can have its own `static uint8_t *fb` without a
clash. Every file-scope object without an initializer starts as zero, which for a
pointer is a null pointer [C11 6.7.9]. `automap_draw` sets it at the start of each
frame so that `put` does not need a framebuffer parameter.

```c
// Player arrow in pixels, pointing east: x1, y1, x2, y2 per stroke.
static const float arrow[3][4] = {{-8, 0, 8, 0}, {8, 0, 3, 4}, {8, 0, 3, -4}};
```

A constant table of three strokes. `float arrow[3][4]` is an array of 3 rows, each an
array of 4 floats. The nested braces initialize row by row [C11 6.7.9]. The integer
constants like `-8` are converted to `float` [C11 6.3.1.4]. `const` makes the table
read-only.

Each row is `x1, y1, x2, y2` in screen pixels, relative to the centre, with the arrow
pointing east (angle 0) and y up:

```
                (3,4)
                  \
 (-8,0) -----------> (8,0)
                  /
                (3,-4)
```

Row 0 is the shaft from `(-8, 0)` to `(8, 0)`. Rows 1 and 2 are the two sides of the
head, from the tip `(8, 0)` back to `(3, 4)` and `(3, -4)`.

```c

```

Blank.

### automap.c: put (lines 52-63)

```c
/**
 * @brief Set a pixel if it lies inside the view area
 *
 * @param x screen column
 * @param y screen row
 * @param c palette index
 */
```

The Doxygen block of a `static` function. Static functions are documented in the `.c`
file because they are not in the header. `put` sets one pixel, but only if it is inside
the view area.

```c
static void put(int x, int y, int c) {
```

`static void put(int x, int y, int c)`: internal linkage, returns nothing, takes the
column, the row and the colour as `int`.

```c
  if (x >= 0 && y >= 0 && x < g_fb_w && y < g_view_h)
```

The *clipping* test. `&&` is logical AND: it is true only when all four comparisons are
true, and it stops at the first false one [C11 6.5.13]. The pixel must have
`0 <= x < 320` and `0 <= y < 168`. Rows 168..199 belong to the status bar, so the
automap never draws there. Without this test a line that goes off screen would write
outside the array, which is undefined behaviour.

```c
 */
```

The pixel store. Row `y` starts at index `y * 320`, so the pixel is at
`y * SCREEN_W + x`. Example: `(10, 20)` is index `20 * 320 + 10 = 6410`. The cast
`(uint8_t)c` converts the `int` colour to one byte; all colours here are 0..255, so the
value is unchanged [C11 6.3.1.3].

```c
}

```

The closing brace of `put`, then a blank line between functions.

### automap.c: line (lines 64-78)

```c
/**
 * @brief Draw a straight line in screen space
 *
 * @param x0 start x
 * @param y0 start y
 * @param x1 end x
 * @param y1 end y
 * @param c palette index
 */
```

The Doxygen block: start point, end point, colour.

```c
static void line(float x0, float y0, float x1, float y1, int c) {
```

The coordinates are `float` because they come from map positions multiplied by a
fractional scale.

```c
  for (int i = 0; i <= n; ++i) {
```

The number of steps. `x1 - x0` and `y1 - y0` are the distances along each axis.
`fabsf` returns the absolute value of a `float` [C11 7.12.7.2], and `fmaxf` returns the
larger of two `float`s [C11 7.12.12.2]. The `(int)` cast truncates [C11 6.3.1.4], and
`+ 1` makes sure even a line shorter than one pixel has `n >= 1`, so the division
below never divides by zero. For a line from `(0, 0)` to `(100.7, 30)`:
`fmaxf(100.7, 30) = 100.7`, `(int)100.7 = 100`, `n = 101`.

```c
  for (int i = 0; i <= n; ++i)
```

A `for` loop [C11 6.8.5.3] from `i = 0` to `i = n` inclusive (`<=`), so both end points
are drawn: `n + 1` points in total. `++i` adds one each time.

```c
        put(x + k - t / 2, y + j - t / 2, c);
```

The point for step `i`. `(x1 - x0) * i` multiplies a `float` by an `int`: the usual
arithmetic conversions turn `i` into `float` first [C11 6.3.1.8], and so does the
division by `n`. At `i = 0` the point is `(x0, y0)`; at `i = n` it is `(x1, y1)`.
Each coordinate is truncated to `int` and handed to `put`, which skips anything
outside the view. Note that truncation goes toward zero: `-0.5` becomes `0`, not `-1`
[C11 6.3.1.4], so a line that leaves the screen on the left or top can light one pixel
in column 0 or row 0 that it only just missed. At 320x200 this is invisible in practice.

```c
}

```

End of `line` and a blank line.

### automap.c: step_color (lines 79-90)

```c
/**
 * @brief Automap color of a two-sided linedef from its height steps
 *
 * @param l linedef with a back sector
 * @return BROWN for a floor step, YELLOW for a ceiling step, -1 for none
 */
```

The colour of a two-sided line that is not secret: brown for a floor step, yellow for a
ceiling step, and -1 for "nothing to show". Doom draws such flat-to-flat lines only
with the cheat on [DOOM am_map.c:1155-1156], so kDOOM leaves them out.

```c
static int step_color(const line_t *l) {
```

Takes a read-only pointer to a `line_t`. The caller guarantees `l->back` is not
`NULL`.

```c
  if (l->back->floor != l->front->floor)
    return BROWN;
```

`l->back` is the sector behind the line and `l->front` the sector in front (Chapter 7).
`->` follows a pointer to a struct member [C11 6.5.2.3]. If the two floor heights
differ, the line is a step you can see on the map: return `BROWN` (64). This check comes
first, like in Doom, so a line where both floor and ceiling change is brown.

```c
  return l->back->ceil != l->front->ceil ? YELLOW : -1;
```

Otherwise compare the ceiling heights. The conditional operator `a ? b : c` evaluates
`a`; if it is true the result is `b`, else `c` [C11 6.5.15]. So a ceiling step returns
`YELLOW` (231) and no step returns -1.

```c
}

```

End of the function and a blank line.

### automap.c: line_color (lines 91-104)

```c
/**
 * @brief Automap color of a linedef
 *
 * @param l linedef
 * @return palette index, or -1 to leave it out
 */
```

The full colour rule for any linedef.

```c
static int line_color(const line_t *l) {
```

Returns an `int` palette index, or -1.

```c
  if ((l->flags & ML_DONTDRAW) || (!l->mapped && !g_player.allmap))
    return -1;
```

Two reasons to leave a line out. `l->flags & ML_DONTDRAW` is a *bitwise AND*
[C11 6.5.10]: it is non-zero only if bit 128 is set in the flags, the "never show this
line" flag. `!l->mapped` is true for a line the player has not seen; `!g_player.allmap`
is true when the computer map has not been picked up. `||` is logical OR
[C11 6.5.14]. So: hidden lines are never drawn, and unseen lines are drawn only with
the computer map.

Example: `flags = 129` (128 + 1, "don't draw" and "blocking"). `129 & 128 = 128`,
non-zero, so the function returns -1.

```c
  if (!l->mapped)
    return GRAY;
```

If we got here and the line is still unmapped, the computer map must be what lets it
through: draw it gray (99).

```c
  return !l->back || (l->flags & ML_SECRET) ? RED : step_color(l);
```

A seen line. `!l->back` is true for a one-sided line (no back sector, the pointer is
`NULL`). `l->flags & ML_SECRET` tests bit 32. Either makes it a red wall, so a secret
door looks like ordinary wall on the map, as Doom intends. Otherwise the step colour
decides. Precedence: `!` and `&` bind tighter than `||`, which binds tighter than
`?:` (Appendix 7), so the line reads `(!l->back || (l->flags & ML_SECRET)) ? RED :
step_color(l)`. Because `||` stops at the first true operand [C11 6.5.14],
`step_color` is only called when `l->back` exists.

```c
}

```

End and blank.

### automap.c: map_line (lines 105-119)

```c
/**
 * @brief Draw one linedef
 *
 * @param cam camera
 * @param s screen pixels per map unit
 * @param l linedef
 */
```

Draw one linedef with camera `cam`, scale `s`.

```c
static void map_line(const camera_t *cam, float s, const line_t *l) {
```

`s` is the scale in screen pixels per map unit.

```c
  int c = line_color(l);
```

Ask for the colour first.

```c
  float sx = s * g_fb_w / SCREEN_W, sy = s * g_fb_h / SCREEN_H;
```

The centre of the view: `320 / 2.0f = 160.0f` and `168 / 2.0f = 84.0f`. Dividing by
`2.0f` (a `float` constant) makes the result a `float` [C11 6.3.1.8].

```c
  if (c >= 0)
    line(cx + (l->v1->x - cam->x) * sx, cy - (l->v1->y - cam->y) * sy,
         cx + (l->v2->x - cam->x) * sx, cy - (l->v2->y - cam->y) * sy, c);
```

If the colour is valid, draw the line between the two vertices `l->v1` and `l->v2`,
converted with the formula from the background section. Worked example with the
camera at `(1056, -3616)` (the Player 1 start of E1M1 in `doom1.wad`, read from its `THINGS` lump), `s = 0.2`, and a vertex at
`(1088, -3680)`:

```
screen_x = 160 + (1088 - 1056) * 0.2 = 160 + 6.4  = 166.4
screen_y =  84 - (-3680 - (-3616)) * 0.2 = 84 - (-12.8) = 96.8
```

The vertex is 32 units east and 64 units south of the player, so it appears a little
right of and below the centre. The minus on the y line is what turns "south" into
"down".

```c
}

```

End and blank.

### automap.c: stroke (lines 120-132)

```c
/**
 * @brief Draw one stroke of the player arrow, rotated to the facing
 *
 * @param a stroke: x1, y1, x2, y2 in pixels
 * @param co cosine of the facing
 * @param si sine of the facing
 */
```

Draw one stroke of the arrow, rotated by an angle given as its cosine `co` and sine
`si`.

```c
static void stroke(const float a[4], float co, float si) {
```

`const float a[4]` looks like an array parameter, but a parameter of array type is
adjusted to a pointer: `a` is really `const float *` [C11 6.7.6.3]. `arrow[i]` is
passed in, a row of 4 floats.

```c
  float sx = s * g_fb_w / SCREEN_W, sy = s * g_fb_h / SCREEN_H;
```

The centre of the view again.

```c
  line(cx + (a[0] * co - a[1] * si) * sx, cy - (a[0] * si + a[1] * co) * sy,
       cx + (a[2] * co - a[3] * si) * sx,
       cy - (a[2] * si + a[3] * co) * sy, WHITE);
```

Rotate both end points with `x' = x*co - y*si`, `y' = x*si + y*co`, add the centre, and
flip y with the minus. `a[0], a[1]` is the start and `a[2], a[3]` the end. The colour is
`WHITE`.

Example: facing north, `angle = pi/2`, `co = 0`, `si = 1`. The shaft `(-8,0)-(8,0)`
becomes start `x = 160 + (-8*0 - 0*1) = 160`, `y = 84 - (-8*1 + 0*0) = 92`; end
`x = 160`, `y = 84 - 8 = 76`. A vertical line from row 92 up to row 76: the arrow
points up the screen, which is north.

```c
}

```

End and blank.

### automap.c: automap_draw (lines 133-140)

```c
void automap_draw(uint32_t *out, const camera_t *cam, float scale) {
```

The public function. Its Doxygen block is in `automap.h`. The parameter is named `out`
here, not `fb` as in the header, because `fb` is already the file-scope variable.
Parameter names in a prototype do not have to match the definition.

```c
  fb = out;
```

Remember the framebuffer for `put`.

```c
  memset(out, 0, (size_t)g_fb_w * (size_t)g_view_h * sizeof(uint32_t));
```

`memset(out, 0, SCREEN_W * VIEW_H)` sets the first `320 * 168 = 53760` bytes to 0
[C11 7.24.6.1]: the whole view area becomes palette index 0, black. That is Doom's
`AM_clearFB(BACKGROUND)` with `BACKGROUND` = `BLACK` = 0 [DOOM am_map.c:68, 833-836].

```c
  for (int i = 0; i < g_map.num_lines; ++i)
    map_line(cam, scale, &g_map.lines[i]);
```

Loop over every linedef in the loaded map and draw it. `&g_map.lines[i]` is the address
of element `i` [C11 6.5.3.2]. E1M1 of `doom1.wad` has 475 linedefs (its `LINEDEFS` lump
is 6650 bytes, 14 bytes each), so the loop runs 475 times per frame.

```c
  for (int i = 0; i < 3; ++i)
    stroke(arrow[i], cosf(cam->angle), sinf(cam->angle));
```

Draw the three strokes of the arrow on top, so it is never hidden by a wall line.
`cosf` and `sinf` take radians [C11 7.12.4.5, 7.12.4.6]; `cam->angle` is in radians
with 0 = east, counter-clockwise (Chapter 26). They are computed again for each stroke;
three calls cost nothing next to the line drawing.

```c
}
```

The end of `automap_draw` and of the file.

## How it fits

```
main.c draw_world()                     each displayed frame
  |  show_map is true (Tab pressed)
  v
automap_draw(fb, &cam, map_scale)
  |-- memset view rows to 0 (black)
  |-- for each g_map.lines[i]: map_line -> line_color -> line -> put
  |-- 3 x stroke -> line -> put
  v
hud_draw(fb, false)                     status bar, no weapon (Chapter 32)
present()                               palette -> RGBA -> window (Chapter 34)
```

- **Called by:** `draw_world` in `main.c`, instead of `render_frame`, when the
  automap is on. The camera passed in is the same interpolated camera the 3D view
  would use, so the map scrolls smoothly (Chapter 34).
- **Reads:** `g_map.lines` with their vertices and sectors (Chapter 8),
  `line_t.mapped`, set by the renderer each time it draws a wall (Chapter 28), and
  `g_player.allmap`, set when the computer area map is picked up (Chapter 19).
- **Writes:** only rows 0..167 of the framebuffer.

Because the 3D renderer is not run while the map is shown, no new walls become
`mapped` during that time. You only "learn" walls by looking at them.

## Checkpoint

You can now:

- convert a map position to an automap screen position, flipping y;
- draw a gap-free line into an 8-bit framebuffer with a floating-point DDA;
- explain where the numbers 176, 64, 231, 99 and 209 come from in `am_map.c`;
- say which linedefs are drawn and in which colour, and why `ML_DONTDRAW` and
  `ML_SECRET` exist;
- rotate a 2D shape with cosine and sine.

## Exercises

1. A line goes from `(5.0, 5.0)` to `(5.0, 9.6)`. What is `n` in `line`, and which
   pixels does it set?
2. A two-sided line has front floor 0, ceiling 128, back floor 0, ceiling 96, flags 0,
   and has been seen. What colour is it? What if the flags are 32?
3. The camera is at `(0, 0)`, the scale is 0.5. Where on the screen is the vertex
   `(-100, 40)`? Is it drawn?
4. Compute the screen end points of the arrow's shaft when the player faces west
   (`angle = pi`).
5. Why is the check `x >= 0 && ...` in `put` needed, when `map_line` could check the
   end points instead?
6. Doom zooms by 1.02 per tick. Show that holding the key for one second (35 ticks)
   about doubles the scale.
7. The player has not picked up the computer map. A one-sided wall with `mapped`
   false and flags 0: what does `line_color` return?

## Answers

1. `dx = 0`, `dy = 4.6`. `fmaxf(0, 4.6) = 4.6`, `(int)4.6 = 4`, `n = 5`. The points
   are `y = 5 + 4.6*i/5` = 5.0, 5.92, 6.84, 7.76, 8.68, 9.6, truncated to 5, 5, 6, 7, 8,
   9. Pixels `(5,5)`, `(5,6)`, `(5,7)`, `(5,8)`, `(5,9)`.
2. Floors are equal, ceilings differ: `YELLOW` (231). With flags 32 (`ML_SECRET`) it is
   `RED` (176), because the secret test comes before `step_color`.
3. `x = 160 + (-100 - 0) * 0.5 = 110`, `y = 84 - (40 - 0) * 0.5 = 64`. Yes, `(110, 64)`
   is inside 320 x 168.
4. `co = -1`, `si = 0` (to within rounding). Start `(-8, 0)`: `x = 160 + 8 = 168`,
   `y = 84 - 0 = 84`. End `(8, 0)`: `x = 160 - 8 = 152`, `y = 84`. The shaft runs from
   column 168 to the tip at column 152: pointing left, west.
5. A line whose end points are both off screen can still cross the view. Checking only
   the end points would either drop such a line or still let its middle pixels be
   written. Checking each pixel is simple and always safe.
6. `1.02^35 = e^(35 * ln 1.02) = e^(35 * 0.0198) = e^0.693 = 2.0`.
7. `l->mapped` is false and `g_player.allmap` is false, so the first `if` returns -1:
   the wall is not drawn.

> **Next:** [Chapter 32 - The Status Bar](chapter-32-the-status-bar.md)
