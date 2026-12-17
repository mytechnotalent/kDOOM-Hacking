# Chapter 20 - spec.h and the Specials Table

> **Before you start:** [Chapter 19 - Pickups, Power-ups and Use](chapter-19-pickups-powerups-use.md)
>
> **Goal:** write the public header of the specials module and the top of `spec.c`:
> the constants, the record types, the table that describes every supported vanilla
> linedef action as one row of data, and the small helper functions that every action
> in the next chapters shares.
>
> **Files:** `src/spec.h` lines 1-88; `src/spec.c` lines 1-201, 203-326 and 594-668.

## What you'll build

Doom maps are not frozen. Doors slide up, lifts drop, floors rise to make stairs,
ceilings come down to crush you, lights go out. All of this is driven by numbers that
the map maker typed into the map: a **linedef special** on a wall line and a **tag**
that points at the sectors to move. This chapter builds the part of kDOOM that turns
those numbers into meaning:

- `src/spec.h`, the six public functions the rest of the game calls (load, tick, use,
  walk over, shoot, boss death).
- The first 201 lines of `src/spec.c`: the license, the includes, two size limits, the
  list of action **kinds** (`K_DOOR`, `K_LIFT`, ...), the `mover_t` record that moves a
  floor or ceiling, the `special_t` record that describes one linedef special, the
  boss-death rules, the file-scope state, and the **specials table**: 138 rows, one per
  supported special number and trigger type.
- Thirteen small `static` helper functions: where a sector's sound comes from, the
  lowest or highest neighbouring floor or ceiling, the next higher floor, finding and
  starting a mover, finding something to crush, finding a neighbouring sector,
  measuring lower textures and finding a neighbouring light level.

Chapter 21 then writes the mover engine plus doors and lifts, Chapter 22 every floor,
ceiling, crusher and stair action, Chapter 23 the light actions and sector effects, and
Chapter 24 the triggers that read this table.

## New idea: specials as data

### What a special is

Recall from Preamble 22 and Chapter 7 the parts of a map:

- A **sector** is an area of the map with one floor height, one ceiling height, one
  light level, a floor picture (a **flat**) and a ceiling flat. In kDOOM it is a
  `sector_t` (`[kDOOM src/map.h:65]`).
- A **linedef** is a line between two vertices: a wall, or the border between two
  sectors. In kDOOM it is a `line_t` (`[kDOOM src/map.h:86]`). A linedef with a sector
  on both sides is **two-sided**; its `back` pointer is not `NULL`.
- Every linedef has three numbers the map maker sets: `flags`, `special` and `tag`
  (`[kDOOM src/map.h:88]`). Every sector has a `special` and a `tag`
  (`[kDOOM src/map.h:67]`).

