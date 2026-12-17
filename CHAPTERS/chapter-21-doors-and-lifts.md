# Chapter 21 - Movers: Doors and Lifts

> **Before you start:** [Chapter 20 - spec.h and the Specials Table](chapter-20-specials-table.md)
>
> **Goal:** write the mover engine that moves every floor and ceiling one tic at a
> time, and on top of it every door and lift action.
>
> **Files:** `src/spec.c` lines 328-470 and 843-886.

## What you'll build

Chapter 20 gave you `mover_t`, a record that says "move this plane toward this height
at this speed", and `add_mover`, which starts one. Nothing moves yet. In this chapter
you write:

- **The mover engine**: five small functions. `turn_back` reverses a mover,
  `arrive` decides what happens at the target, `step_mover` moves the plane one tic,
  `squashing` decides what happens when something is in the way, and `run_mover` ties
  them together. `spec_tick` (Chapter 24) calls `run_mover` for every busy slot, 35
  times a second.
- **Doors**: `door`, the shared door logic, and the actions `act_door` (open, wait,
  close), `act_open` (open and stay open), `act_close` (close and stay closed) and
  `act_close30` (close, wait 30 seconds, open again).
- **Lifts**: `act_lift` (lower, wait, rise), `act_perpetual` (go up and down forever)
  and `act_plat_stop` (stop a perpetual lift).

Every action has the `action_fn` signature from Chapter 20:
`void act_x(line_t *l, sector_t *s, bool fast)`. `l` is the linedef that was triggered,
`s` is the sector to act on, and `fast` is the row's fast column.

## New idea: one small state machine for every moving plane

### The states

A **state machine** is a thing that is always in exactly one of a few named states and
moves between them on events. A kDOOM mover has three states, read from its fields:

| State | How you can tell | What happens each tic |
|-------|------------------|-----------------------|
| Moving | `timer == 0` | step `*h` toward `to`, unless something is in the way |
| Waiting | `timer > 0` | count `timer` down; at 0, turn back |
| Finished | `s == NULL` | nothing; the slot is free |

The transitions:

```
             add_mover
                 |
                 v
   +-------> [ Moving ] ---- reached `to` ----> arrive()
   |             |                                 |
   |       blocked by an object             wait && (loop || !returned)?
   |             |                           yes |               | no
   |     crusher: hurt it, hold              v                   v
   |     door or waiting plane:          [ Waiting ]        [ Finished ]
   |       turn_back, returned = false        |
   |     other: hold                          | timer reaches 0
   |                                          v
   +-------------------------------------- turn_back()
```

`turn_back` swaps `to` and `back`. So a door that opened (`to` = top, `back` = closed)
waits, turns back (`to` = closed, `back` = top), closes, and on arriving finds
`returned` already `true`, so it finishes. A crusher or perpetual lift has `loop`
set, so it never finishes.

### How the original Doom did it

The original has a separate **thinker function** for each family:

- `T_VerticalDoor` for doors `[DOOM p_doors.c:63]`, with a `direction` field that is
  `0` waiting, `2` initial wait, `-1` down and `1` up `[DOOM p_doors.c:69]`,
  `[DOOM p_doors.c:99]`, `[DOOM p_doors.c:118]`, `[DOOM p_doors.c:168]`.
- `T_PlatRaise` for lifts `[DOOM p_plats.c:52]`, with a `status` of `up`, `down`,
  `waiting` or `in_stasis` `[DOOM p_spec.h:262]` to `[DOOM p_spec.h:269]`.
- `T_MoveFloor` `[DOOM p_floor.c:209]` and `T_MoveCeiling` `[DOOM p_ceilng.c:52]`.

All four call `T_MovePlane` `[DOOM p_floor.c:49]`, which moves the plane by `speed`,
snaps it to the destination when the next step would pass it, and returns `ok`,
`crushed` or `pastdest` `[DOOM p_spec.h:602]` to `[DOOM p_spec.h:608]`. For example,
a ceiling going down:

```c
	    if (sector->ceilingheight - speed < dest)
	    {
		lastpos = sector->ceilingheight;
		sector->ceilingheight = dest;
```

(`[DOOM p_floor.c:135]` to `[DOOM p_floor.c:138]`.) Each thinker then switches on its
*type* to decide what `pastdest` and `crushed` mean for it. kDOOM replaces the types
with four flags in the mover (`wait`, `door`, `crush`, `loop`) and one shared set of
rules.

### The door rules

From `p_doors.c`, the behaviour kDOOM reproduces:

- A door opens to 4 units below the lowest neighbouring ceiling:
  `door->topheight = P_FindLowestCeilingSurrounding(sec);` and
  `door->topheight -= 4*FRACUNIT;` `[DOOM p_doors.c:497]`, `[DOOM p_doors.c:498]`.
- It moves at `VDOORSPEED` (2), blazing doors at `VDOORSPEED*4` (8)
  `[DOOM p_doors.c:465]`, `[DOOM p_doors.c:487]`.
- A raise door waits `VDOORWAIT` (150 tics) at the top `[DOOM p_doors.c:466]`,
  `[DOOM p_doors.c:180]` to `[DOOM p_doors.c:182]`, then goes down with the close
  sound `[DOOM p_doors.c:81]` to `[DOOM p_doors.c:84]`.
