# Preamble 0 - Setup

> **Before you start:** [The book's table of contents](README.md). This is the first
> page of the book; you need nothing but a computer.
>
> **Goal:** install GCC, Make and raylib 5.5, then build and run the finished kDOOM so
> you know your tools work before you write a single line.

## Why this matters

A program written in C is plain text. Before the computer can run it, another
program called a **compiler** must translate that text into instructions the
processor understands. kDOOM also uses a **library** (a collection of ready-made code)
called **raylib** to open a window, read the keyboard and play sound. And because
kDOOM is thirteen source files, a tool called **Make** runs the compiler for you with
the right options every time.

So before anything else you need three things on your computer:

| Tool | What it does | Where it comes from |
|------|--------------|---------------------|
| GCC | The C compiler: turns `.c` text files into a program | WinLibs (on Windows) |
| Make | Reads the `Makefile` and runs GCC with the right options | Included in WinLibs as `mingw32-make` |
| raylib 5.5 | Window, input, graphics and sound | The raylib 5.5 release on GitHub |

If any of these is missing or in the wrong place, nothing else in the book works. This
preamble checks each one, then builds the finished game. If the game builds and a
window opens, your setup is right.

Do not worry if some words here are new. "Terminal", "folder path" and "PATH" are
explained properly in [Preamble 3](preamble-03-the-terminal.md). For now, follow the
steps exactly as written.

## What you will end up with

When you finish, your kDOOM folder will look like this (the folder names matter; the
exact location of the kDOOM folder does not):

```text
kDOOM\
  Makefile
  kdoom.cfg
  res\
    kdoom.rc
    kdoom.ico
    icon.png
  src\
    main.c  wad.c  wad.h  ... (the source files)
  vendor\
    raylib-5.5_win64_mingw-w64\
      include\raylib.h
      lib\libraylib.a
  wad\
    doom1.wad
```

The `Makefile` expects raylib in exactly that place. Its line 22 says so:

```make
RAYLIB ?= vendor/raylib-5.5_win64_mingw-w64
```

`[kDOOM Makefile:22]`. You will learn what `?=` means in
[Preamble 15](preamble-15-make.md); for now it means "use this folder unless told
otherwise".

## Step 1: open a terminal

A **terminal** is a window where you type commands instead of clicking. Windows 11
comes with one called **PowerShell**.

1. Press the Windows key.
2. Type `powershell`.
3. Press Enter.

A window opens with a line ending in `>`. That line is the **prompt**: the terminal is
waiting for you to type. Every command in this book is typed after the prompt and
finished with Enter.

Commands in this book are shown in boxes like this:

```sh
gcc --version
```

You type the text in the box (not the box). What the computer prints back is shown in
a separate box marked as output.

## Step 2: install GCC (WinLibs)

GCC, the GNU Compiler Collection, is the compiler this book uses. On Windows the
easiest complete package is **WinLibs** by Brecht Sanders, from
<https://winlibs.com/>. It is a single folder containing GCC, the linker, Make (as
`mingw32-make.exe`) and the resource compiler `windres.exe` that kDOOM uses for its
icon.

There are two ways to install it. Pick one.

### Option A: with winget (fewest steps)

Windows 11 includes a package installer called **winget**. In PowerShell type:

```sh
winget install BrechtSanders.WinLibs.POSIX.UCRT
```

Answer `Y` if it asks you to accept terms. winget downloads WinLibs, unpacks it, and
adds its `bin` folder to your PATH (the list of folders Windows searches for
programs). On the computer this book was checked on, that folder is:

```text
C:\Users\<you>\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin
```

When it finishes, **close PowerShell and open a new one**. A terminal reads PATH only
when it starts, so the old window does not know about the new folder.

### Option B: by hand from winlibs.com

1. Open <https://winlibs.com/> in your web browser.
2. Scroll down to the heading **UCRT runtime**.
3. Find the first release in that list, the one marked **(LATEST)**. Its name looks
   like `GCC 16.2.0 (with POSIX threads) + ... + MinGW-w64 14.0.0 (UCRT) - release 3`
   (the numbers may be newer when you read this).
4. Under it, on the line **Win64 (without LLVM/Clang/LLD/LLDB)**, click
   **Zip archive**. You want **Win64** (64-bit, also called x86_64) and you do not
   need LLVM/Clang, which only makes the download larger.
5. When the download finishes, open your Downloads folder, right-click the zip file
   and choose **Extract All...**. Extract it to `C:\winlibs`. Choose a location with
   **no spaces** in its name: the WinLibs site asks for that.
