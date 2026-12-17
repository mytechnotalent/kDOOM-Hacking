# Preamble 16 - What Is raylib?

> **Before you start:** [Preamble 15 - Make](preamble-15-make.md)
>
> **Goal:** understand what a library is, what raylib 5.5 is made of, and how kDOOM
> finds it and links it into `kdoom.exe`.

## Why this matters

A game must open a window, read the keyboard and mouse, put pictures on the screen and
play sounds. Each of those jobs means talking to the operating system and to the
graphics and sound hardware, and each operating system does it differently. Writing
that code yourself would take longer than writing the whole of kDOOM.

kDOOM does not do it. It hands those jobs to **raylib**, a library written in C. kDOOM
itself only ever produces two things that raylib turns into something you can see and
hear: a 320x200 picture once per frame, and short sound effects. Everything else
(walls, monsters, doors, the status bar) is plain C that you will write yourself in the
build chapters.

This preamble shows you what raylib is, which of its parts kDOOM uses, and how the
`Makefile` you met in Preamble 15 joins raylib to the game. The next four preambles
then look at the individual raylib functions kDOOM calls.

## What a library is

### Code someone else compiled for you

In Preamble 13 you split a program into several `.c` files, compiled each into an
**object file** (`.o`), and let the **linker** join them into one executable. A
**library** is simply a bundle of object files that someone else compiled, plus a
**header file** that declares the functions inside. You never edit a library. You
include its header so the compiler knows the function names and parameter types, and
you name the library on the link line so the linker can find the machine code.

The C standard describes this last step as translation phase 8: "All external object
and function references are resolved. Library components are linked to satisfy
external references to functions and objects not defined in the current translation"
`[C11 5.1.1.2]`.

### Static and dynamic libraries

There are two common kinds:

| Kind | File on Windows | What happens |
|------|-----------------|--------------|
| **Static library** | `libNAME.a` | The linker copies the needed object code *into* your `.exe`. The program runs on its own. |
| **Dynamic library** | `NAME.dll` (plus a small import library) | Your `.exe` only records the name of the DLL; Windows loads the DLL when the program starts. |

kDOOM uses the **static** raylib library, `libraylib.a`. That is why `kdoom.exe` runs
without a `raylib.dll` next to it.

### A header declares, a library defines

Remember the difference from Preamble 13:

- a **declaration** says a function exists and what it takes and returns;
- a **definition** is the function's body, the code that actually runs.

`raylib.h` contains declarations only (for the functions; it also defines types and
constants). The definitions are in raylib's `.c` files, already compiled into
`libraylib.a`. If you include the header but forget the library, the compiler is happy
but the linker is not. We tried exactly that while writing this book, compiling the
Try-it program of Preamble 17 without any `-L` or `-l` flags:

