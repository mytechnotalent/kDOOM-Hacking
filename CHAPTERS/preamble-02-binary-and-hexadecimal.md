# Preamble 2 - Binary and Hexadecimal

> **Before you start:** [Preamble 1 - What Is a Computer?](preamble-01-what-is-a-computer.md)
>
> **Goal:** read and convert numbers in decimal, binary and hexadecimal, understand
> how negative numbers are stored, and decode the first 12 bytes of `doom1.wad` by
> hand, including the little-endian byte order Doom uses.

## Why this matters

Everything in a computer is stored as numbers, and every number is stored as a
pattern of on/off switches. A WAD file is nothing but 4196020 such numbers. To load
it, kDOOM must know exactly how a number like 1264 or -3680 is laid out in bytes.
If you get one byte in the wrong place, a map's walls end up in another galaxy.

You will see three ways of writing numbers throughout this book and in the kDOOM
source:

- **decimal**, the everyday way: `1264`;
- **binary**, how the hardware stores it: `10011110000`;
- **hexadecimal**, a short way of writing binary: `0x4F0`.

kDOOM uses hexadecimal in places where the bit pattern matters more than the value,
for example `0x8000` in the BSP code `[kDOOM src/render.c:2259]` and `0xFFFF` when
reading map indices `[kDOOM src/map.c:50]`. This preamble makes those readable.

## Bits and bytes

### The bit

A **bit** (binary digit) is the smallest piece of information: it is either 0 or 1.
In hardware it is a tiny switch that is off or on.

One bit can only tell two things apart. Put bits side by side and the number of
patterns doubles with each bit added:

| Bits | Patterns | Count |
|------|----------|-------|
| 1 | 0, 1 | 2 |
| 2 | 00, 01, 10, 11 | 4 |
| 3 | 000, 001, ..., 111 | 8 |
| 8 | 00000000 ... 11111111 | 256 |
| 16 | | 65536 |
| 32 | | 4294967296 |

In general, `n` bits give 2 to the power `n` patterns (written 2^n).

### The byte

A **byte** is 8 bits. It is the smallest unit a computer gives an address to: each
"box" in RAM from Preamble 1 holds one byte. A byte has 2^8 = 256 patterns, so it
can hold a whole number from 0 to 255.

The C standard calls the number of bits in a byte `CHAR_BIT` and requires it to be
at least 8 `[C11 5.2.4.2.1]`. On every computer this book targets it is exactly 8.

Bigger numbers use several bytes side by side: 2 bytes (16 bits) or 4 bytes
(32 bits) are the sizes Doom's files use.

## Decimal: what you already know

In **decimal** (base 10) there are ten digits, 0 to 9, and each position is worth ten
times the one to its right. The number 1264 means:

```text
1264 = 1 x 1000 + 2 x 100 + 6 x 10 + 4 x 1
     = 1 x 10^3 + 2 x 10^2 + 6 x 10^1 + 4 x 10^0
```

Every base works the same way; only the number of digits and the position values
change.

## Binary

### Reading binary

**Binary** is base 2. There are two digits, 0 and 1, and each position is worth twice
the one to its right. The positions of an 8-bit byte, from right to left, are worth:

```text
position:  7    6    5    4    3    2    1    0
value:   128   64   32   16    8    4    2    1
```

The rightmost bit (position 0) is called the **least significant bit**; the leftmost
is the **most significant bit**.

To read a binary number, add up the values of the positions holding a 1.

**Worked example: 00101001.**

```text
bits:    0    0    1    0    1    0    0    1
value: 128   64   32   16    8    4    2    1
         -    -   32    -    8    -    -    1   -> 32 + 8 + 1 = 41
```

So binary 00101001 is decimal 41.

**Worked example: 10110110.**

```text
bits:    1    0    1    1    0    1    1    0
value: 128   64   32   16    8    4    2    1
       128    -   32   16    -    4    2    -   -> 128 + 32 + 16 + 4 + 2 = 182
```

### Writing a number in binary

To turn a decimal number into binary, divide by 2 again and again and write down the
remainders. The remainders, read from the **last** to the **first**, are the bits.

**Worked example: 41.**

```text
41 / 2 = 20 remainder 1   <- bit 0
20 / 2 = 10 remainder 0   <- bit 1
10 / 2 =  5 remainder 0   <- bit 2
 5 / 2 =  2 remainder 1   <- bit 3
 2 / 2 =  1 remainder 0   <- bit 4
 1 / 2 =  0 remainder 1   <- bit 5
```

