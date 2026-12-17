# Preamble 9 - Arrays and Strings

> **Before you start:** [Preamble 8 - Functions](preamble-08-functions.md)
>
> **Goal:** store many values of one type side by side in memory, find any one of them
> by its number, and handle text the way C and the WAD format do.

## Why this matters

Almost everything kDOOM touches is a row of values. The screen is a row of 64,000
palette numbers. A wall texture is a row of pixels. The WAD directory is a row of
16-byte entries. Every lump name is a row of 8 characters. C calls a row of values of
one type an **array**, and C calls a row of characters that ends in a zero byte a
**string**.

Two details in this preamble cause more bugs in game code than anything else:

- An array has no guard rail. If you ask for element 10 of a 10-element array, C does
  not stop you. You read or write whatever memory happens to sit next to the array.
- A WAD lump name is 8 bytes long and is **not** always followed by a zero byte. The
  name `COLORMAP` uses all 8 bytes, and the next byte in the file belongs to the next
  directory entry. Code that treats it as a C string reads past the end.

kDOOM solves the second problem in one small function, `wad_name`, which you will
read line by line below.

## Arrays

### What an array is

An **array** is a fixed number of objects of the same type, stored one after another in
memory with no gaps between them. Each object is an **element**. You declare an array by
writing the element type, a name, and the element count in square brackets
[C11 6.7.6.2]:

```c
int health[5];
```

This reserves room for 5 `int` values. On the GCC used in this book an `int` is 4
bytes (Preamble 5), so the array takes 5 * 4 = 20 bytes, all in one block:

```
byte offset:  0      4      8      12     16     20
              +------+------+------+------+------+
              | [0]  | [1]  | [2]  | [3]  | [4]  |
              +------+------+------+------+------+
```

### Indexing

You reach one element with the **subscript operator** `[]`. The number inside the
brackets is the **index**. Indexes start at 0, so the 5 elements of `health` are
`health[0]` to `health[4]`. The C standard defines `E1[E2]` as exactly
`(*((E1)+(E2)))`, "the E2-th element of E1 (counting from zero)" [C11 6.5.2.1]. You will
see what `*` and `+` on an address mean in Preamble 10; for now, read `health[2]` as
"the element 2 places after the start".

An element is an ordinary variable. You can read it, assign it, and take part in
expressions with it:

```c
health[0] = 100;
health[1] = health[0] - 40;   // 60
```

### Initializing an array

You can give an array its starting values in braces:

```c
int health[5] = {100, 60, 20, 150, 400};
```

If the list is shorter than the array, the remaining elements are set to zero
[C11 6.7.9 paragraph 21]:

```c
int zeros[4] = {7};   // 7, 0, 0, 0
```

If you leave the size out, the compiler counts the initializers for you
[C11 6.7.9 paragraph 22]. kDOOM does this for its table of vanilla Doom animations, so
adding a row never means editing a number:

```c
static const animdef_t default_anims[] = {
    {"NUKAGE3", "NUKAGE1", 1},   {"FWATER4", "FWATER1", 1},
```

That is `src/gfx.c` lines 106-107; the table runs to line 104 and has 22 entries.

An array declared at file scope or with `static` that has no initializer at all starts
as all zeros [C11 6.7.9 paragraph 10]. An array declared inside a function without
`static` and without an initializer starts with **indeterminate** values: whatever bytes
were in that memory before [C11 6.7.9 paragraph 10]. Never read such an element before
you write it.

### Counting elements with sizeof

The `sizeof` operator gives the size of its operand in bytes [C11 6.5.3.4]. For an array
that is the size of the whole array. Divide by the size of one element and you get the
element count. kDOOM uses this pattern whenever it walks a table whose size the compiler
counted:

```c
  for (size_t i = 0; i < sizeof(default_anims) / sizeof(default_anims[0]); ++i)
```

That is `src/gfx.c` line 313. The same pattern appears in `src/main.c` line 143
(`sizeof(default_iwads) / sizeof(*default_iwads)`) and line 209
(`sizeof(cfg_keys) / sizeof(cfg_keys[0])`).

