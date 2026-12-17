# Chapter 24 - Triggers

> **Before you start:** [Chapter 23 - Lights and Sector Effects](chapter-23-lights-and-sector-effects.md)
>
> **Goal:** connect the specials table to the world: run a special when a line is used, walked over or shot, flip and pop back switch textures, teleport, exit the level, run the boss-death rules, and write the six public functions of `spec.h`.
>
> **Files:** `src/spec.c` lines 950-1111, 1221-1228 and 1254-1354

## What you'll build

Chapters 20-23 built the *actions*: functions that open a door, lower a floor or change
a light. This chapter builds the *triggers*: the code that decides **when** an action
runs, **on which sectors**, and **who** may start it. When you finish, `spec.c` is
complete:

- `teleport_to` and `act_teleport` move the player or a monster to a teleport
  destination;
- `act_exit` and `act_secret` end the level;
- `actions[]` maps every `K_*` action kind to its function;
- `swap_switch`, `add_button`, `press_switch` and `buttons_tick` flip switch textures
  and pop repeatable switches back out after one second;
- `run_action`, `find_special` and `activate` look a special up in the table, check
  keys, run it on its sectors and use it up;
- `allowed` and `cross` decide whether a player or a monster may trigger a line;
- `alive` and `boss_action` run the end-of-map rules when the last boss dies;
- the public API: `spec_load`, `spec_tick`, `spec_use`, `spec_move`, `spec_shoot`
  and `spec_boss_death`.

## New idea: a trigger is a table lookup

A **linedef special** is a number stored in a line of the map. the editor calls it the line's
**Action**. The number says two things at once: *what* happens (open a door, lower a
lift) and *how* it is started:

| Letter | Trigger | Started by |
|--------|---------|------------|
| `U` | manual use | pressing use on the line; acts on the sector behind the line |
| `S` | switch | pressing use on the line; acts on the tagged sectors; flips the switch texture |
| `W` | walk | crossing the line |
| `G` | gun | shooting the line |

Specials also come in **once** versions (written `W1`, `S1`) that work one time, and
**repeat** versions (`WR`, `SR`) that work again and again. `TUTORIAL.md` section 11.1
lists every action kDOOM supports in this notation.

The original Doom codes all of this as three long `switch` statements:
`P_CrossSpecialLine` for walking `[DOOM p_spec.c:491-950]`, `P_UseSpecialLine` for use
and switches `[DOOM p_switch.c:275-653]`, and `P_ShootSpecialLine` for shooting
`[DOOM p_spec.c:958-1000]`. Each `case` repeats the same three steps by hand: call an
`EV_` function, maybe change the switch texture, and set `line->special = 0` if the
special works only once. For example:

```c
      case 13:
	// Light Turn On 255
	EV_LightTurnOn(line,255);
	line->special = 0;
	break;
```

`[DOOM p_spec.c:591-595]`

kDOOM writes each special as one row of data instead (the `specials[]` table, line 130,
Chapter 20). A row holds the special number, the trigger letter, the action kind, the
repeat flag, the fast flag and the key bits. The steps that the original repeats in
every `case` are written once, in `activate`:

1. find the row for this special and this trigger letter (`find_special`);
2. check the key (`activate`);
3. run the action on the right sectors (`run_action`, through `actions[]`);
4. flip the switch texture if it is a switch (`press_switch`);
5. clear the special if it is a once-only special.

The action functions are reached through `actions[]`, an array of function pointers
indexed by the action kind. A **function pointer** holds the address of a function;
calling through it calls that function `[C11 6.5.2.2]`. The type is `action_fn`
(line 104, Chapter 20).

## Background: who may trigger what

In the original, a non-player object (a monster) that crosses a line triggers it only
if the special is a teleport (39, 97, 125, 126), the walk-over door 4, or the lift 10
or 88 `[DOOM p_spec.c:520-534]`. Projectiles never trigger walk lines
`[DOOM p_spec.c:506-515]`. Monsters can use only the manual doors 1, 32, 33 and 34 and
never a door marked secret `[DOOM p_switch.c:301-319]`, and can shoot only special 46
`[DOOM p_spec.c:966-978]`. Teleports 125 and 126 are for monsters only
`[DOOM p_spec.c:765-772]`.

kDOOM keeps one list for all three triggers, `monster_lines` (line 127, Chapter 20):

```c
static const int monster_lines[] = {1, 4, 10, 39, 46, 88, 97, 125, 126};
```

The function `allowed` below uses it.

## Background: switches

A **switch** is a wall texture with two pictures: up (`SW1...`) and pressed (`SW2...`).
The original reads a list of pairs and, when a switch is used, finds the line's top,
middle or bottom texture in that list and replaces it with its partner
`[DOOM p_switch.c:201-263]`. If the switch may be used again it records a **button**: a
slot that counts `BUTTONTIME` ticks and then puts the old texture back
`[DOOM p_switch.c:155-190]`, `[DOOM p_spec.c:1127-1154]`. `BUTTONTIME` is 35 (one
second) and there are `MAXBUTTONS` = 16 slots `[DOOM p_spec.h:244]`, `[DOOM p_spec.h:247]`.

kDOOM keeps the switch pairs in `gfx.c` (Chapter 6). `gfx_switch(index)` returns the
texture index of the other state, or -1 if the texture is not a switch:

```c
int gfx_switch(int index) { return index < 0 ? -1 : switch_pair[index]; }
```

`[kDOOM src/gfx.c:517]`. The table holds the built-in `SW1`/`SW2` pairs and any pairs
from Boom `SWITCHES` lumps, which is how OTEX switches work (`TUTORIAL.md` section 6.9).
Because the pairing goes both ways, calling `gfx_switch` on the pressed texture gives
back the up texture. The same function both presses and releases a switch.

## Background: teleports

`EV_Teleport` `[DOOM p_telept.c:48-131]` does this:

- it refuses missiles `[DOOM p_telept.c:65-66]` and objects that crossed from the back
  of the line, "so you can get out of teleporter" `[DOOM p_telept.c:68-71]`;
- it searches the sectors with the line's tag for a teleport destination object,
  `MT_TELEPORTMAN` `[DOOM p_telept.c:75-97]`, whose editor number is 14
  `[DOOM info.c:2174-2175]`;
- it moves the object there if the spot is free (`P_TeleportMove`)
  `[DOOM p_telept.c:103-104]` and puts it on the floor `[DOOM p_telept.c:106]`;
- it spawns teleport fog at the old position and 20 units in front of the destination,
  with a sound at each `[DOOM p_telept.c:111-118]`;
- it freezes a player for 18 ticks and sets the angle and zero momentum
  `[DOOM p_telept.c:121-125]`.

## Background: exits and boss deaths

`G_ExitLevel` and `G_SecretExitLevel` only record the request: they set `secretexit`
and `gameaction = ga_completed` `[DOOM g_game.c:1002-1018]`. The level ends later, when
the main loop handles the action. kDOOM's `game_exit` (Chapter 33) does the same: it
sets a flag, and `game_tick` changes the level at the end of the tick.

Some levels end when a boss dies. `A_BossDeath` `[DOOM p_enemy.c:1609-1756]` runs when a
boss's death animation reaches it. It checks the map and the monster type
`[DOOM p_enemy.c:1616-1679]`, returns if any other monster of the same type is still alive
`[DOOM p_enemy.c:1692-1705]`, and then:

| Map | Monster (editor number) | Action | Source |
|-----|------------------------|--------|--------|
| E1M8 | Baron of Hell (3003) | lower floors tagged 666 to the lowest neighbour | `[DOOM p_enemy.c:1731-1734]` |
| E2M8, E3M8 | Cyberdemon (16), Spider Mastermind (7) | exit | `[DOOM p_enemy.c:1755]` |
| E4M6 | Cyberdemon (16) | open doors tagged 666 (blazing) | `[DOOM p_enemy.c:1740-1743]` |
| E4M8 | Spider Mastermind (7) | lower floors tagged 666 | `[DOOM p_enemy.c:1746-1749]` |
| MAP07 | Mancubus (67) | lower floors tagged 666 | `[DOOM p_enemy.c:1712-1716]` |
| MAP07 | Arachnotron (68) | raise floors tagged 667 (`raiseToTexture`) | `[DOOM p_enemy.c:1719-1723]` |

The editor numbers come from `info.c`: 3003 `[DOOM info.c:1499]`, 16
`[DOOM info.c:1655]`, 7 `[DOOM info.c:1603]`, 67 `[DOOM info.c:1317]`, 68
`[DOOM info.c:1629]`. The Icon of Sin (88, `[DOOM info.c:1759]`) ends the game through
`A_BrainDie`, which calls `G_ExitLevel` `[DOOM p_enemy.c:1896-1898]`.

kDOOM writes these rules as the `bosses[]` table (lines 112-117, Chapter 20). It uses
`K_RAISE_NEXT` for the MAP07 Arachnotron rule and an "any map" rule for type 88.

## The code

Listing 24.1 - `src/spec.c` lines 950-1018: teleports, exits and the action table.

```c
/**
 * @brief Move an object to a teleport destination
 *
 * @param mo object (player or monster)
 * @param t destination thing
 */
static void teleport_to(mobj_t *mo, const thing_t *t) {
  float a = t->angle * (float)M_PI / 180.0f;
  mobj_spawn(T_TFOG, mo->x, mo->y, mo->z);
  mo->x = t->x, mo->y = t->y, mo->sector = map_sector(t->x, t->y);
  mo->z = mo->sector->floor, mo->angle = a, mo->momx = mo->momy = 0;
  mobj_spawn(T_TFOG, t->x + cosf(a) * 20, t->y + sinf(a) * 20, mo->z);
  sound_play("TELEPT", t->x, t->y);
}

/**
 * @brief Teleport the activator to the destination in the sector with the
 *        line's tag
 *
 * @param l linedef
 * @param s unused
 * @param fast unused
 */
static void act_teleport(line_t *l, sector_t *s, bool fast) {
  (void)s, (void)fast;
  for (int i = 0; i < g_map.num_things; ++i)
    if (activator && g_map.things[i].type == 14 &&
        map_sector(g_map.things[i].x, g_map.things[i].y)->tag == l->tag) {
      teleport_to(activator, &g_map.things[i]);
      return;
    }
}

/**
 * @brief Exit the level
 *
 * @param l unused
 * @param s unused
 * @param fast unused
 */
static void act_exit(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)s, (void)fast;
  game_exit(false);
}

/**
 * @brief Take the secret exit
 *
 * @param l unused
 * @param s unused
 * @param fast unused
 */
static void act_secret(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)s, (void)fast;
  game_exit(true);
}

// Action handlers indexed by K_* kind.
static const action_fn actions[] = {
    act_door,      act_open,       act_close,    act_lift,
    act_lower,     act_lower_high, act_raise_ceil, act_raise_next,
    act_stairs,    act_crush,      act_light_on, act_light_off,
    act_donut,     act_raise_24,   act_raise_24c, act_raise_32c,
    act_raise_512, act_raise_short, act_raise_nextc, act_lower_c,
    act_ceil_high, act_ceil_floor, act_ceil_8,   act_raise_crush,
    act_perpetual, act_plat_stop,  act_close30,  act_light_max,
    act_light_min, act_light_zero, act_blink,
    act_crush_stop, act_teleport,  act_exit,     act_secret,
};
```

Listing 24.2 - `src/spec.c` lines 1020-1111: switches and running a special.

```c
/**
 * @brief Swap a switch texture to its other state
 *
 * @param t texture index to update in place
 * @return true if it was a switch texture
 */
static bool swap_switch(int *t) {
  int other = gfx_switch(*t);
  if (other < 0)
    return false;
  *t = other;
  return true;
}

/**
 * @brief Remember a repeatable switch so it pops back out
 *
 * @param tex sidedef texture slot
 */
static void add_button(int *tex) {
  for (int i = 0; i < MAX_BUTTONS; ++i)
    if (!buttons[i].timer) {
      buttons[i] = (button_t){tex, TICRATE};
      return;
    }
}

/**
 * @brief Flip a switch's texture and click
 *
 * @param l switch linedef
 * @param e special definition
 */
static void press_switch(line_t *l, const special_t *e) {
  side_t *sd = &g_map.sides[l->side[0]];
  int *t = swap_switch(&sd->top)   ? &sd->top
           : swap_switch(&sd->mid) ? &sd->mid
           : swap_switch(&sd->bot) ? &sd->bot
                                   : NULL;
  sound_play(e->kind >= K_EXIT ? "SWTCHX" : "SWTCHN", l->v1->x, l->v1->y);
  if (t && e->repeat)
    add_button(t);
}

/**
 * @brief Run a special's action on its sectors
 *
 * @param l linedef
 * @param e special definition
 */
static void run_action(line_t *l, const special_t *e) {
  if (e->kind >= K_ONCE)
    actions[e->kind](l, NULL, e->fast);
  else if (e->trig == 'U' && l->back)
    actions[e->kind](l, l->back, e->fast);
  else
    for (int i = 0; i < g_map.num_sectors && e->trig != 'U' && l->tag; ++i)
      if (g_map.sectors[i].tag == l->tag)
        actions[e->kind](l, &g_map.sectors[i], e->fast);
}

/**
 * @brief Find the definition of a special for a trigger type
 *
 * @param special linedef special
 * @param trig trigger type
 * @return definition or NULL
 */
static const special_t *find_special(int special, char trig) {
  for (size_t i = 0; i < sizeof(specials) / sizeof(specials[0]); ++i)
    if (specials[i].special == special && specials[i].trig == trig)
      return &specials[i];
  return NULL;
}

/**
 * @brief Trigger a special if the player holds the needed key
 *
 * @param l linedef
 * @param e special definition (may be NULL)
 * @return true if it ran
 */
static bool activate(line_t *l, const special_t *e) {
  if (!e || (e->key && !(g_player.keys & e->key)))
    return false;
  run_action(l, e);
  if (e->trig == 'S')
    press_switch(l, e);
  if (!e->repeat)
    l->special = 0;
  return true;
}
```

Listing 24.3 - `src/spec.c` lines 1221-1228: popping switches back out.

```c
/**
 * @brief Pop pressed repeatable switches back out
 */
static void buttons_tick(void) {
  for (int i = 0; i < MAX_BUTTONS; ++i)
    if (buttons[i].timer && --buttons[i].timer == 0)
      swap_switch(buttons[i].tex);
}
```

Listing 24.4 - `src/spec.c` lines 1254-1306: permissions, walk-over triggers and boss
rules.

