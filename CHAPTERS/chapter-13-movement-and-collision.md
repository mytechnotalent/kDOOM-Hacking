# Chapter 13 - Movement and Collision

> **Before you start:** [Chapter 12 - Spawning and States](chapter-12-spawning-and-states.md)
>
> **Goal:** write the code that decides whether an object may move to a new spot, so
> that walls, ledges, low ceilings and other solid objects stop it.
>
> **Files:** `src/mobj.c` lines 102-186, 398-428 and 833-841

## What you'll build

In Chapter 12 objects appeared in the world and started to animate, but nothing stopped
them from walking through walls. This chapter adds the collision rules. When you finish
it, kDOOM has these eight functions in `src/mobj.c`:

| Function | Lines | Question it answers |
|----------|-------|---------------------|
| `impassable` | 102-114 | Is this linedef a wall no matter how high or low things are? |
| `blocking` | 115-131 | Does this linedef stop this object at its current height? |
| `line_blocks` | 132-146 | Does this linedef stop a move from here to a new spot? |
| `thing_blocks` | 147-168 | Does another solid object stop the move? |
| `blocked` | 169-186 | Does anything at all stop the move? |
| `overlap` | 398-412 | Do two objects' boxes touch in 3D? |
| `touching` | 413-428 | Which shootable object is a projectile touching? |
| `mobj_try_move` | 833-841 | Public: move the object if nothing is in the way |

Only `mobj_try_move` is public (declared in `mobj.h`, Chapter 11). The other seven are
`static` helpers. The player's movement code (Chapter 17), the monster walking code
(Chapter 15) and the projectile code (Chapter 14) all call `mobj_try_move`.

## New idea: the move test

### What "collision" means here

A *collision test* is a yes-or-no question: "if this object stood at position (x, y),
would it be inside something it is not allowed to be inside?" kDOOM never moves an
object first and then pushes it back out. It asks the question first, and only if the
answer is "nothing blocks" does it change the object's position. That pattern is called
*try, then commit*:

1. The caller computes a new position, for example "2 units east of where I am".
2. `mobj_try_move` asks `blocked` whether that position is allowed.
3. If it is allowed, `mobj_try_move` writes the new `x` and `y` and returns `true`.
4. If not, nothing changes and it returns `false`. The caller decides what to do next:
   the player tries to slide along the wall, a monster picks a new direction, a
   projectile explodes.

### The shape of an object

Every object is treated as an upright box. Seen from above, the box is a square whose
half-width is the object's `radius` (from its `info_t`, Chapter 10). Seen from the
side, the box starts at the object's feet `z` and is `height` units tall. The player is
`radius` 16 and `height` 56, so seen from above it covers a 32 by 32 square, and it
stands 56 units tall. Doom uses the same shape: `P_CheckPosition` builds a bounding box
`tmbbox` from `x` and `y` plus or minus the radius `[DOOM p_map.c:394]`, and
`PIT_CheckThing` compares the two radii added together, `blockdist`, against the
horizontal distances `[DOOM p_map.c:261]` `[DOOM p_map.c:263]`.

### Map units

All sizes are in *map units*, the unit the level editor uses for vertex coordinates. A
player is 56 units tall; a normal stair step is 8 to 24 units high; a normal door is
128 units wide. There is no conversion to metres anywhere in the game.

## Linedefs: walls, windows and ledges

A *linedef* (Chapter 7) is a line between two vertices on the map. kDOOM stores it as a
`line_t` with these fields that matter now (`src/map.h` lines 86-92):

```c
typedef struct {
  vertex_t *v1, *v2;       // Endpoints.
  int flags, special, tag; // ML_* flags, action special, sector tag.
  int side[2];             // Front and back sidedef, -1 for none.
  sector_t *front, *back;  // Front and back sectors, back NULL if 1-sided.
  bool mapped;             // Seen by the player (shown on the automap).
} line_t;
```

- A *one-sided* linedef has only a front sector; `back` is `NULL`. It is a solid wall.
  Nothing can ever cross it.
- A *two-sided* linedef has a sector on each side. It is an opening between two rooms,
  and whether you fit through depends on the floor and ceiling heights of both sides.

Each *sector* (Chapter 7) has a `floor` and a `ceil` height (`src/map.h` line 66).

### The opening of a two-sided line

Picture standing in a doorway. Above you is the lower of the two ceilings. Below you is
the higher of the two floors. The space in between is the *opening*. Doom computes it in
`P_LineOpening`: `opentop` is the lower ceiling `[DOOM p_maputl.c:316]`
`[DOOM p_maputl.c:318]`, `openbottom` is the higher floor `[DOOM p_maputl.c:322]`
`[DOOM p_maputl.c:327]`, and `openrange` is their difference `[DOOM p_maputl.c:331]`.
kDOOM computes the same two numbers inline, calling them `top` and `bot`.

A worked example. A door sector whose ceiling is still at 40 while the room on each
side has floor 0 and ceiling 128:

```
top = min(128, 40) = 40
bot = max(0, 0)    = 0
opening = 40 - 0   = 40   (less than the player's 56: blocked)
```

### Linedef flags

Two bits of a linedef's `flags` field matter for movement. kDOOM defines them in
`src/map.h`:

```c
#define ML_BLOCKING 1
```

```c
#define ML_BLOCKMONSTERS 2
```

