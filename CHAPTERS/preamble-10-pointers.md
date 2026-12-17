# Preamble 10 - Pointers

> **Before you start:** [Preamble 9 - Arrays and Strings](preamble-09-arrays-and-strings.md)
>
> **Goal:** understand addresses and pointers well enough to read every `*`, `&`, `->`
> and `const` in kDOOM, including pointer arithmetic over WAD bytes and tables of
> functions.

## Why this matters

kDOOM loads a 4 MB WAD file into memory once and then works on it in place. A lump is
not copied out: kDOOM remembers *where* the lump's bytes are. A line in a map does not
contain its two vertices: it remembers *where* they are. When a monster attacks, kDOOM
does not use a `switch` over attack kinds: it looks up *where* the right attack function
is and calls it. A value that says where something is in memory is a **pointer**. More
than half the lines of kDOOM use one.

## Addresses

### Memory is numbered

Preamble 1 described memory as a long row of bytes, each with a number. That number is
the byte's **address**. Every object in a running program (a variable, an array, a
struct) occupies one or more consecutive bytes, and the address of the object is the
address of its first byte [C11 6.3.2.3, 6.5.3.2].

### The address-of operator &

The unary `&` operator "yields the address of its operand" [C11 6.5.3.2 paragraph 3].
If `health` is an `int`, then `&health` is the address of `health`, and its type is
"pointer to `int`", written `int *`.

### Pointer variables

A **pointer** is a variable whose value is an address. You declare one with a `*` before
the name [C11 6.7.6.1]:

```c
int health = 100;
int *p = &health;   // p holds the address of health
```

Read `int *p` as "p is a pointer to int". On the 64-bit Windows GCC used in this book
every object pointer is 8 bytes (you will print `sizeof(p)` in "Try it"), because an
address on a 64-bit machine is a 64-bit number.

### The indirection operator *

In an expression, unary `*` goes the other way: given a pointer, it gives you the object
the pointer points to [C11 6.5.3.2 paragraph 4]. This is called **dereferencing** the
pointer.

```c
printf("%d\n", *p);   // 100: the int at the address in p
*p = 75;              // writes 75 into health
```

After `*p = 75;`, `health` is 75, because `*p` *is* `health`. The `*` in a declaration
(`int *p`) and the `*` in an expression (`*p = 75`) are related but different: the first
says what type `p` has, the second follows the pointer.

### NULL

A pointer that points nowhere is a **null pointer**. You get one by assigning the
constant 0 or the macro `NULL` [C11 6.3.2.3 paragraph 3, 7.19]. A null pointer "is
guaranteed to compare unequal to a pointer to any object or function", so it is the
standard way to say "nothing here". Dereferencing a null pointer is undefined behavior
[C11 6.5.3.2 paragraph 4]; on Windows it crashes the program.

kDOOM uses null pointers all the time as a "missing" value. Some real examples:

- `static lump_t *lumps = NULL;` (`src/wad.c` line 37): no lumps loaded yet.
- `sector_t *front, *back;  // Front and back sectors, back NULL if 1-sided.`
  (`src/map.h` line 90): a one-sided wall has no back sector.
- `const info_t *info;  // Definition, NULL when the slot is free.` (`src/mobj.h`
  line 50).
- `wad_map_lump` returns `NULL` when a map lump is missing (`src/wad.c` line 150).

In a condition, a pointer counts as false when it is null and true otherwise
[C11 6.8.4.1, 6.5.3.3 paragraph 5]. So `if (!f)` means "if f is null". That is exactly
how `read_file` checks whether a file opened, `src/wad.c` lines 64-66:

```c
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
```

`fopen` returns a null pointer when it cannot open the file [C11 7.21.5.3].

## Pointers and functions

### Passing a pointer lets a function change your variable

C passes arguments **by value**: the function receives a copy [C11 6.5.2.2 paragraph 4].
Changing the copy does not change the caller's variable. To let a function change a
caller's variable, pass the variable's address. The function then writes through the
pointer.

