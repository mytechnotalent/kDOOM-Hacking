# Chapter 1 - The Project Skeleton

> **Before you start:** [Preamble 23 - The Code Style](preamble-23-the-code-style.md)
>
> **Goal:** set up the kDOOM folder, the build recipe, the settings file and the
> Windows icon, so that one word, `make`, turns the source code into `kdoom.exe`.
>
> **Files:** `Makefile` lines 1-73, `.gitignore` lines 1-8, `kdoom.cfg` lines 1-67,
> `res/kdoom.rc` lines 1-17 (plus the binary files `res/icon.png` and `res/kdoom.ico`,
> described but not listed)

## What you'll build

Before you write a single line of game code you need a place to put it and a way to
build it. This chapter builds that place. At the end you will have:

- a project folder with five sub-folders: `src/`, `wad/`, `res/`, `vendor/` and
  `CHAPTERS/`;
- a `Makefile`, the recipe that tells the `make` program how to compile every `.c`
  file in `src/` into one program, `kdoom.exe` on Windows or `kdoom` on Linux and
  macOS;
- a `.gitignore`, the list of files the Git version-control program must not track;
- a `kdoom.cfg`, a small text file of startup settings (window size and skill level)
  that the finished game reads when it starts;
- a `res/kdoom.rc`, a Windows "resource script" that puts the kDOOM icon inside
  `kdoom.exe`, so the window, the taskbar and Windows Explorer all show it.

These four text files are 118 lines in total. Every one of those lines is listed and
explained below. The two icon files are pictures, not text, so they are described
byte by byte instead of listed.

You cannot build the game yet at the end of this chapter, because `src/` is still
empty in your copy. That is fine: the `Makefile` picks up every `.c` file that
appears in `src/`, so each later chapter only has to add files to that folder. The
`Try it` section shows what `make` does with the finished source, so you know what
you are aiming for.

## New idea: a project is a folder plus a recipe

A C program of any size is not one file. kDOOM has 25 source files in `src/` (13 `.c`
files and 12 `.h` files), one prebuilt library (raylib), one data file (the Doom
shareware WAD) and an icon. To turn them into a program you must run the compiler
with the right list of files, the right options, the right place to find raylib and
the right libraries to link. Typing that by hand every time is slow and error-prone.
The real command for kDOOM, printed by `make` later in this chapter, is over 400
characters long.

A **build tool** solves this. You write the command once, in a file, and the tool
runs it for you. kDOOM uses **GNU Make** (Preamble 15). Its recipe file is called
`Makefile` and sits at the top of the project folder. `make` reads it, works out
which files need rebuilding by comparing modification times, and runs only the
commands that are needed.

Three words appear again and again in this chapter:

- **Target**: something `make` can build or do, named on the left of a colon in a
  rule, for example `kdoom.exe` or `clean`.
- **Prerequisite** (also called a dependency): a file a target is made from, listed
  on the right of the colon. If any prerequisite is newer than the target, the
  target is rebuilt.
- **Recipe**: the shell command (or commands) on the following lines, each starting
  with a TAB character, that build the target.

## The folder layout

This is the kDOOM project folder after a full build. Lines starting with `#` here are
notes, not part of the names.

```text
kDOOM/
  Makefile          # the build recipe (this chapter)
  .gitignore        # files Git must not track (this chapter)
  kdoom.cfg         # startup settings (this chapter)
  README.md         # the project's front page
  TUTORIAL.md       # making your own levels with a map editor and OTEX
  kdoom.exe         # the program, made by `make` (not in Git)
  kdoom.res         # the compiled icon resource, made by `make` (not in Git)
  src/              # the 25 C source files: 13 .c and 12 .h
  wad/
    doom1.wad       # the shareware Doom data, 4,196,020 bytes
  res/
    icon.png        # the icon as a 256x256 picture
    kdoom.ico       # the icon in 7 sizes, in Windows .ico format
    kdoom.rc        # the resource script that embeds kdoom.ico (this chapter)
  vendor/
    raylib-5.5_win64_mingw-w64/
      include/      # raylib.h, raymath.h, rlgl.h
      lib/          # libraylib.a, libraylibdll.a, raylib.dll
  CHAPTERS/         # this book
```

### src/ - the source code

Every file the compiler reads lives here: one `.h` header and one `.c` file per
module (`wad`, `gfx`, `map`, `info`, `mobj`, `player`, `spec`, `sound`, `render`,
`automap`, `hud`, `game`), plus `main.c`, which has no header because nothing else
calls into it. Keeping all sources in one flat folder is what lets the `Makefile`
find them with a single wildcard, `src/*.c`. You write these files in Chapters 2 to
34.

### wad/ - the game data