```c
/**
 * @brief Whether an object may trigger a special
 *
 * @param special linedef special
 * @param who player or monster
 * @return true for the player (except monster-only teleports) and for
 *         monsters on the specials they can use
 */
static bool allowed(int special, const mobj_t *who) {
  bool ok = false;
  for (size_t i = 0; i < sizeof(monster_lines) / sizeof(*monster_lines); ++i)
    ok |= monster_lines[i] == special;
  return who == g_player.mo ? special != 125 && special != 126 : ok;
}

/**
 * @brief Walk-over trigger of one crossed linedef
 *
 * @param l linedef
 * @param front true if the object started on the front side
 * @param who object crossing
 */
static void cross(line_t *l, bool front, mobj_t *who) {
  const special_t *e = find_special(l->special, 'W');
  activator = who;
  if (e && allowed(l->special, who) && (e->kind != K_TELEPORT || front))
    activate(l, e);
}

/**
 * @brief Whether any monster of a type is still alive
 *
 * @param type DoomEd number
 * @return true if one is alive
 */
static bool alive(int type) {
  for (int i = 0; i < MAX_MOBJS; ++i)
    if (g_mobjs[i].info && g_mobjs[i].info->type == type &&
        g_mobjs[i].health > 0)
      return true;
  return false;
}

/**
 * @brief Run a boss death action on its tagged sectors
 *
 * @param b boss rule
 */
static void boss_action(const boss_t *b) {
  line_t l = {.tag = b->tag};
  special_t e = {0, 'S', b->kind, false, true, 0};
  run_action(&l, &e);
}
```

Listing 24.5 - `src/spec.c` lines 1308-1354: the public functions.

```c
void spec_load(void) {
  memset(movers, 0, sizeof(movers));
  memset(buttons, 0, sizeof(buttons));
  minlight = realloc(minlight, sizeof(int) * (size_t)(g_map.num_sectors + 1));
  for (int i = 0; i < g_map.num_sectors; ++i)
    minlight[i] = dimmest(&g_map.sectors[i]), timed_door(&g_map.sectors[i]);
}

void spec_tick(void) {
  for (int i = 0; i < MAX_MOVERS; ++i)
    if (movers[i].s)
      run_mover(&movers[i]);
  buttons_tick();
  lights_tick();
  scroll_tick();
  floor_damage();
  gfx_animate(g_tic);
}

bool spec_use(line_t *l, mobj_t *who) {
  const special_t *e = find_special(l->special, 'U');
  activator = who;
  return allowed(l->special, who) &&
         activate(l, e ? e : find_special(l->special, 'S'));
}

void spec_move(mobj_t *who, float ox, float oy) {
  float nx = who->x, ny = who->y;
  for (int i = 0; i < g_map.num_lines && who->x == nx && who->y == ny; ++i) {
    line_t *l = &g_map.lines[i];
    if (l->special && map_cross(ox, oy, nx - ox, ny - oy, l) >= 0)
      cross(l, map_front(l, ox, oy), who);
  }
}

void spec_shoot(line_t *l, mobj_t *who) {
  activator = who;
  if (allowed(l->special, who))
    activate(l, find_special(l->special, 'G'));
}

void spec_boss_death(int type) {
  for (size_t i = 0; i < sizeof(bosses) / sizeof(bosses[0]); ++i)
    if (bosses[i].type == type && !alive(type) &&
        (!bosses[i].map[0] || strcmp(bosses[i].map, g_mapname) == 0))
      boss_action(&bosses[i]);
}
```

## Line by line

Two file-scope variables from Chapter 20 appear again and again in this chapter:
`activator` (line 125), the object that triggered the special being run, and
`buttons` (line 121), the array of pressed switches. Each `button_t` holds `tex`, a
pointer to the sidedef's texture slot, and `timer`, the ticks left (0 means the slot is
free).

### `teleport_to` (lines 950-963)

```c
/**
 * @brief Move an object to a teleport destination
 *
```

The Doxygen comment opens with a one-line summary and an empty comment line.

```c
 * @param mo object (player or monster)
 * @param t destination thing
 */
```

`mo` is the live map object being moved (`mobj_t`, Chapter 11). `t` is a
**thing** as stored in the map (`thing_t`, Chapter 7): the editor's record with `x`,
`y`, `angle` in degrees, `type` and `flags`. ` */` closes the comment.

```c
static void teleport_to(mobj_t *mo, const thing_t *t) {
  float a = t->angle * (float)M_PI / 180.0f;
```

`static` keeps the function private to `spec.c` `[C11 6.2.2]`. `const thing_t *t`
promises not to change the map's thing `[C11 6.7.3]`. `a` converts the thing's angle
from degrees to radians: radians = degrees * pi / 180 (Preamble 21). `M_PI` is not part
of C11; the MinGW `math.h` defines it because the Makefile passes
`-D_USE_MATH_DEFINES` in `CFLAGS`. `(float)` converts it from `double` to `float`
`[C11 6.5.4]` so the whole calculation stays in `float`. Example: a destination facing
90 degrees gives `a` = 90 * 3.14159 / 180 = 1.5708.

```c
  mobj_spawn(T_TFOG, mo->x, mo->y, mo->z);
```

`mobj_spawn` (Chapter 12) creates a new object. `T_TFOG` (-3 in `info.h`, Chapter 10)
is kDOOM's internal type for the green teleport fog. It appears where the object is
standing now, at its current height, like the original's fog at `oldx, oldy, oldz`
`[DOOM p_telept.c:111]`. The returned pointer is not needed and is ignored.

```c
  mo->x = t->x, mo->y = t->y, mo->sector = map_sector(t->x, t->y);
```

Three assignments joined by the comma operator, evaluated left to right
`[C11 6.5.17]`. The object jumps to the destination's position, and `map_sector`
(Chapter 9) finds the sector containing that point, so `mo->sector` stays correct.
Unlike the original's `P_TeleportMove` `[DOOM p_telept.c:103-104]`, kDOOM does not check
whether something is standing on the spot.

```c
  mo->z = mo->sector->floor, mo->angle = a, mo->momx = mo->momy = 0;
```

The object is put on the destination floor (the original: `thing->z = thing->floorz`
`[DOOM p_telept.c:106]`) and turned to face the destination's angle. `mo->momx = mo->momy
= 0` stops all sideways movement: the assignment groups right to left, so `momy`
becomes 0 and then `momx` becomes that 0 `[C11 6.5.16]`. The original also clears
`momz` `[DOOM p_telept.c:125]`; kDOOM leaves the vertical momentum alone.

```c
  mobj_spawn(T_TFOG, t->x + cosf(a) * 20, t->y + sinf(a) * 20, mo->z);
```

A second fog appears 20 units in front of the destination, in the direction the
object now faces, as in the original `[DOOM p_telept.c:113-115]`. `cosf` and `sinf` are
the `float` cosine and sine `[C11 7.12.4.5]`, `[C11 7.12.4.6]`. With `a` = 1.5708,
`cosf(a)` is about 0 and `sinf(a)` is 1, so the fog is at `(t->x, t->y + 20)`: 20 units
north.

```c
  sound_play("TELEPT", t->x, t->y);
}
```

`sound_play` (Chapter 25) plays the lump `DSTELEPT` from the destination. The original
plays the sound at both fogs `[DOOM p_telept.c:112]`, `[DOOM p_telept.c:118]`; kDOOM plays
it once. kDOOM also does not freeze the player for 18 ticks as the original does
`[DOOM p_telept.c:121-122]`. `}` ends the function. Line 964 is blank.

### `act_teleport` (lines 965-981)

```c
/**
 * @brief Teleport the activator to the destination in the sector with the
 *        line's tag
 *
```

The summary is two lines long; the second line is indented to line up with the text.
The **activator** is the object that triggered the line.

```c
 * @param l linedef
 * @param s unused
 * @param fast unused
 */
