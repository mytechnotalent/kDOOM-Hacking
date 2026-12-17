# Preamble 11 - Structs, Enums and Typedef

> **Before you start:** [Preamble 10 - Pointers](preamble-10-pointers.md)
>
> **Goal:** group related values into records, give numbers names, and build records in
> one expression, exactly as the kDOOM headers do.

## Why this matters

Open any kDOOM header and almost everything in it is one of four things: a `#define`
that names a number, an `enum` that names a list of numbers, a `typedef struct` that
describes a record, or an `extern` that announces a global variable (Preamble 13). A
map line is a record of two vertex pointers, three integers, two sidedef numbers, two
sector pointers and a flag. A monster definition is a record of 17 fields. The game
logic is mostly "read a field, compare it with a named constant, write a field". This
preamble teaches the record and the named constant.

## Structs

### Declaring a struct

A **structure** (struct) is a type made of named **members** (also called **fields**),
stored in order in one block of memory [C11 6.7.2.1 paragraphs 6 and 15]. Each member
has its own type. You declare one with the keyword `struct`:

```c
struct vertex {
  float x, y;
};
```

`vertex` here is the struct's **tag** [C11 6.7.2.3]. The type's full name is
`struct vertex`, and you declare a variable with `struct vertex v;`. Like any other
declaration, a struct type declaration ends with `;` after the closing brace.

### typedef

`typedef` gives an existing type a second name. It "does not introduce a new type, only
a synonym for the type so specified" [C11 6.7.8 paragraph 3]. kDOOM combines `typedef`
with an untagged struct so the type has one short name and no `struct` keyword is needed
when you use it. The map vertex, `src/map.h` lines 58-60:

```c
typedef struct {
  float x, y; // Position in map units.
} vertex_t;
```

Read it as: "`vertex_t` is the name of a struct with two `float` members, `x` and `y`".
The `_t` suffix is a naming convention that kDOOM uses for every type it defines
(`lump_t`, `pic_t`, `line_t`, `mobj_t`, ...). Preamble 23 lists the naming rules.

kDOOM also uses `typedef` for function pointer types (Preamble 10), for example
`typedef void (*action_fn)(line_t *l, sector_t *s, bool fast);` in `src/spec.c`
line 104.

### Members and the dot

You reach a member of a struct variable with `.` and of a struct pointer with `->`
[C11 6.5.2.3]:

```c
vertex_t v;
v.x = 64;
vertex_t *p = &v;
p->y = 128;
```

Every member in kDOOM headers carries a `//` comment saying what it holds. That is part
of the code style (Preamble 23), and it makes the headers the best documentation of the
data. The line record, `src/map.h` lines 86-92:

```c
typedef struct {
  vertex_t *v1, *v2;       // Endpoints.
  int flags, special, tag; // ML_* flags, action special, sector tag.
  int side[2];             // Front and back sidedef, -1 for none.
  sector_t *front, *back;  // Front and back sectors, back NULL if 1-sided.
  bool mapped;             // Seen by the player (shown on the automap).
} line_t;
```

Several members of one type can share a declaration (`int flags, special, tag;`), and a
member can be an array (`int side[2];`).

### Structs inside structs

A member can itself be a struct, a pointer to a struct, or an array of structs. kDOOM
uses all three.

- **Pointers to other structs.** `line_t` points to two `vertex_t` and two `sector_t`.
  `side_t` points to its `sector_t` (`src/map.h` line 80). `player_t` points to the
  player's body, `mobj_t *mo;` (`src/player.h` line 64).
- **Pointers to arrays of structs.** The whole loaded map is one struct whose members
  point to heap arrays (Preamble 12) of the other records, `src/map.h` lines 130-141:

  ```c
  typedef struct {
    vertex_t *verts;
    sector_t *sectors;
    side_t *sides;
    line_t *lines;
    seg_t *segs;
    subsector_t *subs;
    node_t *nodes;
    thing_t *things;
    int num_verts, num_sectors, num_sides, num_lines;
    int num_segs, num_subs, num_nodes, num_things;
  } map_t;
  ```

  So the first vertex of line 5 of the current map is `g_map.lines[5].v1`, and its x
  coordinate is `g_map.lines[5].v1->x`.