A **WAD** ("Where's All the Data?") is the single file that holds all of Doom's
pictures, sounds and levels. `wad/doom1.wad` is the shareware IWAD (the "internal
WAD" that holds a complete game's data). Its size on disk is 4,196,020 bytes. The
README states it is the official shareware v1.9 file and is freely
redistributable, and that commercial IWADs you own go next to it as `wad/doom.wad`
or `wad/doom2.wad` [kDOOM README.md:24-30]. Chapter 3 opens this file and reads its
header.

### res/ - resources

"Resources" here means files that are not code but are built into the program: the
icon. Three files: `icon.png`, `kdoom.ico` and `kdoom.rc`. They are described in the
next section.

### vendor/ - other people's code

"Vendoring" means keeping a copy of a library inside your project instead of
installing it system-wide. `vendor/raylib-5.5_win64_mingw-w64/` is the unpacked
prebuilt raylib 5.5 release for MinGW-w64 on 64-bit Windows (see
[`sources.md`](sources.md)). It holds:

- `include/` with `raylib.h`, `raymath.h` and `rlgl.h`. Only `raylib.h` is used by
  kDOOM. The compiler finds it through the `-I` option set in the `Makefile`.
- `lib/` with `libraylib.a` (the static library: raylib's compiled code, copied into
  your program when it links), `libraylibdll.a` (an import library for the DLL) and
  `raylib.dll` (raylib as a separate dynamic library). The `Makefile` links with
  `-lraylib`, which names `libraylib.a`, so raylib ends up inside `kdoom.exe`. You can
  check this on the finished program: `objdump -p kdoom.exe` lists the DLLs the
  program needs, and `raylib.dll` is not among them. The list it printed for this
  book's build was `GDI32.dll`, `KERNEL32.dll`, `SHELL32.dll`, `USER32.dll`,
  `WINMM.dll` and the `api-ms-win-crt-*` C runtime DLLs.
- `CHANGELOG`, `LICENSE` and `README.md` from the raylib release.

`vendor/` is about 5.8 MB and is listed in `.gitignore`, so each person downloads it
once (Preamble 0) instead of storing it in Git.

### CHAPTERS/ - this book

The book you are reading: one Markdown file per preamble, chapter and appendix,
plus `examples/` with stand-alone programs. The game never reads it.

## How source files become kdoom.exe

The C standard describes the job in eight "translation phases" [C11 5.1.1.2]. In
practice GCC does three things in one command:

1. **Preprocess** each `.c` file: paste in the `#include`d headers and expand
   macros such as `M_PI`.
2. **Compile** each preprocessed file into machine code (an "object").
3. **Link** all the objects together with the libraries named by `-l` options into
   one executable file. This is the last translation phase, where references to
   functions in other files and libraries are resolved [C11 5.1.1.2].

kDOOM's `Makefile` does all three in one `gcc` command that lists every `.c` file.
It does not keep separate `.o` object files. That makes the recipe short and simple.
The cost is that changing one file recompiles all 13; on the machine used for this
book a full build took about 3 seconds, so the simplicity wins.

## The icon: icon.png, kdoom.ico and GLFW_ICON

### res/icon.png

`res/icon.png` is 1,922 bytes. Its first 32 bytes, shown by `xxd -l 32 res/icon.png`,
are:

```text
00000000: 8950 4e47 0d0a 1a0a 0000 000d 4948 4452  .PNG........IHDR
00000010: 0000 0100 0000 0100 0806 0000 005c 72a8  .............\r.
```

Read them like this:

- `89 50 4E 47 0D 0A 1A 0A` is the fixed 8-byte PNG signature. `50 4E 47` is the
  ASCII text `PNG`.
- `00 00 00 0D` is the length of the first chunk: 13 bytes. PNG stores numbers
  big-endian (most significant byte first), the opposite of the WAD files you meet
  in Chapter 3.
- `49 48 44 52` is the chunk name `IHDR`, the image header.
- `00 00 01 00` is the width: 0x100 = 256 pixels.
- `00 00 01 00` is the height: 256 pixels.
- `08` is the bit depth (8 bits per channel) and `06` is the colour type 6, which
  means RGBA: red, green, blue and alpha (transparency) for each pixel.

So `icon.png` is a 256x256 picture with transparency. The game code never loads it.
It is the master picture the `.ico` was made from: the 256x256 image stored inside
`kdoom.ico` is byte-for-byte the same 1,922 bytes (a `cmp` of the two gives no
difference).

### res/kdoom.ico

`res/kdoom.ico` is 18,656 bytes. A Windows `.ico` file starts with a 6-byte header,
`00 00 01 00 07 00`, read as three little-endian 16-bit numbers:

- `00 00` = 0, reserved;
- `01 00` = 1, the type: 1 means icon (2 would mean cursor);
- `07 00` = 7, the number of images in the file.

Then come seven 16-byte directory entries, one per image. Decoding them gives:

| Image | Width x height | Bits per pixel | Bytes | Starts at byte |
|-------|----------------|----------------|-------|----------------|
| 1 | 16 x 16 | 32 | 773 | 118 |
| 2 | 24 x 24 | 32 | 1,384 | 891 |
| 3 | 32 x 32 | 32 | 1,806 | 2,275 |
| 4 | 48 x 48 | 32 | 3,281 | 4,081 |
| 5 | 64 x 64 | 32 | 3,570 | 7,362 |
| 6 | 128 x 128 | 32 | 5,802 | 10,932 |
| 7 | 256 x 256 | 32 | 1,922 | 16,734 |

The width byte of the last entry is actually 0, because one byte cannot hold 256;
in the `.ico` format a 0 there means 256. The first image starts at byte
6 + 7 x 16 = 118, right after the header and the directory. Each image's data begins
with the PNG signature bytes `89 50 4E 47`, so every size is stored as a small PNG.
Windows picks the size that fits: 16x16 in a title bar, 32x32 or 48x48 in Explorer,
256x256 for large icon views.

### res/kdoom.rc and the name GLFW_ICON

A program on Windows carries "resources" (icons, version information and so on)
inside the `.exe` file. You describe them in a **resource script** (`.rc` file) and
compile it with `windres`, the resource compiler that ships with MinGW. kDOOM's
script has one real line, `GLFW_ICON ICON "res/kdoom.ico"`, which says: add an icon
resource whose name is `GLFW_ICON`, read from the file `res/kdoom.ico`.

Why that name? raylib does not open windows itself on the desktop. It uses the
**GLFW** library, which is compiled into raylib: on Windows, `rglfw.c` includes the
GLFW Windows window code directly [rglfw.c:80-85]:

```c
#if defined(_WIN32) || defined(__CYGWIN__)
    #include "external/glfw/src/win32_init.c"
    #include "external/glfw/src/win32_module.c"
    #include "external/glfw/src/win32_monitor.c"
    #include "external/glfw/src/win32_window.c"
```

When GLFW creates its first window it registers a Windows "window class", and while
doing so it looks inside the running program for an icon resource named exactly
`GLFW_ICON` [external/glfw/src/win32_window.c:1297-1307]:

```c
        // Load user-provided icon if available
        wc.hIcon = LoadImageW(GetModuleHandleW(NULL),
                              L"GLFW_ICON", IMAGE_ICON,
                              0, 0, LR_DEFAULTSIZE | LR_SHARED);
        if (!wc.hIcon)
        {
            // No user-provided icon found, load default icon
            wc.hIcon = LoadImageW(NULL,
                                  IDI_APPLICATION, IMAGE_ICON,
                                  0, 0, LR_DEFAULTSIZE | LR_SHARED);
        }
```

`GetModuleHandleW(NULL)` means "the program that is running", that is `kdoom.exe`.
If the icon is found, every window of that class uses it, so the kDOOM window and its
taskbar button show the kDOOM icon. If it is missing, GLFW falls back to
`IDI_APPLICATION`, the plain default Windows program icon. GLFW's own documentation
says the same thing [external/glfw/include/GLFW/glfw3.h:3164-3167]:

```c
 *  @remark @win32 If the executable has an icon resource named `GLFW_ICON,` it
 *  will be set as the initial icon for the window.  If no such icon is present,
 *  the `IDI_APPLICATION` icon will be used instead.  To set a different icon,
 *  see @ref glfwSetWindowIcon.
```

raylib uses the same trick for its own examples: the first line of raylib's
`raylib.rc` is `GLFW_ICON ICON "raylib.ico"` [raylib.rc:1].

Because the icon comes from the `.exe` itself, kDOOM needs no code at all to set
it: `src/main.c` never calls raylib's `SetWindowIcon`. Windows Explorer, separately,
shows the first icon resource it finds in an `.exe`, and `kdoom.ico` is the only
one, so Explorer shows the same picture.

You can look inside the compiled resource file to see what `windres` made.
`windres -J coff -O rc -i kdoom.res -o k_tmp.rc` turns it back into a script; the
result contains seven `RT_ICON` resources (one per image in the `.ico`) and one
`RT_GROUP_ICON` resource named `"GLFW_ICON"` that ties them together. The name you
wrote in `kdoom.rc` is the name of the group.

On Linux and macOS there is no `.rc` file and no `windres`; the `Makefile` leaves
the resource out there, and the window gets whatever icon the desktop gives it.

## README.md and TUTORIAL.md

Two Markdown documents sit at the top of the project. They are for people, not for
the compiler, and this book does not list them line by line, but you should know
what each is for.

**README.md** is the project's front page (215 lines). Its sections are: a short
description, `Build` (the `make`, `make run` and `make clean` commands), `WADs`
(which IWADs kDOOM looks for and in which order), `Configuration` (the `kdoom.cfg`
settings in a table), `Run` (command-line examples such as `-warp`, `-file`,
`-skill` and `-nomonsters`), `a map editor setup (short version)`,
`What is implemented`, `Not implemented` and `Code layout`, a table with one line per
source file [kDOOM README.md:194-212]. When this book says "kDOOM does X", the README
is the short version of the same claim.

**TUTORIAL.md** is a 784-line guide for making your own levels: downloading Ultimate
Doom Builder (the editor) and the OTEX texture pack, where every file goes, setting up the editor,
building a first level room by room (doors, keys, lifts, switches, teleporters,
liquids, monsters, the exit), testing it in kDOOM and sharing it, plus reference
tables of the linedef actions, sector effects and thing types kDOOM supports. It
also notes that `.gitignore` already ignores every `.wad` except `wad/doom1.wad`
[kDOOM TUTORIAL.md:72-73], which you will see below. Chapter 35 of this book uses
it when you play your own map.

## The code

The `Makefile` is listed in four parts, then the three small files whole.

**Listing 1.1 - `Makefile` lines 1-15**

```make
# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build kDOOM, a minimal Doom-format WAD engine, with GCC and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that plays
# Doom-format WADs, with the game icon from res/ embedded on Windows.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================

```

**Listing 1.2 - `Makefile` lines 16-30**

```make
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

```

**Listing 1.3 - `Makefile` lines 31-51**

```make
# Executable, link flags and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
  # Make the MSYS2/MinGW toolchain discoverable when it is installed but not
  # on the user's PATH (common on Windows). Harmless if the dirs do not exist.
  export PATH := C:/msys64/mingw64/bin;C:/msys64/ucrt64/bin;$(PATH)
  BIN := kdoom.exe
  INCLUDES := -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
  RES := kdoom.res
  RUN := $(BIN)
  CLEAN := (if exist $(BIN) del /Q $(BIN)) & (if exist $(RES) del /Q $(RES))
else
  BIN := kdoom
  INCLUDES := $(shell pkg-config --cflags raylib 2>/dev/null) -pthread
  LDFLAGS := $(shell pkg-config --libs raylib 2>/dev/null || echo -lraylib) -pthread -lm
  RES :=
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif
```

**Listing 1.4 - `Makefile` lines 52-73**

```make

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

**Listing 1.5 - `.gitignore` lines 1-8**

```text
*.wad
!wad/doom1.wad
kdoom
kdoom.exe
vendor/
kdoom.res
CHAPTERS/examples/*/ch[0-9][0-9]
CHAPTERS/examples/*/ch[0-9][0-9].exe
```

**Listing 1.6 - `kdoom.cfg` lines 1-67**

```text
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
# -skill, -vid_scalefactor, -vid_setsize, -fullscreen, -vid_filter,
# -vid_aniso, -gl_lightmode, -vid_dlights, -vid_brightmaps, -vid_bloom,
# -vid_ao and -vid_fxaa on the command line override the values here.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 18, 2026
# =============================================================

# Window size in pixels. The window is resizable and keeps a 4:3 game
# frame (letterboxed on wider displays). F11 toggles borderless fullscreen
# at the native desktop resolution.
width = 1280
height = 960

# Start in borderless fullscreen at the native desktop resolution (1 = yes)
fullscreen = 0

# Render resolution multiplier relative to the displayed 4:3 view in display
# pixels: 1.0 = native display resolution (including HiDPI), 2.0 = 2x
# supersampling, 0.5 = half resolution
vid_scalefactor = 1.0

# Explicit internal render resolution W H (overrides vid_scalefactor).
# 0 0 = automatic. For example, render at 8K on any display:
# vid_setsize = 7680 4320
vid_setsize = 0 0

# Texture filter mode:
# 0 = None (nearest neighbor)
# 1 = Linear (bilinear)
# 2 = Trilinear (bilinear with mipmaps)
# 3 = Anisotropic (trilinear with anisotropic sampling)
vid_filter = 3

# Maximum anisotropic samples (1..16)
vid_aniso = 16

# Sector light mode (same values as GZDoom's gl_lightmode):
# 0 = Standard, 1 = Bright, 2 = Doom, 3 = Dark, 4 = Doom Legacy,
# 5 = Build, 8 = Software, 16 = Vanilla
gl_lightmode = 8

# Dynamic lights from projectiles, explosions and the muzzle flash (1 = yes)
vid_dlights = 1

# Procedural brightmaps on light fixtures, liquids, lava and fire (1 = yes)
vid_brightmaps = 1

# GPU post-processing: bloom strength, ambient occlusion strength, FXAA
vid_bloom = 0.22
vid_ao = 0.40
vid_fxaa = 1

# Skill level: 1 easiest (half damage, double ammo), 2 easy,
# 3 medium, 4 hard, 5 nightmare
skill = 1
```

**Listing 1.7 - `res/kdoom.rc` lines 1-17**

```text
// =============================================================
// FILE: kdoom.rc
//
// DESCRIPTION:
// Windows resources for kDOOM.
//
// BRIEF:
// Embeds the game icon. GLFW (inside raylib) loads the icon named
// GLFW_ICON for the window and taskbar, and Explorer shows the
// first icon in the executable.
//
// AUTHOR: Kevin Thomas
// CREATION DATE: December 16, 2026
// UPDATE DATE: December 16, 2026
// =============================================================

GLFW_ICON ICON "res/kdoom.ico"
```

## Line by line

### Makefile: the banner (lines 1-15)

```make
# =============================================================
```

In a `Makefile`, `#` starts a **comment**: `make` ignores everything from `#` to the
end of the line. A row of `=` signs is just decoration that marks the start of the
banner. Every kDOOM file that is not C (the `Makefile`, `kdoom.cfg`, `res/kdoom.rc`)
opens with this same banner shape; C files open with the MIT license block you meet
in Chapter 2.

```make
# FILE: Makefile
#
```

`FILE:` names the file the banner belongs to. The next line is a bare `#`, an empty
comment used as a blank line inside the banner, so the banner stays one unbroken
block.

```make
# DESCRIPTION:
# Build kDOOM, a minimal Doom-format WAD engine, with GCC and raylib.
#
```

`DESCRIPTION:` is one sentence saying what the file is for: it builds kDOOM, "a
minimal Doom-format WAD engine", using GCC (the compiler) and raylib (the game
library). Then another empty comment line.

