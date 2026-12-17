# Preamble 12 - Memory

> **Before you start:** [Preamble 11 - Structs, Enums and Typedef](preamble-11-structs-enums-typedef.md)
>
> **Goal:** know where every object in a C program lives, how long it lives, and how
> kDOOM asks for and gives back memory with `malloc`, `calloc`, `realloc` and `free`.

## Why this matters

kDOOM does not know how big anything is until it runs. The shareware `doom1.wad` is
4,196,020 bytes and has 1,264 lumps; a PWAD made in a map editor may add a few
lumps or thousands. One map has 400 linedefs, the next 4,000. A program can only reserve
fixed-size memory when it is compiled, so kDOOM must ask for memory while it runs, sized
to what it finds. Getting this wrong gives the worst bugs in C: a pointer that points to
memory that has been given back (a **dangling pointer**), or memory that is never given
back (a **leak**). This preamble shows the rules and the exact choices kDOOM makes,
including its one deliberate "leak": the WAD file buffers are never freed.

## Where objects live

### Storage duration

Every object in C has a **storage duration**, which fixes its **lifetime**: "the portion
of program execution during which storage is guaranteed to be reserved for it". There are
four kinds: static, thread, automatic and allocated [C11 6.2.4 paragraph 1]. kDOOM uses
static, automatic and allocated. (Thread storage is for programs with several threads of
execution; kDOOM has one.)

Outside its lifetime an object does not exist. "If an object is referred to outside of
its lifetime, the behavior is undefined. The value of a pointer becomes indeterminate
when the object it points to (or just past) reaches the end of its lifetime"
[C11 6.2.4 paragraph 2]. That sentence is the definition of a dangling pointer.

### Static storage: lives for the whole run

An object declared at file scope (outside any function), or declared with `static`
inside a function, has **static storage duration**. "Its lifetime is the entire execution
of the program and its stored value is initialized only once, prior to program startup"
[C11 6.2.4 paragraph 3]. If you give it no initializer it starts as zero (null for
pointers) [C11 6.7.9 paragraph 10].

Most of kDOOM's fixed-size state is static. Some examples and their sizes:

| Object | Declared at | Size |
|--------|-------------|------|
| `static uint8_t fb[SCREEN_W * SCREEN_H];` | `src/main.c` line 104 | 64,000 bytes |
| `static Color rgba[SCREEN_W * SCREEN_H];` | `src/main.c` line 105 | 256,000 bytes (a raylib `Color` is 4 bytes, `[raylib.h:247-252]`) |
| `mobj_t g_mobjs[MAX_MOBJS];` | `src/mobj.c` line 52 | 2,048 map objects |
| `static spritecache_t sprite_cache[4096];` | `src/gfx.c` line 98 | 4,096 cache slots |
| `static mover_t movers[MAX_MOVERS];` | `src/spec.c` line 119 | 128 movers |

Static storage is the simplest memory there is: it exists before `main` starts, it is
never freed, and its address never changes. kDOOM uses it whenever a fixed maximum is
acceptable (a 320 x 200 screen, at most 2,048 objects alive). Preamble 13 explains the
difference between a file-scope variable marked `static` (private to its file) and one
without (shared with other files); both have static storage duration.

### Automatic storage: lives until the block ends

A variable declared inside a function without `static` has **automatic storage
duration** [C11 6.2.4 paragraph 5]. It comes into existence when execution enters its
block (the `{ ... }` it is declared in) and stops existing when the block ends
[C11 6.2.4 paragraph 6]. Each call of the function gets a fresh copy. If it has no
initializer its value is indeterminate [C11 6.7.9 paragraph 10].

Compilers keep automatic variables in a region called **the stack**: each function call
pushes a block of memory for its locals, and the return pops it. The C standard does not
use the word "stack" (it only describes lifetimes), but every compiler this book uses
works this way. The stack is small: the GCC linker used in this book reserves 2 MB of
stack for a program (it writes `SizeOfStackReserve 0x200000` into every `.exe`, which you
can see with `objdump -p program.exe`), so large arrays do not belong there. That is one reason `fb` is static and not
a local in `main`.

kDOOM's automatic variables are small: counters, `char key[9]` in `wad_find`
(`src/wad.c` line 129), `char line[256]` in `load_config` (`src/main.c` line 311), the
`ticcmd_t c` built in `read_input` (`src/main.c` line 602).

