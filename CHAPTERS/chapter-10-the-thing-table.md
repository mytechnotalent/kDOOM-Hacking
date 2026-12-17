# Chapter 10 - The Thing Table

> **Before you start:** [Chapter 9 - Map Geometry](chapter-09-map-geometry.md)
>
> **Goal:** describe every monster, item, decoration, projectile and effect that kDOOM
> knows as one row of a constant table, and write the function that finds a row.
>
> **Files:** `src/info.h` lines 1-110, `src/info.c` lines 1-181

## What you'll build

A Doom map does not contain monsters. It contains *things*: records in the THINGS lump
that say "at x = 1056, y = -3616 there is a thing of type 3004, facing 90 degrees"
(Chapter 7, Chapter 8). The number 3004 is called the **DoomEd number**, after id
Software's map editor. It means "Former Human" (the Zombieman), but the map does not say
what a Former Human is: how much health it has, how big it is, how fast it walks, which
pictures show it, what sound it makes when it dies, or which gun it shoots.

All of that lives in the program, in one table. This chapter writes that table:

- `src/info.h` defines the ten `MF_*` flags (bit values that switch behaviours on), the
  five animation *sequences*, the six *attack kinds*, the `info_t` record (one row of
  the table), the internal type numbers for projectiles and effects, and declares
  `info_find`.
- `src/info.c` defines five helper macros (`MON_F`, `MON`, `PRJ`, `DEC`, `ITEM`,
  `SOLID`), the table `infos` with 125 rows, and `info_find`, which looks a row up by
  its type number.

After this chapter, kDOOM can answer the question "what is thing 3004?" with a pointer
to a row that says: sprite `POSS`, 20 health, speed 2, radius 20, height 56, pain
chance 200, a hitscan attack that deals 3 to 15 damage, see sound `POSIT1`, drops a
clip (2007) when killed.

## New idea: data-driven design

There are two ways to teach a program about 40 kinds of monster.

The **code-driven** way writes a function per monster: `zombieman_think`,
`imp_think`, `demon_think`, each with its own numbers inside. Adding a monster means
writing a new function, and the numbers are scattered through the code.

The **data-driven** way writes one general function that works for any monster, and
puts everything that differs into a table of numbers and strings. Adding a monster
means adding one row. The function asks the row: "how fast?", "how big?", "which
attack?".

kDOOM is strongly data-driven. The whole behaviour of a Zombieman is the single row on
lines 60-61 of `info.c`. Chapters 12 to 15 write the general code that reads the rows.
The original Doom is data-driven too, but it puts more into the data than kDOOM does:
it stores pointers to *code* (action functions) inside the table, as the next section
shows.

A short glossary for this chapter:

- **Sprite**: a set of pictures for one thing, named by four letters. `POSS` is the
  Zombieman. Each picture in the WAD is a lump named sprite + frame letter + rotation
  digit, such as `POSSA1` (Chapter 6).
- **Frame**: one pose of a sprite, named by a letter: `A`, `B`, `C`... The Zombieman's
  walking poses are `A` to `D`, its aiming pose is `E`, its firing pose is `F`.
- **Tick** (or tic): one step of the simulation. Doom runs 35 per second.
- **Sequence**: in kDOOM, a string of frame letters that plays one after another, such
  as `"ABCD"` for walking.
- **Flag**: a yes/no property stored as one bit of an `int`.

## How the original Doom describes things

### mobjinfo_t: one row per thing type

Doom's table is `mobjinfo_t mobjinfo[NUMMOBJTYPES]` `[DOOM info.c:1106]`. The row type
is `mobjinfo_t`, with 23 fields `[DOOM info.h:1305-1331]`:

```c
typedef struct
{
    int	doomednum;
    int	spawnstate;
    int	spawnhealth;
    int	seestate;
    int	seesound;
    int	reactiontime;
    int	attacksound;
    int	painstate;
    int	painchance;
    int	painsound;
    int	meleestate;
    int	missilestate;
    int	deathstate;
    int	xdeathstate;
    int	deathsound;
    int	speed;
    int	radius;
    int	height;
    int	mass;
    int	damage;
    int	activesound;
    int	flags;
    int	raisestate;

} mobjinfo_t;
```

(Copied from `info.h` lines 1305-1331.) Here is the Zombieman's row
`[DOOM info.c:1134-1158]`:

```c
    {		// MT_POSSESSED
	3004,		// doomednum
	S_POSS_STND,		// spawnstate
	20,		// spawnhealth
	S_POSS_RUN1,		// seestate
	sfx_posit1,		// seesound
	8,		// reactiontime
	sfx_pistol,		// attacksound
	S_POSS_PAIN,		// painstate
	200,		// painchance
	sfx_popain,		// painsound
	0,		// meleestate
	S_POSS_ATK1,		// missilestate
	S_POSS_DIE1,		// deathstate
	S_POSS_XDIE1,		// xdeathstate
	sfx_podth1,		// deathsound
	8,		// speed
	20*FRACUNIT,		// radius
	56*FRACUNIT,		// height
	100,		// mass
	0,		// damage
	sfx_posact,		// activesound
	MF_SOLID|MF_SHOOTABLE|MF_COUNTKILL,		// flags
	S_POSS_RAISE1		// raisestate
    },
```

The `...state` fields are not pictures. They are numbers of rows in a second table.

### state_t: one row per frame

Doom's second table is `state_t states[NUMSTATES]` `[DOOM info.c:135]`. A *state* is
one frame of animation plus what happens during it `[DOOM info.h:1147-1156]`:

```c
typedef struct
{
  spritenum_t	sprite;
  long			frame;
  long			tics;
  // void		(*action) ();
  actionf_t			action;
  statenum_t			nextstate;
  long			misc1, misc2;
} state_t;
```

`sprite` picks the four-letter name (an index into `sprnames` `[DOOM info.c:40]`),
`frame` the letter (0 is `A`, 1 is `B`...), `tics` how long it lasts (-1 means
forever), `action` a function to call when the state is entered, and `nextstate` the
state that follows. The states form chains. The Zombieman's attack is three states
`[DOOM info.c:320-322]`:

```c
    {SPR_POSS,4,10,{A_FaceTarget},S_POSS_ATK2,0,0},	// S_POSS_ATK1
    {SPR_POSS,5,8,{A_PosAttack},S_POSS_ATK3,0,0},	// S_POSS_ATK2
    {SPR_POSS,4,8,{NULL},S_POSS_RUN1,0,0},	// S_POSS_ATK3
```

Read it as: show `POSS` frame 4 (`E`) for 10 tics and turn to face the target; then
frame 5 (`F`) for 8 tics and fire (`A_PosAttack`); then `E` again for 8 tics; then go
back to running. Brightness is stored as bit `0x8000` added to the frame number,
`FF_FULLBRIGHT` `[DOOM p_pspr.h:50]`. The Shotgun Guy's firing state has frame
`32773`, which is `32768 + 5`: frame `F`, bright `[DOOM info.c:354]`. Doom has 967
states in total (`NUMSTATES` is the last entry of the enum at `[DOOM info.h:1143]`).

When a state's `nextstate` is `S_NULL`, the object is removed: `P_SetMobjState`
checks `if (state == S_NULL)` and calls `P_RemoveMobj` `[DOOM p_mobj.c:62-66]`. A
bullet puff is four states ending in `S_NULL` `[DOOM info.c:229-232]`.

### How kDOOM compresses this

kDOOM throws away the `states` table. Every thing type has exactly five sequences,
each a short string of frame letters:

| kDOOM sequence | Doom field it replaces | Zombieman in Doom | Zombieman in kDOOM |
|----------------|------------------------|-------------------|--------------------|
| `SEQ_SPAWN` | `spawnstate` | A 10, B 10 (looping) `[DOOM info.c:310-311]` | `"AB"` |
| `SEQ_CHASE` | `seestate` | A A B B C C D D, 4 each `[DOOM info.c:312-319]` | `"ABCD"` |
| `SEQ_ATTACK` | `meleestate` / `missilestate` | E 10, F 8, E 8 `[DOOM info.c:320-322]` | `"EfE"` |
| `SEQ_PAIN` | `painstate` | G 3, G 3 `[DOOM info.c:323-324]` | `"G"` |
| `SEQ_DEATH` | `deathstate` | H I J K 5 each, L forever `[DOOM info.c:325-329]` | `"HIJKL"` |

Three rules turn a string into an animation (Chapter 12 writes the code):

1. Every frame of a sequence lasts the same number of tics, set per sequence in
   `mobj.c`: 8 for spawn, 4 for chase, 8 for attack, 6 for pain, 6 for death.
2. A **lowercase** letter is drawn full bright. In an attack sequence it also marks
   the frame on which the attack happens. If an attack string has no lowercase letter,
   the attack happens on its last frame.
