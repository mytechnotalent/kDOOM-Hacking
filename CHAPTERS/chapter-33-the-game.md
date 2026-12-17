# Chapter 33 - The Game

> **Before you start:** [Chapter 32 - The Status Bar](chapter-32-the-status-bar.md)
>
> **Goal:** tie every module together into a game: load a map and spawn what belongs to the skill, advance the world one tick at a time in a fixed order, and handle exits, secret exits, death and restart.
>
> **Files:** `src/game.h` lines 1-85, `src/game.c` lines 1-181

## What you'll build

`game.c` is the referee of kDOOM. It owns this state:

| Variable | Meaning |
|----------|---------|
| `g_tic` | ticks since the current map started |
| `g_mapname` | the current map's name, such as `E1M1` or `MAP07` |
| `g_skill` | the skill level, 1 to 5 |
| `g_nomonsters` | true when `-nomonsters` was given |
| `exiting`, `secret` | an exit was requested this tick, and whether it was the secret one |

and four public functions:

| Function | Called by | Does |
|----------|-----------|------|
| `game_new(name)` | `main.c` once at startup | fresh player, load the map |
| `game_tick(cmd)` | `main.c`, 35 times per second | restart if dead and Use pressed, then player, monsters, specials, then exit if asked |
| `game_exit(secret)` | `spec.c` when an exit line or the E1M8 floor fires | remember that the level should end |
| `game_sky()` | `main.c` every frame | which wall texture is this map's sky |

After this chapter only `main.c` is left.

## New idea: the fixed tick

A **tick** (Doom says *tic*) is one step of the game's simulation. Doom runs exactly
35 ticks per second: `#define TICRATE 35` [DOOM doomdef.h:122]. Its clock function
converts real time into ticks with
`newtics = (tp.tv_sec-basetime)*TICRATE + tp.tv_usec*TICRATE/1000000;`
[DOOM i_system.c:98]. Every speed in Doom is "per tick": a door moves 2 units per tick
(`VDOORSPEED` is `FRACUNIT*2` [DOOM p_spec.h:364]), invulnerability lasts `30*TICRATE`
ticks [DOOM doomdef.h:235], and so on. kDOOM's data uses the same units, so it
uses the same rate.

A fixed tick makes the game behave the same on every computer. A fast computer draws
more frames, but it does not run more ticks per second. `main.c` (Chapter 34) decides
how many ticks to run per frame; `game_tick` is one tick.

### What happens in one Doom tick

Doom's world step is `P_Ticker` [DOOM p_tick.c:130-158]:

```c
    for (i=0 ; i<MAXPLAYERS ; i++)
	if (playeringame[i])
	    P_PlayerThink (&players[i]);
			
    P_RunThinkers ();
    P_UpdateSpecials ();
    P_RespawnSpecials ();

    // for par times
    leveltime++;	
```

First the players, then every *thinker* (monsters, projectiles, moving floors and
doors), then the specials that are not thinkers (texture animation, switch timers),
then the level clock. Before that, `G_Ticker` handles players waiting to be reborn and
pending game actions such as loading a level [DOOM g_game.c:605-625].

kDOOM's `game_tick` is the same order:

```
1. dead and Use pressed?  -> restart          (G_Ticker's reborn)
2. player_tick(cmd)                            (P_PlayerThink)
3. mobj_tick_all()                             (P_RunThinkers, the mobj part)
4. spec_tick()                                 (movers, buttons, lights, animation)
5. ++g_tic                                     (leveltime++)
6. exit requested?        -> next_level        (ga_completed)
```

One difference: in Doom, doors and floors are thinkers in the same list as the
monsters; kDOOM keeps them in `spec.c` and runs them all after the monsters
(Chapter 21).

### Loading a map: P_SetupLevel

Doom's `P_SetupLevel` [DOOM p_setup.c:583-693] sets `leveltime = 0`
[DOOM p_setup.c:646], loads the geometry lumps in order, then the things
(`P_LoadThings`, [DOOM p_setup.c:664]), then sets up the sector and line specials
(`P_SpawnSpecials`, [DOOM p_setup.c:682]). kDOOM's `load_map` does the same: geometry
(`map_load`), clock reset, things, specials (`spec_load`).

### Skill bits

Every map thing has a 16-bit *flags* field (Doom calls it `options`). The low bits say
on which skills it appears. Doom spawns a thing like this [DOOM p_mobj.c:740-751]:

```c
    if (!netgame && (mthing->options & 16) )
	return;
		
    if (gameskill == sk_baby)
	bit = 1;
    else if (gameskill == sk_nightmare)
	bit = 4;
    else
	bit = 1<<(gameskill-1);

    if (!(mthing->options & bit) )
	return;
```

`gameskill` counts from 0: `sk_baby, sk_easy, sk_medium, sk_hard, sk_nightmare`
[DOOM doomdef.h:147-154]. So:

| Doom skill | `gameskill` | kDOOM `g_skill` | bit | a map editor calls the flag |
|------------|-------------|-----------------|-----|--------------------------------------|
| I'm too young to die | 0 | 1 | 1 | Easy |
| Hey, not too rough | 1 | 2 | 1 | Easy |
| Hurt me plenty | 2 | 3 | 2 | Medium |
| Ultra-Violence | 3 | 4 | 4 | Hard |
| Nightmare! | 4 | 5 | 4 | Hard |

Bit 16 is "multiplayer only": Doom skips such things in a single-player game. Bit 8,
`MTF_AMBUSH` [DOOM doomdef.h:145], gives the monster the `MF_AMBUSH` flag
[DOOM p_mobj.c:795-796]; such a monster that hears the player still waits until it can
see them [DOOM p_enemy.c:616]. kDOOM ignores the bit because its monsters only notice
the player by sight anyway (Chapter 15).

With `-nomonsters`, Doom also skips every type whose flags include `MF_COUNTKILL` (and
the lost soul) [DOOM p_mobj.c:767-773]. In kDOOM every monster, including the lost
soul, carries `MF_COUNTKILL` (`MON_F` [kDOOM src/info.c:34]), so one test covers all.

Doom snaps a thing's facing to 45-degree steps: `mobj->angle = ANG45 *
(mthing->angle/45);` [DOOM p_mobj.c:794]. kDOOM converts the editor angle in degrees to
radians exactly.

### What happens at an exit

Doom's exit lines call `G_ExitLevel` or `G_SecretExitLevel`, which only set a flag and
a pending action [DOOM g_game.c:1002-1018]:

```c
void G_ExitLevel (void) 
{ 
    secretexit = false; 
    gameaction = ga_completed; 
} 
```

The level actually ends later, in `G_Ticker`. kDOOM's `game_exit` is the same idea:
it sets `exiting`, and `game_tick` changes the map after the whole tick has run. That
matters because an exit line is triggered in the middle of `player_tick`; loading a new
map there would free the map the rest of the tick is still using.

Doom chooses the next map in `G_DoCompleted` [DOOM g_game.c:1068-1110]. For Doom I
(`ExMy`): the secret exit goes to map 9; leaving map 9 returns to map 4, 6, 7 or 3 for
episodes 1 to 4; otherwise the next map. For Doom II (`MAPxx`): the secret exit from 15
goes to 31, from 31 to 32; leaving 31 or 32 goes to 16. After map 8 of an episode Doom
shows the victory text and the finale instead [DOOM g_game.c:1033-1038]; after MAP30 it
starts the finale [DOOM g_game.c:1154-1167]. kDOOM has no intermission or finale
screens, so it simply loads the next map, and after the last map it falls back to the
first.

When a level is completed Doom takes away keys and power-ups
(`G_PlayerFinishLevel` [DOOM g_game.c:779-792]) but the player keeps health, armor,
weapons and ammo. kDOOM keeps the same things: `player_spawn` clears keys and
power-ups [kDOOM src/player.c:687] (Chapter 16), and `next_level` carries the health
across.

### Death and restart

A dead Doom player presses Use to be reborn: `if (player->cmd.buttons & BT_USE)
player->playerstate = PST_REBORN;` [DOOM p_user.c:227-228]. In a single-player game the
reborn reloads the level from scratch with a fresh inventory: `gameaction =
ga_loadlevel;` [DOOM g_game.c:924-931]. kDOOM does the same in `restart`.

### The sky

Doom picks the sky texture from the episode or map number. For Doom I:
`SKY1` for episode 1, `SKY2`, `SKY3`, `SKY4` for episodes 2-4
[DOOM g_game.c:1465-1478]. For Doom II [DOOM g_game.c:1455-1463]:

```c
	skytexture = R_TextureNumForName ("SKY3");
	if (gamemap < 12)
	    skytexture = R_TextureNumForName ("SKY1");
	else
	    if (gamemap < 21)
		skytexture = R_TextureNumForName ("SKY2");
```

kDOOM's `game_sky` is the same rule written on the map name.

## The code

The header:

`src/game.h` lines 1-85:

```c
/**
 * @file game.h
 * @brief Header for game flow: maps, ticks, exits and death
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

#ifndef GAME_H
#define GAME_H

#include "player.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Game logic rate in ticks per second (same as the original).
#define TICRATE 35

// Ticks since the map started.
extern int g_tic;
// Current map name.
extern char g_mapname[9];
// Skill level 1..5 (1 is easiest: half damage, double ammo).
extern int g_skill;
// Leave monsters out of the map (-nomonsters).
extern bool g_nomonsters;

/**
 * @brief Start a new game on a map
 *
 * @param name map marker name (E1M1, MAP01, ...)
 * @return true on success
 */
bool game_new(const char *name);