`gfx_sprite` must return two things: the lump number of a sprite frame, and whether that
frame must be drawn mirrored. It returns the lump number and writes the mirror flag
through a pointer. Its declaration, `src/gfx.h` line 140:

```c
int gfx_sprite(const char *sprite, char frame, int rot, bool *flip);
```

and the last lines of its body, `src/gfx.c` lines 535-537:

```c
  bool fl = c->flip;
  gfx_unlock();
  *flip = fl;
```

The caller passes the address of its own `bool`, for example `&flip`, and after the call
that `bool` holds the answer. The same pattern appears in `read_file`, which returns the
buffer and writes the file size through `long *size` (`src/wad.c` lines 63 and 67):

```c
static uint8_t *read_file(const char *path, long *size) {
```

```c
  *size = file_size(f);
```

and `wad_add` calls it with the address of a local variable, `src/wad.c` lines 118-119:

```c
  long size = 0;
  uint8_t *buf = read_file(path, &size);
```

A third example writes into a caller's `int`: `swap_switch` in `src/spec.c` lines
1026-1032 receives `int *t`, the address of a sidedef's texture number, and replaces the
texture with its switch partner:

```c
static bool swap_switch(int *t) {
  int other = gfx_switch(*t);
  if (other < 0)
    return false;
  *t = other;
  return true;
}
```

`*t` on line 1027 reads the texture number; `*t = other` on line 1030 writes the new
one into the sidedef itself.

### Arrays decay to pointers

When you use an array name in an expression (other than with `sizeof` or `&`), it is
converted to a pointer to its first element [C11 6.3.2.1 paragraph 3]. And a function
parameter declared as an array is really a pointer [C11 6.7.6.3 paragraph 7]. That is
why `wad_name(char out[9], ...)` (Preamble 9) can fill the caller's array: it receives
the address of the caller's first element.

## Pointers to structs and ->

A **struct** groups named fields (Preamble 11 covers structs fully). Given a struct
variable `s`, you reach a field with a dot: `s.flags`. Given a *pointer* to a struct
`p`, you could write `(*p).flags`, but C has a shorter operator: `p->flags` means
exactly the same [C11 6.5.2.3 paragraphs 3-4].

kDOOM passes structs around almost entirely by pointer, because copying a pointer
(8 bytes) is cheaper than copying a whole struct, and because the function can then
change the original. `set_lump` in `src/wad.c` lines 81-86 fills in a `lump_t` it was
given the address of:

```c
static void set_lump(lump_t *l, const uint8_t *buf, const uint8_t *e) {
  l->data = buf + wad_i32(e);
  l->size = wad_i32(e + 4);
  wad_name(l->name, (const char *)e + 8);
  l->file = num_files;
}
```

Its caller passes the address of one array element, `src/wad.c` line 98:

```c
    set_lump(&lumps[num_lumps++], buf, buf + dir + i * 16);
```

Arrows chain. A line holds pointers to its two vertices (`vertex_t *v1, *v2;`,
`src/map.h` line 87), so the x coordinate of a line's first vertex is `l->v1->x`, as in
`src/map.c` line 271:

```c
  float ex = l->v2->x - l->v1->x, ey = l->v2->y - l->v1->y;
```

Because the line stores pointers and not copies, moving a vertex moves every line that
uses it. You will see that in "Try it".

## const and pointers

`const` is a **type qualifier** that makes an object read-only: the compiler rejects any
attempt to modify it through that name [C11 6.7.3]. With pointers, *where* you write
`const` matters:

| Declaration | Can change `*p`? | Can change `p`? |
|-------------|------------------|-----------------|
| `uint8_t *p` | yes | yes |
| `const uint8_t *p` | no | yes |
| `uint8_t *const p` | yes | no |
| `const uint8_t *const p` | no | no |

Read the declaration from the name outwards: `const uint8_t *p` is "p is a pointer to
const uint8_t". The pointer itself can move; the bytes it points to cannot be changed
through it.