```
undefined reference to `SetConfigFlags'
undefined reference to `InitWindow'
undefined reference to `WindowShouldClose'
```

Each line means: "your code calls this function, the header promised it exists, but
no object file I was given contains its body."

## What raylib is

### In raylib's own words

The first lines of `raylib.h` describe the library `[raylib.h:3]` - `[raylib.h:11]`:

```c
*   raylib v5.5 - A simple and easy-to-use library to enjoy videogames programming (www.raylib.com)
*
*   FEATURES:
*       - NO external dependencies, all required libraries included with raylib
*       - Multiplatform: Windows, Linux, FreeBSD, OpenBSD, NetBSD, DragonFly,
*                        MacOS, Haiku, Android, Raspberry Pi, DRM native, HTML5.
*       - Written in plain C code (C99) in PascalCase/camelCase notation
*       - Hardware accelerated with OpenGL (1.1, 2.1, 3.3, 4.3, ES2, ES3 - choose at compile)
*       - Unique OpenGL abstraction layer (usable as standalone module): [rlgl]
```

Three phrases matter for kDOOM:

- **"NO external dependencies"**: everything raylib needs (window handling, OpenGL
  loading, audio) is shipped inside raylib's own source tree, so you install nothing
  else.
- **"plain C code"**: raylib is C, like kDOOM, so kDOOM can call it directly.
- **"PascalCase"**: raylib's function names start with a capital letter and capitalise
  each word: `InitWindow`, `IsKeyPressed`, `DrawTexturePro`. kDOOM's own names are all
  lower case with underscores (`wad_add`, `render_frame`), so in kDOOM's source you can
  tell at a glance which calls go to raylib.

The version is recorded as macros `[raylib.h:90]` - `[raylib.h:93]`:

```c
#define RAYLIB_VERSION_MAJOR 5
#define RAYLIB_VERSION_MINOR 5
#define RAYLIB_VERSION_PATCH 0
#define RAYLIB_VERSION  "5.5"
```

A **macro** is a name the preprocessor replaces with its text before compiling
`[C11 6.10.3]`, so `RAYLIB_VERSION` in your code becomes the string literal `"5.5"`.

### The modules

raylib is divided into **modules**. A module is one `.c` file in raylib's `src/` folder
that handles one area. These are the files in the raylib 5.5 `src/` folder that make up
the library:

| File | Module | What it does | Used by kDOOM? |
|------|--------|--------------|----------------|
| `rcore.c` | core | Window, frame timing, keyboard, mouse, files | Yes |
| `rshapes.c` | shapes | Lines, rectangles, circles | No (only in this book's examples) |
| `rtextures.c` | textures | `Image` and `Texture2D`: load, update, draw | Yes |
| `rtext.c` | text | Fonts and text drawing | No |
| `rmodels.c` | models | 3D meshes and models | No |
| `raudio.c` | audio | Audio device, sounds, music | Yes |
| `rglfw.c` | (platform) | Compiles the GLFW library into raylib | Yes, indirectly |
| `utils.c` | (helpers) | Logging and file helpers | Yes, indirectly |
| `rlgl.h` | rlgl | The OpenGL layer, compiled inside `rcore.c` | Yes, indirectly |

The header `raylib.h` groups its declarations by module with comments such as
`// Window and Graphics Device Functions (Module: core)` `[raylib.h:960]`,
`// Input Handling Functions (Module: core)` `[raylib.h:1169]`,
`// Basic Shapes Drawing Functions (Module: shapes)` `[raylib.h:1237]`,
`// Texture Loading and Drawing Functions (Module: textures)` `[raylib.h:1318]`,
`// Font Loading and Text Drawing Functions (Module: text)` `[raylib.h:1456]`,
`// Model 3d Loading and Drawing Functions (Module: models)` `[raylib.h:1549]` and
`// Audio Loading and Playing Functions (Module: audio)` `[raylib.h:1622]`.

You can see that the prebuilt library really contains these modules. The `ar` tool
(the archiver that ships with GCC) lists the object files inside a `.a` file:

```sh
ar t vendor/raylib-5.5_win64_mingw-w64/lib/libraylib.a
```

Output (checked for this book):

```
rcore.o
rshapes.o
rtextures.o
rtext.o
utils.o
rglfw.o
rmodels.o
raudio.o
```

One object file per module `.c` file. There is no `rlgl.o`, because `rlgl.h` is not
compiled on its own (see below).

### raylib.h: the single public header

Everything a raylib program needs is declared in one header, `raylib.h`. kDOOM includes
it in exactly the files that call raylib:

```c
#include "raylib.h"
```

That line appears in `src/main.c` `[kDOOM src/main.c:37]` and `src/sound.c`
`[kDOOM src/sound.c:32]`. No other kDOOM file talks to raylib. The renderer, the game
logic and the WAD reader never call raylib at all; they only fill arrays of bytes.

Every function in `raylib.h` is marked with `RLAPI`. For a static library on Windows
that macro is empty `[raylib.h:113]` - `[raylib.h:115]`:

```c
#ifndef RLAPI
    #define RLAPI       // Functions defined as 'extern' by default (implicit specifiers)
#endif
```

