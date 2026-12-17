# Chapter 32 - The Status Bar

> **Before you start:** [Chapter 31 - The Automap](chapter-31-the-automap.md)
>
> **Goal:** draw the weapon in the player's hands and Doom's status bar (numbers, face, keys, arms), and choose the palette tint and power-up colormap for the frame.
>
> **Files:** `src/hud.h` lines 1-68, `src/hud.c` lines 1-238

## What you'll build

HUD stands for *heads-up display*: everything drawn on top of the 3D view that is not
part of the world. In kDOOM that is:

- the **weapon sprite** in the lower middle of the view, bobbing as you walk, with its
  muzzle flash when it fires;
- the **status bar**, the 320 x 32 strip at the bottom with the ammo, health, arms,
  face, armor, keys and ammo totals;
- the **screen tint**: red when you are hurt or have berserk, gold when you pick
  something up, green with the radiation suit;
- the **power-up colormap**: the inverse gray look of invulnerability and the
  full-bright look of the light amplification visor.

Every picture comes from the IWAD. kDOOM draws nothing of its own; it only places
Doom's patches where Doom places them.

## New idea: a status bar made of patches

A **patch** is Doom's picture format (Chapter 5): a width, a height, a left and top
offset, and columns of palette indices with transparent gaps. The status bar is built
entirely from patches, placed at fixed screen coordinates on the 320x200 screen.

These are the patch lumps kDOOM uses, with their real sizes and offsets read from
`doom1.wad`:

| Lump | Size | Offsets (left, top) | What it is |
|------|------|---------------------|------------|
| `STBAR` | 320 x 32 | 0, 0 | the whole bar background |
| `STARMS` | 40 x 32 | 0, 0 | the "ARMS" panel |
| `STTNUM0`..`STTNUM9` | `STTNUM0` 14 x 16, `STTNUM1` 11 x 16 | `STTNUM1`: -1, 0 | big red digits |
| `STTPRCNT` | 14 x 16 | 0, 0 | big percent sign |
| `STYSNUM0`..`STYSNUM9` | 4 x 6 | 0, 0 | small yellow digits |
| `STGNUM2`..`STGNUM7` | 4 x 6 | 0, 0 | small gray digits (arms not owned) |
| `STKEYS0`..`STKEYS5` | `STKEYS0` 7 x 5 | 0, -1 | key icons (0 blue, 1 yellow, 2 red card) |
| `STFST00`..`STFST42` | 24 x 29 | -5, -2 | the face, 5 pain levels x 3 glances |
| `STFGOD0` | 24 x 29 | -5, -2 | the face with glowing eyes |
| `STFDEAD0` | 24 x 31 | -5, -1 | the dead face |

A patch's offsets move it relative to the point you draw it at. kDOOM's
`render_patch(fb, x, y, p, cm)` puts the patch's top-left corner at
`(x - ox, y - oy)` [kDOOM src/render.c:2547-2663] (Chapter 30). With `STFST00`'s
offsets `-5, -2`, drawing it at `(143, 168)` puts its corner at `(148, 170)`.

### Where Doom puts everything

Doom's `st_stuff.c` names every position. kDOOM uses the same numbers:

| Doom constant | Value | Line | kDOOM use |
|---------------|-------|------|-----------|
| `ST_AMMOX`, `ST_AMMOY` | 44, 171 | [DOOM st_stuff.c:139-140] | ammo of the weapon in hand |
| `ST_HEALTHX`, `ST_HEALTHY` | 90, 171 | [DOOM st_stuff.c:144-145] | health and its `%` |
| `ST_ARMSX`, `ST_ARMSY` | 111, 172 | [DOOM st_stuff.c:148-149] | first arms digit |
| `ST_ARMSBGX`, `ST_ARMSBGY` | 104, 168 | [DOOM st_stuff.c:150-151] | `STARMS` panel |
| `ST_ARMSXSPACE`, `ST_ARMSYSPACE` | 12, 10 | [DOOM st_stuff.c:152-153] | arms grid spacing |
| `ST_FACESX`, `ST_FACESY` | 143, 168 | [DOOM st_stuff.c:117-118] | the face |
| `ST_ARMORX`, `ST_ARMORY` | 221, 171 | [DOOM st_stuff.c:162-163] | armor and its `%` |
| `ST_KEY0X`, `ST_KEY0Y`, `ST_KEY1Y`, `ST_KEY2Y` | 239, 171, 181, 191 | [DOOM st_stuff.c:168-175] | keys |
| `ST_AMMO0X`, `ST_AMMO0Y` | 288, 173 | [DOOM st_stuff.c:180-181] | ammo counts |
| `ST_AMMO1Y`, `ST_AMMO3Y`, `ST_AMMO2Y` | 179, 185, 191 | [DOOM st_stuff.c:184-190] | rows for shells, rockets, cells |
| `ST_MAXAMMO0X` | 314 | [DOOM st_stuff.c:196] | ammo limits |

Doom loads the same lumps by name: `STTNUM%d` and `STYSNUM%d` for the digits
[DOOM st_stuff.c:1136-1140], `STTPRCNT` [DOOM st_stuff.c:1145], `STKEYS%d`
[DOOM st_stuff.c:1150], `STARMS` [DOOM st_stuff.c:1155], `STGNUM%d` for the gray arms
digits [DOOM st_stuff.c:1160], `STBAR` [DOOM st_stuff.c:1174], `STFST%d%d`
[DOOM st_stuff.c:1182], `STFGOD0` and `STFDEAD0` [DOOM st_stuff.c:1196-1197].

### Right-aligned numbers

Doom's number widget `STlib_drawNum` starts at the right edge `x` and walks left, one
digit per step [DOOM st_lib.c:131-143]:

```c
    x = n->x;

    // in the special case of 0, you draw 0
    if (!num)
	V_DrawPatch(x - w, n->y, FG, n->p[ 0 ]);

    // draw the new number
    while (num && numdigits--)
    {
	x -= w;
	V_DrawPatch(x, n->y, FG, n->p[ num % 10 ]);
	num /= 10;
    }
```

`num % 10` is the last digit and `num /= 10` removes it. kDOOM's `number` does the same
with a `do ... while` loop, which also covers the zero case. One difference: Doom steps
left by the width of the `0` patch for every digit (`w` is `n->p[0]->width`
[DOOM st_lib.c:99]); kDOOM steps by each digit's own width.

