# Appendix 5 - Linedef Specials

> **Part of:** the appendices, after [Appendix 4 - Graphics Formats](appendix-04-graphics-formats.md)
>
> **Purpose:** list every linedef special kDOOM supports, with its number, trigger, what it does, the `K_` kind and the row of the `specials` table in `src/spec.c`, and where the original lives in id Software's source.

## What a linedef special is

A **linedef** is one wall line of a map (Appendix 3). Every linedef record has a
**special** field: a number that says "something happens when this line is used,
crossed or shot". A special of 0 means the line does nothing. The same record also
has a **tag**: a number that links the line to every **sector** (an area of floor and
ceiling) whose own tag field holds the same number. When a special runs, it usually
moves or changes the tagged sectors.

In id Software's Doom the specials are hard-coded in three `switch` statements:

- `P_CrossSpecialLine` for lines a thing walks over `[DOOM p_spec.c:492]`,
- `P_ShootSpecialLine` for lines hit by a shot `[DOOM p_spec.c:959]`,
- `P_UseSpecialLine` for lines the player presses use on `[DOOM p_switch.c:276]`.

kDOOM turns those switch statements into data: one table, `specials`, in
`src/spec.c` lines 130-201. Each row is a `special_t` record:

```c
typedef struct {
  int special; // Linedef special number.
  char trig;   // U use (back sector), S switch, W walk, G gun.
  int kind;    // K_* action.
  bool repeat; // Can be triggered again.
  bool fast;   // Blazing / turbo speed.
  int key;     // Key bits required (1 blue, 2 yellow, 4 red).
} special_t;
```

(`src/spec.c` lines 82-89.) The key bits are the same bits the player collects:
`int keys; // Key bits: 1 blue, 2 yellow, 4 red.` `[kDOOM src/player.h:73]`.

## The trigger letters

The second field of a row is a trigger letter. The usual Doom editor notation
(also used in `TUTORIAL.md` section 11.1) combines a letter and a repeat mark:

| kDOOM `trig` | Editor letter | Meaning | How kDOOM reaches it |
| --- | --- | --- | --- |
| `'U'` | D | "Door" use: the player presses use on the line and the sector **behind** the line (its back side) moves. The tag is ignored. | `spec_use` `[kDOOM src/spec.c:1327]` |
| `'S'` | S | Switch: the player presses use; every sector with the line's tag moves, and the wall texture flips to its other switch picture. | `spec_use` falls back to `'S'` when no `'U'` row exists `[kDOOM src/spec.c:1331]` |
| `'W'` | W | Walk over: a thing crosses the line. | `spec_move` -> `cross` `[kDOOM src/spec.c:1334]`, `[kDOOM src/spec.c:1276]` |
| `'G'` | G | Gun: a hitscan shot hits the line. | `spec_shoot` `[kDOOM src/spec.c:1343]` |

The repeat field gives the second editor letter: `repeat` 0 is **1** (once: the
special is cleared to 0 after it runs, `l->special = 0;` `[kDOOM src/spec.c:1109]`),
`repeat` 1 is **R** (repeatable). So a row `{1, 'U', K_DOOR, 1, 0, 0}` is a "DR"
special and `{2, 'W', K_OPEN, 0, 0, 0}` is a "W1" special.

### Which sectors a special moves

`run_action` decides `[kDOOM src/spec.c:1070]`:

```c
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
```

- Kinds from `K_ONCE` on (`K_CRUSH_STOP`, `K_TELEPORT`, `K_EXIT`, `K_SECRET`) run
  exactly once with no sector; `K_CRUSH_STOP = K_ONCE` in the enum
  `[kDOOM src/spec.c:53]`.
- `'U'` rows act on the back sector of the line.
- Every other row acts on every sector whose tag equals the line's tag. A line with
  tag 0 does nothing (the loop condition `l->tag` is false).

### Who may trigger a special

`allowed` `[kDOOM src/spec.c:1262]` lets the player trigger every special except 125
and 126 (monster-only teleports). A monster may trigger only the specials in
`monster_lines`:

```c
static const int monster_lines[] = {1, 4, 10, 39, 46, 88, 97, 125, 126};
```

(`[kDOOM src/spec.c:127]`.) A monster "uses" a special 1 door by bumping into it
(`open_doors`, `[kDOOM src/mobj.c:696]`). In the original, monsters may walk over
39, 97, 125, 126, 4, 10 and 88 `[DOOM p_spec.c:523]`-`[DOOM p_spec.c:529]`, may
use 1, 32, 33 and 34 `[DOOM p_switch.c:309]`-`[DOOM p_switch.c:312]`, and may shoot
46 `[DOOM p_spec.c:971]`.

### Keys

`activate` refuses a special whose key bits the player does not hold
`[kDOOM src/spec.c:1103]`:

```c
  if (!e || (e->key && !(g_player.keys & e->key)))
    return false;
```

When `spec_use` returns false for the player, `use_lines` plays the `NOWAY` grunt
`[kDOOM src/player.c:596]`.

## The action kinds

The `K_` names are an `enum` `[kDOOM src/spec.c:47]`. Each kind indexes the
`actions` array of function pointers `[kDOOM src/spec.c:1008]`. Heights are map
units, speeds are map units per tic, and a tic is 1/35 s (`#define TICRATE 35`
`[kDOOM src/game.h:41]`).

