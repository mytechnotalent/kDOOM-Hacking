# Chapter 12 - Spawning and States

> **Before you start:** [Chapter 11 - mobj.h](chapter-11-mobj-h.md)
>
> **Goal:** write the part of `mobj.c` that creates objects, frees them, and animates
> them through their frame sequences once per tick.
>
> **Files:** `src/mobj.c` lines 1-101, 198-211, 537-618, 760-832

## What you'll build

`mobj.c` is the biggest file in kDOOM's game logic: 893 lines. It is too large for one
chapter, so four chapters share it, each taking the functions of one topic:

| Chapter | Topic | Lines of `src/mobj.c` |
|---------|-------|-----------------------|
| 12 (this one) | spawning, freeing, animation | 1-101, 198-211, 537-618, 760-832 |
| 13 | movement and collision | 102-186, 398-428, 833-841 |
| 14 | sight, shots and damage | 187-197, 212-397, 429-459, 842-893 |
| 15 | monster AI | 460-536, 619-759 |

In this chapter you write:

- the top of the file: the license header, the `#include` lines, three constants, a
  function-pointer type, the object pool `g_mobjs`, the high-water mark `hiwater` and
  the tick table `seq_tics`;
- four small helpers every other part of the file uses: `roll` (random damage),
  `spread` (random aim error), `dist` (distance) and `angle_to` (direction);
- `free_slot`, which finds an unused entry in the pool;
- the **animation machine**: `fire_frame`, `enter_frame`, `refire`, `seq_end`,
  `next_frame` and `animate`;
- `init` and `think`, which fill a new object and run one object for one tick;
- the five public functions declared in `mobj.h` that belong to this topic:
  `mobj_clear`, `mobj_spawn`, `mobj_remove`, `mobj_set_seq` and `mobj_tick_all`.

When you finish, every object in a map is born in the right place, shows the right
sprite frame, steps through its frames at the right speed, fires on the right frame,
and disappears when its animation says so.

## New idea: a state machine made of letters

A **state machine** is a program that is always in exactly one of a fixed set of
situations (the **states**) and moves from one to the next by fixed rules. A traffic
light is one: green, then yellow, then red, then green again.

Every object in kDOOM is a small state machine. Its states are described by the
**sequences** you met in Chapter 10: five strings per thing type, one for each
`SEQ_*` value (`SEQ_SPAWN`, `SEQ_CHASE`, `SEQ_ATTACK`, `SEQ_PAIN`, `SEQ_DEATH`)
[kDOOM src/info.h:65]. Each character of a sequence string is one **frame**: one
picture of the sprite, named by a letter. The rules are:

1. An object is always in one sequence (`mo->seq`) at one position in it
   (`mo->frame`, counting from 0).
2. Each frame is shown for a fixed number of **ticks**. A tick is one step of the game
   simulation; kDOOM, like Doom, runs 35 ticks per second (`TICRATE` is 35 at
   `[DOOM doomdef.h:122]`). The number of ticks per frame depends only on the
   sequence: 8 for spawn, 4 for chase, 8 for attack, 6 for pain, 6 for death.
3. When the ticks of a frame run out, the object moves to the next character.
4. A lowercase letter means "draw this frame full bright" (ignore the sector's light).
   In an attack sequence a lowercase letter also means "fire on this frame".
5. When a sequence runs out of characters, a fixed rule picks what comes next: spawn
   and chase loop, attack and pain go to chase, death freezes on its last frame.
6. If the next character is `-`, the object is removed from the world.

A worked example. The Zombieman's attack sequence is `"EfE"` [kDOOM src/info.c:60].
Attack frames last 8 ticks each. So:

| Tick | Frame index | Letter shown | Bright? | What happens |
|------|-------------|--------------|---------|--------------|
| 0 | 0 | `E` | no | sequence starts |
| 8 | 1 | `F` | yes | `f` is lowercase: the Zombieman fires |
| 16 | 2 | `E` | no | |
| 24 | - | - | - | out of characters: back to the chase sequence |

The whole attack takes 24 ticks, 24 / 35 = 0.69 seconds.

### How the original Doom does it

Doom describes animation with a big table of **states**, `states[NUMSTATES]`
[DOOM info.c:135]. Each state is one `state_t` [DOOM info.h:1147-1156]: a sprite, a
frame number, a tick count, an **action function** to call on entry, and the number of
the next state. The Zombieman's attack is three such rows:

```c
    {SPR_POSS,4,10,{A_FaceTarget},S_POSS_ATK2,0,0},	// S_POSS_ATK1
    {SPR_POSS,5,8,{A_PosAttack},S_POSS_ATK3,0,0},	// S_POSS_ATK2
    {SPR_POSS,4,8,{NULL},S_POSS_RUN1,0,0},	// S_POSS_ATK3
```

That is `[DOOM info.c:320-322]`: frame E for 10 ticks (turn to face the target), frame
F for 8 ticks (fire), frame E for 8 ticks, then go to the first running state. Doom
marks a full-bright frame by adding `FF_FULLBRIGHT`, which is `0x8000` (32768)
[DOOM p_pspr.h:50], to the frame number: the Imp's fireball state
`{SPR_BAL1,32768,4,...}` [DOOM info.c:233] is frame A, full bright.

The function that enters a state is `P_SetMobjState` [DOOM p_mobj.c:53-85]. It copies
the state's tick count, sprite and frame into the object, calls the action function,
and if the state has 0 ticks it immediately continues with the next state. A next
state of `S_NULL` removes the object [DOOM p_mobj.c:61-66]. Every tick,
`P_MobjThinker` [DOOM p_mobj.c:415] counts the ticks down and calls `P_SetMobjState`
when they reach 0 [DOOM p_mobj.c:441-447]. A tick count of -1 means "stay forever"
[DOOM p_mobj.c:441].

kDOOM keeps the idea and throws away most of the table. 
Doom has 967 states (`S_NULL` to `NUMSTATES` [DOOM info.h:176, 1143]);
kDOOM has five short strings per thing type. The price, which is
deliberate:

- **One tick count per sequence.** Doom gives every state its own count (the Zombieman's
  attack is 10, 8, 8 ticks); kDOOM uses one number per sequence (8, 8, 8).
- **No action function per state.** Doom can call any function on any state (`A_Look`,
  `A_Chase`, `A_Scream`, `A_Fall`, `A_Explode`, ...). kDOOM has exactly one built-in
  action: an attack sequence fires on its lowercase frame (or on its last frame). Looking
  and chasing are done by `think` every tick instead (Chapter 15), the death sound is
  played by `kill` (Chapter 14), and explosions happen when the death sequence starts.
- **No zero-tick chains, no `xdeath`.** Doom's gib death ("extreme death",
  `xdeathstate`, chosen in `P_KillMobj` when health falls far enough below zero
  [DOOM p_inter.c:718-723]) does not exist in kDOOM.

### Ticks, and why things do not move in step

Doom gives each map thing a random start into its first state:
`mobj->tics = 1 + (P_Random () % mobj->tics);` [DOOM p_mobj.c:788]. That is why a row
of torches in Doom does not flicker in perfect step. kDOOM does not do this: every
object starts at tick 0 of frame 0, so identical decorations animate in step.

### The object pool

Doom allocates each object with the zone allocator, `Z_Malloc (sizeof(*mobj),
PU_LEVEL, NULL)` [DOOM p_mobj.c:490], and links it into a list of **thinkers**
(objects that get a turn every tick). `P_RemoveMobj` [DOOM p_mobj.c:546] only marks the
thinker as dead [DOOM p_tick.c:80-84]; `P_RunThinkers` frees it later, when the loop
reaches it [DOOM p_tick.c:101-122].

kDOOM uses a **pool**: one fixed array of `MAX_MOBJS` (2048) objects, `g_mobjs`,
declared in `mobj.h` (Chapter 11). A slot whose `info` pointer is `NULL` is free. Making
an object means finding a free slot and filling it; removing one means setting `info`
back to `NULL`. Nothing is ever allocated or freed with `malloc`, so there is nothing
to leak. The cost is a hard limit of 2048 objects alive at once, which is far more than
any Doom map needs (E1M1 has well under 200 things).