The classic stack mistake is returning the address of a local:

```c
static char *bad_name(void) {
  char name[9] = "E1M1";
  return name;   // name ends here; the caller gets a dangling pointer
}
```

GCC warns about this (`function returns address of local variable`). kDOOM never does
it: when a function must produce a string, the caller passes in a buffer, as in
`wad_name(char out[9], ...)` (Preamble 9) and `next_map(char out[9])` in `src/game.c`.

### Allocated storage: lives until you free it

The third kind is **allocated storage**, managed with four functions from `<stdlib.h>`
[C11 7.22.3]. "The lifetime of an allocated object extends from the allocation until the
deallocation" [C11 7.22.3 paragraph 1]. Nothing frees it for you. Compilers and
operating systems call this region **the heap**.

Allocated storage is the only kind whose size can be chosen while the program runs.
That is why kDOOM uses it for everything that depends on the WAD or the map.

## The four functions

### malloc

```c
void *malloc(size_t size);
```

Allocates `size` bytes "whose value is indeterminate" and returns a pointer to the
first byte, or a null pointer if the space cannot be allocated [C11 7.22.3.4,
7.22.3 paragraph 1]. The pointer is "suitably aligned" for any object type
[C11 7.22.3 paragraph 1], so you can assign it to any object pointer type (a `void *`
converts automatically, Preamble 10).

The size is in bytes, so always multiply the element count by `sizeof` the element.
kDOOM's animation translation tables, `src/gfx.c` lines 268-269:

```c
  tex_xlat = malloc(sizeof(int) * (size_t)(num_textures + 1));
  flat_xlat = malloc(sizeof(int) * (size_t)wad_count());
```

The new bytes contain garbage, so the code fills them right away (lines 252-255).

### calloc

```c
void *calloc(size_t nmemb, size_t size);
```

Allocates room for an array of `nmemb` objects of `size` bytes each, and "the space is
initialized to all bits zero" [C11 7.22.3.2]. Use it when you want the memory to start
at zero. kDOOM uses `calloc` six times. The patch cache, `src/gfx.c` line 488:

```c
  patches = calloc((size_t)wad_count(), sizeof(pic_t *));
```

This is an array with one `pic_t *` per lump, all initially null, meaning "not decoded
yet". `gfx_patch` decodes a patch the first time it is asked for and stores the result
(`src/gfx.c` lines 470-475):

```c
const pic_t *gfx_patch(int lump) {
  gfx_lock();
  const pic_t *p = patch_locked(lump);
  gfx_unlock();
  return p;
}
```

A careful note: "all bits zero" is a statement about bytes. The standard warns that this
"need not be the same as the representation of floating-point zero or a null pointer
constant" [C11 7.22.3.2, footnote 296]. On every platform kDOOM targets, a null pointer
and `0.0f` are both all-zero bytes, and kDOOM relies on that here and in `pic_alloc`,
where `calloc` makes every pixel of a new picture transparent (opacity 0), `src/gfx.c`
lines 116-117:

```c
  p->px = calloc((size_t)(w * h) + 1, 1);
  p->op = calloc((size_t)(w * h) + 1, 1);
```

The other uses are a decoded patch header (`calloc(1, sizeof(pic_t))`, `src/gfx.c`
line 419), each map array (`src/map.c` line 187) and the sound table (`src/sound.c`
line 106).

### realloc

```c
void *realloc(void *ptr, size_t size);
```

Changes the size of an allocation. It "deallocates the old object pointed to by ptr and
returns a pointer to a new object that has the size specified by size", keeping the old
contents up to the smaller of the two sizes; any new bytes are indeterminate
[C11 7.22.3.5 paragraph 2]. Three details matter:

1. If `ptr` is null, `realloc` "behaves like the malloc function" [C11 7.22.3.5
   paragraph 3]. So an array can start as `NULL` and grow from nothing with the same
   call every time. kDOOM relies on this: `lumps`, `textures`, `tex_src` and `anims`
   all start as `NULL` (`src/wad.c` line 37, `src/gfx.c` lines 88, 76 and 88).
2. The new object may be at a different address [C11 7.22.3.5 paragraph 4]. After a
   `realloc`, every pointer into the *old* block is dangling.
