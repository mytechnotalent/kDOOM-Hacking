# Chapter 9 - Map Geometry

> **Before you start:** [Chapter 8 - Loading a Map](chapter-08-loading-a-map.md)
>
> **Goal:** answer the geometric questions the whole game asks about a map: which side of a line a point is on, which subsector and sector contain a point, where a path crosses a wall, and how far a point is from a wall.
>
> **Files:** `src/map.c` lines 206-227 and 269-291

## What you'll build

You will write the rest of `src/map.c`, seven small public functions:

| Function | Question it answers |
|----------|---------------------|
| `map_node_side` | Which side of a BSP partition line is this point on? |
| `map_subsector` | Which subsector contains this point? |
| `map_sector` | Which sector contains this point? |
| `map_other` | What is the sector on the other side of this linedef? |
| `map_cross` | Does this path cross this linedef, and where? |
| `map_front` | Is this point in front of this linedef? |
| `map_dist` | How far is this point from this linedef? |

Then you build the first kDOOM example with a window: a program that loads E1M1
with `wad.c`, `gfx.c` and `map.c` and draws its linedefs as a 2D map.

## New idea: the sign of the cross product

Almost everything in this chapter rests on one formula. Take a line that starts
at point S and goes in direction D = (Dx, Dy). Take any point P, and the vector
from S to P, W = (Px - Sx, Py - Sy). The 2D *cross product* of D and W is the
single number

```text
cross = Dx * Wy - Dy * Wx
```

(Preamble 21 introduces it.) Its **sign** tells you where P is:

- `cross > 0`: P is on the **left** of the line (turning from D to W is
  counter-clockwise);
- `cross < 0`: P is on the **right**;
- `cross = 0`: P is exactly on the line.

This uses the map's coordinate system, where x grows to the east and y grows to
the **north**. (On the screen y grows downwards, which mirrors left and right;
the map functions never use screen coordinates.)

A tiny check: the line from S = (0, 0) going east, D = (1, 0). The point
P = (0, 1) is north of it, which is on the left when you face east.
`cross = 1 * 1 - 0 * 0 = 1 > 0`: left. The point P = (0, -1) gives
`cross = 1 * (-1) - 0 = -1 < 0`: right.

Doom calls the right side the **front** and the left side the **back**, both for
linedefs (front sidedef on the right of v1 -> v2) and for BSP partition lines
(child 0 on the right). So:

```text
cross < 0   ->  front (right)
cross >= 0  ->  back (left, or exactly on the line)
```

### How the original wrote it

Doom wrote the same test without the subtraction, as two products compared with
each other. In `R_PointOnSide` (starting at `[DOOM r_main.c:162]`):

```c
    left = FixedMul ( node->dy>>FRACBITS , dx );
    right = FixedMul ( dy , node->dx>>FRACBITS );

    if (right < left)
    {
	// front side
	return 0;
    }
```

(`[DOOM r_main.c:201]` to `[DOOM r_main.c:208]`, where `dx` and `dy` are
`x - node->x` and `y - node->y`). `right < left` is `Wy * Dx < Dy * Wx`, which is
`cross < 0`: front, 0. Otherwise back, 1. `P_PointOnLineSide`
(`[DOOM p_maputl.c:66]`) does the same for a linedef, with `if (right < left)`
at `[DOOM p_maputl.c:97]`. Both functions first handle vertical and horizontal
lines with shortcuts (for example `if (!node->dx)` at `[DOOM r_main.c:172]`)
to avoid multiplying in fixed point. kDOOM uses `float` and needs no shortcut.
For a point *exactly* on a vertical or horizontal line those shortcuts can give
the other answer than the general formula, which does not matter in practice:
a point on the partition line belongs to both halves.

## Background: the BSP walk

Chapter 7 described the BSP tree. To find the subsector that contains a point,
start at the root (the last node), test the point against the node's partition,
follow `child[side]`, and stop when the child has bit 0x8000 set. The original
does exactly that in `R_PointInSubsector` (`[DOOM r_main.c:801]`):

```c
    if (!numnodes)
	return subsectors;

    nodenum = numnodes-1;

    while (! (nodenum & NF_SUBSECTOR) )
    {
	node = &nodes[nodenum];
	side = R_PointOnSide (x, y, node);
	nodenum = node->children[side];
    }

    return &subsectors[nodenum & ~NF_SUBSECTOR];
```

(`[DOOM r_main.c:810]` to `[DOOM r_main.c:822]`.) Every step halves the area
left to search, so even a big map needs only a handful of steps.

### A real walk through E1M1

Player 1 starts at (1056, -3616) in E1M1. These are the real nodes visited,
read from `doom1.wad`; "side" is the result of the test described above.

