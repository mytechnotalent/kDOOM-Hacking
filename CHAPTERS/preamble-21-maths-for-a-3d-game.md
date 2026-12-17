# Preamble 21 - Maths for a 3D Game

> **Before you start:** [Preamble 20 - Sound](preamble-20-sound.md)
>
> **Goal:** learn the coordinates, angles, trigonometry, vectors, dot and cross products,
> interpolation and perspective projection that kDOOM uses, each with a worked numeric
> example and the kDOOM or Doom code that uses it.

## Why this matters

A Doom map is a flat drawing of lines, seen from above, with a floor height and a
ceiling height for each area. To show it in 3D, move the player, aim a shotgun, decide
which side of a wall you are on, or pan a sound to the left speaker, kDOOM does a small
amount of maths over and over. None of it is harder than school geometry, but it must be
exact: a wrong sign makes walls appear behind you or monsters walk the wrong way.

This preamble teaches only the maths kDOOM really uses, and shows where. You do not need
to remember formulas; you need to recognise them when the build chapters quote them.

## Coordinates

### The map plane

A position on a Doom map is two numbers, **x** and **y**. Each map vertex (corner point)
is stored as two 16-bit integers `[DOOM doomdata.h:59]` - `[DOOM doomdata.h:64]`:

```c
// A single Vertex.
typedef struct
{
  short		x;
  short		y;
} mapvertex_t;
```

The convention, used by Doom and by kDOOM, is:

- **x** grows to the **east** (right on the automap),
- **y** grows to the **north** (up on the automap),
- angle 0 faces east, and angles grow **counter-clockwise** (east -> north -> west ->
  south).

kDOOM writes the angle rule next to its camera struct:
`float angle; // View angle in radians (0 = east, CCW).` `[kDOOM src/render.h:84]`.

Note that this is the opposite of the screen, where raylib's y grows *down*
(Preamble 19). When kDOOM draws, it must flip.

### Height

The third coordinate, **z**, grows **up**. A Doom map does not store a z for vertices;
each **sector** (an area of the map) has a floor and a ceiling height
`[DOOM doomdata.h:141]` - `[DOOM doomdata.h:144]`:

```c
typedef	struct
{
  short		floorheight;
  short		ceilingheight;
```

### Units and sizes

Distances are in **map units**. There is no metre in Doom; sizes are relative. Some
fixed sizes give a feel for them:

| Thing | Size | Source |
|-------|------|--------|
| Player's eye above the floor | 41 units | `#define VIEWHEIGHT (41*FRACUNIT)` `[DOOM p_local.h:34]` |
| Player radius | 16 units | `#define PLAYERRADIUS 16*FRACUNIT` `[DOOM p_local.h:46]` |
| Reach for using a door or switch | 64 units | `#define USERANGE (64*FRACUNIT)` `[DOOM p_local.h:56]` |
| Sound fades out completely | 1200 units | `S_CLIPPING_DIST` `[DOOM s_sound.c:55]` |

A flat (floor texture) is 64 x 64 texels and repeats every 64 units: Doom's span
drawer wraps both texture coordinates with 63, `spot = ((yfrac>>(16-6))&(63*64)) +
((xfrac>>16)&63);` `[DOOM r_draw.c:552]`, and the flat `FLOOR4_8` in `doom1.wad` is
4096 = 64 x 64 bytes. kDOOM uses the same eye height: `#define VIEWHEIGHT 41.0f` `[kDOOM src/player.c:40]`.

Worked example: the first thing in E1M1 of `doom1.wad` (read from the file for this
book) is at x = 1056, y = -3616, with angle 90 and type 1. Type 1 is player 1's start
(`if (mthing->type <= 4)` ... `playerstarts[mthing->type-1] = *mthing;`
`[DOOM p_mobj.c:729]` - `[DOOM p_mobj.c:732]`). So you start the game 1056 units east and
3616 units south of the map's origin, facing north.

### Fixed point, and why kDOOM uses float