| Kind | Function | What it does in kDOOM | Speed (normal / fast) |
| --- | --- | --- | --- |
| `K_DOOR` | `act_door` `[kDOOM src/spec.c:426]` | Ceiling rises to 4 below the lowest neighbouring ceiling, waits 150 tics (about 4.3 s), closes. Using a closing door reopens it. | 2 / 8 |
| `K_OPEN` | `act_open` `[kDOOM src/spec.c:438]` | Same opening, then stays open. | 2 / 8 |
| `K_CLOSE` | `act_close` `[kDOOM src/spec.c:450]` | Ceiling lowers to the floor and stays. | 2 / 8 |
| `K_LIFT` | `act_lift` `[kDOOM src/spec.c:464]` | Floor lowers to the lowest neighbouring floor, waits 105 tics (3 s), rises back. | 4 / 8 |
| `K_LOWER` | `act_lower` `[kDOOM src/spec.c:479]` | Floor lowers to the lowest neighbouring floor. | 1 / 4 |
| `K_LOWER_HIGH` | `act_lower_high` `[kDOOM src/spec.c:492]` | Floor lowers to the highest neighbouring floor (fast: 8 above it). | 1 / 4 |
| `K_RAISE_CEIL` | `act_raise_ceil` `[kDOOM src/spec.c:506]` | Floor rises to the lowest neighbouring ceiling (never above its own ceiling). | 1 |
| `K_RAISE_NEXT` | `act_raise_next` `[kDOOM src/spec.c:519]` | Floor rises to the next higher neighbouring floor. | 1 / 4 |
| `K_STAIRS` | `act_stairs` `[kDOOM src/spec.c:547]` | Builds a staircase: each step 8 units (fast: 16) above the previous. The next step is the back sector of a line whose front is the current step and which has the same floor flat (`next_stair`, `[kDOOM src/spec.c:530]`). | 0.25 / 4 |
| `K_CRUSH` | `act_crush` `[kDOOM src/spec.c:563]` | Ceiling moves down to 8 above the floor and back up, forever, hurting what is caught (10 damage every 4 tics, `squashing` `[kDOOM src/spec.c:376]`). | 1 / 2 |
| `K_LIGHT_ON` | `act_light_on` `[kDOOM src/spec.c:577]` | Light level 255. | - |
| `K_LIGHT_OFF` | `act_light_off` `[kDOOM src/spec.c:589]` | Light level 35. | - |
| `K_DONUT` | `act_donut` `[kDOOM src/spec.c:691]` | The tagged pillar lowers and the ring around it rises, both to the floor beyond the ring; the ring takes that floor's flat. | 0.5 |
| `K_RAISE_24` | `act_raise_24` `[kDOOM src/spec.c:708]` | Floor rises 24. | 1 |
| `K_RAISE_24C` | `act_raise_24c` `[kDOOM src/spec.c:720]` | Floor rises 24, takes the floor flat of the line's front sector, clears the sector effect. | 1 |
| `K_RAISE_32C` | `act_raise_32c` `[kDOOM src/spec.c:732]` | Same, by 32. | 1 |
| `K_RAISE_512` | `act_raise_512` `[kDOOM src/spec.c:744]` | Floor rises 512. | 1 |
| `K_RAISE_SHORT` | `act_raise_short` `[kDOOM src/spec.c:756]` | Floor rises by the height of the shortest lower texture on the sector's two-sided lines. | 1 |
| `K_RAISE_NEXTC` | `act_raise_nextc` `[kDOOM src/spec.c:769]` | Floor rises to the next higher floor, takes the line's front floor flat, clears the effect. | 0.5 |
| `K_LOWER_C` | `act_lower_c` `[kDOOM src/spec.c:783]` | Floor lowers to the lowest neighbouring floor and takes that neighbour's flat and effect. | 1 |
| `K_CEIL_HIGH` | `act_ceil_high` `[kDOOM src/spec.c:798]` | Ceiling rises to the highest neighbouring ceiling. | 1 |
| `K_CEIL_FLOOR` | `act_ceil_floor` `[kDOOM src/spec.c:810]` | Ceiling lowers to the floor. | 1 |
| `K_CEIL_8` | `act_ceil_8` `[kDOOM src/spec.c:822]` | Ceiling lowers to 8 above the floor, crushing. | 1 |
| `K_RAISE_CRUSH` | `act_raise_crush` `[kDOOM src/spec.c:836]` | Floor rises to 8 below the ceiling, crushing. | 1 |
| `K_PERPETUAL` | `act_perpetual` `[kDOOM src/spec.c:851]` | Floor moves between the lowest and highest neighbouring floors forever, waiting 105 tics at each end. | 1 |
| `K_PLAT_STOP` | `act_plat_stop` `[kDOOM src/spec.c:867]` | Stops a perpetual lift where it is. | - |
| `K_CLOSE30` | `act_close30` `[kDOOM src/spec.c:881]` | Door closes, waits 30 s (`30 * TICRATE` tics), opens. | 2 |
| `K_LIGHT_MAX` | `act_light_max` `[kDOOM src/spec.c:895]` | Light to the brightest neighbouring level. | - |
| `K_LIGHT_MIN` | `act_light_min` `[kDOOM src/spec.c:907]` | Light to the darkest neighbouring level. | - |
| `K_LIGHT_ZERO` | `act_light_zero` `[kDOOM src/spec.c:919]` | Light to 0. | - |
| `K_BLINK` | `act_blink` `[kDOOM src/spec.c:931]` | Sets the sector effect to 3, which `lights_tick` runs as a slow strobe. | - |
| `K_CRUSH_STOP` | `act_crush_stop` `[kDOOM src/spec.c:943]` | Stops every crusher whose sector has the line's tag. | - |
| `K_TELEPORT` | `act_teleport` `[kDOOM src/spec.c:973]` | Moves the activator to the teleport destination (thing type 14) in a sector with the line's tag; only when crossed from the front side (`cross`, `[kDOOM src/spec.c:1279]`). | - |
| `K_EXIT` | `act_exit` `[kDOOM src/spec.c:990]` | Ends the level (`game_exit(false)`). | - |
| `K_SECRET` | `act_secret` `[kDOOM src/spec.c:1002]` | Takes the secret exit (`game_exit(true)`). | - |

For comparison, the original constants: door speed `VDOORSPEED` is `FRACUNIT*2`
(2 units per tic) and its wait `VDOORWAIT` is 150 `[DOOM p_spec.h:364]`,
`[DOOM p_spec.h:365]`; blazing doors use `VDOORSPEED * 4` `[DOOM p_doors.c:300]`;
lifts wait `35*PLATWAIT` with `PLATWAIT` 3 `[DOOM p_plats.c:215]`,
`[DOOM p_spec.h:304]` and move at `PLATSPEED * 4` `[DOOM p_plats.c:208]`; stairs
use `FLOORSPEED/4` and 8 units per step, turbo stairs `FLOORSPEED*4` and 16
`[DOOM p_floor.c:494]`-`[DOOM p_floor.c:499]`.

## Every special, by number

Columns:

- **#** - the special number stored in the linedef.
- **Type** - editor notation: trigger letter (D, S, W, G) and 1 (once) or R (repeat).
- **kDOOM row** - the row exactly as written in `src/spec.c`, with its line.
- **Kind** - the `K_` action (see the table above).
- **Fast** - the row's `fast` field.
- **Key** - the key the row requires.
- **Original** - the `case` in id Software's source that implements the same number.