- **A struct that points to its own type.** A monster's target is another map object.
  A struct cannot contain itself, but it can contain a pointer to itself. Inside the
  braces the `typedef` name does not exist yet, so `mobj_t` gives the struct a tag,
  `mobj_s`, and uses `struct mobj_s *` for those members, `src/mobj.h` lines 49-63:

  ```c
  typedef struct mobj_s {
    const info_t *info;            // Definition, NULL when the slot is free.
    float x, y, z, angle;          // Position (feet) and facing in radians.
    float momx, momy, momz;        // Momentum per tick.
    int health, flags;             // Health and MF_* flags.
    int seq, frame, tics;          // Animation sequence, frame index, ticks.
    const char *spr;               // Sprite name being drawn.
    char letter;                   // Current frame letter (upper case).
    bool bright;                   // Current frame is full bright.
    struct mobj_s *target, *owner; // Monster target, projectile shooter.
    float movedir;                 // Monster walking direction in radians.
    int movecount, reaction;       // Ticks before turning / first attack.
    sector_t *sector;              // Sector containing the object.
    int next;                      // Renderer subsector list link.
  } mobj_t;
  ```

  At `struct mobj_s *target` the struct is still **incomplete** (its size is not known
  yet) [C11 6.7.2.1 paragraph 8]; a struct "shall not contain an instance of itself, but
  may contain a pointer to an instance of itself" [C11 6.7.2.1 paragraph 3].
- **Arrays inside a struct.** `info_t` has an array of 5 string
  pointers, `const char *seq[NUM_SEQ];` (`src/info.h` line 78), and `player_t` has
  `int ammo[NUM_AMMO];` (`src/player.h` line 67).

### Size and padding

`sizeof` on a struct gives its size in bytes. The compiler may insert unused **padding**
bytes between members and at the end, so that each member sits at an address suitable
for its type [C11 6.7.2.1 paragraphs 15 and 17]. On the GCC used in this book a `line_t`
has two 8-byte pointers, five 4-byte `int`s, two 8-byte pointers and a 1-byte `bool`.
Those add up to 16 + 20 + 16 + 1 = 53 bytes, but `sizeof(line_t)` is 64: 4 padding
bytes before `front` (so the pointer starts on a multiple of 8) and 7 at the end. You
will print some sizes in "Try it".
The practical rule: never compute a struct's size by hand; always write
`sizeof(type)`, as kDOOM does everywhere it allocates (`sizeof(lump_t)` in `src/wad.c`
line 96, `sizeof(anim_t)` in `src/gfx.c` line 290).

Padding is also why kDOOM never reads a WAD record by copying file bytes straight into a
struct. A WAD record has no padding and is little-endian; a C struct may have padding
and its layout is up to the compiler. Instead, the parsers read each field with
`wad_i16` and `wad_i32` at a fixed byte offset (Preamble 10).

### Assigning and copying structs

Struct variables of the same type can be assigned as a whole with `=`, which copies every
member. kDOOM relies on this to fill array elements in one statement, as you will see with
compound literals below. You cannot compare two structs with `==`; there is no such
operator for structs.

## Naming numbers

### #define constants

`#define NAME value` is a **preprocessor** directive (Preamble 13): before compiling,
every later occurrence of `NAME` is replaced by `value` [C11 6.10.3]. kDOOM uses it for
fixed numbers that several files need. From `src/render.h` lines 42-51:

```c
// Logical framebuffer width (original Doom resolution).
#define SCREEN_W 320
// Logical framebuffer height.
#define SCREEN_H 200
// Logical height of the 3D view above the status bar.
#define VIEW_H 168
// Largest supported render target dimension in pixels.
#define MAX_RES 16384
// Light level that draws a sprite as fuzz (spectres, invisible weapon).
#define RENDER_FUZZ -2
```

Other examples: `TICRATE 35` (`src/game.h` line 41), `MAX_MOBJS 2048`
(`src/mobj.h` line 42), `NUM_WEAPONS 9` and `NUM_AMMO 4` (`src/player.h` lines 42 and
44). A macro can also be an expression in parentheses, such as
`#define ONFLOOR (-1.0e9f)` in `src/mobj.h` line 44. The parentheses make sure the macro
stays one value wherever it is pasted (`x - ONFLOOR` becomes `x - (-1.0e9f)`, not
`x - -1.0e9f` glued to its neighbours).