Doom does all its position maths with integers. It stores fractions as **fixed point**: a 32-bit integer whose low 16 bits are the fraction
`[DOOM m_fixed.h:33]` - `[DOOM m_fixed.h:38]`:

```c
// Fixed point, 32bit as 16.16.
//
#define FRACBITS		16
#define FRACUNIT		(1<<FRACBITS)

typedef int fixed_t;
```

`FRACUNIT` is 1 << 16 = 65536 = 0x10000, which stands for 1.0. So 41.5 units is
41.5 x 65536 = 2719744. That is why Doom's constants are written like `1200*0x10000`.

kDOOM uses `float` everywhere instead (Preamble 5): `float` code is much easier to
read, because the compiler and the CPU handle the fraction for you. The only cost is that
kDOOM cannot reproduce Doom's results bit for bit (its `README.md` says so: original
demos cannot play back).

## Angles

### Degrees and radians

You know **degrees**: a full turn is 360. Mathematics and the C library use
**radians**: a full turn is 2 x pi (about 6.2832), so

- 180 degrees = pi radians, 90 degrees = pi / 2 = 1.5708, 45 degrees = pi / 4 = 0.7854;
- radians = degrees x pi / 180, degrees = radians x 180 / pi.

The C trigonometry functions take and return radians: "The cos functions compute the
cosine of x (measured in radians)" `[C11 7.12.4.5]`.

Doom's map stores thing angles in degrees (90 in the example above). kDOOM converts
them once, when spawning `[kDOOM src/game.c:72]`:

```c
    mo->angle = mo->movedir = t->angle * (float)M_PI / 180.0f;
```

90 x 3.14159265 / 180 = 1.5708 radians.

**`M_PI` is not standard C.** The C11 standard does not define it, and with
`-std=c11` MinGW's `math.h` only provides it when `_USE_MATH_DEFINES` is defined. We
checked: a file using `M_PI` fails with `'M_PI' undeclared` under `gcc -std=c11`, and
compiles with `gcc -std=c11 -D_USE_MATH_DEFINES`. That is why kDOOM's `Makefile` has
`-D_USE_MATH_DEFINES` in `CFLAGS` (Preamble 15).

### Doom's binary angles (BAM)

Doom does not use degrees or radians while playing. It uses **binary angle
measurement** (BAM): an unsigned 32-bit integer where the full turn is 2^32
`[DOOM tables.h:67]` - `[DOOM tables.h:71]` and `[DOOM tables.h:78]`:

```c
// Binary Angle Measument, BAM.
#define ANG45			0x20000000
#define ANG90			0x40000000
#define ANG180		0x80000000
#define ANG270		0xc0000000
```

```c
typedef unsigned angle_t;
```

