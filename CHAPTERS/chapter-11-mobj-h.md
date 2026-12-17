# Chapter 11 - mobj.h

> **Before you start:** [Chapter 10 - The Thing Table](chapter-10-the-thing-table.md)
>
> **Goal:** declare the map object, the record that holds one live monster, item,
> projectile or effect, and the functions that create, move, hurt and remove it.
>
> **Files:** `src/mobj.h` lines 1-173

## What you'll build

Chapter 10 wrote the *thing table*: one constant `info_t` record per kind of thing,
describing what every Imp, every shotgun and every rocket has in common. That table
never changes while the game runs. But a level holds many Imps at once, each at its own
place, each with its own health, each facing its own way and each at its own point in
its animation. Something has to hold those per-object values.

That something is the **map object**, `mobj_t` (say "em-ob"). This chapter writes the
header `src/mobj.h`, which:

- defines two constants: the size of the object pool (`MAX_MOBJS`, 2048) and the
  special height `ONFLOOR` that means "put it on the floor";
- defines the `mobj_t` structure with every field a live object needs;
- declares the global array `g_mobjs`, the *pool* that holds every object;
- declares the eleven public functions that the rest of kDOOM uses to spawn, remove,
  animate, move, damage and shoot objects.

The header has no code that runs. Chapters 12 to 15 write `src/mobj.c`, which
implements every function declared here.

## New idea: a definition and an instance

Think of a cookie cutter and the cookies. The cutter (the `info_t` row for type 3001,
the Imp) says what shape every Imp cookie has: 60 health, radius 20, height 56, speed 2.
Each cookie (one `mobj_t`) is a separate object made from that cutter. You can bite one
cookie without changing the cutter or the other cookies.

In kDOOM:

| | Definition | Instance |
|-|------------|----------|
| Type | `info_t` (Chapter 10) | `mobj_t` (this chapter) |
| How many | one per thing type (125 rows) | one per object alive in the level |
| Changes during play | never (`const`) | every tick |
| Example value | Imp `health = 60` | this Imp's `health = 23` after a shotgun blast |

Every `mobj_t` has a pointer `info` back to its definition. When the code needs a fixed
property, such as the Imp's radius, it reads `mo->info->radius`. When it needs a
changing property, such as where this Imp stands, it reads `mo->x`.

The original Doom uses the same split. Its definition type is `mobjinfo_t`
`[DOOM info.h:1305-1331]` and its instance type is also called `mobj_t`
`[DOOM p_mobj.h:207-286]`, with a field `mobjinfo_t* info; // &mobjinfo[mobj->type]`
`[DOOM p_mobj.h:250]`.

## How the original Doom stores a map object

Here is the shape of Doom's `mobj_t`, condensed. The full structure is 80 lines long
`[DOOM p_mobj.h:207-286]`:

```c
typedef struct mobj_s
{
    thinker_t       thinker;        // list links + function to call each tic
    fixed_t         x, y, z;        // position
    struct mobj_s*  snext, *sprev;  // links in the sector's thing list
    angle_t         angle;          // orientation
    spritenum_t     sprite;
    int             frame;          // might be ORed with FF_FULLBRIGHT
    struct mobj_s*  bnext, *bprev;  // links in the blockmap
    struct subsector_s* subsector;
    fixed_t         floorz, ceilingz;
    fixed_t         radius, height;
    fixed_t         momx, momy, momz;
    int             validcount;
    mobjtype_t      type;
    mobjinfo_t*     info;
    int             tics;
    state_t*        state;
    int             flags, health;
    int             movedir, movecount;
    struct mobj_s*  target;
    int             reactiontime, threshold;
    struct player_s* player;
    int             lastlook;
    mapthing_t      spawnpoint;
    struct mobj_s*  tracer;
} mobj_t;
```

(This is a summary written for this book, not a copy. Open `p_mobj.h` to see the
real one, with one field per line.)

Three things in it are worth knowing because kDOOM does them differently.

### Fixed-point numbers versus `float`

Doom ran on 1993 PCs whose floating-point hardware was slow or missing. It stores
positions as `fixed_t`, which is a plain `int` `[DOOM m_fixed.h:38]` whose low 16 bits
are the fraction: `FRACBITS` is 16 `[DOOM m_fixed.h:35]` and `FRACUNIT` is `1<<16`
`[DOOM m_fixed.h:36]`. So the position 20.5 is stored as `20.5 * 65536 = 1343488`.
Angles are `angle_t`, an `unsigned` `[DOOM tables.h:78]` where a full turn is 2^32 and
45 degrees is `0x20000000` `[DOOM tables.h:68]`.

kDOOM uses `float` for positions and radians for angles. A `float` is a binary
floating-point number (Preamble 5); `20.5f` is stored exactly. A full turn is
`2 * pi`, about 6.2832 radians, and 45 degrees is `pi / 4`, about 0.7854. This makes
the code shorter (no `FixedMul`, no lookup tables), at the cost of not matching Doom's
arithmetic bit for bit. The README says so: kDOOM "does not reproduce Doom's random
number table or exact physics, so original demos cannot play back."

