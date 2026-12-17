# Chapter 2 - wad.h

> **Before you start:** [Chapter 1 - The Project Skeleton](chapter-01-the-project-skeleton.md)
>
> **Goal:** write the header that describes one lump of a WAD file and declares every function the rest of kDOOM uses to read WAD files.
>
> **Files:** `src/wad.h` lines 1-130 (the whole file)

## What you'll build

You will write `src/wad.h`, the first source file of kDOOM. It is 130 lines long and
contains no code that runs. It contains:

- one structure type, `lump_t`, that describes one piece of data inside a WAD file;
- nine function declarations (prototypes): `wad_add`, `wad_find`, `wad_find_in`,
  `wad_map_lump`, `wad_lump`, `wad_count`, `wad_name`, `wad_i16` and `wad_i32`;
- the standard wrapping every kDOOM header has: the license, the include guard and the
  C++ guard.

Every other part of kDOOM that needs game data (graphics, maps, sounds, the main
program) includes this header. Chapter 3 writes `src/wad.c`, which defines the nine
functions declared here.

After this chapter you cannot run anything yet: a header alone produces no program.
Chapter 3 ends with a program that uses this header to list the contents of
`doom1.wad`.

## New idea: a header is a promise

A *header file* (a file ending in `.h`) is a list of promises. It says "there is a type
called `lump_t` with these fields" and "there is a function called `wad_find` that takes
a string and returns an `int`". It does not say how `wad_find` works. That is the job of
the matching *source file* `wad.c`.

Any `.c` file that writes `#include "wad.h"` receives a copy of these promises. The
preprocessor (the first stage of the compiler) literally pastes the text of the header
in place of the `#include` line [C11 6.10.2]. The compiler can then check every call:
if `map.c` calls `wad_find(42)` instead of `wad_find("E1M1")`, the compiler sees that
the prototype wants a `const char *` and reports an error.

A *prototype* is a function declaration that lists the types of its parameters
[C11 6.7.6.3]. It ends in a semicolon instead of a body in braces.

The words *interface* and *API* (application programming interface) mean the same
thing here: the set of types and functions one part of the program offers to the
others. `wad.h` is the WAD API.

## Background: what a WAD file is

### Lumps

Doom keeps all of its data (pictures, sounds, music, levels) in one big file called a
*WAD* ("Where's All the Data"). The file `wad/doom1.wad` that ships with kDOOM is
4,196,020 bytes long. Inside, the data is cut into named pieces called *lumps*. A lump
is just a run of bytes with a name of up to 8 characters, for example `PLAYPAL` (the
colour palette), `E1M1` (the marker for the first level) or `TROOA1` (one picture of
an imp).

A WAD does not care what is inside a lump. It only records three things about each
one: where its bytes start in the file, how many bytes it has, and its name.

### The header

A WAD file starts with a 12-byte *header*. id Software's source describes it with this
structure [DOOM w_wad.h:35-42]:

```c
typedef struct
{
    // Should be "IWAD" or "PWAD".
    char		identification[4];
    int			numlumps;
    int			infotableofs;

} wadinfo_t;
```

- `identification` is four letters: `IWAD` for an *internal WAD* (a complete game,
  such as `doom1.wad`) or `PWAD` for a *patch WAD* (an add-on, such as a map you make in
  a map editor). id's loader rejects any other value [DOOM w_wad.c:185-191].
- `numlumps` is the number of lumps in the file.
- `infotableofs` ("info table offset") is the byte position of the *directory*, the
  list that describes every lump.

### The directory

The directory is an array of `numlumps` entries of 16 bytes each. id's source
describes one entry like this [DOOM w_wad.h:45-51]:

```c
typedef struct
{
    int			filepos;
    int			size;
    char		name[8];

} filelump_t;
```

- `filepos` is the byte position where the lump's data starts.
- `size` is the number of bytes in the lump.
- `name` is the name, 8 bytes. If the name is shorter than 8 characters, the rest is
  filled with zero bytes. If it is exactly 8 characters long (like `COLORMAP` or
  `LINEDEFS`) there is no zero byte at all.