6. Open `C:\winlibs` in File Explorer. You should see a folder named `mingw64`, and
   inside it a folder named `bin` that contains `gcc.exe`, `mingw32-make.exe` and
   `windres.exe`. The full path of that folder is `C:\winlibs\mingw64\bin`.

Now add that folder to PATH so that typing `gcc` anywhere finds it:

1. Press the Windows key and type `environment`.
2. Click **Edit environment variables for your account**.
3. In the top list (**User variables**), click **Path**, then **Edit...**.
4. Click **New** and type `C:\winlibs\mingw64\bin`.
5. Click **OK**, then **OK** again.
6. Close every PowerShell window and open a new one.

### Why "UCRT"?

A C program needs a **C runtime library**: the code behind `printf`, `fopen`,
`malloc` and the rest of the standard library. Windows has two of them: the old
`msvcrt.dll` and the newer **Universal C Runtime (UCRT)** that is part of Windows 10
and 11. The UCRT build of WinLibs makes programs that use the UCRT. You can see this
in the finished `kdoom.exe`: asking the `objdump` tool (it comes with WinLibs) which
DLLs the program needs lists files such as `api-ms-win-crt-stdio-l1-1-0.dll`, which
are the UCRT's parts:

```sh
objdump -p kdoom.exe
```

Among its output, on the computer this book was checked on:

```text
	DLL Name: GDI32.dll
	DLL Name: KERNEL32.dll
	DLL Name: api-ms-win-crt-convert-l1-1-0.dll
	...
	DLL Name: api-ms-win-crt-stdio-l1-1-0.dll
	...
	DLL Name: USER32.dll
	DLL Name: WINMM.dll
```

Notice that `raylib.dll` is **not** in the list: kDOOM links raylib's static library
`libraylib.a`, so raylib's code is copied into `kdoom.exe` and the game runs without
any extra DLL next to it.

### Check GCC

In the new PowerShell window type:

```sh
gcc --version
```

On the computer this book was checked on, the output is:

```text
gcc.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r2) 16.1.0
Copyright (C) 2026 Free Software Foundation, Inc.
This is free software; see the source for copying conditions.  There is NO
warranty; not even for MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
```

Your version number may be higher. What matters is the words `x86_64` (64-bit) and
`ucrt`. If instead you get an error that says

```text
The term 'gcc' is not recognized as a name of a cmdlet, function, script file, or executable program.
```

(the exact wording differs a little between PowerShell versions), then the `bin` folder is not on your PATH, or you did not open a new PowerShell
window after changing it. Go back to Option A or B.

## Step 3: Make, or mingw32-make

**Make** reads a file called `Makefile` and runs the commands in it. WinLibs ships
GNU Make, but under the name `mingw32-make.exe`, not `make.exe`. Check it:

```sh
mingw32-make --version
```

Output (first two lines):

```text
GNU Make 4.4.1
Built for x86_64-w64-mingw32
```

This book always writes `make`. You have two choices:

1. **Type `mingw32-make` wherever the book says `make`.** It is the same program.
   For example `make run` becomes `mingw32-make run`.
2. **Install a copy named `make`.** winget has one:

   ```sh
   winget install ezwinports.make
   ```

   Close and reopen PowerShell, then:

   ```sh
   make --version
   ```

   ```text
   GNU Make 4.4.1
   ```

Both were used to build kDOOM while checking this book, and both behave the same with
the kDOOM Makefile.

### Why the Makefile works from any terminal

Make does not run commands itself: it hands each command line to a **shell** (a
command interpreter). The kDOOM Makefile picks the shell explicitly on Windows:

```make
# Executable, link flags and shell commands per platform
# (Windows recipes run in cmd.exe so make works from PowerShell, cmd and Git Bash)
ifeq ($(OS),Windows_NT)
  SHELL := cmd.exe
```

`[kDOOM Makefile:32-35]`. Windows sets an environment variable named `OS` to
`Windows_NT`, so on Windows every command in the Makefile runs in `cmd.exe`, the
classic Windows command prompt, no matter whether you typed `make` in PowerShell, in
`cmd`, or in Git Bash. That is why the clean command can use `cmd.exe` words such as
`if exist` and `del /Q` (line 41).

## Step 4: get the kDOOM project