```

This is an `action_fn`, so it has the three standard parameters. `s` is unused because
a teleport is a "once per line" action: `run_action` calls it with `NULL` for the
sector (see below).

```c
static void act_teleport(line_t *l, sector_t *s, bool fast) {
  (void)s, (void)fast;
```

The function opens, and the unused parameters are cast to `void` to silence
compiler warnings `[C11 6.3.2.2]`, joined by the comma operator.

```c
  for (int i = 0; i < g_map.num_things; ++i)
```

Loop over every thing in the map as loaded from the THINGS lump (Chapter 8). The
original searches the live objects instead `[DOOM p_telept.c:79-92]`; destinations
never move, so the map's list gives the same positions.

```c
    if (activator && g_map.things[i].type == 14 &&
        map_sector(g_map.things[i].x, g_map.things[i].y)->tag == l->tag) {
```

Three conditions joined by `&&`, checked left to right and stopping at the first false
one `[C11 6.5.13]`:

- `activator` is not `NULL` (there is someone to move);
- the thing's type is 14, the teleport destination `[DOOM info.c:2174-2175]`;
- the sector that contains the thing has the line's tag. `map_sector(...)` returns a
  `sector_t *`, and `->tag` reads its tag.

The condition continues on a second line, indented to show it belongs to the `if`.
`{` opens the body.

```c
      teleport_to(activator, &g_map.things[i]);
      return;
    }
}
```

Teleport to the first destination found, then `return` at once `[C11 6.8.6.4]`, so only
one destination is used. `}` closes the `if` body, and the final `}` closes the
function. If no destination matches, the loop ends and nothing happens. Line 982 is
blank.

### `act_exit` (lines 983-993)

```c
/**
 * @brief Exit the level
 *
```

Summary of the action for specials 11 (switch) and 52 (walk).

```c
 * @param l unused
 * @param s unused
 * @param fast unused
 */
```

All three parameters are unused; the function still has them so it fits `action_fn`.

```c
static void act_exit(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)s, (void)fast;
```

Open the function and silence the three parameters.

```c
  game_exit(false);
}
```

`game_exit(false)` (Chapter 33) requests the normal exit, like `G_ExitLevel`
`[DOOM g_game.c:1002-1006]`. The level changes at the end of the current tick, in
`game_tick`. Line 994 is blank.

### `act_secret` (lines 995-1005)

```c
/**
 * @brief Take the secret exit
 *
```

Summary of the action for specials 51 (switch) and 124 (walk).

```c
 * @param l unused
 * @param s unused
 * @param fast unused
 */