| Step | Node | Partition (x, y, dx, dy) | side | next |
|------|------|--------------------------|------|------|
| 1 | 235 (root) | (2176, -3776, 0, -32) | 0 (front) | 128 |
| 2 | 128 | (1344, -3360, 0, 96) | 1 (back) | 127 |
| 3 | 127 | (256, -3328, 0, -64) | 1 (back) | 126 |
| 4 | 126 | (704, -3552, 0, 192) | 0 (front) | 113 |
| 5 | 113 | (928, -3360, 256, 0) | 0 (front) | 101 |
| 6 | 101 | (1344, -3552, -64, 0) | 1 (back) | 100 |
| 7 | 100 | (1152, -3648, -64, 0) | 0 (front) | 32871 |

32871 is `0x8067`: bit 15 is set, so the walk stops; the subsector is
`0x8067 & 0x7FFF = 103`. Subsector 103 has 5 segs starting at seg 305; seg 305
lies on the front side of linedef 3, whose front sidedef is 3, which faces
sector 38 (floor 0, ceiling 72, light 144). So the player starts in sector 38.

Step 1 in numbers: the root partition starts at (2176, -3776) and points south
(dx = 0, dy = -32). `cross = Dx * Wy - Dy * Wx = 0 * (-3616 + 3776) - (-32) * (1056 - 2176)`
`= 0 - (-32) * (-1120) = -35840`. Negative: front. Facing south, your right hand
points west, and x = 1056 is indeed west of x = 2176.

## Background: where two segments cross

`map_cross` tests a *path* (from A, moving by D) against a *linedef* (from V1,
moving by E = V2 - V1). A point on the path is `A + t*D` and a point on the
linedef is `V1 + s*E`, where t and s are fractions: 0 at the start, 1 at the
end. They meet where

```text
A + t*D = V1 + s*E
```

Write W = V1 - A. Then `t*D - s*E = W`. Take the cross product of both sides
with E (the cross product of a vector with itself is 0):

```text
t * (D x E) = W x E      ->   t = (W x E) / (D x E)
```

and with D:

```text
s * (D x E) = W x D      ->   s = (W x D) / (D x E)
```

where `a x b = ax * by - ay * bx`. If `D x E` is 0 the two are parallel and never
cross in one point. Otherwise they cross if both fractions are between 0 and 1.

The original computes the same fraction for its line-of-sight and shooting code
in `P_InterceptVector` (`[DOOM p_maputl.c:231]`), in fixed point, with the
denominator at `[DOOM p_maputl.c:240]`, a parallel check `if (den == 0)` at
`[DOOM p_maputl.c:242]` and the division at `[DOOM p_maputl.c:250]`.

## Background: distance to a segment

To find how close a point P is to a linedef, *project* P onto the line: the
fraction `t = ((P - V1) . E) / (E . E)` (`.` is the dot product,
`a . b = ax * bx + ay * by`) says where along the line the closest point is.
If t is below 0 the closest point is V1; above 1 it is V2; otherwise it is
`V1 + t*E`. The distance is the length of P minus that point. The original uses
a cheaper *approximate* distance, `P_AproxDistance` (`[DOOM p_maputl.c:49]`),
for things, and boxes for wall collision; kDOOM computes the exact value.

## C ideas used in this chapter

- Relational operators `<`, `>=` give an `int` 1 or 0 `[C11 6.5.8]` (paragraph
  6: "The result has type int"). So a comparison can be returned directly as an
  `int`, or as a `bool` `[C11 6.3.1.2]`.
- The conditional operator nests to the right: `a ? b : c ? d : e` means
  `a ? b : (c ? d : e)`, because the grammar puts a *conditional-expression*
  after the `:` `[C11 6.5.15]`.
- `fabsf` (absolute value) `[C11 7.12.7.2]`, `fmaxf` (larger of two)
  `[C11 7.12.12.2]` and `hypotf` (square root of x squared plus y squared)
  `[C11 7.12.7.3]` are the `float` versions from `<math.h>`.
- `1e-6f` is a floating constant: 1 times 10 to the power -6, with the `f` suffix
  that makes it a `float` `[C11 6.4.4.2]`.

## The code

**Listing 9.1 - `src/map.c` lines 206-210**

```c

int map_node_side(const node_t *n, float x, float y) {
  return (y - n->y) * n->dx >= n->dy * (x - n->x);
}

```

**Listing 9.2 - `src/map.c` lines 211-219**

```c
int map_subsector(float x, float y) {
  int n = g_map.num_nodes - 1;
  if (n < 0)
    return 0;
  while (!(n & 0x8000))
    n = g_map.nodes[n].child[map_node_side(&g_map.nodes[n], x, y)];
  return n & 0x7FFF;
}

```

**Listing 9.3 - `src/map.c` lines 220-224**

