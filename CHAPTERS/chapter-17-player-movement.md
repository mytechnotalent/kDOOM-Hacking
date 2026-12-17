# Chapter 17 - Player Movement

> **Before you start:** [Chapter 16 - player.h](chapter-16-player-h.md)
>
> **Goal:** start `src/player.c` and write everything that moves the player: thrust from the ticcmd, momentum and friction, sliding along walls, jumping, gravity, the eye height and the weapon bob, plus the three public functions that create, reset and run the player.
>
> **Files:** `src/player.c` lines 1-40, 61-62, 479-558, 615-627, 669-698

## What you'll build

`src/player.c` is 707 lines. It is taught in three chapters grouped by topic:

| Chapter | Topic | Lines of `src/player.c` |
|---------|-------|-------------------------|
| 17 (this one) | Movement, and the public `player_reset`, `player_spawn`, `player_tick` | 1-40, 61-62, 479-558, 615-627, 669-698 |
| 18 | Weapons | 43-45, 63-74, 89-92, 319-478 |
| 19 | Pickups, power-ups, use, damage | 41-42, 46-60, 75-88, 93-318, 559-614, 628-668, 699-707 |

Every line of the file is in exactly one of the three chapters. Because the file puts
its tables near the top and its functions in an order that suits the compiler, the
listings of one chapter are not contiguous; each listing names its exact lines.

This chapter writes:

| Lines | What |
|-------|------|
| 1-28 | The file comment and the MIT license |
| 30-37 | The includes |
| 39-40 | `VIEWHEIGHT`, the eye height |
| 61 | `g_player`, the one player |
| 479-490 | `slide`: one sub-step that slides along walls |
| 492-503 | `thrust`: turn the ticcmd into momentum |
| 505-514 | `slide_all`: four sub-steps |
| 516-531 | `move`: thrust, move, friction, walk-over lines |
| 533-542 | `jump` |
| 544-557 | `fall`: gravity, landing, step-up smoothing, ceiling |
| 615-626 | `view_tick`: eye height and weapon bob |
| 669-678 | `player_reset` |
| 680-688 | `player_spawn` |
| 690-697 | `player_tick` |

plus the blank lines between them (62, 558, 627, 679, 689, 698 are covered by the
listings).

## New idea: momentum, thrust and friction

A Doom player does not move at a fixed speed. The player has **momentum** (also
called velocity): two numbers, `momx` and `momy`, that say how far the body moves in
x and in y during one tick. Every tick three things happen:

1. **Thrust.** The input pushes: the forward and side values of the ticcmd are added
   to the momentum, in the direction the player faces.
2. **Move.** The body moves by the momentum (if walls allow).
3. **Friction.** The momentum is multiplied by a number a little smaller than 1, so it
   dies away when the input stops.

Thrust adds a fixed amount and friction removes a fixed fraction, so the speed
climbs until the two balance. That gives Doom its feel: the player speeds up over
a few ticks and slides a little after letting go.

### A worked example: the top running speed

kDOOM's friction factor is `0.90625`. Doom's is `FRICTION = 0xe800`
`[DOOM p_mobj.c:112]`, which in fixed point (65536 = 1.0) is

```
0xe800 / 0x10000 = 59392 / 65536 = 0.90625
```