### Random numbers

Doom does not call the C library for random numbers. It has a table of 256 fixed bytes,
`rndtable[256]` [DOOM m_random.c:31], and `P_Random` simply returns the next byte of it
[DOOM m_random.c:57-61]. The same table, played from the start, gives the same game:
that is how Doom demos replay.

kDOOM calls `rand` from the C library. `rand` "computes a sequence of pseudo-random
integers in the range 0 to RAND_MAX" [C11 7.22.2.1p2], and `RAND_MAX` "shall be at
least 32767" [C11 7.22.2.1p5]. With the MinGW compiler used in this book, `RAND_MAX`
is `0x7fff` (32767). kDOOM always writes `rand() % 256` when it wants a number like
`P_Random()`'s 0..255. Because 32768 is a multiple of 256, every value 0..255 is
equally likely. The game is not repeatable from one run to the next in the way Doom's
is, and this is one reason the README says original demos cannot play back.

## The code

The four listings below are this chapter's share of `src/mobj.c`, copied from the
file.

**src/mobj.c lines 1-101**
```c
/**
 * @file mobj.c
 * @brief Implementation of moving objects: monsters, projectiles and effects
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

#include "mobj.h"
#include "game.h"
#include "player.h"
#include "sound.h"
#include "spec.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Reach of melee attacks beyond the target's radius.
#define MELEERANGE 64.0f
// Highest step a walker can climb.
#define MAXSTEP 24.0f
// Radius of explosions.
#define BLAST 128.0f

/**
 * @brief Attack handler
 */
typedef void (*attack_fn)(mobj_t *mo);

mobj_t g_mobjs[MAX_MOBJS];

// One past the highest slot ever used this map.
static int hiwater = 0;
// Ticks per frame for each sequence.
static const int seq_tics[NUM_SEQ] = {8, 4, 8, 6, 6};

/**
 * @brief Roll damage like the original: damage * (1..dice)
 *
 * @param damage multiplier
 * @param dice sides
 * @return damage
 */
static int roll(int damage, int dice) {
  return damage * (1 + rand() % (dice > 0 ? dice : 1));
}

/**
 * @brief Random spread, triangular like P_Random() - P_Random()
 *
 * @param max largest offset in radians
 * @return offset in radians
 */
static float spread(float max) {
  return (float)(rand() % 256 - rand() % 256) / 256.0f * max;
}

/**
 * @brief Distance between two objects on the map plane
 *
 * @param a first object
 * @param b second object
 * @return distance
 */
static float dist(const mobj_t *a, const mobj_t *b) {
  return hypotf(b->x - a->x, b->y - a->y);
}

/**
 * @brief Angle from one object to another
 *
 * @param a viewer
 * @param b target
 * @return angle in radians
 */
static float angle_to(const mobj_t *a, const mobj_t *b) {
  return atan2f(b->y - a->y, b->x - a->x);
}

```

**src/mobj.c lines 198-211**
```c
/**
 * @brief Find a free object slot
 *
 * @return slot or NULL if the pool is full
 */
static mobj_t *free_slot(void) {
  for (int i = 0; i < MAX_MOBJS; ++i)
    if (!g_mobjs[i].info) {
      hiwater = i >= hiwater ? i + 1 : hiwater;
      return &g_mobjs[i];
    }
  return NULL;
}

```

**src/mobj.c lines 537-618**
```c
/**
 * @brief Whether a frame of an attack sequence fires
 *
 * @param s attack sequence
 * @param i frame index
 * @return true if lowercase, or if the sequence has no lowercase frame and
 *         this is the last frame
 */
static bool fire_frame(const char *s, int i) {
  for (int k = 0; s[k]; ++k)
    if (islower((unsigned char)s[k]))
      return islower((unsigned char)s[i]);
  return s[i + 1] == 0;
}

/**
 * @brief Show the current frame and run its action
 *
 * @param mo object
 */
static void enter_frame(mobj_t *mo) {
  const char *s = mo->info->seq[mo->seq];
  mo->letter = (char)toupper((unsigned char)s[mo->frame]);
  mo->bright = islower((unsigned char)s[mo->frame]);
  mo->tics = seq_tics[mo->seq];
  mo->spr = mo->seq == SEQ_DEATH && mo->info->dspr ? mo->info->dspr
                                                    : mo->info->spr;
  if (mo->seq == SEQ_ATTACK && fire_frame(s, mo->frame))
    attack(mo);
}

/**
 * @brief Whether an attacker keeps firing
 *
 * @param mo attacker
 * @return true to repeat the attack sequence
 */
static bool refire(const mobj_t *mo) {
  return (mo->flags & MF_REFIRE) && mo->target && mo->target->health > 0 &&
         rand() % 256 > 40 && mobj_sight(mo, mo->target);
}

/**
 * @brief Pick what follows a finished sequence
 *
 * @param mo object
 */
static void seq_end(mobj_t *mo) {
  if (mo->seq == SEQ_DEATH)
    mo->tics = -1;
  else if (mo->seq == SEQ_ATTACK && refire(mo))
    mobj_set_seq(mo, SEQ_ATTACK);
  else
    mobj_set_seq(mo, mo->seq <= SEQ_CHASE ? mo->seq : SEQ_CHASE);
}

/**
 * @brief Advance to the next frame, removing the object at a '-'
 *
 * @param mo object
 */
static void next_frame(mobj_t *mo) {
  if (mo->info->seq[mo->seq][++mo->frame] == '-')
    mobj_remove(mo);
  else
    enter_frame(mo);
}

/**
 * @brief Count down the current frame
 *
 * @param mo object
 */
static void animate(mobj_t *mo) {
  if (mo->tics < 0 || --mo->tics > 0)
    return;
  if (mo->info->seq[mo->seq][mo->frame + 1])
    next_frame(mo);
  else
    seq_end(mo);
}

```

**src/mobj.c lines 760-832**
```c
/**
 * @brief Fill a fresh object slot
 *
 * @param mo slot
 * @param in definition
 * @param x position x
 * @param y position y
 * @param z feet height, or ONFLOOR
 */
static void init(mobj_t *mo, const info_t *in, float x, float y, float z) {
  sector_t *s = map_sector(x, y);
  *mo = (mobj_t){.info = in, .x = x, .y = y, .health = in->health,
                 .flags = in->flags, .sector = s, .z = z};
  if (z == ONFLOOR)
    mo->z = (in->flags & MF_HANG) ? s->ceil - in->height : s->floor;
  mobj_set_seq(mo, SEQ_SPAWN);
}

/**
 * @brief Run one object for one tick
 *
 * @param mo object
 */
static void think(mobj_t *mo) {
  if ((mo->flags & MF_MISSILE) && mo->seq != SEQ_DEATH)
    missile_think(mo);
  else if ((mo->flags & MF_COUNTKILL) && mo->health > 0)
    monster_think(mo), mo->z = mo->flags & MF_FLOAT ? mo->z : mo->sector->floor;
  else if (mo != g_player.mo && mo->info->type > 0 && !(mo->flags & MF_HANG))
    mo->z = mo->sector->floor;
  if (mo->info)
    animate(mo);
}

void mobj_clear(void) {
  memset(g_mobjs, 0, sizeof(g_mobjs));
  hiwater = 0;
}

mobj_t *mobj_spawn(int type, float x, float y, float z) {
  const info_t *in = info_find(type);
  mobj_t *mo = in ? free_slot() : NULL;
  if (mo)
    init(mo, in, x, y, z);
  return mo;
}

void mobj_remove(mobj_t *mo) {
  mo->info = NULL;
  for (int i = 0; i < hiwater; ++i) {
    if (g_mobjs[i].target == mo)
      g_mobjs[i].target = NULL;
    if (g_mobjs[i].owner == mo)
      g_mobjs[i].owner = NULL;
  }
}

void mobj_set_seq(mobj_t *mo, int seq) {
  if (!mo->info->seq[seq])
    return;
  mo->seq = seq;
  mo->frame = 0;
  enter_frame(mo);
  if (seq == SEQ_DEATH && (mo->flags & MF_EXPLODE))
    radius_damage(mo, mo->owner);
}

void mobj_tick_all(void) {
  for (int i = 0; i < hiwater; ++i)
    if (g_mobjs[i].info)
      think(&g_mobjs[i]);
}

```

