# Chapter 18 - Weapons

> **Before you start:** [Chapter 17 - Player Movement](chapter-17-player-movement.md)
>
> **Goal:** write the weapon table and the code that switches weapons, runs the firing animation, spends ammo and fires bullets, melee hits and projectiles.
>
> **Files:** `src/player.c` lines 43-45, 63-74, 89-92, 319-478

## What you'll build

| Lines | What |
|-------|------|
| 43-44 | `WEAPON_TICS`: ticks per weapon frame |
| 63-73 | `g_weapons`: the nine weapons as data |
| 89-91 | `cycle`: the order of the next-weapon key |
| 319-327 | `spread`: a random aiming error |
| 329-339 | `has_ammo` |
| 341-353 | `best_weapon`: what to switch to when the ammo runs out |
| 355-367 | `slot_weapon`: what a number key selects |
| 369-380 | `cycle_pos` |
| 382-396 | `next_weapon`: what the Down arrow selects |
| 398-410 | `fire_bullets`: bullets, pellets and melee |
| 412-421 | `fire_missile`: rockets, plasma, BFG |
| 423-435 | `fire_weapon`: spend ammo, make noise, attack |
| 437-448 | `weapon_frame`: show a frame, fire on lowercase |
| 450-460 | `next_weapon_frame` |
| 462-477 | `weapon_tick`: the weapon's whole tick |

plus the blank lines 45, 74, 92 and 478 (inside the listings).

## New idea: an animation as a string

In Doom, the gun on the screen is a small state machine. Each weapon has a list of
**states** in the big state table of `info.c`; a state names a sprite frame, a
duration in ticks, an optional action function and the next state. For the pistol
`[DOOM info.c:149-152]`:

```c
    {SPR_PISG,0,4,{NULL},S_PISTOL2,0,0},	// S_PISTOL1
    {SPR_PISG,1,6,{A_FirePistol},S_PISTOL3,0,0},// S_PISTOL2
    {SPR_PISG,2,4,{NULL},S_PISTOL4,0,0},	// S_PISTOL3
    {SPR_PISG,1,5,{A_ReFire},S_PISTOL,0,0},	// S_PISTOL4
```

Frame 0 (A) for 4 ticks, frame 1 (B) for 6 ticks while `A_FirePistol` shoots, frame
2 (C) for 4 ticks, frame 1 (B) for 5 ticks while `A_ReFire` checks whether the button
is still held.

kDOOM squeezes this into one short string per weapon. Every character is one frame
shown for `WEAPON_TICS` = 4 ticks. The letter is the frame. A **lowercase** letter
means "this frame also fires". The pistol's string is:

```
"AbCB"
  A  frame A, 4 ticks
  b  frame B, 4 ticks, FIRE
  C  frame C, 4 ticks
  B  frame B, 4 ticks
```

The same four pictures as Doom, in the same order, with the shot in the same place.
Only the timing is simplified: every frame lasts 4 ticks.

The player's `wframe` field is the index into this string, `-1` when the weapon is
idle ("ready"), and `wtics` counts down the 4 ticks. When the index walks off the end
of the string (onto the `'\0'` every string literal ends with `[C11 6.4.5]`), the
weapon is ready again.

### All nine weapons, kDOOM against Doom

| Weapon | kDOOM string | Doom attack states | Doom fires in |
|--------|--------------|--------------------|---------------|
| fist | `BcDCB` | B 4, C 4, D 5, C 4, B 5 `[DOOM info.c:141-145]` | C (`A_Punch`) |
| pistol | `AbCB` | A 4, B 6, C 4, B 5 `[DOOM info.c:149-152]` | B |
| shotgun | `AaBCDCBA` | A 3, A 7, B 5, C 5, D 4, C 5, B 5, A 3, A 7 `[DOOM info.c:157-165]` | the second A |
| chaingun | `ab` | A 4, B 4 `[DOOM info.c:188-189]` | A and B |
| rocket launcher | `Bb` | B 8, B 12 `[DOOM info.c:196-197]` | the second B |
| plasma gun | `aB` | A 3, B 20 `[DOOM info.c:213-214]` | A |
| BFG 9000 | `AAbB` | A 20, B 10, B 10, B 20 `[DOOM info.c:220-223]` | the second B |
| chainsaw | `ab` | A 4, B 4 `[DOOM info.c:207-208]` | A and B |
| super shotgun | `AbCDEFGHA` | A 3, A 7, B 7, C 7, D 7, E 7, F 7, G 6, H 6, A 5 `[DOOM info.c:171-180]` | the second A |