Both numbers are 32-bit integers stored *little-endian*: the lowest byte comes first
in the file. id's code relies on this; its `LONG()` macro does nothing on a
little-endian machine and swaps the bytes on a big-endian one [DOOM m_swap.h:30-42].

### A real directory entry, byte by byte

The directory of `doom1.wad` starts at byte 4175796 (Chapter 3 decodes the header that
says so). Its first 16 bytes are, in hexadecimal:

```text
0c 00 00 00   00 2a 00 00   50 4c 41 59 50 41 4c 00
```

- `0c 00 00 00` is `filepos`. Little-endian means
  `0x0c + 0x00*256 + 0x00*65536 + 0x00*16777216 = 12`. The lump starts at byte 12,
  right after the 12-byte header.
- `00 2a 00 00` is `size`: `0x00 + 0x2a*256 = 42*256 = 10752` bytes.
- `50 4c 41 59 50 41 4c 00` is the name: `0x50` is `P`, `0x4c` is `L`, `0x41` is `A`,
  `0x59` is `Y`, `0x50` is `P`, `0x41` is `A`, `0x4c` is `L`, and `00` is a padding
  zero. The name is `PLAYPAL`.

So the first lump of `doom1.wad` is `PLAYPAL`, 10752 bytes long, stored at byte 12.
(10752 is 14 palettes of 256 colours of 3 bytes each: 14 * 256 * 3 = 10752.)

### How id's loader keeps lumps in memory

When Doom loads a WAD, `W_AddFile` reads the header and the directory and copies
each entry into a larger table of `lumpinfo_t` records [DOOM w_wad.c:141-222]. That
record has the name, the open file handle, the position and the size
[DOOM w_wad.h:56-62]:

```c
typedef struct
{
    char	name[8];
    int		handle;
    int		position;
    int		size;
} lumpinfo_t;
```

When the game needs the bytes, `W_ReadLump` seeks to `position` in the file and reads
`size` bytes [DOOM w_wad.c:456-457].

kDOOM makes one simplification: it reads the whole WAD file into memory once, so a
lump can record a *pointer* straight to its bytes instead of a file handle and a
position. That is the `lump_t` type you write in this chapter.

### Several WADs, and the newest one wins

Doom can load several WAD files at once: the IWAD first, then any PWADs. All their
lumps go into one table, in load order. When the game looks a lump up by name, id's
`W_CheckNumForName` searches the table *backwards*, from the last lump to the first,
"so patch lump files take precedence" [DOOM w_wad.c:376-386]. A PWAD that contains its
own `E1M1` therefore replaces the IWAD's `E1M1`, simply because it was loaded later.
kDOOM keeps exactly this rule, and the comments in `wad.h` say so.

## The C you need for this header

### Fixed-size integer types

`<stdint.h>` defines integer types with an exact number of bits [C11 7.20.1.1]:
`int16_t` and `int32_t` are signed integers of exactly 16 and 32 bits with no padding
bits, stored in two's complement; `uint8_t` is an unsigned integer of exactly 8 bits,
which is one byte on every machine kDOOM targets. A WAD stores exact 8-, 16- and
32-bit values, so the API uses these types to say exactly what size it means.

### bool

`<stdbool.h>` defines the macro `bool` (which expands to the built-in type `_Bool`)
and the constants `true` (1) and `false` (0) [C11 7.18].

### typedef struct

`typedef struct { ... } lump_t;` does two things at once. The `struct { ... }` part
declares a structure: a record whose fields (members) are laid out one after another
in memory [C11 6.7.2.1]. The `typedef` gives that type a short name, `lump_t`, so the
rest of the program can write `lump_t x;` instead of repeating the whole struct
[C11 6.7.8]. The `_t` ending is the kDOOM naming habit for type names.

### const and pointers

