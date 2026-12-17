# Preamble 14 - The Standard Library

> **Before you start:** [Preamble 13 - Many Files](preamble-13-many-files.md)
>
> **Goal:** know every C standard library function kDOOM calls: its header, its exact
> signature, what the C11 standard says it does, and the kDOOM line that uses it.

## Why this matters

Apart from raylib, every function kDOOM calls that it did not write itself comes from
the **C standard library**: the set of headers and functions that every C11
implementation must provide [C11 7.1.2]. Opening a file, comparing names, allocating
memory, computing a sine: all of it is standard. kDOOM uses exactly 35 standard library
functions. This preamble lists all of them, grouped by header, so that when a build
chapter says `fgets` or `atan2f`, you already know precisely what it does and what it
does not do.

The list was made by searching `src/` for every function call and keeping the standard
ones. Some functions a C course usually teaches (`printf`, `strlen`, `sqrtf`, `srand`)
are not used by kDOOM; they are mentioned where they help, and marked as such.

## How the library is organized

### Headers

Each group of functions is declared in a **standard header** [C11 7.1.2]. You
`#include` the header to get the prototypes (Preamble 13); the code itself is linked in
from the C runtime library. kDOOM includes seven standard headers:

| Header | Section | kDOOM uses it for |
|--------|---------|-------------------|
| `<stdio.h>` | [C11 7.21] | files, formatted text |
| `<stdlib.h>` | [C11 7.22] | memory, `atoi`, `rand`, `qsort` |
| `<string.h>` | [C11 7.24] | comparing and copying bytes and strings |
| `<ctype.h>` | [C11 7.4] | upper and lower case |
| `<math.h>` | [C11 7.12] | floating-point maths |
| `<stdint.h>` | [C11 7.20] | `uint8_t`, `int16_t`, `int32_t`, `uint32_t` (Preamble 5) |
| `<stdbool.h>` | [C11 7.18] | `bool`, `true`, `false` (Preamble 5) |
| `<stddef.h>` | [C11 7.19] | `NULL`, `size_t` (`src/info.c` line 31) |

The last three declare types and macros, not functions.

### The float versions of the maths functions

Every function in `<math.h>` comes in three versions: `double`, `float` with an `f`
suffix, and `long double` with an `l` suffix [C11 7.12, for example 7.12.4.6]. kDOOM
does all its maths in `float`, so it always calls the `f` versions: `sinf`, not `sin`.
That avoids converting every value to `double` and back.

### Linking the library

On Windows with this book's GCC, the standard functions are in the C runtime that GCC
links automatically; nothing has to be added to the command line. On Linux the maths
functions live in a separate library, `libm`, so the kDOOM Makefile adds `-lm` in its
non-Windows branch (`LDFLAGS := -lraylib -lm`, Makefile line 45; Preamble 15).

### Undefined behavior is your responsibility

The library trusts its arguments. Passing a pointer to too small a buffer, a string with
no terminator, or a `char` with a negative value to `toupper`, is undefined behavior,
and the function will not tell you. Each entry below says what the function requires.

## <stdio.h>: files and formatted text

`<stdio.h>` declares the type `FILE` (an object that records the state of an open file,
called a **stream**), the macros `SEEK_SET`, `SEEK_CUR` and `SEEK_END`, and the stream
`stderr` [C11 7.21.1]. A program starts with three streams open: standard input,
standard output (`stdout`, where `printf` writes) and standard error (`stderr`, "for
writing diagnostic output") [C11 7.21.3 paragraph 7].

A file can be opened as a **text** stream or a **binary** stream. On Windows a text
stream translates line endings (`\r\n` in the file becomes `\n` in the program); a binary
stream gives the bytes unchanged [C11 7.21.2]. WADs are binary; `kdoom.cfg` is text.

### fopen

```c
FILE *fopen(const char * restrict filename, const char * restrict mode);
```

[C11 7.21.5.3] Opens the file named `filename` and returns a stream, or a null pointer
on failure. The `mode` string selects how: `"r"` opens a text file for reading, `"rb"` a
binary file for reading, `"w"` creates or empties a text file for writing. Opening for
reading "fails if the file does not exist or cannot be read" [C11 7.21.5.3 paragraph 4].
(`restrict` is a promise that the two pointers do not point to the same memory
[C11 6.7.3.1]; for a caller it changes nothing.)

kDOOM:

- `FILE *f = fopen(path, "rb");` - open a WAD in binary mode (`src/wad.c` line 64).
- `FILE *f = fopen(CONFIG_FILE, "r");` - open `kdoom.cfg` in the current folder
  (`src/main.c` line 302), and `return f ? f : fopen(path, "r");` - otherwise try next to
  the program (`src/main.c` line 304).

### fclose

```c
int fclose(FILE *stream);
```

[C11 7.21.5.1] Flushes and closes the stream. Returns 0 on success or `EOF` on error.
After `fclose`, the `FILE *` must not be used again.

kDOOM: `return fclose(f), buf;` (`src/wad.c` line 71) and `fclose(f);`
(`src/main.c` line 317).

### fseek and ftell

```c
int fseek(FILE *stream, long int offset, int whence);
long int ftell(FILE *stream);
```

[C11 7.21.9.2, 7.21.9.4] `fseek` moves the stream's **file position** (where the next
read happens). For a binary stream the new position is `offset` bytes from the start
(`SEEK_SET`), from the current position (`SEEK_CUR`) or from the end (`SEEK_END`).
`ftell` returns the current position; "for a binary stream, the value is the number of
characters from the beginning of the file". It returns `-1L` on failure.

