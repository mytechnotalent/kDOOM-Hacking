# Chapter 23 - Lights and Sector Effects

> **Before you start:** [Chapter 22 - Floors, Ceilings, Crushers and Stairs](chapter-22-floors-ceilings-crushers-stairs.md)
>
> **Goal:** make sector lights change when a line is triggered, make flickering, strobing, glowing and fire lights run every tick, hurt the player on nukage and slime, scroll wall textures and start the two timed doors.
>
> **Files:** `src/spec.c` lines 570-592, 888-934, 1113-1219 and 1230-1252

## What you'll build

By the end of this chapter `spec.c` contains every piece of code that changes how a
sector *looks* or *feels* without moving it as a door or lift would:

- six **light actions** that a linedef special can run on its tagged sectors: lights
  full on, lights very dark, lights to the brightest neighbour, lights to the darkest
  neighbour, lights fully off, and "start blinking";
- six **light effect functions** (flicker, fast strobe, slow strobe, glow, fire) and a
  table that picks one for each sector special number;
- `dimmest`, which finds the darkest neighbouring light of a sector once when a map
  loads;
- `lights_tick`, which runs the light effect of every sector once per tick;
- `floor_damage`, which hurts the player standing on nukage, slime or the E1M8 exit
  floor;
- `scroll_tick`, which slides the wall texture of every special 48 line;
- `timed_door`, which turns sector specials 10 and 14 into doors that close after
  30 seconds or open after 5 minutes.

Nothing here draws anything. The renderer (Chapters 27-29) reads `sector_t.light`
every frame. This chapter only changes that number, the sidedef texture offset, the
player's health and the mover list.

## New idea: effects as functions of time

The original Doom runs a light effect as a small object called a **thinker**. A
thinker is a record with a pointer to a function that the game calls once per tick.
A strobe light in the original keeps a countdown, and when the countdown reaches zero
it swaps the sector light between bright and dark and restarts the countdown
`[DOOM p_lights.c:155-171]`. The thinker is created once, when the level loads, by
`P_SpawnSpecials` `[DOOM p_spec.c:1239]`, which walks every sector and creates the right
thinker for each sector special `[DOOM p_spec.c:1271-1331]`.

kDOOM does not keep a record per light. It uses a simpler idea: **a light effect is a
pure function of three numbers**:

- `lo`, the darkest light the sector may reach,
- `hi`, the brightest light the sector may reach,
- `t`, the time in ticks.

Given those three numbers the function returns the light level for this tick. A fast
strobe, for example, is "bright for 5 ticks out of every 20". You do not need to
remember where you are in the cycle: `t % 20` tells you. The `%` operator gives the
remainder of a division `[C11 6.5.5]`, so `t % 20` counts 0, 1, 2, ..., 19, 0, 1, ...
as `t` grows.

A **tick** (Doom calls it a *tic*) is one step of the game logic. kDOOM runs 35 ticks
per second, the same as the original: `TICRATE` is 35 in `src/game.h` and in
`[DOOM doomdef.h:122]`. The counter `g_tic` (declared in `game.h`, Chapter 33) counts
ticks since the map started.

Because each effect is a function with the same shape, kDOOM stores them in an array
of **function pointers**. A function pointer is a variable that holds the address of
a function, so the program can call "whichever function is in slot 8" without a
`switch` statement. `spec.c` declares the type at line 109 (taught in Chapter 20):

```c
typedef int (*light_fn)(int lo, int hi, int t);
```

`light_fn` is a name for "pointer to a function taking three `int`s and returning an
`int`" `[C11 6.7.8]` `[C11 6.7.6.3]`.

## Background: light levels in Doom

### The number in the sector

Every sector stores one light level. In the map lump SECTORS it is a 16-bit field
`lightlevel` `[DOOM doomdata.h:147]`, and in the running game the sector keeps it in
`lightlevel` too `[DOOM r_defs.h:107]`. Mappers use values from 0 (black) to 255
(full bright). kDOOM keeps two copies in `sector_t` (Chapter 7, `src/map.h`):

```c
  int light, special, tag; // Light level 0..255, special, tag.
  int base_light;          // Light level from the map.
```

`light` is what the renderer uses this tick. `base_light` is the "normal" level. The
light effects in this chapter write `light` every tick and use `base_light` as the
bright end of the effect, so an effect never drifts. The light actions write both,
which changes the normal level for good.

### Light bands

The original renderer does not use all 256 values separately. It shifts the light
right by `LIGHTSEGSHIFT`, which is 4, and so works with `LIGHTLEVELS` = 16 bands
`[DOOM r_main.h:69-70]`. A change of 16 in the light level is one band. That is why the
fire effect below steps in multiples of 16.

### Sector specials

The *sector special* (the editor calls it the **Effect**) is a small number stored in the
sector. The original handles these numbers in two places:

- At level start, `P_SpawnSpecials` creates light thinkers for specials 1, 2, 3, 4,
  8, 12, 13 and 17, and door thinkers for 10 and 14 `[DOOM p_spec.c:1278-1330]`.
- Every tick the player's feet are in a sector with a special, `P_PlayerInSpecialSector`
  is called `[DOOM p_user.c:275]` and handles the damage specials 4, 5, 7, 11 and 16 and
  the secret special 9 `[DOOM p_spec.c:1009-1071]`.

This is the table kDOOM follows:

| Special | Original behaviour | Source |
|---------|--------------------|--------|
| 1 | random flicker between the darkest neighbour and the sector light | `[DOOM p_lights.c:98-143]` |
| 2 | strobe: dark 15 ticks, bright 5 ticks | `[DOOM p_spec.c:1283-1286]`, `[DOOM p_spec.h:177-178]` |
| 3 | strobe: dark 35 ticks, bright 5 ticks | `[DOOM p_spec.c:1288-1291]`, `[DOOM p_spec.h:179]` |
| 4 | fast strobe and 20 damage | `[DOOM p_spec.c:1293-1297]`, `[DOOM p_spec.c:1036-1046]` |
| 5 | 10 damage | `[DOOM p_spec.c:1022-1027]` |
| 7 | 5 damage | `[DOOM p_spec.c:1029-1034]` |
| 8 | glow up and down | `[DOOM p_spec.c:1299-1302]`, `[DOOM p_lights.c:314-356]` |
| 9 | secret | `[DOOM p_spec.c:1303-1306]`, `[DOOM p_spec.c:1048-1052]` |
| 10 | door closes after 30 seconds | `[DOOM p_spec.c:1308-1311]`, `[DOOM p_doors.c:505-522]` |
| 11 | 20 damage, level ends at 10 health or less | `[DOOM p_spec.c:1054-1063]` |
| 12 | slow strobe, synchronised | `[DOOM p_spec.c:1313-1316]` |
| 13 | fast strobe, synchronised | `[DOOM p_spec.c:1318-1321]` |
| 14 | door opens after 5 minutes | `[DOOM p_spec.c:1323-1326]`, `[DOOM p_doors.c:528-550]` |
| 16 | 20 damage | `[DOOM p_spec.c:1036-1046]` |
| 17 | fire flicker | `[DOOM p_spec.c:1328-1330]`, `[DOOM p_lights.c:46-85]` |