- A closing door that hits something goes back up with the open sound
  `[DOOM p_doors.c:159]` to `[DOOM p_doors.c:163]`.
- Using a manual raise door that is going down sends it back up; using it while it
  is open or opening sends it down at once, but only for the player: "bad guys never
  close doors" `[DOOM p_doors.c:426]` to `[DOOM p_doors.c:434]`.
- "Close 30 then open" waits `35*30` tics at the bottom `[DOOM p_doors.c:142]` to
  `[DOOM p_doors.c:145]` and then opens `[DOOM p_doors.c:87]` to
  `[DOOM p_doors.c:91]`.

### The lift rules

From `p_plats.c`:

- A lift ("down, wait, up, stay") goes down to the lowest neighbouring floor; if every
  neighbour is higher, the target stays at its own floor: `if (plat->low >
  sec->floorheight) plat->low = sec->floorheight;` `[DOOM p_plats.c:209]` to
  `[DOOM p_plats.c:212]`.
- It moves at `PLATSPEED * 4` = 4, blazing `PLATSPEED * 8` = 8, and waits
  `35*PLATWAIT` = 105 tics `[DOOM p_plats.c:208]`, `[DOOM p_plats.c:215]`,
  `[DOOM p_plats.c:221]`.
- Coming up, if something is in the way and the lift does not crush, it goes back down
  and waits again `[DOOM p_plats.c:73]` to `[DOOM p_plats.c:79]`.
- A perpetual lift moves between the lowest and highest neighbouring floors at
  `PLATSPEED` (1), waiting 105 tics at each end `[DOOM p_plats.c:233]` to
  `[DOOM p_plats.c:249]`.
- "Stop" freezes perpetual lifts with the line's tag `[DOOM p_plats.c:273]` to
  `[DOOM p_plats.c:286]`.

### Worked example: one door, tic by tic

A door sector with floor 0, ceiling 0 (closed), lowest neighbouring ceiling 72. The
player presses use on its special-1 line.

- `door` computes `top = 72 - 4 = 68` and calls `add_mover(s, &s->ceil, 68, 2.0f)`:
  `to = 68`, `back = 0`, `speed = 2`. Then `wait = 150`, `door = true`.
- Tics 1-33: the ceiling goes 2, 4, ..., 66.
- Tic 34: the distance left is 2, not more than the speed, so the ceiling snaps to 68
  and `arrive` runs: `wait` is 150 and `returned` is `false`, so `timer = 150`,
  `returned = true`.
- Tics 35-184: `timer` counts 149, 148, ..., 0. On the tic it reaches 0, `turn_back`
  swaps: `to = 0`, `back = 68`, and plays `DORCLS`.
- Tics 185-218: the ceiling goes 66, 64, ..., 0. On arriving, `returned` is `true`,
  so the mover finishes and frees its slot.

Total: 218 tics, about 6.2 seconds at 35 tics per second.

## The code

### src/spec.c lines 328-339: turn_back

```c
/**
 * @brief Reverse a mover toward where it came from
 *
 * @param m mover
 */
static void turn_back(mover_t *m) {
  float t = m->to;
  m->to = m->back;
  m->back = t;
  if (m->door)
    sector_sound(m->s, m->to > m->back ? "DOROPN" : "DORCLS");
}
```

### src/spec.c lines 341-351: arrive

```c
/**
 * @brief Mover reached its target: wait, or finish
 *
 * @param m mover
 */
static void arrive(mover_t *m) {
  if (m->wait && (m->loop || !m->returned))
    m->timer = m->wait, m->returned = true;
  else
    m->s->busy = false, m->s = NULL;
}
```

### src/spec.c lines 353-364: step_mover

```c
/**
 * @brief Move a plane one tick toward its target
 *
 * @param m mover
 */
static void step_mover(mover_t *m) {
  float d = m->to - *m->h;
  *m->h = fabsf(d) <= m->speed ? m->to
                               : *m->h + (d > 0 ? m->speed : -m->speed);
  if (*m->h == m->to)
    arrive(m);
}
```

### src/spec.c lines 366-384: squashing

```c
/**
 * @brief Handle a lowering ceiling or rising floor meeting something in the
 *        way
 *
 * Doors and lifts turn back, crushers hurt what is caught, other floors and
 * ceilings wait.
 *
 * @param m mover
 * @return true if the move is held back this tick
 */
static bool squashing(mover_t *m) {
  bool closing = m->h == &m->s->ceil ? m->to < *m->h : m->to > *m->h;
  mobj_t *o = closing ? victim(m->s, m->s->ceil - m->speed) : NULL;
  if (o && m->crush && g_tic % 4 == 0)
    mobj_damage(o, NULL, 10);
  else if (o && !m->crush && (m->door || m->wait))
    turn_back(m), m->returned = false;
  return o != NULL;
}
```

### src/spec.c lines 386-396: run_mover

```c
/**
 * @brief Run one mover for a tick
 *
 * @param m mover
 */
static void run_mover(mover_t *m) {
  if (m->timer > 0 && --m->timer == 0)
    turn_back(m);
  else if (m->timer == 0 && !squashing(m))
    step_mover(m);
}
```

### src/spec.c lines 398-417: door

