# Chapter 3 - wad.c

> **Before you start:** [Chapter 2 - wad.h](chapter-02-wad-h.md)
>
> **Goal:** write the code that reads whole WAD files into memory, builds one table of every lump, and finds lumps by name.
>
> **Files:** `src/wad.c` lines 1-155 (the whole file); example `examples/ch03/main.c` and `examples/ch03/Makefile`

## What you'll build

You will write `src/wad.c`, 155 lines, which keeps every promise made by `wad.h`
(Chapter 2). It has:

- three file-scope variables: the lump table, its length and the number of WAD files;
- four private helper functions: `file_size`, `read_file`, `set_lump`, `add_lumps`;
- the nine public functions declared in `wad.h`.

Then you will build your first program that uses kDOOM code: a console program in
`CHAPTERS/examples/ch03/` that loads `doom1.wad` with `wad_add`, prints its header,
prints its first 20 lumps with their file offsets and sizes, and looks up `PLAYPAL`.
At the end of the chapter you will see its real output.

## New idea: load once, point into the buffer

There are two ways to read data out of a file. You can keep the file open and read a
piece whenever you need it, as id's Doom does: `W_ReadLump` seeks to a lump's position
and reads its bytes every time a lump is loaded [DOOM w_wad.c:456-457]. Or you can
read the whole file into memory once and afterwards only use memory.

kDOOM does the second. `doom1.wad` is 4,196,020 bytes, about 4 megabytes, which is
nothing for a modern computer. Once the file is in one block of memory (the *buffer*),
the position of a lump in the file is also its position in the buffer. A lump record
can therefore hold a plain pointer, `buffer + filepos`, and the rest of kDOOM reads
lump bytes like any array. The buffer is never freed, so these pointers stay valid
until the program ends.

The second idea is the *lump table*: one array of `lump_t` that grows every time a WAD
is added. The IWAD's lumps come first, then each PWAD's. Looking a name up means
walking this array from the end to the start, so the newest WAD wins. That is the same
search order as id's `W_CheckNumForName` [DOOM w_wad.c:376-386].

## Background: the WAD header, byte by byte

Chapter 2 showed the header layout `wadinfo_t` [DOOM w_wad.h:35-42]: a 4-byte
identification, a 4-byte lump count and a 4-byte directory offset. Here are the real
first 12 bytes of `doom1.wad`, as printed by the `xxd` tool (`xxd -l 12 wad/doom1.wad`):

```text
00000000: 4957 4144 f004 0000 b4b7 3f00            IWAD......?.
```

`xxd` prints the bytes in hexadecimal, two digits per byte, grouped in pairs. Written
one byte at a time:

| Offset | Bytes | Field | Decoding | Value |
|--------|-------|-------|----------|-------|
| 0-3 | `49 57 41 44` | identification | ASCII `I`, `W`, `A`, `D` | `IWAD` |
| 4-7 | `f0 04 00 00` | numlumps | `0xf0 + 0x04*256 + 0x00*65536 + 0x00*16777216` = `240 + 1024` | 1264 |
| 8-11 | `b4 b7 3f 00` | infotableofs | `0xb4 + 0xb7*256 + 0x3f*65536 + 0x00*16777216` = `180 + 46848 + 4128768` | 4175796 |

Little-endian means the first byte is worth 1, the second 256 (2 to the 8th), the third
65536 (2 to the 16th) and the fourth 16777216 (2 to the 24th). Multiplying by 256 is
the same as shifting left by 8 bits, which is exactly what `wad_i32` will do.

Now check the numbers against each other. The directory has 1264 entries of 16 bytes:
`1264 * 16 = 20224` bytes. It starts at byte 4175796, so it ends at
`4175796 + 20224 = 4196020`, which is exactly the size of the file. The directory is the
last thing in `doom1.wad`. `wad_add` makes precisely this check (directory end must not
pass the end of the file) before it trusts the numbers.

id's `W_AddFile` does the same reading in three steps: read the header
[DOOM w_wad.c:184], check that the identification is `IWAD` or `PWAD`
[DOOM w_wad.c:185-191], then seek to `infotableofs` and read `numlumps * 16` bytes of
directory [DOOM w_wad.c:196-201]. It then grows its lump table with `realloc`
[DOOM w_wad.c:207] and copies position, size and name from each directory entry
[DOOM w_wad.c:216-222]. kDOOM's `wad_add`, `add_lumps` and `set_lump` follow the same
plan.

## Background: the C library functions used

`wad.c` uses these standard functions. Each is described from the C11 standard.

| Function | Header | What it does |
|----------|--------|--------------|
| `fopen(path, "rb")` | `<stdio.h>` | Opens a file; `"r"` = read, `"b"` = binary (no newline translation). Returns a `FILE *`, or a null pointer on failure [C11 7.21.5.3] |
| `fseek(f, off, whence)` | `<stdio.h>` | Moves the file position: `SEEK_SET` from the start, `SEEK_END` from the end [C11 7.21.9.2] |
| `ftell(f)` | `<stdio.h>` | Returns the current position as a `long`; for a binary stream it is the number of characters from the beginning of the file [C11 7.21.9.4] |
| `fread(buf, size, n, f)` | `<stdio.h>` | Reads up to `n` elements of `size` bytes; returns the number of elements read [C11 7.21.8.1] |
| `fclose(f)` | `<stdio.h>` | Closes the file [C11 7.21.5.1] |
| `malloc(n)` | `<stdlib.h>` | Allocates `n` bytes on the heap, or returns a null pointer [C11 7.22.3.4] |
| `realloc(p, n)` | `<stdlib.h>` | Resizes a heap block, keeping its contents; with `p` a null pointer it behaves like `malloc` [C11 7.22.3.5] |
| `free(p)` | `<stdlib.h>` | Releases a heap block [C11 7.22.3.3] |
| `memcmp(a, b, n)` | `<string.h>` | Compares `n` bytes; returns 0 if all are equal [C11 7.24.4.1] |
| `strcmp(a, b)` | `<string.h>` | Compares two NUL-terminated strings; returns 0 if equal [C11 7.24.4.2] |
| `toupper(c)` | `<ctype.h>` | Converts a lower-case letter to upper case, leaves other characters alone [C11 7.4.2.2] |

## Background: the comma operator

`wad.c` uses the *comma operator* twice to keep functions short. In the expression
`a, b` the left operand `a` is evaluated first, as a void expression (its value is
thrown away), then `b` is evaluated, and the whole expression has the type and value
of `b` [C11 6.5.17]. So `return fclose(f), buf;` first closes the file and then returns
`buf`. This is not the same comma that separates function arguments: in
`f(a, b)` the comma is punctuation. kDOOM uses the comma operator where the code style
(at most 8 lines per function body, Preamble 23) would otherwise need an extra
statement.