### The face

Doom picks the pain level from health [DOOM st_stuff.c:735-741]:

```c
    health = plyr->health > 100 ? 100 : plyr->health;

    if (health != oldhealth)
    {
	lastcalc = ST_FACESTRIDE * (((100 - health) * ST_NUMPAINFACES) / 101);
```

with `ST_NUMPAINFACES` = 5 [DOOM st_stuff.c:97]. That gives 0 for 100 health and 4
for 1 health. There are 3 "straight" faces per level, `STFST<pain><0..2>`, and Doom
picks one at random every half second (`st_randomnumber % 3`, `ST_STRAIGHTFACECOUNT`
= `TICRATE/2`) [DOOM st_stuff.c:121, 913-916]. The dead face wins over everything
[DOOM st_stuff.c:764-768], then the god face when the god cheat is on or
invulnerability is active [DOOM st_stuff.c:900-905]. Doom also has faces for turning
toward an attacker, ouch and the evil grin; kDOOM keeps only straight, god and dead.

### Palette tints: PLAYPAL 0 to 13

`PLAYPAL` holds 14 palettes of 256 colours, 3 bytes each: 14 * 768 = 10752 bytes in
`doom1.wad`. Palette 0 is normal. Palettes 1-8 are increasingly red, 9-12 increasingly
gold, 13 green. Here is palette index 99 (a mid gray) in some of them, read from
`doom1.wad`:

| Palette | R, G, B of index 99 |
|---------|---------------------|
| 0 normal | 111, 111, 111 |
| 1 red, weakest | 127, 99, 99 |
| 8 red, strongest | 239, 13, 13 |
| 9 gold, weakest | 124, 120, 106 |
| 12 gold, strongest | 163, 148, 90 |
| 13 green | 98, 129, 98 |

The game never recolours pixels to tint the screen. It changes the whole palette, and
every pixel changes with it. Doom chooses the palette in `ST_doPaletteStuff`
[DOOM st_stuff.c:1000-1052]:

```c
    cnt = plyr->damagecount;

    if (plyr->powers[pw_strength])
    {
	// slowly fade the berzerk out
  	bzc = 12 - (plyr->powers[pw_strength]>>6);

	if (bzc > cnt)
	    cnt = bzc;
    }
	
    if (cnt)
    {
	palette = (cnt+7)>>3;
	
	if (palette >= NUMREDPALS)
	    palette = NUMREDPALS-1;

	palette += STARTREDPALS;
    }
```

and for bonus and radiation suit [DOOM st_stuff.c:1029-1043]:

```c
    else if (plyr->bonuscount)
    {
	palette = (plyr->bonuscount+7)>>3;

	if (palette >= NUMBONUSPALS)
	    palette = NUMBONUSPALS-1;

	palette += STARTBONUSPALS;
    }

    else if ( plyr->powers[pw_ironfeet] > 4*32
	      || plyr->powers[pw_ironfeet]&8)
	palette = RADIATIONPAL;
    else
	palette = 0;
```

with `STARTREDPALS` 1, `STARTBONUSPALS` 9, `NUMREDPALS` 8, `NUMBONUSPALS` 4 and
`RADIATIONPAL` 13 [DOOM st_stuff.c:71-76]. `damagecount` grows by the damage taken,
up to 100 [DOOM p_inter.c:875-878], `bonuscount` grows by `BONUSADD` = 6 on each pickup
[DOOM p_inter.c:51, 184], and both count down by one per tick [DOOM p_user.c:356-359].

kDOOM's `hud_palette` follows the same order (red, then gold, then green) and the same
`(count + 7) / 8` rounding, with one difference in the mapping: kDOOM returns the
rounded count itself, so red uses palettes 1..8 and gold 9..12. Doom clamps to 7 and 3
and then adds the start, so its red is 2..8 and its gold 10..12.

### Power-up colormaps

`COLORMAP` holds 34 tables of 256 bytes (8704 bytes). Table 0 is full bright, 31 is
darkest, 32 is the inverse grayscale used for invulnerability. Doom sets a *fixed
colormap* that replaces all lighting [DOOM p_user.c:363-383]:

```c
    if (player->powers[pw_invulnerability])
    {
	if (player->powers[pw_invulnerability] > 4*32
	    || (player->powers[pw_invulnerability]&8) )
	    player->fixedcolormap = INVERSECOLORMAP;
	else
	    player->fixedcolormap = 0;
    }
```

`INVERSECOLORMAP` is 32 [DOOM p_user.c:41]. For the light amplification visor
(`pw_infrared`) Doom uses colormap 1, "almost full bright" [DOOM p_user.c:371-377].
kDOOM's `hud_colormap` returns 32 and 0 (fully bright).

### The blink rule

All of Doom's timed power-up effects use the same test, `count > 4*32 || count & 8`.
While more than 128 ticks (about 3.7 seconds) remain, the effect is on. In the last 128
ticks it is on only when bit 3 (value 8) of the counter is set, so it flickers on for 8
ticks and off for 8 ticks, warning that the power-up is running out. kDOOM puts the test
in one function, `powered`.

### The weapon sprite

Doom moves the weapon in a figure-eight while you walk [DOOM p_pspr.c:329-333]:

```c
    angle = (128*leveltime)&FINEMASK;
    psp->sx = FRACUNIT + FixedMul (player->bob, finecosine[angle]);
    angle &= FINEANGLES/2-1;
    psp->sy = WEAPONTOP + FixedMul (player->bob, finesine[angle]);
```

Doom's fine angle table has 8192 entries for a full circle, so `128 * leveltime`
completes a circle every 64 ticks. The second `&` keeps the angle in the first half of
the circle, where sine is never negative. `WEAPONTOP` is 32 [DOOM p_pspr.c:48]. The
weapon is lit by the player's sector light, drawn as a shadow when invisible, and
full-bright frames ignore the light [DOOM r_things.c:716-735].

## The code

The header:

`src/hud.h` lines 1-68:

```c
/**
 * @file hud.h
 * @brief Header for the status bar, weapon sprite and screen tint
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

#ifndef HUD_H
#define HUD_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Draw the player's weapon and the status bar
 *
 * @param fb g_fb_w * g_fb_h framebuffer with the 3D view drawn
 * @param show_weapon draw the weapon in hand (off on the automap)
 */
void hud_draw(uint32_t *fb, bool show_weapon);

/**
 * @brief Palette to show (red when hurt or berserk, gold on pickup, green
 *        radiation suit)
 *
 * @return PLAYPAL index 0..13
 */
int hud_palette(void);

/**
 * @brief Colormap forced on the view by power-ups
 *
 * @return 32 (inverse gray) when invulnerable, 0 (full bright) with light
 *         amplification goggles, -1 otherwise
 */
int hud_colormap(void);

#ifdef __cplusplus
}
#endif

#endif // HUD_H
```

The implementation, grouped by topic. File header, includes and the blink test:

`src/hud.c` lines 1-47:

```c
/**
 * @file hud.c
 * @brief Implementation of the status bar, weapon sprite and screen tint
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

#include "hud.h"
#include "game.h"
#include "gfx.h"
#include "player.h"
#include "render.h"
#include <math.h>
#include <stdio.h>

/**
 * @brief Whether a timed power-up shows its effect (blinks when running out)
 *
 * @param tics ticks left
 * @return true if the effect is visible this tick
 */
static bool powered(int tics) {
  return tics > 4 * 32 || (tics & 8);
}

```

Patches and numbers:

`src/hud.c` lines 48-77:

```c
/**
 * @brief Draw a patch by lump name
 *
 * @param fb framebuffer
 * @param x origin x
 * @param y origin y
 * @param name lump name
 */
static void patch(uint32_t *fb, int x, int y, const char *name) {
  render_patch(fb, x, y, gfx_patch_named(name), g_colormap);
}

/**
 * @brief Draw a right-aligned number
 *
 * @param fb framebuffer
 * @param x right edge
 * @param y top
 * @param n value (negative values draw as 0)
 * @param font digit lump prefix (STTNUM, STYSNUM, STGNUM)
 */
static void number(uint32_t *fb, int x, int y, int n, const char *font) {
  char name[16];
  do {
    snprintf(name, sizeof(name), "%s%d", font, n > 0 ? n % 10 : 0);
    x -= gfx_patch_named(name) ? gfx_patch_named(name)->w : 4;
    patch(fb, x, y, name);
  } while ((n /= 10) > 0);
}
```

The face, keys, arms and ammo:

`src/hud.c` lines 78-152:

```c
/**
 * @brief Draw the face (pain level from health, glancing left and right,
 *        glowing eyes while invulnerable or in god mode)
 *
 * @param fb framebuffer
 * @param p player
 */
static void face(uint32_t *fb, const player_t *p) {
  char name[16];
  int health = p->mo->health;
  int pain = health >= 100 ? 0 : (100 - health) * 5 / 101;
  snprintf(name, sizeof(name), "STFST%d%d", pain > 4 ? 4 : pain,
           (g_tic / (2 * TICRATE)) % 3);
  patch(fb, 143, 168,
        health <= 0 ? "STFDEAD0" : p->invuln || p->god ? "STFGOD0" : name);
}

/**
 * @brief Draw owned keys
 *
 * @param fb framebuffer
 * @param keys key bits
 */
static void keys(uint32_t *fb, int keys) {
  char name[16];
  for (int i = 0; i < 3; ++i) {
    snprintf(name, sizeof(name), "STKEYS%d", i);
    if (keys & (1 << i))
      patch(fb, 239, 171 + i * 10, name);
  }
}

/**
 * @brief Draw the owned-weapons panel (slots 2..7)
 *
 * @param fb framebuffer
 * @param p player
 */
static void arms(uint32_t *fb, const player_t *p) {
  patch(fb, 104, 168, "STARMS");
  for (int i = 0; i < 6; ++i)
    number(fb, 111 + (i % 3) * 12 + 4, 172 + (i / 3) * 10, i + 2,
           p->owned[i + 1] || (i == 1 && p->owned[8]) ? "STYSNUM" : "STGNUM");
}

/**
 * @brief Draw the ammo counts and limits on the right
 *
 * @param fb framebuffer
 * @param p player
 */
static void ammo_counts(uint32_t *fb, const player_t *p) {
  static const int order[4] = {0, 1, 3, 2};
  for (int i = 0; i < 4; ++i) {
    number(fb, 288, 173 + i * 6, p->ammo[order[i]], "STYSNUM");
    number(fb, 314, 173 + i * 6, p->maxammo[order[i]], "STYSNUM");
  }
}

/**
 * @brief Draw the big numbers: ammo, health and armor
 *
 * @param fb framebuffer
 * @param p player
 */
static void big_numbers(uint32_t *fb, const player_t *p) {
  int a = g_weapons[p->weapon].ammo;
  if (a >= 0)
    number(fb, 44, 171, p->ammo[a], "STTNUM");
  number(fb, 90, 171, p->mo->health, "STTNUM");
  number(fb, 221, 171, p->armor, "STTNUM");
  patch(fb, 90, 171, "STTPRCNT");
  patch(fb, 221, 171, "STTPRCNT");
}
```

The weapon in hand:

`src/hud.c` lines 153-200:

```c
/**
 * @brief Weapon sprite frame (rotation 0)
 *
 * @param spr 4-character sprite name
 * @param frame frame letter
 * @return picture or NULL
 */
static const pic_t *weapon_pic(const char *spr, char frame) {
  bool flip = false;
  return gfx_patch(gfx_sprite(spr, frame, 0, &flip));
}

/**
 * @brief Colormap of full-bright pixels (muzzle flashes)
 *
 * @return colormap
 */
static const uint8_t *bright(void) {
  return render_shade(-1, 1.0f);
}

/**
 * @brief Light level of the weapon in hand (fuzz while invisible)
 *
 * @param p player
 * @return light level for render_shade
 */
static int weapon_light(const player_t *p) {
  return powered(p->invis) ? RENDER_FUZZ : p->mo->sector->light >> 4;
}

/**
 * @brief Draw the weapon in hand, bobbing, with its muzzle flash
 *
 * @param fb framebuffer
 * @param p player
 */
static void weapon(uint32_t *fb, const player_t *p) {
  const weapon_t *w = &g_weapons[p->weapon];
  float a = (float)g_tic * 2.0f * (float)M_PI / 64.0f;
  int x = 1 + (int)(p->bob * cosf(a)), y = 16 + (int)(p->bob * fabsf(sinf(a)));
  char f = p->wframe < 0 ? w->ready : w->fire[p->wframe];
  const uint8_t *cm = render_shade(weapon_light(p), 1.0f);
  render_patch(fb, x, y, weapon_pic(w->spr, f), cm);
  if (p->flash && w->flash)
    render_patch(fb, x, y, weapon_pic(w->flash, w->flash[4]), bright());
}
```