You need a folder named `kDOOM` containing the finished source: `Makefile`,
`kdoom.cfg`, `res\`, `src\` and `wad\doom1.wad`. This book's `CHAPTERS` folder sits
inside that same folder, so if you are reading these files on your own computer you
already have it.

Put the folder somewhere simple with no spaces in its path, for example your Desktop:
`C:\Users\<you>\Desktop\kDOOM`. In the rest of the book `<you>` stands for your
Windows user name.

Later, starting at [Chapter 1](chapter-01-the-project-skeleton.md), you will build
your own copy of kDOOM from an empty folder. The finished one is your reference: when
your copy misbehaves, compare.

### The WAD file

Doom keeps all its data (maps, pictures, sounds) in one big file called a **WAD**
(for "Where's All the Data"). kDOOM ships with `wad\doom1.wad`, the shareware Doom
data, version 1.9, which id Software made freely redistributable. Check it is there:

```sh
cd C:\Users\<you>\Desktop\kDOOM
dir wad
```

You should see `doom1.wad` with a length of `4196020` bytes. If you own the full
game, `README.md` explains where to copy `DOOM.WAD` or `DOOM2.WAD`; kDOOM tries
`wad/doom.wad`, then `wad/doom2.wad`, then `wad/doom1.wad`, then the same three names
in the current folder `[kDOOM src/main.c:54-57]`.

## Step 5: install raylib 5.5

raylib is a C library for making games. Its author publishes ready-built copies for
each compiler. You need the one built for MinGW-w64 (the GCC you just installed),
64-bit.

1. Open <https://github.com/raysan5/raylib/releases/tag/5.5>.
2. Scroll to **Assets** and click `raylib-5.5_win64_mingw-w64.zip` to download it
   (about 1.7 MB).
3. In your kDOOM folder, create a folder named `vendor` if it does not exist.
4. Unzip the file into `vendor`.

You can do steps 3 and 4 in PowerShell. From inside the kDOOM folder:

```sh
mkdir vendor
Expand-Archive -Path $HOME\Downloads\raylib-5.5_win64_mingw-w64.zip -DestinationPath vendor
```

`$HOME` is PowerShell's name for your user folder, `C:\Users\<you>`. The zip already
contains a top-level folder named `raylib-5.5_win64_mingw-w64`, so after unzipping
into `vendor` you get exactly the path the Makefile wants. Here is the zip's table of
contents:

```text
raylib-5.5_win64_mingw-w64/
raylib-5.5_win64_mingw-w64/CHANGELOG
raylib-5.5_win64_mingw-w64/include/
raylib-5.5_win64_mingw-w64/include/raylib.h
raylib-5.5_win64_mingw-w64/include/raymath.h
raylib-5.5_win64_mingw-w64/include/rlgl.h
raylib-5.5_win64_mingw-w64/lib/
raylib-5.5_win64_mingw-w64/lib/libraylib.a
raylib-5.5_win64_mingw-w64/lib/libraylibdll.a
raylib-5.5_win64_mingw-w64/lib/raylib.dll
raylib-5.5_win64_mingw-w64/LICENSE
raylib-5.5_win64_mingw-w64/README.md
```

Check the result:

```sh
Test-Path vendor\raylib-5.5_win64_mingw-w64\include\raylib.h
```

```text
True
```

If it prints `False`, look inside `vendor` in File Explorer. A common mistake with
**Extract All...** in File Explorer is getting the folder twice:
`vendor\raylib-5.5_win64_mingw-w64\raylib-5.5_win64_mingw-w64\include`. If that
happened, move the inner folder up one level.

### What the two raylib folders are for

- `include\raylib.h` is a **header file**: a text file that lists every raylib
  function, its name and what it takes and returns. The compiler reads it.
- `lib\libraylib.a` is the **static library**: raylib's already-compiled code. The
  linker copies the parts kDOOM uses into `kdoom.exe`.

The Makefile points GCC at both:

```make
  INCLUDES := -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

`[kDOOM Makefile:37-38]`. `-I` adds a folder to search for headers, `-L` adds a folder
to search for libraries, and `-lraylib` means "link the library named raylib", which
GCC finds as `libraylib.a`. The other three, `opengl32`, `gdi32` and `winmm`, are
parts of Windows that raylib itself needs (graphics, windows and timers/sound).

## Step 6: build kDOOM

In PowerShell, go to the kDOOM folder and run Make:

```sh
cd C:\Users\<you>\Desktop\kDOOM
make
```

(or `mingw32-make`). Make prints each command before running it. The first time you
will see two commands:

```text
windres res/kdoom.rc -O coff -o kdoom.res
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c kdoom.res -o kdoom.exe -Lvendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

1. `windres` compiles `res\kdoom.rc`, which names the icon file, into `kdoom.res`, a
   form the linker can put inside the program (Makefile lines 62-63).
2. `gcc` compiles all thirteen `.c` files and links them with the icon and raylib into
   `kdoom.exe` (Makefile lines 58-59).

There are no warnings: kDOOM compiles cleanly with every warning switch turned on.
You now have `kdoom.exe` in the kDOOM folder.

Run `make` again straight away:

```sh
make
```

```text
make: Nothing to be done for 'all'.
```

(with `mingw32-make` the line starts `mingw32-make:`). Make compares file times: the
program is newer than every source file, header and the icon resource, so there is
nothing to rebuild. The rule that says so is:

```make
$(BIN): $(SRC) $(HEADERS) $(RES)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) $(RES) -o $(BIN) $(LDFLAGS)
```

`[kDOOM Makefile:58-59]`: "`kdoom.exe` depends on the sources, the headers and
`kdoom.res`; to make it, run this GCC command". Edit any `.c` or `.h` file and `make`
rebuilds.

## Step 7: run kDOOM

```sh
make run
```

Make runs the `run` target `[kDOOM Makefile:66-67]`:

```text
kdoom.exe -iwad wad/doom1.wad -warp 1 1
```

which starts the game on episode 1, map 1 (E1M1) of the shareware WAD. raylib then
prints information lines to the terminal, beginning with:

```text
INFO: Initializing raylib 5.5
INFO: Platform backend: DESKTOP (GLFW)
INFO: Supported raylib modules:
INFO:     > rcore:..... loaded (mandatory)
```

and a 2304 x 1728 window opens (the size is set in `kdoom.cfg`). If your screen is
smaller than that, edit `kdoom.cfg` and set, for example, `width = 1024` and
`height = 768`.

Play a little: W/S move, A/D strafe, the mouse or the left/right arrows turn, the up
arrow or the left mouse button shoots, E opens doors, Tab shows the map, Esc quits.
The full list is in `README.md`.

You can also run the program yourself, without Make. In PowerShell a program in the
current folder must be started with `.\` in front of its name:

```sh
.\kdoom.exe -warp 1 3 -skill 4
```

That starts E1M3 on skill 4 ("hard"). [Preamble 3](preamble-03-the-terminal.md)
explains these **arguments**.

## Step 8: clean

```sh
make clean
```

```text
if exist kdoom.exe del /Q kdoom.exe & if exist kdoom.res del /Q kdoom.res
```

This deletes the program and the icon resource (Makefile lines 41 and 70-71). Your
source files are untouched. Run `make` to build again. Cleaning is useful when you
want to be sure everything is rebuilt from scratch.

## Linux and macOS

kDOOM also builds on Linux and macOS. The Makefile's `else` branch handles every
system that is not Windows:

```make
else
  BIN := kdoom
  INCLUDES := $(shell pkg-config --cflags raylib 2>/dev/null) -pthread
  LDFLAGS := $(shell pkg-config --libs raylib 2>/dev/null || echo -lraylib) -pthread -lm
  RES :=
  RUN := ./$(BIN)
  CLEAN := rm -f $(BIN)
