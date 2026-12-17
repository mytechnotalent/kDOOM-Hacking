# Chapter 15 - Monster AI

> **Before you start:** [Chapter 14 - Sight, Shots and Damage](chapter-14-sight-shots-and-damage.md)
>
> **Goal:** give every monster a brain: notice the player, walk toward it, choose between a claw and a fireball, and fire on the right frame.
>
> **Files:** `src/mobj.c` lines 460-536 and 619-759

## What you'll build

In the last three chapters you built the body of a monster. Chapter 12 made objects
appear and play their animations. Chapter 13 made them move without walking through
walls. Chapter 14 let them see, shoot and take damage. Nothing yet tells a monster
*what to do*. A Zombieman placed in a map would stand still forever.

This chapter writes the decisions. When it is done, every monster in a WAD will:

- stand idle until it sees you, then shout its "sight" sound;
- walk toward you in short zig-zag runs, picking a new direction when blocked;
- open plain doors that are in its way;
- attack when you are in reach and visible: a claw or bite up close, a bullet, a
  fireball or a rocket from range;
- aim badly when you are partially invisible;
- float up and down toward your height if it is a flying monster;
- go back to idle when its target dies.

The code is 26 short functions split into two blocks of `src/mobj.c`:

| Lines | Functions | Job |
|-------|-----------|-----|
| 460-536 | `in_melee`, `atk_melee`, `atk_hitscan`, `atk_missile`, `atk_spawn`, `attacks[]`, `attack` | What happens on the frame of an attack that fires |
| 619-759 | `wake`, `look`, `try_attack`, `new_dir`, `float_toward`, `open_doors`, `step`, `walk`, `chase`, `monster_think` | What a living monster decides every tick |

No example program comes with this chapter: the AI depends on the map, the renderer,
the player and the specials, so you test it in the full game.

## New idea: AI as a small state machine

**AI** (artificial intelligence) in a game means the rules that decide what a
computer-controlled character does. Doom's AI is not clever. It is a handful of
simple rules, run very often, and that is enough to make monsters feel alive.

A **state machine** is a program that is always in exactly one of a few named
**states**, and has rules for moving from one state to the next. kDOOM's monsters
already have states: the animation **sequences** from Chapter 10 and Chapter 12.
Each monster's `info_t` holds five sequences, and `mo->seq` says which one is
playing:

| Sequence | Meaning for a monster | What the AI does in it |
|----------|----------------------|------------------------|
| `SEQ_SPAWN` | Idle, standing where the map put it | `look`: watch for the player |
| `SEQ_CHASE` | Awake, running | `chase`: count down, maybe attack, else walk |
| `SEQ_ATTACK` | Attacking | nothing each tick; the fire frame calls `attack` |
| `SEQ_PAIN` | Flinching after a hit | nothing; the animation runs out |
| `SEQ_DEATH` | Dying or dead | nothing; the monster is no longer "living" |

The arrows between the states are:

```
            sees player (look -> wake)
SEQ_SPAWN ------------------------------> SEQ_CHASE <------------------+
    ^                                     |    |  ^                    |
    |  target gone or dead (chase)        |    |  | sequence ends      |
    +-------------------------------------+    |  | (seq_end, Ch. 12)  |
                                               v  |                    |
                   in range and visible   SEQ_ATTACK          SEQ_PAIN -+
                   (try_attack)              fire frame -> attack()
```

Pain is entered from Chapter 14 (`hurt`), and death from Chapter 14 (`kill`).
When an attack or pain sequence reaches its last frame, `seq_end` (Chapter 12) puts
the monster back in `SEQ_CHASE`. So this chapter only has to write two things:

1. what an idle or chasing monster does **each tick** (`monster_think` and below);
2. what happens when an attack sequence reaches its **fire frame** (`attack` and the
   `atk_*` handlers).

### How the original Doom did it

The original Doom attaches an **action function** to each frame of each state in a
big table. For example, the Zombieman's idle frames call `A_Look`, its running frames
call `A_Chase`, its first attack frame calls `A_FaceTarget` and its second calls
`A_PosAttack` `[DOOM info.c:310]` `[DOOM info.c:312]` `[DOOM info.c:320]`
`[DOOM info.c:321]`:

```c
    {SPR_POSS,0,10,{A_Look},S_POSS_STND2,0,0},	// S_POSS_STND
    {SPR_POSS,0,4,{A_Chase},S_POSS_RUN2,0,0},	// S_POSS_RUN1
    {SPR_POSS,4,10,{A_FaceTarget},S_POSS_ATK2,0,0},	// S_POSS_ATK1
    {SPR_POSS,5,8,{A_PosAttack},S_POSS_ATK3,0,0},	// S_POSS_ATK2
```

Doom calls the action once, when the frame starts. `A_Look` is therefore called
once every 10 tics while idle, and `A_Chase` once every 4 tics while running (the
middle number is the frame length in tics).

kDOOM has no per-frame action column. Instead:

- `monster_think` runs **every tick** for every living monster and looks at
  `mo->seq` to decide whether to look or chase.
- The frame that fires is marked by a lowercase letter in the attack sequence
  string (Chapter 10), and `enter_frame` (Chapter 12) calls `attack` for it.
- The kind of attack is one number, `info->attack`, chosen from
  `ATK_HITSCAN`, `ATK_MISSILE`, `ATK_MELEE`, `ATK_BOTH`, `ATK_SPAWN` (Chapter 10),
  instead of one hand-written function per monster.

That is why kDOOM needs only five attack handlers where Doom has more than twenty
`A_...Attack` functions in `p_enemy.c`.

## Ticks, speeds and reaction time

A **tick** (Doom calls it a *tic*) is one step of the game simulation. kDOOM, like
Doom, runs 35 ticks per second (Preamble 22). Every monster number in this chapter
is measured in ticks or in map **units** (one unit is one pixel of a wall texture at
normal size; the player is 56 units tall).

### Speed per tick, not per step

In Doom, a monster's `speed` is how far it moves each time `A_Chase` runs. The
Zombieman's speed is 8 `[DOOM info.c:1150]` and its running frames last 4 tics
`[DOOM info.c:312]`, so it moves 8 units every 4 tics, which is 2 units per tic on
average. kDOOM calls `walk` every tick, so its table stores the per-tick speed
directly: the Zombieman's row in `info.c` has speed `2` (Chapter 10). The two games
move the monster the same distance per second; kDOOM's motion is just smoother.

### Reaction time

When a Doom monster wakes it does not fire at once. Its `reactiontime` (8 for the
Zombieman `[DOOM info.c:1140]`) must count down first, and
`P_CheckMissileRange` refuses to fire while it is not zero `[DOOM p_enemy.c:212]`.
`A_Chase` counts it down by one per call `[DOOM p_enemy.c:676]`
`[DOOM p_enemy.c:677]`. kDOOM keeps the idea: `wake` sets `mo->reaction = 8`,
`chase` subtracts one per tick, and `try_attack` allows ranged attacks only when it
is zero. Because kDOOM counts ticks instead of `A_Chase` calls, a kDOOM monster
waits 8 ticks (about 0.23 seconds) before its first shot.

## Directions and angles

Doom stores a monster's walking direction as one of eight compass values,
`DI_EAST` to `DI_SOUTHEAST`, plus `DI_NODIR` `[DOOM p_enemy.c:53]`
`[DOOM p_enemy.c:61]`, and turns those into steps with two tables of fixed-point
numbers `[DOOM p_enemy.c:264]`:

```c
fixed_t	xspeed[8] = {FRACUNIT,47000,0,-47000,-FRACUNIT,-47000,0,47000};
```

(47000 / 65536 is about 0.717, which is cos 45 degrees.)

kDOOM keeps `movedir` as an **angle in radians** (`float movedir` in `mobj_t`,
Chapter 11). One full turn is 2 pi radians, so 45 degrees is pi / 4, about 0.7854.
`new_dir` rounds every new direction to a multiple of pi / 4, so monsters still
walk in the eight classic directions, but the step itself is computed with `cosf`
and `sinf` instead of a table.

`M_PI` is the constant pi. It is **not** part of C11; MinGW's `math.h` defines it
only when certain macros are set, and the Makefile passes `-D_USE_MATH_DEFINES` to
turn it on (Chapter 1).

## Random numbers

The AI rolls dice in several places. kDOOM uses the C library's `rand`, which
returns a pseudo-random integer from 0 to `RAND_MAX` `[C11 7.22.2.1]`. Taking
`rand() % 256` gives a number from 0 to 255, the same range as Doom's `P_Random`,
which steps through a fixed 256-entry table `[DOOM m_random.c:57]`. Because the
numbers differ, kDOOM cannot replay Doom demos (README, "Not implemented").

The helpers from Chapter 12 are used here:

- `roll(damage, dice)` returns `damage * (1 + rand() % dice)`: for an Imp claw,
  `roll(3, 8)` is 3, 6, 9, ... or 24.
- `spread(max)` returns a random offset between about `-max` and `+max` radians,
  more often near 0, like Doom's `P_Random() - P_Random()`.
- `dist(a, b)` is the straight-line distance on the map, and `angle_to(a, b)` the
  direction from `a` to `b` in radians.

## What kDOOM deliberately leaves out

The README's "Not implemented" section lists the simplified monsters. Here is how
each one shows up in this chapter's code, plus the AI shortcuts the README does not
spell out:

| Original Doom | kDOOM |
|---------------|-------|
| Monsters hear gunfire through open sectors (`P_NoiseAlert`, `P_RecursiveSound` `[DOOM p_enemy.c:106]` `[DOOM p_enemy.c:159]`) | A monster wakes only if it sees you (`look`) or sees you fire (`mobj_noise`, Chapter 14, calls `wake`) |
| Arch-vile: 20 damage plus a 70-point blast from a fire column `[DOOM p_enemy.c:1324]` `[DOOM p_enemy.c:1337]` | A single 20-point hitscan (`ATK_HITSCAN`, damage 20, dice 1) |
| Revenant missiles home in with `A_Tracer` `[DOOM p_enemy.c:1021]` | `atk_missile` fires a plain fireball |
| Mancubus fires two fireballs per volley `[DOOM p_enemy.c:1368]` | `atk_missile` fires one per fire frame |
| Lost Soul charges with `A_SkullAttack` `[DOOM p_enemy.c:1419]` | It is an `ATK_MELEE` monster and bites |
| Icon of Sin spits monster cubes (`A_BrainSpit` `[DOOM p_enemy.c:1901]`) | `ATK_NONE`: it never attacks |
| `threshold`: a monster keeps chasing one attacker for a while `[DOOM p_enemy.c:681]` | none |
| `MF_JUSTATTACKED`: never attack twice in a row `[DOOM p_enemy.c:716]` | none |
| Pain Elemental refuses when more than 20 Lost Souls exist `[DOOM p_enemy.c:1478]` | no limit |
| The body turns 45 degrees per `A_Chase` toward `movedir` `[DOOM p_enemy.c:695]` `[DOOM p_enemy.c:699]` | `mo->angle` snaps to `movedir` at once |
| `P_NewChaseDir` tries the direct route, then other directions, never the reverse unless forced `[DOOM p_enemy.c:363]` | `new_dir` picks a random direction near the target and tries it next tick |
| Monsters open doors 1, 32, 33 and 34 when blocked `[DOOM p_switch.c:309]` | `open_doors` tries only special 1 |
| `P_LookForPlayers` cycles through up to four players `[DOOM p_enemy.c:499]` | one player, `g_player.mo` |

None of these changes the feel of the shareware episode much, and every one removes
code. The rest of this chapter shows exactly what remains.

## The code

The first block holds the attack side: the melee range test, the five attack
handlers, the table that indexes them and the `attack` function that the fire frame
calls.

**src/mobj.c lines 460-536**
```c
/**
 * @brief Whether the target is within melee reach
 *
 * @param mo attacker with a target
 * @return true if close enough to hit
 */
static bool in_melee(const mobj_t *mo) {
  return dist(mo, mo->target) < MELEERANGE + mo->target->info->radius;
}

/**
 * @brief Melee attack against the target
 *
 * @param mo attacker
 */
static void atk_melee(mobj_t *mo) {
  sound_play(mo->info->snd[1], mo->x, mo->y);
  if (in_melee(mo))
    mobj_damage(mo->target, mo, roll(mo->info->damage, mo->info->dice));
}

/**
 * @brief Bullet attack against the target
 *
 * @param mo attacker
 */
static void atk_hitscan(mobj_t *mo) {
  sound_play(mo->info->snd[1], mo->x, mo->y);
  for (int i = 0; i < mo->info->shots; ++i)
    mobj_hitscan(mo, mo->angle + spread(0.39f), 2048.0f,
                 roll(mo->info->damage, mo->info->dice));
}

/**
 * @brief Projectile attack against the target
 *
 * @param mo attacker
 */
static void atk_missile(mobj_t *mo) {
  mobj_missile(mo, mo->info->missile, mo->angle, mo->target);
}

/**
 * @brief Pain elemental attack: spit out a lost soul
 *
 * @param mo attacker
 */
static void atk_spawn(mobj_t *mo) {
  float r = mo->info->radius + 20.0f;
  mobj_t *s = mobj_spawn(T_SKULL, mo->x + cosf(mo->angle) * r,
                         mo->y + sinf(mo->angle) * r, mo->z + 8.0f);
  if (!s)
    return;
  s->target = mo->target;
  mobj_set_seq(s, SEQ_CHASE);
}

// Attack handlers indexed by ATK_* kind.
static const attack_fn attacks[] = {NULL,      atk_hitscan, atk_missile,
                                    atk_melee, atk_missile, atk_spawn};

/**
 * @brief Perform the attack of an attack frame
 *
 * @param mo attacker
 */
static void attack(mobj_t *mo) {
  int atk = mo->info->attack;
  if (!mo->target || atk == ATK_NONE)
    return;
  mo->angle = angle_to(mo, mo->target) +
              (mo->target->flags & MF_SHADOW ? spread(0.79f) : 0.0f);
  if (atk == ATK_BOTH && in_melee(mo))
    atk = ATK_MELEE;
  attacks[atk](mo);
}

```

The second block holds the thinking side, from waking up to the per-tick dispatcher.