/**
 * @brief Advance the game by one tick
 *
 * @param cmd player input for this tick
 */
void game_tick(const ticcmd_t *cmd);

/**
 * @brief Request a level exit at the end of this tick
 *
 * @param secret true for the secret exit
 */
void game_exit(bool secret);

/**
 * @brief Sky texture for the current map
 *
 * @return texture index
 */
int game_sky(void);

#ifdef __cplusplus
}
#endif

#endif // GAME_H
```

The implementation. File header, includes and state:

`src/game.c` lines 1-47:

```c
/**
 * @file game.c
 * @brief Implementation of game flow: maps, ticks, exits and death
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

#include "game.h"
#include "gfx.h"
#include "map.h"
#include "mobj.h"
#include "spec.h"
#include "wad.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int g_tic = 0;
char g_mapname[9];
int g_skill = 1;
bool g_nomonsters = false;

// Exit requested this tick, and whether it is the secret exit.
static bool exiting = false, secret = false;

```

Spawning and loading:

`src/game.c` lines 48-91:

```c
/**
 * @brief Whether -nomonsters leaves a thing type out
 *
 * @param type DoomEd number
 * @return true for monsters when -nomonsters is given
 */
static bool left_out(int type) {
  const info_t *in = info_find(type);
  return g_nomonsters && in && (in->flags & MF_COUNTKILL);
}

/**
 * @brief Spawn one map thing if it belongs to the current skill
 *
 * @param t map thing
 * @param bit skill flag bit
 */
static void spawn_thing(const thing_t *t, int bit) {
  mobj_t *mo = NULL;
  if (t->type == T_PLAYER)
    player_spawn(t);
  else if ((t->flags & bit) && !(t->flags & 16) && !left_out(t->type))
    mo = mobj_spawn(t->type, t->x, t->y, ONFLOOR);
  if (mo)
    mo->angle = mo->movedir = t->angle * (float)M_PI / 180.0f;
}

/**
 * @brief Load a map and spawn everything in it
 *
 * @param name map marker name
 * @return true if the map loaded and has a player start
 */
static bool load_map(const char *name) {
  int bit = g_skill <= 2 ? 1 : g_skill == 3 ? 2 : 4;
  if (!map_load(name))
    return false;
  wad_name(g_mapname, name), g_tic = 0, exiting = false, g_player.mo = NULL;
  mobj_clear();
  for (int i = 0; i < g_map.num_things; ++i)
    spawn_thing(&g_map.things[i], bit);
  return spec_load(), g_player.mo != NULL;
}

```

Choosing the next map:

`src/game.c` lines 92-130:

```c
/**
 * @brief Map after an ExMy map
 *
 * @param out receives the name
 * @param e episode
 * @param m map
 */
static void next_episode_map(char out[9], int e, int m) {
  static const int after_secret[] = {1, 4, 6, 7, 3};
  int nm = secret ? 9 : m == 9 ? after_secret[e > 4 ? 0 : e] : m % 8 + 1;
  snprintf(out, 9, "E%dM%d", (e + (!secret && m == 8)) % 10, nm % 10);
}

/**
 * @brief Map after a MAPxx map
 *
 * @param out receives the name
 * @param m map number
 */
static void next_doom2_map(char out[9], int m) {
  m = secret ? (m == 31 ? 32 : 31) : (m >= 31 ? 16 : m + 1);
  snprintf(out, 9, "MAP%02d", m % 100);
}

/**
 * @brief Name of the map to load after the current exit
 *
 * @param out receives the next map name (falls back to the first map)
 */
static void next_map(char out[9]) {
  int e = 0, m = 0;
  if (sscanf(g_mapname, "E%dM%d", &e, &m) == 2)
    next_episode_map(out, e, m);
  else
    next_doom2_map(out, atoi(g_mapname + 3));
  if (wad_find(out) < 0)
    snprintf(out, 9, "%s", wad_find("E1M1") >= 0 ? "E1M1" : "MAP01");
}

```

Changing level, restarting, starting a game:

`src/game.c` lines 131-156:

```c
/**
 * @brief Go to the next map, keeping the player's inventory
 */
static void next_level(void) {
  char next[9], cur[9];
  next_map(next), wad_name(cur, g_mapname);
  g_player.health = g_player.mo->health;
  if (!load_map(next))
    load_map(cur);
}

/**
 * @brief Restart the current map with a fresh inventory after dying
 */
static void restart(void) {
  char name[9];
  snprintf(name, sizeof(name), "%s", g_mapname);
  player_reset();
  load_map(name);
}

bool game_new(const char *name) {
  player_reset();
  return load_map(name);
}

```

The tick, the exit request and the sky:

`src/game.c` lines 157-181:

```c
void game_tick(const ticcmd_t *cmd) {
  if (g_player.mo->health <= 0 && cmd->use && g_tic > 0)
    restart();
  player_tick(cmd);
  mobj_tick_all();
  spec_tick();
  ++g_tic;
  if (exiting)
    next_level();
}