(lines 41 and 43). They have the same values in Doom's `doomdata.h`: `ML_BLOCKING` is 1
`[DOOM doomdata.h:101]` and `ML_BLOCKMONSTERS` is 2 `[DOOM doomdata.h:104]`, because
they are read straight from the map's `LINEDEFS` lump. A mapper sets "impassable"
(`ML_BLOCKING`) on a two-sided line to make an invisible wall, for example a railing
made of a mid texture. "Block monsters" (`ML_BLOCKMONSTERS`) keeps monsters in an area
while the player can walk through.

## The two geometry helpers this chapter uses

Chapter 9 wrote two functions from `src/map.c` that do the line maths. You only need
their meaning here.

### map_cross: does a movement segment cross a line?

`map_cross(ax, ay, dx, dy, l)` (declared at `src/map.h` line 201, defined at
`src/map.c` line 270) takes a segment that starts at `(ax, ay)` and goes `(dx, dy)`
further, and returns:

- a number `t` from 0 to 1 if the segment crosses the linedef `l`: the fraction of the
  way along the segment where it crosses (0 is the start, 1 is the end);
- `-1` if the segments do not cross (or are parallel).

So `map_cross(...) >= 0` simply means "the move from here to there crosses this line".
Example: an object at (0, 0) moving `(dx, dy) = (10, 0)` toward a line from (4, -5) to
(4, 5) crosses it at `t = 0.4`, 40 percent of the way.

### map_dist: how far is a point from a line?

`map_dist(l, x, y)` (declared at `src/map.h` line 221, defined at `src/map.c` line 285)
returns the shortest distance from the point to the linedef *segment* (not the infinite
line: past the ends it measures to the nearest endpoint). For the line from (4, -5) to
(4, 5), the point (0, 0) is 4 units away and the point (0, 9) is
`hypot(4, 4) = 5.66` units away, measured to the endpoint (4, 5).

## How the original Doom did it

Doom's movement test is `P_TryMove` `[DOOM p_map.c:451]`. It first calls
`P_CheckPosition` `[DOOM p_map.c:463]`, which does three things:

1. It sets `tmfloorz` and `tmceilingz` to the floor and ceiling of the sector under the
   new position, found with `R_PointInSubsector` `[DOOM p_map.c:399]`.
2. It walks the *blockmap*, a grid of 128-unit squares (`MAPBLOCKUNITS` is 128
   `[DOOM p_local.h:38]`) loaded from the map's `BLOCKMAP` lump by `P_LoadBlockMap`
   `[DOOM p_setup.c:469]`. For every object in the nearby squares it calls
   `PIT_CheckThing` `[DOOM p_map.c:427]`.
3. For every line in the nearby squares it calls `PIT_CheckLine` `[DOOM p_map.c:189]`.

`PIT_CheckLine` refuses one-sided lines `[DOOM p_map.c:211]`, refuses `ML_BLOCKING`
lines for anything that is not a missile `[DOOM p_map.c:214]` `[DOOM p_map.c:216]`,
refuses `ML_BLOCKMONSTERS` lines for anything that is not a player
`[DOOM p_map.c:219]`, and otherwise calls `P_LineOpening` `[DOOM p_map.c:224]` and
narrows `tmceilingz` and `tmfloorz` to the opening `[DOOM p_map.c:227]`
`[DOOM p_map.c:233]`.

Back in `P_TryMove`, the final answers come from those narrowed heights:

- the opening is smaller than the object: "doesn't fit" `[DOOM p_map.c:468]`;
- the ceiling is lower than the top of the object: "mobj must lower itself to fit"
  `[DOOM p_map.c:474]`;
- the floor is more than 24 units above the object's feet: "too big a step up"
  `[DOOM p_map.c:478]`;
- the floor is more than 24 units above the lowest floor nearby, for objects without
  `MF_DROPOFF` or `MF_FLOAT`: "don't stand over a dropoff" `[DOOM p_map.c:482]`.

If the move is allowed, `P_TryMove` itself triggers any walk-over line specials that
were crossed `[DOOM p_map.c:511]`.

kDOOM keeps the first three height rules with the same numbers and writes them in a few
lines of floating point. The next section lists exactly what it leaves out.

### Where kDOOM deliberately simplifies

- **No blockmap.** `blocked` loops over *every* linedef and *every* object slot in the
  map on every move. Doom maps have a few hundred to a few thousand lines, and a modern
  CPU does that many simple comparisons in microseconds, so the grid is not needed.
- **No `floorz` / `ceilingz` tracking.** Doom remembers on each object the highest floor
  and lowest ceiling it touches. kDOOM tests each line on its own and keeps only the
  sector under the object's centre (`mo->sector`).
- **No dropoff test.** Nothing stops a monster from walking off a high ledge. In Doom
  monsters without `MF_DROPOFF` refuse to step down more than 24 units
  `[DOOM p_map.c:482]`.
- **`ML_BLOCKMONSTERS` is keyed on `MF_COUNTKILL`.** Doom blocks every object that is not
  a player `[DOOM p_map.c:219]`. kDOOM blocks objects that count as monsters. The result
  is the same for players and monsters; projectiles and the rest are not blocked.
- **Things have height.** Doom's `PIT_CheckThing` only compares heights for missiles
  `[DOOM p_map.c:294]` `[DOOM p_map.c:296]`; for everything else an object is
  infinitely tall. kDOOM compares heights for every object, so you can pass under a
  hanging solid decoration if there is room.
- **No missile species rule.** Doom does not let an Imp's fireball hurt another Imp
  ("Don't hit same species as originator", `[DOOM p_map.c:304]`). kDOOM's `touching`
  only skips the projectile's own shooter.
- **Specials are not triggered here.** `mobj_try_move` only moves. Its callers call
  `spec_move` (Chapter 24) afterwards.