`const uint8_t *data` reads right to left: `data` is a pointer (`*`) to `uint8_t`
values that are `const`, that is, values the code promises not to change through this
pointer [C11 6.7.3]. The pointer itself may be changed. This lets the compiler stop
any module from accidentally writing into the WAD bytes.

### Array parameters are pointers

`void wad_name(char out[9], const char *in);` looks as if it passes an array of 9
chars. It does not. C adjusts a parameter declared as "array of type" to "pointer to
type" [C11 6.7.6.3], so `out` is really a `char *`. The `9` is documentation for the
reader: the caller must provide at least 9 bytes.

## The code

The file has four parts: the license, the guards and includes, the `lump_t` type, and
the function declarations, followed by the closing of the guards.

**Listing 2.1 - `src/wad.h` lines 1-28**

```c
/**
 * @file wad.h
 * @brief Header for WAD archive loader API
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

**Listing 2.2 - `src/wad.h` lines 29-38**

```c

#ifndef WAD_H
#define WAD_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
```

**Listing 2.3 - `src/wad.h` lines 39-48**

```c

/**
 * @brief One directory entry of a loaded WAD
 */
typedef struct {
  char name[9];        // Upper-case, NUL-terminated lump name.
  const uint8_t *data; // Lump bytes, owned by the WAD buffer.
  int32_t size;        // Lump size in bytes.
  int file;            // Index of the WAD it came from (0 = IWAD).
} lump_t;
```

**Listing 2.4 - `src/wad.h` lines 49-59**

```c

/**
 * @brief Load an IWAD or PWAD and append its lumps
 *
 * Lumps added later override earlier ones with the same name, so load the
 * IWAD first and any a map editor PWADs after it.
 *
 * @param path file system path of the WAD
 * @return true on success, false if the file is missing or not a WAD
 */
bool wad_add(const char *path);
```

**Listing 2.5 - `src/wad.h` lines 60-67**

```c

/**
 * @brief Find the most recently loaded lump with a name
 *
 * @param name lump name (case-insensitive, up to 8 characters)
 * @return lump index or -1 if not found
 */
int wad_find(const char *name);
```

**Listing 2.6 - `src/wad.h` lines 68-76**

```c

/**
 * @brief Find the last lump with a name inside one WAD file
 *
 * @param name lump name (case-insensitive, up to 8 characters)
 * @param file WAD file index from `lump_t.file`
 * @return lump index or -1 if that WAD has no such lump
 */
int wad_find_in(const char *name, int file);
```

**Listing 2.7 - `src/wad.h` lines 77-85**

```c

/**
 * @brief Find a lump within the 11 lumps that follow a map marker
 *
 * @param marker index of the map marker lump (for example E1M1)
 * @param name lump name to look for (for example LINEDEFS)
 * @return lump pointer or NULL if not found
 */
const lump_t *wad_map_lump(int marker, const char *name);
```

**Listing 2.8 - `src/wad.h` lines 86-100**

```c

/**
 * @brief Get a lump by index
 *
 * @param index lump index (0..wad_count()-1)
 * @return lump pointer
 */
const lump_t *wad_lump(int index);

/**
 * @brief Number of lumps loaded across every WAD
 *
 * @return lump count
 */
int wad_count(void);
```

**Listing 2.9 - `src/wad.h` lines 101-108**

```c

/**
 * @brief Normalize a lump name to upper-case, NUL-padded 9 bytes
 *
 * @param out destination buffer of 9 bytes
 * @param in source name, read up to 8 characters or the first NUL
 */
void wad_name(char out[9], const char *in);
```

**Listing 2.10 - `src/wad.h` lines 109-124**

```c

/**
 * @brief Read a signed little-endian 16-bit value
 *
 * @param p pointer to 2 bytes
 * @return sign-extended value
 */
int wad_i16(const uint8_t *p);

/**
 * @brief Read a signed little-endian 32-bit value
 *
 * @param p pointer to 4 bytes
 * @return value
 */
int32_t wad_i32(const uint8_t *p);
```

**Listing 2.11 - `src/wad.h` lines 125-130**

```c