The strobe times come from three constants: `STROBEBRIGHT` is 5, `FASTDARK` is 15 and
`SLOWDARK` is 35 `[DOOM p_spec.h:177-179]`. A fast strobe is therefore a 20-tick cycle
and a slow strobe a 40-tick cycle.

### The darkest neighbour

Most of the original effects need a "dark" level. They get it from
`P_FindMinSurroundingLight` `[DOOM p_spec.c:454-476]`: start from the sector's own
light and take the lowest light of any sector on the other side of one of its lines.
The strobe adds a rule: if no neighbour is darker, the dark level is 0
`[DOOM p_lights.c:199-200]`. kDOOM computes this once per sector when the map loads
(`dimmest`, below) and stores it in the array `minlight`.

### Light actions on lines

Six linedef actions change light levels. In the original:

- 13 and 81 (walk) and 138 (switch) set the light to 255: `EV_LightTurnOn(line,255)`
  `[DOOM p_spec.c:591-595]`, `[DOOM p_switch.c:638-642]`.
- 35 and 79 set it to 35: `EV_LightTurnOn(line,35)` `[DOOM p_spec.c:634-638]`.
- 12 and 80 set it to the brightest neighbour: `EV_LightTurnOn(line,0)`, where 0 means
  "search" `[DOOM p_spec.c:585-589]`, `[DOOM p_lights.c:287-303]`.
- 104 sets it to the darkest neighbour: `EV_TurnTagLightsOff` `[DOOM p_spec.c:718-722]`,
  `[DOOM p_lights.c:236-264]`.
- 17 starts a slow strobe: `EV_StartLightStrobing` calls
  `P_SpawnStrobeFlash(sec,SLOWDARK,0)` `[DOOM p_spec.c:603-607]`,
  `[DOOM p_lights.c:215-229]`.
- 139 (switch) sets it to 35 in the original: `EV_LightTurnOn(line,35)`
  `[DOOM p_switch.c:644-648]`. kDOOM's special table (Chapter 20, `src/spec.c` line 199)
  maps 139 to `K_LIGHT_ZERO`, which sets 0. `TUTORIAL.md` section 11.1 lists 139 as
  "Light off (0)".

## Background: damaging floors

`P_PlayerInSpecialSector` first returns if the player is not standing exactly on the
floor: `if (player->mo->z != sector->floorheight) return;` `[DOOM p_spec.c:1016-1017]`.
Then every damage case tests `!(leveltime&0x1f)` `[DOOM p_spec.c:1025]`. `0x1f` is 31,
so `leveltime & 0x1f` is zero once every 32 ticks. Damage arrives every 32 ticks, a
little less than once a second (32 / 35 = 0.914 s).

The radiation suit (`pw_ironfeet`) blocks specials 5 and 7 completely
`[DOOM p_spec.c:1024]`, `[DOOM p_spec.c:1031]`. For 4 and 16 it blocks the damage unless
`P_Random()<5` `[DOOM p_spec.c:1040-1041]`, so some damage leaks through. Special 11
removes god mode, hurts by 20 and calls `G_ExitLevel()` when health is 10 or less
`[DOOM p_spec.c:1054-1063]`. That is the floor of the last room of E1M8.

## Background: the scrolling wall and the timed doors

Linedef special 48 is not a trigger. It is an effect: every tick the original adds one
map unit (`FRACUNIT`) to the texture offset of the line's front side
`[DOOM p_spec.c:1119-1121]`. The texture slides along the wall by one texel per tick.

Sector specials 10 and 14 create door thinkers at level start. `P_SpawnDoorCloseIn30`
sets a countdown of `30 * 35` ticks and clears the special `[DOOM p_doors.c:513-521]`.
`P_SpawnDoorRaiseIn5Mins` sets the top height to the lowest neighbouring ceiling minus
4 and a countdown of `5 * 60 * 35` ticks `[DOOM p_doors.c:546-549]`. When the countdown
of the 5-minute door ends it becomes a `normal` door going up `[DOOM p_doors.c:105-110]`,
and a `normal` door waits at the top and closes again `[DOOM p_doors.c:179-183]`.

kDOOM builds both doors from the **mover** system of Chapter 21: a `mover_t` record
that moves one floor or ceiling height toward a target a little every tick.

## The code

The chapter has five listings. Together they cover every line of the ranges in the
**Files** line above.

Listing 23.1 - `src/spec.c` lines 570-592: lights on and lights off.

```c
/**
 * @brief Turn tagged sectors' lights full on
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_light_on(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  s->light = s->base_light = 255;
}

/**
 * @brief Turn tagged sectors' lights down
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_light_off(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  s->light = s->base_light = 35;
}
```

Listing 23.2 - `src/spec.c` lines 888-934: brightest, darkest, zero and blink.

```c
/**
 * @brief Set the light to the brightest neighbouring light
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_light_max(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  s->light = s->base_light = light_neighbor(s, true, 0);
}

/**
 * @brief Set the light to the darkest neighbouring light
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_light_min(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  s->light = s->base_light = light_neighbor(s, false, s->light);
}

/**
 * @brief Turn the light fully off
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_light_zero(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  s->light = s->base_light = 0;
}

/**
 * @brief Start the light blinking (like sector special 3)
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_blink(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  s->special = 3;
}
```

Listing 23.3 - `src/spec.c` lines 1113-1179: the light effects and the effect tables.