| # | Type | kDOOM row | Kind | Fast | Key | What kDOOM does | Original |
| ---: | --- | --- | --- | --- | --- | --- | --- |
| 1 | DR | `{1, 'U', K_DOOR, 1, 0, 0}` [kDOOM src/spec.c:131] | `K_DOOR` | - | - | Door opens, waits 150 tics, closes | [DOOM p_switch.c:326] |
| 2 | W1 | `{2, 'W', K_OPEN, 0, 0, 0}` [kDOOM src/spec.c:147] | `K_OPEN` | - | - | Door opens and stays open | [DOOM p_spec.c:543] |
| 3 | W1 | `{3, 'W', K_CLOSE, 0, 0, 0}` [kDOOM src/spec.c:149] | `K_CLOSE` | - | - | Door closes and stays closed | [DOOM p_spec.c:549] |
| 4 | W1 | `{4, 'W', K_DOOR, 0, 0, 0}` [kDOOM src/spec.c:145] | `K_DOOR` | - | - | Door opens, waits 150 tics, closes | [DOOM p_spec.c:555] |
| 5 | W1 | `{5, 'W', K_RAISE_CEIL, 0, 0, 0}` [kDOOM src/spec.c:162] | `K_RAISE_CEIL` | - | - | Floor rises to lowest neighbour ceiling | [DOOM p_spec.c:561] |
| 6 | W1 | `{6, 'W', K_CRUSH, 0, 1, 0}` [kDOOM src/spec.c:172] | `K_CRUSH` | yes | - | Crusher starts (cycles forever) | [DOOM p_spec.c:567] |
| 7 | S1 | `{7, 'S', K_STAIRS, 0, 0, 0}` [kDOOM src/spec.c:170] | `K_STAIRS` | - | - | Build stairs | [DOOM p_switch.c:347] |
| 8 | W1 | `{8, 'W', K_STAIRS, 0, 0, 0}` [kDOOM src/spec.c:171] | `K_STAIRS` | - | - | Build stairs | [DOOM p_spec.c:573] |
| 9 | S1 | `{9, 'S', K_DONUT, 0, 0, 0}` [kDOOM src/spec.c:183] | `K_DONUT` | - | - | Donut | [DOOM p_switch.c:353] |
| 10 | W1 | `{10, 'W', K_LIFT, 0, 0, 0}` [kDOOM src/spec.c:153] | `K_LIFT` | - | - | Lift lowers, waits 105 tics, rises | [DOOM p_spec.c:579] |
| 11 | S1 | `{11, 'S', K_EXIT, 0, 0, 0}` [kDOOM src/spec.c:180] | `K_EXIT` | - | - | Exit level | [DOOM p_switch.c:359] |
| 12 | W1 | `{12, 'W', K_LIGHT_MAX, 0, 0, 0}` [kDOOM src/spec.c:177] | `K_LIGHT_MAX` | - | - | Light to brightest neighbour | [DOOM p_spec.c:585] |
| 13 | W1 | `{13, 'W', K_LIGHT_ON, 0, 0, 0}` [kDOOM src/spec.c:176] | `K_LIGHT_ON` | - | - | Light to 255 | [DOOM p_spec.c:591] |
| 14 | S1 | `{14, 'S', K_RAISE_32C, 0, 0, 0}` [kDOOM src/spec.c:183] | `K_RAISE_32C` | - | - | Floor rises 32, takes the line's flat | [DOOM p_switch.c:365] |
| 15 | S1 | `{15, 'S', K_RAISE_24C, 0, 0, 0}` [kDOOM src/spec.c:184] | `K_RAISE_24C` | - | - | Floor rises 24, takes the line's flat | [DOOM p_switch.c:371] |
| 16 | W1 | `{16, 'W', K_CLOSE30, 0, 0, 0}` [kDOOM src/spec.c:196] | `K_CLOSE30` | - | - | Door closes, opens again after 30 s | [DOOM p_spec.c:597] |
| 17 | W1 | `{17, 'W', K_BLINK, 0, 0, 0}` [kDOOM src/spec.c:198] | `K_BLINK` | - | - | Light starts blinking (effect 3) | [DOOM p_spec.c:603] |
| 18 | S1 | `{18, 'S', K_RAISE_NEXT, 0, 0, 0}` [kDOOM src/spec.c:164] | `K_RAISE_NEXT` | - | - | Floor rises to next higher floor | [DOOM p_switch.c:377] |
| 19 | W1 | `{19, 'W', K_LOWER_HIGH, 0, 0, 0}` [kDOOM src/spec.c:158] | `K_LOWER_HIGH` | - | - | Floor lowers to highest neighbour floor | [DOOM p_spec.c:609] |
| 20 | S1 | `{20, 'S', K_RAISE_NEXTC, 0, 0, 0}` [kDOOM src/spec.c:165] | `K_RAISE_NEXTC` | - | - | Floor rises to next higher floor, takes the line's flat | [DOOM p_switch.c:383] |
| 21 | S1 | `{21, 'S', K_LIFT, 0, 0, 0}` [kDOOM src/spec.c:151] | `K_LIFT` | - | - | Lift lowers, waits 105 tics, rises | [DOOM p_switch.c:389] |
| 22 | W1 | `{22, 'W', K_RAISE_NEXTC, 0, 0, 0}` [kDOOM src/spec.c:166] | `K_RAISE_NEXTC` | - | - | Floor rises to next higher floor, takes the line's flat | [DOOM p_spec.c:615] |
| 23 | S1 | `{23, 'S', K_LOWER, 0, 0, 0}` [kDOOM src/spec.c:155] | `K_LOWER` | - | - | Floor lowers to lowest neighbour floor | [DOOM p_switch.c:395] |
| 24 | G1 | `{24, 'G', K_RAISE_CEIL, 0, 0, 0}` [kDOOM src/spec.c:163] | `K_RAISE_CEIL` | - | - | Floor rises to lowest neighbour ceiling | [DOOM p_spec.c:982] |
| 25 | W1 | `{25, 'W', K_CRUSH, 0, 0, 0}` [kDOOM src/spec.c:173] | `K_CRUSH` | - | - | Crusher starts (cycles forever) | [DOOM p_spec.c:621] |
| 26 | DR | `{26, 'U', K_DOOR, 1, 0, 1}` [kDOOM src/spec.c:131] | `K_DOOR` | - | blue | Door opens, waits 150 tics, closes | [DOOM p_switch.c:327] |
| 27 | DR | `{27, 'U', K_DOOR, 1, 0, 2}` [kDOOM src/spec.c:132] | `K_DOOR` | - | yellow | Door opens, waits 150 tics, closes | [DOOM p_switch.c:328] |
| 28 | DR | `{28, 'U', K_DOOR, 1, 0, 4}` [kDOOM src/spec.c:132] | `K_DOOR` | - | red | Door opens, waits 150 tics, closes | [DOOM p_switch.c:329] |
| 29 | S1 | `{29, 'S', K_DOOR, 0, 0, 0}` [kDOOM src/spec.c:136] | `K_DOOR` | - | - | Door opens, waits 150 tics, closes | [DOOM p_switch.c:401] |
| 30 | W1 | `{30, 'W', K_RAISE_SHORT, 0, 0, 0}` [kDOOM src/spec.c:188] | `K_RAISE_SHORT` | - | - | Floor rises by shortest lower texture | [DOOM p_spec.c:627] |
| 31 | D1 | `{31, 'U', K_OPEN, 0, 0, 0}` [kDOOM src/spec.c:133] | `K_OPEN` | - | - | Door opens and stays open | [DOOM p_switch.c:331] |
| 32 | D1 | `{32, 'U', K_OPEN, 0, 0, 1}` [kDOOM src/spec.c:134] | `K_OPEN` | - | blue | Door opens and stays open | [DOOM p_switch.c:332] |
| 33 | D1 | `{33, 'U', K_OPEN, 0, 0, 4}` [kDOOM src/spec.c:134] | `K_OPEN` | - | red | Door opens and stays open | [DOOM p_switch.c:333] |
| 34 | D1 | `{34, 'U', K_OPEN, 0, 0, 2}` [kDOOM src/spec.c:135] | `K_OPEN` | - | yellow | Door opens and stays open | [DOOM p_switch.c:334] |
| 35 | W1 | `{35, 'W', K_LIGHT_OFF, 0, 0, 0}` [kDOOM src/spec.c:178] | `K_LIGHT_OFF` | - | - | Light to 35 | [DOOM p_spec.c:634] |
| 36 | W1 | `{36, 'W', K_LOWER_HIGH, 0, 1, 0}` [kDOOM src/spec.c:160] | `K_LOWER_HIGH` | yes | - | Floor lowers to highest neighbour floor | [DOOM p_spec.c:640] |
| 37 | W1 | `{37, 'W', K_LOWER_C, 0, 0, 0}` [kDOOM src/spec.c:189] | `K_LOWER_C` | - | - | Floor lowers to lowest, takes that flat and effect | [DOOM p_spec.c:646] |
| 38 | W1 | `{38, 'W', K_LOWER, 0, 0, 0}` [kDOOM src/spec.c:156] | `K_LOWER` | - | - | Floor lowers to lowest neighbour floor | [DOOM p_spec.c:652] |
| 39 | W1 | `{39, 'W', K_TELEPORT, 0, 0, 0}` [kDOOM src/spec.c:179] | `K_TELEPORT` | - | - | Teleport | [DOOM p_spec.c:658] |
| 40 | W1 | `{40, 'W', K_CEIL_HIGH, 0, 0, 0}` [kDOOM src/spec.c:190] | `K_CEIL_HIGH` | - | - | Ceiling rises to highest neighbour ceiling | [DOOM p_spec.c:664] |
| 41 | S1 | `{41, 'S', K_CEIL_FLOOR, 0, 0, 0}` [kDOOM src/spec.c:190] | `K_CEIL_FLOOR` | - | - | Ceiling lowers to floor | [DOOM p_switch.c:407] |
| 42 | SR | `{42, 'S', K_CLOSE, 1, 0, 0}` [kDOOM src/spec.c:140] | `K_CLOSE` | - | - | Door closes and stays closed | [DOOM p_switch.c:514] |
| 43 | SR | `{43, 'S', K_CEIL_FLOOR, 1, 0, 0}` [kDOOM src/spec.c:191] | `K_CEIL_FLOOR` | - | - | Ceiling lowers to floor | [DOOM p_switch.c:520] |
| 44 | W1 | `{44, 'W', K_CEIL_8, 0, 0, 0}` [kDOOM src/spec.c:191] | `K_CEIL_8` | - | - | Ceiling lowers to floor + 8, crushing | [DOOM p_spec.c:671] |
| 45 | SR | `{45, 'S', K_LOWER_HIGH, 1, 0, 0}` [kDOOM src/spec.c:158] | `K_LOWER_HIGH` | - | - | Floor lowers to highest neighbour floor | [DOOM p_switch.c:526] |
| 46 | GR | `{46, 'G', K_OPEN, 1, 0, 0}` [kDOOM src/spec.c:151] | `K_OPEN` | - | - | Door opens and stays open | [DOOM p_spec.c:988] |
| 47 | G1 | `{47, 'G', K_RAISE_NEXTC, 0, 0, 0}` [kDOOM src/spec.c:170] | `K_RAISE_NEXTC` | - | - | Floor rises to next higher floor, takes the line's flat | [DOOM p_spec.c:994] |
| 49 | S1 | `{49, 'S', K_CRUSH, 0, 0, 0}` [kDOOM src/spec.c:175] | `K_CRUSH` | - | - | Crusher starts (cycles forever) | [DOOM p_switch.c:419] |
| 50 | S1 | `{50, 'S', K_CLOSE, 0, 0, 0}` [kDOOM src/spec.c:140] | `K_CLOSE` | - | - | Door closes and stays closed | [DOOM p_switch.c:425] |
| 51 | S1 | `{51, 'S', K_SECRET, 0, 0, 0}` [kDOOM src/spec.c:181] | `K_SECRET` | - | - | Secret exit | [DOOM p_switch.c:431] |
| 52 | W1 | `{52, 'W', K_EXIT, 0, 0, 0}` [kDOOM src/spec.c:181] | `K_EXIT` | - | - | Exit level | [DOOM p_spec.c:677] |
| 53 | W1 | `{53, 'W', K_PERPETUAL, 0, 0, 0}` [kDOOM src/spec.c:194] | `K_PERPETUAL` | - | - | Perpetual lift starts | [DOOM p_spec.c:682] |
| 54 | W1 | `{54, 'W', K_PLAT_STOP, 0, 0, 0}` [kDOOM src/spec.c:195] | `K_PLAT_STOP` | - | - | Perpetual lift stops | [DOOM p_spec.c:688] |
| 55 | S1 | `{55, 'S', K_RAISE_CRUSH, 0, 0, 0}` [kDOOM src/spec.c:192] | `K_RAISE_CRUSH` | - | - | Floor rises to ceiling - 8, crushing | [DOOM p_switch.c:437] |
| 56 | W1 | `{56, 'W', K_RAISE_CRUSH, 0, 0, 0}` [kDOOM src/spec.c:193] | `K_RAISE_CRUSH` | - | - | Floor rises to ceiling - 8, crushing | [DOOM p_spec.c:694] |
| 57 | W1 | `{57, 'W', K_CRUSH_STOP, 0, 0, 0}` [kDOOM src/spec.c:175] | `K_CRUSH_STOP` | - | - | Crushers with the tag stop | [DOOM p_spec.c:700] |
| 58 | W1 | `{58, 'W', K_RAISE_24, 0, 0, 0}` [kDOOM src/spec.c:185] | `K_RAISE_24` | - | - | Floor rises 24 | [DOOM p_spec.c:706] |
| 59 | W1 | `{59, 'W', K_RAISE_24C, 0, 0, 0}` [kDOOM src/spec.c:186] | `K_RAISE_24C` | - | - | Floor rises 24, takes the line's flat | [DOOM p_spec.c:712] |
| 60 | SR | `{60, 'S', K_LOWER, 1, 0, 0}` [kDOOM src/spec.c:156] | `K_LOWER` | - | - | Floor lowers to lowest neighbour floor | [DOOM p_switch.c:532] |
| 61 | SR | `{61, 'S', K_OPEN, 1, 0, 0}` [kDOOM src/spec.c:138] | `K_OPEN` | - | - | Door opens and stays open | [DOOM p_switch.c:538] |
| 62 | SR | `{62, 'S', K_LIFT, 1, 0, 0}` [kDOOM src/spec.c:152] | `K_LIFT` | - | - | Lift lowers, waits 105 tics, rises | [DOOM p_switch.c:544] |
| 63 | SR | `{63, 'S', K_DOOR, 1, 0, 0}` [kDOOM src/spec.c:136] | `K_DOOR` | - | - | Door opens, waits 150 tics, closes | [DOOM p_switch.c:550] |
| 64 | SR | `{64, 'S', K_RAISE_CEIL, 1, 0, 0}` [kDOOM src/spec.c:162] | `K_RAISE_CEIL` | - | - | Floor rises to lowest neighbour ceiling | [DOOM p_switch.c:556] |
| 65 | SR | `{65, 'S', K_RAISE_CRUSH, 1, 0, 0}` [kDOOM src/spec.c:193] | `K_RAISE_CRUSH` | - | - | Floor rises to ceiling - 8, crushing | [DOOM p_switch.c:574] |
| 66 | SR | `{66, 'S', K_RAISE_24C, 1, 0, 0}` [kDOOM src/spec.c:184] | `K_RAISE_24C` | - | - | Floor rises 24, takes the line's flat | [DOOM p_switch.c:562] |
| 67 | SR | `{67, 'S', K_RAISE_32C, 1, 0, 0}` [kDOOM src/spec.c:185] | `K_RAISE_32C` | - | - | Floor rises 32, takes the line's flat | [DOOM p_switch.c:568] |
| 68 | SR | `{68, 'S', K_RAISE_NEXTC, 1, 0, 0}` [kDOOM src/spec.c:165] | `K_RAISE_NEXTC` | - | - | Floor rises to next higher floor, takes the line's flat | [DOOM p_switch.c:580] |
| 69 | SR | `{69, 'S', K_RAISE_NEXT, 1, 0, 0}` [kDOOM src/spec.c:164] | `K_RAISE_NEXT` | - | - | Floor rises to next higher floor | [DOOM p_switch.c:586] |
| 70 | SR | `{70, 'S', K_LOWER_HIGH, 1, 1, 0}` [kDOOM src/spec.c:160] | `K_LOWER_HIGH` | yes | - | Floor lowers to highest neighbour floor | [DOOM p_switch.c:592] |
| 71 | S1 | `{71, 'S', K_LOWER_HIGH, 0, 1, 0}` [kDOOM src/spec.c:159] | `K_LOWER_HIGH` | yes | - | Floor lowers to highest neighbour floor | [DOOM p_switch.c:413] |
| 72 | WR | `{72, 'W', K_CEIL_8, 1, 0, 0}` [kDOOM src/spec.c:192] | `K_CEIL_8` | - | - | Ceiling lowers to floor + 8, crushing | [DOOM p_spec.c:787] |
| 73 | WR | `{73, 'W', K_CRUSH, 1, 0, 0}` [kDOOM src/spec.c:173] | `K_CRUSH` | - | - | Crusher starts (cycles forever) | [DOOM p_spec.c:792] |
| 74 | WR | `{74, 'W', K_CRUSH_STOP, 1, 0, 0}` [kDOOM src/spec.c:176] | `K_CRUSH_STOP` | - | - | Crushers with the tag stop | [DOOM p_spec.c:797] |
| 75 | WR | `{75, 'W', K_CLOSE, 1, 0, 0}` [kDOOM src/spec.c:149] | `K_CLOSE` | - | - | Door closes and stays closed | [DOOM p_spec.c:802] |
| 76 | WR | `{76, 'W', K_CLOSE30, 1, 0, 0}` [kDOOM src/spec.c:197] | `K_CLOSE30` | - | - | Door closes, opens again after 30 s | [DOOM p_spec.c:807] |
| 77 | WR | `{77, 'W', K_CRUSH, 1, 1, 0}` [kDOOM src/spec.c:174] | `K_CRUSH` | yes | - | Crusher starts (cycles forever) | [DOOM p_spec.c:812] |
| 79 | WR | `{79, 'W', K_LIGHT_OFF, 1, 0, 0}` [kDOOM src/spec.c:179] | `K_LIGHT_OFF` | - | - | Light to 35 | [DOOM p_spec.c:817] |
| 80 | WR | `{80, 'W', K_LIGHT_MAX, 1, 0, 0}` [kDOOM src/spec.c:178] | `K_LIGHT_MAX` | - | - | Light to brightest neighbour | [DOOM p_spec.c:822] |
| 81 | WR | `{81, 'W', K_LIGHT_ON, 1, 0, 0}` [kDOOM src/spec.c:177] | `K_LIGHT_ON` | - | - | Light to 255 | [DOOM p_spec.c:827] |
| 82 | WR | `{82, 'W', K_LOWER, 1, 0, 0}` [kDOOM src/spec.c:157] | `K_LOWER` | - | - | Floor lowers to lowest neighbour floor | [DOOM p_spec.c:832] |
| 83 | WR | `{83, 'W', K_LOWER_HIGH, 1, 0, 0}` [kDOOM src/spec.c:159] | `K_LOWER_HIGH` | - | - | Floor lowers to highest neighbour floor | [DOOM p_spec.c:837] |
| 84 | WR | `{84, 'W', K_LOWER_C, 1, 0, 0}` [kDOOM src/spec.c:189] | `K_LOWER_C` | - | - | Floor lowers to lowest, takes that flat and effect | [DOOM p_spec.c:842] |
| 86 | WR | `{86, 'W', K_OPEN, 1, 0, 0}` [kDOOM src/spec.c:147] | `K_OPEN` | - | - | Door opens and stays open | [DOOM p_spec.c:847] |
| 87 | WR | `{87, 'W', K_PERPETUAL, 1, 0, 0}` [kDOOM src/spec.c:195] | `K_PERPETUAL` | - | - | Perpetual lift starts | [DOOM p_spec.c:852] |
| 88 | WR | `{88, 'W', K_LIFT, 1, 0, 0}` [kDOOM src/spec.c:154] | `K_LIFT` | - | - | Lift lowers, waits 105 tics, rises | [DOOM p_spec.c:857] |
| 89 | WR | `{89, 'W', K_PLAT_STOP, 1, 0, 0}` [kDOOM src/spec.c:196] | `K_PLAT_STOP` | - | - | Perpetual lift stops | [DOOM p_spec.c:862] |
| 90 | WR | `{90, 'W', K_DOOR, 1, 0, 0}` [kDOOM src/spec.c:145] | `K_DOOR` | - | - | Door opens, waits 150 tics, closes | [DOOM p_spec.c:867] |
| 91 | WR | `{91, 'W', K_RAISE_CEIL, 1, 0, 0}` [kDOOM src/spec.c:163] | `K_RAISE_CEIL` | - | - | Floor rises to lowest neighbour ceiling | [DOOM p_spec.c:872] |
| 92 | WR | `{92, 'W', K_RAISE_24, 1, 0, 0}` [kDOOM src/spec.c:186] | `K_RAISE_24` | - | - | Floor rises 24 | [DOOM p_spec.c:877] |
| 93 | WR | `{93, 'W', K_RAISE_24C, 1, 0, 0}` [kDOOM src/spec.c:187] | `K_RAISE_24C` | - | - | Floor rises 24, takes the line's flat | [DOOM p_spec.c:882] |
| 94 | WR | `{94, 'W', K_RAISE_CRUSH, 1, 0, 0}` [kDOOM src/spec.c:194] | `K_RAISE_CRUSH` | - | - | Floor rises to ceiling - 8, crushing | [DOOM p_spec.c:887] |
| 95 | WR | `{95, 'W', K_RAISE_NEXTC, 1, 0, 0}` [kDOOM src/spec.c:166] | `K_RAISE_NEXTC` | - | - | Floor rises to next higher floor, takes the line's flat | [DOOM p_spec.c:892] |
| 96 | WR | `{96, 'W', K_RAISE_SHORT, 1, 0, 0}` [kDOOM src/spec.c:188] | `K_RAISE_SHORT` | - | - | Floor rises by shortest lower texture | [DOOM p_spec.c:898] |
| 97 | WR | `{97, 'W', K_TELEPORT, 1, 0, 0}` [kDOOM src/spec.c:180] | `K_TELEPORT` | - | - | Teleport | [DOOM p_spec.c:904] |
| 98 | WR | `{98, 'W', K_LOWER_HIGH, 1, 1, 0}` [kDOOM src/spec.c:161] | `K_LOWER_HIGH` | yes | - | Floor lowers to highest neighbour floor | [DOOM p_spec.c:909] |
| 99 | SR | `{99, 'S', K_OPEN, 1, 1, 1}` [kDOOM src/spec.c:142] | `K_OPEN` | yes | blue | Door opens and stays open | [DOOM p_switch.c:628] |
| 100 | W1 | `{100, 'W', K_STAIRS, 0, 1, 0}` [kDOOM src/spec.c:172] | `K_STAIRS` | yes | - | Build stairs | [DOOM p_spec.c:736] |
| 101 | S1 | `{101, 'S', K_RAISE_CEIL, 0, 0, 0}` [kDOOM src/spec.c:161] | `K_RAISE_CEIL` | - | - | Floor rises to lowest neighbour ceiling | [DOOM p_switch.c:443] |
| 102 | S1 | `{102, 'S', K_LOWER_HIGH, 0, 0, 0}` [kDOOM src/spec.c:157] | `K_LOWER_HIGH` | - | - | Floor lowers to highest neighbour floor | [DOOM p_switch.c:449] |
| 103 | S1 | `{103, 'S', K_OPEN, 0, 0, 0}` [kDOOM src/spec.c:138] | `K_OPEN` | - | - | Door opens and stays open | [DOOM p_switch.c:455] |
| 104 | W1 | `{104, 'W', K_LIGHT_MIN, 0, 0, 0}` [kDOOM src/spec.c:197] | `K_LIGHT_MIN` | - | - | Light to darkest neighbour | [DOOM p_spec.c:718] |
| 105 | WR | `{105, 'W', K_DOOR, 1, 1, 0}` [kDOOM src/spec.c:146] | `K_DOOR` | yes | - | Door opens, waits 150 tics, closes | [DOOM p_spec.c:914] |
| 106 | WR | `{106, 'W', K_OPEN, 1, 1, 0}` [kDOOM src/spec.c:148] | `K_OPEN` | yes | - | Door opens and stays open | [DOOM p_spec.c:919] |
| 107 | WR | `{107, 'W', K_CLOSE, 1, 1, 0}` [kDOOM src/spec.c:150] | `K_CLOSE` | yes | - | Door closes and stays closed | [DOOM p_spec.c:924] |
| 108 | W1 | `{108, 'W', K_DOOR, 0, 1, 0}` [kDOOM src/spec.c:146] | `K_DOOR` | yes | - | Door opens, waits 150 tics, closes | [DOOM p_spec.c:724] |
| 109 | W1 | `{109, 'W', K_OPEN, 0, 1, 0}` [kDOOM src/spec.c:148] | `K_OPEN` | yes | - | Door opens and stays open | [DOOM p_spec.c:730] |
| 110 | W1 | `{110, 'W', K_CLOSE, 0, 1, 0}` [kDOOM src/spec.c:150] | `K_CLOSE` | yes | - | Door closes and stays closed | [DOOM p_spec.c:742] |
| 111 | S1 | `{111, 'S', K_DOOR, 0, 1, 0}` [kDOOM src/spec.c:137] | `K_DOOR` | yes | - | Door opens, waits 150 tics, closes | [DOOM p_switch.c:461] |
| 112 | S1 | `{112, 'S', K_OPEN, 0, 1, 0}` [kDOOM src/spec.c:139] | `K_OPEN` | yes | - | Door opens and stays open | [DOOM p_switch.c:467] |
| 113 | S1 | `{113, 'S', K_CLOSE, 0, 1, 0}` [kDOOM src/spec.c:141] | `K_CLOSE` | yes | - | Door closes and stays closed | [DOOM p_switch.c:473] |
| 114 | SR | `{114, 'S', K_DOOR, 1, 1, 0}` [kDOOM src/spec.c:137] | `K_DOOR` | yes | - | Door opens, waits 150 tics, closes | [DOOM p_switch.c:598] |
| 115 | SR | `{115, 'S', K_OPEN, 1, 1, 0}` [kDOOM src/spec.c:139] | `K_OPEN` | yes | - | Door opens and stays open | [DOOM p_switch.c:604] |
| 116 | SR | `{116, 'S', K_CLOSE, 1, 1, 0}` [kDOOM src/spec.c:141] | `K_CLOSE` | yes | - | Door closes and stays closed | [DOOM p_switch.c:610] |
| 117 | DR | `{117, 'U', K_DOOR, 1, 1, 0}` [kDOOM src/spec.c:133] | `K_DOOR` | yes | - | Door opens, waits 150 tics, closes | [DOOM p_switch.c:336] |
| 118 | D1 | `{118, 'U', K_OPEN, 0, 1, 0}` [kDOOM src/spec.c:135] | `K_OPEN` | yes | - | Door opens and stays open | [DOOM p_switch.c:337] |
| 119 | W1 | `{119, 'W', K_RAISE_NEXT, 0, 0, 0}` [kDOOM src/spec.c:167] | `K_RAISE_NEXT` | - | - | Floor rises to next higher floor | [DOOM p_spec.c:748] |
| 120 | WR | `{120, 'W', K_LIFT, 1, 1, 0}` [kDOOM src/spec.c:155] | `K_LIFT` | yes | - | Lift lowers, waits 105 tics, rises | [DOOM p_spec.c:929] |
| 121 | W1 | `{121, 'W', K_LIFT, 0, 1, 0}` [kDOOM src/spec.c:154] | `K_LIFT` | yes | - | Lift lowers, waits 105 tics, rises | [DOOM p_spec.c:754] |
| 122 | S1 | `{122, 'S', K_LIFT, 0, 1, 0}` [kDOOM src/spec.c:152] | `K_LIFT` | yes | - | Lift lowers, waits 105 tics, rises | [DOOM p_switch.c:479] |
| 123 | SR | `{123, 'S', K_LIFT, 1, 1, 0}` [kDOOM src/spec.c:153] | `K_LIFT` | yes | - | Lift lowers, waits 105 tics, rises | [DOOM p_switch.c:616] |
| 124 | W1 | `{124, 'W', K_SECRET, 0, 0, 0}` [kDOOM src/spec.c:182] | `K_SECRET` | - | - | Secret exit | [DOOM p_spec.c:760] |
| 125 | W1 | `{125, 'W', K_TELEPORT, 0, 0, 0}` [kDOOM src/spec.c:199] | `K_TELEPORT` | - | - | Teleport (monsters only) | [DOOM p_spec.c:765] |
| 126 | WR | `{126, 'W', K_TELEPORT, 1, 0, 0}` [kDOOM src/spec.c:200] | `K_TELEPORT` | - | - | Teleport (monsters only) | [DOOM p_spec.c:934] |
| 127 | S1 | `{127, 'S', K_STAIRS, 0, 1, 0}` [kDOOM src/spec.c:171] | `K_STAIRS` | yes | - | Build stairs | [DOOM p_switch.c:485] |
| 128 | WR | `{128, 'W', K_RAISE_NEXT, 1, 0, 0}` [kDOOM src/spec.c:167] | `K_RAISE_NEXT` | - | - | Floor rises to next higher floor | [DOOM p_spec.c:940] |
| 129 | WR | `{129, 'W', K_RAISE_NEXT, 1, 1, 0}` [kDOOM src/spec.c:169] | `K_RAISE_NEXT` | yes | - | Floor rises to next higher floor | [DOOM p_spec.c:945] |
| 130 | W1 | `{130, 'W', K_RAISE_NEXT, 0, 1, 0}` [kDOOM src/spec.c:169] | `K_RAISE_NEXT` | yes | - | Floor rises to next higher floor | [DOOM p_spec.c:774] |
| 131 | S1 | `{131, 'S', K_RAISE_NEXT, 0, 1, 0}` [kDOOM src/spec.c:168] | `K_RAISE_NEXT` | yes | - | Floor rises to next higher floor | [DOOM p_switch.c:491] |
| 132 | SR | `{132, 'S', K_RAISE_NEXT, 1, 1, 0}` [kDOOM src/spec.c:168] | `K_RAISE_NEXT` | yes | - | Floor rises to next higher floor | [DOOM p_switch.c:622] |
| 133 | S1 | `{133, 'S', K_OPEN, 0, 1, 1}` [kDOOM src/spec.c:142] | `K_OPEN` | yes | blue | Door opens and stays open | [DOOM p_switch.c:497] |
| 134 | SR | `{134, 'S', K_OPEN, 1, 1, 4}` [kDOOM src/spec.c:143] | `K_OPEN` | yes | red | Door opens and stays open | [DOOM p_switch.c:630] |
| 135 | S1 | `{135, 'S', K_OPEN, 0, 1, 4}` [kDOOM src/spec.c:143] | `K_OPEN` | yes | red | Door opens and stays open | [DOOM p_switch.c:499] |
| 136 | SR | `{136, 'S', K_OPEN, 1, 1, 2}` [kDOOM src/spec.c:144] | `K_OPEN` | yes | yellow | Door opens and stays open | [DOOM p_switch.c:632] |
| 137 | S1 | `{137, 'S', K_OPEN, 0, 1, 2}` [kDOOM src/spec.c:144] | `K_OPEN` | yes | yellow | Door opens and stays open | [DOOM p_switch.c:501] |
| 138 | SR | `{138, 'S', K_LIGHT_ON, 1, 0, 0}` [kDOOM src/spec.c:198] | `K_LIGHT_ON` | - | - | Light to 255 | [DOOM p_switch.c:638] |
| 139 | SR | `{139, 'S', K_LIGHT_ZERO, 1, 0, 0}` [kDOOM src/spec.c:199] | `K_LIGHT_ZERO` | - | - | Light to 0 | [DOOM p_switch.c:644] |
| 140 | S1 | `{140, 'S', K_RAISE_512, 0, 0, 0}` [kDOOM src/spec.c:187] | `K_RAISE_512` | - | - | Floor rises 512 | [DOOM p_switch.c:507] |
| 141 | W1 | `{141, 'W', K_CRUSH, 0, 0, 0}` [kDOOM src/spec.c:174] | `K_CRUSH` | - | - | Crusher starts (cycles forever) | [DOOM p_spec.c:780] |

