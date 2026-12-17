# Appendix 9 - Debugging

> **Part of:** the appendices, after [Appendix 8 - The Code Style](appendix-08-code-style.md)
>
> **Purpose:** the tools and habits for finding out why a program does the wrong thing: compiler warnings, printf debugging, the gdb debugger, the common crashes, raylib's log output and hex dumps of WAD files.

## What debugging is

A **bug** is a mistake in a program that makes it do something other than what you
meant. **Debugging** is finding the mistake. It is almost never solved by staring at
the code. It is solved by collecting **evidence**: what the program actually did,
where, and with which values.

This appendix covers six tools, from the cheapest to the most powerful:

1. Compiler warnings - the compiler points at suspicious lines before you run.
2. printf debugging - print values while the program runs.
3. A debug build - compile so that a debugger can map machine code back to your lines.
4. gdb - stop the program anywhere and look at every variable.
5. raylib's log - the `INFO:` lines raylib prints about the window, textures and audio.
6. Hex dumps - look at the raw bytes of a WAD file.

Every output shown below was produced on the author's Windows 11 machine with the
WinLibs toolchain, `gcc 16.1.0` and `GNU gdb 17.2`.

## 1. Compiler warnings

### The flags kDOOM uses

The Makefile compiles with these flags, `Makefile` line 19:

```make
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES
```

- `-Wall` turns on a large set of warnings about code that is legal but probably
  wrong.
- `-Wextra` turns on more of them.
- `-Wpedantic` warns about anything that is not strict ISO C (here C11, because of
  `-std=c11`).

A **warning** does not stop the build; an **error** does. But a warning very often
marks a real bug. kDOOM compiles with **zero** warnings under these flags; keep it
that way, so that any new warning is noticed at once.

### A real example

This small program has two bugs. Save it as `warn.c`:

```c
#include <stdio.h>

int main(void) {
  int lumps;
  unsigned int size = 10;
  if (size < -1)
    printf("never\n");
  printf("%d\n", lumps);
  return 0;
}
```

Compile it with the kDOOM warning flags:

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic warn.c -o warn.exe
```

Real output:

```
warn.c: In function 'main':
warn.c:6:12: warning: comparison of integer expressions of different signedness: 'unsigned int' and 'int' [-Wsign-compare]
    6 |   if (size < -1)
      |            ^
warn.c:8:3: warning: 'lumps' is used uninitialized [-Wuninitialized]
    8 |   printf("%d\n", lumps);
      |   ^~~~~~~~~~~~~~~~~~~~~
warn.c:4:7: note: 'lumps' was declared here
    4 |   int lumps;
      |       ^~~~~
```

How to read a warning: `warn.c:6:12` is file, line, column. Then the message. The name
in square brackets is the flag that enabled it. Then the line itself with a `^` under
the exact spot.

- **Line 6.** `-1` is converted to `unsigned int` before the comparison (the usual
  arithmetic conversions, `[C11 6.3.1.8]`), which makes it the largest unsigned
  value. So `size < -1` is true for almost every `size` - not what anyone means.
- **Line 8.** `lumps` was never given a value. A local variable that is not
  initialized has an **indeterminate** value `[C11 6.7.9]` (paragraph 10): it can
  print anything.

### Turning warnings into errors

Add `-Werror` to make every warning stop the build. This is a good way to keep a
project at zero warnings:

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror warn.c -o warn.exe
```

## 2. printf debugging

The simplest debugger is a print statement: add a line that prints the values you
care about, rebuild, run, read.

### Print to stderr, not stdout

C programs start with three streams: standard input, standard output (`stdout`, used
by `printf`) and standard error (`stderr`). The C standard says: "As initially opened,
the standard error stream is not fully buffered; the standard input and standard
output streams are fully buffered if and only if the stream can be determined not to
refer to an interactive device" `[C11 7.21.3]` (paragraph 7).

**Buffered** means the text is collected in memory and written later, in blocks. If
the program crashes before the buffer is written, the text is lost. Proof: this
program prints a line and then crashes (`crash.c`):

```c
#include <stdio.h>

typedef struct {
  int health; // Hit points.
} mobj_t;

int main(void) {
  mobj_t *mo = NULL;
  printf("before\n");
  mo->health = 100;
  printf("after\n");
  return 0;
}
```

Run from Git Bash, the only output is the shell's own report, a line that ends in:

```
Segmentation fault         ./crash.exe
```

The word `before` never appears, because `stdout` was not an interactive device here
(the shell captured it) and its buffer died with the program. Use `stderr` for debug
prints:

```c
fprintf(stderr, "before\n");
```

kDOOM already does this for its own error messages. `src/main.c` lines 127-130:

```c
static bool fail(const char *msg) {
  fprintf(stderr, "kdoom: %s\n", msg);
  return false;
}
```

### A debug print in kDOOM

To see which map loads and how many things it has, you could add one line to
`load_map` in `src/game.c` (after `if (!map_load(name)) return false;`):

```c
  fprintf(stderr, "load_map %s: %d things\n", name, g_map.num_things);
```

`game.c` already includes `<stdio.h>`. Rebuild with `make` and run. Two rules:

- Print the **values**, not just "got here": `name`, counts, coordinates, indexes.
- **Remove** the line when you are done. It makes `load_map` 9 lines long, which
  breaks the 8-line rule (Appendix 8), and the checker script will tell you so.

## 3. A debug build: -g -O0

The normal build uses `-O2`: the compiler **optimizes**, moving and merging code so
it runs faster. A debugger then has trouble showing your lines and variables, because
some of them no longer exist as written. For debugging, build with:

- `-g` - store **debug information** (which machine instruction came from which source
  line, and where each variable lives) in the executable.
- `-O0` - no optimization: each line becomes its own instructions, in order.

The simplest way is a separate executable, so the normal `kdoom.exe` is left alone.
From the kDOOM folder on Windows:

```sh
gcc -std=c11 -g -O0 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include src/*.c -o kdoom_dbg.exe -Lvendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

This is the same command the Makefile runs (Makefile line 59), with `-g -O0` instead of
`-O2`, without the icon resource, and with a different output name. It builds with no
warnings.

You can also let Make do it by overriding variables on the command line. A dry run
(`-n` prints the commands without running them) shows what would happen:

```sh
make -n CFLAGS="-std=c11 -g -O0 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES" BIN=kdoom_dbg.exe
```

Real output (one long line):

```
gcc -std=c11 -g -O0 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES -Ivendor/raylib-5.5_win64_mingw-w64/include src/automap.c src/game.c src/gfx.c src/hud.c src/info.c src/main.c src/map.c src/mobj.c src/player.c src/render.c src/sound.c src/spec.c src/wad.c kdoom.res -o kdoom_dbg.exe -Lvendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

## 4. gdb, the GNU debugger

A **debugger** runs your program under its control. You can stop it at any line (a
**breakpoint**), run it one line at a time, print any variable, and see the chain of
function calls that led to the current line (the **backtrace**).

### Is gdb installed?

The WinLibs package that provides `gcc` also contains `gdb`. Check:

```sh
gdb --version
```

Real output on the author's machine (first line):

```
GNU gdb (GDB for MinGW-W64 x86_64, built by Brecht Sanders, r2) 17.2
```

If the command is not found, your WinLibs download did not include it; on Linux
install the `gdb` package.

### The commands you need

| Command | Short | What it does |
|---------|-------|--------------|
| `gdb --args prog.exe a b` | | start gdb with `prog.exe` and its arguments `a b` |
| `break wad_add` | `b` | stop when the function `wad_add` is entered |
| `break src/wad.c:120` | `b` | stop at line 120 of `wad.c` |
| `run` | `r` | start the program |
| `next` | `n` | run the current line, stepping over function calls |
| `step` | `s` | run the current line, stepping into function calls |
| `finish` | | run until the current function returns |
| `continue` | `c` | run until the next breakpoint |
| `print size` | `p` | print a variable or any C expression |
| `x/12xb buf` | | examine memory: 12 units, hex, bytes, starting at `buf` |
| `backtrace` | `bt` | show the chain of calls that led here |
| `info locals` | | print every local variable of the current function |
| `quit` | `q` | leave gdb |

### A real session with kDOOM

With `kdoom_dbg.exe` built as above, from the kDOOM folder:

```sh
gdb --args kdoom_dbg.exe -iwad wad/doom1.wad
```

At the `(gdb)` prompt, type `break wad_add`, then `run`, then the other commands. The
session below was produced in one go with gdb's batch mode, which runs each `-ex`
command in turn:

```sh
gdb -q -batch -ex "break wad_add" -ex "run" -ex "bt" -ex "print path" -ex "next" -ex "next" -ex "next" -ex "print size" -ex "x/12xb buf" -ex "kill" --args kdoom_dbg.exe -iwad wad/doom1.wad
```

Its real output, with each command shown after a `(gdb)` prompt as it would appear
when typed (gdb's thread messages left out):

```
Breakpoint 1 at 0x140010e66: file src/wad.c, line 118.

Thread 1 hit Breakpoint 1, wad_add (path=0x7dec90 "wad/doom1.wad") at src/wad.c:118
118	  long size = 0;
(gdb) bt
#0  wad_add (path=0x7dec90 "wad/doom1.wad") at src/wad.c:118
#1  0x00007ff6b37b4293 in load_iwad (argc=3, argv=0x7e1e60) at src/main.c:116
#2  0x00007ff6b37b492a in start (argc=3, argv=0x7e1e60) at src/main.c:248
#3  0x00007ff6b37b560f in main (argc=3, argv=0x7e1e60) at src/main.c:428
(gdb) print path
$1 = 0x7dec90 "wad/doom1.wad"
(gdb) next
119	  uint8_t *buf = read_file(path, &size);
(gdb) next
120	  if (!buf || size < 12 || memcmp(buf + 1, "WAD", 3) != 0)
(gdb) next
122	  if (wad_i32(buf + 4) < 0 || wad_i32(buf + 8) + wad_i32(buf + 4) * 16L > size)
(gdb) print size
$2 = 4196020
(gdb) x/12xb buf
0x2674040:	0x49	0x57	0x41	0x44	0xf0	0x04	0x00	0x00
0x2674048:	0xb4	0xb7	0x3f	0x00
(gdb) kill
```

What it shows:

- The breakpoint stopped at the first line of `wad_add`, `src/wad.c` line 118.
- The backtrace reads bottom to top: `main` (main.c:428) called `start` (main.c:248),
  which called `load_iwad` (main.c:116), which called `wad_add`.
- `size` is 4196020: `read_file` read the whole 4 MB `doom1.wad`.
- The first 12 bytes of the file are the WAD header: `IWAD`, then the lump count
  `0x000004f0` = 1264, then the directory offset `0x003fb7b4` = 4175796 (section 6
  decodes them).
- Line 121 (`return false;`) was skipped: the header check passed.
- Typed at the prompt, `kill` first asks `Kill the program being debugged? (y or n)`;
  answer `y`.

The addresses (`0x7dec90` and so on) differ on every machine and every run.

A raylib program runs normally under gdb: after `continue`, the kDOOM window opens and
the game plays. Close the window or type `kill` to end it.

## 5. Common crashes

### Dereferencing a NULL pointer

`NULL` is a pointer that points to nothing. Reading or writing through it is
undefined behaviour: "If an invalid value has been assigned to the pointer, the
behavior of the unary * operator is undefined" `[C11 6.5.3.2]` (paragraph 4), and
footnote 102 lists a null pointer as such an invalid value. `p->m` is `(*p).m`
`[C11 6.5.2.3]`, so `mo->health` with `mo == NULL` is exactly this case. On Windows
and Linux the operating system stops the program.

What you see with `crash.c` (above):

- In Git Bash: `Segmentation fault` and exit status 139.
- In PowerShell: nothing is printed, and `$LASTEXITCODE` is `-1073741819`. Written in
  hexadecimal as an unsigned 32-bit number that is `0xC0000005`, the Windows code for
  an access violation.
- kDOOM's window simply disappears.

Find the line with gdb. Build with `-g -O0`, then:

```sh
gdb -batch -ex run -ex bt -ex "print mo" crash.exe
```

Real output:

```
Thread 1 received signal SIGSEGV, Segmentation fault.
0x00007ff7ca681788 in main () at crash.c:10
10	  mo->health = 100;
#0  0x00007ff7ca681788 in main () at crash.c:10
$1 = (mobj_t *) 0x0
```

`-batch` runs the `-ex` commands one by one and exits. gdb names the exact line, and
`print mo` shows the pointer is `0x0`, the null pointer.

Where this can happen in kDOOM: every function that returns a pointer or `NULL` -
`wad_map_lump` (`src/wad.c` lines 146-151), `info_find` (`src/info.h`, "definition or
NULL if the type is unknown") - and every pointer field that may be empty, such as
`l->back` for a one-sided line. kDOOM checks these before use, for example
`return !l->back || (l->flags & ML_SECRET) ? RED : step_color(l);` in
`src/automap.c` line 116, which tests `l->back` before `step_color` reads through it.
When you add code, check the same way.

### Reading or writing outside an array

C does not check array indexes. Going past the end is undefined behaviour
`[C11 6.5.6]` (paragraph 8: if the result does not point into the array or one past
its end, "the behavior is undefined"). Usually the program does not crash: it reads
or overwrites whatever lies next in memory. `oob.c`:

```c
#include <stdio.h>

int main(void) {
  int ammo[4] = {50, 0, 0, 0};
  int i = 4;
  printf("ammo[%d] = %d\n", i, ammo[i]);
  return 0;
}
```

Built with `-g -O0` and run, real output:

```
ammo[4] = 53
```

No crash, no warning, a wrong value. This is the worst kind of bug, because it shows
up later and somewhere else.

GCC can add a check to every array access whose size it knows. On WinLibs the full
AddressSanitizer (`-fsanitize=address`) does not link (`cannot find -lasan`), but the
bounds check with the "trap" mode works without a runtime library:

```sh
gcc -std=c11 -g -O0 -Wall -fsanitize=bounds -fsanitize-trap=all oob.c -o oobt.exe
```

Now the program stops at the bad access (`Illegal instruction`, exit status 132 in Git
Bash), and gdb names the line:

```
Thread 1 received signal SIGILL, Illegal instruction.
0x00007ff7a72b179c in main () at oob.c:6
6	  printf("ammo[%d] = %d\n", i, ammo[i]);
```

In kDOOM, the risky places are where an index comes from WAD data: a linedef's
sidedef number, a sector number, a patch number in a texture. A damaged or hand-made
WAD can contain any value there.

### Using a variable that was never set

Shown in section 1: `-Wall` catches the simple cases (`-Wuninitialized`). A value read
from such a variable is indeterminate `[C11 6.7.9]`.

### Using memory after free

After `free(p)`, the memory may be reused for something else. Using `p` afterwards is
undefined. kDOOM's own habit is to set the pointer to `NULL` in the same statement, as
in `src/wad.c` line 70:

```c
    buf = (free(buf), NULL);
```

## 6. raylib's log: the INFO lines

### Where they come from

Every raylib program prints lines that start with `INFO:`. They come from one
function, `TraceLog`, declared at `[raylib.h:1100]`:

```c
RLAPI void TraceLog(int logLevel, const char *text, ...);         // Show trace log messages (LOG_DEBUG, LOG_INFO, LOG_WARNING, LOG_ERROR...)
```

and implemented in `utils.c`. The key lines, `[utils.c:105]` to `[utils.c:155]`
(Android part left out):

```c
void TraceLog(int logType, const char *text, ...)
{
#if defined(SUPPORT_TRACELOG)
    // Message has level below current threshold, don't emit
    if (logType < logTypeLevel) return;
```

```c
    switch (logType)
    {
        case LOG_TRACE: strcpy(buffer, "TRACE: "); break;
        case LOG_DEBUG: strcpy(buffer, "DEBUG: "); break;
        case LOG_INFO: strcpy(buffer, "INFO: "); break;
        case LOG_WARNING: strcpy(buffer, "WARNING: "); break;
        case LOG_ERROR: strcpy(buffer, "ERROR: "); break;
        case LOG_FATAL: strcpy(buffer, "FATAL: "); break;
        default: break;
    }

    unsigned int textSize = (unsigned int)strlen(text);
    memcpy(buffer + strlen(buffer), text, (textSize < (MAX_TRACELOG_MSG_LENGTH - 12))? textSize : (MAX_TRACELOG_MSG_LENGTH - 12));
    strcat(buffer, "\n");
    vprintf(buffer, args);
    fflush(stdout);
```

```c
    if (logType == LOG_FATAL) exit(EXIT_FAILURE);  // If fatal logging, exit program
```

What this tells you:

- Each message gets a prefix (`INFO: `, `WARNING: `, ...) and a newline, and is printed
  to **stdout** with `vprintf`, then `fflush(stdout)` writes it out at once. So raylib
  lines are not lost in a crash, unlike plain `printf` lines (section 2).
- A message is shown only if its level is at least `logTypeLevel`, which starts as
  `LOG_INFO` (`static int logTypeLevel = LOG_INFO;` `[utils.c:62]`). The levels, in
  order, are `LOG_ALL`, `LOG_TRACE`, `LOG_DEBUG`, `LOG_INFO`, `LOG_WARNING`,
  `LOG_ERROR`, `LOG_FATAL`, `LOG_NONE` `[raylib.h:563]` to `[raylib.h:570]`. So by
  default you see INFO, WARNING, ERROR and FATAL lines.
- `LOG_FATAL` ends the program.
- The whole function is compiled only if `SUPPORT_TRACELOG` is defined; `config.h`
  defines it `[config.h:269]`.
- Inside raylib, the calls are written `TRACELOG(...)`, a macro for `TraceLog`
  `[utils.h:36]`.

`SetTraceLogLevel` changes the threshold, `[raylib.h:1101]`, implemented at
`[utils.c:102]`:

```c
void SetTraceLogLevel(int logType) { logTypeLevel = logType; }
```

kDOOM calls neither `TraceLog` nor `SetTraceLogLevel` (a search of `src/` finds
neither), so it shows raylib's default INFO output. To silence it you could call
`SetTraceLogLevel(LOG_WARNING)` before `InitWindow`; to see more, use `LOG_DEBUG`
(the DEBUG messages also need raylib built with `SUPPORT_TRACELOG_DEBUG`, which is
commented out at `[config.h:270]`).

### What kDOOM's log says

Real output of the first seconds of `kdoom.exe -iwad wad/doom1.wad -warp 1 1` (the
display, GPU and audio lines depend on the machine):

```
INFO: Initializing raylib 5.5
INFO: Platform backend: DESKTOP (GLFW)
INFO: Supported raylib modules:
INFO:     > rcore:..... loaded (mandatory)
INFO:     > rlgl:...... loaded (mandatory)
INFO:     > rshapes:... loaded (optional)
INFO:     > rtextures:. loaded (optional)
INFO:     > rtext:..... loaded (optional)
INFO:     > rmodels:... loaded (optional)
INFO:     > raudio:.... loaded (optional)
INFO: DISPLAY: Trying to enable VSYNC
INFO: DISPLAY: Device initialized successfully
INFO:     > Display size: 3456 x 2160
INFO:     > Screen size:  2304 x 1728
INFO:     > Render size:  2304 x 1728
INFO:     > Viewport offsets: 0, 0
INFO: GLAD: OpenGL extensions loaded successfully
INFO: GL: Supported extensions count: 247
INFO: GL: OpenGL device information:
INFO:     > Vendor:   Intel
INFO:     > Renderer: Intel(R) Iris(R) Xe Graphics
INFO:     > Version:  3.3.0 - Build 32.0.101.7088
INFO:     > GLSL:     3.30 - Build 32.0.101.7088
INFO: GL: VAO extension detected, VAO functions loaded successfully
INFO: GL: NPOT textures extension detected, full NPOT textures supported
INFO: GL: DXT compressed textures supported
INFO: GL: ETC2/EAC compressed textures supported
INFO: PLATFORM: DESKTOP (GLFW - Win32): Initialized successfully
INFO: TEXTURE: [ID 1] Texture loaded successfully (1x1 | R8G8B8A8 | 1 mipmaps)
INFO: TEXTURE: [ID 1] Default texture loaded successfully
INFO: SHADER: [ID 1] Vertex shader compiled successfully
INFO: SHADER: [ID 2] Fragment shader compiled successfully
INFO: SHADER: [ID 3] Program shader loaded successfully
INFO: SHADER: [ID 3] Default shader loaded successfully
INFO: RLGL: Render batch vertex buffers loaded successfully in RAM (CPU)
INFO: RLGL: Render batch vertex buffers loaded successfully in VRAM (GPU)
INFO: RLGL: Default OpenGL state initialized successfully
INFO: TEXTURE: [ID 2] Texture loaded successfully (128x128 | GRAY_ALPHA | 1 mipmaps)
INFO: FONT: Default font loaded successfully (224 glyphs)
INFO: SYSTEM: Working Directory: C:\Users\Kevin\Desktop\kDOOM
INFO: AUDIO: Device initialized successfully
INFO:     > Backend:       miniaudio | WASAPI
INFO:     > Format:        32-bit IEEE Floating Point -> 32-bit IEEE Floating Point
INFO:     > Channels:      2 -> 2
INFO:     > Sample rate:   48000 -> 48000
INFO:     > Periods size:  1440
INFO: TEXTURE: [ID 3] Texture loaded successfully (320x200 | R8G8B8A8 | 1 mipmaps)
```

Match the lines to kDOOM's `open_window`, `src/main.c` lines 368-559:

```c
static void make_texture(void) {
  if (tex.id > 0)
    UnloadTexture(tex);
  Image img = GenImageColor(g_fb_w, g_fb_h, BLACK);
  tex = LoadTextureFromImage(img);
  UnloadImage(img);
  SetTextureFilter(tex, cfg_filter > 0 ? TEXTURE_FILTER_BILINEAR
                                       : TEXTURE_FILTER_POINT);
}

/**
 * @brief Largest 4:3 rectangle centered in the window
 *
 * @return destination rectangle
 */
static Rectangle fit_rect(void) {
  float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
  float w = sh <= 0.0f || sw / sh <= 4.0f / 3.0f ? sw : sh * 4.0f / 3.0f;
  float h = w * 0.75f;
  return (Rectangle){(sw - w) / 2, (sh - h) / 2, w, h};
}

/**
 * @brief Compute the internal render resolution in pixels
 *
 * @param w receives width
 * @param h receives height
 */
static void render_target(int *w, int *h) {
  float sw = (float)GetRenderWidth(), sh = (float)GetRenderHeight();
  float fw = sh <= 0.0f || sw / sh <= 4.0f / 3.0f ? sw : sh * 4.0f / 3.0f;
  float scale = vid_scale > 0.0f ? vid_scale : 1.0f;
  int ew = vid_set_w >= 16 && vid_set_h >= 10 ? vid_set_w : 0;
  *w = ew ? ew : (int)lroundf(fw * scale);
  *h = ew ? vid_set_h : (int)lroundf(*w * (float)SCREEN_H / SCREEN_W);
  *w = *w < 16 ? 16 : *w > MAX_RES ? MAX_RES : *w;
  *h = *h < 10 ? 10 : *h > MAX_RES ? MAX_RES : *h;
}

/**
 * @brief Allocate the framebuffer, RGBA upload buffer and GPU texture
 *
 * @param w width in pixels
 * @param h height in pixels
 * @return true on success
 */
static bool resize_frame(int w, int h) {
  if (w < 1 || h < 2 || w > MAX_RES || h > MAX_RES)
    return false;
  uint32_t *nf = malloc(sizeof(uint32_t) * (size_t)w * h);
  if (!nf || !render_resize(w, h))
    return free(nf), false;
  free(fb), fb = nf, make_texture();
  return true;
}

/**
 * @brief Resize the render target when the window or settings change
 *
 * @return true on success
 */
static bool sync_render_size(void) {
  int w, h;
  if (GetScreenWidth() < 1 || GetScreenHeight() < 1)
    return true;
  render_target(&w, &h);
  return (fb && w == g_fb_w && h == g_fb_h) || resize_frame(w, h);
}

// Post-processing vertex shader matching raylib's default vertex layout.
static const char *post_vs =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec4 vertexColor;\n"
    "out vec2 fragTexCoord;\n"
    "out vec4 fragColor;\n"
    "uniform mat4 mvp;\n"
    "void main() {\n"
    "  fragTexCoord = vertexTexCoord;\n"
    "  fragColor = vertexColor;\n"
    "  gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

// Post-processing fragment shader: FXAA, depth-based AO and bloom.
static const char *post_fs =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform float bloomStrength;\n"
    "uniform float aoStrength;\n"
    "uniform float fxaaStrength;\n"
    "uniform float pixelScale;\n"
    "float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }\n"
    "vec3 fxaaSample(vec2 uv, vec2 texel) {\n"
    "  vec3 rgbM = texture(texture0, uv).rgb;\n"
    "  float d = texture(texture0, uv).a;\n"
    "  if (d <= 0.0 || fxaaStrength <= 0.0) return rgbM;\n"
    "  vec2 lo = texel * 1.0;\n"
    "  vec3 rgbNW = texture(texture0, uv + vec2(-lo.x, -lo.y)).rgb;\n"
    "  vec3 rgbNE = texture(texture0, uv + vec2( lo.x, -lo.y)).rgb;\n"
    "  vec3 rgbSW = texture(texture0, uv + vec2(-lo.x,  lo.y)).rgb;\n"
    "  vec3 rgbSE = texture(texture0, uv + vec2( lo.x,  lo.y)).rgb;\n"
    "  float lM = luma(rgbM), lNW = luma(rgbNW), lNE = luma(rgbNE);\n"
    "  float lSW = luma(rgbSW), lSE = luma(rgbSE);\n"
    "  float lMin = min(lM, min(min(lNW, lNE), min(lSW, lSE)));\n"
    "  float lMax = max(lM, max(max(lNW, lNE), max(lSW, lSE)));\n"
    "  if (lMax - lMin < max(0.0312, lMax * 0.125)) return rgbM;\n"
    "  vec2 dir = vec2(-((lNW + lNE) - (lSW + lSE)),\n"
    "                  ((lNW + lSW) - (lNE + lSE)));\n"
    "  float reduce = max((lNW + lNE + lSW + lSE) * 0.0625, 0.0078125);\n"
    "  float inv = 1.0 / (min(abs(dir.x), abs(dir.y)) + reduce);\n"
    "  dir = clamp(dir * inv, vec2(-8.0), vec2(8.0)) * texel;\n"
    "  vec3 rgbA = 0.5 * (texture(texture0, uv + dir * (1.0 / 3.0 - 0.5)).rgb +\n"
    "                     texture(texture0, uv + dir * (2.0 / 3.0 - 0.5)).rgb);\n"
    "  vec3 rgbB = rgbA * 0.5 + 0.25 *\n"
    "      (texture(texture0, uv + dir * -0.5).rgb +\n"
    "       texture(texture0, uv + dir * 0.5).rgb);\n"
    "  float lB = luma(rgbB);\n"
```

- Everything from `Initializing raylib 5.5` (`[rcore.c:606]`) to
  `SYSTEM: Working Directory` (`[rcore.c:718]`) is printed by `InitWindow`, which
  runs from `[rcore.c:604]` to `[rcore.c:719]`.
  `DISPLAY: Trying to enable VSYNC` appears because kDOOM set `FLAG_VSYNC_HINT`
  first (`[raylib platforms/rcore_desktop_glfw.c:1557]` to
  `[raylib platforms/rcore_desktop_glfw.c:1561]`). `Screen size: 2304 x 1728` is the
  `width` and `height` from `kdoom.cfg`. Textures 1 and 2 and the font are raylib's
  own defaults.
- `AUDIO: Device initialized successfully` (`[raudio.c:514]`) comes from
  `InitAudioDevice`, called by `sound_init` (`src/sound.c` line 104).
- `TEXTURE: [ID 3] ... (320x200 | R8G8B8A8 ...)` is kDOOM's own screen texture from
  `LoadTextureFromImage`: 320 by 200 pixels, 4 bytes per pixel. The message is printed
  by `rlLoadTexture` `[rlgl.h:3323]`.

How to use the log:

- If the log stops early, the crash happened in the step after the last line.
- A `WARNING:` line is raylib telling you something failed but it carried on (for
  example `FILEIO: [%s] Failed to open file`, `[utils.c:237]`).
- kDOOM's own messages start with `kdoom:` and go to stderr, so they are easy to tell
  apart. With a missing WAD (real output, exit status 1, no window opened):

```
kdoom: no IWAD found, put doom.wad or doom1.wad in wad/
```

To keep the log for later, redirect it to a file:

```sh
kdoom.exe -iwad wad/doom1.wad > log.txt 2>&1
```

`>` sends stdout to `log.txt`; `2>&1` sends stderr (stream 2) to the same place.

## 7. Checking a WAD with a hex dump

When a map will not load, look at the bytes. A **hex dump** prints a file's bytes in
hexadecimal, 16 per line, with the offset (position in the file) on the left.

### The tools

In Git Bash, `xxd` (and `od`) are available:

```sh
xxd -l 12 wad/doom1.wad
```

`-l 12` means "only the first 12 bytes". Real output:

```
00000000: 4957 4144 f004 0000 b4b7 3f00            IWAD......?.
```

`xxd` groups bytes in pairs: `4957` is the two bytes `49 57`. The right column shows
each byte as a character, or `.` if it is not printable.

In PowerShell, use `Format-Hex`:

```sh
Format-Hex -Path wad\doom1.wad -Count 16
```

Its `Bytes` column for the first line reads:

```
49 57 41 44 F0 04 00 00 B4 B7 3F 00 00 00 00 1F
```

### Decoding the header

The WAD header is three fields, from `[DOOM w_wad.h:38]` to `[DOOM w_wad.h:40]`:

```c
    char		identification[4];		
    int			numlumps;
    int			infotableofs;
```

| Offset | Bytes | Field | Value |
|--------|-------|-------|-------|
| 0 | `49 57 41 44` | `identification` | ASCII `I W A D` |
| 4 | `f0 04 00 00` | `numlumps` | little-endian `0x000004f0` = 1264 |
| 8 | `b4 b7 3f 00` | `infotableofs` | little-endian `0x003fb7b4` = 4175796 |

**Little-endian** means the lowest byte comes first: `f0 04 00 00` is
`0xf0 + 0x04 * 256 = 240 + 1024 = 1264`.

kDOOM checks exactly these fields in `wad_add`, `src/wad.c` lines 120-124:

```c
  if (!buf || size < 12 || memcmp(buf + 1, "WAD", 3) != 0)
    return false;
  if (wad_i32(buf + 4) < 0 || wad_i32(buf + 8) + wad_i32(buf + 4) * 16L > size)
    return false;
  add_lumps(buf, wad_i32(buf + 4), wad_i32(buf + 8));
```

The checks, with `doom1.wad`'s numbers:

- At least 12 bytes, and bytes 1-3 are `WAD` (so `IWAD` and `PWAD` both pass).
- `numlumps` is not negative: 1264.
- The directory fits in the file: `4175796 + 1264 * 16 = 4196020`, which is not
  greater than the file size 4196020. The directory ends exactly at the end of the
  file.

If `wad_add` fails, look at these 12 bytes first. A file that does not start with
`IWAD` or `PWAD` is not a WAD (perhaps a ZIP archive or a PK3).

### Decoding a directory entry

Each directory entry is 16 bytes, `[DOOM w_wad.h:47]` to `[DOOM w_wad.h:49]`:

```c
    int			filepos;
    int			size;
    char		name[8];
```

Jump to the directory offset with `-s` (seek):

```sh
xxd -s 4175796 -l 48 wad/doom1.wad
```

Real output:

```
003fb7b4: 0c00 0000 002a 0000 504c 4159 5041 4c00  .....*..PLAYPAL.
003fb7c4: 0c2a 0000 0022 0000 434f 4c4f 524d 4150  .*..."..COLORMAP
003fb7d4: 0c4c 0000 a00f 0000 454e 444f 4f4d 0000  .L......ENDOOM..
```

The first entry: `filepos` = `0c 00 00 00` = 12, `size` = `00 2a 00 00` =
`0x2a00` = 10752, name `PLAYPAL` padded with one zero byte. 10752 = 14 x 768: 14
palettes of 256 colours x 3 bytes. The second entry, `COLORMAP`, starts at
`0x2a0c` = 10764 = 12 + 10752, right after `PLAYPAL`. kDOOM reads each entry in
`set_lump` (`src/wad.c` lines 81-86).

For your own PWAD from a map editor, do the same: read the header, jump to
the directory, and check that the map marker (for example `MAP01` or `E1M1`) is
followed by `THINGS`, `LINEDEFS`, `SIDEDEFS`, `VERTEXES` and the other map lumps
(Appendix 3). kDOOM looks for them only within the 11 lumps after the marker
(`wad_map_lump`, `src/wad.c` line 147).

## A debugging checklist

1. Read **every** compiler warning. Fix it or understand exactly why it is harmless.
2. Reproduce the bug: find the shortest way to make it happen every time.
3. Read the log: the last raylib `INFO:` line and any `kdoom:` line.
4. Form a guess, then test it with one `fprintf(stderr, ...)` or one gdb breakpoint.
5. If it crashes: build with `-g -O0`, run under gdb, `bt`, `print` the pointers.
6. If it is data: hex dump the WAD.
7. Fix one thing at a time, rebuild, and run again.
8. Remove every debug print and run the style checker (Appendix 8).

> **Next:** [Appendix 10 - Troubleshooting](appendix-10-troubleshooting.md)