## The code

The code of this chapter sits in three places in `src/mobj.c`. First the line and
object tests, lines 102-186:

**src/mobj.c lines 102-114**
```c
/**
 * @brief Whether a linedef is a wall regardless of heights
 *
 * @param mo object
 * @param l linedef
 * @return true if one-sided or flagged as blocking for this object
 */
static bool impassable(const mobj_t *mo, const line_t *l) {
  return !l->back ||
         ((l->flags & ML_BLOCKING) && !(mo->flags & MF_MISSILE)) ||
         ((l->flags & ML_BLOCKMONSTERS) && (mo->flags & MF_COUNTKILL));
}

```

**src/mobj.c lines 115-131**
```c
/**
 * @brief Whether a linedef stops an object at its current height
 *
 * @param mo object
 * @param l linedef
 * @return true if it cannot pass
 */
static bool blocking(const mobj_t *mo, const line_t *l) {
  if (impassable(mo, l))
    return true;
  float top = fminf(l->front->ceil, l->back->ceil);
  float bot = fmaxf(l->front->floor, l->back->floor), h = mo->info->height;
  if (mo->flags & MF_MISSILE)
    return mo->z < bot || mo->z + 8.0f > top;
  return top - bot < h || bot - mo->z > MAXSTEP || top - mo->z < h;
}

```

**src/mobj.c lines 132-146**
```c
/**
 * @brief Whether a linedef stops a move to a new position
 *
 * @param mo object
 * @param l linedef
 * @param x new x
 * @param y new y
 * @return true if blocked
 */
static bool line_blocks(const mobj_t *mo, const line_t *l, float x, float y) {
  return blocking(mo, l) &&
         (map_dist(l, x, y) < mo->info->radius ||
          map_cross(mo->x, mo->y, x - mo->x, y - mo->y, l) >= 0);
}

```

**src/mobj.c lines 147-168**
```c
/**
 * @brief Whether a solid object stops a move to a new position
 *
 * Objects already overlapping may always move apart.
 *
 * @param mo moving object
 * @param o other object
 * @param x new x
 * @param y new y
 * @return true if blocked
 */
static bool thing_blocks(const mobj_t *mo, const mobj_t *o, float x, float y) {
  float r = o->info ? mo->info->radius + o->info->radius : 0;
  if (o == mo || !(o->flags & MF_SOLID) || o == mo->owner ||
      fabsf(o->x - x) >= r || fabsf(o->y - y) >= r)
    return false;
  if (mo->z + mo->info->height <= o->z || o->z + o->info->height <= mo->z)
    return false;
  return fabsf(o->x - x) + fabsf(o->y - y) <
         fabsf(o->x - mo->x) + fabsf(o->y - mo->y);
}

```

**src/mobj.c lines 169-186**
```c
/**
 * @brief Whether anything stops a move to a new position
 *
 * @param mo object
 * @param x new x
 * @param y new y
 * @return true if blocked
 */
static bool blocked(const mobj_t *mo, float x, float y) {
  for (int i = 0; i < g_map.num_lines; ++i)
    if (line_blocks(mo, &g_map.lines[i], x, y))
      return true;
  for (int i = 0; i < hiwater; ++i)
    if (thing_blocks(mo, &g_mobjs[i], x, y))
      return true;
  return false;
}

```

Then the two helpers projectiles use to find what they hit, lines 398-428:

**src/mobj.c lines 398-412**
```c
/**
 * @brief Whether an object at a position overlaps another in 3D
 *
 * @param mo object
 * @param o other object
 * @param x position x of mo
 * @param y position y of mo
 * @return true if their boxes overlap
 */
static bool overlap(const mobj_t *mo, const mobj_t *o, float x, float y) {
  float r = mo->info->radius + o->info->radius;
  return fabsf(o->x - x) < r && fabsf(o->y - y) < r &&
         mo->z < o->z + o->info->height && mo->z + mo->info->height > o->z;
}

```

**src/mobj.c lines 413-428**
```c
/**
 * @brief First shootable object touching a position (for projectiles)
 *
 * @param mo projectile
 * @param x position x
 * @param y position y
 * @return object or NULL
 */
static mobj_t *touching(const mobj_t *mo, float x, float y) {
  for (int i = 0; i < hiwater; ++i)
    if (shootable(&g_mobjs[i], mo) && &g_mobjs[i] != mo->owner &&
        overlap(mo, &g_mobjs[i], x, y))
      return &g_mobjs[i];
  return NULL;
}

```

And the public function, lines 833-841:

**src/mobj.c lines 833-841**
```c
bool mobj_try_move(mobj_t *mo, float x, float y) {
  if (blocked(mo, x, y))
    return false;
  mo->x = x;
  mo->y = y;
  mo->sector = map_sector(x, y);
  return true;
}

```

## Line by line

### impassable (lines 102-114)

```c
/**
 * @brief Whether a linedef is a wall regardless of heights
 *
```

A Doxygen comment block (Preamble 23). `/**` opens it, `@brief` gives the one-line
summary, and the bare ` *` line is an empty line inside the comment. "Regardless of
heights" is the key phrase: this function ignores floors and ceilings completely.

```c
 * @param mo object
 * @param l linedef
 * @return true if one-sided or flagged as blocking for this object
 */
```

`@param` documents each parameter, `@return` the result, and ` */` closes the comment.
The comment is static-function documentation, so it lives in the `.c` file, not in
`mobj.h`.

```c
static bool impassable(const mobj_t *mo, const line_t *l) {
```