The linedef **special** (also called the line's *action*) is a number that says what
happens when the line is triggered. Special `1` is "a door that opens when you press
use on it, waits, and closes". Special `88` is "a lift that lowers when something walks
over this line". The linedef **tag** is a number that says *which* sectors are acted on:
every sector whose own `tag` equals the line's `tag`. A tag is just a matching label: a
switch with tag 5 moves every sector with tag 5.

A **trigger** is the way a line is set off. Vanilla Doom has four:

| Letter | Name | How it fires | Which sector moves |
|--------|------|--------------|--------------------|
| `U` | Use (manual) | The player presses use facing the line | The sector on the line's **back** side, no tag needed |
| `S` | Switch | The player presses use facing the line | Every sector with the line's tag |
| `W` | Walk | Something crosses the line | Every sector with the line's tag |
| `G` | Gun | A bullet hits the line | Every sector with the line's tag |

The original Doom moves the sector behind a manual door line, not a tagged one: in
`EV_VerticalDoor` it takes `sides[line->sidenum[side^1]].sector` with `side = 0`, that
is the sector of the second (back) sidedef `[DOOM p_doors.c:364]`, `[DOOM p_doors.c:413]`.

A special is either **once** or **repeatable**. A once special clears the line's
special to 0 after it fires, so the line is dead afterwards. The original does this
with `line->special = 0;` after each once action, for example
`[DOOM p_spec.c:546]`. A repeatable special stays.

Some door specials need a **key**: 26 is a blue door, 27 yellow, 28 red
`[DOOM p_doors.c:371]`, `[DOOM p_doors.c:384]`, `[DOOM p_doors.c:398]`.

Some specials are **fast** ("blazing" doors, "turbo" floors): the same action at a
higher speed.

### How the original Doom stored them

The original Doom does not have a table. It has three long `switch` statements:

- `P_CrossSpecialLine` for walk-over lines `[DOOM p_spec.c:492]`, with one `case` per
  special number starting at `[DOOM p_spec.c:539]`.
- `P_UseSpecialLine` for use and switch lines `[DOOM p_switch.c:276]`.
- `P_ShootSpecialLine` for gun lines `[DOOM p_spec.c:959]`.

Each `case` calls a function such as `EV_DoDoor`, `EV_DoFloor`, `EV_DoPlat` or
`EV_DoCeiling` with a *type* constant, and then clears the special if it is a once
line. For example special 2, "open door" when walked over:

```c
      case 2:
	// Open Door
	EV_DoDoor(line,open);
	line->special = 0;
	break;
```

(`[DOOM p_spec.c:543]` to `[DOOM p_spec.c:547]`.)

kDOOM flips this around. Every special becomes **one row of data**: its number, its
trigger letter, the *kind* of action, whether it repeats, whether it is fast, and which
key it needs. One small function (Chapter 24) finds the row for a line and trigger, and
calls the action function for that kind from an array of function pointers. Adding a
special means adding one row. Reading the table tells you everything kDOOM supports.

### Tics, units and speeds

Doom runs its world at 35 **tics** per second: `#define TICRATE 35`
`[DOOM doomdef.h:122]`. kDOOM uses the same rate, `#define TICRATE 35`
(`[kDOOM src/game.h:41]`), and counts tics in `g_tic` (`[kDOOM src/game.h:44]`).

Heights are in map **units** (the same units as vertex coordinates; the player is 56
units tall, `56*FRACUNIT, // height` `[DOOM info.c:1126]`). The original stores heights in **fixed point**: an `int` where the low 16
bits are the fraction, `#define FRACBITS 16` and `#define FRACUNIT (1<<FRACBITS)`
`[DOOM m_fixed.h:35]`, `[DOOM m_fixed.h:36]`. So `FRACUNIT` means "1 unit". kDOOM uses
`float` heights instead (`[kDOOM src/map.h:66]`), so a speed of `FRACUNIT` per tic
becomes `1.0f` per tic.

The original speeds, all in units per tic:

| Constant | Value | Meaning | Source |
|----------|-------|---------|--------|
| `VDOORSPEED` | `FRACUNIT*2` = 2 | door speed | `[DOOM p_spec.h:364]` |
| `VDOORWAIT` | 150 | tics an open door waits | `[DOOM p_spec.h:365]` |
| `PLATWAIT` | 3 | seconds a lift waits | `[DOOM p_spec.h:304]` |
| `PLATSPEED` | `FRACUNIT` = 1 | platform base speed | `[DOOM p_spec.h:305]` |
| `CEILSPEED` | `FRACUNIT` = 1 | ceiling speed | `[DOOM p_spec.h:516]` |
| `FLOORSPEED` | `FRACUNIT` = 1 | floor speed | `[DOOM p_spec.h:600]` |

A blazing door moves at `VDOORSPEED * 4` = 8 `[DOOM p_doors.c:325]`. A lift moves at
`PLATSPEED * 4` = 4, a blazing lift at `PLATSPEED * 8` = 8, and waits `35*PLATWAIT` =
105 tics `[DOOM p_plats.c:208]`, `[DOOM p_plats.c:221]`, `[DOOM p_plats.c:215]`. You
will see these exact numbers in Chapters 21 and 22.

A worked example: a door sector whose ceiling is at 0 and whose lowest neighbouring
ceiling is at 72 opens to `72 - 4 = 68` `[DOOM p_doors.c:497]`,
`[DOOM p_doors.c:498]`. At 2 units per tic it needs `68 / 2 = 34` tics, just under one
second. It then waits 150 tics (about 4.3 seconds) and takes another 34 tics to close.

### Movers instead of thinkers

The original creates a **thinker** for each moving sector: a block of memory
allocated with `Z_Malloc` and linked into a list, for example
`door = Z_Malloc (sizeof(*door), PU_LEVSPEC, 0);` `[DOOM p_doors.c:284]`. The sector
remembers it in `specialdata` (`[DOOM r_defs.h:130]`), and a sector whose
`specialdata` is set is skipped by new actions:

```c
	if (sec->specialdata)
	    continue;
```

(`[DOOM p_doors.c:278]`, `[DOOM p_doors.c:279]`.)

kDOOM keeps all moving planes in one fixed array of 128 **movers**, `mover_t`, and
marks a moving sector with the `bool busy` field of `sector_t`
(`[kDOOM src/map.h:71]`). There are no separate door, platform, floor and ceiling
records: one `mover_t` moves one **plane** (a floor or a ceiling) toward a target
height, optionally waits, and optionally comes back. The flags in it say how it behaves
when something is in the way. Chapter 21 writes the code that runs movers.

### Neighbours

Many actions need "the lowest floor around this sector" or "the highest ceiling around
this sector". A **neighbour** of a sector is a sector on the other side of one of its
two-sided linedefs. The original walks the sector's own list of lines and uses
`getNextSector`, which returns `NULL` for a one-sided line and otherwise the sector on
the other side `[DOOM p_spec.c:251]` to `[DOOM p_spec.c:261]`. It has one function per
question: `P_FindLowestFloorSurrounding` `[DOOM p_spec.c:270]`,
`P_FindHighestFloorSurrounding` `[DOOM p_spec.c:297]`, `P_FindNextHighestFloor`
`[DOOM p_spec.c:329]`, `P_FindLowestCeilingSurrounding` `[DOOM p_spec.c:382]`,
`P_FindHighestCeilingSurrounding` `[DOOM p_spec.c:407]`.

kDOOM's sectors do not keep a list of their lines, so its helpers walk **all** linedefs
of the map and ask `map_other` (`[kDOOM src/map.h:189]`), which is:

```c
sector_t *map_other(const line_t *l, const sector_t *s) {
  return l->front == s ? l->back : l->back == s ? l->front : NULL;
}
```

(`[kDOOM src/map.c:225]` to `[kDOOM src/map.c:227]`.) It returns the sector on the
other side of `l` from `s`, or `NULL` when `l` does not touch `s` or is one-sided
(its `back` is `NULL`). A map like E1M1 has a few hundred linedefs, so a loop over all
of them is cheap, and the actions only run when a line is triggered.

kDOOM folds the five "find" functions into two: `neighbor` (lowest or highest, floor
or ceiling) and `next_floor`.

## The code

### src/spec.h lines 1-88

```c
/**
 * @file spec.h
 * @brief Header for map specials: doors, lifts, floors, crushers, teleports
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

#ifndef SPEC_H
#define SPEC_H

#include "map.h"
#include "mobj.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Reset movers and light effects for a freshly loaded map
 */
void spec_load(void);

/**
 * @brief Run movers, light effects, damaging floors and animations
 */
void spec_tick(void);

/**
 * @brief Player or monster pressed use on (or bumped into) a linedef
 *
 * @param l linedef
 * @param who object using it
 * @return true if a special ran
 */
bool spec_use(line_t *l, mobj_t *who);

/**
 * @brief Trigger walk-over specials of every linedef crossed by a move
 *
 * @param who object that moved (player or monster)
 * @param ox x before the move
 * @param oy y before the move
 */
void spec_move(mobj_t *who, float ox, float oy);

/**
 * @brief A shot hit a linedef (gun-triggered specials)
 *
 * @param l linedef
 * @param who shooter
 */
void spec_shoot(line_t *l, mobj_t *who);

/**
 * @brief Run end-of-level boss actions after a monster dies
 *
 * @param type DoomEd number of the monster that died
 */
void spec_boss_death(int type);

#ifdef __cplusplus
}
#endif

#endif // SPEC_H
```

### src/spec.c lines 1-37: license and includes

```c
/**
 * @file spec.c
 * @brief Implementation of map specials: doors, lifts, floors, crushers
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

#include "spec.h"
#include "game.h"
#include "gfx.h"
#include "player.h"
#include "sound.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
```

### src/spec.c lines 39-55: limits and action kinds

```c
// Maximum moving sectors at once.
#define MAX_MOVERS 128
// Maximum switches waiting to pop back out.
#define MAX_BUTTONS 16

/**
 * @brief Action kinds a linedef special can perform
 */
enum {
  K_DOOR, K_OPEN, K_CLOSE, K_LIFT, K_LOWER, K_LOWER_HIGH, K_RAISE_CEIL,
  K_RAISE_NEXT, K_STAIRS, K_CRUSH, K_LIGHT_ON, K_LIGHT_OFF, K_DONUT,
  K_RAISE_24, K_RAISE_24C, K_RAISE_32C, K_RAISE_512, K_RAISE_SHORT,
  K_RAISE_NEXTC, K_LOWER_C, K_CEIL_HIGH, K_CEIL_FLOOR, K_CEIL_8,
  K_RAISE_CRUSH, K_PERPETUAL, K_PLAT_STOP, K_CLOSE30, K_LIGHT_MAX,
  K_LIGHT_MIN, K_LIGHT_ZERO, K_BLINK, K_ONCE, K_CRUSH_STOP = K_ONCE,
  K_TELEPORT, K_EXIT, K_SECRET
};
```

### src/spec.c lines 57-109: the record types

```c
/**
 * @brief Plane moving toward a target height
 */
typedef struct {
  sector_t *s;             // Sector, NULL when the slot is free.
  float *h;                // Floor or ceiling height being moved.
  float to, back;          // Target, and where to return after waiting.
  float speed;             // Units per tick.
  int wait, timer;         // Ticks to wait at the target, and ticks left.
  bool returned;           // Already turned back once.
  bool door, crush;        // Door (reopens when blocked), crushes things.
  bool loop;               // Moves back and forth forever (crusher, lift).
} mover_t;

/**
 * @brief Switch texture waiting to pop back out
 */
typedef struct {
  int *tex;  // Sidedef texture slot.
  int timer; // Ticks left, 0 when the slot is free.
} button_t;

/**
 * @brief Linedef special definition
 */
typedef struct {
  int special; // Linedef special number.
  char trig;   // U use (back sector), S switch, W walk, G gun.
  int kind;    // K_* action.
  bool repeat; // Can be triggered again.
  bool fast;   // Blazing / turbo speed.
  int key;     // Key bits required (1 blue, 2 yellow, 4 red).
} special_t;

/**
 * @brief End-of-map rule run when the last monster of a type dies
 */
typedef struct {
  const char *map; // Map name, "" for any map.
  int type;        // Monster DoomEd number.
  int kind;        // K_* action.
  int tag;         // Sector tag acted on.
} boss_t;

/**
 * @brief Sector or line action
 */
typedef void (*action_fn)(line_t *l, sector_t *s, bool fast);

/**
 * @brief Sector light effect: light level from (darkest, brightest, time)
 */
typedef int (*light_fn)(int lo, int hi, int t);
```

### src/spec.c lines 111-127: file-scope state

```c
// Boss death rules from the original episodes and MAP07.
static const boss_t bosses[] = {
    {"E1M8", 3003, K_LOWER, 666},     {"E2M8", 16, K_EXIT, 0},
    {"E3M8", 7, K_EXIT, 0},           {"E4M6", 16, K_OPEN, 666},
    {"E4M8", 7, K_LOWER, 666},        {"MAP07", 67, K_LOWER, 666},
    {"MAP07", 68, K_RAISE_NEXT, 667}, {"", 88, K_EXIT, 0},
};
// Moving planes.
static mover_t movers[MAX_MOVERS];
// Pressed switches.
static button_t buttons[MAX_BUTTONS];
// Darkest neighbouring light of each sector, for light effects.
static int *minlight = NULL;
// Object that triggered the special being run (teleports move it).
static mobj_t *activator = NULL;
// Specials monsters may trigger (bump doors, walk lines, shoot line 46).
static const int monster_lines[] = {1, 4, 10, 39, 46, 88, 97, 125, 126};
```

### src/spec.c lines 129-201: the specials table

```c
// Supported linedef specials.
static const special_t specials[] = {
    {1, 'U', K_DOOR, 1, 0, 0},         {26, 'U', K_DOOR, 1, 0, 1},
    {27, 'U', K_DOOR, 1, 0, 2},        {28, 'U', K_DOOR, 1, 0, 4},
    {117, 'U', K_DOOR, 1, 1, 0},       {31, 'U', K_OPEN, 0, 0, 0},
    {32, 'U', K_OPEN, 0, 0, 1},        {33, 'U', K_OPEN, 0, 0, 4},
    {34, 'U', K_OPEN, 0, 0, 2},        {118, 'U', K_OPEN, 0, 1, 0},
    {29, 'S', K_DOOR, 0, 0, 0},        {63, 'S', K_DOOR, 1, 0, 0},
    {111, 'S', K_DOOR, 0, 1, 0},       {114, 'S', K_DOOR, 1, 1, 0},
    {103, 'S', K_OPEN, 0, 0, 0},       {61, 'S', K_OPEN, 1, 0, 0},
    {112, 'S', K_OPEN, 0, 1, 0},       {115, 'S', K_OPEN, 1, 1, 0},
    {50, 'S', K_CLOSE, 0, 0, 0},       {42, 'S', K_CLOSE, 1, 0, 0},
    {113, 'S', K_CLOSE, 0, 1, 0},      {116, 'S', K_CLOSE, 1, 1, 0},
    {99, 'S', K_OPEN, 1, 1, 1},        {133, 'S', K_OPEN, 0, 1, 1},
    {134, 'S', K_OPEN, 1, 1, 4},       {135, 'S', K_OPEN, 0, 1, 4},
    {136, 'S', K_OPEN, 1, 1, 2},       {137, 'S', K_OPEN, 0, 1, 2},
    {4, 'W', K_DOOR, 0, 0, 0},         {90, 'W', K_DOOR, 1, 0, 0},
    {108, 'W', K_DOOR, 0, 1, 0},       {105, 'W', K_DOOR, 1, 1, 0},
    {2, 'W', K_OPEN, 0, 0, 0},         {86, 'W', K_OPEN, 1, 0, 0},
    {109, 'W', K_OPEN, 0, 1, 0},       {106, 'W', K_OPEN, 1, 1, 0},
    {3, 'W', K_CLOSE, 0, 0, 0},        {75, 'W', K_CLOSE, 1, 0, 0},
    {110, 'W', K_CLOSE, 0, 1, 0},      {107, 'W', K_CLOSE, 1, 1, 0},
    {46, 'G', K_OPEN, 1, 0, 0},        {21, 'S', K_LIFT, 0, 0, 0},
    {62, 'S', K_LIFT, 1, 0, 0},        {122, 'S', K_LIFT, 0, 1, 0},
    {123, 'S', K_LIFT, 1, 1, 0},       {10, 'W', K_LIFT, 0, 0, 0},
    {88, 'W', K_LIFT, 1, 0, 0},        {121, 'W', K_LIFT, 0, 1, 0},
    {120, 'W', K_LIFT, 1, 1, 0},       {23, 'S', K_LOWER, 0, 0, 0},
    {60, 'S', K_LOWER, 1, 0, 0},       {38, 'W', K_LOWER, 0, 0, 0},
    {82, 'W', K_LOWER, 1, 0, 0},       {102, 'S', K_LOWER_HIGH, 0, 0, 0},
    {45, 'S', K_LOWER_HIGH, 1, 0, 0},  {19, 'W', K_LOWER_HIGH, 0, 0, 0},
    {83, 'W', K_LOWER_HIGH, 1, 0, 0},  {71, 'S', K_LOWER_HIGH, 0, 1, 0},
    {70, 'S', K_LOWER_HIGH, 1, 1, 0},  {36, 'W', K_LOWER_HIGH, 0, 1, 0},
    {98, 'W', K_LOWER_HIGH, 1, 1, 0},  {101, 'S', K_RAISE_CEIL, 0, 0, 0},
    {64, 'S', K_RAISE_CEIL, 1, 0, 0},  {5, 'W', K_RAISE_CEIL, 0, 0, 0},
    {91, 'W', K_RAISE_CEIL, 1, 0, 0},  {24, 'G', K_RAISE_CEIL, 0, 0, 0},
    {18, 'S', K_RAISE_NEXT, 0, 0, 0},  {69, 'S', K_RAISE_NEXT, 1, 0, 0},
    {20, 'S', K_RAISE_NEXTC, 0, 0, 0},  {68, 'S', K_RAISE_NEXTC, 1, 0, 0},
    {22, 'W', K_RAISE_NEXTC, 0, 0, 0},  {95, 'W', K_RAISE_NEXTC, 1, 0, 0},
    {119, 'W', K_RAISE_NEXT, 0, 0, 0}, {128, 'W', K_RAISE_NEXT, 1, 0, 0},
    {131, 'S', K_RAISE_NEXT, 0, 1, 0}, {132, 'S', K_RAISE_NEXT, 1, 1, 0},
    {130, 'W', K_RAISE_NEXT, 0, 1, 0}, {129, 'W', K_RAISE_NEXT, 1, 1, 0},
    {47, 'G', K_RAISE_NEXTC, 0, 0, 0},  {7, 'S', K_STAIRS, 0, 0, 0},
    {8, 'W', K_STAIRS, 0, 0, 0},       {127, 'S', K_STAIRS, 0, 1, 0},
    {100, 'W', K_STAIRS, 0, 1, 0},     {6, 'W', K_CRUSH, 0, 1, 0},
    {25, 'W', K_CRUSH, 0, 0, 0},       {73, 'W', K_CRUSH, 1, 0, 0},
    {77, 'W', K_CRUSH, 1, 1, 0},       {141, 'W', K_CRUSH, 0, 0, 0},
    {49, 'S', K_CRUSH, 0, 0, 0},       {57, 'W', K_CRUSH_STOP, 0, 0, 0},
    {74, 'W', K_CRUSH_STOP, 1, 0, 0},  {13, 'W', K_LIGHT_ON, 0, 0, 0},
    {81, 'W', K_LIGHT_ON, 1, 0, 0},    {12, 'W', K_LIGHT_MAX, 0, 0, 0},
    {80, 'W', K_LIGHT_MAX, 1, 0, 0},    {35, 'W', K_LIGHT_OFF, 0, 0, 0},
    {79, 'W', K_LIGHT_OFF, 1, 0, 0},   {39, 'W', K_TELEPORT, 0, 0, 0},
    {97, 'W', K_TELEPORT, 1, 0, 0},    {11, 'S', K_EXIT, 0, 0, 0},
    {52, 'W', K_EXIT, 0, 0, 0},        {51, 'S', K_SECRET, 0, 0, 0},
    {124, 'W', K_SECRET, 0, 0, 0},
    {9, 'S', K_DONUT, 0, 0, 0},         {14, 'S', K_RAISE_32C, 0, 0, 0},
    {15, 'S', K_RAISE_24C, 0, 0, 0},    {66, 'S', K_RAISE_24C, 1, 0, 0},
    {67, 'S', K_RAISE_32C, 1, 0, 0},    {58, 'W', K_RAISE_24, 0, 0, 0},
    {92, 'W', K_RAISE_24, 1, 0, 0},     {59, 'W', K_RAISE_24C, 0, 0, 0},
    {93, 'W', K_RAISE_24C, 1, 0, 0},    {140, 'S', K_RAISE_512, 0, 0, 0},
    {30, 'W', K_RAISE_SHORT, 0, 0, 0},  {96, 'W', K_RAISE_SHORT, 1, 0, 0},
    {37, 'W', K_LOWER_C, 0, 0, 0},      {84, 'W', K_LOWER_C, 1, 0, 0},
    {40, 'W', K_CEIL_HIGH, 0, 0, 0},    {41, 'S', K_CEIL_FLOOR, 0, 0, 0},
    {43, 'S', K_CEIL_FLOOR, 1, 0, 0},   {44, 'W', K_CEIL_8, 0, 0, 0},
    {72, 'W', K_CEIL_8, 1, 0, 0},       {55, 'S', K_RAISE_CRUSH, 0, 0, 0},
    {56, 'W', K_RAISE_CRUSH, 0, 0, 0},  {65, 'S', K_RAISE_CRUSH, 1, 0, 0},
    {94, 'W', K_RAISE_CRUSH, 1, 0, 0},  {53, 'W', K_PERPETUAL, 0, 0, 0},
    {87, 'W', K_PERPETUAL, 1, 0, 0},    {54, 'W', K_PLAT_STOP, 0, 0, 0},
    {89, 'W', K_PLAT_STOP, 1, 0, 0},    {16, 'W', K_CLOSE30, 0, 0, 0},
    {76, 'W', K_CLOSE30, 1, 0, 0},      {104, 'W', K_LIGHT_MIN, 0, 0, 0},
    {17, 'W', K_BLINK, 0, 0, 0},        {138, 'S', K_LIGHT_ON, 1, 0, 0},
    {139, 'S', K_LIGHT_ZERO, 1, 0, 0},  {125, 'W', K_TELEPORT, 0, 0, 0},
    {126, 'W', K_TELEPORT, 1, 0, 0},
};
```

### src/spec.c lines 203-219: sector_point

```c
/**
 * @brief Point inside-ish a sector (midpoint of one of its lines)
 *
 * @param s sector
 * @param x receives x
 * @param y receives y
 */
static void sector_point(const sector_t *s, float *x, float *y) {
  for (int i = 0; i < g_map.num_lines; ++i) {
    const line_t *l = &g_map.lines[i];
    if (l->front == s || l->back == s) {
      *x = (l->v1->x + l->v2->x) / 2;
      *y = (l->v1->y + l->v2->y) / 2;
      return;
    }
  }
}
```

### src/spec.c lines 221-231: sector_sound

```c
/**
 * @brief Play a sound from a sector
 *
 * @param s sector
 * @param name sound name without DS
 */
static void sector_sound(const sector_t *s, const char *name) {
  float x = 0, y = 0;
  sector_point(s, &x, &y);
  sound_play(name, x, y);
}
```

### src/spec.c lines 233-250: neighbor

```c
/**
 * @brief Lowest or highest neighbouring floor or ceiling
 *
 * @param s sector
 * @param ceil true for ceilings, false for floors
 * @param highest true for the highest, false for the lowest
 * @param def value when there are no neighbours
 * @return height
 */
static float neighbor(const sector_t *s, bool ceil, bool highest, float def) {
  float h = def;
  for (int i = 0; i < g_map.num_lines; ++i) {
    const sector_t *o = map_other(&g_map.lines[i], s);
    float v = o ? (ceil ? o->ceil : o->floor) : h;
    h = highest ? fmaxf(h, v) : fminf(h, v);
  }
  return h;
}
```

### src/spec.c lines 252-266: next_floor

```c
/**
 * @brief Lowest neighbouring floor higher than this sector's floor
 *
 * @param s sector
 * @return height, or the sector's floor if none is higher
 */
static float next_floor(const sector_t *s) {
  float h = 32767.0f;
  for (int i = 0; i < g_map.num_lines; ++i) {
    const sector_t *o = map_other(&g_map.lines[i], s);
    if (o && o->floor > s->floor)
      h = fminf(h, o->floor);
  }
  return h == 32767.0f ? s->floor : h;
}
```

### src/spec.c lines 268-278: free_mover

```c
/**
 * @brief Free mover slot
 *
 * @return slot or NULL
 */
static mover_t *free_mover(void) {
  for (int i = 0; i < MAX_MOVERS; ++i)
    if (!movers[i].s)
      return &movers[i];
  return NULL;
}
```

### src/spec.c lines 280-291: find_mover

```c
/**
 * @brief Mover currently moving a sector
 *
 * @param s sector
 * @return mover or NULL
 */
static mover_t *find_mover(const sector_t *s) {
  for (int i = 0; i < MAX_MOVERS; ++i)
    if (movers[i].s == s)
      return &movers[i];
  return NULL;
}
```

### src/spec.c lines 293-309: add_mover

```c
/**
 * @brief Start moving a sector plane
 *
 * @param s sector (must not be busy)
 * @param h plane height (&s->floor or &s->ceil)
 * @param to target height
 * @param speed units per tick
 * @return mover or NULL if busy or out of slots
 */
static mover_t *add_mover(sector_t *s, float *h, float to, float speed) {
  mover_t *m = s->busy ? NULL : free_mover();
  if (!m)
    return NULL;
  *m = (mover_t){.s = s, .h = h, .to = to, .back = *h, .speed = speed};
  s->busy = true;
  return m;
}
```

### src/spec.c lines 311-326: victim

```c
/**
 * @brief Living object in a sector that sticks up above a height
 *
 * @param s sector
 * @param ceil ceiling height to test against
 * @return object or NULL
 */
static mobj_t *victim(const sector_t *s, float ceil) {
  for (int i = 0; i < MAX_MOBJS; ++i) {
    mobj_t *o = &g_mobjs[i];
    if (o->info && (o->flags & MF_SHOOTABLE) && o->sector == s &&
        o->z + o->info->height > ceil)
      return o;
  }
  return NULL;
}
```

### src/spec.c lines 594-608: other_sector

```c
/**
 * @brief First neighbouring sector other than one to skip
 *
 * @param s sector
 * @param skip sector to pass over (may be NULL)
 * @return neighbour or NULL
 */
static sector_t *other_sector(const sector_t *s, const sector_t *skip) {
  for (int i = 0; i < g_map.num_lines; ++i) {
    sector_t *o = map_other(&g_map.lines[i], s);
    if (o && o != skip)
      return o;
  }
  return NULL;
}
```

### src/spec.c lines 610-624: floor_model

```c
/**
 * @brief Neighbouring sector whose floor is at a height
 *
 * @param s sector
 * @param h floor height
 * @return neighbour or NULL
 */
static sector_t *floor_model(const sector_t *s, float h) {
  for (int i = 0; i < g_map.num_lines; ++i) {
    sector_t *o = map_other(&g_map.lines[i], s);
    if (o && o->floor == h)
      return o;
  }
  return NULL;
}
```

### src/spec.c lines 626-635: lower_height

```c
/**
 * @brief Height of a sidedef's lower texture
 *
 * @param side sidedef index
 * @return texture height, or 32767 without a texture
 */
static float lower_height(int side) {
  const pic_t *p = gfx_tex(g_map.sides[side].bot);
  return p ? (float)p->h : 32767.0f;
}
```

### src/spec.c lines 637-651: shortest_lower

```c
/**
 * @brief Shortest lower texture on the two-sided lines around a sector
 *
 * @param s sector
 * @return height, 0 if there is none
 */
static float shortest_lower(const sector_t *s) {
  float h = 32767.0f;
  for (int i = 0; i < g_map.num_lines; ++i) {
    const line_t *l = &g_map.lines[i];
    if (l->back && (l->front == s || l->back == s))
      h = fminf(h, fminf(lower_height(l->side[0]), lower_height(l->side[1])));
  }
  return h == 32767.0f ? 0.0f : h;
}
```

### src/spec.c lines 653-668: light_neighbor

```c
/**
 * @brief Brightest or darkest neighbouring light level
 *
 * @param s sector
 * @param brightest true for the brightest, false for the darkest
 * @param v starting value
 * @return light level
 */
static int light_neighbor(const sector_t *s, bool brightest, int v) {
  for (int i = 0; i < g_map.num_lines; ++i) {
    const sector_t *o = map_other(&g_map.lines[i], s);
    if (o && (brightest ? o->light > v : o->light < v))
      v = o->light;
  }
  return v;
}
```

The other functions of `spec.c` lie between and after these listings. Lines 328-470
and 843-886 are Chapter 21, lines 472-568, 670-841 and 936-948 are Chapter 22, the
light actions at lines 570-592 and 888-934 are Chapter 23, and lines 950 to the end
are Chapters 23 and 24.

## Line by line

### spec.h: the license header

```c
/**
 * @file spec.h
 * @brief Header for map specials: doors, lifts, floors, crushers, teleports
```

`/**` opens a comment; everything up to the next `*/` is ignored by the compiler
`[C11 6.4.9]`. The second `*` makes it a **Doxygen** comment, which documentation tools
read. `@file spec.h` names the file it documents. `@brief` gives the one-line summary:
this header is about map specials.

```c
 * @author Kevin Thomas
 * @date 2026
 *
```

`@author` and `@date` record who wrote the file and when. The lone ` *` line is an
empty line inside the comment, used as a spacer.

```c
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

The file is released under the **MIT License**, a short permissive license. The
copyright line names the holder and year.

```c
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
```

The grant: anyone may use, copy, change, publish and sell the code...

```c
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
```

...as long as this notice stays in every copy.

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

The warranty disclaimer: the code comes "as is" and the authors are not liable. Line 28,
` */`, closes the comment. Every kDOOM file starts with this same block (see Preamble
23).

```c

#ifndef SPEC_H
#define SPEC_H
```

Line 29 is blank. Lines 30-31 are an **include guard**. `#ifndef SPEC_H` keeps the
lines up to the matching `#endif` only if the macro `SPEC_H` is not defined yet
`[C11 6.10.1]`; `#define SPEC_H` then defines it `[C11 6.10.3]`. If a source file
includes `spec.h` twice (directly and through another header), the second copy is
skipped, so nothing is declared twice.

```c

#include "map.h"
#include "mobj.h"
#include <stdbool.h>
```

`#include "map.h"` pastes in the map header `[C11 6.10.2]`, which declares `line_t`
and `sector_t`. `#include "mobj.h"` declares `mobj_t`, the map object (Chapter 11).
`<stdbool.h>` defines `bool`, `true` and `false` `[C11 7.18]`. The blank line 32
separates the guard from the includes. The quotes mean "look in this project first";
angle brackets mean "a system header".

```c

#ifdef __cplusplus
extern "C" {
#endif
```

`__cplusplus` is defined only by C++ compilers; a C implementation must not define it
`[C11 6.10.8]` (paragraph 3). So a C compiler skips `extern "C" {`. A C++ compiler sees
it and gives the declarations C linkage, so a C++ program could call these functions
too. This is a convention kDOOM uses in every header.

```c

/**
 * @brief Reset movers and light effects for a freshly loaded map
 */
void spec_load(void);
```

`spec_load` takes no arguments (`void` in the parameter list means "no parameters"
`[C11 6.7.6.3]`) and returns nothing. It resets the movers and light data for a map
that was just loaded. The Doxygen block above it says so; public functions are
documented here in the header, not in the `.c` file.

```c

/**
 * @brief Run movers, light effects, damaging floors and animations
 */
void spec_tick(void);
```

`spec_tick` runs every moving plane, light effect, damaging floor and texture
animation for one tic.

```c

/**
 * @brief Player or monster pressed use on (or bumped into) a linedef
 *
 * @param l linedef
 * @param who object using it
 * @return true if a special ran
 */
bool spec_use(line_t *l, mobj_t *who);
```

`spec_use` is called when the player presses use on a linedef, or a monster bumps into
a door line. `@param l` and `@param who` document the parameters; `@return` documents
the result: `true` if a special ran. The player code uses the result to play the
"no way" grunt when nothing happened (`[kDOOM src/player.c:596]`,
`[kDOOM src/player.c:597]`).

```c

/**
 * @brief Trigger walk-over specials of every linedef crossed by a move
 *
 * @param who object that moved (player or monster)
 * @param ox x before the move
 * @param oy y before the move
 */
void spec_move(mobj_t *who, float ox, float oy);
```

`spec_move` is called after an object moved from `(ox, oy)` to its current position.
It fires the walk-over specials of every line the move crossed.

```c

/**
 * @brief A shot hit a linedef (gun-triggered specials)
 *
 * @param l linedef
 * @param who shooter
 */
void spec_shoot(line_t *l, mobj_t *who);
```

`spec_shoot` is called when a hitscan bullet hits a linedef, for gun specials.

```c

/**
 * @brief Run end-of-level boss actions after a monster dies
 *
 * @param type DoomEd number of the monster that died
 */
void spec_boss_death(int type);
```

`spec_boss_death` runs the end-of-level rules when a monster of a boss type dies. The
type is the monster's **DoomEd number**, the thing type number the map editor uses.

```c

#ifdef __cplusplus
}
#endif

#endif // SPEC_H
```

Lines 84-86 close the `extern "C"` block for C++. Line 88 ends the include guard; the
`// SPEC_H` comment reminds the reader which `#if` it closes.

### spec.c: license and includes

```c
/**
 * @file spec.c
 * @brief Implementation of map specials: doors, lifts, floors, crushers
```

The same license block as the header, with the `@brief` describing the
implementation.

```c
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

Lines 4-28 are identical to `spec.h` lines 4-28, explained above.

```c

#include "spec.h"
```

A blank line, then the module's own header first. Including `spec.h` first checks that
the header compiles on its own.

```c
#include "game.h"
#include "gfx.h"
#include "player.h"
#include "sound.h"
```

`game.h` gives `g_tic`, `TICRATE`, `g_mapname` and `game_exit`. `gfx.h` gives
`gfx_tex` and the `pic_t` picture type (`[kDOOM src/gfx.h:87]`,
`[kDOOM src/gfx.h:43]`). `player.h` gives `g_player`, whose `keys` field holds the key
bits (`[kDOOM src/player.h:73]`). `sound.h` gives `sound_play`
(`[kDOOM src/sound.h:63]`).

```c
#include <math.h>
#include <stdlib.h>
#include <string.h>
```

`<math.h>` declares `fabsf`, `fminf` and `fmaxf` `[C11 7.12]`. `<stdlib.h>` declares
`realloc` `[C11 7.22]`, used by `spec_load`. `<string.h>` declares `memset` and
`strcmp` `[C11 7.24]`.

### Limits and action kinds

```c

// Maximum moving sectors at once.
#define MAX_MOVERS 128
```

Line 38 is blank. `MAX_MOVERS` is the number of planes that can move at the same time.
The original allows at most 30 platforms and 30 ceilings in their active lists
(`#define MAXPLATS 30` `[DOOM p_spec.h:306]`, `#define MAXCEILINGS 30`
`[DOOM p_spec.h:518]`); 128 movers of any kind is plenty for vanilla maps. The macro is
replaced by `128` wherever it appears `[C11 6.10.3]`.

