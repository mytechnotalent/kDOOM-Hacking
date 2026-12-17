# Appendix 8 - The Code Style

> **Part of:** the appendices, after [Appendix 7 - C Operator Precedence](appendix-07-c-operator-precedence.md)
>
> **Purpose:** every rule of the kDOOM code style in one place, each shown with a real example from the source, plus a script that checks the function rules automatically.

## Why a fixed style

A **code style** is a set of rules about how code looks: where braces go, how names
are spelled, what comments say and where they sit. The compiler ignores almost all of
it. People do not. When every file follows the same rules, a reader who has learned
one file can read them all, and a wrong-looking line stands out.

kDOOM follows its rules in every one of its 25 source files. This appendix lists them
all. [Preamble 23 - The Code Style](preamble-23-the-code-style.md) teaches them
slowly; this appendix is the reference.

The rules in short:

1. Every source file starts with the same MIT license header.
2. Every function has a Doxygen comment block. Public functions are documented in the
   header file (`.h`), `static` functions in the source file (`.c`).
3. Every function body is at most 8 lines.
4. No blank lines and no comments inside a function body.
5. Every file-scope variable and every struct field carries a `//` comment.
6. Names are lower-case with underscores; types end in `_t`; constants are upper-case;
   globals start with `g_`; public functions start with their module name.
7. Two-space indentation, opening brace on the same line, about 80 columns.
8. The `Makefile` and `kdoom.cfg` start with the same banner comment.

## Rule 1: the license header

Every `.c` and `.h` file begins with this block. Here it is in full, from
`src/wad.c` lines 1-28:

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

- `/**` starts a **Doxygen** comment. Doxygen is a tool that reads comments that
  start with `/**` and turns them into documentation. To the C compiler it is an
  ordinary comment.
- `@file` names the file. `@brief` is a one-line description. In a `.c` file it reads
  "Implementation of ..."; in the matching `.h` file it reads "Header for ...", for
  example `src/wad.h` line 3: ` * @brief Header for WAD archive loader API`.
- `@author` and `@date` name the author and year.
- The rest is the **MIT License** text: anyone may use, copy and change the code as
  long as they keep this notice.

After the header comes one blank line and then the code.

## Rule 2: Doxygen blocks on every function

### Public functions: in the header

A **public** function is one other files may call. Its prototype lives in the `.h`
file, and its Doxygen block sits right above the prototype. From `src/wad.h` lines
61-67:

```c
/**
 * @brief Find the most recently loaded lump with a name
 *
 * @param name lump name (case-insensitive, up to 8 characters)
 * @return lump index or -1 if not found
 */
int wad_find(const char *name);
```

- `@brief` - what the function does, one line, no full stop.
- a blank ` *` line.
- one `@param` per parameter: the parameter name, then what it is.
- `@return` - what the function returns. A `void` function has no `@return`.

A longer explanation goes between `@brief` and the `@param` lines, after a blank
` *` line. From `src/wad.h` lines 50-59:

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

The definition of a public function in the `.c` file has **no** comment block, because
it is documented once, in the header. From `src/wad.c` lines 128-135:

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

### Static functions: in the source file

A **`static`** function is private to its file: no other file can call it. It has no
prototype in a header, so its Doxygen block sits right above its definition in the
`.c` file. From `src/wad.c` lines 43-54:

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

There is exactly one blank line between one function's closing `}` and the next
function's `/**`.

### Types: also documented

A `typedef struct` gets a Doxygen block with only `@brief`. From `src/gfx.h` lines
40-49:

```c
/**
 * @brief Decoded picture (wall texture or patch), stored column-major
 */
typedef struct {
  char name[9]; // Texture name (empty for patches).
  int w, h;     // Size in pixels.
  int ox, oy;   // Patch left and top offsets.
  uint8_t *px;  // Palette indices, px[x * h + y].
  uint8_t *op;  // Opacity, 1 where a patch post covered the pixel.
} pic_t;
```

## Rule 3: every function body is at most 8 lines

The **body** of a function is the code between its opening `{` and its closing `}`.
Count only the lines strictly between the brace lines. In kDOOM no body is longer than
8 lines. The script at the end of this appendix checks it.

A body of exactly 8 lines, `src/game.c` lines 81-89:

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

A function whose body is a single statement may sit on one line, which counts as one
body line. From `src/wad.c` lines 110 and 153-155:

```c
int wad_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }
```

```c
const lump_t *wad_lump(int index) { return &lumps[index]; }

int wad_count(void) { return num_lumps; }
```