Each `#define` in kDOOM has a `//` comment on the line above it.

### enum

An **enumeration** declares a list of named integer constants. Each **enumeration
constant** has type `int`. The first is 0 unless you give it a value, and each next one
is the previous plus 1 [C11 6.7.2.2 paragraph 3].

kDOOM uses unnamed enums purely as a way to number things. The animation sequences,
`src/info.h` line 65:

```c
enum { SEQ_SPAWN, SEQ_CHASE, SEQ_ATTACK, SEQ_PAIN, SEQ_DEATH, NUM_SEQ };
```

gives `SEQ_SPAWN` = 0, `SEQ_CHASE` = 1, `SEQ_ATTACK` = 2, `SEQ_PAIN` = 3,
`SEQ_DEATH` = 4 and `NUM_SEQ` = 5. Putting a count at the end is a common trick: the
last name is automatically the number of entries before it. `info_t` uses it as an array
size, `const char *seq[NUM_SEQ];` (`src/info.h` line 78), so the array has exactly one
slot per sequence.

The attack kinds, `src/info.h` line 70:

```c
enum { ATK_NONE, ATK_HITSCAN, ATK_MISSILE, ATK_MELEE, ATK_BOTH, ATK_SPAWN };
```

are also the indexes into the `attacks[]` table of function pointers in `src/mobj.c`
lines 518-519 (Preamble 10), which lists `NULL, atk_hitscan, atk_missile, atk_melee,
atk_missile, atk_spawn` in the same order.

You can give any constant an explicit value, and the counting continues from there. The
internal thing types, `src/info.h` lines 92-96:

```c
enum {
  T_PUFF = -1, T_BLOOD = -2, T_TFOG = -3, T_BAL1 = -4, T_BAL2 = -5,
  T_BAL7 = -6, T_ROCKET = -7, T_PLASMA = -8, T_BFG = -9, T_APLS = -10,
  T_MANF = -11, T_FATB = -12, T_PLAYER = 1, T_SKULL = 3006
};
```

Negative numbers are used for things that never appear in a map (puffs, blood,
projectiles), so they can never clash with a real DoomEd thing number, which is
positive. `T_PLAYER` is 1 and `T_SKULL` is 3006 because those are the real DoomEd
numbers of the player 1 start and the lost soul.

A constant can also be set equal to another. The special-action kinds in
`src/spec.c` lines 47-55 end with:

```c
  K_LIGHT_MIN, K_LIGHT_ZERO, K_BLINK, K_ONCE, K_CRUSH_STOP = K_ONCE,
  K_TELEPORT, K_EXIT, K_SECRET
```

`K_ONCE` and `K_CRUSH_STOP` have the same value. `K_ONCE` is a marker: every kind from
there on runs once per trigger and not on each tagged sector, which `run_action` tests
with `if (e->kind >= K_ONCE)` (`src/spec.c` line 1071).

### When kDOOM uses which

- `#define` for a single number with a unit or meaning (a size, a rate, a limit), and for
  **bit flags** (below), whose values must be exact powers of two.
- `enum` for a list of related choices that just need to be different numbers and are
  often array indexes.

## Bit flags

### One bit per yes-or-no property

A **flag** is a yes-or-no property. Instead of one `bool` per property, kDOOM packs many
flags into one `int`, one bit each. Each flag constant is a power of two, so it has
exactly one bit set (Preamble 2). The map object flags, `src/info.h` lines 36-56:

```c
// Blocks movement.
#define MF_SOLID 1
// Can be damaged.
#define MF_SHOOTABLE 2
// Can be picked up.
#define MF_SPECIAL 4
// Flying projectile.
#define MF_MISSILE 8
// Counts as a monster.
#define MF_COUNTKILL 16
// Flies (no gravity, moves toward the target's height).
#define MF_FLOAT 32
// Spawns hanging from the ceiling.
#define MF_HANG 64
// Deals radius damage when it dies.
#define MF_EXPLODE 128
// Keeps attacking while the target is visible.
#define MF_REFIRE 256
// Partially invisible: drawn as fuzz, makes attackers miss.
#define MF_SHADOW 512
```

