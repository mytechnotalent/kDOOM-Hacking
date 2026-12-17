# Chapter 16 - player.h

> **Before you start:** [Chapter 15 - Monster AI](chapter-15-monster-ai.md)
>
> **Goal:** write the header that describes one tick of player input (`ticcmd_t`), everything the game remembers about the player (`player_t`), what a weapon is (`weapon_t`), and the four functions the rest of kDOOM calls to run the player.
>
> **Files:** `src/player.h` lines 1-134

## What you'll build

Until now every object in the world has been a **map object** (`mobj_t`, Chapter 11):
a monster, a barrel, a fireball, a medikit. The player is also a map object; it has a
position, a facing angle, health and a sector, and monsters shoot at it exactly like
they shoot at anything else. But the player is more than a body. The player:

- reads the keyboard and the mouse,
- carries weapons, ammunition, armor and keys,
- keeps a weapon on the screen that animates when it fires,
- has power-ups that run out after a number of ticks,
- keeps its inventory when it walks into the next map.

This chapter writes `src/player.h`, the header that names all of that. It is 134
lines long and contains:

| Lines | What |
|-------|------|
| 1-28 | The file comment and the MIT license |
| 30-31, 134 | The include guard |
| 33-35 | The includes: `map.h`, `mobj.h`, `stdbool.h` |
| 37-39, 130-132 | The C++ guard |
| 41-44 | `NUM_WEAPONS` and `NUM_AMMO` |
| 46-58 | `ticcmd_t`: one tick of player input |
| 60-80 | `player_t`: the player's whole state |
| 82-96 | `weapon_t`: the static description of one weapon |
| 98-101 | The two globals: `g_player` and `g_weapons` |
| 103-128 | The four public functions |

The next three chapters write `src/player.c`, the file that implements these four
functions: Chapter 17 moves the player, Chapter 18 fires the weapons, Chapter 19
picks up items, counts down power-ups, presses switches and takes damage.

## New idea: input is data

A beginner's game often reads the keyboard right where it moves the player:
"if the W key is down, add 2 to x". kDOOM does not. It splits the job in two:

1. `src/main.c` (Chapter 34) looks at the keyboard and mouse and fills in a small
   record, a `ticcmd_t` ("tick command"), that says what the player *wants* to do
   during one game tick: how hard to push forward, how hard to strafe, how far to
   turn, and whether fire, use, jump or a weapon key was pressed.
2. `src/player.c` (Chapters 17-19) receives a pointer to that record and does it.

A **tick** is one step of the game simulation. kDOOM runs the world at 35 ticks per
second, the same rate as Doom: `TICRATE` is 35 in kDOOM `[kDOOM src/game.h:41]` and
in Doom `[DOOM doomdef.h:122]`.

Splitting input from simulation has three benefits:

- **The player code never calls raylib.** `player.c` does not know whether the
  "forward" came from the W key, an arrow key or a joystick. Only `main.c` knows.
- **The simulation is a pure function of its input.** Given the same map and the same
  sequence of `ticcmd_t` records, the player does the same thing. This is how Doom
  records demos and plays network games: it stores or sends ticcmds, not key presses.
- **Rendering speed does not change game speed.** The screen may refresh 60 or 144
  times per second, but `main.c` builds exactly one ticcmd per 35 Hz tick and calls
  the game once per ticcmd (`run_ticks` `[kDOOM src/main.c:616-624]`).

### How Doom did it

The original Doom has the same idea and the same name. Its `ticcmd_t` is declared in
`d_ticcmd.h`:

```c
typedef struct
{
    char	forwardmove;	// *2048 for move
    char	sidemove;	// *2048 for move
    short	angleturn;	// <<16 for angle delta
    short	consistancy;	// checks for net game
    byte	chatchar;
    byte	buttons;
} ticcmd_t;
```

`[DOOM d_ticcmd.h:36-44]`. Doom packs everything into 8 bytes so it can send it over
a 1993 modem. The movement values are small integers: `forwardmove` is a `char`
that is multiplied by 2048 when it is used `[DOOM p_user.c:161]`, and `angleturn` is
shifted left by 16 bits and added to the player's angle `[DOOM p_user.c:154]`. The
buttons are bits in one byte: `BT_ATTACK = 1` `[DOOM d_event.h:75]`, `BT_USE = 2`
`[DOOM d_event.h:77]`, `BT_CHANGE = 4` `[DOOM d_event.h:85]` (a weapon change is
requested) and `BT_WEAPONMASK = (8+16+32)` `[DOOM d_event.h:87]`, three bits that
hold the weapon number. The function that fills it from the keyboard is
`G_BuildTiccmd` `[DOOM g_game.c:237]`.

kDOOM keeps the idea and drops the packing. Its ticcmd uses a `float` for each
movement value, already in map units per tick or radians, and one `bool` per button.
It is 24 bytes instead of 8 (GCC on 64-bit Windows; `sizeof(ticcmd_t)` printed 24 when
this chapter was checked), which does not matter because it never leaves the
computer.

### A worked example: Doom's forward speed

Doom's running speed is `forwardmove[1] = 0x32` `[DOOM g_game.c:175]`, which is 50.
`P_MovePlayer` thrusts by `cmd->forwardmove*2048` `[DOOM p_user.c:161]`:

```
50 * 2048 = 102400
```

Doom stores distances as **fixed point** numbers with 16 fraction bits, so one map
unit is 65536 (`FRACUNIT`). In map units:

```
102400 / 65536 = 1.5625 map units per tick
```

The walking speed `0x19 = 25` gives half of that, `0.78125`. kDOOM's `main.c` puts
`1.56` (run) or `0.78` (walk) into `ticcmd_t.forward` `[kDOOM src/main.c:601]`: the
same speeds, written directly as `float` map units per tick.

## How the controls become a ticcmd

`main.c` is Chapter 34. Here is only what you need to understand the fields of
`ticcmd_t`.

### Held keys and pressed keys

raylib gives two ways to ask about a key:

- `IsKeyDown(key)` `[raylib.h:1175]` is true for every frame in which the key is held.
- `IsKeyPressed(key)` `[raylib.h:1173]` is true only in the one frame in which the
  key went from up to down.

The implementation shows the difference exactly. `IsKeyPressed` compares the previous
and the current state `[rcore.c:3118-3129]`:

```c
    if ((key > 0) && (key < MAX_KEYBOARD_KEYS))
    {
        if ((CORE.Input.Keyboard.previousKeyState[key] == 0) && (CORE.Input.Keyboard.currentKeyState[key] == 1)) pressed = true;
    }
```

`IsKeyDown` looks only at the current state `[rcore.c:3145-3155]`:

```c
    if ((key > 0) && (key < MAX_KEYBOARD_KEYS))
    {
        if (CORE.Input.Keyboard.currentKeyState[key] == 1) down = true;
    }
```

Movement and fire are "held" actions, so `main.c` uses `IsKeyDown` for them. Use,
jump, the weapon keys and next-weapon are "press once" actions, so `main.c` uses
`IsKeyPressed` for them.

### The latch

There is a timing problem. raylib updates the key states once per **frame** (once per
screen refresh). The game runs once per **tick**. At 144 frames per second there are
about four frames per tick, and `IsKeyPressed` is true in only one of them. If
`main.c` only asked `IsKeyPressed` at the moment it builds a ticcmd, a press in one of
the other frames would be lost.

So every frame `main.c` ORs the presses into **latches**, variables that remember a
press until a tick consumes it `[kDOOM src/main.c:581-589]`:

```
latch_use  |= IsKeyPressed(KEY_E)
latch_jump |= IsKeyPressed(KEY_SPACE)
latch_next |= IsKeyPressed(KEY_DOWN)
latch_weapon = k   (for a number key 1..7 that was pressed)
```

When a tick runs, `read_input` copies the latches into the ticcmd and reads the held
keys `[kDOOM src/main.c:600-609]`, and after the tick the latches are cleared
`[kDOOM src/main.c:622]`.

### The control table

| Control | raylib call | ticcmd field | Value |
|---------|-------------|--------------|-------|
| W / S | `IsKeyDown` | `forward` | `+speed` / `-speed`, speed `1.56` or `0.78` with Shift |
| D / A | `IsKeyDown` | `side` | `+speed * 0.8` / `-speed * 0.8` |
| Left / Right arrow | `IsKeyDown` | `turn` | `+0.09` / `-0.09` radians |
| Up arrow or left mouse button | `IsKeyDown`, `IsMouseButtonDown` | `attack` | `true` while held |
| E | `IsKeyPressed` (latched) | `use` | `true` for one tick |
| Space | `IsKeyPressed` (latched) | `jump` | `true` for one tick |
| 1 .. 7 | `IsKeyPressed` (latched) | `weapon` | the slot number, else 0 |
| Down arrow | `IsKeyPressed` (latched) | `next` | `true` for one tick |

The mouse does not go through the ticcmd. Each frame, `main.c` turns the player body
directly by the horizontal mouse movement `[kDOOM src/main.c:717-718]`, using
`GetMouseDelta` `[raylib.h:1203]`.

### Deliberate differences from Doom's keys

kDOOM chooses a modern "WASD" layout, so some keys mean something different from the
keys of the 1993 game. Doom's defaults are in `m_misc.c`:

- **Up arrow fires.** In Doom the Up arrow moves forward (`key_up` is
  `KEY_UPARROW` `[DOOM m_misc.c:245]`) and fire is the right Ctrl key (`key_fire` is
  `KEY_RCTRL` `[DOOM m_misc.c:250]`). kDOOM moves with W and fires with Up so the
  right hand can rest on the arrow keys.
- **Down arrow selects the next weapon.** In Doom the Down arrow walks backwards
  (`key_down` `[DOOM m_misc.c:246]`), and there is no "next weapon" button at all:
  the only way to change weapons is a number key (`G_BuildTiccmd` checks the keys
  `'1'` to `'8'` `[DOOM g_game.c:342-348]`). The `next` field of kDOOM's ticcmd is new.
- **Space jumps.** In Doom the space bar is "use" (`key_use` is `' '`
  `[DOOM m_misc.c:251]`) and the player cannot jump at all: there is no jump code in
  `p_user.c`. kDOOM uses E for use and adds a `jump` field.
- **Shift walks.** Doom's Shift is the "speed" (run) key (`key_speed` is `KEY_RSHIFT`
  `[DOOM m_misc.c:253]`); kDOOM runs by default and walks with Shift.
- **Seven weapon slots.** kDOOM reads the keys 1 to 7 `[kDOOM src/main.c:586-588]`.
  Slots 1 and 3 hold two weapons each (fist and chainsaw, shotgun and super shotgun),
  the same pairing as Doom `[DOOM p_user.c:290-304]`.

## How Doom stored the player