```c
/**
 * @brief Random flicker
 *
 * @param lo darkest
 * @param hi brightest
 * @param t time
 * @return light level
 */
static int light_flicker(int lo, int hi, int t) {
  (void)t;
  return rand() % 8 ? hi : lo;
}

/**
 * @brief Fast strobe
 *
 * @param lo darkest
 * @param hi brightest
 * @param t time
 * @return light level
 */
static int light_fast(int lo, int hi, int t) { return t % 20 < 5 ? hi : lo; }

/**
 * @brief Slow strobe
 *
 * @param lo darkest
 * @param hi brightest
 * @param t time
 * @return light level
 */
static int light_slow(int lo, int hi, int t) { return t % 40 < 5 ? hi : lo; }

/**
 * @brief Smooth glow
 *
 * @param lo darkest
 * @param hi brightest
 * @param t time
 * @return light level
 */
static int light_glow(int lo, int hi, int t) {
  return lo + (int)((hi - lo) * fabsf(sinf((float)t * 0.04f)));
}

/**
 * @brief Fire flicker
 *
 * @param lo darkest
 * @param hi brightest
 * @param t time
 * @return light level
 */
static int light_fire(int lo, int hi, int t) {
  (void)lo, (void)t;
  return hi - (rand() % 4) * 16;
}

// Light effects indexed by sector special.
static const light_fn lights[18] = {
    [1] = light_flicker, [2] = light_fast, [3] = light_slow, [4] = light_fast,
    [8] = light_glow,    [12] = light_slow, [13] = light_fast,
    [17] = light_fire,
};
// Damage every 32 ticks indexed by sector special.
static const int floor_hurt[18] = {[4] = 20, [5] = 10, [7] = 5, [11] = 20,
                                   [16] = 20};
```

Listing 23.4 - `src/spec.c` lines 1180-1219: the darkest neighbour, the light tick and
floor damage.

```c

/**
 * @brief Darkest neighbouring light level
 *
 * @param s sector
 * @return light level
 */
static int dimmest(const sector_t *s) {
  int lo = s->light;
  for (int i = 0; i < g_map.num_lines; ++i) {
    const sector_t *o = map_other(&g_map.lines[i], s);
    lo = o && o->light < lo ? o->light : lo;
  }
  return lo == s->light ? 0 : lo;
}

/**
 * @brief Run sector light effects
 */
static void lights_tick(void) {
  for (int i = 0; i < g_map.num_sectors; ++i) {
    sector_t *s = &g_map.sectors[i];
    int sp = s->special;
    if (sp > 0 && sp < 18 && lights[sp])
      s->light = lights[sp](minlight[i], s->base_light, g_tic + i * 7);
  }
}

/**
 * @brief Hurt the player standing on a damaging floor
 */
static void floor_damage(void) {
  mobj_t *mo = g_player.mo;
  int sp = mo->sector->special, dmg = sp > 0 && sp < 18 ? floor_hurt[sp] : 0;
  if (!dmg || g_tic % 32 || mo->z > mo->sector->floor || mo->health <= 0)
    return;
  mobj_damage(mo, NULL, g_player.suit && sp != 16 ? 0 : dmg);
  if (sp == 11 && mo->health <= 10)
    game_exit(false);
}
```

Listing 23.5 - `src/spec.c` lines 1230-1252: scrolling walls and timed doors.

```c
/**
 * @brief Scroll the front texture of every special 48 line one unit left
 */
static void scroll_tick(void) {
  for (int i = 0; i < g_map.num_lines; ++i)
    if (g_map.lines[i].special == 48)
      g_map.sides[g_map.lines[i].side[0]].xoff += 1.0f;
}

/**
 * @brief Start a sector special 10 (close after 30 seconds) or 14 (open
 *        after 5 minutes) door timer
 *
 * @param s sector
 */
static void timed_door(sector_t *s) {
  bool close = s->special == 10, open = s->special == 14;
  float to = close ? s->floor : neighbor(s, true, false, 32767.0f) - 4.0f;
  mover_t *m = close || open ? add_mover(s, &s->ceil, s->ceil, 2.0f) : NULL;
  if (m)
    m->back = to, m->timer = (close ? 30 : 300) * TICRATE, m->door = true,
    m->returned = true, s->special = 0;
}
```

## Line by line

### `act_light_on` (lines 570-580)

Every function in `spec.c` that a linedef special runs has the same three parameters,
the shape of `action_fn` (line 104, Chapter 20):
`typedef void (*action_fn)(line_t *l, sector_t *s, bool fast);`. The function receives
the line that was triggered, one tagged sector, and whether the special is a "fast"
(blazing or turbo) version. Chapter 24 shows the code that calls it once for every
sector whose tag matches the line's tag.

```c
/**
 * @brief Turn tagged sectors' lights full on
 *
```

`/**` opens a Doxygen comment: a comment that the Doxygen tool reads to build
documentation (Preamble 23). For the C compiler it is an ordinary comment, which runs
from `/*` to `*/` and is removed before compiling `[C11 6.4.9]`. `@brief` is the
one-line summary. "Tagged sectors" means the sectors whose `tag` equals the line's
`tag`. The line with only ` *` is an empty line inside the comment that separates the
summary from the parameter list.

```c
 * @param l linedef
 * @param s sector
 * @param fast unused
```

`@param` documents one parameter by name. `l` is the linedef that was triggered, `s`
is one tagged sector, and `fast` is not needed here: a light change happens at once.

```c
 */
static void act_light_on(line_t *l, sector_t *s, bool fast) {
```

` */` closes the comment. `static` gives the function **internal linkage**: its name is
only visible inside `spec.c` `[C11 6.2.2]`, `[C11 6.7.1]`. `void` means it returns
nothing. The parameter list matches `action_fn` exactly, so the address of this
function can be stored in the `actions[]` table (Chapter 24). `{` opens the body.

```c
  (void)l, (void)fast;
```