The red tint counter and the three public functions:

`src/hud.c` lines 201-238:

```c
/**
 * @brief Strength of the red tint: damage taken or the fading berserk glow
 *
 * @param p player
 * @return tint counter
 */
static int red_count(const player_t *p) {
  int berserk = p->strength ? 12 - (p->strength >> 6) : 0;
  return berserk > p->damagecount ? berserk : p->damagecount;
}

void hud_draw(uint32_t *fb, bool show_weapon) {
  const player_t *p = &g_player;
  if (show_weapon && p->mo->health > 0)
    weapon(fb, p);
  patch(fb, 0, 168, "STBAR"), big_numbers(fb, p);
  arms(fb, p);
  face(fb, p);
  keys(fb, p->keys);
  ammo_counts(fb, p);
}

int hud_palette(void) {
  const player_t *p = &g_player;
  int red = (red_count(p) + 7) / 8;
  int gold = (p->bonuscount + 7) / 8;
  if (red)
    return red > 8 ? 8 : red;
  if (gold)
    return 8 + (gold > 4 ? 4 : gold);
  return powered(p->suit) ? 13 : 0;
}

int hud_colormap(void) {
  if (powered(g_player.invuln))
    return 32;
  return powered(g_player.infra) ? 0 : -1;
}
```

## Line by line

### hud.h (lines 1-68)

```c
/**
 * @file hud.h
 * @brief Header for the status bar, weapon sprite and screen tint
 * @author Kevin Thomas
 * @date 2026
 *
```

The Doxygen file block. The module is "the status bar, weapon sprite and screen tint".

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

The MIT License, the same text as in every kDOOM file (Chapter 31 explains it).

```c

#ifndef HUD_H
#define HUD_H

```

Blank, then the include guard `HUD_H` [C11 6.10.1], then blank.

```c
#include <stdbool.h>
#include <stdint.h>

```

`<stdbool.h>` defines `bool`, `true` and `false` [C11 7.18]; `<stdint.h>` defines
`uint8_t` [C11 7.20.1.1]. The header needs both for its prototypes. Then a blank line.

```c
#ifdef __cplusplus
extern "C" {
#endif

```

The C++ guard (Chapter 31), and a blank line.

```c
/**
 * @brief Draw the player's weapon and the status bar
 *
 * @param fb g_fb_w * g_fb_h framebuffer with the 3D view drawn
 * @param show_weapon draw the weapon in hand (off on the automap)
 */
void hud_draw(uint32_t *fb, bool show_weapon);
```

`hud_draw` draws the weapon and the status bar into the framebuffer. `show_weapon` is
false while the automap is on, because Doom does not show the weapon over the map.

```c

```

Blank.

```c
/**
 * @brief Palette to show (red when hurt or berserk, gold on pickup, green
 *        radiation suit)
 *
 * @return PLAYPAL index 0..13
 */
int hud_palette(void);
```

`hud_palette` returns which of the 14 `PLAYPAL` palettes to use this frame. `(void)`
in a prototype means "takes no arguments" [C11 6.7.6.3]; `()` alone would mean
"arguments not specified".

```c

```

Blank.

```c
/**
 * @brief Colormap forced on the view by power-ups
 *
 * @return 32 (inverse gray) when invulnerable, 0 (full bright) with light
 *         amplification goggles, -1 otherwise
 */
int hud_colormap(void);
```

`hud_colormap` returns the colormap number that power-ups force on the whole view, or
-1 for normal lighting. `@return` lines may wrap; the indentation keeps them readable.

```c

#ifdef __cplusplus
}
#endif

#endif // HUD_H
```

Blank, the end of the C++ guard, blank, and the end of the include guard.

### hud.c: header and includes (lines 1-37)

```c
/**
 * @file hud.c
 * @brief Implementation of the status bar, weapon sprite and screen tint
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

The Doxygen file block and the MIT License.

```c

#include "hud.h"
```

Blank, then the module's own header first.

```c
#include "game.h"
#include "gfx.h"
#include "player.h"
#include "render.h"
```

`game.h` gives `g_tic` (ticks since the map started) and `TICRATE` (35).
`gfx.h` gives `pic_t`, `g_colormap`, `gfx_patch`, `gfx_patch_named` and `gfx_sprite`
(Chapters 4-6). `player.h` gives `player_t`, `g_player`, `weapon_t` and `g_weapons`
(Chapter 16). `render.h` gives `render_patch`, `render_shade` and `RENDER_FUZZ`
(Chapters 26-30).

```c
#include <math.h>
#include <stdio.h>

```

`<math.h>` for `cosf`, `sinf`, `fabsf` and `M_PI`. `M_PI` is not part of C11; the
Makefile's `-D_USE_MATH_DEFINES` asks the MinGW headers to define it (Chapter 1).
`<stdio.h>` for `snprintf` [C11 7.21.6.5]. Blank.

### hud.c: powered (lines 38-47)

```c
/**
 * @brief Whether a timed power-up shows its effect (blinks when running out)
 *
 * @param tics ticks left
 * @return true if the effect is visible this tick
 */
```

The blink rule from the background section, as a function.

```c
static bool powered(int tics) {
```

`static bool powered(int tics)`: internal linkage, returns `bool`.

```c
  return tics > 4 * 32 || (tics & 8);
```

`4 * 32` is 128. `tics & 8` is non-zero when bit 3 is set [C11 6.5.10]. `||` gives 1
or 0 [C11 6.5.14], and returning it as `bool` keeps that value [C11 6.3.1.2].
Examples:

| `tics` | `tics > 128` | `tics & 8` | result |
|--------|--------------|------------|--------|
| 0 | no | 0 | false (no power-up) |
| 2100 | yes | - | true |
| 100 | no | 100 = 0b1100100, bit 3 is 0 -> 0 | false |
| 105 | no | 105 = 0b1101001, bit 3 is 1 -> 8 | true |

As `tics` counts down from 128, the result is false for 7..0, true for 15..8, false for
23..16, and so on: 8 ticks off, 8 ticks on.

```c
}