### Thinkers and linked lists versus a pool

Doom allocates every object with its zone allocator (`Z_Malloc` in `P_SpawnMobj`
`[DOOM p_mobj.c:490]`) and links it into a doubly linked list of *thinkers*, things that
get a function call every tic. `P_RunThinkers` walks that list `[DOOM p_tick.c:101-122]`.
Each object is also linked into its sector's list (`snext`, `sprev`) and into the
*blockmap*, a grid of 128-unit squares used to find nearby things quickly (`bnext`,
`bprev`).

kDOOM has none of those links. All objects live in one fixed array, `g_mobjs`, of 2048
slots. A slot is free when its `info` pointer is `NULL`. To visit every object the
code loops over the array. To find nearby objects it also loops over the array and
tests the distance. With a few hundred objects in a level this is fast enough on a
modern CPU, and it removes all list bookkeeping.

### Fields kDOOM does not need

kDOOM drops `validcount` (a marker used by Doom's sight and sound searches),
`threshold` (how long a monster ignores other attackers), `player` (kDOOM has one
player, reached through `g_player.mo`), `lastlook` (which of four players to look at
next), `spawnpoint` (for Nightmare respawn and deathmatch item respawn, which kDOOM
does not implement) and `tracer` (homing missiles; the README lists "Revenant missiles
do not home"). It also keeps `radius` and `height` only in `info`, because no object in
kDOOM changes its size (Doom quarters a corpse's height in `P_KillMobj`
`[DOOM p_inter.c:681]`).

## The pool and its size

`MAX_MOBJS` is 2048. Each `mobj_t` is 120 bytes on 64-bit Windows with GCC (measured
with `sizeof`, see Exercise 2), so the whole pool is `120 * 2048 = 245760` bytes, about
240 KB. It is a global array, so it has *static storage duration*: it exists for the
whole run of the program and starts filled with zero bytes `[C11 6.2.4]`
`[C11 6.7.9]`. A zero `info` pointer means "free slot", so at program start every slot
is free without any setup code.

Doom has no fixed limit on objects; a map is limited only by the zone memory. A level
with more than 2048 things at once would make `mobj_spawn` return `NULL` in kDOOM and
the extra things would simply not appear. Doom's shareware E1M1 has 138 things, so the
limit is far away for normal maps.

## The code

**src/mobj.h lines 1-45**
```c
/**
 * @file mobj.h
 * @brief Header for moving objects: monsters, projectiles, items and effects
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

#ifndef MOBJ_H
#define MOBJ_H

#include "info.h"
#include "map.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Maximum objects alive at once.
#define MAX_MOBJS 2048
// Spawn height meaning "on the floor".
#define ONFLOOR (-1.0e9f)

```

**src/mobj.h lines 46-67**
```c
/**
 * @brief A live object in the world
 */
typedef struct mobj_s {
  const info_t *info;            // Definition, NULL when the slot is free.
  float x, y, z, angle;          // Position (feet) and facing in radians.
  float momx, momy, momz;        // Momentum per tick.
  int health, flags;             // Health and MF_* flags.
  int seq, frame, tics;          // Animation sequence, frame index, ticks.
  const char *spr;               // Sprite name being drawn.
  char letter;                   // Current frame letter (upper case).
  bool bright;                   // Current frame is full bright.
  struct mobj_s *target, *owner; // Monster target, projectile shooter.
  float movedir;                 // Monster walking direction in radians.
  int movecount, reaction;       // Ticks before turning / first attack.
  sector_t *sector;              // Sector containing the object.
  int next;                      // Renderer subsector list link.
} mobj_t;

// Object pool.
extern mobj_t g_mobjs[MAX_MOBJS];

```

**src/mobj.h lines 68-122**
```c
/**
 * @brief Remove every object (before loading a map)
 */
void mobj_clear(void);

/**
 * @brief Create an object
 *
 * @param type DoomEd or internal type
 * @param x position x
 * @param y position y
 * @param z feet height, or ONFLOOR
 * @return object or NULL if the type is unknown or the pool is full
 */
mobj_t *mobj_spawn(int type, float x, float y, float z);

/**
 * @brief Free an object and clear every reference to it
 *
 * @param mo object
 */
void mobj_remove(mobj_t *mo);

/**
 * @brief Start an animation sequence
 *
 * @param mo object
 * @param seq SEQ_* sequence
 */
void mobj_set_seq(mobj_t *mo, int seq);

/**
 * @brief Run every object for one tick (except the player's movement)
 */
void mobj_tick_all(void);

/**
 * @brief Move an object if nothing blocks the new position
 *
 * @param mo object
 * @param x new x
 * @param y new y
 * @return true if it moved
 */
bool mobj_try_move(mobj_t *mo, float x, float y);

/**
 * @brief Damage an object
 *
 * @param t target
 * @param src attacker (may be NULL)
 * @param dmg hit points
 */
void mobj_damage(mobj_t *t, mobj_t *src, int dmg);

```

**src/mobj.h lines 123-173**
```c
/**
 * @brief Whether two objects can see each other (no wall in between)
 *
 * @param a first object
 * @param b second object
 * @return true if the line between them is clear
 */
bool mobj_sight(const mobj_t *a, const mobj_t *b);

/**
 * @brief Fire an instant bullet
 *
 * @param src shooter
 * @param angle direction in radians
 * @param range maximum distance
 * @param dmg damage on hit
 */
void mobj_hitscan(mobj_t *src, float angle, float range, int dmg);

/**
 * @brief Find the first shootable object along a direction
 *
 * @param src shooter
 * @param angle direction in radians
 * @param range maximum distance
 * @return object or NULL
 */
mobj_t *mobj_aim(mobj_t *src, float angle, float range);

/**
 * @brief Launch a projectile
 *
 * @param src shooter
 * @param type projectile type (T_BAL1, T_ROCKET, ...)
 * @param angle direction in radians
 * @param dest object to aim at vertically (may be NULL)
 */
void mobj_missile(mobj_t *src, int type, float angle, const mobj_t *dest);

/**
 * @brief Wake every idle monster that can see the source
 *
 * @param src object that made the noise
 */
void mobj_noise(mobj_t *src);

#ifdef __cplusplus
}
#endif

#endif // MOBJ_H
```

## Line by line

### The file comment and license (lines 1-29)

```c
/**
 * @file mobj.h
 * @brief Header for moving objects: monsters, projectiles, items and effects
```

`/**` opens a *Doxygen* comment. To the C compiler it is an ordinary block comment that
runs until `*/` `[C11 6.4.9]`; the tool Doxygen reads the `@` tags to build
documentation (Preamble 23). `@file mobj.h` names the file. `@brief` gives the one-line
summary: this header is about *moving objects*. The word "moving" is used loosely;
items and decorations are map objects too, they just do not move.

```c
 * @author Kevin Thomas
 * @date 2026
 *
```

`@author` and `@date` record who wrote the file and when. The bare ` *` line is an
empty line inside the comment, separating the tags from the license.

```c
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

The MIT License heading and the copyright line. Every kDOOM file carries the same
header (Preamble 23); only the `@file` and `@brief` lines differ.

```c
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
```

The grant: anyone who gets a copy may use it without paying ("free of charge").

```c
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
```

The list of rights (use, copy, modify, merge, publish, distribute, sublicense, sell)
and the start of the single condition.

```c
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
```

The condition: the copyright notice and this permission text must stay in every copy.

```c
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
```

The disclaimer, part one: the software comes "AS IS", with no promise that it works.

```c
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

```

The disclaimer, part two: the authors are not liable for damage. ` */` closes the
comment. Line 29 is blank; blank lines between top-level items are allowed and only
help the reader.

### The include guard (lines 30-31)

```c
#ifndef MOBJ_H
#define MOBJ_H
```

`#ifndef MOBJ_H` asks the preprocessor "is the name `MOBJ_H` not defined yet?"
`[C11 6.10.1]`. The first time a `.c` file includes this header the answer is yes, so
the preprocessor keeps the text up to the matching `#endif` on line 173, and line 31
`#define MOBJ_H` defines the name `[C11 6.10.3]`. If the same `.c` file includes
`mobj.h` a second time (for example through `player.h`, which also includes it), the
name is already defined and the whole body is skipped. Without the guard, the
second copy would define `mobj_t` twice, which is an error.

Line 32 is blank.

### The includes (lines 33-36)

```c
#include "info.h"
#include "map.h"
#include <stdbool.h>
```

`#include "info.h"` pastes in Chapter 10's header `[C11 6.10.2]`. We need it because a
map object points at its `info_t` and its fields hold `MF_*` flags and `SEQ_*`
sequence numbers defined there.

`#include "map.h"` pastes in Chapter 7's header. We need it for `sector_t`, the type of
the `sector` field, and for `line_t` that `mobj.c` uses later.

`#include <stdbool.h>` gives the type `bool` and the constants `true` and `false`
`[C11 7.18]`. The struct has a `bool bright` field and several functions return `bool`.

The quotes in `"info.h"` tell the compiler to look in the project folder first; the
angle brackets in `<stdbool.h>` tell it to look in the system folders `[C11 6.10.2]`.

Line 36 is blank.

### The C++ guard (lines 37-40)

```c
#ifdef __cplusplus
extern "C" {
#endif
```

`#ifdef __cplusplus` is true only when a C++ compiler reads this header. A C
implementation is forbidden to define `__cplusplus` `[C11 6.10.8]`, so for kDOOM,
which is compiled as C, line 38 is skipped. Under C++ it would open an
`extern "C" {` block, which tells the C++ compiler that the functions inside use C
naming, so a C++ program could call kDOOM's C functions. The block closes at lines
169-171. Every kDOOM header has this pair (Preamble 23).

Line 40 is blank.

### The constants (lines 41-45)

```c
// Maximum objects alive at once.
#define MAX_MOBJS 2048
```

A `//` comment runs to the end of the line `[C11 6.4.9]`. kDOOM's style puts one above
every `#define`. `#define MAX_MOBJS 2048` is an *object-like macro*: everywhere the
name `MAX_MOBJS` appears later, the preprocessor replaces it with the token `2048`
`[C11 6.10.3]`. It is the number of slots in the pool, so at most 2048 objects can be
alive at the same time.

```c
// Spawn height meaning "on the floor".
#define ONFLOOR (-1.0e9f)
```

`ONFLOOR` is the value you pass as the height of `mobj_spawn` when you want the object
placed on the floor (or, for hanging things, against the ceiling). `-1.0e9f` is a
floating constant in exponent notation: `1.0e9` means 1.0 times 10 to the power 9, one
billion, and the suffix `f` makes it a `float` instead of a `double`
`[C11 6.4.4.2]`. The minus makes it minus one billion. No real map has a floor that
low (Doom map heights are 16-bit numbers, -32768 to 32767), so the value can never be
a real height and is safe to use as a marker. The parentheses make sure the macro
behaves as one value wherever it is pasted, for example in `z == ONFLOOR`.

Doom uses the same trick with an integer: `#define ONFLOORZ MININT`
`[DOOM p_local.h:95]`, where `MININT` is `((int)0x80000000)` `[DOOM doomtype.h:54]`,
the most negative 32-bit integer. Doom also has `ONCEILINGZ` `[DOOM p_local.h:96]`;
kDOOM does not need it because `MF_HANG` in the thing's own flags says when to hang it
from the ceiling (Chapter 12, `init`).

Line 45 is blank.

### The structure (lines 46-63)

```c
/**
 * @brief A live object in the world
 */
```

The Doxygen comment for the type: a `mobj_t` is "a live object in the world". Every
type in kDOOM has a `@brief` like this.

```c
typedef struct mobj_s {
```

`typedef` gives a type a second name `[C11 6.7.8]`. `struct mobj_s { ... }` declares a
structure type with the *tag* `mobj_s` `[C11 6.7.2.1]` `[C11 6.7.2.3]`. The tag is
needed because the structure contains pointers to its own type (line 58): inside the
braces the name `mobj_t` does not exist yet, but `struct mobj_s` does, from the moment
the tag is read `[C11 6.7.2.3]`. At the end (line 63) the typedef name `mobj_t` becomes
an alias for `struct mobj_s`, and the rest of kDOOM uses the short name.

```c
  const info_t *info;            // Definition, NULL when the slot is free.
```

`const info_t *info` is a pointer to the thing's definition in the table from
Chapter 10. `const` means the object may read the definition through this pointer but
never change it `[C11 6.7.3]`; the table itself is `static const`, so changing it would
be an error anyway.

This field has a second job: it marks whether the slot is in use. A slot whose `info`
is `NULL` is free. `mobj_remove` frees a slot simply by setting `info = NULL`
(Chapter 12). That is why almost every loop over `g_mobjs` in kDOOM tests `if (mo->info)`
first.

```c
  float x, y, z, angle;          // Position (feet) and facing in radians.
```

Four `float`s on one line. `x` and `y` are the position on the map, in map units (one
unit is one pixel of a wall texture at normal scale). `z` is the height of the
object's **feet**: the bottom of its collision box. A monster standing on a floor of
height 0 has `z = 0`; its top is at `z + info->height`, so 56 for an Imp.

`angle` is the direction the object faces, in radians, measured counter-clockwise from
the positive x axis (east): 0 is east, `pi/2` (1.5708) is north, `pi` (3.1416) is
west. The renderer uses it to pick which of the 8 sprite rotations to draw
(Chapter 30). Projectiles fly along their angle; monsters shoot along it.

Doom stores `x`, `y`, `z` as `fixed_t` and `angle` as `angle_t`
`[DOOM p_mobj.h:213-222]`.

```c
  float momx, momy, momz;        // Momentum per tick.
```

*Momentum* is how far the object moves each tick. A tick is one step of the game
simulation; kDOOM runs 35 ticks per second like Doom (Preamble 22). A rocket fired due
east at speed 20 has `momx = 20`, `momy = 0`: every tick its `x` grows by 20 units, so
it covers 700 units per second. `momz` is the vertical part. kDOOM uses momentum only
for projectiles (`launch` and `missile_think`, Chapter 14) and for the player
(Chapter 17); monsters walk with direct steps instead (Chapter 15).

```c
  int health, flags;             // Health and MF_* flags.
```

`health` starts at `info->health` and drops when the object is damaged. At 0 or below
the object dies (Chapter 14). `flags` starts as a copy of `info->flags` (the `MF_*` bits
from Chapter 10) and then changes on its own: when a monster dies, `kill` clears
`MF_SHOOTABLE`, `MF_SOLID` and `MF_FLOAT` from **this** object's flags so the corpse
can be walked through, while the table row keeps them for the next Imp. That is why the
flags are copied instead of always read through `info`.

```c
  int seq, frame, tics;          // Animation sequence, frame index, ticks.
```

The animation state. `seq` is which of the five sequences is playing (`SEQ_SPAWN`,
`SEQ_CHASE`, `SEQ_ATTACK`, `SEQ_PAIN` or `SEQ_DEATH`, the indexes into `info->seq`
from Chapter 10). `frame` is the position inside that sequence's string of letters,
starting at 0. `tics` counts down the ticks left on the current frame; at 0 the next
frame starts. A `tics` of -1 means "stay on this frame forever", used for the last
frame of a death sequence (a corpse).

Example: an Imp's attack sequence is `"EFG"`. While it plays, `seq` is `SEQ_ATTACK`
(2), `frame` goes 0, 1, 2, and `tics` counts 8, 7, ..., 1 on each frame (the attack
sequence uses 8 ticks per frame, Chapter 12).

Doom instead keeps a pointer to the current `state_t` and its own `tics`
`[DOOM p_mobj.h:252-253]`; each state names its sprite, frame, duration, action and
next state `[DOOM info.h:1147-1156]`. Chapter 10 explains how kDOOM's strings replace
those states.

```c
  const char *spr;               // Sprite name being drawn.
```

`spr` is the four-letter sprite name to draw now, such as `"TROO"` for the Imp. It is
usually `info->spr`, but during the death sequence it can be `info->dspr` (the rocket
flies as `MISL` and explodes as `MISL` too, but plasma flies as `PLSS` and bursts as
`PLSE`). `enter_frame` sets it on every frame (Chapter 12). It points into the
constant table, so no string is copied.

```c
  char letter;                   // Current frame letter (upper case).
```

`letter` is the frame letter of the current frame, always upper case, such as `'E'`.
The renderer combines `spr` and `letter` with a rotation digit to find the picture
`TROOE1` in the WAD (Chapter 6, Chapter 30). It is stored as upper case because the
lump names are upper case; the case in the sequence string carries a different
meaning (brightness), which is kept in the next field.

```c
  bool bright;                   // Current frame is full bright.
```

`bright` is `true` when the current frame should be drawn at full brightness, ignoring
the sector's light level: fireballs, muzzle flashes, burning barrels. In the sequence
strings of Chapter 10 a lowercase letter means bright. Doom stores the same thing as
bit `FF_FULLBRIGHT` (`0x8000`) inside the frame number `[DOOM p_pspr.h:50]`
`[DOOM p_mobj.h:224]`.

```c
  struct mobj_s *target, *owner; // Monster target, projectile shooter.
```

Two pointers to other objects. Note the type `struct mobj_s *`: as explained for line
49, the typedef name is not ready yet, so the tag is used.

`target` is who a monster is after. `look` sets it to the player when the monster sees
him; `hurt` sets it to whoever just hit the monster (Chapter 14, Chapter 15). Every
attack aims at `target`.

`owner` is who fired a projectile. When an Imp's fireball hits you, the damage is
credited to the Imp (`owner`), so if a fireball from one monster hits another monster,
the victim turns on the shooter. A projectile also never collides with its own owner,
otherwise it would explode inside the monster that just fired it.

Doom uses a single field, `target`, for both jobs: "Thing being chased/attacked (or
NULL), also the originator for missiles" `[DOOM p_mobj.h:261-263]`. kDOOM keeps them
apart, which makes each line of code say what it means.

Pointers into the pool are safe only while the pointed-to object is alive. When an
object is removed, `mobj_remove` walks the pool and sets every `target` and `owner`
that pointed at it back to `NULL` (Chapter 12).

```c
  float movedir;                 // Monster walking direction in radians.
```

`movedir` is the direction a monster is walking, in radians. It is separate from
`angle` so a monster can face its target when it shoots and still remember where it
was going. kDOOM snaps it to multiples of 45 degrees (`new_dir`, Chapter 15). Doom
keeps it as one of 8 direction numbers, 0 to 7 `[DOOM p_mobj.h:258]`.

```c
  int movecount, reaction;       // Ticks before turning / first attack.
```

`movecount` is how many more ticks the monster keeps walking in `movedir` before it
picks a new direction (Doom: "when 0, select a new dir" `[DOOM p_mobj.h:259]`).
`reaction` is the number of chase ticks a monster must wait after waking before it may
fire a ranged attack; `wake` sets it to 8 and `chase` counts it down (Chapter 15). Doom
calls it `reactiontime` `[DOOM p_mobj.h:267]` and takes it from the `mobjinfo_t`
`reactiontime` column `[DOOM info.h:1312]`, which is 8 for the monsters (for example
`[DOOM info.c:1140]`).

```c
  sector_t *sector;              // Sector containing the object.
```

`sector` points at the sector (Chapter 7) that contains the object's `x`, `y`. The
code reads `mo->sector->floor` and `mo->sector->ceil` to keep things on the floor and
under the ceiling, and `mo->sector->light` to light the sprite. `init` sets it when the
object spawns and `mobj_try_move` updates it after every successful move, both by
calling `map_sector` (Chapter 9). Doom keeps a `subsector` pointer instead and reaches
the sector through it `[DOOM p_mobj.h:231]`.

```c
  int next;                      // Renderer subsector list link.
} mobj_t;
```

`next` is used only by the renderer. Each frame, `link_mobjs` in `render.c` builds,
for every subsector, a list of the objects standing in it, stored as array indexes:
`next` is the index of the next object in the same subsector, or -1 for the end of the
list `[kDOOM src/render.c:2334-2344]`. The BSP walk then draws the sprites of each
subsector it visits (Chapter 30). Using an `int` index rather than a pointer keeps the
field small and means "no next" is simply -1.

`} mobj_t;` ends the structure and completes the `typedef`: from here on `mobj_t`
means `struct mobj_s`.

Line 64 is blank.

### The pool (lines 65-67)

```c
// Object pool.
extern mobj_t g_mobjs[MAX_MOBJS];
```

`extern mobj_t g_mobjs[MAX_MOBJS];` *declares* the global array without creating it
`[C11 6.2.2]` `[C11 6.9.2]`. It tells every file that includes `mobj.h`: there is an
array of 2048 `mobj_t` called `g_mobjs` somewhere in the program. The *definition*,
which actually reserves the 245760 bytes, is the line `mobj_t g_mobjs[MAX_MOBJS];` in
`mobj.c` (Chapter 12). The linker connects every use to that one definition
(Preamble 13). The `g_` prefix is kDOOM's mark for a global variable (Preamble 23).

Other files read the pool directly: `render.c` to draw sprites, `player.c` to find
items to pick up, `spec.c` to find things crushed by a ceiling or still alive for a
boss trigger.

Line 67 is blank.

### mobj_clear (lines 68-72)

```c
/**
 * @brief Remove every object (before loading a map)
 */
void mobj_clear(void);
```

A public function's Doxygen comment lives in the header, above its declaration
(Preamble 23). `void mobj_clear(void);` is a *prototype*: it says the function takes no
arguments (`void` in the parentheses) and returns nothing (`void` in front)
`[C11 6.7.6.3]`. It empties the pool. `game.c` calls it in `load_map` before spawning
the things of a new map `[kDOOM src/game.c:86]`, so no object survives from the
previous level.

Line 72 is blank.

### mobj_spawn (lines 73-83)

```c
/**
 * @brief Create an object
 *
```

The brief: create an object.

```c
 * @param type DoomEd or internal type
 * @param x position x
 * @param y position y
 * @param z feet height, or ONFLOOR
```

Four `@param` lines, one per parameter. `type` is a DoomEd number (the number a map
editor stores in the THINGS lump, such as 3001 for an Imp) or one of the negative
internal numbers from Chapter 10 (such as `T_ROCKET`, -7). `x` and `y` are the
position. `z` is the height of the feet, or `ONFLOOR` to let the function find the
floor (or the ceiling for `MF_HANG` things).

```c
 * @return object or NULL if the type is unknown or the pool is full
 */
mobj_t *mobj_spawn(int type, float x, float y, float z);
```

`@return` documents the result: a pointer to the new object, or `NULL` if the type is
not in the table (a map can contain thing numbers kDOOM does not know, such as
deathmatch starts, 11) or if all 2048 slots are taken. Callers must check for `NULL`.
`mobj_t *mobj_spawn(int type, float x, float y, float z);` is the prototype.

Callers: `game.c` spawns every map thing `[kDOOM src/game.c:70]`, `player.c` spawns the
player's body `[kDOOM src/player.c:681]`, `spec.c` spawns teleport fog
`[kDOOM src/spec.c:958]`, and `mobj.c` itself spawns drops, puffs, blood, projectiles
and Lost Souls.

Line 83 is blank.

### mobj_remove (lines 84-90)

```c
/**
 * @brief Free an object and clear every reference to it
 *
 * @param mo object
 */
void mobj_remove(mobj_t *mo);
```

Free an object's slot "and clear every reference to it": as described for `target`
and `owner`, no other object may keep pointing at a freed slot, because the slot will
soon be reused for something else. `player.c` calls it when the player picks up an
item `[kDOOM src/player.c:301]`; `mobj.c` calls it when a sequence ends with `-`.

Line 90 is blank.

### mobj_set_seq (lines 91-98)

```c
/**
 * @brief Start an animation sequence
 *
 * @param mo object
 * @param seq SEQ_* sequence
 */
void mobj_set_seq(mobj_t *mo, int seq);
```

Start one of the five animation sequences from its first frame. `seq` is a `SEQ_*`
value. It is public because the player code needs it: when the player fires, dies or
is hurt, `player.c` switches the player's body sequence. Chapter 12 implements it,
including the rule that a sequence that does not exist for this type (a `NULL` string
in the table) is ignored.

Line 98 is blank.

### mobj_tick_all (lines 99-103)

```c
/**
 * @brief Run every object for one tick (except the player's movement)
 */
void mobj_tick_all(void);
```

Run one tick for every object: projectiles fly, monsters look and chase, and every
object's animation advances. "(except the player's movement)" warns that the player's
body is moved by `player_tick` instead, from the keyboard and mouse (Chapter 17).
`game_tick` calls `player_tick` and then `mobj_tick_all` once per game tick
`[kDOOM src/game.c:160-161]`.

