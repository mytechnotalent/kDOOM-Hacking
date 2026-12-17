# Preamble 23 - The Code Style

> **Before you start:** [Preamble 22 - What Is Doom?](preamble-22-what-is-doom.md)
>
> **Goal:** learn the exact rules every kDOOM source file follows, so you can read any
> file at a glance and write your own code the same way from Chapter 1 on.

## Why this matters

A **code style** is a set of rules about how code looks: names, comments, layout, file
structure. The compiler does not care about most of it. People do. kDOOM is about 7300
lines in 25 files, and every one of them follows the same rules. Once you know the
rules, you know where to look for anything: what a function does (the comment block
above it), whether it is visible to other files (`static` or not), which module it
belongs to (its prefix), and that it is short enough to understand in one reading.

The rules in this preamble are taken from the real source, and each one is shown with a
real example. A small checker program at the end lets you verify the two rules a
computer can check easily.

## The file header

### The license block

Every one of the 25 files in `src/` starts with the same comment block. Here it is from
`src/main.c` `[kDOOM src/main.c:1]` - `[kDOOM src/main.c:28]`:

```c
/**
 * @file main.c
 * @brief kDOOM entry point: arguments, raylib window, input and main loop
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

Only lines 2 and 3 change from file to file. In `src/wad.h` they read
`@file wad.h` and `@brief Header for WAD archive loader API`
`[kDOOM src/wad.h:2]` - `[kDOOM src/wad.h:3]`. Lines 4 to 28 are identical in all 25
files (we checked by comparing them: all 25 copies are byte for byte the same).

What it is:

- A comment that starts with `/**` (a normal `/*` comment whose first character inside
  is another `*`). To C it is just a comment `[C11 6.4.9]`. To **Doxygen**, a tool that
  builds documentation from source code, the extra `*` marks it as documentation.
- `@file`, `@brief`, `@author`, `@date` are Doxygen **tags**: the file name, a one-line
  summary, the author and the year.
- The rest is the **MIT License**, a short open-source license: anyone may use, copy,
  change and sell the code, as long as the copyright notice and this permission text
  stay with it, and the author gives no warranty. "Copyright (c) 2026 Kevin Thomas"
  names the copyright holder and year.

When you create a file in the build chapters, copy this block, change `@file` and
`@brief`, and keep everything else exactly as it is.

### Includes

After one blank line come the `#include` lines, in a fixed order. `src/main.c`
`[kDOOM src/main.c:30]` - `[kDOOM src/main.c:41]`:

```c
#include "automap.h"
#include "game.h"
#include "gfx.h"
#include "hud.h"
#include "render.h"
#include "sound.h"
#include "wad.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
```

and `src/game.c` `[kDOOM src/game.c:30]` - `[kDOOM src/game.c:38]`:

```c
#include "game.h"
#include "gfx.h"
#include "map.h"
#include "mobj.h"
#include "spec.h"
#include "wad.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
```

The order:

1. the file's own header first (`game.c` includes `game.h` first; `main.c` has no
   header of its own). Including it first proves the header compiles on its own,
   without relying on something included before it;
2. other kDOOM headers, alphabetically, in quotes (`"..."`, searched first next to the
   source file `[C11 6.10.2]`);
3. `raylib.h`, in the two files that use it;
4. standard headers, alphabetically, in angle brackets.

## Header files

### Header guards

Every header is wrapped in an **include guard**. `src/wad.h`
`[kDOOM src/wad.h:30]` - `[kDOOM src/wad.h:31]`:

```c
#ifndef WAD_H
#define WAD_H
```

and its last line:

```c
#endif // WAD_H
```

`#ifndef WAD_H` means "compile the following lines only if the macro `WAD_H` is not
defined" `[C11 6.10.1]`. The first time the header is included, `WAD_H` is not defined,
so the body is compiled and `#define WAD_H` defines it. If the same header is included
again in the same `.c` file (for example because `main.c` includes `gfx.h`, which may
include `wad.h` too), `WAD_H` is defined and the whole body is skipped, so nothing is
declared twice. The guard name is the file name in capitals with `.` replaced by `_`,
and the `#endif` carries a `//` comment naming it.

### The extern "C" wrapper

Inside the guard, every header has this pair. Opening `[kDOOM src/wad.h:36]` -
`[kDOOM src/wad.h:38]`:

```c
#ifdef __cplusplus
extern "C" {
#endif
```

and closing, just before the guard's `#endif` (`src/game.h`'s last lines):

```c
#ifdef __cplusplus
}
#endif

#endif // GAME_H
```

`__cplusplus` is a macro that C++ compilers define. A C compiler never does: "The
implementation shall not predefine the macro __cplusplus, nor shall it define it in any
standard header" `[C11 6.10.8]` (paragraph 3). So when kDOOM is compiled as C, these
lines vanish. They matter only if someone includes a kDOOM header from a C++ program:
C++ changes function names in the object file to encode their parameter types, and
`extern "C" { ... }` tells the C++ compiler to use plain C names for the declarations
inside, so they match the functions compiled by the C compiler. raylib's own header
does the same thing (`extern "C" {            // Prevents name mangling of functions` at `[raylib.h:964]`).

### What goes in a header

A header holds only what other files need: `#define` constants, `typedef`s of shared
structs, `extern` declarations of shared variables, and the **public** functions'
prototypes, each with its Doxygen block. For example `[kDOOM src/wad.h:40]` -
`[kDOOM src/wad.h:59]`:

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

## Documenting functions with Doxygen

### The block

Every function has a Doxygen block directly above it:

- `@brief` - one line: what the function does;
- an optional longer paragraph after a blank ` *` line (like the one for `wad_add`);
- `@param name meaning` - one per parameter, in order;
- `@return meaning` - what comes back (left out for `void` functions).

A `static` function from `src/wad.c` `[kDOOM src/wad.c:43]` - `[kDOOM src/wad.c:54]`:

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

A function with no parameters and no result just has `@brief`, as `open_window` does
`[kDOOM src/main.c:365]` - `[kDOOM src/main.c:367]`:

```c
/**
 * @brief (Re)create the GPU texture matching the render target
 */