```

End and blank.

### hud.c: patch (lines 48-59)

```c
/**
 * @brief Draw a patch by lump name
 *
 * @param fb framebuffer
 * @param x origin x
 * @param y origin y
 * @param name lump name
 */
```

Draw a patch found by its lump name.

```c
static void patch(uint32_t *fb, int x, int y, const char *name) {
  render_patch(fb, x, y, gfx_patch_named(name), g_colormap);
}
```

`gfx_patch_named(name)` finds the lump and decodes it once, then returns the cached
`pic_t`, or `NULL` if there is no such lump (Chapter 5). `render_patch` draws nothing
for `NULL` (its loop checks `p &&` [kDOOM src/render.c:2661]). The colormap is
`g_colormap`, which points at table 0 of `COLORMAP`: full brightness, so the status bar
looks the same in a dark room. Table 0 maps most indices to themselves; for example it
maps 176 to 176 in `doom1.wad`.

```c

```

Blank.

### hud.c: number (lines 60-77)

```c
/**
 * @brief Draw a right-aligned number
 *
 * @param fb framebuffer
 * @param x right edge
 * @param y top
 * @param n value (negative values draw as 0)
 * @param font digit lump prefix (STTNUM, STYSNUM, STGNUM)
 */
```

A right-aligned number: `x` is the right edge. Negative values draw as 0. The font is
the lump name prefix.

```c
static void number(uint32_t *fb, int x, int y, int n, const char *font) {
  char name[16];
```

`char name[16]` holds the lump name being built, for example `"STTNUM7"`.

```c
  do {
```

`do { ... } while (cond);` runs the body once before testing the condition
[C11 6.8.5.2]. That is why the value 0 still draws one digit.

```c
    snprintf(name, sizeof(name), "%s%d", font, n > 0 ? n % 10 : 0);
```

`snprintf` writes formatted text into `name`, never more than `sizeof(name)` = 16 bytes
including the terminating NUL [C11 7.21.6.5]. `"%s%d"` is the prefix followed by a
decimal integer. The digit is `n % 10`, the last decimal digit [C11 6.5.5], but only if
`n > 0`; for 0 or a negative number it is 0.

```c
    x -= gfx_patch_named(name) ? gfx_patch_named(name)->w : 4;
```

Move left by the width of this digit's patch. `gfx_patch_named(name)` is called twice:
once to test for `NULL`, once to read `->w`. The second call is cheap because the patch
is cached. If the lump is missing, step 4 pixels (the width of the small digits) so the
layout still works.

```c
    patch(fb, x, y, name);
```

Draw the digit with its left edge at the new `x`.

```c
  } while ((n /= 10) > 0);
}
```

`n /= 10` divides by 10 and stores the result; integer division drops the fraction
[C11 6.5.5]. The loop goes on while the result is positive. Worked example: health 100
at right edge 90 with `STTNUM`:

| Step | `n` | digit | patch width | new `x` |
|------|-----|-------|-------------|---------|
| 1 | 100 | 0 | 14 | 76 |
| 2 | 10 | 0 | 14 | 62 |
| 3 | 1 | 1 | 11 | 51 |

Then `n` becomes 0 and the loop stops. The `1` is drawn at 51, but `STTNUM1` has left
offset -1, so it lands at column 52. Doom's digits use the same offsets, which is why
the narrower `1` still lines up.

```c

```

Blank.

### hud.c: face (lines 78-94)

```c
/**
 * @brief Draw the face (pain level from health, glancing left and right,
 *        glowing eyes while invulnerable or in god mode)
 *
 * @param fb framebuffer
 * @param p player
 */
```

The face: pain level from health, glancing left and right, glowing eyes while
invulnerable or in god mode.

```c
static void face(uint32_t *fb, const player_t *p) {
  char name[16];
  int health = p->mo->health;
```

Read the health of the player's body (`p->mo` is the `mobj_t`, Chapter 11).

```c
  int pain = health >= 100 ? 0 : (100 - health) * 5 / 101;
```

Doom's formula without the stride: at 100 or more health, pain 0; else
`(100 - health) * 5 / 101`. Examples: health 80 gives `20 * 5 / 101 = 100 / 101 = 0`;
health 60 gives `200 / 101 = 1`; health 20 gives `400 / 101 = 3`; health 1 gives
`495 / 101 = 4`.

```c
  snprintf(name, sizeof(name), "STFST%d%d", pain > 4 ? 4 : pain,
           (g_tic / (2 * TICRATE)) % 3);
```

Build `STFST<pain><glance>`. `pain > 4 ? 4 : pain` keeps the first digit at most 4.
For living players `pain` is already at most 4; the clamp keeps the name a real lump
name for negative health too, even though the dead face is used then. The glance is
`(g_tic / 70) % 3`: `2 * TICRATE` is 70 ticks, 2 seconds. Integer division counts
whole 2-second periods and `% 3` cycles 0, 1, 2, 0, ... So the face looks in a new
direction every 2 seconds, in a fixed order instead of Doom's random one.

```c
  patch(fb, 143, 168,
        health <= 0 ? "STFDEAD0" : p->invuln || p->god ? "STFGOD0" : name);
```

Draw at `(143, 168)`, Doom's `ST_FACESX`, `ST_FACESY`. The lump is chosen by two
nested conditional operators, which group from the right [C11 6.5.15]:
`health <= 0 ? "STFDEAD0" : (p->invuln || p->god ? "STFGOD0" : name)`. Dead first, then
god face (invulnerability ticks non-zero or god mode on), then the normal face.

```c
}

```

End and blank.

### hud.c: keys (lines 95-109)

```c
/**
 * @brief Draw owned keys
 *
 * @param fb framebuffer
 * @param keys key bits
 */