```

The three unused parameters.

```c
static void act_secret(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)s, (void)fast;
```

Open and silence.

```c
  game_exit(true);
}
```

`true` asks for the secret exit, like `G_SecretExitLevel` `[DOOM g_game.c:1009-1018]`.
Line 1006 is blank.

### The `actions` table (lines 1007-1018)

```c
// Action handlers indexed by K_* kind.
static const action_fn actions[] = {
```

The `//` comment documents the file-scope array. `actions` is a read-only array of
`action_fn` function pointers. The empty brackets `[]` let the compiler count the
elements from the initializer `[C11 6.7.9]`.

```c
    act_door,      act_open,       act_close,    act_lift,
    act_lower,     act_lower_high, act_raise_ceil, act_raise_next,
    act_stairs,    act_crush,      act_light_on, act_light_off,
```

Each name of a function, used as a value, becomes a pointer to that function
`[C11 6.3.2.1]`. The order must match the `K_*` enum (lines 47-55, Chapter 20) exactly,
because `actions[e->kind]` uses the kind as the index. The enum starts at 0
(`K_DOOR`) and counts up by one `[C11 6.7.2.2]`, so these three rows are kinds 0-11:
`K_DOOR` 0 ... `K_LIGHT_OFF` 11.

```c
    act_donut,     act_raise_24,   act_raise_24c, act_raise_32c,
    act_raise_512, act_raise_short, act_raise_nextc, act_lower_c,
    act_ceil_high, act_ceil_floor, act_ceil_8,   act_raise_crush,
```

Kinds 12-23: `K_DONUT` 12 to `K_RAISE_CRUSH` 23. These are the floor and ceiling
actions of Chapter 22.

```c
    act_perpetual, act_plat_stop,  act_close30,  act_light_max,
    act_light_min, act_light_zero, act_blink,
```

Kinds 24-30: `K_PERPETUAL` 24, `K_PLAT_STOP` 25, `K_CLOSE30` 26, then the light actions
of Chapter 23, `K_LIGHT_MAX` 27 to `K_BLINK` 30.

```c
    act_crush_stop, act_teleport,  act_exit,     act_secret,
};
```

Kinds 31-34. In the enum, `K_ONCE` is 31 and `K_CRUSH_STOP = K_ONCE` gives the same
value a second name, so `K_CRUSH_STOP` is 31, `K_TELEPORT` 32, `K_EXIT` 33 and
`K_SECRET` 34. `K_ONCE` marks the start of the actions that run once per line instead
of once per tagged sector. The table has 35 entries, 0 to 34. The trailing comma is
allowed, and `};` ends the declaration. Line 1019 is blank.

### `swap_switch` (lines 1020-1032)

```c
/**
 * @brief Swap a switch texture to its other state
 *
```

The summary.

```c
 * @param t texture index to update in place
 * @return true if it was a switch texture
 */
```

`t` points to a texture index stored in a sidedef. "In place" means the function writes
the new index through the pointer.

```c
static bool swap_switch(int *t) {
  int other = gfx_switch(*t);
```

`*t` reads the texture index the pointer points to `[C11 6.5.3.2]`. `gfx_switch`
(Chapter 6) returns its partner, or -1 if the texture is not a switch or the slot is
empty (-1).

```c
  if (other < 0)
    return false;
```

Not a switch: report `false` and change nothing.

```c
  *t = other;
  return true;
}
```

Write the partner index into the sidedef slot and report `true`. Example: suppose the
middle texture of a sidedef is texture index 120, an `SW1` texture whose `SW2` partner
is index 121. After the call the sidedef's `mid` is 121, and the renderer draws the pressed picture
from the next frame. Line 1033 is blank.

### `add_button` (lines 1034-1045)

```c
/**
 * @brief Remember a repeatable switch so it pops back out
 *
```

The summary.

```c
 * @param tex sidedef texture slot
 */
```

`tex` is the address of the sidedef field that holds the switch texture (`top`, `mid`
or `bot`).

```c
static void add_button(int *tex) {
  for (int i = 0; i < MAX_BUTTONS; ++i)
```

Search the 16 slots of `buttons` (`MAX_BUTTONS` is 16, line 42, the same as the
original `MAXBUTTONS` `[DOOM p_spec.h:244]`).

```c
    if (!buttons[i].timer) {
      buttons[i] = (button_t){tex, TICRATE};
      return;
    }
}
```

A slot with `timer` 0 is free. `(button_t){tex, TICRATE}` is a **compound literal**: an
unnamed `button_t` value built on the spot `[C11 6.5.2.5]`. Its members are filled in
order, `tex` then `timer` = `TICRATE` = 35 ticks, the original's `BUTTONTIME`
`[DOOM p_spec.h:247]`. Assigning a struct copies all its members `[C11 6.5.16.1]`. Then
`return`. If all 16 slots are busy, the loop ends and the switch simply stays pressed;
the original stops the game with an error instead `[DOOM p_switch.c:189]`. Line 1046 is
blank.

### `press_switch` (lines 1047-1062)

```c
/**
 * @brief Flip a switch's texture and click
 *
```

The summary: change the picture and play the click.

```c
 * @param l switch linedef
 * @param e special definition
 */
```

`l` is the line that was used, `e` its row in `specials[]`.

```c
static void press_switch(line_t *l, const special_t *e) {
  side_t *sd = &g_map.sides[l->side[0]];
```

`l->side[0]` is the index of the line's front sidedef (Chapter 7). `sd` points to it.
Switches are always on the front side, the side the player faces when using the line.

```c
  int *t = swap_switch(&sd->top)   ? &sd->top
           : swap_switch(&sd->mid) ? &sd->mid
           : swap_switch(&sd->bot) ? &sd->bot
                                   : NULL;
```

A chain of conditional operators. `?:` groups right to left, so this reads
`A ? x : (B ? y : (C ? z : NULL))`. Only the operand that is chosen is evaluated
`[C11 6.5.15]`. So:

- `swap_switch(&sd->top)` runs first. If the top texture is a switch, it is flipped and
  `t` becomes `&sd->top`. The other two calls never run.
- Otherwise `swap_switch(&sd->mid)` runs, and so on.
- If none of the three is a switch, `t` is `NULL`.

The order top, middle, bottom is the order the original tests `[DOOM p_switch.c:226-259]`.
Only one texture is flipped.

```c
  sound_play(e->kind >= K_EXIT ? "SWTCHX" : "SWTCHN", l->v1->x, l->v1->y);
```

Exits (`K_EXIT` 33 and `K_SECRET` 34) play `DSSWTCHX`, the exit switch sound; every
other switch plays `DSSWTCHN`. The sound comes from the line's first vertex. The
original chooses `sfx_swtchx` when `line->special == 11` `[DOOM p_switch.c:218-222]`.
For the exit switch it is called with `useAgain` 0 `[DOOM p_switch.c:361]`, and line 212
sets `line->special = 0` before that test `[DOOM p_switch.c:211-212]`. kDOOM tests the
action kind, which `activate` does not clear, and covers the secret exit too.

```c
  if (t && e->repeat)
    add_button(t);
}
```

If a texture was flipped and the special is repeatable, remember the slot so
`buttons_tick` flips it back in 35 ticks. A once-only switch stays pressed for good.
Line 1063 is blank.

### `run_action` (lines 1064-1079)

```c
/**
 * @brief Run a special's action on its sectors
 *
```

The summary.

```c
 * @param l linedef
 * @param e special definition
 */
```

The line and its table row.

```c
static void run_action(line_t *l, const special_t *e) {
  if (e->kind >= K_ONCE)
    actions[e->kind](l, NULL, e->fast);
```

Kinds from `K_ONCE` (31) on act on the line, not on sectors: stop crushers, teleport,
exit, secret exit. `actions[e->kind]` picks the function pointer, and `(l, NULL,
e->fast)` calls it once `[C11 6.5.2.2]`. Example: special 52 has kind `K_EXIT` 33, so
`actions[33]`, `act_exit`, runs.

```c
  else if (e->trig == 'U' && l->back)
    actions[e->kind](l, l->back, e->fast);
```

`'U'` is a **character constant**, an `int` with the code of the letter U
`[C11 6.4.4.4]`. A manual (use) special acts on the sector on the back of the line: the
door behind the door face. `l->back` is `NULL` for a one-sided line, and then this
branch is skipped. This is what the original's `EV_VerticalDoor` does for manual doors
(called from `[DOOM p_switch.c:326-338]`).

```c
  else
    for (int i = 0; i < g_map.num_sectors && e->trig != 'U' && l->tag; ++i)
```

Every other special acts on the tagged sectors. The loop condition has three parts:
`i` in range, the trigger is not `'U'` (a manual special without a back sector does
nothing), and `l->tag` is not zero. A line with tag 0 therefore affects no sector.

```c
      if (g_map.sectors[i].tag == l->tag)
        actions[e->kind](l, &g_map.sectors[i], e->fast);
}
```

For each sector whose tag matches, call the action with that sector. This is the job of
`P_FindSectorFromLineTag` in the original `[DOOM p_spec.c:440-444]`. Example: a switch
with special 103 and tag 5 in a map with two tag-5 sectors calls `act_open` twice, once
per sector. Line 1080 is blank.

### `find_special` (lines 1081-1093)

```c
/**
 * @brief Find the definition of a special for a trigger type
 *
```

The summary.

```c
 * @param special linedef special
 * @param trig trigger type
 * @return definition or NULL
```

The number from the map, the trigger letter (`'U'`, `'S'`, `'W'` or `'G'`), and the
result: a pointer to the table row, or `NULL` if there is none.

```c
 */
static const special_t *find_special(int special, char trig) {
```

The comment closes. The function returns a pointer to a `const special_t`: the caller
may read the row but not change it.

```c
  for (size_t i = 0; i < sizeof(specials) / sizeof(specials[0]); ++i)
```

`sizeof(specials)` is the size of the whole array in bytes and `sizeof(specials[0])` the
size of one row `[C11 6.5.3.4]`. Dividing gives the number of rows, 138, computed by the
compiler. `size_t` is the unsigned type that `sizeof` yields `[C11 7.19]`, so `i` has
the same type and the comparison needs no conversion.

```c
    if (specials[i].special == special && specials[i].trig == trig)
      return &specials[i];
  return NULL;
}
```

The first row whose number and trigger both match is returned by address. If the loop
ends without a match, `NULL`. Example: `find_special(26, 'U')` returns the row
`{26, 'U', K_DOOR, 1, 0, 1}` (line 131): a repeatable blue key door.
`find_special(11, 'U')` returns `NULL`, because 11 is listed only as `'S'`. Line 1094 is
blank.

### `activate` (lines 1095-1111)

```c
/**
 * @brief Trigger a special if the player holds the needed key
 *
```

The summary.

```c
 * @param l linedef
 * @param e special definition (may be NULL)
 * @return true if it ran
```

`e` may be `NULL`, so callers can pass the result of `find_special` directly.

```c
 */
static bool activate(line_t *l, const special_t *e) {
```

The comment closes and the function opens.

```c
  if (!e || (e->key && !(g_player.keys & e->key)))
    return false;
```

Two reasons to refuse, joined by `||` `[C11 6.5.14]`:

- `!e`: no table row. Because `||` stops at the first true operand, `e->key` is never
  read through a null pointer.
- The row needs a key (`e->key` not 0) and the player does not have it.
  `g_player.keys` is a set of bits: 1 blue, 2 yellow, 4 red (Chapter 16). `&` is the
  bitwise AND `[C11 6.5.10]`. Example: a blue door has `key` 1. With `keys` = 6 (yellow
  and red), `6 & 1` = 0, `!0` = 1, so the door refuses. With `keys` = 7, `7 & 1` = 1 and
  the door opens.

The caller in `player.c` plays the `NOWAY` sound when `spec_use` returns `false`
(Chapter 17).

```c
  run_action(l, e);
  if (e->trig == 'S')
    press_switch(l, e);
```

Run the action, then, for switches only, flip the texture and click. kDOOM flips the
switch whether or not the action could start (for example when the tagged sector was
already moving). In the original many switch cases change the texture only if the
`EV_` function reports success, for example `if (EV_BuildStairs(line,build8))
P_ChangeSwitchTexture(line,0);` `[DOOM p_switch.c:347-351]`.

```c
  if (!e->repeat)
    l->special = 0;
  return true;
}
```

A once-only special is used up by setting the line's special to 0. Next time
`find_special(0, ...)` finds nothing and the line is dead. This is the
`line->special = 0` of the original's once-only cases, for example
`[DOOM p_spec.c:594]`. Return `true`: something ran.

### `buttons_tick` (lines 1221-1228)

Lines 1112-1220 belong to Chapter 23 (light effects, `dimmest`, `lights_tick` and
`floor_damage`).

```c
/**
 * @brief Pop pressed repeatable switches back out
 */
```

A summary-only Doxygen block: no parameters, no return value.

```c
static void buttons_tick(void) {
  for (int i = 0; i < MAX_BUTTONS; ++i)
```

`(void)` means no parameters `[C11 6.7.6.3]`. Visit all 16 button slots.

```c
    if (buttons[i].timer && --buttons[i].timer == 0)
      swap_switch(buttons[i].tex);
}
```

`buttons[i].timer &&` skips free slots, so a free slot's timer never goes below 0.
`--buttons[i].timer` subtracts one *before* its value is used `[C11 6.5.3.1]`. When it
reaches 0, `swap_switch` flips the texture back to the up picture, and the slot is free
again because its timer is 0. Example: a switch pressed during tick 100 gets `timer` 35. The
`spec_tick` of that same tick counts it to 34, the next ticks count 33, 32, ..., and
on tick 134, the 35th call, it reaches 0 and the switch pops out: one second later. The original also plays `sfx_swtchn`
when the button pops `[DOOM p_spec.c:1151]`; kDOOM's pop is silent.

### `allowed` (lines 1254-1267)

Lines 1229-1253 belong to Chapter 23 (`scroll_tick` and `timed_door`).

```c
/**
 * @brief Whether an object may trigger a special
 *
```

The summary.

```c
 * @param special linedef special
 * @param who player or monster
 * @return true for the player (except monster-only teleports) and for
```

The two parameters and the first line of the return description.

```c
 *         monsters on the specials they can use
 */
```

The return description continues, indented under its text, and the comment closes.

```c
static bool allowed(int special, const mobj_t *who) {
  bool ok = false;
```

`ok` will say whether `special` is in `monster_lines`.

```c
  for (size_t i = 0; i < sizeof(monster_lines) / sizeof(*monster_lines); ++i)
    ok |= monster_lines[i] == special;
```

The number of elements again, written with `*monster_lines` (the first element, same as
`monster_lines[0]`) `[C11 6.5.2.1]`: 9 here. `==` gives 1 for a match and 0 otherwise
`[C11 6.5.9]`, and `ok |= ...` ORs it in `[C11 6.5.16.2]`. Once one entry matches, `ok`
stays true.

```c
  return who == g_player.mo ? special != 125 && special != 126 : ok;
}
```

If `who` is the player's body, everything is allowed except the monster-only teleports
125 and 126. For any other object, the answer is `ok`. Example: a monster crossing a
special 97 line: `ok` is true, so it teleports. A monster crossing special 2 (W1 open
door): `ok` is false, nothing happens. Line 1268 is blank.

### `cross` (lines 1269-1281)

```c
/**
 * @brief Walk-over trigger of one crossed linedef
 *
```

The summary.

```c
 * @param l linedef
 * @param front true if the object started on the front side
 * @param who object crossing
 */
```

`front` matters for teleports only.

```c
static void cross(line_t *l, bool front, mobj_t *who) {
  const special_t *e = find_special(l->special, 'W');
```

Look up the walk-over row for this line's special.

```c
  activator = who;
```

Record who crossed, so `act_teleport` knows whom to move and `door` (Chapter 21) knows
whether the player started it.

```c
  if (e && allowed(l->special, who) && (e->kind != K_TELEPORT || front))
    activate(l, e);
}
```

Run the special if there is a walk row, this object may use it, and it is not a
teleport crossed from the back. The last part reads "not a teleport, or started in
front". This is the original's `if (side == 1) return 0;` `[DOOM p_telept.c:70-71]`: a
player who arrives on a teleport pad can walk off it again without being sent back.
Line 1282 is blank.

### `alive` (lines 1283-1295)

```c
/**
 * @brief Whether any monster of a type is still alive
 *
```

The summary.

```c
 * @param type DoomEd number
 * @return true if one is alive
 */
```

A **DoomEd number** is the editor number of a thing type, for example 3003 for the Baron
of Hell.

```c
static bool alive(int type) {
  for (int i = 0; i < MAX_MOBJS; ++i)
```

Visit every slot of the object pool `g_mobjs` (`MAX_MOBJS` is 2048, Chapter 11).

```c
    if (g_mobjs[i].info && g_mobjs[i].info->type == type &&
        g_mobjs[i].health > 0)
      return true;
  return false;
}
```

A slot is in use when `info` is not `NULL`. If an object in use has this type and
positive health, one is still alive. The condition continues onto the second line. The
monster that just died already has health 0 or less, because `mobj_damage` calls `kill`
only when health drops to 0 or below (Chapter 14), so it does not count. This is the
original's thinker scan `[DOOM p_enemy.c:1692-1705]`. Line 1296 is blank.

### `boss_action` (lines 1297-1306)

```c
/**
 * @brief Run a boss death action on its tagged sectors
 *
```

The summary.

```c
 * @param b boss rule
 */
```

`b` is one row of `bosses[]`.

```c
static void boss_action(const boss_t *b) {
  line_t l = {.tag = b->tag};
```

There is no real line to trigger, so the function builds one on the stack. `.tag =` is a
designated initializer for one member `[C11 6.7.9]`. Every member not named is
initialized like a static object, to 0 or `NULL` `[C11 6.7.9]` (paragraphs 10 and 21).
So `l.back` is `NULL`, `l.special` is 0, and `l.tag` is the rule's tag. The original
does the same with a local `line_t junk` and `junk.tag = 666` `[DOOM p_enemy.c:1613]`,
`[DOOM p_enemy.c:1732]`.

```c
  special_t e = {0, 'S', b->kind, false, true, 0};
```

A fake table row, initialized in member order: `special` 0, `trig` `'S'` (so
`run_action` uses the tag loop), `kind` from the rule, `repeat` false, `fast` true, `key`
0. Because `fast` is true, `act_lower` moves at 4 units per tick instead of 1, and
`act_open` opens a blazing door (the original's `blazeOpen` on E4M6
`[DOOM p_enemy.c:1742]`).

```c
  run_action(&l, &e);
}
```

Call `run_action` directly, not `activate`: there is no key to check, no switch to flip
and no line to clear. Line 1307 is blank.

### `spec_load` (lines 1308-1314)

The six public functions have their Doxygen comments in `spec.h` (Chapter 20), as the
code style requires for public functions, so here they start directly with the
definition.

```c
void spec_load(void) {
  memset(movers, 0, sizeof(movers));
  memset(buttons, 0, sizeof(buttons));
```

No `static`: these functions have external linkage and are called from other files
`[C11 6.2.2]`. `memset` fills memory with a byte value `[C11 7.24.6.1]`. Setting every
byte of `movers` and `buttons` to 0 is how kDOOM frees every slot: every button timer
becomes 0 and every mover's sector pointer is cleared. Nothing from the previous map
keeps moving.

```c
  minlight = realloc(minlight, sizeof(int) * (size_t)(g_map.num_sectors + 1));
```

`minlight` (line 123) holds one darkest-neighbour value per sector. `realloc` resizes a
block allocated earlier, or allocates a new one when its first argument is `NULL`
`[C11 7.22.3.5]`, which is the case for the first map. The size is one `int` per sector,
plus one, so the request is never 0 bytes even for a map with no sectors. The cast to
`size_t` makes the multiplication unsigned, matching `sizeof`. The result is not
checked for `NULL`; kDOOM assumes this small allocation succeeds.

```c
  for (int i = 0; i < g_map.num_sectors; ++i)
    minlight[i] = dimmest(&g_map.sectors[i]), timed_door(&g_map.sectors[i]);
}
```

For every sector: store its darkest neighbour (`dimmest`, Chapter 23) and start its
timed door if it has special 10 or 14 (`timed_door`, Chapter 23). The two calls are
joined by the comma operator. This is kDOOM's `P_SpawnSpecials`
`[DOOM p_spec.c:1239]`, which the original calls when a level is set up
`[DOOM p_setup.c:682]`. kDOOM's `load_map` in `game.c` calls it after spawning the things
(Chapter 33).

### `spec_tick` (lines 1316-1325)

Line 1315 is blank.

```c
void spec_tick(void) {
  for (int i = 0; i < MAX_MOVERS; ++i)
    if (movers[i].s)
      run_mover(&movers[i]);
```

Run every active mover (`s` not `NULL`) one tick: doors, lifts, floors, ceilings,
crushers and the timed doors (`run_mover`, Chapter 21).

```c
  buttons_tick();
  lights_tick();
  scroll_tick();
```

Pop switches back out (this chapter), run the light effects and scroll the special 48
walls (Chapter 23).

```c
  floor_damage();
  gfx_animate(g_tic);
}
```

Hurt the player on a damaging floor (Chapter 23) and advance the animated textures and
flats (`gfx_animate`, Chapter 6). `game_tick` calls `spec_tick` once per tick, after the
player and the monsters have moved (Chapter 33). In the original the same work is
split between the thinkers, `P_UpdateSpecials` `[DOOM p_spec.c:1083-1156]` called from
`P_Ticker` `[DOOM p_tick.c:153]`, and `P_PlayerInSpecialSector` `[DOOM p_user.c:275]`.

### `spec_use` (lines 1327-1332)

Line 1326 is blank.

```c
bool spec_use(line_t *l, mobj_t *who) {
  const special_t *e = find_special(l->special, 'U');
```

Pressing use on a line could mean a manual special or a switch. First look for a `'U'`
row.

```c
  activator = who;
```

Remember who used it.

```c
  return allowed(l->special, who) &&
         activate(l, e ? e : find_special(l->special, 'S'));
}
```

If `who` may trigger this special, activate the `'U'` row if there was one, otherwise
the `'S'` row (or `NULL`, which `activate` refuses). `&&` does not evaluate `activate`
at all when `allowed` is false `[C11 6.5.13]`. The result is `true` only if a special
ran. Example: the exit switch of E1M1 has special 11. `find_special(11, 'U')` is
`NULL`, so `find_special(11, 'S')` gives `{11, 'S', K_EXIT, 0, 0, 0}` (line 180). The
player is allowed, there is no key, `run_action` calls `act_exit`, `press_switch` flips
the texture and plays `SWTCHX`, and the special is cleared.

Callers: `use_lines` in `player.c` when the player presses use, but only if the player
is on the front side of the line (Chapter 19), like the original, which refuses the
back side of nearly every line `[DOOM p_switch.c:284-297]`; and `open_doors` in
`mobj.c`, when a monster bumps into a special 1 door (Chapter 15).

### `spec_move` (lines 1334-1341)

Line 1333 is blank.

```c
void spec_move(mobj_t *who, float ox, float oy) {
  float nx = who->x, ny = who->y;
```

`who` has just moved from `(ox, oy)` to its current position. `nx, ny` remember that new
position.

```c
  for (int i = 0; i < g_map.num_lines && who->x == nx && who->y == ny; ++i) {
```

Visit every line, but stop as soon as `who` is no longer at `(nx, ny)`. That happens
when a teleport moved it: the rest of the lines were crossed on the old path, not from
the new position, so they must not fire.

```c
    line_t *l = &g_map.lines[i];
    if (l->special && map_cross(ox, oy, nx - ox, ny - oy, l) >= 0)
```

Skip lines without a special. `map_cross` (Chapter 9) takes the start of the move and
its direction `(nx - ox, ny - oy)` and returns the fraction 0..1 along the move where it
crosses the line, or -1 if it does not cross. `>= 0` means "crossed". This replaces the
original's test of which side of the line the object was on before and after the move
`[DOOM p_map.c:507-511]`.

```c
      cross(l, map_front(l, ox, oy), who);
  }
}
```

Trigger the line. `map_front` (Chapter 9) says whether the *old* position was on the
front side, which `cross` uses for teleports. `}` ends the loop body and `}` the
function. Callers: player movement in `player.c` (Chapter 17) and monster steps in
`mobj.c` (Chapter 15).

### `spec_shoot` (lines 1343-1347)

Line 1342 is blank.

```c
void spec_shoot(line_t *l, mobj_t *who) {
  activator = who;
```

A hitscan shot hit line `l`. Record the shooter.

```c
  if (allowed(l->special, who))
    activate(l, find_special(l->special, 'G'));
}
```

If the shooter may trigger this special, activate the `'G'` row: 24, 46 or 47 (lines
151, 163 and 170). A monster may trigger only 46, because 46 is the only `'G'` special
in `monster_lines`, as in the original `[DOOM p_spec.c:966-978]`. Caller: `impact` in
`mobj.c`, when a hitscan hits a wall (Chapter 14).

### `spec_boss_death` (lines 1349-1354)

Line 1348 is blank.

```c
void spec_boss_death(int type) {
  for (size_t i = 0; i < sizeof(bosses) / sizeof(bosses[0]); ++i)
```

`type` is the DoomEd number of the monster that died. Loop over the 8 rows of
`bosses[]`.

```c
    if (bosses[i].type == type && !alive(type) &&
        (!bosses[i].map[0] || strcmp(bosses[i].map, g_mapname) == 0))
      boss_action(&bosses[i]);
}
```

Three conditions:

- the rule is for this monster type;
- no other monster of this type is alive;
- the rule's map is `""` (any map: its first character `map[0]` is the null character
  `'\0'`, so `!map[0]` is true), or it equals the current map name. `strcmp` returns 0
  when two strings are equal `[C11 7.24.4.2]`. `g_mapname` is the current map's name,
  for example `"E1M8"` (Chapter 33).