#ifdef __cplusplus
}
#endif

#endif // WAD_H
```

## Line by line

### The license header (lines 1-28)

```c
/**
```

`/**` opens a comment. Everything from `/*` to the next `*/` is a comment and is
removed before compiling [C11 6.4.9]. The second `*` means nothing to C; it marks the
comment as a *Doxygen* comment. Doxygen is a tool that reads these comments and builds
documentation from them. Every kDOOM file starts this way.

```c
 * @file wad.h
```

`@file wad.h` tells Doxygen which file this comment describes. Lines inside the
comment start with ` * ` only to look tidy; the stars are part of the comment text.

```c
 * @brief Header for WAD archive loader API
```

`@brief` is a one-line summary of the file: this header declares the API (the set of
functions) for loading WAD archives. An *archive* is a file that holds other pieces of
data, which is exactly what a WAD is.

```c
 * @author Kevin Thomas
 * @date 2026
```

`@author` names the author, Kevin Thomas; `@date` gives the year, 2026.

```c
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
```

Line 6 is an empty comment line used as a spacer. Line 7 names the license, the MIT
License, a short license that lets anyone use, copy and change the code as long as the
notice stays with it. Line 9 is the copyright notice: who owns the code and since when.

```c
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
```

The first paragraph of the MIT License grants the permission: anyone who gets a copy
may use, copy, modify, merge, publish, distribute, sublicense and sell it, without
paying, if they follow the condition below.

```c
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
```

The condition: the copyright notice and this permission text must stay in every copy.
That is why every kDOOM file, including this one, carries the full text.

```c
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
```

The disclaimer, in capitals as the license requires: the software comes "as is", with
no warranty, and the authors are not responsible for any damage it causes.

```c
 */
```

` */` closes the comment that started on line 1. From here on the text is C again.

### The include guard, the includes and the C++ guard (lines 29-38)

```c

#ifndef WAD_H
#define WAD_H
```

Line 29 is blank; blank lines between parts of a file make it easier to read and mean
nothing to the compiler.

Lines 30-31 are the *include guard*. `#ifndef WAD_H` means "if the macro `WAD_H` is not
defined, keep the following lines; otherwise skip everything up to the matching
`#endif`" [C11 6.10.1]. `#define WAD_H` then defines that macro (with an empty value)
[C11 6.10.3].

Why: `gfx.c` includes both `gfx.h` and `wad.h`. If some header later included `wad.h`
too, a `.c` file could receive the text twice, and the compiler would complain that
`lump_t` is defined twice. With the guard, the first copy defines `WAD_H` and every
later copy is skipped. The name `WAD_H` is the file name in capitals with `.` turned
into `_`; every kDOOM header follows that rule.

```c

#include <stdbool.h>
#include <stdint.h>
```

`#include <stdbool.h>` pastes in the standard header that defines `bool`, `true` and
`false` [C11 7.18]. The API uses `bool` for `wad_add`'s result.

`#include <stdint.h>` pastes in the standard header with `uint8_t`, `int16_t` and
`int32_t` [C11 7.20.1.1]. The angle brackets `< >` mean "look in the system's include
folders"; quotes `" "` (as in `#include "wad.h"` in Chapter 3) mean "look next to the
current file first" [C11 6.10.2].

A header includes exactly what it itself uses, so a `.c` file that includes `wad.h`
never has to remember to include `<stdint.h>` first.

```c

#ifdef __cplusplus
extern "C" {
#endif
```

These lines make the header usable from C++ as well as C. A C++ compiler defines the
macro `__cplusplus` (with the WinLibs GCC used in this book,
`echo | g++ -dM -E -x c++ - | grep __cplusplus` prints `#define __cplusplus 202002L`);
a C compiler must not define it [C11 6.10.8]. So
`#ifdef __cplusplus` is true only when C++ reads the file. In that case the line
`extern "C" {` tells the C++ compiler that the functions declared inside were compiled
as C, so it must look them up by their plain C names. A C compiler skips line 37
entirely. kDOOM itself is pure C; the guard costs nothing and is part of the house
style of every kDOOM header.