```c
sector_t *map_sector(float x, float y) {
  const seg_t *s = &g_map.segs[g_map.subs[map_subsector(x, y)].first];
  return g_map.sides[s->line->side[s->side]].sector;
}

```

**Listing 9.4 - `src/map.c` lines 225-227**

```c
sector_t *map_other(const line_t *l, const sector_t *s) {
  return l->front == s ? l->back : l->back == s ? l->front : NULL;
}
```

Lines 228-268 (`load_geometry`, `load_bsp` and `map_load`) are in Chapter 8.

**Listing 9.5 - `src/map.c` lines 269-278**

```c

float map_cross(float ax, float ay, float dx, float dy, const line_t *l) {
  float ex = l->v2->x - l->v1->x, ey = l->v2->y - l->v1->y;
  float den = dx * ey - dy * ex, wx = l->v1->x - ax, wy = l->v1->y - ay;
  if (fabsf(den) < 1e-6f)
    return -1.0f;
  float t = (wx * ey - wy * ex) / den, s = (wx * dy - wy * dx) / den;
  return (t >= 0 && t <= 1 && s >= 0 && s <= 1) ? t : -1.0f;
}

```

**Listing 9.6 - `src/map.c` lines 279-284**

```c
bool map_front(const line_t *l, float x, float y) {
  return (l->v2->x - l->v1->x) * (y - l->v1->y) -
             (l->v2->y - l->v1->y) * (x - l->v1->x) <
         0;
}

```

**Listing 9.7 - `src/map.c` lines 285-291**

```c
float map_dist(const line_t *l, float x, float y) {
  float ex = l->v2->x - l->v1->x, ey = l->v2->y - l->v1->y;
  float t = ((x - l->v1->x) * ex + (y - l->v1->y) * ey) /
            fmaxf(ex * ex + ey * ey, 1e-6f);
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  return hypotf(x - l->v1->x - ex * t, y - l->v1->y - ey * t);
}
```

These are public functions, so their Doxygen comments are in `map.h`
(Chapter 7, Listing 7.13), not here.

## Line by line

### map_node_side (lines 206-210)

Line 206 is the blank line after `free_map` (Chapter 8).

```c
int map_node_side(const node_t *n, float x, float y) {
```

The definition matches the prototype in `map.h`: a read-only node and a point,
returning `int`.

```c
  return (y - n->y) * n->dx >= n->dy * (x - n->x);
```

This is the cross-product test, rearranged. With W = (x - n->x, y - n->y) and
D = (n->dx, n->dy):

- `(y - n->y) * n->dx` is `Wy * Dx`;
- `n->dy * (x - n->x)` is `Dy * Wx`;
- `Wy * Dx >= Dy * Wx` is the same as `Dx * Wy - Dy * Wx >= 0`, that is
  `cross >= 0`: the left side or on the line, the **back**.

The comparison yields the `int` 1 when true and 0 when false `[C11 6.5.8]`, and
that is returned directly: 1 for back (`child[1]`), 0 for front (`child[0]`). It
is the same comparison as Doom's `right < left` with the result inverted
(`[DOOM r_main.c:204]`).

With the root node of E1M1 and the player start, as computed above:
`(-3616 - (-3776)) * 0 = 0` and `-32 * (1056 - 2176) = 35840`; `0 >= 35840` is
false, so the function returns 0: front.

```c
}
```

The function ends. Line 210 is blank.

### map_subsector (lines 211-219)

```c
int map_subsector(float x, float y) {
  int n = g_map.num_nodes - 1;
```

The definition. `n` starts at the last node index, the root of the tree (the node
builder writes the root last). For E1M1, `236 - 1 = 235`.

```c
  if (n < 0)
    return 0;
```

A map with a single subsector needs no splitting, so it has no nodes and
`num_nodes - 1` is -1. Then the only subsector, number 0, contains every point.
The original has the same special case (`if (!numnodes) return subsectors;`,
`[DOOM r_main.c:810]` to `[DOOM r_main.c:811]`).

```c
  while (!(n & 0x8000))
    n = g_map.nodes[n].child[map_node_side(&g_map.nodes[n], x, y)];
```

The walk. `n & 0x8000` is non-zero when bit 15 is set, that is when `n` names a
subsector `[C11 6.5.10]`; `!` turns it into "keep going while `n` is a node". The
`while` loop `[C11 6.8.5]` runs its body as long as the condition is non-zero.

The body has three steps in one line: `&g_map.nodes[n]` is the address of node
`n`; `map_node_side(...)` gives 0 or 1; `g_map.nodes[n].child[...]` picks that
child, which becomes the new `n`. Because children were read with `u16` in
Chapter 8, a subsector child keeps bit 15 as a positive number such as 32871.