kDOOM measures a file with them, `src/wad.c` lines 49-54:

```c
static long file_size(FILE *f) {
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  return size;
}
```

Seek to the end, read the position (which is the size in bytes), seek back to the
start. One honest caveat: the standard says "a binary stream need not meaningfully
support fseek calls with a whence value of SEEK_END" [C11 7.21.9.2 paragraph 3]. On
Windows, Linux and macOS it does, and this idiom is used everywhere; but it is a
platform fact, not a C guarantee. If anything goes wrong, `fread` in `read_file` will
read fewer bytes than expected, and `read_file` reports failure.

### fread

```c
size_t fread(void * restrict ptr, size_t size, size_t nmemb, FILE * restrict stream);
```

[C11 7.21.8.1] Reads up to `nmemb` elements of `size` bytes each into the array at
`ptr`, and returns "the number of elements successfully read, which may be less than
nmemb if a read error or end-of-file is encountered".

kDOOM reads the whole WAD in one call and checks the count, `src/wad.c` line 69:

```c
  if (buf && fread(buf, 1, (size_t)*size, f) != (size_t)*size)
```

With `size` 1, the return value is the number of bytes read.

### fgets

```c
char *fgets(char * restrict s, int n, FILE * restrict stream);
```

[C11 7.21.7.2] Reads one line: "at most one less than the number of characters
specified by n" into `s`, stopping after a newline (which is kept) or at end of file,
and always writes a terminating zero. Returns `s`, or a null pointer at end of file
when nothing was read (or on a read error).

kDOOM reads `kdoom.cfg` line by line, `src/main.c` lines 315-316:

```c
  while (fgets(line, sizeof(line), f))
    config_line(line);
```

`line` is `char line[256]` (line 230), so each call reads at most 255 characters. The
loop ends when `fgets` returns null.

### fprintf and printf

```c
int fprintf(FILE * restrict stream, const char * restrict format, ...);
int printf(const char * restrict format, ...);
```

[C11 7.21.6.1, 7.21.6.3] Write text to a stream under the control of a **format
string**. Ordinary characters are copied; each **conversion specification**, starting
with `%`, takes the next argument and prints it [C11 7.21.6.1 paragraph 3]. The ones
this book uses:

| Conversion | Argument | Prints |
|------------|----------|--------|
| `%d` | `int` | decimal: `-42` |
| `%02d` | `int` | at least 2 digits, padded with `0`: `07` |
| `%s` | `char *` string | the characters up to the zero |
| `%.8s` | `char *` | at most 8 characters |
| `%c` | `int` (a character) | one character |
| `%f`, `%g` | `double` (a `float` is converted) | `3.141593`, `3.14159` |
| `%x`, `%02X` | `unsigned int` | hexadecimal: `a0`, `A0` |
| `%zu` | `size_t` | decimal |
| `%td` | `ptrdiff_t` | decimal |
| `%p` | `void *` | an address |
| `%%` | none | `%` |

`...` in the prototype means "any number of further arguments". The format must match
them: "If there are insufficient arguments for the format, the behavior is undefined"
[C11 7.21.6.1 paragraph 2]. GCC's `-Wall` checks literal format strings against their
arguments.

`printf(...)` is exactly `fprintf(stdout, ...)` [C11 7.21.6.3]. kDOOM never calls
`printf` (it is a windowed game). It calls `fprintf` twice, always on `stderr`:

- `fprintf(stderr, "kdoom: %s\n", msg);` in `fail` (`src/main.c` line 128), which reports
  startup errors such as a missing IWAD.
- `fprintf(stderr, "kdoom: cannot load %s\n", argv[i + 1]);` (`src/main.c` line 161)
  for a PWAD that cannot be read.

Errors go to `stderr` so they still appear in the terminal when normal output is
redirected to a file.

### snprintf

```c
int snprintf(char * restrict s, size_t n, const char * restrict format, ...);
```

[C11 7.21.6.5] Like `fprintf`, but writes into the array `s`, and never more than `n`
bytes: "output characters beyond the n-1st are discarded ... and a null character is
written at the end". So the result is always a terminated string that fits. It returns
the number of characters that *would* have been written with enough room, so a return
value of `n` or more means the text was cut.

`snprintf` is kDOOM's tool for building names, always with the buffer size as `n`. It
appears 13 times. Some of them:

- `snprintf(out, 9, "E%dM%d", (e + (!secret && m == 8)) % 10, nm % 10);` builds the
  next episode map name (`src/game.c` line 102).
- `snprintf(out, 9, "MAP%02d", m % 100);` builds a Doom II map name: map 7 becomes
  `MAP07` (`src/game.c` line 113).
- `snprintf(out, 9, "%s", a);` copies a user-supplied map name, cutting it to 8
  characters (`src/main.c` line 174). This is kDOOM's safe string copy.
- `snprintf(lump, sizeof(lump), "DS%s", name);` builds a sound lump name such as
  `DSPISTOL` (`src/sound.c` line 83).
- `snprintf(path, sizeof(path), "%s%s", GetApplicationDirectory(), CONFIG_FILE);` joins
  the program's folder and `kdoom.cfg` (`src/main.c` line 303).

The `% 10` and `% 100` keep each number to the digits that fit, so the name is never
longer than 8 characters.

### sscanf

```c
int sscanf(const char * restrict s, const char * restrict format, ...);
```

[C11 7.21.6.7] Reads values *from* a string according to a format, storing them through
pointer arguments. Returns "the number of input items assigned", or `EOF` if the input
ends before the first conversion. Always compare the return value with the number of
items you expect.

kDOOM uses it twice:

- `if (sscanf(g_mapname, "E%dM%d", &e, &m) == 2)` (`src/game.c` line 123): if the map
  name is like `E1M3`, `e` becomes 1 and `m` becomes 3 and the call returns 2. For
  `MAP07`, the first character `M` does not match `E`, nothing is assigned, and the call
  returns 0, so kDOOM treats it as a Doom II map.
- `if (sscanf(line, " %15[a-z] = %d", key, &v) == 2)` (`src/main.c` line 288) parses
  one `kdoom.cfg` line. Piece by piece [C11 7.21.6.2]:
  - The leading space skips any amount of white space (including none).
  - `%15[a-z]` reads a run of characters from the **scanset** `a-z` into `key`, at most
    15 of them (`key` is `char key[16]`, line 206), and adds a terminating zero. A `-`
    in a scanset that is not first or last has an implementation-defined meaning
    [C11 7.21.6.2 paragraph 12]; GCC's runtime reads it as a range, so `[a-z]` means
    the lower-case letters.
  - ` = ` skips white space, requires an `=`, and skips white space again.
  - `%d` reads a decimal integer into `v`.

  A comment line such as `# window size` fails at the first character, returns 0, and is
  ignored. "Try it" runs this exact function.

## <stdlib.h>: memory, numbers, sorting

### malloc, calloc, realloc, free

```c
void *malloc(size_t size);
void *calloc(size_t nmemb, size_t size);
void *realloc(void *ptr, size_t size);
void free(void *ptr);
```

[C11 7.22.3.4, 7.22.3.2, 7.22.3.5, 7.22.3.3] Preamble 12 covers these in full. Every
use in kDOOM:

| Call | Line |
|------|------|
| `malloc` | `src/wad.c` 68 (WAD buffer); `src/gfx.c` 250, 251 (animation tables), 360 (switch pairs) |
| `calloc` | `src/gfx.c` 116, 117 (picture pixels), 419 (patch header), 456 (patch cache); `src/map.c` 187 (map arrays); `src/sound.c` 106 (sound table) |
| `realloc` | `src/wad.c` 96 (lumps); `src/gfx.c` 215, 216 (textures), 272 (animations); `src/render.c` 705 (object lists); `src/spec.c` 1311 (light table) |
| `free` | `src/wad.c` 70 (failed read); `src/map.c` 197-204 (previous map) |

### atoi

```c
int atoi(const char *nptr);
```

[C11 7.22.1.2] Converts the start of a string to an `int`. It is equivalent to
`(int)strtol(nptr, (char **)NULL, 10)` "except for the behavior on error": leading white
space is skipped, an optional sign and decimal digits are read, and reading stops at the
first non-digit. If there are no digits the result is 0. If the number does not fit in
an `int`, `atoi` gives undefined behavior (where `strtol` would report an error).

kDOOM:

- `return atoi(argv[i + 1]);` reads the number after `-skill` (`src/main.c` line 207).
- `snprintf(out, 9, "MAP%02d", atoi(a) % 100);` reads the map number after `-warp`
  (`src/main.c` line 178; also line 150).
- `int m = atoi(g_mapname + 3);` reads the number in `MAP07`: `g_mapname + 3` points at
  `"07"`, and `atoi` gives 7 (`src/game.c` line 175; also line 126).

### rand

```c
int rand(void);
```

[C11 7.22.2.1] Returns a pseudo-random integer from 0 to `RAND_MAX`, which is at least
32767. The standard adds that "there are no guarantees as to the quality of the random
sequence produced" (footnote 295). If `srand` is never called, the sequence is the same
on every run, as if `srand(1)` had been called [C11 7.22.2.2].

