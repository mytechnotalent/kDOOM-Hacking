# Chapter 19 - Pickups, Power-ups and Use

> **Before you start:** [Chapter 18 - Weapons](chapter-18-weapons.md)
>
> **Goal:** finish `src/player.c`: the table of everything the player can pick up and the functions that give it, the power-up timers, the use key, the tick of a living player, armor, and `player_absorb`, which turns incoming damage into lost health.
>
> **Files:** `src/player.c` lines 41-42, 46-60, 75-88, 93-318, 559-614, 628-668, 699-707

## What you'll build

| Lines | What |
|-------|------|
| 41-42 | `USERANGE`: the reach of the use key |
| 46-49 | `give_fn`: the type of a pickup handler |
| 51-59 | `pickup_t`: one row of the pickup table |
| 75-83 | Prototypes of the nine `give_*` handlers |
| 85-87 | `power_tics`: how long each power-up lasts |
| 93-113 | `pickups`: 36 item types and what they give |
| 115-262 | The handlers: `give_health`, `give_armor`, `give_bonus_armor`, `give_ammo`, `give_weapon`, `give_key`, `give_backpack`, `give_power`, `give_mega` |
| 264-275 | `find_pickup` |
| 277-287 | `pickup_sound` |
| 289-302 | `touch_item` |
| 304-317 | `pickup_items` |
| 559-572 | `use_frac`: where the use ray meets a line |
| 574-587 | `use_target`: the nearest such line |
| 589-598 | `use_lines`: press the use key |
| 600-613 | `powers_tick`: count down power-ups and tints |
| 628-642 | `alive_tick`: everything a living player does in a tick |
| 644-657 | `armor_save` |
| 659-667 | `clear_powers` |
| 699-707 | `player_absorb` |

and the blank lines 60, 84, 88, 114, 614 and 668, which sit inside the listings.
With Chapters 17 and 18 this covers all 707 lines of `src/player.c`.

## New idea: behaviour as a table of functions

Doom identifies a pickup by its sprite and handles it in one long `switch` statement in
`P_TouchSpecialThing`, about 300 lines from `case SPR_ARM1:` to the `default:`
`[DOOM p_inter.c:338-661]`. Every case does nearly the same thing: call a "give"
function with some numbers, and leave if it returns false.

kDOOM turns that `switch` into **data**. Each pickup is one row of a table:

```
{ DoomEd number, handler function, amount, argument }
```

For example `{2012, give_health, 25, 100}` reads: "thing type 2012 (a medikit) is
handled by `give_health` with amount 25 and limit 100". The table stores a **pointer
to the handler function**. A pointer to a function holds the address of the
function's code; calling through it runs that function. To pick up an item kDOOM finds
its row and calls the handler through the pointer:

```c
k->give(p, k->amount, k->arg)
```

Nine small handlers and a 36-row table replace the 300-line switch. Adding an item
means adding a row.

### The handler type

All handlers must have the same type so that they fit into one column of the table:

```c
typedef bool (*give_fn)(player_t *p, int amount, int arg);
```

Read it from the name outwards: `give_fn` is a pointer (`*give_fn`) to a function
taking `(player_t *, int, int)` and returning `bool` `[C11 6.7.6.1]`,
`[C11 6.7.6.3]`, and `typedef` makes `give_fn` the name of that type `[C11 6.7.8]`.
The handler returns `true` if it gave something (the item disappears) and `false` if
the player did not need it (the item stays on the floor). A full-health player walking
over a medikit leaves it for later.

## How Doom picked up items

- **Touching.** When the player moves, `PIT_CheckThing` tests every nearby object. Two
  objects touch when both `|dx|` and `|dy|` are less than the sum of their radii
  (`blockdist` `[DOOM p_map.c:261-264]`). A touched object with `MF_SPECIAL` is handed
  to `P_TouchSpecialThing` `[DOOM p_map.c:331-337]`. The player's radius is 16
  `[DOOM info.c:1125]` and a pickup's is 20 (for example green armor
  `[DOOM info.c:2243]`), so they touch within 36 units.
- **Height.** `P_TouchSpecialThing` ignores an item more than the player's height (56
  `[DOOM info.c:1126]`) above the feet or more than 8 units below them
  `[DOOM p_inter.c:348-355]`, and a dead player picks up nothing
  `[DOOM p_inter.c:363-364]`.
- **Giving.** `P_GiveBody` (health, limit `MAXHEALTH` 100 `[DOOM p_local.h:33]`)
  `[DOOM p_inter.c:228-242]`, `P_GiveArmor` `[DOOM p_inter.c:251-266]`, `P_GiveCard`
  `[DOOM p_inter.c:273-283]`, `P_GivePower` `[DOOM p_inter.c:289-331]`,
  `P_GiveAmmo` `[DOOM p_inter.c:73-160]`, `P_GiveWeapon` `[DOOM p_inter.c:167-220]`.
- **After a pickup.** The item is removed, `bonuscount` grows by `BONUSADD` (6)
  `[DOOM p_inter.c:51]`, `[DOOM p_inter.c:657-658]`, and a sound plays: `sfx_itemup`
  by default `[DOOM p_inter.c:358]`, `sfx_wpnup` for weapons (for example
  `[DOOM p_inter.c:606]`), `sfx_getpow` for power-ups (for example
  `[DOOM p_inter.c:492]`).

### The pickups, checked against Doom

Every DoomEd number below was checked against the `doomednum` field of Doom's
`mobjinfo` table in `info.c`. "Clip" amounts come from Doom's `clipammo` table
`{10, 4, 20, 1}` `[DOOM p_inter.c:59]`: a clip or single item gives one clip, a box
gives five, a weapon gives two `[DOOM p_inter.c:205]`.

| DoomEd | Item | Doom type | kDOOM row | Doom gives |
|--------|------|-----------|-----------|-----------|
| 2011 | stimpack | `MT_MISC10` `[DOOM info.c:2487]` | `give_health, 10, 100` | `P_GiveBody (player, 10)` `[DOOM p_inter.c:471]` |
| 2012 | medikit | `MT_MISC11` `[DOOM info.c:2513]` | `give_health, 25, 100` | `P_GiveBody (player, 25)` `[DOOM p_inter.c:477]` |
| 2014 | health bonus | `MT_MISC2` `[DOOM info.c:2279]` | `give_health, 1, 200` | +1 up to 200 `[DOOM p_inter.c:384-386]` |
| 2013 | soulsphere | `MT_MISC12` `[DOOM info.c:2539]` | `give_health, 100, 200` | +100 up to 200 `[DOOM p_inter.c:401-403]` |
| 83 | megasphere | `MT_MEGA` `[DOOM info.c:2721]` | `give_mega` | 200 health, blue armor `[DOOM p_inter.c:412-414]` |
| 2018 | green armor | `MT_MISC0` `[DOOM info.c:2227]` | `give_armor, 100, 1` | `P_GiveArmor (player, 1)`: 100 points `[DOOM p_inter.c:371]`, `[DOOM p_inter.c:258]` |
| 2019 | blue armor | `MT_MISC1` `[DOOM info.c:2253]` | `give_armor, 200, 2` | `P_GiveArmor (player, 2)`: 200 points `[DOOM p_inter.c:377]` |
| 2015 | armor bonus | `MT_MISC3` `[DOOM info.c:2305]` | `give_bonus_armor, 1, 0` | +1 up to 200 `[DOOM p_inter.c:392-396]` |
| 2007 | clip | `MT_CLIP` `[DOOM info.c:2747]` | `give_ammo, 10, 0` | 1 clip of bullets `[DOOM p_inter.c:541]` |
| 2048 | box of bullets | `MT_MISC17` `[DOOM info.c:2773]` | `give_ammo, 50, 0` | 5 clips `[DOOM p_inter.c:548]` |
| 2008 | 4 shells | `MT_MISC22` `[DOOM info.c:2903]` | `give_ammo, 4, 1` | 1 clip of shells `[DOOM p_inter.c:578]` |
| 2049 | box of shells | `MT_MISC23` `[DOOM info.c:2929]` | `give_ammo, 20, 1` | 5 clips `[DOOM p_inter.c:584]` |
| 2047 | cell charge | `MT_MISC20` `[DOOM info.c:2851]` | `give_ammo, 20, 2` | 1 clip of cells `[DOOM p_inter.c:566]` |
| 17 | cell pack | `MT_MISC21` `[DOOM info.c:2877]` | `give_ammo, 100, 2` | 5 clips `[DOOM p_inter.c:572]` |
| 2010 | rocket | `MT_MISC18` `[DOOM info.c:2799]` | `give_ammo, 1, 3` | 1 clip of rockets `[DOOM p_inter.c:554]` |
| 2046 | box of rockets | `MT_MISC19` `[DOOM info.c:2825]` | `give_ammo, 5, 3` | 5 clips `[DOOM p_inter.c:560]` |
| 8 | backpack | `MT_MISC24` `[DOOM info.c:2955]` | `give_backpack` | double limits, 1 clip each `[DOOM p_inter.c:589-597]` |
| 2001 | shotgun | `MT_SHOTGUN` `[DOOM info.c:3111]` | `give_weapon, 8, 2` | weapon + 2 clips (8 shells) |
| 82 | super shotgun | `MT_SUPERSHOTGUN` `[DOOM info.c:3137]` | `give_weapon, 8, 8` | weapon + 8 shells |
| 2002 | chaingun | `MT_CHAINGUN` `[DOOM info.c:3007]` | `give_weapon, 20, 3` | weapon + 20 bullets |
| 2003 | rocket launcher | `MT_MISC27` `[DOOM info.c:3059]` | `give_weapon, 2, 4` | weapon + 2 rockets |
| 2004 | plasma gun | `MT_MISC28` `[DOOM info.c:3085]` | `give_weapon, 40, 5` | weapon + 40 cells |
| 2006 | BFG 9000 | `MT_MISC25` `[DOOM info.c:2981]` | `give_weapon, 40, 6` | weapon + 40 cells |
| 2005 | chainsaw | `MT_MISC26` `[DOOM info.c:3033]` | `give_weapon, 0, 7` | weapon, no ammo |
| 5 / 40 | blue card / skull | `MT_MISC4` / `MT_MISC9` `[DOOM info.c:2331]`, `[DOOM info.c:2461]` | `give_key, 0, 1` | `it_bluecard` / `it_blueskull` |
| 6 / 39 | yellow card / skull | `MT_MISC6` / `MT_MISC7` `[DOOM info.c:2383]`, `[DOOM info.c:2409]` | `give_key, 0, 2` | yellow |
| 13 / 38 | red card / skull | `MT_MISC5` / `MT_MISC8` `[DOOM info.c:2357]`, `[DOOM info.c:2435]` | `give_key, 0, 4` | red |
| 2022 | invulnerability | `MT_INV` `[DOOM info.c:2565]` | `give_power, 0, 0` | `pw_invulnerability` |
| 2023 | berserk | `MT_MISC13` `[DOOM info.c:2591]` | `give_power, 0, 1` | `pw_strength` |
| 2024 | partial invisibility | `MT_INS` `[DOOM info.c:2617]` | `give_power, 0, 2` | `pw_invisibility` |
| 2025 | radiation suit | `MT_MISC14` `[DOOM info.c:2643]` | `give_power, 0, 3` | `pw_ironfeet` |
| 2026 | computer area map | `MT_MISC15` `[DOOM info.c:2669]` | `give_power, 0, 4` | `pw_allmap` |
| 2045 | light amplification visor | `MT_MISC16` `[DOOM info.c:2695]` | `give_power, 0, 5` | `pw_infrared` |