```

Draw the keys the player owns. `keys` holds bits 1 blue, 2 yellow, 4 red (Chapter 16).

```c
static void keys(uint32_t *fb, int keys) {
  char name[16];
  for (int i = 0; i < 3; ++i) {
```

The parameter `keys` has the same name as the function. Inside the function the
parameter hides the function name [C11 6.2.1], which is fine because the function
never calls itself. The loop runs `i = 0, 1, 2`.

```c
    snprintf(name, sizeof(name), "STKEYS%d", i);
    if (keys & (1 << i))
      patch(fb, 239, 171 + i * 10, name);
```

Build `STKEYS0`, `STKEYS1` or `STKEYS2`. `1 << i` is 1, 2, 4 [C11 6.5.7]; if that bit
is set, draw the icon at `x = 239` and `y = 171, 181, 191`, Doom's `ST_KEY0Y` to
`ST_KEY2Y`. Example: `keys = 5` (blue and red) draws `STKEYS0` at row 171 and
`STKEYS2` at row 191.

```c
  }
}

```

End of the loop body, end of the function, blank.

### hud.c: arms (lines 110-122)

```c
/**
 * @brief Draw the owned-weapons panel (slots 2..7)
 *
 * @param fb framebuffer
 * @param p player
 */
```

The ARMS panel: numbers 2 to 7, yellow for weapons owned, gray otherwise.

```c
static void arms(uint32_t *fb, const player_t *p) {
  patch(fb, 104, 168, "STARMS");
```

Draw the `STARMS` background at Doom's `ST_ARMSBGX`, `ST_ARMSBGY` (104, 168).

```c
  for (int i = 0; i < 6; ++i)
    number(fb, 111 + (i % 3) * 12 + 4, 172 + (i / 3) * 10, i + 2,
           p->owned[i + 1] || (i == 1 && p->owned[8]) ? "STYSNUM" : "STGNUM");
```

Six digits, `i = 0..5`, showing `i + 2` = 2..7. Column `i % 3` and row `i / 3` make a
3 x 2 grid. The left edge is `111 + column * 12` and the row `172 + row * 10`; `+ 4`
turns the left edge into the right edge `number` wants, because the small digits are 4
wide.

| `i` | digit | right edge, row | owned when |
|-----|-------|-----------------|------------|
| 0 | 2 | 115, 172 | `owned[1]` pistol |
| 1 | 3 | 127, 172 | `owned[2]` shotgun or `owned[8]` super shotgun |
| 2 | 4 | 139, 172 | `owned[3]` chaingun |
| 3 | 5 | 115, 182 | `owned[4]` rocket launcher |
| 4 | 6 | 127, 182 | `owned[5]` plasma gun |
| 5 | 7 | 139, 182 | `owned[6]` BFG |

The weapon indices are the order of `g_weapons` [kDOOM src/player.c:63-73]. The font
is `"STYSNUM"` (yellow) when owned, else `"STGNUM"` (gray). The `?:` has lower
precedence than `||` and `&&`, so the whole ownership test is its condition.

```c
}

```

End and blank.

### hud.c: ammo_counts (lines 123-136)

```c
/**
 * @brief Draw the ammo counts and limits on the right
 *
 * @param fb framebuffer
 * @param p player
 */
```

The four rows of ammo on the right: current count and limit.

```c
static void ammo_counts(uint32_t *fb, const player_t *p) {
  static const int order[4] = {0, 1, 3, 2};
```

kDOOM's ammo types are 0 bullets, 1 shells, 2 cells, 3 rockets (Chapter 16). The status
bar lists bullets, shells, rockets, cells from top to bottom, so `order` maps row to
type. `static const` inside a function makes one read-only table for the whole run
[C11 6.2.4]; it is not rebuilt on each call.

```c
  for (int i = 0; i < 4; ++i) {
    number(fb, 288, 173 + i * 6, p->ammo[order[i]], "STYSNUM");
    number(fb, 314, 173 + i * 6, p->maxammo[order[i]], "STYSNUM");
  }
```

Rows at `173, 179, 185, 191`, exactly Doom's `ST_AMMO0Y`, `ST_AMMO1Y`, `ST_AMMO3Y`,
`ST_AMMO2Y`. The count is right-aligned at 288 and the limit at 314, both in small
yellow digits. Example on a new game: bullets 50 of 200, shells 0 of 50, rockets 0 of
50, cells 0 of 300 (from `player_reset` [kDOOM src/player.c:672-674]).

```c
}

```

End and blank.

### hud.c: big_numbers (lines 137-152)

```c
/**
 * @brief Draw the big numbers: ammo, health and armor
 *
 * @param fb framebuffer
 * @param p player
 */
```

The three big red numbers.

```c
static void big_numbers(uint32_t *fb, const player_t *p) {
  int a = g_weapons[p->weapon].ammo;
  if (a >= 0)
    number(fb, 44, 171, p->ammo[a], "STTNUM");
```

`g_weapons[p->weapon].ammo` is the ammo type of the weapon in hand, or -1 for the fist
and chainsaw [kDOOM src/player.c:64, 71]. Only weapons that use ammo show a count, at
right edge 44, Doom's `ST_AMMOX`.

```c
  number(fb, 90, 171, p->mo->health, "STTNUM");
  number(fb, 221, 171, p->armor, "STTNUM");
```

Health at 90 and armor at 221, Doom's `ST_HEALTHX` and `ST_ARMORX`.

```c
  patch(fb, 90, 171, "STTPRCNT");
  patch(fb, 221, 171, "STTPRCNT");
```

The percent signs, with their left edge at the same `x` as the numbers' right edge, so
they sit just after the last digit.

```c
}

```

End and blank.

### hud.c: weapon_pic (lines 153-164)

```c
/**
 * @brief Weapon sprite frame (rotation 0)
 *
 * @param spr 4-character sprite name
 * @param frame frame letter
 * @return picture or NULL
 */
```

Find the sprite frame for a weapon. Weapons have only rotation 0 (Chapter 6).

```c
static const pic_t *weapon_pic(const char *spr, char frame) {
  bool flip = false;
  return gfx_patch(gfx_sprite(spr, frame, 0, &flip));
```

`gfx_sprite(spr, frame, 0, &flip)` returns the lump number of sprite `spr`, frame
letter `frame`, rotation 0, and sets `flip` if the lump is stored mirrored (Chapter 6).
Weapons are never mirrored, so `flip` is only needed because the function requires
somewhere to write. `gfx_sprite` upper-cases the frame letter
[kDOOM src/gfx.c:528-529], so a lowercase "fire" letter finds the same lump.
`gfx_patch` turns the lump number into a decoded picture, or `NULL` for -1.

```c
}