```c
// Maximum switches waiting to pop back out.
#define MAX_BUTTONS 16
```

`MAX_BUTTONS` is how many pressed switches can wait to pop back out at once. The
original uses the same number: `#define MAXBUTTONS 16` `[DOOM p_spec.h:244]`.

```c

/**
 * @brief Action kinds a linedef special can perform
 */
```

The Doxygen comment documents the anonymous `enum` that follows. An `enum` without a
name still defines its constants.

```c
enum {
  K_DOOR, K_OPEN, K_CLOSE, K_LIFT, K_LOWER, K_LOWER_HIGH, K_RAISE_CEIL,
  K_RAISE_NEXT, K_STAIRS, K_CRUSH, K_LIGHT_ON, K_LIGHT_OFF, K_DONUT,
```

An **enumeration** lists named integer constants. The first one without `=` is 0 and
each next one is the previous plus 1 `[C11 6.7.2.2]` (paragraph 3). So `K_DOOR` is 0,
`K_OPEN` 1, `K_CLOSE` 2, `K_LIFT` 3, `K_LOWER` 4, `K_LOWER_HIGH` 5, `K_RAISE_CEIL` 6,
`K_RAISE_NEXT` 7, `K_STAIRS` 8, `K_CRUSH` 9, `K_LIGHT_ON` 10, `K_LIGHT_OFF` 11,
`K_DONUT` 12. Each name is one *kind* of action: what the sector does. Chapter 24's
`actions[]` array holds one function per kind in this exact order, so `actions[K_LIFT]`
is the lift function.

```c
  K_RAISE_24, K_RAISE_24C, K_RAISE_32C, K_RAISE_512, K_RAISE_SHORT,
  K_RAISE_NEXTC, K_LOWER_C, K_CEIL_HIGH, K_CEIL_FLOOR, K_CEIL_8,
  K_RAISE_CRUSH, K_PERPETUAL, K_PLAT_STOP, K_CLOSE30, K_LIGHT_MAX,
```

`K_RAISE_24` 13, `K_RAISE_24C` 14, `K_RAISE_32C` 15, `K_RAISE_512` 16,
`K_RAISE_SHORT` 17, `K_RAISE_NEXTC` 18, `K_LOWER_C` 19, `K_CEIL_HIGH` 20,
`K_CEIL_FLOOR` 21, `K_CEIL_8` 22, `K_RAISE_CRUSH` 23, `K_PERPETUAL` 24, `K_PLAT_STOP`
25, `K_CLOSE30` 26, `K_LIGHT_MAX` 27. The `C` suffix means "and change the floor
picture".

```c
  K_LIGHT_MIN, K_LIGHT_ZERO, K_BLINK, K_ONCE, K_CRUSH_STOP = K_ONCE,
  K_TELEPORT, K_EXIT, K_SECRET
};
```

`K_LIGHT_MIN` 28, `K_LIGHT_ZERO` 29, `K_BLINK` 30, `K_ONCE` 31. Then
`K_CRUSH_STOP = K_ONCE` gives `K_CRUSH_STOP` the value 31 as well; the standard allows
two constants with the same value `[C11 6.7.2.2]` (paragraph 3). After it, `K_TELEPORT`
is 32, `K_EXIT` 33 and `K_SECRET` 34. Line 55 closes the list with `};`.

`K_ONCE` is a **marker**, not an action. Every kind from `K_ONCE` up (crush stop,
teleport, exit, secret exit) does not act on each tagged sector; it runs one time per
trigger and finds its own targets. Chapter 24's `run_action` tests
`e->kind >= K_ONCE` for exactly this (`[kDOOM src/spec.c:1071]`). Writing
`K_CRUSH_STOP = K_ONCE` makes crush stop the first such kind without wasting a number.

### The record types

```c

/**
 * @brief Plane moving toward a target height
 */
typedef struct {
```

Line 56 is blank. `typedef struct { ... } mover_t;` defines a structure type and gives
it the name `mover_t` `[C11 6.7.2.1]`, `[C11 6.7.8]`. One `mover_t` is one plane in
motion.