void game_exit(bool is_secret) {
  exiting = true;
  secret = is_secret;
}

int game_sky(void) {
  char n[9] = "SKY1";
  int m = atoi(g_mapname + 3);
  if (g_mapname[0] == 'E')
    n[3] = g_mapname[1];
  else
    n[3] = m < 12 ? '1' : m < 21 ? '2' : '3';
  return gfx_texture(n);
}
```

## Line by line

### game.h: header, guard, includes (lines 1-39)

```c
/**
 * @file game.h
 * @brief Header for game flow: maps, ticks, exits and death
 * @author Kevin Thomas
 * @date 2026
 *
```

The Doxygen file block: "game flow: maps, ticks, exits and death".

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

The MIT License (Chapter 31 explains it).

```c

#ifndef GAME_H
#define GAME_H

```

Blank, the include guard `GAME_H` [C11 6.10.1], blank.

```c
#include "player.h"
#include <stdbool.h>

```

`player.h` is needed for `ticcmd_t`, the per-tick input (Chapter 16), used in
`game_tick`'s prototype. It also pulls in `map.h` and `mobj.h`. `<stdbool.h>` for
`bool` [C11 7.18]. Blank.

```c
#ifdef __cplusplus
extern "C" {
#endif

```

The C++ guard, blank.

### game.h: TICRATE and the globals (lines 40-51)

```c
// Game logic rate in ticks per second (same as the original).
#define TICRATE 35
```

The tick rate, 35, Doom's own `TICRATE`. It is a macro so every file that includes
`game.h` can use it in constant expressions, for example `30 * TICRATE` for a door's
30-second wait [kDOOM src/spec.c:885].

```c

```

Blank.

```c
// Ticks since the map started.
extern int g_tic;
```

`extern int g_tic;` *declares* the variable without creating it [C11 6.9.2]. The one
definition is in `game.c`. Any file including `game.h` can read and change it; the
linker connects them all to the same object (Preamble 13). `g_tic` drives light
flicker [kDOOM src/spec.c:1204], damage floors [kDOOM src/spec.c:1214], animations
[kDOOM src/spec.c:1324], the status bar face and the weapon bob (Chapter 32).

```c
// Current map name.
extern char g_mapname[9];
```

The current map name. 9 bytes: up to 8 characters (a WAD lump name is at most 8) plus
the terminating NUL.

```c
// Skill level 1..5 (1 is easiest: half damage, double ammo).
extern int g_skill;
```

The skill level. Used by `load_map` for the skill bit, and by `player.c` to halve damage
[kDOOM src/player.c:703] and double ammo [kDOOM src/player.c:173] on skill 1.

```c
// Leave monsters out of the map (-nomonsters).
extern bool g_nomonsters;
```

Set from `-nomonsters` by `main.c`.

```c

```

Blank.

### game.h: the functions (lines 52-85)

```c
/**
 * @brief Start a new game on a map
 *
 * @param name map marker name (E1M1, MAP01, ...)
 * @return true on success
 */
bool game_new(const char *name);
```

`game_new` starts a new game on a map. A *map marker* is the empty lump that names a
map, followed by its `THINGS`, `LINEDEFS` and other lumps (Chapter 8).

```c

```

Blank.

```c
/**
 * @brief Advance the game by one tick
 *
 * @param cmd player input for this tick
 */
void game_tick(const ticcmd_t *cmd);
```

`game_tick` advances everything by one tick. The command is passed by pointer to const:
the game reads it but never changes it.

```c

```

Blank.

```c
/**
 * @brief Request a level exit at the end of this tick
 *
 * @param secret true for the secret exit
 */
void game_exit(bool secret);
```

`game_exit` asks for a level exit "at the end of this tick".

```c

```

Blank.

```c
/**
 * @brief Sky texture for the current map
 *
 * @return texture index
 */
int game_sky(void);
```

`game_sky` returns a texture index, the number `gfx_texture` gives a wall texture
(Chapter 5).

```c

#ifdef __cplusplus
}
#endif