3. A trailing `-` removes the object when the sequence reaches it (Doom's `S_NULL`).
   Without a `-`, a finished sequence moves on: spawn and chase loop, attack and pain
   return to chase, and death stays on its last frame forever.

The action functions (`A_FaceTarget`, `A_PosAttack` and the 70 or so others) are
replaced by a few columns: the *attack kind* (`ATK_HITSCAN`, `ATK_MISSILE`...), the
damage numbers, the projectile type, and two flags (`MF_REFIRE`, `MF_EXPLODE`). The
general code in Chapters 12-15 does what the action functions did.

This is a deliberate simplification. It cannot express everything Doom's states can:
frames with different lengths, two-frame "wind-up then fire" timings, the Arch-vile's
fire, the Revenant's separate punch frames. The README says so in "Not implemented":
"Simplified monsters." One visible side effect: the lowercase `f` that marks the
Zombieman's firing frame also makes that frame bright, while Doom's `S_POSS_ATK2` is
frame 5 without the bright bit `[DOOM info.c:321]`.

### Speeds: per step versus per tick

Doom's monster `speed` is how far it moves each time `A_Chase` runs `[DOOM p_enemy.c:672]`
(through `P_Move`, which adds `speed * xspeed[dir]` `[DOOM p_enemy.c:290-291]`), and
`A_Chase` runs once per run state. The Zombieman's speed is 8 and its run states last 4
tics, so it moves 8 units every 4 tics: 2 units per tic. kDOOM moves monsters a little
every tick, so its `speed` column is per tick: the Zombieman has 2.

The conversion is Doom speed divided by the tics of the run frame:

| Monster | Doom speed | Run tics | Per tick | kDOOM `speed` |
|---------|-----------|----------|----------|---------------|
| Zombieman | 8 | 4 `[DOOM info.c:312]` | 2 | 2 |
| Demon | 10 | 2 `[DOOM info.c:613]` | 5 | 5 |
| Cacodemon | 8 | 3 `[DOOM info.c:639]` | 2.67 | 2.7 |
| Cyberdemon | 16 | 3 `[DOOM info.c:812]` | 5.33 | 5.3 |
| Arch-vile | 15 | 2 `[DOOM info.c:379]` | 7.5 | 7.5 |
| Imp | 8 | 3 `[DOOM info.c:580]` | 2.67 | 2 |

For the Imp, the Shotgun Guy, the Chaingunner and the SS, whose run frames last 3 tics,
kDOOM uses 2 instead of 2.67, so they walk a little slower than in Doom. Projectile
speeds are already per tic in Doom (`10*FRACUNIT` for the Imp's fireball
`[DOOM info.c:1930]`), so kDOOM copies them unchanged.

### Damage: damage times a die

Doom's attacks roll damage with `P_Random`, which returns 0 to 255 `[DOOM m_random.c:57-61]`.
The Zombieman's pistol: `damage = ((P_Random()%5)+1)*3;` `[DOOM p_enemy.c:817]`, so 3,
6, 9, 12 or 15. The Imp's claw: `(P_Random()%8+1)*3` `[DOOM p_enemy.c:924]`. The
Demon's bite: `((P_Random()%10)+1)*4` `[DOOM p_enemy.c:945]`. A missile that hits:
`((P_Random()%8)+1)*tmthing->info->damage` `[DOOM p_map.c:323]`.

All of these have the shape *damage times (1 to dice)*. kDOOM stores the two numbers
in the columns `damage` and `dice`: the Zombieman has 3 and 5, the Imp 3 and 8, the
Demon 4 and 10, and every projectile has dice 8 and Doom's `damage` value. A third
column, `shots`, says how many bullets one attack fires: 1 for the Zombieman, 3 for
the Shotgun Guy, whose `A_SPosAttack` loops three times `[DOOM p_enemy.c:837-842]`.

### Sounds

Doom names sounds by an enum such as `sfx_posit1` `[DOOM sounds.h:215]` and finds the
lump by adding the prefix `ds`: `sprintf(name, "ds%s", sfxname)` `[DOOM i_sound.c:201]`.
kDOOM stores the name without the prefix as a string, such as `"POSIT1"`, and the sound
module (Chapter 25) adds `DS` to find the lump `DSPOSIT1`. Four sounds per type: sight
(when it wakes up), attack, pain, death. Doom picks one of three Zombieman sight sounds
at random `[DOOM p_enemy.c:637-641]`; kDOOM always plays the one in the row. Doom's
`activesound` (the grunts monsters make while walking) is not used.

### Drops

When a Zombieman dies Doom spawns a clip, when a Shotgun Guy dies a shotgun, when a
Chaingunner dies a chaingun, chosen by a `switch` in `P_KillMobj`
`[DOOM p_inter.c:737-756]`. kDOOM puts the item's DoomEd number in a `drop` column:
2007 (clip), 2001 (shotgun), 2002 (chaingun). Doom's switch also gives a clip to the
SS (`case MT_WOLFSS:` `[DOOM p_inter.c:739]`); kDOOM's SS row has drop 0, so it drops
nothing.

## Flags as bits

A flag is a power of two: 1, 2, 4, 8, 16... In binary each one has a single `1` bit
(Preamble 2): 1 is `0000000001`, 2 is `0000000010`, 512 is `1000000000`. An `int`
holds up to 31 such independent switches. Three operators handle them (Preamble 6):

- `a | b` (bitwise OR) combines flags: `MF_SOLID | MF_SHOOTABLE` is `1 | 2 = 3`
  `[C11 6.5.12]`.
- `flags & MF_SOLID` (bitwise AND) tests one: non-zero if the bit is set
  `[C11 6.5.10]`. `3 & 1` is 1 (set), `3 & 4` is 0 (not set).
- `flags &= ~MF_SOLID` clears one: `~` flips every bit `[C11 6.5.3.3]`, so `~1` has
  every bit set except bit 0, and AND keeps every other flag.

kDOOM's ten flags and their Doom counterparts:

| kDOOM | Value | Doom | Doom value |
|-------|-------|------|-----------|
| `MF_SOLID` | 1 | `MF_SOLID` | 2 `[DOOM p_mobj.h:122]` |
| `MF_SHOOTABLE` | 2 | `MF_SHOOTABLE` | 4 `[DOOM p_mobj.h:124]` |
| `MF_SPECIAL` | 4 | `MF_SPECIAL` | 1 `[DOOM p_mobj.h:120]` |
| `MF_MISSILE` | 8 | `MF_MISSILE` | 0x10000 `[DOOM p_mobj.h:161]` |
| `MF_COUNTKILL` | 16 | `MF_COUNTKILL` | 0x400000 `[DOOM p_mobj.h:181]` |
| `MF_FLOAT` | 32 | `MF_FLOAT` (+ `MF_NOGRAVITY`) | 0x4000 `[DOOM p_mobj.h:155]` (512 `[DOOM p_mobj.h:142]`) |
| `MF_HANG` | 64 | `MF_SPAWNCEILING` (+ `MF_NOGRAVITY`) | 256 `[DOOM p_mobj.h:138]` |
| `MF_EXPLODE` | 128 | none: the action `A_Explode` in a death state | `[DOOM p_enemy.c:1598-1601]` |
| `MF_REFIRE` | 256 | none: the actions `A_CPosRefire`, `A_SpidRefire` | `[DOOM p_enemy.c:865]`, `[DOOM p_enemy.c:882]` |
| `MF_SHADOW` | 512 | `MF_SHADOW` | 0x40000 `[DOOM p_mobj.h:167]` |

The numbers differ from Doom's, because kDOOM never reads Doom's flags from a file;
only the meaning matters. Two kDOOM flags replace code: `MF_EXPLODE` replaces putting
`A_Explode` into a state (the barrel's `S_BEXP4` `[DOOM info.c:947]`, the rocket's
`S_EXPLODE1` `[DOOM info.c:263]`), and `MF_REFIRE` replaces the "keep firing while you
can see the target" states.

Doom flags kDOOM does without include `MF_NOBLOCKMAP`, `MF_DROPOFF`, `MF_PICKUP`,
`MF_NOBLOOD`, `MF_CORPSE`, `MF_COUNTITEM` (kDOOM has no item statistics) and
`MF_AMBUSH` (the "deaf" monster option; kDOOM's monsters only wake by sight anyway).

## Function-like macros

A table of 125 rows, each with 23 values, is hard to read. `info.c` shortens the
common kinds of row with **function-like macros**. A function-like macro has
parameters; when the preprocessor sees its name followed by parentheses, it replaces
the whole call with the macro's body, substituting each parameter with the text of the
matching argument `[C11 6.10.3]`. It is text replacement before compiling, not a
function call: no code runs.

For example, the call `ITEM(2011, "STIM", "A")` (the stimpack) is replaced by
`DEC(2011, "STIM", "A", 20, 16, MF_SPECIAL)`, which is replaced again (macros are
rescanned for more macros `[C11 6.10.3.4]`) by:

```c
{2011, "STIM", NULL, {"A", NULL, NULL, NULL, NULL}, 0, 0, 20, 16, 0, MF_SPECIAL, 0, 0, 0, 0, 0,
 {NULL, NULL, NULL, NULL}, 0}
```

which is an ordinary brace initializer for one `info_t` (and `MF_SPECIAL` becomes `4`).
You can see the expansion yourself with `gcc -E src/info.c` (Exercise 1).

## The code

**src/info.h lines 1-36**
```c
/**
 * @file info.h
 * @brief Header for thing, monster and projectile definitions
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

#ifndef INFO_H
#define INFO_H

#ifdef __cplusplus
extern "C" {
#endif

```

**src/info.h lines 37-57**
```c
// Blocks movement.
#define MF_SOLID 1
// Can be damaged.
#define MF_SHOOTABLE 2
// Can be picked up.
#define MF_SPECIAL 4
// Flying projectile.
#define MF_MISSILE 8
// Counts as a monster.
#define MF_COUNTKILL 16
// Flies (no gravity, moves toward the target's height).
#define MF_FLOAT 32
// Spawns hanging from the ceiling.
#define MF_HANG 64
// Deals radius damage when it dies.
#define MF_EXPLODE 128
// Keeps attacking while the target is visible.
#define MF_REFIRE 256
// Partially invisible: drawn as fuzz, makes attackers miss.
#define MF_SHADOW 512

```

**src/info.h lines 58-90**
```c
/**
 * @brief Animation sequences, each a string of frame letters
 *
 * A lowercase letter is drawn full bright; in an attack sequence it also
 * marks the frame that fires (when none is lowercase the last frame fires).
 * A trailing '-' removes the object when the sequence ends.
 */
enum { SEQ_SPAWN, SEQ_CHASE, SEQ_ATTACK, SEQ_PAIN, SEQ_DEATH, NUM_SEQ };

/**
 * @brief Attack kinds
 */
enum { ATK_NONE, ATK_HITSCAN, ATK_MISSILE, ATK_MELEE, ATK_BOTH, ATK_SPAWN };

/**
 * @brief Static definition of a thing type
 */
typedef struct {
  int type;                 // DoomEd number, negative for internal types.
  const char *spr, *dspr;   // Sprite, and death sprite (NULL = same).
  const char *seq[NUM_SEQ]; // Frame letters per sequence.
  int health;               // Starting health.
  float speed;              // Units per tick.
  float radius, height;     // Collision size.
  int pain;                 // Pain chance out of 256.
  int flags;                // MF_* flags.
  int attack;               // ATK_* kind.
  int damage, dice, shots;  // Damage = damage * (1..dice), per shot.
  int missile;              // Projectile type for ATK_MISSILE / ATK_BOTH.
  const char *snd[4];       // Sight, attack, pain, death sounds.
  int drop;                 // Item type dropped on death, 0 for none.
} info_t;

```

**src/info.h lines 91-110**
```c
// Internal type numbers for effects and projectiles.
enum {
  T_PUFF = -1, T_BLOOD = -2, T_TFOG = -3, T_BAL1 = -4, T_BAL2 = -5,
  T_BAL7 = -6, T_ROCKET = -7, T_PLASMA = -8, T_BFG = -9, T_APLS = -10,
  T_MANF = -11, T_FATB = -12, T_PLAYER = 1, T_SKULL = 3006
};

/**
 * @brief Look up the definition of a thing type
 *
 * @param type DoomEd number or internal T_* type
 * @return definition or NULL if the type is unknown
 */
const info_t *info_find(int type);

#ifdef __cplusplus
}
#endif

#endif // INFO_H
```

**src/info.c lines 1-32**
```c
/**
 * @file info.c
 * @brief Thing, monster and projectile definitions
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

#include "info.h"
#include <stddef.h>

```

**src/info.c lines 33-55**
```c
// Monster flags.
#define MON_F (MF_SOLID | MF_SHOOTABLE | MF_COUNTKILL)
// Monster: type, sprite, 5 sequences, health, speed, radius, height, pain,
// extra flags, attack, damage, dice, shots, missile, 4 sounds, drop.
#define MON(t, s, a, b, c, d, e, hp, sp, r, h, pn, fl, at, dm, dc, sh, ms, s1, \
            s2, s3, s4, dr)                                                     \
  {t, s, NULL, {a, b, c, d, e}, hp, sp, r, h, pn, MON_F | (fl), at, dm, dc,    \
   sh, ms, {s1, s2, s3, s4}, dr}
// Projectile: type, sprite, death sprite, flight, death, speed, damage,
// extra flags, fire sound, explode sound.
#define PRJ(t, s, ds, a, e, sp, dm, fl, s1, s4)                                 \
  {t, s, ds, {a, NULL, NULL, NULL, e}, 1, sp, 6, 8, 0, MF_MISSILE | (fl), 0, dm, \
   8, 1, 0, {s1, NULL, NULL, s4}, 0}
// Decoration or item: type, sprite, frames, radius, height, flags.
#define DEC(t, s, a, r, h, fl)                                                  \
  {t, s, NULL, {a, NULL, NULL, NULL, NULL}, 0, 0, r, h, 0, fl, 0, 0, 0, 0, 0,   \
   {NULL, NULL, NULL, NULL}, 0}
// Pickup item: type, sprite, frames.
#define ITEM(t, s, a) DEC(t, s, a, 20, 16, MF_SPECIAL)
// Solid decoration: type, sprite, frames.
#define SOLID(t, s, a) DEC(t, s, a, 16, 16, MF_SOLID)

// Every known thing type.
```

**src/info.c lines 56-128**
```c
static const info_t infos[] = {
    {T_PLAYER, "PLAY", NULL, {"A", "ABCD", "Ef", "G", "HIJKLMN"}, 100, 0, 16,
     56, 255, MF_SOLID | MF_SHOOTABLE, 0, 0, 0, 0, 0,
     {NULL, NULL, "PLPAIN", "PLDETH"}, 0},
    MON(3004, "POSS", "AB", "ABCD", "EfE", "G", "HIJKL", 20, 2, 20, 56, 200, 0,
        ATK_HITSCAN, 3, 5, 1, 0, "POSIT1", "PISTOL", "POPAIN", "PODTH1", 2007),
    MON(9, "SPOS", "AB", "ABCD", "EfE", "G", "HIJKL", 30, 2, 20, 56, 170, 0,
        ATK_HITSCAN, 3, 5, 3, 0, "POSIT2", "SHOTGN", "POPAIN", "PODTH2", 2001),
    MON(65, "CPOS", "AB", "ABCD", "Ef", "G", "HIJKLMN", 70, 2, 20, 56, 170,
        MF_REFIRE, ATK_HITSCAN, 3, 5, 1, 0, "POSIT2", "SHOTGN", "POPAIN",
        "PODTH2", 2002),
    MON(84, "SSWV", "AB", "ABCD", "EFg", "H", "IJKLM", 50, 2, 20, 56, 170,
        MF_REFIRE, ATK_HITSCAN, 3, 5, 1, 0, "SSSIT", "SHOTGN", "POPAIN",
        "SSDTH", 0),
    MON(3001, "TROO", "AB", "ABCD", "EFG", "H", "IJKLM", 60, 2, 20, 56, 200, 0,
        ATK_BOTH, 3, 8, 1, T_BAL1, "BGSIT1", "CLAW", "POPAIN", "BGDTH1", 0),
    MON(3002, "SARG", "AB", "ABCD", "EFG", "H", "IJKLMN", 150, 5, 30, 56, 180,
        0, ATK_MELEE, 4, 10, 1, 0, "SGTSIT", "SGTATK", "DMPAIN", "SGTDTH", 0),
    MON(58, "SARG", "AB", "ABCD", "EFG", "H", "IJKLMN", 150, 5, 30, 56, 180,
        MF_SHADOW, ATK_MELEE, 4, 10, 1, 0, "SGTSIT", "SGTATK", "DMPAIN", "SGTDTH", 0),
    MON(T_SKULL, "SKUL", "ab", "ab", "cd", "e", "fghijk-", 100, 4, 16, 56, 256,
        MF_FLOAT, ATK_MELEE, 3, 8, 1, 0, NULL, "SKLATK", "DMPAIN", "FIRXPL",
        0),
    MON(3005, "HEAD", "A", "A", "BCd", "EF", "GHIJKL", 400, 2.7f, 31, 56, 128,
        MF_FLOAT, ATK_BOTH, 10, 6, 1, T_BAL2, "CACSIT", NULL, "DMPAIN",
        "CACDTH", 0),
    MON(3003, "BOSS", "AB", "ABCD", "EFG", "H", "IJKLMNO", 1000, 2.7f, 24, 64,
        50, 0, ATK_BOTH, 10, 8, 1, T_BAL7, "BRSSIT", "CLAW", "DMPAIN",
        "BRSDTH", 0),
    MON(69, "BOS2", "AB", "ABCD", "EFG", "H", "IJKLMNO", 500, 2.7f, 24, 64, 50,
        0, ATK_BOTH, 10, 8, 1, T_BAL7, "KNTSIT", "CLAW", "DMPAIN", "KNTDTH",
        0),
    MON(16, "CYBR", "AB", "ABCD", "EfEfEf", "G", "HIJKLMNOP", 4000, 5.3f, 40,
        110, 20, 0, ATK_MISSILE, 0, 0, 1, T_ROCKET, "CYBSIT", NULL, "DMPAIN",
        "CYBDTH", 0),
    MON(7, "SPID", "AB", "ABCDEF", "Agh", "I", "JKLMNOPQRS", 3000, 4, 128, 100,
        40, MF_REFIRE, ATK_HITSCAN, 3, 5, 3, 0, "SPISIT", "SHOTGN", "DMPAIN",
        "SPIDTH", 0),
    MON(68, "BSPI", "AB", "ABCDEF", "Ag", "I", "JKLMNOP", 500, 4, 64, 64, 128,
        MF_REFIRE, ATK_MISSILE, 0, 0, 1, T_APLS, "BSPSIT", NULL, "DMPAIN",
        "BSPDTH", 0),
    MON(71, "PAIN", "A", "ABC", "DEf", "G", "hijklm-", 400, 2.7f, 31, 56, 128,
        MF_FLOAT, ATK_SPAWN, 0, 0, 1, 0, "PESIT", NULL, "PEPAIN", "PEDTH", 0),
    MON(66, "SKEL", "AB", "ABCDEF", "JK", "L", "LMNOP", 300, 5, 20, 56, 100, 0,
        ATK_BOTH, 6, 10, 1, T_FATB, "SKESIT", "SKESWG", "POPAIN", "SKEDTH", 0),
    MON(67, "FATT", "AB", "ABCDEF", "GhIGhIGh", "J", "KLMNOPQRST", 600, 2, 48,
        64, 80, 0, ATK_MISSILE, 0, 0, 1, T_MANF, "MANSIT", "MANATK", "MNPAIN",
        "MANDTH", 0),
    MON(64, "VILE", "AB", "ABCDEF", "GHIJKLMNOp", "Q", "QRSTUVWXY", 700, 7.5f,
        20, 56, 10, 0, ATK_HITSCAN, 20, 1, 1, 0, "VILSIT", "VILATK", "VIPAIN",
        "VILDTH", 0),
    MON(72, "KEEN", "A", "A", "A", "M", "CDEFGHIJKL", 100, 0, 16, 72, 256,
        MF_HANG, ATK_NONE, 0, 0, 0, 0, NULL, NULL, "KEENPN", "KEENDT", 0),
    MON(88, "BBRN", "A", "A", "A", "B", "B", 250, 0, 16, 16, 255, 0, ATK_NONE,
        0, 0, 0, 0, NULL, NULL, "BOSPN", "BOSDTH", 0),
    PRJ(T_BAL1, "BAL1", NULL, "ab", "cde-", 10, 3, 0, "FIRSHT", "FIRXPL"),
    PRJ(T_BAL2, "BAL2", NULL, "ab", "cde-", 10, 5, 0, "FIRSHT", "FIRXPL"),
    PRJ(T_BAL7, "BAL7", NULL, "ab", "cde-", 15, 8, 0, "FIRSHT", "FIRXPL"),
    PRJ(T_ROCKET, "MISL", NULL, "a", "bcd-", 20, 20, MF_EXPLODE, "RLAUNC",
        "BAREXP"),
    PRJ(T_PLASMA, "PLSS", "PLSE", "ab", "abcde-", 25, 5, 0, "PLASMA",
        "FIRXPL"),
    PRJ(T_BFG, "BFS1", "BFE1", "ab", "abcdef-", 25, 100, MF_EXPLODE, "BFG",
        "RXPLOD"),
    PRJ(T_APLS, "APLS", "APBX", "ab", "abcde-", 25, 5, 0, "PLASMA", "FIRXPL"),
    PRJ(T_MANF, "MANF", "MISL", "ab", "bcd-", 20, 8, 0, "FIRSHT", "FIRXPL"),
    PRJ(T_FATB, "FATB", "FBXP", "ab", "abc-", 10, 10, 0, "SKEATK", "BAREXP"),
    DEC(T_PUFF, "PUFF", "abCD-", 1, 1, 0),
    DEC(T_BLOOD, "BLUD", "CBA-", 1, 1, 0),
    DEC(T_TFOG, "TFOG", "abcdefghij-", 1, 1, 0),
    {2035, "BAR1", "BEXP", {"AB", NULL, NULL, NULL, "abcde-"}, 20, 0, 10, 42,
     0, MF_SOLID | MF_SHOOTABLE | MF_EXPLODE, 0, 0, 0, 0, 0,
     {NULL, NULL, NULL, "BAREXP"}, 0},
```

**src/info.c lines 129-175**
```c
    ITEM(2001, "SHOT", "A"), ITEM(82, "SGN2", "A"), ITEM(2002, "MGUN", "A"),
    ITEM(2003, "LAUN", "A"), ITEM(2004, "PLAS", "A"), ITEM(2005, "CSAW", "A"),
    ITEM(2006, "BFUG", "A"), ITEM(2007, "CLIP", "A"), ITEM(2048, "AMMO", "A"),
    ITEM(2008, "SHEL", "A"), ITEM(2049, "SBOX", "A"), ITEM(2010, "ROCK", "A"),
    ITEM(2046, "BROK", "A"), ITEM(2047, "CELL", "A"), ITEM(17, "CELP", "A"),
    ITEM(8, "BPAK", "A"), ITEM(2011, "STIM", "A"), ITEM(2012, "MEDI", "A"),
    ITEM(2014, "BON1", "ABCDCB"), ITEM(2015, "BON2", "ABCDCB"),
    ITEM(2018, "ARM1", "Ab"), ITEM(2019, "ARM2", "Ab"),
    ITEM(83, "MEGA", "abcd"), ITEM(2013, "SOUL", "abcdcb"),
    ITEM(2022, "PINV", "abcd"), ITEM(2023, "PSTR", "a"),
    ITEM(2024, "PINS", "abcd"), ITEM(2025, "SUIT", "a"),
    ITEM(2026, "PMAP", "abcdcb"), ITEM(2045, "PVIS", "Ab"),
    ITEM(5, "BKEY", "Ab"), ITEM(6, "YKEY", "Ab"), ITEM(13, "RKEY", "Ab"),
    ITEM(38, "RSKU", "Ab"), ITEM(39, "YSKU", "Ab"), ITEM(40, "BSKU", "Ab"),
    SOLID(70, "FCAN", "abc"), SOLID(48, "ELEC", "A"), SOLID(30, "COL1", "A"),
    SOLID(31, "COL2", "A"), SOLID(32, "COL3", "A"), SOLID(33, "COL4", "A"),
    SOLID(36, "COL5", "AB"), SOLID(37, "COL6", "A"), SOLID(47, "SMIT", "A"),
    SOLID(43, "TRE1", "A"), DEC(54, "TRE2", "A", 32, 16, MF_SOLID),
    SOLID(2028, "COLU", "a"), SOLID(35, "CBRA", "a"),
    SOLID(44, "TBLU", "abcd"), SOLID(45, "TGRN", "abcd"),
    SOLID(46, "TRED", "abcd"), SOLID(55, "SMBT", "abcd"),
    SOLID(56, "SMGT", "abcd"), SOLID(57, "SMRT", "abcd"),
    SOLID(85, "TLMP", "abcd"), SOLID(86, "TLP2", "abcd"),
    SOLID(41, "CEYE", "abcb"), SOLID(42, "FSKU", "abc"),
    SOLID(25, "POL1", "A"), SOLID(26, "POL6", "AB"), SOLID(27, "POL4", "A"),
    SOLID(28, "POL2", "A"), SOLID(29, "POL3", "ab"), DEC(34, "CAND", "a", 20,
    16, 0), DEC(24, "POL5", "A", 20, 16, 0), DEC(10, "PLAY", "W", 20, 16, 0),
    DEC(12, "PLAY", "W", 20, 16, 0), DEC(15, "PLAY", "N", 20, 16, 0),
    DEC(18, "POSS", "L", 20, 16, 0), DEC(19, "SPOS", "L", 20, 16, 0),
    DEC(20, "TROO", "M", 20, 16, 0), DEC(21, "SARG", "N", 20, 16, 0),
    DEC(22, "HEAD", "L", 20, 16, 0), DEC(23, "SKUL", "K", 20, 16, 0),
    DEC(49, "GOR1", "ABCB", 16, 68, MF_SOLID | MF_HANG),
    DEC(50, "GOR2", "A", 16, 84, MF_SOLID | MF_HANG),
    DEC(51, "GOR3", "A", 16, 84, MF_SOLID | MF_HANG),
    DEC(52, "GOR4", "A", 16, 68, MF_SOLID | MF_HANG),
    DEC(53, "GOR5", "A", 16, 52, MF_SOLID | MF_HANG),
    DEC(59, "GOR2", "A", 20, 84, MF_HANG), DEC(60, "GOR4", "A", 20, 68, MF_HANG),
    DEC(61, "GOR3", "A", 20, 52, MF_HANG), DEC(62, "GOR5", "A", 20, 52, MF_HANG),
    DEC(63, "GOR1", "ABCB", 20, 68, MF_HANG),
    DEC(73, "HDB1", "A", 16, 88, MF_SOLID | MF_HANG),
    DEC(74, "HDB2", "A", 16, 88, MF_SOLID | MF_HANG),
    DEC(75, "HDB3", "A", 16, 64, MF_SOLID | MF_HANG),
    DEC(76, "HDB4", "A", 16, 64, MF_SOLID | MF_HANG),
    DEC(77, "HDB5", "A", 16, 64, MF_SOLID | MF_HANG),
    DEC(78, "HDB6", "A", 16, 64, MF_SOLID | MF_HANG),
};

```

**src/info.c lines 176-181**
```c
const info_t *info_find(int type) {
  for (size_t i = 0; i < sizeof(infos) / sizeof(infos[0]); ++i)
    if (infos[i].type == type)
      return &infos[i];
  return NULL;
}
```

## Line by line: info.h

### The file comment and license (lines 1-29)

```c
/**
 * @file info.h
 * @brief Header for thing, monster and projectile definitions
```

A Doxygen comment (Preamble 23): to the compiler it is a comment from `/*` to `*/`
`[C11 6.4.9]`. `@file` names the file and `@brief` summarises it: the header for thing,
monster and projectile definitions.

```c
 * @author Kevin Thomas
 * @date 2026
 *
```

The author and the year, then an empty comment line.

```c
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

The MIT License heading and copyright line, identical in every kDOOM file.

```c
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
```

The permission: anyone may use, copy, change and sell the software, under the condition
that follows.

```c
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
```

The condition: keep this notice in every copy.

```c
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
```

No warranty: the software is provided "AS IS".

```c
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

```

No liability for the authors. ` */` ends the comment; line 29 is blank.

### Guards (lines 30-36)

```c
#ifndef INFO_H
#define INFO_H
```

The include guard `[C11 6.10.1]`: the first inclusion defines `INFO_H`, any later
inclusion in the same `.c` file skips everything to the `#endif` on line 110. It
matters here, because `info.h` is included both directly and through `mobj.h`.

```c

#ifdef __cplusplus
extern "C" {
#endif
```

A blank line and the opening half of the C++ guard. A C compiler never defines
`__cplusplus` `[C11 6.10.8]`, so line 34 is skipped in kDOOM; a C++ compiler would see
`extern "C" {`. `info.h` includes no other header: everything it needs (`int`,
`float`, `char`, pointers) is built into C.

Line 36 is blank.

### The flags (lines 37-57)

Each flag is a `//` comment followed by an object-like macro `[C11 6.10.3]` whose value
is one bit.

```c
// Blocks movement.
#define MF_SOLID 1
```

`MF_SOLID` (bit 0, value 1): the thing blocks movement. Monsters, the player,
barrels, columns, trees. A solid thing stops others from walking into it (`thing_blocks`,
Chapter 13). When a monster dies, `kill` clears this bit so the corpse can be walked
over (Chapter 14).

```c
// Can be damaged.
#define MF_SHOOTABLE 2
```

`MF_SHOOTABLE` (bit 1, 2): bullets, projectiles and explosions can damage it. Monsters,
the player and barrels. A thing without it ignores `mobj_damage` (Chapter 14).

```c
// Can be picked up.
#define MF_SPECIAL 4
```

`MF_SPECIAL` (bit 2, 4): the player picks it up by touching it. Every weapon, ammo,
health, armor, power-up and key. `player.c` scans for objects with this flag
`[kDOOM src/player.c:312]` (Chapter 19).

```c
// Flying projectile.
#define MF_MISSILE 8
```

`MF_MISSILE` (bit 3, 8): a flying projectile. It moves by its momentum every tick,
explodes on contact (Chapter 14), passes over `ML_BLOCKING` lines (Chapter 13) and is
never hit by bullets because it is not shootable.

```c
// Counts as a monster.
#define MF_COUNTKILL 16
```

`MF_COUNTKILL` (bit 4, 16): this is a monster. In Doom it only counts kills for the
intermission screen. In kDOOM it means much more: things with this flag run the monster
AI (`think`, Chapter 12), are left out by `-nomonsters` `[kDOOM src/game.c:56]`, are
stopped by monster-blocking lines (Chapter 13), and trigger boss-death checks
(Chapter 14).

```c
// Flies (no gravity, moves toward the target's height).
#define MF_FLOAT 32
```

`MF_FLOAT` (bit 5, 32): a flying monster (Cacodemon, Lost Soul, Pain Elemental). No
gravity; each tick it drifts toward the height of its target (`float_toward`,
Chapter 15). It replaces Doom's pair `MF_FLOAT | MF_NOGRAVITY`.

```c
// Spawns hanging from the ceiling.
#define MF_HANG 64
```

`MF_HANG` (bit 6, 64): spawn with the top touching the ceiling: the hanging bodies, and
Commander Keen. Doom's name is `MF_SPAWNCEILING`.

```c
// Deals radius damage when it dies.
#define MF_EXPLODE 128
```

`MF_EXPLODE` (bit 7, 128): when this thing starts its death sequence, it damages
everything within 128 units (`radius_damage`, Chapter 14). Barrels, rockets, BFG balls.

```c
// Keeps attacking while the target is visible.
#define MF_REFIRE 256
```

`MF_REFIRE` (bit 8, 256): when its attack sequence ends, it may play it again at once if
the target is still alive and visible. The Chaingunner, SS, Spider Mastermind and
Arachnotron fire in bursts this way (`refire`, Chapter 12).

```c
// Partially invisible: drawn as fuzz, makes attackers miss.
#define MF_SHADOW 512
```

`MF_SHADOW` (bit 9, 512): partly invisible. The renderer draws it with the fuzz effect
(Chapter 27) and anyone attacking it gets a wider random error in aim (`attack`,
Chapter 15). The Spectre (type 58) has it from the table; the player gets it from the
invisibility power-up `[kDOOM src/player.c:611-612]`.

Line 57 is blank.

### The sequences (lines 58-66)

```c
/**
 * @brief Animation sequences, each a string of frame letters
```

The documentation of the enum that follows: "animation sequences, each a string of
frame letters".

```c
 *
 * A lowercase letter is drawn full bright; in an attack sequence it also
 * marks the frame that fires (when none is lowercase the last frame fires).
```

The first two rules of the string format. "A lowercase letter is drawn full bright" is
the replacement for Doom's `FF_FULLBRIGHT` bit. "In an attack sequence it also marks the
frame that fires (when none is lowercase the last frame fires)" is the replacement for
the attack action function in Doom's states.

```c
 * A trailing '-' removes the object when the sequence ends.
 */
```

The third rule: a trailing `-` removes the object (Doom's `S_NULL`). Then the comment
closes.

```c
enum { SEQ_SPAWN, SEQ_CHASE, SEQ_ATTACK, SEQ_PAIN, SEQ_DEATH, NUM_SEQ };
```

An *enumeration* declares named integer constants `[C11 6.7.2.2]`. Without `=` signs
the first is 0 and each next one is one more: `SEQ_SPAWN` 0, `SEQ_CHASE` 1,
`SEQ_ATTACK` 2, `SEQ_PAIN` 3, `SEQ_DEATH` 4, `NUM_SEQ` 5. The enum has no tag and no
typedef because only the constants are used, as array indexes into `info_t.seq` and as
values of `mobj_t.seq`. Putting a count (`NUM_SEQ`) last is a common C idiom: it is
always the number of entries before it, so `const char *seq[NUM_SEQ]` gets exactly
five elements.

What each sequence is for:

- `SEQ_SPAWN`: the state a thing starts in. For monsters it is "idle, waiting to see
  the player"; for items, decorations and effects it is their only animation; for
  projectiles it is the flight.
- `SEQ_CHASE`: a monster walking toward its target.
- `SEQ_ATTACK`: a monster attacking.
- `SEQ_PAIN`: a monster flinching after a hit.
- `SEQ_DEATH`: dying; for projectiles, exploding.

Line 66 is blank.

### The attack kinds (lines 67-71)

```c
/**
 * @brief Attack kinds
 */
```

The documentation for the attack enum.

```c
enum { ATK_NONE, ATK_HITSCAN, ATK_MISSILE, ATK_MELEE, ATK_BOTH, ATK_SPAWN };
```

Six constants, 0 to 5:

- `ATK_NONE` (0): never attacks (Commander Keen, the Icon of Sin's brain).
- `ATK_HITSCAN` (1): instant bullets (the zombies, the Spider Mastermind, and in kDOOM
  also the Arch-vile).
- `ATK_MISSILE` (2): launches the projectile named in the `missile` column (Cyberdemon,
  Arachnotron, Mancubus).
- `ATK_MELEE` (3): close-range bite or claw only (Demon, Spectre, Lost Soul).
- `ATK_BOTH` (4): melee when close, projectile otherwise (Imp, Cacodemon, Baron, Hell
  Knight, Revenant), as Doom's `A_TroopAttack` does `[DOOM p_enemy.c:913-932]`.
- `ATK_SPAWN` (5): spits out a Lost Soul (Pain Elemental).

Chapter 15 indexes a table of functions with these numbers, so their order matters.

Line 71 is blank.

### The info_t record (lines 72-89)

```c
/**
 * @brief Static definition of a thing type
 */
typedef struct {
```

The documentation, then `typedef struct {`: an anonymous structure that will be named
`info_t` on line 89 `[C11 6.7.2.1]` `[C11 6.7.8]`. It needs no tag because no field
points to another `info_t`.

```c
  int type;                 // DoomEd number, negative for internal types.
```

`type` is the number a map uses for this thing: its DoomEd number (3004 for the
Zombieman). Projectiles and effects never appear in maps, so kDOOM gives them negative
numbers that no map can contain (`T_PUFF` = -1 and so on, line 92). Doom's field
`doomednum` is -1 for all of those `[DOOM info.c:1916]` and identifies rows by their
position in the array instead (`MT_TROOPSHOT`); kDOOM searches by `type`, so each needs
a distinct number.

```c
  const char *spr, *dspr;   // Sprite, and death sprite (NULL = same).
```

Two `const char *` fields declared together. `spr` is the four-letter sprite name. A
string literal such as `"POSS"` is an array of characters with static storage, stored
once for the whole run `[C11 6.4.5]`, so the pointer stays valid forever. `dspr` is a
second sprite used only for the death sequence; `NULL` means "same as `spr`". Plasma
flies as `PLSS` and bursts as `PLSE`; the barrel stands as `BAR1` and explodes as
`BEXP`. Doom needs no such field because each state names its own sprite.

```c
  const char *seq[NUM_SEQ]; // Frame letters per sequence.
```

An array of five string pointers `[C11 6.7.6.2]`, one per `SEQ_*` value. `seq[SEQ_CHASE]`
is the chase string. A `NULL` entry means the type has no such sequence;
`mobj_set_seq` then does nothing (Chapter 12). An item has only `seq[SEQ_SPAWN]`; a
projectile has `seq[SEQ_SPAWN]` (flight) and `seq[SEQ_DEATH]` (explosion).

```c
  int health;               // Starting health.
```

Starting health, copied into each new object (`spawnhealth` in Doom).

```c
  float speed;              // Units per tick.
```

Speed in map units per tick, a `float` because some speeds have fractions (2.7, 5.3,
7.5). For monsters it is the walking speed; for projectiles the flight speed.

```c
  float radius, height;     // Collision size.
```

The collision size. A thing is a box: it extends `radius` units from its centre in x
and in y (so it is `2 * radius` wide), and `height` units up from its feet. Doom uses
the same box `[DOOM p_map.c:261-264]`.

```c
  int pain;                 // Pain chance out of 256.
```

Pain chance out of 256. When the thing is hurt but not killed, a random number 0-255 is
drawn; if it is below `pain`, the thing plays its pain sequence (Chapter 14). 200 means
200/256 = 78 percent. 256 means always. Doom's test is
`P_Random () < target->info->painchance` `[DOOM p_inter.c:894]`.

```c
  int flags;                // MF_* flags.
```

The `MF_*` flags, combined with `|`.

```c
  int attack;               // ATK_* kind.
```

The attack kind, one `ATK_*` value.

```c
  int damage, dice, shots;  // Damage = damage * (1..dice), per shot.
```

Three `int`s. One attack deals `damage * (1..dice)` per shot, and fires `shots` shots.
For projectiles `damage` is the impact damage multiplier and `dice` is 8 (Doom's
`(P_Random()%8)+1`).

```c
  int missile;              // Projectile type for ATK_MISSILE / ATK_BOTH.
```

The type number of the projectile launched by `ATK_MISSILE` and `ATK_BOTH`, such as
`T_BAL1` for the Imp. 0 for types that launch nothing.

```c
  const char *snd[4];       // Sight, attack, pain, death sounds.
```

Four sound names, by index: `snd[0]` sight, `snd[1]` attack, `snd[2]` pain, `snd[3]`
death. `NULL` means silent; `sound_play` accepts `NULL` (Chapter 25). Projectiles use
`snd[0]` as the firing sound and `snd[3]` as the explosion sound.

```c
  int drop;                 // Item type dropped on death, 0 for none.
} info_t;
```

`drop` is the DoomEd number of the item spawned on death, or 0. `} info_t;` ends the
structure and names it.

Line 90 is blank.

### The internal types (lines 91-96)

```c
// Internal type numbers for effects and projectiles.
enum {
```

A comment and an anonymous enum with explicit values `[C11 6.7.2.2]`. Each `= -1`,
`= -2` sets the value directly.

```c
  T_PUFF = -1, T_BLOOD = -2, T_TFOG = -3, T_BAL1 = -4, T_BAL2 = -5,
```

`T_PUFF` (-1): the bullet puff on walls. `T_BLOOD` (-2): blood on monsters. `T_TFOG`
(-3): the green teleport fog. `T_BAL1` (-4): the Imp's fireball. `T_BAL2` (-5): the
Cacodemon's ball.

```c
  T_BAL7 = -6, T_ROCKET = -7, T_PLASMA = -8, T_BFG = -9, T_APLS = -10,
```

`T_BAL7` (-6): the Baron and Hell Knight's green ball. `T_ROCKET` (-7): the rocket of
the player and the Cyberdemon. `T_PLASMA` (-8): the player's plasma. `T_BFG` (-9): the
BFG ball. `T_APLS` (-10): the Arachnotron's plasma.

```c
  T_MANF = -11, T_FATB = -12, T_PLAYER = 1, T_SKULL = 3006
};
```

`T_MANF` (-11): the Mancubus fireball. `T_FATB` (-12): the Revenant's missile (named
after its sprite `FATB`). Then two positive names for convenience: `T_PLAYER` = 1 is
the DoomEd number of the player 1 start (the player's own row uses it), and `T_SKULL` =
3006 is the Lost Soul, which `atk_spawn` needs by name (Chapter 15). `};` ends the enum.

Line 97 is blank.

### info_find (lines 98-104)

```c
/**
 * @brief Look up the definition of a thing type
 *
 * @param type DoomEd number or internal T_* type
 * @return definition or NULL if the type is unknown
 */
```

The documentation of the only function in this module: given a DoomEd number or a
`T_*` value, return its row, or `NULL` if no row has that type.

```c
const info_t *info_find(int type);
```

The prototype `[C11 6.7.6.3]`. It returns `const info_t *`: callers may read the row
but not change it.

Line 105 is blank.

### Closing guards (lines 106-110)

```c
#ifdef __cplusplus
}
#endif

```

The end of the C++ block (skipped by C) and a blank line.

```c
#endif // INFO_H
```

The `#endif` of the include guard opened on line 30.

## Line by line: info.c

### Header and includes (lines 1-32)

```c
/**
 * @file info.c
 * @brief Thing, monster and projectile definitions
```

The Doxygen file comment: this file holds the definitions themselves.

```c
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

Author, date and the license heading, as in every file.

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
```

The MIT permission grant and its condition.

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

The disclaimer, the end of the comment, and blank line 29.

```c
#include "info.h"
#include <stddef.h>

```

`#include "info.h"` brings in the flags, enums and `info_t` `[C11 6.10.2]`. A `.c` file
always includes its own header first, so the compiler checks that the definition of
`info_find` matches its prototype. `#include <stddef.h>` gives `NULL` and `size_t`
`[C11 7.19]`, both used below. Line 32 is blank.

### The macros (lines 33-55)

```c
// Monster flags.
#define MON_F (MF_SOLID | MF_SHOOTABLE | MF_COUNTKILL)
```

`MON_F` is the set of flags every monster has: solid, shootable, a monster. Its value
is `1 | 2 | 16 = 19`. The outer parentheses keep the value together when it is pasted
into a larger expression.

```c
// Monster: type, sprite, 5 sequences, health, speed, radius, height, pain,
// extra flags, attack, damage, dice, shots, missile, 4 sounds, drop.
```

The comment lists the 23 parameters of `MON` in order. It is the key to reading every
monster row.

```c
#define MON(t, s, a, b, c, d, e, hp, sp, r, h, pn, fl, at, dm, dc, sh, ms, s1, \
            s2, s3, s4, dr)                                                     \
```

`#define MON(t, s, a, ...)` with a `(` right after the name (no space) defines a
function-like macro `[C11 6.10.3]`. The parameters are `t` type, `s` sprite, `a` to `e`
the five sequences, `hp` health, `sp` speed, `r` radius, `h` height, `pn` pain chance,
`fl` extra flags, `at` attack, `dm` damage, `dc` dice, `sh` shots, `ms` missile, `s1`
to `s4` the sounds, `dr` drop. A macro definition must be one logical line; the `\` at
the end of each physical line joins it with the next before the preprocessor reads it
(line splicing, `[C11 5.1.1.2]`). The many spaces before the `\` only line the
backslashes up.

```c
  {t, s, NULL, {a, b, c, d, e}, hp, sp, r, h, pn, MON_F | (fl), at, dm, dc,    \
   sh, ms, {s1, s2, s3, s4}, dr}
```

The replacement: a brace initializer for one `info_t`, in field order. `NULL` fills
`dspr` (monsters never change sprite when dying); `{a, b, c, d, e}` fills `seq`;
`MON_F | (fl)` adds the row's extra flags to the monster flags. The parentheses around
`fl` matter when an argument is itself an expression: `MON_F | (A | B)` is safe in every
case. `{s1, s2, s3, s4}` fills `snd`.

```c
// Projectile: type, sprite, death sprite, flight, death, speed, damage,
// extra flags, fire sound, explode sound.
```

The parameters of `PRJ`, the projectile macro: type, sprite, death sprite, flight
frames, death frames, speed, damage, extra flags, firing sound, explosion sound.

```c
#define PRJ(t, s, ds, a, e, sp, dm, fl, s1, s4)                                 \
  {t, s, ds, {a, NULL, NULL, NULL, e}, 1, sp, 6, 8, 0, MF_MISSILE | (fl), 0, dm, \
   8, 1, 0, {s1, NULL, NULL, s4}, 0}
```

The replacement fixes the columns that are the same for all projectiles. `{a, NULL,
NULL, NULL, e}` puts flight in `SEQ_SPAWN` and the explosion in `SEQ_DEATH`. Health 1
(any value above 0; nothing shoots projectiles). `sp` speed. Radius 6 and height 8,
Doom's size for the Imp's fireball `[DOOM info.c:1931-1932]`; kDOOM uses it for all
projectiles (Doom's rocket is radius 11 and the BFG ball 13, so this is a small
simplification). Pain 0. `MF_MISSILE | (fl)`. Attack 0. `dm` damage, dice 8, shots 1,
missile 0. `{s1, NULL, NULL, s4}`: fire sound in the sight slot, explosion in the death
slot. Drop 0.

```c
// Decoration or item: type, sprite, frames, radius, height, flags.
#define DEC(t, s, a, r, h, fl)                                                  \
  {t, s, NULL, {a, NULL, NULL, NULL, NULL}, 0, 0, r, h, 0, fl, 0, 0, 0, 0, 0,   \
   {NULL, NULL, NULL, NULL}, 0}
```

`DEC`, for decorations, items and effects: type, sprite, frames, radius, height, flags.
Everything else is 0 or `NULL`: health 0, speed 0, no pain, no attack, no sounds, only a
spawn sequence. Health 0 is safe because these things are not `MF_SHOOTABLE`, so nothing
ever damages them.

```c
// Pickup item: type, sprite, frames.
#define ITEM(t, s, a) DEC(t, s, a, 20, 16, MF_SPECIAL)
```

`ITEM` is a `DEC` with Doom's standard pickup size, radius 20 and height 16 (the same as
`MT_MISC2` `[DOOM info.c:2295-2296]`), and the flag `MF_SPECIAL`. A macro may expand to
another macro; the result is rescanned `[C11 6.10.3.4]`.

```c
// Solid decoration: type, sprite, frames.
#define SOLID(t, s, a) DEC(t, s, a, 16, 16, MF_SOLID)
```

`SOLID` is a `DEC` with radius 16, height 16 and `MF_SOLID`: lamps, columns, torches,
trees. Doom's solid decorations are also radius 16, height 16 (for example
`MT_MISC32` `[DOOM info.c:3257-3258]`). Height 16 is lower than the pictures, but kDOOM
(like Doom) only uses it for collision; you cannot walk over a column anyway because
you cannot climb more than 24 units onto anything.

Line 54 is blank.

### The table (lines 55-174)

```c
// Every known thing type.
static const info_t infos[] = {
```

`static` gives the array *internal linkage*: the name `infos` is visible only inside
`info.c` `[C11 6.2.2]`. Other files use `info_find`. `const` makes every row read-only
`[C11 6.7.3]`; the compiler can place the table in read-only memory. `[]` with no size
lets the compiler count the rows from the initializer `[C11 6.7.9]` (paragraph 22): 125.

#### The player (lines 57-59)

```c
    {T_PLAYER, "PLAY", NULL, {"A", "ABCD", "Ef", "G", "HIJKLMN"}, 100, 0, 16,
     56, 255, MF_SOLID | MF_SHOOTABLE, 0, 0, 0, 0, 0,
     {NULL, NULL, "PLPAIN", "PLDETH"}, 0},
```

The one monster-shaped row written without a macro, because the player is not a
monster: no `MF_COUNTKILL`. Type `T_PLAYER` (1), sprite `PLAY`, no death sprite.
Sequences: spawn `"A"` (standing), chase `"ABCD"` (running; `player.c` plays it while
moving), attack `"Ef"` (E, then bright F: the muzzle flash pose, Doom's `S_PLAY_ATK1`
and `S_PLAY_ATK2` with frame 32773 `[DOOM info.c:290-291]`), pain `"G"`
`[DOOM info.c:292]`, death `"HIJKLMN"` `[DOOM info.c:294-300]`. Health 100, speed 0
(`player.c` moves the player itself), radius 16, height 56, pain chance 255, flags
solid and shootable, attack 0, no damage. Sounds: no sight or attack sound, pain
`PLPAIN`, death `PLDETH`. Drop 0. Doom's row: health 100, painchance 255, radius 16,
height 56 `[DOOM info.c:1108-1132]`.

#### Monsters (lines 60-110)

Each row below is a `MON(...)`. The columns are always in this order: type, sprite,
spawn, chase, attack, pain, death, health, speed, radius, height, pain chance, extra
flags, attack kind, damage, dice, shots, missile, sight, attack, pain and death sounds,
drop. Doom's values for health, radius, height, pain chance and flags are in the rows
starting at `[DOOM info.c:1134]`.

```c
    MON(3004, "POSS", "AB", "ABCD", "EfE", "G", "HIJKL", 20, 2, 20, 56, 200, 0,
        ATK_HITSCAN, 3, 5, 1, 0, "POSIT1", "PISTOL", "POPAIN", "PODTH1", 2007),
```

The **Zombieman** (Former Human), 3004. Idle `AB`, walk `ABCD`, attack `EfE` (fires on
the bright `f`), pain `G`, death `HIJKL`. 20 health, speed 2, radius 20, height 56, pain
200. No extra flags. Hitscan, 3 x (1..5), one shot: 3 to 15 damage, like
`A_PosAttack` `[DOOM p_enemy.c:817]`. No missile. Sounds `POSIT1`, `PISTOL`, `POPAIN`,
`PODTH1`. Drops a clip (2007).

```c
    MON(9, "SPOS", "AB", "ABCD", "EfE", "G", "HIJKL", 30, 2, 20, 56, 170, 0,
        ATK_HITSCAN, 3, 5, 3, 0, "POSIT2", "SHOTGN", "POPAIN", "PODTH2", 2001),
```

The **Shotgun Guy** (Sergeant), 9. Same frames, 30 health, pain 170, three shots of 3 x
(1..5) like `A_SPosAttack` `[DOOM p_enemy.c:837-842]`, sounds `POSIT2`, `SHOTGN`,
`POPAIN`, `PODTH2`, drops a shotgun (2001).

```c
    MON(65, "CPOS", "AB", "ABCD", "Ef", "G", "HIJKLMN", 70, 2, 20, 56, 170,
        MF_REFIRE, ATK_HITSCAN, 3, 5, 1, 0, "POSIT2", "SHOTGN", "POPAIN",
        "PODTH2", 2002),
```

The **Chaingunner** (Heavy Weapon Dude), 65 (Doom II). Attack `"Ef"`: aim on E, fire on
bright f. With `MF_REFIRE` the two-frame sequence repeats while the target is in sight,
which gives the chaingun's stream of shots (Doom: `S_CPOS_ATK2-4` with
`A_CPosRefire` `[DOOM info.c:553-555]`). 70 health, death `HIJKLMN`, drops a chaingun
(2002).

```c
    MON(84, "SSWV", "AB", "ABCD", "EFg", "H", "IJKLM", 50, 2, 20, 56, 170,
        MF_REFIRE, ATK_HITSCAN, 3, 5, 1, 0, "SSSIT", "SHOTGN", "POPAIN",
        "SSDTH", 0),
```

The **Wolfenstein SS**, 84 (Doom II). Its sprite `SSWV` has an extra frame, so the
letters shift by one: attack `EFg`, pain `H`, death `IJKLM`. 50 health, refires, sounds
`SSSIT` and `SSDTH`. Drop 0 (Doom drops a clip, see "Drops" above).

```c
    MON(3001, "TROO", "AB", "ABCD", "EFG", "H", "IJKLM", 60, 2, 20, 56, 200, 0,
        ATK_BOTH, 3, 8, 1, T_BAL1, "BGSIT1", "CLAW", "POPAIN", "BGDTH1", 0),
```

The **Imp**, 3001. Attack `EFG` has no lowercase letter, so it attacks on the last frame,
`G`, like Doom's `S_TROO_ATK3` with `A_TroopAttack` `[DOOM info.c:590]`. 60 health, pain
200. `ATK_BOTH`: in melee range it claws for 3 x (1..8) `[DOOM p_enemy.c:924]`,
otherwise it throws `T_BAL1`. Sounds `BGSIT1`, `CLAW` (played for the claw), `POPAIN`,
`BGDTH1`.

```c
    MON(3002, "SARG", "AB", "ABCD", "EFG", "H", "IJKLMN", 150, 5, 30, 56, 180,
        0, ATK_MELEE, 4, 10, 1, 0, "SGTSIT", "SGTATK", "DMPAIN", "SGTDTH", 0),
```

The **Demon** (Pinky), 3002. 150 health, speed 5, radius 30, pain 180. Melee only, 4 x
(1..10) like `A_SargAttack` `[DOOM p_enemy.c:945]`. Sounds `SGTSIT`, `SGTATK`,
`DMPAIN`, `SGTDTH`.

```c
    MON(58, "SARG", "AB", "ABCD", "EFG", "H", "IJKLMN", 150, 5, 30, 56, 180,
        MF_SHADOW, ATK_MELEE, 4, 10, 1, 0, "SGTSIT", "SGTATK", "DMPAIN", "SGTDTH", 0),
```

The **Spectre**, 58: the same row as the Demon, plus `MF_SHADOW`. Doom's `MT_SHADOWS`
row is also the Demon with `MF_SHADOW` `[DOOM info.c:1446-1470]`.

```c
    MON(T_SKULL, "SKUL", "ab", "ab", "cd", "e", "fghijk-", 100, 4, 16, 56, 256,
        MF_FLOAT, ATK_MELEE, 3, 8, 1, 0, NULL, "SKLATK", "DMPAIN", "FIRXPL",
        0),
```

The **Lost Soul**, `T_SKULL` (3006). Every frame is lowercase because the skull is
always on fire. The death `"fghijk-"` ends with `-`: it vanishes in a burst. 100 health,
speed 4, radius 16, pain 256 (always flinches), `MF_FLOAT`, melee 3 x (1..8), no sight
sound, attack `SKLATK`, death `FIRXPL`. Two differences from Doom: Doom's Lost Soul
charges through the air (`A_SkullAttack` `[DOOM p_enemy.c:1419]`) where kDOOM's bites
(README, "Not implemented"); and Doom's row has no `MF_COUNTKILL`
`[DOOM info.c:1598]`, but `MON` gives it one, so in kDOOM it runs the monster AI and is
left out by `-nomonsters`.

```c
    MON(3005, "HEAD", "A", "A", "BCd", "EF", "GHIJKL", 400, 2.7f, 31, 56, 128,
        MF_FLOAT, ATK_BOTH, 10, 6, 1, T_BAL2, "CACSIT", NULL, "DMPAIN",
        "CACDTH", 0),
```

The **Cacodemon**, 3005. Idle and chase `A` (one picture), attack `BCd` (fires on the
bright d, like `S_HEAD_ATK3` frame 32771 `[DOOM info.c:642]`), pain `EF`, death
`GHIJKL`. 400 health, speed 2.7 (the `f` suffix makes `2.7f` a `float` constant
`[C11 6.4.4.2]`), radius 31, pain 128, `MF_FLOAT`. `ATK_BOTH`: a bite of 10 x (1..6)
`[DOOM p_enemy.c:960]` or the ball `T_BAL2`. Attack sound `NULL`: the ball's own firing
sound plays instead.

```c
    MON(3003, "BOSS", "AB", "ABCD", "EFG", "H", "IJKLMNO", 1000, 2.7f, 24, 64,
        50, 0, ATK_BOTH, 10, 8, 1, T_BAL7, "BRSSIT", "CLAW", "DMPAIN",
        "BRSDTH", 0),
```

The **Baron of Hell**, 3003. 1000 health, speed 2.7, radius 24, height 64, pain 50.
Claw 10 x (1..8) `[DOOM p_enemy.c:989]` or the green ball `T_BAL7`. Sounds `BRSSIT`,
`CLAW`, `DMPAIN`, `BRSDTH`.

```c
    MON(69, "BOS2", "AB", "ABCD", "EFG", "H", "IJKLMNO", 500, 2.7f, 24, 64, 50,
        0, ATK_BOTH, 10, 8, 1, T_BAL7, "KNTSIT", "CLAW", "DMPAIN", "KNTDTH",
        0),
```

The **Hell Knight**, 69 (Doom II): the Baron with half the health (500) and its own
sprite `BOS2` and sounds `KNTSIT`, `KNTDTH`.

```c
    MON(16, "CYBR", "AB", "ABCD", "EfEfEf", "G", "HIJKLMNOP", 4000, 5.3f, 40,
        110, 20, 0, ATK_MISSILE, 0, 0, 1, T_ROCKET, "CYBSIT", NULL, "DMPAIN",
        "CYBDTH", 0),
```

The **Cyberdemon**, 16. Attack `EfEfEf`: three rockets, one on each `f`, like Doom's
`S_CYBER_ATK1-6` with three `A_CyberAttack` frames `[DOOM info.c:820-825]`. 4000
health, speed 5.3, radius 40, height 110, pain 20. `ATK_MISSILE` with `T_ROCKET`; the
rocket's own damage applies, so `damage` and `dice` are 0. Sounds `CYBSIT`, `CYBDTH`.

```c
    MON(7, "SPID", "AB", "ABCDEF", "Agh", "I", "JKLMNOPQRS", 3000, 4, 128, 100,
        40, MF_REFIRE, ATK_HITSCAN, 3, 5, 3, 0, "SPISIT", "SHOTGN", "DMPAIN",
        "SPIDTH", 0),
```

The **Spider Mastermind**, 7. Walk `ABCDEF`, attack `Agh` (two firing frames, like
`S_SPID_ATK2-3` `[DOOM info.c:752-753]`), with `MF_REFIRE`. 3000 health, speed 4,
radius 128, height 100, pain 40. Three hitscan shots of 3 x (1..5) per firing frame,
like `A_SPosAttack`. Death `JKLMNOPQRS`.

```c
    MON(68, "BSPI", "AB", "ABCDEF", "Ag", "I", "JKLMNOP", 500, 4, 64, 64, 128,
        MF_REFIRE, ATK_MISSILE, 0, 0, 1, T_APLS, "BSPSIT", NULL, "DMPAIN",
        "BSPDTH", 0),
```

The **Arachnotron**, 68 (Doom II). Attack `Ag` with refire: a stream of `T_APLS`
plasma. 500 health, speed 4, radius 64, height 64, pain 128.

```c
    MON(71, "PAIN", "A", "ABC", "DEf", "G", "hijklm-", 400, 2.7f, 31, 56, 128,
        MF_FLOAT, ATK_SPAWN, 0, 0, 1, 0, "PESIT", NULL, "PEPAIN", "PEDTH", 0),
```

The **Pain Elemental**, 71 (Doom II). Attack `DEf` fires on f with `ATK_SPAWN`: it spits
a Lost Soul. Death `hijklm-` is bright and ends in `-`: it bursts and disappears. 400
health, speed 2.7, radius 31, pain 128, `MF_FLOAT`. Doom's Pain Elemental also releases
three Lost Souls when it dies (`A_PainDie` `[DOOM p_enemy.c:1522-1528]`); kDOOM does
not.

```c
    MON(66, "SKEL", "AB", "ABCDEF", "JK", "L", "LMNOP", 300, 5, 20, 56, 100, 0,
        ATK_BOTH, 6, 10, 1, T_FATB, "SKESIT", "SKESWG", "POPAIN", "SKEDTH", 0),
```

The **Revenant**, 66 (Doom II). Attack `JK` (fires on K). 300 health, speed 5, pain
100. `ATK_BOTH`: punch 6 x (1..10) like `A_SkelFist` `[DOOM p_enemy.c:1112]`, or the
missile `T_FATB`. Doom has separate punch frames `G H I` `[DOOM info.c:471-474]`; kDOOM
uses one sequence for both. The missile does not home (README).

```c
    MON(67, "FATT", "AB", "ABCDEF", "GhIGhIGh", "J", "KLMNOPQRST", 600, 2, 48,
        64, 80, 0, ATK_MISSILE, 0, 0, 1, T_MANF, "MANSIT", "MANATK", "MNPAIN",
        "MANDTH", 0),
```

The **Mancubus**, 67 (Doom II). Attack `GhIGhIGh`: three volleys, one on each bright h,
like Doom's `S_FATT_ATK1-10` with three attack frames `[DOOM info.c:512-521]`. Doom
fires two fireballs per volley in a spread; kDOOM fires one (README). 600 health, speed
2, radius 48, height 64, pain 80, missile `T_MANF`.

```c
    MON(64, "VILE", "AB", "ABCDEF", "GHIJKLMNOp", "Q", "QRSTUVWXY", 700, 7.5f,
        20, 56, 10, 0, ATK_HITSCAN, 20, 1, 1, 0, "VILSIT", "VILATK", "VIPAIN",
        "VILDTH", 0),
```

The **Arch-vile**, 64 (Doom II). Attack `GHIJKLMNOp`: a long wind-up, then the hit on
p. 700 health, speed 7.5, pain 10. kDOOM models the attack as one hitscan of exactly
20 (dice 1), matching the 20 points of `A_VileAttack` `[DOOM p_enemy.c:1324]` but
without the fire, the blast that throws you up, or resurrecting monsters (README).

```c
    MON(72, "KEEN", "A", "A", "A", "M", "CDEFGHIJKL", 100, 0, 16, 72, 256,
        MF_HANG, ATK_NONE, 0, 0, 0, 0, NULL, NULL, "KEENPN", "KEENDT", 0),
```

**Commander Keen**, 72 (Doom II secret level). Hangs from the ceiling (`MF_HANG`),
never moves or attacks (`ATK_NONE`), pain `M` (Doom's `S_KEENPAIN` frame 12
`[DOOM info.c:912]`), death `CDEFGHIJKL`. 100 health, radius 16, height 72, pain 256.
Sounds `KEENPN`, `KEENDT`. Killing every Keen opens the doors tagged 666 in Doom
(`A_KeenDie` `[DOOM p_enemy.c:566]`); in kDOOM that happens through `spec_boss_death`
(Chapter 24).

```c
    MON(88, "BBRN", "A", "A", "A", "B", "B", 250, 0, 16, 16, 255, 0, ATK_NONE,
        0, 0, 0, 0, NULL, NULL, "BOSPN", "BOSDTH", 0),
```

The **Icon of Sin's brain**, 88 (Doom II MAP30). The sprite `BBRN` has two pictures:
`A` normal, `B` hurt. 250 health, radius 16, height 16, pain 255, no attack. It is a
`MON` row (so it gets `MF_COUNTKILL` and the boss-death check), but with
`ATK_NONE` and speed 0 it never acts. Killing it ends the map (Chapter 24); it does not
spawn monsters (README).

#### Projectiles (lines 111-122)

Each row is a `PRJ(...)`: type, sprite, death sprite, flight frames, explosion frames,
speed, damage, extra flags, fire sound, explosion sound. Speeds and damage match Doom's
rows (for example `MT_TROOPSHOT`, speed `10*FRACUNIT`, damage 3
`[DOOM info.c:1914-1938]`).

```c
    PRJ(T_BAL1, "BAL1", NULL, "ab", "cde-", 10, 3, 0, "FIRSHT", "FIRXPL"),
```

The Imp's fireball: `BAL1`, flies on `ab` (both bright), bursts on `cde-` and is
removed, exactly Doom's `S_TBALL1-2` and `S_TBALLX1-3` `[DOOM info.c:233-237]`. Speed
10, damage 3 x (1..8). Sounds `FIRSHT`, `FIRXPL`.

```c
    PRJ(T_BAL2, "BAL2", NULL, "ab", "cde-", 10, 5, 0, "FIRSHT", "FIRXPL"),
```

The Cacodemon's ball: `BAL2`, speed 10, damage 5.

```c
    PRJ(T_BAL7, "BAL7", NULL, "ab", "cde-", 15, 8, 0, "FIRSHT", "FIRXPL"),
```

The Baron's ball: `BAL7`, speed 15, damage 8.

```c
    PRJ(T_ROCKET, "MISL", NULL, "a", "bcd-", 20, 20, MF_EXPLODE, "RLAUNC",
        "BAREXP"),
```

The rocket: `MISL`, one bright flight frame `a`, explosion `bcd-`, speed 20, damage 20,
and `MF_EXPLODE`: besides the impact damage, its death sequence deals splash damage.
Sounds `RLAUNC` (launch) and `BAREXP` (explosion).

```c
    PRJ(T_PLASMA, "PLSS", "PLSE", "ab", "abcde-", 25, 5, 0, "PLASMA",
        "FIRXPL"),
```

The player's plasma: flies as `PLSS`, bursts as `PLSE` (the death sprite), speed 25,
damage 5.

```c
    PRJ(T_BFG, "BFS1", "BFE1", "ab", "abcdef-", 25, 100, MF_EXPLODE, "BFG",
        "RXPLOD"),
```

The BFG ball: `BFS1`, bursts as `BFE1`, speed 25, damage 100, `MF_EXPLODE`, sounds
`BFG` and `RXPLOD`. Doom's BFG does not explode like a rocket; it calls
`A_BFGSpray` `[DOOM info.c:255]`, which fires 40 invisible tracers from the player (`for (i=0 ; i<40 ; i++)` `[DOOM p_pspr.c:789]`). kDOOM
replaces that with ordinary splash damage.

```c
    PRJ(T_APLS, "APLS", "APBX", "ab", "abcde-", 25, 5, 0, "PLASMA", "FIRXPL"),
```

The Arachnotron's plasma: `APLS`, bursts as `APBX`, speed 25, damage 5.

```c
    PRJ(T_MANF, "MANF", "MISL", "ab", "bcd-", 20, 8, 0, "FIRSHT", "FIRXPL"),
```

The Mancubus fireball: `MANF`, bursts as `MISL` (Doom also uses the rocket explosion
for it, `S_FATSHOTX1` `[DOOM info.c:495]`), speed 20, damage 8.

```c
    PRJ(T_FATB, "FATB", "FBXP", "ab", "abc-", 10, 10, 0, "SKEATK", "BAREXP"),
```

The Revenant missile: `FATB`, bursts as `FBXP`, speed 10, damage 10, fired with
`SKEATK`, explodes with `BAREXP`.

#### Effects and the barrel (lines 123-128)

```c
    DEC(T_PUFF, "PUFF", "abCD-", 1, 1, 0),
```

The bullet puff, `T_PUFF`: `DEC` with frames `abCD-` (A and B bright, then C and D,
then removed), radius 1, height 1, no flags, like `S_PUFF1-4` `[DOOM info.c:229-232]`.
Its whole life is 4 frames x 8 tics = 32 tics, a little under one second.

```c
    DEC(T_BLOOD, "BLUD", "CBA-", 1, 1, 0),
```

Blood, `T_BLOOD`: frames `CBA-`, played backwards like Doom's `S_BLOOD1-3`
`[DOOM info.c:226-228]`.

```c
    DEC(T_TFOG, "TFOG", "abcdefghij-", 1, 1, 0),
```

Teleport fog, `T_TFOG`: ten bright frames `a` to `j`, then removed.

```c
    {2035, "BAR1", "BEXP", {"AB", NULL, NULL, NULL, "abcde-"}, 20, 0, 10, 42,
     0, MF_SOLID | MF_SHOOTABLE | MF_EXPLODE, 0, 0, 0, 0, 0,
     {NULL, NULL, NULL, "BAREXP"}, 0},
```

The **barrel**, 2035, written out in full because it is neither a monster nor a plain
decoration. Sprite `BAR1`, death sprite `BEXP`. Spawn `AB` (the slime bubbling), death
`abcde-` (five bright explosion frames, then removed; Doom's `S_BEXP` to `S_BEXP5`
`[DOOM info.c:943-947]`). 20 health, speed 0, radius 10, height 42, pain 0. Flags
solid, shootable and `MF_EXPLODE`. No attack. Death sound `BAREXP`. Doom's barrel row
has the same health and size `[DOOM info.c:1888-1912]`.

#### Pickups (lines 129-142)

Every `ITEM` row is type, sprite, frames. What each item *gives* is not here; it is in
the pickup table of `player.c` (Chapter 19), found by the type number.

```c
    ITEM(2001, "SHOT", "A"), ITEM(82, "SGN2", "A"), ITEM(2002, "MGUN", "A"),
```

Weapons: shotgun (2001, `SHOT`), super shotgun (82, `SGN2`), chaingun (2002, `MGUN`).

```c
    ITEM(2003, "LAUN", "A"), ITEM(2004, "PLAS", "A"), ITEM(2005, "CSAW", "A"),
```

Rocket launcher (2003, `LAUN`), plasma gun (2004, `PLAS`), chainsaw (2005, `CSAW`).

```c
    ITEM(2006, "BFUG", "A"), ITEM(2007, "CLIP", "A"), ITEM(2048, "AMMO", "A"),
```

BFG 9000 (2006, `BFUG`), ammo clip (2007, `CLIP`), box of bullets (2048, `AMMO`).

```c
    ITEM(2008, "SHEL", "A"), ITEM(2049, "SBOX", "A"), ITEM(2010, "ROCK", "A"),
```

Shells (2008, `SHEL`), box of shells (2049, `SBOX`), rocket (2010, `ROCK`).

```c
    ITEM(2046, "BROK", "A"), ITEM(2047, "CELL", "A"), ITEM(17, "CELP", "A"),
```

Box of rockets (2046, `BROK`), energy cell (2047, `CELL`), cell pack (17, `CELP`).

```c
    ITEM(8, "BPAK", "A"), ITEM(2011, "STIM", "A"), ITEM(2012, "MEDI", "A"),
```

Backpack (8, `BPAK`), stimpack (2011, `STIM`), medikit (2012, `MEDI`).

```c
    ITEM(2014, "BON1", "ABCDCB"), ITEM(2015, "BON2", "ABCDCB"),
```

Health bonus (2014, `BON1`) and armor bonus (2015, `BON2`), each animating
`ABCDCB`: forward then back, like Doom's `S_BON1` to `S_BON1E`
`[DOOM info.c:952-957]`.

```c
    ITEM(2018, "ARM1", "Ab"), ITEM(2019, "ARM2", "Ab"),
```

Green armor (2018, `ARM1`) and blue armor (2019, `ARM2`): frame A, then bright B, like
`S_ARM1`/`S_ARM1A` `[DOOM info.c:938-939]`.

```c
    ITEM(83, "MEGA", "abcd"), ITEM(2013, "SOUL", "abcdcb"),
```

Megasphere (83, `MEGA`) and soulsphere (2013, `SOUL`), both glowing (lowercase).

```c
    ITEM(2022, "PINV", "abcd"), ITEM(2023, "PSTR", "a"),
```

Invulnerability (2022, `PINV`) and berserk (2023, `PSTR`).

```c
    ITEM(2024, "PINS", "abcd"), ITEM(2025, "SUIT", "a"),
```

Partial invisibility (2024, `PINS`) and radiation suit (2025, `SUIT`).

```c
    ITEM(2026, "PMAP", "abcdcb"), ITEM(2045, "PVIS", "Ab"),
```

Computer area map (2026, `PMAP`) and light amplification visor (2045, `PVIS`).

```c
    ITEM(5, "BKEY", "Ab"), ITEM(6, "YKEY", "Ab"), ITEM(13, "RKEY", "Ab"),
```

Keycards: blue (5, `BKEY`), yellow (6, `YKEY`), red (13, `RKEY`), each blinking
`Ab`.

```c
    ITEM(38, "RSKU", "Ab"), ITEM(39, "YSKU", "Ab"), ITEM(40, "BSKU", "Ab"),
```

Skull keys: red (38, `RSKU`), yellow (39, `YSKU`), blue (40, `BSKU`).

#### Solid decorations (lines 143-155)

These are obstacles. The DoomEd numbers and sprites match Doom's rows starting at
`[DOOM info.c:3162]`.

```c
    SOLID(70, "FCAN", "abc"), SOLID(48, "ELEC", "A"), SOLID(30, "COL1", "A"),
```

Burning barrel (70, `FCAN`, flames `abc`), tall tech column (48, `ELEC`), tall green
column (30, `COL1`).

```c
    SOLID(31, "COL2", "A"), SOLID(32, "COL3", "A"), SOLID(33, "COL4", "A"),
```

Short green column (31, `COL2`), tall red column (32, `COL3`), short red column (33,
`COL4`).

```c
    SOLID(36, "COL5", "AB"), SOLID(37, "COL6", "A"), SOLID(47, "SMIT", "A"),
```

Short column with a beating heart (36, `COL5`, `AB`), short column with a skull (37,
`COL6`), stalagmite (47, `SMIT`).

```c
    SOLID(43, "TRE1", "A"), DEC(54, "TRE2", "A", 32, 16, MF_SOLID),
```

Burnt tree (43, `TRE1`), then the big brown tree (54, `TRE2`), written with `DEC`
because it is wider: radius 32, like Doom's `MT_MISC76` `[DOOM info.c:4401]`.

```c
    SOLID(2028, "COLU", "a"), SOLID(35, "CBRA", "a"),
```

Floor lamp (2028, `COLU`) and candelabra (35, `CBRA`), both bright.

```c
    SOLID(44, "TBLU", "abcd"), SOLID(45, "TGRN", "abcd"),
    SOLID(46, "TRED", "abcd"), SOLID(55, "SMBT", "abcd"),
```

Tall torches: blue (44, `TBLU`), green (45, `TGRN`), red (46, `TRED`); short blue
torch (55, `SMBT`). Four bright flame frames each.

```c
    SOLID(56, "SMGT", "abcd"), SOLID(57, "SMRT", "abcd"),
```

Short green (56, `SMGT`) and red (57, `SMRT`) torches.

```c
    SOLID(85, "TLMP", "abcd"), SOLID(86, "TLP2", "abcd"),
```

Tech lamps (85, `TLMP`; 86, `TLP2`), Doom II.

```c
    SOLID(41, "CEYE", "abcb"), SOLID(42, "FSKU", "abc"),
```

Evil eye (41, `CEYE`, `abcb`) and floating skull rock (42, `FSKU`).

```c
    SOLID(25, "POL1", "A"), SOLID(26, "POL6", "AB"), SOLID(27, "POL4", "A"),
```

Impaled human (25, `POL1`), twitching impaled human (26, `POL6`, `AB`), head on a stick
(27, `POL4`).

```c
    SOLID(28, "POL2", "A"), SOLID(29, "POL3", "ab"), DEC(34, "CAND", "a", 20,
    16, 0), DEC(24, "POL5", "A", 20, 16, 0), DEC(10, "PLAY", "W", 20, 16, 0),
```

Heads on a stick (28, `POL2`) and the skull pile with candles (29, `POL3`). Then two
non-solid decorations written with `DEC` and flags 0: the candle (34, `CAND`, radius 20,
Doom's `MT_MISC49` has flags 0 too `[DOOM info.c:3704]`) and the pool of blood and guts
(24, `POL5`). Line 155 continues with type 10: the "bloody mess" `PLAY` frame `W`, the
last frame of the player's gib animation (Doom's `S_PLAY_XDIE9`). Note how one `DEC`
call is split across lines 154-155; C does not care where the line breaks fall.

#### Corpses (lines 156-159)

Dead bodies placed by the mapper, all `DEC` with radius 20, height 16, flags 0: each
shows the last death frame of a monster, like Doom's `MT_MISC61` to `MT_MISC69`
`[DOOM info.c:3994-4226]`.

```c
    DEC(12, "PLAY", "W", 20, 16, 0), DEC(15, "PLAY", "N", 20, 16, 0),
```

Type 12 is a second bloody mess (`PLAY` `W`); type 15 a dead player (`PLAY` `N`, the
last frame of `"HIJKLMN"`).

```c
    DEC(18, "POSS", "L", 20, 16, 0), DEC(19, "SPOS", "L", 20, 16, 0),
```

Dead Zombieman (18, `POSS` `L`) and dead Shotgun Guy (19, `SPOS` `L`).

```c
    DEC(20, "TROO", "M", 20, 16, 0), DEC(21, "SARG", "N", 20, 16, 0),
```

Dead Imp (20, `TROO` `M`) and dead Demon (21, `SARG` `N`).

```c
    DEC(22, "HEAD", "L", 20, 16, 0), DEC(23, "SKUL", "K", 20, 16, 0),
```

Dead Cacodemon (22, `HEAD` `L`) and dead Lost Soul (23, `SKUL` `K`; in Doom that frame
has no picture, so it is invisible).

#### Hanging things (lines 160-173)

All have `MF_HANG`, so `init` places them with their top against the ceiling
(Chapter 12). Heights are Doom's `[DOOM info.c:3734-3992]`.

```c
    DEC(49, "GOR1", "ABCB", 16, 68, MF_SOLID | MF_HANG),
```

Twitching hanging body (49, `GOR1`, `ABCB`), radius 16, height 68, solid.

```c
    DEC(50, "GOR2", "A", 16, 84, MF_SOLID | MF_HANG),
    DEC(51, "GOR3", "A", 16, 84, MF_SOLID | MF_HANG),
```

Hanging body arms out (50, `GOR2`, height 84) and one-legged body (51, `GOR3`, 84),
both solid.

```c
    DEC(52, "GOR4", "A", 16, 68, MF_SOLID | MF_HANG),
    DEC(53, "GOR5", "A", 16, 52, MF_SOLID | MF_HANG),
```

Hanging pair of legs (52, `GOR4`, 68) and hanging leg (53, `GOR5`, 52), solid.

```c
    DEC(59, "GOR2", "A", 20, 84, MF_HANG), DEC(60, "GOR4", "A", 20, 68, MF_HANG),
```

The same pictures again as non-solid versions (no `MF_SOLID`, radius 20): 59 uses
`GOR2`, 60 uses `GOR4`. In Doom the 59-63 versions can be walked under; the solid ones
block like a column.

```c
    DEC(61, "GOR3", "A", 20, 52, MF_HANG), DEC(62, "GOR5", "A", 20, 52, MF_HANG),
    DEC(63, "GOR1", "ABCB", 20, 68, MF_HANG),
```

Non-solid 61 (`GOR3`), 62 (`GOR5`) and 63 (`GOR1`, twitching).

```c
    DEC(73, "HDB1", "A", 16, 88, MF_SOLID | MF_HANG),
    DEC(74, "HDB2", "A", 16, 88, MF_SOLID | MF_HANG),
```

Doom II's hanging victims: 73 (`HDB1`, guts removed) and 74 (`HDB2`, guts and brain
removed), radius 16, height 88, solid.

```c
    DEC(75, "HDB3", "A", 16, 64, MF_SOLID | MF_HANG),
    DEC(76, "HDB4", "A", 16, 64, MF_SOLID | MF_HANG),
```

Hanging torso looking down (75, `HDB3`) and open skull (76, `HDB4`), height 64, solid.

```c
    DEC(77, "HDB5", "A", 16, 64, MF_SOLID | MF_HANG),
    DEC(78, "HDB6", "A", 16, 64, MF_SOLID | MF_HANG),
```

Hanging torso looking up (77, `HDB5`) and brain removed (78, `HDB6`), height 64, solid.

```c
};

```

`};` closes the array initializer. The comma after the last row on line 173 is
allowed: an initializer list may end with a comma `[C11 6.7.9]` (the grammar in
paragraph 1 has the form `{ initializer-list , }`), which makes adding a row a one-line
change. Line 175 is blank.

What kDOOM leaves out: player starts 2-4 and deathmatch starts (11), the teleport
destination (14, which `spec.c` reads straight from the map's things), the Icon of
Sin's spawner and targets (87, 89), and a few Doom II decorations (79-81, pools and
guts). A map thing whose type is not in the table simply does not appear:
`mobj_spawn` returns `NULL` (Chapter 12).

### info_find (lines 176-181)

```c
const info_t *info_find(int type) {
```

The definition of the function declared on line 104 of `info.h`. Public functions are
documented in the header, so there is no Doxygen comment here (Preamble 23).

```c
  for (size_t i = 0; i < sizeof(infos) / sizeof(infos[0]); ++i)
```

A `for` loop over every row `[C11 6.8.5.3]`. `size_t` is the unsigned type of sizes
`[C11 7.19]`; using it for `i` avoids comparing a signed and an unsigned number.
`sizeof(infos)` is the size of the whole array in bytes and `sizeof(infos[0])` the size
of one row `[C11 6.5.3.4]`; their quotient is the number of rows. With a 152-byte row
(measured with GCC on 64-bit Windows) and 125 rows that is `19000 / 152 = 125`. The
compiler computes it while compiling, so adding a row needs no other change. `++i`
adds one after each pass `[C11 6.5.3.1]`.

```c
    if (infos[i].type == type)
      return &infos[i];
```

If row `i` has the wanted type, return its address `&infos[i]` `[C11 6.5.3.2]`. The
array is `const info_t`, so the address is a `const info_t *`, which matches the return
type. The search is *linear*: it checks rows from the first until it finds a match. The
Zombieman (row 2) is found after 2 comparisons; a hanging `HDB6` (the last row) after
125. `info_find` runs only when something spawns, a few hundred times per level, so the
cost does not matter.

```c
  return NULL;
}
```

No row matched: return `NULL` `[C11 7.19]`. Then the closing brace. Line 181 is the last
line of the file.

Doom does not search at all: a thing's row is `mobjinfo[type]`, an array index. But
Doom must find the type for a DoomEd number when it loads a map, and it does that with a
linear search too, in `P_SpawnMapThing` (the loop
`for (i=0 ; i< NUMMOBJTYPES ; i++) if (mthing->type == mobjinfo[i].doomednum) break;`
`[DOOM p_mobj.c:754-755]`).

## How it fits

```
info.h  <---  info.c     (the table and info_find)
   ^
   +---- mobj.h  (mobj_t.info points at a row)
   +---- game.c  (info_find to filter monsters for -nomonsters)
   +---- player.c, spec.c, render.c (read rows through mo->info)
```

- `mobj_spawn` (Chapter 12) calls `info_find(type)` and stores the row in the new
  object's `info`. Every later decision reads it: `init` copies health and flags,
  `enter_frame` reads `seq`, `spr` and `dspr`, `attack` reads `attack`, `damage`,
  `dice`, `shots` and `missile`, `kill` reads `snd[3]` and `drop`.
- `game.c`'s `left_out` calls `info_find` directly to drop `MF_COUNTKILL` things when
  `-nomonsters` is given `[kDOOM src/game.c:54-57]`.
- `player.c` finds what an item gives from `it->info->type` `[kDOOM src/player.c:296]`.
- `render.c` draws the sprite named by the object's `spr` and `letter`, which come from
  this table.

## Checkpoint

You can now:

- read any row of the table and say what the thing is, how it looks, moves, attacks
  and sounds;
- translate between a Doom `mobjinfo_t` plus its `state_t` chains and a kDOOM row;
- explain the three rules of the sequence strings (case, firing frame, trailing `-`);
- explain how function-like macros shorten the table and how to see their expansion.

`info.c` does not depend on any other part of kDOOM, so you can compile it alone:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -c src/info.c -o info.o
```

Expected output: nothing, and a new file `info.o` (delete it afterwards). Then build the
whole game and look at the table at work:

```sh
make
make run
```

In E1M1 of `doom1.wad` you should see Zombiemen and Imps standing idle, flipping
between two frames (`"AB"`), armor bonuses and health bonuses pulsing (`"ABCDCB"`),
bright lamps unaffected by dark rooms (lowercase frames), barrels bubbling and
exploding when shot, and a clip left behind by every Zombieman you kill.

## Exercises

1. Run `gcc -E src/info.c` and find the expansion of the Zombieman row. How many values
   does the expanded initializer contain, and what number has `MON_F | (0)` become?
2. Write the `MON` row for a made-up monster: type 3100, sprite `TROO`, the Imp's frames,
   200 health, speed 3, radius 20, height 56, pain 100, no extra flags, melee only,
   5 x (1..6), Imp sounds, drops a stimpack.
3. How many tics does a Zombieman's attack sequence last in kDOOM, and how many in Doom?
   On which tic does the shot happen in each? (kDOOM uses 8 tics per attack frame.)
4. The Imp's attack string is `"EFG"`. On which frame does it attack, and why?
5. The Chaingunner has `MF_SOLID | MF_SHOOTABLE | MF_COUNTKILL | MF_REFIRE`. What is the
   numeric value of its `flags`? Which expression tests whether a thing is a projectile?
6. What does `info_find(-7)` return? What does `info_find(11)` return, and what happens
   to a thing of type 11 in a map?
7. Why does a `PRJ` row put the flight frames in `SEQ_SPAWN` and the explosion in
   `SEQ_DEATH`?
8. A health bonus's frames are `"ABCDCB"` with 8 tics each (kDOOM's spawn sequence). How
   long is one cycle in tics and in seconds? How long is it in Doom (6 tics per state)?

## Answers

1. The Zombieman expands to
   `{3004, "POSS", ((void*)0), {"AB", "ABCD", "EfE", "G", "HIJKL"}, 20, 2, 20, 56, 200,
   (1 | 2 | 16) | (0), ATK_HITSCAN, 3, 5, 1, 0, {"POSIT1", "PISTOL", "POPAIN", "PODTH1"}, 2007}`
   (GCC spells `NULL` as `((void *)0)`; the enum constant `ATK_HITSCAN` stays a name
   because enum constants are not macros, and the compiler later reads it as 1).
   Counting array elements individually that is 3 + 5 + 11 + 4 + 1 = 24 values for 17
   fields. `MON_F | (0)` is
   `(1 | 2 | 16) | (0)`, which the compiler evaluates to 19.
2. `MON(3100, "TROO", "AB", "ABCD", "EFG", "H", "IJKLM", 200, 3, 20, 56, 100, 0,
   ATK_MELEE, 5, 6, 1, 0, "BGSIT1", "CLAW", "POPAIN", "BGDTH1", 2011),`
   (shots 1 and missile 0 are ignored for melee but must be written; the macro needs
   all 23 arguments).
3. kDOOM: three frames of 8 tics, 24 tics; the shot happens when the `f` frame starts,
   at tic 8 (after the first E). Doom: 10 + 8 + 8 = 26 tics `[DOOM info.c:320-322]`; the
   shot happens when `S_POSS_ATK2` is entered, at tic 10.
4. On `G`, the last frame: the string has no lowercase letter, and the rule says the
   last frame fires. This matches Doom, where `A_TroopAttack` is on `S_TROO_ATK3`,
   frame G `[DOOM info.c:590]`.
5. `1 | 2 | 16 | 256 = 275`. `(mo->flags & MF_MISSILE) != 0`, or simply
   `mo->flags & MF_MISSILE` in an `if`.
6. `info_find(-7)` returns the address of the rocket row (`T_ROCKET`). `info_find(11)`
   returns `NULL`, because no row has type 11 (deathmatch start); `mobj_spawn` then
   returns `NULL` and the thing does not appear.
7. Because every object starts in `SEQ_SPAWN` (that is where `init` puts it), so a new
   projectile shows its flight frames at once; and `explode` starts `SEQ_DEATH`, the
   sequence that ends in `-` and removes the projectile. The other three slots are
   `NULL` because a projectile never chases, attacks or feels pain.
8. 6 frames x 8 tics = 48 tics, 48 / 35 = about 1.37 seconds. In Doom 6 states x 6 tics
   = 36 tics, about 1.03 seconds, so kDOOM's bonuses pulse a little slower.

> **Next:** [Chapter 11 - mobj.h](chapter-11-mobj-h.md)