`size_t` is the unsigned integer type that `sizeof` produces [C11 6.5.3.4 paragraph 5];
it is defined in `<stddef.h>` [C11 7.19].

This trick only works on a real array. Once an array is passed to a function, the
function receives only the address of its first element (Preamble 10), and `sizeof`
then gives the size of an address, not of the array.

### Bounds

The **bounds** of an array are its first and last valid indexes: 0 and N-1. C does not
check them. The standard says a pointer may point one past the last element, but that
position "shall not be used as the operand of a unary * operator", and going further is
undefined [C11 6.5.6 paragraph 8]. **Undefined behavior** means the standard places no
requirement at all on what happens: the program may crash, may print garbage, or may
seem to work and break later.

GCC can sometimes catch a constant out-of-range index at compile time. This program reads
`a[5]` from a 5-element array:

```c
#include <stdio.h>

int main(void) {
  int a[5] = {1, 2, 3, 4, 5};
  printf("%d\n", a[5]);
  return 0;
}
```

```sh
gcc -std=c11 -O2 -Wall -Wextra oob.c -o oob.exe
```

```
oob.c: In function 'main':
oob.c:5:3: warning: array subscript 5 is above array bounds of 'int[5]' [-Warray-bounds=]
    5 |   printf("%d\n", a[5]);
      |   ^~~~~~~~~~~~~~~~~~~~
oob.c:4:7: note: while referencing 'a'
    4 |   int a[5] = {1, 2, 3, 4, 5};
      |       ^
```

It is only a warning, and the program still builds. When the index is computed at run
time, the compiler usually cannot see the problem at all. So kDOOM checks indexes itself
wherever a value comes from outside (a map, a WAD, the screen edge). Two real examples:

```c
static void put(int x, int y, int c) {
  if (x >= 0 && y >= 0 && x < g_fb_w && y < g_view_h)
    fb[y * g_fb_w + x] = render_color((uint8_t)c) & 0x00FFFFFFu;
}

/**
 * @brief Line thickness in render pixels for one logical automap pixel
 *
 * @return thickness (at least 1)
 */
static int line_thick(void) {
  int t = (int)lroundf(g_fb_h / (float)SCREEN_H);
  return t < 1 ? 1 : t;
}
```

That is `src/automap.c` lines 59-72: an automap line may run off the screen, so `put`
refuses any pixel outside it. And in `src/gfx.c` line 144 the patch decoder checks
`post[0] + j < p->h` before it writes a pixel, because a damaged or unusual patch could
describe a pixel below the bottom of the picture.

## Two dimensions in one

### Row-major and column-major

A picture has two dimensions, x (across) and y (down). C has true two-dimensional arrays
(`int x[3][5]`), stored with "the last subscript varying fastest" [C11 6.5.2.1
paragraph 3]. kDOOM does not use them. It stores every picture as a **one-dimensional**
array and computes the index itself. That keeps the size free to be chosen at run time
(a texture can be 64 or 256 pixels wide) and lets one block of memory hold the whole
picture.

There are two ways to lay a W x H picture out in one row of memory:

- **Row-major:** store row 0 (all x for y = 0), then row 1, and so on. The pixel at
  (x, y) is at index `y * W + x`.
- **Column-major:** store column 0 (all y for x = 0), then column 1, and so on. The pixel
  at (x, y) is at index `x * H + y`.

kDOOM uses both, each where it is fastest.

### The framebuffer is row-major

The **framebuffer** is the block of memory that holds the image being drawn, one byte
(a palette index, Preamble 22) per pixel. It is 320 x 200 (`SCREEN_W` and `SCREEN_H`,
`src/render.h` lines 43 and 44) and is declared in `src/main.c` line 104:

```c
// Packed RGBA framebuffer (g_fb_w * g_fb_h).
```

That is 64,000 bytes. Every write uses the row-major formula, for example in
`src/render.c` line 1649:

```c
 *
```

Row-major is the natural order for a whole screen: it is the order you read text in,
and `src/main.c` lines 655-655 convert the framebuffer to colours with a single loop over
`i = 0 .. SCREEN_W * SCREEN_H - 1`, with no x or y at all. Preamble 19 shows how that
colour array reaches the window.

### Pictures are column-major