kDOOM never calls `srand`, so its random numbers repeat from run to run, just like the
original Doom, which used a fixed table of random bytes. It almost always uses
`rand() % 256`, a number from 0 to 255, the same range as Doom's random byte. For
example:

- `return damage * (1 + rand() % (dice > 0 ? dice : 1));` rolls damage
  (`src/mobj.c` line 67).
- `return (float)(rand() % 256 - rand() % 256) / 256.0f * max;` makes a random spread
  that is more often near 0 than near the edges (`src/mobj.c` line 77,
  `src/player.c` line 326).
- `if (rand() % 256 >= t->info->pain)` decides whether a monster flinches
  (`src/mobj.c` line 254).

`rand()` appears 15 times in kDOOM.

### qsort

```c
void qsort(void *base, size_t nmemb, size_t size,
           int (*compar)(const void *, const void *));
```

[C11 7.22.5.2] Sorts an array of `nmemb` elements of `size` bytes, using the comparison
function `compar` (a function pointer, Preamble 10), which must return a negative value,
zero or a positive value as its first argument is less than, equal to, or greater than
its second. The order of equal elements is unspecified.

kDOOM sorts the sprites and masked walls of a frame from far to near, so nearer ones are
drawn over farther ones: `qsort(vis, (size_t)num_vis, sizeof(vis_t), vis_cmp);`
(`src/render.c` line 2323). `vis_cmp` (lines 668-671) returns
`(da < db) - (da > db)`: -1 when `a` is farther, 1 when nearer, 0 when equal. Comparing
this way, rather than returning `db - da`, avoids converting a small float difference
to an `int` 0.

## <string.h>: bytes and strings

Preamble 9 explains these with examples. The signatures and every kDOOM use:

### memset

```c
void *memset(void *s, int c, size_t n);
```

[C11 7.24.6.1] Stores the value `c`, converted to `unsigned char`, into each of the
first `n` bytes at `s`. Returns `s`.

kDOOM uses it to clear whole objects and arrays:

- `memset(tex, 0, sizeof(*tex));` clears a texture record (`src/gfx.c` line 179; also
  line 201).
- `memset(fb, 0, SCREEN_W * VIEW_H);` clears the 3D view to palette index 0 before a
  frame (`src/render.c` line 2391; also `src/automap.c` line 152).
- `memset(&g_player, 0, sizeof(g_player));` resets the player (`src/player.c` line 670;
  also `src/mobj.c` line 795 and `src/spec.c` lines 1309-1310).
- `memset(heads, 0xFF, sizeof(int) * (size_t)(g_map.num_subs + 1));`
  (`src/render.c` line 2336) fills an `int` array with bytes `0xFF`. Every `int` then has
  all 32 bits set, which in two's complement is -1 (Preamble 2), kDOOM's "empty list"
  marker. This works only because every byte of -1 is the same.

### memcpy

```c
void *memcpy(void * restrict s1, const void * restrict s2, size_t n);
```

[C11 7.24.2.1] Copies `n` bytes from `s2` to `s1`; the areas must not overlap. Returns
`s1`.

kDOOM: copying a texture name (`src/gfx.c` line 355), a sprite cache key
(`src/gfx.c` line 533), the starting ammo limits (`src/player.c` line 673) and the
clipping arrays of a sprite (`src/render.c` lines 1831-1832).

### memcmp

```c
int memcmp(const void *s1, const void *s2, size_t n);
```

[C11 7.24.4.1] Compares the first `n` bytes and returns a negative value, 0 or a positive
value. Zero means equal.

kDOOM: the WAD signature (`src/wad.c` line 120), lump names (`src/wad.c` lines 132 and
141), texture names (`src/gfx.c` line 501), sprite names and cache keys (`src/gfx.c`
lines 392 and 493).

### strcmp and strncmp

```c
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t n);
```

[C11 7.24.4.2, 7.24.4.4] Compare two strings, or at most `n` characters of them.
Return negative, zero or positive. Both arguments must be terminated strings (for
`strncmp`, terminated or at least `n` long).

kDOOM uses `strcmp` 14 times: lump names (`src/gfx.c` lines 250, 241, 242, 299, 366;
`src/wad.c` line 148), command-line options (`src/main.c` lines 141, 132, 165, 180, 195),
config keys (`src/main.c` line 291), the sky flat (`src/map.c` line 77) and boss map
names (`src/spec.c` line 1352). It uses `strncmp` once, for the `SW1` prefix
(`src/gfx.c` line 353).

### strlen (not used by kDOOM)

```c
size_t strlen(const char *s);
```

[C11 7.24.6.3] Returns the number of characters before the terminating zero.

## <ctype.h>: characters

All `<ctype.h>` functions take an `int` "the value of which shall be representable as an
unsigned char or shall equal the value of the macro EOF. If the argument has any other
value, the behavior is undefined" [C11 7.4 paragraph 1]. A `char` holding a byte above
127 is negative with GCC on Windows, so kDOOM always casts to `unsigned char` first:
`toupper((unsigned char)c)`.

### toupper

