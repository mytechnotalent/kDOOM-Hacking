# Preamble 13 - Many Files

> **Before you start:** [Preamble 12 - Memory](preamble-12-memory.md)
>
> **Goal:** understand how kDOOM's 13 `.c` files and 12 `.h` files become one program:
> the preprocessor, headers, `extern`, `static`, compiling, and linking with raylib and
> Windows.

## Why this matters

kDOOM is 7,345 lines of C spread over 25 files in `src/`. `main.c` calls `wad_add`,
which lives in `wad.c`. The renderer reads `g_map`, which is defined in `map.c`. The
sound code calls raylib's `LoadSoundFromWave`, which lives in a library you did not
write. Something has to connect a call in one file to the code in another. That
something is two tools working in sequence, the **compiler** and the **linker**, guided
by the declarations you put in **header files**. When it goes wrong you get messages
like `undefined reference to 'InitWindow'` or `multiple definition of 'g_score'`. After
this preamble you will know exactly what they mean.

## The preprocessor

### A text editor that runs first

Before the compiler proper sees your code, the **preprocessor** rewrites it. It obeys
lines that start with `#`, called **preprocessing directives** [C11 6.10]. It does not
understand C; it works on the text. The C standard lists the steps of translation in
order (the **translation phases**): directives are executed and macros expanded in
phase 4, and the result is compiled in phase 7 [C11 5.1.1.2].

You can see the preprocessor's output with `gcc -E` (shown in "Try it").

### #include

`#include` replaces the directive "by the entire contents" of the named file
[C11 6.10.2]. There are two forms:

- `#include <stdio.h>` searches "a sequence of implementation-defined places", which
  for GCC means its own system include folders [C11 6.10.2 paragraph 2].
- `#include "wad.h"` first searches in an implementation-defined way (GCC looks in the
  folder of the file that contains the `#include`), and if that fails, falls back to the
  `<...>` search [C11 6.10.2 paragraph 3].

kDOOM uses quotes for its own headers and angle brackets for the standard library, and
lists its own first. `src/wad.c` lines 30-34:

```c
#include "wad.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
```

A `.c` file always includes its own header first. That proves the header is complete on
its own: if `wad.h` forgot to include `<stdint.h>` for `uint8_t`, `wad.c` would fail to
compile right away.

raylib's header is included with quotes too, `#include "raylib.h"` (`src/main.c`
line 37), but it is not in `src/`. The compiler finds it because the Makefile passes
`-Ivendor/raylib-5.5_win64_mingw-w64/include`. The GCC option `-I folder` adds a folder
to the include search.

### #define and macros

`#define NAME replacement` defines an **object-like macro**: every later `NAME` is
replaced with `replacement` [C11 6.10.3 paragraph 9]. Preamble 11 showed kDOOM's
constants (`SCREEN_W`, `MF_SOLID`, ...).

`#define NAME(a, b) replacement` defines a **function-like macro**: `NAME(x, y)` is
replaced with `replacement`, with `a` and `b` replaced by `x` and `y`
[C11 6.10.3 paragraph 10]. kDOOM uses these in one place, the thing table in
`src/info.c`, to avoid repeating the same 17-field brace list for every monster.
`src/info.c` lines 50-53:

```c
// Pickup item: type, sprite, frames.
#define ITEM(t, s, a) DEC(t, s, a, 20, 16, MF_SPECIAL)
// Solid decoration: type, sprite, frames.
#define SOLID(t, s, a) DEC(t, s, a, 16, 16, MF_SOLID)
```

A macro can use other macros: `ITEM` expands to `DEC(...)`, which expands again
[C11 6.10.3.4]. A `\` at the very end of a line joins it to the next line (translation
phase 2, [C11 5.1.1.2]), which is how the long `MON` macro (`src/info.c` lines 37-40)
spans four lines.

A macro can also be defined on the compiler's command line with `-D`. The kDOOM Makefile
passes `-D_USE_MATH_DEFINES`, which is the same as writing `#define _USE_MATH_DEFINES` at
the top of every file. Why that one matters is explained below.

### Include guards with #ifndef