endif
```

`[kDOOM Makefile:42-49]`. The differences:

- The program is named `kdoom` (no `.exe`), and is run as `./kdoom`.
- There is no icon resource and no `windres` step.
- No `-I` or `-L` folders are added, so raylib must be installed where the compiler
  looks by default. The link line is `-lraylib -lm`: raylib plus `libm`, the C maths
  library (on Linux, functions such as `sinf` live there).
- The shell is the normal one (`/bin/sh`), and cleaning uses `rm -f`.

To set up:

1. Install GCC (or Clang, which accepts the same options) and Make with your
   system's package manager. On macOS, the Xcode command line tools provide both.
2. Install raylib 5.5. If your package manager has it, use that. Otherwise build it
   from the raylib 5.5 source: raylib's own `src/Makefile` has an `install` target
   that copies the library to `/usr/local/lib` and the headers to
   `/usr/local/include` by default `[raylib src/Makefile:789-792]`. Because kDOOM's
   link line lists only `-lraylib -lm`, install raylib as a shared library (raylib's
   Makefile option `RAYLIB_LIBTYPE=SHARED`, `[raylib src/Makefile:81]`) so that the
   libraries raylib itself depends on are found automatically. raylib's `README.md`
   lists the system packages each platform needs.
3. In the kDOOM folder: `make`, then `make run`, then `make clean`, exactly as on
   Windows.

This book was checked on Windows 11. The Linux and macOS steps above follow the
Makefile and the raylib source but were not run while writing this preamble.

## Try it

Do each step and compare what you see with the expected output.

1. Open a new PowerShell window and check all three tools:

   ```sh
   gcc --version
   mingw32-make --version
   windres --version
   ```

   The first line of each should name GCC, GNU Make and GNU windres. If any says
   "not recognized", fix your PATH (Step 2).

2. Go to the kDOOM folder and confirm raylib and the WAD are in place:

   ```sh
   cd C:\Users\<you>\Desktop\kDOOM
   Test-Path vendor\raylib-5.5_win64_mingw-w64\lib\libraylib.a
   Test-Path wad\doom1.wad
   ```

   ```text
   True
   True
   ```

3. Build, run, quit with Esc, and clean:

   ```sh
   make
   make run
   make clean
   ```

   After `make clean`, `Test-Path kdoom.exe` prints `False`.

4. See what happens when the game cannot find its data. Build again, make an empty
   folder, and run the game from there so the relative path `wad/doom1.wad` does not
   exist:

   ```sh
   make
   mkdir empty
   cd empty
   ..\kdoom.exe
   ```

   ```text
   kdoom: no IWAD found, put doom.wad or doom1.wad in wad/
   ```

   No window opens. That message comes from `start` in `src/main.c`, which calls
   `fail` `[kDOOM src/main.c:355-356]`. Go back and remove the folder:

   ```sh
   cd ..
   rmdir empty
   ```

## Checkpoint

You can now:

- open PowerShell and type a command;
- check that `gcc`, `mingw32-make` (or `make`) and `windres` are installed and on
  your PATH;
- explain where raylib lives (`vendor\raylib-5.5_win64_mingw-w64`) and why the
  Makefile needs it there;
- build kDOOM with `make`, play it with `make run` or `.\kdoom.exe`, and delete the
  build with `make clean`;
- say what changes on Linux and macOS (`kdoom` instead of `kdoom.exe`, system raylib,
  `-lraylib -lm`).

## Exercises

1. After building, run `make` twice more. What does Make print the second time, and
   why does it not run GCC again?
2. Open `src\wad.c` in Notepad, add a blank line at the very end, save it, and run
   `make`. What happens and why? (Remove the blank line afterwards and run `make`
   again.)
3. Run the game on E1M5 at skill 3 using `.\kdoom.exe` directly. What do you type?
4. `make run` uses the variables `IWAD` and `MAP` (Makefile lines 29-30). Using
   `README.md` as a guide, what would you type to make `make run` start E1M2?
5. Rename `vendor` to `vendor-off` and run `make clean` then `make`. Read the first
   error. Which file can GCC not find? Rename the folder back.
6. On Linux, what is the name of the program `make` produces, and which two
   libraries does it link?

## Answers

1. `make: Nothing to be done for 'all'.` (or `mingw32-make: ...`). The rule
   `$(BIN): $(SRC) $(HEADERS) $(RES)` `[kDOOM Makefile:58]` only runs when a file
   on the right is newer than `kdoom.exe`. None is, so Make does nothing.
2. Make runs the long `gcc` line again (but not `windres`, because `kdoom.rc` and
   `kdoom.ico` did not change). Saving `wad.c` gave it a newer time than
   `kdoom.exe`, so the program is out of date.
3. `.\kdoom.exe -warp 1 5 -skill 3`
4. `make run MAP="1 2"`. `MAP ?= 1 1` `[kDOOM Makefile:30]` is only a default; a
   value given on the command line replaces it, and `README.md` shows the same form
   with `make run IWAD=wad/doom2.wad MAP=1`. The quotes keep `1 2` together as one
   value.
5. GCC cannot find `raylib.h`. The first error is:

   ```text
   src/main.c:37:10: fatal error: raylib.h: No such file or directory
      37 | #include "raylib.h"
         |          ^~~~~~~~~~
   compilation terminated.
   ```

   (`src/sound.c` reports the same at its line 32.) The `-I` folder in the Makefile
   no longer exists, so `#include "raylib.h"` fails. Renaming the folder back fixes
   it.
6. `kdoom`, linked with `-lraylib -lm`: raylib and the C maths library
   `[kDOOM Makefile:43-45]`.

> **Next:** [Preamble 1 - What Is a Computer?](preamble-01-what-is-a-computer.md)