```c
  return n & 0x7FFF;
```

`n & 0x7FFF` clears bit 15 and keeps the low 15 bits: the subsector index.
`0x8067 & 0x7FFF = 0x0067 = 103` for the player start.

```c
}
```

The function ends. Line 219 is blank.

### map_sector (lines 220-224)

```c
sector_t *map_sector(float x, float y) {
```

The definition: it returns a pointer the caller may write through.

```c
  const seg_t *s = &g_map.segs[g_map.subs[map_subsector(x, y)].first];
```

Read it from the inside out:

1. `map_subsector(x, y)` finds the subsector (103).
2. `g_map.subs[103].first` is its first seg (305).
3. `&g_map.segs[305]` is that seg's address, stored in `s`.

Every subsector lies inside a single sector, so any one of its segs tells us the
sector; the first is as good as any.

```c
  return g_map.sides[s->line->side[s->side]].sector;
```

`s->line` is the seg's linedef (linedef 3), `s->side` says which side of it the
seg is on (0, front), and `s->line->side[s->side]` is the sidedef number on that
side (3). `g_map.sides[3].sector` is the sector that sidedef faces: sector 38.

The original computes the same thing once per subsector when the level loads,
in `P_GroupLines` (`ss->sector = seg->sidedef->sector;` at
`[DOOM p_setup.c:517]`). kDOOM recomputes it per call: it is only three array
lookups.

```c
}
```

The function ends. Line 224 is blank.

### map_other (lines 225-227)

```c
sector_t *map_other(const line_t *l, const sector_t *s) {
```

The definition: a linedef and a sector known to be on one side of it.

```c
  return l->front == s ? l->back : l->back == s ? l->front : NULL;
```

A two-level conditional, read as
`l->front == s ? l->back : (l->back == s ? l->front : NULL)` `[C11 6.5.15]`:

- if `s` is the front sector, the answer is the back sector (`NULL` for a
  one-sided line, which is what the comment in `map.h` promises);
- else if `s` is the back sector, the answer is the front sector;
- else the line does not touch `s` at all: `NULL`.

`==` on two pointers is true when they point to the same object `[C11 6.5.9]`.
Sector pointers are unique (each points into `g_map.sectors`), so pointer
equality means "the same sector".

Example: linedef 26 of E1M1 is two-sided with front sidedef 26 and back sidedef
27. If its front sector is F and back sector is B, then `map_other(l, F)` is B
and `map_other(l, B)` is F.

```c
}
```

The function ends. Line 228 (the blank line before `load_geometry`) and lines
229-268 are in Chapter 8.

### map_cross (lines 269-278)

Line 269 is the blank line after `map_load`.

```c
float map_cross(float ax, float ay, float dx, float dy, const line_t *l) {
```

The definition: the path starts at (`ax`, `ay`) and moves by (`dx`, `dy`); `l` is
the linedef.

```c
  float ex = l->v2->x - l->v1->x, ey = l->v2->y - l->v1->y;
```

E = (`ex`, `ey`) = V2 - V1, the linedef's direction.

```c
  float den = dx * ey - dy * ex, wx = l->v1->x - ax, wy = l->v1->y - ay;
```

Three more locals in one declaration:

- `den = dx * ey - dy * ex` is `D x E`, the shared denominator;
- `wx`, `wy` is W = V1 - A, from the path's start to the linedef's start.

```c
  if (fabsf(den) < 1e-6f)
    return -1.0f;
```

If `|den|` is smaller than one millionth, the path and the linedef are parallel
(or one of them has length 0): return -1, "no crossing". `fabsf` is the absolute
value `[C11 7.12.7.2]`. A small tolerance instead of `== 0` avoids dividing by a
number that is zero except for floating-point rounding.

```c
  float t = (wx * ey - wy * ex) / den, s = (wx * dy - wy * dx) / den;
```

`t = (W x E) / den` is the fraction along the path, and `s = (W x D) / den` the
fraction along the linedef, as derived above.

```c
  return (t >= 0 && t <= 1 && s >= 0 && s <= 1) ? t : -1.0f;
```

The path crosses the linedef only if both fractions are in [0, 1]. `&&` checks
the four conditions left to right and stops at the first false one
`[C11 6.5.13]`. The result is `t` if they cross and -1 otherwise.

A worked example with the first linedef of E1M1, from V1 = (1088, -3680) to
V2 = (1024, -3680), and a path from the player start A = (1056, -3616) moving
100 units south, D = (0, -100):

```text
ex = 1024 - 1088 = -64          ey = -3680 - (-3680) = 0
den = dx*ey - dy*ex = 0*0 - (-100)*(-64) = -6400
wx = 1088 - 1056 = 32           wy = -3680 - (-3616) = -64
t = (wx*ey - wy*ex) / den = (0 - (-64)*(-64)) / -6400 = -4096 / -6400 = 0.64
s = (wx*dy - wy*dx) / den = (32*(-100) - 0) / -6400 = -3200 / -6400 = 0.5
```