### The lump type (lines 39-48)

```c

/**
 * @brief One directory entry of a loaded WAD
 */
```

Line 39 is blank. Lines 40-42 are the Doxygen comment for the type that follows:
`@brief One directory entry of a loaded WAD`. In kDOOM every type and every public
function has such a comment directly above it.

```c
typedef struct {
```

`typedef struct {` starts an anonymous structure type that the `typedef` will name on
line 48 [C11 6.7.8].

```c
  char name[9];        // Upper-case, NUL-terminated lump name.
```

`char name[9];` is an array of 9 characters holding the lump name. The comment after
`//` says the name is stored upper-case and *NUL-terminated*: followed by a zero byte,
the C convention for the end of a string. A WAD name has up to 8 characters and, as
you saw in `COLORMAP`, may fill all 8 bytes with no zero after it. One more byte (9 in
all) guarantees there is always room for the terminating zero, so kDOOM can use the
name with string functions like `strcmp` and `printf("%s")`. Chapter 3's `wad_name`
fills these 9 bytes.

Upper-case matters because names are compared byte by byte: storing every name in one
case makes `e1m1` and `E1M1` the same lump, as in id's `W_CheckNumForName`, which
upper-cases the name it searches for [DOOM w_wad.c:369-370].

The `//` comment at the end of the line is a C99/C11 one-line comment that runs to the
end of the line [C11 6.4.9]. The kDOOM style requires one on every struct field.

```c
  const uint8_t *data; // Lump bytes, owned by the WAD buffer.
```

`const uint8_t *data;` is a pointer to the first byte of the lump's data. kDOOM reads
each WAD file into one block of memory (the "WAD buffer", Chapter 3) and never frees
it, so `data` points directly inside that block. "Owned by the WAD buffer" means this
pointer does not own the memory: nobody should call `free` on it. `const` stops other
modules from changing the bytes [C11 6.7.3].

Compare id's `lumpinfo_t`, which stores a file `handle` and a `position` instead
[DOOM w_wad.h:56-62]: id reads a lump from disk when it is needed; kDOOM already has
it in memory.

```c
  int32_t size;        // Lump size in bytes.
```

`int32_t size;` is the number of bytes in the lump, copied from the directory entry.
It has the same 32-bit signed type as the `size` field on disk. For a *marker* lump
such as `E1M1`, which only marks where a level's lumps begin, the size is 0.

```c
  int file;            // Index of the WAD it came from (0 = IWAD).
```

`int file;` records which WAD file the lump came from: 0 for the first one loaded (the
IWAD), 1 for the next, and so on. Chapter 5 uses it to find the `PNAMES` lump that
belongs to the same WAD as a `TEXTURE1` lump.

```c
} lump_t;
```

`} lump_t;` closes the structure and gives the type its name. From now on `lump_t` is
a type like `int`. On a 64-bit Windows build its fields take 9 bytes for the name,
then padding up to the 8-byte boundary that a pointer needs, 8 bytes for the pointer,
and 4 + 4 bytes for the two integers: 32 bytes in all, which is what
`printf("%zu", sizeof(lump_t))` prints with the WinLibs GCC. The exact layout is the
compiler's business, so the code always uses `sizeof(lump_t)` rather than a guessed
number [C11 6.5.3.4].

### wad_add (lines 49-59)

```c

/**
 * @brief Load an IWAD or PWAD and append its lumps
 *
```

Line 49 is a blank spacer. Lines 50-51 open the Doxygen comment and give the summary:
load an IWAD or PWAD and *append* (add to the end of the table) its lumps. Line 52 is
an empty comment line that separates the summary from the details.

```c
 * Lumps added later override earlier ones with the same name, so load the
 * IWAD first and any a map editor PWADs after it.
 *
```

The details state the override rule from the background section: lumps added later
hide earlier lumps with the same name, so the IWAD must be loaded first and PWADs made
in a map editor after it. This is the same rule id's lookup gets from
searching backwards [DOOM w_wad.c:376-386].