**src/mobj.c lines 619-759**
```c
/**
 * @brief Start chasing a target
 *
 * @param mo monster
 * @param target object to chase
 */
static void wake(mobj_t *mo, mobj_t *target) {
  mo->target = target;
  mo->reaction = 8;
  sound_play(mo->info->snd[0], mo->x, mo->y);
  mobj_set_seq(mo, SEQ_CHASE);
}

/**
 * @brief Idle monster: wake when the player comes into view
 *
 * @param mo monster
 */
static void look(mobj_t *mo) {
  mobj_t *p = g_player.mo;
  if (!p || p->health <= 0 || (g_tic + (int)(mo - g_mobjs)) % 8)
    return;
  if ((cosf(angle_to(mo, p) - mo->angle) > 0 || dist(mo, p) < MELEERANGE) &&
      mobj_sight(mo, p))
    wake(mo, p);
}

/**
 * @brief Decide whether to attack now
 *
 * @param mo monster
 * @return true if an attack started
 */
static bool try_attack(mobj_t *mo) {
  int atk = mo->info->attack;
  float d = dist(mo, mo->target);
  bool melee = (atk == ATK_MELEE || atk == ATK_BOTH) && in_melee(mo);
  bool ranged = atk != ATK_MELEE && atk != ATK_NONE && !mo->reaction &&
                rand() % 256 >= fminf(d - 64.0f, 200.0f);
  if ((melee || ranged) && mobj_sight(mo, mo->target))
    mobj_set_seq(mo, SEQ_ATTACK);
  return mo->seq == SEQ_ATTACK;
}

/**
 * @brief Pick a new walking direction toward the target
 *
 * @param mo monster
 */
static void new_dir(mobj_t *mo) {
  float a = angle_to(mo, mo->target) + (float)(rand() % 3 - 1) * M_PI / 4;
  if (rand() % 4 == 0)
    a += (float)(rand() % 8) * M_PI / 4;
  mo->movedir = roundf(a / (M_PI / 4)) * (M_PI / 4);
  mo->movecount = rand() % 16;
}

/**
 * @brief Flying monster: drift toward the target's height
 *
 * @param mo monster
 */
static void float_toward(mobj_t *mo) {
  float goal = mo->target->z + mo->target->info->height / 2 -
               mo->info->height / 2;
  mo->z += fmaxf(-4.0f, fminf(4.0f, goal - mo->z));
  mo->z = fmaxf(mo->sector->floor,
                fminf(mo->z, mo->sector->ceil - mo->info->height));
}

/**
 * @brief Open plain doors (special 1) a monster bumped into
 *
 * @param mo monster
 * @param x position it tried to move to
 * @param y position it tried to move to
 */
static void open_doors(mobj_t *mo, float x, float y) {
  for (int i = 0; i < g_map.num_lines; ++i)
    if (g_map.lines[i].special == 1 &&
        map_dist(&g_map.lines[i], x, y) < mo->info->radius + 1.0f)
      spec_use(&g_map.lines[i], mo);
}

/**
 * @brief Move a monster one step, triggering lines it crosses and opening
 *        doors it bumps into
 *
 * @param mo monster
 * @param x new x
 * @param y new y
 * @return true if it moved
 */
static bool step(mobj_t *mo, float x, float y) {
  float ox = mo->x, oy = mo->y;
  if (!mobj_try_move(mo, x, y))
    return open_doors(mo, x, y), false;
  spec_move(mo, ox, oy);
  return true;
}

/**
 * @brief Walk one tick, turning when blocked or bored
 *
 * @param mo monster
 */
static void walk(mobj_t *mo) {
  float sp = mo->info->speed;
  if (mo->flags & MF_FLOAT)
    float_toward(mo);
  if (--mo->movecount < 0 ||
      !step(mo, mo->x + cosf(mo->movedir) * sp, mo->y + sinf(mo->movedir) * sp))
    new_dir(mo);
  mo->angle = mo->movedir;
}

/**
 * @brief Chasing monster: attack or walk
 *
 * @param mo monster
 */
static void chase(mobj_t *mo) {
  mo->reaction -= mo->reaction > 0;
  if (!mo->target || mo->target->health <= 0)
    mobj_set_seq(mo, SEQ_SPAWN);
  else if (mo->tics != seq_tics[SEQ_CHASE] || !try_attack(mo))
    walk(mo);
}

/**
 * @brief Living monster: look for the player or chase
 *
 * @param mo monster
 */
static void monster_think(mobj_t *mo) {
  if (mo->seq == SEQ_SPAWN)
    look(mo);
  else if (mo->seq == SEQ_CHASE)
    chase(mo);
}

```

## Line by line

### `in_melee`: is the target within claw reach?

```c
/**
 * @brief Whether the target is within melee reach
 *
```

`/**` opens a **Doxygen** comment block, the documentation format used above every
function in kDOOM (Preamble 23). `@brief` is the one-line summary. The lone ` *`
is a blank line inside the comment, separating the summary from the details.

```c
 * @param mo attacker with a target
 * @return true if close enough to hit
 */
```

`@param` documents a parameter and `@return` the result. "with a target" is a
promise the caller must keep: the function reads `mo->target` without checking it
for `NULL`. `*/` closes the comment.

```c
static bool in_melee(const mobj_t *mo) {
```

`static` gives the function **internal linkage**: it is visible only inside
`mobj.c` `[C11 6.2.2]`. It returns `bool` (true or false, from `<stdbool.h>`
`[C11 7.18]`). The parameter is a pointer to a `const mobj_t`: the function promises
not to change the monster `[C11 6.7.3]`.

```c
  return dist(mo, mo->target) < MELEERANGE + mo->target->info->radius;
}

```

`dist` is the map-plane distance from Chapter 12. `MELEERANGE` is `64.0f`
(`src/mobj.c` line 41, Chapter 12). The test adds the **target's** radius, because
distance is measured between centres: a claw reaches 64 units past the edge of the
victim. For the player (radius 16) the limit is 80 units. Example: a Demon at
(60, 40) and the player at (0, 0) are `hypotf(60, 40)` = 72.1 units apart; 72.1 < 80,
so the Demon can bite.

`<` yields the `int` 1 or 0 `[C11 6.5.8]`, which becomes `true` or `false` on return.

Doom's `P_CheckMeleeRange` uses `MELEERANGE - 20*FRACUNIT + pl->info->radius`, which
is 60 units for the player, and also checks sight `[DOOM p_enemy.c:174]`. kDOOM
allows 20 more units and leaves the sight test to `try_attack`. The closing `}` ends
the function and the blank line separates it from the next one.

### `atk_melee`: claw, bite or punch

```c
/**
 * @brief Melee attack against the target
 *
 * @param mo attacker
 */
```

The documentation block: one parameter, no return value (the function is `void`).

```c
static void atk_melee(mobj_t *mo) {
  sound_play(mo->info->snd[1], mo->x, mo->y);
```

`mo` is not `const` this time, because it is passed as the source to `mobj_damage`,
whose source parameter is a plain (non-`const`) `mobj_t *` (Chapter 11). `snd[1]` is the **attack sound** column of the thing table
(sight, attack, pain, death; Chapter 10). For a Demon it is `"SGTATK"`, for an Imp
`"CLAW"`. `sound_play` (Chapter 25) plays it from the attacker's position; a `NULL`
name plays nothing.

```c
  if (in_melee(mo))
    mobj_damage(mo->target, mo, roll(mo->info->damage, mo->info->dice));
}
```

