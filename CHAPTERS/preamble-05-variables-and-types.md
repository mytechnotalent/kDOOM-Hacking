# Preamble 5 - Variables and Types

> **Before you start:** [Preamble 4 - Your First C Program](preamble-04-your-first-c-program.md)
>
> **Goal:** declare variables of every type kDOOM uses (`int`, `float`, `char`,
> `bool`, `uint8_t`, `int16_t`, `int32_t`, `size_t`), know their sizes and ranges,
> and predict what happens on overflow and in conversions and casts.

## Why this matters

A program's data lives in memory as bytes. A **type** tells the compiler how many
bytes a value takes and how to interpret their bits. Preamble 2 showed that the
16-bit pattern `0xF1A0` is 61856 or -3680 depending on how you read it. In C, the
type decides.

kDOOM depends on getting types exactly right. A WAD stores lump counts as 32-bit
signed numbers, map coordinates as 16-bit signed numbers, and pixels as single bytes.
kDOOM's renderer works in `float`, and its counters are `int`. Choosing the wrong type
causes bugs that look like nonsense: walls in the wrong place, a health counter
wrapping to a huge number, a division that always gives 0.

## Variables

### What a variable is

A **variable** is a named piece of memory that holds a value of one type. You create
one with a **declaration**: the type, then the name, then optionally `=` and a first
value (an **initializer**), then `;`:

```c
int health = 100;
```

This asks for enough memory to hold an `int`, names it `health`, and stores 100 in
it. Later you can change it with an **assignment**:

```c
health = 75;
```

Here are real declarations from kDOOM:

```c
int g_tic = 0;
char g_mapname[9];
int g_skill = 1;
bool g_nomonsters = false;
```

`[kDOOM src/game.c:40-43]`: the tick counter, the current map's name (an array of 9
characters, Preamble 9), the skill level and the `-nomonsters` switch.

You can declare several variables of the same type at once, separated by commas:

```c
static bool latch_use = false, latch_jump = false, latch_next = false;
```

`[kDOOM src/main.c:117]`.

### Names

A name (the standard says **identifier**) is made of letters, digits and underscores,
and does not start with a digit. Upper and lower case are different letters
`[C11 6.4.2.1]`: `health`, `Health` and `HEALTH` are three different names. Some words
are reserved by C (`int`, `return`, `if`, ...) and cannot be names.

kDOOM's naming habits: lower case with underscores (`map_scale`), a `g_` prefix for
variables shared between files (`g_skill`, `g_map`), and capitals for constants made
with `#define` (`TICRATE`, `SCREEN_W`).

### Where a variable lives

- A variable declared **inside a function** exists only while that function runs; its
  storage is **automatic** `[C11 6.2.4]`. If you do not initialize it, its value is
  **indeterminate** `[C11 6.7.9]`: whatever bits happened to be there. That is the
  `armor` bug from Preamble 4.
- A variable declared **outside any function** (at **file scope**) exists for the whole
  run of the program; its storage is **static** `[C11 6.2.4]`. If you do not
  initialize it, it starts as zero `[C11 6.7.9]`. `char g_mapname[9];` above is nine
  zero bytes when kDOOM starts.

kDOOM still writes `= 0`, `= false` or `= NULL` on most file-scope variables, so the
starting value is visible to the reader:

```c
// Number of entries in `lumps`.
static int num_lumps = 0;
```

`[kDOOM src/wad.c:38-39]`. (`static` here means "private to this file", Preamble 8.)

## Integer types

### int

`int` is the everyday integer type. It is signed. The standard only promises it can
hold at least -32767 to 32767 `[C11 5.2.4.2.1]`; on Windows, Linux and macOS with GCC
it is 4 bytes (32 bits), range -2147483648 to 2147483647 (see `Try it`). kDOOM uses
`int` for counts, indices, flags, light levels, health and ammo:

```c
// Window width in pixels (resizable; set in kdoom.cfg).
static int win_w = 1280;
```

`[kDOOM src/main.c:58-59]`.

### The other standard integer types

C has five signed integer types, `signed char`, `short int`, `int`, `long int` and
`long long int`, and an `unsigned` partner for each that uses the same amount of
storage `[C11 6.2.5]`. Each is at least as big as the one before it. Unsigned types
hold no negative numbers and use all their bits for size.