Line 103 is blank.

### mobj_try_move (lines 104-113)

```c
/**
 * @brief Move an object if nothing blocks the new position
 *
```

Try to move an object to a new point. If a wall or another solid object is in the
way, nothing changes.

```c
 * @param mo object
 * @param x new x
 * @param y new y
 * @return true if it moved
 */
bool mobj_try_move(mobj_t *mo, float x, float y);
```

The object, the new `x` and `y`, and a `bool` result: `true` if it moved. Only the
horizontal position changes; heights are handled by the callers. Chapter 13 writes it.
The player's sliding movement calls it up to three times per tick
`[kDOOM src/player.c:486-489]`.

Line 113 is blank.

### mobj_damage (lines 114-122)

```c
/**
 * @brief Damage an object
 *
 * @param t target
 * @param src attacker (may be NULL)
 * @param dmg hit points
 */
void mobj_damage(mobj_t *t, mobj_t *src, int dmg);
```

Take `dmg` hit points from target `t`. `src` is the attacker, used so that a hurt
monster turns on whoever hit it; it "may be NULL" for damage with no attacker, such as
a crushing ceiling `[kDOOM src/spec.c:380]` or a damaging floor
`[kDOOM src/spec.c:1216]`. Chapter 14 writes it.

Line 122 is blank.