```c
int toupper(int c);
```

[C11 7.4.2.2] Returns the upper-case version of a lower-case letter; any other argument
is returned unchanged.

kDOOM:

- `out[i] = (char)toupper((unsigned char)in[i]);` in `wad_name` (`src/wad.c` line 105).
- `(char)toupper((unsigned char)frame)` in `gfx_sprite`, so frame `'a'` and `'A'` find
  the same sprite (`src/gfx.c` line 529).
- `mo->letter = (char)toupper((unsigned char)s[mo->frame]);` (`src/mobj.c` line 559).

### islower

```c
int islower(int c);
```

[C11 7.4.1.7] Returns non-zero (true) if `c` is a lower-case letter; "in the "C" locale,
islower returns true only for the lowercase letters".

kDOOM's thing table writes animation frames as letters, and a lower-case letter means
"full bright" (and, in an attack sequence, "fire on this frame") (`src/info.h` lines
57-64). So:

- `mo->bright = islower((unsigned char)s[mo->frame]);` (`src/mobj.c` line 560).
- `fire_frame` tests it in a loop (`src/mobj.c` lines 547-548).
- `p->flash = islower((unsigned char)c) && has_ammo(p, p->weapon);` for weapon frames:
  a lower-case frame shows the muzzle flash, if the weapon has ammo (`src/player.c`
  line 445).

## <math.h>: floating-point maths

All angles are in **radians** (a full turn is 2 * pi, about 6.2832; Preamble 21). kDOOM
uses 12 functions.

### floorf, ceilf, roundf

```c
float floorf(float x);
float ceilf(float x);
float roundf(float x);
```

[C11 7.12.9.2, 7.12.9.1, 7.12.9.6] `floorf` gives "the largest integer value not greater
than x", `ceilf` "the smallest integer value not less than x", and `roundf` the nearest
integer, "rounding halfway cases away from zero". The result is still a `float`. Note the
negative cases: `floorf(-2.5f)` is -3, `ceilf(-2.5f)` is -2, and a plain cast `(int)-2.5f`
is -2 (conversion to an integer type discards the fraction, cutting toward zero
[C11 6.3.1.4]).

kDOOM:

- `floorf` turns a texture coordinate into a texel row, where the cut must go down even
  for negative values: `(int)floorf(v)` (`src/render.c` line 1683; 8 calls in all, in
  `src/render.c`).
- `ceilf` finds the first screen row or column a wall covers:
  `(int)ceilf(sx - 0.5f)` (`src/render.c` lines 305, 162, 172).
- `roundf` snaps a monster's walking direction to the nearest of 8 directions:
  `mo->movedir = roundf(a / (M_PI / 4)) * (M_PI / 4);` (`src/mobj.c` line 672).

### fabsf, fminf, fmaxf

```c
float fabsf(float x);
float fminf(float x, float y);
float fmaxf(float x, float y);
```

[C11 7.12.7.2, 7.12.12.3, 7.12.12.2] Absolute value, minimum and maximum. kDOOM calls
them often (16, 19 and 13 times):

- `fabsf(o->x - x) >= r` tests whether two objects are farther apart than a radius on one
  axis (`src/mobj.c` line 161).
- `map_scale = fminf(fmaxf(map_scale, 0.03f), 1.5f);` clamps the automap zoom between
  0.03 and 1.5 (`src/main.c` line 693).
- `float top = fminf(l->front->ceil, l->back->ceil);` finds the lower of two ceilings
  (`src/mobj.c` line 125).

### hypotf

```c
float hypotf(float x, float y);
```

[C11 7.12.7.3] Returns the square root of `x*x + y*y`, "without undue overflow or
underflow": the length of the vector (x, y), or the distance between two points.

kDOOM: `return hypotf(b->x - a->x, b->y - a->y);` is the distance between two objects
(`src/mobj.c` line 88); also `src/main.c` line 643, `src/map.c` line 290,
`src/render.c` line 1911, `src/sound.c` line 125. kDOOM never calls `sqrtf`; every square
root it needs is a distance, and `hypotf` says so directly.

### powf

```c
float powf(float x, float y);
```

[C11 7.12.7.4] Returns x to the power y.

kDOOM: `map_scale *= powf(2.0f, d * GetFrameTime());` (`src/main.c` line 692). Holding a
zoom key for one second multiplies the scale by 2 to the power 1, whatever the frame
rate, because the exponent adds up the frame times.

### sinf, cosf

```c
float sinf(float x);
float cosf(float x);
```

[C11 7.12.4.6, 7.12.4.5] Sine and cosine of `x` "measured in radians". kDOOM uses them
to turn an angle into a direction: moving `sp` units at angle `a` changes x by
`cosf(a) * sp` and y by `sinf(a) * sp`. For example
`m->momx = cosf(angle) * sp;` and `m->momy = sinf(angle) * sp;` launch a missile
(`src/mobj.c` lines 393-394). `sinf` appears 13 times and `cosf` 12.

### atanf, atan2f