`static` gives the function internal linkage: it is visible only inside `mobj.c`
`[C11 6.2.2]`. It returns `bool` from `<stdbool.h>` `[C11 7.18]`. Both parameters are
pointers to `const` data `[C11 6.7.3]`: the function promises to only read the object
and the line.

```c
  return !l->back ||
```

First reason to block: the line has no back sector. `l->back` reads the `back` member
through the pointer `[C11 6.5.2.3]`. A null pointer compares equal to 0, so `!l->back`
is 1 for a one-sided wall `[C11 6.5.3.3]`. The `||` operator stops as soon as one side
is true: if this first test is true, nothing after it is evaluated `[C11 6.5.14]`. That
also makes the rest safe, since the code after it never needs `l->back`, but other
functions will rely on this ordering.

```c
         ((l->flags & ML_BLOCKING) && !(mo->flags & MF_MISSILE)) ||
```

Second reason: the mapper marked the line impassable (bit 1, `ML_BLOCKING`) and the
object is not a projectile. `&` is bitwise AND `[C11 6.5.10]`: `l->flags & 1` is 1 if
bit 0 is set and 0 otherwise. `&&` is true only if both sides are true and also stops
early `[C11 6.5.13]`. So a rocket flies over an impassable railing, but a player or a
monster cannot pass it. This matches Doom, which only checks `ML_BLOCKING` for
non-missiles `[DOOM p_map.c:214]`.

```c
         ((l->flags & ML_BLOCKMONSTERS) && (mo->flags & MF_COUNTKILL));
}
```

Third reason: the line blocks monsters (bit 2) and the object counts as a monster
(`MF_COUNTKILL`, Chapter 10). The `;` ends the `return` statement `[C11 6.8.6.4]` and
`}` ends the function. Example: a line with `flags = 3` (both bits) blocks the player
(second test) and a monster (both tests) but not an Imp fireball (neither test, since
the fireball has `MF_MISSILE` and no `MF_COUNTKILL`).

Line 114 is a blank line separating functions.

### blocking (lines 115-131)

```c
/**
 * @brief Whether a linedef stops an object at its current height
 *
```

Unlike `impassable`, this one does look at heights, measured from the object's current
feet `mo->z`.

```c
 * @param mo object
 * @param l linedef
 * @return true if it cannot pass
 */
```

The parameters and the result, and the end of the comment.

```c
static bool blocking(const mobj_t *mo, const line_t *l) {
  if (impassable(mo, l))
    return true;
```

If the line is a wall regardless of heights, the answer is already "blocked". This
`if` also guarantees that from the next line on, `l->back` is not `NULL`, because a
one-sided line made `impassable` true.

```c
  float top = fminf(l->front->ceil, l->back->ceil);
```

`top` is the lower of the two ceilings, the top of the opening. `fminf` returns the
smaller of two `float` values `[C11 7.12.12.3]`. Doom calls this `opentop`
`[DOOM p_maputl.c:316]`.

```c
  float bot = fmaxf(l->front->floor, l->back->floor), h = mo->info->height;
```

`bot` is the higher of the two floors, the bottom of the opening; `fmaxf` returns the
larger value `[C11 7.12.12.2]`. Doom calls this `openbottom` `[DOOM p_maputl.c:322]`.
The comma here is not the comma operator: it separates two declarators in one
declaration, so this line declares two `float` variables, `bot` and `h`. `h` is the
object's height from its definition, for example 56 for the player.

```c
  if (mo->flags & MF_MISSILE)
    return mo->z < bot || mo->z + 8.0f > top;
```

Projectiles get their own rule. A projectile is blocked if its bottom `mo->z` is below
the top of the step (`bot`), or its top `mo->z + 8.0f` is above the opening's ceiling.
The 8 is the height of every projectile: the `PRJ` macro in `src/info.c` gives
projectiles radius 6 and height 8, the same as Doom's fireball `MT_TROOPSHOT`. `<` and
`>` yield 1 or 0 `[C11 6.5.8]`. `8.0f` is a `float` constant; the `f` suffix makes it
`float` rather than `double` `[C11 6.4.4.2]`.

