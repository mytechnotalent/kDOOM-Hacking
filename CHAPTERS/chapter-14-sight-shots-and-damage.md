# Chapter 14 - Sight, Shots and Damage

> **Before you start:** [Chapter 13 - Movement and Collision](chapter-13-movement-and-collision.md)
>
> **Goal:** write the part of `mobj.c` that decides who can see whom, fires bullets and
> projectiles, hurts and kills objects, and blows things up.
>
> **Files:** `src/mobj.c` lines 187-197, 212-397, 429-459 and 842-893.

## What you'll build

In Chapter 12 objects learned to exist and animate. In Chapter 13 they learned to move
without walking through walls. This chapter gives them teeth. When you finish it, kDOOM
can answer six questions that every shooter must answer many times per second:

1. **Can A see B?** (`mobj_sight`, with the helper `blocks_sight`)
2. **Where does a bullet land?** (`mobj_hitscan`, with `shot_z`, `shot_blocked`,
   `wall_hit`, `ray_hit`, `shootable`, `first_target`, `bullet_mark`, `impact`)
3. **What is the player aiming at?** (`mobj_aim`)
4. **How does a fireball or rocket fly?** (`mobj_missile`, `launch`, `missile_think`,
   `explode`)
5. **What happens when something is hurt or killed?** (`mobj_damage`, `hurt`, `kill`)
6. **What does an explosion do to everything near it?** (`radius_damage`)

There is also a seventh, small one: **which sleeping monsters hear the player fire?**
(`mobj_noise`).

Together these are 280 lines of `src/mobj.c`. Most functions are only three to eight
lines long, because the code style of kDOOM (Preamble 23) limits every function body to
8 lines. The ideas, though, are the heart of the game: every shotgun blast, every imp
fireball and every exploding barrel goes through this code.

## New idea: rays and fractions

Almost everything in this chapter is built on one small piece of geometry: a **ray**
described by a start point and a **delta**, and a **fraction** that says how far along
the ray something happens.

### A ray as start plus delta

A ray here is a straight line segment on the map, seen from above (the 2D map plane,
where `x` grows to the east and `y` grows to the north). It is described by:

- a **start point** `(ax, ay)`, for example the shooter's position, and
- a **delta** `(dx, dy)`: how far the end point is from the start in `x` and in `y`.

The end point is therefore `(ax + dx, ay + dy)`. If a player stands at `(100, 200)`,
faces east (angle 0 radians) and fires a bullet with a range of 2048 map units, the
delta is `(cos(0) * 2048, sin(0) * 2048) = (2048, 0)` and the end point is
`(2148, 200)`.

### The fraction t

Any point on the ray can be named by a single number `t`, the **fraction**:

```
point(t) = (ax + dx * t, ay + dy * t)
```

`t = 0` is the start, `t = 1` is the end, `t = 0.5` is halfway. With the ray above,
`t = 0.25` is `(100 + 2048 * 0.25, 200 + 0 * 0.25) = (612, 200)`, which is 512 units in
front of the player. Because the ray is 2048 units long, a fraction converts to a
distance by multiplying by 2048: `0.25 * 2048 = 512`.

Fractions are handy because comparing them is the same as comparing distances along the
ray: the thing with the smaller `t` is the thing that is hit first. They are also
independent of the ray's length: whether the ray is 64 units (a punch) or 2048 units (a
bullet), `t = 1` always means "the end".

Chapter 9 wrote the function that intersects a ray with a linedef. It is declared in
`map.h` and defined at `[kDOOM src/map.c:270]`:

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

It returns exactly the fraction `t` described above (between 0 and 1) when the ray
crosses the linedef, and `-1` when it does not. Every function in this chapter that
deals with walls calls it, and every one of them tests the answer with `>= 0` to mean
"crosses".

### Two kinds of shot

Doom has two kinds of attack that travel through the world:

- A **hitscan** attack (pistol, shotgun, chaingun, zombiemen, the Spider Mastermind) is
  instant. The game traces a ray in the same tick the trigger is pulled, finds the first
  wall or object along it, and applies the damage at once. Nothing flies.
- A **projectile** (also called a **missile**: imp fireballs, rockets, plasma, the BFG
  ball) is a real object. It is spawned in front of the shooter with a velocity, moves a
  fixed number of units every tick, and only does damage when it touches something.

Both kinds end in the same place: `mobj_damage`, which subtracts health and decides
between pain and death.

### Words used in this chapter

- **Tick**: one step of the game simulation. kDOOM, like Doom, runs 35 ticks per second.
- **Hit points / health**: a number in every object. Damage subtracts from it; at 0 or
  below the object dies.
- **Momentum** (`momx`, `momy`, `momz`): how many map units an object moves per tick
  along each axis.
- **Owner**: for a projectile, the object that fired it. Damage dealt by the projectile
  is credited to the owner, so the victim knows whom to blame.
- **Puff**: the small grey smoke cloud (sprite `PUFF`) that appears where a bullet hits
  a wall. **Blood**: the red splash (sprite `BLUD`) where a bullet hits a creature.
- **Splash damage** or **radius damage**: damage from an explosion that hurts everything
  near it, not just what it touched.
- **Line of sight**: an unblocked straight path between two objects.

## How the original Doom did it

kDOOM is written from scratch, but it reproduces Doom's behaviour closely enough that the
game feels the same. Here is what the original does, so that you can see exactly where
kDOOM follows it and where it takes a shorter road.

### Sight: P_CheckSight

Doom's sight test is `P_CheckSight` at `[DOOM p_sight.c:300]`. It first consults the
**REJECT** lump, a precomputed table with one bit per pair of sectors that says "these
two sectors can never see each other"; if the bit is set it returns false at once
`[DOOM p_sight.c:320]`. Otherwise it computes the eye height of the looker,
three quarters of its height above its feet:

```c
    sightzstart = t1->z + t1->height - (t1->height>>2);
```

`[DOOM p_sight.c:334]`, then walks the BSP tree (`return P_CrossBSPNode (numnodes-1);`
at `[DOOM p_sight.c:346]`) checking every two-sided line on the way, narrowing a
vertical window of slopes so that a high ledge or a low ceiling can block the view.

kDOOM keeps only the flat (2D) part of that idea: a line blocks sight if it is
one-sided or if its opening is closed (a shut door). It ignores REJECT and ignores
heights, and it simply tests every linedef in the map.

### Bullets: P_LineAttack and PTR_ShootTraverse

A Doom bullet is fired by `P_LineAttack` `[DOOM p_map.c:1063]`. It starts the bullet at
the shooter's **shoot height**:

```c
    shootz = t1->z + (t1->height>>1) + 8*FRACUNIT;
```