The `give_power` argument is Doom's `powertype_t` number: `pw_invulnerability` 0,
`pw_strength` 1, `pw_invisibility` 2, `pw_ironfeet` 3, `pw_allmap` 4, `pw_infrared` 5
`[DOOM doomdef.h:214-224]`.

## Skill 1: double ammo, half damage

kDOOM's skill is a number from 1 to 5, like Doom's `-skill` option, where 1 is the
easiest. `main.c` reads it from `-skill` or `kdoom.cfg` `[kDOOM src/main.c:360]`,
and the shipped `kdoom.cfg` sets `skill = 1` `[kDOOM kdoom.cfg:24]`.

Doom's skill is the enum `skill_t`, whose first value is `sk_baby`
`[DOOM doomdef.h:147-154]` ("I'm too young to die"). `-skill 1` becomes `sk_baby`
because `d_main.c` subtracts the character `'1'`: `startskill = myargv[p+1][0]-'1'`
`[DOOM d_main.c:970]`. The global is `gameskill` `[DOOM g_game.c:99]`, set when a game
starts `[DOOM g_game.c:1450]`. `g_game.c` itself does not test `sk_baby`; the two
"trainer mode" effects are in `p_inter.c`:

- **Double ammo.** `P_GiveAmmo` doubles every ammo pickup:
  `if (gameskill == sk_baby || gameskill == sk_nightmare) num <<= 1;`
  `[DOOM p_inter.c:95-101]`. kDOOM doubles on skill 1 in `give_ammo`. Doom also
  doubles on Nightmare (skill 5); kDOOM does not.
- **Half damage.** `P_DamageMobj` halves damage to a player:
  `if (player && gameskill == sk_baby) damage >>= 1;` `[DOOM p_inter.c:799-800]`.
  kDOOM does the same in `player_absorb`, with the same `>> 1`.

So kDOOM's skill 1 matches Doom's `sk_baby`, except for the Nightmare ammo bonus.
The comment on `g_skill` says so: "Skill level 1..5 (1 is easiest: half damage, double
ammo)" `[kDOOM src/game.h:47]`.

## How Doom pressed use

`P_UseLines` `[DOOM p_map.c:1130-1148]` traces a line `USERANGE` (64 units
`[DOOM p_local.h:56]`) straight ahead of the player and looks at every linedef it
crosses, nearest first. `PTR_UseTraverse` `[DOOM p_map.c:1095-1123]` decides:

- a line without a special that leaves no opening (a wall) stops the search and plays
  `sfx_noway`, the "oof" grunt `[DOOM p_map.c:1099-1108]`;
- a line without a special that leaves an opening is skipped `[DOOM p_map.c:1109-1110]`;
- a line with a special is used (`P_UseSpecialLine`) and stops the search
  `[DOOM p_map.c:1113-1122]`. `P_UseSpecialLine` refuses lines used from the back
  (side 1), except one special `[DOOM p_switch.c:284-294]`.

kDOOM does the same in three functions: `use_frac` decides whether one line stops the
ray and where, `use_target` finds the nearest, and `use_lines` triggers it or grunts.

## How Doom applied damage to the player

`P_DamageMobj` `[DOOM p_inter.c:774]`, for a player:

1. halves the damage on `sk_baby` `[DOOM p_inter.c:799-800]`;
2. ignores it under god mode or invulnerability, unless it is 1000 or more (a
   "telefrag") `[DOOM p_inter.c:847-852]`;
3. lets armor absorb a third (green, type 1) or half (blue, type 2), but no more than
   the armor points left, removing the armor class when it runs out
   `[DOOM p_inter.c:854-869]`;
4. adds the damage left after armor to `damagecount`, capped at 100
   `[DOOM p_inter.c:875-878]`.

kDOOM's `armor_save` and `player_absorb` follow this, with two differences: god mode
and invulnerability block every amount (kDOOM has no telefrag), and `damagecount` grows
by the damage **before** armor.

### A worked example

Skill 1, green armor with 100 points, an imp's fireball hits for 24:

```
dmg   = 24 >> 1           = 12      (skill 1)
saved = 12 / 3            = 4       (green armor; integer division)
armor = 100 - 4           = 96
damagecount += 12                   (capped at 100)
return 12 - 4             = 8       health lost
```

On skill 3 the same hit: `saved = 24 / 3 = 8`, health lost 16.

## Deliberate differences in this chapter

| Behaviour | Doom | kDOOM |
|-----------|------|-------|
| Item dispatch | `switch` on the sprite | table of function pointers by DoomEd number |
| When items are touched | while the player moves (`P_TryMove`) | every tick, by distance |
| Reach below the feet | 8 units `[DOOM p_inter.c:351]` | 16 units |
| Health bonus, soulsphere at the limit | always picked up `[DOOM p_inter.c:383-407]` | left on the floor |
| Soulsphere, megasphere sound | `sfx_getpow` `[DOOM p_inter.c:406]`, `[DOOM p_inter.c:416]` | `ITEMUP` |
| Megasphere | only in Doom II (`commercial`) `[DOOM p_inter.c:410-411]` | always |
| Computer map twice | refused the second time `[DOOM p_inter.c:326-327]` | picked up |
| Keys | six cards `[DOOM d_player.h:109]` | three color bits |
| Weapon switch on new ammo | when the old count was 0 `[DOOM p_inter.c:113-157]` | none (only on running dry, Chapter 18) |
| Double ammo | `sk_baby` and `sk_nightmare` | skill 1 only |
| God mode, invulnerability | blocks damage below 1000 | blocks all damage |
| `damagecount` | grows by the damage after armor | grows by the damage before armor |
| Keys and power-ups | removed when a level is finished `[DOOM g_game.c:785-786]` | removed when the next map spawns the player |
| Power-ups while dead | frozen (`P_DeathThink` returns early `[DOOM p_user.c:258-262]`) | keep counting down |

## The C you need

- **Pointers to functions**, `typedef` of one, calling through one, comparing two with
  `==` `[C11 6.7.6.3]`, `[C11 6.7.8]`, `[C11 6.5.2.2]`, `[C11 6.5.9]`.
- **Forward declarations.** A name can only be used after its declaration
  `[C11 6.2.1]`, so the handlers are declared (prototypes, lines 75-83) before the table
  that names them, and defined later.
- **`sizeof a / sizeof a[0]`** is the number of elements of an array `a`; the standard
  itself shows this use `[C11 6.5.3.4]` (paragraph 7). Its type is `size_t`
  `[C11 7.19]`.
- **`(void)x`** evaluates `x` and throws the value away `[C11 6.3.2.2]`. kDOOM uses it
  to say "this parameter is unused on purpose", which silences the compiler's
  `-Wextra` warning.
- **An array of pointers.** `int *timer[]` is an array whose elements are pointers to
  `int` `[C11 6.7.6.1]`, `[C11 6.7.6.2]`. `*timer[i] = v` stores through element `i`.
- **Relational operators give 1 or 0** of type `int` `[C11 6.5.8]` (paragraph 6). So
  `x -= x > 0` subtracts 1 only when `x` is positive.