```c
  sector_t *s;             // Sector, NULL when the slot is free.
  float *h;                // Floor or ceiling height being moved.
```

`s` points at the sector being moved. A free slot of the `movers` array has
`s == NULL`, so `s` doubles as the "in use" flag. `h` points at the height being
changed: either `&s->floor` or `&s->ceil`. Holding a **pointer** to the height means
the same code moves floors and ceilings: it writes through `*h` and never needs to know
which one it is.

```c
  float to, back;          // Target, and where to return after waiting.
  float speed;             // Units per tick.
```

`to` is the target height. `back` is where to return after waiting; when the mover
turns around, `to` and `back` swap. `speed` is units per tic, always positive; the
direction comes from comparing `to` with the current height.

```c
  int wait, timer;         // Ticks to wait at the target, and ticks left.
  bool returned;           // Already turned back once.
```

`wait` is how many tics to wait on arriving at `to` (0: do not wait, finish).
`timer` counts the wait down; while it is above 0 the plane does not move.
`returned` records that the mover already turned back once, so that a door that opened,
waited and closed knows it is done.

```c
  bool door, crush;        // Door (reopens when blocked), crushes things.
  bool loop;               // Moves back and forth forever (crusher, lift).
} mover_t;
```

`door` marks a door: it plays door sounds when it turns and reopens when something is
under it. `crush` marks a crusher: it hurts what it traps instead of stopping. `loop`
marks a plane that goes back and forth forever (a crusher or a perpetual lift). Line
69 ends the structure and names the type. Each field carries a `//` comment, as the
code style requires for struct fields.

```c

/**
 * @brief Switch texture waiting to pop back out
 */
typedef struct {
  int *tex;  // Sidedef texture slot.
  int timer; // Ticks left, 0 when the slot is free.
} button_t;
```

A blank line, then `button_t`: a switch texture waiting to flip back. `tex` points at
the sidedef's texture slot (its top, middle or bottom texture number) and `timer`
counts tics; 0 means the slot is free. Chapter 24 fills it in when a repeatable switch
is pressed and pops the switch back out after `TICRATE` tics, the same one second as
the original `#define BUTTONTIME 35` `[DOOM p_spec.h:247]`.

```c

/**
 * @brief Linedef special definition
 */
typedef struct {
  int special; // Linedef special number.
```

A blank line, the Doxygen comment, and the start of `special_t`, the row type of the
specials table. `special` is the linedef special number, for example 1.

```c
  char trig;   // U use (back sector), S switch, W walk, G gun.
  int kind;    // K_* action.
```

`trig` is a `char` holding one of the letters `'U'`, `'S'`, `'W'`, `'G'` (a
**character constant** such as `'U'` has the numeric code of the letter
`[C11 6.4.4.4]`). The comment says that `U` acts on the line's back sector. `kind` is
one of the `K_*` constants.

```c
  bool repeat; // Can be triggered again.
  bool fast;   // Blazing / turbo speed.
```

`repeat` is `true` if the line can be triggered again. `fast` asks for blazing or
turbo speed.

```c
  int key;     // Key bits required (1 blue, 2 yellow, 4 red).
} special_t;
```

`key` is a set of key bits: 1 blue, 2 yellow, 4 red. They are the same bits as
`g_player.keys` (`[kDOOM src/player.h:73]`), so Chapter 24 can test
`g_player.keys & e->key` with the bitwise AND operator `[C11 6.5.10]`. 0 means no key.

```c

/**
 * @brief End-of-map rule run when the last monster of a type dies
 */
typedef struct {
  const char *map; // Map name, "" for any map.
  int type;        // Monster DoomEd number.
  int kind;        // K_* action.
  int tag;         // Sector tag acted on.
} boss_t;
```

A blank line, then `boss_t`, one end-of-level rule. In the original, killing certain
bosses opens the way or ends the map (`A_BossDeath` `[DOOM p_enemy.c:1609]`). `map` is
the map name the rule applies to, or `""` for every map. `type` is the monster's DoomEd
number. `kind` is the action to run and `tag` the sectors to run it on. `const char *`
is a pointer to characters that will not be changed through it `[C11 6.7.3]`.

```c

/**
 * @brief Sector or line action
 */
typedef void (*action_fn)(line_t *l, sector_t *s, bool fast);
```

A blank line, then a **function pointer type**. `action_fn` is the type "pointer to a
function that takes `(line_t *l, sector_t *s, bool fast)` and returns `void`". The
`(*action_fn)` in parentheses is what makes it a pointer to a function rather than a
function returning a pointer `[C11 6.7.6.3]`, `[C11 6.7.8]`. Every `act_*` function in
the next chapters has exactly this signature, so they can all be stored in one array
and called through it `[C11 6.5.2.2]` (paragraph 1).

```c

/**
 * @brief Sector light effect: light level from (darkest, brightest, time)
 */
typedef int (*light_fn)(int lo, int hi, int t);
```

A second function pointer type, `light_fn`: a function that computes a light level
from the darkest level `lo`, the brightest `hi` and the time `t`. Chapter 23 writes the
light functions.

### File-scope state

```c

// Boss death rules from the original episodes and MAP07.
static const boss_t bosses[] = {
    {"E1M8", 3003, K_LOWER, 666},     {"E2M8", 16, K_EXIT, 0},
```

A blank line, the comment, then the boss rules. `static` at file scope gives the array
**internal linkage**: the name is visible only inside `spec.c` `[C11 6.2.2]`. `const`
means the program never changes it. The empty `[]` lets the compiler count the size
from the initializer `[C11 6.7.9]` (paragraph 22). Each `{...}` sets the four fields in
order: `{"E1M8", 3003, K_LOWER, 666}` means "on E1M8, when every 3003 is dead, lower
the floors tagged 666". 3003 is the Baron of Hell (`MT_BRUISER`, doomednum 3003
`[DOOM info.c:1499]`); the original lowers tag 666 to the lowest neighbouring floor
on episode 1 `[DOOM p_enemy.c:1731]` to `[DOOM p_enemy.c:1733]`. `{"E2M8", 16, K_EXIT,
0}`: on E2M8 the Cyberdemon (doomednum 16 `[DOOM info.c:1655]`) ends the level, which
in the original is the `G_ExitLevel ()` at the end of `A_BossDeath`
`[DOOM p_enemy.c:1755]`.

```c
    {"E3M8", 7, K_EXIT, 0},           {"E4M6", 16, K_OPEN, 666},
    {"E4M8", 7, K_LOWER, 666},        {"MAP07", 67, K_LOWER, 666},
```

`{"E3M8", 7, K_EXIT, 0}`: the Spider Mastermind (doomednum 7 `[DOOM info.c:1603]`)
ends E3M8. `{"E4M6", 16, K_OPEN, 666}`: the Cyberdemon on E4M6 opens tag 666 as a
blazing door, `EV_DoDoor (&junk, blazeOpen)` `[DOOM p_enemy.c:1740]` to
`[DOOM p_enemy.c:1742]`. `{"E4M8", 7, K_LOWER, 666}` `[DOOM p_enemy.c:1746]` to
`[DOOM p_enemy.c:1748]`. `{"MAP07", 67, K_LOWER, 666}`: in Doom II's MAP07 the
Mancubus (doomednum 67 `[DOOM info.c:1317]`) lowers tag 666
`[DOOM p_enemy.c:1712]` to `[DOOM p_enemy.c:1715]`.

```c
    {"MAP07", 68, K_RAISE_NEXT, 667}, {"", 88, K_EXIT, 0},
};
```

`{"MAP07", 68, K_RAISE_NEXT, 667}`: the Arachnotron (doomednum 68
`[DOOM info.c:1629]`) raises tag 667. The original uses `raiseToTexture` here
`[DOOM p_enemy.c:1722]`; kDOOM raises the floor to the next higher neighbouring floor
instead. `{"", 88, K_EXIT, 0}`: on any map, the death of the Icon of Sin brain
(doomednum 88 `[DOOM info.c:1759]`) exits, as `A_BrainDie` does
`[DOOM p_enemy.c:1896]` to `[DOOM p_enemy.c:1898]`. Line 117 closes the initializer.

```c
// Moving planes.
static mover_t movers[MAX_MOVERS];
```

`movers` is the pool of 128 movers. A `static` object at file scope that has no
initializer starts as all zeros: pointers become null pointers and numbers zero
`[C11 6.7.9]` (paragraph 10). So at program start every slot has `s == NULL`: free.
`spec_load` clears it again for each map.

```c
// Pressed switches.
static button_t buttons[MAX_BUTTONS];
```

`buttons` is the pool of pressed switches, also all zero (free) at start.

```c
// Darkest neighbouring light of each sector, for light effects.
static int *minlight = NULL;
```

`minlight` points at an array, one `int` per sector, with the darkest neighbouring
light of each sector. `spec_load` allocates it with `realloc` when a map loads
(`[kDOOM src/spec.c:1311]`). It starts as `NULL`, which `realloc` accepts as "allocate
new".

```c
// Object that triggered the special being run (teleports move it).
static mobj_t *activator = NULL;
```

`activator` remembers which object set off the special being run. The trigger
functions of Chapter 24 set it before running an action. The teleport action moves it,
and `door` (Chapter 21) uses it to let only the player close a waiting door early.

```c
// Specials monsters may trigger (bump doors, walk lines, shoot line 46).
static const int monster_lines[] = {1, 4, 10, 39, 46, 88, 97, 125, 126};
```

`monster_lines` lists the specials monsters may trigger. The original lets monsters
cross 39, 97, 125, 126 (teleports), 4 (raise door), 10 and 88 (lifts)
`[DOOM p_spec.c:523]` to `[DOOM p_spec.c:529]`, shoot 46 `[DOOM p_spec.c:971]`, and use
1, 32, 33 and 34 `[DOOM p_switch.c:309]` to `[DOOM p_switch.c:312]`. kDOOM's list keeps
1 for use and leaves out 32-34 (keyed open-stay doors).

### The specials table

```c

// Supported linedef specials.
static const special_t specials[] = {
```

A blank line, the comment, and the start of `specials`, a `static const` array of
`special_t` whose size the compiler counts from the rows `[C11 6.7.9]` (paragraph 22).
There are 138 rows.

Each `{...}` fills one `special_t` in field order:

```
{special, trig, kind, repeat, fast, key}
```

so `{26, 'U', K_DOOR, 1, 0, 1}` reads: special 26, triggered by use, kind door
(open-wait-close), repeatable (`1` converts to `true` when stored in a `bool`
`[C11 6.3.1.2]`), normal speed, needs key bit 1 (blue). The rows come two per source
line. Their order does not matter, because Chapter 24's `find_special` searches the
whole array for the first row with the right special and trigger.

How to read any row:

1. The first number is the special number the map maker types into the linedef.
2. The letter says how it fires (`U` use on the door itself, `S` switch, `W` walk,
   `G` gun).
3. The `K_*` name says what it does. The next two chapters each have a section per
   kind.
4. `1, 0` in the repeat and fast columns: repeatable, normal speed. `0, 1`: once, fast.
5. The last number is the key: 0 none, 1 blue, 2 yellow, 4 red.

```c
    {1, 'U', K_DOOR, 1, 0, 0},         {26, 'U', K_DOOR, 1, 0, 1},
    {27, 'U', K_DOOR, 1, 0, 2},        {28, 'U', K_DOOR, 1, 0, 4},
    {117, 'U', K_DOOR, 1, 1, 0},       {31, 'U', K_OPEN, 0, 0, 0},
    {32, 'U', K_OPEN, 0, 0, 1},        {33, 'U', K_OPEN, 0, 0, 4},
    {34, 'U', K_OPEN, 0, 0, 2},        {118, 'U', K_OPEN, 0, 1, 0},
```

Manual doors. 1 is the plain door: use, open-wait-close, repeatable. 26, 27, 28 are
the same with blue, yellow and red keys `[DOOM p_switch.c:326]` to
`[DOOM p_switch.c:329]`. 117 is the blazing version `[DOOM p_switch.c:336]`. 31 opens
and stays open, once; 32 (blue), 33 (red, key 4) and 34 (yellow, key 2) add keys
`[DOOM p_switch.c:331]` to `[DOOM p_switch.c:334]`; 118 is the blazing open
`[DOOM p_switch.c:337]`. The original clears the special of 31-34 and 118 after use
`[DOOM p_doors.c:482]`, `[DOOM p_doors.c:491]`, which is why their repeat column is
0.

```c
    {29, 'S', K_DOOR, 0, 0, 0},        {63, 'S', K_DOOR, 1, 0, 0},
    {111, 'S', K_DOOR, 0, 1, 0},       {114, 'S', K_DOOR, 1, 1, 0},
    {103, 'S', K_OPEN, 0, 0, 0},       {61, 'S', K_OPEN, 1, 0, 0},
```

Switch doors: 29 (once) and 63 (repeatable) open-wait-close; 111 and 114 are their
blazing versions. 103 and 61 open and stay (once, repeatable). In the original
the `S` lines in the first part of `P_UseSpecialLine` (with
`P_ChangeSwitchTexture(line,0)`) are once and the "BUTTONS" part (with
`P_ChangeSwitchTexture(line,1)`) are repeatable, for example 29
`[DOOM p_switch.c:401]` and 63 `[DOOM p_switch.c:550]`.

```c
    {112, 'S', K_OPEN, 0, 1, 0},       {115, 'S', K_OPEN, 1, 1, 0},
    {50, 'S', K_CLOSE, 0, 0, 0},       {42, 'S', K_CLOSE, 1, 0, 0},
    {113, 'S', K_CLOSE, 0, 1, 0},      {116, 'S', K_CLOSE, 1, 1, 0},
```

112 and 115 are the blazing open-and-stay switches (once, repeatable). 50 and 42 close
(once, repeatable); 113 and 116 blazing close.

```c
    {99, 'S', K_OPEN, 1, 1, 1},        {133, 'S', K_OPEN, 0, 1, 1},
    {134, 'S', K_OPEN, 1, 1, 4},       {135, 'S', K_OPEN, 0, 1, 4},
    {136, 'S', K_OPEN, 1, 1, 2},       {137, 'S', K_OPEN, 0, 1, 2},
```