Both are in [0, 1], so the function returns 0.64: the path hits the wall after
64 of its 100 units, at (1056, -3680), the middle (s = 0.5) of the linedef.

```c
}
```

The function ends. Line 278 is blank.

### map_front (lines 279-284)

```c
bool map_front(const line_t *l, float x, float y) {
```

The definition: returns `bool`.

```c
  return (l->v2->x - l->v1->x) * (y - l->v1->y) -
             (l->v2->y - l->v1->y) * (x - l->v1->x) <
         0;
```

The cross product of the linedef direction E = V2 - V1 and W = P - V1, split
over two lines by the formatter: `ex * Wy - ey * Wx`. Line 282 holds the `0` of
`< 0`. Negative means the right side, the **front**. The `int` result of `<`
`[C11 6.5.8]` is converted to `bool` on return `[C11 6.3.1.2]`. A point exactly
on the line gives 0, which is not `< 0`: back, as in `P_PointOnLineSide`
(`[DOOM p_maputl.c:97]`).

Example with the first linedef of E1M1 (running west, E = (-64, 0)) and the
player start: `-64 * (-3616 + 3680) - 0 * (1056 - 1088) = -64 * 64 = -4096`,
which is `< 0`: front. Facing west, your right hand points north, and the player
start is 64 units north of the line. This is about the *infinite* line through
the linedef: being "in front" does not mean being in the front sector. (The
front sector of linedef 0 is sector 40, a thin strip of light; the player stands
further north, in sector 38.)

```c
}
```

The function ends. Line 284 is blank.

### map_dist (lines 285-291)

```c
float map_dist(const line_t *l, float x, float y) {
  float ex = l->v2->x - l->v1->x, ey = l->v2->y - l->v1->y;
```

The definition, and E = V2 - V1 again.

```c
  float t = ((x - l->v1->x) * ex + (y - l->v1->y) * ey) /
            fmaxf(ex * ex + ey * ey, 1e-6f);
```

The projection fraction `t = ((P - V1) . E) / (E . E)`. The denominator is the
squared length of the linedef. `fmaxf(..., 1e-6f)` `[C11 7.12.12.2]` keeps it at
least one millionth, so a zero-length linedef (V1 = V2) does not cause a
division by zero.

```c
  t = t < 0 ? 0 : t > 1 ? 1 : t;
```

Clamp `t` to [0, 1]: below 0 becomes 0 (closest point V1), above 1 becomes 1
(closest point V2). The nested conditional reads
`t < 0 ? 0 : (t > 1 ? 1 : t)` `[C11 6.5.15]`.

```c
  return hypotf(x - l->v1->x - ex * t, y - l->v1->y - ey * t);
```

The closest point on the segment is `V1 + t*E`. The vector from it to P is
`(x - v1x - ex*t, y - v1y - ey*t)`, and `hypotf` returns its length
`[C11 7.12.7.3]`.

Example: the player start and linedef 0. `P - V1 = (-32, 64)`, `E = (-64, 0)`,
`(P - V1) . E = 2048`, `E . E = 4096`, `t = 0.5`. The vector is
`(1056 - 1088 + 32, -3616 + 3680 - 0) = (0, 64)`, and the distance is 64.

```c
}
```

The function ends. This is the last line of `map.c`.

## How it fits

| Function | Called from |
|----------|-------------|
| `map_node_side` | the renderer's BSP walk, `[kDOOM src/render.c:2264]` (Chapter 28) |
| `map_subsector` | sorting sprites by subsector, `[kDOOM src/render.c:2339]`; and `map_sector` |
| `map_sector` | spawning, `[kDOOM src/mobj.c:838]`; teleports, `[kDOOM src/spec.c:959]` |
| `map_other` | neighbour searches for specials, `[kDOOM src/spec.c:245]` |
| `map_cross` | movement, `[kDOOM src/mobj.c:144]`; hitscans, `[kDOOM src/mobj.c:295]`; using lines, `[kDOOM src/player.c:567]`; walk-over triggers, `[kDOOM src/spec.c:1338]` |
| `map_front` | using switches, `[kDOOM src/player.c:596]`; walk-over triggers, `[kDOOM src/spec.c:1339]` |
| `map_dist` | wall collision, `[kDOOM src/mobj.c:143]` |

None of them changes the map. They only read `g_map`, which `map_load`
(Chapter 8) filled.

## Example: drawing E1M1