```

### Where the block goes

- **`static` functions** (private to one `.c` file, `[C11 6.2.2]`) are documented in the
  `.c` file, right above the definition, like `file_size`.
- **Public functions** are documented **once, in the header**, above the prototype. The
  definition in the `.c` file has no block. `wad_add`'s documentation is in `wad.h`
  (above), and its definition in `wad.c` starts directly
  `[kDOOM src/wad.c:116]` - `[kDOOM src/wad.c:117]`:

```c

bool wad_add(const char *path) {
```

So in a `.c` file, a function *with* a Doxygen block above it is private, and a function
*without* one is public and documented in the header. We checked every function
definition in `src/`: every `static` function has a block ending ` */` on the line just
above it. The one function with no block anywhere is `main` `[kDOOM src/main.c:725]`,
which no header declares.

Types get a `@brief` block too, like `lump_t` above and `sfx_t` in `src/sound.c`
`[kDOOM src/sound.c:42]` - `[kDOOM src/sound.c:49]`:

```c
/**
 * @brief A loaded sound effect and its overlapping voices
 */
typedef struct {
  Sound voice[VOICES]; // Base sound followed by aliases.
  int next;            // Voice to use next.
  bool loaded;         // Voices are valid.
} sfx_t;
```

## The 8-line rule

### The rule

**Every function body is at most 8 lines long, with no blank lines and no comments
inside it.** The body is the lines between the opening `{` and the closing `}`. kDOOM's
`README.md` states it too: "Every function body is at most 8 lines with no blank lines
and no comments; the Doxygen block above each function documents it."

### Why functions are tiny

- **Each function does one thing**, and its `@brief` says what. If you cannot describe
  it in one line, it should be split.
- **The name explains the code.** `present()` calling `convert()`, then
  `UpdateTexture`, then the drawing calls reads like a sentence. Comments inside bodies
  are not needed because the pieces have names.
- **Easy to check.** Eight lines fit in your head at once. In the build chapters every
  line is explained; with tiny functions, each explanation stays short.
- **Easy to test in your head.** A short function has few paths through it.

### How the code stays short

Look at `read_file` `[kDOOM src/wad.c:63]` - `[kDOOM src/wad.c:72]`:

```c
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

Exactly 8 lines. Three techniques keep it there:

1. **Helpers.** Getting the size is its own function, `file_size`, so here it is one
   line.
2. **Early return.** `if (!f) return NULL;` handles the failure and gets out, so the
   rest has no extra nesting.
3. **The comma operator** (Preamble 6). `(free(buf), NULL)` frees the buffer and then has
   the value `NULL`; `return fclose(f), buf;` closes the file and then returns `buf`. The
   left operand is evaluated first, then the right one, and the result is the right
   operand's value `[C11 6.5.17]`.

Other habits you will see everywhere: the conditional operator `?:` instead of an
`if`/`else` pair (`speed = IsKeyDown(KEY_LEFT_SHIFT) ? 0.78f : 1.56f;`), single-statement
`if` and `for` bodies without braces, and several related declarations on one line
(`float sw = ..., sh = ...;`).

The longest bodies are exactly 8 lines, for example `load_map` in `src/game.c`
`[kDOOM src/game.c:81]` - `[kDOOM src/game.c:90]`:

```c
static bool load_map(const char *name) {
  int bit = g_skill <= 2 ? 1 : g_skill == 3 ? 2 : 4;
  if (!map_load(name))
    return false;
  wad_name(g_mapname, name), g_tic = 0, exiting = false, g_player.mo = NULL;
  mobj_clear();
  for (int i = 0; i < g_map.num_things; ++i)
    spawn_thing(&g_map.things[i], bit);
  return spec_load(), g_player.mo != NULL;
}
```

Very short functions may sit on one line, like `lerp`
`[kDOOM src/main.c:634]`:

```c
static float lerp(float a, float b, float t) { return a + (b - a) * t; }
```

## Comments outside functions

Since bodies have no comments, every comment is outside them, and there are three kinds:

1. **Doxygen blocks** above functions and types (above).
2. **A `//` comment above every file-scope variable and every `#define`.** From
   `src/wad.c` `[kDOOM src/wad.c:36]` - `[kDOOM src/wad.c:41]`:

   ```c
   // Every lump from every loaded WAD, in load order.
   static lump_t *lumps = NULL;
   // Number of entries in `lumps`.
   static int num_lumps = 0;
   // Number of WAD files loaded.
   static int num_files = 0;
   ```

   and from `src/sound.c` `[kDOOM src/sound.c:37]` - `[kDOOM src/sound.c:40]`:

   ```c
   // Copies of each sound that may play at the same time.
   #define VOICES 4
   // Distance at which a sound becomes silent.
   #define CLIP_DIST 1200.0f
   ```

3. **A `//` comment at the end of every struct field**, aligned in a column, as in
   `lump_t` and `sfx_t` above.

Comments are full sentences ending with a full stop, and say what the thing *means*
("Lump size in bytes."), not what type it has.

## Naming

### Case

- Functions, variables, struct fields and types: **lower case with underscores**
  (`snake_case`): `read_file`, `num_lumps`, `latch_weapon`.
- Types end in **`_t`**: `lump_t`, `sfx_t`, `camera_t`, `mobj_t`, `ticcmd_t`.
- Macros and `#define` constants: **UPPER CASE**: `VOICES`, `CLIP_DIST`, `TICRATE`,
  `SCREEN_W`, `CONFIG_FILE`.
- raylib's names are PascalCase (`InitWindow`, `Texture2D`), so they never clash with
  kDOOM's and are easy to spot (Preamble 16).

### Module prefixes for public functions

Every public function starts with its module's name, so you always know which file it
lives in. These are all the prefixes, collected from the headers:

| Prefix | File | Examples |
|--------|------|----------|
| `wad_` | `wad.c` | `wad_add`, `wad_find`, `wad_lump`, `wad_i32` |
| `gfx_` | `gfx.c` | `gfx_init`, `gfx_tex`, `gfx_flat`, `gfx_sprite` |
| `map_` | `map.c` | `map_load`, `map_node_side`, `map_cross` |
| `info_` | `info.c` | `info_find` |
| `mobj_` | `mobj.c` | `mobj_spawn`, `mobj_damage`, `mobj_hitscan` |
| `player_` | `player.c` | `player_spawn`, `player_tick` |
| `spec_` | `spec.c` | `spec_load`, `spec_use`, `spec_tick` |
| `sound_` | `sound.c` | `sound_init`, `sound_play`, `sound_close` |
| `render_` | `render.c` | `render_frame`, `render_shade`, `render_patch` |
| `automap_` | `automap.c` | `automap_draw` |
| `hud_` | `hud.c` | `hud_draw`, `hud_palette`, `hud_colormap` |
| `game_` | `game.c` | `game_new`, `game_tick`, `game_sky` |

`main.c` has no public functions (only `main`).

**`static` helpers have no prefix** (`file_size`, `read_file`, `load_sfx`, `fit_rect`):
they cannot be seen from other files, so they cannot clash.

### g_ for shared globals

A variable that several files share is declared `extern` in a header and starts with
**`g_`** ("global"). All of them:

| Variable | Declared in |
|----------|-------------|
| `g_tic`, `g_mapname`, `g_skill`, `g_nomonsters` | `game.h` |
| `g_playpal`, `g_colormap` | `gfx.h` |
| `g_map` | `map.h` |
| `g_mobjs` | `mobj.h` |
| `g_player`, `g_weapons` | `player.h` |

For example `[kDOOM src/game.h:47]` - `[kDOOM src/game.h:48]`:

```c
// Skill level 1..5 (1 is easiest: half damage, double ammo).
extern int g_skill;
```

`extern` declares the variable without creating it; exactly one `.c` file defines it
(Preamble 13, `[C11 6.9.2]`). File-scope variables used by one file only are `static`
and have no prefix (`lumps`, `acc`, `tex`), so a `g_` in front of a name always tells
you "this is shared".

## Layout

- **Two spaces** per indentation level; no tab characters (none of the 25 files contains
  a tab).
- **Opening braces on the same line** as the function, `if`, `for` or `struct`.
- **About 80 columns.** Only 8 lines in the whole source are longer than 80 characters,
  all in the big data table of `info.c`.
- One blank line between top-level items (functions, groups of variables), never inside
  a function.

## The Makefile banner

The `Makefile` is not C, but it follows the same spirit. It starts with a banner of `#`
comments `[kDOOM Makefile:1]` - `[kDOOM Makefile:15]`:

```make
# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build kDOOM, a minimal Doom-format WAD engine, with GCC and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that plays
# Doom WADs and maps made in a map editor, with the game
# icon from res/ embedded on Windows.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================
```

A rule line of `=` signs, then `FILE:`, `DESCRIPTION:`, `BRIEF:`, `AUTHOR:`,
`CREATION DATE:` and `UPDATE DATE:` fields, and a closing rule line. After it, every
group of variables and every rule has a one-line `#` comment above it, just like kDOOM's
C variables:

```make
# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES
```

When you write a Makefile for your own experiments, start it with the same kind of
banner.

## Compiler warnings are part of the style

kDOOM compiles with `-Wall -Wextra -Wpedantic` (the `CFLAGS` above) and produces no
warnings (we compiled all of `src/*.c` with exactly these flags while writing this
book: GCC printed nothing). `-Wall` and `-Wextra` turn on GCC's common and extra warnings; `-Wpedantic`
warns about anything that is not standard C11. That is why kDOOM writes explicit casts
such as `(size_t)*size` and `(float)GetScreenWidth()`: they show that a conversion is
intended, and keep the build silent so that a real new warning stands out.

## Try it

You will write a tiny file in kDOOM style, compile it with kDOOM's warning flags, and run
two checks on it and on the real kDOOM source.

1. Create `style.c` in your experiment folder:

   ```c
   /**
    * @file style.c
    * @brief A tiny program written in the kDOOM code style
    * @author Kevin Thomas
    * @date 2026
    */

   #include <stdio.h>

   // Largest value clamp_value lets through.
   #define LIMIT 100

   // Number of values clamped so far.
   static int clamp_count = 0;

   /**
    * @brief Keep a value between 0 and LIMIT
    *
    * @param v value
    * @return v limited to 0..LIMIT
    */
   static int clamp_value(int v) {
     ++clamp_count;
     return v < 0 ? 0 : v > LIMIT ? LIMIT : v;
   }

   int main(void) {
     printf("%d %d %d\n", clamp_value(-5), clamp_value(42), clamp_value(250));
     printf("clamped %d values\n", clamp_count);
     return 0;
   }
   ```

   (A real kDOOM file would carry the full MIT block; it is shortened here only to keep
   the listing small.)

2. Compile with kDOOM's warning flags:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic style.c -o style.exe -I C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/include -L C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
   ```

   It must compile with no warnings at all. Run `./style.exe`; we got:

   ```
   0 42 100
   clamped 3 values
   ```

3. Create the checker `bodies.awk`. **awk** is a small text-processing language that
   comes with Git Bash; it runs its rules once for every line of input:

   ```awk
   # Report the longest function body (lines between the opening and closing brace).
   /^[a-z].*\(/ && !/;$/ { pending = 1 }
   pending && /\{$/ { start = FNR; pending = 0; next }
   /^}$/ && start { n = FNR - start - 1; if (n > max) { max = n; where = FILENAME ":" start }; start = 0 }
   END { print "longest body:", max, "lines, opening brace at", where }
   ```

   A line starting with a lower-case letter that contains `(` and does not end with `;`
   starts a function definition; the next line ending with `{` opens its body; a line
   that is exactly `}` closes it, and the number of lines in between is counted.

4. Run it in Git Bash on your file and on kDOOM:

   ```sh
   awk -f bodies.awk style.c
   awk -f bodies.awk C:/Users/you/Desktop/kDOOM/src/*.c
   ```

   We got:

   ```
   longest body: 3 lines, opening brace at style.c:27
   longest body: 8 lines, opening brace at C:/Users/you/Desktop/kDOOM/src/game.c:81
   ```

   (Line 27 of `style.c` is `int main(void) {`. Several kDOOM functions have exactly 8
   lines; the checker reports the first one it finds, `load_map`.)

5. A second checker, `inside.awk`, looks for blank lines and comments inside bodies:

   ```awk
   /^[a-z].*\(/ && !/;$/ { pending = 1 }
   pending && /\{$/ { inside = 1; pending = 0; next }
   inside && /^}$/ { inside = 0; next }
   inside && (/^[ \t]*$/ || /\/\/|\/\*/) { print FILENAME ":" FNR ": " $0; bad++ }
   END { print bad + 0, "blank or comment lines inside function bodies" }
   ```

   On kDOOM's `src/*.c` it prints `0 blank or comment lines inside function bodies`.
   Add a comment inside `clamp_value` in `style.c` and run it on that file to see it
   reported.

## Checkpoint

You can now:

- write the license header for a new file, changing only `@file` and `@brief`;
- order includes the kDOOM way;
- write a header with an include guard and the `extern "C"` wrapper, and explain both;
- write Doxygen blocks with `@brief`, `@param` and `@return`, and put them in the right
  file;
- keep function bodies to 8 lines with no blank lines or comments, using helpers, early
  returns, `?:` and the comma operator;
- comment every file-scope variable, `#define` and struct field;
- name things with module prefixes, `g_` for shared globals, `_t` for types and capitals
  for macros;
- read the Makefile banner.

## Exercises

1. You create `src/fx.c` and `src/fx.h`. Write the first three lines of `fx.h`'s
   license block, and its include guard lines.
2. Why does the `extern "C"` wrapper have no effect when GCC compiles kDOOM as C?
3. In `src/wad.c`, `wad_find` has no Doxygen block above its definition, but `read_file`
   does. Why?
4. Is `g_` used for the variable `acc` in `main.c`? Why or why not?
5. Rewrite this body in kDOOM style (at most 8 lines, no blank lines or comments):

   ```c
   static int sign(int v) {
     // negative
     if (v < 0) {
       return -1;
     }

     // positive
     if (v > 0) {
       return 1;
     }
     return 0;
   }
   ```

6. What three facts does the name `spec_tick` tell you before you open any file?
7. Which C rule makes `return fclose(f), buf;` return `buf` and not the result of
   `fclose`?

## Answers

1. ```c
   /**
    * @file fx.h
    * @brief Header for ...
   ```

   followed by the unchanged lines 4-28, then

   ```c
   #ifndef FX_H
   #define FX_H
   ```

   and, at the very end, `#endif // FX_H`.
2. `#ifdef __cplusplus` is false in C, because a C implementation never predefines
   `__cplusplus` `[C11 6.10.8]`, so the preprocessor removes `extern "C" {` and `}`.
3. `read_file` is `static`, private to `wad.c`, so its documentation sits in `wad.c`.
   `wad_find` is public; it is documented once, above its prototype in `wad.h`.
4. No. `acc` is `static` in `main.c` and used only there; `g_` is reserved for variables
   shared between files through an `extern` declaration in a header.
5. One possibility (2 lines):

   ```c
   static int sign(int v) {
     return v < 0 ? -1 : v > 0;
   }
   ```

   `v > 0` is 1 or 0 `[C11 6.5.8]`, so the result is -1, 1 or 0. In kDOOM it would also
   get a Doxygen block with `@brief`, `@param v` and `@return`.
6. It is public (it has a module prefix and no block in the `.c` file), it is declared
   and documented in `spec.h`, and it is defined in `spec.c`, the module for line and
   sector specials.
7. The comma operator evaluates its left operand (`fclose(f)`), discards its value, then
   evaluates the right operand; "the result has its type and value" `[C11 6.5.17]`. So
   the value returned is `buf`.

> **Next:** [Chapter 1 - The Project Skeleton](chapter-01-the-project-skeleton.md)