In binary, `MF_SOLID` is `0000000001`, `MF_SHOOTABLE` is `0000000010`, `MF_SPECIAL` is
`0000000100`, and so on up to `MF_SHADOW`, `1000000000`. These values are kDOOM's own:
the `MF_` flags never appear in a WAD file, so kDOOM numbers them as it likes (the
original Doom used different values, for example `MF_SPECIAL = 1` and `MF_SOLID = 2`
[DOOM p_mobj.h:120-124]).

The linedef flags are different: they are stored in the `LINEDEFS` lump of every map,
so their values must match the file format. `src/map.h` lines 40-53:

```c
// Linedef flag: blocks players and monsters.
#define ML_BLOCKING 1
// Linedef flag: blocks monsters only.
#define ML_BLOCKMONSTERS 2
// Linedef flag: upper texture is anchored to the front ceiling.
#define ML_DONTPEGTOP 8
// Linedef flag: lower/middle texture is anchored to the floor.
#define ML_DONTPEGBOTTOM 16
// Linedef flag: shown as a one-sided wall on the automap.
#define ML_SECRET 32
// Linedef flag: never shown on the automap.
#define ML_DONTDRAW 128
// Linedef flag: shown on the automap from the start.
#define ML_MAPPED 256
```

These are the same numbers as Doom's [DOOM doomdata.h:101-135]. kDOOM leaves out the
ones it does not use (Doom's `ML_TWOSIDED` 4 and `ML_SOUNDBLOCK` 64).

### Combining flags with |

Bitwise OR `|` sets every bit that is set in either operand [C11 6.5.12]. So a set of
flags is the OR of its members. The thing table defines the flags every monster has,
`src/info.c` line 34:

```c
#define MON_F (MF_SOLID | MF_SHOOTABLE | MF_COUNTKILL)
```

That is `1 | 2 | 16` = 19, binary `10011`.

### Testing a flag with &

Bitwise AND `&` keeps only the bits set in both operands [C11 6.5.10]. `flags & MF_SOLID`
is `MF_SOLID` (non-zero, true) if the solid bit is set, and 0 (false) if not. That is the
test used everywhere in kDOOM. Some real lines:

```c
  if (mo->flags & MF_MISSILE)
```

(`src/mobj.c` line 127) and, testing a linedef flag and a map object flag together,
`src/mobj.c` lines 111-112:

```c
         ((l->flags & ML_BLOCKING) && !(mo->flags & MF_MISSILE)) ||
         ((l->flags & ML_BLOCKMONSTERS) && (mo->flags & MF_COUNTKILL));
```

Note the parentheses around each `&`. The equality operators `==` and `!=` bind tighter
than `&` [C11 6.5.9, 6.5.10; see Appendix 7], so `flags & MF_SOLID == 0` would mean
`flags & (MF_SOLID == 0)`, which is `flags & 0`, always 0. Always bracket a flag test.

When kDOOM needs the answer as exactly 0 or 1 to store in a `bool`, it compares the
result with 0, as in `src/map.c` line 119: `(wad_i16(r + 4) & ML_MAPPED) != 0`.

### Clearing flags with &= ~

`~` flips every bit [C11 6.5.3.3 paragraph 4]. `~MF_SOLID` has every bit set except bit
0. ANDing with it clears that one bit and keeps all others. When a monster dies,
`src/mobj.c` line 234 clears three flags at once:

```c
  t->flags &= ~(MF_SHOOTABLE | MF_SOLID | MF_FLOAT);
```

Worked out for a monster with `MON_F` (19, binary `10011`): `MF_SHOOTABLE | MF_SOLID |
MF_FLOAT` is `2 | 1 | 32` = 35, binary `100011`. `~35` has all bits set except those
three. `19 & ~35` keeps only bit 4: 16, which is `MF_COUNTKILL`. The corpse still counts
as a monster for the kill count but no longer blocks or takes damage.

### Setting a flag with |=

`x |= bit` turns one bit on. The player's keys are a small flag set (1 blue, 2 yellow,
4 red, documented in `src/player.h` line 73), and picking up a key does
`p->keys |= bit;` (`src/player.c` line 207).

## Building a struct in one expression

### Initializer lists

A struct variable can be initialized with a brace-enclosed list of values, assigned to
the members in order [C11 6.7.9 paragraph 17]. Any member not given a value is set to
zero (null for pointers) [C11 6.7.9 paragraphs 10 and 21]. kDOOM's large tables are
arrays of such initializers. The boss rules, `src/spec.c` lines 112-117:

```c
static const boss_t bosses[] = {
    {"E1M8", 3003, K_LOWER, 666},     {"E2M8", 16, K_EXIT, 0},
    {"E3M8", 7, K_EXIT, 0},           {"E4M6", 16, K_OPEN, 666},
    {"E4M8", 7, K_LOWER, 666},        {"MAP07", 67, K_LOWER, 666},
    {"MAP07", 68, K_RAISE_NEXT, 667}, {"", 88, K_EXIT, 0},
};
```

Each `{...}` initializes one `boss_t` (`src/spec.c` lines 94-99): map name, monster
type, action kind, tag.

A nested struct or array member gets its own nested braces. The first entry of the
thing table, `src/info.c` lines 57-59, fills the 5-element `seq` array and the 4-element
`snd` array this way:

```c
    {T_PLAYER, "PLAY", NULL, {"A", "ABCD", "Ef", "G", "HIJKLMN"}, 100, 0, 16,
     56, 255, MF_SOLID | MF_SHOOTABLE, 0, 0, 0, 0, 0,
     {NULL, NULL, "PLPAIN", "PLDETH"}, 0},
```

The thing table is long, so `src/info.c` also defines **function-like macros** that
expand to these brace lists, such as `MON(...)` on lines 37-40 (Preamble 13 explains
macros with parameters).

### Designated initializers

Instead of relying on order, you can name the member being initialized with
`.member = value`, or the array element with `[index] = value`. These are **designated
initializers** [C11 6.7.9 paragraphs 6-7 and 17-19]. Members you do not name are zero.

kDOOM builds one tick of player input this way, `src/main.c` lines 602-603:

```c
  ticcmd_t c = {.use = latch_use, .jump = latch_jump, .weapon = latch_weapon,
               .next = latch_next};
```

`ticcmd_t` has eight members (`src/player.h` lines 49-58). This initializer names four.
The other four (`forward`, `side`, `turn` and `attack`) start at zero and are set on the
following lines (311-314). The designated form makes it obvious which value goes where,
and it keeps working if members are reordered.

Array designators give a sparse table. The sector light effects, `src/spec.c` lines
1172-1176:

```c
static const light_fn lights[18] = {
    [1] = light_flicker, [2] = light_fast, [3] = light_slow, [4] = light_fast,
    [8] = light_glow,    [12] = light_slow, [13] = light_fast,
    [17] = light_fire,
};
```

Only 8 of the 18 entries are given. The other 10 are null pointers, because a pointer
with no initializer in a static-storage object is a null pointer [C11 6.7.9 paragraph
10]. The table right below it does the same for integers, `src/spec.c` lines 1178-1179:

```c
static const int floor_hurt[18] = {[4] = 20, [5] = 10, [7] = 5, [11] = 20,
                                   [16] = 20};
```

### Compound literals

A **compound literal** is a type name in parentheses followed by a brace list. It
"provides an unnamed object whose value is given by the initializer list"
[C11 6.5.2.5 paragraph 3]. You can use it anywhere an expression of that type is
allowed: on the right of `=`, as a function argument, or as a return value. Inside a
function, the unnamed object lives until the end of the enclosing block
[C11 6.5.2.5 paragraph 5].

kDOOM uses compound literals to fill an element of an array in one statement. Adding an
animation, `src/gfx.c` line 291:

```c
  anims[num_anims++] = (anim_t){a, b, flat, speed > 0 ? speed : 8};
```

`(anim_t){a, b, flat, ...}` builds an `anim_t` (`src/gfx.c` lines 70-74) with `first = a`,
`last = b`, `flat = flat` and `speed` either the given speed or 8, and the `=` copies it
into the array. Registering a texture source, `src/gfx.c` line 221:

```c
  tex_src[num_textures++] = (texsrc_t){def, pnames};
```

The map parsers fill a whole record through a pointer, for example the line parser,
`src/map.c` lines 114-119, which builds a `line_t` (including the nested array
`{s0 ..., s1 ...}` for `side`) and stores it with `*l = (line_t){...};`.

raylib's types are structs too (`Vector2` is declared at `[raylib.h:215]` and
`Rectangle` at `[raylib.h:255]`), and kDOOM passes compound literals straight to raylib
functions, for example `src/main.c` lines 670-677:

```c
      SetShaderValue(post_shader, loc_ao, &cfg_ao, SHADER_UNIFORM_FLOAT);
    float fxaa = cfg_fxaa ? 1.0f : 0.0f;
    if (loc_fxaa >= 0)
      SetShaderValue(post_shader, loc_fxaa, &fxaa, SHADER_UNIFORM_FLOAT);
    if (loc_pixelscale >= 0)
      SetShaderValue(post_shader, loc_pixelscale, &scale, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(post_shader);
    DrawTexturePro(tex, (Rectangle){0, 0, (float)g_fb_w, (float)g_fb_h}, dst,
```

and returns one from a function, `src/main.c` line 653:
`return (Rectangle){(sw - w) / 2, (sh - h) / 2, w, h};`. Preamble 19 covers
`DrawTexturePro`.

A compound literal can be an array too. `src/player.c` lines 673-674 copy the starting
ammo limits from an unnamed array with `memcpy(g_player.maxammo, (int[NUM_AMMO]){200,
50, 300, 50}, ...)`.

## Try it

Work in your practice folder, not in the kDOOM folder.

`records.c`:

```c
#include <stdbool.h>
#include <stdio.h>

#define MF_SOLID 1
#define MF_SHOOTABLE 2
#define MF_SPECIAL 4
#define MF_COUNTKILL 16

enum { SEQ_SPAWN, SEQ_CHASE, SEQ_ATTACK, SEQ_PAIN, SEQ_DEATH, NUM_SEQ };
enum { T_PUFF = -1, T_BLOOD = -2, T_PLAYER = 1, T_SKULL = 3006 };

typedef struct {
  float x, y;
} vertex_t;

typedef struct {
  vertex_t *v1, *v2;
  int flags, special, tag;
  int side[2];
} line_t;

typedef struct {
  float forward, side, turn;
  bool use, attack, jump;
  int weapon;
  bool next;
} ticcmd_t;

typedef struct {
  int first, last;
  bool flat;
  int speed;
} anim_t;

int main(void) {
  printf("SEQ_DEATH=%d NUM_SEQ=%d T_BLOOD=%d T_SKULL=%d\n", SEQ_DEATH, NUM_SEQ,
         T_BLOOD, T_SKULL);
  vertex_t a = {0, 0}, b = {64, 0};
  line_t l = {&a, &b, 1, 0, 0, {0, -1}};
  printf("line: (%g,%g)-(%g,%g) flags %d sides %d %d\n", l.v1->x, l.v1->y,
         l.v2->x, l.v2->y, l.flags, l.side[0], l.side[1]);
  ticcmd_t c = {.use = true, .weapon = 3};
  printf("ticcmd: forward %g use %d attack %d weapon %d next %d\n", c.forward,
         c.use, c.attack, c.weapon, c.next);
  anim_t anims[2];
  anims[0] = (anim_t){10, 13, true, 8};
  anims[1] = (anim_t){.first = 40, .last = 42, .speed = 4};
  for (int i = 0; i < 2; ++i)
    printf("anim %d: %d..%d flat %d speed %d\n", i, anims[i].first,
           anims[i].last, anims[i].flat, anims[i].speed);
  int flags = MF_SOLID | MF_SHOOTABLE | MF_COUNTKILL;
  printf("flags = %d\n", flags);
  printf("solid? %d  special? %d\n", (flags & MF_SOLID) != 0,
         (flags & MF_SPECIAL) != 0);
  flags &= ~(MF_SHOOTABLE | MF_SOLID);
  printf("after death flags = %d\n", flags);
  printf("sizeof(vertex_t)=%zu sizeof(line_t)=%zu sizeof(ticcmd_t)=%zu\n",
         sizeof(vertex_t), sizeof(line_t), sizeof(ticcmd_t));
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic records.c -o records.exe
./records.exe
```

Expected output:

```
SEQ_DEATH=4 NUM_SEQ=5 T_BLOOD=-2 T_SKULL=3006
line: (0,0)-(64,0) flags 1 sides 0 -1
ticcmd: forward 0 use 1 attack 0 weapon 3 next 0
anim 0: 10..13 flat 1 speed 8
anim 1: 40..42 flat 0 speed 4
flags = 19
solid? 1  special? 0
after death flags = 16
sizeof(vertex_t)=8 sizeof(line_t)=40 sizeof(ticcmd_t)=24
```