3. If there is not enough memory, `realloc` returns null and "the old object is not
   deallocated and its value is unchanged" [C11 7.22.3.5 paragraphs 3-4].

Growing the lump directory each time a WAD is added, `src/wad.c` line 96:

```c
  lumps = realloc(lumps, sizeof(lump_t) * (size_t)(num_lumps + count));
```

For the first WAD, `lumps` is null and `num_lumps` is 0, so this is
`malloc(sizeof(lump_t) * 1264)` for `doom1.wad`. A PWAD loaded next grows it by the
PWAD's lump count, keeping the 1,264 entries already there.

Growing the texture arrays for each `TEXTURE1` or `TEXTURE2` lump, `src/gfx.c` lines
214-216:

```c
  size_t n = (size_t)(num_textures + wad_i32(d));
  textures = realloc(textures, sizeof(pic_t) * n);
  tex_src = realloc(tex_src, sizeof(texsrc_t) * n);
```

`wad_i32(d)` is the number of textures defined in that lump (the first 4 bytes of a
`TEXTUREx` lump). And growing the animation list by one entry at a time, `src/gfx.c`
lines 272-273:

```c
  anims = realloc(anims, sizeof(anim_t) * (size_t)(num_anims + 1));
  anims[num_anims++] = (anim_t){a, b, flat, speed > 0 ? speed : 8};
```

The pattern `p = realloc(p, ...)` has a known weakness, given detail 3: if `realloc`
fails, it returns null, the assignment overwrites `p`, and the old block is lost (still
allocated, but no pointer to it remains). The original Doom checked the result and
stopped with an error [DOOM w_wad.c:207-210]. kDOOM does not check: these arrays are a
few hundred kilobytes at most, and if a desktop computer cannot provide that, kDOOM
cannot run anyway. The same choice applies to its `malloc` and `calloc` calls, except
`read_file`, which checks (below). This is a judgement for a small game, not a pattern
for code that must survive running out of memory.

Detail 2 has a consequence you must remember: never keep a pointer into an array that
may still grow. kDOOM respects this. `textures` grows only during `gfx_init`, and pointers
to textures (`const pic_t *` from `gfx_tex`) are only handed out afterwards, while the
game runs.

### free

```c
void free(void *ptr);
```

Gives allocated memory back. "If ptr is a null pointer, no action occurs." Passing any
other pointer that did not come from `malloc`, `calloc` or `realloc`, or freeing the same
block twice, is undefined behavior [C11 7.22.3.3].

After `free(p)`, `p` still holds the old address, but that address is dangling
[C11 6.2.4 paragraph 2]. Reading or writing through it is undefined.

### Zero-size requests

If you ask for 0 bytes, the result is implementation-defined: either a null pointer, or a
pointer that must not be used to access anything [C11 7.22.3 paragraph 1]. Either way it
is useless and, if null, looks like a failure. kDOOM avoids the question by always
asking for at least one element: `malloc((size_t)*size + 1)` in `read_file`,
`calloc((size_t)(w * h) + 1, 1)` in `pic_alloc`, `num_textures + 1` in the translation
and switch tables, and `calloc((size_t)*count + 1, elem)` in the map loader, whose
comment says it returns a "zeroed heap array (at least one element)" (`src/map.c`
line 181). A map lump with no records still gets a valid, zeroed array.

## kDOOM's memory plan

### The WAD file stays in memory, and lumps point into it

`read_file` reads a whole WAD into one allocation, `src/wad.c` lines 56-72:

```c
/**
 * @brief Read a whole file into a heap buffer
 *
 * @param path file system path
 * @param size receives the file size in bytes
 * @return heap buffer (never freed, lumps point into it) or NULL on failure
 */
static uint8_t *read_file(const char *path, long *size) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  *size = file_size(f);
  uint8_t *buf = malloc((size_t)*size + 1);
  if (buf && fread(buf, 1, (size_t)*size, f) != (size_t)*size)
    buf = (free(buf), NULL);
  return fclose(f), buf;
}
```

Here the result is checked, because a missing or unreadable WAD is a normal situation the
player must be told about:

- `malloc` returned null: `buf` is null, the `if` is skipped (the `&&` stops at
  `buf`), and null is returned.
- `fread` read fewer bytes than the file size: the block is freed and `buf` set to null
  in one expression, `buf = (free(buf), NULL);`. The comma operator evaluates
  `free(buf)` first, then gives the value `NULL` [C11 6.5.17].