`#ifndef NAME` keeps the lines up to the matching `#endif` only if `NAME` is not
defined as a macro [C11 6.10.1 paragraphs 5-6]. Every kDOOM header wraps its whole
contents like this. `src/wad.h` lines 30-31 and 130:

```c
#ifndef WAD_H
#define WAD_H
```

```c
#endif // WAD_H
```

This is an **include guard**. The first time a translation unit includes `wad.h`,
`WAD_H` is not defined, so the contents are kept and `WAD_H` becomes defined. Any later
`#include "wad.h"` in the same translation unit finds `WAD_H` defined and skips
everything.

Guards are needed because headers include other headers. `src/main.c` includes `gfx.h`
directly (line 32), and also includes `render.h` (line 34), which itself includes
`gfx.h` (`src/render.h` line 33). Without the guard, `pic_t` would be defined twice in
`main.c`. Two definitions of an untagged struct `typedef` are two *different* types
with the same name, which is an error. You will see the exact error message in
"Try it".

The guard name is the file name in capitals with `.` replaced by `_`, and the closing
`#endif` carries a `//` comment naming it. That is part of the code style
(Preamble 23).

### extern "C" blocks

Every kDOOM header has these lines just after its own includes, `src/wad.h` lines 36-38:

```c
#ifdef __cplusplus
extern "C" {
#endif
```

and these just before the guard's `#endif`, lines 126-128:

```c
#ifdef __cplusplus
}
#endif
```

`extern "C"` is not C. It is C++ syntax that tells a C++ compiler "these functions were
compiled by a C compiler, use C names for them". A C compiler must never define the
macro `__cplusplus` [C11 6.10.8 paragraph 3], so when kDOOM is compiled as C these lines
disappear completely. They exist so that a C++ program could include kDOOM's headers
and link to its functions. raylib's header does the same: `extern "C" {` under
`#if defined(__cplusplus)` at `[raylib.h:963-965]`, closed again at `[raylib.h:1704]`.

## Translation units

### One .c file plus everything it includes

"A source file together with all the headers and source files included via the
preprocessing directive #include is known as a preprocessing translation unit. After
preprocessing, a preprocessing translation unit is called a translation unit"
[C11 5.1.1.1]. The compiler translates each translation unit **separately**. When GCC
compiles `main.c`, it does not look at `wad.c` at all. It only knows about `wad_add`
what `wad.h` told it.

"Translation units may be separately translated and then later linked to produce an
executable program" [C11 5.1.1.1]. Compiling one translation unit produces an **object
file** (`.o`): machine code with a list of names it defines and a list of names it uses
but does not define. **Linking** is the last phase: "All external object and function
references are resolved. Library components are linked to satisfy external references
to functions and objects not defined in the current translation" [C11 5.1.1.2, phase 8].

kDOOM has 13 translation units, one per `.c` file in `src/`.

### Declarations and definitions

A **declaration** tells the compiler what a name is (its type). A **definition** is a
declaration that also creates the thing: for an object it "causes storage to be
reserved", and for a function it "includes the function body" [C11 6.7 paragraph 5].

- A function **prototype** (Preamble 8) is a declaration:
  `bool wad_add(const char *path);` in `src/wad.h` line 59.
- The function with its body is the definition: `src/wad.c` lines 117-126.

The rule kDOOM follows: **headers contain declarations, `.c` files contain
definitions.** A header can be included by many files, and that is fine for
declarations; a definition must exist exactly once in the whole program
[C11 6.9 paragraph 5].

Type definitions (`typedef struct { ... } lump_t;`), macros and enums do go in headers.
They do not reserve storage or create code; each translation unit needs its own copy to
know the layout and the values, and the guard stops a single unit from seeing them twice.

### extern variables

Some variables must be shared between files: the current map, the player, the palette.
For an object, a declaration without an initializer at file scope is normally a
**tentative definition** [C11 6.9.2 paragraph 2], so writing `map_t g_map;` in a header
would put a definition in every file that includes it. To declare without defining, add
`extern`:

```c
// The currently loaded map.
extern map_t g_map;
```

That is `src/map.h` lines 143-144. It says "a `map_t` called `g_map` exists somewhere".
The one definition is in `src/map.c` line 42:

```c
map_t g_map;
```

kDOOM's shared variables all start with `g_` and are declared `extern` in exactly one
header and defined in exactly one `.c` file:

| Variable | Declared (extern) | Defined |
|----------|-------------------|---------|
| `g_tic`, `g_mapname`, `g_skill`, `g_nomonsters` | `src/game.h` lines 44-50 | `src/game.c` lines 40-43 |
| `g_playpal`, `g_colormap` | `src/gfx.h` lines 53, 55 | `src/gfx.c` lines 84-85 |
| `g_map` | `src/map.h` line 144 | `src/map.c` line 42 |
| `g_mobjs` | `src/mobj.h` line 66 | `src/mobj.c` line 52 |
| `g_player`, `g_weapons` | `src/player.h` lines 99, 101 | `src/player.c` lines 61, 63 |

`main.c` sets `g_skill = arg_int(argc, argv, "-skill", cfg_skill);` (`src/main.c`
line 252), and `game.c` reads it when it spawns things (`src/game.c` line 82). Both
files include `game.h`, so both see the same `extern int g_skill;`, and the linker
connects both to the single `int g_skill = 1;` in `game.c`.

## Linkage and static

### Linkage

**Linkage** decides whether the same name in different places refers to the same
thing. There are three kinds: external, internal and none [C11 6.2.2 paragraph 1].

- **External linkage**: the name refers to the same object or function in every
  translation unit of the program [C11 6.2.2 paragraph 2]. Functions and file-scope
  variables have external linkage by default [C11 6.2.2 paragraph 5]. `wad_add`,
  `g_map` and `gfx_init` are external.
- **Internal linkage**: the name is private to one translation unit. A file-scope
  declaration with `static` gets internal linkage [C11 6.2.2 paragraph 3].
- **No linkage**: local variables and parameters [C11 6.2.2 paragraph 6].

### static means private to this file

kDOOM marks every function and file-scope variable that other files do not need as
`static`. In `src/wad.c` the lump table and its counts are static (lines 37-41):

```c
// Every lump from every loaded WAD, in load order.
static lump_t *lumps = NULL;
// Number of entries in `lumps`.
static int num_lumps = 0;
// Number of WAD files loaded.
static int num_files = 0;
```

and so are its helpers `file_size`, `read_file`, `set_lump` and `add_lumps`. Other files
reach the lumps only through the public functions in `wad.h` (`wad_lump`,
`wad_count`, `wad_find`, ...).

This has three benefits:

1. Two files can each have a private helper with the same name. `src/player.c` and
   `src/mobj.c` both define a `static float spread(float max)` (`src/mobj.c` line 76,
   `src/player.c` line 325); with external linkage the two would clash at link time.
2. The header lists exactly what the rest of the program may use, so it is the
   documentation of the module. That is why kDOOM documents public functions in the
   header and static ones in the `.c` file (Preamble 23).
3. The compiler knows every caller of a static function, so it is free to inline it.

You can see linkage in the object file with the `nm` tool, which lists symbols. Compiling
`src/wad.c` without optimization (`gcc -std=c11 -O0 -c src/wad.c -o wad.o`) and running
`nm wad.o` prints, among other lines:

```
000000000000018a t add_lumps
0000000000000000 t file_size
0000000000000000 b lumps
000000000000000c b num_files
0000000000000008 b num_lumps
0000000000000052 t read_file
0000000000000119 t set_lump
0000000000000337 T wad_add
00000000000005be T wad_count
0000000000000424 T wad_find
                 U fopen
                 U malloc
                 U memcmp
```

A capital letter means external, lower case means internal: `T`/`t` is code, `b` is a
zero-initialized variable, and `U` means "used here, defined somewhere else". The
linker's job is to find a definition for every `U`. (The addresses on the left are
offsets inside this one object file; with `-O2` some of the small static functions
disappear entirely because they were inlined.)

## Compiling and linking kDOOM

### One command

The Makefile (Preamble 15) builds kDOOM with a single GCC command. Running `make -n -B`
in the kDOOM folder prints the command without running it (shown here wrapped onto
several lines; it is one line):