Read upwards: 101001. Padded to 8 bits: 00101001. That matches the previous example.

Another method: subtract the biggest position value that fits, and repeat. For 41:
32 fits (41 - 32 = 9), 16 does not, 8 fits (9 - 8 = 1), 4 and 2 do not, 1 fits. So
bits 5, 3 and 0 are 1: 00101001.

## Hexadecimal

### Why another base

Binary is exact but long: the directory offset in `doom1.wad` is
`1111111011011110110100` in binary. People make mistakes with strings like that.
**Hexadecimal** ("hex"), base 16, is a compact way to write the same bits, because
16 = 2^4: **one hex digit is exactly four bits**, and one byte is exactly two hex
digits.

Hex needs sixteen digits. It uses 0 to 9 and then the letters A to F:

| Hex | Decimal | Binary |
|-----|---------|--------|
| 0 | 0 | 0000 |
| 1 | 1 | 0001 |
| 2 | 2 | 0010 |
| 3 | 3 | 0011 |
| 4 | 4 | 0100 |
| 5 | 5 | 0101 |
| 6 | 6 | 0110 |
| 7 | 7 | 0111 |
| 8 | 8 | 1000 |
| 9 | 9 | 1001 |
| A | 10 | 1010 |
| B | 11 | 1011 |
| C | 12 | 1100 |
| D | 13 | 1101 |
| E | 14 | 1110 |
| F | 15 | 1111 |

Learn this table. You will use it constantly.

### Writing hex in C

In C source code, a number that starts with `0x` or `0X` is hexadecimal; the letters
can be upper or lower case `[C11 6.4.4.1]`. So `0x4F0`, `0x4f0` and `1264` are the
same number. kDOOM writes masks such as `0x8000` and `0x7FFF` in hex
`[kDOOM src/render.c:2259-2261]`. In text, people also write hex bytes without the
`0x`, as in `49 57 41 44`; this book says "hex" whenever that is the case.

### Binary to hex and back

Split the bits into groups of four from the right and replace each group with its hex
digit.

**Worked example: 10110110 (182).**

```text
1011 0110
   B    6   -> 0xB6
```

**Worked example: 0x8000.**

```text
   8    0    0    0
1000 0000 0000 0000   -> only bit 15 is set
```

That is why kDOOM uses `0x8000` as a **flag bit**: it is a 16-bit number with only
the top bit on. And `0x7FFF` is `0111 1111 1111 1111`, all the other 15 bits. Doom
marks a BSP child that is a subsector (a leaf of the tree) by setting bit 15
(`#define NF_SUBSECTOR 0x8000`, `[DOOM doomdata.h:178]`), and kDOOM tests and removes
that bit:

```c
  if (open_cols <= 0 || (n & 0x8000)) {
    if (open_cols > 0)
      render_sub(n & 0x7FFF);
```

`[kDOOM src/render.c:2259-2261]`. The `&` operator keeps only the bits that are 1 in
both numbers; [Preamble 6](preamble-06-operators-and-expressions.md) covers it. For
example `0x8003 & 0x7FFF` is `0x0003`: the flag is removed and subsector 3 remains.

### Hex to decimal

Each hex position is worth 16 times the one to its right: 1, 16, 256, 4096, 65536,
1048576, ...

**Worked example: 0x4F0.**

```text
0x4F0 = 4 x 256 + F x 16 + 0 x 1
      = 4 x 256 + 15 x 16 + 0
      = 1024 + 240 + 0
      = 1264
```

**Worked example: 0x3FB7B4.**

```text
3 x 1048576 = 3145728
F x   65536 =  983040   (15 x 65536)
B x    4096 =   45056   (11 x 4096)
7 x     256 =    1792
B x      16 =     176   (11 x 16)
4 x       1 =       4
              -------
              4175796
```

Both numbers come back in a moment: they are in the header of `doom1.wad`.

### Decimal to hex

Divide by 16 repeatedly and read the remainders upwards, as for binary.

**Worked example: 1264.**

```text
1264 / 16 = 79 remainder 0   <- last digit
  79 / 16 =  4 remainder 15  <- F
   4 / 16 =  0 remainder 4   <- first digit
```

Read upwards: 4, F, 0, so 1264 = 0x4F0.

## Negative numbers

### The problem