Doom's `player_t` is in `d_player.h` `[DOOM d_player.h:83-166]`. It has more than
forty fields, many for network play, intermission statistics and cheats. kDOOM keeps
the ones a single-player game needs. Here is the correspondence:

| Doom field | Doom line | kDOOM field |
|------------|-----------|-------------|
| `mobj_t* mo` | `[DOOM d_player.h:85]` | `mo` |
| `fixed_t viewheight` | `[DOOM d_player.h:94]` | `view` |
| `fixed_t bob` | `[DOOM d_player.h:98]` | `bob` |
| `int health` (only between levels) | `[DOOM d_player.h:100-102]` | `health` |
| `int armorpoints`, `int armortype` | `[DOOM d_player.h:103-105]` | `armor`, `armortype` |
| `int powers[NUMPOWERS]` | `[DOOM d_player.h:108]` | `invuln`, `strength`, `invis`, `suit`, `allmap`, `infra` |
| `boolean cards[NUMCARDS]` | `[DOOM d_player.h:109]` | `keys` (three bits) |
| `weapontype_t readyweapon` | `[DOOM d_player.h:114]` | `weapon` |
| `boolean weaponowned[NUMWEAPONS]` | `[DOOM d_player.h:119]` | `owned` |
| `int ammo[NUMAMMO]`, `int maxammo[NUMAMMO]` | `[DOOM d_player.h:120-121]` | `ammo`, `maxammo` |
| `int cheats` | `[DOOM d_player.h:129]` | `god` |
| `int damagecount`, `int bonuscount` | `[DOOM d_player.h:143-144]` | `damagecount`, `bonuscount` |
| `pspdef_t psprites[NUMPSPRITES]` | `[DOOM d_player.h:161]` | `wframe`, `wtics`, `flash` |

Two comments in Doom's struct explain kDOOM's design. The comment above `health` says
"This is only used between levels, mo->health is used during levels"
`[DOOM d_player.h:100-102]`. kDOOM does the same: while a map is running, the
player's health lives in `g_player.mo->health`, and `g_player.health` only carries
it to the next map (`next_level` copies it `[kDOOM src/game.c:137]`).

