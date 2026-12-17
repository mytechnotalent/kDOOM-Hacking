# Preamble 15 - Make

> **Before you start:** [Preamble 14 - The Standard Library](preamble-14-the-standard-library.md)
>
> **Goal:** understand what `make` does, read every line of the kDOOM Makefile, and write
> a Makefile of your own in the same style.

## Why this matters

Preamble 13 ended with this command, which builds kDOOM:

```
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c kdoom.res -o kdoom.exe -Lvendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

Nobody wants to type that, and it is not even enough: `kdoom.res` must be built first by
another tool. **Make** is the program that remembers these commands for you, runs them
in the right order, and skips work that is already done. With the kDOOM Makefile, the
whole build is one word:

```sh
make
```

This preamble explains the 71 lines that make that possible.

## What make does

### Targets, prerequisites and recipes

`make` reads a file named `Makefile` in the current folder. The file is mostly a list of
**rules**. A rule has three parts:

```make
target: prerequisites
	recipe
```

- The **target** is usually a file to be made, such as `kdoom.exe`.
- The **prerequisites** are the files it is made from, such as the `.c` files.
- The **recipe** is one or more command lines that make the target from the
  prerequisites. Each recipe line **must start with a tab character**, not spaces.

### When a recipe runs

When you ask make for a target, it:

1. Makes sure each prerequisite is up to date first (if a prerequisite is itself the
   target of another rule, that rule is considered first).
2. Runs the target's recipe if the target file does not exist, or if any prerequisite
   file is **newer** than the target (its modification time is later).
3. Otherwise does nothing and says so.

That is why a second `make` right after a successful build prints:

```
make: Nothing to be done for 'all'.
```

and why editing any `.c` or `.h` file in `src/` makes the next `make` rebuild kDOOM. You
will see both in "Try it".

### The default target

`make` with no target builds the **first** target in the Makefile. By convention it is
called `all`. You can name any other target on the command line: `make clean`,
`make run`.

### Dry runs with -n

`make -n` ("no-op") prints the commands make *would* run, without running them. It is
the safest way to learn what a Makefile does, and every command output in this preamble
comes from it. `make -n -B` adds "always make": it pretends every target is out of date,
so it prints the full build even when kDOOM is already built.

### make on Windows

The WinLibs GCC package used in this book includes GNU Make under the name
`mingw32-make` (see `sources.md`). If your installation also has a command named `make`
(Preamble 0 shows how to get one), both behave the same for this Makefile. The outputs
in this preamble were produced with GNU Make 4.4.1; `mingw32-make --version` from WinLibs
reports the same version, and `mingw32-make -n -B` prints the same commands. Wherever
this book types `make`, you can type `mingw32-make`.

## Variables

### Defining and using variables

A **variable** holds a piece of text. `NAME := text` sets it; `$(NAME)` is replaced by
the text wherever it appears. Variable names are case-sensitive, and by convention the
ones a Makefile uses as settings are in capitals.

### := versus =

GNU make has two main flavors of variable (the GNU make manual section "The Two Flavors
of Variables"):

- `NAME := text` is **simply expanded**: any `$(...)` inside `text` is replaced **once,
  right now**, and the result is stored.
- `NAME = text` is **recursively expanded**: the text is stored as written, and
  `$(...)` inside it is replaced **each time `NAME` is used**, with the values at that
  time.

The difference shows when a variable changes later. This test file (`vars.mk`, in
"Try it") does:

```make
NAME := first
LATE = $(NAME)
NOW := $(NAME)
NAME := second
```

and printing them gives `LATE=second NOW=first`. `LATE` looked up `NAME` when it was
used; `NOW` copied it when it was defined. The kDOOM Makefile uses `:=` everywhere it
sets a value, so every variable means exactly what it said on the line where it was set.

### ?= : set only if not already set

`NAME ?= text` sets `NAME` only if it has no value yet (GNU make manual section "Setting
Variables"). A value can come from two places before the Makefile is read:

- **The command line:** `make RAYLIB=C:/raylib` or `make "MAP=2 3" run`. A variable set
  on the command line overrides assignments in the Makefile (section "Overriding
  Variables").
- **The environment:** every environment variable of the shell is also a make variable
  (section "Variables from the Environment"). An assignment in the Makefile with `:=`
  or `=` replaces it; `?=` keeps it.

kDOOM uses `?=` for exactly the three settings a user may reasonably want to change:
`RAYLIB`, `IWAD` and `MAP`. Everything else uses `:=`. Verified with dry runs in the
kDOOM folder:

```sh
make -n IWAD=wad/my.wad MAP=MAP01 run
```

```
kdoom.exe -iwad wad/my.wad -warp MAP01
```

```sh
make -n "MAP=1 3" run
```

```
kdoom.exe -iwad wad/doom1.wad -warp 1 3
```

Setting `IWAD` in the environment works too, because of `?=`. In Git Bash:

```sh
IWAD=wad/x.wad make -n run
```

```
kdoom.exe -iwad wad/x.wad -warp 1 1
```

But `CC` is set with `:=`, so an environment `CC=clang` is replaced by `gcc` (the dry run
still prints `gcc ...`). On the command line, `make -n -B CC=clang` does print
`clang ...`, because command-line values win.

### $(wildcard ...)

`$(wildcard pattern)` is a **function**: it expands to the list of existing files that
match the pattern, separated by spaces (section "The Function wildcard"). `*` matches
any characters. In the kDOOM folder, `$(wildcard src/*.c)` expands to:

```
src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c
```

(the list printed by the dry run, in alphabetical order with this make). This is how
kDOOM's Makefile never needs editing when a source file is added: a new `src/x.c` is
picked up automatically.

## Conditionals

`ifeq (a,b)` ... `else` ... `endif` keeps the first group of lines if the two texts are
equal and the second group otherwise (section "Conditional Parts of Makefiles"). The test
happens while make reads the Makefile, before any rule runs.

kDOOM tests the variable `OS`. Windows defines an environment variable `OS` with the
value `Windows_NT`, and make sees it as a make variable. A
test Makefile in "Try it" prints `OS=Windows_NT origin=environment` (`$(origin OS)` is a
make function that says where a variable came from). On Linux and macOS no `OS` variable
is normally set, so the `else` branch is used.

You can watch the other branch by overriding `OS` on the command line:

```sh
make -n -B OS=Linux
```

```
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES  src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c  -o kdoom -lraylib -lm
```

No `-I`, no `kdoom.res`, output `kdoom`, and `-lraylib -lm` (the two spaces are where the
empty `INCLUDES` and `RES` were).

## The shell

Make runs each recipe line by handing it to a **shell** (a command interpreter,
Preamble 3). By default GNU make uses `/bin/sh`, a Unix shell. On Windows there may or
may not be one, depending on what is installed. The kDOOM Makefile sets
`SHELL := cmd.exe` in its Windows branch (section "Choosing the Shell"), so its recipes
always run in the Windows command interpreter `cmd.exe`, which every Windows has. That
is what the comment on Makefile line 33 means: "Windows recipes run in cmd.exe so make
works from PowerShell, cmd and Git Bash". Whatever terminal you type `make` in, the
recipes see the same shell.

This matters for the `clean` recipe, which uses `cmd.exe` commands:

```
(if exist kdoom.exe del /Q kdoom.exe) & (if exist kdoom.res del /Q kdoom.res)
```

- `if exist FILE COMMAND` runs `COMMAND` only if `FILE` exists, so `clean` does not fail
  when there is nothing to delete.
- `del /Q FILE` deletes a file without asking for confirmation (`/Q` is "quiet").
- `&` in `cmd.exe` separates two commands on one line; both run.
- The parentheses group each `if` with its own command. Without them, `cmd.exe` reads
  everything after the condition, including `& if exist kdoom.res ...`, as the command
  of the first `if`: in `if cond cmd1 & cmd2`, `cmd2` runs only when `cond` is true. So
  if `kdoom.exe` were already gone, `kdoom.res` would never be deleted. You can check
  this in any terminal (in Git Bash type `cmd //c` instead of `cmd /c`):

  ```sh
  cmd /c "if exist nofile echo A & echo B"
  cmd /c "(if exist nofile echo A) & (echo B)"
  ```

  The first prints nothing at all; the second prints `B`.

On Linux and macOS the `else` branch uses `rm -f kdoom`, where `-f` means "do not
complain if it is missing".

## .PHONY

A target like `clean` or `run` is not a file; it is just a name for an action. If a file
named `clean` happened to exist in the folder, make would see that the target "exists"
and has no prerequisites, so it is up to date, and it would do nothing. Declaring the
targets **phony** with `.PHONY: all clean run` tells make they are not files: their
recipes always run when asked for (section "Phony Targets").

Tested in a practice folder with a file named `clean` present:

```
## without .PHONY
make: 'clean' is up to date.
## with .PHONY
if exist score.exe del /Q score.exe
```

## The kDOOM Makefile, line by line

Here is the whole file, 71 lines. Recipe lines (59, 63, 67 and 71) start with one tab.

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

# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES

# raylib location (Windows uses the MinGW release in vendor/)
RAYLIB ?= vendor/raylib-5.5_win64_mingw-w64

# Sources and header dependencies
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)

# Default WAD and map for the run target
IWAD ?= wad/doom1.wad
MAP ?= 1 1

# Executable, link flags and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := kdoom.exe
  INCLUDES := -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
  RES := kdoom.res
  RUN := $(BIN)
  CLEAN := (if exist $(BIN) del /Q $(BIN)) & (if exist $(RES) del /Q $(RES))
else
  BIN := kdoom
  INCLUDES :=
  LDFLAGS := -lraylib -lm
  RES :=
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif

# Phony targets
.PHONY: all clean run

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS) $(RES)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) $(RES) -o $(BIN) $(LDFLAGS)

# Icon resource rule (Windows)
kdoom.res: res/kdoom.rc res/kdoom.ico
	windres res/kdoom.rc -O coff -o kdoom.res

# Run target
run: $(BIN)
	$(RUN) -iwad $(IWAD) -warp $(MAP)

# Clean target
clean:
	$(CLEAN)
```

### Lines 1-15: the banner

```make
# =============================================================
# FILE: Makefile
```

In a Makefile, `#` starts a **comment** that runs to the end of the line; make ignores
it. Lines 1 and 15 are rules of `=` signs that frame the banner. Line 2 names the file.

```make
#
# DESCRIPTION:
# Build kDOOM, a minimal Doom-format WAD engine, with GCC and raylib.
```

Lines 3-5: an empty comment line as a spacer, then a one-sentence description of what
this file is for.

```make
#
# BRIEF:
# Compiles every source file in src/ into one executable that plays
# Doom WADs and maps made in a map editor, with the game
# icon from res/ embedded on Windows.
```

Lines 6-10: a short summary of how it does it: every source file, one executable, the
icon on Windows.

```make
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================
```

Lines 11-15: author and dates, then the closing rule. The same banner layout, with `//`
instead of `#`, heads `res/kdoom.rc` (its first 15 lines). This is the project's style for
files that are not C source; C files use the Doxygen license header instead
(Preamble 23).

Line 16 is blank. The Makefile separates every group of lines with one blank line, and
every group starts with a one-line comment saying what it is.

### Lines 17-19: compiler and flags

```make
# Compiler and flags
CC := gcc
```

Line 17 is the group comment. Line 18 sets `CC`, the C compiler command. `CC` is the
conventional name; make has a built-in default for it, and `:=` replaces that default
with `gcc`.

```make
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES
```

Line 19 sets `CFLAGS`, the conventional name for C compiler options. Preamble 13 explains
each option: C11, optimization level 2, three sets of warnings, and the macro that makes
`M_PI` available.

### Lines 21-22: where raylib is

```make
# raylib location (Windows uses the MinGW release in vendor/)
RAYLIB ?= vendor/raylib-5.5_win64_mingw-w64
```

`RAYLIB` is the folder that holds raylib's `include` and `lib` folders. The default is the
prebuilt raylib 5.5 for MinGW inside the project's `vendor` folder. Because of `?=`, you
can point it elsewhere without editing the file:

```sh
make -n -B RAYLIB=C:/raylib
```

prints a command containing `-IC:/raylib/include` and `-LC:/raylib/lib`.

### Lines 24-26: source and header lists

```make
# Sources and header dependencies
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
```

`SRC` is every `.c` file in `src/` (13 files), `HEADERS` every `.h` file (12 files). Both
are computed once, with `:=`. `SRC` goes on the compiler command line; `HEADERS` is used
only as prerequisites, so that changing any header triggers a rebuild ("header
dependencies").

### Lines 28-30: what to run

```make
# Default WAD and map for the run target
IWAD ?= wad/doom1.wad
MAP ?= 1 1
```

`IWAD` is the WAD passed to kDOOM by `make run`, the shareware `doom1.wad` that ships with
kDOOM. `MAP` is the value after `-warp`: `1 1` means episode 1, map 1 (Chapter 34
explains `-warp`). Both use `?=` so you can write `make run MAP="1 3"`.

### Lines 32-49: per-platform settings

```make
# Executable, link flags and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
```

Lines 32-33 are the group comment (two lines this time). Line 34 starts the conditional:
the lines up to `else` are used on Windows. Inside the conditional, kDOOM indents each
assignment by two spaces for readability. Spaces before a variable assignment are
allowed; only recipe lines need tabs.

```make
  SHELL := cmd.exe
  BIN := kdoom.exe
```

Line 35 makes recipes run in `cmd.exe` (see "The shell"). Line 36 names the output file;
Windows programs end in `.exe`.

```make
  INCLUDES := -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

Line 37: the `-I` option that lets `#include "raylib.h"` find raylib's header. Line 38:
the linker options, `LDFLAGS` by convention: search raylib's `lib` folder, link
`libraylib.a`, then the three Windows libraries raylib needs (Preamble 13).

```make
  RES := kdoom.res
  RUN := $(BIN)
```

Line 39: the compiled icon resource, which is both a prerequisite of the executable and
an input to the linker. Line 40: the command that starts the game. `cmd.exe` finds a
program in the current folder by name, so this is just `kdoom.exe`.

```make
  CLEAN := (if exist $(BIN) del /Q $(BIN)) & (if exist $(RES) del /Q $(RES))
```

Line 41: the `cmd.exe` command that deletes the two build outputs, each only if it
exists. Each `if` is in its own parentheses so that the second deletion does not depend
on the first file existing (see "The shell").

```make
else
  BIN := kdoom
  INCLUDES := $(shell pkg-config --cflags raylib 2>/dev/null) -pthread
  LDFLAGS := $(shell pkg-config --libs raylib 2>/dev/null || echo -lraylib) -pthread -lm
```

Line 42 starts the other branch, used when `OS` is not `Windows_NT`. Line 43: Linux and
macOS programs have no extension. Line 44 sets `INCLUDES` to nothing: there, raylib is
expected to be installed where the compiler looks by default. Line 45 links raylib and
`libm`, the maths library (Preamble 14).

```make
  RES :=
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif
```

Line 46: no icon resource outside Windows, so `RES` is empty and disappears from the
prerequisites and the command. Line 47: Unix shells normally do not search the current
folder for programs, so the command is `./kdoom`. Line 48: delete the executable. Line 49 ends the
conditional.

### Lines 51-52: phony targets

```make
# Phony targets
.PHONY: all clean run
```

`all`, `clean` and `run` are action names, not files (see ".PHONY").

### Lines 54-55: the default target

```make
# Default target
all: $(BIN)
```

`all` is the first target in the file, so plain `make` builds it. It has no recipe;
it only depends on `$(BIN)`, so making `all` means making `kdoom.exe` (or `kdoom`).

### Lines 57-59: building the executable

```make
# Executable rule
$(BIN): $(SRC) $(HEADERS) $(RES)
```

Line 58 is the main rule. The target is `kdoom.exe`. The prerequisites are all 13 `.c`
files, all 12 `.h` files and `kdoom.res`. If any of them is newer than `kdoom.exe`, or
`kdoom.exe` does not exist, the recipe runs. Because `kdoom.res` is a prerequisite, make
first checks the rule for `kdoom.res` (line 62) and builds it if needed.

```make
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) $(RES) -o $(BIN) $(LDFLAGS)
```

Line 59, the recipe, after expansion on Windows, is the long command at the top of this
preamble. The order is the one Preamble 13 requires: options, sources, the resource
object, the output name, then the libraries last.

### Lines 61-63: the icon resource

```make
# Icon resource rule (Windows)
kdoom.res: res/kdoom.rc res/kdoom.ico
	windres res/kdoom.rc -O coff -o kdoom.res
```

`windres` is the **resource compiler** from GNU binutils, installed with GCC. A Windows
program can carry **resources** (icons, version information) inside its `.exe`. They are
described in a resource script, `res/kdoom.rc`, whose only statement is (after its
15-line banner):

```
GLFW_ICON ICON "res/kdoom.ico"
```

This names an icon resource `GLFW_ICON` and takes its pixels from `res/kdoom.ico`. The
recipe options: `-O coff` chooses the output format (`--output-format`), here COFF, the
object file format that GCC's linker reads, and `-o kdoom.res` names the output file.
Despite its `.res` name, the result is an ordinary object file; the `file` tool reports
`kdoom.res: x86-64 COFF object file`, with one section named `.rsrc`. That is why it
can simply be listed on the `gcc` command line next to the `.c` files.

The prerequisites are the script and the icon, so changing either rebuilds `kdoom.res`,
which in turn (being newer than `kdoom.exe`) relinks the game.

Why the name `GLFW_ICON`: raylib's window layer, GLFW, looks for an icon resource with
exactly that name when it creates its window class, and uses it for the window and the
taskbar (raylib `src/external/glfw/src/win32_window.c` lines 1297-1300):

```c
        // Load user-provided icon if available
        wc.hIcon = LoadImageW(GetModuleHandleW(NULL),
                              L"GLFW_ICON", IMAGE_ICON,
                              0, 0, LR_DEFAULTSIZE | LR_SHARED);
```

This rule is used only on Windows: on other systems `RES` is empty, so nothing depends
on `kdoom.res`.

### Lines 65-67: running

```make
# Run target
run: $(BIN)
	$(RUN) -iwad $(IWAD) -warp $(MAP)
```

`make run` first brings `kdoom.exe` up to date (it is a prerequisite), then starts it
with the WAD and map from `IWAD` and `MAP`. Dry run:

```sh
make -n run
```

```
kdoom.exe -iwad wad/doom1.wad -warp 1 1
```

### Lines 69-71: cleaning

```make
# Clean target
clean:
	$(CLEAN)
```

`make clean` deletes the build outputs so the next `make` starts from scratch. No
prerequisites. Dry run:

```sh
make -n clean
```

```
(if exist kdoom.exe del /Q kdoom.exe) & (if exist kdoom.res del /Q kdoom.res)
```

### What make -n prints in the kDOOM folder

With kDOOM already built:

```sh
make -n
```

```
make: Nothing to be done for 'all'.
```

Nothing is out of date, so even a dry run has nothing to print. Forcing everything with
`-B` shows the two recipes in the order make would run them, `kdoom.res` first because
the executable depends on it:

```sh
make -n -B
```

```
windres res/kdoom.rc -O coff -o kdoom.res
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c kdoom.res -o kdoom.exe -Lvendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

And asking for a target that has no rule:

```sh
make -n nothing
```

```
make: *** No rule to make target 'nothing'.  Stop.
```

### The style rules, summarized

- A 15-line `#` banner: FILE, DESCRIPTION, BRIEF, AUTHOR, CREATION DATE, UPDATE DATE.
- Every group of lines has a one-line `#` comment above it and a blank line after it.
- `:=` for values, `?=` only for settings the user may override.
- Platform differences live in one `ifeq ($(OS),Windows_NT)` block; rules below it use
  only variables.
- Targets that are not files are listed in `.PHONY`.
- Exactly one tab before each recipe line.

## Try it

Work in a new practice folder, not in the kDOOM folder.

### 1. A Makefile in kDOOM style

Make this layout:

```
score/
  Makefile
  src/
    main.c
    score.c
    score.h
```

Use `score.c` and `score.h` from Preamble 13 "Try it". `src/main.c`:

```c
#include "score.h"
#include <stdio.h>

int main(void) {
  score_add(400);
  score_add(700);
  printf("score %d, max %d\n", score_get(), MAX_SCORE);
  return 0;
}
```

`Makefile` (the recipe lines begin with a **tab**; if your editor turns tabs into
spaces, switch that off for Makefiles):

```make
# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build the score demo with GCC.
#
# BRIEF:
# Compiles every source file in src/ into one executable.
#
# AUTHOR: Your Name
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================

# Compiler and flags
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# Sources and header dependencies
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)

# Executable and shell commands per platform
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  BIN := score.exe
  RUN := $(BIN)
  CLEAN := if exist $(BIN) del /Q $(BIN)
else
  BIN := score
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif

# Phony targets
.PHONY: all clean run

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o $(BIN)

# Run target
run: $(BIN)
	$(RUN)

# Clean target
clean:
	$(CLEAN)
```

In PowerShell, in the `score` folder:

```sh
make
make
make run
```

```
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic src/main.c src/score.c -o score.exe
make: Nothing to be done for 'all'.
score.exe
score 999, max 999
```

The first `make` built; the second found nothing to do; `make run` found `score.exe` up
to date and ran it (make prints each recipe line before running it, which is why
`score.exe` appears before the program's output).

Now change the header's modification time, as an edit would, and build again:

```sh
(Get-Item src\score.h).LastWriteTime = Get-Date
make
```

```
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic src/main.c src/score.c -o score.exe
```

(In Git Bash, `touch src/score.h` does the same. If you run it within the same second as
the previous build, make may not see the header as newer; wait a moment.)

Clean up:

```sh
make -n clean
make clean
make clean
```

```
if exist score.exe del /Q score.exe
if exist score.exe del /Q score.exe
if exist score.exe del /Q score.exe
```

The second `make clean` does not fail even though there is nothing left to delete,
thanks to `if exist`.

### 2. Break the tab rule

Replace the tab before `$(CC)` with four spaces and run `make`:

```
Makefile:43: *** missing separator.  Stop.
```

Line 43 is the recipe line. Put the tab back.

### 3. Variables and the environment

Save this as `vars.mk` in the same folder (the four recipe lines begin with a tab; `@`
at the start of a recipe line stops make from printing the line before running it):

```make
NAME := first
LATE = $(NAME)
NOW := $(NAME)
NAME := second
RAYLIB ?= vendor/raylib
MAP ?= 1 1
SRC := $(wildcard src/*.c)

.PHONY: show
show:
	@echo LATE=$(LATE) NOW=$(NOW)
	@echo RAYLIB=$(RAYLIB) MAP=$(MAP)
	@echo SRC=$(SRC)
	@echo OS=$(OS) origin=$(origin OS)
```

`-f` tells make which file to read instead of `Makefile`:

```sh
make -f vars.mk
make -f vars.mk RAYLIB=C:/raylib "MAP=2 3"
```

```
LATE=second NOW=first
RAYLIB=vendor/raylib MAP=1 1
SRC=src/main.c src/score.c
OS=Windows_NT origin=environment
LATE=second NOW=first
RAYLIB=C:/raylib MAP=2 3
SRC=src/main.c src/score.c
OS=Windows_NT origin=environment
```

(This file has no `SHELL := cmd.exe`, so on Windows make picks a shell itself; `echo`
works in all of them.)

### 4. Dry-run the real thing

In the kDOOM folder, run each of these and compare with the outputs shown in this
preamble. None of them builds or deletes anything:

```sh
make -n
make -n -B
make -n run
make -n clean
make -n -B OS=Linux
```

## Checkpoint

You can now:

- explain targets, prerequisites and recipes, and when make runs a recipe
- use `make -n` and `make -n -B` to see what a Makefile would do
- tell `:=`, `=` and `?=` apart and override variables from the command line
- use `$(wildcard ...)`, `ifeq`/`else`/`endif` and `.PHONY`
- explain why kDOOM sets `SHELL := cmd.exe` on Windows and what its `clean` command does
- explain every line of the kDOOM Makefile, including the `windres` rule and the
  `GLFW_ICON` name
- write a Makefile in the kDOOM banner style

## Exercises

1. You edit `src/render.h` and run `make`. Which rule's recipe runs, and why? Does
   `windres` run?
2. What does `make -n run MAP=E1M5` print in the kDOOM folder?
3. Why is `RES` empty in the non-Windows branch, and what would go wrong on Linux if it
   were `kdoom.res`?
4. What would `make clean` do on Windows if the `SHELL := cmd.exe` line were removed and
   make chose a Unix-style shell from Git Bash?
5. A user has an environment variable `RAYLIB=D:/libs/raylib`. Which raylib does
   `make` use, and why? What if the Makefile used `RAYLIB := ...` instead?
6. Add a target `debug` to your score Makefile that builds `score_debug.exe` with
   `-O0 -g` instead of `-O2`. Should it be in `.PHONY`?
7. What does `-O coff` mean in the `windres` command, and why can `kdoom.res` then be
   given to `gcc` like a source file?
8. Why does `all` come before every other rule in the file?

## Answers

1. The executable rule (line 58): `src/render.h` is in `$(HEADERS)`, a prerequisite of
   `kdoom.exe`, and is now newer than it, so line 59 runs and recompiles everything.
   `windres` does not run: `kdoom.res` is newer than `res/kdoom.rc` and `res/kdoom.ico`.
2. `kdoom.exe -iwad wad/doom1.wad -warp E1M5` (the command-line `MAP` replaces the
   `?=` default; if `kdoom.exe` were missing or out of date, the build commands would be
   printed first).
3. Embedding an icon resource is a Windows feature; a Linux executable has no place for
   it and a Linux system normally has no `windres`. With `RES := kdoom.res`, `kdoom.res`
   would become a prerequisite, make would try to run the `windres` recipe to build it,
   and the build would stop if that command is not found. It would also put
   `kdoom.res` on the `gcc` command line.
4. The recipe `(if exist kdoom.exe del /Q kdoom.exe) & ...` is `cmd.exe` syntax. A Unix
   shell would not understand `if exist` and `del /Q`, so the command would fail with a
   syntax error. Setting `SHELL` keeps the recipe working from every terminal.
5. `D:/libs/raylib`: environment variables are make variables, and `?=` sets `RAYLIB`
   only if it has no value yet. With `:=`, the Makefile's value would replace the
   environment's.
6. One solution, added after the executable rule (a tab before `$(CC)`):

   ```make
   # Debug build
   debug: score_debug.exe

   # Debug executable rule
   score_debug.exe: $(SRC) $(HEADERS)
   	$(CC) -std=c11 -O0 -g -Wall -Wextra -Wpedantic $(SRC) -o score_debug.exe
   ```

   `debug` is an action name, so add it to `.PHONY` (`.PHONY: all clean run debug`).
   `score_debug.exe` is a real file, so it stays out of `.PHONY` and is rebuilt only
   when a source changes.
7. `-O` is `--output-format`: write a COFF object file. COFF is the object format GCC's
   linker uses on Windows, so the linker can read it like the object files compiled from
   the `.c` files and copy its `.rsrc` section (the icon) into `kdoom.exe`.
8. Plain `make` builds the first target in the file, and the intended default is to
   build the game.

> **Next:** [Preamble 16 - What Is raylib?](preamble-16-what-is-raylib.md)