When all three hold, `boss_action` runs the rule. Unlike the original `[DOOM p_enemy.c:1682-1688]`, kDOOM does not check that the player
is alive. Caller: `kill` in `mobj.c`, for every monster that counts as a kill
(Chapter 14). Example: on E1M8 the second Baron dies. `type` is 3003. Row 0 matches the
type, `alive(3003)` is false, and `"E1M8"` equals `g_mapname`. `boss_action` builds a
line with tag 666 and runs `act_lower` with `fast` true on every tag-666 sector.

## How it fits

```
player.c  use_lines   -> spec_use(line, player)  -- U then S rows
mobj.c    open_doors  -> spec_use(line, monster) -- special 1 only
player.c / mobj.c move -> spec_move(mo, ox, oy)  -> cross -> W rows
mobj.c    impact      -> spec_shoot(wall, src)   -- G rows
mobj.c    kill        -> spec_boss_death(type)   -> boss_action -> run_action
game.c    load_map    -> spec_load()             -- once per map
game.c    game_tick   -> spec_tick()             -- every tick

spec_use / cross / spec_shoot
  -> allowed(special, who)
  -> find_special(special, trig)   -- row of specials[] (Chapter 20)
  -> activate(line, row)
       key check
       run_action -> actions[kind](line, sector, fast)   (Chapters 21-23)
       press_switch -> swap_switch -> gfx_switch (Chapter 6)
                    -> add_button -> buttons_tick (next second)
       line->special = 0 for once-only specials
```