Keyed blazing open switches: 99 (blue, repeatable) and 133 (blue, once), 134 and 135
(red), 136 and 137 (yellow) `[DOOM p_switch.c:497]` to `[DOOM p_switch.c:503]`,
`[DOOM p_switch.c:628]` to `[DOOM p_switch.c:635]`. Note the key column holds the bit,
so red is 4 and yellow is 2.

```c
    {4, 'W', K_DOOR, 0, 0, 0},         {90, 'W', K_DOOR, 1, 0, 0},
    {108, 'W', K_DOOR, 0, 1, 0},       {105, 'W', K_DOOR, 1, 1, 0},
    {2, 'W', K_OPEN, 0, 0, 0},         {86, 'W', K_OPEN, 1, 0, 0},
```

Walk-over doors: 4 and 90 open-wait-close (once, repeatable), 108 and 105 blazing. 2
and 86 open and stay (once, repeatable).

```c
    {109, 'W', K_OPEN, 0, 1, 0},       {106, 'W', K_OPEN, 1, 1, 0},
    {3, 'W', K_CLOSE, 0, 0, 0},        {75, 'W', K_CLOSE, 1, 0, 0},
    {110, 'W', K_CLOSE, 0, 1, 0},      {107, 'W', K_CLOSE, 1, 1, 0},
```

109 and 106 are the blazing walk-over open-and-stay doors. 3 and 75 close; 110 and 107
blazing close.

```c
    {46, 'G', K_OPEN, 1, 0, 0},        {21, 'S', K_LIFT, 0, 0, 0},
    {62, 'S', K_LIFT, 1, 0, 0},        {122, 'S', K_LIFT, 0, 1, 0},
    {123, 'S', K_LIFT, 1, 1, 0},       {10, 'W', K_LIFT, 0, 0, 0},
```

46 is the gun door: shoot it to open it, repeatable `[DOOM p_spec.c:988]` to
`[DOOM p_spec.c:990]`. Then the lifts: 21 and 62 switch lifts (once, repeatable), 122
and 123 blazing; 10 walk-over lift, once.

```c
    {88, 'W', K_LIFT, 1, 0, 0},        {121, 'W', K_LIFT, 0, 1, 0},
    {120, 'W', K_LIFT, 1, 1, 0},       {23, 'S', K_LOWER, 0, 0, 0},
    {60, 'S', K_LOWER, 1, 0, 0},       {38, 'W', K_LOWER, 0, 0, 0},
```

88 walk-over lift, repeatable; 121 and 120 blazing. Then `K_LOWER` (lower to the lowest
neighbouring floor): 23 and 60 switches, 38 walk.

```c
    {82, 'W', K_LOWER, 1, 0, 0},       {102, 'S', K_LOWER_HIGH, 0, 0, 0},
    {45, 'S', K_LOWER_HIGH, 1, 0, 0},  {19, 'W', K_LOWER_HIGH, 0, 0, 0},
    {83, 'W', K_LOWER_HIGH, 1, 0, 0},  {71, 'S', K_LOWER_HIGH, 0, 1, 0},
```

82 repeatable walk `K_LOWER`. `K_LOWER_HIGH` (lower to the highest neighbouring
floor): 102 and 45 switches, 19 and 83 walk, and the turbo versions 71 (switch, once).

```c
    {70, 'S', K_LOWER_HIGH, 1, 1, 0},  {36, 'W', K_LOWER_HIGH, 0, 1, 0},
    {98, 'W', K_LOWER_HIGH, 1, 1, 0},  {101, 'S', K_RAISE_CEIL, 0, 0, 0},
    {64, 'S', K_RAISE_CEIL, 1, 0, 0},  {5, 'W', K_RAISE_CEIL, 0, 0, 0},
```

70 (turbo switch, repeatable), 36 and 98 (turbo walk). `K_RAISE_CEIL` (raise the floor
to the lowest neighbouring ceiling): 101 and 64 switches, 5 walk.

```c
    {91, 'W', K_RAISE_CEIL, 1, 0, 0},  {24, 'G', K_RAISE_CEIL, 0, 0, 0},
    {18, 'S', K_RAISE_NEXT, 0, 0, 0},  {69, 'S', K_RAISE_NEXT, 1, 0, 0},
    {20, 'S', K_RAISE_NEXTC, 0, 0, 0},  {68, 'S', K_RAISE_NEXTC, 1, 0, 0},
```