the same number. The running thrust is `1.56` map units per tick (Chapter 16). Call
`v` the momentum at the start of a tick (after last tick's friction). The body moves
`d = v + 1.56` and the next momentum is `d * 0.90625`. Starting from rest:

| Tick | Distance moved `d` | Momentum after friction |
|------|-------------------|--------------------------|
| 1 | 1.560 | 1.414 |
| 2 | 2.974 | 2.695 |
| 3 | 4.255 | 3.856 |
| 4 | 5.416 | 4.908 |
| 10 | 10.422 | 9.445 |

The speed stops growing when `v = (v + 1.56) * 0.90625`, that is when

```
v = 1.56 * 0.90625 / (1 - 0.90625) = 1.41375 / 0.09375 = 15.08
```

so the body moves `15.08 + 1.56 = 16.64` map units per tick, `16.64 * 35 = 582`
map units per second. Doom's numbers give `1.5625 * 0.90625 / 0.09375 + 1.5625 =
16.67`. Friction keeps half of the momentum every 7 ticks (`0.90625^7 = 0.502`), so
the player reaches half of top speed after about 7 ticks, a fifth of a second.

## How Doom moved the player

In Doom the player's movement is split across two files.

**`p_user.c`, the input.** `P_PlayerThink` `[DOOM p_user.c:236]` runs once per tick
for the player. It calls `P_MovePlayer` `[DOOM p_user.c:148-171]`, which turns the
player by `cmd->angleturn << 16` `[DOOM p_user.c:154]` and calls `P_Thrust` twice:
once along the facing for `forwardmove` and once along `angle - ANG90` for
`sidemove` `[DOOM p_user.c:160-164]`. `P_Thrust` adds `move * cos(angle)` to
`momx` and `move * sin(angle)` to `momy` `[DOOM p_user.c:58-68]`. Thrust is only
given when the player is on the ground:
`onground = (player->mo->z <= player->mo->floorz)` `[DOOM p_user.c:158]`.

**`p_mobj.c`, the physics.** Every map object, the player included, runs
`P_XYMovement` `[DOOM p_mobj.c:114]` and `P_ZMovement` `[DOOM p_mobj.c:246]`.

- `P_XYMovement` moves by the momentum, split into halves when it is more than
  `MAXMOVE/2` (15 units) `[DOOM p_mobj.c:150-164]`. If the move is blocked and the
  object is a player, it calls `P_SlideMove` to slide along the wall
  `[DOOM p_mobj.c:166-171]`. Then friction: none in the air
  `[DOOM p_mobj.c:204-205]`, otherwise the momentum is multiplied by `FRICTION`
  `[DOOM p_mobj.c:238-239]`, or set to 0 when it is tiny (below `STOPSPEED`, 1/16 of
  a unit) and no key is held `[DOOM p_mobj.c:221-235]`.
- `P_ZMovement` handles height. When a player is below the floor (it just walked up a
  step) it lowers the eye height by the step and starts easing it back up
  `[DOOM p_mobj.c:252-258]`. It moves by `momz` `[DOOM p_mobj.c:261]`. On the floor it
  stops, with a "squat" for a hard landing `[DOOM p_mobj.c:297-311]`. In the air it
  applies gravity: `momz -= GRAVITY`, where `GRAVITY` is `FRACUNIT`, one map unit per
  tick per tick `[DOOM p_mobj.c:320-326]`, `[DOOM p_local.h:53]`. At the ceiling it
  stops `[DOOM p_mobj.c:328-334]`.

**`p_user.c` again, the view.** `P_CalcHeight` `[DOOM p_user.c:77-141]` computes
`bob` from the momentum (`(momx^2 + momy^2) / 4`, at most `MAXBOB`, 16 units)
`[DOOM p_user.c:88-95]`, `[DOOM p_user.c:49]`, moves the eye height toward
`VIEWHEIGHT` `[DOOM p_user.c:113-136]` and keeps the eye 4 units below the ceiling
`[DOOM p_user.c:139-140]`.

kDOOM keeps the player's movement entirely inside `player.c`. `mobj.c` runs every
other object (`mobj_tick_all`, "except the player's movement" `[kDOOM src/mobj.h:100-102]`)
and skips the player when it snaps objects to the floor `[kDOOM src/mobj.c:788]`.

### Deliberate differences

| Behaviour | Doom | kDOOM |
|-----------|------|-------|
| Jumping | none: no jump code exists in the id source | Space jumps with `momz = 8` |
| Control in the air | none: thrust only `onground` `[DOOM p_user.c:160-164]` | 15% of the thrust |
| Sliding | `P_SlideMove` traces along the wall | try the full step, then x alone, then y alone |
| Sub-steps | halves only if faster than 15 units | always 4 equal sub-steps |
| Friction | multiply momentum, zero it below `STOPSPEED` | multiply the distance actually moved |
| First falling tick | `momz = -2*GRAVITY` `[DOOM p_mobj.c:322-323]` | `momz -= 1` every tick |
| Step-up smoothing | `deltaviewheight` ramp `[DOOM p_user.c:113-136]` | ease a quarter of the way each tick |
| Camera bob | the eye moves up and down by `bob` `[DOOM p_user.c:108-109]`, `[DOOM p_user.c:137]` | only the weapon bobs; the eye does not |
| Start angle | rounded down to a multiple of 45 degrees `[DOOM p_mobj.c:671]` | exact |
| Dying view | eye drops 1 unit per tick to 6 `[DOOM p_user.c:190-194]` | eases a quarter of the way to 6 each tick |

## The C you need

- **`cosf`, `sinf`** return the cosine and sine of a `float` angle in radians
  `[C11 7.12.4.5]`, `[C11 7.12.4.6]`.
- **`fminf(a, b)`** returns the smaller of two `float` values `[C11 7.12.12.3]`.
- **`memset(p, 0, n)`** sets `n` bytes starting at `p` to 0 `[C11 7.24.6.1]`.
- **`memcpy(d, s, n)`** copies `n` bytes from `s` to `d` `[C11 7.24.2.1]`.
- **Compound literal.** `(int[NUM_AMMO]){200, 50, 300, 50}` creates an unnamed
  array of four `int` right inside an expression `[C11 6.5.2.5]`.
- **The comma operator.** `a, b` evaluates `a`, then `b`; the value is `b`
  `[C11 6.5.17]`. kDOOM uses it to put two short statements on one line.
- **`&&`** evaluates its right side only if the left side is true
  `[C11 6.5.13]`.
- **`? :`** picks one of two values `[C11 6.5.15]`.
- **`+=`, `-=`** are compound assignments: `a += b` is `a = a + b` with `a`
  evaluated once `[C11 6.5.16.2]`.
- **`M_PI`** is **not** part of C11: `<math.h>` in the standard lists no such macro
  `[C11 7.12]`. MinGW-w64's `math.h` (the file `x86_64-w64-mingw32/include/math.h`
  of the WinLibs GCC) defines it on its line 45, inside an `#if` on its line 39 that
  requires one of several macros, among them `_USE_MATH_DEFINES`. kDOOM's Makefile
  sets `-D_USE_MATH_DEFINES` `[kDOOM Makefile:19]`.
- **A file-scope object without an initializer** (`player_t g_player;`) is a
  **tentative definition** `[C11 6.9.2]`; it has static storage duration and starts as
  all zeros `[C11 6.7.9]` (paragraph 10).

## The code

**`src/player.c` lines 1-40**

```c
/**
 * @file player.c
 * @brief Implementation of the player: movement, weapons, pickups and use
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

#include "player.h"
#include "game.h"
#include "sound.h"
#include "spec.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Eye height above the feet.
#define VIEWHEIGHT 41.0f
```

**`src/player.c` lines 61-62**

```c
player_t g_player;

```

**`src/player.c` lines 479-558**

```c
/**
 * @brief Move one sub-step, sliding along walls
 *
 * @param mo player body
 * @param dx step x
 * @param dy step y
 */
static void slide(mobj_t *mo, float dx, float dy) {
  if (!mobj_try_move(mo, mo->x + dx, mo->y + dy) &&
      !mobj_try_move(mo, mo->x + dx, mo->y))
    mobj_try_move(mo, mo->x, mo->y + dy);
}

/**
 * @brief Add input thrust to the momentum
 *
 * @param mo player body
 * @param cmd input
 * @param k thrust scale (reduced in the air)
 */
static void thrust(mobj_t *mo, const ticcmd_t *cmd, float k) {
  float c = cosf(mo->angle), s = sinf(mo->angle);
  mo->momx += (c * cmd->forward + s * cmd->side) * k;
  mo->momy += (s * cmd->forward - c * cmd->side) * k;
}

/**
 * @brief Move by the current momentum in four sliding sub-steps
 *
 * @param mo player body
 */
static void slide_all(mobj_t *mo) {
  float dx = mo->momx / 4, dy = mo->momy / 4;
  for (int i = 0; i < 4; ++i)
    slide(mo, dx, dy);
}

/**
 * @brief Apply input thrust, move with sliding, and apply friction
 *
 * @param p player
 * @param cmd input
 */
static void move(player_t *p, const ticcmd_t *cmd) {
  mobj_t *mo = p->mo;
  float ox = mo->x, oy = mo->y;
  float f = mo->z <= mo->sector->floor ? 0.90625f : 1.0f;
  thrust(mo, cmd, f < 1.0f ? 1.0f : 0.15f);
  slide_all(mo);
  mo->momx = (mo->x - ox) * f;
  mo->momy = (mo->y - oy) * f;
  spec_move(mo, ox, oy);
}

/**
 * @brief Jump if standing on the floor
 *
 * @param p player
 * @param jump jump pressed
 */
static void jump(player_t *p, bool jump) {
  if (jump && p->mo->z <= p->mo->sector->floor)
    p->mo->momz = 8.0f;
}

/**
 * @brief Gravity, landing and step-up view smoothing
 *
 * @param p player
 */
static void fall(player_t *p) {
  mobj_t *mo = p->mo;
  float floor = mo->sector->floor;
  if (mo->z > floor || mo->momz > 0)
    mo->momz -= 1.0f, mo->z += mo->momz;
  if (mo->z <= floor)
    p->view -= floor - mo->z, mo->z = floor, mo->momz = 0;
  mo->z = fminf(mo->z, mo->sector->ceil - mo->info->height);
}

```

**`src/player.c` lines 615-627**

```c
/**
 * @brief Ease the eye height and set the weapon bob
 *
 * @param p player
 */
static void view_tick(player_t *p) {
  mobj_t *mo = p->mo;
  float goal = mo->health > 0 ? VIEWHEIGHT : 6.0f;
  p->view += (goal - p->view) * 0.25f;
  p->view = fminf(p->view, mo->sector->ceil - 4.0f - mo->z);
  p->bob = fminf((mo->momx * mo->momx + mo->momy * mo->momy) / 4.0f, 16.0f);
}

```

**`src/player.c` lines 669-698**

```c
void player_reset(void) {
  memset(&g_player, 0, sizeof(g_player));
  g_player.health = 100;
  g_player.ammo[0] = 50;
  memcpy(g_player.maxammo, (int[NUM_AMMO]){200, 50, 300, 50},
         sizeof(g_player.maxammo));
  g_player.owned[0] = g_player.owned[1] = true;
  g_player.weapon = 1;
  g_player.wframe = -1;
}

void player_spawn(const thing_t *t) {
  mobj_t *mo = mobj_spawn(T_PLAYER, t->x, t->y, ONFLOOR);
  mo->angle = t->angle * (float)M_PI / 180.0f;
  mo->health = g_player.health;
  g_player.mo = mo;
  g_player.view = VIEWHEIGHT;
  g_player.wframe = -1;
  clear_powers(&g_player);
}

void player_tick(const ticcmd_t *cmd) {
  player_t *p = &g_player;
  if (p->mo->health > 0)
    alive_tick(p, cmd);
  fall(p);
  powers_tick(p);
  view_tick(p);
}

```

## Line by line

### The file comment and the license (lines 1-29)

```c
/**
 * @file player.c
 * @brief Implementation of the player: movement, weapons, pickups and use
```

A Doxygen file comment, like the header's (Chapter 16). `@file player.c` names the
file and `@brief` says it is the **implementation**: the code behind the declarations
in `player.h`.

```c
 * @author Kevin Thomas
 * @date 2026
 *
```

The author, the year, and an empty comment line.

```c
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
```

The MIT License and the copyright line, the same text as every kDOOM file.

```c
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
```

Permission is granted, free of charge, to anyone who obtains a copy of the software
and its documentation...

```c
 * deal in the Software without restriction, including without limitation the
```

...to deal in the software without restriction...

```c
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
```

...including the right to use, copy, modify, merge, publish, distribute, sublicense
and sell, subject to the condition that follows.

```c
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
```

The condition: keep the notice in all copies.

```c
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
```

No warranty...

```c
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
```

...no liability...

```c
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

...in any case. ` */` closes the comment.

```c

```

Blank line.

### The includes (lines 30-38)

```c
#include "player.h"
```

The file's own header first. It brings `ticcmd_t`, `player_t`, `weapon_t`, and through
it `map.h` and `mobj.h`. Including your own header first proves that the header
compiles on its own.

```c
#include "game.h"
```

`game.h` (Chapter 33) gives `TICRATE` and `g_skill`, the skill level. Chapter 19 uses
both.

```c
#include "sound.h"
```

`sound.h` (Chapter 25) gives `sound_play`, used for weapon and pickup sounds.

```c
#include "spec.h"
```

`spec.h` (Chapter 20) gives `spec_move`, which this chapter calls after every move,
and `spec_use`, used in Chapter 19.

```c
#include <ctype.h>
```

`<ctype.h>` gives `islower` `[C11 7.4.1.7]`, used by the weapon code (Chapter 18).

```c
#include <math.h>
```

`<math.h>` gives `cosf`, `sinf`, `fminf` and `fabsf` `[C11 7.12]`, and on MinGW with
`_USE_MATH_DEFINES`, `M_PI`.

```c
#include <stdlib.h>
```

`<stdlib.h>` gives `rand` `[C11 7.22.2.1]` (Chapter 18).

```c
#include <string.h>
```

`<string.h>` gives `memset` and `memcpy`, used by `player_reset` in this chapter.

```c

```

Blank line.

### `VIEWHEIGHT` (lines 39-40)

```c
// Eye height above the feet.
#define VIEWHEIGHT 41.0f
```

The eye is 41 map units above the feet, Doom's `VIEWHEIGHT` `(41*FRACUNIT)`
`[DOOM p_local.h:34]`. The player's body is 56 units tall `[kDOOM src/info.c:57-58]`,
so the eye is 15 units below the top of the head. The `f` suffix makes `41.0f` a
`float` constant instead of a `double` `[C11 6.4.4.2]`. The next defines, lines 41-44,
belong to Chapters 19 and 18.

### `g_player` (lines 61-62)

```c
player_t g_player;

```

This is the **definition** of the global that `player.h` declares with `extern`. It
has no initializer, so it is a tentative definition `[C11 6.9.2]` and, being at file
scope, it has static storage duration: it exists for the whole run of the program and
starts with every member zero (pointers null, numbers 0, bools false)
`[C11 6.7.9]` (paragraph 10). It has no `static` keyword, so other files can reach
it by name `[C11 6.2.2]`. Line 62 is blank. (Lines 63-73 are the weapon table,
Chapter 18.)

### `slide` (lines 479-491)

```c
/**
 * @brief Move one sub-step, sliding along walls
 *
```

The Doxygen comment for a `static` function is in the `.c` file, because `static`
functions are not in the header. "Move one sub-step, sliding along walls". `mo` is the
player's body; `dx`, `dy` is the step in map units.

```c
 * @param mo player body
 * @param dx step x
 * @param dy step y
```

Line 482, `@param mo`, documents the parameter `mo`: "player body"; line 483, `@param dx`, documents the parameter `dx`: "step x"; line 484, `@param dy`, documents the parameter `dy`: "step y".

```c
 */
```

Line 485, ` */`, closes the Doxygen comment.

```c
static void slide(mobj_t *mo, float dx, float dy) {
```

`static` gives the function **internal linkage**: its name is visible only inside
`player.c` `[C11 6.2.2]`. It returns nothing (`void`).

```c
  if (!mobj_try_move(mo, mo->x + dx, mo->y + dy) &&
```

First try: the whole step, to `(x + dx, y + dy)`. `mobj_try_move` (Chapter 13) returns
`true` and moves the body if nothing blocks the new position (a wall, a step higher
than 24 units, a gap too low, a solid object), and returns `false` without moving
otherwise. `!` turns `true` into 0 and `false` into 1 `[C11 6.5.3.3]`.

```c
      !mobj_try_move(mo, mo->x + dx, mo->y))
```

`&&` evaluates its right side only if the left side is true `[C11 6.5.13]`. So the
second try happens only if the first failed: move in x alone, `(x + dx, y)`.

```c
    mobj_try_move(mo, mo->x, mo->y + dy);
}
```

If both failed, try y alone, `(x, y + dy)`. If that fails too, the body stays where it
is. The closing brace ends the function.

This is how the player slides along a wall. Suppose the player runs diagonally north-east
into a wall that runs east-west: `dx = 3`, `dy = 3`. The full step would cross the
wall, so it fails. The x-only step runs along the wall and succeeds. The body moves 3
units east and none north: it slides. Doom's `P_SlideMove` traces the exact wall
direction instead; kDOOM's three tries are simpler and slide only along the x and y
axes.

```c

```

Blank line.

### `thrust` (lines 492-504)

```c
/**
 * @brief Add input thrust to the momentum
 *
```

"Add input thrust to the momentum". `k` scales the thrust: 1 on the ground, 0.15 in
the air.

```c
 * @param mo player body
 * @param cmd input
 * @param k thrust scale (reduced in the air)
```

Line 495, `@param mo`, documents the parameter `mo`: "player body"; line 496, `@param cmd`, documents the parameter `cmd`: "input"; line 497, `@param k`, documents the parameter `k`: "thrust scale (reduced in the air)".

```c
 */
```

Line 498, ` */`, closes the Doxygen comment.

```c
static void thrust(mobj_t *mo, const ticcmd_t *cmd, float k) {
```

Line 499 is the function header. `thrust` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `mobj_t *mo`, `const ticcmd_t *cmd`, `float k`.

`const ticcmd_t *cmd`: the function reads the ticcmd through the pointer and cannot
change it `[C11 6.7.3]`.

```c
  float c = cosf(mo->angle), s = sinf(mo->angle);
```

`c` and `s` are the cosine and sine of the facing angle. Together they form the unit
vector `(c, s)` that points where the player looks (Preamble 21). The vector that
points to the player's **right** is `(s, -c)`: turning `(c, s)` a quarter turn
clockwise.

```c
  mo->momx += (c * cmd->forward + s * cmd->side) * k;
  mo->momy += (s * cmd->forward - c * cmd->side) * k;
```

The momentum grows by `forward` times the forward vector plus `side` times the right
vector, scaled by `k`:

```
momx += (c * forward + s * side) * k
momy += (s * forward - c * side) * k
```

Example: the player faces north, `angle = pi/2`, so `c = 0` and `s = 1`. Running
forward, `forward = 1.56`, `side = 0`: `momx += 0`, `momy += 1.56`, a push north.
Strafing right, `forward = 0`, `side = 1.248`: `momx += 1.248`, `momy += 0`, a push
east, which is the right-hand side when facing north. Doom does the same with two
calls to `P_Thrust`, the second at `angle - ANG90` `[DOOM p_user.c:164]`.

```c
}
```

The function ends.

```c

```

Blank line.

### `slide_all` (lines 505-515)

```c
/**
 * @brief Move by the current momentum in four sliding sub-steps
 *
```

"Move by the current momentum in four sliding sub-steps".

```c
 * @param mo player body
 */
```

Line 508, `@param mo`, documents the parameter `mo`: "player body"; line 509, ` */`, closes the Doxygen comment.

```c
static void slide_all(mobj_t *mo) {
```

A `static` function, private to the file, that takes the player's body and returns
nothing.

```c
  float dx = mo->momx / 4, dy = mo->momy / 4;
```

One quarter of the momentum per sub-step. At top speed (about 16.6 units per tick)
each sub-step is about 4 units. Small steps keep a fast body from jumping straight
over a thin wall, and they make sliding smoother: if the second sub-step hits a wall,
the third and fourth can still slide along it.

```c
  for (int i = 0; i < 4; ++i)
    slide(mo, dx, dy);
```

A `for` loop `[C11 6.8.5.3]` runs `slide` four times. `++i` adds one to `i`
`[C11 6.5.3.1]`.

```c
}

```

The function ends; blank line.

### `move` (lines 516-532)

```c
/**
 * @brief Apply input thrust, move with sliding, and apply friction
 *
```

"Apply input thrust, move with sliding, and apply friction".

```c
 * @param p player
 * @param cmd input
 */
```

Line 519, `@param p`, documents the parameter `p`: "player"; line 520, `@param cmd`, documents the parameter `cmd`: "input"; line 521, ` */`, closes the Doxygen comment.

```c
static void move(player_t *p, const ticcmd_t *cmd) {
  mobj_t *mo = p->mo;
```

Line 522 is the function header. `move` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`, `const ticcmd_t *cmd`.

`mo` is a short name for the body, `p->mo`. `->` reaches a member through a pointer
`[C11 6.5.2.3]`.

```c
  float ox = mo->x, oy = mo->y;
```

Remember where the body started this tick. Lines 528-530 need it.

```c
  float f = mo->z <= mo->sector->floor ? 0.90625f : 1.0f;
```

`f` is the friction factor: `0.90625` (Doom's `FRICTION`) when the feet are on the
floor, `1.0` (no friction) in the air. The feet are on the floor when
`mo->z <= mo->sector->floor`; `sector` is the sector under the body's center, kept up
to date by `mobj_try_move`.

```c
  thrust(mo, cmd, f < 1.0f ? 1.0f : 0.15f);
```

Thrust, scaled by 1 on the floor and 0.15 in the air (`f < 1.0f` means "on the
floor"). Doom gives no thrust at all in the air `[DOOM p_user.c:160-164]`; kDOOM
allows a little steering during a jump.

```c
  slide_all(mo);
```

Move by the momentum in four sliding sub-steps.

```c
  mo->momx = (mo->x - ox) * f;
  mo->momy = (mo->y - oy) * f;
```

The new momentum is the distance the body **actually** moved, times friction. This
one rule does two things. On open ground it is plain friction, `mom * 0.90625`. Against
a wall it also removes the blocked part: if the body slid east along a wall and
did not move north at all, `momy` becomes 0. So momentum never builds up while the
player pushes into a wall. Doom gets the same effect inside `P_SlideMove`.

```c
  spec_move(mo, ox, oy);
}
```

`spec_move` (Chapter 24) checks every linedef crossed by the line from `(ox, oy)` to
the new position and triggers walk-over specials: doors that open when you walk in,
lifts, teleporters, exits. The function ends.

```c

```

Blank line.

### `jump` (lines 533-543)

```c
/**
 * @brief Jump if standing on the floor
 *
```

"Jump if standing on the floor". The parameter is called `jump`, the same as the
function; inside the function the parameter hides the function name
`[C11 6.2.1]`, which is fine because the body never calls `jump`.

```c
 * @param p player
 * @param jump jump pressed
 */
```

Line 536, `@param p`, documents the parameter `p`: "player"; line 537, `@param jump`, documents the parameter `jump`: "jump pressed"; line 538, ` */`, closes the Doxygen comment.

```c
static void jump(player_t *p, bool jump) {
```

Line 539 is the function header. `jump` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`, `bool jump`.

Jump only if Space was pressed this tick **and** the feet are on the floor. Without
the second test the player could jump again in mid-air.

```c
  if (jump && p->mo->z <= p->mo->sector->floor)
    p->mo->momz = 8.0f;
}
```

An upward speed of 8 map units per tick. `fall`, below, then takes 1 away every tick.
The function ends.

Doom has no jump. kDOOM adds it because levels made in a map editor often
expect it. The jump is a deliberate difference, and the next worked example shows
exactly how high it goes.

```c

```

Blank line.

### `fall` (lines 544-558)

```c
/**
 * @brief Gravity, landing and step-up view smoothing
 *
```

"Gravity, landing and step-up view smoothing".

```c
 * @param p player
 */
```

Line 547, `@param p`, documents the parameter `p`: "player"; line 548, ` */`, closes the Doxygen comment.

```c
static void fall(player_t *p) {
  mobj_t *mo = p->mo;
  float floor = mo->sector->floor;
```

Line 549 is the function header. `fall` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`.

Short names for the body and for the height of the floor under it.

```c
  if (mo->z > floor || mo->momz > 0)
    mo->momz -= 1.0f, mo->z += mo->momz;
```

If the body is above the floor, or it is moving up (it just jumped), apply gravity
and move: `momz` drops by 1 (Doom's `GRAVITY`, one unit per tick per tick
`[DOOM p_local.h:53]`), then `z` moves by `momz`. The comma operator runs the two
assignments in order `[C11 6.5.17]`. The test `|| mo->momz > 0` matters on the
first tick of a jump: the feet are still on the floor, but the body must rise.

```c
  if (mo->z <= floor)
    p->view -= floor - mo->z, mo->z = floor, mo->momz = 0;
```

If the feet are at or below the floor, land: put the feet on the floor and stop the
vertical speed. Before that, `p->view -= floor - mo->z` lowers the eye by how far the
feet were below the floor. That is the step-up smoothing:

- **Walking up a step.** `mobj_try_move` moves the body onto a step 16 units higher
  without changing `z`. Now `floor - mo->z = 16`. The eye drops from 41 to 25, so the
  camera's height in the world (`z + view`) does not jump. Then the feet are put on
  the step.
- **Landing.** The body overshoots the floor by up to one tick of falling. That small
  amount is taken from the eye too, a little "squat" on landing (Doom does a stronger
  squat for hard landings `[DOOM p_mobj.c:299-307]`).

`view_tick` then eases the eye back to 41.

```c
  mo->z = fminf(mo->z, mo->sector->ceil - mo->info->height);
```

Keep the head under the ceiling: the feet may be at most `ceil - height`, where
`height` is 56 for the player. `fminf` returns the smaller value `[C11 7.12.12.3]`.
A jump into a low ceiling stops there. The vertical speed is not cleared, so the body
stays pressed to the ceiling until gravity turns `momz` negative.

```c
}

```

The function ends; blank line.

### A worked example: a jump

The player stands on a floor at height 0 and presses Space. In the tick of the press,
`jump` sets `momz = 8` and then `fall` runs (it runs every tick, after `jump`;
see `player_tick` and Chapter 19's `alive_tick`):

| Tick | `momz` after `-= 1` | `z` |
|------|---------------------|-----|
| 0 (press) | 7 | 7 |
| 1 | 6 | 13 |
| 2 | 5 | 18 |
| 3 | 4 | 22 |
| 4 | 3 | 25 |
| 5 | 2 | 27 |
| 6 | 1 | 28 |
| 7 | 0 | 28 |
| 8 | -1 | 27 |
| 9 | -2 | 25 |
| 10 | -3 | 22 |
| 11 | -4 | 18 |
| 12 | -5 | 13 |
| 13 | -6 | 7 |
| 14 | -7 | 0, lands, `momz = 0` |

The jump peaks at 28 units and lasts 15 ticks, `15 / 35 = 0.43` seconds. The highest
step `mobj_try_move` climbs is measured from the current `z`
(`bot - mo->z > MAXSTEP`, `MAXSTEP` 24 `[kDOOM src/mobj.c:43]`,
`[kDOOM src/mobj.c:129]`), so in mid-jump the player can get onto ledges that are
too high to walk onto.

### A worked example: stepping off a ledge

The player walks off a ledge 24 units high. The feet are at `z = 24` over a floor at
0:

| Tick | `momz` | `z` |
|------|--------|-----|
| 0 | -1 | 23 |
| 1 | -2 | 21 |
| 2 | -3 | 18 |
| 3 | -4 | 14 |
| 4 | -5 | 9 |
| 5 | -6 | 3 |
| 6 | -7 | -4: lands; `view` = 41 - 4 = 37; `z` = 0 |

The 4 units of overshoot become a 4-unit dip of the eye, which `view_tick` then eases
back.

### `view_tick` (lines 615-627)

(Lines 559-614, use and power-ups, are in Chapter 19.)

```c
/**
 * @brief Ease the eye height and set the weapon bob
 *
```

"Ease the eye height and set the weapon bob".

```c
 * @param p player
 */
```

Line 618, `@param p`, documents the parameter `p`: "player"; line 619, ` */`, closes the Doxygen comment.

```c
static void view_tick(player_t *p) {
  mobj_t *mo = p->mo;
```

Line 620 is the function header. `view_tick` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`.

Short name for the body.

```c
  float goal = mo->health > 0 ? VIEWHEIGHT : 6.0f;
```

The eye height the view should move toward: 41 while alive, 6 when dead (the camera
sinks to the floor, Doom's dead view height `6*FRACUNIT` `[DOOM p_user.c:190-194]`).

```c
  p->view += (goal - p->view) * 0.25f;
```

Move a quarter of the remaining distance each tick. After a 16-unit step the eye is at
25; then it goes 29, 32, 34.25, 35.94, 37.20, 38.15, ... approaching 41 quickly at
first and then more slowly. When the player dies the eye goes 41, 32.25, 25.69,
20.77, ... toward 6. A step of a quarter of the remaining distance is a simple
**exponential ease**; Doom uses a different ramp built from `deltaviewheight`
`[DOOM p_user.c:115-135]`.

```c
  p->view = fminf(p->view, mo->sector->ceil - 4.0f - mo->z);
```

Keep the eye at least 4 units below the ceiling, as Doom does
`[DOOM p_user.c:139-140]`. `mo->sector->ceil - 4.0f - mo->z` is the largest eye height
that fits.

```c
  p->bob = fminf((mo->momx * mo->momx + mo->momy * mo->momy) / 4.0f, 16.0f);
```

The weapon bob: the squared speed divided by 4, at most 16. This is Doom's formula:
`bob = momx*momx + momy*momy`, `bob >>= 2`, capped at `MAXBOB` `[DOOM p_user.c:88-95]`
where `MAXBOB` is `0x100000`, 16 units `[DOOM p_user.c:49]`. At walking speed the
momentum settles near 7.54 and `7.54^2 / 4 = 14.2`; running, it is capped at 16.
The status bar swings the weapon by `bob` (Chapter 32) `[kDOOM src/hud.c:193]`. Doom
also bobs the camera by half of it `[DOOM p_user.c:108-109]`; kDOOM does not.

```c
}

```

The function ends; blank line. (Lines 628-668 are Chapter 19.)

### `player_reset` (lines 669-679)

The public functions have no Doxygen block in the `.c` file: their documentation is in
`player.h` (Chapter 16), the kDOOM rule for public functions.

```c
void player_reset(void) {
```

No `static`: this function has external linkage and is declared in `player.h`.

```c
  memset(&g_player, 0, sizeof(g_player));
```

Set every byte of `g_player` to 0 `[C11 7.24.6.1]`. `&g_player` is its address
`[C11 6.5.3.2]`; `sizeof(g_player)` is its size in bytes, 128 `[C11 6.5.3.4]`. With
GCC on the machines kDOOM targets, all-zero bytes mean 0 for every number, `false`
for every `bool` and a null pointer for `mo`. So: no armor, no ammo, no weapons, no
keys, no power-ups, god mode off.

```c
  g_player.health = 100;
  g_player.ammo[0] = 50;
```

Full health and 50 bullets, as in Doom's `G_PlayerReborn`: `p->health = MAXHEALTH`
and `p->ammo[am_clip] = 50` `[DOOM g_game.c:824]`, `[DOOM g_game.c:828]`.

```c
  memcpy(g_player.maxammo, (int[NUM_AMMO]){200, 50, 300, 50},
         sizeof(g_player.maxammo));
```

The ammo limits. `(int[NUM_AMMO]){200, 50, 300, 50}` is a **compound literal**: an
unnamed array of four `int` created on the spot `[C11 6.5.2.5]`. `memcpy` copies
`sizeof(g_player.maxammo)` bytes (4 `int` = 16 bytes) from it into `maxammo`
`[C11 7.24.2.1]`. You cannot assign one array to another with `=` in C, so a copy is
the way to fill an array in one statement. The values are Doom's `maxammo`
`[DOOM p_inter.c:58]`, copied in `[DOOM g_game.c:830-831]`.

```c
  g_player.owned[0] = g_player.owned[1] = true;
```

The player owns the fist (0) and the pistol (1). `a = b = true` assigns right to left:
`b = true` first, and its value, `true`, is then assigned to `a` `[C11 6.5.16]`.
Doom: `[DOOM g_game.c:826-827]`.

```c
  g_player.weapon = 1;
```

The pistol is in hand, as in Doom `[DOOM g_game.c:825]`.

```c
  g_player.wframe = -1;
}
```

`wframe = -1`: the weapon is ready, not in the middle of firing. The function ends.

```c

```

Blank line.

### `player_spawn` (lines 680-689)

```c
void player_spawn(const thing_t *t) {
  mobj_t *mo = mobj_spawn(T_PLAYER, t->x, t->y, ONFLOOR);
```

Line 680 is the function header of `player_spawn`, the public function declared in `player.h` (no `static`); it returns `void` and takes `const thing_t *t`.

Create the body: a map object of type `T_PLAYER` (1, the DoomEd number of the player 1
start `[kDOOM src/info.h:95]`) at the thing's position, standing on the floor
(`ONFLOOR` asks `mobj_spawn` to put the feet on the sector floor
`[kDOOM src/mobj.c:773-774]`). `game.c` calls this while the map's things are being
spawned, right after the object pool was cleared, so there is always a free slot.

```c
  mo->angle = t->angle * (float)M_PI / 180.0f;
```

Map things store their angle in degrees; the game uses radians. `t->angle * pi / 180`:
a start facing 90 degrees gets `90 * 3.14159 / 180 = 1.5708` radians. `(float)M_PI`
converts the `double` constant to `float` `[C11 6.5.4]`. Doom rounds the angle down to
a multiple of 45 degrees, `ANG45 * (mthing->angle/45)` `[DOOM p_mobj.c:671]`; kDOOM
keeps the exact angle.

```c
  mo->health = g_player.health;
```

The new body gets the health the player carried from the last map (100 on a new
game). Doom: `mobj->health = p->health` `[DOOM p_mobj.c:673]`.

```c
  g_player.mo = mo;
```

Remember the body.

```c
  g_player.view = VIEWHEIGHT;
```

Eye at full height. Doom: `p->viewheight = VIEWHEIGHT` `[DOOM p_mobj.c:683]`.

```c
  g_player.wframe = -1;
```

The weapon is ready. If the player was in the middle of a firing animation when it
crossed the exit, the animation is cancelled.

```c
  clear_powers(&g_player);
}
```

`clear_powers` (Chapter 19) takes away keys and power-ups: each map is started without
them. Doom does the same when a level is finished, in `G_PlayerFinishLevel`
`[DOOM g_game.c:785-786]`. The function ends.

```c

```

Blank line.

### `player_tick` (lines 690-698)

```c
void player_tick(const ticcmd_t *cmd) {
  player_t *p = &g_player;
```

Line 690 is the function header of `player_tick`, the public function declared in `player.h` (no `static`); it returns `void` and takes `const ticcmd_t *cmd`.

`p` is a pointer to the one player, so the rest of the file can pass a `player_t *`
around instead of naming the global.

```c
  if (p->mo->health > 0)
    alive_tick(p, cmd);
```

Only a living player reads input: turning, moving, jumping, firing, picking up items
and using lines are all in `alive_tick` (Chapter 19). A dead player ignores the
ticcmd. (`game.c` looks at `cmd->use` itself to restart the map after death
`[kDOOM src/game.c:158-159]`.)

```c
  fall(p);
```

Gravity runs for the living and the dead: a player killed in mid-air still falls.

```c
  powers_tick(p);
```

Count down power-ups and screen tints (Chapter 19).

```c
  view_tick(p);
}
```

Ease the eye and compute the bob. The function ends.

So one tick of the player is, in order:

```
turn  ->  move (thrust, slide, friction, walk-over lines)  ->  jump
      ->  weapon  ->  pickups  ->  use                       (alive only)
fall  ->  powers  ->  view
```

```c

```

Blank line. (Lines 699-707, `player_absorb`, are in Chapter 19.)

## How it fits

- `game.c` calls `player_reset` when a new game starts (`game_new`) and when the
  player restarts after dying (`restart`) `[kDOOM src/game.c:148]`,
  `[kDOOM src/game.c:153]`.
- `game.c` calls `player_spawn` for the player 1 start of every map it loads
  `[kDOOM src/game.c:67-68]`. A map without one fails to load
  (`g_player.mo != NULL` `[kDOOM src/game.c:89]`).
- `game.c` calls `player_tick` first in every tick, then runs every other object
  `[kDOOM src/game.c:160-161]`.
- Movement calls `mobj_try_move` (Chapter 13) for collisions and `spec_move`
  (Chapter 24) for walk-over lines.
- `main.c` puts the camera at `mo->z + g_player.view`, interpolated between ticks
  `[kDOOM src/main.c:620]`, `[kDOOM src/main.c:646]`, and `hud.c` swings the
  weapon by `g_player.bob`.

## Checkpoint

You can now:

- explain thrust, momentum and friction, and compute the top running speed,
- explain why friction is applied to the distance actually moved,
- trace a jump tick by tick,
- explain how a step up lowers the eye and how `view_tick` eases it back,
- describe what `player_reset`, `player_spawn` and `player_tick` do and who calls them,
- list the deliberate differences from Doom's movement.

`player.c` does not compile yet: `alive_tick`, `powers_tick`, `clear_powers` and the
other functions of Chapters 18 and 19 are still missing.

## Exercises

1. With Shift held (walking, `forward = 0.78`), what is the top distance moved per
   tick on the floor?
2. In `move`, why is the friction factor `1.0` in the air?
3. Change `jump` to give `momz = 10`. How high does the jump go and how many ticks does
   it last?
4. The player faces west (`angle = pi`) and presses only D (strafe right, running).
   Which way does the momentum grow?
5. The player walks up a 24-unit step. What is `view` right after `fall`, and after the
   `view_tick` of the same tick?
6. Why does `slide` try the x-only step before the y-only step? Does the order matter?
7. Why does `player_spawn` set `wframe = -1`?
8. In Doom a player standing on a lift that moves down keeps its feet on the floor.
   Look at `fall`: what happens in kDOOM when the floor drops by 8 units in one tick?

## Answers

1. `v = 0.78 * 0.90625 / 0.09375 = 7.54`, distance `7.54 + 0.78 = 8.32` units per tick.
2. Doom has no friction in the air `[DOOM p_mobj.c:204-205]`; a jumping body keeps its
   horizontal speed until it lands.
3. `momz` goes 9, 8, ..., 1, 0: `z` peaks at `9+8+...+1 = 45`. Going down it falls
   -1 ... -9 to 0. Counting like the table: ticks 0-9 going up and level (10 ticks),
   then 9 ticks down: 19 ticks.
4. `c = cos(pi) = -1`, `s = sin(pi) = 0`. `momx += (0 + 0 * 1.248)`, `momy += (0 - (-1) * 1.248) = +1.248`:
   north, which is the right-hand side when facing west.
5. `view = 41 - 24 = 17` after `fall`; `view_tick` makes it `17 + (41 - 17) * 0.25 = 23`.
6. It tries x first only because it has to try one first. For a wall that runs exactly
   north-south or east-west only one of the two can succeed, so the order does not
   matter. For a diagonal wall both may succeed, and then x wins.
7. A body is new on every map; if the previous map ended in the middle of a firing
   animation, the frame counter would continue on the new map. Setting it to -1 makes
   the weapon ready.
8. The feet are now 8 units above the floor, so `mo->z > floor` and gravity starts:
   `momz` -1, then -2, ... The player falls the 8 units in 4 ticks (1, 3, 6, 10) and
   lands with a 2-unit overshoot. It does not stay glued to the floor.

> **Next:** [Chapter 18 - Weapons](chapter-18-weapons.md)