## Line by line

### The file header (lines 1-28)

```c
/**
 * @file mobj.c
 * @brief Implementation of moving objects: monsters, projectiles and effects
```

`/**` opens a **Doxygen comment**: a comment that the Doxygen tool turns into
documentation. To the C compiler it is an ordinary comment, because it starts with
`/*` and runs until the next `*/` [C11 6.4.9]. `@file mobj.c` names the file this
block documents. `@brief` gives a one-line summary: this file implements "moving
objects", the things that live in the map.

```c
 * @author Kevin Thomas
 * @date 2026
 *
```

`@author` and `@date` record who wrote the file and when. Line 6 is an empty comment
line (just ` *`) that separates the tags from the license.

```c
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
```

The license is the **MIT License**, a short license that lets anyone use, copy and
change the code. Line 8 is a spacer. Line 9 is the copyright notice: Kevin Thomas owns
the copyright for 2026.

```c
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
```

Line 10 is a spacer. Lines 11-12 begin the grant: anyone who gets a copy may use it
"free of charge".

```c
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
```

These lines list what the receiver may do: use, copy, modify, merge, publish,
distribute, sublicense and sell.

```c
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
```

The one condition: the copyright notice and this permission text must stay in every
copy. Line 17 is a spacer.

```c
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
```

Line 20 is a spacer. Lines 21-23 begin the **warranty disclaimer**: the software comes
"AS IS", with no promise that it works for any purpose.

```c
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
```

The authors are not liable for any damage the software causes.

```c
 * IN THE SOFTWARE.
 */
```

Line 27 ends the sentence. Line 28, ` */`, closes the comment. Every `.c` and `.h` file
in kDOOM starts with this same block (Preamble 23).

Line 29 is blank. It separates the header from the code.

### The includes (lines 30-38)

```c
#include "mobj.h"
```

`#include` is a preprocessor directive: before compiling, the preprocessor replaces
the line with the whole content of the named file [C11 6.10.2]. Quotes (`"..."`) mean
"search the project's own folder first". `mobj.h` (Chapter 11) declares `mobj_t`,
`g_mobjs`, `MAX_MOBJS`, `ONFLOOR` and the public functions this file defines, and it
already includes `info.h` (the `info_t` table) and `map.h` (sectors and lines). A `.c`
file includes its own header first so the compiler checks that each definition here
matches its declaration there.

```c
#include "game.h"
#include "player.h"
```

`game.h` gives `g_tic`, the tick counter, which the monster code in Chapter 15 reads.
`player.h` gives `g_player`, the one player; `think` below needs `g_player.mo`, the
player's object, and Chapter 14 needs `player_absorb`.

```c
#include "sound.h"
#include "spec.h"
```

`sound.h` gives `sound_play(name, x, y)`, which plays a sound effect from a place in
the map [kDOOM src/sound.h:63]. `spec.h` gives the line-special functions `spec_use`,
`spec_move`, `spec_shoot` and `spec_boss_death` [kDOOM src/spec.h:58-82], used by
Chapters 13-15.

```c
#include <ctype.h>
#include <math.h>
```

Angle brackets (`<...>`) mean "a header of the C standard library". `<ctype.h>`
declares character tests such as `islower` and conversions such as `toupper`
[C11 7.4]. `<math.h>` declares the `float` maths functions this file uses: `hypotf`,
`atan2f`, `cosf`, `sinf`, `fminf`, `fmaxf`, `fabsf`, `roundf` [C11 7.12]. It also
gives `M_PI` (3.14159...), which is not part of C11; on Windows the Makefile's
`-D_USE_MATH_DEFINES` flag asks the MinGW headers to define it.

```c
#include <stdlib.h>
#include <string.h>
```

`<stdlib.h>` declares `rand` [C11 7.22.2.1]. `<string.h>` declares `memset`
[C11 7.24.6.1], used by `mobj_clear`. Kept in alphabetical order, as in every kDOOM
file.

Line 39 is blank.

### The constants (lines 40-45)

```c
// Reach of melee attacks beyond the target's radius.
#define MELEERANGE 64.0f
```

`#define NAME value` creates a **macro**: from here on the preprocessor replaces every
`MELEERANGE` with `64.0f` [C11 6.10.3]. The `f` suffix makes the constant a `float`
rather than a `double` [C11 6.4.4.2]. `MELEERANGE` is how far a melee attack (a punch,
claw or bite) reaches beyond the target's radius. Doom uses the same number:
`#define MELEERANGE (64*FRACUNIT)` [DOOM p_local.h:57] (`FRACUNIT` is Doom's
fixed-point 1.0). Chapter 15 uses it.

```c
// Highest step a walker can climb.
#define MAXSTEP 24.0f
```

`MAXSTEP` is the highest step, in map units, a walker can climb: 24. Doom rejects a move
when `tmfloorz - thing->z > 24*FRACUNIT` [DOOM p_map.c:478]. Chapter 13 uses it.

```c
// Radius of explosions.
#define BLAST 128.0f
```

`BLAST` is the radius of an explosion, 128 units. In Doom, `A_Explode` calls
`P_RadiusAttack ( thingy, thingy->target, 128 )` [DOOM p_enemy.c:1600]. Chapter 14
uses it.

Line 46 is blank.

### The attack handler type (lines 47-50)

```c
/**
 * @brief Attack handler
 */
```

A Doxygen block for the type on the next line.

```c
typedef void (*attack_fn)(mobj_t *mo);
```

`typedef` gives a type a new name [C11 6.7.8]. Read the declaration from the name
outward: `attack_fn` is a pointer (`*attack_fn`) to a function that takes one
`mobj_t *` and returns `void` [C11 6.7.6.3]. A **function pointer** holds the address of
a function; calling through it runs that function. Chapter 15 builds a table of five
such pointers, one per attack kind, and picks the one to call by the monster's
`ATK_*` number.

Line 51 is blank.

### The pool (line 52)

```c
mobj_t g_mobjs[MAX_MOBJS];
```

This is the **definition** of the array that `mobj.h` declared with `extern`. The
`extern` declaration says "this exists somewhere"; this line makes it exist, once, in
this file [C11 6.2.2]. It has 2048 entries of `mobj_t`. On the 64-bit build one
`mobj_t` is 120 bytes, so the pool takes 2048 * 120 = 245760 bytes, about 240 KB.
Because it is declared at file scope it has **static storage duration**: it exists for
the whole run of the program [C11 6.2.4p3] and, having no initializer, starts as all
zeros, so every pointer in it is a null pointer [C11 6.7.9p10]. In particular every
`info` is `NULL`, so every slot starts free.

Line 53 is blank.

### The high-water mark and the tick table (lines 54-57)

```c
// One past the highest slot ever used this map.
static int hiwater = 0;
```

The comment says what the variable is, as every file-scope variable in kDOOM has.
`static` here gives the name **internal linkage**: no other `.c` file can see it
[C11 6.2.2]. `hiwater` is one past the highest slot ever used since the map started.
Every loop over objects in this file runs from 0 to `hiwater` instead of to 2048, which
saves work: with 150 objects in a map, the loops touch 150 slots, not 2048.

```c
// Ticks per frame for each sequence.
static const int seq_tics[NUM_SEQ] = {8, 4, 8, 6, 6};
```

`seq_tics` is the number of ticks each frame lasts, indexed by sequence: spawn 8, chase
4, attack 8, pain 6, death 6. `const` means the program never changes it [C11 6.7.3].
The size `NUM_SEQ` is 5 from the enum in `info.h`, so the five numbers fill it exactly.

Compare with Doom's Zombieman: standing frames last 10 ticks [DOOM info.c:310], running
frames 4 [DOOM info.c:312], attack 10, 8, 8 [DOOM info.c:320-322], pain 3 and 3
[DOOM info.c:323-324], dying 5 [DOOM info.c:325]. kDOOM's numbers are one typical value
per sequence.