91 walk repeatable, 24 gun `[DOOM p_spec.c:982]` to `[DOOM p_spec.c:984]`.
`K_RAISE_NEXT` (raise to the next higher floor): 18 and 69 switches. `K_RAISE_NEXTC`
(the same, slowly, taking the trigger line's floor flat): 20 and 68 switches.

```c
    {22, 'W', K_RAISE_NEXTC, 0, 0, 0},  {95, 'W', K_RAISE_NEXTC, 1, 0, 0},
    {119, 'W', K_RAISE_NEXT, 0, 0, 0}, {128, 'W', K_RAISE_NEXT, 1, 0, 0},
    {131, 'S', K_RAISE_NEXT, 0, 1, 0}, {132, 'S', K_RAISE_NEXT, 1, 1, 0},
```

22 and 95 walk `K_RAISE_NEXTC`. 119 and 128 walk `K_RAISE_NEXT`. 131 and 132 turbo
switches.

```c
    {130, 'W', K_RAISE_NEXT, 0, 1, 0}, {129, 'W', K_RAISE_NEXT, 1, 1, 0},
    {47, 'G', K_RAISE_NEXTC, 0, 0, 0},  {7, 'S', K_STAIRS, 0, 0, 0},
    {8, 'W', K_STAIRS, 0, 0, 0},       {127, 'S', K_STAIRS, 0, 1, 0},
```

130 and 129 turbo walk raise. 47 is the gun version of raise-next-and-change
`[DOOM p_spec.c:994]` to `[DOOM p_spec.c:996]`. Stairs: 7 switch, 8 walk, 127
turbo switch.

```c
    {100, 'W', K_STAIRS, 0, 1, 0},     {6, 'W', K_CRUSH, 0, 1, 0},
    {25, 'W', K_CRUSH, 0, 0, 0},       {73, 'W', K_CRUSH, 1, 0, 0},
    {77, 'W', K_CRUSH, 1, 1, 0},       {141, 'W', K_CRUSH, 0, 0, 0},
```

100 turbo walk stairs. Crushers: 6 is the fast crusher, walk, once
(`fastCrushAndRaise` `[DOOM p_spec.c:567]` to `[DOOM p_spec.c:570]`); 25 and 73
normal walk crushers; 77 fast repeatable; 141 is the "silent" crusher in the original
(`silentCrushAndRaise` `[DOOM p_spec.c:782]`), a normal crusher in kDOOM.

```c
    {49, 'S', K_CRUSH, 0, 0, 0},       {57, 'W', K_CRUSH_STOP, 0, 0, 0},
    {74, 'W', K_CRUSH_STOP, 1, 0, 0},  {13, 'W', K_LIGHT_ON, 0, 0, 0},
    {81, 'W', K_LIGHT_ON, 1, 0, 0},    {12, 'W', K_LIGHT_MAX, 0, 0, 0},
```

49 switch crusher. 57 and 74 stop crushers. Lights: 13 and 81 full on (255), 12 the
brightest neighbouring light (once).

```c
    {80, 'W', K_LIGHT_MAX, 1, 0, 0},    {35, 'W', K_LIGHT_OFF, 0, 0, 0},
    {79, 'W', K_LIGHT_OFF, 1, 0, 0},   {39, 'W', K_TELEPORT, 0, 0, 0},
    {97, 'W', K_TELEPORT, 1, 0, 0},    {11, 'S', K_EXIT, 0, 0, 0},
```

80 is the repeatable brightest-neighbour light. 35 and 79 very dark (35) `[DOOM p_spec.c:634]` to
`[DOOM p_spec.c:636]`. 39 and 97 teleport. 11 switch exit.

```c
    {52, 'W', K_EXIT, 0, 0, 0},        {51, 'S', K_SECRET, 0, 0, 0},
    {124, 'W', K_SECRET, 0, 0, 0},
```

52 walk exit, 51 switch secret exit, 124 walk secret exit.

```c
    {9, 'S', K_DONUT, 0, 0, 0},         {14, 'S', K_RAISE_32C, 0, 0, 0},
    {15, 'S', K_RAISE_24C, 0, 0, 0},    {66, 'S', K_RAISE_24C, 1, 0, 0},
    {67, 'S', K_RAISE_32C, 1, 0, 0},    {58, 'W', K_RAISE_24, 0, 0, 0},
```

9 the donut switch `[DOOM p_switch.c:353]`. 14 and 67: switch, raise 32 and change the
floor flat; 15 and 66: raise 24 and change. 58 walk raise 24.

```c
    {92, 'W', K_RAISE_24, 1, 0, 0},     {59, 'W', K_RAISE_24C, 0, 0, 0},
    {93, 'W', K_RAISE_24C, 1, 0, 0},    {140, 'S', K_RAISE_512, 0, 0, 0},
    {30, 'W', K_RAISE_SHORT, 0, 0, 0},  {96, 'W', K_RAISE_SHORT, 1, 0, 0},
```

92 repeatable walk raise 24; 59 and 93 walk raise 24 and change. 140 switch raise 512
`[DOOM p_switch.c:507]`. 30 and 96 raise by the shortest lower texture.

```c
    {37, 'W', K_LOWER_C, 0, 0, 0},      {84, 'W', K_LOWER_C, 1, 0, 0},
    {40, 'W', K_CEIL_HIGH, 0, 0, 0},    {41, 'S', K_CEIL_FLOOR, 0, 0, 0},
    {43, 'S', K_CEIL_FLOOR, 1, 0, 0},   {44, 'W', K_CEIL_8, 0, 0, 0},
```

37 and 84 lower to the lowest floor and take its flat and special. 40 walk raises the
ceiling to the highest neighbouring ceiling. 41 and 43 switches bring the ceiling down
to the floor. 44 walk brings it down to 8 above the floor, crushing.

```c
    {72, 'W', K_CEIL_8, 1, 0, 0},       {55, 'S', K_RAISE_CRUSH, 0, 0, 0},
    {56, 'W', K_RAISE_CRUSH, 0, 0, 0},  {65, 'S', K_RAISE_CRUSH, 1, 0, 0},
    {94, 'W', K_RAISE_CRUSH, 1, 0, 0},  {53, 'W', K_PERPETUAL, 0, 0, 0},
```

72 repeatable `K_CEIL_8`. 55, 56, 65, 94 raise the floor to 8 below the ceiling,
crushing. 53 walk perpetual lift.

```c
    {87, 'W', K_PERPETUAL, 1, 0, 0},    {54, 'W', K_PLAT_STOP, 0, 0, 0},
    {89, 'W', K_PLAT_STOP, 1, 0, 0},    {16, 'W', K_CLOSE30, 0, 0, 0},
    {76, 'W', K_CLOSE30, 1, 0, 0},      {104, 'W', K_LIGHT_MIN, 0, 0, 0},
```

87 repeatable perpetual lift; 54 and 89 stop it. 16 and 76 close a door for 30 seconds.
104 sets the light to the darkest neighbour.

```c
    {17, 'W', K_BLINK, 0, 0, 0},        {138, 'S', K_LIGHT_ON, 1, 0, 0},
    {139, 'S', K_LIGHT_ZERO, 1, 0, 0},  {125, 'W', K_TELEPORT, 0, 0, 0},
    {126, 'W', K_TELEPORT, 1, 0, 0},
};
```

17 starts the light blinking. 138 switch lights on, 139 switch lights off. 125 and 126
are the monster-only teleports. Line 201 closes the array with `};`.

The complete table, sorted by special number and decoded, with the place where the
original handles each one:

| Special | Trig | Kind | Repeat | Fast | Key | What it does | id source |
|---|---|---|---|---|---|---|---|
| 1 | U | `K_DOOR` | 1 | 0 | - | open, wait 150 tics, close | `[DOOM p_switch.c:326]` |
| 2 | W | `K_OPEN` | 0 | 0 | - | open, stay open | `[DOOM p_spec.c:543]` |
| 3 | W | `K_CLOSE` | 0 | 0 | - | close, stay closed | `[DOOM p_spec.c:549]` |
| 4 | W | `K_DOOR` | 0 | 0 | - | open, wait 150 tics, close | `[DOOM p_spec.c:555]` |
| 5 | W | `K_RAISE_CEIL` | 0 | 0 | - | floor to lowest neighbour ceiling | `[DOOM p_spec.c:561]` |
| 6 | W | `K_CRUSH` | 0 | 1 | - | crusher cycling forever | `[DOOM p_spec.c:567]` |
| 7 | S | `K_STAIRS` | 0 | 0 | - | build stairs | `[DOOM p_switch.c:347]` |
| 8 | W | `K_STAIRS` | 0 | 0 | - | build stairs | `[DOOM p_spec.c:573]` |
| 9 | S | `K_DONUT` | 0 | 0 | - | donut | `[DOOM p_switch.c:353]` |
| 10 | W | `K_LIFT` | 0 | 0 | - | lift down, wait, up | `[DOOM p_spec.c:579]` |
| 11 | S | `K_EXIT` | 0 | 0 | - | exit level | `[DOOM p_switch.c:359]` |
| 12 | W | `K_LIGHT_MAX` | 0 | 0 | - | light to brightest neighbour | `[DOOM p_spec.c:585]` |
| 13 | W | `K_LIGHT_ON` | 0 | 0 | - | light 255 | `[DOOM p_spec.c:591]` |
| 14 | S | `K_RAISE_32C` | 0 | 0 | - | floor up 32, take flat | `[DOOM p_switch.c:365]` |
| 15 | S | `K_RAISE_24C` | 0 | 0 | - | floor up 24, take flat | `[DOOM p_switch.c:371]` |
| 16 | W | `K_CLOSE30` | 0 | 0 | - | close, reopen after 30 s | `[DOOM p_spec.c:597]` |
| 17 | W | `K_BLINK` | 0 | 0 | - | blink (sector special 3) | `[DOOM p_spec.c:603]` |
| 18 | S | `K_RAISE_NEXT` | 0 | 0 | - | floor to next higher floor | `[DOOM p_switch.c:377]` |
| 19 | W | `K_LOWER_HIGH` | 0 | 0 | - | floor to highest neighbour floor | `[DOOM p_spec.c:609]` |
| 20 | S | `K_RAISE_NEXTC` | 0 | 0 | - | floor to next higher floor, take flat | `[DOOM p_switch.c:383]` |
| 21 | S | `K_LIFT` | 0 | 0 | - | lift down, wait, up | `[DOOM p_switch.c:389]` |
| 22 | W | `K_RAISE_NEXTC` | 0 | 0 | - | floor to next higher floor, take flat | `[DOOM p_spec.c:615]` |
| 23 | S | `K_LOWER` | 0 | 0 | - | floor to lowest neighbour floor | `[DOOM p_switch.c:395]` |
| 24 | G | `K_RAISE_CEIL` | 0 | 0 | - | floor to lowest neighbour ceiling | `[DOOM p_spec.c:982]` |
| 25 | W | `K_CRUSH` | 0 | 0 | - | crusher cycling forever | `[DOOM p_spec.c:621]` |
| 26 | U | `K_DOOR` | 1 | 0 | blue | open, wait 150 tics, close | `[DOOM p_switch.c:327]` |
| 27 | U | `K_DOOR` | 1 | 0 | yellow | open, wait 150 tics, close | `[DOOM p_switch.c:328]` |
| 28 | U | `K_DOOR` | 1 | 0 | red | open, wait 150 tics, close | `[DOOM p_switch.c:329]` |
| 29 | S | `K_DOOR` | 0 | 0 | - | open, wait 150 tics, close | `[DOOM p_switch.c:401]` |
| 30 | W | `K_RAISE_SHORT` | 0 | 0 | - | floor up by shortest lower texture | `[DOOM p_spec.c:627]` |
| 31 | U | `K_OPEN` | 0 | 0 | - | open, stay open | `[DOOM p_switch.c:331]` |
| 32 | U | `K_OPEN` | 0 | 0 | blue | open, stay open | `[DOOM p_switch.c:332]` |
| 33 | U | `K_OPEN` | 0 | 0 | red | open, stay open | `[DOOM p_switch.c:333]` |
| 34 | U | `K_OPEN` | 0 | 0 | yellow | open, stay open | `[DOOM p_switch.c:334]` |
| 35 | W | `K_LIGHT_OFF` | 0 | 0 | - | light 35 | `[DOOM p_spec.c:634]` |
| 36 | W | `K_LOWER_HIGH` | 0 | 1 | - | floor to highest neighbour floor | `[DOOM p_spec.c:640]` |
| 37 | W | `K_LOWER_C` | 0 | 0 | - | floor to lowest, take model flat and special | `[DOOM p_spec.c:646]` |
| 38 | W | `K_LOWER` | 0 | 0 | - | floor to lowest neighbour floor | `[DOOM p_spec.c:652]` |
| 39 | W | `K_TELEPORT` | 0 | 0 | - | teleport | `[DOOM p_spec.c:658]` |
| 40 | W | `K_CEIL_HIGH` | 0 | 0 | - | ceiling to highest neighbour ceiling | `[DOOM p_spec.c:664]` |
| 41 | S | `K_CEIL_FLOOR` | 0 | 0 | - | ceiling to floor | `[DOOM p_switch.c:407]` |
| 42 | S | `K_CLOSE` | 1 | 0 | - | close, stay closed | `[DOOM p_switch.c:514]` |
| 43 | S | `K_CEIL_FLOOR` | 1 | 0 | - | ceiling to floor | `[DOOM p_switch.c:520]` |
| 44 | W | `K_CEIL_8` | 0 | 0 | - | ceiling to floor + 8, crushing | `[DOOM p_spec.c:671]` |
| 45 | S | `K_LOWER_HIGH` | 1 | 0 | - | floor to highest neighbour floor | `[DOOM p_switch.c:526]` |
| 46 | G | `K_OPEN` | 1 | 0 | - | open, stay open | `[DOOM p_spec.c:988]` |
| 47 | G | `K_RAISE_NEXTC` | 0 | 0 | - | floor to next higher floor, take flat | `[DOOM p_spec.c:994]` |
| 49 | S | `K_CRUSH` | 0 | 0 | - | crusher cycling forever | `[DOOM p_switch.c:419]` |
| 50 | S | `K_CLOSE` | 0 | 0 | - | close, stay closed | `[DOOM p_switch.c:425]` |
| 51 | S | `K_SECRET` | 0 | 0 | - | secret exit | `[DOOM p_switch.c:431]` |
| 52 | W | `K_EXIT` | 0 | 0 | - | exit level | `[DOOM p_spec.c:677]` |
| 53 | W | `K_PERPETUAL` | 0 | 0 | - | perpetual lift | `[DOOM p_spec.c:682]` |
| 54 | W | `K_PLAT_STOP` | 0 | 0 | - | stop perpetual lift | `[DOOM p_spec.c:688]` |
| 55 | S | `K_RAISE_CRUSH` | 0 | 0 | - | floor to ceiling - 8, crushing | `[DOOM p_switch.c:437]` |
| 56 | W | `K_RAISE_CRUSH` | 0 | 0 | - | floor to ceiling - 8, crushing | `[DOOM p_spec.c:694]` |
| 57 | W | `K_CRUSH_STOP` | 0 | 0 | - | stop crushers | `[DOOM p_spec.c:700]` |
| 58 | W | `K_RAISE_24` | 0 | 0 | - | floor up 24 | `[DOOM p_spec.c:706]` |
| 59 | W | `K_RAISE_24C` | 0 | 0 | - | floor up 24, take flat | `[DOOM p_spec.c:712]` |
| 60 | S | `K_LOWER` | 1 | 0 | - | floor to lowest neighbour floor | `[DOOM p_switch.c:532]` |
| 61 | S | `K_OPEN` | 1 | 0 | - | open, stay open | `[DOOM p_switch.c:538]` |
| 62 | S | `K_LIFT` | 1 | 0 | - | lift down, wait, up | `[DOOM p_switch.c:544]` |
| 63 | S | `K_DOOR` | 1 | 0 | - | open, wait 150 tics, close | `[DOOM p_switch.c:550]` |
| 64 | S | `K_RAISE_CEIL` | 1 | 0 | - | floor to lowest neighbour ceiling | `[DOOM p_switch.c:556]` |
| 65 | S | `K_RAISE_CRUSH` | 1 | 0 | - | floor to ceiling - 8, crushing | `[DOOM p_switch.c:574]` |
| 66 | S | `K_RAISE_24C` | 1 | 0 | - | floor up 24, take flat | `[DOOM p_switch.c:562]` |
| 67 | S | `K_RAISE_32C` | 1 | 0 | - | floor up 32, take flat | `[DOOM p_switch.c:568]` |
| 68 | S | `K_RAISE_NEXTC` | 1 | 0 | - | floor to next higher floor, take flat | `[DOOM p_switch.c:580]` |
| 69 | S | `K_RAISE_NEXT` | 1 | 0 | - | floor to next higher floor | `[DOOM p_switch.c:586]` |
| 70 | S | `K_LOWER_HIGH` | 1 | 1 | - | floor to highest neighbour floor | `[DOOM p_switch.c:592]` |
| 71 | S | `K_LOWER_HIGH` | 0 | 1 | - | floor to highest neighbour floor | `[DOOM p_switch.c:413]` |
| 72 | W | `K_CEIL_8` | 1 | 0 | - | ceiling to floor + 8, crushing | `[DOOM p_spec.c:787]` |
| 73 | W | `K_CRUSH` | 1 | 0 | - | crusher cycling forever | `[DOOM p_spec.c:792]` |
| 74 | W | `K_CRUSH_STOP` | 1 | 0 | - | stop crushers | `[DOOM p_spec.c:797]` |
| 75 | W | `K_CLOSE` | 1 | 0 | - | close, stay closed | `[DOOM p_spec.c:802]` |
| 76 | W | `K_CLOSE30` | 1 | 0 | - | close, reopen after 30 s | `[DOOM p_spec.c:807]` |
| 77 | W | `K_CRUSH` | 1 | 1 | - | crusher cycling forever | `[DOOM p_spec.c:812]` |
| 79 | W | `K_LIGHT_OFF` | 1 | 0 | - | light 35 | `[DOOM p_spec.c:817]` |
| 80 | W | `K_LIGHT_MAX` | 1 | 0 | - | light to brightest neighbour | `[DOOM p_spec.c:822]` |
| 81 | W | `K_LIGHT_ON` | 1 | 0 | - | light 255 | `[DOOM p_spec.c:827]` |
| 82 | W | `K_LOWER` | 1 | 0 | - | floor to lowest neighbour floor | `[DOOM p_spec.c:832]` |
| 83 | W | `K_LOWER_HIGH` | 1 | 0 | - | floor to highest neighbour floor | `[DOOM p_spec.c:837]` |
| 84 | W | `K_LOWER_C` | 1 | 0 | - | floor to lowest, take model flat and special | `[DOOM p_spec.c:842]` |
| 86 | W | `K_OPEN` | 1 | 0 | - | open, stay open | `[DOOM p_spec.c:847]` |
| 87 | W | `K_PERPETUAL` | 1 | 0 | - | perpetual lift | `[DOOM p_spec.c:852]` |
| 88 | W | `K_LIFT` | 1 | 0 | - | lift down, wait, up | `[DOOM p_spec.c:857]` |
| 89 | W | `K_PLAT_STOP` | 1 | 0 | - | stop perpetual lift | `[DOOM p_spec.c:862]` |
| 90 | W | `K_DOOR` | 1 | 0 | - | open, wait 150 tics, close | `[DOOM p_spec.c:867]` |
| 91 | W | `K_RAISE_CEIL` | 1 | 0 | - | floor to lowest neighbour ceiling | `[DOOM p_spec.c:872]` |
| 92 | W | `K_RAISE_24` | 1 | 0 | - | floor up 24 | `[DOOM p_spec.c:877]` |
| 93 | W | `K_RAISE_24C` | 1 | 0 | - | floor up 24, take flat | `[DOOM p_spec.c:882]` |
| 94 | W | `K_RAISE_CRUSH` | 1 | 0 | - | floor to ceiling - 8, crushing | `[DOOM p_spec.c:887]` |
| 95 | W | `K_RAISE_NEXTC` | 1 | 0 | - | floor to next higher floor, take flat | `[DOOM p_spec.c:892]` |
| 96 | W | `K_RAISE_SHORT` | 1 | 0 | - | floor up by shortest lower texture | `[DOOM p_spec.c:898]` |
| 97 | W | `K_TELEPORT` | 1 | 0 | - | teleport | `[DOOM p_spec.c:904]` |
| 98 | W | `K_LOWER_HIGH` | 1 | 1 | - | floor to highest neighbour floor | `[DOOM p_spec.c:909]` |
| 99 | S | `K_OPEN` | 1 | 1 | blue | open, stay open | `[DOOM p_switch.c:628]` |
| 100 | W | `K_STAIRS` | 0 | 1 | - | build stairs | `[DOOM p_spec.c:736]` |
| 101 | S | `K_RAISE_CEIL` | 0 | 0 | - | floor to lowest neighbour ceiling | `[DOOM p_switch.c:443]` |
| 102 | S | `K_LOWER_HIGH` | 0 | 0 | - | floor to highest neighbour floor | `[DOOM p_switch.c:449]` |
| 103 | S | `K_OPEN` | 0 | 0 | - | open, stay open | `[DOOM p_switch.c:455]` |
| 104 | W | `K_LIGHT_MIN` | 0 | 0 | - | light to darkest neighbour | `[DOOM p_spec.c:718]` |
| 105 | W | `K_DOOR` | 1 | 1 | - | open, wait 150 tics, close | `[DOOM p_spec.c:914]` |
| 106 | W | `K_OPEN` | 1 | 1 | - | open, stay open | `[DOOM p_spec.c:919]` |
| 107 | W | `K_CLOSE` | 1 | 1 | - | close, stay closed | `[DOOM p_spec.c:924]` |
| 108 | W | `K_DOOR` | 0 | 1 | - | open, wait 150 tics, close | `[DOOM p_spec.c:724]` |
| 109 | W | `K_OPEN` | 0 | 1 | - | open, stay open | `[DOOM p_spec.c:730]` |
| 110 | W | `K_CLOSE` | 0 | 1 | - | close, stay closed | `[DOOM p_spec.c:742]` |
| 111 | S | `K_DOOR` | 0 | 1 | - | open, wait 150 tics, close | `[DOOM p_switch.c:461]` |
| 112 | S | `K_OPEN` | 0 | 1 | - | open, stay open | `[DOOM p_switch.c:467]` |
| 113 | S | `K_CLOSE` | 0 | 1 | - | close, stay closed | `[DOOM p_switch.c:473]` |
| 114 | S | `K_DOOR` | 1 | 1 | - | open, wait 150 tics, close | `[DOOM p_switch.c:598]` |
| 115 | S | `K_OPEN` | 1 | 1 | - | open, stay open | `[DOOM p_switch.c:604]` |
| 116 | S | `K_CLOSE` | 1 | 1 | - | close, stay closed | `[DOOM p_switch.c:610]` |
| 117 | U | `K_DOOR` | 1 | 1 | - | open, wait 150 tics, close | `[DOOM p_switch.c:336]` |
| 118 | U | `K_OPEN` | 0 | 1 | - | open, stay open | `[DOOM p_switch.c:337]` |
| 119 | W | `K_RAISE_NEXT` | 0 | 0 | - | floor to next higher floor | `[DOOM p_spec.c:748]` |
| 120 | W | `K_LIFT` | 1 | 1 | - | lift down, wait, up | `[DOOM p_spec.c:929]` |
| 121 | W | `K_LIFT` | 0 | 1 | - | lift down, wait, up | `[DOOM p_spec.c:754]` |
| 122 | S | `K_LIFT` | 0 | 1 | - | lift down, wait, up | `[DOOM p_switch.c:479]` |
| 123 | S | `K_LIFT` | 1 | 1 | - | lift down, wait, up | `[DOOM p_switch.c:616]` |
| 124 | W | `K_SECRET` | 0 | 0 | - | secret exit | `[DOOM p_spec.c:760]` |
| 125 | W | `K_TELEPORT` | 0 | 0 | - | teleport | `[DOOM p_spec.c:765]` |
| 126 | W | `K_TELEPORT` | 1 | 0 | - | teleport | `[DOOM p_spec.c:934]` |
| 127 | S | `K_STAIRS` | 0 | 1 | - | build stairs | `[DOOM p_switch.c:485]` |
| 128 | W | `K_RAISE_NEXT` | 1 | 0 | - | floor to next higher floor | `[DOOM p_spec.c:940]` |
| 129 | W | `K_RAISE_NEXT` | 1 | 1 | - | floor to next higher floor | `[DOOM p_spec.c:945]` |
| 130 | W | `K_RAISE_NEXT` | 0 | 1 | - | floor to next higher floor | `[DOOM p_spec.c:774]` |
| 131 | S | `K_RAISE_NEXT` | 0 | 1 | - | floor to next higher floor | `[DOOM p_switch.c:491]` |
| 132 | S | `K_RAISE_NEXT` | 1 | 1 | - | floor to next higher floor | `[DOOM p_switch.c:622]` |
| 133 | S | `K_OPEN` | 0 | 1 | blue | open, stay open | `[DOOM p_switch.c:497]` |
| 134 | S | `K_OPEN` | 1 | 1 | red | open, stay open | `[DOOM p_switch.c:630]` |
| 135 | S | `K_OPEN` | 0 | 1 | red | open, stay open | `[DOOM p_switch.c:499]` |
| 136 | S | `K_OPEN` | 1 | 1 | yellow | open, stay open | `[DOOM p_switch.c:632]` |
| 137 | S | `K_OPEN` | 0 | 1 | yellow | open, stay open | `[DOOM p_switch.c:501]` |
| 138 | S | `K_LIGHT_ON` | 1 | 0 | - | light 255 | `[DOOM p_switch.c:638]` |
| 139 | S | `K_LIGHT_ZERO` | 1 | 0 | - | light 0 | `[DOOM p_switch.c:644]` |
| 140 | S | `K_RAISE_512` | 0 | 0 | - | floor up 512 | `[DOOM p_switch.c:507]` |
| 141 | W | `K_CRUSH` | 0 | 0 | - | crusher cycling forever | `[DOOM p_spec.c:780]` |

Where kDOOM's kind differs from what the original does for the same number:

- 40: the original raises the ceiling *and* lowers the floor
  (`EV_DoCeiling( line, raiseToHighest );` and `EV_DoFloor( line, lowerFloorToLowest );`
  `[DOOM p_spec.c:666]`, `[DOOM p_spec.c:667]`); kDOOM only raises the ceiling.
- 139: the original sets light 35 (`EV_LightTurnOn(line,35)` `[DOOM p_switch.c:646]`);
  kDOOM sets 0.
- 141: the original's crusher is silent (`[DOOM p_spec.c:782]`); kDOOM's crushers make
  no sound in any case.

Specials 48 (scrolling wall) and the sector specials are not linedef actions; Chapter
23 handles them.

### sector_point

```c

/**
 * @brief Point inside-ish a sector (midpoint of one of its lines)
 *
 * @param s sector
 * @param x receives x
 * @param y receives y
 */
```

Line 202 is blank. The Doxygen comment explains the function: it finds a point
"inside-ish" a sector, the middle of one of its lines. `@param x receives x` tells you
`x` is an output: the function writes the answer through the pointer. Static functions
are documented here in the `.c` file.

```c
static void sector_point(const sector_t *s, float *x, float *y) {
```

`static void`: visible only in this file, returns nothing. `const sector_t *s` is a
pointer to a sector the function will not change `[C11 6.7.3]`. `float *x` and
`float *y` are pointers to where the result goes.

```c
  for (int i = 0; i < g_map.num_lines; ++i) {
    const line_t *l = &g_map.lines[i];
```

A `for` loop over every linedef index `i` from 0 to `g_map.num_lines - 1`
`[C11 6.8.5.3]`. `++i` adds 1 to `i` `[C11 6.5.3.1]`. `l` points at linedef `i`:
`g_map.lines[i]` is the element, `&` takes its address `[C11 6.5.3.2]`.

```c
    if (l->front == s || l->back == s) {
```

If the sector is on the front or the back of this line. `||` is true if either side is
true and does not evaluate the right side when the left is already true
`[C11 6.5.14]`.

```c
      *x = (l->v1->x + l->v2->x) / 2;
      *y = (l->v1->y + l->v2->y) / 2;
      return;
```

Store the midpoint of the line: the average of the two endpoints' x and y. `l->v1->x`
follows two pointers: `l->v1` is the first vertex, `->x` its x `[C11 6.5.2.3]`.
Dividing a `float` by the `int` 2 converts the 2 to `float` first
`[C11 6.3.1.8]`. For a line from (64, 0) to (192, 0) the point is (128, 0).
`*x = ...` writes through the pointer. Then `return` leaves the function
`[C11 6.8.6.4]`.

```c
    }
  }
}
```

Close the `if`, the loop and the function. If no line touches the sector, the outputs
are left as they were; the caller sets them to 0 first.

The original plays a sector's sounds from `soundorg`, the centre of the sector's
bounding box `[DOOM p_setup.c:556]`, `[DOOM p_setup.c:557]`. kDOOM's midpoint of one
line is cheaper and close enough for stereo panning and distance.

### sector_sound

```c

/**
 * @brief Play a sound from a sector
 *
 * @param s sector
 * @param name sound name without DS
 */
```

Blank line 220, then the documentation: play a sound from a sector. `name` is the
sound's name without the `DS` prefix; the WAD lump of the door sound is `DSDOROPN`,
and the original builds lump names the same way, `sprintf(name, "ds%s", sfxname);`
`[DOOM i_sound.c:201]`.

```c
static void sector_sound(const sector_t *s, const char *name) {
  float x = 0, y = 0;
```

The function header, then two local `float`s set to 0. The `int` constant `0` converts
to `0.0f` `[C11 6.3.1.4]`.

```c
  sector_point(s, &x, &y);
  sound_play(name, x, y);
}
```

Find the sector's point, writing into `x` and `y` through their addresses, and play the
sound there with `sound_play` (Chapter 25). Close the function. The sound names kDOOM
uses are the original's: `DOROPN`, `DORCLS`, `PSTART` (`[DOOM sounds.c:136]`,
`[DOOM sounds.c:138]`, `[DOOM sounds.c:139]`).