Doom's power-ups are one array indexed by an enum: `pw_invulnerability`,
`pw_strength`, `pw_invisibility`, `pw_ironfeet`, `pw_allmap`, `pw_infrared`
`[DOOM doomdef.h:214-224]`. kDOOM gives each one its own named field instead, and
the radiation suit (Doom's "iron feet") becomes `suit`.

### Weapon and ammo numbers

kDOOM numbers its weapons in exactly Doom's order, `wp_fist` to `wp_supershotgun`
`[DOOM doomdef.h:180-197]`, and its ammo types in Doom's order `am_clip`,
`am_shell`, `am_cell`, `am_misl` `[DOOM doomdef.h:201-210]`:

| Weapon index | Weapon | | Ammo index | Ammo |
|---|---|---|---|---|
| 0 | fist | | 0 | bullets (clip) |
| 1 | pistol | | 1 | shells |
| 2 | shotgun | | 2 | cells |
| 3 | chaingun | | 3 | rockets (missiles) |
| 4 | rocket launcher | | | |
| 5 | plasma gun | | | |
| 6 | BFG 9000 | | | |
| 7 | chainsaw | | | |
| 8 | super shotgun | | | |

That gives `NUM_WEAPONS` 9 and `NUM_AMMO` 4, the same as Doom's `NUMWEAPONS` and
`NUMAMMO` (the enum values after the last weapon and the last ammo type).

## The C you need

- **Include guard.** `#ifndef PLAYER_H` / `#define PLAYER_H` / `#endif` makes the
  compiler skip the header the second time it is included in one `.c` file
  `[C11 6.10.1]`, `[C11 6.10.3]`.
- **`#include "file"`** pastes another file in place `[C11 6.10.2]`.
- **`typedef struct { ... } name_t;`** declares a structure type without a tag and
  gives it a name `[C11 6.7.2.1]`, `[C11 6.7.8]`.
- **Several members in one declaration.** `float view, bob;` declares two `float`
  members, exactly as `float view; float bob;` would `[C11 6.7.2.1]`.
- **Array members.** `int ammo[NUM_AMMO];` is an array of 4 `int` inside the
  structure `[C11 6.7.6.2]`.
- **`bool`.** `<stdbool.h>` defines the macro `bool` as `_Bool` and `true`/`false`
  as 1 and 0 `[C11 7.18]`.
- **`extern`.** `extern player_t g_player;` declares that an object with this name
  exists somewhere else; the definition is in `player.c` `[C11 6.2.2]`,
  `[C11 6.9.2]`.
- **`const`** in `extern const weapon_t g_weapons[...]` says the program will not
  change the table `[C11 6.7.3]`.
- **Prototypes.** `void player_reset(void);` declares a function that takes no
  arguments and returns nothing `[C11 6.7.6.3]`.
- **`__cplusplus`.** A C compiler never defines this macro: "The implementation shall
  not predefine the macro __cplusplus" `[C11 6.10.8]`. A C++ compiler does, so the
  `extern "C"` lines are only seen by C++.

## The code

**`src/player.h` lines 1-134**

```c
/**
 * @file player.h
 * @brief Header for the player: movement, weapons, pickups and use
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

#ifndef PLAYER_H
#define PLAYER_H

#include "map.h"
#include "mobj.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Number of weapons (fist .. super shotgun).
#define NUM_WEAPONS 9
// Number of ammo types (bullets, shells, cells, rockets).
#define NUM_AMMO 4

/**
 * @brief One tick of player input
 */
typedef struct {
  float forward; // Forward thrust per tick (negative = back).
  float side;    // Strafe thrust per tick (positive = right).
  float turn;    // Radians to turn this tick (positive = left).
  bool use;      // Use pressed this tick.
  bool attack;   // Fire held.
  bool jump;     // Jump pressed this tick.
  int weapon;    // Weapon slot key 1..7, 0 for none.
  bool next;     // Switch to the next owned weapon this tick.
} ticcmd_t;

/**
 * @brief Player state that survives between maps
 */
typedef struct {
  mobj_t *mo;                    // Player body in the world.
  float view, bob;               // Eye height above the feet, weapon bob.
  int armor, armortype;          // Armor points and class (1 green, 2 blue).
  int ammo[NUM_AMMO];            // Ammo counts.
  int maxammo[NUM_AMMO];         // Ammo limits (doubled by a backpack).
  bool owned[NUM_WEAPONS];       // Weapons owned.
  int weapon;                    // Weapon in hand.
  int wframe, wtics;             // Firing frame (-1 = ready) and ticks left.
  bool flash;                    // Muzzle flash this frame.
  int keys;                      // Key bits: 1 blue, 2 yellow, 4 red.
  int damagecount, bonuscount;   // Screen tint counters.
  int invuln, invis, suit, infra; // Power-up ticks left.
  int strength;                  // Ticks since berserk (0 = none).
  bool allmap;                   // Computer area map picked up.
  bool god;                      // God mode cheat (Z key) on.
  int health;                    // Health carried between maps.
} player_t;

/**
 * @brief Static definition of a weapon
 */
typedef struct {
  const char *spr;   // Weapon sprite (PISG, SHTG, ...).
  char ready;        // Frame shown while idle.
  const char *fire;  // Firing frames, lowercase fires.
  const char *flash; // Flash sprite name and frame (for example PISFA).
  int ammo, use;     // Ammo type (-1 none) and ammo per shot.
  int shots;         // Pellets per shot (0 = melee, -1 = projectile).
  int damage, dice;  // Damage = damage * (1..dice) per pellet.
  float spread;      // Random spread in radians.
  int missile;       // Projectile type.
  const char *snd;   // Firing sound.
} weapon_t;

// The player.
extern player_t g_player;
// Weapon definitions.
extern const weapon_t g_weapons[NUM_WEAPONS];

/**
 * @brief Reset inventory for a new game or after death
 */
void player_reset(void);

/**
 * @brief Create the player body at a start spot
 *
 * @param t player 1 start thing
 */
void player_spawn(const thing_t *t);

/**
 * @brief Run the player for one tick
 *
 * @param cmd input
 */
void player_tick(const ticcmd_t *cmd);

/**
 * @brief Reduce incoming damage by skill, armor, power-ups and god mode
 *
 * @param dmg incoming damage
 * @return damage to take from health
 */
int player_absorb(int dmg);

#ifdef __cplusplus
}
#endif

#endif // PLAYER_H
```

## Line by line

### The file comment and the license (lines 1-28)

```c
/**
 * @file player.h
 * @brief Header for the player: movement, weapons, pickups and use
```

`/**` opens a comment `[C11 6.4.9]`; the second `*` marks it as a **Doxygen** comment,
a comment that the Doxygen tool turns into documentation. `@file player.h` names the
file it documents. `@brief` gives the one-line summary: this header describes the
player's movement, weapons, pickups and use, the four topics of Chapters 17-19.

```c
 * @author Kevin Thomas
 * @date 2026
 *
```

`@author` and `@date` record who wrote the file and when. Line 6 is an empty comment
line that separates the Doxygen tags from the license.

```c
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
```

The license is the MIT License. Every kDOOM source file starts with the same text.
Line 9 is the copyright notice: Kevin Thomas owns the code written in 2026.

```c
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
```

The first sentence of the permission grant: anyone who obtains a copy of the software
and its documentation files...

```c
 * deal in the Software without restriction, including without limitation the
```

...may deal in it without restriction.

```c
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
```

It continues with the list of rights (use, copy, modify, merge, publish, distribute,
sublicense, sell) and starts the one condition.

```c
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
```

The condition: the copyright notice and the permission notice must stay with every
copy.

```c
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
```

The disclaimer begins: the software comes "AS IS", with no warranty.

```c
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
```

The authors are not liable for damage caused by the software...

```c
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

...whatever the legal theory. Line 28, ` */`, closes the comment that started on
line 1. Nothing in lines 1-28 is compiled; a comment is replaced by one space
`[C11 5.1.1.2]` (translation phase 3).

```c

```

A blank line separates the comment from the code.

### The include guard (lines 30-32)

```c
#ifndef PLAYER_H
#define PLAYER_H
```

`#ifndef PLAYER_H` means "compile what follows only if the macro `PLAYER_H` is not
defined" `[C11 6.10.1]`. The first time `player.h` is included, `PLAYER_H` is not
defined, so line 31 runs and defines it `[C11 6.10.3]` (as an empty macro). If the
same `.c` file includes `player.h` a second time (for example `player.c` includes
`player.h` and also `game.h`, and `game.h` includes `player.h` again), the
`#ifndef` is false and the whole header is skipped down to its `#endif` on line 134.
Without the guard the second copy would declare `ticcmd_t` twice, which is an error.

```c

```

Blank line.

### The includes (lines 33-36)

```c
#include "map.h"
```

`map.h` (Chapter 7) declares `thing_t`, the record of a thing placed in the map
editor. `player_spawn` on line 113 takes a pointer to one.

```c
#include "mobj.h"
```

`mobj.h` (Chapter 11) declares `mobj_t`. The player's body, `player_t.mo` on line 64,
is a pointer to one.

```c
#include <stdbool.h>
```

`<stdbool.h>` gives `bool`, `true` and `false` `[C11 7.18]`. Angle brackets mean
"a system header"; quotes mean "a header of this project" `[C11 6.10.2]`.

```c

```

Blank line.

### The C++ guard (lines 37-40)

```c
#ifdef __cplusplus
extern "C" {
#endif
```

When a C++ compiler reads this header, `__cplusplus` is defined, and the lines become
`extern "C" {`, which tells C++ that these functions use C names and C calling rules.
A C compiler never defines `__cplusplus` `[C11 6.10.8]`, so for kDOOM (which is
compiled as C11) these three lines vanish. They are there so the header could be used
from C++ without changes; every kDOOM header has them.

```c

```

Blank line.

### The counts (lines 41-45)

```c
// Number of weapons (fist .. super shotgun).
#define NUM_WEAPONS 9
```

A `//` comment runs to the end of the line `[C11 6.4.9]`. `#define NUM_WEAPONS 9`
defines an **object-like macro** `[C11 6.10.3]`: from here on the preprocessor
replaces the word `NUM_WEAPONS` with `9`. Nine weapons, indexes 0 (fist) to 8 (super
shotgun), the table above. The comment says "fist .. super shotgun": the first and the
last.

```c
// Number of ammo types (bullets, shells, cells, rockets).
#define NUM_AMMO 4
```

Four ammo types, indexes 0 to 3: bullets, shells, cells, rockets. Note the order: the
comment lists them in index order, which is Doom's order `[DOOM doomdef.h:203-206]`,
with cells before rockets.

```c

```

Blank line.

### `ticcmd_t` (lines 46-59)

```c
/**
 * @brief One tick of player input
 */
```

A Doxygen comment for the type that follows: "One tick of player input".

```c
typedef struct {
```

`typedef struct {` starts an anonymous structure; the name `ticcmd_t` comes at the
end, on line 58 `[C11 6.7.8]`. The `_t` suffix is the kDOOM convention for type
names.

```c
  float forward; // Forward thrust per tick (negative = back).
```

`forward` is how far the player pushes forward this tick, in map units per tick.
`main.c` puts `1.56` here for W, `-1.56` for S, `0` for neither or both (W minus S)
`[kDOOM src/main.c:604]`. Chapter 17 adds it to the body's momentum along the facing
direction. "Negative = back": a negative value pushes backwards.

```c
  float side;    // Strafe thrust per tick (positive = right).
```

`side` is the sideways push (strafe). Positive means to the right. With D held and
running, `main.c` stores `1.56 * 0.8 = 1.248` `[kDOOM src/main.c:605]`.

```c
  float turn;    // Radians to turn this tick (positive = left).
```

`turn` is an angle in **radians** to add to the player's facing this tick. Positive
turns left (counter-clockwise when the map is seen from above, because angles grow
counter-clockwise; see Preamble 21). The Left arrow gives `0.09` radians, about 5.2
degrees, per tick `[kDOOM src/main.c:606]`. At 35 ticks per second a held arrow turns
`0.09 * 35 = 3.15` radians per second, about half a turn.

```c
  bool use;      // Use pressed this tick.
```

`use` is true in the one tick after E was pressed. Chapter 19 uses it to press
switches and open doors.

```c
  bool attack;   // Fire held.
```

`attack` is true in every tick while the fire button (Up arrow or left mouse button)
is held `[kDOOM src/main.c:607]`. Holding it keeps firing (Chapter 18).

```c
  bool jump;     // Jump pressed this tick.
```

`jump` is true in the one tick after Space was pressed. Doom has no such field; this
is a kDOOM addition (Chapter 17).

```c
  int weapon;    // Weapon slot key 1..7, 0 for none.
```

`weapon` is the number key pressed this tick, 1 to 7, or 0 if none. It is an `int`,
not a `bool`, because it carries a value. Chapter 18 turns the slot number into a
weapon index.

```c
  bool next;     // Switch to the next owned weapon this tick.
} ticcmd_t;
```

`next` is true in the one tick after the Down arrow was pressed: switch to the next
weapon the player owns (Chapter 18). Line 58 closes the structure and names the type
`ticcmd_t`.

Measured with GCC on 64-bit Windows, the fields land at these byte offsets: three
`float` at 0, 4 and 8; three `bool` at 12, 13 and 14; one padding byte; `weapon` at 16
(an `int` must start at a multiple of 4); `next` at 20; three padding bytes; total 24.
The compiler may insert such padding between members and at the end `[C11 6.7.2.1]`.

```c

```

Blank line.

### `player_t` (lines 60-81)

```c
/**
 * @brief Player state that survives between maps
 */
```

"Player state that survives between maps". There is one `player_t` in the whole game,
`g_player` (line 99). When the player walks into an exit, the map and all its map
objects are thrown away, but this structure stays, so the next map starts with the
same weapons, ammo and armor.

```c
typedef struct {
  mobj_t *mo;                    // Player body in the world.
```

`mo` is a pointer to the player's body, an object in the `g_mobjs` pool (Chapter 11).
The body has the position (`x`, `y`, `z`), the facing (`angle`), the momentum
(`momx`, `momy`, `momz`), the current `health` and the `sector` under the feet. A new
body is spawned for every map (`player_spawn`, Chapter 17), so `mo` changes from map
to map while the rest of `player_t` is kept.

```c
  float view, bob;               // Eye height above the feet, weapon bob.
```

`view` is the eye height above the feet, in map units. Normally it is 41, Doom's
`VIEWHEIGHT` `[DOOM p_local.h:34]`. It shrinks briefly when the player steps up a stair
and sinks to 6 when the player dies (Chapter 17). The renderer puts the camera at
`mo->z + g_player.view` `[kDOOM src/main.c:646]`.

`bob` is how far the weapon sprite swings while the player moves, at most 16 pixels.
The status bar code moves the weapon by it `[kDOOM src/hud.c:193]`.

```c
  int armor, armortype;          // Armor points and class (1 green, 2 blue).
```

`armor` is the number of armor points, 0 to 200. `armortype` is the class: 0 none,
1 green (absorbs a third of each hit), 2 blue (absorbs half). Doom uses the same
numbers `[DOOM d_player.h:103-105]`, `[DOOM p_inter.c:854-859]`. Chapter 19 does the
absorbing.

```c
  int ammo[NUM_AMMO];            // Ammo counts.
```

`ammo[NUM_AMMO]` holds the four ammo counts: `ammo[0]` bullets, `ammo[1]` shells,
`ammo[2]` cells, `ammo[3]` rockets. A new game starts with 50 bullets
(Chapter 17).

```c
  int maxammo[NUM_AMMO];         // Ammo limits (doubled by a backpack).
```

`maxammo` holds the four limits: 200, 50, 300, 50 at the start, the values of Doom's
`maxammo` table `[DOOM p_inter.c:58]`. A backpack doubles them to 400, 100, 600, 100
(Chapter 19).

```c
  bool owned[NUM_WEAPONS];       // Weapons owned.
```

`owned[w]` is `true` if the player has weapon `w`. A new game owns the fist and the
pistol, `owned[0]` and `owned[1]`.

```c
  int weapon;                    // Weapon in hand.
```

`weapon` is the index (0..8) of the weapon in the player's hands.

```c
  int wframe, wtics;             // Firing frame (-1 = ready) and ticks left.
```

`wframe` is the position in the weapon's firing animation. `-1` means the weapon is
**ready**: idle, not firing, and allowed to switch. 0, 1, 2, ... are the frames of the
firing animation. `wtics` counts the ticks left before the next frame. Chapter 18 runs
this little state machine. It replaces Doom's much bigger `psprites` array, which runs
the gun through the full state table `[DOOM d_player.h:160-161]`.

```c
  bool flash;                    // Muzzle flash this frame.
```

`flash` is `true` during a frame in which the weapon fired, so the status bar draws
the muzzle flash on top of the gun `[kDOOM src/hud.c:197-198]`.

```c
  int keys;                      // Key bits: 1 blue, 2 yellow, 4 red.
```

`keys` holds the three key colors as **bits** (Preamble 6): bit value 1 blue, 2
yellow, 4 red. `keys == 5` means "blue and red". A key card and a skull key of the
same color set the same bit, so kDOOM has three bits where Doom has six cards
`[DOOM d_player.h:109]`; Doom's locked doors accept either the card or the skull of a
color anyway (for example `[DOOM p_doors.c:376]`). Chapter 24 tests these bits when the
player opens a locked door `[kDOOM src/spec.c:1103]`.

```c
  int damagecount, bonuscount;   // Screen tint counters.
```

Two counters that tint the screen (Chapter 32). `damagecount` turns the screen red
after the player is hurt; `bonuscount` turns it gold after a pickup. Each one counts
down by one per tick (Chapter 19). Doom has the same pair
`[DOOM d_player.h:143-144]`.

```c
  int invuln, invis, suit, infra; // Power-up ticks left.
```

Four power-up timers, each the number of ticks left: `invuln` invulnerability,
`invis` partial invisibility, `suit` the radiation suit, `infra` the light
amplification visor. 0 means the power-up is off. One `int` declaration can name
four members.

```c
  int strength;                  // Ticks since berserk (0 = none).
```

`strength` is berserk. It works the other way round: it counts **up** from 1 after the
pickup, like Doom's `pw_strength` `[DOOM p_user.c:338-340]`. The status bar uses the
growing number to fade the red berserk tint (Chapter 32) and the fist uses "non-zero"
to hit ten times harder (Chapter 18).

```c
  bool allmap;                   // Computer area map picked up.
```

`allmap` is `true` after the computer area map is picked up: the automap then shows
every line, also the ones not yet seen `[kDOOM src/automap.c:112]`.

```c
  bool god;                      // God mode cheat (Z key) on.
```

`god` is the god-mode cheat. `main.c` flips it when Z is pressed
`[kDOOM src/main.c:571-573]`. Chapter 19 makes the player take no damage while it is on.

```c
  int health;                    // Health carried between maps.
} player_t;
```

`health` carries the body's health from one map to the next, as explained above.
Line 80 closes the structure and names it `player_t`. Measured with GCC on 64-bit
Windows, `sizeof(player_t)` is 128 bytes.

```c

```

Blank line.

### `weapon_t` (lines 82-97)

```c
/**
 * @brief Static definition of a weapon
 */
```

"Static definition of a weapon": the facts about a weapon that never change, such as
which picture it uses and how much damage it does. Static here means "fixed", not the
C keyword. The table of nine `weapon_t` is in `player.c` (Chapter 18).

```c
typedef struct {
  const char *spr;   // Weapon sprite (PISG, SHTG, ...).
```

`spr` is the four-letter sprite name of the weapon picture: `"PISG"` for the pistol,
`"SHTG"` for the shotgun. These are Doom's own sprite names (for example `SPR_PISG`
`[DOOM info.c:146]`). `const char *` is a pointer to characters the program will not
change `[C11 6.7.3]`.