- **An assignment has a value**: the value stored `[C11 6.5.16]` (paragraph 3).
  `(t = f()) < best` stores and compares in one expression.
- **Bit operators** `|` `[C11 6.5.12]`, `&` `[C11 6.5.10]`, `~` `[C11 6.5.3.3]`,
  `|=` `[C11 6.5.16.2]`.
- **Integer division** drops the fraction: `20 / 3` is 6 `[C11 6.5.5]` (paragraph 6).
- **`>> 1`** on a non-negative `int` is division by 2, rounded down `[C11 6.5.7]`
  (paragraph 5).
- **`fabsf`** is the absolute value of a `float` `[C11 7.12.7.2]`.

## The code

**`src/player.c` lines 41-42**

```c
// Reach of the use key.
#define USERANGE 64.0f
```

**`src/player.c` lines 46-60**

```c
/**
 * @brief Pickup handler: gives an item, returns false if not needed
 */
typedef bool (*give_fn)(player_t *p, int amount, int arg);

/**
 * @brief What touching an item gives
 */
typedef struct {
  int type;       // DoomEd number.
  give_fn give;   // Handler.
  int amount;     // Amount given.
  int arg;        // Handler argument (limit, ammo type, weapon, key bit).
} pickup_t;

```

**`src/player.c` lines 75-88**

```c
static bool give_health(player_t *p, int amount, int limit);
static bool give_armor(player_t *p, int amount, int type);
static bool give_bonus_armor(player_t *p, int amount, int unused);
static bool give_ammo(player_t *p, int amount, int type);
static bool give_weapon(player_t *p, int amount, int weapon);
static bool give_key(player_t *p, int amount, int bit);
static bool give_backpack(player_t *p, int amount, int unused);
static bool give_power(player_t *p, int amount, int power);
static bool give_mega(player_t *p, int amount, int unused);

// Duration in ticks of each power-up (berserk counts up from 1).
static const int power_tics[] = {30 * TICRATE, 1, 60 * TICRATE,
                                 60 * TICRATE, 0, 120 * TICRATE};

```

**`src/player.c` lines 93-318**

```c
// Items the player can pick up.
static const pickup_t pickups[] = {
    {2011, give_health, 10, 100},  {2012, give_health, 25, 100},
    {2014, give_health, 1, 200},   {2013, give_health, 100, 200},
    {83, give_mega, 0, 0},         {2018, give_armor, 100, 1},
    {2019, give_armor, 200, 2},    {2015, give_bonus_armor, 1, 0},
    {2007, give_ammo, 10, 0},      {2048, give_ammo, 50, 0},
    {2008, give_ammo, 4, 1},       {2049, give_ammo, 20, 1},
    {2047, give_ammo, 20, 2},      {17, give_ammo, 100, 2},
    {2010, give_ammo, 1, 3},       {2046, give_ammo, 5, 3},
    {8, give_backpack, 0, 0},      {2001, give_weapon, 8, 2},
    {82, give_weapon, 8, 8},       {2002, give_weapon, 20, 3},
    {2003, give_weapon, 2, 4},     {2004, give_weapon, 40, 5},
    {2006, give_weapon, 40, 6},    {2005, give_weapon, 0, 7},
    {5, give_key, 0, 1},           {40, give_key, 0, 1},
    {6, give_key, 0, 2},           {39, give_key, 0, 2},
    {13, give_key, 0, 4},          {38, give_key, 0, 4},
    {2022, give_power, 0, 0},      {2023, give_power, 0, 1},
    {2024, give_power, 0, 2},      {2025, give_power, 0, 3},
    {2026, give_power, 0, 4},      {2045, give_power, 0, 5},
};

/**
 * @brief Give health up to a limit
 *
 * @param p player
 * @param amount health to add
 * @param limit maximum health
 * @return false if already at the limit
 */
static bool give_health(player_t *p, int amount, int limit) {
  if (p->mo->health >= limit)
    return false;
  p->mo->health = p->mo->health + amount > limit ? limit
                                                 : p->mo->health + amount;
  return true;
}

/**
 * @brief Give green or blue armor
 *
 * @param p player
 * @param amount armor points
 * @param type armor class
 * @return false if the current armor is already as good
 */
static bool give_armor(player_t *p, int amount, int type) {
  if (p->armor >= amount)
    return false;
  p->armor = amount;
  p->armortype = type;
  return true;
}

/**
 * @brief Give one armor point (up to 200)
 *
 * @param p player
 * @param amount armor points
 * @param unused unused
 * @return always true
 */
static bool give_bonus_armor(player_t *p, int amount, int unused) {
  (void)unused;
  p->armor = p->armor + amount > 200 ? 200 : p->armor + amount;
  p->armortype = p->armortype ? p->armortype : 1;
  return true;
}

/**
 * @brief Give ammo up to the limit (doubled on skill 1)
 *
 * @param p player
 * @param amount rounds
 * @param type ammo type (-1 gives nothing)
 * @return false if already full
 */
static bool give_ammo(player_t *p, int amount, int type) {
  if (type < 0 || p->ammo[type] >= p->maxammo[type])
    return false;
  amount = g_skill == 1 ? amount * 2 : amount;
  p->ammo[type] += amount;
  p->ammo[type] = p->ammo[type] > p->maxammo[type] ? p->maxammo[type]
                                                    : p->ammo[type];
  return true;
}

/**
 * @brief Give a weapon and its ammo, switching to it if new
 *
 * @param p player
 * @param amount ammo given with it
 * @param weapon weapon index
 * @return false if already owned with full ammo
 */
static bool give_weapon(player_t *p, int amount, int weapon) {
  bool fresh = !p->owned[weapon];
  bool got = give_ammo(p, amount, g_weapons[weapon].ammo);
  p->owned[weapon] = true;
  if (fresh && p->wframe < 0)
    p->weapon = weapon;
  return fresh || got;
}

/**
 * @brief Give a key card or skull key
 *
 * @param p player
 * @param amount unused
 * @param bit key bit (1 blue, 2 yellow, 4 red)
 * @return always true
 */
static bool give_key(player_t *p, int amount, int bit) {
  (void)amount;
  p->keys |= bit;
  return true;
}

/**
 * @brief Give a backpack: double the ammo limits and a little ammo
 *
 * @param p player
 * @param amount unused
 * @param unused unused
 * @return always true
 */
static bool give_backpack(player_t *p, int amount, int unused) {
  static const int extra[NUM_AMMO] = {10, 4, 20, 1};
  static const int doubled[NUM_AMMO] = {400, 100, 600, 100};
  (void)amount, (void)unused;
  for (int i = 0; i < NUM_AMMO; ++i) {
    p->maxammo[i] = doubled[i];
    give_ammo(p, extra[i], i);
  }
  return true;
}

/**
 * @brief Give a power-up
 *
 * @param p player
 * @param amount unused
 * @param power 0 invulnerability, 1 berserk, 2 invisibility, 3 radiation
 *              suit, 4 computer map, 5 light amplification
 * @return always true
 */
static bool give_power(player_t *p, int amount, int power) {
  int *timer[] = {&p->invuln, &p->strength, &p->invis,
                  &p->suit,   NULL,         &p->infra};
  (void)amount;
  if (timer[power])
    *timer[power] = power_tics[power];
  if (power == 1)
    give_health(p, 100, 100), p->weapon = 0, p->wframe = -1;
  return power == 4 ? (p->allmap = true) : true;
}

/**
 * @brief Give a megasphere: 200 health and blue armor
 *
 * @param p player
 * @param amount unused
 * @param unused unused
 * @return always true
 */
static bool give_mega(player_t *p, int amount, int unused) {
  (void)amount, (void)unused;
  p->mo->health = 200;
  return give_armor(p, 200, 2) || true;
}

/**
 * @brief Find what an item type gives
 *
 * @param type DoomEd number
 * @return pickup definition or NULL
 */
static const pickup_t *find_pickup(int type) {
  for (size_t i = 0; i < sizeof(pickups) / sizeof(pickups[0]); ++i)
    if (pickups[i].type == type)
      return &pickups[i];
  return NULL;
}

/**
 * @brief Sound played when picking up an item
 *
 * @param k pickup definition
 * @return sound name
 */
static const char *pickup_sound(const pickup_t *k) {
  return k->give == give_weapon  ? "WPNUP"
         : k->give == give_power ? "GETPOW"
                                 : "ITEMUP";
}

/**
 * @brief Try to pick up an item
 *
 * @param p player
 * @param it item object
 */
static void touch_item(player_t *p, mobj_t *it) {
  const pickup_t *k = find_pickup(it->info->type);
  if (!k || !k->give(p, k->amount, k->arg))
    return;
  sound_play(pickup_sound(k), it->x, it->y);
  p->bonuscount = 6;
  mobj_remove(it);
}

/**
 * @brief Pick up every item the player is touching
 *
 * @param p player
 */
static void pickup_items(player_t *p) {
  for (int i = 0; i < MAX_MOBJS; ++i) {
    mobj_t *it = &g_mobjs[i];
    if (it->info && (it->flags & MF_SPECIAL) &&
        fabsf(it->x - p->mo->x) < 36.0f && fabsf(it->y - p->mo->y) < 36.0f &&
        it->z <= p->mo->z + 56.0f && it->z + 16.0f >= p->mo->z)
      touch_item(p, it);
  }
}

```

**`src/player.c` lines 559-614**