```c
float atanf(float x);
float atan2f(float y, float x);
```

[C11 7.12.4.3, 7.12.4.4] `atanf` returns the angle whose tangent is `x`, between -pi/2
and pi/2. `atan2f` returns the angle of the vector (x, y), between -pi and pi, "using the
signs of both arguments to determine the quadrant". Note the argument order: `y` first.
`atan2f(1, -1)` is 3 * pi / 4 (135 degrees), the direction up and to the left, which
`atanf(1 / -1)` cannot tell apart from down and to the right.

kDOOM:

- `return atan2f(b->y - a->y, b->x - a->x);` is the angle from one object to another
  (`src/mobj.c` line 99).
- `atan2f(dy, dx)` picks which of a monster's 8 rotation sprites to draw
  (`src/render.c` line 2178).
- `sinf(atan2f(y - ly, x - lx) - la)` pans a sound left or right (`src/sound.c`
  line 100).
- `atanf((HW - x - 0.5f) / HW)` finds the angle of a screen column for the sky
  (`src/render.c` line 1743).

### M_PI

`M_PI` (pi) is not part of C11. kDOOM gets it from the MinGW `<math.h>` by defining
`_USE_MATH_DEFINES` (Preamble 13).

## All 35 at a glance

| Function | Header | C11 | A kDOOM use |
|----------|--------|-----|-----------------|
| `fopen` | stdio.h | 7.21.5.3 | `src/wad.c:64` |
| `fclose` | stdio.h | 7.21.5.1 | `src/wad.c:71` |
| `fseek` | stdio.h | 7.21.9.2 | `src/wad.c:50` |
| `ftell` | stdio.h | 7.21.9.4 | `src/wad.c:51` |
| `fread` | stdio.h | 7.21.8.1 | `src/wad.c:69` |
| `fgets` | stdio.h | 7.21.7.2 | `src/main.c:315` |
| `fprintf` | stdio.h | 7.21.6.1 | `src/main.c:128` |
| `snprintf` | stdio.h | 7.21.6.5 | `src/game.c:102` |
| `sscanf` | stdio.h | 7.21.6.7 | `src/game.c:123` |
| `malloc` | stdlib.h | 7.22.3.4 | `src/wad.c:68` |
| `calloc` | stdlib.h | 7.22.3.2 | `src/gfx.c:130` |
| `realloc` | stdlib.h | 7.22.3.5 | `src/wad.c:96` |
| `free` | stdlib.h | 7.22.3.3 | `src/wad.c:70` |
| `atoi` | stdlib.h | 7.22.1.2 | `src/main.c:176` |
| `rand` | stdlib.h | 7.22.2.1 | `src/mobj.c:67` |
| `qsort` | stdlib.h | 7.22.5.2 | `src/render.c:2323` |
| `memset` | string.h | 7.24.6.1 | `src/gfx.c:179` |
| `memcpy` | string.h | 7.24.2.1 | `src/gfx.c:355` |
| `memcmp` | string.h | 7.24.4.1 | `src/wad.c:120` |
| `strcmp` | string.h | 7.24.4.2 | `src/wad.c:148` |
| `strncmp` | string.h | 7.24.4.4 | `src/gfx.c:353` |
| `toupper` | ctype.h | 7.4.2.2 | `src/wad.c:105` |
| `islower` | ctype.h | 7.4.1.7 | `src/mobj.c:547` |
| `floorf` | math.h | 7.12.9.2 | `src/render.c:1683` |
| `ceilf` | math.h | 7.12.9.1 | `src/render.c:305` |
| `roundf` | math.h | 7.12.9.6 | `src/mobj.c:672` |
| `fabsf` | math.h | 7.12.7.2 | `src/mobj.c:161` |
| `fminf` | math.h | 7.12.12.3 | `src/main.c:617` |
| `fmaxf` | math.h | 7.12.12.2 | `src/automap.c:85` |
| `hypotf` | math.h | 7.12.7.3 | `src/mobj.c:88` |
| `powf` | math.h | 7.12.7.4 | `src/main.c:692` |
| `sinf` | math.h | 7.12.4.6 | `src/mobj.c:394` |
| `cosf` | math.h | 7.12.4.5 | `src/mobj.c:393` |
| `atanf` | math.h | 7.12.4.3 | `src/render.c:1743` |
| `atan2f` | math.h | 7.12.4.4 | `src/mobj.c:99` |

`printf`, `strlen`, `sqrtf` and `srand` are not in the table because kDOOM does not call
them.

## Try it

Work in your practice folder, not in the kDOOM folder.

### 1. Read a config file like kDOOM