It only becomes `__declspec(dllimport)` or `__declspec(dllexport)` when raylib is used or
built as a DLL `[raylib.h:102]` - `[raylib.h:106]`. With the empty `RLAPI`, a
declaration like

```c
RLAPI void InitWindow(int width, int height, const char *title);  // Initialize window and OpenGL context
```

`[raylib.h:968]` is an ordinary C function declaration, which has external linkage by
default `[C11 6.2.2]`.

`raylib.h` also defines the small structs kDOOM uses, for example `Color`
`[raylib.h:247]` - `[raylib.h:252]`:

```c
typedef struct Color {
    unsigned char r;        // Color red value
    unsigned char g;        // Color green value
    unsigned char b;        // Color blue value
    unsigned char a;        // Color alpha value
} Color;
```

and named colours such as `BLACK` `[raylib.h:198]`:

```c
#define BLACK      CLITERAL(Color){ 0, 0, 0, 255 }         // Black
```

In C, `CLITERAL(type)` expands to `(type)` `[raylib.h:151]`, so `BLACK` becomes the
**compound literal** `(Color){ 0, 0, 0, 255 }` `[C11 6.5.2.5]`: an unnamed `Color` value
with red 0, green 0, blue 0 and alpha (opacity) 255.

`kDOOM` uses `Color`, `Rectangle`, `Vector2`, `Image`, `Texture2D`, `Wave` and `Sound`
from `raylib.h`. You will meet each in the next preambles.

### config.h: the feature switches

When raylib itself is compiled, each module includes `config.h`, for example
`#include "config.h"` in `rcore.c` `[rcore.c:102]`. `config.h` is a list of macros that
switch features on or off. The first group chooses the optional modules
`[config.h:31]` - `[config.h:39]`:

```c
//------------------------------------------------------------------------------------
// Module selection - Some modules could be avoided
// Mandatory modules: rcore, rlgl, utils
//------------------------------------------------------------------------------------
#define SUPPORT_MODULE_RSHAPES          1
#define SUPPORT_MODULE_RTEXTURES        1
#define SUPPORT_MODULE_RTEXT            1       // WARNING: It requires SUPPORT_MODULE_RTEXTURES to load sprite font textures
#define SUPPORT_MODULE_RMODELS          1
#define SUPPORT_MODULE_RAUDIO           1
```

So `rcore`, `rlgl` and `utils` are always there, and the other modules are optional.
Other switches turn on smaller features. Two of them change how the frame loop behaves
and come back in Preamble 17:

```c
// Use a partial-busy wait loop, in this case frame sleeps for most of the time, but then runs a busy loop at the end for accuracy
#define SUPPORT_PARTIALBUSY_WAIT_LOOP    1
```

`[config.h:59]` - `[config.h:60]`, and

```c
// Allow automatic screen capture of current screen pressing F12, defined in KeyCallback()
#define SUPPORT_SCREEN_CAPTURE          1
```

`[config.h:61]` - `[config.h:62]`. That second switch means every raylib program, kDOOM
included, saves a screenshot when you press F12 (the code is in `EndDrawing`,
`[rcore.c:961]` - `[rcore.c:997]`). The prebuilt library contains that feature: the
string `screenshot%03i.png` used at `[rcore.c:993]` is present in `libraylib.a`
(checked with `strings libraylib.a`).

The audio switches say what the audio device looks like `[config.h:256]` -
`[config.h:258]`:

```c
#define AUDIO_DEVICE_FORMAT    ma_format_f32    // Device output format (miniaudio: float-32bit)
#define AUDIO_DEVICE_CHANNELS              2    // Device output channels: stereo
#define AUDIO_DEVICE_SAMPLE_RATE           0    // Device sample rate (device default)
```

Preamble 20 explains these words.

You do not edit `config.h`: kDOOM uses the prebuilt library, which was compiled with
the settings already in it. The file is useful as documentation of what is switched on.

## How raylib reaches the hardware

raylib is a thin layer over three other pieces of software. Knowing them helps you read
raylib's log messages and its source.