```make
# BRIEF:
# Compiles every source file in src/ into one executable that plays
# Doom WADs and maps made in a map editor, with the game
# icon from res/ embedded on Windows.
```

`BRIEF:` adds the detail: "every source file in `src/`" becomes "one executable",
and on Windows the icon from `res/` is "embedded", meaning stored inside the `.exe`
file. You will see each of those promises kept by a line further down.

```make
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================
```

`AUTHOR`, `CREATION DATE` and `UPDATE DATE` record who wrote the file and when it was
created and last changed. The closing row of `=` signs ends the banner.

### Makefile: compiler and flags (lines 16-19)

```make

# Compiler and flags
```

A blank line separates the banner from the first section. Each section of the
`Makefile` starts with a one-line `#` comment saying what it holds; this one holds
the compiler and its options.

```make
CC := gcc
```

`CC := gcc` creates a **variable** named `CC` with the value `gcc`. `:=` is "simple
assignment": the right-hand side is expanded once, right now, and stored. Later,
`$(CC)` is replaced by `gcc`. `CC` is the traditional Make name for "the C
compiler", so someone who wants to try another compiler can change one word.

```make
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES
```

`CFLAGS` ("C flags") holds the options passed to every compile:

- `-std=c11` compiles the code as ISO C11, the language version this book cites
  (N1570). It also turns off GCC's own extensions to C. One visible effect: GCC
  defines the macro `__STRICT_ANSI__` in this mode (running
  `echo | gcc -std=c11 -dM -E -` prints `#define __STRICT_ANSI__ 1`, while
  `-std=gnu11` prints nothing).