- **Calls into:** the action functions of Chapters 21-23 through `actions[]`,
  `gfx_switch` and `gfx_animate` (Chapter 6), `map_sector`, `map_cross` and `map_front`
  (Chapter 9), `mobj_spawn` (Chapter 12), `sound_play` (Chapter 25) and `game_exit`
  (Chapter 33).
- **Called from:** `player.c` (Chapters 17 and 19), `mobj.c` (Chapters 14 and 15) and
  `game.c` (Chapter 33), through the six functions declared in `spec.h` (Chapter 20).

`spec.c` is now complete: every line of it is in Chapters 20 to 24.

## Checkpoint

Build and run the whole game from the project folder:

```sh
make
make run MAP="1 1"
```

(`mingw32-make` instead of `make` if that is how WinLibs names it on your machine,
Preamble 0.) `src/spec.c` compiles with no warnings under the Makefile's flags
`-std=c11 -O2 -Wall -Wextra -Wpedantic`.

Now play the shareware episode and watch the triggers work. The specials named below
were read from the LINEDEFS lumps of `wad/doom1.wad`:

- **E1M1**: manual doors (special 1) open with use; the exit switch (11) flips to its
  pressed picture, clicks with `SWTCHX` and ends the level. One special 88 lift lowers
  when you walk over its line and comes back up.