The function does not use `l` or `fast`. GCC with `-Wextra` (the Makefile's `CFLAGS`)
warns about unused parameters. Casting an expression to `void` evaluates it and throws
the value away `[C11 6.3.2.2]`, which tells the compiler "I know, this is on purpose".
The two casts are joined with the **comma operator**, which evaluates the left side,
then the right side, and has the value of the right side `[C11 6.5.17]`. This keeps both
casts in one statement.

```c
  s->light = s->base_light = 255;
}
```

`s->light` is the `light` member of the sector that `s` points to `[C11 6.5.2.3]`. The
assignment operator groups right to left, and an assignment expression has the value
that was stored `[C11 6.5.16]`. So `s->base_light = 255` runs first, its value is 255,
and that value is stored into `s->light`. Both copies become 255: the sector is at full
brightness now (`light`) and it stays there (`base_light`). If the sector also has a
light effect, `lights_tick` below will use 255 as the bright end from the next tick.
`}` ends the function.

Line 581 is a blank line between functions.

### `act_light_off` (lines 582-592)

```c
/**
 * @brief Turn tagged sectors' lights down
 *
```

The comment opens and summarises: lights *down*, not off. The level is 35, which is the
"very dark" value of the original action 35 `[DOOM p_spec.c:634-638]`.

```c
 * @param l linedef
 * @param s sector
 * @param fast unused
```

The same three parameters as `act_light_on`.

```c
 */
static void act_light_off(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
```

The comment closes, the function is declared with the `action_fn` shape, and the two
unused parameters are cast to `void`.

```c
  s->light = s->base_light = 35;
}
```

Both light copies become 35. On the 16-band scale (35 >> 4 = 2) this is band 2 of
0-15: very dark but not black. `}` ends the function.

### `act_light_max` (lines 888-898)

Lines 593-887 belong to Chapters 21 and 22. One function from that range is used here:
`light_neighbor` (lines 653-668, Chapter 22). It walks every linedef, takes the sector
on the other side with `map_other` (Chapter 9), and returns the brightest (or darkest)
light it finds, starting from the value `v` it was given.

```c
/**
 * @brief Set the light to the brightest neighbouring light
 *
```

A **neighbouring** sector is one that shares a two-sided linedef with this sector.

```c
 * @param l linedef
 * @param s sector
 * @param fast unused
```

The standard three parameters.

```c
 */
static void act_light_max(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
```

The comment closes, the function opens, and the unused parameters are silenced.

```c
  s->light = s->base_light = light_neighbor(s, true, 0);
}
```

`light_neighbor(s, true, 0)` starts at 0 and keeps any neighbour light greater than the
current best, so it returns the brightest neighbour, or 0 if the sector has no
neighbours. This is exactly the original's "search" mode: `EV_LightTurnOn` with
`bright` 0 loops over the sector's lines and keeps `temp->lightlevel > bright`
`[DOOM p_lights.c:290-302]`. Example: a sector with light 96 has neighbours at 128 and
200. The loop returns 200 and both copies become 200.

### `act_light_min` (lines 900-910)

```c
/**
 * @brief Set the light to the darkest neighbouring light
 *
```

The summary: the opposite of `act_light_max`.

```c
 * @param l linedef
 * @param s sector
 * @param fast unused
```

The standard parameters.

```c
 */
static void act_light_min(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
```

Close, open, silence.

```c
  s->light = s->base_light = light_neighbor(s, false, s->light);
}
```

This time the search starts from the sector's own light and keeps any neighbour that
is darker. If no neighbour is darker the light does not change. This matches
`EV_TurnTagLightsOff`, which sets `min = sector->lightlevel` and lowers it for every
darker neighbour `[DOOM p_lights.c:251-261]`. Example: light 200, neighbours 144 and
96: the result is 96.

### `act_light_zero` (lines 912-922)

```c
/**
 * @brief Turn the light fully off
 *
```

"Fully off" means light level 0.

```c
 * @param l linedef
 * @param s sector
 * @param fast unused
```

The standard parameters.

```c
 */
static void act_light_zero(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
```

Close, open, silence.

```c
  s->light = s->base_light = 0;
}
```

Both copies become 0. kDOOM uses this function for special 139 (SR "Light off"). The
original sets 35 for 139 `[DOOM p_switch.c:644-648]`; kDOOM's table chooses 0.

### `act_blink` (lines 924-934)

```c
/**
 * @brief Start the light blinking (like sector special 3)
 *
```

Special 17 makes a sector blink. kDOOM does this by changing the sector's special.

```c
 * @param l linedef
 * @param s sector
 * @param fast unused
```

The standard parameters.

```c
 */
static void act_blink(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
```

Close, open, silence.

```c
  s->special = 3;
}
```

Setting `special` to 3 is all it takes. From the next tick, `lights_tick` finds
`lights[3]`, which is `light_slow`, and the sector strobes. The original does the same
thing by creating a strobe thinker with `SLOWDARK` `[DOOM p_lights.c:227]`, the same
timing as sector special 3 `[DOOM p_spec.c:1288-1291]`. Changing the special has one more
effect: `floor_hurt[3]` is 0, so a damaging floor that blinks stops hurting.

Lines 935-1112 belong to Chapter 22 (`act_crush_stop`) and Chapter 24 (teleports,
exits, the action table and switch handling).

### `light_flicker` (lines 1113-1124)

```c
/**
 * @brief Random flicker
 *
```

Sector special 1: the light jumps between bright and dark at random.

```c
 * @param lo darkest
 * @param hi brightest
 * @param t time
```

The three parameters of every `light_fn`: dark end, bright end, time in ticks.

```c
 * @return light level
 */
```

`@return` documents the return value: the light level for this tick. ` */` closes the
comment.

```c
static int light_flicker(int lo, int hi, int t) {
  (void)t;
```

The function returns `int`. A random flicker does not care about time, so `t` is cast
to `void` to silence the unused-parameter warning `[C11 6.3.2.2]`.

```c
  return rand() % 8 ? hi : lo;
}
```

`rand()` returns a pseudo-random integer from 0 to `RAND_MAX` `[C11 7.22.2.1]`.
`rand() % 8` is a number from 0 to 7. The **conditional operator** `a ? b : c` evaluates
`a`; if it is not zero the result is `b`, otherwise `c` `[C11 6.5.15]`. So 7 times out of
8 (values 1-7) the light is `hi`, and 1 time in 8 (value 0) it is `lo`. On average the
light drops for one tick about every 8 ticks, which looks like a faulty tube. The
original keeps a countdown instead: dark for `(P_Random()&7)+1` ticks and bright for
`(P_Random()&64)+1` ticks `[DOOM p_lights.c:103-111]`, `[DOOM p_lights.c:140-141]`.

### `light_fast` (lines 1126-1134)

```c
/**
 * @brief Fast strobe
 *
```

Sector specials 2, 4 and 13.

```c
 * @param lo darkest
 * @param hi brightest
 * @param t time
```

The three `light_fn` parameters.

```c
 * @return light level
 */
```

The return value, and the end of the comment.

```c
static int light_fast(int lo, int hi, int t) { return t % 20 < 5 ? hi : lo; }
```

The whole function fits on one line. `t % 20` cycles 0..19. `%` binds tighter than `<`
(multiplicative operators come before relational ones in the grammar `[C11 6.5.5]`,
`[C11 6.5.8]`), and `<` binds tighter than `?:`. So the expression reads
`((t % 20) < 5) ? hi : lo`. For `t % 20` from 0 to 4 the light is `hi` (5 ticks), for 5
to 19 it is `lo` (15 ticks): exactly `STROBEBRIGHT` 5 and `FASTDARK` 15
`[DOOM p_spec.h:177-178]`. Example: at `t` = 121, `121 % 20` = 1, which is less than 5, so
the light is bright.

### `light_slow` (lines 1136-1144)

```c
/**
 * @brief Slow strobe
 *
```

Sector specials 3 and 12, and any sector started by `act_blink`.

```c
 * @param lo darkest
 * @param hi brightest
 * @param t time
```

The three `light_fn` parameters.

```c
 * @return light level
 */
```

The return value and the end of the comment.

```c
static int light_slow(int lo, int hi, int t) { return t % 40 < 5 ? hi : lo; }
```

The same as `light_fast` with a 40-tick cycle: bright for 5 ticks, dark for 35. That
is `STROBEBRIGHT` 5 and `SLOWDARK` 35 `[DOOM p_spec.h:177]`, `[DOOM p_spec.h:179]`. A
full cycle takes 40 / 35 = 1.14 seconds.

### `light_glow` (lines 1146-1156)

```c
/**
 * @brief Smooth glow
 *
```

Sector special 8: the light fades down and up smoothly.

```c
 * @param lo darkest
 * @param hi brightest
 * @param t time
```

The three `light_fn` parameters.

```c
 * @return light level
 */
```

The return value and the end of the comment.

```c
static int light_glow(int lo, int hi, int t) {
  return lo + (int)((hi - lo) * fabsf(sinf((float)t * 0.04f)));
}
```

Read it from the inside out:

1. `(float)t` converts the tick count to `float` `[C11 6.5.4]`, `[C11 6.3.1.4]`.
2. `* 0.04f` turns ticks into an angle in radians. The `f` suffix makes the constant a
   `float` `[C11 6.4.4.2]`.
3. `sinf` is the `float` version of sine `[C11 7.12.4.6]`. It goes from -1 to 1.
4. `fabsf` is the `float` absolute value `[C11 7.12.7.2]`. It folds the negative half
   up, so the result goes 0 -> 1 -> 0 -> 1 ... and repeats every pi / 0.04 = 78.5 ticks
   (2.24 seconds).
5. `(hi - lo) * ...` scales that 0..1 value to the range of the effect.
6. `(int)` converts back to an integer. Converting a floating value to an integer
   throws away the fraction (it truncates toward zero) `[C11 6.3.1.4]`.
7. `lo +` moves the result up so it runs from `lo` to `hi`.

Example: `lo` 112, `hi` 160, `t` 20. `0.04 * 20` = 0.8. `sin(0.8)` = 0.7174.
`48 * 0.7174` = 34.43, truncated to 34. The light is `112 + 34` = 146. At `t` 39 the
angle is 1.56, `sin` is 0.99994, `48 * 0.99994` = 47.997, truncated to 47: light 159.

The original glow steps the light by `GLOWSPEED` (8) per tick and reverses at the ends
`[DOOM p_lights.c:314-338]`, `[DOOM p_spec.h:176]`. kDOOM's sine gives a similar
smooth pulse without storing a direction.

### `light_fire` (lines 1158-1169)

```c
/**
 * @brief Fire flicker
 *
```

Sector special 17.

```c
 * @param lo darkest
 * @param hi brightest
 * @param t time
```

The three `light_fn` parameters.

```c
 * @return light level
 */
```

The return value and the end of the comment.

```c
static int light_fire(int lo, int hi, int t) {
  (void)lo, (void)t;
```

The fire effect uses only `hi`. The other two parameters are silenced with two `void`
casts joined by a comma.

```c
  return hi - (rand() % 4) * 16;
}
```

`rand() % 4` is 0, 1, 2 or 3. Times 16 that is 0, 16, 32 or 48: zero to three light
bands below `hi`. With `hi` 192 the light jumps between 192, 176, 160 and 144. The
original uses the same amounts, `(P_Random()&3)*16` `[DOOM p_lights.c:53]`, but changes the
light only every 4 ticks `[DOOM p_lights.c:50-51]`, `[DOOM p_lights.c:60]` and never goes
below the darkest neighbour plus 16 `[DOOM p_lights.c:55-58]`, `[DOOM p_lights.c:83]`.
kDOOM picks a new value every tick and has no floor.

Line 1170 is blank.

### The `lights` table (lines 1171-1176)

```c
// Light effects indexed by sector special.
static const light_fn lights[18] = {
```

The `//` comment describes the file-scope variable, as the code style requires
(Preamble 23). `static` keeps the name private to `spec.c`, `const` makes the array
read-only `[C11 6.7.3]`, and `light_fn` is the function pointer type. `[18]` gives 18
slots, numbered 0 to 17: one per sector special the table can describe. `= {` starts
the initializer.

```c
    [1] = light_flicker, [2] = light_fast, [3] = light_slow, [4] = light_fast,
    [8] = light_glow,    [12] = light_slow, [13] = light_fast,
    [17] = light_fire,
};
```

These are **designated initializers**: `[N] = value` puts the value into element `N`
`[C11 6.7.9]`. A function name used as a value turns into a pointer to the function
`[C11 6.3.2.1]`, so `light_flicker` here means "the address of `light_flicker`". Every
element that is not named (0, 5, 6, 7, 9, 10, 11, 14, 15, 16) is initialized as if it
had static storage duration, which for a pointer means a **null pointer**
`[C11 6.7.9]` (paragraph 10). A null pointer compares equal to 0, so `lights_tick`
can test `lights[sp]` to see whether special `sp` has a light effect. The table maps
specials 2, 4 and 13 to the fast strobe and 3 and 12 to the slow strobe, as in the
original `[DOOM p_spec.c:1283-1321]`. The trailing comma after the last element is
allowed `[C11 6.7.9]`. `};` ends the declaration.

```c
// Damage every 32 ticks indexed by sector special.
static const int floor_hurt[18] = {[4] = 20, [5] = 10, [7] = 5, [11] = 20,
                                   [16] = 20};
```

A second table with the same 18 slots, holding damage amounts. Unnamed elements are 0,
which means "no damage". The values match the original: 20 for 4, 10 for 5, 5 for 7,
20 for 11 and 20 for 16 `[DOOM p_spec.c:1022-1063]`.

### `dimmest` (lines 1180-1194)

Line 1180 is blank.

```c
/**
 * @brief Darkest neighbouring light level
 *
```

This is the `lo` end used by every light effect.

```c
 * @param s sector
 * @return light level
 */
```

One parameter and the return value, then the end of the comment.

```c
static int dimmest(const sector_t *s) {
  int lo = s->light;
```

`const sector_t *s` is a pointer to a sector that this function promises not to change
`[C11 6.7.3]`. `lo` starts at the sector's own light, like `min = max` in
`P_FindMinSurroundingLight` `[DOOM p_spec.c:463]`.

```c
  for (int i = 0; i < g_map.num_lines; ++i) {
    const sector_t *o = map_other(&g_map.lines[i], s);
```

The `for` loop `[C11 6.8.5.3]` visits every linedef of the map (`g_map` is the loaded
map, Chapter 8). The original keeps a list of each sector's own lines
`[DOOM p_spec.c:464-467]`; kDOOM has no such list, so it visits all lines and lets
`map_other` (Chapter 9) decide. `map_other` returns the sector on the other side of the
line if `s` is on one side of it, and `NULL` otherwise (also for one-sided lines).

```c
    lo = o && o->light < lo ? o->light : lo;
  }
```

`&&` evaluates its right side only when the left side is true `[C11 6.5.13]`, so
`o->light` is never read through a null pointer. The precedence is `&&` before `?:`, so
the line means `lo = (o && o->light < lo) ? o->light : lo;`. If there is a darker
neighbour, `lo` takes its light; otherwise `lo` stays. `}` ends the loop body.

```c
  return lo == s->light ? 0 : lo;
}
```

If nothing was darker, `lo` still equals the sector's light and the function returns
0. That is the strobe rule of the original: `if (flash->minlight == flash->maxlight)
flash->minlight = 0;` `[DOOM p_lights.c:199-200]`. Without it a strobe in a sector whose
neighbours are all brighter would not blink at all. Example: a sector at 160 with
neighbours at 128 and 192 returns 128. A sector at 160 with neighbours at 160 and 192
returns 0.

### `lights_tick` (lines 1196-1206)

```c
/**
 * @brief Run sector light effects
 */
```

A Doxygen block with only a summary: the function has no parameters and no return
value.

```c
static void lights_tick(void) {
  for (int i = 0; i < g_map.num_sectors; ++i) {
```

`(void)` in a definition means "no parameters" `[C11 6.7.6.3]`. The loop visits every
sector by index `i`.

```c
    sector_t *s = &g_map.sectors[i];
    int sp = s->special;
```

`&g_map.sectors[i]` is the address of sector `i` `[C11 6.5.3.2]`, `[C11 6.5.2.1]`. `sp`
is a short name for its special.

```c
    if (sp > 0 && sp < 18 && lights[sp])
      s->light = lights[sp](minlight[i], s->base_light, g_tic + i * 7);
  }
}
```

The test has three parts, checked left to right and stopping at the first false one
`[C11 6.5.13]`. `sp > 0 && sp < 18` keeps the index inside the 18-element table, so
`lights[sp]` is never read out of bounds. `lights[sp]` is true when that slot holds a
function, false when it is a null pointer.

`lights[sp](...)` calls the function the pointer points to `[C11 6.5.2.2]`. It receives:

- `minlight[i]`, the darkest neighbour computed by `dimmest` at load time (the array
  is filled by `spec_load`, Chapter 24);
- `s->base_light`, the normal light of the sector;
- `g_tic + i * 7`, the time. Adding `i * 7` gives every sector a different phase, so
  neighbouring strobes do not all flash on the same tick. Example: at `g_tic` 100,
  sector 3 gets `t` = 121; with `light_fast`, `121 % 20` = 1, so it is bright.

The result goes into `s->light` only. `base_light` is untouched, so next tick the
effect starts again from the same `hi`.

One consequence of the phase offset: specials 12 and 13 are "synchronised" strobes in
the original, which start every such sector with a count of 1 so they flash together
`[DOOM p_lights.c:205-208]`. kDOOM gives them the same `light_slow` and `light_fast` as
3 and 2, with the same `i * 7` offset, so their phase depends on the sector number.

### `floor_damage` (lines 1208-1219)

```c
/**
 * @brief Hurt the player standing on a damaging floor
 */
```

Summary only; no parameters.

```c
static void floor_damage(void) {
  mobj_t *mo = g_player.mo;
```

`g_player` is the one player (Chapter 16) and `mo` is the player's map object, the body
in the world (Chapter 11).

```c
  int sp = mo->sector->special, dmg = sp > 0 && sp < 18 ? floor_hurt[sp] : 0;
```

One declaration with two variables. `sp` is the special of the sector the player is in.
`dmg` reads the damage from `floor_hurt` only when `sp` is a valid index, and is 0
otherwise. The comma here separates two declarators; it is not the comma operator
`[C11 6.7]`.

```c
  if (!dmg || g_tic % 32 || mo->z > mo->sector->floor || mo->health <= 0)
    return;
```

Four reasons to do nothing, joined by `||`, which stops at the first true one
`[C11 6.5.14]`:

- `!dmg`: this floor does not hurt. `!` gives 1 for 0 and 0 otherwise `[C11 6.5.3.3]`.
- `g_tic % 32`: not a damage tick. Only when `g_tic` is 0, 32, 64, ... is the remainder
  0, just like `leveltime&0x1f` `[DOOM p_spec.c:1025]`.
- `mo->z > mo->sector->floor`: the player's feet are above the floor (jumping or
  falling). The original requires `z == floorheight` `[DOOM p_spec.c:1016-1017]`.