#endif // GAME_H
```

Blank, end of the C++ guard, blank, end of the include guard.

### game.c: header and includes (lines 1-39)

```c
/**
 * @file game.c
 * @brief Implementation of game flow: maps, ticks, exits and death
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

#include "game.h"
```

Blank, then the own header.

```c
#include "gfx.h"
#include "map.h"
#include "mobj.h"
#include "spec.h"
#include "wad.h"
```

`gfx.h` for `gfx_texture` (the sky). `map.h` for `g_map`, `thing_t` and `map_load`.
`mobj.h` for `mobj_t`, `mobj_spawn`, `mobj_clear`, `mobj_tick_all`, `ONFLOOR`, and
through `info.h`, `info_find`, `MF_COUNTKILL` and `T_PLAYER`. `spec.h` for `spec_load`
and `spec_tick`. `wad.h` for `wad_name` and `wad_find`.

```c
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

```

`<math.h>` for `M_PI`. `<stdio.h>` for `snprintf` and `sscanf` [C11 7.21.6.5,
7.21.6.7]. `<stdlib.h>` for `atoi` [C11 7.22.1.2]. Blank.

### game.c: the state (lines 40-47)

```c
int g_tic = 0;
char g_mapname[9];
int g_skill = 1;
bool g_nomonsters = false;
```

The *definitions* of the four globals declared `extern` in `game.h`. Each gets its
starting value: tick 0, skill 1, no `-nomonsters`. `g_mapname` has no initializer, so
as an object with static storage duration it starts as all zero bytes, an empty string
[C11 6.7.9]. They have no `static`, so they have external linkage and other files can
use them [C11 6.2.2].

```c

```

Blank.

```c
// Exit requested this tick, and whether it is the secret exit.
static bool exiting = false, secret = false;
```

Two private flags, declared in one line with a comma. `exiting` is set by `game_exit`
and checked at the end of `game_tick`. `secret` remembers which exit it was, and
`next_episode_map` and `next_doom2_map` read it.

```c

```

Blank.

### game.c: left_out (lines 48-58)

```c
/**
 * @brief Whether -nomonsters leaves a thing type out
 *
 * @param type DoomEd number
 * @return true for monsters when -nomonsters is given
 */
```

Should `-nomonsters` drop this thing type? The *DoomEd number* is the thing type the
map editor stores, for example 3001 for an imp.

```c
static bool left_out(int type) {
  const info_t *in = info_find(type);
```

`info_find(type)` searches the thing table and returns its entry, or `NULL` for an
unknown type [kDOOM src/info.c:176-181] (Chapter 10).

```c
  return g_nomonsters && in && (in->flags & MF_COUNTKILL);
```

True only when all three hold: `-nomonsters` was given, the type is known, and its
flags include `MF_COUNTKILL` (16) [kDOOM src/info.h:46]. `&&` stops at the first false
operand [C11 6.5.13], so `in->flags` is never read through a null `in`.

```c
}

```

End and blank.

### game.c: spawn_thing (lines 59-74)

```c
/**
 * @brief Spawn one map thing if it belongs to the current skill
 *
 * @param t map thing
 * @param bit skill flag bit
 */
```

Spawn one map thing, if it belongs to this skill. `bit` is 1, 2 or 4.

```c
static void spawn_thing(const thing_t *t, int bit) {
  mobj_t *mo = NULL;
```

`mo` starts as `NULL`; it stays `NULL` if nothing is spawned.

```c
  if (t->type == T_PLAYER)
    player_spawn(t);
```

Type 1 is the Player 1 start (`T_PLAYER = 1` [kDOOM src/info.h:95]). It is always used,
whatever its flags, like Doom which handles player starts before the skill test
[DOOM p_mobj.c:728-737]. `player_spawn` creates the player's body, sets
`g_player.mo` and clears keys and power-ups [kDOOM src/player.c:680-688].

```c
  else if ((t->flags & bit) && !(t->flags & 16) && !left_out(t->type))
    mo = mobj_spawn(t->type, t->x, t->y, ONFLOOR);
```

Every other thing needs three things: its skill bit set (`t->flags & bit`), the
multiplayer bit 16 clear, and not left out by `-nomonsters`. Then `mobj_spawn` creates it
at the thing's position, standing on the floor (`ONFLOOR`, Chapter 12). `mobj_spawn`
returns `NULL` for a type it does not know, such as the Player 2-4 starts (types 2-4)
or deathmatch starts (type 11), so those simply vanish.

Example: an imp with flags 7 (Easy, Medium, Hard) on skill 3: bit 2, `7 & 2 = 2`, spawned.
A shotgun with flags 4 (Hard only) on skill 1: bit 1, `4 & 1 = 0`, not spawned.

```c
  if (mo)
    mo->angle = mo->movedir = t->angle * (float)M_PI / 180.0f;
```

Set the facing. The editor stores degrees (0 east, 90 north); kDOOM uses radians, so
multiply by `pi / 180`. Example: 90 degrees -> `90 * 3.14159 / 180 = 1.5708`.
`mo->angle = mo->movedir = ...` is a chained assignment: assignment yields the value
stored [C11 6.5.16], so both fields get the same value. `movedir` is the direction a
monster walks (Chapter 15).

```c
}

```

End and blank.

### game.c: load_map (lines 75-91)

```c
/**
 * @brief Load a map and spawn everything in it
 *
 * @param name map marker name
 * @return true if the map loaded and has a player start
 */