Worked example. A rocket flies at `z = 32` (Chapter 14 spawns projectiles 32 units above
the shooter's feet) toward a ledge whose floor is 24 high, under a ceiling of 128:

```
bot = 24, top = 128
32 < 24   -> 0
40 > 128  -> 0
blocked = 0   (the rocket flies over the ledge)
```

Against a ledge 40 high, `32 < 40` is 1: the rocket hits the ledge's face and
explodes. Against a ceiling lowered to 39: `40 > 39` is 1, blocked.

```c
  return top - bot < h || bot - mo->z > MAXSTEP || top - mo->z < h;
}
```

The rule for everything else is three height tests joined with `||`:

1. `top - bot < h`: the opening is shorter than the object. Doom's "doesn't fit"
   `[DOOM p_map.c:468]`.
2. `bot - mo->z > MAXSTEP`: the floor on the far side is more than `MAXSTEP` (24, from
   line 43 of `mobj.c`, Chapter 12) above the object's feet. Doom's "too big a step up"
   `[DOOM p_map.c:478]`.
3. `top - mo->z < h`: from where the object's feet are now, its head would hit the
   ceiling. Doom's "mobj must lower itself to fit" `[DOOM p_map.c:474]`.

Subtraction binds tighter than `<` and `>`, which bind tighter than `||`
(Appendix 7), so no parentheses are needed.

Worked example 1, stairs. The player (`h = 56`) stands at `z = 0`. Ceilings are 128.

```
step of 24: bot = 24, top = 128
  128 - 24 = 104 < 56 -> 0
  24 - 0   = 24 > 24  -> 0
  128 - 0  = 128 < 56 -> 0
  blocked = 0   (the player climbs the step)

step of 25: bot = 25
  25 - 0 = 25 > 24    -> 1
  blocked = 1   (too high)
```

Note that the test is "more than 24", so exactly 24 is allowed, as in Doom.

Worked example 2, a door that is not open enough. Both rooms have floor 0 and ceiling
128; the door sector's ceiling is at 40. The line between the room and the door:

```
top = min(128, 40) = 40, bot = 0
40 - 0 = 40 < 56 -> 1   blocked
```

When the door has risen to 56, `56 < 56` is 0, and the player fits exactly.

`blocking` only says what the object would meet if it crossed or touched the line. It
does not move `z`. For the player, `player.c` raises `z` to the new floor after the move
(`fall`, Chapter 17), which is what makes walking up stairs look smooth. For a walking
monster, `think` sets `z` to the floor of its new sector right after `monster_think`
has moved it (Chapter 12, `src/mobj.c` line 787), so its next step test is measured
from the floor it now stands on; floaters keep their height and change it only in
`float_toward` (Chapter 15). Doom does the same after each step of a non-floating
monster, `actor->z = actor->floorz;` `[DOOM p_enemy.c:330-331]`.

Line 131 is blank.

### line_blocks (lines 132-146)

```c
/**
 * @brief Whether a linedef stops a move to a new position
 *
```

`blocking` asks "is this line in my way at my height?". `line_blocks` adds "and does my
move actually reach the line?".

```c
 * @param mo object
 * @param l linedef
 * @param x new x
```

```c
 * @param y new y
 * @return true if blocked
 */
```

The new position is `(x, y)`; the current one is still `(mo->x, mo->y)`.

```c
static bool line_blocks(const mobj_t *mo, const line_t *l, float x, float y) {
  return blocking(mo, l) &&
```

The line must be one that stops this object. `&&` evaluates left to right and skips the
right side when the left is 0 `[C11 6.5.13]`, so the two geometry tests below run only
for lines that matter, which is the cheap test first.

```c
         (map_dist(l, x, y) < mo->info->radius ||
```

First geometry test: at the new position, the object's body would touch the line. The
body is a radius around the centre, so it touches when the distance from the new centre
to the line segment is less than the radius. Example: the player (radius 16) moving to
a spot 10 units from a wall: `10 < 16` is 1, blocked. Moving to a spot 16 units away:
`16 < 16` is 0, allowed; the player can stand flush against a wall.

```c
          map_cross(mo->x, mo->y, x - mo->x, y - mo->y, l) >= 0);
}
```

Second geometry test: the straight path from the old centre to the new centre crosses
the line. The segment starts at `(mo->x, mo->y)` and goes `(x - mo->x, y - mo->y)`
further; `map_cross` returns the crossing fraction or -1. This catches a fast object
(a projectile moving 25 units per tick, say) that would jump right over a thin wall:
both its old and new centres can be more than a radius away from the line while the
path between them goes through it.

The parentheses around the two `||` tests are needed: `&&` binds tighter than `||`
(Appendix 7), and without them the expression would mean
`(blocking && near) || crosses`.

One consequence of the "touch" test: if an object is already closer to a blocking line
than its radius (for example, a door closed on top of it), every move that still ends
inside that radius is refused; only a move that ends at least a radius away succeeds.

Line 146 is blank.

### thing_blocks (lines 147-168)

```c
/**
 * @brief Whether a solid object stops a move to a new position
 *
```

Now the other kind of obstacle: another object that is `MF_SOLID` (Chapter 10), such as
a monster, a barrel or a pillar.

```c
 * Objects already overlapping may always move apart.
 *
```

A longer description after `@brief`. This rule exists because objects can end up
inside each other: a monster teleported on top of another (teleporting does not test
for collisions, see "How it fits"), or two monsters placed overlapping in the editor. Without the rule
they would both be stuck forever.

```c
 * @param mo moving object
 * @param o other object
 * @param x new x
```

```c
 * @param y new y
 * @return true if blocked
 */
```

The end of the comment.

```c
static bool thing_blocks(const mobj_t *mo, const mobj_t *o, float x, float y) {
  float r = o->info ? mo->info->radius + o->info->radius : 0;
```

`o` points at any slot of the object pool `g_mobjs` (Chapter 11), including free ones.
A free slot has `info == NULL`, and `mobj_remove` (Chapter 12) sets only `info` to
`NULL`, so a freed slot may still hold old `flags` with `MF_SOLID` set. The conditional
operator `?:` evaluates its middle operand only when the first is non-zero
`[C11 6.5.15]`, so `o->info->radius` is never read through a null pointer. For a free
slot `r` is 0, and the box test on the next lines then always says "no overlap"
(any absolute value is `>= 0`). For two live objects `r` is the sum of their radii,
Doom's `blockdist` `[DOOM p_map.c:261]`.

```c
  if (o == mo || !(o->flags & MF_SOLID) || o == mo->owner ||
```

Three reasons to ignore `o`. `o == mo`: an object never blocks itself (Doom: "don't
clip against self", `[DOOM p_map.c:271]`). `!(o->flags & MF_SOLID)`: items, effects,
projectiles and corpses are not solid (Chapter 14's `kill` clears `MF_SOLID`). `o ==
mo->owner`: a projectile is not blocked by the monster or player that fired it, even
though it starts inside that shooter's box. `==` compares two pointers: equal when they
point at the same object `[C11 6.5.9]`.

```c
      fabsf(o->x - x) >= r || fabsf(o->y - y) >= r)
    return false;
```

Fourth and fifth reasons: the two square boxes do not overlap at the new position.
`fabsf` is the absolute value of a `float` `[C11 7.12.7.2]`. Two squares overlap only if
the centres are closer than `r` on *both* axes, so being `r` or more apart on either axis
means no contact. Doom uses the same test with `>=` `[DOOM p_map.c:263]`.

```c
  if (mo->z + mo->info->height <= o->z || o->z + o->info->height <= mo->z)
    return false;
```

Sixth reason: the boxes miss each other vertically. Either the mover's top is at or
below the other's feet, or the other's top is at or below the mover's feet. Example: a
hanging solid decoration `GOR2` is 84 tall and hangs from the ceiling (Chapter 10). In a
room with a 160-unit ceiling its feet are at `160 - 84 = 76`. The player's top is
`0 + 56 = 56`, and `56 <= 76` is 1, so the player walks underneath. Doom does not make
this test for non-missiles; there, the decoration would block.

```c
  return fabsf(o->x - x) + fabsf(o->y - y) <
         fabsf(o->x - mo->x) + fabsf(o->y - mo->y);
}
```

Reached only when the boxes do overlap at the new spot. The move is blocked only if it
brings the two centres closer together. "Closer" is measured with the *Manhattan
distance* `|dx| + |dy|`, the distance you would walk on a city grid: cheap to compute
and good enough to tell "towards" from "away".

Worked example. Two Imps (radius 20 each, so `r = 40`) stand overlapping: A at (0, 0),
B at (30, 0). A wants to move 2 units.

```
A moves east to (2, 0):
  new: |30 - 2| + |0 - 0| = 28
  old: |30 - 0| + |0 - 0| = 30
  28 < 30 -> 1   blocked (moving into B)

A moves west to (-2, 0):
  new: |30 + 2| + 0 = 32
  32 < 30 -> 0   allowed (moving apart)
```

After 5 such steps west A is at (-10, 0), 40 units from B, and the boxes no longer
overlap at all.

Note that this rule also applies when the boxes did not overlap before the move: if
the move makes them overlap, it necessarily brings the centres closer, and it is
blocked.

Line 168 is blank.

### blocked (lines 169-186)

```c
/**
 * @brief Whether anything stops a move to a new position
 *
```

The combined test: every line and every object.

```c
 * @param mo object
 * @param x new x
 * @param y new y
```

```c
 * @return true if blocked
 */
```

End of the comment.

```c
static bool blocked(const mobj_t *mo, float x, float y) {
  for (int i = 0; i < g_map.num_lines; ++i)
```

A `for` loop `[C11 6.8.5.3]` over every linedef of the loaded map. `g_map` is the global
map (Chapter 8), `num_lines` its line count. `++i` adds one to `i` `[C11 6.5.3.1]`. This
is the brute-force replacement for Doom's blockmap walk `[DOOM p_map.c:438]`.

```c
    if (line_blocks(mo, &g_map.lines[i], x, y))
      return true;
```

`g_map.lines[i]` is the i-th line `[C11 6.5.2.1]`, and `&` takes its address
`[C11 6.5.3.2]` because `line_blocks` wants a pointer. The first blocking line ends the
search: one is enough.

```c
  for (int i = 0; i < hiwater; ++i)
    if (thing_blocks(mo, &g_mobjs[i], x, y))
      return true;
```

The same for objects. `hiwater` (line 55, Chapter 12) is one past the highest slot ever
used this map, so the loop skips the empty tail of the 2048-slot pool. Slots below
`hiwater` can be free; `thing_blocks` handles that, as shown above. Each loop declares
its own `i`, whose scope is just that loop.

```c
  return false;
}
```

Nothing blocked the move.

Cost, for a sense of scale: E1M1 of the shareware WAD has 475 linedefs. A move by the
player therefore makes 475 calls to `line_blocks` plus one call to `thing_blocks` per
used slot, a few thousand simple comparisons. At 35 ticks per second and a few dozen
moving objects, that is well under a millisecond of work per tick on a modern PC.

Line 186 is blank. (The function after it, `blocks_sight`, belongs to Chapter 14.)

### overlap (lines 398-412)

```c
/**
 * @brief Whether an object at a position overlaps another in 3D
 *
```

This helper is for projectiles. It answers "if `mo` stood at (x, y), would its box
touch `o`'s box", with no "moving apart" rule.

```c
 * @param mo object
 * @param o other object
 * @param x position x of mo
```

```c
 * @param y position y of mo
 * @return true if their boxes overlap
 */
```

The end of the comment.

```c
static bool overlap(const mobj_t *mo, const mobj_t *o, float x, float y) {
  float r = mo->info->radius + o->info->radius;
```

The sum of the radii, as in `thing_blocks`. This time there is no `NULL` check, because
the only caller, `touching`, passes only live objects (see below).

```c
  return fabsf(o->x - x) < r && fabsf(o->y - y) < r &&
```

The square boxes overlap on the map: the centres are less than `r` apart on both axes.

```c
         mo->z < o->z + o->info->height && mo->z + mo->info->height > o->z;
}
```

And they overlap vertically: the mover's feet are below the other's top, and the
mover's top is above the other's feet. These are the same tests Doom makes for
missiles, "overhead" and "underneath" `[DOOM p_map.c:294]` `[DOOM p_map.c:296]`.
Worked example: an Imp fireball (radius 6, height 8) at z = 32 and a Zombieman (radius
20, height 56) at z = 0, 20 units apart on x and 0 on y:

```
r = 6 + 20 = 26
|20| < 26 -> 1, |0| < 26 -> 1
32 < 0 + 56 -> 1, 32 + 8 > 0 -> 1
overlap = 1   (the fireball hits)
```

A fireball flying at z = 60 would fail `60 < 56` and pass over his head.

Line 412 is blank.

### touching (lines 413-428)

```c
/**
 * @brief First shootable object touching a position (for projectiles)
 *
```

Called by `missile_think` (Chapter 14) with the position the projectile is about to
move to.

```c
 * @param mo projectile
 * @param x position x
 * @param y position y
```

```c
 * @return object or NULL
 */
```

It returns a pointer to the object hit, or `NULL` if none.

```c
static mobj_t *touching(const mobj_t *mo, float x, float y) {
  for (int i = 0; i < hiwater; ++i)
```

The return type `mobj_t *` is a pointer to a non-`const` object, because the caller will
damage what it hit. The loop scans every used slot.

```c
    if (shootable(&g_mobjs[i], mo) && &g_mobjs[i] != mo->owner &&
```

`shootable` (Chapter 14) is true when the slot is live (`info` not `NULL`), is not the
projectile itself, and has `MF_SHOOTABLE`. Because `&&` stops at the first false operand,
`overlap` below never sees a free slot. `&g_mobjs[i] != mo->owner` skips the shooter: a
rocket starts inside the player who fired it and must not hit him. `!=` is "not equal"
`[C11 6.5.9]`.

```c
        overlap(mo, &g_mobjs[i], x, y))
      return &g_mobjs[i];
```

The first object whose box the projectile would touch is returned. "First" means lowest
slot number, not nearest; a projectile moves at most 25 units a tick, so in practice it
can only touch objects right in front of it.

```c
  return NULL;
}
```

`NULL` (from `<stddef.h>` and other headers `[C11 7.19]`) means nothing was touched.

Line 428 is blank. (The next function, `explode`, is in Chapter 14.)

Notice how projectiles use both halves of this chapter. `touching` finds a *shootable*
object (monster, player, barrel) to damage. `mobj_try_move` then still refuses moves
into walls, ledges and *solid but not shootable* objects such as pillars and lamps, and
`missile_think` explodes the projectile when that happens.

### mobj_try_move (lines 833-841)

```c
bool mobj_try_move(mobj_t *mo, float x, float y) {
```

No comment block above it: public functions are documented in the header, here
`mobj.h` lines 104-112 (Chapter 11). There is no `static`, so other files can call it
`[C11 6.2.2]`. `mo` is not `const` because this function changes the object.

```c
  if (blocked(mo, x, y))
    return false;
```

Ask first. If anything is in the way, report failure and change nothing.

```c
  mo->x = x;
  mo->y = y;
```

Commit the new map position. Simple assignment `[C11 6.5.16.1]`.

```c
  mo->sector = map_sector(x, y);
  return true;
}
```

Update which sector the object stands in. `map_sector` (Chapter 9) walks the BSP tree
to the subsector containing the point and returns its sector. Everything else that
needs the floor or ceiling under an object (gravity, rendering light, damage floors)
reads `mo->sector`, so it must be kept current after every move. `z` is not touched:
that is up to the caller.

Line 841 is blank. (The next function, `mobj_damage`, is in Chapter 14.)

## How it fits

```
player.c  slide()        --+
mobj.c    step()  (AI)   --+--> mobj_try_move --> blocked --+--> line_blocks --> blocking --> impassable
mobj.c    missile_think  --+         |                      |         |
                                     +--> map_sector        |         +--> map_dist, map_cross (map.c)
                                                            +--> thing_blocks
mobj.c    missile_think --> touching --> shootable, overlap
```

Callers of `mobj_try_move`:

- **The player** (Chapter 17). `slide` in `src/player.c` lines 486-490 tries the full
  step; if that fails it tries the x part alone, then the y part alone:

  ```c
  static void slide(mobj_t *mo, float dx, float dy) {
    if (!mobj_try_move(mo, mo->x + dx, mo->y + dy) &&
        !mobj_try_move(mo, mo->x + dx, mo->y))
      mobj_try_move(mo, mo->x, mo->y + dy);
  }
  ```

  That is how you slide along a wall when you run into it at an angle. `slide_all`
  (`src/player.c` line 510) splits each tick's movement into four such sub-steps, and
  the player code calls `spec_move` for walk-over triggers afterwards (`src/player.c`
  line 530). Doom's version of sliding, `P_SlideMove` `[DOOM p_map.c:695]`, finds the
  first line hit and moves along it; its own comment calls it "a kludgy mess"
  `[DOOM p_map.c:693]`.
- **Monsters** (Chapter 15). `step` in `src/mobj.c` (line 712) calls `mobj_try_move`;
  on failure it tries to open doors the monster bumped into, on success it calls
  `spec_move`.
- **Projectiles** (Chapter 14). `missile_think` (line 449) calls `touching` and
  `mobj_try_move`, and explodes the projectile if it hit an object or could not move.

Teleporting does not use `mobj_try_move`: `teleport_to` in `src/spec.c` (line 956) sets
`x`, `y`, `sector` and `z` directly, so a teleport always succeeds, as in Doom (where
`P_TeleportMove` `[DOOM p_map.c:115]` kills whatever stands on the destination with
`PIT_StompThing` `[DOOM p_map.c:81]`).

## Checkpoint

1. Compile `src/mobj.c` on its own to check for typing mistakes. From the project
   folder:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include -c src/mobj.c -o mobj.o
   ```

   It prints nothing when the file is correct. Delete `mobj.o` afterwards (`del mobj.o`
   in cmd, `rm mobj.o` in PowerShell or Git Bash). Until you have written Chapters 14
   and 15 too, the compiler will report the functions that are still missing; once
   `mobj.c` is complete it is silent.
2. When the whole game is written (the code in this chapter needs most of the engine),
   build and run it:

   ```sh
   make
   make run
   ```

   `make` prints the `gcc` command it runs (or `Nothing to be done for 'all'` if
   `kdoom.exe` is already up to date). `make run` starts E1M1 of `wad/doom1.wad`.
3. In the game, check each rule of this chapter:
   - Walk up a staircase: each step is at most 24 units, so you climb it (`blocking`,
     test 2).
   - Find a ledge higher than a stair step and walk into it: you stop at its edge.
   - Run into a wall at an angle: you slide along it instead of stopping dead
     (`player.c` `slide` retrying with x or y alone).
   - Walk into a barrel or a pillar: you stop at its edge (`thing_blocks`).
   - Fire a rocket over a low ledge: it flies over; fire it at a higher ledge: it
     explodes on the face (`blocking`, the missile rule).
   - If you have a map with a "block monsters" line (you can make one in Ultimate Doom
     Builder), monsters stop at it while you walk through.

You can now:

- explain how a two-sided line's opening is computed from two floors and two ceilings;
- predict whether an object of a given height fits through an opening or up a step;
- explain the "moving apart" rule that keeps overlapping monsters from sticking;
- list what kDOOM leaves out of Doom's `P_TryMove` and why.

## Exercises

1. A Baron of Hell (radius 24, height 64) stands at `z = 0` next to a two-sided line.
   Front sector: floor 0, ceiling 128. Back sector: floor 16, ceiling 72. Does
   `blocking` stop him? Which of the three tests decides?
2. A Cacodemon fireball (height 8) flies at `z = 20` toward a line whose sectors have
   floors 0 and 16 and ceilings 128 and 28. Is it blocked?
3. Why does `thing_blocks` compute `r` as 0 for a free slot instead of simply testing
   `if (!o->info) return false;`? Would that alternative also be correct? (Mind the
   8-line rule from Preamble 23.)
4. Two Demons (radius 30) are at A = (0, 0) and B = (40, 10). A wants to move to
   (3, -4). Is the move blocked?
5. A projectile moves 25 units per tick and a one-sided wall is 3 units thick on the map
   (it is a single line, so it has no thickness at all). Which test in `line_blocks`
   stops the projectile if its old position is 12 units in front of the wall and its new
   position 13 units behind it? Its radius is 6.
6. Swap the two loops in `blocked` so objects are checked before lines. Does the result
   change? Does the speed?
7. Why must `mobj_try_move` update `mo->sector`? Name one thing that would go wrong
   if it did not.
8. In Doom a non-missile object is infinitely tall for the thing-versus-thing test.
   Give one situation in E1M1-style maps where kDOOM's height test makes a difference.

## Answers

1. `top = min(128, 72) = 72`, `bot = max(0, 16) = 16`. Test 1: `72 - 16 = 56 < 64`, so
   the opening is too small: blocked. (Test 3, `72 - 0 = 72 < 64`, is 0, and test 2,
   `16 - 0 = 16 > 24`, is 0; only test 1 decides.)
2. `bot = 16`, `top = 28`. `20 < 16` is 0; `20 + 8 = 28 > 28` is 0. Not blocked: it just
   squeezes through. At `z = 21`, `29 > 28` would block it.
3. The alternative is also correct: it returns before anything reads `o->info`. But it
   needs one more `if` and one more `return`, and the function already has 8 body lines,
   the maximum. Folding the check into `r` costs no extra line, because a box test with
   `r = 0` can never report an overlap.
4. Box test at the new spot: `|40 - 3| = 37 >= 60` is 0, `|10 + 4| = 14 >= 60` is 0, so
   the boxes overlap. Heights overlap (both on the floor). New Manhattan distance
   `37 + 14 = 51`; old `40 + 10 = 50`. `51 < 50` is 0: allowed, A is moving apart.
5. `map_dist` at the new position is 13, not less than 6, so the "touch" test fails. The
   "crossing" test catches it: the path from 12 units in front to 13 units behind
   crosses the line, so `map_cross` returns about `12 / 25 = 0.48`, which is `>= 0`.
6. The result cannot change: the function returns `true` if any line or any object
   blocks, and `||` of the same tests in another order is the same. The speed changes
   slightly: lines are checked first because a move blocked by a wall then skips all the
   object tests. For moves that are allowed, every test runs either way.
7. Everything that reads the floor or ceiling under the object would use the old room:
   the player's `fall` would keep him at the old floor height (walking off a ledge would
   leave him floating, or walking up stairs would not raise him), sector damage would
   come from the wrong sector, and the renderer would light the sprite with the wrong
   sector's light.
8. Hanging solid decorations (the hanging corpses, `MF_SOLID | MF_HANG`, Chapter 10) in a
   high room: in kDOOM you walk under them if their feet are above your head; in Doom
   they block you like a pillar. Another: a Cacodemon floating high above the player
   does not block the player from walking underneath it.

> **Next:** [Chapter 14 - Sight, Shots and Damage](chapter-14-sight-shots-and-damage.md)