- In every case the file is closed before returning, again with a comma:
  `return fclose(f), buf;` closes the file and returns `buf`.

Preamble 14 explains `fopen`, `fread` and `fclose`. The important part here is the
`@return` comment: **never freed, lumps point into it**. `set_lump` sets each lump's data
pointer to an address inside this buffer, `l->data = buf + wad_i32(e);`
(`src/wad.c` line 82). The palette, every texture definition, every patch, every flat,
every sound and every map lump is read straight from there for the rest of the game.

```
WAD buffer (one malloc, 4,196,020 bytes for doom1.wad)
+--------+-----------------+---------------+-- ... --+------------------+
| header | PLAYPAL bytes   | COLORMAP bytes|         | directory        |
+--------+-----------------+---------------+-- ... --+------------------+
 buf      buf + 12           buf + 10764
          ^                  ^
lumps[0].data           lumps[1].data
```

(`PLAYPAL` is at offset 12 and is 10,752 bytes long, `0x2a00`, so `COLORMAP` starts at
offset 12 + 10,752 = 10,764, `0x2a0c`; those are the values in the directory bytes shown
in Preamble 9.)

If kDOOM freed the buffer, every `lump_t.data` would dangle. Also `g_playpal` and
`g_colormap` (`src/gfx.c` line 487), every `texsrc_t.def` and `.pnames`
(`src/gfx.c` line 221) and every flat returned by `gfx_flat` point into it. The buffer
must live as long as the game, so the simplest correct choice is never to free it.

### Why not freeing is not a leak

A **memory leak** is memory that is no longer needed but is never freed, typically
because the last pointer to it was lost. It matters when it repeats: a function that
leaks 1 KB on every game tic leaks 35 KB per second, because kDOOM runs 35 tics per
second (`TICRATE`, `src/game.h` line 41).

kDOOM's WAD buffers are different:

- They are allocated once per WAD at startup (`wad_add` is called only from `load_iwad`
  and `load_pwads` in `src/main.c`).
- They are needed until the program ends.
- When a Windows, Linux or macOS program exits, the operating system takes back all of
  its memory. (This is an operating system guarantee, not a rule of the C language.)

So `free` at exit would only spend time giving back memory that is about to be reclaimed
anyway. The same reasoning covers the texture, patch, animation and sound tables built
by `gfx_init` and `sound_init`. The original Doom took a similar approach: it allocated
one large block at startup (6 MB by default) and managed all its data inside it, never
returning it [DOOM i_system.c:51, 76-80; z_zone.c:98].

### What kDOOM does free: the map

Map data is different, because it is replaced every time a new map starts. If the old
arrays were not freed, each level change would leak them. `map_load` frees the previous
map before loading the next, `src/map.c` lines 260-268:

```c
bool map_load(const char *name) {
  int m = wad_find(name);
  if (m < 0 || !wad_map_lump(m, "SSECTORS") || !wad_map_lump(m, "NODES"))
    return false;
  free_map();
  load_geometry(m);
  load_bsp(m);
  return g_map.num_subs > 0;
}
```

and `free_map` (`src/map.c` lines 196-205) calls `free` on each of the eight arrays.
On the very first map these pointers are all null (`g_map` is a static object,
initialized to zero), and `free(NULL)` does nothing, so no special case is needed.

Freeing creates the dangling pointer risk: map objects hold `sector_t *sector`, and the
player holds `mobj_t *mo`. So right after loading a new map, `load_map` in
`src/game.c` lines 85-86 clears them before anything can use the old addresses:

```c
  wad_name(g_mapname, name), g_tic = 0, exiting = false, g_player.mo = NULL;
  mobj_clear();
```

Two per-map tables are reused rather than freed: `heads` in the renderer
(`src/render.c` line 2335) and `minlight` in `spec_load` (`src/spec.c` line 1311) are
resized with `realloc` to the new map's subsector and sector counts.

### A picture of all three kinds

| Kind | kDOOM example | Created | Destroyed |
|------|---------------|---------|-----------|
| Static | `fb`, `g_mobjs`, `g_map` (the struct itself) | before `main` | at exit |
| Automatic | `char key[9]` in `wad_find` | each call | when the call returns |
| Allocated, kept | WAD buffers, `lumps`, `textures`, `patches` | at startup | never (reclaimed at exit) |
| Allocated, replaced | `g_map.verts`, `g_map.lines`, ... | each map load | at the next map load |