- `mo->health <= 0`: the player is already dead.

```c
  mobj_damage(mo, NULL, g_player.suit && sp != 16 ? 0 : dmg);
```

`mobj_damage` (Chapter 14) hurts an object; `NULL` means no attacker. `g_player.suit`
is the number of radiation suit ticks left (Chapter 16), so it is true while the suit
is worn. With a suit the damage is 0, except on special 16, which always hurts. The
original lets 4 and 16 leak only by chance, `P_Random()<5` `[DOOM p_spec.c:1040-1041]`;
kDOOM makes 16 always hurt and 4 never hurt through the suit. A damage of 0 still goes
through `mobj_damage`, which subtracts nothing from the health.

```c
  if (sp == 11 && mo->health <= 10)
    game_exit(false);
}
```

The E1M8 floor: once a hit leaves the player at 10 health or less, `game_exit(false)`
(Chapter 33) asks for a normal level exit at the end of the tick. The original does the
same with `G_ExitLevel()` `[DOOM p_spec.c:1061-1062]`. Note that kDOOM tests this only
on damage ticks, because the `return` above skipped every other tick.

Lines 1220-1229 are `buttons_tick` and its blank lines, taught in Chapter 24.

### `scroll_tick` (lines 1230-1237)

```c
/**
 * @brief Scroll the front texture of every special 48 line one unit left
 */
```