### mobj_sight (lines 123-131)

```c
/**
 * @brief Whether two objects can see each other (no wall in between)
 *
 * @param a first object
 * @param b second object
 * @return true if the line between them is clear
 */
bool mobj_sight(const mobj_t *a, const mobj_t *b);
```

Line of sight: `true` if no wall blocks the straight line from `a` to `b`. Both
parameters are `const mobj_t *` because looking does not change either object.
Monsters use it to notice the player and to decide whether to attack; explosions use it
so that splash damage does not pass through walls. Chapter 14 writes it.

Line 131 is blank.

### mobj_hitscan (lines 132-141)

```c
/**
 * @brief Fire an instant bullet
 *
```

A *hitscan* attack is a bullet that hits instantly, with no projectile flying through
the air: pistol, shotgun, chaingun, and the zombies' guns. The code traces a straight
line and damages the first thing on it.

```c
 * @param src shooter
 * @param angle direction in radians
 * @param range maximum distance
 * @param dmg damage on hit
 */
void mobj_hitscan(mobj_t *src, float angle, float range, int dmg);
```

The shooter, the direction in radians, the maximum distance in map units, and the
damage. The player's weapons call it with a random spread added to the angle
`[kDOOM src/player.c:408]`; the monsters' gun attacks call it in Chapter 15. Chapter 14
writes it.