So 90 degrees is 0x40000000 = 1073741824 = 2^32 / 4. The clever part: unsigned
arithmetic in C wraps around modulo 2^32 `[C11 6.2.5]` (paragraph 9: "a result that
cannot be represented by the resulting unsigned integer type is reduced modulo the
number that is one greater than the largest value"). A full turn is exactly the wrap
point, so angles never need "if above 360, subtract 360". Example: 270 + 180 degrees =
0xC0000000 + 0x80000000 = 0x140000000, which wraps to 0x40000000 = 90 degrees. Correct:
450 - 360 = 90.

Doom converts a map thing's degrees to BAM in steps of 45
`[DOOM p_mobj.c:794]`:

```c
    mobj->angle = ANG45 * (mthing->angle/45);
```

(`mthing->angle/45` is integer division, so 100 degrees becomes 2 x ANG45 = 90
degrees.) For sine and cosine Doom uses tables of 8192 entries
(`#define FINEANGLES 8192` `[DOOM tables.h:50]`), indexing them with the top 13 bits
of the angle (`#define ANGLETOFINESHIFT 19` `[DOOM tables.h:55]`: 32 - 19 = 13 bits,
2^13 = 8192).

kDOOM keeps angles as `float` radians and calls `sinf` and `cosf`. Only the conversion
from map degrees remains, and kDOOM does not round it to multiples of 45.

## Sine, cosine and atan2

### The unit circle

Draw a circle of radius 1 around the origin. Walk counter-clockwise from the point
(1, 0) by an angle `a`. You arrive at the point (cos a, sin a). That is the definition
you need:

- **cos a** is how far east, **sin a** is how far north, for one unit of distance in
  direction `a`.

| Angle | cos | sin | Direction |
|-------|-----|-----|-----------|
| 0 | 1 | 0 | east |
| 90 degrees (pi/2) | 0 | 1 | north |
| 180 degrees (pi) | -1 | 0 | west |
| 270 degrees (3pi/2) | 0 | -1 | south |
| 45 degrees (pi/4) | 0.7071 | 0.7071 | north-east |

So to move `d` units in direction `a`:

```
x = x + cos(a) * d
y = y + sin(a) * d
```

kDOOM does exactly this, for example when it fires a hitscan (instant bullet)
`[kDOOM src/mobj.c:862]`:

```c
  float dx = cosf(angle) * range, dy = sinf(angle) * range;
```

`sinf` and `cosf` are the `float` versions `[C11 7.12.4.6]` `[C11 7.12.4.5]`.

**Floating point is not exact.** `M_PI / 2` cannot be stored exactly in a `float`, so
`cosf` of it is not exactly 0. The Try-it program prints `cos(90) = -0.000000
(-4.37114e-08)`. A tiny error like that is harmless, but never test floats with `==`.

### atan2: from a direction back to an angle

The opposite question: given a vector (dx, dy), what angle does it point at? The C
function is `atan2(y, x)` (note: **y first**) `[C11 7.12.4.4]`: "The atan2 functions
compute the value of the arc tangent of y/x, using the signs of both arguments to
determine the quadrant of the return value", and they "return arctan y/x in the
interval [-pi, +pi] radians".

Because it looks at both signs, it gets all four quadrants right, which plain
`atan(y / x)` cannot (and `atan2` also works when x is 0).

Worked example: dx = -1, dy = 1 (north-west). `atan2f(1, -1)` = 2.356194 rad =
135 degrees. Correct.

kDOOM finds the angle from one object to another with it `[kDOOM src/mobj.c:98]` -
`[kDOOM src/mobj.c:100]`:

```c
static float angle_to(const mobj_t *a, const mobj_t *b) {
  return atan2f(b->y - a->y, b->x - a->x);
}
```

Doom does the same job with a table lookup in `R_PointToAngle` `[DOOM r_main.c:292]`.

### Angle differences

To ask "how far is target B to the left of where I am facing?", subtract angles:
`atan2f(dy, dx) - facing`. The result may be outside -pi..pi, but `sin` and `cos` do not
care: they repeat every 2pi. kDOOM's sound panning uses exactly this
(`sinf(atan2f(y - ly, x - lx) - la)`, Preamble 20): the sine of the difference is +1 for
a sound straight to the left, -1 to the right, 0 ahead or behind.

## Vectors

### What a vector is

A **vector** is a pair (dx, dy): a movement or a direction, not a place. The difference
of two points is a vector: from A = (10, 20) to B = (310, 420) is
(310 - 10, 420 - 20) = (300, 400).

- Add vectors component by component: (1, 2) + (3, 4) = (4, 6).
- Scale by a number: 2 x (3, 4) = (6, 8).

kDOOM never declares a vector type. It just uses pairs of floats, such as `momx, momy`
(momentum) or `dx, dy`.

### Length: hypotf

The **length** of (dx, dy) is sqrt(dx^2 + dy^2) (Pythagoras). C provides it as `hypot`:
"The hypot functions compute the square root of the sum of the squares of x and y,
without undue overflow or underflow" `[C11 7.12.7.3]`.

Worked example: the vector (300, 400) has length sqrt(90000 + 160000) = sqrt(250000) =
500. `hypotf(300, 400)` returns 500.0.

kDOOM uses it for distances between objects `[kDOOM src/mobj.c:87]` -
`[kDOOM src/mobj.c:89]`:

```c
static float dist(const mobj_t *a, const mobj_t *b) {
  return hypotf(b->x - a->x, b->y - a->y);
}
```

and, as you saw, for sound volume and for detecting teleports in the camera
(Preamble 17).

### Dot product

The **dot product** of A = (ax, ay) and B = (bx, by) is

```
A . B = ax * bx + ay * by
```

If A has length 1, `A . B` is how far B reaches in A's direction. In general
`A . B = |A| x |B| x cos(angle between them)`, so its **sign** says whether B points
roughly the same way as A (positive), at right angles (zero) or backwards (negative).

Worked example: A = (1, 0) (east), B = (0.6, 0.8). A . B = 0.6. B goes 0.6 units east
for each unit of its length.

Where kDOOM uses it:

- **Depth in the renderer.** The player faces (cos a, sin a). For a point at (x, y)
  relative to the eye, `x * cos a + y * sin a` is how far ahead of the player it is.
  That is the `tz` line in `to_view` below.
- **Is the player in front of a monster?** `cosf(angle_to(mo, p) - mo->angle) > 0`
  `[kDOOM src/mobj.c:641]` is the dot product of the monster's facing and the direction
  to the player, both of length 1: positive means "within 90 degrees of straight
  ahead".

### Cross product (2D)

In 2D the **cross product** of A and B is a single number:

```
A x B = ax * by - ay * bx
```

Its sign says which way you turn to go from A to B: **positive** means B is to the
**left** of A (counter-clockwise), **negative** means **right**, zero means they are
parallel.

Worked example: A = (1, 0) (east), B = (0.6, 0.8) (north-east). A x B = 1 x 0.8 -
0 x 0.6 = 0.8, positive: B is to the left of east. Correct, north-east is
counter-clockwise from east.

This is the single most important test in a Doom engine: **which side of a line is a
point on?** Take a line from P going in direction D. For a point Q, compute
D x (Q - P). Positive: Q is on the left. Negative: on the right.

### Which side of a BSP partition: map_node_side

A BSP node (Preamble 22) stores a partition line as a start point (x, y) and a direction
(dx, dy) `[DOOM doomdata.h:182]` - `[DOOM doomdata.h:186]`. Doom calls the right side of
the partition the **front** (child 0) and the left side the **back** (child 1). Doom's
`R_PointOnSide` computes the two halves of the cross product and compares them
`[DOOM r_main.c:201]` - `[DOOM r_main.c:210]`:

```c
    left = FixedMul ( node->dy>>FRACBITS , dx );
    right = FixedMul ( dy , node->dx>>FRACBITS );

    if (right < left)
    {
	// front side
	return 0;
    }
    // back side
    return 1;
```

kDOOM does the same in one line `[kDOOM src/map.c:207]` - `[kDOOM src/map.c:209]`:

```c
int map_node_side(const node_t *n, float x, float y) {
  return (y - n->y) * n->dx >= n->dy * (x - n->x);
}
```

The test `(y - ny) * dx >= dy * (x - nx)` is the same as
`dx * (y - ny) - dy * (x - nx) >= 0`, which is D x (Q - P) >= 0: "on the left (or on
the line)". A C comparison gives 1 or 0 `[C11 6.5.8]`, so the function returns 1 (back)
for the left and 0 (front) for the right, as Doom does. The header documents it:
`@return 0 for the front child, 1 for the back child` `[kDOOM src/map.h:160]`.