Doom draws walls and sprites one vertical **column** at a time (Preamble 22). If a
picture is column-major, one column is a run of consecutive bytes, which is exactly what a
column drawer wants. kDOOM's picture type says so in its comment, `src/gfx.h` lines
43-49:

```c
typedef struct {
  char name[9]; // Texture name (empty for patches).
  int w, h;     // Size in pixels.
  int ox, oy;   // Patch left and top offsets.
  uint8_t *px;  // Palette indices, px[x * h + y].
  uint8_t *op;  // Opacity, 1 where a patch post covered the pixel.
} pic_t;
```

and every access uses `x * h + y`, for example `src/gfx.c` line 145:

```c
        p->px[x * p->h + post[0] + j] = post[3 + j];
```

Here the row number is `post[0] + j`, so the index is `x * h + row`.

### A worked example

Take a tiny 4 x 3 picture and give each pixel the value `10 * y + x`, so you can read its
position from its value (`12` means y = 1, x = 2):

```
        x=0  x=1  x=2  x=3
  y=0    00   01   02   03
  y=1    10   11   12   13
  y=2    20   21   22   23
```

Row-major (`y * 4 + x`) stores: `00 01 02 03 10 11 12 13 20 21 22 23`.

Column-major (`x * 3 + y`) stores: `00 10 20 01 11 21 02 12 22 03 13 23`.

Pixel (x = 2, y = 1) has value `12`. Row-major finds it at `1 * 4 + 2 = 6`. Column-major
finds it at `2 * 3 + 1 = 7`. Check both against the lists above: position 6 of the first
list is `12`, and position 7 of the second list is `12`. You will run exactly this in
"Try it".

## Characters and strings

### The char type

A `char` is one byte that holds a character code. In the code set every Windows, Linux
and macOS compiler uses for plain text (ASCII), `'A'` is 65, `'Z'` is 90, `'a'` is 97,
`'0'` is 48 and the space is 32. A character in single quotes, like `'A'`, is a
**character constant**: it is just a number of type `int` [C11 6.4.4.4]. So
`'0' + 3` is the character `'3'`, which is how `src/gfx.c` line 529 turns a rotation
number into the digit in a sprite name: `(char)('0' + rot)`.

### The NUL terminator

C has no separate string type. The C standard defines a **string** as "a contiguous
sequence of characters terminated by and including the first null character", and the
**length** of a string as "the number of bytes preceding the null character"
[C11 7.1.1]. The **null character** (often called **NUL**) is the byte with value 0,
written `'\0'` or just `0`.

A **string literal** is text in double quotes, like `"E1M1"`. The compiler stores it as
an array of `char` and appends a zero byte [C11 6.4.5 paragraph 6]. So `"E1M1"` takes
5 bytes:

```
index:  0    1    2    3    4
       'E'  '1'  'M'  '1'  '\0'
       69   49   77   49   0
```

You can put a string literal in a `char` array; the array gets the characters and the
terminating zero if there is room [C11 6.7.9 paragraph 14]:

```c
char map[] = "E1M1";   // sizeof(map) is 5, strlen(map) is 4
```

Every string function in the C library walks forward byte by byte until it meets the
zero. If there is no zero, it keeps walking into whatever memory comes next. That is
the whole danger of strings in C.

### Room for the NUL

To hold a string of up to N characters you need an array of N + 1 `char`. kDOOM's lump
names are at most 8 characters, so every place that holds one as a C string uses
`char[9]`:

- `char name[9];` in `lump_t`, `src/wad.h` line 44
- `char name[9];` in `pic_t`, `src/gfx.h` line 44
- `char g_mapname[9];` in `src/game.c` line 41
- `char key[9];` in `wad_find`, `src/wad.c` line 129

## Lump names in a WAD file

### Eight bytes, padded with zeros, sometimes full

A WAD directory entry is 16 bytes: a 4-byte file offset, a 4-byte size, and an 8-byte
name. Doom's own declaration shows the name as exactly 8 `char`, with no room for a
terminator [DOOM w_wad.h:45-51]:

```c
typedef struct
{
    int			filepos;
    int			size;
    char		name[8];
    
} filelump_t;
```