Summary only.

```c
static void scroll_tick(void) {
  for (int i = 0; i < g_map.num_lines; ++i)
```

Visit every linedef. The original builds a list of special 48 lines once at load time
`[DOOM p_spec.c:1336-1347]`; kDOOM simply checks every line every tick.

```c
    if (g_map.lines[i].special == 48)
      g_map.sides[g_map.lines[i].side[0]].xoff += 1.0f;
}
```

`side[0]` is the index of the line's front sidedef (Chapter 7), so
`g_map.sides[...]` is that sidedef. `xoff` is its horizontal texture offset in map
units. `+= 1.0f` adds one unit per tick `[C11 6.5.16.2]`, as the original adds
`FRACUNIT` `[DOOM p_spec.c:1121]`. The wall renderer (Chapter 28) adds the offset to the
texture column, so the picture slides along the wall by 35 texels per second. E1M1 has
eight special 48 lines (see the Checkpoint).

Line 1238 is blank.

### `timed_door` (lines 1239-1252)

```c
/**
 * @brief Start a sector special 10 (close after 30 seconds) or 14 (open
 *        after 5 minutes) door timer
 *
```

The summary is long enough to need a second line. The extra spaces line it up under
the text of the first line.

```c
 * @param s sector
 */
```

One parameter, then the end of the comment.