The monster decided to attack a few ticks ago, when its attack sequence started.
By the fire frame the player may have backed away, so the range is tested again;
a miss still makes the swing sound. On a hit, `roll(damage, dice)` computes
`damage * (1 .. dice)`. A Demon has damage 4, dice 10, so it bites for 4 to 40,
exactly Doom's `((P_Random()%10)+1)*4` `[DOOM p_enemy.c:945]`. An Imp's claw,
damage 3 dice 8, does 3 to 24 like `(P_Random()%8+1)*3` `[DOOM p_enemy.c:924]`.
`mobj_damage(target, source, amount)` is Chapter 14's damage function; passing `mo`
as the source lets the victim fight back.

```c

```

The blank line after the closing brace separates functions.

### `atk_hitscan`: bullets

```c
/**
 * @brief Bullet attack against the target
 *
 * @param mo attacker
 */
static void atk_hitscan(mobj_t *mo) {
```

A **hitscan** attack is an instant bullet: no projectile flies; a line is traced and
whatever it meets first is hit in the same tick (Chapter 14).

```c
  sound_play(mo->info->snd[1], mo->x, mo->y);
  for (int i = 0; i < mo->info->shots; ++i)
```

The gun sound plays once (`"PISTOL"` for the Zombieman, `"SHOTGN"` for the
Shotgun Guy). Then a `for` loop `[C11 6.8.5.3]` fires `shots` bullets: 1 for most
monsters, 3 for the Shotgun Guy and the Spider Mastermind, matching Doom's three
`P_LineAttack` calls in `A_SPosAttack` `[DOOM p_enemy.c:821]`.

```c
    mobj_hitscan(mo, mo->angle + spread(0.39f), 2048.0f,
                 roll(mo->info->damage, mo->info->dice));
}
```

`mobj_hitscan(shooter, angle, range, damage)` is from Chapter 14. The angle is the
facing set by `attack` plus a random spread of up to 0.39 radians (about 22
degrees) either way. Doom adds `(P_Random()-P_Random())<<20` to a 32-bit angle
`[DOOM p_enemy.c:816]`; the largest value, 255 << 20, is 255/4096 of a full turn,
which is 0.391 radians, so `spread(0.39f)` reproduces it. The range 2048 is Doom's
`MISSILERANGE`, `32*64` units `[DOOM p_local.h:58]`. The damage `roll(3, 5)` is
3 to 15 per bullet, Doom's `((P_Random()%5)+1)*3` `[DOOM p_enemy.c:817]`. The
argument list continues on a second line; the two lines are one statement.

```c

```

Blank line between functions.

### `atk_missile`: fireballs and rockets

```c
/**
 * @brief Projectile attack against the target
 *
 * @param mo attacker
 */
static void atk_missile(mobj_t *mo) {
  mobj_missile(mo, mo->info->missile, mo->angle, mo->target);
}
```

`mobj_missile(shooter, type, angle, dest)` (Chapter 14) spawns a projectile of the
type in the table's `missile` column (`T_BAL1` for the Imp, `T_ROCKET` for the
Cyberdemon, ...) and launches it along `mo->angle`, tilted up or down so it heads
for the middle of `dest`. This is a whole attack in one line, which is why the
Revenant's fireball (`T_FATB`) cannot home in and the Mancubus fires one fireball
per fire frame instead of two (see the table of simplifications).

```c

```

Blank line between functions.

### `atk_spawn`: the Pain Elemental spits a Lost Soul

```c
/**
 * @brief Pain elemental attack: spit out a lost soul
 *
 * @param mo attacker
 */
static void atk_spawn(mobj_t *mo) {
```

Only one monster uses `ATK_SPAWN`: the Pain Elemental (DoomEd 71).

```c
  float r = mo->info->radius + 20.0f;
```

`r` is how far in front of the Pain Elemental's centre the new Lost Soul appears:
its own radius (31) plus 20, so 51 units. `20.0f` is a `float` constant (the `f`
suffix) `[C11 6.4.4.2]`. Doom uses `4 + 3*(31+16)/2`, about 74.5 units
`[DOOM p_enemy.c:1485]`.

```c
  mobj_t *s = mobj_spawn(T_SKULL, mo->x + cosf(mo->angle) * r,
                         mo->y + sinf(mo->angle) * r, mo->z + 8.0f);
```

`cosf` and `sinf` give the x and y parts of a unit step in the facing direction
`[C11 7.12.4.5]` `[C11 7.12.4.6]`. Worked example: a Pain Elemental at (100, 200),
z = 40, facing angle 0 (east). `cosf(0)` is 1 and `sinf(0)` is 0, so the Lost Soul
appears at (151, 200), z = 48. Facing north (pi / 2) it would appear at (100, 251).
`mobj_spawn` (Chapter 12) returns the new object or `NULL` if the pool of 2048
objects is full. `T_SKULL` is 3006, the Lost Soul's type (Chapter 10).

```c
  if (!s)
    return;
```

If no object could be made, give up quietly. `!s` is 1 when `s` is a null pointer
`[C11 6.5.3.3]`.

```c
  s->target = mo->target;
  mobj_set_seq(s, SEQ_CHASE);
}
```

The new Lost Soul inherits its parent's target and starts in the chase sequence,
so it skips the idle state and flies straight at the player. Doom instead calls
`A_SkullAttack` to launch it as a charging projectile `[DOOM p_enemy.c:1450]`; in
kDOOM the Lost Soul simply chases and bites. Doom also kills the new skull at once
if it is spawned inside a wall, and refuses when more than 20 skulls are alive
`[DOOM p_enemy.c:1478]`; kDOOM does neither.

```c

```

Blank line before the table.

### `attacks[]`: a table of functions

```c
// Attack handlers indexed by ATK_* kind.
static const attack_fn attacks[] = {NULL,      atk_hitscan, atk_missile,
                                    atk_melee, atk_missile, atk_spawn};
```

A **function pointer** is a variable that holds the address of a function, so the
function can be chosen at run time. `attack_fn` was declared in Chapter 12 as
`typedef void (*attack_fn)(mobj_t *mo);`: a pointer to a function that takes an
`mobj_t *` and returns nothing `[C11 6.7.6.3]` `[C11 6.7.8]`.

`attacks` is an array of six such pointers. The empty `[]` lets the compiler count
the initializers `[C11 6.7.9]`. In an initializer, a function name like
`atk_hitscan` turns into a pointer to that function. The order matches the `ATK_*`
enumeration in `info.h`, whose constants are 0, 1, 2, ... in order
`[C11 6.7.2.2]`:

| Index | Constant | Handler |
|-------|----------|---------|
| 0 | `ATK_NONE` | `NULL` (never called) |
| 1 | `ATK_HITSCAN` | `atk_hitscan` |
| 2 | `ATK_MISSILE` | `atk_missile` |
| 3 | `ATK_MELEE` | `atk_melee` |
| 4 | `ATK_BOTH` | `atk_missile` |
| 5 | `ATK_SPAWN` | `atk_spawn` |

`ATK_BOTH` points to `atk_missile`. That is the ranged half of "both"; `attack`
switches to the melee half when the target is close. `static const` makes the table
private to the file and read-only. The `//` comment above it follows the style rule
that every file-scope variable is commented.

```c

```

Blank line.

### `attack`: run the attack of a fire frame

```c
/**
 * @brief Perform the attack of an attack frame
 *
 * @param mo attacker
 */
static void attack(mobj_t *mo) {
```

`enter_frame` (Chapter 12) calls this when an attack sequence shows a frame that
fires.

```c
  int atk = mo->info->attack;
  if (!mo->target || atk == ATK_NONE)
    return;
```