```c
  char ready;        // Frame shown while idle.
```

`ready` is the frame letter shown while the weapon is idle: `'A'` for most weapons,
`'C'` for the chainsaw, whose idle frames in Doom are C and D `[DOOM info.c:203-204]`.
A `char` holds one character.

```c
  const char *fire;  // Firing frames, lowercase fires.
```

`fire` is the firing animation as a string of frame letters, one letter per step.
"Lowercase fires": a lowercase letter means "show this frame and shoot". For the
pistol the string is `"AbCB"`: frame A, then frame B **and fire**, then C, then B.
Chapter 18 explains the whole scheme.

```c
  const char *flash; // Flash sprite name and frame (for example PISFA).
```

`flash` is the muzzle flash picture: four letters of sprite name and one frame letter,
for example `"PISFA"` = sprite `PISF`, frame `A`. `NULL` (no flash) for the fist,
chainsaw and super shotgun.

```c
  int ammo, use;     // Ammo type (-1 none) and ammo per shot.
```

`ammo` is the ammo type the weapon uses (0..3), or `-1` for none (fist, chainsaw).
`use` is how many rounds one shot costs: 1 for most, 2 for the super shotgun, 40 for
the BFG.

```c
  int shots;         // Pellets per shot (0 = melee, -1 = projectile).
```