| Type | Size with GCC on 64-bit Windows | Range |
|------|-------------------------------|-------|
| `signed char` | 1 byte | -128 to 127 |
| `unsigned char` | 1 byte | 0 to 255 |
| `short` | 2 bytes | -32768 to 32767 |
| `int` | 4 bytes | -2147483648 to 2147483647 |
| `unsigned` (`unsigned int`) | 4 bytes | 0 to 4294967295 |
| `long` | 4 bytes on Windows (8 on 64-bit Linux and macOS) | |
| `long long` | 8 bytes | about +/- 9.2 x 10^18 |

The `long` row is a good example of why exact sizes are not guaranteed by these
names, and why kDOOM uses the `<stdint.h>` types below for data read from files.

kDOOM uses `unsigned` once, for a hash that is meant to wrap around (see
"Overflow"):

```c
static unsigned sprite_hash(const char *key) {
  unsigned h = 0;
```

`[kDOOM src/gfx.c:394-395]`.

### char

`char` is the smallest type, one byte. It holds a character code (`'A'` is 65 in
ASCII) and is what text is made of. `char` is an integer type, and whether plain
`char` is signed or unsigned is up to the implementation `[C11 6.2.5]`; with GCC on
x86-64 it is signed, -128 to 127.

A character in single quotes, such as `'W'` or `'0'`, is a **character constant**: it
is just the number of that character `[C11 6.4.4.4]`. kDOOM tests whether a word starts
with a digit by comparing with `'0'` and `'9'`:

```c
  if (a[0] < '0' || a[0] > '9')
```

`[kDOOM src/main.c:173]`.

Lump names are stored as `char` arrays:

```c
  char name[9];        // Upper-case, NUL-terminated lump name.
```

`[kDOOM src/wad.h:44]`: 8 characters plus a 0 byte that marks the end
([Preamble 9](preamble-09-arrays-and-strings.md)).

## bool

A **Boolean** value is true or false. C11's built-in type for it is `_Bool`, and the
header `<stdbool.h>` gives it the friendlier name `bool`, plus `true` (the integer
constant 1) and `false` (the integer constant 0) `[C11 7.18]`. A `_Bool` holds 0 or 1
`[C11 6.2.5]`. When any value is converted to `bool`, the result is 0 if the value is
equal to 0, and 1 otherwise `[C11 6.3.1.2]`: `bool b = 5;` stores 1.

kDOOM uses `bool` for every yes/no value and for functions that succeed or fail:

```c
// Automap shown instead of the 3D view.
static bool show_map = false;
```

`[kDOOM src/main.c:100-101]`, and `bool wad_add(const char *path);`
`[kDOOM src/wad.h:59]` returns `true` if a WAD loaded.

## Exact-width integers: stdint.h

### Why kDOOM needs them

`int` is "probably 32 bits" and `long` is 32 or 64 depending on the system. A file
format is not "probably" anything: a WAD's lump count is exactly 4 bytes and a vertex
coordinate exactly 2. The header `<stdint.h>` "declares sets of integer types having
specified widths" `[C11 7.20]`. The ones kDOOM uses are the **exact-width** types:

| Type | Meaning | Range |
|------|---------|-------|
| `uint8_t` | unsigned, exactly 8 bits | 0 to 255 |
| `int16_t` | signed, exactly 16 bits | -32768 to 32767 |
| `int32_t` | signed, exactly 32 bits | -2147483648 to 2147483647 |
| `uint32_t` | unsigned, exactly 32 bits | 0 to 4294967295 |

"The typedef name intN_t designates a signed integer type with width N, no padding
bits, and a two's complement representation"; `uintN_t` is the unsigned partner
`[C11 7.20.1.1]`. So an `int16_t` is exactly the 16-bit two's complement number from
Preamble 2.

### Where kDOOM uses them

**`uint8_t` for raw bytes.** The WAD data, palettes and the 8-bit framebuffer are
bytes:

```c
  const uint8_t *data; // Lump bytes, owned by the WAD buffer.
```

`[kDOOM src/wad.h:45]` and

```c
// Packed RGBA framebuffer (g_fb_w * g_fb_h).
```

`[kDOOM src/main.c:104-104]`. Each pixel is a palette index from 0 to 255, so one byte
is exactly right.