```
           kDOOM (src/*.c)
                 |
            raylib.h API
   +-------------+--------------+
   |             |              |
 rcore.c     rtextures.c     raudio.c
   |             |              |
 GLFW        rlgl.h          miniaudio
 (window,    (OpenGL)        (sound card)
  input)
```

### The desktop platform: GLFW

The **platform layer** is the code that talks to the operating system: create a
window, receive key presses, swap the picture onto the screen. raylib 5.5 supports
several platforms and picks one with a macro when `rcore.c` is compiled
`[rcore.c:538]` - `[rcore.c:550]`:

```c
// Include platform-specific submodules
#if defined(PLATFORM_DESKTOP_GLFW)
    #include "platforms/rcore_desktop_glfw.c"
#elif defined(PLATFORM_DESKTOP_SDL)
    #include "platforms/rcore_desktop_sdl.c"
#elif defined(PLATFORM_DESKTOP_RGFW)
    #include "platforms/rcore_desktop_rgfw.c"
#elif defined(PLATFORM_WEB)
    #include "platforms/rcore_web.c"
#elif defined(PLATFORM_DRM)
    #include "platforms/rcore_drm.c"
#elif defined(PLATFORM_ANDROID)
    #include "platforms/rcore_android.c"
```

Note the unusual trick: a `.c` file is `#include`d into another `.c` file. `#include`
just pastes the named file's text in place `[C11 6.10.2]`, so the platform code becomes
part of `rcore.c` and is compiled into `rcore.o`.

The Windows desktop build uses `PLATFORM_DESKTOP_GLFW`. **GLFW** is a separate open
source library for creating windows and OpenGL contexts and reading input. raylib
compiles GLFW's own source files into itself through `rglfw.c`, whose header comment
says `[rglfw.c:3]` - `[rglfw.c:6]`:

```c
*   rglfw - raylib GLFW single file compilation
*
*   This file includes latest GLFW sources (https://github.com/glfw/glfw) to be compiled together
*   with raylib for all supported platforms, this way, no external dependencies are required.
```

and then includes GLFW's files one by one, for example `[rglfw.c:73]` - `[rglfw.c:78]`:

```c
#include "external/glfw/src/init.c"
#include "external/glfw/src/platform.c"
#include "external/glfw/src/context.c"
#include "external/glfw/src/monitor.c"
#include "external/glfw/src/window.c"
#include "external/glfw/src/input.c"
```

followed, on Windows (`#if defined(_WIN32) || defined(__CYGWIN__)` `[rglfw.c:81]`), by
the Win32 files such as `win32_window.c` `[rglfw.c:85]` and `wgl_context.c`
`[rglfw.c:89]`.

When you run any raylib program, its log shows which platform was compiled in. The
first lines printed by `InitWindow` come from `[rcore.c:606]` and `[rcore.c:609]`:

```
INFO: Initializing raylib 5.5
INFO: Platform backend: DESKTOP (GLFW)
```

### OpenGL through rlgl

**OpenGL** is a standard programming interface to the graphics card (the **GPU**,
graphics processing unit). raylib does not call OpenGL from every module. It puts the
OpenGL calls in one layer, `rlgl.h`, which describes itself as `[rlgl.h:3]` -
`[rlgl.h:7]`:

```c
*   rlgl v5.0 - A multi-OpenGL abstraction layer with an immediate-mode style API
*
*   DESCRIPTION:
*       An abstraction layer for multiple OpenGL versions (1.1, 2.1, 3.3 Core, 4.3 Core, ES 2.0)
*       that provides a pseudo-OpenGL 1.1 immediate-mode style API (rlVertex, rlTranslate, rlRotate...)
```

`rlgl.h` is a **single-header library**: the same file holds the declarations and,
when the macro `RLGL_IMPLEMENTATION` is defined before including it, the code. `rcore.c`
does exactly that `[rcore.c:113]` - `[rcore.c:114]`:

```c
#define RLGL_IMPLEMENTATION
#include "rlgl.h"                   // OpenGL abstraction layer to OpenGL 1.1, 3.3+ or ES2
```