`shots` says how the weapon attacks. A positive number is the number of bullets
(pellets) per shot: 1 for the pistol, 7 for the shotgun, 20 for the super shotgun.
The fist and chainsaw also use 1 (one melee hit). `-1` means the weapon launches a
projectile (rocket, plasma, BFG ball). The comment's "0 = melee" describes an
encoding the table does not actually use: the table gives the fist and chainsaw 1, and
Chapter 18 tells melee apart by `ammo < 0`.

```c
  int damage, dice;  // Damage = damage * (1..dice) per pellet.
```

Each pellet does `damage * (1..dice)`: a random whole number from 1 to `dice`, times
`damage`. The pistol has `damage` 5 and `dice` 3, so 5, 10 or 15 per bullet, exactly
Doom's `5*(P_Random ()%3+1)` `[DOOM p_pspr.c:633]`.

```c
  float spread;      // Random spread in radians.
```

`spread` is the largest random sideways error of a shot, in radians.

```c
  int missile;       // Projectile type.
```

`missile` is the thing type of the projectile for the three projectile weapons:
`T_ROCKET`, `T_PLASMA` or `T_BFG` (Chapter 10).

```c
  const char *snd;   // Firing sound.
} weapon_t;
```

`snd` is the name of the firing sound without the `DS` prefix, for example
`"PISTOL"` for the lump `DSPISTOL` (Chapter 25), or `NULL` for no sound. Line 96
closes the structure. With its pointers and padding it is 72 bytes on 64-bit Windows.