```c
static void timed_door(sector_t *s) {
  bool close = s->special == 10, open = s->special == 14;
```

`==` yields 1 or 0 `[C11 6.5.9]`, and storing it in a `bool` keeps it as true or false
`[C11 6.3.1.2]`. `close` is true for special 10, `open` for special 14. For any other
special both are false.

```c
  float to = close ? s->floor : neighbor(s, true, false, 32767.0f) - 4.0f;
```

`to` is where the ceiling will go when the timer runs out. A closing door goes down to
the floor. An opening door goes up to the lowest neighbouring ceiling minus 4:
`neighbor(s, true, false, 32767.0f)` (line 242, Chapter 21) returns the lowest ceiling
among the neighbours, or 32767 if there are none. The original uses the same height,
`P_FindLowestCeilingSurrounding(sec)` minus `4*FRACUNIT` `[DOOM p_doors.c:546-547]`.
For a sector that is neither 10 nor 14 this value is computed and then not used.

```c
  mover_t *m = close || open ? add_mover(s, &s->ceil, s->ceil, 2.0f) : NULL;
```

Only for specials 10 and 14 is a mover created. `add_mover` (line 302, Chapter 21) takes
a free slot, records the sector, the height to move (`&s->ceil`, the ceiling), the
target and the speed, and sets `back` to the current height. Here the target is the
ceiling's *current* height, so the mover does not move at first. The speed 2.0 units
per tick is the normal door speed, `VDOORSPEED` = `FRACUNIT*2` in the original
`[DOOM p_spec.h:364]`. `add_mover` returns `NULL` if the sector is busy or all
`MAX_MOVERS` slots are taken.

```c
  if (m)
    m->back = to, m->timer = (close ? 30 : 300) * TICRATE, m->door = true,
    m->returned = true, s->special = 0;
}
```

If a mover was made, five assignments run in order, joined by commas `[C11 6.5.17]`:

- `m->back = to`: the place the mover will "return" to.
- `m->timer = (close ? 30 : 300) * TICRATE`: 30 * 35 = 1050 ticks (30 seconds) or
  300 * 35 = 10500 ticks (5 minutes). The original uses `30 * 35` and `5 * 60 * 35`
  `[DOOM p_doors.c:521]`, `[DOOM p_doors.c:549]`.
- `m->door = true`: the mover is a door, so `turn_back` plays door sounds and a door
  that hits something reopens (Chapter 21).
- `m->returned = true`: the mover has already "turned back once", so when it reaches
  its new target `arrive` frees it instead of waiting.
- `s->special = 0`: the special is used up, as in the original
  `[DOOM p_doors.c:514]`, `[DOOM p_doors.c:539]`.

What happens next is all mover code from Chapter 21. `run_mover` counts the timer down
and does not move the plane while it is above zero. On the tick it reaches zero,
`turn_back` swaps `to` and `back`: the target becomes the closed (or open) height, and
it plays `DORCLS` or `DOROPN` depending on the direction. Then the ceiling moves 2 units
per tick until it arrives, and because `wait` is 0 (`add_mover` zeroed it) the mover is
freed. A 5-minute door therefore opens and stays open. The original 5-minute door turns
into a `normal` door at the top `[DOOM p_doors.c:105-107]`, which waits and closes again
`[DOOM p_doors.c:179-183]`.

## How it fits