Line 141 is blank.

### mobj_aim (lines 142-151)

```c
/**
 * @brief Find the first shootable object along a direction
 *
 * @param src shooter
 * @param angle direction in radians
 * @param range maximum distance
 * @return object or NULL
 */
mobj_t *mobj_aim(mobj_t *src, float angle, float range);
```

The same trace as `mobj_hitscan`, but it hurts nothing: it only returns the first
shootable object along the line, or `NULL`. The player's rocket launcher, plasma gun
and BFG use it to find a target so the projectile can be aimed up or down at it
`[kDOOM src/player.c:419-420]`. Doom's equivalent is `P_AimLineAttack`
`[DOOM p_map.c:1022-1054]`.

Line 151 is blank.

### mobj_missile (lines 152-160)

```c
/**
 * @brief Launch a projectile
 *
 * @param src shooter
 * @param type projectile type (T_BAL1, T_ROCKET, ...)
 * @param angle direction in radians
 * @param dest object to aim at vertically (may be NULL)
 */
```

Launch a projectile of `type` (the internal types `T_BAL1`, `T_ROCKET` and so on from
Chapter 10) from `src` in direction `angle`. `dest` is only used to aim vertically: the
projectile climbs or sinks so that it reaches `dest`'s middle height. It may be `NULL`,
and then the projectile flies level.