```c
 * @param path file system path of the WAD
 * @return true on success, false if the file is missing or not a WAD
 */
```

`@param path` documents the one parameter: the path of the WAD file, such as
`wad/doom1.wad`. `@return` documents the result: `true` when it worked, `false` when
the file is missing or is not a WAD. Line 58 closes the comment.

```c
bool wad_add(const char *path);
```

The prototype. `bool` is the return type. `wad_add` is the name; every function of
this module starts with `wad_`, so a reader always knows where a function lives.
`const char *path` is a pointer to the first character of a string that the function
promises not to change. The semicolon makes this a declaration, not a definition
[C11 6.7.6.3]. The body is in `wad.c` (Chapter 3).

### wad_find (lines 60-67)

```c

/**
 * @brief Find the most recently loaded lump with a name
 *
```

Blank line, comment start, summary: find the *most recently loaded* lump with a given
name. "Most recently loaded" is the override rule again: if both `doom1.wad` and your
PWAD contain `E1M1`, you get the PWAD's.

```c
 * @param name lump name (case-insensitive, up to 8 characters)
 * @return lump index or -1 if not found
 */
```

The name may be in any case (`e1m1` works) and has up to 8 characters. The result is
the lump's *index*, its position in the table of all loaded lumps (0 is the first lump
of the first WAD), or -1 if no lump has that name. -1 is a safe "not found" value
because no real index is negative; id's `W_CheckNumForName` uses the same convention
[DOOM w_wad.c:388-389].

```c
int wad_find(const char *name);
```

The prototype: takes a name, returns an `int` index.

### wad_find_in (lines 68-76)

```c

/**
 * @brief Find the last lump with a name inside one WAD file
 *
```

Blank line and the summary: like `wad_find`, but only inside one WAD file. Line 71 is
a comment spacer.

```c
 * @param name lump name (case-insensitive, up to 8 characters)
 * @param file WAD file index from `lump_t.file`
 * @return lump index or -1 if that WAD has no such lump
 */
```

`name` is as before. `file` is a WAD file number, the same number stored in
`lump_t.file` (backquotes in Doxygen mark code). The result is the index of the last
lump with that name in that WAD, or -1.

```c
int wad_find_in(const char *name, int file);
```

The prototype. Only `gfx.c` calls it, to pair each `TEXTURE1`/`TEXTURE2` lump with the
`PNAMES` lump of the same WAD (Chapter 5).

### wad_map_lump (lines 77-85)

```c

/**
 * @brief Find a lump within the 11 lumps that follow a map marker
 *
```

The summary: find a lump among the 11 lumps that follow a *map marker*. A Doom level
is not one lump. It is a zero-size marker lump named after the level (`E1M1`, or
`MAP01` in Doom II), followed by the lumps that hold the level's data. id's source
lists their order [DOOM doomdata.h:43-56]: `THINGS`, `LINEDEFS`, `SIDEDEFS`,
`VERTEXES`, `SEGS`, `SSECTORS`, `NODES`, `SECTORS`, `REJECT`, `BLOCKMAP`. That is 10
lumps; the search window of 11 leaves room for one extra lump in the group. Every level
has a `THINGS` lump, so looking up the name `THINGS` alone would find the last level's;
`wad_map_lump` instead searches only next to one marker.

```c
 * @param marker index of the map marker lump (for example E1M1)
 * @param name lump name to look for (for example LINEDEFS)
 * @return lump pointer or NULL if not found
 */
```

`marker` is the index of the marker lump, as returned by `wad_find("E1M1")`. `name`
is the lump to find, for example `LINEDEFS`. The result is a pointer to the
`lump_t`, or `NULL` (the null pointer constant, a pointer that points to nothing
[C11 7.19]) if the level does not contain that lump.

```c
const lump_t *wad_map_lump(int marker, const char *name);
```

The prototype returns `const lump_t *`: the caller may read the lump record but not
change it.