## Background: building integers from bytes

`wad_i16` and `wad_i32` turn 2 or 4 bytes into a number. Three C rules make them
correct.

1. **Integer promotion.** A `uint8_t` value used in arithmetic is first converted to
   `int`, because `int` can hold every value of the smaller type [C11 6.3.1.1]. So in
   `p[1] << 8`, the byte `p[1]` becomes an `int` before the shift.
2. **Shifting.** `E1 << E2` shifts `E1` left by `E2` bits. For an unsigned `E1` the
   result is reduced modulo 2 to the power of its width. For a signed `E1`, if the true
   result does not fit, the behaviour is undefined [C11 6.5.7]. `0xff << 8` is 65280,
   which fits in an `int`, so 16-bit reading is safe with `int`. But `0xff << 24` would be
   4278190080, too big for a 32-bit `int`; that is why `wad_i32` converts each byte to
   `uint32_t` before shifting.
3. **Converting to a signed type.** Converting a value to a signed integer type that
   cannot represent it gives an implementation-defined result [C11 6.3.1.3]. GCC, the
   compiler this book uses, wraps around (it keeps the low bits and reads them as two's
   complement). A quick test with this machine's GCC confirms it: `wad_i16` on the
   bytes `ff ff` returns -1, on `18 fc` returns -1000, and `wad_i32` on `00 00 00 80`
   returns -2147483648.

The bitwise OR operator `|` combines the shifted parts; since each part has its bits in
a different byte, OR works like addition here [C11 6.5.12].

## The code

**Listing 3.1 - `src/wad.c` lines 1-28**

```c
/**
 * @file wad.c
 * @brief Implementation of WAD archive loader
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

**Listing 3.2 - `src/wad.c` lines 29-34**

```c

#include "wad.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
```

**Listing 3.3 - `src/wad.c` lines 35-41**

```c

// Every lump from every loaded WAD, in load order.
static lump_t *lumps = NULL;
// Number of entries in `lumps`.
static int num_lumps = 0;
// Number of WAD files loaded.
static int num_files = 0;
```

**Listing 3.4 - `src/wad.c` lines 42-54**

```c

/**
 * @brief Size of an open file in bytes
 *
 * @param f open file, rewound on return
 * @return size in bytes
 */
static long file_size(FILE *f) {
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  return size;
}
```

**Listing 3.5 - `src/wad.c` lines 55-72**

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

**Listing 3.6 - `src/wad.c` lines 73-86**

```c

/**
 * @brief Fill in one lump from its WAD directory entry
 *
 * @param l lump to fill in
 * @param buf whole WAD file
 * @param e 16-byte directory entry
 */
static void set_lump(lump_t *l, const uint8_t *buf, const uint8_t *e) {
  l->data = buf + wad_i32(e);
  l->size = wad_i32(e + 4);
  wad_name(l->name, (const char *)e + 8);
  l->file = num_files;
}
```

**Listing 3.7 - `src/wad.c` lines 87-100**

```c

/**
 * @brief Append the lumps listed in a WAD directory
 *
 * @param buf whole WAD file
 * @param count number of directory entries
 * @param dir byte offset of the directory
 */
static void add_lumps(const uint8_t *buf, int32_t count, int32_t dir) {
  lumps = realloc(lumps, sizeof(lump_t) * (size_t)(num_lumps + count));
  for (int i = 0; i < count; ++i)
    set_lump(&lumps[num_lumps++], buf, buf + dir + i * 16);
  ++num_files;
}
```

**Listing 3.8 - `src/wad.c` lines 101-108**

```c

void wad_name(char out[9], const char *in) {
  int i = 0;
  for (; i < 8 && in[i]; ++i)
    out[i] = (char)toupper((unsigned char)in[i]);
  for (; i < 9; ++i)
    out[i] = 0;
}
```

**Listing 3.9 - `src/wad.c` lines 109-110**

```c

int wad_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }
```

**Listing 3.10 - `src/wad.c` lines 111-115**

```c

int32_t wad_i32(const uint8_t *p) {
  return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                   ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}
```

**Listing 3.11 - `src/wad.c` lines 116-126**

```c

bool wad_add(const char *path) {
  long size = 0;
  uint8_t *buf = read_file(path, &size);
  if (!buf || size < 12 || memcmp(buf + 1, "WAD", 3) != 0)
    return false;
  if (wad_i32(buf + 4) < 0 || wad_i32(buf + 8) + wad_i32(buf + 4) * 16L > size)
    return false;
  add_lumps(buf, wad_i32(buf + 4), wad_i32(buf + 8));
  return true;
}
```

**Listing 3.12 - `src/wad.c` lines 127-135**

```c

int wad_find(const char *name) {
  char key[9];
  wad_name(key, name);
  for (int i = num_lumps - 1; i >= 0; --i)
    if (memcmp(lumps[i].name, key, 9) == 0)
      return i;
  return -1;
}
```

**Listing 3.13 - `src/wad.c` lines 136-144**

```c

int wad_find_in(const char *name, int file) {
  char key[9];
  wad_name(key, name);
  for (int i = num_lumps - 1; i >= 0; --i)
    if (lumps[i].file == file && memcmp(lumps[i].name, key, 9) == 0)
      return i;
  return -1;
}
```

**Listing 3.14 - `src/wad.c` lines 145-151**

```c

const lump_t *wad_map_lump(int marker, const char *name) {
  for (int i = marker + 1; i < num_lumps && i <= marker + 11; ++i)
    if (strcmp(lumps[i].name, name) == 0)
      return &lumps[i];
  return NULL;
}
```

**Listing 3.15 - `src/wad.c` lines 152-155**

```c

const lump_t *wad_lump(int index) { return &lumps[index]; }

int wad_count(void) { return num_lumps; }
```

## Line by line

### The license header (lines 1-28)

```c
/**
 * @file wad.c
 * @brief Implementation of WAD archive loader
 * @author Kevin Thomas
 * @date 2026
```

A Doxygen comment (Chapter 2 explained `/**`, `@file`, `@brief`, `@author`, `@date`).
`@file wad.c` names this file; `@brief` says it is the implementation of the WAD
loader, that is, the code behind the promises of `wad.h`.

```c
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
```

The MIT License, word for word the same as in `wad.h`: the copyright line, the
permission to use, copy, modify and distribute, the condition that the notice stays,
and the "as is" disclaimer. Every kDOOM source file carries it.

```c
 */
```

Closes the comment.

### The includes (lines 29-34)

```c