```

End and blank.

### hud.c: bright (lines 165-173)

```c
/**
 * @brief Colormap of full-bright pixels (muzzle flashes)
 *
 * @return colormap
 */
```

The colormap for full-bright pixels such as muzzle flashes.

```c
static const uint8_t *bright(void) {
  return render_shade(-1, 1.0f);
}
```

`render_shade(-1, 1.0f)` returns table 0 for light -1, or the fixed power-up colormap
if one is active [kDOOM src/render.c:2402-2413].

```c

```

Blank.

### hud.c: weapon_light (lines 174-183)

```c
/**
 * @brief Light level of the weapon in hand (fuzz while invisible)
 *
 * @param p player
 * @return light level for render_shade
 */
```

The light level for the weapon sprite.

```c
static int weapon_light(const player_t *p) {
  return powered(p->invis) ? RENDER_FUZZ : p->mo->sector->light >> 4;
}
```

If partial invisibility is showing, return `RENDER_FUZZ` (-2), for which
`render_shade` returns `NULL` and `render_patch` draws fuzz (Chapter 27). Otherwise
the light of the sector the player stands in, shifted right by 4 bits [C11 6.5.7]:
light 0..255 becomes 0..15. Example: light 160 gives `160 >> 4 = 10`.

```c

```

Blank.

### hud.c: weapon (lines 184-200)

```c
/**
 * @brief Draw the weapon in hand, bobbing, with its muzzle flash
 *
 * @param fb framebuffer
 * @param p player
 */
```

The weapon in hand, bobbing, with its flash.

```c
static void weapon(uint32_t *fb, const player_t *p) {
  const weapon_t *w = &g_weapons[p->weapon];
```

`w` points at the weapon's table entry: its sprite name, ready frame, firing frames and
flash.

```c
  float a = (float)g_tic * 2.0f * (float)M_PI / 64.0f;
```

The bob angle in radians. `2 * pi / 64` per tick, so a full circle every 64 ticks, the
same speed as Doom's `128 * leveltime` on an 8192-step circle. `(float)` casts make
every operand a `float`.

```c
  int x = 1 + (int)(p->bob * cosf(a)), y = 16 + (int)(p->bob * fabsf(sinf(a)));
```

`x = 1 + bob * cos(a)` and `y = 16 + bob * |sin(a)|`. `p->bob` is up to 16 and grows
with speed (Chapter 17). `fabsf` keeps the vertical swing downward only, like Doom's
"first half of the circle". `x = 1` matches Doom's `sx = FRACUNIT`. The 16 is Doom's
`WEAPONTOP` (32) moved to kDOOM's screen: Doom draws the weapon with
`texturemid = BASEYCENTER + 1/2 - (sy - topoffset)` [DOOM r_things.c:695] where
`BASEYCENTER` is 100 [DOOM r_things.c:47], and the view's centre row is
`viewheight/2` [DOOM r_main.c:696], 84 for a 168-row view. So the top row is
`84 - (100 - (32 - topoffset))`, that is `16 + topoffset`, the same place
`render_patch(fb, 1, 16, ...)` puts it.

Worked example standing still (`bob = 0`) with the pistol: `PISGA0` is 57 x 62 with
offsets -126, -106, so its corner is at `(1 + 126, 16 + 106) = (127, 122)`. It covers
rows 122 to 183. Rows 168 and below are then covered by `STBAR`, drawn after it.

```c
  char f = p->wframe < 0 ? w->ready : w->fire[p->wframe];
```

The frame letter: while not firing (`wframe < 0`) the ready frame, else letter number
`wframe` of the `fire` string. For the pistol, `fire` is `"AbCB"` [kDOOM src/player.c:65].

```c
  const uint8_t *cm = render_shade(weapon_light(p), 1.0f);
  render_patch(fb, x, y, weapon_pic(w->spr, f), cm);
```

The colormap for the weapon's light at distance 1.0 (closest), then draw the frame at
`(x, y)`.

```c
  if (p->flash && w->flash)
    render_patch(fb, x, y, weapon_pic(w->flash, w->flash[4]), bright());
```

If this frame flashes and the weapon has a flash sprite, draw the flash on top with
the full-bright colormap. `w->flash` is a 5-character string such as `"PISFA"`: the
first four characters are the sprite name (`gfx_sprite` reads only four
[kDOOM src/gfx.c:528]) and `w->flash[4]` is the frame letter `'A'`.

```c
}

```

End and blank.

### hud.c: red_count (lines 201-211)

```c
/**
 * @brief Strength of the red tint: damage taken or the fading berserk glow
 *
 * @param p player
 * @return tint counter
 */
```

How strong the red tint should be.

```c
static int red_count(const player_t *p) {
```

Takes the player, returns the tint counter.

```c
  int berserk = p->strength ? 12 - (p->strength >> 6) : 0;
```

`p->strength` counts up by one each tick after berserk is picked up, 0 meaning none
[kDOOM src/player.c:608]. If it is non-zero, `12 - (strength >> 6)` is Doom's `bzc`:
12 at the start, falling by 1 every 64 ticks, reaching 0 at tick 768 (about 22
seconds) and going negative after. Without berserk the value is 0.

```c
  return berserk > p->damagecount ? berserk : p->damagecount;
```

Return the larger of the berserk value and `damagecount`. A negative berserk value
loses to `damagecount`, which is never negative.

```c
}

```

End and blank.

### hud.c: hud_draw (lines 212-222)

```c
void hud_draw(uint32_t *fb, bool show_weapon) {
  const player_t *p = &g_player;
```

The public draw function (documented in `hud.h`). `p` is a read-only pointer to the
one player, `g_player`.

```c
  if (show_weapon && p->mo->health > 0)
    weapon(fb, p);
```

Draw the weapon first, so the status bar covers its lower part. Skip it on the automap
and when the player is dead (health 0 or less).

```c
  patch(fb, 0, 168, "STBAR"), big_numbers(fb, p);
```

Two calls joined by the comma operator: the left one runs first, then the right one
[C11 6.5.17]. The bar background goes at `(0, 168)` and covers rows 168..199; then the
big numbers are drawn over it. The comma keeps the function within the 8-line body
rule of the code style.

```c
  arms(fb, p);
  face(fb, p);
  keys(fb, p->keys);
  ammo_counts(fb, p);
```

Then the arms panel, the face, the keys and the ammo counts, all on top of `STBAR`.

```c
}