```c
void mobj_missile(mobj_t *src, int type, float angle, const mobj_t *dest);
```

The prototype. Note the mix of `const`: `src` is not `const`, because the new
projectile stores it as its `owner` (a non-const pointer); `dest` is `const`, because
it is only read. Chapter 14 writes it.

Line 161 is blank.

### mobj_noise (lines 162-168)

```c
/**
 * @brief Wake every idle monster that can see the source
 *
 * @param src object that made the noise
 */
void mobj_noise(mobj_t *src);
```

When the player fires a weapon, `player.c` calls `mobj_noise(p->mo)`
`[kDOOM src/player.c:433]`. Every sleeping monster that can see the player wakes up and
starts chasing. In Doom, a gunshot floods through every connected sector and wakes
monsters that cannot see you (`P_NoiseAlert` `[DOOM p_enemy.c:158-166]` and
`P_RecursiveSound` `[DOOM p_enemy.c:105-149]`); kDOOM's README lists this under
"Not implemented": "Monsters wake up when they see you or when you fire within their
line of sight". Chapter 14 writes it.

Line 168 is blank.

### The closing guards (lines 169-173)

```c
#ifdef __cplusplus
}
#endif
```

The end of the C++ block opened on lines 37-39. Under C this is skipped like the
opening; under C++ it supplies the `}` that closes `extern "C" {`.