## Try it

Work in your practice folder, not in the kDOOM folder.

### 1. Static, automatic and allocated

`where.c`:

```c
#include <stdio.h>
#include <stdlib.h>

static int counter;
static int table[4] = {1, 2, 3, 4};

static int bump(void) {
  static int calls = 0;
  int local = 10;
  ++calls;
  ++local;
  return calls * 100 + local;
}

int main(void) {
  int on_stack = 5;
  int *on_heap = malloc(sizeof(int));
  if (!on_heap)
    return 1;
  *on_heap = 7;
  printf("counter starts at %d, table[3] = %d\n", counter, table[3]);
  printf("bump() = %d\n", bump());
  printf("bump() = %d\n", bump());
  printf("bump() = %d\n", bump());
  printf("stack %d, heap %d\n", on_stack, *on_heap);
  free(on_heap);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic where.c -o where.exe
./where.exe
```

Expected output:

```
counter starts at 0, table[3] = 4
bump() = 111
bump() = 211
bump() = 311
stack 5, heap 7
```

`counter` had no initializer and is 0 because it is static. `calls` keeps its value
between calls (static storage); `local` starts again at 10 on every call (automatic
storage).

### 2. Growing an array with realloc

This is kDOOM's `add_anim` with plain numbers instead of texture lookups.

`grow.c`:

```c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  int first, last;
  bool flat;
  int speed;
} anim_t;

static anim_t *anims = NULL;
static int num_anims = 0;

static void add_anim(int a, int b, bool flat, int speed) {
  if (a < 0 || b <= a)
    return;
  anims = realloc(anims, sizeof(anim_t) * (size_t)(num_anims + 1));
  anims[num_anims++] = (anim_t){a, b, flat, speed > 0 ? speed : 8};
}

int main(void) {
  add_anim(10, 13, true, 0);
  add_anim(7, 3, false, 8);
  add_anim(40, 42, false, 4);
  printf("num_anims = %d, bytes = %zu\n", num_anims,
         sizeof(anim_t) * (size_t)num_anims);
  for (int i = 0; i < num_anims; ++i)
    printf("%d: %d..%d flat %d speed %d\n", i, anims[i].first, anims[i].last,
           anims[i].flat, anims[i].speed);
  int *a = malloc(4 * sizeof(int));
  int *z = calloc(4, sizeof(int));
  if (!a || !z)
    return 1;
  printf("calloc gives zeros: %d %d %d %d\n", z[0], z[1], z[2], z[3]);
  free(a);
  free(z);
  free(anims);
  free(NULL);
  printf("free(NULL) did nothing\n");
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic grow.c -o grow.exe
./grow.exe
```

Expected output:

```
num_anims = 2, bytes = 32
0: 10..13 flat 1 speed 8
1: 40..42 flat 0 speed 4
calloc gives zeros: 0 0 0 0
free(NULL) did nothing
```

The second call was rejected (`b <= a`), so only two animations were added. The first
`realloc` was called with `anims == NULL`. Speed 0 became 8. The program never prints
`a[0]`: `malloc` memory is indeterminate, and reading it would print garbage.

### 3. Read a whole WAD into memory

This program uses kDOOM's `file_size` and `read_file` unchanged, plus `wad_i32`. Copy
`doom1.wad` from the kDOOM `wad` folder into your practice folder, or pass its path as
an argument.

`slurp.c`:

```c
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static long file_size(FILE *f) {
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  return size;
}

static uint8_t *read_file(const char *path, long *size) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  *size = file_size(f);
  uint8_t *buf = malloc((size_t)*size + 1);
  if (buf && fread(buf, 1, (size_t)*size, f) != (size_t)*size)
    buf = (free(buf), NULL);
  return fclose(f), buf;
}

static int32_t wad_i32(const uint8_t *p) {
  return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                   ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

int main(int argc, char **argv) {
  long size = 0;
  uint8_t *buf = read_file(argc > 1 ? argv[1] : "doom1.wad", &size);
  if (!buf) {
    printf("cannot read the file\n");
    return 1;
  }
  int32_t count = wad_i32(buf + 4), dir = wad_i32(buf + 8);
  printf("%ld bytes, %c%c%c%c, %d lumps, directory at %d\n", size, buf[0],
         buf[1], buf[2], buf[3], count, dir);
  const uint8_t *entry = buf + dir;
  const char *name = (const char *)entry + 8;
  printf("first lump %.8s lives at buf + %d\n", name, wad_i32(entry));
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic slurp.c -o slurp.exe
./slurp.exe doom1.wad
./slurp.exe nothere.wad
```