Copy the monster's attack kind into a local variable, because the next lines may
change it. If the monster has no target (the target was removed, Chapter 12's
`mobj_remove` clears every pointer to it) or no attack at all (the Commander Keen
doll and the Icon of Sin), do nothing. `||` stops at the first true operand
`[C11 6.5.14]`.

```c
  mo->angle = angle_to(mo, mo->target) +
              (mo->target->flags & MF_SHADOW ? spread(0.79f) : 0.0f);
```

Turn to face the target, like Doom's `A_FaceTarget` `[DOOM p_enemy.c:782]`. If the
target has `MF_SHADOW` (the player carrying the partial invisibility power-up; see
`src/player.c` line 611, or a Spectre being attacked by another monster), add a
random error of up to 0.79 radians, about 45 degrees, either way. Doom adds
`(P_Random()-P_Random())<<21` `[DOOM p_enemy.c:795]`; 255 << 21 is 255/2048 of a
turn, 0.782 radians.

Precedence: `&` binds tighter than `?:`, so the condition is
`(flags & MF_SHADOW)` `[C11 6.5.10]` `[C11 6.5.15]`. Only one of the two branches
is evaluated, so `rand` is not called for a visible target `[C11 6.5.15]`.

Worked example: monster at (0, 0), player at (100, 100). `angle_to` is
`atan2f(100, 100)` = 0.785 radians (45 degrees). If the player is invisible and
`spread` returns -0.5, the monster faces 0.285 radians (16 degrees) and its bullets,
spread another 0.39 around that, will likely miss.

```c
  if (atk == ATK_BOTH && in_melee(mo))
    atk = ATK_MELEE;
```

A monster with both attacks (Imp, Cacodemon, Baron, Hell Knight, Revenant) uses its
melee attack when the target is within reach, otherwise its missile, exactly like
`A_TroopAttack`: melee if `P_CheckMeleeRange`, else `P_SpawnMissile`
`[DOOM p_enemy.c:913]` `[DOOM p_enemy.c:931]`. `&&` evaluates `in_melee` only for
`ATK_BOTH` monsters `[C11 6.5.13]`.

```c
  attacks[atk](mo);
}
```

Index the table and call the function found there with `mo` `[C11 6.5.2.1]`
`[C11 6.5.2.2]`. For an Imp at 300 units this is `attacks[4](mo)`, which is
`atk_missile(mo)`; at 50 units `atk` became 3 and this is `atk_melee(mo)`.

```c

```

The blank line that ends the first block. (Lines 537-618, the frame machinery, are in
Chapter 12.)

### `wake`: start chasing

```c
/**
 * @brief Start chasing a target
 *
 * @param mo monster
 * @param target object to chase
 */
static void wake(mobj_t *mo, mobj_t *target) {
```

Called by `look` when a monster sees the player, and by `mobj_noise` (Chapter 14)
when the player fires within a monster's sight.

```c
  mo->target = target;
  mo->reaction = 8;
```

Remember whom to chase, and set the reaction time to 8 ticks so the first ranged
attack is delayed (see "Reaction time" above).

```c
  sound_play(mo->info->snd[0], mo->x, mo->y);
  mobj_set_seq(mo, SEQ_CHASE);
}
```

`snd[0]` is the **sight sound**: `"POSIT1"` for a Zombieman, `"BGSIT1"` for an Imp,
`NULL` (silence) for a Lost Soul. Doom picks one of three Zombieman sight sounds at
random `[DOOM p_enemy.c:640]`; kDOOM always plays the one in the table.
`mobj_set_seq` (Chapter 12) switches to the running animation; from the next tick
`monster_think` calls `chase`.

```c

```

Blank line.

### `look`: idle monsters watch for the player

```c
/**
 * @brief Idle monster: wake when the player comes into view
 *
 * @param mo monster
 */
static void look(mobj_t *mo) {
  mobj_t *p = g_player.mo;
```

`g_player` is the global player record (Chapter 16) and `.mo` its map object, the
player's body. `p` is a short local name for it.

```c
  if (!p || p->health <= 0 || (g_tic + (int)(mo - g_mobjs)) % 8)
    return;
```

Three reasons to do nothing this tick:

1. `!p`: there is no player body (for example while a map loads).
2. `p->health <= 0`: the player is dead; monsters stop noticing.
3. The **stagger** test. `mo - g_mobjs` subtracts two pointers into the same array,
   which gives the slot index of `mo` `[C11 6.5.6]`; the cast `(int)` turns it from
   `ptrdiff_t` into `int` `[C11 6.5.4]`. `g_tic` is the tick counter (Chapter 33).
   `% 8` is the remainder after dividing by 8 `[C11 6.5.5]`. The `if` treats any
   non-zero remainder as true, so each monster looks only on one tick in eight.

Worked example: a monster in slot 5 looks when `g_tic + 5` is a multiple of 8, so on
ticks 3, 11, 19, ...; a monster in slot 6 looks on ticks 2, 10, 18, .... The
expensive sight checks are spread over the ticks instead of all happening at once.
Eight ticks is 0.23 seconds, close to Doom's 10-tic idle frames.

```c
  if ((cosf(angle_to(mo, p) - mo->angle) > 0 || dist(mo, p) < MELEERANGE) &&
      mobj_sight(mo, p))
    wake(mo, p);
}
```

`angle_to(mo, p) - mo->angle` is the angle between where the monster faces and where
the player is. Its cosine is positive when that angle is less than 90 degrees either
way, so the monster sees a 180-degree half-circle in front of it. Example: the
monster faces east (0). If the player is at angle 1.2 radians (69 degrees),
`cosf(1.2)` = 0.362 > 0: in view. At 2.0 radians (115 degrees), `cosf(2.0)` = -0.416:
behind it. Using the cosine avoids worrying about angles wrapping past 2 pi.

The `|| dist(mo, p) < MELEERANGE` part lets a monster notice a player who is within
64 units even behind its back. Both rules come from `P_LookForPlayers`: an angle
between 90 and 270 degrees is "behind back" unless the distance is at most
`MELEERANGE` `[DOOM p_enemy.c:543]` `[DOOM p_enemy.c:548]`.

Finally `mobj_sight` (Chapter 14) checks that no wall is between them. It is the
most expensive test, so it comes last: `&&` skips it when the angle test fails
`[C11 6.5.13]`. If all pass, `wake`.

Doom's `A_Look` first checks a "sound target" stored in the sector by gunfire
`[DOOM p_enemy.c:604]`. kDOOM has no sound propagation (README), so `look` only uses
sight.

```c

```

Blank line.

### `try_attack`: decide to attack now

```c
/**
 * @brief Decide whether to attack now
 *
 * @param mo monster
 * @return true if an attack started
 */
static bool try_attack(mobj_t *mo) {
```

Called by `chase` once per running frame. Returns `true` if it started the attack
sequence, so that `chase` does not also walk.

```c
  int atk = mo->info->attack;
  float d = dist(mo, mo->target);
```

The attack kind and the distance to the target, kept in locals because both are used
twice.

```c
  bool melee = (atk == ATK_MELEE || atk == ATK_BOTH) && in_melee(mo);
```

A melee attack is possible if the monster has one (`ATK_MELEE` or `ATK_BOTH`) and the
target is within reach. Doom tests `meleestate && P_CheckMeleeRange`
`[DOOM p_enemy.c:725]` `[DOOM p_enemy.c:726]`.