```c
/**
 * @brief Where the use ray meets a linedef that stops it
 *
 * @param mo player body
 * @param l linedef
 * @return fraction along the use ray, or 2 if it does not stop the ray
 */
static float use_frac(const mobj_t *mo, const line_t *l) {
  float t = map_cross(mo->x, mo->y, cosf(mo->angle) * USERANGE,
                      sinf(mo->angle) * USERANGE, l);
  bool stops = l->special || !l->back || l->back->ceil <= l->back->floor ||
               l->front->ceil <= l->front->floor;
  return t >= 0 && stops ? t : 2.0f;
}

/**
 * @brief Nearest linedef the use key reaches
 *
 * @param mo player body
 * @return linedef or NULL
 */
static line_t *use_target(const mobj_t *mo) {
  line_t *best = NULL;
  float best_t = 2.0f, t;
  for (int i = 0; i < g_map.num_lines; ++i)
    if ((t = use_frac(mo, &g_map.lines[i])) < best_t)
      best = &g_map.lines[i], best_t = t;
  return best;
}

/**
 * @brief Press use: trigger the nearest special in front of the player
 *
 * @param mo player body
 */
static void use_lines(mobj_t *mo) {
  line_t *l = use_target(mo);
  if (l && map_front(l, mo->x, mo->y) && !spec_use(l, mo))
    sound_play("NOWAY", mo->x, mo->y);
}

/**
 * @brief Count down power-ups and screen tints
 *
 * @param p player
 */
static void powers_tick(player_t *p) {
  p->invuln -= p->invuln > 0, p->invis -= p->invis > 0;
  p->suit -= p->suit > 0, p->infra -= p->infra > 0;
  p->strength += p->strength > 0;
  p->damagecount -= p->damagecount > 0;
  p->bonuscount -= p->bonuscount > 0;
  p->mo->flags = p->invis ? p->mo->flags | MF_SHADOW
                          : p->mo->flags & ~MF_SHADOW;
}

```

**`src/player.c` lines 628-668**

```c
/**
 * @brief Everything a living player does in a tick
 *
 * @param p player
 * @param cmd input
 */
static void alive_tick(player_t *p, const ticcmd_t *cmd) {
  p->mo->angle += cmd->turn;
  move(p, cmd);
  jump(p, cmd->jump);
  weapon_tick(p, cmd);
  pickup_items(p);
  if (cmd->use)
    use_lines(p->mo);
}

/**
 * @brief Split damage between armor and health
 *
 * @param p player
 * @param dmg incoming damage
 * @return damage absorbed by armor
 */
static int armor_save(player_t *p, int dmg) {
  int saved = p->armortype ? dmg / (p->armortype == 1 ? 3 : 2) : 0;
  saved = saved > p->armor ? p->armor : saved;
  p->armor -= saved;
  p->armortype = p->armor ? p->armortype : 0;
  return saved;
}

/**
 * @brief Remove keys and power-ups (done at the start of every map)
 *
 * @param p player
 */
static void clear_powers(player_t *p) {
  p->keys = p->invuln = p->invis = p->suit = p->infra = p->strength = 0;
  p->allmap = false;
}

```

**`src/player.c` lines 699-707**

```c
int player_absorb(int dmg) {
  player_t *p = &g_player;
  if (p->invuln || p->god)
    return 0;
  dmg = g_skill == 1 ? dmg >> 1 : dmg;
  int saved = armor_save(p, dmg);
  p->damagecount = p->damagecount + dmg > 100 ? 100 : p->damagecount + dmg;
  return dmg - saved;
}
```

## Line by line

### `USERANGE` (lines 41-42)

```c
// Reach of the use key.
#define USERANGE 64.0f
```