- `-O2` asks for optimisation level 2: GCC spends more time compiling to produce a
  faster program.
- `-Wall` and `-Wextra` turn on two large groups of warnings, messages about code
  that is legal but probably wrong.
- `-Wpedantic` adds the warnings the ISO standard requires for code that uses
  non-standard extensions. kDOOM compiles with none of these warnings; the `make`
  output in `Try it` shows no warning lines.
- `-D_USE_MATH_DEFINES` defines the macro `_USE_MATH_DEFINES`, as if every `.c` file
  started with `#define _USE_MATH_DEFINES 1`. The reason is `M_PI`, the constant
  3.14159..., which kDOOM uses, for example to turn degrees into radians in
  `src/game.c` line 72. `M_PI` is not part of standard C: N1570 does not mention it
  anywhere, and section 7.12 lists everything `<math.h>` must define [C11 7.12].
  MinGW's `math.h` (in the WinLibs install, `x86_64-w64-mingw32/include/math.h`,
  line 39) only defines it when this condition is true:

  ```c
  #if !defined(__STRICT_ANSI__) || defined(_POSIX_C_SOURCE) || defined(_POSIX_SOURCE) || defined(_XOPEN_SOURCE) || defined(_GNU_SOURCE) || defined(_BSD_SOURCE) || defined(_USE_MATH_DEFINES)
  ```

  With `-std=c11`, `__STRICT_ANSI__` is defined, so the first test fails; defining
  `_USE_MATH_DEFINES` makes the last test pass, and `#define M_PI 3.14159265358979323846`
  on line 45 of that header becomes visible. The name begins with an underscore and a
  capital letter, which the standard reserves for the implementation [C11 7.1.3];
  that is exactly why a compiler's headers can use it as a switch without clashing
  with your own names.

### Makefile: where raylib lives (lines 20-22)

```make

# raylib location (Windows uses the MinGW release in vendor/)
```

Blank line, then the section comment: on Windows, raylib is taken from the copy in
`vendor/`.

```make
RAYLIB ?= vendor/raylib-5.5_win64_mingw-w64
```

`RAYLIB ?= vendor/raylib-5.5_win64_mingw-w64` sets `RAYLIB` only if it has no value
yet. `?=` is "conditional assignment". A variable already has a value if you gave it
on the command line (`make RAYLIB=C:/raylib`) or if an environment variable of that
name exists. So the default is the vendored copy, and anyone can point the build
elsewhere without editing the file. The path is relative: it is looked up from the
folder `make` runs in, the project root.

### Makefile: the source list (lines 23-26)

```make

# Sources and header dependencies
```

Blank line and section comment: which files are sources, and which are headers the
build depends on.

```make
SRC := $(wildcard src/*.c)
```

`$(wildcard src/*.c)` is a Make function. It returns the names of all existing files
that match the pattern `src/*.c`, separated by spaces. With the finished source the
value is `src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c
src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c`
(this is what `make -n` printed; see `Try it`). This is why you never edit the
`Makefile` when you add a `.c` file in a later chapter: the wildcard finds it.

```make
HEADERS := $(wildcard src/*.h)
```

The same for headers. `HEADERS` is not passed to the compiler (a `.c` file pulls in
its headers itself with `#include`). It is used only as a list of prerequisites, so
that changing any `.h` file makes `make` rebuild the program.

### Makefile: what `make run` plays (lines 27-30)

```make

# Default WAD and map for the run target
```

Blank line and section comment for the `run` target's defaults.

```make
IWAD ?= wad/doom1.wad
MAP ?= 1 1
```