```

Load a map and spawn everything in it. Returns false if the map cannot be loaded or has
no Player 1 start.

```c
static bool load_map(const char *name) {
  int bit = g_skill <= 2 ? 1 : g_skill == 3 ? 2 : 4;
```

The skill bit with two nested conditionals [C11 6.5.15]: skill 1 or 2 -> 1, skill 3 ->
2, anything else (4, 5) -> 4. The same table as Doom's code above.

```c
  if (!map_load(name))
    return false;
```

`map_load` parses the map lumps (Chapter 8). It returns false if the name is not
found, or if `SSECTORS` or `NODES` is missing [kDOOM src/map.c:260-268]. Then the
function returns false and nothing else changes.

```c
  wad_name(g_mapname, name), g_tic = 0, exiting = false, g_player.mo = NULL;
```

Four assignments in one statement with the comma operator [C11 6.5.17]:

- `wad_name(g_mapname, name)` copies the name, upper-cased and padded with zeros to 9
  bytes [kDOOM src/wad.c:102-108];
- `g_tic = 0`: the map clock restarts, Doom's `leveltime = 0`;
- `exiting = false`: forget the exit that brought us here;
- `g_player.mo = NULL`: the old body belonged to the old map; if the new map has no
  player start, `mo` stays `NULL` and the function reports failure.

```c
  mobj_clear();
```

Empty the object pool (Chapter 12).

```c
  for (int i = 0; i < g_map.num_things; ++i)
    spawn_thing(&g_map.things[i], bit);
```

Go through every thing of the map in order.

```c
  return spec_load(), g_player.mo != NULL;
```

`spec_load()` resets the movers and buttons and records each sector's light range for
the light effects [kDOOM src/spec.c:1308-1314] (Chapter 23). Then, after the comma, the
value of the whole expression is `g_player.mo != NULL` [C11 6.5.17]: true if a player
start was found.

```c
}

```

End and blank.

### game.c: next_episode_map (lines 92-104)

```c
/**
 * @brief Map after an ExMy map
 *
 * @param out receives the name
 * @param e episode
 * @param m map
 */
```

The map after `ExMy`. `char out[9]` as a parameter is really `char *out`
[C11 6.7.6.3]; the 9 documents how much room the caller provides.

```c
static void next_episode_map(char out[9], int e, int m) {
  static const int after_secret[] = {1, 4, 6, 7, 3};
```

The map to return to after each episode's secret level 9, indexed by episode:
episode 1 -> 4, 2 -> 6, 3 -> 7, 4 -> 3. These are Doom's `wminfo.next` values 3, 5,
6, 2 plus one, because Doom counts maps from 0 there [DOOM g_game.c:1090-1106]. Entry 0
(map 1) is a safe answer for an episode number outside 1-4.

```c
  int nm = secret ? 9 : m == 9 ? after_secret[e > 4 ? 0 : e] : m % 8 + 1;
```

The next map number, by three nested conditionals:

- a secret exit -> 9;
- else leaving map 9 -> `after_secret[e]`, with any `e > 4` using entry 0;
- else `m % 8 + 1`: 1 -> 2, ..., 7 -> 8, and 8 -> `8 % 8 + 1` = 1.

```c
  snprintf(out, 9, "E%dM%d", (e + (!secret && m == 8)) % 10, nm % 10);
```

The episode is `e + 1` after a normal exit from map 8, else `e`: `!secret && m == 8`
is 1 or 0 [C11 6.5.9, 6.5.3.3]. Both numbers are taken `% 10` so each is one digit and
`"E%dM%d"` always fits in 9 bytes. Examples:

| From | Exit | Result |
|------|------|--------|
| E1M3 | normal | E1M4 |
| E1M3 | secret | E1M9 |
| E1M9 | normal | E1M4 |
| E1M8 | normal | E2M1 |
| E2M9 | normal | E2M6 |

```c
}

```

End and blank.

### game.c: next_doom2_map (lines 105-115)

```c
/**
 * @brief Map after a MAPxx map
 *
 * @param out receives the name
 * @param m map number
 */
```

The map after `MAPxx`.

```c
static void next_doom2_map(char out[9], int m) {
  m = secret ? (m == 31 ? 32 : 31) : (m >= 31 ? 16 : m + 1);
```

`m` is the current map number, and the function overwrites it with the next one. A
secret exit goes to 32 from 31, else to 31. A normal exit from 31 or more goes to 16,
else to the next number. So MAP15's secret exit -> MAP31, MAP31's secret exit -> MAP32,
MAP31 or MAP32 normal -> MAP16, as in Doom [DOOM g_game.c:1069-1084].

```c
  snprintf(out, 9, "MAP%02d", m % 100);
```

`"%02d"` prints at least two digits, padding with 0 [C11 7.21.6.1]: 7 -> `MAP07`.
`% 100` keeps it to two digits.

```c
}

```

End and blank.

### game.c: next_map (lines 116-130)

```c
/**
 * @brief Name of the map to load after the current exit
 *
 * @param out receives the next map name (falls back to the first map)
 */