### wad_lump and wad_count (lines 86-100)

```c

/**
 * @brief Get a lump by index
 *
 * @param index lump index (0..wad_count()-1)
 * @return lump pointer
 */
```

The comment for `wad_lump`: get a lump by index. `0..wad_count()-1` is the valid range
of indices. The function does not check the index, so the caller must pass a valid
one (for example a result of `wad_find` that is not -1).

```c
const lump_t *wad_lump(int index);
```

The prototype: an index in, a read-only pointer to that lump's record out. Other
modules never see the table itself (it is `static` inside `wad.c`, Chapter 3); this
function is their only door to it.

```c

/**
 * @brief Number of lumps loaded across every WAD
 *
 * @return lump count
 */
```

Blank line, then the comment for `wad_count`: the number of lumps loaded across every
WAD. With only `doom1.wad` loaded this is 1264 (Chapter 3 shows it).

```c
int wad_count(void);
```

The prototype. `(void)` in the parameter list means "takes no parameters"
[C11 6.7.6.3]. Writing `()` would instead mean "parameters not specified", which turns
off argument checking, so kDOOM always writes `(void)`.

### wad_name (lines 101-108)

```c

/**
 * @brief Normalize a lump name to upper-case, NUL-padded 9 bytes
 *
```

Blank line and the summary: *normalize* a lump name, that is, convert it into the one
standard form used for comparisons: upper-case, padded with zero bytes to exactly 9
bytes.

```c
 * @param out destination buffer of 9 bytes
 * @param in source name, read up to 8 characters or the first NUL
 */
```

`out` must point to 9 bytes. `in` is read up to 8 characters or up to its first zero
byte, whichever comes first. That second rule matters: the 8 name bytes inside a WAD
directory are not always NUL-terminated, so the function must never read past 8.

```c
void wad_name(char out[9], const char *in);
```

The prototype. As explained above, `char out[9]` is adjusted to `char *out`
[C11 6.7.6.3]; the 9 tells the reader the required size. `out` has no `const`
because the function writes into it; `in` has `const` because it is only read.

### wad_i16 and wad_i32 (lines 109-124)

```c

/**
 * @brief Read a signed little-endian 16-bit value
 *
 * @param p pointer to 2 bytes
 * @return sign-extended value
 */
```

The comment for `wad_i16`: read a signed, little-endian, 16-bit value. *Sign-extended*
means the 16-bit value is widened to an `int` keeping its sign: the two bytes
`18 fc` mean 0xfc18, which as a 16-bit signed number is -1000, and the result is the
`int` -1000, not 64536.

```c
int wad_i16(const uint8_t *p);
```

The prototype: a pointer to 2 bytes in, an `int` out. Map lumps (Chapters 8 and 9)
and pictures (Chapter 5) are full of 16-bit fields, so this is one of the most called
functions in kDOOM.

```c

/**
 * @brief Read a signed little-endian 32-bit value
 *
 * @param p pointer to 4 bytes
 * @return value
 */
```

The comment for `wad_i32`: read a signed little-endian 32-bit value. This is how the
header fields and the directory's `filepos` and `size` are read.

```c
int32_t wad_i32(const uint8_t *p);
```

The prototype returns `int32_t` so the result has exactly 32 bits, like the field on
disk.

Why functions instead of simply reading an `int32_t` from memory? Two reasons. First,
a WAD is little-endian on every machine, but the computer reading it might not be;
building the number from bytes gives the same answer everywhere, which is what id's
`LONG()` macro achieved with byte swapping [DOOM m_swap.h:30-42]. Second, a field
inside a lump may sit at an odd address, and C does not promise that reading an
`int32_t` from any address works; reading single bytes always does.

### Closing the guards (lines 125-130)

```c

#ifdef __cplusplus
}
#endif
```

A blank line, then the closing half of the C++ guard: if this is C++, close the
`extern "C" {` block opened on line 37 with `}`.

```c

#endif // WAD_H
```