That is 138 rows. Numbers 1 to 141 that have no row are 48, 78 and 85. Special 48 is
not a trigger at all (see below). Numbers 78 and 85 do not appear as a `case` in
`p_spec.c` or `p_switch.c` (check with `grep -n "case 78:" p_spec.c p_switch.c`,
which prints nothing), so the original game has no action for them either.

## Special 48: the scrolling wall

Special 48 is not in the `specials` table. Every tic, `scroll_tick` adds 1 to the
horizontal texture offset of the front side of every special 48 line
`[kDOOM src/spec.c:1233]`:

```c
static void scroll_tick(void) {
  for (int i = 0; i < g_map.num_lines; ++i)
    if (g_map.lines[i].special == 48)
      g_map.sides[g_map.lines[i].side[0]].xoff += 1.0f;
}
```

The original does the same with `textureoffset += FRACUNIT` (one unit) in
`P_UpdateSpecials` `[DOOM p_spec.c:1119]`, after collecting the lines in
`P_SpawnSpecials` `[DOOM p_spec.c:1341]`.

## Switch textures and sounds

For an `'S'` row, `activate` calls `press_switch` `[kDOOM src/spec.c:1053]`. It
flips the first of the front side's top, middle and bottom textures that has a
switch partner (from the `SWITCHES` pairs, `gfx_switch`, Appendix 4), plays
`SWTCHX` for the exit kinds and `SWTCHN` for all others
(`e->kind >= K_EXIT ? "SWTCHX" : "SWTCHN"`, `[kDOOM src/spec.c:1059]`), and for a
repeatable row remembers the texture so `buttons_tick` flips it back after `TICRATE`
(35) tics `[kDOOM src/spec.c:1042]`. The original uses the same one-second
`BUTTONTIME` of 35 `[DOOM p_spec.h:247]`.