```
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES
    -Ivendor/raylib-5.5_win64_mingw-w64/include
    src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c
    src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c
    kdoom.res -o kdoom.exe
    -Lvendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

GCC compiles each of the 13 `.c` files as its own translation unit into a temporary
object file, then runs the linker on all of them plus `kdoom.res` (the icon, Preamble 15)
and the libraries. The options:

| Option | Meaning |
|--------|---------|
| `-std=c11` | compile as C11, the standard this book cites |
| `-O2` | optimize |
| `-Wall -Wextra -Wpedantic` | turn on many warnings; `-Wpedantic` warns about anything that is not strict ISO C |
| `-D_USE_MATH_DEFINES` | define the macro `_USE_MATH_DEFINES` (below) |
| `-I...include` | add raylib's header folder to the `#include` search |
| `-o kdoom.exe` | name of the output file |
| `-L...lib` | add raylib's library folder to the library search |
| `-lraylib` | link the library file `libraylib.a` |
| `-lopengl32 -lgdi32 -lwinmm` | link three Windows system libraries |

Compiling everything in one command is simple and, for 7,345 lines, fast. Bigger
projects compile each file separately (`gcc -c file.c -o file.o`) and link the `.o`
files at the end, so that changing one file recompiles only that file. Both ways give
the same program; "Try it" does both.

### Why -D_USE_MATH_DEFINES

kDOOM uses `M_PI` (for example `src/render.c` line 2178). `M_PI` is not part of C11; the
standard's `<math.h>` does not define it. The MinGW-w64 `<math.h>` shipped with this
GCC defines `M_PI` only under a condition (from its `math.h` line 39):

```c
#if !defined(__STRICT_ANSI__) || defined(_POSIX_C_SOURCE) || defined(_POSIX_SOURCE) || defined(_XOPEN_SOURCE) || defined(_GNU_SOURCE) || defined(_BSD_SOURCE) || defined(_USE_MATH_DEFINES)
```

`-std=c11` makes GCC define `__STRICT_ANSI__`, so the first test fails; defining
`_USE_MATH_DEFINES` makes the last one succeed. "Try it" shows the error you get without
it.

### Libraries

A **static library** such as `libraylib.a` is an archive of object files. The linker
takes from it only the object files that define a name some `U` still needs. `-lraylib`
means "search for `libraylib.a` (or a shared version) in the `-L` folders and the system
folders"; that is how GCC turns `-lNAME` into a file name.

raylib itself calls Windows functions. Its window code uses GDI functions such as
`ChoosePixelFormat` and `SwapBuffers` from `gdi32`, and its timer setup calls
`timeBeginPeriod` from `winmm` `[rcore.c:3520]`. raylib's own Makefile lists the
libraries for a Windows desktop build as `-static-libgcc -lopengl32 -lgdi32 -lwinmm`
(raylib `src/Makefile` line 558), and kDOOM uses the same three.

A detail worth knowing because you will meet it if you experiment: in a test with this
toolchain, kDOOM links and runs even without `-lopengl32`, because GLFW (inside raylib)
loads `opengl32.dll` itself while the program runs
(raylib `src/external/glfw/src/wgl_context.c` line 415). Leaving out `-lgdi32` or
`-lwinmm`, however, fails at link time. kDOOM keeps `-lopengl32` to match the library
list in raylib's own Makefile.

The order matters with GNU's linker: it reads the command left to right and pulls from a
library only names that are still missing at that point. So the libraries go after the
source files, and `raylib` goes before the system libraries it needs. If you put
`-lraylib` before `win.c`, nothing is missing yet when the linker reaches the library,
and you get `undefined reference to 'InitWindow'` even though the library is on the
command line. (Verified with the toolchain in this book.)

## Reading linker errors

### undefined reference

`undefined reference to 'NAME'` means: some object file uses `NAME` (a `U` in `nm`),
and no object file or library on the command line defines it. The program compiled; it
did not link. Causes, in order of likelihood:

1. A `.c` file is missing from the command (you compiled `main.c` but not `score.c`).
2. A library is missing (`-lraylib`, or a Windows library raylib needs).
3. The definition is `static`, so it is invisible outside its own file.
4. The name is spelled differently in the declaration and the definition.
5. The library comes before the files that use it.