Worked example: partition from (0, 0) with direction (10, 0), pointing east.

- Q = (5, 3), north of the line: (3 - 0) x 10 = 30 >= 0 x 5 = 0 -> true -> 1, the back
  (left) side.
- Q = (5, -3), south: (-3) x 10 = -30 >= 0 -> false -> 0, the front (right) side.

Facing east, north is on your left. Correct.

### Where a segment crosses a line: map_cross

kDOOM often needs to know whether a movement or a bullet path crosses a wall, and
where. `map_cross` answers it `[kDOOM src/map.c:270]` - `[kDOOM src/map.c:277]`:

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

The idea. The path is A + t x D for t from 0 to 1 (A is the start, D = (dx, dy) the whole
movement). The wall is V1 + s x E for s from 0 to 1 (E = V2 - V1). They meet where
A + t x D = V1 + s x E. Solving those two equations (x and y) for t and s gives
fractions of cross products:

- `den` = D x E. If it is (nearly) 0, the path and the wall are parallel: no crossing.
- W = V1 - A. Then t = (W x E) / den and s = (W x D) / den.
- If both t and s are between 0 and 1, the crossing lies on both pieces: return t, the
  fraction of the way along the path. Otherwise return -1.

Worked example: a path from A = (0, 0) moving D = (100, 0); a wall from V1 = (50, -10) to
V2 = (50, 10), so E = (0, 20).