```

End and blank.

### hud.c: hud_palette (lines 223-233)

```c
int hud_palette(void) {
  const player_t *p = &g_player;
```

The palette for this frame (documented in `hud.h`).

```c
  int red = (red_count(p) + 7) / 8;
  int gold = (p->bonuscount + 7) / 8;
```

Round the counters up to units of 8: `(count + 7) / 8`. Examples: `damagecount` 10 gives
`17 / 8 = 2`; `damagecount` 100 gives `107 / 8 = 13`; a pickup sets `bonuscount` to 6
[kDOOM src/player.c:300], giving `13 / 8 = 1`.

```c
  if (red)
    return red > 8 ? 8 : red;
```

Any red wins: return 1..8, clamped at 8. `damagecount` 10 -> palette 2;
`damagecount` 100 -> 13, clamped to 8, the reddest.

```c
  if (gold)
    return 8 + (gold > 4 ? 4 : gold);
```

Otherwise gold: `8 + 1..4` = 9..12. A pickup gives palette 9; as `bonuscount` counts
down 6, 5, ..., 1 the value stays 1, and at 0 the tint is gone, so the flash lasts 6
ticks.

```c
  return powered(p->suit) ? 13 : 0;
```

Otherwise green (13) while the radiation suit shows, else the normal palette 0.

```c
}

```

End and blank.

### hud.c: hud_colormap (lines 234-238)

```c
int hud_colormap(void) {
  if (powered(g_player.invuln))
    return 32;
```

Invulnerability wins: colormap 32, the inverse grayscale table. In `doom1.wad`, table 32
maps palette index 176 (pure red) to 89, a gray.

```c
  return powered(g_player.infra) ? 0 : -1;
```

With the light amplification visor, table 0 (everything full bright); otherwise -1,
meaning normal light. The blink rule makes both effects flicker in their last 128
ticks.

```c
}
```

The end of the file.

## How it fits

```
main.c draw_world()
  |-- camera() ......... calls hud_colormap() -> camera_t.fixed
  |-- render_frame() or automap_draw()
  |-- hud_draw(fb, !show_map)
  |     |-- weapon()  -> render_shade, gfx_sprite, render_patch
  |     |-- STBAR, big_numbers, arms, face, keys, ammo_counts -> render_patch
main.c present()
  |-- convert() ........ calls hud_palette() -> picks PLAYPAL + n * 768
```

- **hud_draw** is called once per frame by `draw_world` in `main.c`, after the view
  is drawn (Chapter 34).
- **hud_colormap** is called by `camera()` in `main.c`; its result goes into
  `camera_t.fixed`, and the renderer uses it for every wall, flat and sprite
  [kDOOM src/render.c:737, 749-750] (Chapter 27). Because `render_shade` also returns
  the fixed map, the weapon picks it up too.
- **hud_palette** is called by `convert()` in `main.c`, which turns the 8-bit
  framebuffer into colours with `g_playpal + hud_palette() * 768`.
- **Reads:** `g_player` (health, armor, ammo, weapons, keys, power-up counters),
  `g_tic`, `g_weapons`. It writes nothing but the framebuffer.

The counters it reads are kept by `player.c`: `damagecount` grows in
`player_absorb` [kDOOM src/player.c:705], and `powers_tick` counts every power-up and
both tint counters down once per tick [kDOOM src/player.c:605-613] (Chapter 19).

## Checkpoint

You can now:

- place Doom's status bar patches at the coordinates `st_stuff.c` uses;
- draw a right-aligned number digit by digit with `% 10` and `/ 10`;
- choose the face from health, time, god mode and death;
- explain how Doom tints the screen by switching whole palettes, and compute which
  palette kDOOM picks;
- explain the `> 4*32 || & 8` blink rule;
- position and bob the weapon sprite and draw its flash full bright.

## Exercises

1. The player has 45 health. Which `STFST` lump is drawn at `g_tic = 150`?
2. What does `number` draw, and where, for `n = 7` at right edge 288 in `STYSNUM`?
3. `damagecount` is 3 and `bonuscount` is 6. Which palette does `hud_palette` return?
   Which would Doom's `ST_doPaletteStuff` choose?
4. Berserk was picked up 300 ticks ago and `damagecount` is 0. What is `red_count`, and
   which palette is shown?
5. The radiation suit has 120 ticks left. Is the screen green this tick? And at 119?
6. Why is the weapon drawn before `STBAR` and not after?
7. The player owns the super shotgun but not the shotgun. What colour is the 3 on the
   arms panel?
8. The light amplification visor and invulnerability are both active with 1000 ticks
   left each. Which colormap does `hud_colormap` return?

## Answers

1. `pain = (100 - 45) * 5 / 101 = 275 / 101 = 2`. Glance `(150 / 70) % 3 = 2 % 3 = 2`.
   Lump `STFST22`.
2. One digit: `"STYSNUM7"`, width 4, so `x = 284`; it is drawn with its left edge at
   column 284, row 173 (or whichever row the caller passed).
3. `red = (3 + 7) / 8 = 1`, so palette 1 (red beats gold). Doom: `cnt = 3`,
   `(3 + 7) >> 3 = 1`, not >= 8, plus `STARTREDPALS` 1 = palette 2.
4. `strength = 300`, `300 >> 6 = 4`, `12 - 4 = 8`; `red_count = 8`. `(8 + 7) / 8 = 1`:
   palette 1.
5. 120 is not > 128; `120 & 8`: 120 = 0b1111000, bit 3 is 1, so yes, green. 119 =
   0b1110111, bit 3 is 0: not green this tick.
6. The weapon sprite extends below row 168 (the pistol reaches row 183). Drawing the
   bar afterwards hides that part, as in Doom where the view ends above the bar.
7. Yellow: for `i == 1` the test is `owned[2] || (i == 1 && owned[8])`, and `owned[8]`
   is the super shotgun.
8. 32: invulnerability is tested first.

> **Next:** [Chapter 33 - The Game](chapter-33-the-game.md)