Line 172 is blank.

```c
#endif // MOBJ_H
```

The `#endif` that closes the `#ifndef MOBJ_H` of line 30. The comment `// MOBJ_H`
after it is only a reminder of which `#if` it closes.

## How it fits

```
info.h  (Chapter 10)  ----+
map.h   (Chapter 7)   ----+--> mobj.h --> mobj.c (Chapters 12-15)
stdbool.h             ----+        |
                                   +--> player.h, player.c (Chapters 16-19)
                                   +--> spec.h, spec.c     (Chapters 20-24)
                                   +--> render.c           (Chapter 30)
                                   +--> game.c             (Chapter 33)
                                   +--> main.c             (Chapter 34)
```

- **game.c** owns the life of a level: `mobj_clear`, then `mobj_spawn` for every map
  thing, then `mobj_tick_all` every tick.
- **player.c** spawns the player's body, moves it with `mobj_try_move`, fires with
  `mobj_hitscan`, `mobj_aim`, `mobj_missile` and `mobj_noise`, and removes picked-up
  items with `mobj_remove`.
- **spec.c** damages crushed and burned things with `mobj_damage`, spawns teleport
  fog, and scans `g_mobjs` for bosses.
- **render.c** reads `spr`, `letter`, `bright`, `angle`, `flags` and `next` to draw
  sprites, and reads `g_mobjs` directly.