That is why there is no `rlgl.o` in the archive: rlgl's code lives inside `rcore.o`.
If no OpenGL version is chosen, rlgl uses OpenGL 3.3 `[rlgl.h:151]` - `[rlgl.h:159]`:

```c
// Security check in case no GRAPHICS_API_OPENGL_* defined
#if !defined(GRAPHICS_API_OPENGL_11) && \
    !defined(GRAPHICS_API_OPENGL_21) && \
    !defined(GRAPHICS_API_OPENGL_33) && \
    !defined(GRAPHICS_API_OPENGL_43) && \
    !defined(GRAPHICS_API_OPENGL_ES2) && \
    !defined(GRAPHICS_API_OPENGL_ES3)
        #define GRAPHICS_API_OPENGL_33
#endif
```

On the machine used to test this book, raylib's log reported
`> Version:  3.3.0 - Build 32.0.101.7088`, an OpenGL 3.3 context. Your graphics card
name and driver build will be different.

kDOOM uses OpenGL for one thing only: to draw a single textured rectangle (the scaled
320x200 game picture) each frame. All the 3D drawing is done by kDOOM's own software
renderer, on the CPU, into an array of bytes.

### Audio through miniaudio

**miniaudio** is a single-header audio library that talks to the sound system of the
operating system. `raudio.c` turns some of its features off and then compiles it in
`[raudio.c:166]` - `[raudio.c:181]`:

```c
#define MA_NO_JACK
#define MA_NO_WAV
#define MA_NO_FLAC
#define MA_NO_MP3
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#define MA_NO_GENERATION

// Threading model: Default: [0] COINIT_MULTITHREADED: COM calls objects on any thread (free threading)
#define MA_COINIT_VALUE  2              // [2] COINIT_APARTMENTTHREADED: Each object has its own thread (apartment model)

#define MINIAUDIO_IMPLEMENTATION
//#define MA_DEBUG_OUTPUT
#include "external/miniaudio.h"         // Audio device initialization and management
#undef PlaySound                        // Win32 API: windows.h > mmsystem.h defines PlaySound macro
```

The same pattern as rlgl: define `MINIAUDIO_IMPLEMENTATION`, then include the header to
get the code. The last line is a small lesson in itself: Windows has its own
`PlaySound`, and raylib removes that macro so that raylib's `PlaySound` (the one kDOOM
calls) is not renamed by accident.

On Windows, miniaudio uses the WASAPI sound system. When the Try-it program of
Preamble 20 ran, raylib logged (from `[raudio.c:515]`):

```
INFO:     > Backend:       miniaudio | WASAPI
```

## The prebuilt package kDOOM uses

### What is in vendor/

raylib's authors publish ready-made builds for each platform with every release. kDOOM
keeps the Windows MinGW build in its `vendor/` folder (the word "vendor" is a common
name for third-party code a project carries with it):

```
vendor/raylib-5.5_win64_mingw-w64/
    CHANGELOG
    LICENSE
    README.md
    include/
        raylib.h
        raymath.h
        rlgl.h
    lib/
        libraylib.a
        libraylibdll.a
        raylib.dll
```

- `include/raylib.h` is the header. It is identical in content to `raylib.h` in the
  raylib 5.5 source (checked with `diff --strip-trailing-cr`; only the line endings
  differ), so every `[raylib.h:N]` citation in this book matches the file you compile
  against.
- `lib/libraylib.a` is the static library kDOOM links (about 2 MB).
- `lib/raylib.dll` and `lib/libraylibdll.a` are the dynamic version and its import
  library. kDOOM does not use them.
- `raymath.h` and `rlgl.h` are extra headers kDOOM does not include.

The name tells you what it was built for: raylib **5.5**, **win64** (64-bit Windows),
compiled with **mingw-w64** (the GCC toolchain for Windows you installed in Preamble 0).
The download location is listed in [`sources.md`](sources.md).

### The link line in the Makefile