```c
/**
 * @brief Open a door and optionally close it again
 *
 * Using a closing door reopens it. The player (never a monster) can close
 * an open, waiting door early, like the original.
 *
 * @param s door sector
 * @param fast blazing speed
 * @param wait ticks to stay open, 0 to stay open for good
 */
static void door(sector_t *s, bool fast, int wait) {
  mover_t *m = find_mover(s);
  float top = neighbor(s, true, false, 32767.0f) - 4.0f;
  if (m && m->door && m->to < m->back)
    turn_back(m), m->returned = false;
  else if (m && m->door && wait && activator == g_player.mo)
    turn_back(m), m->returned = true, m->timer = 0;
  else if (!m && (m = add_mover(s, &s->ceil, top, fast ? 8.0f : 2.0f)))
    m->door = true, m->wait = wait, sector_sound(s, "DOROPN");
}
```

### src/spec.c lines 419-429: act_door

```c
/**
 * @brief Door that opens, waits and closes
 *
 * @param l linedef
 * @param s sector
 * @param fast blazing speed
 */
static void act_door(line_t *l, sector_t *s, bool fast) {
  (void)l;
  door(s, fast, 150);
}
```

### src/spec.c lines 431-441: act_open

```c
/**
 * @brief Door that opens and stays open
 *
 * @param l linedef
 * @param s sector
 * @param fast blazing speed
 */
static void act_open(line_t *l, sector_t *s, bool fast) {
  (void)l;
  door(s, fast, 0);
}
```

### src/spec.c lines 443-455: act_close

```c
/**
 * @brief Door that closes and stays closed
 *
 * @param l linedef
 * @param s sector
 * @param fast blazing speed
 */
static void act_close(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->ceil, s->floor, fast ? 8.0f : 2.0f);
  (void)l;
  if (m)
    m->door = true, sector_sound(s, "DORCLS");
}
```

### src/spec.c lines 457-470: act_lift

```c
/**
 * @brief Lift: lower to the lowest neighbour, wait, come back up
 *
 * @param l linedef
 * @param s sector
 * @param fast blazing speed
 */
static void act_lift(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->floor, neighbor(s, false, false, s->floor),
                         fast ? 8.0f : 4.0f);
  (void)l;
  if (m)
    m->wait = 105, sector_sound(s, "PSTART");
}
```

### src/spec.c lines 843-858: act_perpetual

```c
/**
 * @brief Perpetual lift: move between the lowest and highest neighbouring
 *        floors forever, waiting 3 seconds at each end
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_perpetual(line_t *l, sector_t *s, bool fast) {
  float lo = fminf(neighbor(s, false, false, s->floor), s->floor);
  mover_t *m = add_mover(s, &s->floor, lo, 1.0f);
  (void)l, (void)fast;
  if (m)
    m->back = fmaxf(neighbor(s, false, true, s->floor), s->floor),
    m->wait = 105, m->loop = true, sector_sound(s, "PSTART");
}
```

### src/spec.c lines 860-872: act_plat_stop

```c
/**
 * @brief Stop a perpetual lift where it is
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_plat_stop(line_t *l, sector_t *s, bool fast) {
  mover_t *m = find_mover(s);
  (void)l, (void)fast;
  if (m && m->loop && !m->crush)
    m->s->busy = false, m->s = NULL;
}
```

### src/spec.c lines 874-886: act_close30

```c
/**
 * @brief Close a door, wait 30 seconds, then open it again
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
static void act_close30(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->ceil, s->floor, 2.0f);
  (void)l, (void)fast;
  if (m)
    m->door = true, m->wait = 30 * TICRATE, sector_sound(s, "DORCLS");
}
```

Between these listings: lines 472-841 are the floor and ceiling actions of Chapter 22
(with the light actions and helpers of Chapters 20 and 23 among them). Lines 888-934
(the light actions) are Chapter 23.

## Line by line

### turn_back

```c

/**
 * @brief Reverse a mover toward where it came from
 *
 * @param m mover
 */
```

Line 327 is the blank line after `victim` (Chapter 20). The Doxygen comment says what
the function does: reverse a mover toward where it came from.

```c
static void turn_back(mover_t *m) {
  float t = m->to;
```

`static void turn_back(mover_t *m)`: takes a pointer to the mover to change. `t` saves
the current target, because the next line overwrites it.

```c
  m->to = m->back;
  m->back = t;
```

The classic three-step swap: `to` becomes the old `back`, `back` becomes the saved old
`to`. Each `=` stores the right side into the left `[C11 6.5.16.1]`. Example: a door
waiting at the top has `to = 68, back = 0`; after the swap `to = 0, back = 68`.

```c
  if (m->door)
    sector_sound(m->s, m->to > m->back ? "DOROPN" : "DORCLS");
```

Only doors make a sound here. After the swap, `m->to > m->back` means the new target
is higher than the place it now remembers, so the door is now opening: play `DOROPN`.
Otherwise it is closing: `DORCLS`. The conditional operator picks one of the two string
literals `[C11 6.5.15]`. Lifts and crushers turn silently in kDOOM; the original plays
`sfx_pstart` when a lift turns (`[DOOM p_plats.c:126]`).

```c
}
```

The closing brace ends the function body.

### arrive

```c

/**
 * @brief Mover reached its target: wait, or finish
 *
 * @param m mover
 */
```