**`int16_t` where 16 bits are enough and many values are stored.** The renderer keeps
the top and bottom clip row of every screen column:

```c
// Current thread's context.
```

`[kDOOM src/render.c:210]`. The rows go from 0 to 199, so 16 bits are plenty, and
`wad_i16` returns WAD numbers that are 16-bit by definition
`[kDOOM src/wad.c:110]`.

**`int32_t` for 32-bit file fields.**

```c
  int32_t size;        // Lump size in bytes.
```

`[kDOOM src/wad.h:46]`, and `int32_t wad_i32(const uint8_t *p);`
`[kDOOM src/wad.h:124]` reads a 32-bit WAD number.

## size_t and sizeof

### sizeof

`sizeof` is an operator that gives the size of a type or an object **in bytes**
`[C11 6.5.3.4]`. `sizeof(char)` is always 1. For an array it is the total number of
bytes in the array. The result is computed by the compiler; nothing runs.

A classic use, given as an example in the standard itself, is counting an array's
elements: `sizeof array / sizeof array[0]` `[C11 6.5.3.4]`. kDOOM counts its list of
default WAD names that way:

```c
  for (size_t i = 0; i < sizeof(default_iwads) / sizeof(*default_iwads); ++i)
```

`[kDOOM src/main.c:143]`. `default_iwads` holds 6 pointers of 8 bytes each, so
`sizeof(default_iwads)` is 48, `sizeof(*default_iwads)` (one element) is 8, and the
loop runs for i = 0 to 5. ( `*default_iwads` is "the first element"; Preamble 10.)

### size_t

The type of a `sizeof` result is **`size_t`**, an unsigned integer type defined in
`<stddef.h>` (and other headers) `[C11 6.5.3.4]`, `[C11 7.19]`. It is big enough to
hold the size of any object, so it is 8 bytes on 64-bit systems. Memory functions
take sizes as `size_t`. That is why kDOOM converts the WAD file size to `size_t`
before asking for memory:

```c
  uint8_t *buf = malloc((size_t)*size + 1);
```

`[kDOOM src/wad.c:68]`, and why the loop above counts with a `size_t i`. To print a
`size_t`, use `%zu` in `printf`.

## Floating-point types

### float and double

Integers cannot hold fractions. **Floating-point** types can: they store a number as
a fraction times a power of two, a little like scientific notation (3.5 x 10^2). C has
three: `float`, `double` and `long double`, each at least as precise as the one before
`[C11 6.2.5]`. With GCC on x86-64, `float` is 4 bytes (about 7 significant decimal
digits) and `double` is 8 bytes (about 15 to 16).

kDOOM uses `float` everywhere it needs fractions: positions, angles, speeds, the
camera. It never declares a `double`. For example:

```c
// Automap zoom in screen pixels per map unit.
static float map_scale = 0.2f;
```

`[kDOOM src/main.c:102-103]`, and the camera:

```c
  float x, y, z;         // Eye position.
  float angle;           // View angle in radians (0 = east, CCW).
```

`[kDOOM src/render.h:83-84]`.

### Writing floating constants

A number with a decimal point or an exponent is a floating constant. "An unsuffixed
floating constant has type double. If suffixed by the letter f or F, it has type
float" `[C11 6.4.4.2]`. So `0.2` is a `double` and `0.2f` is a `float`. kDOOM always
writes the `f` (`0.2f`, `1.56f`, `180.0f`) so that its arithmetic stays in `float`. An
exponent is written with `e`: kDOOM's "spawn on the floor" marker is

```c
#define ONFLOOR (-1.0e9f)
```

`[kDOOM src/mobj.h:44]`, that is, -1.0 x 10^9 as a `float`: a height no real map
uses.

### Floating point is approximate

Most decimal fractions cannot be stored exactly in binary, just as 1/3 cannot be
written exactly in decimal. `1.0f / 3.0f` is stored as 0.3333333433..., and
`0.1 + 0.2` is 0.30000000000000004 as a `double` (see `Try it`). So:

- Never test floating values for exact equality after arithmetic; compare with `<`,
  `>`, or a small tolerance.
- Use integers for things that must be exact: counts, indices, ticks. kDOOM's tick
  counter `g_tic` is an `int`.