Line 58 is blank.

### roll (lines 59-69)

```c
/**
 * @brief Roll damage like the original: damage * (1..dice)
 *
```

The Doxygen block above every static function. "Roll" as in rolling a die: the
original Doom damage formula is "a fixed multiplier times a random number from 1 to N".

```c
 * @param damage multiplier
 * @param dice sides
 * @return damage
```

`@param` documents each parameter, `@return` the result. `damage` is the multiplier,
`dice` is the number of sides of the die.

```c
 */
static int roll(int damage, int dice) {
```

Line 65 closes the comment. Line 66 begins the function: `static` (only this file can
call it), returns `int`, takes two `int`s. `{` opens the body.

```c
  return damage * (1 + rand() % (dice > 0 ? dice : 1));
```

Read the inside first. `dice > 0 ? dice : 1` is the **conditional operator**: if
`dice > 0` is true the value is `dice`, otherwise `1` [C11 6.5.15]. It protects the
next step: `%` by zero is undefined behaviour [C11 6.5.5p5], and some table rows have
`dice` 0. `rand() % n` is the remainder of a random number divided by `n`, a value from
0 to `n - 1` [C11 6.5.5p6]. `1 + ...` shifts it to 1..`n`. Multiply by `damage`, and
`return` hands the result back [C11 6.8.6.4].

Worked example: the Zombieman has `damage` 3 and `dice` 5 [kDOOM src/info.c:60-61].
`rand() % 5` is 0..4, plus 1 is 1..5, times 3 is 3, 6, 9, 12 or 15. Doom's
`A_PosAttack` computes exactly that: `damage = ((P_Random()%5)+1)*3;`
[DOOM p_enemy.c:817]. A projectile row has `dice` 8, matching Doom's missile damage
`((P_Random()%8)+1)*tmthing->info->damage` [DOOM p_map.c:323]: an Imp fireball
(`damage` 3) does 3 to 24.

```c
}
```

`}` closes the body. Line 69 is blank.

### spread (lines 70-79)

```c
/**
 * @brief Random spread, triangular like P_Random() - P_Random()
 *
```

The summary names the shape of the randomness. "Triangular" means small values are
common and large ones rare, like the total of two dice where 7 is common and 2 and 12
are rare. The `@param` gives the largest possible offset.

```c
 * @param max largest offset in radians
 * @return offset in radians
 */
```

The result is an angle offset in **radians**. A radian is the angle unit used by C's
maths functions: a full turn is 2 * pi = 6.2832 radians, so 1 radian is about 57.3
degrees (Preamble 21).

```c
static float spread(float max) {
```

`static float spread(float max) {` - a private function returning a `float`.

```c
  return (float)(rand() % 256 - rand() % 256) / 256.0f * max;
```

`rand() % 256` gives 0..255; the difference of two such values is -255..255, and
values near 0 are the most likely (there are 256 ways to get 0, only 1 way to get 255).
The cast `(float)` turns the `int` into a `float` [C11 6.5.4] so that the division by
`256.0f` is a real division, not an integer division that would throw the fraction
away. The quotient is in -0.996..0.996; times `max` it is the offset.

Doom's monster aim error is `angle += (P_Random()-P_Random())<<20;`
[DOOM p_enemy.c:816]. Doom measures angles in **BAM** (binary angle measurement) where
a full turn is 2^32 [DOOM tables.h:68-71: `ANG45` is `0x20000000`]. The largest value
is 255 << 20 = 255 * 2^20; as a fraction of a turn that is 255 * 2^20 / 2^32 =
255 / 4096 = 0.0623 turns = 0.391 radians, about 22.4 degrees. Chapter 15 calls
`spread(0.39f)`, whose largest value is 255 / 256 * 0.39 = 0.3885 radians: the same
spread, in radians.

```c
}
```

Closes the function. Line 79 is blank.

### dist (lines 80-90)

```c
/**
 * @brief Distance between two objects on the map plane
 *
```

"Map plane" means the flat x, y plane seen from above, ignoring height (z).

```c
 * @param a first object
 * @param b second object
 * @return distance
 */
```

`a` and `b` are pointers to `const mobj_t`: the function may read the objects but not
change them [C11 6.7.3].

```c
static float dist(const mobj_t *a, const mobj_t *b) {
```

Returns a `float`, takes two read-only object pointers.

```c
  return hypotf(b->x - a->x, b->y - a->y);
```

`b->x - a->x` is the difference in x; `->` reads a member through a pointer
[C11 6.5.2.3]. `hypotf(dx, dy)` computes "the square root of the sum of the squares of
x and y, without undue overflow or underflow" [C11 7.12.7.3p2], which is Pythagoras'
distance. Example: `a` at (0, 0), `b` at (300, 400): `hypotf(300, 400)` is 500.

Doom uses an approximation, `P_AproxDistance`, that avoids the square root
[DOOM p_maputl.c:49-57]: for (300, 400) it returns 300 + 400 - 300/2 = 550. kDOOM has
a fast floating-point unit and uses the exact distance.

```c
}
```

Closes the function. Line 90 is blank.

### angle_to (lines 91-101)

```c
/**
 * @brief Angle from one object to another
 *
```

The direction from object `a` toward object `b`.

```c
 * @param a viewer
 * @param b target
 * @return angle in radians
 */
```

`a` is the one looking (the **viewer**), `b` the one looked at. The result is in
radians.

```c
static float angle_to(const mobj_t *a, const mobj_t *b) {
```

The signature, like `dist`.

```c
  return atan2f(b->y - a->y, b->x - a->x);
```

`atan2f(y, x)` computes the angle of the vector (x, y), "using the signs of both
arguments to determine the quadrant" [C11 7.12.4.4p2], and returns a value in the
interval [-pi, +pi] [C11 7.12.4.4p3]. Note the order: the y difference comes first.
Angle 0 points east (+x), pi/2 north (+y). Example: `a` at (0, 0) and `b` at
(100, 100): `atan2f(100, 100)` is pi/4 = 0.785 radians, 45 degrees, north-east. With
`b` at (-100, 0) the result is pi, west. Doom's equivalent is `R_PointToAngle2`
[DOOM r_main.c:378], which returns BAM.

```c
}
```

Closes the function. Line 101 is blank: it is the last line of this listing. Lines
102-197 belong to Chapters 13 and 14.

### free_slot (lines 198-211)

```c
/**
 * @brief Find a free object slot
 *
 * @return slot or NULL if the pool is full
 */
```

The Doxygen block. A **slot** is one entry of `g_mobjs`. The result is a pointer to a
free slot, or `NULL` (the null pointer, defined in `<stddef.h>` [C11 7.19]) when all
2048 are in use.

```c
static mobj_t *free_slot(void) {
```

`static mobj_t *free_slot(void)`: takes no parameters (`void`), returns a pointer to
`mobj_t`.

```c
  for (int i = 0; i < MAX_MOBJS; ++i)
    if (!g_mobjs[i].info) {
```

The `for` loop [C11 6.8.5.3] runs `i` from 0 to 2047. `g_mobjs[i].info` reads the
`info` member of slot `i`; `!` turns "null pointer" into true and "real pointer" into
false [C11 6.5.3.3]. So the `if` body runs for the first slot whose `info` is `NULL`:
the first free one. Note that the search starts at 0 and does not stop at `hiwater`:
a slot freed earlier is reused before the pool grows.

```c
      hiwater = i >= hiwater ? i + 1 : hiwater;
```

Update the high-water mark. If `i >= hiwater`, this slot is beyond every slot used so
far, so `hiwater` becomes `i + 1`; otherwise it keeps its value. Worked example on a
fresh map (`hiwater` 0):