Names shorter than 8 characters are padded with zero bytes. Names of exactly 8
characters fill all 8 bytes and have no zero after them. Here are the first bytes of the
second and third directory entries of the shareware `doom1.wad` that ships with kDOOM,
in hexadecimal (Preamble 2):

```
0c 2a 00 00  00 22 00 00  43 4f 4c 4f 52 4d 41 50   entry 1: C O L O R M A P
0c 4c 00 00  a0 0f 00 00  45 4e 44 4f 4f 4d 00 00   entry 2: E N D O O M \0 \0
```

`ENDOOM` is 6 letters followed by two zero bytes, so it happens to be a valid C string.
`COLORMAP` is 8 letters, and the very next byte (`0c`) is the first byte of entry 2's
offset. If you passed the address of `COLORMAP` to `printf("%s")` or `strcmp`, they would
keep reading `0c 4c 00`, and stop only at the `00`. The id Software code had the same
problem and solved it by copying into a 9-byte buffer and setting the last byte to zero,
with the comment "in case the name was a fill 8 chars" [DOOM w_wad.c:364-367].

### wad_name: copy, upper-case, terminate

kDOOM converts every raw name once, when it loads the directory, with this function from
`src/wad.c` lines 102-108:

```c
void wad_name(char out[9], const char *in) {
  int i = 0;
  for (; i < 8 && in[i]; ++i)
    out[i] = (char)toupper((unsigned char)in[i]);
  for (; i < 9; ++i)
    out[i] = 0;
}
```

Walk it with the real `COLORMAP` bytes:

1. `char out[9]` - the caller's 9-byte buffer. Writing `[9]` in a parameter documents
   the expected size; the function actually receives an address (Preamble 10)
   [C11 6.7.6.3 paragraph 7].
2. `const char *in` - the address of the raw name. `const` promises not to change it.
3. `int i = 0;` - the loop counter is declared outside the loops because the second loop
   continues from where the first stopped.
4. `for (; i < 8 && in[i]; ++i)` - copy while both are true: fewer than 8 characters
   copied, and the current byte is not zero. For `COLORMAP` the zero test never fails;
   the `i < 8` test stops the loop at i = 8. It never reads `in[8]`, the `0c` byte that
   belongs to the next entry. For `ENDOOM` the loop stops at i = 6 because `in[6]` is 0.
5. `out[i] = (char)toupper((unsigned char)in[i]);` - copy one character, converted to
   upper case. `toupper` comes from `<ctype.h>` [C11 7.4.2.2]. The `(unsigned char)` cast
   is required because these functions accept only values representable as
   `unsigned char` (or `EOF`) [C11 7.4 paragraph 1]; a `char` holding a byte above 127
   can be negative on GCC for Windows. Upper-casing makes `"e1m1"` from the command line
   match `E1M1` in the WAD.
6. `for (; i < 9; ++i) out[i] = 0;` - fill every remaining byte, up to and including
   `out[8]`, with zero. For `COLORMAP` that writes only `out[8]`. For `ENDOOM` it writes
   `out[6]`, `out[7]` and `out[8]`.

After the call `out` always holds a proper C string of at most 8 characters, and the
bytes after the terminator are zero too. That second fact matters: it lets kDOOM compare
two names with `memcmp(a, b, 9)`, which compares all 9 bytes, and get the same answer as
`strcmp` would.

`wad_name` is called from `set_lump` (`src/wad.c` line 84) for every directory entry, and
again whenever a name arrives from somewhere else: the lookup key in `wad_find`
(line 130), texture names in sidedefs (`src/map.c` line 88), flat names in sectors
(`src/map.c` line 73), and texture definitions (`src/gfx.c` lines 180 and 202).

## The string and memory functions

The header `<string.h>` declares functions for strings and for plain byte blocks
[C11 7.24]. kDOOM uses five of them; this book also introduces `strlen` because you need
it to understand the others.

### strlen

```c
size_t strlen(const char *s);
```

Returns "the number of characters that precede the terminating null character"
[C11 7.24.6.3]. `strlen("E1M1")` is 4. kDOOM never calls `strlen` (every name it handles
has a known maximum of 8), but you will use it in the exercises.