```
spec_load (Chapter 24)              -- once per map
  minlight[i] = dimmest(sector i)
  timed_door(sector i)              -> add_mover (Chapter 21)

spec_tick (Chapter 24)              -- 35 times per second, from game_tick
  run_mover ...                     (Chapter 21; also runs the timed doors)
  buttons_tick                      (Chapter 24)
  lights_tick  -> lights[special](minlight[i], base_light, t)
  scroll_tick  -> sides[].xoff
  floor_damage -> mobj_damage (Chapter 14), game_exit (Chapter 33)
  gfx_animate                       (Chapter 6)

run_action (Chapter 24)             -- when a line is triggered
  actions[K_LIGHT_ON]   = act_light_on     (13, 81, 138)
  actions[K_LIGHT_OFF]  = act_light_off    (35, 79)
  actions[K_LIGHT_MAX]  = act_light_max    (12, 80)
  actions[K_LIGHT_MIN]  = act_light_min    (104)
  actions[K_LIGHT_ZERO] = act_light_zero   (139)
  actions[K_BLINK]      = act_blink        (17)
```

- **Called by:** `spec_load` and `spec_tick` (Chapter 24), which `game.c` calls when a
  map loads and once per tick (Chapter 33); the six light actions through the
  `actions[]` table and `run_action` (Chapter 24). The special numbers are the rows of
  the `specials[]` table (lines 176-179 and 197-199, Chapter 20).
- **Calls:** `light_neighbor`, `neighbor` and `add_mover` (Chapters 21 and 22),
  `map_other` (Chapter 9), `mobj_damage` (Chapter 14), `game_exit` (Chapter 33), and
  the C library functions `rand`, `sinf` and `fabsf`.
- **Read by:** the renderer reads `sector_t.light` for walls, floors and sprites
  (Chapters 27-30), and `side_t.xoff` for wall textures (Chapter 28).

## Checkpoint

You have written all of `spec.c`'s light and sector effect code. The rest of `spec.c`
comes in Chapter 24, so build the whole game after that chapter. Then, from the project
folder:

```sh
make
make run MAP="1 1"
```

On Windows with WinLibs the program may be called `mingw32-make` instead of `make`
(Preamble 0). The `run` target starts `kdoom -iwad wad/doom1.wad -warp 1 1`
(Makefile, `run:` rule); change `MAP` to visit other maps.

These shareware maps use this chapter's code. The counts come from reading the
LINEDEFS and SECTORS lumps of `wad/doom1.wad`:

- **E1M1** has eight special 48 lines (`scroll_tick`), four nukage sectors with special
  7 (`floor_damage`, 5 per hit), one special 1 sector (flicker), two special 8 sectors
  (glow) and one special 12 sector (slow strobe).
- **E1M2** has five special 3 sectors and three special 13 sectors (strobes) and
  thirteen special 8 sectors (glow).
- **E1M3** has five special 16 sectors (20 per hit, even with a radiation suit) and
  three action 35 lines (`act_light_off`, light 35).
- **E1M6** has thirty special 7 sectors and three special 12 sectors.
- **E1M8** has one special 11 sector: stand on it after the Barons die and the level ends
  when your health drops to 10 or less.

Things to try:

- Stand in nukage on E1M1 and watch health fall by 5 about once a second. Jump (the jump
  key, Chapter 17) and notice that no damage arrives while you are in the air.
- Watch a scrolling wall on E1M1: it moves one texel per tick.
- In your own map (see `TUTORIAL.md`, section 6.11 "Liquids and hurting floors" and
  section 11.2 "Sector effects"), give a sector Effect 10 and see the door close 30
  seconds after the map starts.

## Exercises

1. A sector has light 176 and its neighbours have 112, 144 and 208. What do
   `act_light_max`, `act_light_min` and `dimmest` return for it?
2. With `light_slow`, how many ticks per cycle is the light bright, and how many
   seconds is one full cycle?
3. Compute `light_glow(100, 200, 10)`. Use `sin(0.4)` = 0.3894.
4. Why does `lights_tick` test `sp > 0 && sp < 18` before `lights[sp]`, and why must
   that test come first?
5. A player stands in a special 5 sector from tick 0 to tick 100 with no suit. On
   which ticks is damage dealt, and how much in total?
6. What would happen if `timed_door` did not set `m->returned = true`?
7. Special 4 is in both `lights` and `floor_hurt`. What two things happen in a special
   4 sector, and what does `act_blink` change if it is run on that sector?
8. Why does `scroll_tick` add to `xoff` and not to `yoff`?

## Answers

1. `act_light_max` starts at 0 and keeps the largest neighbour: 208.
   `act_light_min` starts at 176 and keeps any darker neighbour: 112. `dimmest` also
   finds 112; since 112 is not equal to 176 it returns 112.
2. Bright while `t % 40 < 5`: 5 ticks out of 40. One cycle is 40 ticks = 40 / 35 =
   about 1.14 seconds.
3. `t * 0.04` = 0.4, `|sin(0.4)|` = 0.3894, `(200 - 100) * 0.3894` = 38.94, truncated
   to 38. The result is `100 + 38` = 138.
4. `lights` has only 18 elements (0-17). A special of 18 or more, or a negative one,
   would read outside the array, which is undefined behaviour. `&&` evaluates left to
   right and stops at the first false operand `[C11 6.5.13]`, so the range test must be
   written first to protect the array read.
5. Damage happens when `g_tic % 32` is 0: ticks 0, 32, 64 and 96. That is 4 hits of 10,
   40 in total. `mobj_damage` passes the amount through `player_absorb` (Chapter 16)
   first, which halves it on skill 1, blocks it in god mode or with invulnerability, and
   lets armour save part of it, so the health actually lost can be less.
6. Nothing visible changes. `add_mover` leaves `wait` at 0, and `arrive` tests
   `m->wait && (m->loop || !m->returned)`; with `wait` 0 the first operand is false, so
   the mover is freed on arrival whatever `returned` holds. Setting `returned` states
   the intent (this mover has already used its one turn) and keeps the door correct if
   a later change gives it a `wait`.
7. The light strobes fast (`light_fast`) and the floor hurts by 20 every 32 ticks unless
   the player wears a suit. `act_blink` sets the special to 3: the strobe becomes slow
   and `floor_hurt[3]` is 0, so the floor stops hurting.
8. `xoff` is the horizontal texture offset of the sidedef. Special 48 scrolls the
   texture sideways along the wall, as the original adds to `textureoffset`
   `[DOOM p_spec.c:1121]`; `yoff` (`rowoffset` in the original) would move it up or
   down.

> **Next:** [Chapter 24 - Triggers](chapter-24-triggers.md)