The folder `CHAPTERS/examples/ch09/` holds a complete program that loads E1M1 and
draws its 475 linedefs: one-sided lines red, two-sided lines gray, and player
1's start as a yellow dot. It compiles `wad.c`, `gfx.c` and `map.c` from
`../../../src` unchanged, together with its own `main.c`.

### Does map.c link on its own?

No, and it needs no stubs either. `map.c` calls functions from `wad.c`
(`wad_find`, `wad_map_lump`, `wad_name`, `wad_i16`) and one from `gfx.c`
(`gfx_texture`). `gfx.c` in turn calls only `wad.c` functions. So the three
files together link with nothing else from kDOOM. The program must call
`gfx_init` before `map_load`, otherwise `gfx_texture` would search an empty
texture list and every sidedef texture would be -1 (the 2D map would still draw,
but the data would be wrong).

### The Makefile

It follows the project Makefile (Chapter 1): the same banner, flags and
Windows/other split, without the icon resource.

```make
# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build the chapter 9 example of the kDOOM book with GCC and raylib.
#
# BRIEF:
# Compiles wad.c, gfx.c and map.c from the kDOOM source together
# with main.c into one program that loads E1M1 and draws its
# linedefs as a 2D map.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================
```

The banner names the file and says what it builds.

```make
# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES

# raylib location (Windows uses the MinGW release in vendor/)
RAYLIB ?= ../../../vendor/raylib-5.5_win64_mingw-w64
```

The same compiler flags as kDOOM, and the raylib folder, three levels up because
the example sits in `CHAPTERS/examples/ch09/`. `?=` lets you override it on the
command line.

```make
# kDOOM source folder and the files this example needs
KSRC := ../../../src
SRC := main.c $(KSRC)/wad.c $(KSRC)/gfx.c $(KSRC)/map.c
HEADERS := $(KSRC)/wad.h $(KSRC)/gfx.h $(KSRC)/map.h

# Default WAD for the run target
IWAD ?= ../../../wad/doom1.wad
```

`KSRC` is the kDOOM source folder. `SRC` lists the four C files to compile and
`HEADERS` the headers the program depends on, so editing a header rebuilds it.
`IWAD` is the WAD passed by `make run`.

```make
# Executable, link flags and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := ch09.exe
  INCLUDES := -I$(KSRC) -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
  RUN := $(BIN)
  CLEAN := if exist $(BIN) del /Q $(BIN)
else
  BIN := ch09
  INCLUDES := -I$(KSRC)
  LDFLAGS := -lraylib -lm
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif
```

On Windows (`OS` is `Windows_NT`), recipes run in `cmd.exe`, the program is
`ch09.exe`, the include path has both `src` and raylib's `include` folder, and
the link line names raylib and the Windows libraries it needs. Elsewhere the
system raylib is used.

```make
# Phony targets
.PHONY: all clean run

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Run target
run: $(BIN)
	$(RUN) $(IWAD)

# Clean target
clean:
	$(CLEAN)
```

The targets: `all` builds the program, the program rule compiles and links in
one command, `run` starts it with the WAD, and `clean` deletes it.

### main.c

The license header (lines 1-28) is the same MIT block as every kDOOM file, with
`@file main.c` and its own `@brief`.

```c
#include "gfx.h"
#include "map.h"
#include "raylib.h"
#include "wad.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
```

The three kDOOM headers and `raylib.h` (found through `-I`), then `<math.h>`
for `fminf` and `fmaxf` `[C11 7.12.12.3]` `[C11 7.12.12.2]`, `<stdio.h>` for
`printf` and `<string.h>` for `strcmp`.

```c
// Window width in pixels.
#define WIN_W 1024
// Window height in pixels.
#define WIN_H 768
// Empty border around the map in pixels.
#define MARGIN 20.0f
// WAD used when no path is given on the command line.
#define DEFAULT_WAD "../../../wad/doom1.wad"
```

The window size, a 20-pixel border, and the default WAD path.

```c
// Pixels per map unit.
static float scale = 1.0f;
// Smallest vertex x in the map (starts above any real x).
static float min_x = 1e9f;
// Largest vertex y in the map (starts below any real y).
static float max_y = -1e9f;
```

The view transform: `scale` pixels per map unit, and the map's left edge
(`min_x`) and top edge (`max_y`). They start at extreme values so the first
vertex always replaces them.

```c
static Vector2 to_screen(float x, float y) {
  return (Vector2){MARGIN + (x - min_x) * scale, MARGIN + (max_y - y) * scale};
}
```

`to_screen` maps a map point to a window point. x: subtract the left edge,
scale, add the border. y: map y grows **up** but window y grows **down**, so the
code uses `max_y - y`: the northmost vertex lands at the top. `(Vector2){...}` is
a compound literal of raylib's 2D vector type (`typedef struct Vector2` at
`[raylib.h:215]`).