A byte holds patterns 00000000 to 11111111. If all of them mean 0 to 255, there is no
room for -1. To store negative numbers, some patterns must be given negative
meanings. A number type that can be negative is **signed**; one that cannot is
**unsigned**.

The C standard allows three ways of doing this: sign and magnitude, ones'
complement, and two's complement `[C11 6.2.6.2]`. Every computer you are likely to
use, and every compiler in this book, uses **two's complement**, and the exact-width
types kDOOM uses, such as `int16_t` and `int32_t`, are *required* to use it: "The
typedef name intN_t designates a signed integer type with width N, no padding bits,
and a two's complement representation" `[C11 7.20.1.1]`.

### Two's complement

In two's complement the top bit counts as a **negative** value. For 8 bits:

```text
position:    7    6    5    4    3    2    1    0
value:    -128   64   32   16    8    4    2    1
```

Everything else stays the same. So:

```text
01111111 =          64+32+16+8+4+2+1 =  127   (largest)
10000000 = -128                      = -128   (smallest)
11111111 = -128 +   64+32+16+8+4+2+1 =   -1
11111110 = -128 +   64+32+16+8+4+2   =   -2
```

If the top bit is 0 the number is zero or positive and reads exactly as before. If it
is 1 the number is negative.

### Negating a number

To find the bit pattern of `-x`: write `x` in binary, **flip every bit**, then **add
1**.

**Worked example: -41 in 8 bits.**

```text
 41      = 00101001
 flip    = 11010110
 add 1   = 11010111   -> -41
check: -128 + 64 + 16 + 4 + 2 + 1 = -41
```

**Worked example: -3680 in 16 bits.** (You will meet this exact number in a Doom map
below.)

```text
 3680    = 0000 1110 0110 0000   = 0x0E60   (2048 + 1024 + 512 + 64 + 32 = 3680)
 flip    = 1111 0001 1001 1111   = 0xF19F
 add 1   = 1111 0001 1010 0000   = 0xF1A0
```

So -3680 is stored as `0xF1A0`.

### Same bits, two meanings

The pattern `0xF1A0` is 61856 if you read it as **unsigned** 16-bit, and -3680 if you
read it as **signed** 16-bit. The difference is exactly 2^16 = 65536:

```text
61856 - 65536 = -3680
```

This is the general rule: for an `n`-bit pattern with the top bit set,
signed value = unsigned value - 2^n. The bits do not know what they mean; the
**type** you read them as decides. That is the whole reason C has types
([Preamble 5](preamble-05-variables-and-types.md)).

### Ranges