Preamble 15 walked through kDOOM's `Makefile`. Here are the raylib parts again. First
the location, which you can override on the command line because of `?=`:

```make
# raylib location (Windows uses the MinGW release in vendor/)
RAYLIB ?= vendor/raylib-5.5_win64_mingw-w64
```

Then, inside the Windows branch:

```make
  INCLUDES := -I$(RAYLIB)/include
  LDFLAGS := -L$(RAYLIB)/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

and the rule that uses them:

```make
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) $(RES) -o $(BIN) $(LDFLAGS)
```

Token by token:

| Flag | Meaning |
|------|---------|
| `-Ivendor/raylib-5.5_win64_mingw-w64/include` | Also search this folder for `#include "..."` headers. This is how `#include "raylib.h"` finds the file. |
| `-Lvendor/raylib-5.5_win64_mingw-w64/lib` | Also search this folder for libraries. |
| `-lraylib` | Link `libraylib.a` (GCC adds the `lib` prefix and the `.a` suffix). |
| `-lopengl32` | The Windows OpenGL library. |
| `-lgdi32` | The Windows Graphics Device Interface library. |
| `-lwinmm` | The Windows multimedia library. |

Why the last three? Because raylib's own code calls Windows functions, and the linker
must find those too:

- **winmm**: raylib's timer setup calls `timeBeginPeriod(1)` `[rcore.c:3520]` (declared
  at `[rcore.c:164]`) to make sleeping more precise. Without `-lwinmm` the link fails;
  we tried it and got `undefined reference to '__imp_timeBeginPeriod'` and
  `'__imp_timeEndPeriod'`.
- **gdi32**: GLFW's Windows code calls GDI functions such as `ChoosePixelFormat` and
  `SetPixelFormat` `[raylib external/glfw/src/wgl_context.c:452]`. Without `-lgdi32` the
  link fails with undefined references such as `__imp_ChoosePixelFormat` and
  `__imp_CreateDIBSection`.
- **opengl32**: GLFW loads `opengl32.dll` itself at run time
  (`_glfwPlatformLoadModule("opengl32.dll")`,
  `[raylib external/glfw/src/wgl_context.c:415]`). In our test the program still linked
  without `-lopengl32`, but raylib's own Makefile lists all three for Windows,
  `LDLIBS = -static-libgcc -lopengl32 -lgdi32 -lwinmm` `[raylib src/Makefile:558]`, and
  kDOOM follows it.

Order matters on the GCC link line: a library is searched for the references that are
still missing at that point, so `-lraylib` comes first and the Windows libraries it
needs come after it.

On Linux and macOS the Makefile's other branch uses `LDFLAGS := -lraylib -lm`, linking
a raylib you installed system-wide plus the maths library.

## Try it

You will compile a program that prints the raylib version from the header, then look
inside the library.

1. Make a folder for experiments **outside** the kDOOM project, for example
   `C:\raylib-test`, and open PowerShell there.

2. Create `version.c` with this text:

   ```c
   #include "raylib.h"
   #include <stdio.h>

   int main(void) {
     printf("raylib version: %s\n", RAYLIB_VERSION);
     printf("major %d, minor %d, patch %d\n", RAYLIB_VERSION_MAJOR,
            RAYLIB_VERSION_MINOR, RAYLIB_VERSION_PATCH);
     return 0;
   }
   ```

3. Compile it. Replace `C:/Users/you/Desktop/kDOOM` with the place your kDOOM folder
   is:

   ```sh
   gcc -std=c11 -O2 version.c -o version.exe -I C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/include -L C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
   ```

4. Run it:

   ```sh
   ./version.exe
   ```

   Expected output (this is what the program printed when we built it):

   ```
   raylib version: 5.5
   major 5, minor 5, patch 0
   ```

5. Look at the size of `version.exe`. Ours was 60267 bytes, tiny compared with
   `libraylib.a` (2083558 bytes). The program uses only macros from the header and
   calls no raylib function, so the linker copied no raylib object file into it. A
   static library contributes only the object files that are actually needed.

