# Chapter 22 - Floors, Ceilings, Crushers and Stairs

> **Before you start:** [Chapter 21 - Movers: Doors and Lifts](chapter-21-doors-and-lifts.md)
>
> **Goal:** write every floor, ceiling, crusher, staircase and donut action, each one a
> few lines on top of the mover engine.
>
> **Files:** `src/spec.c` lines 472-568, 670-841 and 936-948.

## What you'll build

With the mover engine of Chapter 21, a moving plane is just a call to `add_mover` with
the right plane, target and speed, plus a flag or two. This chapter writes the
remaining twenty-one functions of the specials range:

- **Floors down**: `act_lower` (to the lowest neighbouring floor), `act_lower_high`
  (to the highest neighbouring floor), `act_lower_c` (lowest, and copy that
  neighbour's flat and special).
- **Floors up**: `act_raise_ceil` (to the lowest neighbouring ceiling),
  `act_raise_next` (to the next higher floor), `act_raise_nextc` (the same, slowly,
  taking the trigger line's flat), the helper `raise_by` and the fixed raises
  `act_raise_24`, `act_raise_24c`, `act_raise_32c`, `act_raise_512` and
  `act_raise_short`.
- **Ceilings**: `act_ceil_high` (up to the highest neighbouring ceiling),
  `act_ceil_floor` (down to the floor), `act_ceil_8` (down to 8 above the floor,
  crushing).
- **Crushers**: `act_crush` (a ceiling that goes down and up forever, crushing),
  `act_raise_crush` (a floor that rises to 8 below the ceiling, crushing) and
  `act_crush_stop`.
- **Stairs and donuts**: `next_stair`, `act_stairs`, `act_donut`.

## New idea: an action is a target, a speed and some flags

Every action in this chapter answers three questions and hands the answers to
`add_mover`:

1. **Which plane?** `&s->floor` or `&s->ceil`.
2. **Where to?** A neighbour height from Chapter 20's helpers (`neighbor`,
   `next_floor`, `shortest_lower`), or a fixed distance from the current height
   (`s->floor + 24.0f`, `s->floor + 8.0f`, `s->ceil - 8.0f`).
3. **How fast?** Units per tic, often depending on `fast`.

Then, if the mover started, it may set `crush`, `loop` or `wait`, or change the
sector's floor flat (`fflat`) and `special`.

### The original floor, ceiling and stair actions

The original handles these with three functions and a type constant each:

- `EV_DoFloor` `[DOOM p_floor.c:260]` with a `floor_e` type: `lowerFloor` (to the
  highest surrounding floor), `lowerFloorToLowest`, `turboLower`, `raiseFloor` (to
  the lowest surrounding ceiling), `raiseFloorToNearest`, `raiseToTexture`,
  `lowerAndChange`, `raiseFloor24`, `raiseFloor24AndChange`, `raiseFloorCrush`,
  `raiseFloorTurbo`, `donutRaise`, `raiseFloor512` `[DOOM p_spec.h:537]` to
  `[DOOM p_spec.h:570]`. Every floor moves at `FLOORSPEED` (1 unit per tic)
  `[DOOM p_spec.h:600]` unless the case says otherwise.
- `EV_DoCeiling` `[DOOM p_ceilng.c:172]` with a `ceiling_e` type: `lowerToFloor`,
  `raiseToHighest`, `lowerAndCrush`, `crushAndRaise`, `fastCrushAndRaise`,
  `silentCrushAndRaise` `[DOOM p_spec.h:480]` to `[DOOM p_spec.h:489]`, at
  `CEILSPEED` (1) `[DOOM p_spec.h:516]`.
- `EV_BuildStairs` `[DOOM p_floor.c:453]` with `build8` ("slowly build by 8") or
  `turbo16` ("quickly build by 16") `[DOOM p_spec.h:575]` to
  `[DOOM p_spec.h:580]`.
- Some "raise and change" switches use `EV_DoPlat` with `raiseAndChange` or
  `raiseToNearestAndChange` instead `[DOOM p_plats.c:185]` to
  `[DOOM p_plats.c:205]`.
- The donut is `EV_DoDonut` `[DOOM p_spec.c:1163]`.

The speeds kDOOM uses, against the original:

| kDOOM function | Speed (units per tic) | Original | Source |
|----------------|-----------------------|----------|--------|
| `act_lower` | 1, fast 4 | 1 | `[DOOM p_floor.c:302]` |
| `act_lower_high` | 1, fast 4 | 1, turbo 4 | `[DOOM p_floor.c:294]`, `[DOOM p_floor.c:310]` |
| `act_raise_ceil` | 1 | 1 | `[DOOM p_floor.c:322]` |
| `act_raise_next` | 1, fast 4 | 1, turbo 4 | `[DOOM p_floor.c:342]`, `[DOOM p_floor.c:334]` |
| `act_stairs` | 0.25, fast 4 | `FLOORSPEED/4`, `FLOORSPEED*4` | `[DOOM p_floor.c:494]`, `[DOOM p_floor.c:498]` |
| `act_crush` | 1, fast 2 | 1, fast 2 | `[DOOM p_ceilng.c:230]`, `[DOOM p_ceilng.c:217]` |
| `raise_by` (24, 24c, 32c, 512, short) | 1 | 1 (floor), 0.5 (plat) | `[DOOM p_floor.c:350]`, `[DOOM p_plats.c:198]` |
| `act_donut` | 0.5 | `FLOORSPEED / 2` | `[DOOM p_spec.c:1201]`, `[DOOM p_spec.c:1215]` |
| `act_raise_nextc` | 0.5 | `PLATSPEED/2` | `[DOOM p_plats.c:186]` |
| `act_lower_c` | 1 | 1 | `[DOOM p_floor.c:406]` |
| `act_ceil_high`, `act_ceil_floor`, `act_ceil_8` | 1 | 1 | `[DOOM p_ceilng.c:236]`, `[DOOM p_ceilng.c:230]` |
| `act_raise_crush` | 1 | 1 | `[DOOM p_floor.c:322]` |

### What "crush" means

A plane with `crush` set does not turn back or wait politely when something is in the
way. Chapter 21's `squashing` holds it still and deals 10 damage every fourth tic until
the victim is dead (a dying monster loses `MF_SHOOTABLE`, `[kDOOM src/mobj.c:234]`, so
`victim` stops finding it), and
then the plane continues. The original instead lets a crushing plane keep moving
(`if (crush == true) return crushed;` keeps the new height `[DOOM p_floor.c:158]`,
`[DOOM p_floor.c:159]`) and slows normal crushers to an eighth of their speed while
something is caught `[DOOM p_ceilng.c:147]` to `[DOOM p_ceilng.c:155]`. The damage
rule, 10 every fourth tic, is the same `[DOOM p_map.c:1298]`, `[DOOM p_map.c:1300]`.

### Worked example: a staircase

Four sectors in a row, all with the floor flat `FLOOR4_8`, all at floor 0, each joined
to the next by a linedef whose front side faces the previous step. A switch with
special 7 and the first step's tag starts `act_stairs` on step 1:

| Step | Target | Distance | Tics at 0.25 per tic |
|------|--------|----------|----------------------|
| 1 | 0 + 8 = 8 | 8 | 32 |
| 2 | 8 + 8 = 16 | 16 | 64 |
| 3 | 24 | 24 | 96 |
| 4 | 32 | 32 | 128 |

All four movers start on the same tic and move at the same speed, so the steps rise
together and stop one after another, the tallest last. The original computes the same
heights: `height = sec->floorheight + stairsize;` for the first step and
`height += stairsize;` for each next one `[DOOM p_floor.c:503]`,
`[DOOM p_floor.c:531]`.

## The code

### src/spec.c lines 472-483: act_lower

```c
/**
 * @brief Lower the floor to the lowest neighbouring floor
 *
 * @param l linedef
 * @param s sector
 * @param fast turbo speed
 */
static void act_lower(line_t *l, sector_t *s, bool fast) {
  (void)l;
  add_mover(s, &s->floor, neighbor(s, false, false, s->floor),
            fast ? 4.0f : 1.0f);
}
```

### src/spec.c lines 485-497: act_lower_high

```c
/**
 * @brief Lower the floor to the highest neighbouring floor
 *
 * @param l linedef
 * @param s sector
 * @param fast turbo speed (also ends 8 units higher)
 */
static void act_lower_high(line_t *l, sector_t *s, bool fast) {
  (void)l;
  add_mover(s, &s->floor,
            neighbor(s, false, true, -32768.0f) + (fast ? 8.0f : 0.0f),
            fast ? 4.0f : 1.0f);
}
```

### src/spec.c lines 499-510: act_raise_ceil

```c
/**
 * @brief Raise the floor to the lowest neighbouring ceiling
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_raise_ceil(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  add_mover(s, &s->floor, fminf(neighbor(s, true, false, s->ceil), s->ceil),
            1.0f);
}
```

### src/spec.c lines 512-522: act_raise_next

```c
/**
 * @brief Raise the floor to the next higher neighbouring floor
 *
 * @param l linedef
 * @param s sector
 * @param fast turbo speed
 */
static void act_raise_next(line_t *l, sector_t *s, bool fast) {
  (void)l;
  add_mover(s, &s->floor, next_floor(s), fast ? 4.0f : 1.0f);
}
```

### src/spec.c lines 524-538: next_stair

```c
/**
 * @brief Next sector of a staircase (same floor flat, behind a front line)
 *
 * @param s current step
 * @return next step or NULL
 */
static sector_t *next_stair(const sector_t *s) {
  for (int i = 0; i < g_map.num_lines; ++i) {
    line_t *l = &g_map.lines[i];
    if (l->front == s && l->back && l->back->fflat == s->fflat &&
        !l->back->busy)
      return l->back;
  }
  return NULL;
}
```

### src/spec.c lines 540-554: act_stairs

```c
/**
 * @brief Build a staircase, each step 8 (turbo 16) units above the last
 *
 * @param l linedef
 * @param s first step
 * @param fast turbo
 */
static void act_stairs(line_t *l, sector_t *s, bool fast) {
  float h = s->floor;
  (void)l;
  for (; s && !s->busy; s = next_stair(s)) {
    h += fast ? 16.0f : 8.0f;
    add_mover(s, &s->floor, h, fast ? 4.0f : 0.25f);
  }
}
```

### src/spec.c lines 556-568: act_crush

```c
/**
 * @brief Start a crushing ceiling that cycles forever
 *
 * @param l linedef
 * @param s sector
 * @param fast double speed
 */
static void act_crush(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->ceil, s->floor + 8.0f, fast ? 2.0f : 1.0f);
  (void)l;
  if (m)
    m->crush = m->loop = true, m->wait = 1;
}
```

### src/spec.c lines 670-681: raise_by

```c
/**
 * @brief Raise a floor by an amount, optionally taking the trigger line's
 *        front floor flat and clearing the sector special
 *
 * @param s sector
 * @param amount units to raise
 * @param change trigger line to copy the flat from, or NULL
 */
static void raise_by(sector_t *s, float amount, const line_t *change) {
  if (add_mover(s, &s->floor, s->floor + amount, 1.0f) && change)
    s->fflat = change->front->fflat, s->special = 0;
}
```

### src/spec.c lines 683-699: act_donut

```c
/**
 * @brief Donut: lower a pillar and raise the ring around it to the floor
 *        beyond, taking that floor's flat
 *
 * @param l linedef
 * @param s pillar sector
 * @param fast unused
 */
static void act_donut(line_t *l, sector_t *s, bool fast) {
  sector_t *ring = other_sector(s, NULL);
  sector_t *out = ring ? other_sector(ring, s) : NULL;
  (void)l, (void)fast;
  if (!out || !add_mover(ring, &ring->floor, out->floor, 0.5f))
    return;
  ring->fflat = out->fflat, ring->special = 0;
  add_mover(s, &s->floor, out->floor, 0.5f);
}
```

### src/spec.c lines 701-711: act_raise_24

```c
/**
 * @brief Raise the floor by 24
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_raise_24(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  raise_by(s, 24.0f, NULL);
}
```

### src/spec.c lines 713-723: act_raise_24c

```c
/**
 * @brief Raise the floor by 24 and take the trigger line's floor flat
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_raise_24c(line_t *l, sector_t *s, bool fast) {
  (void)fast;
  raise_by(s, 24.0f, l);
}
```

### src/spec.c lines 725-735: act_raise_32c

```c
/**
 * @brief Raise the floor by 32 and take the trigger line's floor flat
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_raise_32c(line_t *l, sector_t *s, bool fast) {
  (void)fast;
  raise_by(s, 32.0f, l);
}
```

### src/spec.c lines 737-747: act_raise_512

```c
/**
 * @brief Raise the floor by 512
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_raise_512(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  raise_by(s, 512.0f, NULL);
}
```

### src/spec.c lines 749-759: act_raise_short

```c
/**
 * @brief Raise the floor by the shortest surrounding lower texture
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_raise_short(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  raise_by(s, shortest_lower(s), NULL);
}
```

### src/spec.c lines 761-773: act_raise_nextc

```c
/**
 * @brief Raise the floor to the next higher floor and take the trigger
 *        line's floor flat (slow platform)
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_raise_nextc(line_t *l, sector_t *s, bool fast) {
  (void)fast;
  if (add_mover(s, &s->floor, next_floor(s), 0.5f))
    s->fflat = l->front->fflat, s->special = 0, sector_sound(s, "PSTART");
}
```

### src/spec.c lines 775-789: act_lower_c

```c
/**
 * @brief Lower the floor to the lowest neighbour and take that neighbour's
 *        flat and special
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_lower_c(line_t *l, sector_t *s, bool fast) {
  float h = neighbor(s, false, false, s->floor);
  sector_t *model = floor_model(s, h);
  (void)l, (void)fast;
  if (add_mover(s, &s->floor, h, 1.0f) && model)
    s->fflat = model->fflat, s->special = model->special;
}
```

### src/spec.c lines 791-801: act_ceil_high

```c
/**
 * @brief Raise the ceiling to the highest neighbouring ceiling
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_ceil_high(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  add_mover(s, &s->ceil, neighbor(s, true, true, s->ceil), 1.0f);
}
```

### src/spec.c lines 803-813: act_ceil_floor

```c
/**
 * @brief Lower the ceiling to the floor
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_ceil_floor(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  add_mover(s, &s->ceil, s->floor, 1.0f);
}
```

### src/spec.c lines 815-827: act_ceil_8

```c
/**
 * @brief Lower the ceiling to 8 above the floor, crushing
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_ceil_8(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->ceil, s->floor + 8.0f, 1.0f);
  (void)l, (void)fast;
  if (m)
    m->crush = true;
}
```

### src/spec.c lines 829-841: act_raise_crush

```c
/**
 * @brief Raise the floor to 8 below the ceiling, crushing
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_raise_crush(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->floor, s->ceil - 8.0f, 1.0f);
  (void)l, (void)fast;
  if (m)
    m->crush = true;
}
```

### src/spec.c lines 936-948: act_crush_stop

```c
/**
 * @brief Stop every crusher with the linedef's tag
 *
 * @param l linedef
 * @param s unused
 * @param fast unused
 */
static void act_crush_stop(line_t *l, sector_t *s, bool fast) {
  (void)s, (void)fast;
  for (int i = 0; i < MAX_MOVERS; ++i)
    if (movers[i].s && movers[i].crush && movers[i].s->tag == l->tag)
      movers[i].s->busy = false, movers[i].s = NULL;
}
```

Lines between these listings belong to other chapters: 570-592 and 888-934 (light
actions) to Chapter 23, 594-668 (helpers) to Chapter 20, and 843-886 (perpetual lift,
lift stop, close-30 door) to Chapter 21.

## Line by line

All twenty-one functions have the same parameter list, the `action_fn` signature of
Chapter 20 (except the helpers `next_stair` and `raise_by`), and the same unused
parameter idiom: `(void)l, (void)fast;` evaluates each parameter as a `void`
expression, which discards it `[C11 6.3.2.2]`, joined by the comma operator
`[C11 6.5.17]`. It produces no code; it only tells the compiler the parameter is unused
on purpose. None of these floor and ceiling movers plays a sound except
`act_raise_nextc`; the original plays `sfx_stnmov` every eighth tic while a floor
moves `[DOOM p_floor.c:218]` to `[DOOM p_floor.c:220]`.

### act_lower

```c

/**
 * @brief Lower the floor to the lowest neighbouring floor
 *
 * @param l linedef
 * @param s sector
 * @param fast turbo speed
 */
```

Line 471 is the blank line after `act_lift` (Chapter 21). The documentation: lower the
floor to the lowest neighbouring floor. Rows of kind `K_LOWER`: 23, 60, 38, 82. In the
original these are `lowerFloorToLowest` (for example `case 23:` `[DOOM p_switch.c:395]`
to `[DOOM p_switch.c:397]`).

```c
static void act_lower(line_t *l, sector_t *s, bool fast) {
  (void)l;
```

The header and the unused `l`.

```c
  add_mover(s, &s->floor, neighbor(s, false, false, s->floor),
            fast ? 4.0f : 1.0f);
}
```

Move the floor to the lowest neighbouring floor, starting the search at the sector's
own floor so the target is never above it, at 4 units per tic if fast, else 1. The
return value of `add_mover` is not needed: if the sector is busy, nothing happens.
Close the function. The original's target is `P_FindLowestFloorSurrounding(sec)`
`[DOOM p_floor.c:303]`, `[DOOM p_floor.c:304]`, which also starts at the sector's own
floor `[DOOM p_spec.c:275]`.

No `K_LOWER` row in the table is fast, but the boss rules of Chapter 20 are run with
`fast` set to `true` (`[kDOOM src/spec.c:1304]`), so the E1M8 floors tagged 666 lower
at 4 units per tic.

### act_lower_high

```c

/**
 * @brief Lower the floor to the highest neighbouring floor
 *
 * @param l linedef
 * @param s sector
 * @param fast turbo speed (also ends 8 units higher)
 */
```

Blank line 484 and the documentation: lower the floor to the highest neighbouring
floor; the turbo version also ends 8 units higher. Rows: 102, 45, 19, 83 (normal) and
71, 70, 36, 98 (turbo).

```c
static void act_lower_high(line_t *l, sector_t *s, bool fast) {
  (void)l;
```

The header and the unused `l`.

```c
  add_mover(s, &s->floor,
            neighbor(s, false, true, -32768.0f) + (fast ? 8.0f : 0.0f),
            fast ? 4.0f : 1.0f);
```

One call over three lines. The target is the highest neighbouring floor, searched from
-32768 so that any neighbour wins, plus 8 if fast. The speed is 4 if fast, else 1. The
original: `lowerFloor` targets `P_FindHighestFloorSurrounding(sec)` at `FLOORSPEED`
`[DOOM p_floor.c:291]` to `[DOOM p_floor.c:297]`, and `turboLower` moves at
`FLOORSPEED * 4` and adds 8 units when the target is not already the current floor
`[DOOM p_floor.c:307]` to `[DOOM p_floor.c:315]`.

```c
}
```

Close the function.

Example: E1M1 has one special-36 line (Chapter 20's checkpoint). A sector at floor 64
whose neighbours are at 0 and 32 goes to `32 + 8 = 40` at 4 per tic: 24 units, 6 tics.

Two details differ from the original. If the highest neighbour is *higher* than the
floor, kDOOM's `step_mover` raises the floor toward it at the normal speed; the
original's downward `T_MovePlane` sees `floorheight - speed < dest` at once and sets
the floor to the destination in one tic `[DOOM p_floor.c:68]` to
`[DOOM p_floor.c:79]`. And with no neighbours at all, the original's start value is
-500 `[DOOM p_spec.c:302]`, kDOOM's -32768.

### act_raise_ceil

```c

/**
 * @brief Raise the floor to the lowest neighbouring ceiling
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 498 and the documentation: raise the floor to the lowest neighbouring
ceiling. Rows: 101, 64, 5, 91, and the gun line 24. `fast` is unused because no row of
this kind is fast.

```c
static void act_raise_ceil(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
```

The header and both unused parameters.

```c
  add_mover(s, &s->floor, fminf(neighbor(s, true, false, s->ceil), s->ceil),
            1.0f);
}
```

Move the floor up to the lowest neighbouring ceiling, but never above the sector's own
ceiling: `neighbor` starts at `s->ceil`, and `fminf` with `s->ceil` states the same
limit again. At 1 unit per tic. This is exactly the original:
`floor->floordestheight = P_FindLowestCeilingSurrounding(sec); if
(floor->floordestheight > sec->ceilingheight) floor->floordestheight =
sec->ceilingheight;` `[DOOM p_floor.c:323]` to `[DOOM p_floor.c:326]`. Close the
function.

The floor rises until it meets the lowest neighbouring ceiling, which usually seals the
sector off or turns it into a wall. If the player stands in it, `squashing` finds them
in the way (the mover has no `crush`, `door` or `wait`) and the floor waits.

### act_raise_next

```c

/**
 * @brief Raise the floor to the next higher neighbouring floor
 *
 * @param l linedef
 * @param s sector
 * @param fast turbo speed
 */
```

Blank line 511 and the documentation: raise the floor to the next higher neighbouring
floor. Rows: 18, 69, 119, 128 (normal) and 131, 132, 130, 129 (turbo), and the MAP07
boss rule for tag 667.

```c
static void act_raise_next(line_t *l, sector_t *s, bool fast) {
  (void)l;
  add_mover(s, &s->floor, next_floor(s), fast ? 4.0f : 1.0f);
}
```

The header, the unused `l`, and the move: target `next_floor(s)` (Chapter 20), at 4 if
fast, else 1. Close the function. The original's `raiseFloorToNearest` and
`raiseFloorTurbo` both target `P_FindNextHighestFloor(sec,sec->floorheight)`
`[DOOM p_floor.c:331]` to `[DOOM p_floor.c:345]`.

### next_stair

```c

/**
 * @brief Next sector of a staircase (same floor flat, behind a front line)
 *
 * @param s current step
 * @return next step or NULL
 */
```

Blank line 523 and the documentation: find the next step of a staircase, the sector
behind a line whose front faces the current step and whose floor flat is the same.

```c
static sector_t *next_stair(const sector_t *s) {
  for (int i = 0; i < g_map.num_lines; ++i) {
    line_t *l = &g_map.lines[i];
```

The header returns a non-`const` sector pointer, because the caller will move the step.
The loop runs over every linedef; `l` points at the current one.

```c
    if (l->front == s && l->back && l->back->fflat == s->fflat &&
        !l->back->busy)
      return l->back;
```

A line qualifies when its **front** sector is the current step, it has a back sector,
the back sector's floor flat number (`fflat`, `[kDOOM src/map.h:69]`) equals the
current step's, and the back sector is not already moving. Then the back sector is the
next step. The four tests are joined with `&&`, so each is only evaluated if the ones
before it were true `[C11 6.5.13]`; in particular `l->back->fflat` is never read when
`l->back` is `NULL`.

```c
  }
  return NULL;
}
```

Close the loop; no line qualified, so return `NULL`: the staircase ends. Close the
function.

The original's search is the same idea: a two-sided line of the current sector whose
front sector is the current sector `[DOOM p_floor.c:516]` to `[DOOM p_floor.c:523]`,
whose back sector has the first step's floor picture `[DOOM p_floor.c:525]` to
`[DOOM p_floor.c:529]`. This is why stairs in Doom maps must be drawn with each
dividing line's front side toward the bottom step and all steps sharing one flat.

### act_stairs

```c

/**
 * @brief Build a staircase, each step 8 (turbo 16) units above the last
 *
 * @param l linedef
 * @param s first step
 * @param fast turbo
 */
```

Blank line 539 and the documentation: build a staircase, each step 8 (turbo 16) units
above the last. Rows: 7, 8 (normal), 127, 100 (turbo).

```c
static void act_stairs(line_t *l, sector_t *s, bool fast) {
  float h = s->floor;
  (void)l;
```

The header. `h` starts at the first step's floor; it will grow by one step height per
sector. Then the unused `l`. Note that `s` is a parameter, a local copy of the pointer,
so the function may change it to walk along the staircase.

```c
  for (; s && !s->busy; s = next_stair(s)) {
```

A `for` loop with no initialisation clause (`for (; ...)` is allowed: each of the three
clauses may be omitted `[C11 6.8.5.3]`). It runs while `s` points at a step that is not
already moving, and after each pass moves `s` to the next step.

```c
    h += fast ? 16.0f : 8.0f;
    add_mover(s, &s->floor, h, fast ? 4.0f : 0.25f);
```

Add one step height (16 if turbo, 8 if not) to `h` with `+=` `[C11 6.5.16.2]`, then
start moving this step's floor to `h` at 4 (turbo) or 0.25 units per tic. `add_mover`
marks the step busy, so `next_stair` will not return it again, which also stops the
loop from going around in circles in a looping staircase.

```c
  }
}
```

Close the loop and the function. The worked example above shows the result. 0.25 is the
original's `FLOORSPEED/4` and 8 its `stairsize` `[DOOM p_floor.c:493]` to
`[DOOM p_floor.c:500]`.

E1M3 has one special-8 line (Chapter 20's checkpoint).

### act_crush

```c

/**
 * @brief Start a crushing ceiling that cycles forever
 *
 * @param l linedef
 * @param s sector
 * @param fast double speed
 */
```

Blank line 555 and the documentation: start a crushing ceiling that cycles forever.
Rows: 25, 73, 141, 49 (normal) and 6, 77 (fast, "double speed").

```c
static void act_crush(line_t *l, sector_t *s, bool fast) {
```

The header.

```c
  mover_t *m = add_mover(s, &s->ceil, s->floor + 8.0f, fast ? 2.0f : 1.0f);
  (void)l;
```

Start moving the ceiling down to 8 units above the floor, at 2 units per tic if fast,
else 1. `add_mover` stores the current ceiling in `back`, the top of the cycle. The
original: `topheight = sec->ceilingheight`, `bottomheight = sec->floorheight +
(8*FRACUNIT)` and `speed = CEILSPEED * 2` for the fast crusher
`[DOOM p_ceilng.c:212]` to `[DOOM p_ceilng.c:218]`, and `CEILSPEED` for the others
`[DOOM p_ceilng.c:220]` to `[DOOM p_ceilng.c:231]`. Then the unused `l`.

```c
  if (m)
    m->crush = m->loop = true, m->wait = 1;
}
```

If it started, set `crush` and `loop` to `true` in one chained assignment (`=` groups
right to left, so `m->loop = true` happens first and its value is stored in
`m->crush` `[C11 6.5.16]`), and `wait` to 1. With `loop` set, `arrive` always waits;
with `wait` 1 the wait is a single tic, after which `turn_back` swaps `to` and `back`.
So the ceiling goes down, pauses one tic, goes up to its starting height, pauses one
tic, and so on forever. Close the function.

Example: floor 0, ceiling 72, normal speed: down to 8 takes 64 tics, up again 64
tics, plus one tic at each end: a cycle of 130 tics, about 3.7 seconds.

The line after `act_crush` (569) is blank; Chapter 23's `act_light_on` and
`act_light_off` and Chapter 20's helpers come next in the file.

### raise_by

```c
/**
 * @brief Raise a floor by an amount, optionally taking the trigger line's
 *        front floor flat and clearing the sector special
 *
 * @param s sector
 * @param amount units to raise
 * @param change trigger line to copy the flat from, or NULL
 */
```

Line 669 above is the blank line after `light_neighbor` (Chapter 20). The documentation:
raise a floor by an amount and, when a trigger line is given, take that line's front
floor flat and clear the sector special. `@brief` runs over two lines.

```c
static void raise_by(sector_t *s, float amount, const line_t *change) {
```

The header. `change` is the trigger line, or `NULL` for "do not change the flat".

```c
  if (add_mover(s, &s->floor, s->floor + amount, 1.0f) && change)
    s->fflat = change->front->fflat, s->special = 0;
}
```

Start the floor moving up by `amount` at 1 unit per tic. If that worked **and** a line
was given, set the floor flat to the flat of the line's front sector
(`change->front->fflat`) and clear the sector's special to 0. `&&` makes sure the
flat is only changed when the mover actually started (a non-`NULL` pointer counts as
true `[C11 6.5.13]`). Close the function.

The flat changes at the start of the move, so the rising floor already shows the new
picture. Clearing the special stops a damaging floor from hurting once it has become
part of the room, as the original does for `raiseToNearestAndChange` with the comment
`// NO MORE DAMAGE, IF APPLICABLE` `[DOOM p_plats.c:191]`, `[DOOM p_plats.c:192]`.

### act_donut

```c

/**
 * @brief Donut: lower a pillar and raise the ring around it to the floor
 *        beyond, taking that floor's flat
 *
 * @param l linedef
 * @param s pillar sector
 * @param fast unused
 */
```

Blank line 682 and the documentation. A **donut** is a pillar (the tagged sector)
surrounded by a ring sector, usually of slime, inside a third sector. The action lowers
the pillar and raises the ring, both to the floor of the sector beyond, and gives the
ring that sector's flat. Row: 9. E1M2 has one special-9 switch (Chapter 20's checkpoint).

```c
static void act_donut(line_t *l, sector_t *s, bool fast) {
```

The header. `s` is the pillar.

```c
  sector_t *ring = other_sector(s, NULL);
  sector_t *out = ring ? other_sector(ring, s) : NULL;
```

`ring` is the first neighbour of the pillar (`other_sector` with nothing to skip).
`out` is the first neighbour of the ring that is not the pillar, the sector beyond.
If there is no ring, `out` is `NULL`.

```c
  (void)l, (void)fast;
```

Both remaining parameters are unused.

```c
  if (!out || !add_mover(ring, &ring->floor, out->floor, 0.5f))
    return;
```

Give up if there is no sector beyond, or if the ring cannot start moving (it is busy
or the pool is full). `||` evaluates its right side only when the left side is false
`[C11 6.5.14]` (paragraph 4), so `add_mover(ring, ...)` is called only when `out`
exists. The ring moves its floor to `out->floor` at 0.5 units per tic.

```c
  ring->fflat = out->fflat, ring->special = 0;
```

The ring takes the outer sector's floor flat and loses its special (for example the
damage of nukage), in one comma expression. The original also gives the ring the
outer floor's picture and a special of 0, but only when it arrives:
`floor->texture = s3->floorpic; floor->newspecial = 0;` `[DOOM p_spec.c:1202]`,
`[DOOM p_spec.c:1203]`, applied by `T_MoveFloor` for `donutRaise`
`[DOOM p_floor.c:230]` to `[DOOM p_floor.c:232]`.