The use key reaches 64 map units in front of the player, Doom's `USERANGE`
`(64*FRACUNIT)` `[DOOM p_local.h:56]`. (Lines 43-45 are Chapter 18's `WEAPON_TICS`.)

### `give_fn` (lines 46-50)

```c
/**
 * @brief Pickup handler: gives an item, returns false if not needed
 */
```

"Pickup handler: gives an item, returns false if not needed".

```c
typedef bool (*give_fn)(player_t *p, int amount, int arg);
```

The function pointer type explained under "The handler type" above. The parameter
names `p`, `amount` and `arg` only document the meaning; their scope ends at the `)`
of the declaration `[C11 6.2.1]` (function prototype scope).

```c

```

Blank line.

### `pickup_t` (lines 51-60)

```c
/**
 * @brief What touching an item gives
 */
```

"What touching an item gives".

```c
typedef struct {
  int type;       // DoomEd number.
```

`type` is the DoomEd number of the item, the number stored in the map for that thing
(Appendix 6).

```c
  give_fn give;   // Handler.
```

`give` is the handler, a `give_fn`.

```c
  int amount;     // Amount given.
  int arg;        // Handler argument (limit, ammo type, weapon, key bit).
```

`amount` and `arg` are passed to the handler. What `arg` means depends on the
handler: a health limit, an armor class, an ammo type, a weapon index, a key bit or a
power-up number.

```c
} pickup_t;

```

The type is named `pickup_t`. Blank line. (Lines 61-74 are Chapters 17 and 18.)

### The handler prototypes (lines 75-84)

```c
static bool give_health(player_t *p, int amount, int limit);
static bool give_armor(player_t *p, int amount, int type);
static bool give_bonus_armor(player_t *p, int amount, int unused);
```

Declarations of the first three handlers, without bodies. They let the `pickups` table
(line 94) name `give_health` and friends before their definitions (line 123 and
later) `[C11 6.2.1]`. Each has the `give_fn` shape: `(player_t *, int, int)` returning
`bool`. The third parameter's name differs per handler (`limit`, `type`, `unused`) to
document what `arg` means for it.

```c
static bool give_ammo(player_t *p, int amount, int type);
static bool give_weapon(player_t *p, int amount, int weapon);
static bool give_key(player_t *p, int amount, int bit);
```

Ammo (`type`), weapon (`weapon`) and key (`bit`) handlers.

```c
static bool give_backpack(player_t *p, int amount, int unused);
static bool give_power(player_t *p, int amount, int power);
static bool give_mega(player_t *p, int amount, int unused);
```

Backpack, power-up (`power`) and megasphere handlers.

```c

```

Blank line.

### `power_tics` (lines 85-88)

```c
// Duration in ticks of each power-up (berserk counts up from 1).
static const int power_tics[] = {30 * TICRATE, 1, 60 * TICRATE,
                                 60 * TICRATE, 0, 120 * TICRATE};
```

How many ticks each power-up lasts, indexed by the power-up number:

| Index | Power-up | Value | Seconds | Doom |
|-------|----------|-------|---------|------|
| 0 | invulnerability | `30 * 35 = 1050` | 30 | `INVULNTICS` `[DOOM doomdef.h:235]` |
| 1 | berserk | `1` | counts up | `powers[pw_strength] = 1` `[DOOM p_inter.c:322]` |
| 2 | invisibility | `60 * 35 = 2100` | 60 | `INVISTICS` `[DOOM doomdef.h:236]` |
| 3 | radiation suit | `60 * 35 = 2100` | 60 | `IRONTICS` `[DOOM doomdef.h:238]` |
| 4 | computer map | `0` | permanent (not a timer) | |
| 5 | light amplification | `120 * 35 = 4200` | 120 | `INFRATICS` `[DOOM doomdef.h:237]` |

`TICRATE` comes from `game.h`. `static const int power_tics[]` gets its size, 6, from
the initializer `[C11 6.7.9]`.

```c

```

Blank line. (Lines 89-92 are Chapter 18's `cycle`.)

### `pickups` (lines 93-114)

```c
// Items the player can pick up.
static const pickup_t pickups[] = {
```

The table, private to the file (`static`) and read-only (`const`). The size comes from
the 36 initializers. Two rows per line keep it short.

```c
    {2011, give_health, 10, 100},  {2012, give_health, 25, 100},
    {2014, give_health, 1, 200},   {2013, give_health, 100, 200},
```

Stimpack (+10 up to 100), medikit (+25 up to 100), health bonus (+1 up to 200),
soulsphere (+100 up to 200).

```c
    {83, give_mega, 0, 0},         {2018, give_armor, 100, 1},
    {2019, give_armor, 200, 2},    {2015, give_bonus_armor, 1, 0},
```

Megasphere; green armor (100 points, class 1); blue armor (200 points, class 2); armor
bonus (+1).

```c
    {2007, give_ammo, 10, 0},      {2048, give_ammo, 50, 0},
    {2008, give_ammo, 4, 1},       {2049, give_ammo, 20, 1},
```

Clip (10 bullets), box of bullets (50), 4 shells, box of shells (20). The last number
is the ammo type: 0 bullets, 1 shells.

```c
    {2047, give_ammo, 20, 2},      {17, give_ammo, 100, 2},
    {2010, give_ammo, 1, 3},       {2046, give_ammo, 5, 3},
```

Cell charge (20 cells), cell pack (100), rocket (1), box of rockets (5). Types 2
cells, 3 rockets.

```c
    {8, give_backpack, 0, 0},      {2001, give_weapon, 8, 2},
    {82, give_weapon, 8, 8},       {2002, give_weapon, 20, 3},
```

Backpack; shotgun with 8 shells (weapon 2); super shotgun with 8 shells (weapon 8);
chaingun with 20 bullets (weapon 3).

```c
    {2003, give_weapon, 2, 4},     {2004, give_weapon, 40, 5},
    {2006, give_weapon, 40, 6},    {2005, give_weapon, 0, 7},
```

Rocket launcher with 2 rockets (weapon 4); plasma gun with 40 cells (5); BFG with 40
cells (6); chainsaw (7), with no ammo.

```c
    {5, give_key, 0, 1},           {40, give_key, 0, 1},
    {6, give_key, 0, 2},           {39, give_key, 0, 2},
    {13, give_key, 0, 4},          {38, give_key, 0, 4},
```

Keys: blue card 5 and blue skull 40 both set bit 1; yellow card 6 and skull 39 set
bit 2; red card 13 and skull 38 set bit 4.

```c
    {2022, give_power, 0, 0},      {2023, give_power, 0, 1},
    {2024, give_power, 0, 2},      {2025, give_power, 0, 3},
    {2026, give_power, 0, 4},      {2045, give_power, 0, 5},
```

Power-ups 0 to 5, in Doom's `powertype_t` order: invulnerability 2022, berserk 2023,
partial invisibility 2024, radiation suit 2025, computer map 2026, light
amplification visor 2045.

```c
};

```

End of the table; blank line.

### `give_health` (lines 115-130)

```c
/**
 * @brief Give health up to a limit
 *
```

"Give health up to a limit". The Doxygen block documents each parameter and the return
value; every function in the file has one.

```c
 * @param p player
 * @param amount health to add
 * @param limit maximum health
```

Line 118, `@param p`, documents the parameter `p`: "player"; line 119, `@param amount`, documents the parameter `amount`: "health to add"; line 120, `@param limit`, documents the parameter `limit`: "maximum health".

```c
 * @return false if already at the limit
 */
```

Line 121, `@return`, documents the return value: "false if already at the limit"; line 122, ` */`, closes the Doxygen comment.

```c
static bool give_health(player_t *p, int amount, int limit) {
  if (p->mo->health >= limit)
    return false;
```

Line 123 is the function header. `give_health` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `bool` and takes `player_t *p`, `int amount`, `int limit`.

Already at (or above) the limit: not needed, leave the item. The health lives in the
body, `p->mo->health`, while a map runs (Chapter 16).

```c
  p->mo->health = p->mo->health + amount > limit ? limit
                                                 : p->mo->health + amount;
```

Add `amount`, but not past `limit`. The conditional is split over two lines for width.
Examples: 95 health + stimpack (10, limit 100) gives 100. 150 health + soulsphere
(100, limit 200) gives 200.

```c
  return true;
}

```

Picked up. The function ends; blank line.

### `give_armor` (lines 131-146)

```c
/**
 * @brief Give green or blue armor
 *
```

"Give green or blue armor".

```c
 * @param p player
 * @param amount armor points
 * @param type armor class
```

Line 134, `@param p`, documents the parameter `p`: "player"; line 135, `@param amount`, documents the parameter `amount`: "armor points"; line 136, `@param type`, documents the parameter `type`: "armor class".

```c
 * @return false if the current armor is already as good
 */
```

Line 137, `@return`, documents the return value: "false if the current armor is already as good"; line 138, ` */`, closes the Doxygen comment.

```c
static bool give_armor(player_t *p, int amount, int type) {
  if (p->armor >= amount)
    return false;
```

Line 139 is the function header. `give_armor` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `bool` and takes `player_t *p`, `int amount`, `int type`.

If the current points are already at least as many, leave the armor. With 150 points
of blue armor, green armor (100) stays on the floor. This is Doom's test
`if (player->armorpoints >= hits) return false;` `[DOOM p_inter.c:259-260]`.

```c
  p->armor = amount;
  p->armortype = type;
  return true;
```

Replace points and class. Note it compares only points: with 50 points of blue armor,
green armor is taken and the class drops to green, as in Doom.

```c
}

```

The function ends; blank line.

### `give_bonus_armor` (lines 147-161)

```c
/**
 * @brief Give one armor point (up to 200)
 *
```

"Give one armor point (up to 200)".

```c
 * @param p player
 * @param amount armor points
 * @param unused unused
```

Line 150, `@param p`, documents the parameter `p`: "player"; line 151, `@param amount`, documents the parameter `amount`: "armor points"; line 152, `@param unused`, documents the parameter `unused`: "unused".

```c
 * @return always true
 */
```

Line 153, `@return`, documents the return value: "always true"; line 154, ` */`, closes the Doxygen comment.

```c
static bool give_bonus_armor(player_t *p, int amount, int unused) {
  (void)unused;
```

Line 155 is the function header. `give_bonus_armor` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `bool` and takes `player_t *p`, `int amount`, `int unused`.

`(void)unused;` uses the unused parameter so that `-Wextra` does not warn about it
`[C11 6.3.2.2]`. The handler must have the `give_fn` shape even if it ignores an
argument.

```c
  p->armor = p->armor + amount > 200 ? 200 : p->armor + amount;
```

Add `amount` (1), at most 200.

```c
  p->armortype = p->armortype ? p->armortype : 1;
  return true;
```

Keep the current class, or make it green (1) if there was no armor, as in Doom
`[DOOM p_inter.c:395-396]`. Always picked up, even at 200 (Doom does the same).

```c
}

```

The function ends; blank line.

### `give_ammo` (lines 162-179)

```c
/**
 * @brief Give ammo up to the limit (doubled on skill 1)
 *
```

"Give ammo up to the limit (doubled on skill 1)". `type` -1 is allowed and means
"nothing", which happens for the chainsaw in `give_weapon`.

```c
 * @param p player
 * @param amount rounds
 * @param type ammo type (-1 gives nothing)
```

Line 165, `@param p`, documents the parameter `p`: "player"; line 166, `@param amount`, documents the parameter `amount`: "rounds"; line 167, `@param type`, documents the parameter `type`: "ammo type (-1 gives nothing)".

```c
 * @return false if already full
 */
```

Line 168, `@return`, documents the return value: "false if already full"; line 169, ` */`, closes the Doxygen comment.

```c
static bool give_ammo(player_t *p, int amount, int type) {
  if (type < 0 || p->ammo[type] >= p->maxammo[type])
    return false;
```

Line 170 is the function header. `give_ammo` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `bool` and takes `player_t *p`, `int amount`, `int type`.

No ammo type, or already full: not needed. `||` stops after a true left side
`[C11 6.5.14]`, so `p->ammo[-1]` is never read.

```c
  amount = g_skill == 1 ? amount * 2 : amount;
```

Skill 1 doubles the amount: Doom's `sk_baby` rule `[DOOM p_inter.c:95-101]`. A clip
gives 20 bullets instead of 10.

```c
  p->ammo[type] += amount;
  p->ammo[type] = p->ammo[type] > p->maxammo[type] ? p->maxammo[type]
                                                    : p->ammo[type];
```

Add, then cut back to the limit. With 195 bullets (limit 200) a clip gives 5.

```c
  return true;
}

```

Picked up. The function ends; blank line.

### `give_weapon` (lines 180-196)

```c
/**
 * @brief Give a weapon and its ammo, switching to it if new
 *
```

"Give a weapon and its ammo, switching to it if new".

```c
 * @param p player
 * @param amount ammo given with it
 * @param weapon weapon index
```

Line 183, `@param p`, documents the parameter `p`: "player"; line 184, `@param amount`, documents the parameter `amount`: "ammo given with it"; line 185, `@param weapon`, documents the parameter `weapon`: "weapon index".

```c
 * @return false if already owned with full ammo
 */
```

Line 186, `@return`, documents the return value: "false if already owned with full ammo"; line 187, ` */`, closes the Doxygen comment.

```c
static bool give_weapon(player_t *p, int amount, int weapon) {
  bool fresh = !p->owned[weapon];
```

Line 188 is the function header. `give_weapon` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `bool` and takes `player_t *p`, `int amount`, `int weapon`.

`fresh` is true if the player did not have this weapon yet.

```c
  bool got = give_ammo(p, amount, g_weapons[weapon].ammo);
```

Give the ammo that comes with it, of the weapon's ammo type (`g_weapons[weapon].ammo`,
Chapter 18). For the chainsaw that type is -1, so `got` is `false`.

```c
  p->owned[weapon] = true;
```

Now the player owns it.

```c
  if (fresh && p->wframe < 0)
    p->weapon = weapon;
```

A new weapon goes into the hand, but only if the current weapon is ready
(`wframe < 0`). Switching in the middle of a firing animation would make `wframe`
index the wrong firing string. Doom always requests the switch with `pendingweapon`
`[DOOM p_inter.c:216]` and performs it when the gun is ready.

```c
  return fresh || got;
}

```

The item is taken if the weapon was new **or** some ammo was taken. A second shotgun
with full shells stays on the floor. The function ends; blank line.

### `give_key` (lines 197-210)

```c
/**
 * @brief Give a key card or skull key
 *
```

"Give a key card or skull key".

```c
 * @param p player
 * @param amount unused
 * @param bit key bit (1 blue, 2 yellow, 4 red)
```

Line 200, `@param p`, documents the parameter `p`: "player"; line 201, `@param amount`, documents the parameter `amount`: "unused"; line 202, `@param bit`, documents the parameter `bit`: "key bit (1 blue, 2 yellow, 4 red)".

```c
 * @return always true
 */
```

Line 203, `@return`, documents the return value: "always true"; line 204, ` */`, closes the Doxygen comment.

```c
static bool give_key(player_t *p, int amount, int bit) {
  (void)amount;
  p->keys |= bit;
```

Line 205 is the function header. `give_key` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `bool` and takes `player_t *p`, `int amount`, `int bit`.

`(void)amount;` marks the parameter unused. `p->keys |= bit` sets the key's bit and
keeps the others `[C11 6.5.16.2]`, `[C11 6.5.12]`: with `keys == 1` (blue), a red key
(4) gives `1 | 4 = 5`.

```c
  return true;
}

```

Always picked up. The function ends; blank line.

### `give_backpack` (lines 211-229)

```c
/**
 * @brief Give a backpack: double the ammo limits and a little ammo
 *
```

"Give a backpack: double the ammo limits and a little ammo".

```c
 * @param p player
 * @param amount unused
 * @param unused unused
```

Line 214, `@param p`, documents the parameter `p`: "player"; line 215, `@param amount`, documents the parameter `amount`: "unused"; line 216, `@param unused`, documents the parameter `unused`: "unused".

```c
 * @return always true
 */
```

Line 217, `@return`, documents the return value: "always true"; line 218, ` */`, closes the Doxygen comment.

```c
static bool give_backpack(player_t *p, int amount, int unused) {
  static const int extra[NUM_AMMO] = {10, 4, 20, 1};
```

Line 219 is the function header. `give_backpack` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `bool` and takes `player_t *p`, `int amount`, `int unused`.

`extra` is one clip of each ammo type, Doom's `clipammo` `[DOOM p_inter.c:59]`.

```c
  static const int doubled[NUM_AMMO] = {400, 100, 600, 100};
```

`doubled` is twice Doom's `maxammo` `{200, 50, 300, 50}` `[DOOM p_inter.c:58]`.
Setting the limits to fixed values (instead of multiplying by 2 as Doom does
`[DOOM p_inter.c:592-593]`) means a second backpack does not double them again; Doom
prevents that with its `backpack` flag `[DOOM p_inter.c:590]`.

```c
  (void)amount, (void)unused;
```

Both unused parameters in one statement: `(void)amount, (void)unused` is one comma
expression `[C11 6.5.17]`.

```c
  for (int i = 0; i < NUM_AMMO; ++i) {
    p->maxammo[i] = doubled[i];
```

For each of the four ammo types (`i` 0 to 3): raise the limit to the doubled value.

```c
    give_ammo(p, extra[i], i);
  }
```

Then give one clip (doubled on skill 1 by `give_ammo`). The return value of
`give_ammo` is ignored: a full type simply gets nothing. The `}` closes the loop body.

```c
  return true;
}

```

A backpack is always picked up. The function ends; blank line.

### `give_power` (lines 230-249)

```c
/**
 * @brief Give a power-up
 *
```

"Give a power-up". The `@param power` text continues on line 236, indented to line up.

```c
 * @param p player
 * @param amount unused
 * @param power 0 invulnerability, 1 berserk, 2 invisibility, 3 radiation
```

Line 233, `@param p`, documents the parameter `p`: "player"; line 234, `@param amount`, documents the parameter `amount`: "unused"; line 235, `@param power`, documents the parameter `power`: "0 invulnerability, 1 berserk, 2 invisibility, 3 radiation".

```c
 *              suit, 4 computer map, 5 light amplification
 * @return always true
 */
```

Line 236 continues the description of the previous tag: "suit, 4 computer map, 5 light amplification"; line 237, `@return`, documents the return value: "always true"; line 238, ` */`, closes the Doxygen comment.

```c
static bool give_power(player_t *p, int amount, int power) {
  int *timer[] = {&p->invuln, &p->strength, &p->invis,
                  &p->suit,   NULL,         &p->infra};
```

`timer` is an array of six pointers to `int` `[C11 6.7.6.2]`: for each power-up number,
the address of its counter in `*p`, or `NULL` for the computer map, which has no
timer. Because `timer` is an ordinary local array (automatic storage), its initializers
may be addresses computed at run time; only static arrays need constant initializers
`[C11 6.7.9]` (paragraph 4).

```c
  (void)amount;
```

`amount` is unused.

```c
  if (timer[power])
    *timer[power] = power_tics[power];
```

If the power-up has a timer, set it: `*timer[power]` is the counter itself. Picking up
invulnerability with 200 ticks left sets it back to 1050.

```c
  if (power == 1)
    give_health(p, 100, 100), p->weapon = 0, p->wframe = -1;
```

Berserk (1) also heals to 100 and puts the fist in hand, as in Doom (`P_GiveBody
(player, 100)` `[DOOM p_inter.c:321]`, `pendingweapon = wp_fist`
`[DOOM p_inter.c:499-500]`). The comma operator `[C11 6.5.17]` runs three
expressions on one line, left to right: heal, put the fist in hand, and set
`wframe = -1`.

Unlike `give_weapon`, this switch does not wait for the weapon to be ready, so it
must also end any firing animation: `wframe = -1` makes the fist ready at once.
Without it, a berserk picked up during a shotgun or super shotgun animation would
leave `wframe` pointing into the old weapon's longer firing string while the hand now
holds the fist (Exercise 7).

```c
  return power == 4 ? (p->allmap = true) : true;
}

```

For the computer map (4), set `allmap` and return the value of that assignment, `true`
`[C11 6.5.16]`; for the others return `true`. Every power-up is picked up. The function
ends; blank line.

### `give_mega` (lines 250-263)

```c
/**
 * @brief Give a megasphere: 200 health and blue armor
 *
```

"Give a megasphere: 200 health and blue armor".

```c
 * @param p player
 * @param amount unused
 * @param unused unused
```

Line 253, `@param p`, documents the parameter `p`: "player"; line 254, `@param amount`, documents the parameter `amount`: "unused"; line 255, `@param unused`, documents the parameter `unused`: "unused".

```c
 * @return always true
 */
```

Line 256, `@return`, documents the return value: "always true"; line 257, ` */`, closes the Doxygen comment.

```c
static bool give_mega(player_t *p, int amount, int unused) {
  (void)amount, (void)unused;
  p->mo->health = 200;
```

Line 258 is the function header. `give_mega` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `bool` and takes `player_t *p`, `int amount`, `int unused`.

Health becomes exactly 200 (Doom `[DOOM p_inter.c:412-413]`).

```c
  return give_armor(p, 200, 2) || true;
}

```

Give blue armor (200 points, class 2). `give_armor(...) || true` is always true: even
when the armor is already 200, the megasphere is picked up for its health. If
`give_armor` returns true, `||` does not evaluate `true`; either way the result is 1
`[C11 6.5.14]`. The function ends; blank line.

### `find_pickup` (lines 264-276)

```c
/**
 * @brief Find what an item type gives
 *
```

"Find what an item type gives". It returns a pointer into the table, or `NULL`.

```c
 * @param type DoomEd number
 * @return pickup definition or NULL
 */
```

Line 267, `@param type`, documents the parameter `type`: "DoomEd number"; line 268, `@return`, documents the return value: "pickup definition or NULL"; line 269, ` */`, closes the Doxygen comment.

```c
static const pickup_t *find_pickup(int type) {
  for (size_t i = 0; i < sizeof(pickups) / sizeof(pickups[0]); ++i)
```

Line 270 is the function header. `find_pickup` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `const pickup_t *` and takes `int type`.

`sizeof(pickups) / sizeof(pickups[0])` is the number of rows, 36 `[C11 6.5.3.4]`.
`size_t` is the unsigned type `sizeof` produces `[C11 7.19]`, so `i` has the same type
as the bound.

```c
    if (pickups[i].type == type)
      return &pickups[i];
```

The row with the matching DoomEd number. `&pickups[i]` is its address.

```c
  return NULL;
}

```

Not in the table: `NULL`. The function ends; blank line.

### `pickup_sound` (lines 277-288)

```c
/**
 * @brief Sound played when picking up an item
 *
```

"Sound played when picking up an item".

```c
 * @param k pickup definition
 * @return sound name
 */
```

Line 280, `@param k`, documents the parameter `k`: "pickup definition"; line 281, `@return`, documents the return value: "sound name"; line 282, ` */`, closes the Doxygen comment.

```c
static const char *pickup_sound(const pickup_t *k) {
```

The function takes a pointer to a row and returns a pointer to a constant string, the
sound name.

```c
  return k->give == give_weapon  ? "WPNUP"
         : k->give == give_power ? "GETPOW"
                                 : "ITEMUP";
```

A nested conditional, grouped from the right `[C11 6.5.15]`. Two pointers to functions are equal only if they point to the same function
`[C11 6.5.9]` (paragraph 6), so `k->give == give_weapon` asks "is this a weapon row?".
Weapons play `DSWPNUP`, power-ups `DSGETPOW`, everything else `DSITEMUP`, Doom's three
pickup sounds.

```c
}

```

The function ends; blank line.

### `touch_item` (lines 289-303)

```c
/**
 * @brief Try to pick up an item
 *
```

"Try to pick up an item". `it` is the item's map object.

```c
 * @param p player
 * @param it item object
 */
```

Line 292, `@param p`, documents the parameter `p`: "player"; line 293, `@param it`, documents the parameter `it`: "item object"; line 294, ` */`, closes the Doxygen comment.

```c
static void touch_item(player_t *p, mobj_t *it) {
  const pickup_t *k = find_pickup(it->info->type);
```

Line 295 is the function header. `touch_item` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`, `mobj_t *it`.

Look up the item's row by its type, `it->info->type` (Chapter 10).

```c
  if (!k || !k->give(p, k->amount, k->arg))
    return;
```

No row, or the handler said "not needed": do nothing. `k->give(...)` calls the handler
through the pointer stored in the row `[C11 6.5.2.2]`. `||` stops after `!k` is true,
so a `NULL` row is never called.

```c
  sound_play(pickup_sound(k), it->x, it->y);
```

Play the pickup sound at the item's position.

```c
  p->bonuscount = 6;
```

Start the gold screen tint: 6 ticks, Doom's `BONUSADD` `[DOOM p_inter.c:51]`.

```c
  mobj_remove(it);
}