| Action | Slot chosen | `hiwater` after |
|--------|-------------|-----------------|
| spawn A | 0 | 1 |
| spawn B | 1 | 2 |
| spawn C | 2 | 3 |
| remove B | - | 3 (never goes down) |
| spawn D | 1 (B's old slot) | 3 |
| spawn E | 3 | 4 |

```c
      return &g_mobjs[i];
    }
```

`&g_mobjs[i]` is the address of slot `i` [C11 6.5.3.2]; `return` hands it back and
leaves the function at once. Line 208 closes the `if` body. The `{` and `}` are needed
because the body has two statements.

```c
  return NULL;
}
```

The loop ended without finding a free slot: every slot is in use, so return `NULL`.
Line 210 closes the function. Line 211 is blank.

### fire_frame (lines 537-551)

```c
/**
 * @brief Whether a frame of an attack sequence fires
 *
```

Decides whether a frame of an attack sequence fires. `s` is the attack sequence string
and `i` is the frame index.

```c
 * @param s attack sequence
 * @param i frame index
 * @return true if lowercase, or if the sequence has no lowercase frame and
 *         this is the last frame
 */
```

The `@return` states the rule from `info.h` [kDOOM src/info.h:61-62]: a lowercase frame
fires; if no frame of the sequence is lowercase, the last frame fires.

```c
static bool fire_frame(const char *s, int i) {
```

Returns `bool` (from `<stdbool.h>`, included by `mobj.h` [C11 7.18]).

```c
  for (int k = 0; s[k]; ++k)
    if (islower((unsigned char)s[k]))
```

Loop over every character of `s`: `s[k]` is the `k`th character and the loop stops at
the terminating zero byte, because a zero condition is false. `islower` tests for a
lowercase letter [C11 7.4.1.7]. The cast `(unsigned char)` is required: `<ctype.h>`
functions take an `int` whose value "shall be representable as an unsigned char or
shall equal the value of the macro EOF" [C11 7.4p1]. A plain `char` may be signed,
so a byte above 127 would become negative without the cast.

```c
      return islower((unsigned char)s[i]);
```

As soon as any lowercase letter is found, the sequence uses lowercase marks, so the
answer is simply whether frame `i` itself is lowercase. `islower` returns a non-zero
`int` for true; returning it as `bool` converts any non-zero value to 1
[C11 6.3.1.2p1].

```c
  return s[i + 1] == 0;
}
```

Reached only if the loop found no lowercase letter. Then the frame fires if it is the
last one: the character after it, `s[i + 1]`, is the terminating zero. Line 550 closes
the function.

Examples: Zombieman `"EfE"`: `f` is lowercase, so only frame 1 fires. Imp `"EFG"`
[kDOOM src/info.c:70]: no lowercase, so only frame 2 (`G`) fires, which matches Doom's
Imp, whose third attack state calls `A_TroopAttack` [DOOM info.c:590]. Mancubus
`"GhIGhIGh"` [kDOOM src/info.c:101]: frames 1, 4 and 7 fire, three shots per attack.

Line 551 is blank.

### enter_frame (lines 552-567)

```c
/**
 * @brief Show the current frame and run its action
 *
 * @param mo object
 */
```

"Show the current frame and run its action." It is called whenever `mo->frame` or
`mo->seq` has just changed.

```c
static void enter_frame(mobj_t *mo) {
  const char *s = mo->info->seq[mo->seq];
```

`mo->info->seq` is the array of five strings of this thing type; `[mo->seq]` picks the
current sequence. `s` points at its first character.

```c
  mo->letter = (char)toupper((unsigned char)s[mo->frame]);
```

`s[mo->frame]` is the current letter. `toupper` converts a lowercase letter to the
corresponding uppercase letter and returns any other argument unchanged
[C11 7.4.2.2]. It returns `int`, so the cast `(char)` stores it into the `char`
member `letter`. The renderer needs uppercase because sprite lumps are named with
uppercase frame letters, for example `POSSF1` (Chapter 6). The renderer reads
`mo->spr` and `mo->letter` to find the picture [kDOOM src/render.c:2180].

```c
  mo->bright = islower((unsigned char)s[mo->frame]);
```

`bright` is true when the letter in the string is lowercase. The renderer draws a
bright frame without the sector's light [kDOOM src/render.c:2192]. This is kDOOM's
version of Doom's `FF_FULLBRIGHT` bit. Note one side effect of using one mark for two
jobs: the Zombieman's firing frame `f` is drawn full bright in kDOOM, while Doom's
`S_POSS_ATK2` uses frame 5 without the bright bit [DOOM info.c:321].

```c
  mo->tics = seq_tics[mo->seq];
```

Start the tick countdown for this frame with the sequence's tick count. An array
subscript `seq_tics[mo->seq]` reads entry number `mo->seq` [C11 6.5.2.1].

```c
  mo->spr = mo->seq == SEQ_DEATH && mo->info->dspr ? mo->info->dspr
                                                    : mo->info->spr;
```

Choose the sprite name. In the death sequence, if the type has a separate death sprite
(`dspr` not `NULL`), use it; otherwise use the normal sprite. `&&` evaluates its right
side only if the left is true [C11 6.5.13p4], and `?:` picks one of two values
[C11 6.5.15]. This is how a barrel (`"BAR1"`) explodes using the `"BEXP"` sprite, and
a plasma ball (`"PLSS"`) bursts using `"PLSE"` [kDOOM src/info.c:116, 126].

```c
  if (mo->seq == SEQ_ATTACK && fire_frame(s, mo->frame))
    attack(mo);
```

If this is an attack sequence and this frame fires, call `attack` (Chapter 15), which
turns the monster toward its target and fires a bullet, a projectile, a claw or a
Lost Soul. This is the only per-frame action in kDOOM.

```c
}
```

Closes the function. Line 567 is blank.

### refire (lines 568-578)

```c
/**
 * @brief Whether an attacker keeps firing
 *
```

Some attackers (the Chaingunner, the Spider Mastermind, the Arachnotron, the
Heavy Weapon Dude) keep firing while they can see their target. They carry the
`MF_REFIRE` flag in the table.

```c
 * @param mo attacker
 * @return true to repeat the attack sequence
 */
```

Returns true when the attack sequence should start again.

```c
static bool refire(const mobj_t *mo) {
```

Takes a `const mobj_t *`: deciding does not change the object.

```c
  return (mo->flags & MF_REFIRE) && mo->target && mo->target->health > 0 &&
         rand() % 256 > 40 && mobj_sight(mo, mo->target);
```

Five conditions joined by `&&`; all must be true, and evaluation stops at the first
false one [C11 6.5.13p4]. The order matters: `mo->target->health` is read only after
`mo->target` has been checked to be non-`NULL`.

1. `(mo->flags & MF_REFIRE)`: the bitwise AND [C11 6.5.10] is non-zero when the
   `MF_REFIRE` bit (256) is set;
2. `mo->target`: there is a target;
3. `mo->target->health > 0`: it is alive;
4. `rand() % 256 > 40`: a random 0..255 is above 40, true 215 times out of 256,
   about 84%;
5. `mobj_sight(mo, mo->target)`: no wall in between (Chapter 14). This is the most
   expensive test, so it is last.

Doom's `A_CPosRefire` differs a little [DOOM p_enemy.c:865-879]: with
`P_Random () < 40` it returns at once and keeps firing without checking anything
[DOOM p_enemy.c:870-871]; otherwise it stops if the target is gone, dead or out of
sight [DOOM p_enemy.c:873-877]. So in Doom the roll skips the checks; in kDOOM the
roll is a 16% chance to stop even when the target is visible. The effect in play is
similar: long bursts that end when you hide.

```c
}
```

Closes the function. Line 578 is blank.

### seq_end (lines 579-592)

```c
/**
 * @brief Pick what follows a finished sequence
 *
 * @param mo object
 */
```

Called when the last frame of a sequence runs out.

```c
static void seq_end(mobj_t *mo) {
  if (mo->seq == SEQ_DEATH)
    mo->tics = -1;
```

A finished death sequence freezes: `tics` -1 means "never count down again" (see
`animate` below). The corpse keeps showing its last frame forever. Doom marks its last
death states with -1 ticks the same way, for example `S_TROO_DIE5`
[DOOM info.c:597].

```c
  else if (mo->seq == SEQ_ATTACK && refire(mo))
    mobj_set_seq(mo, SEQ_ATTACK);
```

A finished attack sequence starts over when `refire` says so. `mobj_set_seq` (below)
restarts at frame 0.

```c
  else
    mobj_set_seq(mo, mo->seq <= SEQ_CHASE ? mo->seq : SEQ_CHASE);
```

Otherwise: if the sequence was spawn or chase (`mo->seq <= SEQ_CHASE`, that is 0 or
1), start it again, so idle and walking animations loop. Any other sequence (attack or
pain) goes to chase. For an item, which has only a spawn sequence, this loops the
item's animation: `"ABCDCB"` for the health bonus [kDOOM src/info.c:135] plays A, B,
C, D, C, B, A, B, ... Line 591 closes the function. Line 592 is blank.

### next_frame (lines 593-604)

```c
/**
 * @brief Advance to the next frame, removing the object at a '-'
 *
 * @param mo object
 */
```

Moves to the next character, or removes the object when that character is `-`.

```c
static void next_frame(mobj_t *mo) {
```

`void`, takes the object.

```c
  if (mo->info->seq[mo->seq][++mo->frame] == '-')
    mobj_remove(mo);
```

`++mo->frame` adds 1 to the frame index first and then gives the new value
[C11 6.5.3.1], so the test reads the new character. If it is `'-'` (a character
constant [C11 6.4.4.4]), `mobj_remove` frees the object. This is the equivalent of
Doom's `S_NULL` next state.

```c
  else
    enter_frame(mo);
```

Otherwise show the new frame and run its action. Line 603 closes the function.

Worked example: the bullet puff, `DEC(T_PUFF, "PUFF", "abCD-", 1, 1, 0)`
[kDOOM src/info.c:123]. It has only a spawn sequence, 8 ticks per frame. Frames
`a`, `b` (bright), `C`, `D` each show for 8 ticks; after `D` the next character is
`-` and the puff is removed: it lives 4 * 8 = 32 ticks, about 0.9 seconds. Doom's puff
has four states of 4 ticks each [DOOM info.c:229-232], 16 ticks. Blood, `"CBA-"`,
lives 3 * 8 = 24 ticks, the same as Doom's three blood states of 8 ticks
[DOOM info.c:226-228].

Line 604 is blank.

### animate (lines 605-618)

```c
/**
 * @brief Count down the current frame
 *
 * @param mo object
 */
```

"Count down the current frame." Called once per tick for every live object.

```c
static void animate(mobj_t *mo) {
  if (mo->tics < 0 || --mo->tics > 0)
    return;
```

If `tics` is negative (a frozen corpse), return without doing anything. Otherwise
`--mo->tics` subtracts 1 and gives the new value; if it is still above 0 the frame is
not finished, so return. Because `||` does not evaluate its right side when the left is
true [C11 6.5.14], a frozen object's -1 is never decremented to -2.

```c
  if (mo->info->seq[mo->seq][mo->frame + 1])
    next_frame(mo);
```

The frame is finished. If there is a next character (anything but the terminating
zero, `-` included), advance to it.

```c
  else
    seq_end(mo);
```

Otherwise the sequence is over: let `seq_end` choose what follows. Line 617 closes the
function.

Worked example: the Imp's death, `"IJKLM"` [kDOOM src/info.c:70], 6 ticks per frame.
`kill` (Chapter 14) starts it at frame `I` with `tics` 6. Each tick `animate` subtracts
1; when it reaches 0, frame `J` begins, and so on. Frame `M` begins after 4 * 6 = 24
ticks. Six ticks later `M` runs out, there is no next character, and `seq_end` sets
`tics` to -1. From then on `animate` returns at once: the corpse lies on frame `M`
forever. Doom's Imp death lasts 8 + 8 + 6 + 6 ticks before its final frame
[DOOM info.c:593-597].

Line 618 is blank. Lines 619-759 belong to Chapter 15.

### init (lines 760-777)

```c
/**
 * @brief Fill a fresh object slot
 *
```

`init` fills a slot that `free_slot` found.

```c
 * @param mo slot
 * @param in definition
 * @param x position x
 * @param y position y
 * @param z feet height, or ONFLOOR
```

The parameters: the slot, the thing definition from the table, the position, and the
feet height or the special value `ONFLOOR` (Chapter 11).

```c
 */
static void init(mobj_t *mo, const info_t *in, float x, float y, float z) {
```

Line 768 closes the comment. Line 769 is the signature: `in` is a `const info_t *`
because the table is read-only.

```c
  sector_t *s = map_sector(x, y);
```

`map_sector(x, y)` walks the BSP tree to find the sector containing the point
[kDOOM src/map.h:180] (Chapter 9). Every object must know its sector: for its floor
and ceiling heights and for its light level when drawn.

```c
  *mo = (mobj_t){.info = in, .x = x, .y = y, .health = in->health,
                 .flags = in->flags, .sector = s, .z = z};
```

`(mobj_t){ ... }` is a **compound literal**: an unnamed `mobj_t` value built on the
spot [C11 6.5.2.5]. Inside it, `.info = in` and the others are **designated
initializers**: each names the member it sets [C11 6.7.9p7]. Every member not named
is set to zero (or `NULL`, or `false`) "the same as objects that have static storage
duration" [C11 6.7.9p19, 6.5.2.5]. `*mo = ...` copies the whole value into the slot.
So in one statement the slot gets its definition, position, starting health and flags
(copied from the table so they can change per object), its sector and `z`, and every
other member is cleared: no momentum, no target, no owner, `angle` 0, `reaction` 0.
This matters because the slot may have held a dead object before.

```c
  if (z == ONFLOOR)
    mo->z = (in->flags & MF_HANG) ? s->ceil - in->height : s->floor;
```

If the caller asked for `ONFLOOR`, compute the real height now. Things with `MF_HANG`
(hanging bodies, the Commander Keen) are placed with their top against the ceiling:
`s->ceil - in->height`. Everything else stands on the floor. Worked example: a
hanging body `DEC(50, "GOR2", "A", 16, 84, ...)` [kDOOM src/info.c:161] in a sector
with ceiling 128 gets `z` = 128 - 84 = 44. Doom does the same with `ONFLOORZ` and
`ONCEILINGZ` in `P_SpawnMobj` [DOOM p_mobj.c:522-527], choosing between them in
`P_SpawnMapThing` from the `MF_SPAWNCEILING` flag [DOOM p_mobj.c:779-782].

```c
  mobj_set_seq(mo, SEQ_SPAWN);
}
```

Start the spawn sequence: frame 0, its letter and brightness, its tick count. Line 776
closes the function.

Doom's `P_SpawnMobj` sets the first state by hand and explains: "do not set the state
with P_SetMobjState, because action routines can not be called yet"
[DOOM p_mobj.c:507-508]. kDOOM can safely use `mobj_set_seq` here because the only
action kDOOM runs on entering a frame is the attack, and a spawn sequence never
attacks. Doom also copies the type's `reactiontime` (8 for monsters) at spawn
[DOOM p_mobj.c:504]; kDOOM leaves `reaction` 0 here and sets it to 8 when a monster
wakes up (Chapter 15).

Line 777 is blank.

### think (lines 778-793)

```c
/**
 * @brief Run one object for one tick
 *
 * @param mo object
 */
```

"Run one object for one tick." This is kDOOM's `P_MobjThinker`.

```c
static void think(mobj_t *mo) {
```

Static, `void`, one object.

```c
  if ((mo->flags & MF_MISSILE) && mo->seq != SEQ_DEATH)
    missile_think(mo);
```

A flying projectile (`MF_MISSILE` set) that has not yet started its death sequence
moves and checks for impact (Chapter 14). Once it explodes, its sequence is
`SEQ_DEATH` and it no longer moves.

```c
  else if ((mo->flags & MF_COUNTKILL) && mo->health > 0)
    monster_think(mo), mo->z = mo->flags & MF_FLOAT ? mo->z : mo->sector->floor;
```

A living monster (`MF_COUNTKILL` and health above 0) takes this branch. The statement
under the `else if` is a single expression statement made of two parts joined by the
*comma operator*: `monster_think(mo), mo->z = ...`. The left operand is evaluated first,
as a void expression, and there is a sequence point before the right operand is
evaluated [C11 6.5.17]. So the monster first looks for the player or chases
(`monster_think`, Chapter 15), which may move it into a new sector, and only then is its
height fixed. Using a comma instead of braces and two statements keeps the `if` chain
free of braces, in the style of the rest of the file.

The right operand is `mo->z = mo->flags & MF_FLOAT ? mo->z : mo->sector->floor`. Three
operators meet here, and their precedence decides how it groups:

- `&` (bitwise AND) binds tighter than `?:`, because the first operand of a conditional
  expression is a *logical-OR-expression*, which includes `&` [C11 6.5.15]. So the
  condition is `(mo->flags & MF_FLOAT)`, not `mo->flags & (MF_FLOAT ? ...)`.
- `?:` binds tighter than `=`, because the right side of an assignment is an
  *assignment-expression*, which includes a conditional expression [C11 6.5.16]. So the
  whole conditional is computed first and its value is stored in `mo->z`.

Fully parenthesised it reads
`mo->z = ((mo->flags & MF_FLOAT) ? mo->z : mo->sector->floor)`. The conditional
evaluates only one of its last two operands [C11 6.5.15]:

- a flying monster (`MF_FLOAT`, the Cacodemon, Lost Soul and Pain Elemental) gets
  `mo->z` back, so its height is unchanged; `float_toward` (Chapter 15) is what moves
  it up and down;
- every other living monster gets `mo->sector->floor`: its feet are put on the floor of
  the sector it now stands in.

Worked example: a Zombieman stands at `z = 0` and walks onto a stair whose sector floor
is 16. `monster_think` moves it (`mobj_try_move` updates `mo->sector`), and then this
line sets `z = 16`. On the next step up, the 24-unit step test in `blocking`
(Chapter 13) is measured from 16, not from 0. This is the same thing Doom does after
every successful step of a non-floating monster, `actor->z = actor->floorz;`
[DOOM p_enemy.c:330-331]. kDOOM does it once per tick instead of once per step, which
gives the same result because a monster moves at most once per tick.

```c
  else if (mo != g_player.mo && mo->info->type > 0 && !(mo->flags & MF_HANG))
    mo->z = mo->sector->floor;
```

Everything else keeps its feet on the floor of its sector: `mo->z = mo->sector->floor`.
This is what makes an item ride up a lift, and what makes a dead monster's corpse lie
on the floor. The exceptions:

- `mo != g_player.mo`: the player's height is handled in `player.c` (Chapter 17);
- `mo->info->type > 0`: internal types are negative (`T_PUFF` -1, `T_BLOOD` -2,
  projectiles, ...) [kDOOM src/info.h:92-96]; puffs, blood, teleport fog and exploding
  projectiles stay at the height where they were spawned;
- `!(mo->flags & MF_HANG)`: hanging things stay at the ceiling.

Because this is an `else if`, a living monster never reaches it; living walkers are
snapped to the floor by the previous branch instead, and living fliers keep their
height. So after every tick, everything that stands on the ground - walking monsters,
corpses, items, decorations - has its feet on its sector's floor.

A dead Cacodemon is a nice case: `kill` clears its `MF_FLOAT` (Chapter 14) and it is no
longer a living monster, so this line drops it to the floor at once. Doom lets corpses
fall with gravity in `P_ZMovement` [DOOM p_mobj.c:246]; kDOOM simply snaps them down.

```c
  if (mo->info)
    animate(mo);
```

Finally, animate - but only if the object still exists. `missile_think` may have
removed the projectile on this very tick (a missile that hits the sky disappears,
Chapter 14), and `mobj_remove` sets `info` to `NULL`; `animate` would then read
through a null pointer. The `if` protects against it.

```c
}
```

Closes the function. Line 793 is blank.

### mobj_clear (lines 794-798)

```c
void mobj_clear(void) {
```

A public function: no `static`, and no Doxygen block here because it is documented in
`mobj.h` [kDOOM src/mobj.h:68-71], as kDOOM does for every public function.

```c
  memset(g_mobjs, 0, sizeof(g_mobjs));
  hiwater = 0;
```

`memset(p, 0, n)` writes the value 0 into each of the first `n` bytes at `p`
[C11 7.24.6.1p2]. `sizeof(g_mobjs)` is the size of the whole array in bytes
[C11 6.5.3.4], 245760 here. Every slot becomes zero, so every `info` is `NULL`, so
every slot is free. On every platform kDOOM targets, a pointer whose bytes are all zero
is the null pointer. Then the high-water mark goes back to 0.

```c
}
```

Closes the function. `game.c` calls this before spawning a new map's things
[kDOOM src/game.c:86]. Line 798 is blank.

### mobj_spawn (lines 799-806)

```c
mobj_t *mobj_spawn(int type, float x, float y, float z) {
```

Public; returns the new object or `NULL`.

```c
  const info_t *in = info_find(type);
```

Look up the thing type in the table (Chapter 10). `info_find` returns `NULL` for a
type kDOOM does not know, for example a Doom II-only decoration that is not in the
table, or a type number made up by a map editor.

```c
  mobj_t *mo = in ? free_slot() : NULL;
```

If the type is known, take a free slot; otherwise use `NULL` and do not waste a slot.

```c
  if (mo)
    init(mo, in, x, y, z);
```

If there is a slot (known type and pool not full), fill it.

```c
  return mo;
}
```

Return the object (or `NULL`) so the caller can set more fields: `game.c` sets the
facing angle of map things [kDOOM src/game.c:70-72], and the projectile code sets the
owner (Chapter 14). Line 805 closes the function. Line 806 is blank.

### mobj_remove (lines 807-816)

```c
void mobj_remove(mobj_t *mo) {
```

Public. Frees an object.

```c
  mo->info = NULL;
```

Mark the slot free. This one assignment is the whole removal: from now on every loop
skips the slot and `free_slot` may reuse it.

```c
  for (int i = 0; i < hiwater; ++i) {
    if (g_mobjs[i].target == mo)
      g_mobjs[i].target = NULL;
```

Then walk all used slots. Any object whose `target` (the thing a monster is chasing)
points to the removed object loses it. Without this, a monster would keep a pointer to
a slot that may soon hold a puff or a health bonus, and would chase that instead.

```c
    if (g_mobjs[i].owner == mo)
      g_mobjs[i].owner = NULL;
  }
```

The same for `owner`, the shooter of a projectile. Line 814 closes the loop body.

```c
}
```

Closes the function. Line 816 is blank.

Doom's `P_RemoveMobj` [DOOM p_mobj.c:546-570] also puts picked-up items into a respawn
queue (used in deathmatch) [DOOM p_mobj.c:548-559], stops the object's sound and
unlinks it from the blockmap. kDOOM has no deathmatch, so items never respawn, and it
has no blockmap.

### mobj_set_seq (lines 817-826)

```c
void mobj_set_seq(mobj_t *mo, int seq) {
```

Public: start sequence `seq` on object `mo`.

```c
  if (!mo->info->seq[seq])
    return;
```

If this type has no such sequence (the pointer in the table is `NULL`), do nothing.
For example, decorations have only a spawn sequence, and the player's corpse has
no chase in this sense. This test makes it safe to call `mobj_set_seq(mo, SEQ_PAIN)`
on anything.

```c
  mo->seq = seq;
  mo->frame = 0;
  enter_frame(mo);
```

Set the sequence, go to its first frame, and show it (letter, brightness, ticks,
sprite, and a possible attack).

```c
  if (seq == SEQ_DEATH && (mo->flags & MF_EXPLODE))
    radius_damage(mo, mo->owner);
```

An object with `MF_EXPLODE` (barrels, rockets, BFG balls) damages everything around it
the moment its death sequence starts. `radius_damage` is Chapter 14. The damage is
credited to `mo->owner`, the shooter of a rocket, so a monster hurt by your rocket turns
on you. In Doom the explosion is an action function on a later frame: `A_Explode` on
the rocket's first explosion state [DOOM info.c:263] and on the barrel's fourth
[DOOM info.c:947]. kDOOM explodes at once.

```c
}
```

Closes the function. Line 826 is blank.

### mobj_tick_all (lines 827-832)

```c
void mobj_tick_all(void) {
```

Public. Called once per tick by `game_tick` [kDOOM src/game.c:161].

```c
  for (int i = 0; i < hiwater; ++i)
    if (g_mobjs[i].info)
      think(&g_mobjs[i]);
```

Every used slot that holds a live object thinks once. The condition `i < hiwater` is
evaluated again before every pass [C11 6.8.5.3], so an object spawned during this loop
into a new slot above the old `hiwater` also thinks on this tick, while one spawned
into a reused lower slot waits for the next tick. Doom has the same kind of rule: a new
thinker is added at the end of the list [DOOM p_tick.c:65], so `P_RunThinkers` reaches
it later in the same pass [DOOM p_tick.c:101-122].

```c
}
```

Closes the function. Line 832 is blank: the end of this chapter's share of the file.

## How it fits

```
game_tick (game.c)
  player_tick            moves the player (Chapter 17)
  mobj_tick_all          this chapter
    think(mo)            for every live slot
      missile_think      Chapter 14
      monster_think      Chapter 15
      or: snap to floor
      animate(mo)
        next_frame -> enter_frame -> attack (Chapter 15)
                   -> mobj_remove at '-'
        seq_end    -> mobj_set_seq -> enter_frame
                                   -> radius_damage (Chapter 14)
```

Who calls this chapter's public functions:

- `game.c`: `mobj_clear` before a map loads [kDOOM src/game.c:86], `mobj_spawn` for
  every map thing of the current skill [kDOOM src/game.c:70], `mobj_tick_all` every
  tick [kDOOM src/game.c:161]. `game.c` also uses `info_find` to leave monsters out
  with `-nomonsters` [kDOOM src/game.c:55-56].
- `player.c`: `mobj_spawn(T_PLAYER, ...)` creates the player's body
  [kDOOM src/player.c:681]; `mobj_remove` deletes an item that was picked up
  [kDOOM src/player.c:301].
- `spec.c`: `mobj_spawn(T_TFOG, ...)` makes the teleport flashes
  [kDOOM src/spec.c:958, 961].
- `render.c`: reads what `enter_frame` set, `mo->spr`, `mo->letter`
  [kDOOM src/render.c:2180] and `mo->bright` [kDOOM src/render.c:2192].
- Inside `mobj.c`: `mobj_set_seq` is called by `hurt`, `kill` and `explode`
  (Chapter 14) and by the AI (Chapter 15); `roll`, `spread`, `dist` and `angle_to` are
  used by Chapters 14 and 15.

What this chapter's code calls: `info_find` (Chapter 10), `map_sector` (Chapter 9),
`mobj_sight` and `radius_damage` (Chapter 14), `attack`, `monster_think` (Chapter 15),
`missile_think` (Chapter 14).

## Checkpoint

1. Compile `mobj.c` on its own, from the project folder. This checks the syntax and
   the types of the whole file (the other chapters' parts included):

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include -c src/mobj.c -o mobj.o
   ```

   It prints nothing and creates `mobj.o`. Delete `mobj.o` afterwards; the Makefile does
   not use it.

2. Build the full game, once every chapter up to 35 is written (or with the finished
   source):

   ```sh
   make
   make run
   ```

3. In E1M1, watch the behaviour this chapter produces:
   - the first Zombiemen you meet stand and cycle between frames `A` and `B`, one
     change every 8 ticks (about 4 per second) until they see you;
   - armor bonuses and green or blue armor, where a map has them, blink: their `"Ab"`
     frame `b` is full bright;
   - shoot a wall: a puff appears and vanishes after about one second; shoot a
     Zombieman: blood appears and vanishes;
   - kill a Zombieman: it plays its death frames, then lies still forever, and its
     clip appears on the floor;
   - shoot a barrel: it switches to its `BEXP` death sprite, explodes at once, and
     disappears when its sequence reaches `-`.

You can now explain how kDOOM creates, animates and removes every object, and where it
differs from Doom's state table.

## Exercises

1. A Lost Soul's death sequence is `"fghijk-"` [kDOOM src/info.c:76]. How many ticks
   after death does the Lost Soul disappear, and which frames are drawn full bright?
2. What does `roll(4, 10)` return at least and at most? Which monster uses it?
3. Trace `hiwater` and the slots used: on an empty pool spawn A, B, C, D, then remove A
   and C, then spawn E, F, G.
4. The Mancubus attack is `"GhIGhIGh"` with 8 ticks per frame. How long does the
   attack take, and on which ticks (counted from the start) does it fire?
5. Why does `think` test `if (mo->info)` before calling `animate`, when `mobj_tick_all`
   already tested `g_mobjs[i].info` before calling `think`?
6. If `seq_end` used `mobj_set_seq(mo, SEQ_CHASE)` for every sequence, what would go
   wrong for items such as a medikit?
7. What would happen if `mobj_remove` did not clear `target` and `owner`?
8. `spread(0.79f)` is used when the target is partly invisible (Chapter 15). Show that
   it matches Doom's `(P_Random()-P_Random())<<21` [DOOM p_enemy.c:795].

## Answers

1. Death frames last 6 ticks. Frames `f`, `g`, `h`, `i`, `j`, `k` show for 6 ticks
   each; when `k` ends the next character is `-` and the object is removed:
   6 * 6 = 36 ticks, about 1 second. All six letters are lowercase, so all are drawn
   full bright (it is an explosion of fire).
2. `4 * (1 + rand() % 10)`: at least 4 * 1 = 4, at most 4 * 10 = 40. The Demon and the
   Spectre (`damage` 4, `dice` 10) [kDOOM src/info.c:72-75], matching Doom's
   `A_SargAttack`, `((P_Random()%10)+1)*4` [DOOM p_enemy.c:945].
3. A slot 0 (hiwater 1), B slot 1 (2), C slot 2 (3), D slot 3 (4). Remove A and C:
   slots 0 and 2 free, hiwater stays 4. E takes slot 0, F slot 2 (hiwater still 4),
   G slot 4 (hiwater 5).
4. Eight frames of 8 ticks: 64 ticks, about 1.8 seconds. The lowercase frames are
   index 1, 4 and 7; frame `i` begins at tick `8 * i`, so it fires on ticks 8, 32
   and 56.
5. `mobj_tick_all` checks before `think` runs, but `think` itself may remove the
   object: `missile_think` calls `explode`, which calls `mobj_remove` when a projectile
   hits the sky. After that `mo->info` is `NULL` and `animate` would read
   `mo->info->seq` through a null pointer.
6. An item has only a spawn sequence, so `mobj_set_seq(mo, SEQ_CHASE)` would find
   `seq[SEQ_CHASE]` is `NULL` and return without doing anything. The item would stay on
   its last frame with `tics` 0. On the next tick `animate` decrements `tics` to -1,
   finds no next character and calls `seq_end` again, which again does nothing; from
   then on `tics` is -1 and `animate` returns at once. An animated item such as the
   health bonus `"ABCDCB"` would play once and freeze on `B`. (A medikit, `"A"`, would
   look the same either way.) Restarting `SEQ_SPAWN` when `seq <= SEQ_CHASE` makes it
   loop.
7. A monster's `target` would still point at the freed slot. After `free_slot` reuses
   the slot, the monster would chase and shoot at whatever new object lives there (a
   puff or a health bonus), and `refire` would check that object's health. A
   projectile's `owner` would likewise point at a stranger, and damage would be
   credited to it.
8. `<<21` doubles `<<20`: the largest value is 255 * 2^21 / 2^32 turns =
   255 / 2048 = 0.1245 turns = 0.782 radians, about 44.8 degrees. `spread(0.79f)` gives
   at most 255 / 256 * 0.79 = 0.787 radians. The two agree to within 0.005 radians.

> **Next:** [Chapter 13 - Movement and Collision](chapter-13-movement-and-collision.md)