#include "wad.h"
```

A blank line, then `#include "wad.h"`. A `.c` file includes its own header first. That
gives it the `lump_t` type and the prototypes, and it lets the compiler check that each
function defined below matches its promise: if `wad.c` defined `wad_find` with a
different return type, the compiler would report a conflict. The quotes make the
preprocessor search the folder of `wad.c` first [C11 6.10.2].

```c
#include <ctype.h>
```

`<ctype.h>` declares `toupper`, used by `wad_name` [C11 7.4].

```c
#include <stdio.h>
```

`<stdio.h>` declares `FILE`, `fopen`, `fseek`, `ftell`, `fread`, `fclose`, `SEEK_SET`
and `SEEK_END` [C11 7.21].

```c
#include <stdlib.h>
```

`<stdlib.h>` declares `malloc`, `realloc` and `free` [C11 7.22.3], and `NULL`.

```c
#include <string.h>
```

`<string.h>` declares `memcmp` and `strcmp` [C11 7.24.4]. The system headers are in
alphabetical order, a habit that makes a missing one easy to spot.

### The file-scope variables (lines 35-41)

```c

// Every lump from every loaded WAD, in load order.
static lump_t *lumps = NULL;
```

A blank line, the comment, then the lump table. `lumps` is a pointer to the first
element of a heap array of `lump_t`, one element per lump of every loaded WAD, in load
order.

`static` at file scope gives the variable *internal linkage*: the name is visible only
inside `wad.c` [C11 6.2.2]. No other file can touch `lumps` directly; they must go
through `wad_lump` and `wad_count`. A variable declared outside any function also has
*static storage duration*: it exists for the whole run of the program [C11 6.2.4].

`= NULL` starts it as a null pointer: no array yet. (A static object without an
initializer would be a null pointer anyway [C11 6.7.9], but kDOOM writes the value to
be explicit.) Starting at `NULL` matters because `realloc(NULL, n)` behaves like
`malloc(n)` [C11 7.22.3.5], so the first `wad_add` can grow the table with the same
code as every later one.

```c
// Number of entries in `lumps`.
static int num_lumps = 0;
```

`num_lumps` counts the entries in `lumps`. It starts at 0. With `doom1.wad` loaded it
becomes 1264.

```c
// Number of WAD files loaded.
static int num_files = 0;
```

`num_files` counts the WAD files loaded so far. While a WAD is being added it is also
that WAD's number: the IWAD is file 0, the first PWAD file 1. `set_lump` copies it into
`lump_t.file`.

### file_size (lines 42-54)

```c

/**
 * @brief Size of an open file in bytes
 *
 * @param f open file, rewound on return
 * @return size in bytes
 */
```

A blank line, then the Doxygen comment of a `static` function. Public functions are
documented in the header; `static` (private) ones are documented here, above their
definition. The comment says what the function returns and that the file is
*rewound* (its position set back to the start) when it returns.

```c
static long file_size(FILE *f) {
```