```c
  bool ranged = atk != ATK_MELEE && atk != ATK_NONE && !mo->reaction &&
                rand() % 256 >= fminf(d - 64.0f, 200.0f);
```

A ranged attack is possible if the monster has one (anything except `ATK_MELEE` and
`ATK_NONE`), its reaction time has run out, and a dice roll succeeds. The roll is
Doom's `P_CheckMissileRange`: take the distance minus 64, cap it at 200, and fail if
a random number from 0 to 255 is below it `[DOOM p_enemy.c:216]`
`[DOOM p_enemy.c:246]` `[DOOM p_enemy.c:252]`. `fminf` returns the smaller of two
floats `[C11 7.12.12.3]`; the `int` from `rand() % 256` is converted to `float` for
the comparison `[C11 6.3.1.8]`. The roll is evaluated last, so no random number is
used unless the earlier conditions hold `[C11 6.5.13]`.

Worked examples (the chance that one roll succeeds):

| Distance `d` | `d - 64` | Limit after `fminf` | Rolls that pass | Chance |
|--------------|----------|---------------------|-----------------|--------|
| 50 | -14 | -14 | all 256 | 100% |
| 100 | 36 | 36 | 36..255, 220 values | 220 / 256 = 85.9% |
| 400 | 336 | 200 | 200..255, 56 values | 56 / 256 = 21.9% |

Close monsters fire almost every time; far ones hold back. Doom refines this per
monster (more aggressive with no melee attack `[DOOM p_enemy.c:220]`, special rules
for the Arch-vile, Revenant, Cyberdemon, Spider Mastermind and Lost Soul); kDOOM uses
one rule for all.

```c
  if ((melee || ranged) && mobj_sight(mo, mo->target))
    mobj_set_seq(mo, SEQ_ATTACK);
```

If either attack is possible and the target is visible, start the attack sequence.
`mobj_set_seq` runs frame 0 at once; if frame 0 is a fire frame (the Lost Soul's
attack sequence `"cd"` starts with a lowercase letter), `attack` runs right now.

```c
  return mo->seq == SEQ_ATTACK;
}
```

Report whether the monster is now attacking. Checking `mo->seq` rather than the
condition is safe even if `mobj_set_seq` returned early because the sequence was
missing.

```c

```

Blank line.

### `new_dir`: choose a walking direction

```c
/**
 * @brief Pick a new walking direction toward the target
 *
 * @param mo monster
 */
static void new_dir(mobj_t *mo) {
```

Called by `walk` when the monster is blocked or has walked long enough in one
direction.

```c
  float a = angle_to(mo, mo->target) + (float)(rand() % 3 - 1) * M_PI / 4;
```

Start from the direction to the target and add -45, 0 or +45 degrees:
`rand() % 3` is 0, 1 or 2; minus 1 gives -1, 0 or +1; times pi / 4. The cast to
`float` happens first; multiplying by the `double` constant `M_PI` then makes the
arithmetic `double`, and the result is converted back to `float` when stored in `a`
`[C11 6.3.1.8]`. This random wobble is what makes monsters zig-zag instead of
walking in a straight line.

```c
  if (rand() % 4 == 0)
    a += (float)(rand() % 8) * M_PI / 4;
```

One time in four, add a further 0 to 7 eighths of a turn: a completely random
direction. This helps a monster walk around an obstacle that the direct route keeps
hitting.

```c
  mo->movedir = roundf(a / (M_PI / 4)) * (M_PI / 4);
```

Snap to the nearest multiple of 45 degrees. `a / (pi/4)` counts eighths of a turn;
`roundf` rounds to the nearest whole number, halves away from zero
`[C11 7.12.9.6]`; multiplying back gives the angle.

Worked example: the monster is at (0, 0) and the target at (100, 30).
`angle_to` is `atan2f(30, 100)` = 0.2915 radians (16.7 degrees).

| `rand() % 3 - 1` | `a` | `a / 0.7854` | rounded | `movedir` |
|------------------|-----|--------------|---------|-----------|
| -1 | -0.4939 | -0.629 | -1 | -0.7854 (south-east) |
| 0 | 0.2915 | 0.371 | 0 | 0 (east) |
| +1 | 1.0769 | 1.371 | 1 | 0.7854 (north-east) |

In Doom a positive y is north, so -45 degrees is south-east.

```c
  mo->movecount = rand() % 16;
}
```

Walk 0 to 15 more ticks before choosing again; `walk` decrements this. Doom's
`P_TryWalk` sets `movecount` to `P_Random()&15`, the same range
`[DOOM p_enemy.c:356]`. Unlike Doom's `P_NewChaseDir`, which tries several
directions and rejects ones that are blocked or turn the monster around
`[DOOM p_enemy.c:379]`, `new_dir` does not test the new direction. If it is blocked,
the next tick's `step` fails and `walk` simply calls `new_dir` again.

```c

```

Blank line.

### `float_toward`: flying monsters change height

```c
/**
 * @brief Flying monster: drift toward the target's height
 *
 * @param mo monster
 */
static void float_toward(mobj_t *mo) {
```

Used by monsters with `MF_FLOAT`: the Cacodemon, the Pain Elemental and the Lost
Soul. They ignore gravity and move up and down by themselves.

```c
  float goal = mo->target->z + mo->target->info->height / 2 -
               mo->info->height / 2;
```

`goal` is the height of the monster's feet that would put its middle level with the
target's middle. `z` is the height of an object's feet (Chapter 11). Example: the
player stands at z = 0 with height 56, its middle at 28; a Cacodemon is 56 tall, so
its goal is 0 + 28 - 28 = 0.

```c
  mo->z += fmaxf(-4.0f, fminf(4.0f, goal - mo->z));
```

Move toward the goal, but at most 4 units per tick. `goal - mo->z` is the full
distance; `fminf(4, ...)` caps it at +4 and `fmaxf(-4, ...)` at -4
`[C11 7.12.12.2]` `[C11 7.12.12.3]`. Example: a Cacodemon at z = 40 with goal 0 has
`goal - z` = -40, clamped to -4, so it moves to 36, then 32, and reaches 0 after 10
ticks. When it is only 2.5 units away it moves exactly 2.5 and stops. Doom moves a
floater by `FLOATSPEED`, `FRACUNIT*4`, also 4 units `[DOOM p_local.h:30]`, but only
when the target is fairly close relative to the height difference
`[DOOM p_mobj.c:273]` `[DOOM p_mobj.c:276]`.

```c
  mo->z = fmaxf(mo->sector->floor,
                fminf(mo->z, mo->sector->ceil - mo->info->height));
}
```

Keep the monster inside its sector: its head may not go above the ceiling
(`ceil - height`), and its feet may not go below the floor. Example: in a room with
floor 0 and ceiling 128 a Cacodemon (height 56) can float between z = 0 and z = 72.

```c

```

Blank line.

### `open_doors`: monsters open plain doors

```c
/**
 * @brief Open plain doors (special 1) a monster bumped into
 *
 * @param mo monster
 * @param x position it tried to move to
 * @param y position it tried to move to
 */
static void open_doors(mobj_t *mo, float x, float y) {
```

Called by `step` when a move failed. A **linedef special** is the action number
stored on a map line (Chapter 20); special 1 is the plain "DR" door that opens when
used and closes again after a wait.

```c
  for (int i = 0; i < g_map.num_lines; ++i)
    if (g_map.lines[i].special == 1 &&
        map_dist(&g_map.lines[i], x, y) < mo->info->radius + 1.0f)
```