`const uint8_t *` is the most common pointer type in kDOOM. It is the type of
`lump_t.data` (`src/wad.h` line 45), of every `p` passed to `wad_i16` and `wad_i32`, of
`g_playpal` and `g_colormap` (`src/gfx.h` lines 53 and 55), and of the `post` pointer in
the patch decoder. It says "these are WAD bytes; read them, never write them". The
compiler enforces it: an assignment like `post[0] = 0;` would not compile.

`src/main.c` line 54 shows the fully constant form, an array of read-only pointers to
read-only strings:

```c
static const char *const default_iwads[] = {
```

A pointer to non-const converts automatically to a pointer to const
[C11 6.3.2.3 paragraph 2], so you can pass a `uint8_t *` where a `const uint8_t *` is
expected. The other direction needs an explicit cast and is a promise you must keep.

## Pointer arithmetic

### Adding an integer to a pointer

If `p` points to element i of an array, then `p + n` points to element i + n
[C11 6.5.6 paragraph 8]. The step is one *element*, not one byte: for an `int *`, `p + 1`
is 4 bytes further on; for a `uint8_t *`, `p + 1` is exactly 1 byte further on. That is
why kDOOM walks WAD data through `const uint8_t *` pointers: adding n moves n bytes.

This is also what `[]` means: `p[n]` is defined as `*(p + n)` [C11 6.5.2.1]. So `post[1]`
is "the byte 1 after `post`".

Subtracting two pointers into the same array gives the number of elements between them,
with type `ptrdiff_t` [C11 6.5.6 paragraph 9]. You print it with `%td`.

The rules allow a pointer to move only within one array, or to one past its last
element [C11 6.5.6 paragraph 8]. Moving further is undefined, even if you never
dereference it.

### Reading little-endian numbers

`wad_i16` and `wad_i32` read numbers from WAD bytes using pointer indexing, `src/wad.c`
lines 110-115:

```c
int wad_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }

int32_t wad_i32(const uint8_t *p) {
  return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                   ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}
```

Callers move the pointer to the field they want before calling. `set_lump` reads the
offset at `e`, the size at `e + 4`, and the name at `e + 8` (shown above). The header
check in `wad_add` reads the lump count at `buf + 4` and the directory offset at
`buf + 8` (`src/wad.c` lines 122-124). With the real `doom1.wad` header bytes
`49 57 41 44 f0 04 00 00 b4 b7 3f 00`, `wad_i32(buf + 4)` reads `f0 04 00 00`, which is
`0x000004f0` = 1264 lumps, and `wad_i32(buf + 8)` reads `b4 b7 3f 00`, which is
`0x003fb7b4` = 4,175,796, the byte offset of the directory.

### Walking a patch column

The best example of pointer arithmetic in kDOOM is `decode_column`, `src/gfx.c` lines
127-134. It turns one column of a Doom **patch** (a picture lump; Preamble 22) into
pixels:

```c
static void decode_column(pic_t *p, int x, const uint8_t *post) {
  for (; post[0] != 0xFF; post += post[1] + 4)
    for (int j = 0; j < post[1]; ++j)
      if (post[0] + j < p->h) {
        p->px[x * p->h + post[0] + j] = post[3 + j];
        p->op[x * p->h + post[0] + j] = 1;
      }
}
```

A patch column is a list of **posts**: vertical runs of visible pixels. Doom declares
the start of a post as two bytes, `topdelta` and `length`, and says a `topdelta` of
`0xff` ends the column [DOOM r_defs.h:284-292]. Each post is laid out as:

```
byte 0       byte 1      byte 2   bytes 3 .. 3+length-1   byte 3+length
topdelta     length      unused   the pixels              unused
```

Doom's own texture builder reads the pixels from `(byte *)patch + 3` and moves to the
next post with `(byte *)patch + patch->length + 4` [DOOM r_data.c:200, 216]. kDOOM does
the same with a `const uint8_t *post`:

- `post[0]` is the top row of this post. `post[0] != 0xFF` keeps the loop going until the
  end marker.