`static long file_size(FILE *f) {` defines a function private to this file (`static`
on a function also gives internal linkage [C11 6.2.2]). It takes `f`, a pointer to an
open file (`FILE` is the standard library's type for an open stream [C11 7.21.1]),
and returns a `long`, the type `ftell` returns.

```c
  fseek(f, 0, SEEK_END);
```

`fseek(f, 0, SEEK_END);` moves the file position to 0 bytes from the end of the file.
The standard allows a binary stream not to support `SEEK_END` meaningfully
[C11 7.21.9.2], but on Windows and on the usual Linux and macOS C libraries it works,
and the example at the end of this chapter shows it working on `doom1.wad`.

```c
  long size = ftell(f);
```

`long size = ftell(f);` reads the position, which is now the end. For a binary stream
the position is the number of characters (bytes) from the beginning [C11 7.21.9.4], so
`size` is the file size: 4196020 for `doom1.wad`.

```c
  fseek(f, 0, SEEK_SET);
```

`fseek(f, 0, SEEK_SET);` moves back to byte 0 so the caller can read the file from the
start.

```c
  return size;
}
```

Return the size and close the function body. No return values are checked here: if
the file is a normal file that `fopen` could open, these calls succeed.

### read_file (lines 55-72)

```c

/**
 * @brief Read a whole file into a heap buffer
 *
 * @param path file system path
 * @param size receives the file size in bytes
 * @return heap buffer (never freed, lumps point into it) or NULL on failure
 */
```

A blank line and the comment. `@param size receives the file size` means `size` is an
*output parameter*: the caller passes the address of its own variable and the function
writes into it. The `@return` line warns that the buffer is never freed, because the
lumps point into it.

```c
static uint8_t *read_file(const char *path, long *size) {
```

The function returns `uint8_t *`, a pointer to bytes. `const char *path` is the file
name; `long *size` is the address where the size is stored.

```c
  FILE *f = fopen(path, "rb");
```

`FILE *f = fopen(path, "rb");` opens the file for reading in binary mode. `"r"` means
read; `"b"` means binary [C11 7.21.5.3]. In a text stream the library may add, alter or
delete characters to follow the system's conventions for text, while data read from a
binary stream is exactly the data in the file [C11 7.21.2]. A WAD is binary data, so it
must be opened with `"b"`. If the file cannot be opened, `fopen` returns a null
pointer [C11 7.21.5.3].

```c
  if (!f)
    return NULL;
```

`if (!f)` is true when `f` is a null pointer (`!` of a null pointer is 1). Then there is
nothing to read and the function returns `NULL`. In kDOOM style a single-statement
`if` body has no braces and sits on its own indented line.

```c
  *size = file_size(f);
```

`*size = file_size(f);` stores the size in the caller's variable. `*size` means "the
object `size` points to" [C11 6.5.3.2].

```c
  uint8_t *buf = malloc((size_t)*size + 1);
```

`uint8_t *buf = malloc((size_t)*size + 1);` allocates one block big enough for the
whole file plus one byte. `(size_t)` converts the `long` to `size_t`, the unsigned type
`malloc` takes [C11 7.19]. The `+ 1` means the request is never 0 bytes even for an
empty file; for a size of zero, `malloc` may return a null pointer
[C11 7.22.3], which would look like an out-of-memory failure. The extra byte is never
used for data. `malloc` returns a `void *`, which C converts to `uint8_t *` without a
cast [C11 6.5.16.1].

```c
  if (buf && fread(buf, 1, (size_t)*size, f) != (size_t)*size)
```

Two conditions joined by `&&`. The right side runs only if the left side is true
[C11 6.5.13], so `fread` is only called when `buf` is not a null pointer.
`fread(buf, 1, (size_t)*size, f)` reads `*size` elements of 1 byte each into `buf` and
returns how many it read [C11 7.21.8.1]. If that count differs from the file size, the
read failed part way.

```c
    buf = (free(buf), NULL);
```

On a short read: `(free(buf), NULL)` is a comma expression. It first frees the block
(`free` returns nothing, which is allowed on the left of a comma, because the left
operand is evaluated as a void expression [C11 6.5.17]) and then has the value `NULL`,
which is assigned to `buf`. One line both releases the memory and marks failure.

```c
  return fclose(f), buf;
}
```

`return fclose(f), buf;` closes the file (on every path that opened it) and returns
`buf`, which is either the full file or `NULL`. Again the comma operator: `fclose` runs
first, then `buf` is the value returned [C11 6.5.17].

### set_lump (lines 73-86)

```c

/**
 * @brief Fill in one lump from its WAD directory entry
 *
 * @param l lump to fill in
 * @param buf whole WAD file
 * @param e 16-byte directory entry
 */
```

A blank line and the comment. `e` is one 16-byte directory entry, laid out as id's
`filelump_t` [DOOM w_wad.h:45-51]: bytes 0-3 `filepos`, bytes 4-7 `size`, bytes 8-15
`name`.

```c
static void set_lump(lump_t *l, const uint8_t *buf, const uint8_t *e) {
```

`lump_t *l` is the table slot to fill. `buf` is the start of the whole file in memory.
`e` points to the directory entry inside `buf`.

```c
  l->data = buf + wad_i32(e);
```

`l->data = buf + wad_i32(e);` reads `filepos` and adds it to `buf`. Adding an integer
`n` to a pointer moves it `n` elements forward [C11 6.5.6]; here the elements are bytes.
For `PLAYPAL`, `filepos` is 12, so `data` points 12 bytes into the buffer, right after
the header. `->` reaches a member through a pointer: `l->data` means `(*l).data`
[C11 6.5.2.3].

```c
  l->size = wad_i32(e + 4);
```

`l->size = wad_i32(e + 4);` reads the 4 bytes of `size`: 10752 for `PLAYPAL`.

```c
  wad_name(l->name, (const char *)e + 8);
```

`wad_name(l->name, (const char *)e + 8);` copies the 8 name bytes, upper-cased and
zero-padded, into the 9-byte `name`. The cast `(const char *)` turns the byte pointer
into a character pointer, which `wad_name` expects. A cast binds more tightly than `+`,
so the cast happens first and then `+ 8` moves 8 characters forward to the name field
[C11 6.5.4, 6.5.6].

```c
  l->file = num_files;
}
```

`l->file = num_files;` records which WAD this lump came from. `num_files` is only
increased after all lumps of the WAD have been added (line 99), so every lump of the
first WAD gets 0. The brace ends the function.

### add_lumps (lines 87-100)

```c

/**
 * @brief Append the lumps listed in a WAD directory
 *
 * @param buf whole WAD file
 * @param count number of directory entries
 * @param dir byte offset of the directory
 */
```

A blank line and the comment: append the lumps of one WAD's directory. `count` is
`numlumps` from the header, `dir` is `infotableofs`.

```c
static void add_lumps(const uint8_t *buf, int32_t count, int32_t dir) {
```

The function takes the buffer, the number of entries and the directory offset.

```c
  lumps = realloc(lumps, sizeof(lump_t) * (size_t)(num_lumps + count));
```

`lumps = realloc(lumps, sizeof(lump_t) * (size_t)(num_lumps + count));` grows the
table so it has room for the old lumps plus the new ones. `realloc` keeps the existing
contents (up to the smaller of the old and new size) and may move the block, returning
its new address [C11 7.22.3.5]. The first time, `lumps` is `NULL` and `realloc` acts
like `malloc`. `sizeof(lump_t)` is the size of one element in bytes (32 with this
compiler, Chapter 2) [C11 6.5.3.4]. For `doom1.wad`: `32 * (0 + 1264) = 40448` bytes.

The result is not checked. If memory ran out, `realloc` would return a null pointer and
the next line would crash. For a table of a few thousand entries this does not happen
in practice, and kDOOM accepts that to stay short. id's code does check and stops with
an error [DOOM w_wad.c:209-210].

```c
  for (int i = 0; i < count; ++i)
    set_lump(&lumps[num_lumps++], buf, buf + dir + i * 16);
```

A `for` loop over every directory entry, `i` from 0 to `count - 1` [C11 6.8.5.3].
`buf + dir + i * 16` is the address of entry `i`: the directory starts at `dir`, and
each entry is 16 bytes. For `i = 0` in `doom1.wad` that is byte 4175796.

`&lumps[num_lumps++]` is the address of the next free slot. `num_lumps++` is a postfix
increment: the expression has the old value, and the variable is increased afterwards
[C11 6.5.2.4]. So slot 0 is filled first, and after the loop `num_lumps` has grown by
`count`. This is the same as id's loop, which walks `lump_p` and `fileinfo` together
[DOOM w_wad.c:216-222].

```c
  ++num_files;
}
```

`++num_files;` counts this WAD as loaded, so the next WAD's lumps get the next file
number. A prefix `++` increases the variable; here the value of the expression is not
used, so prefix and postfix would do the same [C11 6.5.3.1].

### wad_name (lines 101-108)

```c

void wad_name(char out[9], const char *in) {
```

A blank line, then the definition of the public function `wad_name`. It has no
Doxygen comment here because public functions are documented in `wad.h`. It is not
`static`, so it has external linkage and other files can call it [C11 6.2.2].

```c
  int i = 0;
```

`int i = 0;` is declared before the loops because both loops share it: the second loop
continues where the first stopped.

```c
  for (; i < 8 && in[i]; ++i)
```

`for (; i < 8 && in[i]; ++i)` has an empty first clause (the start value is already
set). It runs while fewer than 8 characters have been copied *and* the current
character is not the zero byte. Because `&&` evaluates its right side only when the
left side is true [C11 6.5.13], `in[8]` is never read, which is important for an 8-byte
name with no terminator such as `COLORMAP` straight from the directory.

```c
    out[i] = (char)toupper((unsigned char)in[i]);
```

`out[i] = (char)toupper((unsigned char)in[i]);` copies one character in upper case.
`toupper` requires its argument to be representable as an `unsigned char` or equal to
`EOF` [C11 7.4]. A plain `char` may be signed, and a byte above 127 would then be a
negative number, so the code converts to `unsigned char` first. `toupper` returns an
`int`; `(char)` converts it back for storage [C11 7.4.2.2].

Example: `wad_name(out, "e1m1")` copies `E`, `1`, `M`, `1` and stops at `i = 4`
because `in[4]` is the string's zero byte.

```c
  for (; i < 9; ++i)
    out[i] = 0;
}
```

The second loop fills every remaining byte up to and including `out[8]` with 0. For
`"e1m1"` it writes `out[4]` through `out[8]`. The result always has exactly 9 bytes, all
zeros after the name. That is what makes the 9-byte `memcmp` in `wad_find` a correct
name comparison: two normalized names are equal exactly when all 9 bytes are equal.

### wad_i16 (lines 109-110)

```c

int wad_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }
```

A blank line, then a whole function on one line. The style allows this for a body that
is a single `return` statement.

`p[0] | (p[1] << 8)`: `p[0]` is the low byte and `p[1]` the high byte. Both are
promoted to `int` [C11 6.3.1.1]; `p[1] << 8` moves the high byte up 8 bits
[C11 6.5.7]; `|` puts the two together [C11 6.5.12]. The result is a number from 0 to
65535.

`(int16_t)( ... )` converts that number to a signed 16-bit value. Numbers up to 32767
stay the same. Numbers from 32768 to 65535 do not fit; the result is
implementation-defined [C11 6.3.1.3], and GCC wraps, giving the value minus 65536.
Finally the `int16_t` is converted to the return type `int`, which keeps the value.

Worked example: bytes `18 fc`. `0x18 | (0xfc << 8) = 24 | 64512 = 64536`. As
`int16_t` this is `64536 - 65536 = -1000`. So a map vertex stored as `18 fc` has
coordinate -1000.

### wad_i32 (lines 111-115)

```c

int32_t wad_i32(const uint8_t *p) {
```

A blank line and the definition, which returns `int32_t`.

```c
  return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                   ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
```

Each byte is first converted to `uint32_t`, then shifted into its place: byte 0 by 0
bits, byte 1 by 8, byte 2 by 16, byte 3 by 24. Shifting an unsigned value is always
defined [C11 6.5.7]; shifting the `int` produced by promotion by 24 bits could overflow
when the byte is 128 or more, which would be undefined. The four parts are joined with
`|`. The outer `(int32_t)` converts the unsigned 32-bit result to signed; values of
2147483648 and above wrap to negative numbers with GCC [C11 6.3.1.3].

The expression is split over two lines because kDOOM keeps lines to 80 characters; the
second line is indented to line up with the inside of the parenthesis.

Worked example with the header's `infotableofs` bytes `b4 b7 3f 00`:
`0xb4 | 0xb7 << 8 | 0x3f << 16 | 0x00 << 24 = 180 | 46848 | 4128768 | 0 = 4175796`.

```c
}
```

The end of the function.

### wad_add (lines 116-126)

```c

bool wad_add(const char *path) {
```

A blank line and the definition of `wad_add(const char *path)`, which returns `bool`.

```c
  long size = 0;
  uint8_t *buf = read_file(path, &size);
```

`long size = 0;` makes the variable `read_file` will fill; its address `&size` is
passed so the function can write into it [C11 6.5.3.2]. `buf` receives the whole file
or `NULL`.

```c
  if (!buf || size < 12 || memcmp(buf + 1, "WAD", 3) != 0)
    return false;
```

Three reasons to give up, joined by `||`, which stops at the first true one
[C11 6.5.14]:

- `!buf`: the file could not be read.
- `size < 12`: the file is too short to hold a header.
- `memcmp(buf + 1, "WAD", 3) != 0`: bytes 1, 2 and 3 are not `W`, `A`, `D`. Byte 0
  is not checked, so both `IWAD` and `PWAD` pass. (So would any other first letter;
  id's code accepts only `IWAD` and `PWAD` [DOOM w_wad.c:185-191].)

If any is true, `wad_add` returns `false`. If the file was read but rejected, its buffer
is not freed; the program reports the error and does not use it.

```c
  if (wad_i32(buf + 4) < 0 || wad_i32(buf + 8) + wad_i32(buf + 4) * 16L > size)
    return false;
```

Two sanity checks on the header numbers before they are used:

- `wad_i32(buf + 4) < 0`: a negative lump count is impossible.
- `wad_i32(buf + 8) + wad_i32(buf + 4) * 16L > size`: the directory (`numlumps`
  entries of 16 bytes starting at `infotableofs`) must end inside the file. The suffix
  `L` makes `16L` a `long` constant [C11 6.4.4.1], so the arithmetic is done in `long`
  (with this compiler `long` is 32 bits on Windows, like `int`, so it only matters on
  systems where `long` is wider). For `doom1.wad`: `4175796 + 1264 * 16 = 4196020`, which
  is not greater than the file size 4196020, so the check passes.

The individual lumps' `filepos` and `size` are not checked against the file size; a
damaged WAD could make a lump point outside the buffer.

```c
  add_lumps(buf, wad_i32(buf + 4), wad_i32(buf + 8));
```

`add_lumps(buf, wad_i32(buf + 4), wad_i32(buf + 8));` appends every directory entry to
the lump table: count 1264, directory at 4175796.

```c
  return true;
}
```

Success. The buffer `buf` is deliberately kept: every new `lump_t.data` points into
it.

### wad_find (lines 127-135)

```c

int wad_find(const char *name) {
```

A blank line, then `wad_find(const char *name)`, returning a lump index.

```c
  char key[9];
  wad_name(key, name);
```

`char key[9];` is a local array; `wad_name(key, name);` fills it with the normalized
name. `wad_find("playpal")` searches for `PLAYPAL` followed by two zero bytes. This
mirrors id's code, which copies the name into a 9-byte buffer and upper-cases it
[DOOM w_wad.c:364-370].

```c
  for (int i = num_lumps - 1; i >= 0; --i)
```

The loop starts at the last lump (`num_lumps - 1`) and counts down to 0 with `--i`.
Searching from the end means a lump from a later WAD is found before one from an
earlier WAD: the "newest wins" rule. id's loop does the same, walking `lump_p`
backwards from `lumpinfo + numlumps` [DOOM w_wad.c:377-386].

```c
    if (memcmp(lumps[i].name, key, 9) == 0)
      return i;
```

`memcmp(lumps[i].name, key, 9) == 0` is true when all 9 bytes match [C11 7.24.4.1].
Both names are normalized, so this is an exact, case-insensitive name match. The index
is returned at once.

```c
  return -1;
}
```

No lump matched: return -1, the "not found" value promised in `wad.h`.

### wad_find_in (lines 136-144)

```c

int wad_find_in(const char *name, int file) {
  char key[9];
  wad_name(key, name);
  for (int i = num_lumps - 1; i >= 0; --i)
```

The same start as `wad_find`: normalize the name, loop backwards over every lump.

```c
    if (lumps[i].file == file && memcmp(lumps[i].name, key, 9) == 0)
      return i;
```

One extra condition: `lumps[i].file == file` comes first, so `memcmp` only runs for
lumps of the requested WAD [C11 6.5.13]. The result is the last lump with that name in
that one file.

```c
  return -1;
}
```

Not found in that file: -1.

### wad_map_lump (lines 145-151)

```c

const lump_t *wad_map_lump(int marker, const char *name) {
```

A blank line and the definition: a marker index and a lump name in, a pointer to a
lump record out.

```c
  for (int i = marker + 1; i < num_lumps && i <= marker + 11; ++i)
```

The loop starts at the lump right after the marker, `marker + 1`, and continues while
two things hold: `i < num_lumps` (never run off the end of the table) and
`i <= marker + 11` (at most 11 lumps after the marker). For `E1M1` in `doom1.wad`, the
marker is lump 6, so lumps 7 to 17 are searched: `THINGS` (7) up to `BLOCKMAP` (16),
plus lump 17, which is already the next marker `E1M2`. (The example output below shows
these exact indices.)

```c
    if (strcmp(lumps[i].name, name) == 0)
      return &lumps[i];
```

`strcmp(lumps[i].name, name) == 0` compares the stored name with `name` as strings
[C11 7.24.4.2]. Unlike `wad_find`, the name is not normalized first, so the caller must
pass it in upper case; every caller in kDOOM passes a literal such as `"LINEDEFS"`.
`&lumps[i]` is the address of the matching element [C11 6.5.3.2].

```c
  return NULL;
}
```

No match within the window: return `NULL`. `map.c` treats a missing `SSECTORS` or
`NODES` as "this map cannot be loaded".

### wad_lump and wad_count (lines 152-155)

```c

const lump_t *wad_lump(int index) { return &lumps[index]; }
```

A blank line, then `wad_lump`: return the address of element `index`. `lumps[index]` is
the same as `*(lumps + index)` [C11 6.5.2.1], and `&` takes its address. There is no
range check; callers pass indices they got from `wad_find` or from a loop up to
`wad_count()`.

```c

int wad_count(void) { return num_lumps; }
```

A blank line and `wad_count`: return `num_lumps`. Together with `wad_lump` it lets
other modules walk every lump (for example `gfx.c` searching for every `TEXTURE1`
lump) without seeing the `static` table itself.

## Try it: list the lumps of doom1.wad

The example program lives in `CHAPTERS/examples/ch03/`. It is not part of kDOOM; it
compiles `src/wad.c` together with its own `main.c`. `wad.c` needs nothing from the rest
of kDOOM and no raylib, so no stubs are needed.

### The example's main.c

The whole file:

```c
/**
 * @file main.c
 * @brief Chapter 3 example: print the header and directory of a WAD
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "wad.h"
#include <stdio.h>

// WAD loaded when no path is given on the command line.
#define DEFAULT_WAD "../../../wad/doom1.wad"
// Number of directory entries to print.
#define SHOW 20

/**
 * @brief Read bytes from a file at a byte offset
 *
 * @param path file system path
 * @param pos byte offset from the start of the file
 * @param out destination buffer
 * @param n number of bytes to read
 * @return true if all n bytes were read
 */
static bool read_at(const char *path, long pos, uint8_t *out, size_t n) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  bool ok = fseek(f, pos, SEEK_SET) == 0 && fread(out, 1, n, f) == n;
  return fclose(f), ok;
}

/**
 * @brief Print the three fields of a 12-byte WAD header
 *
 * @param h header bytes
 */
static void print_header(const uint8_t *h) {
  printf("identification: %.4s\n", (const char *)h);
  printf("numlumps:       %d\n", (int)wad_i32(h + 4));
  printf("infotableofs:   %d\n", (int)wad_i32(h + 8));
}

/**
 * @brief Print one directory entry: index, name, file offset and size
 *
 * @param path WAD path, to read the 16-byte entry for its file offset
 * @param dir byte offset of the directory
 * @param i lump index
 */
static void print_lump(const char *path, int32_t dir, int i) {
  uint8_t e[16];
  const lump_t *l = wad_lump(i);
  if (!read_at(path, dir + i * 16L, e, sizeof(e)))
    return;
  printf("%5d  %-8s  %10d  %8d\n", i, l->name, (int)wad_i32(e), (int)l->size);
}

/**
 * @brief Print the first SHOW lumps as a table
 *
 * @param path WAD path
 * @param dir byte offset of the directory
 */
static void print_table(const char *path, int32_t dir) {
  printf("\nindex  name          offset      size\n");
  for (int i = 0; i < SHOW && i < wad_count(); ++i)
    print_lump(path, dir, i);
  printf("\n");
}

/**
 * @brief Look a lump up by name and print the result
 *
 * @param name lump name
 */
static void print_find(const char *name) {
  int i = wad_find(name);
  if (i < 0)
    printf("wad_find(\"%s\") = -1 (not found)\n", name);
  else
    printf("wad_find(\"%s\") = %d, size %d bytes\n", name, i,
           (int)wad_lump(i)->size);
}

/**
 * @brief Program entry point
 *
 * @param argc argument count
 * @param argv arguments; argv[1] is an optional WAD path
 * @return 0 on success, 1 if the WAD cannot be loaded
 */
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : DEFAULT_WAD;
  uint8_t h[12];
  if (!read_at(path, 0, h, sizeof(h)) || !wad_add(path))
    return fprintf(stderr, "cannot load %s\n", path), 1;
  print_header(h);
  print_table(path, wad_i32(h + 8));
  print_find("PLAYPAL");
  return 0;
}
```

Walking through it:

```c
/**
 * @file main.c
 * @brief Chapter 3 example: print the header and directory of a WAD
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
```

The same Doxygen file comment and MIT License as every kDOOM file. The example follows
the kDOOM code style so you practise it from the start.

```c

#include "wad.h"
#include <stdio.h>
```

`#include "wad.h"` gives the program `lump_t` and the WAD functions. The file is in
`../../../src`, which the Makefile passes to GCC with `-I`, so the quotes find it there.
`<stdio.h>` declares `printf`, `fprintf`, `fopen` and the other file functions.

```c

// WAD loaded when no path is given on the command line.
#define DEFAULT_WAD "../../../wad/doom1.wad"
// Number of directory entries to print.
#define SHOW 20
```

Two macros [C11 6.10.3]. `DEFAULT_WAD` is the WAD used when you give no path: from
`CHAPTERS/examples/ch03`, three folders up is the project root, then `wad/doom1.wad`.
`SHOW` is the number of directory entries printed.

```c

/**
 * @brief Read bytes from a file at a byte offset
 *
 * @param path file system path
 * @param pos byte offset from the start of the file
 * @param out destination buffer
 * @param n number of bytes to read
 * @return true if all n bytes were read
 */
static bool read_at(const char *path, long pos, uint8_t *out, size_t n) {
```

`read_at` reads `n` bytes starting at byte `pos` of a file. The program needs it
because `wad.c` keeps neither the header nor the file offsets: a `lump_t` stores a
pointer into a buffer that `wad.c` keeps private, so the honest way to show the real
file offsets is to read the header and the directory entries from the file again.

```c
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
```

Open the file in binary mode; on failure return `false`.

```c
  bool ok = fseek(f, pos, SEEK_SET) == 0 && fread(out, 1, n, f) == n;
```

`fseek(f, pos, SEEK_SET) == 0` moves to byte `pos` (it returns 0 on success
[C11 7.21.9.2]); only then `fread` reads `n` single bytes. `ok` is `true` only if both
worked and all `n` bytes arrived.

```c
  return fclose(f), ok;
}
```

Close the file and return `ok`, with the comma operator as in `read_file`.

```c

/**
 * @brief Print the three fields of a 12-byte WAD header
 *
 * @param h header bytes
 */
static void print_header(const uint8_t *h) {
```

`print_header` gets the 12 header bytes.

```c
  printf("identification: %.4s\n", (const char *)h);
```

`%.4s` prints a string but at most 4 characters: the precision `.4` limits how many
characters `%s` writes [C11 7.21.6.1]. The identification has no zero byte after it, so
without the precision `printf` would keep going into the next bytes.

```c
  printf("numlumps:       %d\n", (int)wad_i32(h + 4));
  printf("infotableofs:   %d\n", (int)wad_i32(h + 8));
}
```

The lump count and the directory offset, decoded with `wad_i32` exactly as `wad_add`
decodes them. The `(int)` casts match the `%d` conversion, which expects an `int`.

```c

/**
 * @brief Print one directory entry: index, name, file offset and size
 *
 * @param path WAD path, to read the 16-byte entry for its file offset
 * @param dir byte offset of the directory
 * @param i lump index
 */
static void print_lump(const char *path, int32_t dir, int i) {
  uint8_t e[16];
  const lump_t *l = wad_lump(i);
```

`print_lump` prints one table row. `e` will hold the 16-byte directory entry; `l` is
kDOOM's record for the same lump.

```c
  if (!read_at(path, dir + i * 16L, e, sizeof(e)))
    return;
```

Read entry `i` from the file: it is at `dir + i * 16`. If the read fails, print nothing.

```c
  printf("%5d  %-8s  %10d  %8d\n", i, l->name, (int)wad_i32(e), (int)l->size);
}
```

Print the index in 5 columns (`%5d`), the name from `lump_t.name` left-aligned in 8
columns (`%-8s`), the file offset decoded from the first 4 bytes of the entry in 10
columns, and the size from `lump_t.size` in 8 columns [C11 7.21.6.1]. Name and size come
from kDOOM's table; the offset comes from the file, because the table does not keep it.

```c

/**
 * @brief Print the first SHOW lumps as a table
 *
 * @param path WAD path
 * @param dir byte offset of the directory
 */
static void print_table(const char *path, int32_t dir) {
  printf("\nindex  name          offset      size\n");
  for (int i = 0; i < SHOW && i < wad_count(); ++i)
    print_lump(path, dir, i);
  printf("\n");
}
```

`print_table` prints a heading, then rows for lumps 0 to 19 (or fewer if the WAD has
fewer lumps), then an empty line.

```c

/**
 * @brief Look a lump up by name and print the result
 *
 * @param name lump name
 */
static void print_find(const char *name) {
  int i = wad_find(name);
  if (i < 0)
    printf("wad_find(\"%s\") = -1 (not found)\n", name);
  else
    printf("wad_find(\"%s\") = %d, size %d bytes\n", name, i,
           (int)wad_lump(i)->size);
}
```

`print_find` calls `wad_find` and prints either the "not found" message or the index and
the size from `wad_lump(i)->size`.

```c

/**
 * @brief Program entry point
 *
 * @param argc argument count
 * @param argv arguments; argv[1] is an optional WAD path
 * @return 0 on success, 1 if the WAD cannot be loaded
 */
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : DEFAULT_WAD;
  uint8_t h[12];
```

`main` is where every C program starts [C11 5.1.2.2.1]. `argc` is the number of
command-line arguments including the program name; `argv[1]` is the first real
argument. The conditional operator `?:` picks `argv[1]` if there is one, else the
default path [C11 6.5.15]. `h` will hold the header.

```c
  if (!read_at(path, 0, h, sizeof(h)) || !wad_add(path))
    return fprintf(stderr, "cannot load %s\n", path), 1;
```

Read the header bytes and then load the WAD into kDOOM's table. If either fails, print a
message to the error stream `stderr` and return 1, a failing exit status. The comma
operator once more lets the `return` both print and give a value.

```c
  print_header(h);
  print_table(path, wad_i32(h + 8));
  print_find("PLAYPAL");
  return 0;
}
```

Print the header, the first 20 directory entries (using the directory offset from the
header) and the `PLAYPAL` lookup, then return 0 for success.

### The example's Makefile

```make
# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build the Chapter 3 example of the kDOOM book with GCC.
#
# BRIEF:
# Compiles kDOOM's src/wad.c together with main.c into one console
# program that prints the header and the first lumps of a WAD file
# and looks up PLAYPAL. No raylib is needed.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================

# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# kDOOM source folder
SRCDIR := ../../../src

# Sources and header dependencies
SRC := main.c $(SRCDIR)/wad.c
HEADERS := $(SRCDIR)/wad.h

# Default WAD for the run target
IWAD ?= ../../../wad/doom1.wad

# Executable and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := ch03.exe
  RUN := $(BIN)
  CLEAN := if exist $(BIN) del /Q $(BIN)
else
  BIN := ch03
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif

# Phony targets
.PHONY: all clean run

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) -I$(SRCDIR) $(SRC) -o $(BIN)

# Run target
run: $(BIN)
	$(RUN) $(IWAD)

# Clean target
clean:
	$(CLEAN)
```

It follows the kDOOM `Makefile` from Chapter 1: the banner comment, `CC` and `CFLAGS`
(the same warnings, without `-D_USE_MATH_DEFINES` because no maths is used), a
`SRCDIR` variable pointing at kDOOM's `src/` folder, `SRC` listing the two `.c` files,
`HEADERS` so a change to `wad.h` triggers a rebuild, `IWAD` for the `run` target, and
the same Windows/other split for the executable name and the `clean` command. Recipe
lines start with a tab character. The compile rule adds `-I$(SRCDIR)` so
`#include "wad.h"` in `main.c` finds the header. No raylib flags appear: this program
uses only the C library.

### Build and run

From the project root:

```sh
cd CHAPTERS/examples/ch03
make
make run
```

`make` prints the compile command and nothing else (no warnings):

```text
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -I../../../src main.c ../../../src/wad.c -o ch03.exe
```

`make run` runs `ch03.exe ../../../wad/doom1.wad` and prints this (real output):

```text
identification: IWAD
numlumps:       1264
infotableofs:   4175796

index  name          offset      size
    0  PLAYPAL           12     10752
    1  COLORMAP       10764      8704
    2  ENDOOM         19468      4000
    3  DEMO1          23468     20118
    4  DEMO2          43588     15358
    5  DEMO3          58948      8550
    6  E1M1           67500         0
    7  THINGS         67500      1380
    8  LINEDEFS       68880      6650
    9  SIDEDEFS       75532     19440
   10  VERTEXES       94972      1868
   11  SEGS           96840      8784
   12  SSECTORS      105624       948
   13  NODES         106572      6608
   14  SECTORS       113180      2210
   15  REJECT        115392       904
   16  BLOCKMAP      116296      6922
   17  E1M2          123220         0
   18  THINGS        123220      2620
   19  LINEDEFS      125840     14462

wad_find("PLAYPAL") = 0, size 10752 bytes
```

What it shows:

- The header matches the hand decoding at the start of the chapter: `IWAD`, 1264 lumps,
  directory at 4175796.
- Lumps are packed one after another: `COLORMAP` starts at `12 + 10752 = 10764`,
  `ENDOOM` at `10764 + 8704 = 19468`, and so on.
- `PLAYPAL` (the palettes), `COLORMAP` (the light tables), `ENDOOM` (the text screen
  shown when DOS Doom quits) and `DEMO1`-`DEMO3` (recorded demos) come first.
- `E1M1` has size 0: it is a marker. It is followed by the ten map lumps in exactly the
  order of id's `ML_` list [DOOM doomdata.h:43-56]: `THINGS`, `LINEDEFS`, `SIDEDEFS`,
  `VERTEXES`, `SEGS`, `SSECTORS`, `NODES`, `SECTORS`, `REJECT`, `BLOCKMAP`. Then the
  next marker `E1M2` begins. A zero-size lump may share its offset with the next lump
  (`E1M1` and `THINGS` are both at 67500); it has no bytes, so nothing overlaps.
- `THINGS` and `LINEDEFS` appear twice in only 20 lumps (once per map). This is why
  `wad_map_lump` searches next to a marker instead of using `wad_find`.
- `wad_find("PLAYPAL")` returns 0: lump 0, 10752 bytes. Since only one WAD is loaded,
  the backwards search found the only `PLAYPAL`.

Give a bad path and the program fails cleanly:

```text
$ ./ch03.exe nonexist.wad
cannot load nonexist.wad
```

with exit status 1. `make clean` deletes `ch03.exe`.

## How it fits

`wad.c` depends on nothing but the C library. Everything else depends on it:

- `main.c` calls `wad_add` first for the IWAD (`-iwad`, or the first of its default
  IWADs that loads), then for every file after `-file`. If no IWAD loads, kDOOM stops.
- `gfx.c` (Chapters 5 and 6) calls `wad_find("PLAYPAL")`, `wad_find("COLORMAP")` and
  `wad_find("PNAMES")`, walks all lumps with `wad_count`/`wad_lump` to find every
  `TEXTURE1`, `TEXTURE2`, `ANIMATED` and `SWITCHES` lump, uses `wad_find_in` to pair a
  texture lump with its `PNAMES`, and decodes pictures with `wad_i16`/`wad_i32`.
- `map.c` (Chapters 8 and 9) finds a map marker with `wad_find`, its lumps with
  `wad_map_lump`, and reads every record with `wad_i16`.
- `sound.c` finds sound lumps with `wad_find` and reads their headers.

After loading, the lump table never changes, and every module only reads from it.

## Checkpoint

You can now:

- decode a WAD header and a directory entry by hand, and check that the directory fits
  in the file;
- explain why kDOOM reads the whole WAD into memory and stores pointers;
- explain how `realloc` grows the lump table and why it starts at `NULL`;
- explain the comma operator, integer promotion and why `wad_i32` shifts `uint32_t`;
- explain why lookups search backwards, and how `wad_map_lump` limits its search;
- build and run a program that uses `src/wad.c`.

Your `src/wad.c` should be 155 lines and identical to the listings above.

## Exercises

1. Change the example's `SHOW` to 30 and run it again. Which lump is number 28, and
   what is its offset? (Hint: the pattern of `E1M1`.)
2. `wad_i16` is given the bytes `00 80`. What does it return? And `wad_i32` given
   `ff ff ff ff`?
3. Why does `wad_name` use `i < 8 && in[i]` and not `in[i] && i < 8`?
4. A PWAD's header says `numlumps = 3` and `infotableofs = 100`, and the file is 140
   bytes long. Does `wad_add` accept it? Show the arithmetic.
5. Extend the example: after `print_find("PLAYPAL")`, also print
   `wad_map_lump(wad_find("E1M1"), "NODES")->size`. What number do you expect from the
   table above?
6. What would change if `wad_find` searched forwards (from 0 up) instead of backwards?
7. In `read_file`, what is the value of `buf` after line 70 if `fread` read only half
   the file, and what happens to the memory?
8. Why does `set_lump` use `num_files` without adding 1?

## Answers

1. Lump 28 is the marker `E1M3`: each map is 1 marker plus 10 lumps, so `E1M1` is 6,
   `E1M2` is 17 and `E1M3` is 28. Its offset is 237700 and its size 0; like every
   marker it shares its offset with the `THINGS` lump after it.
2. `00 80` is `0x8000 = 32768`, which converted to `int16_t` with GCC is -32768.
   `ff ff ff ff` is `0xffffffff = 4294967295` as `uint32_t`, which converted to
   `int32_t` with GCC is -1.
3. `&&` evaluates left to right and stops at the first false operand [C11 6.5.13]. With
   `i < 8` first, `in[8]` is never read. With `in[i]` first, the loop would read `in[8]`
   before noticing `i` reached 8, which is past the end of an 8-byte name.
4. No. `100 + 3 * 16 = 148`, which is greater than 140, so the second check fails and
   `wad_add` returns `false`.
5. 6608, the size of `NODES` (lump 13) in the table.
6. A lump from the IWAD would be found before the same name in a PWAD, so a PWAD's
   `E1M1` or replacement textures would be ignored. Searching backwards makes later
   files override earlier ones, as `wad.h` promises.
7. `buf` becomes `NULL`: the comma expression frees the block and then yields `NULL`.
   The memory is released, and `read_file` returns `NULL` after closing the file.
8. `num_files` is still the number of WADs loaded *before* this one, which is exactly
   the new WAD's index (0 for the first). `add_lumps` increases it only after all its
   lumps are set.

> **Next:** [Chapter 4 - gfx.h](chapter-04-gfx-h.md)