## Boss deaths

Some maps end or open when the last monster of a type dies. These are not linedef
specials, but they run the same actions through `run_action` with a fake line whose
tag is the rule's tag (`boss_action`, `[kDOOM src/spec.c:1302]`). The rules are the
`bosses` table `[kDOOM src/spec.c:112]`:

| Map | Monster (DoomEd number) | Kind | Tag |
| --- | --- | --- | --- |
| E1M8 | Baron of Hell (3003) | `K_LOWER` | 666 |
| E2M8 | Cyberdemon (16) | `K_EXIT` | - |
| E3M8 | Spider Mastermind (7) | `K_EXIT` | - |
| E4M6 | Cyberdemon (16) | `K_OPEN` | 666 |
| E4M8 | Spider Mastermind (7) | `K_LOWER` | 666 |
| MAP07 | Mancubus (67) | `K_LOWER` | 666 |
| MAP07 | Arachnotron (68) | `K_RAISE_NEXT` | 667 |
| any map | Icon of Sin brain (88) | `K_EXIT` | - |

The fake row is built with `fast` set to true
(`special_t e = {0, 'S', b->kind, false, true, 0};`, `[kDOOM src/spec.c:1304]`).
The original rules are in `A_BossDeath` `[DOOM p_enemy.c:1609]`: on MAP07 the
Mancubus runs `lowerFloorToLowest` on tag 666 `[DOOM p_enemy.c:1715]` and the
Arachnotron `raiseToTexture` on tag 667 `[DOOM p_enemy.c:1722]`; E4M6 runs
`blazeOpen` `[DOOM p_enemy.c:1742]`; everything else exits `[DOOM p_enemy.c:1755]`.
The brain's death exits through `A_BrainDie` `[DOOM p_enemy.c:1896]`.

