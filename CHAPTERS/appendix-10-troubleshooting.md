# Appendix 10 - Troubleshooting

> **Part of:** the appendices, after [Appendix 9 - Debugging](appendix-09-debugging.md)
>
> **Purpose:** match the exact error text you see when building or running kDOOM to its cause and its fix.

Every message in this appendix was produced on a real machine (Windows 11, WinLibs GCC
16.1.0, GNU Make 4.4.1, raylib 5.5 MinGW release) by breaking the build or the run on
purpose, in a scratch copy of the project. The messages are copied exactly. Long paths
inside the GCC installation are shortened to `...` where noted.

How to use this appendix: find the first line of the error you see in the left-hand
column of a section, then read the cause and the fix. Always look at the **first**
error a tool prints. Later errors are often only consequences of the first one.

---

## 1. Build errors

A build error is a message printed by `make`, by the compiler `gcc`, or by the linker
`ld` while you run `make`. When the build fails, no new `kdoom.exe` is written.

### 1.1 `make` is not recognized

What you see in PowerShell:

```
The term 'make' is not recognized as a name of a cmdlet, function, script file, or executable program.
Check the spelling of the name, or if a path was included, verify that the path is correct and try again.
```

Cause: PowerShell looked in every folder listed in the `PATH` environment variable and
found no program called `make`. Either Make is not installed, or the folder that holds
it is not in `PATH`. The same message with `'gcc'` in place of `'make'` means the same
thing for the compiler.

Fix:

1. Check what PowerShell can find:

   ```sh
   gcc --version
   make --version
   mingw32-make --version
   ```

2. WinLibs ships GNU Make under the name `mingw32-make.exe`, in the same `bin` folder
   as `gcc.exe` (see [`sources.md`](sources.md)). If `mingw32-make --version` works
   but `make --version` does not, either type `mingw32-make` wherever the book says
   `make`, or install a program called `make` (Preamble 0 shows how).
3. If neither works, the WinLibs `bin` folder is not in `PATH`. Redo the `PATH` step
   of [Preamble 0 - Setup](preamble-00-setup.md), then **close and reopen** the
   terminal: a terminal reads `PATH` only when it starts.

### 1.2 `raylib.h: No such file or directory`

What you see (here produced with `make RAYLIB=nowhere`):

```
src/main.c:37:10: fatal error: raylib.h: No such file or directory
   37 | #include "raylib.h"
      |          ^~~~~~~~~~
compilation terminated.
```

Cause: the compiler could not find the raylib header. The Makefile tells GCC where to
look with `-I$(RAYLIB)/include` [kDOOM Makefile:37], and `RAYLIB` defaults to
`vendor/raylib-5.5_win64_mingw-w64` [kDOOM Makefile:22]. The line printed before the
error shows the folder that was actually used, here `-Inowhere/include`.

Fix:

- Check that `vendor\raylib-5.5_win64_mingw-w64\include\raylib.h` exists. If the
  `vendor` folder is missing, download `raylib-5.5_win64_mingw-w64.zip` from the
  raylib 5.5 release page ([`sources.md`](sources.md)) and unzip it into `vendor\`
  so that the path above is correct. A common mistake is one folder too many, such as
  `vendor\raylib-5.5_win64_mingw-w64\raylib-5.5_win64_mingw-w64\include`.
- If you keep raylib somewhere else, pass the folder: `make RAYLIB=C:/libs/raylib`.
  `?=` [kDOOM Makefile:22] means "use this value only if none was given", so a value
  on the command line wins.
- On Linux and macOS the Makefile uses no `-I` at all [kDOOM Makefile:44]: raylib must
  be installed system-wide, for example with your package manager.

### 1.3 `cannot find -lraylib`

What you see (here produced with an `include` folder but no `lib` folder):

```
.../x86_64-w64-mingw32/bin/ld.exe: cannot find -lraylib: No such file or directory
collect2.exe: error: ld returned 1 exit status
make: *** [Makefile:59: kdoom.exe] Error 1
```

Cause: compiling worked (the header was found), but the **linker** `ld` could not find
the raylib library file. `-L$(RAYLIB)/lib` adds the folder to search and `-lraylib`
asks for a library named `raylib` [kDOOM Makefile:38]. The linker looks for a file
such as `libraylib.a` in that folder.

Fix: check that `vendor\raylib-5.5_win64_mingw-w64\lib\` contains `libraylib.a`. The
raylib 5.5 MinGW release has three files there: `libraylib.a`, `libraylibdll.a` and
`raylib.dll`. kDOOM links `libraylib.a`, the static library: its code is copied into
`kdoom.exe`, so the game does not need `raylib.dll` at run time. You can check this
with `objdump -p kdoom.exe | grep "DLL Name"`, which lists `GDI32.dll`, `KERNEL32.dll`,
`SHELL32.dll`, `USER32.dll`, `WINMM.dll` and the `api-ms-win-crt-*` C runtime DLLs,
and no raylib DLL.

### 1.4 `undefined reference to '__imp_...'`

What you see when the Windows system libraries are left off the link line (here with
`make "LDFLAGS=-L.../lib -lraylib"`), shortened to the distinct names:

```
undefined reference to `__imp_GetDeviceCaps'
undefined reference to `__imp_DescribePixelFormat'
undefined reference to `__imp_DeleteObject'
undefined reference to `__imp_DeleteDC'
undefined reference to `__imp_CreateDCW'
undefined reference to `__imp_SetPixelFormat'
undefined reference to `__imp_timeEndPeriod'
undefined reference to `__imp_timeBeginPeriod'
collect2.exe: error: ld returned 1 exit status
```

Cause: raylib itself calls Windows functions. `GetDeviceCaps`, `DeleteDC`,
`SetPixelFormat` and the others live in the GDI library, and `timeBeginPeriod` and
`timeEndPeriod` live in the multimedia library (raylib calls
`timeBeginPeriod(1)` to get a 1 ms timer [rcore.c:3520]). An `undefined reference` means "this
name is used, but no file on the link line defines it". The prefix `__imp_` marks a
function imported from a DLL.

Fix: keep the full list from the Makefile, in this order: `-lraylib -lopengl32 -lgdi32
-lwinmm` [kDOOM Makefile:38]. The order matters: the GNU linker reads libraries left
to right, so a library that needs a function must come before the library that
provides it. On Linux the Makefile links `-lraylib -lm` [kDOOM Makefile:45], where
`-lm` is the maths library.

### 1.5 `'M_PI' undeclared`

What you see if you compile without `-D_USE_MATH_DEFINES`:

```
src/game.c: In function 'spawn_thing':
src/game.c:72:49: error: 'M_PI' undeclared (first use in this function)
   72 |     mo->angle = mo->movedir = t->angle * (float)M_PI / 180.0f;
      |                                                 ^~~~
```

Cause: `M_PI` (the number pi) is not part of the C11 standard. `math.h` in MinGW
defines it only if one of several macros is set; with `-std=c11` GCC runs in strict
standard mode, and the MinGW header's condition is

```c
#if !defined(__STRICT_ANSI__) || defined(_POSIX_C_SOURCE) || defined(_POSIX_SOURCE) || defined(_XOPEN_SOURCE) || defined(_GNU_SOURCE) || defined(_BSD_SOURCE) || defined(_USE_MATH_DEFINES)
```

(line 39 of `mingw64/x86_64-w64-mingw32/include/math.h` in the WinLibs install).

Fix: keep `-D_USE_MATH_DEFINES` in `CFLAGS` [kDOOM Makefile:19]. `-D` defines a macro
as if the source had a `#define` line at the top.

### 1.6 `process_begin: CreateProcess(NULL, rm -f kdoom.exe, ...) failed`

What you see when a Makefile recipe uses the Unix command `rm` and Make runs it on
Windows with no Unix shell available:

```
rm -f kdoom.exe
process_begin: CreateProcess(NULL, rm -f kdoom.exe, ...) failed.
make (e=2): The system cannot find the file specified.
make: *** [rmtest.mk:2: clean] Error 2
```

This was produced with a two-line test Makefile whose `clean` recipe is
`rm -f kdoom.exe`, run from PowerShell with Git's `sh.exe` removed from `PATH`.

Cause: a **recipe** is the command under a rule. GNU Make on Windows runs a recipe
through `sh.exe` if it finds one in `PATH`; otherwise it starts the first word of the
recipe directly as a program. `rm` is not a Windows program (Windows uses `del`), so
starting it fails with Windows error 2, "file not found". The same Makefile works in
Git Bash, which does put `sh.exe` and `rm.exe` in `PATH`. That is why a Makefile that
uses `rm` "works on one machine and not another".

How kDOOM avoids it: on Windows the Makefile sets `SHELL := cmd.exe`
[kDOOM Makefile:35] and writes its clean command for `cmd.exe`:

```make
  CLEAN := (if exist $(BIN) del /Q $(BIN)) & (if exist $(RES) del /Q $(RES))
```