```

Remove the item from the world (Chapter 12). The function ends; blank line.

### `pickup_items` (lines 304-318)

```c
/**
 * @brief Pick up every item the player is touching
 *
```

"Pick up every item the player is touching".

```c
 * @param p player
 */
```

Line 307, `@param p`, documents the parameter `p`: "player"; line 308, ` */`, closes the Doxygen comment.

```c
static void pickup_items(player_t *p) {
  for (int i = 0; i < MAX_MOBJS; ++i) {
    mobj_t *it = &g_mobjs[i];
```

Line 309 is the function header. `pickup_items` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`.

Look at every slot of the object pool, `MAX_MOBJS` (2048) of them.

```c
    if (it->info && (it->flags & MF_SPECIAL) &&
```

A live object (`it->info` is not `NULL`) with the `MF_SPECIAL` flag (a pickup,
Chapter 10).

```c
        fabsf(it->x - p->mo->x) < 36.0f && fabsf(it->y - p->mo->y) < 36.0f &&
```

Horizontally within 36 units in both x and y: the player's radius 16 plus a pickup's
radius 20, Doom's `blockdist` test `[DOOM p_map.c:261-264]`.

```c
        it->z <= p->mo->z + 56.0f && it->z + 16.0f >= p->mo->z)
      touch_item(p, it);
```

Vertically: the item's base is no higher than the player's head (`z + 56`), and the
item's top (`z + 16`) is no lower than the player's feet. Then try to pick it up.

```c
  }
}

```

The `}` closes the loop body, the next one the function; blank line. (Lines 319-558
are Chapters 18 and 17.)

### `use_frac` (lines 559-573)

```c
/**
 * @brief Where the use ray meets a linedef that stops it
 *
```

"Where the use ray meets a linedef that stops it". The answer is a fraction along the
ray: 0 at the player, 1 at 64 units.

```c
 * @param mo player body
 * @param l linedef
 * @return fraction along the use ray, or 2 if it does not stop the ray
```

Line 562, `@param mo`, documents the parameter `mo`: "player body"; line 563, `@param l`, documents the parameter `l`: "linedef"; line 564, `@return`, documents the return value: "fraction along the use ray, or 2 if it does not stop the ray".

```c
 */
```

Line 565, ` */`, closes the Doxygen comment.

```c
static float use_frac(const mobj_t *mo, const line_t *l) {
  float t = map_cross(mo->x, mo->y, cosf(mo->angle) * USERANGE,
                      sinf(mo->angle) * USERANGE, l);
```

`map_cross` (Chapter 9) intersects the segment from the player to a point 64 units
ahead (`cos(angle) * 64`, `sin(angle) * 64`) with the linedef and returns the fraction
along the segment, or -1 if they do not cross `[kDOOM src/map.h:191-201]`.

```c
  bool stops = l->special || !l->back || l->back->ceil <= l->back->floor ||
               l->front->ceil <= l->front->floor;
```

The line stops the ray if it has a special (a door, switch, lift), or it is one-sided
(a solid wall, `back` is `NULL`), or either side's sector is closed (ceiling at or
below the floor, like a shut door).

```c
  return t >= 0 && stops ? t : 2.0f;
}

```

Return the fraction for a stopping line that is crossed, otherwise 2, a value larger
than any real fraction. The function ends; blank line.

### `use_target` (lines 574-588)

```c
/**
 * @brief Nearest linedef the use key reaches
 *
```

"Nearest linedef the use key reaches".

```c
 * @param mo player body
 * @return linedef or NULL
 */
```

Line 577, `@param mo`, documents the parameter `mo`: "player body"; line 578, `@return`, documents the return value: "linedef or NULL"; line 579, ` */`, closes the Doxygen comment.

```c
static line_t *use_target(const mobj_t *mo) {
  line_t *best = NULL;
  float best_t = 2.0f, t;
```

Line 580 is the function header. `use_target` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `line_t *` and takes `const mobj_t *mo`.

No line yet; the best fraction so far is 2 (nothing).

```c
  for (int i = 0; i < g_map.num_lines; ++i)
    if ((t = use_frac(mo, &g_map.lines[i])) < best_t)
      best = &g_map.lines[i], best_t = t;
```

For every linedef of the map: `(t = use_frac(...)) < best_t` stores the fraction in
`t` and compares it in one expression `[C11 6.5.16]`. A nearer line replaces the best;
the comma operator updates both variables.

```c
  return best;
}

```

Return the nearest stopping line, or `NULL`. The function ends; blank line.

### `use_lines` (lines 589-599)

```c
/**
 * @brief Press use: trigger the nearest special in front of the player
 *
```

"Press use: trigger the nearest special in front of the player".

```c
 * @param mo player body
 */
```

Line 592, `@param mo`, documents the parameter `mo`: "player body"; line 593, ` */`, closes the Doxygen comment.

```c
static void use_lines(mobj_t *mo) {
  line_t *l = use_target(mo);
```

Line 594 is the function header. `use_lines` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `mobj_t *mo`.

Find the line.

```c
  if (l && map_front(l, mo->x, mo->y) && !spec_use(l, mo))
    sound_play("NOWAY", mo->x, mo->y);
```

If there is one, and the player is on its front side (`map_front`, Chapter 9), ask
`spec_use` (Chapter 24) to run its special. `spec_use` returns `true` if a special ran
`[kDOOM src/spec.h:56]`. If nothing ran (a plain wall, for example), play `DSNOWAY`,
the grunt, like Doom's `sfx_noway` `[DOOM p_map.c:1104]`. From the back side nothing
happens, like Doom's side test `[DOOM p_switch.c:284-294]`.

```c
}

```

The function ends; blank line.

### `powers_tick` (lines 600-614)

```c
/**
 * @brief Count down power-ups and screen tints
 *
```

"Count down power-ups and screen tints".

```c
 * @param p player
 */
```

Line 603, `@param p`, documents the parameter `p`: "player"; line 604, ` */`, closes the Doxygen comment.

```c
static void powers_tick(player_t *p) {
  p->invuln -= p->invuln > 0, p->invis -= p->invis > 0;
```

Line 605 is the function header. `powers_tick` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`.

`p->invuln > 0` is 1 or 0 `[C11 6.5.8]`, so `p->invuln -= p->invuln > 0` subtracts 1
while the counter is positive and leaves 0 alone. Two such statements joined by a comma.
Doom's equivalent is a series of `if (...) ...--;` `[DOOM p_user.c:342-353]`.

```c
  p->suit -= p->suit > 0, p->infra -= p->infra > 0;
```

The radiation suit and the light amplification visor count down the same way.

```c
  p->strength += p->strength > 0;
```

Berserk counts **up** while it is non-zero, as in Doom `[DOOM p_user.c:339-340]`. The
status bar's red berserk tint is `12 - (strength >> 6)` `[kDOOM src/hud.c:208]`, Doom's
`bzc = 12 - (plyr->powers[pw_strength]>>6)` `[DOOM st_stuff.c:1013]`: it fades by one
step every 64 ticks.

```c
  p->damagecount -= p->damagecount > 0;
  p->bonuscount -= p->bonuscount > 0;
```

The two screen tints fade one step per tick `[DOOM p_user.c:355-359]`.

```c
  p->mo->flags = p->invis ? p->mo->flags | MF_SHADOW
                          : p->mo->flags & ~MF_SHADOW;
```

While invisible, the body has the `MF_SHADOW` flag (the renderer draws it as fuzz
`[kDOOM src/render.c:2190]` and monsters aim worse at it `[kDOOM src/mobj.c:531]`);
otherwise the flag is cleared. `flags | MF_SHADOW`
sets the bit `[C11 6.5.12]`; `flags & ~MF_SHADOW` clears it: `~` flips every bit of
`MF_SHADOW` (512) `[C11 6.5.3.3]` and `&` keeps all other bits `[C11 6.5.10]`.
Doom sets the flag at pickup and clears it when the counter reaches 0
`[DOOM p_inter.c:303]`, `[DOOM p_user.c:345-347]`.

```c
}