## Checkpoint

You can now:

- explain the difference between an `info_t` (what a kind of thing is) and a `mobj_t`
  (one live thing);
- name every field of `mobj_t`, what sets it and what reads it;
- say why `info == NULL` marks a free slot and why removal must clear `target` and
  `owner`;
- compare kDOOM's map object with Doom's `mobj_t` and name the fields kDOOM drops.

The header alone compiles but does nothing. To check that it is well formed, compile
`mobj.c`, which includes it (Chapters 12-15 explain that file):

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include -c src/mobj.c -o mobj.o
```

Expected output: nothing (no warnings, no errors), and a new file `mobj.o`. Delete
`mobj.o` afterwards; the Makefile does not use it.

## Exercises

1. A Baron of Hell (type 3003) has 1000 health in its table row. A player hits one
   Baron for 70. Which field changes, in which structure, and what are the values of
   `mo->health` and `mo->info->health` afterwards?
2. Write a tiny program that includes `mobj.h` and prints `sizeof(mobj_t)` and
   `sizeof(mobj_t) * MAX_MOBJS`. What do you get on 64-bit Windows with GCC?
3. Why does `struct mobj_s` need a tag, while `info_t` in `info.h` does not?
4. An Imp stands on a floor of height 32. What is its `z`? What is the height of the
   top of its collision box?
5. Why is `flags` copied into each object instead of always reading
   `mo->info->flags`? Give the example from this chapter.
6. A Cacodemon fires a ball that hits an Imp. Which field of the ball says who to blame,
   and what does the Imp do as a result?
7. What would go wrong if `mobj_remove` did not clear `target` pointers?
8. `ONFLOOR` is `-1.0e9f`. Write it as an ordinary decimal number. Why can it never be
   confused with a real floor height?

## Answers

1. Only the object's own `health` changes: `mo->health` goes from 1000 to 930.
   `mo->info->health` stays 1000, because `info` points at the constant table row,
   which every Baron shares.
2. A program such as
   `#include <stdio.h>` / `#include "mobj.h"` /
   `int main(void) { printf("%zu %zu\n", sizeof(mobj_t), sizeof(mobj_t) * MAX_MOBJS); }`
   compiled with `gcc -std=c11 -Isrc -Ivendor/raylib-5.5_win64_mingw-w64/include t.c`
   prints `120 245760`. (`sizeof` is a compile-time operator `[C11 6.5.3.4]`, so the
   pool need not exist.) Other compilers or 32-bit systems may print other numbers,
   because pointer sizes and padding differ.
3. `mobj_t` contains pointers to its own type (`target`, `owner`). Inside the braces
   the typedef name does not exist yet, so the code needs a name that does: the tag
   `struct mobj_s`. `info_t` contains no pointer to `info_t`, so an anonymous struct is
   enough.
4. `z = 32`, because `z` is the height of the feet. The top is `32 + 56 = 88`.
5. Because each object's flags change during play while the table must not. When a
   monster dies, `kill` clears `MF_SHOOTABLE`, `MF_SOLID` and `MF_FLOAT` in that
   monster's `flags` only; other living monsters of the same type keep theirs.
   (Also the player's `MF_SHADOW` is turned on and off by the invisibility power-up
   `[kDOOM src/player.c:611-612]`.)
6. The ball's `owner` points at the Cacodemon. `mobj_damage` is called with the owner
   as the attacker, so the hurt Imp sets its `target` to the Cacodemon and fights it.
7. A monster whose target was removed (for example a Lost Soul that died and finished
   its death sequence) would keep a pointer to a slot that is free or already holds a
   different object, such as a blood splat, and would chase or shoot at that.
8. -1000000000.0. Doom map heights are stored as 16-bit integers, -32768 to 32767, so a
   real floor can never be anywhere near minus one billion.

> **Next:** [Chapter 12 - Spawning and States](chapter-12-spawning-and-states.md)