6. List the modules inside the library:

   ```sh
   ar t C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/lib/libraylib.a
   ```

   You should see the eight object files listed earlier, from `rcore.o` to `raudio.o`.

7. Break the link on purpose: run the command from step 3 again for the Try-it program
   of Preamble 17 (or any program that calls `InitWindow`) but leave out `-lwinmm`.
   Read the `undefined reference` lines and match them with the explanation above.

## Checkpoint

You can now:

- say what a library, a header, a static library and a dynamic library are;
- name raylib's modules and the file each lives in;
- explain why kDOOM includes only `raylib.h`;
- describe what `config.h` controls and find a switch in it;
- explain the chain kDOOM -> raylib -> GLFW / rlgl (OpenGL) / miniaudio;
- read every flag of kDOOM's link line and say why it is there.

## Exercises

1. Which two kDOOM source files include `raylib.h`, and what does that tell you about
   the rest of the program?
2. `raylib.h` declares `RLAPI void InitWindow(...)`. What does `RLAPI` expand to when
   you link the static `libraylib.a` on Windows? Cite the line.
3. Why is there no `rlgl.o` in `libraylib.a`?
4. Write down what `BLACK` expands to after the preprocessor has run, in a C program.
5. You copy `kdoom.exe` to another Windows computer that has never had raylib
   installed. Does it need `raylib.dll`? Why?
6. A friend's link line is `gcc main.c -lgdi32 -lwinmm -lraylib`. Using what you
   learned about link order, predict what may go wrong.
7. Find the `config.h` switch that would remove the audio module. What would happen to
   kDOOM if raylib were built with it set to 0?
8. In `config.h`, find `MAX_KEYBOARD_KEYS`. What is its value and line?

## Answers

1. `src/main.c` (line 37) and `src/sound.c` (line 32). Only the entry point (window,
   input, presenting the picture) and the sound module use raylib; the WAD reader,
   renderer, game logic and status bar are pure C that only fill memory.
2. Nothing: `#define RLAPI` with an empty body `[raylib.h:114]`, because neither
   `BUILD_LIBTYPE_SHARED` nor `USE_LIBTYPE_SHARED` is defined `[raylib.h:102]` -
   `[raylib.h:106]`. The declaration is an ordinary external function declaration.
3. `rlgl.h` is a single-header library. Its code is compiled only where
   `RLGL_IMPLEMENTATION` is defined before including it, which is in `rcore.c`
   `[rcore.c:113]` - `[rcore.c:114]`. So the OpenGL layer is inside `rcore.o`.
4. `(Color){ 0, 0, 0, 255 }`: `CLITERAL(Color)` becomes `(Color)` in C
   `[raylib.h:151]`, giving a compound literal `[C11 6.5.2.5]`.
5. No. kDOOM links the static `libraylib.a`, so the raylib code it uses is copied into
   `kdoom.exe`. It still uses the Windows system DLLs (OpenGL, GDI, WinMM), which every
   Windows installation has.
6. GCC searches each library once, in order, for references that are missing at that
   point. When it reaches `-lgdi32` and `-lwinmm`, nothing needs them yet; when it
   reaches `-lraylib`, raylib's references to `timeBeginPeriod`, `ChoosePixelFormat` and
   others appear, but those libraries have already been passed. The likely result is
   `undefined reference` errors. Put `-lraylib` first.
7. `#define SUPPORT_MODULE_RAUDIO 1` at `[config.h:39]`. Without it, `raudio.c` would
   not provide `InitAudioDevice`, `PlaySound` and the rest, so linking `src/sound.c`
   would fail with undefined references (and `InitWindow` would log
   `> raudio:.... not loaded (optional)` `[rcore.c:652]`).
8. `#define MAX_KEYBOARD_KEYS 512` at `[config.h:80]`. `rcore.c` has a fallback
   definition with the same value at `[rcore.c:221]`.

> **Next:** [Preamble 17 - The Window and the Game Loop](preamble-17-the-window-and-the-game-loop.md)