Blank line 340, then the documentation: the mover reached its target, so it either
waits or finishes.

```c
static void arrive(mover_t *m) {
  if (m->wait && (m->loop || !m->returned))
```

The header, then the test. The mover waits if it has a wait time (`m->wait` is
non-zero) **and** either it loops forever or it has not turned back yet. `&&` binds
tighter than `||`, so the parentheses are needed to group `m->loop || !m->returned`
before the `&&` `[C11 6.5.13]`, `[C11 6.5.14]`.

```c
    m->timer = m->wait, m->returned = true;
```

Start waiting: set the countdown to the wait time and mark that it has turned (it
will turn back when the timer ends). The two assignments are joined by the **comma
operator**: the left side is evaluated and its value thrown away, then the right side
`[C11 6.5.17]` (paragraph 2). Assignment binds tighter than the comma, so this is
`(m->timer = m->wait), (m->returned = true)`. kDOOM uses the comma so that each
`if` branch stays a single statement without braces.

```c
  else
    m->s->busy = false, m->s = NULL;
}
```

Otherwise the move is over: clear the sector's `busy` flag so new actions can start on
it, and set `m->s` to `NULL`, which frees the slot. The order matters: `m->s->busy`
must be written while `m->s` still points at the sector. The comma guarantees the left
side is finished first (there is a sequence point between them `[C11 6.5.17]`). This
matches the original's `sec->specialdata = NULL` plus `P_RemoveThinker`, for example
`[DOOM p_doors.c:138]`, `[DOOM p_doors.c:139]`.

Three cases to check the rule:

| Mover | `wait` | `loop` | `returned` | Result |
|-------|--------|--------|------------|--------|
| Door opening (first arrival) | 150 | false | false | wait 150 |
| Door closing (second arrival) | 150 | false | true | finish |
| Open-stay door | 0 | false | false | finish |
| Crusher at either end | 1 | true | any | wait 1 |

### step_mover

```c

/**
 * @brief Move a plane one tick toward its target
 *
 * @param m mover
 */
```

Blank line 352 and the documentation: move a plane one tic toward its target.

```c
static void step_mover(mover_t *m) {
  float d = m->to - *m->h;
```

The header, then `d`, the signed distance still to go: positive if the target is
above, negative if below. `*m->h` reads the height through the pointer; `->` binds
tighter than `*`, so it is `*(m->h)` `[C11 6.5.2.3]`, `[C11 6.5.3.2]`.

```c
  *m->h = fabsf(d) <= m->speed ? m->to
                               : *m->h + (d > 0 ? m->speed : -m->speed);
```

One assignment split over two lines. If the distance left, `fabsf(d)` (absolute value
`[C11 7.12.7.2]`), is no more than one step, jump exactly to the target. Otherwise
move one step in the direction of the target: `d > 0 ? m->speed : -m->speed`. The unary
minus negates the speed `[C11 6.5.3.3]`. This is the same "snap when the next step
would pass the destination" rule as `T_MovePlane` (`[DOOM p_floor.c:135]` to
`[DOOM p_floor.c:138]`), except that kDOOM works out the direction itself, so one
mover can go up or down.

```c
  if (*m->h == m->to)
    arrive(m);
}
```

If the plane is now exactly at the target, call `arrive`. Because the previous line
assigned `m->to` itself, the exact `==` comparison is reliable `[C11 6.5.9]`. Close
the function.

Example: a lift at 64 going to 0 at 4 per tic. Tic 1: `d = -64`, `|d| > 4`, so
`64 + (-4) = 60`. ... Tic 16: `d = -4`, `|d| <= 4`, so the floor snaps to 0 and
`arrive` runs.

### squashing

```c

/**
 * @brief Handle a lowering ceiling or rising floor meeting something in the
 *        way
 *
 * Doors and lifts turn back, crushers hurt what is caught, other floors and
 * ceilings wait.
 *
 * @param m mover
 * @return true if the move is held back this tick
 */
```

Blank line 365, then a longer Doxygen comment. `@brief` runs over two lines. The
paragraph after it summarises the rule: doors and lifts turn back, crushers hurt, other
floors and ceilings wait. `@return` says `true` means "do not move this tic".

```c
static bool squashing(mover_t *m) {
  bool closing = m->h == &m->s->ceil ? m->to < *m->h : m->to > *m->h;
```

The header. `closing` is `true` when the plane is moving toward the other plane: a
ceiling going down (`m->to < *m->h`) or a floor going up (`m->to > *m->h`). Which one
it is depends on whether `m->h` points at this sector's ceiling:
`m->h == &m->s->ceil` compares two addresses `[C11 6.5.9]`. Only a closing plane can
squash anything.

```c
  mobj_t *o = closing ? victim(m->s, m->s->ceil - m->speed) : NULL;
```

If closing, look for a victim: something in the sector whose top is above
`m->s->ceil - m->speed`. For a ceiling coming down, that is where the ceiling will be
after this tic's step. For a floor going up, objects stand on the floor, so an object
of height `H` on the floor at `f` sticks above `ceil - speed` exactly when
`f + speed + H > ceil`: when the floor's next step would push it into the ceiling.
One test covers both cases. If not closing, `o` is `NULL`.

```c
  if (o && m->crush && g_tic % 4 == 0)
    mobj_damage(o, NULL, 10);
```