```

The function ends; blank line. (Lines 615-627 are Chapter 17's `view_tick`.)

### `alive_tick` (lines 628-643)

```c
/**
 * @brief Everything a living player does in a tick
 *
```

"Everything a living player does in a tick". Called from `player_tick` (Chapter 17)
only while `health > 0`.

```c
 * @param p player
 * @param cmd input
 */
```

Line 631, `@param p`, documents the parameter `p`: "player"; line 632, `@param cmd`, documents the parameter `cmd`: "input"; line 633, ` */`, closes the Doxygen comment.

```c
static void alive_tick(player_t *p, const ticcmd_t *cmd) {
  p->mo->angle += cmd->turn;
```

Line 634 is the function header. `alive_tick` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`, `const ticcmd_t *cmd`.

Turn by the ticcmd's `turn` (radians, positive left). Doom: `player->mo->angle +=
(cmd->angleturn<<16)` `[DOOM p_user.c:154]`.

```c
  move(p, cmd);
  jump(p, cmd->jump);
```

Move (Chapter 17), then jump (Chapter 17).

```c
  weapon_tick(p, cmd);
```

Run the weapon (Chapter 18).

```c
  pickup_items(p);
```

Pick up whatever the body now touches.

```c
  if (cmd->use)
    use_lines(p->mo);
```

If use was pressed this tick, press it. `cmd->use` is true for only one tick per key
press (Chapter 16), so holding E does not repeat. Doom gets the same effect with
`usedown` `[DOOM p_user.c:322-331]`.

```c
}