## Sector effects (for reference)

Sector specials are a separate number in the sector record, not the linedef. kDOOM
handles them in `spec.c` too:

| Effect | kDOOM | Original |
| --- | --- | --- |
| 1 | random flicker (`light_flicker`) | `[DOOM p_spec.c:1278]` |
| 2, 4, 13 | fast strobe (`light_fast`) | `[DOOM p_spec.c:1283]`, `[DOOM p_spec.c:1293]`, `[DOOM p_spec.c:1318]` |
| 3, 12 | slow strobe (`light_slow`) | `[DOOM p_spec.c:1288]`, `[DOOM p_spec.c:1313]` |
| 8 | glow (`light_glow`) | `[DOOM p_spec.c:1299]` |
| 17 | fire flicker (`light_fire`) | `[DOOM p_spec.c:1328]` |
| 4, 11, 16 | 20 damage every 32 tics | `[DOOM p_spec.c:1038]`, `[DOOM p_spec.c:1054]`, `[DOOM p_spec.c:1036]` |
| 5 | 10 damage every 32 tics | `[DOOM p_spec.c:1022]` |
| 7 | 5 damage every 32 tics | `[DOOM p_spec.c:1029]` |
| 10 | door closes 30 s after the map starts (`timed_door`) | `[DOOM p_spec.c:1308]` |
| 14 | door opens 5 minutes after the map starts | `[DOOM p_spec.c:1323]` |
| 11 | the level ends when the player's health is 10 or less | `[DOOM p_spec.c:1054]` |