- `post[1]` is the number of pixels in this post.
- `post[3 + j]` is pixel j of the post: 3 bytes past the start, then j more.
- `post += post[1] + 4` moves the pointer to the next post: 2 header bytes, 1 unused
  byte, `post[1]` pixels, 1 unused byte. For a post of 2 pixels that is 6 bytes.

Work one column by hand. Suppose the bytes are:

```
offset: 0  1  2  3    4    5  | 6  7  8  9    10   11   12 | 13
byte:   01 02 00 A0   A1   00 | 05 03 00 B0   B1   B2   00 | FF
```

1. `post` points at offset 0. `post[0]` is 1 (not `0xFF`), `post[1]` is 2. Pixels
   `A0`, `A1` (offsets 3 and 4) go to rows 1 and 2.
2. `post += 2 + 4`, so `post` now points at offset 6. `post[0]` is 5, `post[1]` is 3.
   Pixels `B0`, `B1`, `B2` go to rows 5, 6 and 7.
3. `post += 3 + 4`, so `post` points at offset 13. `post[0]` is `0xFF`: the loop ends.

Rows 0, 3 and 4 are never written, so their opacity stays 0: they are transparent. You
will run exactly this column in "Try it".

`decode_patch` finds where each column starts by adding an offset from the patch header
to the lump's base pointer, `src/gfx.c` line 441:

```c
    decode_column(p, x, d + wad_i32(d + 8 + x * 4));
```