### strcmp

```c
int strcmp(const char *s1, const char *s2);
```

Compares two strings character by character and returns a value less than, equal to, or
greater than zero, as `s1` is less than, equal to, or greater than `s2` [C11 7.24.4.2].
Programs nearly always test the result against 0: `strcmp(a, b) == 0` means "same text".
Both arguments must be real strings with a terminator.

kDOOM uses it to find special lumps by name after they have passed through `wad_name`,
for example `src/gfx.c` line 317:

```c
    if (strcmp(wad_lump(i)->name, "ANIMATED") == 0)
```

and to match command-line options, `src/main.c` line 141:
`if (strcmp(argv[i], "-iwad") == 0)`.

### strncmp

```c
int strncmp(const char *s1, const char *s2, size_t n);
```

Like `strcmp`, but compares "not more than n characters" [C11 7.24.4.4]. kDOOM uses it
once, to ask "does this texture name start with SW1?", in `src/gfx.c` line 353:

```c
  if (strncmp(textures[i].name, "SW1", 3) != 0)
```

### memcmp

```c
int memcmp(const void *s1, const void *s2, size_t n);
```

Compares exactly `n` bytes [C11 7.24.4.1]. It does not care about zero bytes; it does not
stop at them and does not need them. `void *` means "address of anything" (Preamble 10).
kDOOM uses `memcmp` in three situations:

- To compare two full 9-byte names quickly, `src/wad.c` line 132:
  `if (memcmp(lumps[i].name, key, 9) == 0)`.
- To compare bytes that are not a string at all, such as the WAD signature. A WAD starts
  with `IWAD` or `PWAD`, and `src/wad.c` line 120 checks bytes 1-3:
  `memcmp(buf + 1, "WAD", 3) != 0`.
- To compare the first 4 characters of a sprite name, `src/gfx.c` line 410.

### memcpy

```c
void *memcpy(void * restrict s1, const void * restrict s2, size_t n);
```

Copies `n` bytes from `s2` to `s1` [C11 7.24.2.1]. The two blocks must not overlap. Note
the order: destination first, like an assignment `s1 = s2`. kDOOM uses it to build the
partner name of a switch texture, `src/gfx.c` lines 352-357:

```c
  char n[9];
  if (strncmp(textures[i].name, "SW1", 3) != 0)
    return;
  memcpy(n, textures[i].name, sizeof(n));
  n[2] = '2';
  pair_switch(textures[i].name, n);
```

It copies all 9 bytes of the name (`sizeof(n)` is 9), then changes index 2 from `'1'` to
`'2'`. `SW1BRCOM` becomes `SW2BRCOM`.

### memset

`memset` fills a block with one byte value [C11 7.24.6.1]. It belongs with memory, so
Preamble 12 and Preamble 14 cover it.

## Try it

Make a folder for your practice programs (never inside the kDOOM folder) and open a
terminal there. Each program below is complete. Type it into a file with the given name,
then compile and run it with the two commands shown.

### 1. Arrays and sizeof

`arrays.c`:

```c
#include <stdio.h>

int main(void) {
  int health[5] = {100, 60, 20, 150, 400};
  int total = 0;
  for (int i = 0; i < 5; ++i)
    total += health[i];
  printf("first %d, last %d, total %d\n", health[0], health[4], total);
  printf("sizeof(health) = %zu bytes\n", sizeof(health));
  printf("count = %zu elements\n", sizeof(health) / sizeof(health[0]));
  int zeros[4] = {7};
  printf("zeros: %d %d %d %d\n", zeros[0], zeros[1], zeros[2], zeros[3]);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic arrays.c -o arrays.exe
./arrays.exe
```

Expected output:

```
first 100, last 400, total 730
sizeof(health) = 20 bytes
count = 5 elements
zeros: 7 0 0 0
```

`%zu` is the `printf` conversion for a `size_t` value [C11 7.21.6.1].

### 2. Row-major and column-major

`layout.c`:

```c
#include <stdint.h>
#include <stdio.h>

#define W 4
#define H 3

int main(void) {
  uint8_t fb[W * H];
  uint8_t px[W * H];
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) {
      fb[y * W + x] = (uint8_t)(10 * y + x);
      px[x * H + y] = (uint8_t)(10 * y + x);
    }
  printf("row-major    fb: ");
  for (int i = 0; i < W * H; ++i)
    printf("%02d ", fb[i]);
  printf("\ncolumn-major px: ");
  for (int i = 0; i < W * H; ++i)
    printf("%02d ", px[i]);
  printf("\npixel x=2,y=1: fb[%d]=%02d px[%d]=%02d\n", 1 * W + 2, fb[1 * W + 2],
         2 * H + 1, px[2 * H + 1]);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic layout.c -o layout.exe
./layout.exe
```

Expected output:

```
row-major    fb: 00 01 02 03 10 11 12 13 20 21 22 23 
column-major px: 00 10 20 01 11 21 02 12 22 03 13 23 
pixel x=2,y=1: fb[6]=12 px[7]=12
```

The same 12 values, in two orders. `fb` is laid out like kDOOM's framebuffer and `px`
like a kDOOM picture. (`#define` gives a name to a number; Preamble 11 covers it.)

### 3. Lump names

This program copies the real `COLORMAP` and `ENDOOM` directory bytes from `doom1.wad`
into an array and runs them through a copy of `wad_name`.

`names.c`:

```c
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void wad_name(char out[9], const char *in) {
  int i = 0;
  for (; i < 8 && in[i]; ++i)
    out[i] = (char)toupper((unsigned char)in[i]);
  for (; i < 9; ++i)
    out[i] = 0;
}

int main(void) {
  const uint8_t dir[32] = {
      0x0c, 0x2a, 0x00, 0x00, 0x00, 0x22, 0x00, 0x00,
      0x43, 0x4f, 0x4c, 0x4f, 0x52, 0x4d, 0x41, 0x50,
      0x0c, 0x4c, 0x00, 0x00, 0xa0, 0x0f, 0x00, 0x00,
      0x45, 0x4e, 0x44, 0x4f, 0x4f, 0x4d, 0x00, 0x00};
  const char *raw = (const char *)dir + 8;
  printf("raw, 8 chars max: \"%.8s\"\n", raw);
  char a[9], b[9];
  wad_name(a, raw);
  wad_name(b, (const char *)dir + 24);
  printf("a = \"%s\" strlen %zu\n", a, strlen(a));
  printf("b = \"%s\" strlen %zu\n", b, strlen(b));
  char key[9];
  wad_name(key, "colormap");
  printf("strcmp(a, key) = %d\n", strcmp(a, key));
  printf("memcmp(a, key, 9) = %d\n", memcmp(a, key, 9));
  printf("strcmp(a, \"ENDOOM\") < 0 is %d\n", strcmp(a, "ENDOOM") < 0);
  printf("strncmp(\"TEXTURE1\", \"TEXTURE2\", 7) = %d\n",
         strncmp("TEXTURE1", "TEXTURE2", 7));
  char sw[9];
  memcpy(sw, "SW1BRCOM", 9);
  sw[2] = '2';
  printf("partner of SW1BRCOM is %s\n", sw);
  char map[] = "E1M1";
  printf("sizeof(map) = %zu, strlen(map) = %zu, map[4] = %d\n", sizeof(map),
         strlen(map), map[4]);
  return 0;
}
```

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic names.c -o names.exe
./names.exe
```

Expected output:

```
raw, 8 chars max: "COLORMAP"
a = "COLORMAP" strlen 8
b = "ENDOOM" strlen 6
strcmp(a, key) = 0
memcmp(a, key, 9) = 0
strcmp(a, "ENDOOM") < 0 is 1
strncmp("TEXTURE1", "TEXTURE2", 7) = 0
partner of SW1BRCOM is SW2BRCOM
sizeof(map) = 5, strlen(map) = 4, map[4] = 0
```

Points to notice:

- `"%.8s"` prints at most 8 characters [C11 7.21.6.1 paragraph 4, precision], which is
  a safe way to print a raw name that may have no terminator.
- `wad_name(key, "colormap")` produced the same 9 bytes as the raw upper-case entry, so
  both `strcmp` and `memcmp` say "equal".
- `COLORMAP` sorts before `ENDOOM` because `'C'` (67) is less than `'E'` (69).
- `TEXTURE1` and `TEXTURE2` are equal in their first 7 characters.

### 4. Watch a bounds warning

Type the `oob.c` program from the "Bounds" section and compile it with `-O2 -Wall`. You
should see the `-Warray-bounds` warning shown there. Do not run it: the result is
undefined.

## Checkpoint

You can now:

- declare, initialize and index an array, and count its elements with `sizeof`
- explain why C does not check array bounds and how kDOOM checks them itself
- compute the index of pixel (x, y) in a row-major framebuffer (`y * W + x`) and in a
  column-major picture (`x * h + y`)
- explain the NUL terminator, string length and why a name needs `char[9]`
- explain why an 8-character WAD lump name is not a C string, and how `wad_name` fixes it
- choose between `strcmp`, `strncmp`, `memcmp`, `memcpy` and `strlen`

## Exercises

1. An array is declared `float speeds[12];`. A `float` is 4 bytes. What is
   `sizeof(speeds)`, what is the last valid index, and what is
   `sizeof(speeds) / sizeof(speeds[0])`?
2. In kDOOM's 320 x 200 framebuffer, what is the index of the pixel at x = 10, y = 3?
   What is the index of the bottom-right pixel?
3. A wall texture is 64 pixels wide and 128 pixels high, stored column-major. What is
   the index in `px` of the pixel at x = 2, y = 5? How many bytes separate one pixel from
   the pixel directly below it? From the pixel directly to its right?
4. Write down the 9 bytes (as numbers) that `wad_name` writes into `out` for the input
   `"sky1"` (followed by a zero byte).
5. Why does `wad_name` test `i < 8` before it tests `in[i]` in the first loop? What would
   go wrong with the `COLORMAP` entry if the test were only `in[i]`?
6. `wad_find` in `src/wad.c` compares names with `memcmp(lumps[i].name, key, 9)`. Why is
   comparing 9 bytes with `memcmp` safe here, when `memcmp` does not stop at a zero?
7. Write a program that declares `char name[] = "TROOA1";`, prints `sizeof(name)` and
   `strlen(name)`, then changes `name[4]` to `'B'` and prints the name.
8. Using `strncmp`, write an `if` that is true when a `char *n` starts with `"E1"`.

## Answers

1. `sizeof(speeds)` is 12 * 4 = 48. The last valid index is 11. The division gives 12.
2. `3 * 320 + 10 = 970`. The bottom-right pixel is x = 319, y = 199:
   `199 * 320 + 319 = 63999`, the last of the 64,000 bytes.
3. `2 * 128 + 5 = 261`. The pixel below is at `x * 128 + (y + 1)`, one byte further. The
   pixel to the right is at `(x + 1) * 128 + y`, 128 bytes further. That is why a column
   drawer, which moves down, walks consecutive bytes.
4. `'S' 'K' 'Y' '1' 0 0 0 0 0`, which is `83 75 89 49 0 0 0 0 0`. The first loop copies 4
   upper-cased characters and stops at the zero; the second loop fills indexes 4-8.
5. The `&&` operator evaluates its left side first and skips the right side when the left
   is false (Preamble 6). With `i < 8` first, the loop never evaluates `in[8]`. With only
   `in[i]`, the loop would go on to read `in[8]`, the byte `0x0c` from the next directory
   entry, copy it, and continue past the end of `out`, which has only 9 bytes.
6. Both arrays were filled by `wad_name`, which sets every byte after the name to zero.
   So two equal names are equal in all 9 bytes, and two different names differ in at
   least one of them. `memcmp` never reads outside the two 9-byte arrays.
7. One solution:

   ```c
   #include <stdio.h>
   #include <string.h>

   int main(void) {
     char name[] = "TROOA1";
     printf("%zu %zu\n", sizeof(name), strlen(name));
     name[4] = 'B';
     printf("%s\n", name);
     return 0;
   }
   ```

   It prints `7 6` and then `TROOB1`.
8. `if (strncmp(n, "E1", 2) == 0)`.

> **Next:** [Preamble 10 - Pointers](preamble-10-pointers.md)