The tables are `lights` `[kDOOM src/spec.c:1172]` and `floor_hurt`
`[kDOOM src/spec.c:1178]`; damage is applied by `floor_damage`
`[kDOOM src/spec.c:1211]`. The radiation suit blocks it except on effect 16
(`g_player.suit && sp != 16 ? 0 : dmg`, `[kDOOM src/spec.c:1216]`). Effect 9 (secret)
has no entry in either table, so it does nothing in kDOOM.

## Where kDOOM differs from the original

kDOOM keeps the numbers and the meaning, but simplifies some details. Each
difference below was found by reading both sources side by side:

- **40** - the original raises the ceiling *and* lowers the floor
  (`EV_DoCeiling( line, raiseToHighest );` `[DOOM p_spec.c:666]` then
  `EV_DoFloor( line, lowerFloorToLowest );` `[DOOM p_spec.c:667]`). kDOOM's `K_CEIL_HIGH` only raises the ceiling.
- **139** - the original sets the light to 35 (`EV_LightTurnOn(line,35);`
  `[DOOM p_switch.c:646]`, under `case 139:` at `[DOOM p_switch.c:644]`).
  kDOOM's `K_LIGHT_ZERO` sets 0.
- **141** - the original is a *silent* crusher (`silentCrushAndRaise`
  `[DOOM p_spec.c:780]`). kDOOM uses the same `K_CRUSH` as 25; kDOOM's crushers
  play no movement sound in either case.