[kDOOM Makefile:41]. The comment above it states the reason: "Windows recipes run in
cmd.exe so make works from PowerShell, cmd and Git Bash" [kDOOM Makefile:33].
`cmd.exe` exists on every Windows machine, so every recipe runs the same way whatever
terminal you start `make` from. `if exist` skips the delete when the file is absent,
and `/Q` means "do not ask for confirmation". Each `if` is wrapped in parentheses
because in `cmd.exe` everything after `if exist FILE` on the line, including
`& ...`, belongs to that `if`: without them the second delete would run only when the
first file exists.

Fix for your own Makefiles: on Windows set `SHELL := cmd.exe` and use `del`, or make
sure a Unix shell is in `PATH`.

### 1.7 `cannot open output file kdoom.exe: Permission denied`

What you see when you rebuild while the game is still running:

```
.../x86_64-w64-mingw32/bin/ld.exe: cannot open output file kdoom.exe: Permission denied
collect2.exe: error: ld returned 1 exit status
make: *** [Makefile:59: kdoom.exe] Error 1
```

and from `make clean` while the game is running:

```
(if exist kdoom.exe del /Q kdoom.exe) & (if exist kdoom.res del /Q kdoom.res)
C:\...\kdoom.exe
Access is denied.
```

Cause: Windows locks the file of a running program. The linker cannot replace it and
`del` cannot delete it. Note that in the `make clean` case `make` still reports
success (the last command in the `&` chain, deleting `kdoom.res`, succeeded), so read
the output, not only the exit status: `kdoom.exe` is still there.

Fix: quit kDOOM (press Esc, or close the window), then build again. If a crashed
kDOOM is still in memory, find it with `tasklist | findstr kdoom` and end it with
`taskkill /IM kdoom.exe /F`, or use Task Manager.

### 1.8 `windres` errors

`kdoom.res` is built from `res/kdoom.rc` and `res/kdoom.ico` by `windres`
[kDOOM Makefile:62-63]. `windres` is part of WinLibs, next to `gcc.exe`. If the rule
fails, check that both files in `res/` exist. The rule is used only on Windows
(`RES` is empty elsewhere [kDOOM Makefile:46]).

### 1.9 Warnings

The Makefile compiles with `-Wall -Wextra -Wpedantic` [kDOOM Makefile:19]. A warning
does not stop the build, but the finished kDOOM compiles with none, so any warning
you see comes from a change you made. Read [Appendix 9 - Debugging](appendix-09-debugging.md)
for what the common warnings mean.

---

## 2. Run-time errors

kDOOM reports its own errors on the **standard error** stream with the prefix
`kdoom: `, from the function `fail` [kDOOM src/main.c:127-130] and from
`load_pwads` [kDOOM src/main.c:161]. raylib's messages start with `INFO:`,
`WARNING:` or `ERROR:` and go to **standard output**: `TraceLog` builds the prefix
and prints with `vprintf` [utils.c:105], [utils.c:134-149]. The program exits with
status 1 after a `kdoom:` error [kDOOM src/main.c:726-727].

Every `kdoom:` error below happens **before** the window opens (`start` runs before
`open_window` [kDOOM src/main.c:726-727]), so you see no `INFO:` lines at all. If you
started kDOOM by double-clicking it, the console closes at once; run it from a
terminal to read the message.

### 2.1 `kdoom: no IWAD found, put doom.wad or doom1.wad in wad/`

Real runs that print it:

```
> kdoom -iwad nothere.wad
kdoom: no IWAD found, put doom.wad or doom1.wad in wad/
> kdoom -iwad README.md
kdoom: no IWAD found, put doom.wad or doom1.wad in wad/
```

Cause: this one message covers three failures, because of how `start` is written:

```c
  if (!load_iwad(argc, argv) || (load_pwads(argc, argv), !gfx_init()))
    return fail("no IWAD found, put doom.wad or doom1.wad in wad/");
```

[kDOOM src/main.c:355-356]

1. **The file does not exist or cannot be read.** With `-iwad`, only that file is
   tried [kDOOM src/main.c:140-142]. Without it, kDOOM tries `wad/doom.wad`,
   `wad/doom2.wad`, `wad/doom1.wad`, then the same three names in the current folder
   [kDOOM src/main.c:54-56].
2. **The file is not a WAD.** `wad_add` rejects a file shorter than 12 bytes, a file
   whose bytes 1-3 are not `WAD`, or a directory that would run past the end of the
   file [kDOOM src/wad.c:120-123]. `README.md` above fails this way.
3. **The WAD has no game graphics.** `gfx_init` needs the `PLAYPAL`, `COLORMAP` and
   `PNAMES` lumps [kDOOM src/gfx.c:482-485]. A PWAD (a map WAD, or OTEX) passed as
   `-iwad` is a valid WAD but has none of them. A 12-byte empty PWAD (`PWAD`, 0 lumps,
   directory at 12) passed with `-iwad` prints the same message.