## Integer arithmetic versus floating arithmetic

When both operands of `/` are integers, the result is an integer: "the result of the
/ operator is the algebraic quotient with any fractional part discarded"
`[C11 6.5.5]`. So `7 / 2` is 3, not 3.5. If either operand is floating, the division
is floating: `7.0f / 2` is 3.5.

kDOOM relies on integer division on purpose. The status bar face picks one of five
pain levels from the health:

```c
  int pain = health >= 100 ? 0 : (100 - health) * 5 / 101;
```

`[kDOOM src/hud.c:88]`. With 42 health: (100 - 42) x 5 = 290, and 290 / 101 = 2 (the
.87 is discarded), so pain level 2.

## Overflow

Every integer type has a largest value. What happens when you go past it depends on
whether the type is unsigned or signed.

**Unsigned types wrap around.** "A computation involving unsigned operands can never
overflow, because a result that cannot be represented by the resulting unsigned
integer type is reduced modulo the number that is one greater than the largest value
that can be represented" `[C11 6.2.5]`. For a 32-bit `unsigned`, 4294967295 + 1 is 0.
kDOOM's sprite hash uses this deliberately: `h = h * 31u + ...` may exceed
4294967295 many times, and the wrap-around is part of the hash
`[kDOOM src/gfx.c:394-398]`.

**Signed types must not overflow.** "If an exceptional condition occurs during the
evaluation of an expression (that is, if the result is not mathematically defined or
not in the range of representable values for its type), the behavior is undefined"
`[C11 6.5]`. **Undefined behavior** means the standard puts no requirement on what
happens: the program may give a wrong value, crash, or seem to work until the
optimizer changes something. `INT_MAX + 1` is not "-2147483648"; it is a bug. GCC warns
when it can see it at compile time (see `Try it`). kDOOM keeps its `int` values small
(health, ticks, indices), far from 2 billion.

## Conversions and casts

### Implicit conversions

When you mix types or store a value into a variable of a different type, C converts
the value. The rules that matter most:

- **Integer to floating:** the value is kept if it fits exactly
  `[C11 6.3.1.4]`. kDOOM turns 16-bit map coordinates into `float`s this way.
- **Floating to integer:** "the fractional part is discarded (i.e., the value is
  truncated toward zero)" `[C11 6.3.1.4]`: 2.9 becomes 2 and -2.9 becomes -2. If the
  integer part does not fit, the behavior is undefined.
- **To an unsigned integer:** the value is reduced modulo 2^N (the same wrap-around as
  above) `[C11 6.3.1.3]`. Storing 260 into a `uint8_t` gives 260 - 256 = 4.
- **To a signed integer that cannot hold the value:** "either the result is
  implementation-defined or an implementation-defined signal is raised"
  `[C11 6.3.1.3]`. **Implementation-defined** means the compiler must choose a behavior
  and document it. GCC keeps the low N bits, so the result is the two's complement
  reading of those bits; the `Try it` shows `(int16_t)0xF1A0` giving -3680.
- **To bool:** 0 stays 0, anything else becomes 1 `[C11 6.3.1.2]`.

### Casts

A **cast** is a type name in parentheses in front of a value. It "converts the value
of the expression to the named type" `[C11 6.5.4]`. A cast does not change the
variable; it produces a converted value. kDOOM writes a cast wherever it converts
between types, so the reader sees that the conversion is intended. Real examples:

```c
  v->x = (float)wad_i16(r);
```

`[kDOOM src/map.c:60]`: the 16-bit map coordinate, returned as an `int`, becomes a
`float` position.

```c
int wad_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }
```

`[kDOOM src/wad.c:110]`: the two bytes combined give a number from 0 to 65535; the
cast to `int16_t` reads it as signed, which is the "same bits, two meanings" step from
Preamble 2.

```c
      uint32_t *dst = cm_rgb[r];
```

`[kDOOM src/render.c:322]`: `ceilf` rounds a `float` up to a whole number but still
returns a `float`; the cast `(int)` turns it into an `int` column index. (Because the
value is already whole, truncation changes nothing.)

```c
  ctop[sp->x] = (int16_t)nt;
```

`[kDOOM src/render.c:2103]`: an `int` row is stored into the 16-bit clip array.

```c
    out[i] = (char)toupper((unsigned char)in[i]);
```