```c
  add_mover(s, &s->floor, out->floor, 0.5f);
}
```

Move the pillar's floor to the same height, also at 0.5. Close the function.

The original finds the ring through the pillar's first line, `s2 =
getNextSector(s1->lines[0],s1);` `[DOOM p_spec.c:1184]`, and the outer sector through
the ring's lines `[DOOM p_spec.c:1185]` to `[DOOM p_spec.c:1190]`. Its test
`(!s2->lines[i]->flags & ML_TWOSIDED)` `[DOOM p_spec.c:1187]` applies `!` before `&`
(unary operators bind tighter than `&` `[C11 6.5.3.3]`, `[C11 6.5.10]`), so it is
`(!flags) & 4` (`ML_TWOSIDED` is 4, `[DOOM doomdata.h:108]`), which is always 0: the
test never skips a one-sided line. kDOOM's `map_other` returns `NULL` for one-sided
lines, so `other_sector` only ever returns a real neighbour.

### act_raise_24

```c

/**
 * @brief Raise the floor by 24
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 700 and the documentation: raise the floor by 24. Rows: 58, 92 (walk). The
original's `raiseFloor24` `[DOOM p_floor.c:347]` to `[DOOM p_floor.c:353]`.

```c
static void act_raise_24(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  raise_by(s, 24.0f, NULL);
}
```

The header, the unused parameters, and `raise_by` with 24 units and no flat change
(`NULL`). Close the function.

### act_raise_24c

```c

/**
 * @brief Raise the floor by 24 and take the trigger line's floor flat
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 712 and the documentation: raise by 24 and take the trigger line's floor
flat. Rows: 15, 66 (switch) and 59, 93 (walk).

```c
static void act_raise_24c(line_t *l, sector_t *s, bool fast) {
  (void)fast;
  raise_by(s, 24.0f, l);
}
```

The header. Only `fast` is unused here; `l` is passed to `raise_by` as the line to take
the flat from. Close the function.

In the original the walk-over lines use `raiseFloor24AndChange`, which takes the floor
picture *and the special* of the line's front sector `[DOOM p_floor.c:362]` to
`[DOOM p_floor.c:370]`; the switches use `EV_DoPlat(line,raiseAndChange,24)`
`[DOOM p_switch.c:373]`, `[DOOM p_switch.c:564]`, which takes the front sector's floor
picture, moves at half speed and keeps the special `[DOOM p_plats.c:197]` to
`[DOOM p_plats.c:205]`. kDOOM treats all four the same: speed 1, flat copied, special
cleared.

### act_raise_32c

```c

/**
 * @brief Raise the floor by 32 and take the trigger line's floor flat
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 724 and the documentation: raise by 32 and take the trigger line's floor
flat. Rows: 14, 67, the original's `EV_DoPlat(line,raiseAndChange,32)`
`[DOOM p_switch.c:367]`, `[DOOM p_switch.c:570]`.

```c
static void act_raise_32c(line_t *l, sector_t *s, bool fast) {
  (void)fast;
  raise_by(s, 32.0f, l);
}
```

The same as `act_raise_24c` with 32 units. Close the function.

### act_raise_512

```c

/**
 * @brief Raise the floor by 512
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 736 and the documentation: raise the floor by 512. Row: 140, the original's
`raiseFloor512` `[DOOM p_floor.c:354]` to `[DOOM p_floor.c:360]`.

```c
static void act_raise_512(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  raise_by(s, 512.0f, NULL);
}
```

`raise_by` with 512 units and no flat change. At 1 unit per tic the full rise takes 512
tics, about 14.6 seconds. Close the function.

### act_raise_short

```c

/**
 * @brief Raise the floor by the shortest surrounding lower texture
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 748 and the documentation: raise the floor by the height of the shortest
lower texture around it. Rows: 30, 96.

```c
static void act_raise_short(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  raise_by(s, shortest_lower(s), NULL);
}
```

`raise_by` with `shortest_lower(s)` (Chapter 20), which is 0 if no two-sided line around
the sector has a lower texture. Close the function. The idea of the original's
`raiseToTexture` is that the lower textures show the step the floor should rise to; a
rise of exactly the shortest one never exposes a gap.

### act_raise_nextc

```c

/**
 * @brief Raise the floor to the next higher floor and take the trigger
 *        line's floor flat (slow platform)
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 760 and the documentation (a two-line `@brief`): raise to the next higher
floor and take the trigger line's floor flat, slowly. Rows: 20, 68 (switch), 22, 95
(walk), 47 (gun). E1M3 has two special-20 switches.

```c
static void act_raise_nextc(line_t *l, sector_t *s, bool fast) {
  (void)fast;
```

The header; only `fast` is unused.

```c
  if (add_mover(s, &s->floor, next_floor(s), 0.5f))
    s->fflat = l->front->fflat, s->special = 0, sector_sound(s, "PSTART");
```

If the floor starts moving to the next higher floor at 0.5 units per tic, take the
front floor flat of the trigger line, clear the sector special, and play `PSTART`.
The original: `plat->speed = PLATSPEED/2;`,
`sec->floorpic = sides[line->sidenum[0]].sector->floorpic;`,
`plat->high = P_FindNextHighestFloor(sec,sec->floorheight);` and `sec->special = 0;`
`[DOOM p_plats.c:186]` to `[DOOM p_plats.c:192]`, with the sound `sfx_stnmov`
`[DOOM p_plats.c:194]`.

```c
}
```

Close the function.

### act_lower_c

```c

/**
 * @brief Lower the floor to the lowest neighbour and take that neighbour's
 *        flat and special
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 774 and the documentation: lower to the lowest neighbour and take that
neighbour's flat and special. Rows: 37, 84. In the original this is `lowerAndChange`
`[DOOM p_floor.c:403]` to `[DOOM p_floor.c:438]`.

```c
static void act_lower_c(line_t *l, sector_t *s, bool fast) {
  float h = neighbor(s, false, false, s->floor);
  sector_t *model = floor_model(s, h);
```

The header. `h` is the lowest neighbouring floor (never above the sector's own floor).
`model` is a neighbour whose floor is exactly at `h` (Chapter 20's `floor_model`), the
sector to copy from, or `NULL`.

```c
  (void)l, (void)fast;
  if (add_mover(s, &s->floor, h, 1.0f) && model)
    s->fflat = model->fflat, s->special = model->special;
```

Both parameters unused. If the floor starts moving down to `h` at 1 unit per tic and a
model was found, copy the model's floor flat and its special. The original copies the
same two things, but only when the floor arrives: `floor->sector->special =
floor->newspecial; floor->sector->floorpic = floor->texture;`
`[DOOM p_floor.c:241]` to `[DOOM p_floor.c:243]`.

```c
}
```

Close the function.

Example: a sector at floor 48 with neighbours at 0 (nukage, special 5, flat `NUKAGE1`)
and 32. `h = 0`, `model` is the nukage sector; the floor sinks to 0 and becomes nukage,
special 5 included, so it now hurts like the pool next to it.

### act_ceil_high

```c

/**
 * @brief Raise the ceiling to the highest neighbouring ceiling
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 790 and the documentation: raise the ceiling to the highest neighbouring
ceiling. Row: 40.

```c
static void act_ceil_high(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  add_mover(s, &s->ceil, neighbor(s, true, true, s->ceil), 1.0f);
}
```

The header, the unused parameters, and the move: the ceiling (`&s->ceil`) to the
highest neighbouring ceiling, searched from the sector's own ceiling so it never goes
down, at 1 unit per tic. Close the function. The original's `raiseToHighest` targets
`P_FindHighestCeilingSurrounding(sec)` at `CEILSPEED` `[DOOM p_ceilng.c:233]` to
`[DOOM p_ceilng.c:237]`, a search that starts at 0 `[DOOM p_spec.c:412]`. For special
40 the original also lowers the floor (Chapter 20's table notes this).

### act_ceil_floor

```c

/**
 * @brief Lower the ceiling to the floor
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 802 and the documentation: lower the ceiling to the floor. Rows: 41, 43.

```c
static void act_ceil_floor(line_t *l, sector_t *s, bool fast) {
  (void)l, (void)fast;
  add_mover(s, &s->ceil, s->floor, 1.0f);
}
```

The ceiling moves down to the floor at 1 unit per tic, without `crush`: if something
is under it, `squashing` makes it wait. The original's `lowerToFloor` has
`ceiling->crush = false` `[DOOM p_ceilng.c:208]` and `bottomheight = sec->floorheight`
with no 8-unit gap `[DOOM p_ceilng.c:226]` to `[DOOM p_ceilng.c:228]`. Close the
function.

### act_ceil_8

```c

/**
 * @brief Lower the ceiling to 8 above the floor, crushing
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 814 and the documentation: lower the ceiling to 8 above the floor, crushing.
Rows: 44, 72.

```c
static void act_ceil_8(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->ceil, s->floor + 8.0f, 1.0f);
  (void)l, (void)fast;
```

The header, a mover that brings the ceiling down to `s->floor + 8.0f` at 1 unit per
tic, and the unused parameters.

```c
  if (m)
    m->crush = true;
}
```

If it started, set `crush`. It does not loop and has no wait, so it stops for good at
8 above the floor. Close the function.

In the original, `lowerAndCrush` sets the 8-unit gap `[DOOM p_ceilng.c:227]`,
`[DOOM p_ceilng.c:228]` but enters the `switch` at `case lowerAndCrush:`
`[DOOM p_ceilng.c:224]`, after the line `ceiling->crush = true;` of the crusher cases
`[DOOM p_ceilng.c:222]`, so its `crush` stays `false` from `[DOOM p_ceilng.c:208]`.
`P_ChangeSector` then runs with `crunch` false (`crushchange = crunch;`
`[DOOM p_map.c:1329]`) and no damage is dealt `[DOOM p_map.c:1298]`. kDOOM's special 44
does crush, as its name says.

### act_raise_crush

```c

/**
 * @brief Raise the floor to 8 below the ceiling, crushing
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 828 and the documentation: raise the floor to 8 below the ceiling, crushing.
Rows: 55, 65 (switch), 56, 94 (walk).

```c
static void act_raise_crush(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->floor, s->ceil - 8.0f, 1.0f);
  (void)l, (void)fast;
```

The header, a mover that brings the floor up to `s->ceil - 8.0f` at 1 unit per tic, and
the unused parameters. The original's target is the lower of the lowest neighbouring
ceiling and the sector's own ceiling, minus 8: `floor->floordestheight -=
(8*FRACUNIT)*(floortype == raiseFloorCrush);` `[DOOM p_floor.c:317]` to
`[DOOM p_floor.c:328]`. kDOOM uses the sector's own ceiling.

```c
  if (m)
    m->crush = true;
}
```

If it started, set `crush` (the original sets `floor->crush = true;`
`[DOOM p_floor.c:318]`). A monster standing on this floor is pushed toward the ceiling;
`squashing` sees its top above `ceil - speed`, holds the floor and hurts the monster 10
points every fourth tic until it dies. Close the function.

### act_crush_stop

```c
/**
 * @brief Stop every crusher with the linedef's tag
 *
 * @param l linedef
 * @param s unused
 * @param fast unused
 */