Loop over every linedef of the map (`g_map`, Chapter 7). A line qualifies if its
special is 1 and the position the monster tried to reach is within its radius plus
one unit of the line; `map_dist` (Chapter 9) is the shortest distance from a point
to a line segment. Example: a Zombieman (radius 20) that tried to step to a point
18 units from a door line touches it (18 < 21).

```c
      spec_use(&g_map.lines[i], mo);
}
```

`spec_use(line, who)` (Chapter 24) runs the line's "use" action as if `mo` pressed
the use key, so the door starts opening. Doom does the same through
`P_UseSpecialLine` when a monster's move is blocked `[DOOM p_enemy.c:321]`, and lets
monsters open doors 1, 32, 33 and 34 `[DOOM p_switch.c:309]`. kDOOM only tries
special 1 here, so locked doors stay shut for monsters.

```c

```

Blank line.

### `step`: move one step and trigger lines

```c
/**
 * @brief Move a monster one step, triggering lines it crosses and opening
 *        doors it bumps into
 *
```

The `@brief` text continues on a second line, indented to line up with the first.

```c
 * @param mo monster
 * @param x new x
 * @param y new y
 * @return true if it moved
 */
static bool step(mobj_t *mo, float x, float y) {
```

The parameters are the position to move to.

```c
  float ox = mo->x, oy = mo->y;
```

Remember the old position; it is needed to find which lines the move crossed.

```c
  if (!mobj_try_move(mo, x, y))
    return open_doors(mo, x, y), false;
```

`mobj_try_move` (Chapter 13) moves the object if nothing blocks the new position and
returns `false` otherwise. If the move fails, try to open a door there and return
`false`. The return expression uses the **comma operator**: the left operand
`open_doors(...)` is evaluated first as a `void` expression, then the right operand
`false` is the value of the whole expression `[C11 6.5.17]`. It fits "do this, then
return that" into one line, keeping the function within the 8-line limit.

```c
  spec_move(mo, ox, oy);
  return true;
}
```

The move succeeded. `spec_move(who, old x, old y)` (Chapter 24) fires the walk-over
specials of every line crossed between the old and new positions, if monsters may
use them (for example monster-only teleporters and some lifts). Doom does the same
inside `P_TryMove` for every object `[DOOM p_map.c:507]`.

Notice what `step` does not do: it never changes `mo->z`. `mobj_try_move` updates
only `x`, `y` and `sector`. The height is fixed afterwards by `think` (Chapter 12,
`src/mobj.c` line 787): right after `monster_think` returns, a living monster without
`MF_FLOAT` gets `z` set to the floor of the sector it now stands in, so a walking
monster follows stairs and lifts and the step-height test in `blocking` (Chapter 13) is
always measured from the floor under its feet. A floater keeps its `z` there and changes
it only in `float_toward`. Doom does the same: it sets `z` to the floor height after
every successful `P_Move` of a non-floating monster `[DOOM p_enemy.c:330-331]`.

```c

```

Blank line.

### `walk`: one tick of walking

```c
/**
 * @brief Walk one tick, turning when blocked or bored
 *
 * @param mo monster
 */
static void walk(mobj_t *mo) {
  float sp = mo->info->speed;
```

`sp` is the monster's speed in units per tick from the thing table: 2 for a
Zombieman, 5 for a Demon, 2.7 for a Cacodemon.

```c
  if (mo->flags & MF_FLOAT)
    float_toward(mo);
```

Flying monsters first adjust their height. `&` tests the flag bit `[C11 6.5.10]`.
Note that `kill` (Chapter 14) clears `MF_FLOAT`, so only living floaters do this.

```c
  if (--mo->movecount < 0 ||
      !step(mo, mo->x + cosf(mo->movedir) * sp, mo->y + sinf(mo->movedir) * sp))
    new_dir(mo);
```

First count down `movecount`. The prefix `--` decrements before the value is used
`[C11 6.5.3.1]`, so a count of 0 becomes -1 and the test is true: the monster is
"bored" and chooses a new direction without moving this tick. Otherwise `||`
evaluates the right side `[C11 6.5.14]`: try to step `sp` units along `movedir`. If
that fails (wall, ledge, other monster), choose a new direction.

Worked example: a Zombieman at (0, 0), `movedir` pi / 4, speed 2.
`cosf(0.7854) * 2` = 1.414 and `sinf(0.7854) * 2` = 1.414, so it tries
(1.414, 1.414): exactly 2 units along the diagonal.

This is Doom's `if (--actor->movecount<0 || !P_Move (actor)) P_NewChaseDir (actor);`
`[DOOM p_enemy.c:764]`.

```c
  mo->angle = mo->movedir;
}
```

Face the walking direction, so the renderer draws the matching sprite rotation.
Doom turns the body 45 degrees per step toward `movedir` `[DOOM p_enemy.c:699]`;
kDOOM turns at once.

```c

```

Blank line.

### `chase`: attack or walk

```c
/**
 * @brief Chasing monster: attack or walk
 *
 * @param mo monster
 */
static void chase(mobj_t *mo) {
```

Runs every tick for a living monster in `SEQ_CHASE`.

```c
  mo->reaction -= mo->reaction > 0;
```

Count the reaction time down to 0 without going negative. `mo->reaction > 0` is the
`int` 1 when true and 0 when false `[C11 6.5.8]`, and `-=` subtracts that from
`reaction` `[C11 6.5.16.2]`. 8 becomes 7, ..., 1 becomes 0, and 0 stays 0.

```c
  if (!mo->target || mo->target->health <= 0)
    mobj_set_seq(mo, SEQ_SPAWN);
```

If there is nothing left to chase, go back to idle; `look` will find the player again
if they are still around. Doom looks for another player first and then returns to
the spawn state `[DOOM p_enemy.c:708]` `[DOOM p_enemy.c:711]`.

```c
  else if (mo->tics != seq_tics[SEQ_CHASE] || !try_attack(mo))
    walk(mo);
}
```

`seq_tics[SEQ_CHASE]` is 4 (Chapter 12): every running frame lasts 4 ticks. `think`
(Chapter 12) calls `monster_think` before `animate`, so `mo->tics` equals 4 on
exactly one tick of each frame, the first. Only on that tick does `try_attack` get a
chance; on the other three `||` stops at the first operand and the monster walks.
If `try_attack` declines, the monster walks too. If it starts an attack, it does not
walk this tick.

Example timeline for a Zombieman running at distance 400 with `reaction` already 0:

| Tick | `tics` before `animate` | Action |
|------|-------------------------|--------|
| 0 | 4 | `try_attack`: 21.9% chance to fire, else walk |
| 1 | 3 | walk |
| 2 | 2 | walk |
| 3 | 1 | walk, then `animate` moves to the next frame (`tics` = 4) |
| 4 | 4 | `try_attack` again |

This mirrors Doom, where `A_Chase` (and with it the attack checks) runs once per
running frame.

```c

```

Blank line.

### `monster_think`: the per-tick dispatcher

```c
/**
 * @brief Living monster: look for the player or chase
 *
 * @param mo monster
 */
static void monster_think(mobj_t *mo) {
```

`think` (Chapter 12) calls this every tick for an object with `MF_COUNTKILL` and
health above 0, that is, a living monster.