The message names the object file and function that made the reference. For a temporary
object file GCC prints a generated name such as `ccMehrXc.o`, followed by the source
file name.

### multiple definition

`multiple definition of 'NAME'` means two translation units both define `NAME` with
external linkage. Usually a variable was defined in a header (without `extern`) or a
function body was put in a header. The fix is the kDOOM rule: `extern` declaration in
the header, one definition in one `.c` file, or `static` if the name should be private.

### Compiler errors are different

Errors that show a source line and a caret (`^`) come from the compiler, not the
linker: missing headers, undeclared names, wrong types. Linker errors come from `ld`
(GNU's linker, run by GCC) and end with `collect2.exe: error: ld returned 1 exit
status`.

## Try it

Work in a new practice folder, not in the kDOOM folder. In the listings of tool output
below, the long folder path in front of `ld.exe` (where your GCC is installed) and the
path of your temporary folder are shortened to `...`; everything else is exactly what
the tools print. The random part of temporary file names (`ccMehrXc.o`) will differ on
your computer.

### 1. A three-file program in kDOOM style

`score.h`:

```c
#ifndef SCORE_H
#define SCORE_H

#define MAX_SCORE 999

extern int g_score;

void score_add(int points);

int score_get(void);

#endif // SCORE_H
```

`score.c`:

```c
#include "score.h"

int g_score = 0;

static int clamp(int v) { return v > MAX_SCORE ? MAX_SCORE : v; }

void score_add(int points) { g_score = clamp(g_score + points); }

int score_get(void) { return g_score; }
```

`main.c` (it includes `score.h` twice on purpose, to show the guard working):

```c
#include "score.h"
#include "score.h"
#include <stdio.h>

int main(void) {
  score_add(400);
  score_add(700);
  printf("score %d, g_score %d, max %d\n", score_get(), g_score, MAX_SCORE);
  return 0;
}
```

Build and run in one command, like the kDOOM Makefile:

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic score.c main.c -o game.exe
./game.exe
```

```
score 999, g_score 999, max 999
```

Now compile each file separately and link the object files:

```sh
gcc -std=c11 -Wall -c score.c -o score.o
gcc -std=c11 -Wall -c main.c -o main.o
gcc score.o main.o -o game2.exe
./game2.exe
```

```
score 999, g_score 999, max 999
```

### 2. See what the preprocessor did

```sh
gcc -std=c11 -E -P main.c
```

prints about 1,100 lines, almost all from `<stdio.h>`. The end of the output is your
`main` with the macro replaced:

```
int main(void) {
  score_add(400);
  score_add(700);
  printf("score %d, g_score %d, max %d\n", score_get(), g_score, 999);
  return 0;
}
```

and near the top, the contents of `score.h` appear only once:

```
extern int g_score;
void score_add(int points);
int score_get(void);
```

To list the headers a file pulls in, use `-H`. Run in the kDOOM folder (this only
reads the files; `-fsyntax-only` makes GCC check the code without writing anything):

```sh
gcc -std=c11 -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include -H -fsyntax-only src/main.c
```

Among the system headers it prints these lines (dots show nesting depth):

```
. src/automap.h
.. src/render.h
... src/gfx.h
... src/mobj.h
.... src/info.h
.... src/map.h
. src/game.h
.. src/player.h
. src/hud.h
. src/sound.h
. src/wad.h
. vendor/raylib-5.5_win64_mingw-w64/include/raylib.h
```

`main.c` includes `render.h` and `gfx.h` directly (lines 32 and 34), but they appear
only once, nested under `automap.h`, where they were first reached. `map.h` is included
by `mobj.h` and again by `player.h`, and also appears once. The later includes were
skipped thanks to the guards.

### 3. Break the link on purpose

Leave `score.c` off the command:

```sh
gcc -std=c11 main.c -o broken.exe
```

```
...ld.exe: ...\Temp\ccMehrXc.o:main.c:(.text+0x16): undefined reference to `score_add'
...ld.exe: ...\Temp\ccMehrXc.o:main.c:(.text+0x20): undefined reference to `score_add'
...ld.exe: ...\Temp\ccMehrXc.o:main.c:(.text+0x2e): undefined reference to `score_get'
...ld.exe: ...\Temp\ccMehrXc.o:main.c:(.rdata$.refptr.g_score[.refptr.g_score]+0x0): undefined reference to `g_score'
collect2.exe: error: ld returned 1 exit status
```

Each use of a missing name is reported (`score_add` is called twice).

Try to call a `static` function from another file. `private.c`:

```c
#include "score.h"

int clamp(int v);

int main(void) { return clamp(5000) == MAX_SCORE ? 0 : 1; }
```

```sh
gcc -std=c11 score.c private.c -o p.exe
```

```
...ld.exe: ...\Temp\ccoR3DdU.o:private.c:(.text+0x13): undefined reference to `clamp'
collect2.exe: error: ld returned 1 exit status
```

`clamp` exists in `score.c`, but it is `static`, so its name is not visible to the
linker.

Define a shared variable twice. `twice.c` contains one line, `int g_score = 5;`:

```sh
gcc -std=c11 score.c main.c twice.c -o t.exe
```

```
...ld.exe: ...\Temp\ccKGr5Om.o:twice.c:(.data+0x0): multiple definition of `g_score'; ...\Temp\ccyg96U9.o:score.c:(.bss+0x0): first defined here
collect2.exe: error: ld returned 1 exit status
```

### 4. Remove an include guard

`pic.h` has no guard:

```c
typedef struct {
  int w, h;
} pic_t;
```

`guard.c` includes it twice:

```c
#include "pic.h"
#include "pic.h"

int main(void) { return 0; }
```

```sh
gcc -std=c11 guard.c -o g.exe
```

```
In file included from guard.c:2:
pic.h:3:3: error: conflicting types for 'pic_t'; have 'struct <anonymous>'
    3 | } pic_t;
      |   ^~~~~
In file included from guard.c:1:
pic.h:3:3: note: previous declaration of 'pic_t' with type 'pic_t'
    3 | } pic_t;
      |   ^~~~~
```

This one is a compiler error (it shows source lines), not a linker error. Add
`#ifndef PIC_H`, `#define PIC_H` and `#endif // PIC_H` around the contents and it
compiles.

### 5. M_PI and -D

`pi.c`:

```c
#include <math.h>
#include <stdio.h>

int main(void) {
  printf("M_PI = %f\n", M_PI);
  return 0;
}
```

```sh
gcc -std=c11 pi.c -o pi.exe
```

```
pi.c: In function 'main':
pi.c:5:25: error: 'M_PI' undeclared (first use in this function)
    5 |   printf("M_PI = %f\n", M_PI);
      |                         ^~~~
pi.c:5:25: note: each undeclared identifier is reported only once for each function it appears in
```

```sh
gcc -std=c11 -D_USE_MATH_DEFINES pi.c -o pi.exe
./pi.exe
```

```
M_PI = 3.141593
```

### 6. Link against raylib

Still in your practice folder, write `win.c`:

```c
#include "raylib.h"

int main(void) {
  InitWindow(320, 200, "link test");
  return 0;
}
```

Set a variable to the raylib folder inside your kDOOM folder (adjust the path to where
your kDOOM is), then link three ways. In PowerShell:

```sh
$R = "C:\path\to\kDOOM\vendor\raylib-5.5_win64_mingw-w64"
gcc -std=c11 -I"$R\include" win.c -o win.exe
gcc -std=c11 -I"$R\include" win.c -o win.exe -L"$R\lib" -lraylib
gcc -std=c11 -I"$R\include" win.c -o win.exe -L"$R\lib" -lraylib -lopengl32 -lgdi32 -lwinmm
```

The first fails with one error, because no raylib code is linked at all:

```
...ld.exe: ...\Temp\ccoTEK0z.o:win.c:(.text+0x22): undefined reference to `InitWindow'
collect2.exe: error: ld returned 1 exit status
```

The second finds `InitWindow` in `libraylib.a`, but raylib's own object files need
Windows functions, so it fails with 27 `undefined reference` lines. The first four:

```
...ld.exe: ...\lib/libraylib.a(rcore.o):rcore.c:(.text+0x1e9ab): undefined reference to `__imp_timeEndPeriod'
...ld.exe: ...\lib/libraylib.a(rcore.o):rcore.c:(.text+0x238e5): undefined reference to `__imp_timeBeginPeriod'
...ld.exe: ...\lib/libraylib.a(rglfw.o):rglfw.c:(.text+0x3423): undefined reference to `__imp_CreateRectRgn'
...ld.exe: ...\lib/libraylib.a(rglfw.o):rglfw.c:(.text+0x345f): undefined reference to `__imp_DeleteObject'
```

The message now names the library member (`rcore.o` inside `libraylib.a`) that made
the reference. The third command links with no output. (Do not run `win.exe`; it opens
a window and exits at once.)

## Checkpoint

You can now:

- explain what the preprocessor does with `#include`, `#define`, `#ifndef` and `-D`
- write a header with an include guard and the `extern "C"` block, and say why each is
  there
- say what a translation unit is and why the compiler sees only one at a time
- put declarations in headers, definitions in `.c` files, and `extern` on shared
  variables
- use `static` to keep names private, and read `T`, `t`, `b` and `U` in `nm` output
- read kDOOM's GCC command option by option
- diagnose `undefined reference` and `multiple definition` errors

## Exercises

1. In which file and on which line is `g_tic` defined, and in which header is it
   declared? Why does the header say `extern`?
2. What would happen if `src/wad.c` declared `lumps` without `static`, and another file
   also had a file-scope variable `lumps` with external linkage?
3. A beginner puts `int g_count = 0;` in `count.h` and includes it from `a.c` and
   `b.c`. Which error appears, and from which tool? How do you fix it?
4. Why do kDOOM headers wrap their contents in `#ifdef __cplusplus extern "C" { ...`
   when kDOOM is written in C?
5. You build kDOOM and get `undefined reference to 'gfx_init'`. List two possible
   causes.
6. Which of these belong in a header: (a) `typedef struct { float x, y; } vertex_t;`,
   (b) `map_t g_map;`, (c) `bool map_load(const char *name);`, (d) the body of
   `map_load`, (e) `#define SCREEN_W 320`?
7. Why does the Makefile put `-lraylib -lopengl32 -lgdi32 -lwinmm` at the end of the
   command instead of the start?
8. `nm wad.o` shows `U memcmp` at `-O0` but not at `-O2`. Where did the call go?

## Answers

1. `int g_tic = 0;` in `src/game.c` line 40, declared as `extern int g_tic;` in
   `src/game.h` line 44. Without `extern` the header line would be a (tentative)
   definition in every file that includes `game.h` [C11 6.9.2], instead of a declaration
   that refers to the one definition.
2. Both would have external linkage and refer to "the same object" by name
   [C11 6.2.2 paragraph 2], so there would be two definitions of one name: if both are
   initialized, the linker reports `multiple definition of 'lumps'`. With `static`,
   each file's `lumps` is a separate, private object.
3. `multiple definition of 'g_count'`, from the linker (`ld`). Fix: write
   `extern int g_count;` in `count.h` and `int g_count = 0;` in exactly one `.c` file.
4. So a C++ program can include them and call kDOOM's functions with C linkage. A C
   compiler never defines `__cplusplus` [C11 6.10.8 paragraph 3], so in C the lines
   vanish.
5. `src/gfx.c` is not on the command line (for example the Makefile's `SRC` was
   changed), or `gfx_init` was made `static` or renamed in `gfx.c` but not in `gfx.h`.
6. (a), (c) and (e) belong in a header. (b) must be `extern map_t g_map;` in the header,
   with `map_t g_map;` in one `.c` file. (d), a function body, belongs in a `.c` file.
7. GNU's linker searches a library only for names still undefined at the point it reaches
   the library. Placed first, nothing is undefined yet, so nothing is taken from them,
   and the references from kDOOM's files later stay unresolved.
8. At `-O2` GCC replaced the small fixed-size comparisons (9 bytes, 3 bytes) with inline
   machine instructions, so there is no call to `memcmp` left to resolve.

> **Next:** [Preamble 14 - The Standard Library](preamble-14-the-standard-library.md)