(The super shotgun's kDOOM string fires one frame later, on B.)

### A worked example: how fast the pistol fires

`weapon_tick` (below) starts the animation on the tick the fire button is seen. With
the button held, the timeline is:

| Tick | Event |
|------|-------|
| 0 | `wframe = 0`, frame A |
| 4 | `wframe = 1`, frame B, **fire** |
| 8 | `wframe = 2`, frame C |
| 12 | `wframe = 3`, frame B |
| 16 | `wframe = 4`: the `'\0'`, so `wframe = -1`, ready |
| 17 | button still held: `wframe = 0` again |
| 21 | **fire** |

One shot every 17 ticks, `35 / 17 = 2.06` shots per second. A string of `n` frames
repeats every `4n + 1` ticks. Doom's pistol repeats every `4 + 6 + 4 + 5 = 19` ticks
(`A_ReFire` jumps straight back into the attack). The chaingun's `"ab"` fires on ticks
0, 4, 9, 13, 18, ...: two shots per 9 ticks, about 7.8 per second; Doom's chaingun
fires two shots per 8 ticks.

## How Doom fired weapons

The weapon code of Doom is `p_pspr.c` ("player sprites").

- `P_FireWeapon` `[DOOM p_pspr.c:246-257]` checks the ammo with `P_CheckAmmo`, sets
  the attack state and calls `P_NoiseAlert`, which wakes monsters that can hear the
  shot.
- `P_CheckAmmo` `[DOOM p_pspr.c:161-240]` needs 40 cells for the BFG (`BFGCELLS`
  `[DOOM p_pspr.c:52]`), 2 shells for the super shotgun, 1 round otherwise
  `[DOOM p_pspr.c:169-174]`. If there is not enough, it picks another weapon in a fixed
  order of preference `[DOOM p_pspr.c:183-230]`.
- `P_GunShot` `[DOOM p_pspr.c:626-640]` fires one bullet: damage
  `5*(P_Random ()%3+1)` `[DOOM p_pspr.c:633]`, an angle error of
  `(P_Random()-P_Random())<<18` unless the shot is "accurate"
  `[DOOM p_pspr.c:636-637]`, range `MISSILERANGE` `[DOOM p_pspr.c:639]`, which is
  `32*64` = 2048 units `[DOOM p_local.h:58]`.
- The shotgun fires 7 inaccurate bullets `[DOOM p_pspr.c:686-687]`. The super
  shotgun fires 20 with twice the angle error (`<<19`) `[DOOM p_pspr.c:716-720]`.
- `A_Punch` does `(P_Random ()%10+1)<<1`, times 10 with berserk
  `[DOOM p_pspr.c:476-479]`, at `MELEERANGE`, 64 units `[DOOM p_local.h:57]`.
  `A_Saw` does `2*(P_Random ()%10+1)` `[DOOM p_pspr.c:510]`.
- The rocket launcher, plasma gun and BFG call `P_SpawnPlayerMissile` with
  `MT_ROCKET`, `MT_PLASMA`, `MT_BFG` `[DOOM p_pspr.c:556]`, `[DOOM p_pspr.c:588]`,
  `[DOOM p_pspr.c:569]`; the BFG takes `BFGCELLS` from the ammo
  `[DOOM p_pspr.c:568]`. `P_SpawnPlayerMissile` aims up or down at a monster within
  `16*64` = 1024 units `[DOOM p_mobj.c:949]`.
- `A_ReFire` `[DOOM p_pspr.c:343-362]` fires again if the button is still held.

### What `P_Random()-P_Random()` means

`P_Random` returns the next byte of a fixed table of 256 numbers, 0 to 255
`[DOOM m_random.c:57-61]`. The difference of two of them is between -255 and 255, and
small values are much more likely than large ones (there are 256 ways to get 0, only
one way to get 255): a **triangular** distribution. Shifted left by 18 bits it is an
angle in Doom's 32-bit angle units, where a full turn is `2^32`:

```
255 << 18 = 66846720
66846720 / 2^32 * 2 * pi = 0.0978 radians (5.6 degrees)
```

So Doom's bullets stray at most about 0.1 radians. kDOOM's `spread` makes the same
triangular shape with the C library's `rand`, scaled to a chosen maximum in radians.
The table's `spread` values: fist, chainsaw and shotgun 0.1 (Doom's `<<18`), super
shotgun 0.2 (Doom's `<<19`), pistol 0.05 and chaingun 0.06. Doom's pistol and chaingun
are perfectly accurate on the first shot and stray up to 0.098 on held fire
(`P_GunShot (player->mo, !player->refire)` `[DOOM p_pspr.c:661]`,
`[DOOM p_pspr.c:753]`); kDOOM uses one fixed, smaller spread instead.

### Deliberate differences

| Behaviour | Doom | kDOOM |
|-----------|------|-------|
| Animation | per-state durations, action functions | one string, 4 ticks per frame, lowercase fires |
| Switching | lower the old gun, raise the new one, 6 units per tick (`LOWERSPEED`, `RAISESPEED` `[DOOM p_pspr.c:44-45]`) | instant, when the weapon is ready |
| Next-weapon key | none | Down arrow cycles through owned weapons |
| Slot 1 with a chainsaw | chainsaw; the fist only with berserk while holding the chainsaw `[DOOM p_user.c:290-296]` | toggles fist and chainsaw |
| Melee range | 64 (fist), 65 (chainsaw) `[DOOM p_pspr.c:483]`, `[DOOM p_pspr.c:515]` | 80 for both |
| Punch and saw sound | only on a hit (punch), miss/hit sounds (saw) `[DOOM p_pspr.c:487-489]`, `[DOOM p_pspr.c:518-523]` | always `PUNCH` / `SAWFUL` |
| Waking monsters | the sound floods through connected sectors (`P_NoiseAlert` -> `P_RecursiveSound` `[DOOM p_enemy.c:159-166]`) | monsters that can **see** the player wake (`mobj_noise`) |
| Shareware | no plasma gun or BFG in shareware `[DOOM p_user.c:310-317]` | no such check |

## The C you need

- **`rand()`** returns a pseudo-random `int` from 0 to `RAND_MAX`, which is at least
  32767 `[C11 7.22.2.1]`.
- **`%`** is the remainder of a division. `rand() % 256` is 0 to 255 because `rand()`
  is never negative `[C11 6.5.5]`.
- **Unspecified order.** In `rand() % 256 - rand() % 256` C does not say which `rand()`
  runs first `[C11 6.5]` (paragraph 3). Here it does not matter: both orders give the
  same distribution.
- **`islower(c)`** is non-zero if `c` is a lowercase letter `[C11 7.4.1.7]`. Its
  argument must be representable as an `unsigned char` (or be `EOF`) `[C11 7.4]`
  (paragraph 1), and a plain `char` may be signed `[C11 6.2.5]` (paragraph 15), so
  kDOOM casts the `char` to `unsigned char` first.
- **Conversion to `bool`.** Any non-zero value becomes 1 (`true`), zero becomes 0
  (`false`) `[C11 6.3.1.2]`.
- **Prefix `++`.** `++x` adds 1 to `x` and its value is the new `x` `[C11 6.5.3.1]`.
- **Function pointers.** The name of a function used in an expression becomes a pointer
  to it `[C11 6.3.2.1]` (paragraph 4); `? :` can choose between two pointers to the
  same function type `[C11 6.5.15]`; and `(pointer)(args)` calls the function it
  points to `[C11 6.5.2.2]`.
- **`static` inside a function.** `static const int order[] = {...};` is created once,
  before the program starts, and keeps its value; it is not rebuilt on every call
  `[C11 6.2.4]`. The size of `order` comes from the number of initializers
  `[C11 6.7.9]`.
- **Precedence.** `a && b ? x : y` means `(a && b) ? x : y`; `a == 1 ? 7 : a == 3 ? 8 : -1`
  means `a == 1 ? 7 : (a == 3 ? 8 : -1)` `[C11 6.5.15]`. Appendix 7 has the full table.

## The code

**`src/player.c` lines 43-45**

```c
// Ticks per weapon frame.
#define WEAPON_TICS 4

```

**`src/player.c` lines 63-74**

```c
const weapon_t g_weapons[NUM_WEAPONS] = {
    {"PUNG", 'A', "BcDCB", NULL, -1, 0, 1, 2, 10, 0.1f, 0, "PUNCH"},
    {"PISG", 'A', "AbCB", "PISFA", 0, 1, 1, 5, 3, 0.05f, 0, "PISTOL"},
    {"SHTG", 'A', "AaBCDCBA", "SHTFA", 1, 1, 7, 5, 3, 0.1f, 0, "SHOTGN"},
    {"CHGG", 'A', "ab", "CHGFA", 0, 1, 1, 5, 3, 0.06f, 0, "PISTOL"},
    {"MISG", 'A', "Bb", "MISFA", 3, 1, -1, 0, 0, 0, T_ROCKET, NULL},
    {"PLSG", 'A', "aB", "PLSFA", 2, 1, -1, 0, 0, 0, T_PLASMA, NULL},
    {"BFGG", 'A', "AAbB", "BFGFA", 2, 40, -1, 0, 0, 0, T_BFG, NULL},
    {"SAWG", 'C', "ab", NULL, -1, 0, 1, 2, 10, 0.1f, 0, "SAWFUL"},
    {"SHT2", 'A', "AbCDEFGHA", NULL, 1, 2, 20, 5, 3, 0.2f, 0, "DSHTGN"},
};

```

**`src/player.c` lines 89-92**

```c
// Weapon switching order: fist, chainsaw, pistol, shotgun, super shotgun,
// chaingun, rocket launcher, plasma gun, BFG.
static const int cycle[NUM_WEAPONS] = {0, 7, 1, 2, 8, 3, 4, 5, 6};

```

**`src/player.c` lines 319-478**

```c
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
 * @brief Whether the player has ammo to fire a weapon
 *
 * @param p player
 * @param w weapon index
 * @return true if it can fire
 */
static bool has_ammo(const player_t *p, int w) {
  return g_weapons[w].ammo < 0 || p->ammo[g_weapons[w].ammo] >=
                                      g_weapons[w].use;
}

/**
 * @brief Best owned weapon that has ammo
 *
 * @param p player
 * @return weapon index
 */
static int best_weapon(const player_t *p) {
  static const int order[] = {5, 8, 3, 2, 1, 4, 6, 7, 0};
  for (int i = 0; i < NUM_WEAPONS; ++i)
    if (p->owned[order[i]] && has_ammo(p, order[i]))
      return order[i];
  return 0;
}

/**
 * @brief Weapon chosen by a number key
 *
 * @param p player
 * @param slot key 1..7
 * @return weapon index, or the current weapon if not owned
 */
static int slot_weapon(const player_t *p, int slot) {
  int w = slot - 1, alt = slot == 1 ? 7 : slot == 3 ? 8 : -1;
  if (alt >= 0 && p->owned[alt] && (p->weapon != alt || !p->owned[w]))
    w = alt;
  return w < NUM_WEAPONS && p->owned[w] ? w : p->weapon;
}

/**
 * @brief Position of a weapon in the switching cycle
 *
 * @param w weapon index
 * @return index into `cycle`
 */
static int cycle_pos(int w) {
  for (int i = 0; i < NUM_WEAPONS; ++i)
    if (cycle[i] == w)
      return i;
  return 0;
}

/**
 * @brief Next owned weapon with ammo after the one in hand (wraps around)
 *
 * @param p player
 * @return weapon index, or the current one if there is no other
 */
static int next_weapon(const player_t *p) {
  int at = cycle_pos(p->weapon);
  for (int k = 1; k < NUM_WEAPONS; ++k) {
    int w = cycle[(at + k) % NUM_WEAPONS];
    if (p->owned[w] && has_ammo(p, w))
      return w;
  }
  return p->weapon;
}

/**
 * @brief Fire the bullets (or melee hit) of a weapon
 *
 * @param p player
 * @param w weapon
 */
static void fire_bullets(player_t *p, const weapon_t *w) {
  int boost = p->strength && p->weapon == 0 ? 10 : 1;
  float range = w->ammo < 0 ? 80.0f : 2048.0f;
  for (int i = 0; i < w->shots; ++i)
    mobj_hitscan(p->mo, p->mo->angle + spread(w->spread), range,
                 boost * w->damage * (1 + rand() % w->dice));
}

/**
 * @brief Launch the projectile of a weapon, aimed at what is ahead
 *
 * @param p player
 * @param w weapon
 */
static void fire_missile(player_t *p, const weapon_t *w) {
  mobj_missile(p->mo, w->missile, p->mo->angle,
               mobj_aim(p->mo, p->mo->angle, 1024.0f));
}

/**
 * @brief Fire the weapon in hand once
 *
 * @param p player
 */
static void fire_weapon(player_t *p) {
  const weapon_t *w = &g_weapons[p->weapon];
  if (w->ammo >= 0)
    p->ammo[w->ammo] -= w->use;
  sound_play(w->snd, p->mo->x, p->mo->y);
  mobj_noise(p->mo);
  (w->shots < 0 ? fire_missile : fire_bullets)(p, w);
}

/**
 * @brief Show a weapon frame and fire on lowercase frames
 *
 * @param p player
 */
static void weapon_frame(player_t *p) {
  char c = g_weapons[p->weapon].fire[p->wframe];
  p->wtics = WEAPON_TICS;
  p->flash = islower((unsigned char)c) && has_ammo(p, p->weapon);
  if (p->flash)
    fire_weapon(p);
}

/**
 * @brief Advance the firing animation, returning to ready at the end
 *
 * @param p player
 */
static void next_weapon_frame(player_t *p) {
  if (g_weapons[p->weapon].fire[++p->wframe])
    weapon_frame(p);
  else
    p->wframe = -1;
}

/**
 * @brief Run the weapon in hand for one tick
 *
 * @param p player
 * @param cmd input
 */
static void weapon_tick(player_t *p, const ticcmd_t *cmd) {
  if (p->wframe < 0 && (cmd->weapon || cmd->next))
    p->weapon = cmd->next ? next_weapon(p) : slot_weapon(p, cmd->weapon);
  if (p->wframe < 0 && cmd->attack && has_ammo(p, p->weapon))
    p->wframe = 0, weapon_frame(p);
  else if (p->wframe >= 0 && --p->wtics <= 0)
    next_weapon_frame(p);
  if (p->wframe < 0 && !has_ammo(p, p->weapon))
    p->weapon = best_weapon(p);
}

```

## Line by line

### `WEAPON_TICS` (lines 43-45)

```c
// Ticks per weapon frame.
#define WEAPON_TICS 4
```

Each character of a firing string is shown for 4 ticks, `4 / 35 = 0.114` seconds.
It is a macro `[C11 6.10.3]`, used in `weapon_frame` below.

```c

```

Blank line. (Lines 46-62 are Chapter 19's pickup types and Chapter 17's `g_player`.)

### The weapon table (lines 63-74)

```c
const weapon_t g_weapons[NUM_WEAPONS] = {
```

The **definition** of the table declared in `player.h` as
`extern const weapon_t g_weapons[NUM_WEAPONS]`. `const` makes it read-only; `= {`
starts the initializer `[C11 6.7.9]`. Each inner `{...}` fills one `weapon_t`, member
by member in declaration order: `spr`, `ready`, `fire`, `flash`, `ammo`, `use`,
`shots`, `damage`, `dice`, `spread`, `missile`, `snd`.

```c
    {"PUNG", 'A', "BcDCB", NULL, -1, 0, 1, 2, 10, 0.1f, 0, "PUNCH"},
```

**0, fist.** Sprite `PUNG`, ready frame A, firing string `BcDCB` (hit on C), no flash
(`NULL`), no ammo (`-1`), costs 0, one hit, damage `2 * (1..10)` = 2 to 20 (Doom's
`(P_Random ()%10+1)<<1` `[DOOM p_pspr.c:476]`), spread 0.1 radians, no projectile,
sound `DSPUNCH`.

```c
    {"PISG", 'A', "AbCB", "PISFA", 0, 1, 1, 5, 3, 0.05f, 0, "PISTOL"},
```

**1, pistol.** `PISG`, ready A, `AbCB`, flash `PISF` frame A, bullets (ammo 0),
1 bullet per shot, 1 pellet, `5 * (1..3)` = 5, 10 or 15, spread 0.05, sound `DSPISTOL`.

```c
    {"SHTG", 'A', "AaBCDCBA", "SHTFA", 1, 1, 7, 5, 3, 0.1f, 0, "SHOTGN"},
```

**2, shotgun.** `SHTG`, `AaBCDCBA` (fires on the second frame), flash `SHTFA`, shells
(ammo 1), 1 shell, **7 pellets** of 5 to 15 each, spread 0.1, sound `DSSHOTGN`. One
blast does between 35 and 105.

```c
    {"CHGG", 'A', "ab", "CHGFA", 0, 1, 1, 5, 3, 0.06f, 0, "PISTOL"},
```

**3, chaingun.** `CHGG`, `ab`: both frames fire, so one animation shoots twice.
Flash `CHGFA`, bullets, 1 per shot, 1 pellet, 5 to 15, spread 0.06, and the pistol's
sound, as in Doom (`sfx_pistol` `[DOOM p_pspr.c:737]`).

```c
    {"MISG", 'A', "Bb", "MISFA", 3, 1, -1, 0, 0, 0, T_ROCKET, NULL},
```

**4, rocket launcher.** `MISG`, `Bb`, flash `MISFA`, rockets (ammo 3), 1 per shot,
`shots = -1`: a projectile. Damage, dice and spread are 0 because the rocket itself
does the damage (Chapter 14). `missile = T_ROCKET`. Sound `NULL`: the rocket's own
launch sound is played when it spawns `[kDOOM src/mobj.c:883]`, as Doom plays a
missile's `seesound` when it is spawned `[DOOM p_mobj.c:975-976]`.

```c
    {"PLSG", 'A', "aB", "PLSFA", 2, 1, -1, 0, 0, 0, T_PLASMA, NULL},
```

**5, plasma gun.** `PLSG`, `aB` (fires on the first frame), flash `PLSFA`, cells
(ammo 2), 1 cell, projectile `T_PLASMA`.

```c
    {"BFGG", 'A', "AAbB", "BFGFA", 2, 40, -1, 0, 0, 0, T_BFG, NULL},
```

**6, BFG 9000.** `BFGG`, `AAbB`: 8 ticks of wind-up before the shot. Flash `BFGFA`,
cells, **40** per shot (Doom's `BFGCELLS` `[DOOM p_pspr.c:52]`), projectile `T_BFG`.

```c
    {"SAWG", 'C', "ab", NULL, -1, 0, 1, 2, 10, 0.1f, 0, "SAWFUL"},
```

**7, chainsaw.** `SAWG`, ready frame **C** (Doom's idle chainsaw alternates C and D
`[DOOM info.c:203-204]`; kDOOM shows C), `ab`, no flash, no ammo, one hit of `2 *
(1..10)` (Doom's `2*(P_Random ()%10+1)` `[DOOM p_pspr.c:510]`), spread 0.1, sound
`DSSAWFUL`.

```c
    {"SHT2", 'A', "AbCDEFGHA", NULL, 1, 2, 20, 5, 3, 0.2f, 0, "DSHTGN"},
```

**8, super shotgun.** `SHT2`, `AbCDEFGHA` (the open-reload-close animation), no flash
sprite, shells, **2** per shot, **20 pellets**, spread 0.2, sound `DSDSHTGN` (Doom's
`sfx_dshtgn` `[DOOM p_pspr.c:705]`). One blast does 100 to 300 if every pellet hits.

```c
};

```

`};` ends the initializer and the declaration. Blank line. (Lines 75-88 are Chapter
19.)

### `cycle` (lines 89-92)

```c
// Weapon switching order: fist, chainsaw, pistol, shotgun, super shotgun,
// chaingun, rocket launcher, plasma gun, BFG.
static const int cycle[NUM_WEAPONS] = {0, 7, 1, 2, 8, 3, 4, 5, 6};
```

The order the Down arrow walks through: fist (0), chainsaw (7), pistol (1), shotgun
(2), super shotgun (8), chaingun (3), rocket launcher (4), plasma (5), BFG (6). It is
the order of the number keys, with each slot's second weapon right after its first.
`static` keeps the name private to `player.c` `[C11 6.2.2]`; `const` makes it
read-only.

```c

```

Blank line. (Lines 93-318 are Chapter 19.)

### `spread` (lines 319-328)

```c
/**
 * @brief Random spread, triangular like P_Random() - P_Random()
 *
```

"Random spread, triangular like P_Random() - P_Random()". `max` is the largest error
in radians.

```c
 * @param max largest offset in radians
 * @return offset in radians
 */
```

Line 322, `@param max`, documents the parameter `max`: "largest offset in radians"; line 323, `@return`, documents the return value: "offset in radians"; line 324, ` */`, closes the Doxygen comment.

```c
static float spread(float max) {
  return (float)(rand() % 256 - rand() % 256) / 256.0f * max;
}
```

Line 325 is the function header. `spread` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `float` and takes `float max`.

`rand() % 256` is a whole number from 0 to 255 `[C11 6.5.5]`. The difference of two of
them is -255 to 255, triangular like Doom's. `(float)` converts the `int` difference
to `float` `[C11 6.5.4]`; dividing by `256.0f` gives -0.996 to 0.996, and multiplying
by `max` gives the error.

Example: the two calls return 200 and 50 (after `% 256`), the pistol's `max` is 0.05:

```
(200 - 50) / 256 * 0.05 = 150 / 256 * 0.05 = 0.0293 radians = 1.68 degrees
```

The function ends.

```c

```

Blank line.

### `has_ammo` (lines 329-340)

```c
/**
 * @brief Whether the player has ammo to fire a weapon
 *
```

"Whether the player has ammo to fire a weapon". `const player_t *p`: it only reads.

```c
 * @param p player
 * @param w weapon index
 * @return true if it can fire
```

Line 332, `@param p`, documents the parameter `p`: "player"; line 333, `@param w`, documents the parameter `w`: "weapon index"; line 334, `@return`, documents the return value: "true if it can fire".

```c
 */
```

Line 335, ` */`, closes the Doxygen comment.

```c
static bool has_ammo(const player_t *p, int w) {
  return g_weapons[w].ammo < 0 || p->ammo[g_weapons[w].ammo] >=
                                      g_weapons[w].use;
```

Line 336 is the function header. `has_ammo` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `bool` and takes `const player_t *p`, `int w`.

True if the weapon needs no ammo (`ammo < 0`: fist, chainsaw) or the count of its
ammo type is at least the cost of one shot (`use`). The `||` evaluates its right side
only if the left side is false `[C11 6.5.14]`. That matters: for the fist,
`g_weapons[w].ammo` is -1, and `p->ammo[-1]` would read outside the array. Because the
left side is true, the right side never runs.

Examples: the BFG with 39 cells: `39 >= 40` is false, it cannot fire. The super shotgun
with 1 shell: `1 >= 2` is false. These are Doom's minimum counts
`[DOOM p_pspr.c:169-174]`, taken from the `use` column.

```c
}

```

The function ends; blank line.

### `best_weapon` (lines 341-354)

```c
/**
 * @brief Best owned weapon that has ammo
 *
```

"Best owned weapon that has ammo". Called when the weapon in hand runs dry.

```c
 * @param p player
 * @return weapon index
 */
```

Line 344, `@param p`, documents the parameter `p`: "player"; line 345, `@return`, documents the return value: "weapon index"; line 346, ` */`, closes the Doxygen comment.

```c
static int best_weapon(const player_t *p) {
  static const int order[] = {5, 8, 3, 2, 1, 4, 6, 7, 0};
```

The order of preference, best first: plasma (5), super shotgun (8), chaingun (3),
shotgun (2), pistol (1), rocket launcher (4), BFG (6), chainsaw (7), fist (0). It is a
`static const` array inside the function: it is built once and kept `[C11 6.2.4]`,
and its size, 9, comes from the initializer `[C11 6.7.9]`.

Doom's order in `P_CheckAmmo` is plasma, super shotgun, chaingun, shotgun, pistol,
chainsaw, rocket launcher, BFG, fist `[DOOM p_pspr.c:185-229]`. kDOOM moves the
chainsaw after the rocket launcher and BFG. Both put the rocket launcher and BFG late
on purpose: an automatic switch to a weapon that can kill the player at close range is
dangerous.

```c
  for (int i = 0; i < NUM_WEAPONS; ++i)
    if (p->owned[order[i]] && has_ammo(p, order[i]))
      return order[i];
```

Walk the order and return the first weapon that is owned and can fire.

```c
  return 0;
}

```

If nothing qualifies, the fist. In practice the loop always finds the fist (it is
owned from the start and needs no ammo), but a function that returns `int` must
return something on every path. Blank line after the brace.

### `slot_weapon` (lines 355-368)

```c
/**
 * @brief Weapon chosen by a number key
 *
```

"Weapon chosen by a number key". `slot` is 1 to 7.

```c
 * @param p player
 * @param slot key 1..7
 * @return weapon index, or the current weapon if not owned
```

Line 358, `@param p`, documents the parameter `p`: "player"; line 359, `@param slot`, documents the parameter `slot`: "key 1..7"; line 360, `@return`, documents the return value: "weapon index, or the current weapon if not owned".

```c
 */
```

Line 361, ` */`, closes the Doxygen comment.

```c
static int slot_weapon(const player_t *p, int slot) {
  int w = slot - 1, alt = slot == 1 ? 7 : slot == 3 ? 8 : -1;
```

Line 362 is the function header. `slot_weapon` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `int` and takes `const player_t *p`, `int slot`.

Two variables in one declaration. `w = slot - 1` is the main weapon of the slot: key 1
is weapon 0 (fist), key 2 weapon 1 (pistol), ..., key 7 weapon 6 (BFG). `alt` is the
slot's second weapon: 7 (chainsaw) for key 1, 8 (super shotgun) for key 3, -1 for the
others. The nested `? :` groups from the right `[C11 6.5.15]`:
`slot == 1 ? 7 : (slot == 3 ? 8 : -1)`.

```c
  if (alt >= 0 && p->owned[alt] && (p->weapon != alt || !p->owned[w]))
    w = alt;
```

Choose the second weapon if it exists and is owned **and** either the player is not
already holding it, or the main weapon is not owned. So pressing 1:

- holding the pistol, with a chainsaw: `p->weapon != 7` is true, `w = 7`, the chainsaw;
- holding the chainsaw: `p->weapon != 7` is false and the fist is owned, so `w` stays
  0, the fist.

The key toggles between the two. Pressing 3 with only the super shotgun (no shotgun)
gives the super shotgun every time, because `!p->owned[2]` is true.

```c
  return w < NUM_WEAPONS && p->owned[w] ? w : p->weapon;
}

```

Return `w` if it is a valid index and owned, otherwise keep the weapon in hand (so
pressing 6 without a plasma gun does nothing). `&&` binds tighter than `? :`, so this
is `(w < NUM_WEAPONS && p->owned[w]) ? w : p->weapon`. Blank line after the brace.

### `cycle_pos` (lines 369-381)

```c
/**
 * @brief Position of a weapon in the switching cycle
 *
```

"Position of a weapon in the switching cycle". The backquotes in `` `cycle` `` are
Doxygen's way to show a name as code.

```c
 * @param w weapon index
 * @return index into `cycle`
 */
```

Line 372, `@param w`, documents the parameter `w`: "weapon index"; line 373, `@return`, documents the return value: "index into `cycle`"; line 374, ` */`, closes the Doxygen comment.

```c
static int cycle_pos(int w) {
  for (int i = 0; i < NUM_WEAPONS; ++i)
```

The function header, then a `for` loop over the 9 entries of `cycle`.

```c
    if (cycle[i] == w)
      return i;
```

A linear search: return the first position that holds `w`. For the pistol (1) it
returns 2, because `cycle[2] == 1`.

```c
  return 0;
}

```

Not found: 0. Every weapon index is in the table, so this is never reached. Blank line.

### `next_weapon` (lines 382-397)

```c
/**
 * @brief Next owned weapon with ammo after the one in hand (wraps around)
 *
```

"Next owned weapon with ammo after the one in hand (wraps around)".

```c
 * @param p player
 * @return weapon index, or the current one if there is no other
 */
```

Line 385, `@param p`, documents the parameter `p`: "player"; line 386, `@return`, documents the return value: "weapon index, or the current one if there is no other"; line 387, ` */`, closes the Doxygen comment.

```c
static int next_weapon(const player_t *p) {
  int at = cycle_pos(p->weapon);
```

Line 388 is the function header. `next_weapon` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `int` and takes `const player_t *p`.

`at` is the current weapon's position in `cycle`.

```c
  for (int k = 1; k < NUM_WEAPONS; ++k) {
    int w = cycle[(at + k) % NUM_WEAPONS];
```

Look at the next 8 positions, `at + 1` to `at + 8`. `% NUM_WEAPONS` wraps past the
end back to 0 `[C11 6.5.5]`: from position 8 (BFG), `at + 1 = 9` and `9 % 9 = 0`,
the fist.

```c
    if (p->owned[w] && has_ammo(p, w))
      return w;
  }
```

The first one that is owned and can fire wins. The `}` closes the loop body.

```c
  return p->weapon;
}

```

If no other weapon qualifies, keep the current one. Blank line.

Example: the player owns the fist, pistol and shotgun, all with ammo, and holds the
pistol (position 2). `k = 1` gives `cycle[3] = 2`, the shotgun: owned, so the Down
arrow selects the shotgun. Pressed again: from position 3, the super shotgun (8),
chaingun (3), rocket launcher (4), plasma (5) and BFG (6) are not owned; `k = 6` gives
`cycle[0] = 0`, the fist.

### `fire_bullets` (lines 398-411)

```c
/**
 * @brief Fire the bullets (or melee hit) of a weapon
 *
```

"Fire the bullets (or melee hit) of a weapon". `w` points at the weapon's row.

```c
 * @param p player
 * @param w weapon
 */
```

Line 401, `@param p`, documents the parameter `p`: "player"; line 402, `@param w`, documents the parameter `w`: "weapon"; line 403, ` */`, closes the Doxygen comment.

```c
static void fire_bullets(player_t *p, const weapon_t *w) {
  int boost = p->strength && p->weapon == 0 ? 10 : 1;
```

Line 404 is the function header. `fire_bullets` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`, `const weapon_t *w`.

`boost` is 10 with berserk (`p->strength` is non-zero) when the weapon is the fist
(0), otherwise 1. Doom: `if (player->powers[pw_strength]) damage *= 10;` in `A_Punch`
only `[DOOM p_pspr.c:478-479]`, so the chainsaw is not boosted, in either game.

```c
  float range = w->ammo < 0 ? 80.0f : 2048.0f;
```

Range: 80 map units for weapons without ammo (fist, chainsaw), 2048 for guns (Doom's
`MISSILERANGE`).

```c
  for (int i = 0; i < w->shots; ++i)
```

One hitscan per pellet: 1 for most, 7 for the shotgun, 20 for the super shotgun.

```c
    mobj_hitscan(p->mo, p->mo->angle + spread(w->spread), range,
                 boost * w->damage * (1 + rand() % w->dice));
}
```

`mobj_hitscan` (Chapter 14) traces a line from the player's body at the given angle,
finds the first wall or shootable object within the range, and damages the object
(or puffs on the wall). The angle is the facing plus a fresh `spread` per pellet, so
each shotgun pellet goes its own way. The damage is
`boost * damage * (1 + rand() % dice)`: `rand() % dice` is 0 to `dice - 1`, plus 1
gives 1 to `dice`. A berserk punch: `10 * 2 * (1..10)` = 20 to 200. The function
ends.

```c

```

Blank line.

### `fire_missile` (lines 412-422)

```c
/**
 * @brief Launch the projectile of a weapon, aimed at what is ahead
 *
```

"Launch the projectile of a weapon, aimed at what is ahead".

```c
 * @param p player
 * @param w weapon
 */
```

Line 415, `@param p`, documents the parameter `p`: "player"; line 416, `@param w`, documents the parameter `w`: "weapon"; line 417, ` */`, closes the Doxygen comment.

```c
static void fire_missile(player_t *p, const weapon_t *w) {
```

The function header: the player and the weapon's row, nothing returned.

```c
  mobj_missile(p->mo, w->missile, p->mo->angle,
               mobj_aim(p->mo, p->mo->angle, 1024.0f));
}
```

`mobj_aim` (Chapter 14) finds the first shootable object straight ahead within 1024
units, or `NULL`. `mobj_missile` spawns the projectile (`w->missile`) at the player,
flying at the facing angle, and uses the aimed object, if any, to tilt the flight up
or down toward it. That is Doom's vertical auto-aim, with the same 1024-unit search
`[DOOM p_mobj.c:949]`. The function ends.

```c

```

Blank line.

### `fire_weapon` (lines 423-436)

```c
/**
 * @brief Fire the weapon in hand once
 *
```

"Fire the weapon in hand once".

```c
 * @param p player
 */
```

Line 426, `@param p`, documents the parameter `p`: "player"; line 427, ` */`, closes the Doxygen comment.

```c
static void fire_weapon(player_t *p) {
  const weapon_t *w = &g_weapons[p->weapon];
```

Line 428 is the function header. `fire_weapon` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`.

`w` points at the row for the weapon in hand. `&g_weapons[p->weapon]` is the address
of one element of the table `[C11 6.5.3.2]`.

```c
  if (w->ammo >= 0)
    p->ammo[w->ammo] -= w->use;
```

Spend ammo, if the weapon uses any: 1 bullet, 1 shell, 2 shells (super shotgun),
1 rocket, 1 cell or 40 cells (BFG).

This line does not check the count itself. The check is made by `weapon_frame`
(below), which only calls `fire_weapon` when `has_ammo` says the weapon can fire, so
the count can never drop below 0.

```c
  sound_play(w->snd, p->mo->x, p->mo->y);
```

Play the firing sound at the player's position. `sound_play` accepts `NULL` and then
plays nothing `[kDOOM src/sound.h:59]`, which is the case for the three projectile
weapons.

```c
  mobj_noise(p->mo);
```

Wake every idle monster that can see the player (`mobj_noise`, Chapter 15). Doom calls
`P_NoiseAlert` once per trigger pull `[DOOM p_pspr.c:256]`.

```c
  (w->shots < 0 ? fire_missile : fire_bullets)(p, w);
}
```

Attack. `w->shots < 0 ? fire_missile : fire_bullets` picks one of the two functions.
Their names become pointers to the functions `[C11 6.3.2.1]`, both pointers have the
same type (`void (*)(player_t *, const weapon_t *)`), so the conditional's result has
that type `[C11 6.5.15]`, and `(p, w)` calls it `[C11 6.5.2.2]`. It is a compact way
to write:

```c
if (w->shots < 0)
  fire_missile(p, w);
else
  fire_bullets(p, w);
```

which would not fit kDOOM's 8-line limit for this function. The function ends.

```c

```

Blank line.

### `weapon_frame` (lines 437-449)

```c
/**
 * @brief Show a weapon frame and fire on lowercase frames
 *
```

"Show a weapon frame and fire on lowercase frames". `p->wframe` must already hold the
new index.

```c
 * @param p player
 */
```

Line 440, `@param p`, documents the parameter `p`: "player"; line 441, ` */`, closes the Doxygen comment.

```c
static void weapon_frame(player_t *p) {
  char c = g_weapons[p->weapon].fire[p->wframe];
```

Line 442 is the function header. `weapon_frame` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`.

`c` is the frame's character, for example `'b'` for the pistol's `wframe = 1`.

```c
  p->wtics = WEAPON_TICS;
```

Show this frame for 4 ticks.

```c
  p->flash = islower((unsigned char)c) && has_ammo(p, p->weapon);
```

`flash` is true for a lowercase letter **and** only if the weapon still has ammo for
one shot. The cast to `unsigned char` keeps `islower`'s argument in its allowed range
`[C11 7.4]`. `islower` returns some non-zero `int` for lowercase letters
`[C11 7.4.1.7]`. `&&` gives 1 if both sides are non-zero and 0 otherwise, and it
evaluates its right side only if the left side is non-zero `[C11 6.5.13]`, so
`has_ammo` is called only on firing frames. `has_ammo` is defined earlier in the file
(line 336), so its name is already declared here `[C11 6.2.1]`. Storing the 0 or 1 in a
`bool` gives `false` or `true` `[C11 6.3.1.2]`.

Why the ammo test is needed: `weapon_tick` checks `has_ammo` only when an animation
**starts**, but the chaingun's `"ab"` fires twice per animation. With exactly 1 bullet
left it starts (1 >= 1) and fires on `a` (0 left). On `b`, `has_ammo` is now false,
so the frame is shown without a flash and without a shot, and the count stays at 0.
Doom's `A_FireCGun` makes the same test before each shot `[DOOM p_pspr.c:739-740]`.

The status bar draws the muzzle flash while `flash` is true
`[kDOOM src/hud.c:197-198]`, so the flash is visible for exactly the 4 ticks of a
frame that really fired.

```c
  if (p->flash)
    fire_weapon(p);
}
```

On a firing frame, fire. The function ends.

```c

```

Blank line.

### `next_weapon_frame` (lines 450-461)

```c
/**
 * @brief Advance the firing animation, returning to ready at the end
 *
```

"Advance the firing animation, returning to ready at the end".

```c
 * @param p player
 */
```

Line 453, `@param p`, documents the parameter `p`: "player"; line 454, ` */`, closes the Doxygen comment.

```c
static void next_weapon_frame(player_t *p) {
  if (g_weapons[p->weapon].fire[++p->wframe])
```

Line 455 is the function header. `next_weapon_frame` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`.

`++p->wframe` adds 1 to `wframe` first and gives the new value `[C11 6.5.3.1]`, which
indexes the string. A real frame letter is non-zero (true); the `'\0'` at the end of
the string is 0 (false) `[C11 6.4.5]`.

```c
    weapon_frame(p);
```

A real frame: show it (and fire if lowercase).

```c
  else
    p->wframe = -1;
}
```

The end of the string: the weapon is ready again. The function ends. Note that
`flash` is not cleared here; it keeps the last frame's value. The last letter of every
string in the table is uppercase, so `flash` is already false when the animation ends.

```c

```

Blank line.

### `weapon_tick` (lines 462-478)

```c
/**
 * @brief Run the weapon in hand for one tick
 *
```

"Run the weapon in hand for one tick". Called from `alive_tick` (Chapter 19) every
tick while the player lives.

```c
 * @param p player
 * @param cmd input
 */
```

Line 465, `@param p`, documents the parameter `p`: "player"; line 466, `@param cmd`, documents the parameter `cmd`: "input"; line 467, ` */`, closes the Doxygen comment.

```c
static void weapon_tick(player_t *p, const ticcmd_t *cmd) {
```

`static`, private to the file.

```c
  if (p->wframe < 0 && (cmd->weapon || cmd->next))
    p->weapon = cmd->next ? next_weapon(p) : slot_weapon(p, cmd->weapon);
```

**Switching.** Only when the weapon is ready (`wframe < 0`): a weapon cannot be
changed in the middle of firing, as in Doom (the comment at `[DOOM p_user.c:285-287]`).
If the Down arrow was pressed (`cmd->next`), take the next weapon in the cycle;
otherwise the number key's weapon. If both arrive in the same tick, `next` wins.
The change is instant: kDOOM does not animate lowering and raising.

```c
  if (p->wframe < 0 && cmd->attack && has_ammo(p, p->weapon))
    p->wframe = 0, weapon_frame(p);
```

**Starting to fire.** If the weapon is ready, the fire button is held, and there is
ammo: set `wframe = 0` and show the first frame (which fires at once if it is
lowercase, like the chaingun's `a`). The comma operator runs both in order
`[C11 6.5.17]`. Because this test comes after the switch, a weapon chosen this tick can
fire in the same tick.

```c
  else if (p->wframe >= 0 && --p->wtics <= 0)
    next_weapon_frame(p);
```

**Animating.** Otherwise, if an animation is running, count down; when the count
reaches 0, go to the next frame. `--p->wtics` subtracts first and compares the new
value `[C11 6.5.3.1]`. Because it is an `else if`, the tick that starts an animation
does not also count it down.

```c
  if (p->wframe < 0 && !has_ammo(p, p->weapon))
    p->weapon = best_weapon(p);
```

**Out of ammo.** If the weapon is ready and cannot fire, switch to the best weapon that
can. This runs every tick, so the switch happens right after the animation in which
the last round was fired, like Doom's `A_ReFire` -> `P_CheckAmmo`
`[DOOM p_pspr.c:357-360]`.

```c
}

```

The function ends; blank line. (Lines 479-558 are the movement code of Chapter 17.)

### The state machine in one picture

```
            switch allowed here
                   |
   +---------> READY (wframe = -1) ----- no ammo? -> best_weapon
   |               |
   |   fire held and has_ammo
   |               v
   |        wframe = 0, weapon_frame
   |               |
   |        every 4 ticks: next_weapon_frame
   |               |          (lowercase -> fire_weapon)
   |               v
   +------- '\0' reached: wframe = -1
```

## How it fits

- `alive_tick` (Chapter 19) calls `weapon_tick` once per tick with the ticcmd.
- `fire_weapon` calls `sound_play` (Chapter 25), `mobj_noise` (Chapter 15),
  `mobj_hitscan`, `mobj_aim` and `mobj_missile` (Chapter 14).
- `give_weapon` (Chapter 19) uses `g_weapons[weapon].ammo` and selects a new weapon
  only when `wframe < 0`.
- The status bar (Chapter 32) draws the gun: the `ready` frame when `wframe < 0`,
  otherwise `fire[wframe]` `[kDOOM src/hud.c:194]`, shifted by the bob, plus the
  flash sprite `w->flash` with frame letter `w->flash[4]` while `flash` is true
  `[kDOOM src/hud.c:197-198]`. It also shows the count of `g_weapons[p->weapon].ammo`
  `[kDOOM src/hud.c:144]`.

## Checkpoint

You can now:

- read a firing string and say which frames fire and how long the animation takes,
- decode every row of `g_weapons`,
- compute a weapon's damage range and spread,
- explain how number keys, the Down arrow and an empty weapon each choose a weapon,
- call one of two functions through a conditional expression,
- list the deliberate differences from Doom's `p_pspr.c`.

## Exercises

1. How many ticks does one full animation of the shotgun take, and how many shotgun
   blasts per second does a held fire button give?
2. Write the firing string for a weapon that fires three times per animation, with
   frames A, B and C.
3. What is the largest damage one super shotgun blast can do? The smallest, if every
   pellet hits?
4. The player holds the chainsaw, owns the fist, and presses 1 twice. What is in the
   hand after each press?
5. Why is the test `g_weapons[w].ammo < 0` written on the left of `||` in `has_ammo`?
6. Suppose line 445 were only `p->flash = islower((unsigned char)c);`, without
   `&& has_ammo(p, p->weapon)`. The player holds fire with the chaingun and exactly
   1 bullet. What happens to the ammo count, and why is the test needed?
7. Holding fire with the BFG and 80 cells: how many shots, and what does `weapon_tick`
   do after the second one?
8. Why does `next_weapon` loop `k` from 1 and not from 0?

## Answers

1. 8 frames x 4 = 32 ticks, and the next animation starts on tick 33: one blast every
   33 ticks, `35 / 33 = 1.06` per second.
2. `"abc"` (all lowercase).
3. 20 pellets x 15 = 300; 20 x 5 = 100.
4. First press: holding the chainsaw, so `w` stays 0: the fist. Second press: holding
   the fist, `p->weapon != 7`, so the chainsaw.
5. `||` stops after a true left side `[C11 6.5.14]`, so `p->ammo[-1]` is never read
   for the fist and the chainsaw.
6. The animation starts because `has_ammo` is true (1 >= 1). Frame `a` fires and
   the count drops to 0. Frame `b` is also lowercase, so without the test it would
   fire again and `fire_weapon` would subtract another bullet: the count would become
   -1, a shot would be fired with no ammo, and the status bar would show -1. The
   animation start is the only other place where ammo is checked, so a weapon that
   fires more than once per animation needs the check on every firing frame. With
   the test, `b` shows no flash, fires nothing, and the count stays at 0.
7. Two shots (80 / 40). After the second animation `wframe` is -1, `has_ammo` is
   false (0 < 40), and `best_weapon` switches to the best other weapon.
8. `k = 0` would look at the weapon already in hand, which is owned and (usually) has
   ammo, so the function would always return the current weapon.

> **Next:** [Chapter 19 - Pickups, Power-ups and Use](chapter-19-pickups-powerups-use.md)