```

The name of the map after this exit, falling back to the first map.

```c
static void next_map(char out[9]) {
  int e = 0, m = 0;
```

Two `int`s that `sscanf` may fill.

```c
  if (sscanf(g_mapname, "E%dM%d", &e, &m) == 2)
    next_episode_map(out, e, m);
```

`sscanf(g_mapname, "E%dM%d", &e, &m)` reads `E`, a decimal number, `M`, another number
[C11 7.21.6.2]. It returns how many numbers it stored [C11 7.21.6.7]. For `"E1M3"` it
stores `e = 1`, `m = 3` and returns 2, so this is an `ExMy` map.

```c
  else
    next_doom2_map(out, atoi(g_mapname + 3));
```

Otherwise treat it as `MAPxx`: `g_mapname + 3` points past `"MAP"`, and `atoi("07")` is 7
[C11 7.22.1.2]. For a name like `"START"`, `atoi("RT")` is 0, so the next map is
`MAP01`.

```c
  if (wad_find(out) < 0)
    snprintf(out, 9, "%s", wad_find("E1M1") >= 0 ? "E1M1" : "MAP01");
```

If no loaded WAD has that map (`wad_find` returns -1), use the first map: `E1M1` if it
exists, else `MAP01`. E1M8 of `doom1.wad` exits to `E2M1`, which the shareware WAD does
not have, so the game goes back to E1M1.

```c
}

```

End and blank.

### game.c: next_level (lines 131-141)

```c
/**
 * @brief Go to the next map, keeping the player's inventory
 */
```

Go to the next map, keeping the inventory. A Doxygen block with no `@param` and no
`@return` because there are none.

```c
static void next_level(void) {
  char next[9], cur[9];
```

Two 9-byte name buffers: `next` for the map to go to, `cur` for the map just finished.

```c
  next_map(next), wad_name(cur, g_mapname);
```

Two calls joined by the comma operator [C11 6.5.17]: find the next map's name, then copy
the current name into `cur` with `wad_name` [kDOOM src/wad.c:102-108]. The copy must be
made now, because `load_map` overwrites `g_mapname` as soon as `map_load` succeeds
(game.c line 85), even if the map then turns out to have no player start.

```c
  g_player.health = g_player.mo->health;
```

Store the body's health in the player, because the body is about to be thrown away.
`player_spawn` on the new map copies it back into the new body
[kDOOM src/player.c:683]. Weapons, ammo and armor live in `g_player` and are not reset.

```c
  if (!load_map(next))
    load_map(cur);
```

Load the next map; if that fails, reload the map just finished from the saved `cur`.
Both failures are covered: a next map that cannot be parsed (then `g_mapname` was never
changed), and a next map that loads but has no Player 1 start (then `g_mapname` already
holds the bad map's name, which is why `cur` is used instead of `g_mapname`). In both
cases the player continues on the map they just finished.

```c
}

```

End and blank.

### game.c: restart (lines 142-151)

```c
/**
 * @brief Restart the current map with a fresh inventory after dying
 */
```

Restart after dying, with a fresh inventory.

```c
static void restart(void) {
  char name[9];
  snprintf(name, sizeof(name), "%s", g_mapname);
```

Copy the map name into a local array first. `load_map` writes `g_mapname`, so the copy
keeps the argument separate from the variable being written. `next_level` saves the
current name the same way, into its own `cur` array.

```c
  player_reset();
  load_map(name);
```

`player_reset` gives the starting inventory: 100 health, 50 bullets, fist and pistol
[kDOOM src/player.c:669-678]. Then load the map again.

```c
}

```

End and blank.

### game.c: game_new (lines 152-156)

```c
bool game_new(const char *name) {
  player_reset();
  return load_map(name);
}
```

Start a new game: fresh player, load the map, and report whether that worked.

```c

```

Blank.

### game.c: game_tick (lines 157-167)

```c
void game_tick(const ticcmd_t *cmd) {
  if (g_player.mo->health <= 0 && cmd->use && g_tic > 0)
    restart();
```

If the player is dead and pressed Use this tick, restart the map. `g_tic > 0` means at
least one tick of this map has run: right after `load_map`, `g_tic` is 0, so a Use press
that arrives in the very first tick of a map cannot restart it again.

```c
  player_tick(cmd);
  mobj_tick_all();
  spec_tick();
```

The world step in Doom's order: the player, then every object, then the specials.

```c
  ++g_tic;
```

Advance the map clock. `++g_tic` increments it [C11 6.5.3.1].

```c
  if (exiting)
    next_level();
```

If an exit line or the E1M8 floor called `game_exit` during this tick, change the
map now, at the end, when nothing is using the old map any more.

```c
}