This program writes a small config file, then reads it back with kDOOM's `config_line`
(the same code as `src/main.c` lines 285-293, with three local settings in place of
kDOOM's).

`cfg.c`:

```c
#include <stdio.h>
#include <string.h>

static int win_w = 640, win_h = 400, skill = 1;

typedef struct {
  const char *key;
  int *val;
} cfg_key_t;

static const cfg_key_t keys[] = {
    {"width", &win_w}, {"height", &win_h}, {"skill", &skill}};

static void config_line(const char *line) {
  char key[16];
  int v;
  if (sscanf(line, " %15[a-z] = %d", key, &v) == 2)
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
      if (strcmp(key, keys[i].key) == 0)
        *keys[i].val = v;
}

int main(void) {
  fprintf(stderr, "kdoom: %s\n", "this goes to stderr");
  FILE *f = fopen("test.cfg", "w");
  if (!f)
    return 1;
  fprintf(f, "# window size\nwidth = 1920\n  height=1080\nskill = 4\ncolor = 7\n");
  fclose(f);
  char line[256];
  f = fopen("test.cfg", "r");
  if (!f)
    return 1;
  while (fgets(line, sizeof(line), f)) {
    printf("line: %s", line);
    config_line(line);
  }
  fclose(f);
  printf("width %d, height %d, skill %d\n", win_w, win_h, skill);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic cfg.c -o cfg.exe
./cfg.exe
```

Expected output:

```
kdoom: this goes to stderr
line: # window size
line: width = 1920
line:   height=1080
line: skill = 4
line: color = 7
width 1920, height 1080, skill 4
```

The comment line and the unknown key `color` were ignored; `  height=1080` was accepted
because white space is optional around `=`. Each `line:` output already ends with the
newline that `fgets` kept, so the format has no `\n`. Run it as
`./cfg.exe 2> err.txt` and the `kdoom:` line goes into `err.txt` instead of the screen:
it was written to `stderr`.

### 2. Building and parsing names

`text.c`:

```c
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
  char out[9];
  int n = snprintf(out, 9, "E%dM%d", 2, 7);
  printf("\"%s\" returned %d\n", out, n);
  n = snprintf(out, 9, "MAP%02d", 7);
  printf("\"%s\" returned %d\n", out, n);
  n = snprintf(out, 9, "%s", "TOOLONGNAME");
  printf("\"%s\" returned %d\n", out, n);
  int e = 0, m = 0;
  int got = sscanf("E3M4", "E%dM%d", &e, &m);
  printf("sscanf got %d: e=%d m=%d\n", got, e, m);
  got = sscanf("MAP12", "E%dM%d", &e, &m);
  printf("sscanf on MAP12 got %d\n", got);
  printf("atoi(\"MAP12\" + 3) = %d, atoi(\"x\") = %d\n", atoi("MAP12" + 3),
         atoi("x"));
  printf("toupper('a') = %c, toupper('A') = %c, toupper('5') = %c\n",
         toupper('a'), toupper('A'), toupper('5'));
  const char *seq = "ABCdE";
  for (int i = 0; seq[i]; ++i)
    printf("%c:%s ", seq[i], islower((unsigned char)seq[i]) ? "bright" : "-");
  printf("\n");
  int heads[4];
  memset(heads, 0xFF, sizeof(heads));
  printf("memset 0xFF ints: %d %d %d %d\n", heads[0], heads[1], heads[2],
         heads[3]);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic text.c -o text.exe
./text.exe
```

GCC first prints a warning, because it can see that the third `snprintf` will cut its
output:

```
text.c: In function 'main':
text.c:12:25: warning: '%s' directive output truncated writing 11 bytes into a region of size 9 [-Wformat-truncation=]
   12 |   n = snprintf(out, 9, "%s", "TOOLONGNAME");
      |                         ^~   ~~~~~~~~~~~~~
text.c:12:7: note: 'snprintf' output 12 bytes into a destination of size 9
   12 |   n = snprintf(out, 9, "%s", "TOOLONGNAME");
      |       ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
```

The program still builds. Its output:

```
"E2M7" returned 4
"MAP07" returned 5
"TOOLONGN" returned 11
sscanf got 2: e=3 m=4
sscanf on MAP12 got 0
atoi("MAP12" + 3) = 12, atoi("x") = 0
toupper('a') = A, toupper('A') = A, toupper('5') = 5
A:- B:- C:- d:bright E:- 
memset 0xFF ints: -1 -1 -1 -1
```

`snprintf` kept 8 characters of `TOOLONGNAME` plus the zero, and its return value, 11,
says how long the full text would have been. kDOOM's map-name `snprintf` calls use
`% 10` and `% 100` so they can never be cut.

### 3. The maths functions

`maths.c`:

```c
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  printf("floorf(-2.5)=%g ceilf(-2.5)=%g roundf(-2.5)=%g\n", floorf(-2.5f),
         ceilf(-2.5f), roundf(-2.5f));
  printf("floorf(2.7)=%g ceilf(2.1)=%g roundf(2.5)=%g\n", floorf(2.7f),
         ceilf(2.1f), roundf(2.5f));
  printf("fabsf(-3)=%g fminf(4,9)=%g fmaxf(4,9)=%g\n", fabsf(-3.0f),
         fminf(4.0f, 9.0f), fmaxf(4.0f, 9.0f));
  printf("hypotf(3,4)=%g powf(2,10)=%g\n", hypotf(3.0f, 4.0f),
         powf(2.0f, 10.0f));
  float a = atan2f(1.0f, -1.0f);
  printf("atan2f(1,-1)=%.4f rad = %.1f deg\n", a, a * 180.0f / (float)M_PI);
  printf("atanf(1)=%.4f\n", atanf(1.0f));
  printf("cosf(0)=%g sinf(pi/2)=%g\n", cosf(0.0f), sinf((float)M_PI / 2));
  int r1 = rand() % 256;
  int r2 = rand() % 256;
  int r3 = rand() % 256;
  printf("RAND_MAX=%d, three rolls: %d %d %d\n", RAND_MAX, r1, r2, r3);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES maths.c -o maths.exe
./maths.exe
```

Expected output:

```
floorf(-2.5)=-3 ceilf(-2.5)=-2 roundf(-2.5)=-3
floorf(2.7)=2 ceilf(2.1)=3 roundf(2.5)=3
fabsf(-3)=3 fminf(4,9)=4 fmaxf(4,9)=9
hypotf(3,4)=5 powf(2,10)=1024
atan2f(1,-1)=2.3562 rad = 135.0 deg
atanf(1)=0.7854
cosf(0)=1 sinf(pi/2)=1
RAND_MAX=32767, three rolls: 41 35 190
```

Run it twice: the three rolls are the same every time, because `srand` was never called.
The exact numbers come from the Windows C runtime's `rand`; the C standard fixes only the
range and the repeatability, so on Linux or macOS you will see different values. The
rolls are stored in three variables before printing on purpose: the arguments of one
function call are not evaluated in any fixed order [C11 6.5 paragraph 3, 6.5.2.2
paragraph 10], so three `rand()` calls inside one `printf` could run in any order. (With
this GCC they run right to left, and the line would print `190 35 41`.)

## Checkpoint

You can now:

- name the standard headers kDOOM includes and what each provides
- open, measure, read and close a file with `fopen`, `fseek`, `ftell`, `fread`, `fclose`
- read a text file line by line with `fgets` and parse lines with `sscanf`
- build bounded strings with `snprintf` and know what its return value means
- use `atoi`, `rand` and `qsort` and know their limits
- explain why `<ctype.h>` arguments are cast to `unsigned char`
- choose the right `<math.h>` function, in its `float` form, for rounding, distances and
  angles

## Exercises

1. List the `<stdio.h>` functions kDOOM calls, then the `<stdlib.h>` ones, and check
   that the per-header counts add up to the 35 in the table.
2. What does `snprintf(out, 9, "MAP%02d", 123 % 100)` write into `out`, and what does it
   return?
3. What does `sscanf("  skill=3", " %15[a-z] = %d", key, &v)` return, and what are `key`
   and `v`?
4. `atoi("12abc")` and `atoi("abc12")`: what does each return?
5. What do `floorf(-0.5f)`, `ceilf(-0.5f)`, `roundf(-0.5f)` and `(int)-0.5f` give?
6. In which quadrant is the angle `atan2f(-1, -1)`, and what is its value in degrees?
7. Why does kDOOM write `toupper((unsigned char)in[i])` and not `toupper(in[i])`?
8. Write a comparator for `qsort` that sorts an array of `float` from largest to
   smallest.

## Answers

1. `<stdio.h>`: `fopen`, `fclose`, `fseek`, `ftell`, `fread`, `fgets`, `fprintf`,
   `snprintf`, `sscanf` (9). `<stdlib.h>`: `malloc`, `calloc`, `realloc`, `free`,
   `atoi`, `rand`, `qsort` (7). `<string.h>`: 5. `<ctype.h>`: 2. `<math.h>`: 12.
   9 + 7 + 5 + 2 + 12 = 35.
2. `123 % 100` is 23, so `out` is `"MAP23"` and the return value is 5.
3. It returns 2. `key` is `"skill"` and `v` is 3.
4. 12 (reading stops at `a`) and 0 (no digits at the start).
5. `floorf(-0.5f)` is -1, `ceilf(-0.5f)` is -0 (negative zero, which equals 0),
   `roundf(-0.5f)` is -1 (halfway rounds away from zero), and `(int)-0.5f` is 0.
6. Both coordinates are negative, so it is the third quadrant (down and to the left):
   -3 * pi / 4 radians, -135 degrees.
7. A `char` byte above 127 is negative with GCC on Windows, and passing a negative value
   other than `EOF` to `toupper` is undefined behavior [C11 7.4 paragraph 1]. The cast
   turns it into 128..255.
8. One solution:

   ```c
   static int by_largest(const void *a, const void *b) {
     float x = *(const float *)a, y = *(const float *)b;
     return (x < y) - (x > y);
   }
   ```

   It returns 1 when `a` is smaller (so `a` goes later) and -1 when `a` is larger.

> **Next:** [Preamble 15 - Make](preamble-15-make.md)