A crusher with something under it hurts it, but only on tics where `g_tic % 4 == 0`
(the remainder after dividing by 4 is 0 `[C11 6.5.5]`), that is every fourth tic, for
10 damage. This is the original's `if (crushchange && !(leveltime&3) )` and
`P_DamageMobj(thing,NULL,NULL,10);` `[DOOM p_map.c:1298]`, `[DOOM p_map.c:1300]`
(`leveltime&3` is 0 exactly when `leveltime % 4` is 0). `mobj_damage` takes the target,
the source (none here) and the amount (`[kDOOM src/mobj.h:121]`). At 10 damage every 4
tics a 100-health player trapped under a crusher dies in 40 tics, a little over a
second.

```c
  else if (o && !m->crush && (m->door || m->wait))
    turn_back(m), m->returned = false;
```

Otherwise, if something is in the way and the mover is not a crusher, but is a door or
has a wait (a lift), turn back and clear `returned`. Clearing `returned` means the
mover will wait again when it reaches the place it now heads for: a door that bounced
back up waits its 150 tics at the top again, and a lift that bounced back down waits
105 tics at the bottom again, like the original lift that sets `plat->count =
plat->wait; plat->status = down;` `[DOOM p_plats.c:75]`, `[DOOM p_plats.c:76]`.

```c
  return o != NULL;
}
```

Return `true` if anything was in the way. Every closing plane with an object under it
holds still this tic: a crusher holds while it hurts, a door or lift has just turned
around and will move next tic, and any other floor or ceiling simply waits until the
object moves away. Close the function.

### run_mover

```c

/**
 * @brief Run one mover for a tick
 *
 * @param m mover
 */
```

Blank line 385 and the documentation: run one mover for one tic.

```c
static void run_mover(mover_t *m) {
  if (m->timer > 0 && --m->timer == 0)
    turn_back(m);
```

The header. If the mover is waiting (`timer > 0`), count down with `--m->timer`, which
subtracts 1 and gives the new value `[C11 6.5.3.1]`. If that new value is 0, the wait
is over: turn back. Because `&&` evaluates its right side only when the left is true
`[C11 6.5.13]` (paragraph 4), a mover with `timer == 0` is never decremented to -1.

```c
  else if (m->timer == 0 && !squashing(m))
    step_mover(m);
}
```

Otherwise, if the mover is not waiting and nothing is in the way, step it. When
`timer` is still above 0 after the decrement, both conditions are false and nothing
else happens this tic. Note that the tic on which the timer reaches 0 only turns the
mover; it starts moving on the next tic. Close the function.

### door

```c

/**
 * @brief Open a door and optionally close it again
 *
 * Using a closing door reopens it. The player (never a monster) can close
 * an open, waiting door early, like the original.
 *
 * @param s door sector
 * @param fast blazing speed
 * @param wait ticks to stay open, 0 to stay open for good
 */
```

Blank line 397, then the documentation of the shared door logic. It also states the two
special cases: using a closing door reopens it, and the player can close an open,
waiting door early. `wait` is the time to stay open, 0 for "stay open for good".

```c
static void door(sector_t *s, bool fast, int wait) {
```

The header: the door sector, the fast flag and the wait.

```c
  mover_t *m = find_mover(s);
  float top = neighbor(s, true, false, 32767.0f) - 4.0f;
```

`m` is the mover already moving this sector, if any. `top` is where the door opens to:
the lowest neighbouring ceiling minus 4. `neighbor(s, true, false, 32767.0f)` starts
at 32767 so that any neighbour's ceiling is lower; the result is the original's
`P_FindLowestCeilingSurrounding(sec)` followed by `door->topheight -= 4*FRACUNIT;`
`[DOOM p_doors.c:497]`, `[DOOM p_doors.c:498]`. The 4 units leave a lip so the door
texture does not vanish completely into the ceiling.

```c
  if (m && m->door && m->to < m->back)
    turn_back(m), m->returned = false;
```

Case 1: the sector already has a door mover and it is closing. A closing door has its
target below its return point (`m->to < m->back`). Turn it back up (with the open sound,
from `turn_back`) and clear `returned` so it waits again at the top. This is the
original's `if (door->direction == -1) door->direction = 1; // go back up`
`[DOOM p_doors.c:426]`, `[DOOM p_doors.c:427]`.

```c
  else if (m && m->door && wait && activator == g_player.mo)
    turn_back(m), m->returned = true, m->timer = 0;
```