### How kDOOM stays within 8 lines

The rule forces small functions. These are the tools the code uses to obey it, each
seen in the example above:

- **Split the work into helper functions.** `load_map` calls `map_load`,
  `mobj_clear`, `spawn_thing` and `spec_load` instead of doing their work itself.
- **The conditional operator** `?:` `[C11 6.5.15]` replaces a whole `if`/`else if`
  chain: `int bit = g_skill <= 2 ? 1 : g_skill == 3 ? 2 : 4;`.
- **The comma operator** `[C11 6.5.17]` runs several expressions in one statement:
  `wad_name(g_mapname, name), g_tic = 0, exiting = false, g_player.mo = NULL;` and
  `return spec_load(), g_player.mo != NULL;` (call `spec_load`, then return the
  comparison).
- **No braces around a single statement.** `if`, `for` and `while` take one statement
  `[C11 6.8.4]` `[C11 6.8.5]`; when that is all they need, kDOOM writes no braces,
  which saves the closing-brace line.
- **Tables instead of code.** Thing types (`src/info.c`), linedef specials
  (`src/spec.c`) and default animations (`src/gfx.c` line 106) are data arrays, not
  `switch` statements.

## Rule 4: no blank lines and no comments inside a body

A body is one block of code with no gaps. If a function needs a comment in the middle
to be understood, it is split into smaller functions whose names and Doxygen blocks
say what each part does. Every function above shows this: there is no `//` and no
empty line between the braces.

## Rule 5: comments on file-scope variables and struct fields

A **file-scope** variable is declared outside every function. Each one gets a `//`
comment on the line above, ending with a full stop. From `src/wad.c` lines 36-41:

```c
// Every lump from every loaded WAD, in load order.
static lump_t *lumps = NULL;
// Number of entries in `lumps`.
static int num_lumps = 0;
// Number of WAD files loaded.
static int num_files = 0;
```

Global variables shared between files are **declared** with `extern` in the header,
where the comment goes, and **defined** in the `.c` file without a comment (the
header already explains them). From `src/game.h` lines 43-48:

```c
// Ticks since the map started.
extern int g_tic;
// Current map name.
extern char g_mapname[9];
// Skill level 1..5 (1 is easiest: half damage, double ammo).
extern int g_skill;
```

and the definitions, `src/game.c` lines 40-42:

```c
int g_tic = 0;
char g_mapname[9];
int g_skill = 1;
```

Each **struct field** carries a `//` comment at the end of its line, and the comments
are lined up in one column. From `src/wad.h` lines 43-48:

```c
typedef struct {
  char name[9];        // Upper-case, NUL-terminated lump name.
  const uint8_t *data; // Lump bytes, owned by the WAD buffer.
  int32_t size;        // Lump size in bytes.
  int file;            // Index of the WAD it came from (0 = IWAD).
} lump_t;
```

Macros and constants get a `//` comment above them too. From `src/game.h` lines 40-41:

```c
// Game logic rate in ticks per second (same as the original).
#define TICRATE 35
```

## Rule 6: names

| Kind | Rule | kDOOM examples |
|------|------|----------------|
| function, variable | lower case, words joined by `_` | `file_size`, `num_lumps` |
| public function | starts with its module (file) name | `wad_find` in `wad.c`, `gfx_init` in `gfx.c` |
| global variable | starts with `g_` | `g_tic`, `g_skill`, `g_playpal` |
| type | ends in `_t` | `lump_t`, `pic_t`, `info_t` |
| macro, enum constant | upper case | `TICRATE`, `MF_SOLID`, `T_PLAYER` |
| header guard | file name in upper case, `.` becomes `_` | `WAD_H` |

## Rule 7: layout

- **Indentation** is 2 spaces per level. Tabs are not used in `src/`.
- The **opening brace** goes at the end of the line that starts the block:
  `static long file_size(FILE *f) {`.
- The `*` of a pointer sits next to the name: `const char *name`, `lump_t *l`.
- **Line length** is kept to 80 columns. Running
  `awk 'length($0)>80' src/*.c src/*.h` on the finished source finds only a few
  lines of the data table and its macros in `src/info.c`, the longest being 86
  characters (line 75).
- **Includes** come in this order: the file's own header, then other kDOOM headers
  in alphabetical order, then `"raylib.h"` if needed, then standard headers in `< >`
  in alphabetical order. From `src/map.c`:

```c
#include "map.h"
#include "gfx.h"
#include "wad.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
```