```c
  if (mo->seq == SEQ_SPAWN)
    look(mo);
  else if (mo->seq == SEQ_CHASE)
    chase(mo);
}
```

Idle monsters look; running monsters chase. In `SEQ_ATTACK` and `SEQ_PAIN` the
monster does nothing on its own: its animation plays out, the fire frame calls
`attack`, and `seq_end` returns it to `SEQ_CHASE`. The `if ... else if` chain is
two `if` statements `[C11 6.8.4.1]`.

```c

```

The blank line that ends the block. Line 760 starts `init`, which belongs to
Chapter 12.

## How it fits

```
game_tick (Ch. 33)
  mobj_tick_all (Ch. 12)
    think (Ch. 12)
      monster_think            <- living monsters only
        look -> mobj_sight (Ch. 14) -> wake
        chase -> try_attack -> mobj_sight, mobj_set_seq(SEQ_ATTACK)
              -> walk -> float_toward
                      -> step -> mobj_try_move (Ch. 13)
                              -> spec_move (Ch. 24)  or  open_doors -> spec_use (Ch. 24)
                      -> new_dir
      animate (Ch. 12) -> next_frame -> enter_frame
        -> attack (fire frame) -> atk_hitscan -> mobj_hitscan (Ch. 14)
                               -> atk_missile -> mobj_missile (Ch. 14)
                               -> atk_melee   -> mobj_damage  (Ch. 14)
                               -> atk_spawn   -> mobj_spawn   (Ch. 12)
player fires (Ch. 18) -> mobj_noise (Ch. 14) -> wake
```

- **Called by:** `think` (Chapter 12) calls `monster_think`; `enter_frame`
  (Chapter 12) calls `attack`; `mobj_noise` (Chapter 14) calls `wake`. Nothing
  outside `mobj.c` calls these functions directly: they are all `static`.
- **Calls:** the movement code of Chapter 13 (`mobj_try_move`), the sight, shot and
  damage code of Chapter 14 (`mobj_sight`, `mobj_hitscan`, `mobj_missile`,
  `mobj_damage`), the specials (`spec_move`, `spec_use`, Chapter 24), sounds
  (`sound_play`, Chapter 25) and the map (`g_map`, `map_dist`, Chapters 7 and 9).
- **Reads:** every AI number comes from the thing table of Chapter 10: `speed`,
  `attack`, `damage`, `dice`, `shots`, `missile`, `snd[0]`, `snd[1]` and the
  `MF_FLOAT`, `MF_COUNTKILL` and `MF_SHADOW` flags. To make a monster faster, more
  accurate or deadlier you edit its row, not this code.

## Checkpoint

1. Compile `src/mobj.c` on its own to check this chapter's code. From the project
   folder:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include -c src/mobj.c -o mobj.o
   ```

   It prints nothing: no errors, no warnings. Delete `mobj.o` afterwards.
2. Build and run the full game:

   ```sh
   make
   make run
   ```

   `make` builds `kdoom.exe` (on Linux and macOS, `kdoom`); `make run` starts E1M1
   of `wad/doom1.wad`.
3. Watch the AI:
   - Walk into view of the first Zombiemen. Each one shouts when it sees
     you (that is `wake`), but not if you approach from behind, unless you get
     within 64 units.
   - They run toward you in short diagonal and straight runs (`new_dir`, `walk`),
     and fire about a quarter of a second after waking (`reaction`).
   - Far away they fire less often than up close (`try_attack`).
   - Stand behind a plain door: a monster that bumps into it opens it
     (`open_doors`).
   - Find an Imp: it claws you when you stand next to it and throws fireballs from
     a distance (`ATK_BOTH`).
   - If a map you play has a Cacodemon, watch it float up or down to your height as
     it approaches (`float_toward`).
   - If you find a blur sphere (partial invisibility), pick it up: monster shots go
     noticeably wide (`MF_SHADOW` in `attack`).
4. Try the command-line options: `kdoom -warp 1 1 -skill 4` spawns the things marked
   for the hard skills (skill filtering, Chapter 33), and `kdoom -warp 1 1 -nomonsters` leaves them
   all out, so nothing in this chapter runs.

You can now explain how every monster decides to wake, walk, turn, open a door and
attack, and how each decision compares with the original Doom.

## Exercises

1. A Baron of Hell (radius 24) attacks the player (radius 16). Up to what distance
   between their centres does it use its claw instead of a fireball?
2. A Zombieman is 264 units from the player and its reaction time is 0. What is the
   chance that one call to `try_attack` starts an attack (assume the player is
   visible)?
3. A monster is in slot 13 of `g_mobjs`. On which of the ticks 0 to 20 does `look`
   go past its first `return`?
4. `new_dir` computes `a` = 2.0 radians. What is `movedir`, in radians and in
   degrees?
5. A Cacodemon (height 56) is at z = 10 in a sector with floor 0 and ceiling 100. The
   player (height 56) stands on a ledge at z = 64. Where is the Cacodemon after one
   call to `float_toward`, and after how many calls does it stop?
6. Why does `attack` copy `mo->info->attack` into a local variable instead of
   writing `mo->info->attack = ATK_MELEE` when the target is close?
7. What would happen if `chase` tested `try_attack(mo)` first, as in
   `if (!try_attack(mo) || mo->tics != seq_tics[SEQ_CHASE])`?
8. A Shotgun Guy fires at the player standing 500 units away, perfectly visible.
   What is the largest total damage one volley can do, and what is the widest angle
   a pellet can leave at, relative to the line to the player?

## Answers

1. `in_melee` tests `dist < 64 + target radius`. The target is the player, radius 16,
   so the claw is used when the centres are less than 80 units apart. The Baron's own
   radius does not appear in the formula.
2. `d - 64` = 200 and `fminf(200, 200)` = 200. The roll passes for 200 to 255, which
   is 56 values: 56 / 256 = 21.9%.
3. It passes when `(g_tic + 13) % 8 == 0`. 13 % 8 is 5, so `g_tic % 8` must be 3:
   ticks 3, 11 and 19.
4. 2.0 / 0.7854 = 2.546, rounded to 3, and 3 * 0.7854 = 2.356 radians, which is 135
   degrees (north-west).
5. The goal is 64 + 28 - 28 = 64. The first call moves +4 to z = 14 (the difference
   54 is clamped to 4). The ceiling clamp is 100 - 56 = 44, so the Cacodemon rises
   4 units per call to 14, 18, ..., 42, then to 44 where the ceiling stops it. From
   10 to 42 takes 8 calls and the ninth reaches 44; it then stays at 44 every call.
6. `mo->info` points into the shared, read-only thing table (`const info_t *`).
   Changing it would be a compile error, and if it were allowed it would turn every
   Imp in the map into a melee-only monster for ever. The local `atk` changes only
   this one attack.
7. `try_attack` would run every tick, not once per running frame. It would roll for
   ranged attacks four times as often, so monsters would fire much more, and it would
   call the expensive `mobj_sight` every tick. The original order makes `||` skip
   `try_attack` on three ticks out of four.
8. `shots` is 3 and each pellet does `roll(3, 5)`, at most 15, so at most 45 damage
   if all three hit. `attack` aims straight at a visible player (no `MF_SHADOW`
   error), then each pellet adds `spread(0.39f)`, whose largest value is
   255 / 256 * 0.39 = 0.388 radians, about 22 degrees, either way.

> **Next:** [Chapter 16 - player.h](chapter-16-player-h.md)