- **G specials** - the original flips the wall's switch texture after a shot
  (`P_ChangeSwitchTexture(line,0);` at `[DOOM p_spec.c:985]` for 24 and
  `[DOOM p_spec.c:997]` for 47, `P_ChangeSwitchTexture(line,1);` at
  `[DOOM p_spec.c:991]` for 46).
  kDOOM calls `press_switch` only for `'S'` rows `[kDOOM src/spec.c:1106]`.
- **14, 15, 66, 67, 58, 59, 92, 93** - the original "raise and change" platforms
  move at `PLATSPEED/2` `[DOOM p_plats.c:198]`. kDOOM's `raise_by` uses 1 unit per
  tic `[kDOOM src/spec.c:679]`.
- **53, 87** - the original perpetual lift starts in a random direction
  (`plat->status = P_Random()&1;` `[DOOM p_plats.c:246]`). kDOOM always starts
  downward.
- **Monster use** - the original lets monsters use 32, 33 and 34
  `[DOOM p_switch.c:310]`; kDOOM's `monster_lines` lists only 1 of the use
  specials.

## Checking this appendix yourself

The table above was generated from the source, not typed. To list the rows with
their line numbers in Git Bash:

```sh
sed -n 130,201p src/spec.c | grep -n "{"
```

The first number on each output line plus 129 is the line number in `src/spec.c`.
To find the original of special 88:

```sh
grep -n "case 88:" p_spec.c p_switch.c
```

run inside `linuxdoom-1.10/`. It prints `p_spec.c:529` (the monster check) and
`p_spec.c:857` (the action).

> **Next:** [Appendix 6 - Thing Types](appendix-06-thing-types.md)