`IWAD ?= wad/doom1.wad` is the WAD `make run` loads, and `MAP ?= 1 1` is the map:
episode 1, map 1, that is E1M1. Both use `?=`, so `make run MAP="1 3"` plays E1M3
instead. A Make variable's value may contain spaces; `1 1` is two words that end up
as two separate command-line arguments after `-warp`.

### Makefile: the platform block (lines 31-49)

```make

# Executable, link flags and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
```

Blank line, then a two-line comment. The second line explains the most unusual
choice in the file: on Windows, recipes run in `cmd.exe`, so `make` behaves the same
whether you start it from PowerShell, the classic Command Prompt or Git Bash.

```make
ifeq ($(OS),Windows_NT)
```

`ifeq (A,B)` is a Make **conditional**: the lines up to `else` are used only if `A`
and `B` are the same text. `$(OS)` is the value of the environment variable `OS`.
Windows sets it to `Windows_NT` on every modern version; Linux and macOS do not set
it at all, so `$(OS)` is empty there and the test fails. This one test is how the
`Makefile` knows which system it is on.

```make
  SHELL := cmd.exe
```

`SHELL` is a special Make variable: the program used to run each recipe line.
Setting it to `cmd.exe` makes every recipe a Windows command. That matters for the
`clean` recipe below, which uses the `cmd.exe` commands `if exist` and `del`. The
line is indented by two spaces only for readability; inside a conditional, Make
ignores that indentation. (Recipe lines are different: they must start with a TAB.)

```make
  BIN := kdoom.exe
```

`BIN` is the name of the program to build. Windows programs end in `.exe`.

```make
  INCLUDES := -I$(RAYLIB)/include
```

`INCLUDES` holds the header search options. `-I` followed by a folder tells GCC to
look there for `#include <...>` files; `$(RAYLIB)/include` expands to
`vendor/raylib-5.5_win64_mingw-w64/include`, where `raylib.h` is. Without it,
`#include "raylib.h"` in `src/main.c` would fail with "No such file or directory".

```make
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

`LDFLAGS` holds the linker options:

- `-L$(RAYLIB)/lib` adds the folder holding `libraylib.a` to the library search
  path.
- `-lraylib` links the library `libraylib.a` (the linker adds the `lib` prefix and
  the `.a` suffix itself).
- `-lopengl32 -lgdi32 -lwinmm` are three Windows system libraries raylib's code
  needs. raylib's own `Makefile` links the same three when it builds a Windows DLL
  with GCC [raylib src/Makefile:558]: `LDLIBS = -static-libgcc -lopengl32 -lgdi32 -lwinmm`. You
  can see why in raylib's source: `winmm` provides `timeBeginPeriod`, which raylib
  calls to ask Windows for a 1 millisecond timer [rcore.c:164] [rcore.c:3520]; GLFW's
  OpenGL setup calls `ChoosePixelFormat`, `SetPixelFormat` and `SwapBuffers`
  [external/glfw/src/wgl_context.c:452] [external/glfw/src/wgl_context.c:344], which
  are GDI functions; and GLFW loads `opengl32.dll` itself while the program runs
  [external/glfw/src/wgl_context.c:415]. That last fact is why `opengl32.dll` did not
  appear in the `objdump -p` list above while `GDI32.dll` and `WINMM.dll` did.

The order matters for static libraries: the linker reads left to right, so
`-lraylib` must come after the source files that use raylib, and the system
libraries after raylib, which uses them. Line 59 keeps that order.

```make
  RES := kdoom.res
```

`RES` is the compiled icon resource, `kdoom.res`. It is used twice below: as a
prerequisite of the program, and as one more input file to the link.

```make
  RUN := $(BIN)
```

`RUN` is how to start the program in a recipe. `cmd.exe` finds `kdoom.exe` in the
current folder by its bare name, and `$(BIN)` expands to `kdoom.exe`.

```make
  CLEAN := (if exist $(BIN) del /Q $(BIN)) & (if exist $(RES) del /Q $(RES))
```

`CLEAN` is the command that deletes what the build made. In `cmd.exe`,
`if exist F del /Q F` deletes `F` only if it exists, so `make clean` does not print
an error when there is nothing to delete; `/Q` means quiet (no "Are you sure?").
`&` separates two commands on one line, and the round brackets `( ... )` group a
command. The brackets are needed because of one detail of `cmd.exe`: an `if` takes
everything after its condition, including `& ...`, as its command. Testing it
without brackets shows this:

```text
> cmd /c "if exist nonexist_zz echo one & echo two"
                                   (prints nothing)
> cmd /c "if exist C:\Windows echo one & echo two"
one
two
```

Without brackets, a missing `kdoom.exe` would make `cmd.exe` skip the second `if`
too, and a leftover `kdoom.res` would stay. With brackets, the first `if` ends at
its `)`, so the `&` belongs to the whole line and the second test always runs:

```text
> cmd /c "(if exist nonexist_zz echo one) & (echo two)"
two
```

So `make clean` deletes `kdoom.exe` if it exists and, independently, `kdoom.res` if
it exists. The brackets around the second `if` are not strictly needed, since
nothing follows it, but they make the two halves look the same.

```make
else
```

`else` starts the part used when the `ifeq` test failed: every system that is not
Windows.

```make
  BIN := kdoom
  INCLUDES :=
```

On Linux and macOS programs have no extension, so `BIN` is `kdoom`. `INCLUDES :=`
with nothing after it sets an empty value: there `raylib.h` is expected in a system
folder the compiler already searches (`/usr/include` or `/usr/local/include` after
installing raylib).

```make
  LDFLAGS := $(shell pkg-config --libs raylib 2>/dev/null || echo -lraylib) -pthread -lm
```

Link with the installed raylib and with `-lm`, the maths library. On Linux the
functions of `<math.h>` (such as `sinf` and `atan2f`) are in a separate library that
must be named; on Windows they are in the C runtime that is linked automatically.

```make
  RES :=
  RUN := ./$(BIN)
```

No resource file outside Windows, so `RES` is empty. `RUN := ./$(BIN)` starts the
program as `./kdoom`: Unix shells do not look in the current folder for programs, so
the `./` ("this folder") is required.

```make
  CLEAN := rm -f $(BIN)
```

`rm -f` removes the file; `-f` ("force") means no error if it does not exist.

```make
endif
```

`endif` closes the conditional opened on line 34. Every `ifeq` needs one.

### Makefile: the targets (lines 50-71)

```make