Expected output:

```
4196020 bytes, IWAD, 1264 lumps, directory at 4175796
first lump PLAYPAL lives at buf + 12
cannot read the file
```

Like kDOOM, the program never frees `buf`. `name` and `entry` point into it, and it is
needed until the end. (`argc` and `argv` hold the command-line arguments; Chapter 34
covers them.)

## Checkpoint

You can now:

- name C's storage durations and say which kDOOM object has which
- explain why big fixed arrays such as the framebuffer are static, not local
- use `malloc`, `calloc`, `realloc` and `free`, and say what each guarantees
- grow an array from `NULL` with `realloc`, and explain why old pointers into it dangle
- explain why kDOOM keeps each WAD in one buffer that is never freed, and why that is not
  a leak
- explain how `map_load` and `load_map` avoid both leaks and dangling pointers when the
  map changes

## Exercises

1. For each, give the storage duration: (a) `num_lumps` in `src/wad.c` line 39; (b) `i`
   in `for (int i = 0; ...)` in `wad_find`; (c) the bytes `read_file` returns; (d) the
   unnamed `anim_t` made by `(anim_t){...}` inside `add_anim`.
2. `malloc(10 * sizeof(int))` and `calloc(10, sizeof(int))` both give room for 10
   `int`s. What is the difference?
3. Write a `realloc` line that grows `int *ids` from `n` to `n + 5` elements.
4. After `lumps = realloc(lumps, ...)` in `add_lumps`, a pointer `const lump_t *l`
   obtained earlier from `wad_lump(3)` may be invalid. Why? Is a pointer obtained
   earlier from `wad_lump(3)->data` still valid? Why?
5. What is wrong with this function, and how does kDOOM's style avoid it?

   ```c
   const char *map_name(int e, int m) {
     char out[9];
     snprintf(out, 9, "E%dM%d", e, m);
     return out;
   }
   ```

6. Why can `free_map` call `free(g_map.verts)` on the first map, before any map was ever
   loaded?
7. kDOOM's `pic_alloc` allocates `w * h + 1` bytes, not `w * h`. What would `calloc(0, 1)`
   return for a 0 x 0 picture, and why does the `+ 1` avoid the question?
8. A function is called once per frame and does `int *tmp = malloc(1024);` but never
   frees it. How much memory has leaked after one minute at 60 frames per second?

## Answers

1. (a) static (file scope); (b) automatic; (c) allocated; (d) automatic: a compound
   literal inside a function lives until the end of its enclosing block
   [C11 6.5.2.5 paragraph 5]. It is copied into `anims` before that happens.
2. `calloc` sets every byte to zero; `malloc` leaves the bytes indeterminate.
3. `ids = realloc(ids, sizeof(int) * (size_t)(n + 5));`
4. `realloc` may move the array to a new address and frees the old one, so `l` (which
   pointed into the old array) is dangling [C11 7.22.3.5, 6.2.4 paragraph 2]. The `data`
   pointer is still valid: it points into the WAD buffer, which `realloc` of `lumps`
   does not touch and which is never freed.
5. `out` is automatic; its lifetime ends when the function returns, so the caller gets a
   dangling pointer. kDOOM's functions take the output buffer as a parameter instead,
   for example `wad_name(char out[9], ...)`.
6. `g_map` has static storage and no initializer, so all its pointers start as null
   [C11 6.7.9 paragraph 10], and `free(NULL)` does nothing [C11 7.22.3.3].
7. It is implementation-defined: either a null pointer, or a pointer that must not be
   used [C11 7.22.3 paragraph 1]. A null result would look like an allocation failure.
   With `+ 1` the request is never 0, so every picture gets a real, usable block.
8. 60 * 60 = 3,600 calls, each losing 1,024 bytes: 3,686,400 bytes, about 3.5 MB per
   minute.

> **Next:** [Preamble 13 - Many Files](preamble-13-many-files.md)