| Size | Unsigned range | Signed (two's complement) range |
|------|----------------|--------------------------------|
| 8 bits (1 byte) | 0 to 255 | -128 to 127 |
| 16 bits (2 bytes) | 0 to 65535 | -32768 to 32767 |
| 32 bits (4 bytes) | 0 to 4294967295 | -2147483648 to 2147483647 |

The pattern: unsigned is 0 to 2^n - 1; signed is -2^(n-1) to 2^(n-1) - 1. The signed
range has one more negative number than positive numbers, because zero takes one of
the "non-negative" patterns.

Doom map coordinates are signed 16-bit numbers, so a Doom map fits between -32768 and
32767 map units on each axis.

## Byte order: little-endian

### The question

A 32-bit number takes four bytes. Which byte goes first in memory or in a file? There
are two common answers:

- **Big-endian:** the most significant byte first ("big end first"), the way we write
  numbers on paper.
- **Little-endian:** the least significant byte first ("little end first").

x86-64 processors are little-endian, and so are WAD files. The Doom source says it in
a comment: "WAD files are stored little endian." `[DOOM m_swap.h:33]`. On a
big-endian machine Doom had to swap the bytes with `SwapSHORT` and `SwapLONG`
`[DOOM m_swap.c:38-52]`.

**Worked example.** The number 1264 is `0x000004F0` as a 32-bit number. Its four bytes,
most significant first, are `00 00 04 F0`. Stored little-endian they appear in the file
as:

```text
F0 04 00 00
```

To read a little-endian number, **reverse the bytes** and then read them as one hex
number: `F0 04 00 00` -> `00 00 04 F0` -> `0x4F0` -> 1264.

### The first 12 bytes of doom1.wad

A WAD file begins with a 12-byte **header**. id Software's source defines it as:

```c
typedef struct
{
    // Should be "IWAD" or "PWAD".
    char		identification[4];		
    int			numlumps;
    int			infotableofs;
    
} wadinfo_t;
```

`[DOOM w_wad.h:35-42]`. That is: four letters, then a 32-bit count of **lumps** (the
named pieces of data in the WAD), then a 32-bit **offset**, the byte position in the
file where the **directory** (the list of lumps) starts.

You can see the bytes with the `od` ("octal dump") program in Git Bash. `-A d` shows
positions in decimal, `-t x1` shows each byte as two hex digits, and `-N 12` stops
after 12 bytes. From the kDOOM folder:

```sh
od -A d -t x1 -N 12 wad/doom1.wad
```

```text
0000000 49 57 41 44 f0 04 00 00 b4 b7 3f 00
0000012
```

The first column is the position of the first byte on the line (0), and the last
line is just the total (12). Now decode them by hand.

**Bytes 0 to 3: `49 57 41 44`.** Text is stored with one number per letter, using
the **ASCII** code: `0x49` is 73, the code for `I`; `0x57` (87) is `W`; `0x41` (65)
is `A`; `0x44` (68) is `D`. So the file starts with the letters `IWAD`, an
"internal WAD", the main data file of a game. (A WAD that adds to a game, such as a
map you make in a map editor, starts with `PWAD`, a "patch WAD".) Doom
refuses any file that has neither `[DOOM w_wad.c:185-191]`.

**Bytes 4 to 7: `F0 04 00 00`.** A little-endian 32-bit number. Reverse:
`00 00 04 F0` = `0x4F0` = **1264**. `doom1.wad` holds 1264 lumps.

**Bytes 8 to 11: `B4 B7 3F 00`.** Reverse: `00 3F B7 B4` = `0x3FB7B4` =
**4175796** (worked out in the hex section above). The directory starts at byte
4175796.

**Checking it.** Each directory entry is 16 bytes (a 4-byte position, a 4-byte size
and an 8-byte name, `[DOOM w_wad.h:45-51]`). 1264 entries x 16 bytes = 20224 bytes.
4175796 + 20224 = 4196020, which is exactly the size of the file. The directory is the
last thing in `doom1.wad`, and it ends on the file's last byte. kDOOM checks the same
sum when it loads a WAD, rejecting a file whose directory would run past its end
`[kDOOM src/wad.c:122]`.

### One directory entry

The first directory entry, at byte 4175796, is:

```text
0c 00 00 00 00 2a 00 00 50 4c 41 59 50 41 4c 00
```

- `0c 00 00 00` -> `0x0000000C` = 12: the lump's data starts at byte 12, right
  after the header.
- `00 2a 00 00` -> `0x00002A00` = 2 x 4096 + 10 x 256 = 10752: the lump is 10752
  bytes long.
- `50 4c 41 59 50 41 4c 00` -> ASCII `P L A Y P A L` followed by a 0 byte: the name
  `PLAYPAL`, Doom's colour palettes, padded to 8 bytes.

### A negative number in a real map

The map E1M1 in `doom1.wad` stores its corner points (vertices) in a lump named
`VERTEXES`, 4 bytes per vertex: a signed 16-bit x and a signed 16-bit y. The first
vertex's four bytes are:

```text
40 04 a0 f1
```

- x: `40 04` -> reverse `04 40` = `0x0440` = 4 x 256 + 4 x 16 = 1088.
- y: `a0 f1` -> reverse `f1 a0` = `0xF1A0`. The top bit is set, so as a signed 16-bit
  number it is 61856 - 65536 = **-3680**.

The first vertex of E1M1 is at (1088, -3680). Read as unsigned, y would be 61856 and
that corner of the map would be thousands of units away from the rest.

## How kDOOM reads little-endian numbers

kDOOM never relies on the processor's own byte order. It builds each number from its
bytes with arithmetic, so the result is the same on any machine. Two small functions
in `src/wad.c` do this for the whole game:

```c
int wad_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }

int32_t wad_i32(const uint8_t *p) {
  return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                   ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}
```

`[kDOOM src/wad.c:110-115]`. Here is the idea, without the C details (Chapter 3 goes
through every token):

- `p` points at the first byte; `p[0]`, `p[1]`, ... are that byte and the ones after
  it.
- `x << 8` means "shift the bits of x left by 8 places", which is the same as
  multiplying by 256: it moves a byte one byte-position up. `<< 16` moves it two
  positions (x 65536) and `<< 24` three (x 16777216).
- `a | b` combines the bits of `a` and `b`. Because each byte has been moved into its
  own position, nothing overlaps, so here `|` acts just like `+`.

**Worked example: `wad_i32` on bytes 8 to 11 of the header, `B4 B7 3F 00`.**

```text
p[0]        = 0xB4       -> 0x000000B4
p[1] << 8   = 0xB7 << 8  -> 0x0000B700
p[2] << 16  = 0x3F << 16 -> 0x003F0000
p[3] << 24  = 0x00 << 24 -> 0x00000000
OR together              -> 0x003FB7B4 = 4175796
```

**Worked example: `wad_i16` on the vertex y bytes `A0 F1`.**

```text
p[0]       = 0xA0       -> 0x00A0
p[1] << 8  = 0xF1 << 8  -> 0xF100
OR together             -> 0xF1A0 = 61856
(int16_t)               -> -3680
```

The last step, `(int16_t)`, is a **cast**: it says "treat this value as a signed
16-bit number". That turns 61856 into -3680, the "same bits, two meanings" rule from
above. ([Preamble 5](preamble-05-variables-and-types.md) explains casts and the C
rule behind this one.)

kDOOM calls these two functions wherever it reads the WAD. For example, the header
check in `wad_add` uses `wad_i32(buf + 4)` for the lump count and `wad_i32(buf + 8)`
for the directory offset `[kDOOM src/wad.c:122-124]`, and the vertex parser reads x
and y with `wad_i16`:

```c
static void parse_vertex(void *dst, const uint8_t *r) {
  vertex_t *v = dst;
  v->x = (float)wad_i16(r);
  v->y = (float)wad_i16(r + 2);
}
```

`[kDOOM src/map.c:58-62]`. When a 16-bit field must be read as **unsigned** (an index
from 0 to 65535 rather than a coordinate), kDOOM reads it signed and then keeps only
the low 16 bits:

```c
static int u16(const uint8_t *p) { return wad_i16(p) & 0xFFFF; }
```

`[kDOOM src/map.c:50]`. For the bytes `A0 F1`, `wad_i16` gives -3680, and
`-3680 & 0xFFFF` gives back 61856.

## Try it

Make sure you are in your `practice` folder (from Preamble 1):

```sh
cd C:\Users\<you>\Desktop\kDOOM\practice
```

Compile every program with the same command, changing the name:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic bases.c -o bases.exe
```

1. **Decimal and hex.** `%X` in `printf` prints a number in hex (upper-case letters),
   and the `4` and `3` in `%4d` and `%3X` set a minimum width so the columns line up.
   Save as `bases.c`:

   ```c
   #include <stdio.h>

   int main(void) {
     int values[] = {0, 9, 10, 15, 16, 255, 256, 1264};
     for (int i = 0; i < 8; ++i)
       printf("decimal %4d = hex %3X\n", values[i], values[i]);
     printf("0x4F0 is %d\n", 0x4F0);
     printf("0xFF is %d\n", 0xFF);
     return 0;
   }
   ```

   ```sh
   .\bases.exe
   ```

   ```text
   decimal    0 = hex   0
   decimal    9 = hex   9
   decimal   10 = hex   A
   decimal   15 = hex   F
   decimal   16 = hex  10
   decimal  255 = hex  FF
   decimal  256 = hex 100
   decimal 1264 = hex 4F0
   0x4F0 is 1264
   0xFF is 255
   ```

2. **Binary.** `printf` has no binary format, so this program prints the bits one at
   a time, from bit 7 down to bit 0. `(n >> bit) & 1` moves the wanted bit to
   position 0 and keeps only it. Save as `binary.c`:

   ```c
   #include <stdio.h>

   int main(void) {
     int n = 41;
     printf("%d in binary is ", n);
     for (int bit = 7; bit >= 0; --bit)
       printf("%d", (n >> bit) & 1);
     printf("\n");
     return 0;
   }
   ```

   ```text
   41 in binary is 00101001
   ```

   Change `41` to `182` and run it again: it prints `10110110`.

3. **The WAD header.** This program reads the first 12 bytes of `doom1.wad`, prints
   them in hex, and decodes them exactly as `wad_i32` does. Save as `header.c`:

   ```c
   #include <stdint.h>
   #include <stdio.h>

   int main(void) {
     uint8_t h[12];
     FILE *f = fopen("../wad/doom1.wad", "rb");
     if (!f || fread(h, 1, 12, f) != 12) {
       printf("cannot read ../wad/doom1.wad\n");
       return 1;
     }
     fclose(f);
     for (int i = 0; i < 12; ++i)
       printf("%02X ", h[i]);
     printf("\n");
     printf("magic: %c%c%c%c\n", h[0], h[1], h[2], h[3]);
     int32_t count = (int32_t)((uint32_t)h[4] | ((uint32_t)h[5] << 8) |
                               ((uint32_t)h[6] << 16) | ((uint32_t)h[7] << 24));
     int32_t dir = (int32_t)((uint32_t)h[8] | ((uint32_t)h[9] << 8) |
                             ((uint32_t)h[10] << 16) | ((uint32_t)h[11] << 24));
     printf("lump count: %d\n", (int)count);
     printf("directory offset: %d\n", (int)dir);
     return 0;
   }
   ```

   ```text
   49 57 41 44 F0 04 00 00 B4 B7 3F 00 
   magic: IWAD
   lump count: 1264
   directory offset: 4175796
   ```

   (There is a space after the last `00`, because the loop prints one after every
   byte.) `%02X` prints a byte as exactly two hex digits with a leading zero, and
   `%c` prints a number as the character with that ASCII code.

4. **A negative 16-bit number.** Save as `negative.c`:

   ```c
   #include <stdint.h>
   #include <stdio.h>

   int main(void) {
     uint8_t lo = 0xA0, hi = 0xF1;
     int raw = lo | (hi << 8);
     int16_t value = (int16_t)raw;
     printf("bytes A0 F1 -> raw %d (hex %X)\n", raw, raw);
     printf("as a signed 16-bit number: %d\n", value);
     printf("check: %d - 65536 = %d\n", raw, raw - 65536);
     return 0;
   }
   ```

   ```text
   bytes A0 F1 -> raw 61856 (hex F1A0)
   as a signed 16-bit number: -3680
   check: 61856 - 65536 = -3680
   ```

## Checkpoint

You can now:

- say what a bit and a byte are and how many values 8, 16 and 32 bits can hold;
- convert between decimal, binary and hexadecimal by hand;
- read `0x` numbers in C source, and know that one hex digit is four bits;
- find the two's complement pattern of a negative number, and read one back;
- explain little-endian byte order and decode a WAD header from its 12 bytes;
- describe, in words, how `wad_i16` and `wad_i32` build numbers from bytes.

## Exercises

1. Convert binary 11001000 to decimal and to hex.
2. Convert decimal 200 to hex, and 0x7FFF to decimal.
3. What is -1 as a 16-bit two's complement number, in hex?
4. What is the signed 8-bit value of the byte `0x80`? And of `0xFE`?
5. A 32-bit little-endian number is stored as the bytes `00 2A 00 00`. What is it in
   decimal? (It is the size of `PLAYPAL`.)
6. Write the four bytes, in file order, that store the number 4196020 as a
   little-endian 32-bit value. (4196020 = 0x4006B4.)
7. A PWAD's header begins with which four bytes, in hex?
8. What does `0x8001 & 0x7FFF` give? What does it mean for a BSP child number?

## Answers

1. 11001000 = 128 + 64 + 8 = 200. Split into nibbles: `1100 1000` = `C8`, so 0xC8.
2. 200 / 16 = 12 remainder 8, 12 / 16 = 0 remainder 12 (C): 0xC8. 0x7FFF = 7 x 4096
   + 15 x 256 + 15 x 16 + 15 = 28672 + 3840 + 240 + 15 = 32767, the largest signed
   16-bit number.
3. 1 = 0x0001; flip = 0xFFFE; add 1 = 0xFFFF.
4. `0x80` = 10000000 = -128. `0xFE` = 11111110 = -128 + 126 = -2.
5. Reverse: `00 00 2A 00` = 0x2A00 = 2 x 4096 + 10 x 256 = 10752.
6. 0x004006B4 most significant first is `00 40 06 B4`; little-endian reverses it:
   `B4 06 40 00`.
7. `P` = 0x50, `W` = 0x57, `A` = 0x41, `D` = 0x44: `50 57 41 44`.
8. `0x0001`, which is 1. Bit 15 (`0x8000`) was set, so that child is a subsector, and
   removing the flag leaves its index: subsector 1. This is what `render_node` does
   with `n & 0x7FFF` `[kDOOM src/render.c:2261]`.

> **Next:** [Preamble 3 - The Terminal](preamble-03-the-terminal.md)