```c

```

Blank line.

### The globals (lines 98-102)

```c
// The player.
extern player_t g_player;
```

`extern player_t g_player;` declares the one player object. `extern` says "this
object is defined in another file" `[C11 6.2.2]`; the actual definition is in
`player.c` (Chapter 17). Every file that includes `player.h` can read and change
`g_player`: the status bar reads its ammo, the automap reads `allmap`, `main.c` flips
`god`. The `g_` prefix marks a global in kDOOM.

```c
// Weapon definitions.
extern const weapon_t g_weapons[NUM_WEAPONS];
```

The weapon table, nine `weapon_t`, defined in `player.c` (Chapter 18). `const` means
the table is read-only. The status bar uses it to draw the right gun
`[kDOOM src/hud.c:191]`.

```c

```

Blank line.

### The public functions (lines 103-129)

```c
/**
 * @brief Reset inventory for a new game or after death
 */
```

The Doxygen comment of the first public function: "Reset inventory for a new game or
after death". It has no `@param` and no `@return` because the function takes nothing
and returns nothing. Public functions are documented here, in the header, and not again
in the `.c` file.

```c
void player_reset(void);
```

The prototype `[C11 6.7.6.3]`. `player_reset` gives the player a fresh inventory:
100 health, 50 bullets, fist and pistol, no armor, no keys. `game.c` calls it when a
new game starts and when the player restarts after dying `[kDOOM src/game.c:148]`,
`[kDOOM src/game.c:153]`. `(void)` in the parameter list means "takes no arguments"
`[C11 6.7.6.3]`. It is implemented in Chapter 17.

```c

```

Blank line.

```c
/**
 * @brief Create the player body at a start spot
 *
```

The comment: "Create the player body at a start spot", and
an empty comment line before the parameters.

```c
 * @param t player 1 start thing
 */
void player_spawn(const thing_t *t);
```

`@param t` documents the parameter: the player 1 start thing. ` */` closes the
comment. The prototype: `player_spawn` creates the player's body at the player 1
start, the map thing with type 1. The parameter is `const thing_t *`: a pointer to a
map thing that `player_spawn` only reads. `game.c` calls it while it spawns the things
of a new map `[kDOOM src/game.c:67-68]`. Implemented in Chapter 17.