# Phony targets
.PHONY: all clean run
```

`.PHONY` is a special target. Its prerequisites, `all`, `clean` and `run`, are
declared "phony": names of actions, not of files. Without this, a file that happened
to be called `clean` in the project folder would make `make clean` say "is up to
date" and do nothing.

```make

# Default target
all: $(BIN)
```

`all: $(BIN)` is a rule with no recipe. It says that `all` needs `kdoom.exe` (or
`kdoom`). The first rule in a `Makefile` is the **default target**, the one `make`
builds when you type just `make`. So `make` and `make all` both build the program.

```make

# Executable rule
$(BIN): $(SRC) $(HEADERS) $(RES)
```

The main rule. The target is the program, `$(BIN)`. The prerequisites are every
`.c` file, every `.h` file and, on Windows, `kdoom.res`. If the program does not
exist yet, or any of these files is newer than it, `make` runs the recipe. That is
the whole dependency tracking of kDOOM: coarse, but never wrong, because every
source and header is listed.

```make
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) $(RES) -o $(BIN) $(LDFLAGS)
```

The recipe line starts with a TAB character (shown by `cat -A` as `^I`). Make
requires the TAB; spaces give the error "missing separator". After variable
expansion on Windows the line becomes the single command shown in `Try it`:
`gcc`, then `CFLAGS`, then `-I...`, then all 13 `.c` files, then `kdoom.res`, then
`-o kdoom.exe` (the output file name), then the link options. GCC accepts the
`kdoom.res` file directly because `windres` wrote it as a COFF object file
(`objdump -f kdoom.res` reports `file format pe-x86-64`), the same kind of file the
compiler makes from a `.c` file, so the linker simply adds it. On Linux, `$(RES)` is
empty and the line has nothing in that place.

```make

# Icon resource rule (Windows)
kdoom.res: res/kdoom.rc res/kdoom.ico
```

Blank line, comment, then the resource rule. The target `kdoom.res` is rebuilt when
the script `res/kdoom.rc` or the icon `res/kdoom.ico` changes. On Linux this rule
exists but is never used, because nothing there asks for `kdoom.res`.

```make
	windres res/kdoom.rc -O coff -o kdoom.res
```

`windres` compiles the resource script. `res/kdoom.rc` is the input file. `-O coff`
sets the output format (`windres --help` lists `-O --output-format=<format>`) to a
COFF object, the format the linker accepts in line 59. `-o kdoom.res` names the
output file. The `.ico` file is not on this command line; `windres` reads it because
the script names it.

```make

# Run target
run: $(BIN)
	$(RUN) -iwad $(IWAD) -warp $(MAP)
```

`run` depends on the program, so `make run` first rebuilds it if needed, then starts
it. With the defaults the recipe expands to `kdoom.exe -iwad wad/doom1.wad -warp 1 1`
(`make -n run` prints exactly that). `-iwad` and `-warp` are kDOOM's own
command-line options, read by `src/main.c` in Chapter 34.

```make

# Clean target
clean:
	$(CLEAN)