```c
static void fit_map(void) {
  float max_x = -1e9f, min_y = 1e9f;
  for (int i = 0; i < g_map.num_verts; ++i)
    min_x = fminf(min_x, g_map.verts[i].x),
    max_x = fmaxf(max_x, g_map.verts[i].x),
    min_y = fminf(min_y, g_map.verts[i].y),
    max_y = fmaxf(max_y, g_map.verts[i].y);
  scale = fminf((WIN_W - 2 * MARGIN) / (max_x - min_x),
                (WIN_H - 2 * MARGIN) / (max_y - min_y));
}
```

`fit_map` finds the bounding box of all vertices with `fminf` and `fmaxf` (the
four assignments are one expression statement joined by commas, so they form the
loop body), then picks the scale that fits both the width and the height. For
E1M1 the box is x from -768 to 3808 (4576 units) and y from -4864 to -2048 (2816
units): `min(984 / 4576, 728 / 2816) = min(0.215, 0.259) = 0.215` pixels per
unit.

```c
static void draw_line(const line_t *l) {
  DrawLineV(to_screen(l->v1->x, l->v1->y), to_screen(l->v2->x, l->v2->y),
            l->back ? GRAY : RED);
}
```

`draw_line` draws one linedef from `v1` to `v2`. `l->back` is `NULL` for a
one-sided linedef (Chapter 8), so `l->back ? GRAY : RED` picks gray for
two-sided and red for one-sided. `DrawLineV` is declared at `[raylib.h:1250]`
and implemented at `[rshapes.c:187]`: it sends the two points as one
`RL_LINES` primitive. `GRAY` and `RED` are colour constants (`[raylib.h:176]`,
`[raylib.h:182]`).

```c
static void draw_map(void) {
  for (int i = 0; i < g_map.num_lines; ++i)
    draw_line(&g_map.lines[i]);
  for (int i = 0; i < g_map.num_things; ++i)
    if (g_map.things[i].type == 1)
      DrawCircleV(to_screen(g_map.things[i].x, g_map.things[i].y), 4.0f,
                  YELLOW);
}
```

`draw_map` draws every linedef, then a 4-pixel circle at every thing of type 1
(player 1 start). `DrawCircleV` is declared at `[raylib.h:1258]` and
implemented at `[rshapes.c:280]`; `YELLOW` is at `[raylib.h:178]`.

```c
static void draw_frame(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_map();
  DrawText(TextFormat("E1M1: %d lines, %d sectors", g_map.num_lines,
                      g_map.num_sectors), 10, 10, 20, RAYWHITE);
  EndDrawing();
}
```

One frame: `BeginDrawing` (`[raylib.h:1028]`, `[rcore.c:870]`),
`ClearBackground` to black (`[raylib.h:1027]`, `[rcore.c:863]`; `BLACK` at
`[raylib.h:198]`), the map, a caption, `EndDrawing` (`[raylib.h:1029]`,
`[rcore.c:887]`), which flushes the drawing and swaps buffers. The caption is
built with `TextFormat` (`[raylib.h:1504]`, `[rtext.c:1409]`), a
`printf`-style formatter that returns a string in a static buffer, and drawn
with `DrawText` (`[raylib.h:1474]`, `[rtext.c:1131]`).

```c
static bool load_map(const char *path) {
  return wad_add(path) && gfx_init() && map_load("E1M1");
}
```

Loading, in the required order: the WAD, then the graphics, then the map. `&&`
stops at the first failure `[C11 6.5.13]`.

```c
static void run(bool shot) {
  for (int frame = 0; !WindowShouldClose() && !(shot && frame == 3); ++frame)
    draw_frame();
  if (shot)
    TakeScreenshot("ch09.png");
}
```

The loop draws frames until `WindowShouldClose` returns true
(`[raylib.h:970]`, implemented at `[raylib platforms/rcore_desktop_glfw.c:141]`;
the flag it returns is set from GLFW when Escape or the close button is pressed,
`[raylib platforms/rcore_desktop_glfw.c:1260]`). With `-shot` it stops after
three frames and calls `TakeScreenshot` (`[raylib.h:1094]`,
`[rcore.c:1853]`), which reads the screen pixels and saves them to the working
folder (`[rcore.c:1860]` to `[rcore.c:1866]`). raylib itself calls
`TakeScreenshot` after the buffer swap when you press F12 inside `EndDrawing`
(`[rcore.c:961]` to `[rcore.c:995]`), so calling it after `EndDrawing` is the
same pattern.

```c
int main(int argc, char **argv) {
  bool shot = argc > 1 && strcmp(argv[argc - 1], "-shot") == 0;
  if (!load_map(argc > 1 + shot ? argv[1] : DEFAULT_WAD))
    return printf("could not load E1M1\n"), 1;
  fit_map();
  InitWindow(WIN_W, WIN_H, "kDOOM chapter 9 - E1M1 line map");
  SetTargetFPS(35);
  run(shot);
  CloseWindow();
  return 0;
}
```