### neighbor

```c

/**
 * @brief Lowest or highest neighbouring floor or ceiling
 *
 * @param s sector
 * @param ceil true for ceilings, false for floors
 * @param highest true for the highest, false for the lowest
 * @param def value when there are no neighbours
 * @return height
 */
```

Blank line 232, then the documentation. `neighbor` answers four questions with two
flags: lowest floor, highest floor, lowest ceiling, highest ceiling around `s`. `def`
is the starting value, returned unchanged if there are no neighbours.

```c
static float neighbor(const sector_t *s, bool ceil, bool highest, float def) {
  float h = def;
```

The header and `h`, the running answer, which starts at `def`.

```c
  for (int i = 0; i < g_map.num_lines; ++i) {
    const sector_t *o = map_other(&g_map.lines[i], s);
```

Loop over every linedef. `o` is the sector across line `i` from `s`, or `NULL` if the
line does not touch `s` or has only one side.

```c
    float v = o ? (ceil ? o->ceil : o->floor) : h;
```

`v` is the value to compare. If there is a neighbour (`o` is not `NULL`, which in a
condition counts as true `[C11 6.5.15]`), `v` is its ceiling or floor, chosen by
`ceil ? o->ceil : o->floor`. If not, `v` is `h` itself, so the next line changes
nothing. The conditional operator `a ? b : c` evaluates `a`, then only one of `b` or
`c` `[C11 6.5.15]`.

```c
    h = highest ? fmaxf(h, v) : fminf(h, v);
```

Keep the larger (`fmaxf`) or the smaller (`fminf`) of `h` and `v`
`[C11 7.12.12.2]`, `[C11 7.12.12.3]`. These are the `float` versions; they return the
larger or smaller argument.

```c
  }
  return h;
}
```

Close the loop, return the answer, close the function.

A worked example. Sector 5 has floor 0 and touches three neighbours with floors -16,
24 and 64. `neighbor(s, false, false, s->floor)` starts at 0 and keeps the minimum:
`min(0, -16) = -16`, `min(-16, 24) = -16`, `min(-16, 64) = -16`. Answer: -16. Because
it starts at the sector's own floor, the answer is never above that floor, which is the
same as the original lift's `if (plat->low > sec->floorheight) plat->low =
sec->floorheight;` `[DOOM p_plats.c:211]`, `[DOOM p_plats.c:212]`.
`neighbor(s, false, true, -32768.0f)` keeps the maximum: 64.

The original's `P_FindHighestFloorSurrounding` starts at `-500*FRACUNIT`
`[DOOM p_spec.c:302]`, `P_FindLowestCeilingSurrounding` at `MAXINT`
`[DOOM p_spec.c:387]` and `P_FindHighestCeilingSurrounding` at 0
`[DOOM p_spec.c:412]`. kDOOM's callers pass their own `def` instead, as the next
chapters show.

### next_floor

```c

/**
 * @brief Lowest neighbouring floor higher than this sector's floor
 *
 * @param s sector
 * @return height, or the sector's floor if none is higher
 */
```

Blank line 251, then the documentation: the lowest neighbouring floor that is higher
than this sector's floor, the original's `P_FindNextHighestFloor`
`[DOOM p_spec.c:329]`.

```c
static float next_floor(const sector_t *s) {
  float h = 32767.0f;
```

The header and `h`, which starts at 32767.0f, a value higher than any Doom height
(map heights are stored as `short` in the `SECTORS` lump, `[DOOM doomdata.h:143]`,
`[DOOM doomdata.h:144]`, a 16-bit signed number on the PC, at most 32767). The `f` suffix makes the
constant a `float` `[C11 6.4.4.2]`.

```c
  for (int i = 0; i < g_map.num_lines; ++i) {
    const sector_t *o = map_other(&g_map.lines[i], s);
```

Loop over every linedef and get the sector across it from `s`.

```c
    if (o && o->floor > s->floor)
      h = fminf(h, o->floor);
```

If there is a neighbour and its floor is higher than ours, keep the lower of `h` and
that floor. `&&` checks `o` first and does not touch `o->floor` when `o` is `NULL`
`[C11 6.5.13]` (paragraph 4).

```c
  }
  return h == 32767.0f ? s->floor : h;
}
```

If `h` is still 32767, no neighbour was higher, and the function returns the sector's
own floor, as the original does with `if (!h) return currentheight;`
`[DOOM p_spec.c:364]`, `[DOOM p_spec.c:365]`. Comparing floats with `==` is exact
`[C11 6.5.9]`, and 32767.0f is exactly representable, so this test is safe.

Example: floor 0, neighbours -16, 24, 64: the floors above 0 are 24 and 64, and the
lowest of them is 24. The original keeps at most 20 heights in a fixed array and stops
with an error message after that `[DOOM p_spec.c:355]` to `[DOOM p_spec.c:359]`;
kDOOM keeps a running minimum and has no limit.

### free_mover

```c

/**
 * @brief Free mover slot
 *
 * @return slot or NULL
 */