```

`clean` has no prerequisites; its recipe is the platform's `CLEAN` command from line
41 or 48. The file ends with a newline after the last line, as every kDOOM text file
does.

### .gitignore (lines 1-8)

**Git** is a version-control program: it records the history of the files in a
project. `.gitignore` lists patterns of files Git should not track. Each line is one
pattern. The name starts with a dot, which on Linux and macOS makes it a hidden file.

```text
*.wad
```

`*` matches any run of characters, so `*.wad` ignores every file ending in `.wad`, in
any folder. WADs are large (the OTEX texture pack is about 72 MB) and commercial
IWADs may not be shared, so by default none is tracked.

```text
!wad/doom1.wad
```

A pattern starting with `!` re-includes files an earlier pattern excluded. This one
line brings back `wad/doom1.wad`, the freely redistributable shareware WAD, so a
fresh copy of the project can run straight away. Order matters: the `!` line must
come after `*.wad`.

```text
kdoom
kdoom.exe
```

The built program, under both of its names: `kdoom` on Linux and macOS, `kdoom.exe` on
Windows. Built files are never tracked, because anyone can remake them with `make`.

```text
vendor/
```

A trailing `/` means "a folder with this name". The whole `vendor/` folder, the
downloaded raylib, is left out.

```text
kdoom.res
```

The compiled icon resource, another file `make` creates.

```text
CHAPTERS/examples/*/ch[0-9][0-9]
CHAPTERS/examples/*/ch[0-9][0-9].exe
```

The example programs of this book, once built. Each example folder, such as
`CHAPTERS/examples/ch03/`, has a `Makefile` that builds a program named after the
folder: `ch03` on Linux and macOS, `ch03.exe` on Windows. These two lines keep those
built programs out of Git while the `Makefile` and `main.c` next to them stay
tracked.

The pattern is a **glob**, a name with wildcards:

- `*` matches one folder name, any name, but never crosses a `/`. So
  `CHAPTERS/examples/*/` means "any folder directly inside `CHAPTERS/examples/`".
- `[0-9]` matches exactly one character from `0` to `9`, that is one digit. So
  `ch[0-9][0-9]` matches `ch03` or `ch09` but not `ch3` (one digit) or `chap`.
- `.exe` on the second line is matched literally.
- Because the pattern contains a `/` before its end, Git matches it from the folder
  the `.gitignore` is in (the project root), not in every folder.

Testing the patterns with `git check-ignore` in a scratch repository with this
`.gitignore` gave:

```text
CHAPTERS/examples/ch03/ch03.exe       ignored
CHAPTERS/examples/ch03/ch03           ignored
CHAPTERS/examples/ch03/main.c         tracked
CHAPTERS/examples/ch03/ch3.exe        tracked   (only one digit)
CHAPTERS/examples/ch03/sub/ch03.exe   tracked   (* is one folder, not two)
CHAPTERS/ch03.exe                     tracked   (no folder for * to match)
```

### kdoom.cfg (lines 1-67)

`kdoom.cfg` is not read by `make` or by the compiler. The finished game reads it when
it starts. Its format is the simplest one possible, and the game's reader treats
anything it does not understand as a comment.

```text
# =============================================================
# FILE: kdoom.cfg
```

The same banner as the `Makefile`. Here `#` is a comment because the game's reader
ignores every line that is not a `key = value` setting, as shown below.

```text
#
# DESCRIPTION:
# Startup settings for kDOOM, a minimal Doom-format WAD engine.
```

`DESCRIPTION:` says what the file is: startup settings.

```text
#
# BRIEF:
# Read once when the game starts, from the folder kDOOM is run in
# or else the folder kdoom.exe is in. Each setting is one "key = value" line; lines starting with #
# are comments. A missing file or setting keeps the default, and
# -skill, -vid_scalefactor, -vid_setsize, -fullscreen, -vid_filter,
# -vid_aniso, -gl_lightmode, -vid_dlights, -vid_brightmaps, -vid_bloom,
```

`BRIEF:` is the user manual of the file in five lines: it is read once, at start-up;
it is looked for first in the folder you start kDOOM from, then in the folder
`kdoom.exe` is in; one setting per `key = value` line; `#` lines are comments; a
missing file or setting keeps the default; and `-skill` on the command line wins
over the `skill` set here. (One line is longer than the others; the text wraps where
the author edited it.)

```text
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 16, 2026
# UPDATE DATE: December 16, 2026
# =============================================================
```

Author, dates and the closing rule of the banner.

```text
width = 1280
```

A blank line (ignored), then a comment describing the next two settings: the window
size in pixels. It cannot be resized while the game runs, and a 4:3 size (width
divided by height equals 4/3) "fills it", meaning the 320x200 game picture, which
the game shows with a 4:3 shape, covers the whole window with no black bars.

```text
width = 1280
height = 960
```

The window is 1280 pixels wide and 960 high. Check the shape: 1280 / 960 = 1.333...
= 4/3, the shape the README promises fills the window [kDOOM README.md:59-60].
These are the same values
the game uses when the file is missing (`win_w = 1280` and `win_h = 960`
[kDOOM src/main.c:59] [kDOOM src/main.c:61]).

```text

# Skill level: 1 easiest (half damage, double ammo), 2 easy,
# 3 medium, 4 hard, 5 nightmare
```

A blank line, then a two-line comment listing the five skill levels. Level 1 halves
the damage the player takes and doubles ammo pickups; levels 2 to 5 run from easy to
nightmare.

```text
skill = 1
```

The default skill is 1, again the same as the built-in default
(`cfg_skill = 1` [kDOOM src/main.c:63]).

How the game reads this file, in short (Chapter 34 explains every line): the table
`cfg_keys` pairs the names `width`, `height` and `skill` with the variables they set
[kDOOM src/main.c:94-97]. `open_config` tries `kdoom.cfg` in the current folder,
then the same name in the folder returned by raylib's `GetApplicationDirectory`
[kDOOM src/main.c:300-305]; that raylib function is declared at [raylib.h:1135] and
implemented at [rcore.c:2130]. `load_config` reads the file line by line with
`fgets` and hands each line to `config_line` [kDOOM src/main.c:310-318], which
accepts a line only if `sscanf(line, " %31[a-z0-9_] = %lf", key, &v)` reads a
lower-case name and a number [kDOOM src/main.c:288]. A comment line starts with
`#`, which is not a lower-case letter, so `sscanf` reads nothing and the line is
skipped. That is the whole reason `#` works as a comment.

### res/kdoom.rc (lines 1-17)

```text
// =============================================================
```

This file uses `//` for comments, not `#`. `windres` runs a `.rc` file through the C
preprocessor before it reads it (`windres --help` lists `--preprocessor=<program>`
and the `-I`, `-D` and `-U` preprocessor options), and the C preprocessor removes
`//` comments, so the banner is written in C comment style.

```text
// FILE: kdoom.rc
//
// DESCRIPTION:
// Windows resources for kDOOM.
//
```

File name and a one-line description: the Windows resources of kDOOM.

```text
// BRIEF:
// Embeds the game icon. GLFW (inside raylib) loads the icon named
// GLFW_ICON for the window and taskbar, and Explorer shows the
// first icon in the executable.
```

`BRIEF:` summarises the previous section: the file embeds the icon; GLFW, which is
inside raylib, loads the icon named `GLFW_ICON` for the window and the taskbar; and
Explorer shows the first icon in the `.exe`.

```text
//
// AUTHOR: Kevin Thomas
// CREATION DATE: December 16, 2026
// UPDATE DATE: December 16, 2026
// =============================================================
```

Author, dates, end of the banner.

```text

GLFW_ICON ICON "res/kdoom.ico"
```

A blank line, then the one statement of the file. Its three parts:

- `GLFW_ICON` is the resource **name**. It must be spelled exactly like this, because
  GLFW looks it up by this text [external/glfw/src/win32_window.c:1298-1299].
- `ICON` is the resource **type**: an icon group read from a `.ico` file.
- `"res/kdoom.ico"` is the file to read. The path is relative to the folder
  `windres` runs in. `make` runs it from the project root (line 63), so the path
  starts at `res/`.

## Try it

You need the finished source in `src/` for the full build; with an empty `src/`,
`make` would try to link a program with no `main` and fail. Use the copy of kDOOM
that came with this book, or come back here after Chapter 34.

1. Open a terminal in the project folder (Preamble 3) and look at the layout:

   ```sh
   ls
   ```

   You should see `CHAPTERS`, `Makefile`, `README.md`, `TUTORIAL.md`, `kdoom.cfg`,
   `res`, `src`, `vendor` and `wad`.

2. Ask `make` what it would do, without doing it (`-n` means "dry run"; `-B` means
   "pretend everything is out of date"):

   ```sh
   make -B -n
   ```

   Expected output on Windows (two long lines):

   ```text
   windres res/kdoom.rc -O coff -o kdoom.res
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c kdoom.res -o kdoom.exe -Lvendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
   ```

   `make` builds `kdoom.res` first, because the program's rule lists it as a
   prerequisite.

3. See the Linux branch without leaving Windows by overriding `OS` on the command
   line:

   ```sh
   make -n OS=Linux
   ```

   ```text
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES  src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c  -o kdoom -lraylib -lm
   ```

   The two double spaces are where the empty `INCLUDES` and `RES` were.

4. Clean, then build for real:

   ```sh
   make clean
   make
   ```

   `make clean` prints the command it runs:

   ```text
   if exist kdoom.exe del /Q kdoom.exe & if exist kdoom.res del /Q kdoom.res
   ```

   `make` prints the same two commands as step 2 and nothing else: no warnings. On
   the machine used for this book (GCC 16.1.0, GNU Make 4.4.1) it took about 3
   seconds and produced `kdoom.exe` of 1,695,232 bytes and `kdoom.res` of 19,306
   bytes.

5. Run `make` again at once:

   ```text
   make: Nothing to be done for 'all'.
   ```

   Nothing is newer than `kdoom.exe`, so there is nothing to do.

6. Play:

   ```sh
   make run
   ```

   The recipe it runs is `kdoom.exe -iwad wad/doom1.wad -warp 1 1`. A window with the
   kDOOM icon opens on E1M1. Press Escape or close the window to quit. Try
   `make run MAP="1 3"` for E1M3.

7. Change the window size: edit `kdoom.cfg`, set `width = 1024` and `height = 768`,
   save, and run `kdoom.exe` again. No rebuild is needed; the file is read at start.
   Put the values back afterwards.

## How it fits

- `make` reads the `Makefile`, which feeds every file you write in later chapters to
  GCC. Adding `src/wad.c` in Chapter 3 needs no change here.
- `vendor/` supplies `raylib.h` to `src/main.c`, `src/render.c`, `src/sound.c` and
  the other files that include it, and `libraylib.a` to the link.
- `kdoom.res`, built from `res/kdoom.rc` and `res/kdoom.ico`, ends up inside
  `kdoom.exe`, where GLFW finds `GLFW_ICON` when `InitWindow` in `src/main.c`
  (Chapter 34) opens the window.
- `kdoom.cfg` is read by `load_config` in `src/main.c` (Chapter 34) before the
  window opens, and sets the window size and default skill.
- `wad/doom1.wad` is the file `make run` passes with `-iwad`, which `src/wad.c`
  (Chapters 2 and 3) opens.

## Checkpoint

You can now:

- name each folder of kDOOM and say what goes in it;
- read a rule of the `Makefile`: target, prerequisites, TAB-indented recipe;
- explain `:=`, `?=`, `$(wildcard ...)`, `ifeq`/`else`/`endif` and `.PHONY`;
- explain why `-D_USE_MATH_DEFINES` is needed together with `-std=c11`;
- say what each of `-lraylib -lopengl32 -lgdi32 -lwinmm` is for;
- decode the header of a PNG and of an `.ico` file;
- explain how naming an icon `GLFW_ICON` gives the window its icon with no code;
- write a `kdoom.cfg` setting and predict whether the game will accept it;
- build, rebuild, clean and run kDOOM with `make`.

## Exercises

1. Without running it, write the command `make run IWAD=wad/doom2.wad MAP=7` would run
   on Windows. Then check with `make -n run IWAD=wad/doom2.wad MAP=7`.
2. Remove `-D_USE_MATH_DEFINES` from a copy of the compile command from `Try it` step
   2 (do not edit the `Makefile`) and run it. Which error do you get, and in which
   files? Why does `-std=gnu11` instead of `-std=c11` also make it compile?
3. You add a new file `src/fx.c`. Which lines of the `Makefile` must you change so it
   is compiled and linked?
4. The icon directory entry for image 4 in `kdoom.ico` is the 16 bytes
   `30 30 00 00 00 00 20 00 D1 0C 00 00 F1 0F 00 00`. Decode its width, height,
   bits per pixel, data size and data offset, and compare with the table in this
   chapter.
5. A friend writes `Width = 1024` in `kdoom.cfg`. What happens, and why? (Hint: the
   `sscanf` format.)
6. Line 41 puts round brackets around each `if`. Remove the brackets in a copy of
   the `Makefile` (for example `Makefile.test`), delete `kdoom.exe` by hand but keep
   `kdoom.res`, and run `make -f Makefile.test clean`. Which file is left, and why
   do the brackets prevent it?
7. What would the window and taskbar icon be if line 17 of `res/kdoom.rc` read
   `KDOOM_ICON ICON "res/kdoom.ico"`? What would Explorer show?
8. Why does `wad/doom1.wad` end up tracked by Git even though `*.wad` is ignored?
   What happens if the first two lines of `.gitignore` are swapped?

## Answers

1. `kdoom.exe -iwad wad/doom2.wad -warp 7`. Command-line values replace the `?=`
   defaults on lines 29 and 30.
2. GCC reports `'M_PI' undeclared` in the files that use it, such as `src/game.c`,
   `src/hud.c` and `src/mobj.c`. With `-std=c11`, `__STRICT_ANSI__` is defined and
   MinGW's `math.h` hides `M_PI` unless `_USE_MATH_DEFINES` is defined (its line 39).
   `-std=gnu11` does not define `__STRICT_ANSI__`, so the first test of that `#if`,
   `!defined(__STRICT_ANSI__)`, is already true.
3. None. `SRC := $(wildcard src/*.c)` finds the new file automatically, and the main
   rule lists `$(SRC)` both as prerequisites and on the compile line.
4. Width `0x30` = 48, height `0x30` = 48, colour count 0, reserved 0, colour
   planes `00 00` = 0 (this file leaves the field unset), bits per pixel `20 00` = 0x20 = 32, size `D1 0C 00 00` = 0x0CD1 =
   3,281 bytes, offset `F1 0F 00 00` = 0x0FF1 = 4,081. That matches row 4: 48 x 48,
   32 bits, 3,281 bytes at byte 4,081.
5. The setting is ignored and the default width 1280 stays. `%15[a-z]` reads only
   lower-case letters, so it stops at the capital `W` having read nothing, `sscanf`
   returns 0 instead of 2, and `config_line` does nothing.
6. `kdoom.res` is left. Without brackets, `cmd.exe` reads the first `if` as
   `if exist kdoom.exe (del /Q kdoom.exe & if exist kdoom.res del /Q kdoom.res)`:
   everything after the condition, including `& ...`, is the first `if`'s command.
   Since `kdoom.exe` does not exist, the whole rest of the line is skipped.
   `cmd /c "if exist nonexist_zz echo one & echo two"` prints nothing, which shows
   it. With brackets the first `if` ends at `)`, so the second `if` runs whatever
   the first test gave: `cmd /c "(if exist nonexist_zz echo one) & (echo two)"`
   prints `two`.
7. GLFW asks for a resource named `GLFW_ICON`, finds none, and falls back to
   `IDI_APPLICATION` [external/glfw/src/win32_window.c:1300-1306], so the window
   and taskbar show the plain Windows program icon. Explorer shows the first icon
   in the `.exe` whatever its name, so Explorer would still show the kDOOM icon.
8. Line 2, `!wad/doom1.wad`, re-includes it after line 1 excluded all WADs. If you
   swap them, the `*.wad` rule comes last and wins, so `doom1.wad` is ignored too.

> **Next:** [Chapter 2 - wad.h](chapter-02-wad-h.md)