- den = 100 x 20 - 0 x 0 = 2000.
- W = (50 - 0, -10 - 0) = (50, -10).
- t = (50 x 20 - (-10) x 0) / 2000 = 1000 / 2000 = 0.5.
- s = (50 x 0 - (-10) x 100) / 2000 = 1000 / 2000 = 0.5.

Both in 0..1: the path hits the wall halfway, at (50, 0), which is also halfway along the
wall. With a shorter path D = (40, 0), t = 1000 / 800 = 1.25 > 1: the path stops before
the wall, so -1.

## Linear interpolation

**Linear interpolation** ("lerp") finds the value a fraction `t` of the way from `a` to
`b` `[kDOOM src/main.c:634]`:

```c
static float lerp(float a, float b, float t) { return a + (b - a) * t; }
```

- t = 0 gives a, t = 1 gives b, t = 0.5 gives the middle.
- lerp(100, 110, 0.25) = 100 + 10 x 0.25 = 102.5.

kDOOM uses it to draw the camera between two tics (Preamble 17). The same formula, with
other names, appears all over the renderer: `clip_near` moves a wall end onto the near
plane with `*tx += (ox - *tx) * t;` `[kDOOM src/render.c:1880]`, which is lerp written
in place.

## Perspective projection

### Similar triangles

Why do far things look small? Stand in front of a window. Light from a point in the
world travels to your eye in a straight line and crosses the window glass on the way.
Mark where it crosses: that mark is where the point appears in your view. If the point
is `x` to the right and `z` ahead of your eye, and the glass is `f` ahead of your eye,
similar triangles give the mark's distance from the centre:

```
screen offset = x * f / z
```

Twice as far away (z doubled) -> half the offset: things shrink with distance. `f` is
the **focal length** (the distance to the "glass").

### Step 1: into view space (to_view)

First kDOOM expresses each map point relative to the eye, in the player's own
directions: `tz` = how far ahead, `tx` = how far to the right
`[kDOOM src/render.c:1859]` - `[kDOOM src/render.c:1863]`:

```c
static void to_view(const vertex_t *v, float *tx, float *tz) {
  float x = v->x - vx, y = v->y - vy;
  *tx = x * vsin - y * vcos;
  *tz = x * vcos + y * vsin;
}
```

`vx, vy` is the eye and `vcos = cosf(va)`, `vsin = sinf(va)` are computed once per frame
from the view angle `[kDOOM src/render.c:2353]`.

- `tz = x * cos a + y * sin a`: the dot product with the facing direction (cos a, sin a).
- `tx = x * sin a - y * cos a`: the dot product with (sin a, -cos a), which is the facing
  direction turned 90 degrees clockwise, i.e. the player's **right**.

Worked example: eye at (0, 0) facing east (a = 0, cos = 1, sin = 0), vertex at
(100, -50) (100 east, 50 south). tx = 100 x 0 - (-50) x 1 = 50; tz = 100 x 1 + (-50) x 0 =
100. Facing east, south is to your right: 50 units right, 100 ahead. Correct.