Case 2: the door is opening or waiting at the top, it is a door that would close by
itself (`wait` is not 0), and the one who pressed use is the player (`activator` is the
object that triggered the special, Chapter 20; `g_player.mo` is the player's body).
Turn it back down now: `turn_back` plays the close sound, `returned = true` makes it
finish when it reaches the bottom, and `timer = 0` cancels any wait still running. A
monster never gets here: "JDC: bad guys never close doors"
`[DOOM p_doors.c:430]`, `[DOOM p_doors.c:431]`.

```c
  else if (!m && (m = add_mover(s, &s->ceil, top, fast ? 8.0f : 2.0f)))
```

Case 3: no mover on this sector. `(m = add_mover(...))` assigns the new mover (or
`NULL`) to `m`, and the value of an assignment expression is the value stored
`[C11 6.5.16]` (paragraph 3), so the `if` tests it. The extra parentheses make clear
that `=` is meant, not `==`. The mover moves the ceiling (`&s->ceil`) to `top` at 8
units per tic if `fast`, else 2: `VDOORSPEED` and `VDOORSPEED*4`
`[DOOM p_spec.h:364]`, `[DOOM p_doors.c:487]`.

```c
    m->door = true, m->wait = wait, sector_sound(s, "DOROPN");
}
```

Mark it as a door, store the wait, and play the open sound from the sector. Three
expressions joined by commas; the last one is a call to a `void` function, which is
allowed as the right operand of a comma `[C11 6.5.17]`. If `m` exists but is not a door
(the sector is moving as a lift or floor), none of the three cases applies and nothing
happens. Close the function.

The original plays a different sound, `sfx_bdopn`, for blazing doors
`[DOOM p_doors.c:442]` to `[DOOM p_doors.c:444]`; kDOOM uses `DOROPN` for all doors.
In the original only manual door lines reverse a moving door; tagged door actions skip
a sector that already moves (`[DOOM p_doors.c:278]`, `[DOOM p_doors.c:279]`). In kDOOM
every door action goes through `door`, so a switch or walk-over raise door also
reverses a closing door.

### act_door

```c

/**
 * @brief Door that opens, waits and closes
 *
 * @param l linedef
 * @param s sector
 * @param fast blazing speed
 */
```

Blank line 418 and the documentation of the "open, wait, close" door, used by the `U`,
`S` and `W` rows of kind `K_DOOR` (1, 26-28, 117, 29, 63, 111, 114, 4, 90, 108, 105).

```c
static void act_door(line_t *l, sector_t *s, bool fast) {
  (void)l;
```

The header has the `action_fn` signature. `(void)l;` casts the unused parameter `l` to
`void`: the value is evaluated and thrown away `[C11 6.3.2.2]`. It does nothing at run
time, but it tells the compiler the parameter is unused on purpose, so
`-Wall -Wextra` does not warn.

```c
  door(s, fast, 150);
}
```

Run the door logic with a wait of 150 tics, the original's `#define VDOORWAIT 150`
`[DOOM p_spec.h:365]`. Close the function.

### act_open

```c

/**
 * @brief Door that opens and stays open
 *
 * @param l linedef
 * @param s sector
 * @param fast blazing speed
 */
```

Blank line 430 and the documentation: a door that opens and stays open (`K_OPEN`: 31-34,
118, 103, 61, 112, 115, 99, 133-137, 2, 86, 109, 106, 46).

```c
static void act_open(line_t *l, sector_t *s, bool fast) {
  (void)l;
  door(s, fast, 0);
}
```

The same as `act_door` with a wait of 0. With `wait == 0`, `arrive` finishes the mover
at the top, so the door stays open. Case 2 of `door` needs `wait` to be non-zero, so
pressing use again does not close an open-stay door. Close the function.

### act_close

```c

/**
 * @brief Door that closes and stays closed
 *
 * @param l linedef
 * @param s sector
 * @param fast blazing speed
 */
```

Blank line 442 and the documentation: a door that closes and stays closed (`K_CLOSE`:
50, 42, 113, 116, 3, 75, 110, 107).

```c
static void act_close(line_t *l, sector_t *s, bool fast) {
```

The header.

```c
  mover_t *m = add_mover(s, &s->ceil, s->floor, fast ? 8.0f : 2.0f);
  (void)l;
```

Start moving the ceiling down to the floor, fast (8) or normal (2). The declaration
with its initializer comes first, then `(void)l;`, because kDOOM puts declarations at
the top of a body. The original closes to the floor too: the door's down movement uses
`door->sector->floorheight` as its destination `[DOOM p_doors.c:120]` to
`[DOOM p_doors.c:123]`, and blazing close is `VDOORSPEED * 4` `[DOOM p_doors.c:300]`.

```c
  if (m)
    m->door = true, sector_sound(s, "DORCLS");
}
```

If the mover started, mark it as a door (so it reacts to things under it and to door
lines) and play the close sound. Close the function.

Because `door` is set and `wait` is 0, a closing `act_close` door that hits something
turns back up (`squashing`, lines 381-382) and then finishes at the top: it ends open.
The original never sends a "close" door back up: `case close: // DO NOT GO BACK UP!`
`[DOOM p_doors.c:155]` to `[DOOM p_doors.c:157]`.

### act_lift

```c

/**
 * @brief Lift: lower to the lowest neighbour, wait, come back up
 *
 * @param l linedef
 * @param s sector
 * @param fast blazing speed
 */
```

Blank line 456 and the documentation: lower to the lowest neighbour, wait, come back up
(`K_LIFT`: 21, 62, 122, 123, 10, 88, 121, 120).

```c
static void act_lift(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->floor, neighbor(s, false, false, s->floor),
                         fast ? 8.0f : 4.0f);
```

The header, and one declaration split over two lines. The mover moves the floor
(`&s->floor`) to the lowest neighbouring floor, starting from the sector's own floor so
the target is never above it (Chapter 20 showed why), at 8 if fast, else 4.
`add_mover` stores the current floor in `back`, which is where the lift comes back to,
the original's `plat->high = sec->floorheight;` `[DOOM p_plats.c:214]`.

```c
  (void)l;
```

Mark `l` as unused.

```c
  if (m)
    m->wait = 105, sector_sound(s, "PSTART");
}
```

If it started, set the wait to 105 tics (`35*PLATWAIT`, 3 seconds,
`[DOOM p_plats.c:215]`) and play `PSTART`, as the original does on starting
`[DOOM p_plats.c:217]`. Close the function.

The lift's life: down at 4 per tic, arrive (`wait` 105, `returned` false, so wait),
turn back up, arrive (`returned` true, so finish). If, while the lift rises, an object
on it would be pushed into the ceiling, `squashing` turns it back down and clears
`returned`, so it waits another 105 tics at the bottom and tries again.

### act_perpetual

```c

/**
 * @brief Perpetual lift: move between the lowest and highest neighbouring
 *        floors forever, waiting 3 seconds at each end
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Line 842 is the blank line after `act_raise_crush` (Chapter 22). The documentation:
a perpetual lift between the lowest and highest neighbouring floors, waiting 3
seconds at each end (`K_PERPETUAL`: 53, 87). `@brief` runs over two lines.

```c
static void act_perpetual(line_t *l, sector_t *s, bool fast) {
  float lo = fminf(neighbor(s, false, false, s->floor), s->floor);
```

The header, then `lo`, the bottom of the cycle: the lowest neighbouring floor, never
above the sector's own floor. `neighbor` already starts at `s->floor`, so the `fminf`
with `s->floor` only restates the rule of the original,
`if (plat->low > sec->floorheight) plat->low = sec->floorheight;`
`[DOOM p_plats.c:237]`, `[DOOM p_plats.c:238]`.

```c
  mover_t *m = add_mover(s, &s->floor, lo, 1.0f);
  (void)l, (void)fast;
```

Start moving the floor down to `lo` at 1 unit per tic (`PLATSPEED`,
`[DOOM p_plats.c:234]`); the `fast` flag is not used, as no perpetual lift is fast. Mark
`l` and `fast` as unused in one statement, two casts joined by a comma.

```c
  if (m)
    m->back = fmaxf(neighbor(s, false, true, s->floor), s->floor),
    m->wait = 105, m->loop = true, sector_sound(s, "PSTART");
```

If it started, set four things in one comma expression over two lines. `back` becomes
the top of the cycle: the highest neighbouring floor, never below the sector's own
floor (`[DOOM p_plats.c:240]` to `[DOOM p_plats.c:243]`). This replaces the `back` that
`add_mover` set to the current floor. `wait` is 105 tics (`[DOOM p_plats.c:245]`),
`loop` is `true` so `arrive` always waits and the mover never finishes, and `PSTART`
plays.

```c
}
```

Close the function.

The original picks the first direction at random, `plat->status = P_Random()&1;`
`[DOOM p_plats.c:246]`; kDOOM always goes down first.

### act_plat_stop

```c

/**
 * @brief Stop a perpetual lift where it is
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 859 and the documentation: stop a perpetual lift where it is (`K_PLAT_STOP`:
54, 89).

```c
static void act_plat_stop(line_t *l, sector_t *s, bool fast) {
  mover_t *m = find_mover(s);
  (void)l, (void)fast;
```

The header, `m` the sector's mover if any, and the unused-parameter casts.

```c
  if (m && m->loop && !m->crush)
    m->s->busy = false, m->s = NULL;
}
```

Only stop a mover that loops and is not a crusher, which means a perpetual lift (the
only other looping mover is the crusher of Chapter 22, which has `crush` set). Stopping
means freeing it: the sector is no longer busy and the slot is free. The floor stays at
whatever height it had. Close the function.

The original freezes the lift instead (`status = in_stasis`, `[DOOM p_plats.c:282]`,
`[DOOM p_plats.c:283]`) and a later perpetual-lift line wakes it up with
`P_ActivateInStasis` `[DOOM p_plats.c:157]`, `[DOOM p_plats.c:258]` to
`[DOOM p_plats.c:271]`. In kDOOM the sector is free again, so a later 87 line simply
starts a new perpetual lift, which computes the same bottom and top again.

### act_close30

```c

/**
 * @brief Close a door, wait 30 seconds, then open it again
 *
 * @param l linedef
 * @param s sector
 * @param fast unused
 */
```

Blank line 873 and the documentation: close a door, wait 30 seconds, open it again
(`K_CLOSE30`: 16, 76).

```c
static void act_close30(line_t *l, sector_t *s, bool fast) {
  mover_t *m = add_mover(s, &s->ceil, s->floor, 2.0f);
  (void)l, (void)fast;
```

The header, a mover that brings the ceiling down to the floor at 2 units per tic, and
the unused-parameter casts. The original also starts this door downward from the
current ceiling with the close sound `[DOOM p_doors.c:313]` to `[DOOM p_doors.c:318]`.

```c
  if (m)
    m->door = true, m->wait = 30 * TICRATE, sector_sound(s, "DORCLS");
}
```

If it started: a door, waiting `30 * TICRATE` = 1050 tics (the original's `35*30`,
`[DOOM p_doors.c:144]`), with the close sound. Close the function.

The life of this mover: down to the floor; arrive (`wait` 1050, `returned` false: wait
30 seconds); turn back with `DOROPN` and go up to `back`, the ceiling height it had at
the start; arrive (`returned` true: finish). In the original the door also stops for
good after reopening `[DOOM p_doors.c:185]` to `[DOOM p_doors.c:190]`.

The line after `act_close30` (887) is blank; the light actions of Chapter 23 follow.

## How it fits

- `spec_tick` (Chapter 24) runs `run_mover(&movers[i])` for every slot whose `s` is not
  `NULL`, once per tic (`[kDOOM src/spec.c:1317]` to `[kDOOM src/spec.c:1319]`).
  `game_tick` calls `spec_tick` after the player and the monsters moved
  (`[kDOOM src/game.c:162]`).
- `run_action` (Chapter 24) calls the `act_*` functions through the `actions[]` array:
  for a `U` line with the line's back sector, for `S`, `W` and `G` lines with every
  sector whose tag matches.
- The trigger functions set `activator` before running an action, so `door` can tell
  the player from a monster.
- Chapter 23's `timed_door` builds door movers by hand for sector specials 10 and 14,
  using the same fields (`back`, `timer`, `door`, `returned`) and the same engine.
- The engine calls `victim` and `add_mover`/`neighbor`/`sector_sound` from Chapter 20
  and `mobj_damage` from Chapter 14.
- The renderer (Chapters 28-29) and collision (Chapter 13) read `s->floor` and
  `s->ceil` every frame, so a plane that `step_mover` moved is seen and felt at once.

## Checkpoint

Build and run the game:

```sh
make
make run
```

On E1M1 (`make run` starts it with `-warp 1 1`):

1. Walk to a door and press use. It rises for about one second, waits about 4.3
   seconds, and closes. Press use again while it closes: it goes back up.
2. Press use while it is open and waiting: it closes at once.
3. Stand in the doorway while it closes: it bounces back up and waits again.
4. Find the walk-over lift (special 88, see Chapter 20's table). Walk over its line: it
   drops at 4 units per tic, waits 3 seconds and rises.

On E1M2 (`kdoom -iwad wad/doom1.wad -warp 1 2`) use the switch lifts (special 62) and
the switch doors (special 103, open and stay open). On E1M3 the walk-over doors of
special 2 open and stay open.

To test a mover in a map of your own, follow `TUTORIAL.md` section 6.6 (a door, action
1) and section 6.8 (a lift, actions 62 and 88), press F9 in a map editor and
try the steps above.

You can now:

- explain the three states of a mover and the four flags that change its behaviour;
- trace a door or lift tic by tic;
- say what each door and lift special does and how fast.

## Exercises

1. A lift's floor is at 128 and the lowest neighbouring floor is 0. How many tics does
   the normal lift take to go down? The blazing lift?
2. In `arrive`, what would happen to a normal door if the condition were only
   `m->wait`?
3. Why does `squashing` use `m->s->ceil - m->speed` for floors as well as ceilings?
4. Trace `act_close30` when a monster stands in the doorway while the door is closing.
   Where does the door end up? Compare with the original's `default:` case for
   `close30ThenOpen` going down (`[DOOM p_doors.c:159]` to `[DOOM p_doors.c:163]`) and
   its arrival at the top (`[DOOM p_doors.c:185]` to `[DOOM p_doors.c:190]`).
5. Why does `door` test `m->door` before reversing a mover?
6. In `run_mover`, why is the timer decremented inside the condition rather than in a
   separate statement?
7. A perpetual lift is stopped by special 54 halfway up, then special 87 is crossed.
   What does the new mover do first?

## Answers

1. 128 units at 4 per tic: tic 32 has 4 left, so it snaps on tic 32. 32 tics (just under
   one second). Blazing, 8 per tic: 16 tics.
2. The door would wait at every arrival: open, wait, close, and at the bottom `wait` is
   still 150, so it would wait again, turn back, open again, forever. `!m->returned`
   is what lets it finish on the second arrival.
3. Objects stand on the floor, so a rising floor lifts them toward the ceiling. An
   object of height `H` on a floor at `f` hits the ceiling after the next step exactly
   when `f + speed + H > ceil`, which is `f + H > ceil - speed`, the same test as for a
   ceiling coming down by `speed`.
4. The door closes; `squashing` finds the monster, `door` is set, so it turns back with
   `returned = false` and goes up. At the top `wait` (1050) and `!returned` make it wait
   30 seconds; then it turns back down, closes, and on arrival `returned` is `true`, so
   it finishes closed. In the original the door goes back up (`direction = 1`) and, on
   reaching the top, `close30ThenOpen` removes the thinker: it stays open.
5. A sector can be busy with a non-door mover (a lift or a rising floor in a sector
   that also has a door line). Reversing that mover with door rules would be wrong, so
   `door` only touches door movers and otherwise does nothing.
6. So the decrement and the test happen together, and only when `timer > 0`; the `&&`
   skips the decrement for a mover with `timer == 0`, so the timer never goes negative
   and the `else if` can test `timer == 0` for "moving".
7. `act_perpetual` computes `lo` (lowest neighbouring floor) again and moves the floor
   down to it from where it stopped, with `back` set to the highest neighbouring floor;
   then it cycles as before.

> **Next:** [Chapter 22 - Floors, Ceilings, Crushers and Stairs](chapter-22-floors-ceilings-crushers-stairs.md)