```

Line 935 above is the blank line after Chapter 23's `act_blink`. The documentation:
stop every crusher with the linedef's tag. `s` is unused because this kind is
`K_CRUSH_STOP`, equal to `K_ONCE` (Chapter 20), so `run_action` calls it once with a
`NULL` sector (`[kDOOM src/spec.c:1071]`, `[kDOOM src/spec.c:1072]`) instead of once per
tagged sector. Rows: 57, 74.

```c
static void act_crush_stop(line_t *l, sector_t *s, bool fast) {
  (void)s, (void)fast;
```

The header, and `s` and `fast` marked unused. This time `l` is used: its `tag` says
which crushers to stop.

```c
  for (int i = 0; i < MAX_MOVERS; ++i)
    if (movers[i].s && movers[i].crush && movers[i].s->tag == l->tag)
```

Walk all 128 movers. A mover is stopped if it is in use (`movers[i].s` not `NULL`), it
crushes, and its sector's tag equals the line's tag. The `&&` chain checks `s` before
reading `movers[i].s->tag`, so a free slot is never dereferenced `[C11 6.5.13]`.

```c
      movers[i].s->busy = false, movers[i].s = NULL;
}
```

Stop it the same way `arrive` finishes a mover: the sector is not busy any more and the
slot is free. The ceiling or floor stays where it is. Close the function. Line 949 after
it is blank; the teleport code of Chapter 24 follows.

The original freezes only active *ceilings* (`activeceilings`) with the tag, keeping
their direction in `olddirection` `[DOOM p_ceilng.c:314]` to `[DOOM p_ceilng.c:335]`,
and a later crusher line wakes them `[DOOM p_ceilng.c:190]`,
`[DOOM p_ceilng.c:291]` to `[DOOM p_ceilng.c:306]`. kDOOM stops every crushing mover,
including the crushing floors of `act_raise_crush`, and frees it; a later crusher line
starts a fresh `act_crush` mover whose `back` (the top of the cycle) is the height the
ceiling stopped at.

## How it fits

- These functions are entries of Chapter 24's `actions[]` array, at the index of their
  `K_*` kind, and are called through it by `run_action`: once per tagged sector for the
  normal kinds, once in all for `act_crush_stop`.
- Every one of them starts movement through `add_mover` and the targets come from
  Chapter 20's `neighbor`, `next_floor`, `shortest_lower`, `floor_model` and
  `other_sector`.
- The movers they create are run by Chapter 21's engine; `crush` and `loop` decide how
  `squashing` and `arrive` treat them.
- Changing `fflat` changes what Chapter 29 draws on the floor on the very next frame;
  changing `special` changes what Chapter 23's `floor_damage` and light effects do.
- The boss rules (`bosses`, Chapter 20) call `act_lower`, `act_raise_next` and
  `act_open` through the same table.

## Checkpoint

Build and run:

```sh
make
make run
```

- On E1M1, find the special-36 line (turbo lower to the highest neighbouring floor + 8,
  see Chapter 20's checkpoint table) and watch the floor drop fast.
- On E1M2 (`kdoom -iwad wad/doom1.wad -warp 1 2`) find the donut switch (special 9):
  the pillar sinks and the ring of liquid rises to the outer floor and takes its flat.
- On E1M3 (`-warp 1 3`) the special-8 line builds a staircase, and the special-20
  switches raise a floor slowly with the trigger line's flat.

To try the crushers and the ceiling actions, make a test map as in `TUTORIAL.md`
section 6.9 ("A switch that opens something"): a switch line with a special and a tag,
and a tagged sector. Use special 49 (crusher), then special 57 on a walk-over line with
the same tag to stop it; special 7 with a row of sectors sharing one floor flat for
stairs; special 9 around a pillar for a donut. Stand under the crusher with god mode
off and watch your health drop by 10 every fourth tic.

You can now:

- say for any floor or ceiling special which plane moves, to where and how fast;
- explain the crush rule and the stair-search rule;
- describe where kDOOM's behaviour differs from the original and why it matters for a
  map.

## Exercises

1. A sector with floor 16 and ceiling 128 has neighbours with floors 0, 40 and 64 and
   ceilings 96, 128 and 160. What heights do specials 23, 19, 36, 5, 18, 40, 41 and 44
   move it to?
2. Why does `act_stairs` need `!s->busy` in its loop condition when `next_stair` already
   skips busy sectors?
3. How many tics does a fast crusher (special 77) need for one full cycle in a sector
   with floor 0 and ceiling 128?
4. A crusher started by special 73 is stopped by special 74 when its ceiling is at 40,
   with floor 0 and a starting ceiling of 128. Special 73 is then crossed again. Between
   which heights does the new crusher move?
5. Why does `raise_by` use `&&` and not two separate `if` statements?
6. What does `act_donut` do if the pillar sector has no neighbours at all?
7. Rewrite `act_raise_512` without `raise_by`, calling `add_mover` directly. Is the
   result the same?
8. In `act_crush`, what would happen if `wait` were left at 0?

## Answers

1. 23 (lowest floor, from 16): 0. 19 (highest floor): 64. 36 (highest + 8): 72. 5
   (lowest ceiling, at most own ceiling): 96. 18 (next higher floor): 40. 40 (ceiling to
   highest ceiling, from 128): 160. 41 (ceiling to floor): 16. 44 (ceiling to floor + 8):
   24.
2. The first step is passed in by `run_action` and has not been checked by
   `next_stair`: if the tagged sector itself is already moving, the loop must not start
   at all. The test also ends the loop when `next_stair` returns `NULL` (the `s &&`
   part).
3. Down from 128 to 8 at 2 per tic: 120 units, 60 tics; one tic waiting; up 60 tics;
   one tic waiting: 122 tics.
4. `add_mover` stores the current ceiling, 40, in `back`, and the target is the floor +
   8 = 8. So the new crusher moves between 8 and 40, not 8 and 128.
5. `add_mover(...) && change` evaluates `add_mover` first, and the flat change only
   happens if it returned a mover and `change` is not `NULL`; `&&` stops at the first
   false operand `[C11 6.5.13]`. One condition keeps the function to one statement in the
   `if`, and the flat is never changed for a sector that did not start moving.
6. `other_sector(s, NULL)` returns `NULL`, so `ring` is `NULL`, `out` is `NULL`, and the
   function returns at line 696 without doing anything.
7. `add_mover(s, &s->floor, s->floor + 512.0f, 1.0f);` after `(void)l, (void)fast;`.
   Yes: `raise_by` with `change == NULL` does exactly this and nothing else.
8. `arrive` would see `m->wait` as 0 and finish the mover at the bottom: the ceiling
   would come down to floor + 8 once and stay there, like `act_ceil_8`. `wait = 1` is
   what keeps the `loop` crusher cycling.

> **Next:** [Chapter 23 - Lights and Sector Effects](chapter-23-lights-and-sector-effects.md)