Points with `tz` below `NEAR` (1 unit, `[kDOOM src/render.c:49]`) are behind or almost
at the eye and are clipped first, because dividing by a zero or negative `tz` would be
meaningless.

### Step 2: onto the screen

kDOOM's screen is 320 pixels wide. It uses a focal length equal to half the width
`[kDOOM src/render.c:47]` - `[kDOOM src/render.c:47]`:

```c
// Projection focal lengths and vertical center in render pixels.
static float focal_x = SCREEN_W / 2.0f, focal_y = 160.0f;
```

and projects a wall end with `[kDOOM src/render.c:1893]`:

```c
  w->sx1 = focal_x + e[0] * focal_x / e[1];
```

where `e[0]`/`e[1]` are `tx`/`tz` of one end. That is

```
screen x = center + tx * focal / tz,   with center = focal = 160
```

Continuing the example: sx = 160 + 50 x 160 / 100 = 160 + 80 = 240. The vertex appears
80 pixels right of the centre column.

Because focal = half width, a point with `tx = tz` (45 degrees to the right) lands at
160 + 160 = 320, the right edge, and `tx = -tz` at 0, the left edge. The view is
2 x 45 = **90 degrees** wide. Doom has the same: `#define FIELDOFVIEW 2048`
`[DOOM r_main.c:48]` fine angles out of 8192 is a quarter turn, and its projection
constant is the screen centre, `projection = centerxfrac;` `[DOOM r_main.c:700]`.

### Vertical: heights to rows

The 3D view is 168 rows tall (`#define VIEW_H 168` `[kDOOM src/render.h:47]`; the other
32 of the 200 rows hold the status bar), with its centre at `HH` = 84
`[kDOOM src/render.c:48]`. The same division by depth gives a world height's row
`[kDOOM src/render.c:304]` - `[kDOOM src/render.c:306]`:

```c
static int wrap_index(int i, int n) {
  return (i % n + n) % n;
}
```

with `scale = HW / tz` (pixels per map unit at that depth) and `vz` the eye height.
`h - vz` is how far above the eye the point is; screen rows grow downwards, hence the
minus sign. `ceilf(... - 0.5f)` rounds to a whole row (Chapter 27 explains the exact
pixel rule).

Worked example: the eye is 41 units above a floor at height 0 (`vz` = 41). A wall
320 units ahead has its floor at 0 and ceiling at 128. `scale` = 160 / 320 = 0.5.

- Ceiling: 84 - (128 - 41) x 0.5 - 0.5 = 84 - 43.5 - 0.5 = 40 -> row 40.
- Floor: 84 - (0 - 41) x 0.5 - 0.5 = 84 + 20.5 - 0.5 = 104 -> row 104.

The wall covers rows 40 to 103, 64 rows. At 160 units away the scale doubles to 1.0 and
the wall would cover about 128 rows: twice as close, twice as tall.

## Try it

This console program checks every worked example in this preamble. It needs no window.