`[kDOOM src/wad.c:105]`: the C library's `toupper` expects a value that is valid as
an `unsigned char` (or `EOF`), so the `char` is first cast to `unsigned char`; its
`int` result is cast back to `char`. Chapter 3 explains this line in full.

## Try it

Work in your practice folder and compile every program with the kDOOM options:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic sizes.c -o sizes.exe
```

1. **Sizes.** `sizes.c` prints `sizeof` for each type with `%zu`:

   ```c
   #include <stdbool.h>
   #include <stddef.h>
   #include <stdint.h>
   #include <stdio.h>

   int main(void) {
     printf("char     %zu\n", sizeof(char));
     printf("bool     %zu\n", sizeof(bool));
     printf("int      %zu\n", sizeof(int));
     printf("long     %zu\n", sizeof(long));
     printf("float    %zu\n", sizeof(float));
     printf("double   %zu\n", sizeof(double));
     printf("uint8_t  %zu\n", sizeof(uint8_t));
     printf("int16_t  %zu\n", sizeof(int16_t));
     printf("int32_t  %zu\n", sizeof(int32_t));
     printf("size_t   %zu\n", sizeof(size_t));
     return 0;
   }
   ```

   Output with WinLibs GCC on 64-bit Windows:

   ```text
   char     1
   bool     1
   int      4
   long     4
   float    4
   double   8
   uint8_t  1
   int16_t  2
   int32_t  4
   size_t   8
   ```

2. **Ranges.** `<limits.h>` and `<stdint.h>` define the limits as named constants.
   `ranges.c`:

   ```c
   #include <limits.h>
   #include <stdint.h>
   #include <stdio.h>

   int main(void) {
     printf("uint8_t  0 .. %d\n", UINT8_MAX);
     printf("int16_t  %d .. %d\n", INT16_MIN, INT16_MAX);
     printf("int32_t  %ld .. %ld\n", (long)INT32_MIN, (long)INT32_MAX);
     printf("int      %d .. %d\n", INT_MIN, INT_MAX);
     printf("char     %d .. %d\n", CHAR_MIN, CHAR_MAX);
     return 0;
   }
   ```

   ```text
   uint8_t  0 .. 255
   int16_t  -32768 .. 32767
   int32_t  -2147483648 .. 2147483647
   int      -2147483648 .. 2147483647
   char     -128 .. 127
   ```

   The last line shows that plain `char` is signed with this compiler.

3. **Division, conversion, casts.** `convert.c`:

   ```c
   #include <stdbool.h>
   #include <stdint.h>
   #include <stdio.h>

   int main(void) {
     int a = 7, b = 2;
     printf("7 / 2 as int:   %d\n", a / b);
     printf("7 / 2 as float: %f\n", (float)a / b);
     printf("(int)2.9f  = %d\n", (int)2.9f);
     printf("(int)-2.9f = %d\n", (int)-2.9f);
     uint8_t level = 250;
     level = (uint8_t)(level + 10);
     printf("uint8_t 250 + 10 = %d\n", level);
     printf("(int16_t)0xF1A0 = %d\n", (int16_t)0xF1A0);
     bool b1 = 5, b0 = 0;
     printf("bool from 5 = %d, bool from 0 = %d\n", b1, b0);
     float third = 1.0f / 3.0f;
     printf("1/3 as float: %.10f\n", third);
     printf("0.1 + 0.2 = %.17f\n", 0.1 + 0.2);
     printf("0.1 + 0.2 == 0.3? %d\n", 0.1 + 0.2 == 0.3);
     return 0;
   }
   ```

   ```text
   7 / 2 as int:   3
   7 / 2 as float: 3.500000
   (int)2.9f  = 2
   (int)-2.9f = -2
   uint8_t 250 + 10 = 4
   (int16_t)0xF1A0 = -3680
   bool from 5 = 1, bool from 0 = 0
   1/3 as float: 0.3333333433
   0.1 + 0.2 = 0.30000000000000004
   0.1 + 0.2 == 0.3? 0
   ```

   Each line matches a rule above: integer division discards the fraction, floating
   to integer truncates toward zero, unsigned storage wraps (260 - 256 = 4), the
   16-bit signed cast gives the two's complement reading, `bool` stores 1 for any
   non-zero value, and floating point is approximate. (`(float)a / b` converts `a`
   first; then `b` is converted too, because the other operand is a `float`.)

4. **Overflow.** `overflow.c` shows unsigned wrap-around, which is well defined:

   ```c
   #include <limits.h>
   #include <stdio.h>

   int main(void) {
     unsigned u = UINT_MAX;
     u = u + 1;
     printf("UINT_MAX + 1 = %u\n", u);
     int big = INT_MAX;
     printf("INT_MAX = %d\n", big);
     return 0;
   }
   ```

   ```text
   UINT_MAX + 1 = 0
   INT_MAX = 2147483647
   ```

   Now try signed overflow in `sover.c`:

   ```c
   #include <limits.h>
   #include <stdio.h>

   int main(void) {
     int x = INT_MAX + 1;
     printf("%d\n", x);
     return 0;
   }
   ```

   ```text
   sover.c: In function 'main':
   sover.c:5:19: warning: integer overflow in expression of type 'int' results in '-2147483648' [-Woverflow]
       5 |   int x = INT_MAX + 1;
         |                   ^
   ```

   GCC tells you what value it happened to choose, but the C standard calls this
   undefined behavior `[C11 6.5]`. Treat the warning as an error.

## Checkpoint

You can now:

- declare and initialize variables, and say where automatic and static variables
  live and what they start as;
- choose between `int`, `unsigned`, `char`, `bool`, `float` and the exact-width types
  `uint8_t`, `int16_t`, `int32_t`;
- use `sizeof`, count an array's elements with it, and say why its type is `size_t`;
- predict integer division, floating-to-integer truncation and unsigned wrap-around;
- explain why signed overflow is undefined behavior and why GCC warns about it;
- read the casts in kDOOM and say what each one converts.

## Exercises

1. Which type would you use for: (a) a palette index, (b) a Doom map x coordinate read
   from a WAD, (c) the player's angle in radians, (d) whether the automap is shown?
2. What is `17 / 5`? `17 % 5` is the remainder; what is it? What is `17.0f / 5`?
3. What value does `uint8_t x = 300;` store?
4. What does `(int)-0.5f` give? And `(int)3.99f`?
5. `int nums[10];` What is `sizeof(nums)` with 4-byte `int`s? What is
   `sizeof(nums) / sizeof(nums[0])`?
6. Why does kDOOM write `0.2f` and not `0.2`?
7. In `hud.c`, what pain level does `(100 - health) * 5 / 101` give for 1 health? For
   80?
8. Why is `unsigned` acceptable for `sprite_hash` when `int` would not be?

## Answers

1. (a) `uint8_t`, a value from 0 to 255 (kDOOM's framebuffer `fb`). (b) `int16_t`,
   read with `wad_i16`, then converted to `float` for the game. (c) `float`. (d)
   `bool` (kDOOM's `show_map`).
2. `17 / 5` is 3 (fraction discarded), `17 % 5` is 2 (3 x 5 = 15, 17 - 15 = 2), and
   `17.0f / 5` is 3.4.
3. 300 - 256 = 44: conversion to an unsigned type wraps modulo 256 `[C11 6.3.1.3]`.
   (GCC warns, with `-Woverflow`, that the constant changes value from 300 to 44; write
   `(uint8_t)300` if you really mean it.)
4. `(int)-0.5f` is 0 and `(int)3.99f` is 3: conversion truncates toward zero
   `[C11 6.3.1.4]`.
5. 10 x 4 = 40 bytes; 40 / 4 = 10 elements.
6. `0.2` is a `double` constant and `0.2f` is a `float` constant `[C11 6.4.4.2]`.
   kDOOM's variables are `float`, so a `float` constant keeps the arithmetic in
   `float` with no conversion.
7. Health 1: (100 - 1) x 5 = 495, 495 / 101 = 4 (4.9 truncated). Health 80:
   20 x 5 = 100, 100 / 101 = 0.
8. Unsigned arithmetic is defined to wrap modulo 2^32 `[C11 6.2.5]`, so the
   multiplication `h * 31u` may exceed the range safely. With `int`, exceeding the
   range is undefined behavior `[C11 6.5]`.

> **Next:** [Preamble 6 - Operators and Expressions](preamble-06-operators-and-expressions.md)