```

End and blank.

### game.c: game_exit (lines 168-172)

```c
void game_exit(bool is_secret) {
  exiting = true;
  secret = is_secret;
}
```

Remember the request. The parameter is called `is_secret` because `secret` is
already the file-scope flag. It is called from the exit specials
[kDOOM src/spec.c:992, 1004] and from sector type 11 [kDOOM src/spec.c:1218].

```c

```

Blank.

### game.c: game_sky (lines 173-181)

```c
int game_sky(void) {
  char n[9] = "SKY1";
```

`char n[9] = "SKY1";` copies the 4 characters and fills the remaining 5 bytes with zero
[C11 6.7.9].

```c
  int m = atoi(g_mapname + 3);
```

The map number for `MAPxx` names: `atoi("07")` is 7. For `ExMy` names it is
`atoi("M1")` = 0, unused.

```c
  if (g_mapname[0] == 'E')
    n[3] = g_mapname[1];
```

For `ExMy` names, replace the `1` in `SKY1` with the episode digit: `E3M2` -> `SKY3`.

```c
  else
    n[3] = m < 12 ? '1' : m < 21 ? '2' : '3';
```

For `MAPxx` names: maps 1-11 -> `SKY1`, 12-20 -> `SKY2`, 21 and up -> `SKY3`.

```c
  return gfx_texture(n);
}
```

Look the texture up by name and return its index (-1 if missing
[kDOOM src/gfx.c:497-504]). `main.c` calls this every frame to fill `camera_t.sky`
(Chapter 34), and the renderer draws sky ceilings with it (Chapter 29). This is the end
of the file.

## How it fits

```
main.c start()        -> game_new(map) -> player_reset, load_map
                                              |-- map_load (map.c)
                                              |-- mobj_clear, spawn_thing* (mobj.c, player.c)
                                              '-- spec_load (spec.c)
main.c run_ticks()    -> game_tick(&cmd)  35 times per second
                            |-- restart?   (dead + Use)
                            |-- player_tick   (player.c)  -- may call spec_use / spec_move
                            |                                  -> game_exit
                            |-- mobj_tick_all (mobj.c)
                            |-- spec_tick     (spec.c)    -- sector 11 may call game_exit
                            |-- ++g_tic
                            '-- next_level?  -> load_map(next)
main.c camera()       -> game_sky()       every frame
```

- `game.c` calls into almost every module but contains no game rules of its own: all
  movement, combat and specials are in `player.c`, `mobj.c` and `spec.c`.
- `g_tic`, `g_skill` and `g_nomonsters` are read by other modules; `main.c` sets
  `g_skill` and `g_nomonsters` before calling `game_new`.

## Checkpoint

You can now:

- explain why a game runs at a fixed tick rate and what one kDOOM tick does, in order;
- compute which things spawn for a skill from their flags;
- trace an exit from the line special to the new map, and explain why the map change
  waits for the end of the tick;
- compute the next map for every `ExMy` and `MAPxx` exit;
- explain what is kept and what is reset between maps and after death;
- choose the sky texture for any map name.

## Exercises

1. A thing has flags 3. On which kDOOM skills does it appear?
2. A thing has flags 23 (16 + 4 + 2 + 1). Does it appear on skill 4?
3. What does `next_episode_map` produce for `E3M9` after a normal exit? For `E1M9`
   after a secret exit?
4. What does `next_doom2_map` produce for MAP30 after a normal exit? What does Doom do
   there?
5. Which sky texture do `E4M2`, `MAP11` and `MAP21` use?
6. The player has 37 health and a shotgun and walks over an exit line. Describe what
   they have on the next map.
7. Why does `game_tick` check `cmd->use` only when the player is dead, instead of
   restarting on any Use press?

## Answers

1. `3 = 1 + 2`: Easy and Medium. Skills 1, 2 (bit 1) and 3 (bit 2). Not 4 or 5 (bit 4).
2. Skill 4 uses bit 4, and `23 & 4 = 4`, but bit 16 (multiplayer only) is set, so
   `!(t->flags & 16)` is false: it does not appear.
3. `E3M9` normal: `m == 9`, `after_secret[3] = 7`, episode stays 3: `E3M7`. `E1M9`
   secret: `nm = 9`, episode 1: `E1M9` (the same map again).
4. `m = 30`, not secret, `30 >= 31` is false, so `m = 31`: `MAP31`. Doom starts the
   finale after MAP30 [DOOM g_game.c:1165-1166].
5. `E4M2` -> `SKY4`; `MAP11` -> `11 < 12` -> `SKY1`; `MAP21` -> not < 21 -> `SKY3`.
6. 37 health (carried by `g_player.health`), the shotgun and its ammo, the same armor;
   no keys and no power-ups (cleared by `player_spawn`).
7. Use also opens doors and presses switches; while alive it must do that. Only a dead
   player's Use means "restart", as in Doom's `P_DeathThink`.

> **Next:** [Chapter 34 - main.c](chapter-34-main-c.md)