1. Create `maths.c` in your experiment folder:

   ```c
   #include <math.h>
   #include <stdint.h>
   #include <stdio.h>

   #define HW 160.0f
   #define HH 84.0f

   static float lerp(float a, float b, float t) { return a + (b - a) * t; }

   static int node_side(float nx, float ny, float ndx, float ndy, float x,
                        float y) {
     return (y - ny) * ndx >= ndy * (x - nx);
   }

   static float cross_at(float ax, float ay, float dx, float dy, float x1,
                         float y1, float x2, float y2) {
     float ex = x2 - x1, ey = y2 - y1;
     float den = dx * ey - dy * ex, wx = x1 - ax, wy = y1 - ay;
     if (fabsf(den) < 1e-6f)
       return -1.0f;
     float t = (wx * ey - wy * ex) / den, s = (wx * dy - wy * dx) / den;
     return (t >= 0 && t <= 1 && s >= 0 && s <= 1) ? t : -1.0f;
   }

   int main(void) {
     float deg = 90.0f, rad = deg * (float)M_PI / 180.0f;
     printf("90 degrees = %.6f radians\n", rad);
     uint32_t bam = (uint32_t)(deg / 360.0f * 4294967296.0);
     printf("90 degrees = BAM 0x%08X\n", (unsigned)bam);
     uint32_t a = 0xC0000000u, b = 0x80000000u;
     printf("270 + 180 degrees in BAM = 0x%08X\n", (unsigned)(a + b));
     printf("sin(90) = %.6f, cos(90) = %.6f (%g)\n", sinf(rad), cosf(rad),
            cosf(rad));
     printf("atan2(1, -1) = %.6f rad = %.1f degrees\n", atan2f(1.0f, -1.0f),
            atan2f(1.0f, -1.0f) * 180.0f / (float)M_PI);
     printf("length of (300, 400) = %.1f\n", hypotf(300.0f, 400.0f));
     printf("dot((1,0),(0.6,0.8)) = %.2f\n", 1.0f * 0.6f + 0.0f * 0.8f);
     printf("cross((1,0),(0.6,0.8)) = %.2f\n", 1.0f * 0.8f - 0.0f * 0.6f);
     printf("node side of (5, 3) for partition (0,0)+(10,0): %d\n",
            node_side(0, 0, 10, 0, 5, 3));
     printf("node side of (5, -3) for partition (0,0)+(10,0): %d\n",
            node_side(0, 0, 10, 0, 5, -3));
     printf("segment (0,0)+(100,0) crosses line (50,-10)-(50,10) at t = %.2f\n",
            cross_at(0, 0, 100, 0, 50, -10, 50, 10));
     printf("segment (0,0)+(40,0) crosses line (50,-10)-(50,10) at t = %.2f\n",
            cross_at(0, 0, 40, 0, 50, -10, 50, 10));
     printf("lerp(100, 110, 0.25) = %.2f\n", lerp(100.0f, 110.0f, 0.25f));
     float px = 100.0f, py = -50.0f, va = 0.0f;
     float tx = px * sinf(va) - py * cosf(va), tz = px * cosf(va) + py * sinf(va);
     printf("vertex (100,-50) seen facing east: tx = %.1f, tz = %.1f, "
            "screen x = %.1f\n",
            tx, tz, HW + tx * HW / tz);
     float scale = HW / 320.0f;
     printf("at depth 320: ceiling 128 -> row %d, floor 0 -> row %d\n",
            (int)ceilf(HH - (128.0f - 41.0f) * scale - 0.5f),
            (int)ceilf(HH - (0.0f - 41.0f) * scale - 0.5f));
     return 0;
   }
   ```