```

The function ends; blank line.

### `armor_save` (lines 644-658)

```c
/**
 * @brief Split damage between armor and health
 *
```

"Split damage between armor and health". It returns the part the armor absorbs.

```c
 * @param p player
 * @param dmg incoming damage
 * @return damage absorbed by armor
```

Line 647, `@param p`, documents the parameter `p`: "player"; line 648, `@param dmg`, documents the parameter `dmg`: "incoming damage"; line 649, `@return`, documents the return value: "damage absorbed by armor".

```c
 */
```

Line 650, ` */`, closes the Doxygen comment.

```c
static int armor_save(player_t *p, int dmg) {
  int saved = p->armortype ? dmg / (p->armortype == 1 ? 3 : 2) : 0;
```

Line 651 is the function header. `armor_save` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `int` and takes `player_t *p`, `int dmg`.

No armor class: 0. Green (1): a third. Blue (2): a half. Integer division drops the
fraction `[C11 6.5.5]`: 20 damage with green armor saves `20 / 3 = 6`.

```c
  saved = saved > p->armor ? p->armor : saved;
```

The armor cannot absorb more than its points.

```c
  p->armor -= saved;
```

Spend the points.

```c
  p->armortype = p->armor ? p->armortype : 0;
  return saved;
```

When the points reach 0, the class goes back to none. Doom:
`[DOOM p_inter.c:861-867]`. Return the saved amount.

```c
}

```

The function ends; blank line.

### `clear_powers` (lines 659-668)

```c
/**
 * @brief Remove keys and power-ups (done at the start of every map)
 *
```

"Remove keys and power-ups (done at the start of every map)". `player_spawn`
(Chapter 17) calls it.

```c
 * @param p player
 */
```

Line 662, `@param p`, documents the parameter `p`: "player"; line 663, ` */`, closes the Doxygen comment.

```c
static void clear_powers(player_t *p) {
  p->keys = p->invuln = p->invis = p->suit = p->infra = p->strength = 0;
```

Line 664 is the function header. `clear_powers` is `static`, so only `player.c` can call it `[C11 6.2.2]`; it returns `void` and takes `player_t *p`.

A chain of assignments, evaluated right to left `[C11 6.5.16]`: `strength = 0`, then
`infra = 0`, ... `keys = 0`. One line clears six fields.

```c
  p->allmap = false;
}
```

The computer map only lasts for the map where it was found. The function ends.

```c

```

Blank line. (Lines 669-698 are Chapter 17's public functions.)

### `player_absorb` (lines 699-707)

The public function documented in `player.h` (Chapter 16).

```c
int player_absorb(int dmg) {
  player_t *p = &g_player;
```

Line 699 is the function header of `player_absorb`, the public function declared in `player.h` (no `static`); it returns `int` and takes `int dmg`.

`p` points at the one player.

```c
  if (p->invuln || p->god)
    return 0;
```

Invulnerable, or god mode on (the Z key): no damage at all.

```c
  dmg = g_skill == 1 ? dmg >> 1 : dmg;
```

Skill 1 halves the damage. `dmg >> 1` shifts the bits right by one: for a non-negative
`int` it is the quotient by 2 with the fraction dropped `[C11 6.5.7]`: 25 becomes
12. Doom writes the same `damage >>= 1` `[DOOM p_inter.c:799-800]`.

```c
  int saved = armor_save(p, dmg);
```

Let the armor take its share. This declaration comes after statements, which C allows
since C99 (in C11 a compound statement is a list of declarations and statements in
any order `[C11 6.8.2]`).

```c
  p->damagecount = p->damagecount + dmg > 100 ? 100 : p->damagecount + dmg;
```

Add the damage to the red tint, at most 100 (Doom's cap `[DOOM p_inter.c:877-878]`).

```c
  return dmg - saved;
}
```

Return what remains for the health. `mobj_damage` subtracts it from the body's health
and kills the player if it reaches 0 `[kDOOM src/mobj.c:845-848]`. The function, and
the file, end.

## How it fits

```
player_tick (Ch 17)
  alive_tick
    turn, move, jump (Ch 17)
    weapon_tick (Ch 18)
    pickup_items -> touch_item -> find_pickup, give_*, sound_play, mobj_remove
    use_lines -> use_target -> use_frac -> map_cross;  map_front, spec_use
  fall, view_tick (Ch 17)
  powers_tick

mobj_damage (Ch 14) -> player_absorb -> armor_save
player_spawn (Ch 17) -> clear_powers
```

The results are read elsewhere:

- `hud.c` (Chapter 32) shows the armor, ammo and keys, tints the screen from
  `damagecount`, `bonuscount` and `strength`, and colors the view for invulnerability
  and the light amplification visor `[kDOOM src/hud.c:235-237]`.
- `spec.c` (Chapter 24) tests `g_player.keys` before opening a locked door
  `[kDOOM src/spec.c:1103]`, and `g_player.suit` before damaging the player on a
  harmful floor `[kDOOM src/spec.c:1216]`.
- `automap.c` (Chapter 31) shows every line while `allmap` is set
  `[kDOOM src/automap.c:112]`.

`src/player.c` is now complete.

## Checkpoint

You can now:

- read every row of the pickup table and say what the item gives,
- declare, store and call a pointer to a function,
- explain when an item is refused and stays on the floor,
- explain the power-up timers and why berserk counts up,
- trace the use key from the ray to `spec_use` or the grunt,
- compute the damage the player takes for any skill and armor,
- list where kDOOM's skill 1 matches Doom's `sk_baby` and where it differs.

The player is finished. The game can be built and played once every source file
exists; Chapter 35 builds it and plays through a map.

## Exercises

1. The player has 30 shells (limit 50) on skill 1 and picks up a box of shells. How
   many shells does the player have after it?
2. Add a row to `pickups` that makes thing type 2016 give 50 health up to 150. Which
   existing handler do you use?
3. With 100 points of blue armor, an attack of 41 reaches `player_absorb` on skill 3.
   How much health is lost, and how much armor is left?
4. Why does `use_frac` return 2 and not -1 for a line that does not stop the ray?
5. Why can `give_power` not just write `p->allmap = true` for every power-up?
6. The player stands still and a monster dies on top of the player, dropping a clip.
   Is it picked up in kDOOM? Would it be in Doom?
7. Suppose line 246 did not set `p->wframe = -1`. The player is firing the super
   shotgun (`"AbCDEFGHA"`) and is at `wframe` 6 when the berserk is picked up. What
   would go wrong?
8. Show that `p->invuln -= p->invuln > 0` never makes `invuln` negative.

## Answers

1. 20 doubled is 40; `30 + 40 = 70`, cut to the limit 50.
2. `{2016, give_health, 50, 150}`, using `give_health`. (The table has no limit on its
   size; `find_pickup` counts the rows with `sizeof`.)
3. Blue armor saves `41 / 2 = 20` (integer division). Health lost `41 - 20 = 21`,
   armor left `100 - 20 = 80`.
4. `use_target` keeps the smallest value below the best so far, starting at 2. A
   value of -1 would be smaller than every real fraction and would win.
5. `give_power` returns `true` for every power-up, but setting `allmap` for a berserk
   would reveal the whole automap. The `power == 4 ?` test sets it only for the
   computer map.
6. kDOOM checks every tick by distance, so yes, as soon as the item is within reach.
   In Doom pickups are found while the player moves (`PIT_CheckThing`
   `[DOOM p_map.c:331-337]`), so a player who does not move does not pick it up.
7. `p->weapon` becomes 0, but `wframe` stays 6. The status bar would draw
   `g_weapons[0].fire[6]`, and the next frame change would read `fire[7]`. The fist's
   string `"BcDCB"` has only 6 characters including the `'\0'` (indexes 0 to 5), so
   both read past the end of the array: undefined behaviour `[C11 6.5.6]`
   (paragraph 8). Even `wframe` 5 would be wrong: the status bar would draw frame
   `'\0'`, and the next step would read index 6. Setting `wframe = -1` ends the old
   animation and makes the fist ready, so no index into the wrong string is used.
8. If `invuln > 0`, it subtracts 1 from a value that is at least 1, giving at least
   0. If `invuln` is 0, `invuln > 0` is 0 and nothing changes. It can never start
   negative because every assignment to it stores a non-negative value.

> **Next:** [Chapter 20 - spec.h and the Specials Table](chapter-20-specials-table.md)