A blank line, then `#endif` closes the `#ifndef WAD_H` from line 30. The comment
`// WAD_H` is only a reminder of which `#if` this `#endif` belongs to. The file ends
with a newline character after this line; C requires a non-empty source file to end in
a newline [C11 5.1.1.2].

## How it fits

`wad.h` is the bottom layer of kDOOM. It includes only standard headers and nothing
from kDOOM, so it can be compiled and tested alone (Chapter 3 does that).

These kDOOM files include it and call its functions:

| Caller | What it uses |
|--------|--------------|
| `main.c` | `wad_add` to load the IWAD and every `-file` PWAD; `wad_find` to choose the first map |
| `gfx.c` | `wad_find`, `wad_find_in`, `wad_lump`, `wad_count`, `wad_name`, `wad_i16`, `wad_i32` to load the palette, textures, flats and sprites |
| `map.c` | `wad_find`, `wad_map_lump`, `wad_i16`, `wad_name` to load a level |
| `sound.c` | `wad_find`, `wad_count`, `wad_i16`/`wad_i32` to load sound lumps |
| `game.c` | `wad_find` to check whether a map exists |

The order of use is always the same: `main.c` calls `wad_add` once per file before
anything else, and after that every other module only reads.

## Checkpoint

You can now:

- explain what a WAD, a lump, the header and the directory are, and read a directory
  entry from hexadecimal bytes;
- explain each field of `lump_t` and why `name` has 9 bytes;
- explain the include guard and the `extern "C"` guard;
- say what each of the nine WAD functions promises, including the "later WAD wins"
  rule and the -1 / `NULL` "not found" results.

Your `src/wad.h` should be exactly 130 lines and identical to the listings above.

## Exercises

1. The directory entry `0c 2a 00 00 00 22 00 00 43 4f 4c 4f 52 4d 41 50` is the second
   entry of `doom1.wad`. Decode `filepos`, `size` and the name.
2. Why can `lump_t.name` not be `char name[8]` if kDOOM wants to print it with
   `printf("%s", l->name)`?
3. What would go wrong if `wad.h` had no include guard and a `.c` file included it
   twice?
4. A PWAD you made contains a lump named `E1M1`, and you load it after `doom1.wad`.
   Which `E1M1` does `wad_find("E1M1")` return, and which rule in the header says so?
5. Why is the parameter of `wad_count` written `(void)` and not `()`?
6. Decode the two bytes `ff 7f` and `00 80` with the rule of `wad_i16`.
7. `wad_map_lump` returns a pointer while `wad_find` returns an index. What value
   means "not found" for each?

## Answers

1. `filepos` = `0x0c + 0x2a*256 = 12 + 10752 = 10764`; `size` = `0x22*256 = 34*256 =
   8704`; name bytes `43 4f 4c 4f 52 4d 41 50` = `C O L O R M A P`, so `COLORMAP`, all 8
   bytes used and no terminating zero. It starts right after `PLAYPAL` (12 + 10752).
2. A name with exactly 8 characters, like `COLORMAP`, would fill all 8 bytes, leaving
   no room for the terminating zero byte. `printf("%s")` would keep reading past the
   array into the next field. The 9th byte is always zero.
3. The second copy would define `lump_t` a second time in the same file, which is an
   error ("conflicting types" or "redefinition"). The guard makes the second copy empty.
4. Your PWAD's `E1M1`. The comment of `wad_add` says lumps added later override earlier
   ones with the same name, and `wad_find` returns the most recently loaded lump.
5. `(void)` declares that the function takes no arguments, so the compiler can report a
   call like `wad_count(5)`. An empty `()` in a declaration means the parameters are not
   specified [C11 6.7.6.3].
6. `ff 7f` = `0xff + 0x7f*256 = 32767`. `00 80` = `0x8000 = 32768` as an unsigned
   16-bit number, which as a signed 16-bit number is -32768.
7. `wad_find` returns -1; `wad_map_lump` returns `NULL`.

> **Next:** [Chapter 3 - wad.c](chapter-03-wad-c.md)