2. Compile it with the same flags style as kDOOM, including `-D_USE_MATH_DEFINES` (try
   once without it to see the `M_PI` error):

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -D_USE_MATH_DEFINES maths.c -o maths.exe -I C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/include -L C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
   ```

   (The raylib flags are not needed by this program; they are kept so every Try-it uses
   the same command.)

3. Run `./maths.exe`. Expected output, exactly as it printed for us:

   ```
   90 degrees = 1.570796 radians
   90 degrees = BAM 0x40000000
   270 + 180 degrees in BAM = 0x40000000
   sin(90) = 1.000000, cos(90) = -0.000000 (-4.37114e-08)
   atan2(1, -1) = 2.356194 rad = 135.0 degrees
   length of (300, 400) = 500.0
   dot((1,0),(0.6,0.8)) = 0.60
   cross((1,0),(0.6,0.8)) = 0.80
   node side of (5, 3) for partition (0,0)+(10,0): 1
   node side of (5, -3) for partition (0,0)+(10,0): 0
   segment (0,0)+(100,0) crosses line (50,-10)-(50,10) at t = 0.50
   segment (0,0)+(40,0) crosses line (50,-10)-(50,10) at t = -1.00
   lerp(100, 110, 0.25) = 102.50
   vertex (100,-50) seen facing east: tx = 50.0, tz = 100.0, screen x = 240.0
   at depth 320: ceiling 128 -> row 40, floor 0 -> row 104
   ```

4. Change the numbers and predict each line before running: turn the view to face north
   (`va = (float)M_PI / 2`), move the vertex, or change the partition direction to
   (-10, 0) and see the two sides swap.

## Checkpoint

You can now:

- use Doom's coordinate system: x east, y north, z up, angles counter-clockwise from
  east;
- convert between degrees, radians and BAM, and explain why BAM wraps for free;
- move a point in a direction with `cos` and `sin`, and get a direction's angle with
  `atan2`;
- compute a vector's length, a dot product and a 2D cross product, and say what their
  signs mean;
- decide which side of a BSP partition a point is on, and where a path crosses a wall;
- interpolate with `lerp`;
- project a map point to a screen column and a height to a screen row.

## Exercises

1. Convert 225 degrees to radians and to BAM (hex).
2. A player at (0, 0) faces 30 degrees and walks 10 units. Where is she?
3. What does `atan2f(-1.0f, 0.0f)` return, in radians and degrees? Which compass
   direction is that?
4. Compute the length of (-6, 8) and the dot product of (-6, 8) with (1, 0). What does
   the sign of the dot product say?
5. A partition starts at (64, 64) with direction (0, 128) (pointing north). Which side
   does `map_node_side` return for the point (0, 100)? For (100, 100)?
6. Using `map_cross`, does a path from (0, 0) moving (0, 100) cross the wall from
   (-20, 30) to (20, 30)? If so, at what t?
7. The eye is at (0, 0) facing north (a = 90 degrees). Where on the 320-pixel screen does
   the vertex (-40, 200) appear?
8. Why is `HW` both the focal length and the centre column, and what field of view does
   that give?

## Answers

1. 225 x pi / 180 = 3.927 radians. BAM: 225 / 360 x 2^32 = 0.625 x 2^32 = 0xA0000000
   (= ANG180 + ANG45 = 0x80000000 + 0x20000000).
2. x = cos 30 x 10 = 0.8660 x 10 = 8.66, y = sin 30 x 10 = 0.5 x 10 = 5: (8.66, 5).
3. -pi / 2 = -1.5708 radians = -90 degrees: straight south (dy negative, dx zero).
   `atan2` returns values in [-pi, +pi] `[C11 7.12.4.4]`, so south is -90 rather than
   270.
4. Length sqrt(36 + 64) = 10. Dot product with (1, 0) = -6: negative, so the vector
   points away from east (it goes 6 units west).
5. n = (64, 64), d = (0, 128). For (0, 100): (100 - 64) x 0 = 0 >= 128 x (0 - 64) =
   -8192 -> true -> 1 (back, left). For (100, 100): 0 >= 128 x 36 = 4608 -> false -> 0
   (front, right). Facing north, west (x = 0) is on the left. Correct.
6. D = (0, 100), E = (40, 0), den = 0 x 0 - 100 x 40 = -4000. W = (-20 - 0, 30 - 0) =
   (-20, 30). t = (W x E) / den = ((-20) x 0 - 30 x 40) / -4000 = -1200 / -4000 = 0.3.
   s = (W x D) / den = ((-20) x 100 - 30 x 0) / -4000 = -2000 / -4000 = 0.5. Both in
   0..1: yes, at t = 0.3, the point (0, 30).
7. cos 90 = 0, sin 90 = 1. tx = x sin a - y cos a = -40 x 1 - 200 x 0 = -40;
   tz = x cos a + y sin a = 0 + 200 = 200. sx = 160 + (-40) x 160 / 200 = 160 - 32 =
   128: 32 pixels left of centre (west is on the left when facing north).
8. The centre column of a 320-pixel screen is 160, and choosing the focal length equal
   to half the width makes a point 45 degrees off-centre (`tx = tz`) land exactly on the
   screen edge. The field of view is therefore 90 degrees, the same as Doom's
   `FIELDOFVIEW` `[DOOM r_main.c:48]`.

> **Next:** [Preamble 22 - What Is Doom?](preamble-22-what-is-doom.md)