`[DOOM p_map.c:1078]`, that is half the shooter's height plus 8 units above its feet
(`FRACUNIT` is Doom's fixed-point 1.0). The same formula appears in `P_AimLineAttack`
`[DOOM p_map.c:1036]`, which is called first to find a target and a vertical **slope**
(how steeply up or down the bullet travels) so that a player can hit a monster on a
ledge without looking up. kDOOM's `shot_z` uses exactly this height.

Each line and thing the ray meets is handed to `PTR_ShootTraverse` `[DOOM p_map.c:899]`
in order of distance. For a line that stops the shot it pulls the hit point back by 4
units so the puff appears in front of the wall, not inside it:

```c
	frac = in->frac - FixedDiv (4*FRACUNIT,attackrange);
```

`[DOOM p_map.c:951]`. It also refuses to make a puff on the sky (`// don't shoot the
sky!` at `[DOOM p_map.c:958]`), then spawns a puff `[DOOM p_map.c:968]`. For a thing it
pulls back by 10 units `[DOOM p_map.c:997]` and spawns either a puff (for things with
`MF_NOBLOOD`, `[DOOM p_map.c:1005-1006]`) or blood `[DOOM p_map.c:1008]`. A line with a
special is also told it was shot: `P_ShootSpecialLine (shootthing, li);`
`[DOOM p_map.c:920]` (this is how "gun-triggered" doors open).

### Puffs and blood

`P_SpawnPuff` `[DOOM p_mobj.c:812]` and `P_SpawnBlood` `[DOOM p_mobj.c:839]` create the
effect objects, give them a little upward momentum (`th->momz = FRACUNIT;` at
`[DOOM p_mobj.c:822]`, `th->momz = FRACUNIT*2;` at `[DOOM p_mobj.c:849]`) and randomise
their timing. kDOOM spawns the same objects but keeps them still.

### Projectiles: P_SpawnMissile

A monster's projectile comes from `P_SpawnMissile` `[DOOM p_mobj.c:889]`. It is created
32 units above the shooter's feet:

```c
		      source->z + 4*8*FRACUNIT, type);
```

`[DOOM p_mobj.c:900]`, turned toward the target, given horizontal momentum from its
speed and a vertical momentum that will carry it to the target's height by the time it
has covered the distance:

```c
    th->momz = (dest->z - source->z) / dist;
```

`[DOOM p_mobj.c:923]`, where `dist` is the distance divided by the speed, i.e. the
number of ticks of flight. Then `P_CheckMissileSpawn (th);` `[DOOM p_mobj.c:924]`
nudges it forward half a tick and explodes it at once if it starts inside a wall
`[DOOM p_mobj.c:868]`. A player's missile is aimed vertically with `P_AimLineAttack`
`[DOOM p_mobj.c:949]` and given `th->momz = FixedMul( th->info->speed, slope);`
`[DOOM p_mobj.c:984]`.

When a projectile hits a thing, `PIT_CheckThing` deals its damage:

```c
	damage = ((P_Random()%8)+1)*tmthing->info->damage;
```

`[DOOM p_map.c:323]`: the projectile's damage times a random number from 1 to 8.
Before that it skips things of the same species as the shooter, so imps cannot hurt
imps with fireballs (`// Don't hit same species as originator.`
`[DOOM p_map.c:304]`). When it hits a wall, `P_XYMovement` explodes it, unless the wall
leads up into the sky, in which case it silently vanishes (the "sky hack" around
`[DOOM p_mobj.c:178]`). Exploding is `P_ExplodeMissile` `[DOOM p_mobj.c:90]`: stop,
switch to the death state, clear `MF_MISSILE` (`[DOOM p_mobj.c:101]`) and play the
death sound.

### Damage: P_DamageMobj and P_KillMobj

`P_DamageMobj` `[DOOM p_inter.c:775]` is the single entry point for hurting anything.
It halves damage on the easiest skill (`[DOOM p_inter.c:800]`), pushes the victim away
from the attacker (the **thrust** or knockback, `[DOOM p_inter.c:817]`), lets armour
absorb part of the damage for the player (`[DOOM p_inter.c:856]`), subtracts health and
calls `P_KillMobj (source, target);` when health reaches zero `[DOOM p_inter.c:890]`.
Otherwise it rolls the **pain chance**:

```c
    if ( (P_Random () < target->info->painchance)
```

`[DOOM p_inter.c:894]`, marks the monster `MF_JUSTHIT` so it fights back
`[DOOM p_inter.c:897]`, makes the attacker its new target with a **threshold** (a
countdown during which it will not switch targets, `[DOOM p_inter.c:911]`) and wakes it
if it was asleep `[DOOM p_inter.c:914]`.

`P_KillMobj` `[DOOM p_inter.c:668]` removes the shootable and floating flags, shrinks
the corpse (`target->height >>= 2;` at `[DOOM p_inter.c:681]`), picks a normal or a
gory **xdeath** state `[DOOM p_inter.c:720]`, and drops an item from a hard-coded
`switch`: a clip for the Wolfenstein SS and the zombieman `[DOOM p_inter.c:739-741]`, a
shotgun for the shotgun guy `[DOOM p_inter.c:744]`, a chaingun for the chaingunner
`[DOOM p_inter.c:748]`, spawned on the floor at `[DOOM p_inter.c:756]`.

### Explosions: P_RadiusAttack

Rockets and barrels call `A_Explode`, which is simply
`P_RadiusAttack ( thingy, thingy->target, 128 );` `[DOOM p_enemy.c:1600]`. The action
sits on a particular frame of the death animation: `S_EXPLODE1` for the rocket
`[DOOM info.c:263]` and `S_BEXP4`, the fourth barrel explosion frame `[DOOM info.c:947]`.
`P_RadiusAttack` `[DOOM p_map.c:1206]` visits every thing near the blast and calls
`PIT_RadiusAttack` `[DOOM p_map.c:1164]` on it, which:

- skips things that are not shootable,
- skips the Cyberdemon and the Spider Mastermind, which are immune
  (`[DOOM p_map.c:1175]`),
- measures distance as the larger of the `x` and `y` gaps (`dist = dx>dy ? dx : dy;` at
  `[DOOM p_map.c:1182]`, a square-shaped "Chebyshev" distance) minus the victim's radius,
- requires line of sight from the blast (`[DOOM p_map.c:1191]`),
- and deals `bombdamage - dist`, so 128 at the centre falling to 1 at the edge
  (`[DOOM p_map.c:1194]`).

The BFG ball does not use `A_Explode` at all: its landing frame calls `A_BFGSpray`
`[DOOM info.c:255]`, which fires 40 invisible tracers from the player.

### Noise: P_NoiseAlert

When the player fires, Doom calls `P_NoiseAlert` `[DOOM p_enemy.c:159]`, which floods
outward through the sectors with `P_RecursiveSound` `[DOOM p_enemy.c:106]`, passing
through any open two-sided line, so that monsters in rooms the player cannot see still
wake up.

### What kDOOM simplifies

kDOOM follows the rules above where they matter for play, and deliberately leaves out
the rest. The `README.md` "Not implemented" section lists some of these; the others are
visible in the code below.

| Doom does | kDOOM does |
|-----------|------------|
| REJECT table and height-aware BSP sight check | Every linedef tested in 2D; only one-sided and closed lines block |
| Bullets and missiles aim up and down at targets (slopes) | Bullets fly flat at `shot_z`; only missiles get a vertical speed toward their target |
| Knockback (thrust) on every hit | No knockback |
| Same-species missile immunity | Any shootable object except the owner is hit |
| Cyberdemon and Spider immune to splash | Everything shootable takes splash |
| Splash on a later death frame (`A_Explode`) | Splash at the very start of the death sequence |
| BFG fires 40 tracers (`A_BFGSpray`) | BFG ball is an ordinary exploding projectile |
| Chebyshev distance for splash | True (Euclidean) distance |
| Noise floods through open sectors | "Noise" wakes monsters that can see the shooter |
| Gory xdeath states, corpse height shrink, drop flag | One death sequence; the drop comes from the `drop` column of the thing table |
| Puffs and blood drift upward, random timing | Puffs and blood stay where they appear |

The README states the noise rule in its own words: "Monsters wake up when they see you
or when you fire within their line of sight; gunfire does not travel through open rooms
as in Doom."

## The C you need

Every construct below has been met in the preambles; here is a reminder of the exact
rule for each, because this chapter leans on them hard.

- **`static` functions.** A function declared `static` at file scope has internal
  linkage: only this `.c` file can call it `[C11 6.2.2]` (paragraph 3). Everything in
  this chapter except the six `mobj_` functions is `static`.
- **Short-circuit `&&` and `||`.** `a && b` does not evaluate `b` when `a` is 0
  `[C11 6.5.13]` (paragraph 4); `a || b` does not evaluate `b` when `a` is non-zero
  `[C11 6.5.14]` (paragraph 4). kDOOM relies on this to avoid touching a NULL pointer
  and to avoid expensive tests.
- **The conditional operator `c ? x : y`.** Only one of `x` and `y` is evaluated
  `[C11 6.5.15]` (paragraph 4).
- **The comma operator `a, b`.** `a` is evaluated and thrown away, then `b` is
  evaluated and is the result `[C11 6.5.17]` (paragraph 2). kDOOM uses it to do two
  assignments in one statement, which keeps function bodies short.
- **Assignment has a value.** `x -= 5` stores the new value and the whole expression
  *is* that new value `[C11 6.5.16]` (paragraph 3); compound assignment `-=` is
  described in `[C11 6.5.16.2]`.
- **Relational operators give `int` 0 or 1** `[C11 6.5.8]` (paragraph 6), and `!`
  gives 1 for 0 and 0 for anything else `[C11 6.5.3.3]` (paragraph 5).
- **Bitwise `&`, `|`, `~`.** `flags & MF_X` keeps only that bit `[C11 6.5.10]`;
  `a | b` combines bits `[C11 6.5.12]`; `~` flips every bit `[C11 6.5.3.3]`.
- **`->`** reads a member through a pointer `[C11 6.5.2.3]` (paragraph 4).
- **Pointer to a pointer.** A parameter `line_t **hit` holds the address of a caller's
  `line_t *` variable; `*hit = l` stores into that variable `[C11 6.5.3.2]`. This is how
  a C function returns a second result.
- **Float to int.** A cast `(int)` drops the fractional part, toward zero
  `[C11 6.3.1.4]` (paragraph 1): `(int)(127.9f)` is 127.
- **Maths functions** from `<math.h>`: `fminf` and `fmaxf` return the smaller and larger
  of two floats `[C11 7.12.12.3]`, `[C11 7.12.12.2]`; `cosf` and `sinf`
  `[C11 7.12.4.5]`, `[C11 7.12.4.6]`. **`rand()`** returns a pseudo-random int from 0 to
  `RAND_MAX` `[C11 7.22.2.1]`.

## The code

The listings below are copied exactly from `src/mobj.c`. They are in file order; the
helpers from Chapters 12, 13 and 15 that sit between them in the file are left out here
and taught in those chapters.

### Sight helper

**src/mobj.c lines 187-197**
```c
/**
 * @brief Whether a linedef blocks sight
 *
 * @param l linedef
 * @return true if one-sided or closed
 */
static bool blocks_sight(const line_t *l) {
  return !l->back || fminf(l->front->ceil, l->back->ceil) <=
                         fmaxf(l->front->floor, l->back->floor);
}

```

### Explosions, death and pain

**src/mobj.c lines 212-259**
```c
/**
 * @brief Damage everything near an explosion
 *
 * @param src exploding object
 * @param owner object credited with the damage (may be NULL)
 */
static void radius_damage(mobj_t *src, mobj_t *owner) {
  for (int i = 0; i < hiwater; ++i) {
    mobj_t *o = &g_mobjs[i];
    float d = o->info ? fmaxf(dist(src, o) - o->info->radius, 0) : BLAST;
    if (o != src && d < BLAST && (o->flags & MF_SHOOTABLE) &&
        mobj_sight(src, o))
      mobj_damage(o, owner, (int)(BLAST - d));
  }
}

/**
 * @brief Kill an object: death animation, sound, drops and boss actions
 *
 * @param t object that ran out of health
 */
static void kill(mobj_t *t) {
  t->flags &= ~(MF_SHOOTABLE | MF_SOLID | MF_FLOAT);
  mobj_set_seq(t, SEQ_DEATH);
  sound_play(t->info->snd[3], t->x, t->y);
  if (t->info->drop)
    mobj_spawn(t->info->drop, t->x, t->y, ONFLOOR);
  if (t->flags & MF_COUNTKILL)
    spec_boss_death(t->info->type);
}

/**
 * @brief React to damage: retarget, wake up and maybe flinch
 *
 * @param t object that was hurt
 * @param src attacker (may be NULL)
 */
static void hurt(mobj_t *t, mobj_t *src) {
  if (src && src != t && src->health > 0 && (t->flags & MF_COUNTKILL))
    t->target = src;
  if (t->seq == SEQ_SPAWN && (t->flags & MF_COUNTKILL) && t->target)
    mobj_set_seq(t, SEQ_CHASE);
  if (rand() % 256 >= t->info->pain)
    return;
  mobj_set_seq(t, SEQ_PAIN);
  sound_play(t->info->snd[2], t->x, t->y);
}

```

### Bullets

**src/mobj.c lines 260-382**
```c
/**
 * @brief Height a shooter fires from
 *
 * @param src shooter
 * @return world height
 */
static float shot_z(const mobj_t *src) {
  return src->z + src->info->height / 2 + 8.0f;
}

/**
 * @brief Whether a linedef stops a shot at a height
 *
 * @param l linedef
 * @param z shot height
 * @return true if the shot hits the wall
 */
static bool shot_blocked(const line_t *l, float z) {
  return !l->back || z <= fmaxf(l->front->floor, l->back->floor) ||
         z >= fminf(l->front->ceil, l->back->ceil);
}

/**
 * @brief Nearest wall that stops a shot
 *
 * @param src shooter
 * @param dx ray delta x
 * @param dy ray delta y
 * @param hit receives the wall, or NULL
 * @return fraction along the ray (1 if nothing is hit)
 */
static float wall_hit(const mobj_t *src, float dx, float dy, line_t **hit) {
  float best = 1.0f, z = shot_z(src);
  for (int i = 0; i < g_map.num_lines; ++i) {
    line_t *l = &g_map.lines[i];
    float t = map_cross(src->x, src->y, dx, dy, l);
    if (t >= 0 && t < best && shot_blocked(l, z))
      best = t, *hit = l;
  }
  return best;
}

/**
 * @brief Where a ray passes through an object's circle
 *
 * @param src ray start object
 * @param dx ray delta x
 * @param dy ray delta y
 * @param o object
 * @return fraction along the ray, or 2 if missed
 */
static float ray_hit(const mobj_t *src, float dx, float dy, const mobj_t *o) {
  float t = ((o->x - src->x) * dx + (o->y - src->y) * dy) / (dx * dx + dy * dy);
  float px = src->x + dx * t - o->x, py = src->y + dy * t - o->y;
  return t > 0 && px * px + py * py < o->info->radius * o->info->radius
             ? t
             : 2.0f;
}

/**
 * @brief Whether an object can be hit by a shooter
 *
 * @param o object
 * @param src shooter
 * @return true if alive, shootable and not the shooter
 */
static bool shootable(const mobj_t *o, const mobj_t *src) {
  return o->info && o != src && (o->flags & MF_SHOOTABLE);
}

/**
 * @brief First shootable object along a ray, before a limit
 *
 * @param src shooter
 * @param dx ray delta x
 * @param dy ray delta y
 * @param t in: limit fraction, out: fraction of the hit
 * @return object or NULL
 */
static mobj_t *first_target(mobj_t *src, float dx, float dy, float *t) {
  mobj_t *best = NULL;
  for (int i = 0; i < hiwater; ++i) {
    mobj_t *o = &g_mobjs[i];
    float h = shootable(o, src) ? ray_hit(src, dx, dy, o) : 2.0f;
    if (h < *t)
      *t = h, best = o;
  }
  return best;
}

/**
 * @brief Spawn blood or a puff where a bullet landed
 *
 * @param src shooter
 * @param o object hit, or NULL for a wall
 * @param x hit x
 * @param y hit y
 */
static void bullet_mark(const mobj_t *src, const mobj_t *o, float x, float y) {
  mobj_spawn(o ? T_BLOOD : T_PUFF, x, y,
             o ? o->z + o->info->height / 2 : shot_z(src));
}

/**
 * @brief Apply a bullet's effect where it landed
 *
 * @param src shooter
 * @param o object hit, or NULL
 * @param wall wall hit, or NULL
 * @param dmg damage
 * @param x hit x
 * @param y hit y
 */
static void impact(mobj_t *src, mobj_t *o, line_t *wall, int dmg, float x,
                   float y) {
  if (o)
    mobj_damage(o, src, dmg);
  else if (wall)
    spec_shoot(wall, src);
  if (o || wall)
    bullet_mark(src, o, x, y);
}

```

### Projectile launch

**src/mobj.c lines 383-397**
```c
/**
 * @brief Point a projectile and set its velocity
 *
 * @param m projectile
 * @param angle direction in radians
 * @param dest object to aim at vertically (may be NULL)
 */
static void launch(mobj_t *m, float angle, const mobj_t *dest) {
  float sp = m->info->speed, d = dest ? fmaxf(dist(m, dest), 1.0f) : 1.0f;
  m->angle = angle;
  m->momx = cosf(angle) * sp;
  m->momy = sinf(angle) * sp;
  m->momz = dest ? (dest->z + dest->info->height / 2 - m->z) * sp / d : 0;
}

```

### Projectile flight and explosion

**src/mobj.c lines 429-459**
```c
/**
 * @brief Blow up a projectile
 *
 * @param mo projectile
 */
static void explode(mobj_t *mo) {
  mo->momx = mo->momy = mo->momz = 0;
  if (mo->sector->sky && mo->z + 8.0f >= mo->sector->ceil)
    mobj_remove(mo);
  else
    mobj_set_seq(mo, SEQ_DEATH);
  if (mo->info)
    sound_play(mo->info->snd[3], mo->x, mo->y);
}

/**
 * @brief Move a projectile one tick, exploding on impact
 *
 * @param mo projectile
 */
static void missile_think(mobj_t *mo) {
  float nx = mo->x + mo->momx, ny = mo->y + mo->momy;
  mobj_t *hit = touching(mo, nx, ny);
  mo->z += mo->momz;
  if (hit)
    mobj_damage(hit, mo->owner, roll(mo->info->damage, mo->info->dice));
  if (hit || !mobj_try_move(mo, nx, ny) || mo->z < mo->sector->floor ||
      mo->z + 8.0f > mo->sector->ceil)
    explode(mo);
}

```

### The public functions

**src/mobj.c lines 842-893**
```c
void mobj_damage(mobj_t *t, mobj_t *src, int dmg) {
  if (!(t->flags & MF_SHOOTABLE) || t->health <= 0)
    return;
  if (t == g_player.mo)
    dmg = player_absorb(dmg);
  if ((t->health -= dmg) <= 0)
    kill(t);
  else
    hurt(t, src);
}

bool mobj_sight(const mobj_t *a, const mobj_t *b) {
  for (int i = 0; i < g_map.num_lines; ++i)
    if (blocks_sight(&g_map.lines[i]) &&
        map_cross(a->x, a->y, b->x - a->x, b->y - a->y, &g_map.lines[i]) >= 0)
      return false;
  return true;
}

void mobj_hitscan(mobj_t *src, float angle, float range, int dmg) {
  float dx = cosf(angle) * range, dy = sinf(angle) * range;
  line_t *wall = NULL;
  float t = wall_hit(src, dx, dy, &wall);
  mobj_t *o = first_target(src, dx, dy, &t);
  t -= o ? 0.0f : 4.0f / range;
  impact(src, o, wall, dmg, src->x + dx * t, src->y + dy * t);
}

mobj_t *mobj_aim(mobj_t *src, float angle, float range) {
  float dx = cosf(angle) * range, dy = sinf(angle) * range;
  line_t *wall = NULL;
  float t = wall_hit(src, dx, dy, &wall);
  return first_target(src, dx, dy, &t);
}

void mobj_missile(mobj_t *src, int type, float angle, const mobj_t *dest) {
  mobj_t *m = mobj_spawn(type, src->x, src->y, src->z + 32.0f);
  if (!m)
    return;
  m->owner = src;
  launch(m, angle, dest);
  sound_play(m->info->snd[0], m->x, m->y);
}

void mobj_noise(mobj_t *src) {
  for (int i = 0; i < hiwater; ++i) {
    mobj_t *mo = &g_mobjs[i];
    if (mo->info && (mo->flags & MF_COUNTKILL) && mo->health > 0 &&
        mo->seq == SEQ_SPAWN && mobj_sight(mo, src))
      wake(mo, src);
  }
}
```

## Line by line

### blocks_sight

```c
/**
 * @brief Whether a linedef blocks sight
 *
```

`/**` opens a Doxygen comment block (Preamble 23): a comment that documentation tools
read. `@brief` gives the one-line summary: this function answers "does this linedef stop
anyone from seeing through it?". The lone ` *` is a blank line inside the comment that
separates the summary from the details.

```c
 * @param l linedef
 * @return true if one-sided or closed
 */
```

`@param l` documents the only parameter, a linedef. `@return` says what comes back:
`true` for a one-sided wall or for a two-sided line whose opening is closed. ` */` ends
the comment.

```c
static bool blocks_sight(const line_t *l) {
```

`static` keeps the function private to `mobj.c` `[C11 6.2.2]`. It returns `bool`
(`true`/`false`, from `<stdbool.h>`, `[C11 7.18]`). The parameter is a pointer to a
`line_t` (Chapter 7); `const` promises not to change the line `[C11 6.7.3]`.

```c
  return !l->back || fminf(l->front->ceil, l->back->ceil) <=
                         fmaxf(l->front->floor, l->back->floor);
```

Two tests joined by `||`.

- `!l->back`: `back` is the sector behind the line, `NULL` for a one-sided line
  (Chapter 7). `!NULL` is 1, so a solid wall blocks sight, and because of `||`
  `[C11 6.5.14]` the second half is then never evaluated, which is important: it would
  read through the NULL pointer.
- Otherwise the line has two sides. The **opening** is the vertical gap through which
  one could see: its top is the lower of the two ceilings
  (`fminf(l->front->ceil, l->back->ceil)`) and its bottom is the higher of the two
  floors (`fmaxf(l->front->floor, l->back->floor)`). If top `<=` bottom the gap has
  zero height: a closed door, or a lift raised to the ceiling.

Example: a door sector whose floor is 0 and ceiling 0 (closed) next to a room with floor
0 and ceiling 128. Top = `fminf(128, 0)` = 0, bottom = `fmaxf(0, 0)` = 0, `0 <= 0` is
true, so the door blocks sight. When the door rises to 72 the top becomes 72, `72 <= 0`
is false, and monsters can see through it. This is the same opening that Doom computes
in `P_LineOpening` (Chapter 13); a step or a window sill does **not** block kDOOM's
sight, because heights of the eyes are never compared.

```c
}

```

The closing brace ends the function, and the blank line separates it from the next one.

### radius_damage

```c
/**
 * @brief Damage everything near an explosion
 *
```

The Doxygen block opens; the summary says this function hurts every object close to an
explosion.

```c
 * @param src exploding object
 * @param owner object credited with the damage (may be NULL)
 */
```

`src` is the thing that explodes (a barrel or a rocket). `owner` is who gets the blame:
the player who fired the rocket, or `NULL` for a barrel nobody owns. A monster hurt by
the blast turns on the owner (see `hurt` below), which is why the owner matters.

```c
static void radius_damage(mobj_t *src, mobj_t *owner) {
```

Private, returns nothing (`void`). Both parameters are non-`const` pointers because
damaging objects changes them.

```c
  for (int i = 0; i < hiwater; ++i) {
    mobj_t *o = &g_mobjs[i];
```

Loop over every slot of the object pool `g_mobjs` that has ever been used this map:
`hiwater` is "one past the highest slot ever used" (Chapter 12), so slots above it are
certainly empty and are skipped. `o` points at the slot being examined (`&` takes the
address of an array element `[C11 6.5.3.2]`).

```c
    float d = o->info ? fmaxf(dist(src, o) - o->info->radius, 0) : BLAST;
```

`d` is how far the blast is from the *edge* of object `o`.

- `o->info` is `NULL` for a free slot. In that case the conditional `?:`
  `[C11 6.5.15]` picks `BLAST` (128), a distance that will fail the range test below,
  and never evaluates the left branch, which would read `o->info->radius` through NULL.
- Otherwise `dist(src, o)` is the straight-line distance between the two centres on the
  map plane (Chapter 12, it uses `hypotf`), minus the victim's radius. A big monster is
  therefore hit by a blast that reaches its edge, not only its centre. `fmaxf(..., 0)`
  clamps the result so a blast inside the victim counts as distance 0.

```c
    if (o != src && d < BLAST && (o->flags & MF_SHOOTABLE) &&
        mobj_sight(src, o))
```

Four conditions, all needed, tested left to right and stopping at the first false one
`[C11 6.5.13]`:

1. `o != src`: the exploding thing does not hurt itself.
2. `d < BLAST`: within 128 units.
3. `o->flags & MF_SHOOTABLE`: only things that can take damage (monsters, the player,
   barrels). Corpses lost this flag when they died.
4. `mobj_sight(src, o)`: a wall between the blast and the victim protects it, like
   Doom's sight check in `PIT_RadiusAttack` `[DOOM p_map.c:1191]`. It is last because
   it is the slowest test (it scans every linedef).

```c
      mobj_damage(o, owner, (int)(BLAST - d));
```

Damage is `128 - d`, converted to `int` by dropping the fraction `[C11 6.3.1.4]`:

| `d` (units from the victim's edge) | damage |
|---|---|
| 0 (blast touches or is inside the victim) | 128 |
| 64 | 64 |
| 127 | 1 |
| 127.5 | `(int)0.5` = 0 |
| 128 or more | no call at all |

So the damage falls in a straight line from 128 to 0 over 128 units, just as in Doom
(`bombdamage - dist`, `[DOOM p_map.c:1194]`). A player standing with his edge 40 units
from a rocket's impact takes 88 points before armour. The attacker passed on is
`owner`, so the victim blames whoever fired.

```c
  }
}

```

The first brace closes the loop body, the second the function. Then the blank
separator line.

**Chain reactions.** `mobj_damage` may kill a barrel. `kill` (next) clears the barrel's
`MF_SHOOTABLE` flag *before* it calls `mobj_set_seq(t, SEQ_DEATH)`, and Chapter 12's
`mobj_set_seq` calls `radius_damage` for objects with `MF_EXPLODE` as soon as their death
sequence starts. So a barrel killed by a blast explodes at once, inside the first
blast's loop, and its own blast cannot hit itself again (it is no longer shootable) or
the barrel that is already dying. A row of barrels therefore goes off in the same tick,
one recursive call per barrel. In Doom the second barrel would explode a few frames
later, on its `S_BEXP4` frame `[DOOM info.c:947]`; kDOOM's chain is instant.

### kill

```c
/**
 * @brief Kill an object: death animation, sound, drops and boss actions
 *
```

The summary lists the four jobs of `kill`.

```c
 * @param t object that ran out of health
 */
static void kill(mobj_t *t) {
```

`t` (target) is the object whose health has just reached 0 or less. `kill` is only
called from `mobj_damage`.

```c
  t->flags &= ~(MF_SHOOTABLE | MF_SOLID | MF_FLOAT);
```

`MF_SHOOTABLE | MF_SOLID | MF_FLOAT` is the bit pattern `2 | 1 | 32 = 35` (values from
`info.h`, Chapter 10). `~` flips every bit `[C11 6.5.3.3]`, giving a mask with
everything *except* those three bits set, and `&=` `[C11 6.5.16.2]` keeps only the
other flags. After this line the corpse cannot be shot again, does not block movement,
and no longer flies, so a dead Cacodemon falls: Chapter 12's `think` puts objects that are
not living monsters on the floor every tick. Doom clears shootable and float too
`[DOOM p_inter.c:668]`, and clears solid in `A_Fall` a few frames later.

```c
  mobj_set_seq(t, SEQ_DEATH);
```

Start the death animation (Chapter 12). For an object with `MF_EXPLODE` (barrels), this
same call triggers `radius_damage`.

```c
  sound_play(t->info->snd[3], t->x, t->y);
```

Play the death sound, slot 3 of the four sound names in the thing table (sight, attack,
pain, death). `sound_play` (Chapter 25) accepts `NULL` and then plays nothing. Doom
plays it from the `A_Scream` action on a later death frame `[DOOM p_enemy.c:1535]`;
kDOOM plays it at once.

```c
  if (t->info->drop)
    mobj_spawn(t->info->drop, t->x, t->y, ONFLOOR);
```

If the thing table gives a drop type (non-zero), spawn that item where the monster died,
on the floor. The zombieman's row has drop 2007 (a clip), the shotgun guy 2001 (a
shotgun), the chaingunner 2002 (a chaingun). These are the same three drops Doom
hard-codes in a `switch` `[DOOM p_inter.c:739-748]`; kDOOM made them a column of data.
(Doom also drops a clip from the Wolfenstein SS; kDOOM's SS row has drop 0.)

```c
  if (t->flags & MF_COUNTKILL)
    spec_boss_death(t->info->type);
}
```

If the dead thing is a monster, tell the specials system which type just died.
`spec_boss_death` (declared in `spec.h`, written in the specials chapters 20-24) checks whether that was the last
of a boss type that triggers a map action, for example the Barons of Hell (type 3003) at the
end of E1M8, whose death lowers the floors tagged 666 (`[kDOOM src/spec.c:113]`). The flags were changed on the first line of `kill`, but
`MF_COUNTKILL` was not among the cleared bits, so the test still works. The brace closes
the function.

```c

```

The blank line between functions.

### hurt

```c
/**
 * @brief React to damage: retarget, wake up and maybe flinch
 *
```

`hurt` is what happens to an object that took damage and survived.

```c
 * @param t object that was hurt
 * @param src attacker (may be NULL)
 */
```

`src` is `NULL` when nothing is to blame: a crushing ceiling or a damaging floor
(`spec.c` calls `mobj_damage(o, NULL, 10);` at `[kDOOM src/spec.c:380]`).

```c
static void hurt(mobj_t *t, mobj_t *src) {
  if (src && src != t && src->health > 0 && (t->flags & MF_COUNTKILL))
    t->target = src;
```

A monster that is hurt turns on its attacker, provided:

- there *is* an attacker (`src` is not NULL, tested first so the other tests never
  touch a NULL pointer),
- it did not hurt itself (`src != t`, possible with its own rocket splash),
- the attacker is still alive,
- and the victim is a monster (`MF_COUNTKILL`); the player and barrels have no `target`
  to set.

This one rule creates Doom's famous **infighting**: when an imp's fireball strikes a
zombieman, `missile_think` reports the imp (the fireball's owner) as the attacker, and
the zombieman starts shooting the imp. Doom does the same in `P_DamageMobj`
`[DOOM p_inter.c:911]`, but also uses a `threshold` to keep a monster on one target for
a while; kDOOM switches every time.

```c
  if (t->seq == SEQ_SPAWN && (t->flags & MF_COUNTKILL) && t->target)
    mobj_set_seq(t, SEQ_CHASE);
```

A monster still in its idle spawn sequence (asleep) that now has a target wakes up and
starts chasing, as in `[DOOM p_inter.c:914]`. If it was hurt by a crusher and has no
target it keeps sleeping.

```c
  if (rand() % 256 >= t->info->pain)
    return;
```

The **pain chance** roll. `rand() % 256` is a number from 0 to 255 `[C11 7.22.2.1]`,
`[C11 6.5.5]`. The `pain` column of the thing table is "pain chance out of 256". If the
roll is at least the chance, no flinch: return. For the zombieman (`pain` 200) the roll
must be 0 to 199 to flinch: 200 chances in 256, about 78 percent. For the Cyberdemon
(`pain` 20) it is 20 in 256, under 8 percent. A `pain` of 256 (Lost Soul, Commander
Keen) always flinches because no roll reaches 256. This is Doom's
`P_Random () < target->info->painchance` `[DOOM p_inter.c:894]` written the other way
round.

```c
  mobj_set_seq(t, SEQ_PAIN);
  sound_play(t->info->snd[2], t->x, t->y);
}
```

Switch to the pain animation (Chapter 12; when it ends the monster returns to chasing)
and play the pain sound, slot 2. If the monster was in the middle of an attack, this
interrupts it, exactly like a flinch in Doom. The brace ends `hurt`.

```c

```

Separator line.

### shot_z

```c
/**
 * @brief Height a shooter fires from
 *
```

A bullet in kDOOM travels flat, at one height. This function says which.

```c
 * @param src shooter
 * @return world height
 */
static float shot_z(const mobj_t *src) {
```

It takes the shooter (read only) and returns a height in map units.

```c
  return src->z + src->info->height / 2 + 8.0f;
}
```

Feet height plus half the body height plus 8. For the player (`z` 0, height 56) that is
`0 + 28 + 8 = 36`. For a zombieman standing on a ledge at `z` 64 it is
`64 + 28 + 8 = 100`. It is Doom's `shootz` formula `[DOOM p_map.c:1078]` in floating
point. `height / 2` divides a `float` by the `int` 2; the 2 is converted to float first
(the usual arithmetic conversions, `[C11 6.3.1.8]`), so 57 / 2 would give 28.5, not 28.

```c

```

Separator line.

### shot_blocked

```c
/**
 * @brief Whether a linedef stops a shot at a height
 *
```

Unlike sight, a shot does care about heights: a bullet at height 36 hits a window sill
that is 48 high.

```c
 * @param l linedef
 * @param z shot height
 * @return true if the shot hits the wall
 */
```

The line, the height of the shot, and the answer.

```c
static bool shot_blocked(const line_t *l, float z) {
  return !l->back || z <= fmaxf(l->front->floor, l->back->floor) ||
         z >= fminf(l->front->ceil, l->back->ceil);
}
```

Three ways to hit the wall, any one is enough:

- the line is one-sided (`!l->back`), a solid wall;
- the shot is at or below the top of the step (`z <=` the higher floor): it hits the
  lower wall texture;
- the shot is at or above the bottom of the opening's ceiling (`z >=` the lower
  ceiling): it hits the upper wall texture.

Example: the player (shot height 36) fires through a window whose sill is at 48 and
whose top is at 96. `36 <= 48` is true: the bullet hits the wall under the window. A
player standing on a box 16 high fires from 52: `52 <= 48` false, `52 >= 96` false, the
bullet passes through. Doom tests the same two edges with slopes in
`PTR_ShootTraverse` `[DOOM p_map.c:899]`; with flat shots a slope is not needed.

```c

```

Separator line.

### wall_hit

```c
/**
 * @brief Nearest wall that stops a shot
 *
```

Find the first wall a bullet would hit.

```c
 * @param src shooter
 * @param dx ray delta x
 * @param dy ray delta y
```

The ray starts at the shooter's position; `dx`, `dy` is the delta described in "New
idea".

```c
 * @param hit receives the wall, or NULL
 * @return fraction along the ray (1 if nothing is hit)
 */
```

The function has two results: the fraction `t` of the hit (returned), and which line was
hit (stored through `hit`). If no wall stops the shot, it returns 1 (the end of the ray)
and leaves `*hit` as it was, so callers set it to `NULL` first.

```c
static float wall_hit(const mobj_t *src, float dx, float dy, line_t **hit) {
```

`line_t **hit` is a pointer to the caller's `line_t *` variable `[C11 6.5.3.2]`.

```c
  float best = 1.0f, z = shot_z(src);
```

Two locals in one declaration: `best`, the nearest hit so far, starts at 1 (nothing hit
before the end of the range), and `z`, the shot height, is computed once instead of once
per line.

```c
  for (int i = 0; i < g_map.num_lines; ++i) {
    line_t *l = &g_map.lines[i];
```

Visit every linedef of the loaded map (`g_map`, Chapter 8). Doom only visits lines near
the ray using the blockmap; kDOOM is simpler and checks them all, which is still fast
for maps of a few thousand lines.

```c
    float t = map_cross(src->x, src->y, dx, dy, l);
```

Where does the ray cross this line? `t` in 0..1, or -1 for "does not cross"
`[kDOOM src/map.c:270]`.

```c
    if (t >= 0 && t < best && shot_blocked(l, z))
      best = t, *hit = l;
  }
```

Keep this line if it is crossed, nearer than the best so far, and actually stops a shot
at height `z`. The cheap tests come first. The two assignments are joined by the comma
operator `[C11 6.5.17]`, so they form one statement under the `if` and need no braces
(Preamble 23's rule that a body has no blank lines and few lines). `*hit = l` stores the
line into the caller's variable. The brace closes the loop.

```c
  return best;
}
```

Return the nearest fraction (1 if none). The brace ends the function.

Example: the player at `(0, 0)` fires east with range 2048, so `dx = 2048`, `dy = 0`. A
solid wall runs from `(1024, -100)` to `(1024, 100)`. `map_cross` returns
`1024 / 2048 = 0.5`. A second wall at `x = 1536` gives 0.75. After the loop
`best = 0.5` and `*hit` is the first wall.

```c

```

Separator line.

### ray_hit

```c
/**
 * @brief Where a ray passes through an object's circle
 *
```

Objects in Doom collide as squares, but for shooting kDOOM treats each object as a
circle of its `radius`, seen from above.

```c
 * @param src ray start object
 * @param dx ray delta x
 * @param dy ray delta y
 * @param o object
 * @return fraction along the ray, or 2 if missed
 */
```

The return value 2 means "missed": it is bigger than any real fraction (and bigger than
`best`'s largest value 1), so every comparison that looks for "the nearest" ignores it.

```c
static float ray_hit(const mobj_t *src, float dx, float dy, const mobj_t *o) {
  float t = ((o->x - src->x) * dx + (o->y - src->y) * dy) / (dx * dx + dy * dy);
```

This is the **projection** of the object's centre onto the ray: the fraction `t` of the
point on the ray that is closest to the centre. The numerator is the dot product
(Preamble 21) of "shooter to object" with the ray delta; dividing by the squared length
of the delta turns it into a fraction.

```c
  float px = src->x + dx * t - o->x, py = src->y + dy * t - o->y;
```

`(src->x + dx * t, src->y + dy * t)` is that closest point on the ray. Subtracting the
object's centre gives the offset `(px, py)` from the centre to the ray, at its nearest.

```c
  return t > 0 && px * px + py * py < o->info->radius * o->info->radius
             ? t
             : 2.0f;
}
```

The ray hits the circle if the closest point is in front of the shooter (`t > 0`) and
closer to the centre than the radius. Squared values are compared so no square root is
needed (`a < r` is the same as `a*a < r*r` for non-negative numbers). The conditional
operator `[C11 6.5.15]` returns `t` for a hit and 2 for a miss. `&&` binds tighter than
`?:`, so the whole `t > 0 && ...` is the condition.

Worked example. The shooter is at `(0, 0)`, firing east, range 2048: `dx = 2048`,
`dy = 0`. An imp (radius 20) stands at `(512, 10)`.

```
t  = ((512 - 0) * 2048 + (10 - 0) * 0) / (2048 * 2048 + 0)
   = 1048576 / 4194304 = 0.25
px = 0 + 2048 * 0.25 - 512 = 0
py = 0 + 0 * 0.25 - 10 = -10
px*px + py*py = 100 < 20*20 = 400  -> hit, returns 0.25
```

The bullet hits the imp 512 units away. If the imp stood at `(512, 25)` instead,
`py = -25`, `625 < 400` is false, and the function returns 2: the bullet passes
beside it. An imp *behind* the shooter at `(-512, 0)` gives `t = -0.25`; `t > 0` fails
and the shot misses.

Note that `t` is taken at the centre's nearest point, not at the circle's edge, and it is
not checked against 1. Both are fine: `first_target` below only accepts a hit with a
fraction smaller than the nearest wall, which is at most 1.

```c

```

Separator line.

### shootable

```c
/**
 * @brief Whether an object can be hit by a shooter
 *
```

A one-line filter used by both bullets and projectiles.

```c
 * @param o object
 * @param src shooter
 * @return true if alive, shootable and not the shooter
 */
```

"Alive" here means the slot is in use; a dead monster fails the flag test instead.

```c
static bool shootable(const mobj_t *o, const mobj_t *src) {
  return o->info && o != src && (o->flags & MF_SHOOTABLE);
}
```

Three tests: the slot holds an object (`o->info` not NULL), it is not the shooter
itself (Doom: "can't shoot self"), and it has the `MF_SHOOTABLE` flag (monsters, the
player, barrels; not items, decorations or corpses). The result of `&&` is an `int` 0 or
1 that converts to `bool` `[C11 6.3.1.2]`.

```c

```

Separator line.

### first_target

```c
/**
 * @brief First shootable object along a ray, before a limit
 *
```

Given the nearest wall, find the nearest object that is in front of it.

```c
 * @param src shooter
 * @param dx ray delta x
 * @param dy ray delta y
 * @param t in: limit fraction, out: fraction of the hit
 * @return object or NULL
 */
```

`t` is an **in-out** parameter: the caller passes in the wall's fraction (`*t`), and if
an object is found nearer, the function overwrites `*t` with the object's fraction.

```c
static mobj_t *first_target(mobj_t *src, float dx, float dy, float *t) {
  mobj_t *best = NULL;
```

`best` is the nearest object found so far; `NULL` (`[C11 7.19]`) means none yet.

```c
  for (int i = 0; i < hiwater; ++i) {
    mobj_t *o = &g_mobjs[i];
```

Visit every used slot of the pool.

```c
    float h = shootable(o, src) ? ray_hit(src, dx, dy, o) : 2.0f;
```

For a shootable object compute where the ray hits it; for anything else use 2, "miss".
The conditional makes sure `ray_hit`, which reads `o->info->radius`, is never called on
an empty slot.

```c
    if (h < *t)
      *t = h, best = o;
  }
```

If this object is hit before the current limit (the wall at first, later a nearer
object), it becomes the new best, and the limit shrinks to its fraction. Two
assignments, one comma-joined statement. The brace closes the loop.

```c
  return best;
}
```

Return the nearest object, or `NULL` if the wall (or the end of the range) came first.
On return `*t` is the fraction of whatever was hit first: the object, or the unchanged
wall fraction.

Example: the wall from `wall_hit` is at `t = 0.5`. An imp is hit at 0.25 and a zombieman
at 0.4. The loop may meet them in any order; whichever order, `best` ends as the imp and
`*t` as 0.25. A demon at 0.6 is behind the wall and never wins.

```c

```

Separator line.

### bullet_mark

```c
/**
 * @brief Spawn blood or a puff where a bullet landed
 *
```

The visible mark of a bullet.

```c
 * @param src shooter
 * @param o object hit, or NULL for a wall
 * @param x hit x
 * @param y hit y
 */
```

The hit point on the map is `(x, y)`; whether it was a creature decides the effect.

```c
static void bullet_mark(const mobj_t *src, const mobj_t *o, float x, float y) {
  mobj_spawn(o ? T_BLOOD : T_PUFF, x, y,
             o ? o->z + o->info->height / 2 : shot_z(src));
}
```

Spawn an internal effect object (Chapter 10's `T_BLOOD` is -2 and `T_PUFF` is -1):
blood when a creature was hit, a puff for a wall. The height is the middle of the
creature's body for blood, or the shot height for a puff on a wall. These objects play
their frames and remove themselves when their sequence reaches the `-` (Chapter 12). A
barrel bleeds in kDOOM; in Doom the barrel's `MF_NOBLOOD` flag gives it a puff instead
`[DOOM p_map.c:1005]`.

```c

```

Separator line.

### impact

```c
/**
 * @brief Apply a bullet's effect where it landed
 *
```

Everything that happens at the end of a bullet's path.

```c
 * @param src shooter
 * @param o object hit, or NULL
 * @param wall wall hit, or NULL
```

At most one of `o` and `wall` matters: `mobj_hitscan` passes the wall it found, but if an
object was nearer it passes that object too, and the object takes precedence.

```c
 * @param dmg damage
 * @param x hit x
 * @param y hit y
 */
```

The damage to deal and the point where the mark goes.

```c
static void impact(mobj_t *src, mobj_t *o, line_t *wall, int dmg, float x,
                   float y) {
```

The signature is too long for one 80-column line, so the formatter wraps it; it is one
declaration.

```c
  if (o)
    mobj_damage(o, src, dmg);
```

An object was hit first: damage it, crediting the shooter.

```c
  else if (wall)
    spec_shoot(wall, src);
```

Otherwise, if a wall was hit, tell the specials system (`spec_shoot`, declared in
`spec.h`, Chapter 24). A linedef with a gun-triggered special, such as a "G1" door,
reacts; any other line ignores it. This is Doom's `P_ShootSpecialLine`
`[DOOM p_map.c:920]`.

```c
  if (o || wall)
    bullet_mark(src, o, x, y);
}
```

If anything was hit, leave a mark. If neither (the bullet ran out of range in an open
area) nothing is drawn. Doom also leaves no puff in that case. The brace ends
`impact`.

```c

```

Separator line.

### launch

```c
/**
 * @brief Point a projectile and set its velocity
 *
```

Give a freshly spawned projectile its direction and speed.

```c
 * @param m projectile
 * @param angle direction in radians
 * @param dest object to aim at vertically (may be NULL)
 */
```

The horizontal direction is given as an angle; the vertical aim comes from `dest`.

```c
static void launch(mobj_t *m, float angle, const mobj_t *dest) {
  float sp = m->info->speed, d = dest ? fmaxf(dist(m, dest), 1.0f) : 1.0f;
```

`sp` is the projectile's speed in units per tick from the thing table (imp fireball 10,
rocket 20, plasma 25). `d` is the horizontal distance to the target; `fmaxf(..., 1.0f)`
keeps it at least 1 so the division below can never divide by zero, and with no target
`d` is simply 1 (unused).

```c
  m->angle = angle;
  m->momx = cosf(angle) * sp;
  m->momy = sinf(angle) * sp;
```

Face the direction of flight (so the renderer picks the right sprite rotation) and split
the speed into an `x` and a `y` part with cosine and sine (Preamble 21). At angle 0 a
rocket gets `momx = 20`, `momy = 0`; at angle pi/2 (north) `momx` is about 0 and
`momy = 20`.

```c
  m->momz = dest ? (dest->z + dest->info->height / 2 - m->z) * sp / d : 0;
}
```

The vertical speed. Flight time is `d / sp` ticks; to rise from `m->z` to the middle of
the target in that time the projectile must climb `(target middle - m->z) / (d / sp)`
per tick, which is the expression written as `(...) * sp / d`. With no target it flies
level.

Worked example: the player (feet at 0) fires a rocket at an imp on a ledge. The imp's
feet are at 64 and its height is 56, so its middle is `64 + 28 = 92`. The rocket starts
at `0 + 32 = 32` (see `mobj_missile`). The imp is 640 units away and the rocket's speed
is 20:

```
momz = (92 - 32) * 20 / 640 = 60 * 20 / 640 = 1.875 units per tick
flight time = 640 / 20 = 32 ticks
climb = 32 * 1.875 = 60 units -> arrives at 32 + 60 = 92
```

Doom does the same for monsters, aiming at the target's feet
(`th->momz = (dest->z - source->z) / dist;` `[DOOM p_mobj.c:923]`). kDOOM aims at the
middle of the target instead, and uses the same rule for the player, where Doom used the
autoaim slope (`[DOOM p_mobj.c:984]`). The brace ends `launch`.

```c

```

Separator line.

### explode

```c
/**
 * @brief Blow up a projectile
 *
```

A projectile hit something.

```c
 * @param mo projectile
 */
static void explode(mobj_t *mo) {
```

One parameter, the projectile.

```c
  mo->momx = mo->momy = mo->momz = 0;
```

Stop. Assignment is right-associative and has a value `[C11 6.5.16]`, so this sets
`momz` to 0, then `momy` to that value, then `momx`. Same first line as Doom's
`P_ExplodeMissile` `[DOOM p_mobj.c:90]`.

```c
  if (mo->sector->sky && mo->z + 8.0f >= mo->sector->ceil)
    mobj_remove(mo);
```

The **sky hack**. If the projectile is in a sector whose ceiling is the sky and its top
(8 units above its bottom, the height of a projectile in Chapter 10's `PRJ` macro) has
reached the ceiling, it flew into the sky. An explosion there would look like it hit an
invisible roof, so it is removed silently (Chapter 12's `mobj_remove`). Doom has the
same trick for walls that lead to the sky `[DOOM p_mobj.c:178]`.

```c
  else
    mobj_set_seq(mo, SEQ_DEATH);
```

Otherwise switch to the death sequence: the explosion frames. For rockets and the BFG
ball (`MF_EXPLODE`), `mobj_set_seq` also calls `radius_damage(mo, mo->owner)`
immediately (Chapter 12). The flag `MF_MISSILE` is *not* cleared as in Doom
`[DOOM p_mobj.c:101]`; instead `think` stops flying missiles whose sequence is
`SEQ_DEATH` (Chapter 12).

```c
  if (mo->info)
    sound_play(mo->info->snd[3], mo->x, mo->y);
}
```

Play the explosion sound (slot 3, for example `BAREXP` for a rocket). The test is needed
because `mobj_remove` sets `info` to `NULL`, and a removed projectile must not be read.
The brace ends `explode`.

```c

```

Separator line.

### missile_think

```c
/**
 * @brief Move a projectile one tick, exploding on impact
 *
```

The per-tick behaviour of every flying projectile, called from `think` (Chapter 12).

```c
 * @param mo projectile
 */
static void missile_think(mobj_t *mo) {
```

One parameter, the projectile.

```c
  float nx = mo->x + mo->momx, ny = mo->y + mo->momy;
```

Where it wants to be after this tick: the current position plus one tick of momentum. A
fireball at `(100, 100)` with momentum `(10, 0)` aims for `(110, 100)`.

```c
  mobj_t *hit = touching(mo, nx, ny);
```

Is any shootable object (other than its owner) overlapping the new position in 3D?
`touching` is a collision helper taught in Chapter 13. The owner is excluded so a
projectile does not explode in the shooter's face on its first tick.

```c
  mo->z += mo->momz;
```

Move vertically. This happens whether or not the horizontal move succeeds.

```c
  if (hit)
    mobj_damage(hit, mo->owner, roll(mo->info->damage, mo->info->dice));
```

Damage the object that was touched, crediting the owner (so the victim turns on the
shooter, which is how infighting starts). `roll` (Chapter 12) returns
`damage * (1..dice)`. Every `PRJ` row in the thing table has dice 8, so an imp fireball
(damage 3) does 3 to 24 and a rocket (damage 20) does 20 to 160 on a direct hit, the same
as Doom's `((P_Random()%8)+1)*damage` `[DOOM p_map.c:323]`. A rocket then *also* deals
its splash damage when it explodes, just as in Doom.

```c
  if (hit || !mobj_try_move(mo, nx, ny) || mo->z < mo->sector->floor ||
      mo->z + 8.0f > mo->sector->ceil)
```

The projectile explodes if any of these is true, tested in order:

1. it hit an object;
2. it could not move to `(nx, ny)`: `mobj_try_move` (Chapter 13) refused because a wall
   is in the way. If the move succeeds, it has *happened* (the position and sector are
   updated). Because of `||` `[C11 6.5.14]`, a projectile that hit an object is not
   moved at all;
3. its bottom went below the floor of the sector it is now in;
4. its top (8 units up) went above the ceiling.

```c
    explode(mo);
}
```

Blow it up. The brace ends `missile_think`. Note that there is no same-species rule: an
imp's fireball that touches another imp damages it, while Doom's `PIT_CheckThing` lets
it explode harmlessly (`[DOOM p_map.c:304]`). In kDOOM imps can therefore start fights
with imps.

```c

```

Separator line.

### mobj_damage

```c
void mobj_damage(mobj_t *t, mobj_t *src, int dmg) {
```

A public function: it has no `static` and is documented in `mobj.h` (Chapter 11), so
its Doxygen block lives there, not here (Preamble 23). It is the one place where health
goes down. Callers: projectiles, bullets, melee attacks (Chapter 15), explosions,
crushers and damaging floors (`[kDOOM src/spec.c:380]`, `[kDOOM src/spec.c:1216]`).

```c
  if (!(t->flags & MF_SHOOTABLE) || t->health <= 0)
    return;
```

Ignore things that cannot be damaged and things already dead. The second test matters
during a chain of barrels, where one object can be reached twice in the same tick. Doom
has the same two guards at the top of `P_DamageMobj` `[DOOM p_inter.c:775]`.

```c
  if (t == g_player.mo)
    dmg = player_absorb(dmg);
```

If the victim is the player's object, let the player code reduce the damage:
`player_absorb` (declared at `[kDOOM src/player.h:128]`, defined at
`[kDOOM src/player.c:699]`, part of the player chapters 16-19) applies the skill level,
armour, power-ups and god mode, and returns what is left.

```c
  if ((t->health -= dmg) <= 0)
    kill(t);
```

Subtract and test in one step: the value of `t->health -= dmg` is the new health
`[C11 6.5.16]`. An imp with 60 health hit for 24 is left with 36; hit again for 40 it
drops to -4, which is `<= 0`, so `kill` runs.

```c
  else
    hurt(t, src);
}
```

Otherwise it survived: `hurt` retargets, wakes and maybe flinches. The brace ends the
function. There is no knockback: Doom pushes every victim away from the hit
(`thrust = damage*(FRACUNIT>>3)*100/target->info->mass;` `[DOOM p_inter.c:817]`);
kDOOM objects are never shoved by damage.

```c

```

Separator line.

### mobj_sight

```c
bool mobj_sight(const mobj_t *a, const mobj_t *b) {
```

Public, documented in `mobj.h`: "Whether two objects can see each other (no wall in
between)". Both objects are read-only.

```c
  for (int i = 0; i < g_map.num_lines; ++i)
```

Test every linedef of the map.

```c
    if (blocks_sight(&g_map.lines[i]) &&
        map_cross(a->x, a->y, b->x - a->x, b->y - a->y, &g_map.lines[i]) >= 0)
      return false;
```

If this line blocks sight (one-sided or closed) and the segment from `a` to `b` crosses
it, the view is blocked: return `false` at once. The ray here starts at `a` and its
delta is `b - a`, so its fraction 1 is exactly at `b`. `blocks_sight` is tested first
because it is cheaper than `map_cross`: for every open two-sided line, `&&`
`[C11 6.5.13]` skips the intersection maths entirely.

```c
  return true;
}
```

No blocking line crossed: the objects see each other. The brace ends the function.

Because heights are never compared, a monster on a high ledge sees the player below even
if the ledge's lip would hide him in Doom, and a monster behind a window sees through
the window whatever the sill height. Because only lines are tested, other objects never
block sight. The cost is one pass over all linedefs per call; that is why the callers
(for example `radius_damage` and `look` in Chapter 15) put this test last.

```c

```

Separator line.

### mobj_hitscan

```c
void mobj_hitscan(mobj_t *src, float angle, float range, int dmg) {
```

Public: "Fire an instant bullet". `angle` is the direction in radians (already including
any random spread added by the caller), `range` the maximum distance, `dmg` the damage
if it hits something.

```c
  float dx = cosf(angle) * range, dy = sinf(angle) * range;
```

Build the ray delta. A bullet fired at angle 0.1 radians with range 2048 has
`dx = cos(0.1) * 2048 = 2037.8` and `dy = sin(0.1) * 2048 = 204.5` (values rounded).

```c
  line_t *wall = NULL;
  float t = wall_hit(src, dx, dy, &wall);
```

`wall` starts as `NULL` because `wall_hit` only writes it when a wall stops the shot.
`&wall` passes its address. `t` receives the fraction of the nearest wall, or 1.

```c
  mobj_t *o = first_target(src, dx, dy, &t);
```

Look for an object nearer than that wall. If one is found, `o` points at it and `t` is
lowered to its fraction; otherwise `o` is `NULL` and `t` is unchanged.

```c
  t -= o ? 0.0f : 4.0f / range;
```

The **pull-back**. If the bullet stopped at a wall (or at the end of the range), move
the hit point 4 units back toward the shooter so the puff is drawn in front of the wall,
not half inside it. 4 units as a fraction of the ray is `4 / range`. With range 2048
and a wall at `t = 0.5` (1024 units):

```
t = 0.5 - 4 / 2048 = 0.5 - 0.001953 = 0.498047
x = src->x + 2048 * 0.498047 = src->x + 1020
```

So the puff appears at 1020 units, 4 in front of the wall. This is Doom's
`FixedDiv (4*FRACUNIT,attackrange)` `[DOOM p_map.c:951]`. For a creature there is no
pull-back (Doom uses 10 units, `[DOOM p_map.c:997]`); `ray_hit` already returns the
point on the ray nearest the centre, which is inside the creature's circle.

```c
  impact(src, o, wall, dmg, src->x + dx * t, src->y + dy * t);
}
```

Apply the result at the point `src + delta * t`: damage the object, or trigger the wall,
and leave blood or a puff. The brace ends the function.

```c

```

Separator line.

### mobj_aim

```c
mobj_t *mobj_aim(mobj_t *src, float angle, float range) {
```

Public: "Find the first shootable object along a direction". The player's projectile
weapons use it to pick a target to aim at vertically: `player.c` passes
`mobj_aim(p->mo, p->mo->angle, 1024.0f)` as the `dest` of `mobj_missile`
(`[kDOOM src/player.c:419-420]`). It plays the role of Doom's `P_AimLineAttack`
`[DOOM p_map.c:1023]`, which also scans 1024 units (`16*64*FRACUNIT`) for player
missiles `[DOOM p_mobj.c:949]`.

```c
  float dx = cosf(angle) * range, dy = sinf(angle) * range;
  line_t *wall = NULL;
  float t = wall_hit(src, dx, dy, &wall);
```

Exactly the first three lines of `mobj_hitscan`: build the ray and find the nearest wall
so that targets behind walls are not chosen. `wall` itself is not needed afterwards, but
`wall_hit` must be given somewhere to store it.

```c
  return first_target(src, dx, dy, &t);
}
```

Return the first shootable object in front of that wall, or `NULL`. No damage, no marks.
The brace ends `mobj_aim`.

```c

```

Separator line.

### mobj_missile

```c
void mobj_missile(mobj_t *src, int type, float angle, const mobj_t *dest) {
```

Public: "Launch a projectile". `type` is an internal projectile type such as `T_BAL1`
(imp fireball, -4) or `T_ROCKET` (-7) from Chapter 10. `dest` is the target to aim at
vertically, or `NULL`.

```c
  mobj_t *m = mobj_spawn(type, src->x, src->y, src->z + 32.0f);
```

Create the projectile at the shooter's position, 32 units above its feet, exactly like
Doom's `source->z + 4*8*FRACUNIT` `[DOOM p_mobj.c:900]`. Starting at the shooter's centre
is safe because `touching` and `thing_blocks` (Chapter 13) ignore the owner.

```c
  if (!m)
    return;
```

`mobj_spawn` returns `NULL` when the pool of 2048 objects is full; then nothing is
fired.

```c
  m->owner = src;
```

Remember who fired it, for blame and for collision.

```c
  launch(m, angle, dest);
```

Set its facing and momentum.

```c
  sound_play(m->info->snd[0], m->x, m->y);
}
```

Play the projectile's fire sound, slot 0 of its sounds (the `PRJ` macro puts the "fire
sound" there; `FIRSHT` for a fireball, `RLAUNC` for a rocket). Doom plays the
projectile's `seesound` the same way (`P_SpawnMissile`, `[DOOM p_mobj.c:889]`). The
brace ends the function. Doom then nudges the projectile half a tick forward and may
explode it at once (`P_CheckMissileSpawn`, `[DOOM p_mobj.c:868]`); kDOOM leaves the first
move to `missile_think` on the next tick.

```c

```

Separator line.

### mobj_noise

```c
void mobj_noise(mobj_t *src) {
```

Public: "Wake every idle monster that can see the source". `player.c` calls it whenever
the player fires (`[kDOOM src/player.c:433]`).

```c
  for (int i = 0; i < hiwater; ++i) {
    mobj_t *mo = &g_mobjs[i];
```

Visit every used slot.

```c
    if (mo->info && (mo->flags & MF_COUNTKILL) && mo->health > 0 &&
        mo->seq == SEQ_SPAWN && mobj_sight(mo, src))
```

Five conditions: the slot is in use, it is a monster, it is alive, it is still idle
(in its spawn sequence), and it can see the source. The expensive sight test is last.
Note that unlike `look` in Chapter 15, there is no "facing" test: a monster with its back
to you still wakes when you fire where it could see you.

```c
      wake(mo, src);
  }
}
```

`wake` (Chapter 15) gives the monster its target, plays its sight sound and starts it
chasing. The braces close the loop and the function.

This is kDOOM's replacement for Doom's sound flood (`P_NoiseAlert`,
`[DOOM p_enemy.c:159]`; `P_RecursiveSound`, `[DOOM p_enemy.c:106]`). The README's "Sound
propagation" item says so: monsters in the next room, out of sight, keep sleeping when
you fire. The last `}` above is also the last line of `src/mobj.c`; there is no blank
line after it.

## How it fits

```
player.c (fire weapon) --> mobj_hitscan --> wall_hit / first_target --> impact
        |                                                    |--> mobj_damage
        |                                                    |--> spec_shoot (spec.c)
        |                                                    `--> bullet_mark --> mobj_spawn
        |--> mobj_aim (vertical target) + mobj_missile --> launch
        `--> mobj_noise --> mobj_sight, wake (Chapter 15)

think (Chapter 12) --> missile_think --> touching / mobj_try_move (Chapter 13)
                                    `--> mobj_damage, explode --> mobj_set_seq --> radius_damage

mobj_damage --> player_absorb (player.c) --> kill --> mobj_set_seq, sound_play,
                                       |            mobj_spawn (drop), spec_boss_death
                                       `--> hurt --> mobj_set_seq (chase / pain)
```

- **The player's weapons** (Chapter 18) call `mobj_hitscan` for the fist, chainsaw,
  pistol, shotguns and chaingun (`[kDOOM src/player.c:408]`), `mobj_missile` with
  `mobj_aim` for the rocket launcher, plasma rifle and BFG
  (`[kDOOM src/player.c:419-420]`), and `mobj_noise` on every shot
  (`[kDOOM src/player.c:433]`).
- **Monster attacks** (Chapter 15) call `mobj_hitscan`, `mobj_missile` and
  `mobj_damage`, and use `mobj_sight` to decide whether to attack and whether to keep
  firing; `look` uses `mobj_sight` to wake up.
- **Chapter 12** calls `radius_damage` from `mobj_set_seq` and `missile_think` from
  `think`, and supplies `dist`, `roll`, `mobj_spawn`, `mobj_remove` and `mobj_set_seq`.
- **Chapter 13** supplies `touching` and `mobj_try_move`, which decide when a projectile
  hits something.
- **The specials** (Chapters 22-23) call `mobj_damage` for crushers and damaging floors
  (`[kDOOM src/spec.c:380]`, `[kDOOM src/spec.c:1216]`), and receive `spec_shoot` and
  `spec_boss_death` from here.
- **The renderer** (Chapter 30) draws the puffs, blood, projectiles and death frames that
  this code creates.

## Checkpoint

The code of this chapter cannot run on its own: it needs the map, the player, the sound
and the specials. Check it in two steps.

1. Compile `src/mobj.c` alone, from the project folder, to check for typing mistakes:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include -c src/mobj.c -o mobj.o
   ```

   It prints nothing and creates `mobj.o`. Any message means a line differs from the
   listing. Delete `mobj.o` afterwards.

2. Build and play the full game:

   ```sh
   make
   make run
   ```

   `make` builds `kdoom.exe` (or prints `make: Nothing to be done for 'all'.` if it is
   already up to date) and `make run` starts E1M1 of `wad/doom1.wad`. Then observe:

   - Shoot a wall with the pistol: a grey puff appears just in front of it.
   - Shoot a zombieman: red blood appears at its middle; sometimes it flinches (pain);
     it dies after a few shots and drops a clip.
   - Fire while a sleeping monster can see you, even if it faces away: it wakes up.
     Fire with a monster around a corner: it stays asleep.
   - Find barrels standing close together and shoot one: they all explode in the same
     instant and hurt monsters nearby (and you, if you are close).
   - Let an imp throw a fireball: it flies toward your middle, and explodes on a wall
     or on you. If it hits another monster, that monster turns on the imp.
   - Once you have the rocket launcher, fire it up into an outdoor area so that the
     rocket reaches the sky ceiling: it vanishes without an explosion.

You can now:

- explain hitscan versus projectile attacks and trace each through the code;
- compute a ray-circle hit and a linedef crossing as fractions;
- compute splash damage at any distance;
- explain how infighting, pain chance, drops and boss deaths arise;
- list where kDOOM simplifies Doom's sight, shooting and damage rules.

## Exercises

1. A rocket explodes 30 units from the centre of a zombieman (radius 20) that it can see.
   How much splash damage does the zombieman take? Would it die from splash alone if it
   had full health?
2. The player at `(0, 0)` fires east with range 2048. A demon (radius 30) stands at
   `(300, 25)`. Does `ray_hit` report a hit, and at what fraction and distance?
3. Why does `blocks_sight` test `!l->back` *before* reading `l->back->ceil`? What would
   happen if the two tests were swapped?
4. The Spider Mastermind has `pain` 40. What is the chance that one hit makes it flinch?
   What about a monster with `pain` 0?
5. A Cacodemon spits a fireball (speed 10) at the player. The Cacodemon's feet are at 40,
   the player's at 0 (height 56), and they are 400 units apart. What `momz` does
   `launch` give the fireball? (Remember where `mobj_missile` spawns it.)
6. The player's fist and chainsaw fire a hitscan with range 80
   (`[kDOOM src/player.c:406]`). Such a shot hits a wall at fraction 0.75. Where is the
   puff, in units from the shooter?
7. Explain why a barrel that is caught in another barrel's explosion does not hurt itself
   with its own blast.
8. Describe which single line you would change so that bullets show puffs (not blood)
   on barrels, using the barrel's type number 2035.

## Answers

1. `d = fmaxf(30 - 20, 0) = 10`, so damage is `(int)(128 - 10) = 118`. A zombieman has
   20 health (Chapter 10), so yes, it dies.
2. `t = (300 * 2048 + 25 * 0) / 2048^2 = 300 / 2048 = 0.1465`. `px = 2048 * 0.1465 - 300
   = 0`, `py = -25`, `px^2 + py^2 = 625 < 30^2 = 900`: a hit, at fraction 0.1465, which
   is 300 units from the shooter.
3. For a one-sided line `l->back` is `NULL`. `||` stops after the first operand when it is
   true `[C11 6.5.14]`, so the ceiling is never read. Swapped, the code would read
   `NULL->ceil` for every one-sided wall, which is undefined behaviour and would normally
   crash.
4. The roll `rand() % 256` must be below 40: 40 chances in 256, about 15.6 percent. With
   `pain` 0 the test `rand() % 256 >= 0` is always true, so it never flinches.
5. The fireball starts at `40 + 32 = 72`. The player's middle is `0 + 28 = 28`.
   `momz = (28 - 72) * 10 / 400 = -1.1` units per tick: it descends 44 units over its 40
   ticks of flight.
6. The pull-back is `4 / 80 = 0.05`, so `t = 0.75 - 0.05 = 0.7`, and the puff is
   `80 * 0.7 = 56` units from the shooter, 4 in front of the wall at 60.
7. `kill` clears `MF_SHOOTABLE` on its first line, before `mobj_set_seq` starts the death
   sequence that calls `radius_damage`. `radius_damage` also skips `o == src`. Either
   rule alone prevents self-damage; and because `mobj_damage` returns early for
   non-shootable or dead objects, the dying barrel cannot be damaged again by later
   barrels in the chain.
8. In `bullet_mark`, change the first argument of `mobj_spawn` to
   `o && o->info->type != 2035 ? T_BLOOD : T_PUFF`. (Doom does this with the
   `MF_NOBLOOD` flag, `[DOOM p_map.c:1005]`.) The height expression can stay as it is,
   because for a barrel it places the puff at the barrel's middle.

> **Next:** [Chapter 15 - Monster AI](chapter-15-monster-ai.md)