`main`: `shot` is true when the last argument is `-shot`. The WAD path is
`argv[1]` if there is an argument besides `-shot`, else the default. If loading
fails it prints a message and returns 1 (the comma operator evaluates `printf`
and then yields 1, `[C11 6.5.17]`). Otherwise it fits the map, opens the window
with `InitWindow` (`[raylib.h:968]`, `[rcore.c:604]`), asks for 35 frames per
second with `SetTargetFPS` (`[raylib.h:1074]`, `[rcore.c:1645]`), runs, and
closes the window with `CloseWindow` (`[raylib.h:969]`, `[rcore.c:722]`).

### Build and run

```sh
cd CHAPTERS/examples/ch09
make
make run
```

`make` prints one `gcc` command and no warnings. `make run` opens a 1024x768
window titled `kDOOM chapter 9 - E1M1 line map` showing the caption
`E1M1: 475 lines, 85 sectors` and the whole map in red and gray lines, with the yellow
player-start dot near the bottom edge of a room left of the centre and a
zig-zag shaped area to the right of the middle. Outer walls are red; steps,
windows, doorways and other boundaries between sectors are gray. Press Escape to quit.

To check it without looking, run

```sh
./ch09.exe -shot
```

which draws three frames, writes `ch09.png` in the current folder and exits.
raylib prints `INFO: SYSTEM: [...ch09.png] Screenshot taken successfully`. On a
display with Windows scaling above 100%, the PNG is larger than the window and
the picture sits in its lower-left corner, because `TakeScreenshot` multiplies
the size it reads by `GetWindowScaleDPI()` (`[rcore.c:1859]` to
`[rcore.c:1861]`).

## Checkpoint

You can now:

- decide which side of a line a point is on with one cross product, and say why
  negative means front;
- walk a BSP tree by hand from the root to a subsector;
- find the sector of a point through its subsector's first seg;
- compute where a path crosses a linedef and how far a point is from one;
- build a raylib program from three kDOOM modules and draw a real map.

## Exercises

1. Node 128 of E1M1 is (1344, -3360, 0, 96). Compute `map_node_side` for the
   player start (1056, -3616) and check it against the table.
2. Why does `map_subsector` start at `num_nodes - 1` and not at 0?
3. A path goes from (0, 0) by (10, 0). A linedef goes from (5, -5) to (5, 5).
   What does `map_cross` return? What if the path is (0, 0) by (4, 0)?
4. With the same linedef, is the point (0, 0) on its front side?
5. What does `map_dist` return for the linedef from (0, 0) to (10, 0) and the
   point (13, 4)?
6. `map_other(l, s)` returns `NULL`. Give the two different situations that can
   cause it.
7. Change the example so two-sided lines whose sectors have different floor
   heights are drawn in yellow. (Hint: compare `l->front->floor` and
   `l->back->floor`.)
8. Why can the example not call `map_load` before `gfx_init`?

## Answers

1. `(y - n->y) * n->dx = (-3616 + 3360) * 0 = 0`;
   `n->dy * (x - n->x) = 96 * (1056 - 1344) = -27648`. `0 >= -27648` is true:
   1, back, next node 127, as in the table.
2. The node builder writes the root node last, so the root is the last element.
3. E = (0, 10), D = (10, 0), `den = 10*10 - 0*0 = 100`, W = (5, -5).
   `t = (5*10 - (-5)*0) / 100 = 0.5`, `s = (5*0 - (-5)*10) / 100 = 0.5`: returns
   0.5. With D = (4, 0): `den = 40`, `t = 50 / 40 = 1.25` > 1: returns -1.
4. E = (0, 10). `0 * (0 + 5) - 10 * (0 - 5) = 50`, not `< 0`: false, back. (The
   line runs north; its right side is the east, and x = 0 is west of x = 5.)
5. E = (10, 0), `t = (13*10 + 4*0) / 100 = 1.3`, clamped to 1: closest point
   (10, 0). Distance `hypotf(3, 4) = 5`.
6. The line is one-sided and `s` is its front sector (the back is `NULL`), or
   the line does not touch `s` at all.
7. In `draw_line`, use
   `!l->back ? RED : l->front->floor != l->back->floor ? YELLOW : GRAY`.
8. `map_load` turns sidedef texture names into indices with `gfx_texture`, which
   searches the texture list built by `gfx_init`. Before `gfx_init` that list is
   empty, so every texture would be -1.

> **Next:** [Chapter 10 - The Thing Table](chapter-10-the-thing-table.md)