### Layout of a header file

Every `.h` file has the same shape. `src/wad.h`, after the license header:

```c
#ifndef WAD_H
#define WAD_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
```

then the types and the documented prototypes, and at the end (`src/wad.h` lines
126-130):

```c
#ifdef __cplusplus
}
#endif

#endif // WAD_H
```

- `#ifndef WAD_H` / `#define WAD_H` / `#endif` is an **include guard**: if the header
  is included twice in one source file, the second copy is skipped `[C11 6.10.1]`.
- `extern "C"` is only seen by a C++ compiler (which defines `__cplusplus`); it lets
  C++ code call the C functions. A C compiler skips those lines.
- The final `#endif` carries a `// WAD_H` comment naming the guard it closes.

### Layout of a source file

1. License header.
2. Includes.
3. File-scope `#define`s, `typedef`s and variables, each commented.
4. `static` helper functions, each with its Doxygen block, defined before the
   functions that call them (so no prototypes are needed).
5. Public functions, without comment blocks.

`src/wad.c` follows this order exactly: header (lines 1-28), includes (30-34),
variables (36-41), static helpers `file_size`, `read_file`, `set_lump`, `add_lumps`
(43-100), public functions (102-155).

## Rule 8: the Makefile and kdoom.cfg banner

Files that are not C use `#` comments, so they cannot use the Doxygen header. They
start with a banner instead. The `Makefile`, lines 1-15:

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

- A line of `=` opens and closes the banner.
- `FILE:` names the file.
- `DESCRIPTION:` says in one sentence what the file is.
- `BRIEF:` says in a few lines what it does.
- `AUTHOR:`, `CREATION DATE:` and `UPDATE DATE:` close it.
- Blank `#` lines separate the parts.

Inside the Makefile, every group of lines has a one-line `#` comment above it, and
there is one blank line between groups. `Makefile` lines 17-22:

```make
# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES

# raylib location (Windows uses the MinGW release in vendor/)
RAYLIB ?= vendor/raylib-5.5_win64_mingw-w64
```

`kdoom.cfg` uses the same banner, lines 1-16:

```
# =============================================================
# FILE: kdoom.cfg
#
# DESCRIPTION:
# Startup settings for kDOOM, a minimal Doom-format WAD engine.
#
# BRIEF:
# Read once when the game starts, from the folder kDOOM is run in
# or else the folder kdoom.exe is in. Each setting is one "key = value" line; lines starting with #
# are comments. A missing file or setting keeps the default, and
# -skill on the command line overrides the skill set here.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================
```

and, like the Makefile, a comment above each setting (lines 18-24):

```
# Window resolution in pixels (fixed, not resizable; 4:3 fills it)
width = 2304
height = 1728

# Skill level: 1 easiest (half damage, double ammo), 2 easy,
# 3 medium, 4 hard, 5 nightmare
skill = 1
```

## Checking the function rules with a script

Counting lines by hand in 25 files is slow and easy to get wrong. The Python script
below checks three rules in every `.c` file you give it:

- every function body is at most 8 lines (rule 3);
- no body contains a blank line or a line that starts with a comment (rule 4);
- every `static` function has a Doxygen block ending in `*/` on the line right above
  it (rule 2).

Save it as `check_style.py` in the kDOOM folder (next to the `Makefile`, not in
`src/`):