Fix:

- Paths are relative to the folder you are **in**, not to the folder of
  `kdoom.exe`. Run kDOOM from the project folder, or give a full path.
- Check the file: `Format-Hex wad\doom1.wad | Select-Object -First 1` in PowerShell
  (or `xxd wad/doom1.wad | head -1` in Git Bash) must show `IWAD` or `PWAD` in the
  first four bytes. For the shareware IWAD the first 12 bytes are
  `49 57 41 44 f0 04 00 00 b4 b7 3f 00`: `IWAD`, 1264 lumps, directory at offset
  4175796. See [Appendix 2 - The WAD Format](appendix-02-wad-format.md).
- Pass your map with `-file`, never with `-iwad`.

### 2.2 `kdoom: cannot load the map`

Real runs that print it:

```
> kdoom -iwad wad/doom1.wad -warp 2 1
kdoom: cannot load the map
```

Cause: `game_new` returned false [kDOOM src/main.c:362]. That happens when:

1. **No lump with the map's name exists.** `-warp 2 1` asks for `E2M1`
   [kDOOM src/main.c:175-176], which the shareware IWAD does not contain. `map_load`
   fails when `wad_find` returns -1 [kDOOM src/map.c:261-263].
2. **The map has no BSP.** `map_load` also needs the `SSECTORS` and `NODES` lumps
   [kDOOM src/map.c:262], and at least one subsector [kDOOM src/map.c:267]. A map
   saved without a node builder has neither.
3. **There is no Player 1 start.** `load_map` returns true only when a thing of type
   1 spawned the player [kDOOM src/game.c:89], [kDOOM src/game.c:67-68].

Fix:

- Check the name: `-warp 1 3` is `E1M3` in a Doom 1 IWAD, `-warp 7` is `MAP07` in a
  Doom II IWAD, and `-warp MYMAP` loads the map marker named `MYMAP`
  [kDOOM src/main.c:171-179]. The episode/map form is chosen by whether the IWAD has
  `E1M1` [kDOOM src/main.c:189].
- In a map editor, place a Player 1 start (thing type 1).
- Save with a node builder (ZenNode or ZDBSP, section 3 below).
- The map must be in **Doom format** (not UDMF or Hexen format).

### 2.3 `kdoom: cannot load <file>`

```
> kdoom -iwad wad/doom1.wad -file missing.wad -warp E9M9
kdoom: cannot load missing.wad
kdoom: cannot load the map
```

Cause: a file after `-file` could not be read or is not a WAD
[kDOOM src/main.c:157-161]. This message is only a warning: kDOOM goes on without
that file. Here it then failed on the map, because `E9M9` exists in no loaded WAD.

Fix: check the spelling and the path of every `-file` argument. Every argument after
`-file` that does not start with `-` is taken as a file name
[kDOOM src/main.c:159]; empty arguments are skipped [kDOOM src/main.c:160].

### 2.4 The window opens and closes at once

`WindowShouldClose` returns `true` whenever the window is not ready:

```c
bool WindowShouldClose(void)
{
    if (CORE.Window.ready) return CORE.Window.shouldClose;
    else return true;
}
```

[raylib platforms/rcore_desktop_glfw.c:141-145]

so if raylib could not create the window, kDOOM's main loop
[kDOOM src/main.c:728] never runs a frame. Look in the terminal for a `WARNING:`
line such as `GLFW: Failed to initialize GLFW`
[raylib platforms/rcore_desktop_glfw.c:1304] or `GLFW: Failed to initialize Window`
[raylib platforms/rcore_desktop_glfw.c:1540]. These usually mean the graphics driver
has no OpenGL 3.3 support; update the graphics driver.

### 2.5 No sound

If raylib cannot open the audio device it prints
`WARNING: AUDIO: Failed to initialize context` [raudio.c:468] or
`WARNING: AUDIO: Failed to initialize playback device` [raudio.c:488]. kDOOM checks
`IsAudioDeviceReady` after `InitAudioDevice` [kDOOM src/sound.c:104-105] and, if it is
not ready, plays nothing but keeps running [kDOOM src/sound.c:124]. A healthy start
prints, among the `INFO:` lines:

```
INFO: AUDIO: Device initialized successfully
INFO:     > Backend:       miniaudio | WASAPI
```

### 2.6 What a healthy start looks like

The beginning and the end of a real run's output:

```
INFO: Initializing raylib 5.5
INFO: Platform backend: DESKTOP (GLFW)
...
INFO: DISPLAY: Device initialized successfully
INFO:     > Display size: 3456 x 2160
INFO:     > Screen size:  2304 x 1728
...
INFO: SYSTEM: Working Directory: C:\Users\Kevin\Desktop\kDOOM
INFO: AUDIO: Device initialized successfully
...
INFO: TEXTURE: [ID 3] Texture loaded successfully (320x200 | R8G8B8A8 | 1 mipmaps)
```

- `Initializing raylib 5.5` is printed first by `InitWindow` [rcore.c:606].
- `Screen size: 2304 x 1728` is the `width` and `height` from `kdoom.cfg`.
- `Working Directory` [rcore.c:718] is the folder relative paths such as
  `wad/doom1.wad` are resolved from. Check it when a file "cannot be found".
- The last line is kDOOM's own 320x200 screen texture, created in `open_window`
  [kDOOM src/main.c:371-373].

### 2.7 The window is the wrong size

kDOOM reads `kdoom.cfg` from the current folder, or else from the folder that holds
`kdoom.exe` [kDOOM src/main.c:300-304]. A missing file or a missing line keeps the
default. A line is read with `"key = value"` syntax; check the spelling of the key
(`width`, `height`, `skill` [kDOOM src/main.c:94-97]). The picture keeps a 4:3 shape
and is centred, so a window that is not 4:3 shows black bars [kDOOM src/main.c:653-653].

---

## 3. a map editor and OTEX

These agree with section 12 of [`../TUTORIAL.md`](../TUTORIAL.md), which has the full
setup. the editor is a map editor, the map editor; OTEX is the texture pack.

| Problem | Cause and fix |
| --- | --- |
| the editor shows OTEX textures as unknown or missing | OTEX is not a resource. Add `OTEX_1.1.WAD` in Game Configurations -> Resources (TUTORIAL 4.3) or in Map Options (`F2`). |
| the editor shows them, but kDOOM draws the walls as missing | OTEX was not passed when testing. Untick **Exclude this resource from testing parameters** on the OTEX resource and keep `%AP` in the test parameters. By hand, put `-file wad/OTEX_1.1.WAD` **before** your map. |
| No [OTEX] categories in the texture browser | Redo TUTORIAL 4.1 (the `include("OTEX_texturesets.cfg");` line) and 4.4 (remove all sets, then Add Default Sets). |
| F9 shows `kdoom: cannot load the map` | No Player 1 start, a level name that does not match `-warp`, or a map not in Doom format (section 2.2). |
| F9 shows `kdoom: no IWAD found` | The IWAD is not a resource of the game configuration, so `%WP` is empty (section 2.1). |
| The map renders as garbage | Wrong node builder. Use ZenNode Normal or ZDBSP Normal (no reject). kDOOM reads only the vanilla node format, not compressed, extended, UDMF or GL nodes. |
| A door does not open | The door's lines need action 1 (or 26-28, 31-34, 117, 118) with the **front side facing out** of the door sector. Flip the line with `F`. |
| A switch or walk line does nothing | The line's tag and the target sector's tag must match. Teleports fire only from the front side. |
| An OTEX switch does not change when pressed | Switch textures flip only on lines with an S action (S1 or SR), on the front side. |
| No monsters appear | Their **Easy** skill flag is off. kDOOM starts on skill 1, which spawns only things flagged Easy (bit 1, [kDOOM src/game.c:82], [kDOOM src/game.c:69]). |
| A thing is invisible | Its sprite is not in your IWAD. See [Appendix 6 - Thing Types](appendix-06-thing-types.md) for what the shareware IWAD lacks. |
| Smeared walls ("hall of mirrors") | A missing upper or lower texture on a two-sided line, or an unclosed sector. Run `F4` Map Analysis. |
| The sky is the IWAD's | Expected. Define your own `SKY1` (TUTORIAL 9.5). |
| A monster never wakes up | Monsters wake when they see you or hear you fire. Put them in view of the player's path. |
| Stairs do not build | Each step's floor flat must equal the first step's, and the shared lines' front sides must face back toward the previous step. |

---

## 4. A checklist when nothing else helps

1. Run `make clean` and then `make`, so every file is compiled fresh.
2. Run `kdoom -iwad wad/doom1.wad -warp 1 1` from the project folder. If that works,
   the engine is fine and the problem is in your WAD or your command line.
3. Read the first `kdoom:` line and the `WARNING:` lines in the terminal.
4. Compare the `Working Directory` line with where your WADs are.
5. Rebuild with debugging information and use the debugger as in
   [Appendix 9 - Debugging](appendix-09-debugging.md).

> **Next:** [Appendix 11 - Glossary](appendix-11-glossary.md)