```

Blank line 267, then the documentation: find a free mover slot, or `NULL`.

```c
static mover_t *free_mover(void) {
```

`mover_t *free_mover(void)`: returns a pointer to a `mover_t`, takes no arguments.

```c
  for (int i = 0; i < MAX_MOVERS; ++i)
    if (!movers[i].s)
      return &movers[i];
```

For each of the 128 slots, if its `s` is `NULL` (`!movers[i].s` is true for a null
pointer `[C11 6.5.3.3]`), return the address of that slot. The `for` and `if` have no
braces because each controls a single statement.

```c
  return NULL;
}
```

All slots are in use: return `NULL` `[C11 7.19]`. The original stops the whole game
with an error when its plat list is full, `I_Error ("P_AddActivePlat: no more
plats!");` `[DOOM p_plats.c:298]`; kDOOM simply does not start the move.

### find_mover

```c

/**
 * @brief Mover currently moving a sector
 *
 * @param s sector
 * @return mover or NULL
 */
```

Blank line 279 and the documentation: the mover currently moving sector `s`, or
`NULL`.

```c
static mover_t *find_mover(const sector_t *s) {
  for (int i = 0; i < MAX_MOVERS; ++i)
    if (movers[i].s == s)
      return &movers[i];
  return NULL;
}
```

The same loop, but it compares the slot's sector pointer with `s`. Comparing two
pointers with `==` is true when they point at the same object `[C11 6.5.9]`. Because
`add_mover` never starts a second mover on a busy sector, a sector has at most one
mover and the first match is the only one. Doors (Chapter 21) use this to reverse a
door that is already moving.

### add_mover

```c

/**
 * @brief Start moving a sector plane
 *
 * @param s sector (must not be busy)
 * @param h plane height (&s->floor or &s->ceil)
 * @param to target height
 * @param speed units per tick
 * @return mover or NULL if busy or out of slots
 */
```

Blank line 292 and the documentation. `add_mover` is how every action starts moving a
plane. It returns `NULL` if the sector is already moving or all slots are used.

```c
static mover_t *add_mover(sector_t *s, float *h, float to, float speed) {
  mover_t *m = s->busy ? NULL : free_mover();
```

The header. `m` is `NULL` if `s->busy` is true; otherwise it is a free slot (which may
also be `NULL`). This is the original's "skip sectors that already have a thinker"
rule, `if (sec->specialdata) continue;` `[DOOM p_floor.c:277]`,
`[DOOM p_floor.c:278]`.

```c
  if (!m)
    return NULL;
```

No slot: give up and return `NULL`.

```c
  *m = (mover_t){.s = s, .h = h, .to = to, .back = *h, .speed = speed};
```

Fill the slot in one statement. `(mover_t){...}` is a **compound literal**: an unnamed
`mover_t` value built on the spot `[C11 6.5.2.5]`. `.s = s` and the others are
**designated initializers**: they name the field they set `[C11 6.7.9]`. Every field not
named (`wait`, `timer`, `returned`, `door`, `crush`, `loop`) is set to zero or `false`
`[C11 6.7.9]` (paragraph 21, which refers to paragraph 10). `back = *h` remembers the
current height, the place to come back to. Assigning the whole structure with `*m = ...`
copies every field `[C11 6.5.16.1]`.

```c
  s->busy = true;
  return m;
}
```

Mark the sector busy, so no other action starts on it, and return the new mover so the
caller can set the extra fields (`wait`, `door`, ...).

Example: a lift sector at floor 64 with lowest neighbour 0. `add_mover(s, &s->floor,
0, 4.0f)` gives `s = s, h = &s->floor, to = 0, back = 64, speed = 4`, everything else
0, and sets `s->busy`.

### victim

```c

/**
 * @brief Living object in a sector that sticks up above a height
 *
 * @param s sector
 * @param ceil ceiling height to test against
 * @return object or NULL
 */
```

Blank line 310 and the documentation: find a living object in sector `s` whose top
sticks up above height `ceil`. This is what a closing door or a crushing ceiling would
hit.

```c
static mobj_t *victim(const sector_t *s, float ceil) {
  for (int i = 0; i < MAX_MOBJS; ++i) {
    mobj_t *o = &g_mobjs[i];
```

The header, a loop over every object slot of the object pool `g_mobjs`
(`MAX_MOBJS` is 2048, `[kDOOM src/mobj.h:42]`), and `o`, a pointer to slot `i`.

```c
    if (o->info && (o->flags & MF_SHOOTABLE) && o->sector == s &&
        o->z + o->info->height > ceil)
```

The object must be in use (`o->info` is not `NULL`; a free slot has `info == NULL`,
`[kDOOM src/mobj.h:50]`), shootable (`o->flags & MF_SHOOTABLE` is non-zero; the flag
is 2, `[kDOOM src/info.h:40]`; dead bodies lose it in `kill`,
`[kDOOM src/mobj.c:234]`), standing in this sector, and its top, `o->z` (feet) plus
`o->info->height`, must be above `ceil`. A player at z = 0 with height 56 under a
ceiling coming down to 50 is a victim: 0 + 56 > 50.

```c
      return o;
  }
  return NULL;
}
```

Return the first such object, or `NULL` after the loop. Only an object whose centre is
in the sector counts (`o->sector == s`); the original's `P_ChangeSector` checks every
thing in the blocks around the sector instead, and its crush damage is
`P_DamageMobj(thing,NULL,NULL,10);` every fourth tic `[DOOM p_map.c:1298]`,
`[DOOM p_map.c:1300]`, which Chapter 21's `squashing` copies.

### other_sector

```c
/**
 * @brief First neighbouring sector other than one to skip
 *
 * @param s sector
 * @param skip sector to pass over (may be NULL)
 * @return neighbour or NULL
 */
```

The documentation (line 593 above it is the blank line that ends Chapter 23's
`act_light_off`). `other_sector` returns the first neighbour of `s` that is not `skip`.
The donut (Chapter 22) uses it to step outward: pillar, then ring, then the sector
beyond.

```c
static sector_t *other_sector(const sector_t *s, const sector_t *skip) {
  for (int i = 0; i < g_map.num_lines; ++i) {
    sector_t *o = map_other(&g_map.lines[i], s);
```

The header, the loop over all linedefs, and `o`, the sector across line `i`. `o` is not
`const` because the caller will change the sector it returns.

```c
    if (o && o != skip)
      return o;
  }
  return NULL;
}
```

If there is a neighbour and it is not the one to skip, return it. After the loop,
`NULL`. With `skip == NULL`, the first neighbour found is returned, since no real sector
pointer equals `NULL` `[C11 6.3.2.3]`.

### floor_model

```c

/**
 * @brief Neighbouring sector whose floor is at a height
 *
 * @param s sector
 * @param h floor height
 * @return neighbour or NULL
 */
```

Blank line 609 and the documentation: the neighbour whose floor is at height `h`.
"Lower and change" (Chapter 22) uses it to find the sector whose floor picture and
special to copy, as the original searches for the neighbour at the destination height
`[DOOM p_floor.c:419]` to `[DOOM p_floor.c:423]`.

```c
static sector_t *floor_model(const sector_t *s, float h) {
  for (int i = 0; i < g_map.num_lines; ++i) {
    sector_t *o = map_other(&g_map.lines[i], s);
    if (o && o->floor == h)
      return o;
```

The loop, the neighbour, and the test `o->floor == h`: an exact match. The height was
taken from a neighbour's floor in the first place, so an exact comparison finds it.

```c
  }
  return NULL;
}
```

Close the loop, return `NULL` if no match, close the function.

### lower_height

```c

/**
 * @brief Height of a sidedef's lower texture
 *
 * @param side sidedef index
 * @return texture height, or 32767 without a texture
 */
```

Blank line 625 and the documentation: the height of a sidedef's lower texture, or
32767 when it has none.

```c
static float lower_height(int side) {
  const pic_t *p = gfx_tex(g_map.sides[side].bot);
```

The header takes a sidedef index. `g_map.sides[side].bot` is the bottom (lower) texture
number of that sidedef, `-1` for none (`[kDOOM src/map.h:79]`). `gfx_tex` returns the
texture, or `NULL` for -1 (`[kDOOM src/gfx.c:507]`, `[kDOOM src/gfx.c:508]`).

```c
  return p ? (float)p->h : 32767.0f;
}
```

If there is a texture, return its height `p->h` converted to `float` by the **cast**
`(float)` `[C11 6.5.4]`; otherwise 32767, which loses every `fminf` comparison. Close
the function.

### shortest_lower

```c

/**
 * @brief Shortest lower texture on the two-sided lines around a sector
 *
 * @param s sector
 * @return height, 0 if there is none
 */
```

Blank line 636 and the documentation: the shortest lower texture on the two-sided lines
around a sector, or 0 if there is none. This is the original's `raiseToTexture`
search `[DOOM p_floor.c:372]` to `[DOOM p_floor.c:399]`.

```c
static float shortest_lower(const sector_t *s) {
  float h = 32767.0f;
  for (int i = 0; i < g_map.num_lines; ++i) {
    const line_t *l = &g_map.lines[i];
```

The header, `h` starting at 32767, the loop, and `l`, a pointer to the line.

```c
    if (l->back && (l->front == s || l->back == s))
      h = fminf(h, fminf(lower_height(l->side[0]), lower_height(l->side[1])));
```

For a two-sided line (`l->back` is not `NULL`) that touches the sector, keep the
smallest of `h`, the front side's lower texture height and the back side's.
`l->side[0]` and `l->side[1]` are the sidedef indices (`[kDOOM src/map.h:89]`).

```c
  }
  return h == 32767.0f ? 0.0f : h;
}
```

If nothing was found, return 0 (do not move); otherwise the height. In the original
`minsize` starts at `MAXINT` `[DOOM p_floor.c:374]` and is added to the floor even if
nothing was found `[DOOM p_floor.c:398]`, `[DOOM p_floor.c:399]`; kDOOM returns 0 so
the floor stays put.

Example: a sector surrounded by lines whose lower textures are 64, 128 and 24 pixels
tall: the answer is 24, so special 30 raises the floor by 24.

### light_neighbor

```c

/**
 * @brief Brightest or darkest neighbouring light level
 *
 * @param s sector
 * @param brightest true for the brightest, false for the darkest
 * @param v starting value
 * @return light level
 */
```

Blank line 652 and the documentation: the brightest or darkest light around a sector,
starting from `v`. It sits with the shared helpers, and its callers are the light
actions `act_light_max` and `act_light_min` of Chapter 23
(`[kDOOM src/spec.c:897]`, `[kDOOM src/spec.c:909]`).

```c
static int light_neighbor(const sector_t *s, bool brightest, int v) {
  for (int i = 0; i < g_map.num_lines; ++i) {
    const sector_t *o = map_other(&g_map.lines[i], s);
```

The header, the loop and the neighbour.

```c
    if (o && (brightest ? o->light > v : o->light < v))
      v = o->light;
```

If there is a neighbour that is brighter than `v` (when `brightest` is true) or darker
(when it is false), take its light. The conditional operator picks which comparison is
evaluated `[C11 6.5.15]`.

```c
  }
  return v;
}
```

Close the loop, return the level, close the function. The original's equivalents are
the search in `EV_LightTurnOn` with `bright = 0` `[DOOM p_lights.c:290]` to
`[DOOM p_lights.c:301]` and `P_FindMinSurroundingLight` `[DOOM p_spec.c:454]` to
`[DOOM p_spec.c:475]`.

## How it fits

- `game.c` calls `spec_load` after a map loads and its things are spawned
  (`[kDOOM src/game.c:89]`), and `spec_tick` once per tic after the player and the
  monsters moved (`[kDOOM src/game.c:162]`).
- `player.c` calls `spec_use` when the player presses use (`[kDOOM src/player.c:596]`)
  and `spec_move` after every move (`[kDOOM src/player.c:530]`).
- `mobj.c` calls `spec_use` when a monster bumps into a special-1 door
  (`[kDOOM src/mobj.c:698]` to `[kDOOM src/mobj.c:700]`), `spec_move` after a monster
  step (`[kDOOM src/mobj.c:716]`), `spec_shoot` when a bullet hits a wall
  (`[kDOOM src/mobj.c:378]`) and `spec_boss_death` when a counted monster dies
  (`[kDOOM src/mobj.c:240]`).
- Chapter 24's `find_special` searches `specials` for a line's special and trigger,
  and `run_action` calls `actions[e->kind]` for the line's back sector (`U`), for every
  tagged sector (`S`, `W`, `G`), or once (`kind >= K_ONCE`).
- Every action of Chapters 21 and 22 starts with `add_mover`, picks its target with
  `neighbor`, `next_floor`, `shortest_lower` or `floor_model`, and plays sounds with
  `sector_sound`. `victim` is used by `squashing` in Chapter 21; `find_mover` by
  `door` and `act_plat_stop`; `other_sector` by `act_donut`; `light_neighbor` by the
  light actions of Chapter 23.

## Checkpoint

`spec.c` does not compile on its own yet: the `actions[]` array and the trigger
functions arrive in Chapter 24. With the complete source in place you can check the
table against real maps:

```sh
make
make run
```

`make run` starts `kdoom -iwad wad/doom1.wad -warp 1 1` (the `run` target of the
Makefile). The shareware maps use these specials (counted from the `LINEDEFS` lumps of
`doom1.wad`):

| Map | Specials on its linedefs (number x count) |
|-----|-------------------------------------------|
| E1M1 | 1 x 8, 11 x 1, 36 x 1, 48 x 8, 88 x 1 |
| E1M2 | 1 x 15, 9 x 1, 11 x 1, 28 x 2, 31 x 2, 46 x 1, 62 x 6, 88 x 11, 103 x 3 |
| E1M3 | 1 x 12, 2 x 9, 8 x 1, 11 x 1, 20 x 2, 26 x 2, 27 x 2, 31 x 4, 35 x 3, 51 x 1, 62 x 4, 63 x 1, 88 x 7, 90 x 2, 103 x 1 |

Find each number in the decoded table above. In E1M1, open the doors (special 1) with
use, ride the walk-over lift (88) and press the exit switch (11). On E1M2 shoot the gun
door (46). You can now:

- read any row of the specials table and say what the line does;
- explain why the table is data and the original is a `switch`;
- name the fields of `mover_t` and say what each one is for;
- compute the lowest, highest and next higher neighbouring floor of a sector by hand.

## Exercises

1. What are the values of `K_RAISE_512`, `K_ONCE`, `K_CRUSH_STOP` and `K_SECRET`?
2. Decode the row `{123, 'S', K_LIFT, 1, 1, 0}` in words.
3. Write the row you would add for a hypothetical special 200: a walk-over line, usable
   once, that opens a door fast and needs the yellow key.
4. A sector has floor 32 and ceiling 128. Its neighbours have floors 0, 48 and 96 and
   ceilings 72, 128 and 200. What do `neighbor(s, false, false, s->floor)`,
   `neighbor(s, false, true, -32768.0f)`, `neighbor(s, true, false, 32767.0f)`,
   `neighbor(s, true, true, s->ceil)` and `next_floor(s)` return?
5. Why does `add_mover` set `back` to `*h` and not leave it 0?
6. Why can `mover_t` move both floors and ceilings with the same code?
7. Which original constant matches `MAX_BUTTONS`, and which matches the one-second
   switch pop-back?
8. What does `shortest_lower` return for a sector with no two-sided lines, and why is
   that safer than the original's behaviour?

## Answers

1. Counting from `K_DOOR` = 0: `K_RAISE_512` = 16, `K_ONCE` = 31, `K_CRUSH_STOP` = 31
   (set equal to `K_ONCE`), `K_SECRET` = 34.
2. Special 123, a switch, kind lift (lower to the lowest neighbour, wait, come back
   up), repeatable, fast (blazing, 8 units per tic), no key.
3. `{200, 'W', K_OPEN, 0, 1, 2}`: walk, open and stay open, once, fast, key bit 2
   (yellow).
4. Lowest floor: start 32, minimum with 0, 48, 96 is 0. Highest floor: 96. Lowest
   ceiling: start 32767, minimum is 72. Highest ceiling: start 128, maximum is 200. Next
   higher floor: the floors above 32 are 48 and 96, the lowest is 48.
5. `back` is where the plane returns to after waiting. A lift must come back to the
   height it started at; the only place that height is known is the plane itself when
   the mover starts, so `add_mover` copies `*h` into `back`.
6. Because the mover holds a pointer `h` to the height, either `&s->floor` or
   `&s->ceil`, and all reading and writing go through `*h`.
7. `MAXBUTTONS 16` `[DOOM p_spec.h:244]` and `BUTTONTIME 35` `[DOOM p_spec.h:247]`
   (kDOOM uses `TICRATE`, also 35).
8. It returns 0, so the floor does not move. The original starts `minsize` at `MAXINT`
   and adds it to the floor height anyway `[DOOM p_floor.c:374]`,
   `[DOOM p_floor.c:398]`, `[DOOM p_floor.c:399]`, which would send the floor to an
   absurd height.

> **Next:** [Chapter 21 - Movers: Doors and Lifts](chapter-21-doors-and-lifts.md)