```python
"""Check the kDOOM function rules in C files: every function body is at
most 8 lines, has no blank lines and no comments, and every static
function has a Doxygen block (ending in */) right above it.
Usage: python check_style.py src/*.c"""
import re
import sys

MAX_BODY = 8


def strip(line):
    """Remove string literals, char literals and // comments."""
    line = re.sub(r'"(\\.|[^"\\])*"', '""', line)
    line = re.sub(r"'(\\.|[^'\\])*'", "''", line)
    return line.split("//")[0]


def functions(lines):
    """Yield (name, head_line, open_line, close_line) per function."""
    depth, head, head_at, open_at, is_fn, macro = 0, "", 0, 0, False, False
    for n, raw in enumerate(lines, 1):
        if macro or raw.lstrip().startswith("#"):
            macro = raw.rstrip().endswith("\\")
            continue
        code = strip(raw)
        if depth == 0 and not head.strip() and code.strip():
            head_at = n
        if depth == 0:
            head += " " + code
        for ch in code:
            if ch == "{" and depth == 0:
                sig = head.split("{")[0]
                is_fn = "(" in sig and "=" not in sig
                open_at = n
            if ch == "{":
                depth += 1
            if ch == "}":
                depth -= 1
            if ch == "}" and depth == 0:
                if is_fn:
                    name = re.findall(r"(\w+)\s*\(", sig)[0]
                    yield name, head_at, open_at, n, sig
                head, is_fn = "", False
        if depth == 0 and code.rstrip().endswith(";"):
            head = ""


def check(path):
    """Print every rule break in one file; return how many there were."""
    lines = open(path, encoding="ascii").read().split("\n")
    bad, count = 0, 0
    for name, head_at, open_at, close_at, sig in functions(lines):
        count += 1
        body = lines[open_at:close_at - 1]
        size = max(len(body), 1)
        if size > MAX_BODY:
            print(f"{path}:{open_at}: {name}: body has {size} lines")
            bad += 1
        for k, b in enumerate(body, open_at + 1):
            if not b.strip() or b.strip().startswith(("//", "/*")):
                print(f"{path}:{k}: {name}: blank line or comment in body")
                bad += 1
        doc = lines[head_at - 2].strip() if head_at > 1 else ""
        if sig.lstrip().startswith("static") and not doc.endswith("*/"):
            print(f"{path}:{head_at}: {name}: static function without Doxygen")
            bad += 1
    print(f"{path}: {count} functions, {bad} problems")
    return bad


total = sum(check(p) for p in sys.argv[1:])
print(f"total problems: {total}")
sys.exit(1 if total else 0)
```

How it works:

- `strip` removes string literals, character literals and `//` comments, so a `{`
  inside `"..."` or a comment does not confuse the brace counting.
- `functions` walks the file line by line and keeps `depth`, the number of open
  braces. Lines starting with `#` (the preprocessor) and their `\` continuation lines
  are skipped. Text seen at depth 0 is collected in `head`. When a `{` opens at depth
  0, the head is a function **signature** if it contains `(` and no `=`; that rule
  tells `static long file_size(FILE *f) {` (a function) from
  `static const animdef_t default_anims[] = {` (an array) and `typedef struct {`
  (a type). When the matching `}` closes back to depth 0, the function is reported
  with the line of its signature, its `{` and its `}`.
- `check` counts the body lines between `{` and `}` (a one-line function counts as
  1), looks for blank or comment lines inside, and checks the line above the
  signature.
- The script exits with status 0 when there are no problems and 1 otherwise, so it
  can be used in a Makefile or a script.

### Running it on kDOOM

From the kDOOM folder:

```sh
python check_style.py src/*.c
```

In PowerShell, `src/*.c` is not expanded by the shell, so type the file names or use
`python check_style.py (Get-ChildItem src/*.c)`. In Git Bash the line above works as
is. Real output on the finished kDOOM source:

```
src/automap.c: 7 functions, 0 problems
src/game.c: 12 functions, 0 problems
src/gfx.c: 34 functions, 0 problems
src/hud.c: 16 functions, 0 problems
src/info.c: 1 functions, 0 problems
src/main.c: 23 functions, 0 problems
src/map.c: 22 functions, 0 problems
src/mobj.c: 63 functions, 0 problems
src/player.c: 43 functions, 0 problems
src/render.c: 45 functions, 0 problems
src/sound.c: 8 functions, 0 problems
src/spec.c: 85 functions, 0 problems
src/wad.c: 13 functions, 0 problems
total problems: 0
```

All 372 function definitions pass.

### Proving it catches mistakes

A checker that never complains might simply be broken. Here is a file that breaks
every rule on purpose, `bad.c`:

```c
static int no_doc(int a) { return a; }

/**
 * @brief Too long
 */
static int too_long(int a) {
  a += 1;
  a += 2;

  a += 3;
  // a comment
  a += 4;
  a += 5;
  a += 6;
  return a;
}
```

Output of `python check_style.py bad.c`:

```
bad.c:1: no_doc: static function without Doxygen
bad.c:6: too_long: body has 9 lines
bad.c:9: too_long: blank line or comment in body
bad.c:11: too_long: blank line or comment in body
bad.c: 2 functions, 4 problems
total problems: 4
```

- `no_doc` is `static` but has no Doxygen block above it.
- `too_long` has 9 body lines (lines 7-15).
- Line 9 is blank and line 11 is a comment, both inside the body.

The script checks only the rules a program can check reliably. Run it after every
change, and check the other rules (comments on variables and fields, names, the
license header) by reading the code.

> **Next:** [Appendix 9 - Debugging](appendix-09-debugging.md)