Check the numbers:

- The cut-down `line_t` here has 2 pointers (16 bytes) and 5 `int`s (20 bytes): 36 bytes
  of members, but `sizeof` says 40. The extra 4 bytes are padding at the end, so that in
  an array of `line_t` every element's pointers stay on an 8-byte boundary. (The padding
  rule is the compiler's choice; these are the values GCC for 64-bit Windows gives.)
- `ticcmd_t` has 3 `float`s (12 bytes), 3 `bool`s (3 bytes), an `int` (4 bytes) and a
  `bool` (1 byte), 20 bytes of members, and `sizeof` is 24.
- `anims[1]` named only three members; `flat` is 0 (false).

## Checkpoint

You can now:

- declare a struct with `typedef struct { ... } name_t;` and give it a tag when it must
  point to itself
- reach members with `.` and `->`, including nested ones
- explain padding and why kDOOM reads WAD records field by field
- name numbers with `#define` and lists of numbers with `enum`, and say which kDOOM uses
  where
- combine flags with `|`, test with `&`, clear with `&= ~` and set with `|=`
- write positional and designated initializers and compound literals

## Exercises

1. What values do `A`, `B`, `C` and `D` have in `enum { A, B = 10, C, D = B };`?
2. A monster has `flags == 147`. Which `MF_*` flags are set? (Write 147 in binary.)
3. Write the expression that is true when a line `l` has `ML_SECRET` set but not
   `ML_DONTDRAW`.
4. Why does `src/mobj.h` write `typedef struct mobj_s { ... } mobj_t;` with a tag, when
   `src/map.h` writes `typedef struct { ... } vertex_t;` without one?
5. Rewrite `anims[num_anims++] = (anim_t){a, b, flat, speed > 0 ? speed : 8};` using
   designated initializers. Does the meaning change?
6. In `lights[18]` (`src/spec.c` lines 1172-1176), what is `lights[5]` and why? What
   would happen if `src/spec.c` line 1203 did not test `lights[sp]` before calling it?
7. Write a `typedef struct` called `button_t` with an `int *tex` and an `int timer`, then
   write the statement that stores a button for texture slot `t` with a timer of 35 into
   `buttons[i]` using a compound literal. Compare your answer with `src/spec.c` line 1042.
8. `flags` is 19. What is `flags & ~MF_COUNTKILL`? What is `flags | MF_SHADOW`?

## Answers

1. `A` is 0, `B` is 10, `C` is 11 (the previous plus 1), `D` is 10.
2. 147 = 128 + 16 + 2 + 1 = binary `10010011`: `MF_EXPLODE`, `MF_COUNTKILL`,
   `MF_SHOOTABLE` and `MF_SOLID`.
3. `(l->flags & ML_SECRET) && !(l->flags & ML_DONTDRAW)`.
4. `mobj_t` has members that point to other `mobj_t` objects (`target`, `owner`). Inside
   the braces the name `mobj_t` is not declared yet, so the struct needs a tag that can
   be used as `struct mobj_s *`. `vertex_t` never refers to itself, so it needs no tag.
5. `anims[num_anims++] = (anim_t){.first = a, .last = b, .flat = flat, .speed = speed >
   0 ? speed : 8};`. The meaning is the same; only the readability changes.
6. `lights[5]` is a null pointer: it has no designator, and unlisted elements of a
   static-storage array are initialized like static objects, so pointers become null
   [C11 6.7.9 paragraphs 10 and 21]. Calling a null function pointer is undefined
   behavior; on Windows the program would crash as soon as a sector with special 5 was
   processed.
7. One solution:

   ```c
   typedef struct {
     int *tex;  // Sidedef texture slot.
     int timer; // Ticks left, 0 when the slot is free.
   } button_t;
   ```

   and `buttons[i] = (button_t){t, 35};`. kDOOM writes
   `buttons[i] = (button_t){tex, TICRATE};`, which is the same with `TICRATE` (35) named.
8. `19 & ~16` is 3 (`MF_SOLID | MF_SHOOTABLE`). `19 | 512` is 531.

> **Next:** [Preamble 12 - Memory](preamble-12-memory.md)