`d + 8 + x * 4` is the address of the x-th 4-byte entry in the column offset table
(Doom's `columnofs`, [DOOM r_defs.h:362]); `wad_i32` reads it; `d + that` is the column.

### Pointers into another buffer

Pointer arithmetic is also how lumps work. `set_lump` sets `l->data = buf + wad_i32(e);`
(`src/wad.c` line 82): the lump's data pointer is the WAD buffer's address plus the
lump's file offset. No bytes are copied. For `PLAYPAL`, whose offset is 12, `data` is
`buf + 12`. Preamble 12 explains why this only works because the buffer is never freed.

## void pointers and casts

A `void *` is a pointer to "something, type unknown". Any object pointer converts to
`void *` and back without loss [C11 6.3.2.3 paragraph 1]. You cannot dereference a
`void *` directly; you first assign or cast it to a real pointer type. `malloc` returns
`void *` (Preamble 12) and `memcmp`, `memcpy` and `memset` take `void *` so they can work
on anything.

kDOOM's map loader uses `void *` so that one loader function can fill arrays of any
record type. Each parser receives `void *dst` and converts it, for example `src/map.c`
lines 58-59:

```c
static void parse_vertex(void *dst, const uint8_t *r) {
  vertex_t *v = dst;
```

A **cast** is a type name in parentheses before an expression; it converts the value to
that type [C11 6.5.4]. kDOOM casts between `const uint8_t *` and `const char *` when it
hands WAD bytes to a function that expects text, as in `(const char *)e + 8` above. The
cast binds tighter than `+`, so this is "treat `e` as a `char` pointer, then move 8
bytes".

## Pointers to functions

### A function has an address too

A function is code, and code is in memory, so a function has an address. A function's
name used in an expression becomes a pointer to that function [C11 6.3.2.1 paragraph 4].
A **function pointer** variable can hold that address, and calling through it calls the
function [C11 6.5.2.2 paragraph 1].

The declaration syntax puts the name in parentheses with a `*`:

```c
int (*fn)(int lo, int hi, int t);   // fn points to a function taking 3 ints, returning int
```

Without the parentheses, `int *fn(int, int, int)` would declare a function returning
`int *`. Because this is hard to read, kDOOM always names function pointer types with
`typedef` (Preamble 11). There are five such types:

| Type | File and line | Points to |
|------|---------------|-----------|
| `parse_fn` | `src/map.c` line 40 | `void (*)(void *dst, const uint8_t *r)` |
| `attack_fn` | `src/mobj.c` line 50 | `void (*)(mobj_t *mo)` |
| `give_fn` | `src/player.c` line 49 | `bool (*)(player_t *p, int amount, int arg)` |
| `action_fn` | `src/spec.c` line 104 | `void (*)(line_t *l, sector_t *s, bool fast)` |
| `light_fn` | `src/spec.c` line 109 | `int (*)(int lo, int hi, int t)` |

### Tables of functions

The power of function pointers is putting them in an array and choosing one by number.
This replaces a long `switch`. kDOOM's linedef specials table records an action kind
`K_*` (a small integer; Preamble 11) for each special. The actions table in
`src/spec.c` lines 1008-1018 lists one handler per kind, in the same order as the
`K_*` enum:

```c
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

and `run_action` calls through it, `src/spec.c` line 1072:

```c
    actions[e->kind](l, NULL, e->fast);
```

Read it left to right: `actions[e->kind]` picks a function pointer; `(l, NULL, e->fast)`
calls it. If `e->kind` is `K_DOOR` (0), this calls `act_door(l, NULL, e->fast)`.

The same idea appears three more times:

- `attacks[]` in `src/mobj.c` lines 518-519, called as `attacks[atk](mo);` on line 534.
  Its first entry is `NULL`, for `ATK_NONE`; `attack` returns early on line 528 when the
  kind is `ATK_NONE`, so the null entry is never called.
- `lights[18]` in `src/spec.c` lines 1172-1176 uses designated initializers
  (Preamble 11) so that only the sector specials with a light effect have an entry; the
  rest are null, and the caller checks `lights[sp]` before calling it,
  `src/spec.c` lines 1203-1204:

  ```c
    if (sp > 0 && sp < 18 && lights[sp])
      s->light = lights[sp](minlight[i], s->base_light, g_tic + i * 7);
  ```

- `pickups[]` in `src/player.c` line 94 is a table of structs, each with a `give_fn
  give` field; `touch_item` calls `k->give(p, k->amount, k->arg)` on line 297.

### Passing a function to a function

A function pointer can also be an argument. The map loader `load` in `src/map.c` lines
183-191 takes a `parse_fn parse` and calls it once per record:

```c
static void *load(int m, const char *name, int rec, size_t elem, int *count,
                  parse_fn parse) {
  const lump_t *l = wad_map_lump(m, name);
  *count = l ? l->size / rec : 0;
  uint8_t *out = calloc((size_t)*count + 1, elem);
  for (int i = 0; i < *count; ++i)
    parse(out + elem * (size_t)i, l->data + i * rec);
  return out;
}
```

Line 189 also shows byte-level pointer arithmetic on both sides: `out + elem * i` is the
i-th output element (out is a `uint8_t *`, so the step is computed in bytes), and
`l->data + i * rec` is the i-th input record. `load_geometry` passes a different parser
for each lump, for example `parse_vertex` (`src/map.c` lines 235-236).

The C library itself takes a function pointer in `qsort`, which sorts any array using a
comparison function you supply [C11 7.22.5.2]. kDOOM sorts sprites far to near with
`qsort(vis, (size_t)num_vis, sizeof(vis_t), vis_cmp);` (`src/render.c` line 2323). Its
comparator receives two `const void *` and casts them, `src/render.c` lines 2276-2279:

```c
static int vis_cmp(const void *a, const void *b) {
  float da = ((const vis_t *)a)->depth, db = ((const vis_t *)b)->depth;
  return (da < db) - (da > db);
}
```

## Try it

Work in your practice folder, not in the kDOOM folder.

### 1. &, *, NULL and changing a caller's variable

`basics.c`:

```c
#include <stdbool.h>
#include <stdio.h>

static void set_flip(bool *flip) { *flip = true; }

static void no_change(bool flip) { flip = true; (void)flip; }

int main(void) {
  int health = 100;
  int *p = &health;
  printf("health = %d, *p = %d\n", health, *p);
  *p = 75;
  printf("after *p = 75: health = %d\n", health);
  printf("sizeof(p) = %zu bytes\n", sizeof(p));
  int *nothing = NULL;
  printf("nothing is %s\n", nothing ? "set" : "NULL");
  bool flip = false;
  no_change(flip);
  printf("after no_change: flip = %d\n", flip);
  set_flip(&flip);
  printf("after set_flip:  flip = %d\n", flip);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic basics.c -o basics.exe
./basics.exe
```

Expected output:

```
health = 100, *p = 100
after *p = 75: health = 75
sizeof(p) = 8 bytes
nothing is NULL
after no_change: flip = 0
after set_flip:  flip = 1
```

`no_change` changed its own copy; `set_flip` changed the caller's variable through a
pointer, the way `gfx_sprite` sets `*flip`.

### 2. Structs, -> and shared vertices

`arrow.c`:

```c
#include <stdio.h>

typedef struct {
  float x, y;
} vertex_t;

typedef struct {
  vertex_t *v1, *v2;
  int flags;
} line_t;

int main(void) {
  vertex_t verts[2] = {{0, 0}, {64, 128}};
  line_t line = {&verts[0], &verts[1], 1};
  const line_t *l = &line;
  printf("(*l).flags = %d, l->flags = %d\n", (*l).flags, l->flags);
  printf("v2 = (%.0f, %.0f)\n", l->v2->x, l->v2->y);
  verts[1].x = 96;
  printf("after moving the vertex: v2.x = %.0f\n", l->v2->x);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic arrow.c -o arrow.exe
./arrow.exe
```

Expected output:

```
(*l).flags = 1, l->flags = 1
v2 = (64, 128)
after moving the vertex: v2.x = 96
```

### 3. Decoding a patch column

This program contains a copy of kDOOM's `decode_column` and the 14-byte column worked out
above. Its `pic_t` is simplified: the pixel arrays are fixed-size arrays inside the
struct, big enough for one column of 8 pixels.

`post.c`:

```c
#include <stdint.h>
#include <stdio.h>

typedef struct {
  int w, h;
  uint8_t px[1 * 8];
  uint8_t op[1 * 8];
} pic_t;

static void decode_column(pic_t *p, int x, const uint8_t *post) {
  for (; post[0] != 0xFF; post += post[1] + 4)
    for (int j = 0; j < post[1]; ++j)
      if (post[0] + j < p->h) {
        p->px[x * p->h + post[0] + j] = post[3 + j];
        p->op[x * p->h + post[0] + j] = 1;
      }
}

int main(void) {
  const uint8_t column[] = {1, 2, 0, 0xA0, 0xA1, 0,
                            5, 3, 0, 0xB0, 0xB1, 0xB2, 0,
                            0xFF};
  pic_t pic = {1, 8, {0}, {0}};
  decode_column(&pic, 0, column);
  for (int y = 0; y < pic.h; ++y)
    printf("y=%d op=%d px=0x%02X\n", y, pic.op[y], pic.px[y]);
  const uint8_t *a = column, *b = column + 6;
  printf("second post starts %td bytes after the first\n", b - a);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic post.c -o post.exe
./post.exe
```

Expected output:

```
y=0 op=0 px=0x00
y=1 op=1 px=0xA0
y=2 op=1 px=0xA1
y=3 op=0 px=0x00
y=4 op=0 px=0x00
y=5 op=1 px=0xB0
y=6 op=1 px=0xB1
y=7 op=1 px=0xB2
second post starts 6 bytes after the first
```

### 4. A table of functions and qsort

`fnptr.c`:

```c
#include <stdio.h>
#include <stdlib.h>

typedef int (*light_fn)(int lo, int hi, int t);

static int light_flat(int lo, int hi, int t) {
  (void)lo, (void)t;
  return hi;
}

static int light_blink(int lo, int hi, int t) { return t % 2 ? hi : lo; }

static const light_fn lights[3] = {[1] = light_flat, [2] = light_blink};

static int by_value(const void *a, const void *b) {
  int x = *(const int *)a, y = *(const int *)b;
  return (x > y) - (x < y);
}

int main(void) {
  for (int s = 0; s < 3; ++s)
    for (int t = 0; t < 2; ++t)
      printf("special %d tic %d: %s %d\n", s, t, lights[s] ? "light" : "none",
             lights[s] ? lights[s](96, 200, t) : -1);
  int v[5] = {40, 10, 50, 30, 20};
  qsort(v, 5, sizeof(int), by_value);
  printf("sorted: %d %d %d %d %d\n", v[0], v[1], v[2], v[3], v[4]);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic fnptr.c -o fnptr.exe
./fnptr.exe
```

Expected output:

```
special 0 tic 0: none -1
special 0 tic 1: none -1
special 1 tic 0: light 200
special 1 tic 1: light 200
special 2 tic 0: light 96
special 2 tic 1: light 200
sorted: 10 20 30 40 50
```

Entry 0 of `lights` was never initialized, so it is a null pointer (Preamble 11 explains
why), and the program checks it before calling, as `src/spec.c` line 1203 does.
`(void)lo` tells the compiler a parameter is unused on purpose, the same idiom kDOOM uses
in `act_secret` (`src/spec.c` line 1003).

## Checkpoint

You can now:

- take an address with `&`, follow a pointer with `*`, and use `NULL` for "nothing"
- let a function change a caller's variable by passing its address
- use `->` on a pointer to a struct and chain it (`l->v1->x`)
- read `const uint8_t *` as "read-only bytes" and know where `const` goes
- move a byte pointer through WAD data with `+` and `[]`, as `decode_column` does
- declare a function pointer type, build a table of functions and call through it

## Exercises

1. After `int a = 5; int *p = &a; *p = *p * 2;`, what is `a`?
2. `post` points at a post whose bytes start `03 04 00`. How many pixels does the post
   have, which rows do they go to, and how many bytes does `post += post[1] + 4` move?
3. Given `int nums[4] = {10, 20, 30, 40}; int *p = nums + 1;`, what are `*p`, `p[2]` and
   `*(p - 1)`?
4. Why does `lump_t` declare `const uint8_t *data;` rather than `uint8_t *data;`? What
   would the compiler do with `wad_lump(0)->data[0] = 0;`?
5. Write the declaration of a function pointer type `think_fn` for functions that take a
   `mobj_t *` and return nothing, in the style of `src/mobj.c` line 50.
6. In `src/spec.c` line 1072, `actions[e->kind](l, NULL, e->fast);` passes `NULL` for
   the sector. Find in the same function what is passed instead on line 1074, and explain
   in one sentence what the `l->back` sector is.
7. Write a function `void clamp_health(int *h)` that sets `*h` to 200 if it is greater
   than 200, and a `main` that tests it.
8. What does `gfx_sprite` do with its `flip` argument, and why can it not simply
   `return` the flip value as well?

## Answers

1. 10. `*p` is `a`, so `*p = *p * 2` is `a = a * 2`.
2. `post[1]` is 4, so 4 pixels, going to rows 3, 4, 5 and 6 (`post[0] + j` for j = 0..3).
   The pointer moves `4 + 4 = 8` bytes.
3. `*p` is 20. `p[2]` is `*(p + 2)`, element 3 of `nums`, which is 40. `*(p - 1)` is
   element 0, which is 10.
4. The bytes belong to the WAD buffer, which every lump shares; nothing should change
   them. With `const`, the compiler rejects the assignment with an error ("assignment of
   read-only location").
5. `typedef void (*think_fn)(mobj_t *mo);`
6. Line 1074 passes `l->back`, the sector on the back side of the line. For a door
   used from the front (trigger `'U'`), the door is the sector behind the line.
7. One solution:

   ```c
   #include <stdio.h>

   static void clamp_health(int *h) {
     if (*h > 200)
       *h = 200;
   }

   int main(void) {
     int a = 250, b = 150;
     clamp_health(&a);
     clamp_health(&b);
     printf("%d %d\n", a, b);
     return 0;
   }
   ```

   It prints `200 150`.
8. It writes the mirror flag into the caller's `bool` with `*flip = c->flip;`
   (`src/gfx.c` line 535). A C function returns only one value, and `gfx_sprite` already
   returns the lump index, so the second result travels through the pointer.

> **Next:** [Preamble 11 - Structs, Enums and Typedef](preamble-11-structs-enums-typedef.md)