- **E1M2**: six SR lift switches (62) press in and pop back out after one second; a
  special 46 line opens a door when you shoot it; locked doors (28, red) refuse you and
  you hear `NOWAY` until you hold the key.
- **E1M3**: a secret exit switch (51) leads to E1M9.
- **E1M5**: ten WR teleport lines (97). Step on a pad and you arrive facing the
  destination's direction with green fog in front of you. Step off the destination pad
  backward over its lines and nothing happens, because you crossed from the back.
- **E1M8**: kill the Barons of Hell (the map places two). When the last one dies,
  `spec_boss_death` lowers the floor of the one sector tagged 666, whose floor and
  ceiling both start at height 208 (a solid block), and the way on opens. The level has no exit line; the special 11 floor ends it
  (Chapter 23).

For your own maps, `TUTORIAL.md` shows each trigger: section 6.6 (a door), 6.7 (a key
door), 6.8 (a lift), 6.9 (a switch), 6.10 (a teleporter), 6.13 (the exit) and section
11.1 (the full list of supported actions).

## Exercises

1. A line has special 103 (`{103, 'S', K_OPEN, 0, 0, 0}`) and tag 0. The player uses
   it. What does `run_action` do, and what happens to the switch texture?
2. Which index of `actions[]` holds `act_teleport`, and how do you know without
   counting the table?
3. A monster walks over a special 88 line, then over a special 2 line. What does
   `cross` do in each case?
4. The player presses an SR switch (special 62) twice, 10 ticks apart. Trace the switch
   texture and the button slots until both timers run out.
5. Why does `spec_move` stop looping when `who->x != nx`?
6. A teleport destination faces 180 degrees and stands at (512, 256). Where does the
   second fog appear?
7. Which `bosses[]` rule fires when the Icon of Sin (88) dies on a map called MAP30?
   What does it do?
8. What would change if `activate` called `press_switch` before `run_action`?

## Answers

1. `e->kind` is `K_OPEN` (1), less than `K_ONCE`; `e->trig` is `'S'`, so the `'U'`
   branch is skipped; the tag loop's condition includes `l->tag`, which is 0, so the
   loop body never runs. No door opens. `activate` still calls `press_switch` because
   `trig` is `'S'`: the texture flips and clicks. `repeat` is 0, so the special is
   cleared, and the switch stays pressed for good.
2. Index 32. The array is in the order of the `K_*` enum, and `K_TELEPORT` comes right
   after `K_ONCE` = `K_CRUSH_STOP` = 31, so it is 32 `[C11 6.7.2.2]`.
3. Special 88 is in `monster_lines`, so `allowed` is true; `find_special(88, 'W')` gives
   the WR lift row (line 154), and `activate` runs `act_lift` on the tagged sectors. The
   special is repeatable, so it stays. Special 2 is not in `monster_lines`, so `allowed`
   returns false and nothing happens.
4. Press 1 (tick T): `swap_switch` turns `SW1` into `SW2`; `add_button` takes slot A with
   timer 35. Press 2 (tick T+10): `swap_switch` turns `SW2` back into `SW1` (the
   pairing works both ways); slot B gets timer 35. About one second after press 1, slot
   A reaches 0 and flips `SW1` to `SW2`. Ten ticks later slot B reaches 0 and flips
   `SW2` to `SW1`. The switch ends up
   in the up position, but it showed the wrong picture between the two presses. The
   original avoids this by not starting a second button for a line that already has one
   `[DOOM p_switch.c:164-172]`.
5. A teleport moved `who`. The remaining lines were tested against the old path from
   `(ox, oy)` to `(nx, ny)`, which the object no longer follows, so triggering them would
   be wrong.
6. `a` = 180 * pi / 180 = pi. `cosf(pi)` = -1 and `sinf(pi)` is about 0, so the fog is
   at (512 - 20, 256 + 0) = (492, 256).
7. The last row, `{"", 88, K_EXIT, 0}`: its map is `""`, so it matches any map.
   `boss_action` builds a line with tag 0 and calls `run_action`; `K_EXIT` is at least
   `K_ONCE`, so `act_exit` runs once and the level ends.
8. Nothing visible: both happen in the same tick, before anything is drawn.
   `press_switch` reads only the sidedef textures and `e`, and no action function reads
   or changes either of them, so the order of the two calls does not change the result.

> **Next:** [Chapter 25 - Sound](chapter-25-sound.md)