```c

```

Blank line.

```c
/**
 * @brief Run the player for one tick
 *
```

The comment "Run the player for one tick" and an empty
comment line.

```c
 * @param cmd input
 */
void player_tick(const ticcmd_t *cmd);
```

`@param cmd` documents the parameter, the input; ` */` closes the comment. The
prototype: `player_tick` runs the player for one tick with the given input. `game.c` calls it
once per tick, before every other object moves `[kDOOM src/game.c:160]`. The
pointer is `const` because the player reads the input and never changes it.
Implemented in Chapter 17.

```c

```

Blank line.

```c
/**
 * @brief Reduce incoming damage by skill, armor, power-ups and god mode
 *
```

The comment: "Reduce incoming damage by skill, armor,
power-ups and god mode", and an empty comment line.

```c
 * @param dmg incoming damage
 * @return damage to take from health
 */
```

`@param dmg` documents the parameter, the incoming damage. `@return` documents the
return value, "damage to take from health". ` */` closes the comment.

```c
int player_absorb(int dmg);
```

The prototype. `player_absorb` takes the damage about to be done to the player and
returns the part that reaches the health, after the skill level, armor,
invulnerability and god mode. It takes an `int` and returns an `int`. `mobj_damage` (Chapter 14) calls it whenever
the target is the player's body `[kDOOM src/mobj.c:845-846]`. Implemented in
Chapter 19.

```c

```

Blank line.

### Closing (lines 130-134)

```c
#ifdef __cplusplus
}
#endif
```

For C++ only, the `}` closes the `extern "C" {` of line 38. A C compiler skips it.

```c

#endif // PLAYER_H
```

`#endif` ends the `#ifndef PLAYER_H` of line 30. The comment `// PLAYER_H` reminds the
reader which `#if` it closes.

## How it fits

```
main.c   builds a ticcmd_t every tick from the keyboard and mouse
   |
   v
game.c   game_tick(&cmd)  ->  player_tick(&cmd)            (Chapter 33)
                                 |
player.c                          +-> movement               (Chapter 17)
                                 +-> weapons                 (Chapter 18)
                                 +-> pickups, power-ups, use (Chapter 19)

mobj.c   mobj_damage(player body) -> player_absorb(dmg)     (Chapter 19)
hud.c    reads g_player and g_weapons to draw the gun and the numbers
automap.c reads g_player.allmap
spec.c   reads g_player.keys and g_player.suit
```

`player.h` is included by `player.c`, `mobj.c`, `spec.c`, `hud.c` and `automap.c`,
and by `game.h`, which needs `ticcmd_t` for `game_tick`. `main.c` gets it through
`game.h`.

## Checkpoint

You can now:

- explain why kDOOM turns input into a `ticcmd_t` before the game sees it,
- name every field of `ticcmd_t` and which key fills it,
- explain the latches that keep a key press from being lost between ticks,
- list every field of `player_t` and its Doom equivalent,
- read a `weapon_t` row: sprite, ready frame, firing string, flash, ammo, shots,
  damage, spread, projectile and sound,
- state the four public functions of the player and who calls each one.

The header compiles on its own, but nothing uses it yet. Chapters 17 to 19 write
`player.c`; the game can be built once every source file exists (Chapter 35).

## Exercises

1. Doom's walking speed is `forwardmove[0] = 0x19` `[DOOM g_game.c:175]`. Compute it in
   map units per tick, the same way as the worked example.
2. A player holds W and D, running. What are `forward` and `side` in the ticcmd?
3. Why is `weapon` an `int` and not a `bool`?
4. The player has the blue skull key and the red key card. What is the value of
   `keys`? Which bit is missing?
5. `damage` is 5 and `dice` is 3. What are the smallest and the largest damage of one
   pellet? How many different values are possible?
6. Why does `player_t` have its own `health` when the body `mo` already has one?
7. Suppose `main.c` did not latch `IsKeyPressed(KEY_E)` but only called it when it
   builds the ticcmd. The screen runs at 140 frames per second. Roughly what fraction
   of use presses would be lost?
8. What would go wrong if line 31 (`#define PLAYER_H`) were deleted?

## Answers

1. `25 * 2048 = 51200`, and `51200 / 65536 = 0.78125` map units per tick.
2. `forward = 1.56 * (1 - 0) = 1.56`, `side = 1.56 * 0.8 * (1 - 0) = 1.248`.
3. It carries which number key was pressed (1 to 7), not only whether one was.
4. Blue is bit 1, red is bit 4: `1 | 4 = 5`. Yellow (bit 2) is missing.
5. Smallest `5 * 1 = 5`, largest `5 * 3 = 15`. Three values: 5, 10, 15.
6. The body is destroyed when the map ends; `player_t.health` carries the value into
   the next map, where `player_spawn` copies it into the new body (Chapter 17).
7. 140 frames per second and 35 ticks per second give 4 frames per tick. A press is
   seen in only one frame, and only one frame in four builds a ticcmd, so about three
   presses in four would be lost.
8. `PLAYER_H` would never be defined, so the `#ifndef` would always be true. A file
   that includes `player.h` twice (directly and through `game.h`) would declare
   `ticcmd_t`, `player_t` and `weapon_t` twice, and the compiler would report the
   redefinitions as errors.

> **Next:** [Chapter 17 - Player Movement](chapter-17-player-movement.md)
