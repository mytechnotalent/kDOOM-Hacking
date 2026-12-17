# Preamble 1 - What Is a Computer?

> **Before you start:** [Preamble 0 - Setup](preamble-00-setup.md)
>
> **Goal:** know what the processor, memory, storage, files, programs and the
> operating system are, what compiling does, and what a game loop and "frames per
> second" mean, each tied to something kDOOM really does.

## Why this matters

Programming means giving exact instructions to a machine. You cannot give good
instructions to a machine you do not understand. You do not need to know how a chip
is built, but you do need a clear picture of a few parts: where a program's
instructions run, where its numbers live while it runs, where files are kept when the
power is off, and who decides which program gets to use the screen.

Every idea in this preamble shows up in kDOOM. When kDOOM starts, it reads a 4 MB file
from storage into memory, the processor runs millions of instructions to turn that
data into a picture, and the operating system shows the picture in a window, many
times a second. By the end of this preamble you will be able to describe that
sentence in detail.

## The parts of a computer

### The processor (CPU)

The **CPU** (central processing unit), or **processor**, is the chip that does the
work. It does a small number of very simple things, very fast:

- read a number from memory;
- add, subtract, multiply, divide or compare two numbers;
- write a number to memory;
- jump to a different instruction, possibly only if a comparison came out a certain
  way.

Each of these is one **instruction**. A program, as the CPU sees it, is a long list
of such instructions stored in memory as numbers. The CPU fetches one, does it,
fetches the next, and so on, billions of times per second. A modern CPU has several
**cores**, each able to run its own list of instructions at the same time; kDOOM's
game code runs on one.

The CPU only understands its own instruction set. A PC with an Intel or AMD chip uses
the **x86-64** instruction set (also written x86_64 or x64). That is why the GCC you
installed in Preamble 0 says `x86_64` in its version line: it produces x86-64
instructions.

### Memory (RAM)

**Memory**, or **RAM** (random access memory), is where a running program keeps its
instructions and its data. Think of it as a very long row of numbered boxes. Each box
holds one **byte** (a small number from 0 to 255; [Preamble 2](preamble-02-binary-and-hexadecimal.md)
explains why that range). The number of a box is its **address**. "Random access"
means the CPU can read any box directly by its address, as fast as any other.

RAM is fast but **volatile**: when the power goes off, everything in it is lost. A
typical PC today has 8 to 32 gigabytes of RAM, that is, billions of boxes.

kDOOM keeps all of its working data in memory. Two examples from `src/main.c`:

```c
// Packed RGBA framebuffer (g_fb_w * g_fb_h).
static uint32_t *fb = NULL;
```

`[kDOOM src/main.c:104-105]`. `SCREEN_W` is 320 and `SCREEN_H` is 200
`[kDOOM src/render.h:43-45]`, so `fb` is a row of 320 x 200 = 64000 bytes, one byte
per pixel of the game screen. `rgba` holds the same picture with four bytes per pixel
(red, green, blue and alpha; raylib's `Color` type is four `unsigned char`s,
`[raylib.h:247-252]`), so it takes 64000 x 4 = 256000 bytes. You will meet every
word in those lines (`static`, `uint8_t`, the square brackets) in later preambles.
For now: these are named regions of RAM.

### Storage

**Storage** is where data stays when the power is off: a solid state drive (SSD) or a
hard disk. It is much bigger than RAM but much slower to reach, and the CPU cannot
work on it directly. To use data from storage, a program first asks for it to be
**copied into memory**.

### Files and folders

Storage is organized into **files**. A file is a named sequence of bytes. The name
usually ends in an **extension** after a dot, which hints at what the bytes mean:
`.c` for C source text, `.exe` for a Windows program, `.wad` for Doom data. The
extension is only a hint; the bytes are what matter.

Files are grouped in **folders** (also called directories), and folders can contain
other folders. The full name of a file, including every folder above it, is its
**path**, for example `C:\Users\<you>\Desktop\kDOOM\wad\doom1.wad`. Paths are the
subject of [Preamble 3](preamble-03-the-terminal.md).

### kDOOM reads a 4 MB file into memory

`wad/doom1.wad` is 4196020 bytes long. One megabyte (MB) is 1048576 bytes
(1024 x 1024), so that is about 4.0 MB. When kDOOM starts it reads the whole file into
memory in one go. The function that does it is in `src/wad.c`:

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

`[kDOOM src/wad.c:63-72]`. In plain words:

1. `fopen` asks the operating system to open the file for reading (`"rb"`: read,
   binary).
2. `file_size` finds out how many bytes it has (4196020 for `doom1.wad`).
3. `malloc` asks for a block of memory that big (plus one spare byte).
4. `fread` copies the bytes from storage into that memory.
5. `fclose` tells the operating system kDOOM is done with the file.

After that, every map, picture and sound kDOOM uses is read straight from that block
of RAM, never from the disk again. Chapter 3 explains every token of this function.

### Programs

A **program** is a file whose bytes are CPU instructions plus some data, arranged in
a format the operating system knows how to load. On Windows that format is the
**PE** (Portable Executable) format and the files end in `.exe`. `kdoom.exe` is
1695232 bytes on the computer this book was checked on.

When you run a program, the operating system copies it from storage into memory and
tells the CPU to start at its first instruction. A program that is running is called
a **process**.

### The operating system

The **operating system** (OS) is the program that runs all the other programs. On
your PC it is Windows 11. It:

- loads programs into memory and starts them;
- shares the CPU between all running processes;
- owns the storage and lets programs read and write files by name;
- owns the screen, keyboard, mouse and speakers, and lets programs use them through
  windows and messages;
- keeps processes from damaging each other's memory.

A program never touches the hardware directly. When kDOOM opens a file, `fopen`
eventually asks Windows. When kDOOM opens a window, raylib asks Windows (through a
library called GLFW). When kDOOM ends, it hands a number, the **exit code**, back to
Windows: `main` returns `1` if the game could not start and `0` after a normal quit
`[kDOOM src/main.c:725-734]`. [Preamble 3](preamble-03-the-terminal.md) shows how to
see that number.

## Compiling

The CPU runs x86-64 instructions, but people write programs as text. A **programming
language** such as C is a precise way of writing instructions as text. The text is
called **source code** and lives in **source files** (`.c` and `.h` for C).

A **compiler** is a program that translates source code into CPU instructions.
"Compiling" is that translation. With GCC it happens in stages:

1. **Preprocessing.** Lines that start with `#`, such as `#include <stdio.h>`, are
   handled first. `#include` pastes the text of another file in place.
2. **Compiling proper.** Each `.c` file, with everything it included, is checked
   against the rules of the C language and translated to machine instructions. Any
   mistake is reported as an **error** (no program is made) or a **warning** (a
   program is made, but the compiler thinks something is suspicious).
3. **Linking.** The **linker** joins the translated pieces of all the `.c` files,
   plus any libraries (such as raylib's `libraylib.a`), into one program file.

kDOOM is 13 `.c` files and 12 `.h` files, 220224 bytes of text in all. One `gcc`
command compiles and links them into `kdoom.exe` (Preamble 0, Step 6). The source
code is for people; the `.exe` is for the CPU. You will run the compiler yourself in
[Preamble 4](preamble-04-your-first-c-program.md).

## The game loop

### Programs that run until you stop them

A simple program starts, does its job, and ends. A game cannot work like that: it
must keep running, reading the keyboard, moving monsters and drawing pictures, until
the player quits. It does this with a **game loop**: a short list of steps repeated
over and over. Each pass through the loop produces one picture, called a **frame**.

kDOOM's whole life fits in eight lines:

```c
int main(int argc, char **argv) {
  if (!start(argc, argv) || !open_window())
    return 1;
  while (!WindowShouldClose())
    frame();
  if (post_ready)
    UnloadShader(post_shader);
  UnloadTexture(tex), sound_close(), CloseWindow();
  free(fb);
  return 0;
}
```

`[kDOOM src/main.c:725-734]`. In plain words:

1. `start` reads the WAD files, the settings and the map. If that fails, give up and
   return 1.
2. `open_window` opens the window and the audio device.
3. **The loop:** as long as the window should not close, do one `frame`.
4. When the loop ends, free the screen texture, close the sound and the window, and
   return 0.

`WindowShouldClose` is a raylib function. raylib's header describes it as "Check if
application should close (KEY_ESCAPE pressed or windows close icon clicked)"
`[raylib.h:970]`; its desktop implementation returns a flag that raylib sets when one
of those things happens:

```c
bool WindowShouldClose(void)
{
    if (CORE.Window.ready) return CORE.Window.shouldClose;
    else return true;
}
```

`[raylib platforms/rcore_desktop_glfw.c:141-145]`. That is why Esc quits kDOOM.

### What one frame does

```c
static void frame(void) {
  sync_render_size();
  poll_keys();
  if (g_player.mo->health > 0)
    g_player.mo->angle -= GetMouseDelta().x * 0.003f;
  run_ticks(GetFrameTime());
  zoom_map();
  draw_world();
  present();
}
```

`[kDOOM src/main.c:714-723]`. Every game loop has the same three jobs, and you can see
them here:

1. **Input:** read the keyboard and mouse (`poll_keys`, `GetMouseDelta`).
2. **Update:** move the game world forward in time (`run_ticks`).
3. **Draw:** make a picture and show it (`draw_world`, `present`).

### Frames per second

**Frames per second (FPS)** is how many times per second the loop runs, that is, how
many pictures appear each second. Most monitors refresh 60 times per second (60 Hz;
**Hz**, hertz, means "times per second"). kDOOM asks for **vertical sync**, which
makes it wait for the monitor before showing each frame, with
`SetConfigFlags(FLAG_VSYNC_HINT)` `[kDOOM src/main.c:368]`; raylib's comment on that
flag is "Set to try enabling V-Sync on GPU" `[raylib.h:542]`. On a 60 Hz monitor
kDOOM therefore usually draws 60 frames per second, so one frame lasts about
1 / 60 = 0.0167 seconds.

### Ticks: game time at 35 per second

The original Doom does not move its world once per frame. It moves it in fixed steps
called **tics**, 35 per second:

```c
#define TICRATE		35
```

`[DOOM doomdef.h:122]`. kDOOM keeps the same rate so monsters, doors and weapons
behave at the original speed:

```c
// Game logic rate in ticks per second (same as the original).
#define TICRATE 35
```

`[kDOOM src/game.h:40-41]`. One tick lasts 1 / 35 = 0.0286 seconds, which is longer
than a 60 Hz frame. So some frames contain no tick and some contain one. kDOOM keeps
a running total of "time not yet simulated" in a variable named `acc` and runs a tick
each time a whole tick's worth has built up:

```c
static void run_ticks(float dt) {
  for (acc += fminf(dt, 0.25f); acc >= 1.0f / TICRATE; acc -= 1.0f / TICRATE) {
```

`[kDOOM src/main.c:616-617]`. `dt` is the length of the last frame in seconds, which
comes from raylib's `GetFrameTime`, "Get time in seconds for last frame drawn (delta
time)" `[raylib.h:1075]`, implemented as `return (float)CORE.Time.frame;`
`[rcore.c:1696-1699]`. The `0.25f` caps a very long frame (for example while you drag
the window) at a quarter of a second, so the game never tries to catch up on minutes
of ticks at once. The `Try it` below runs this idea by itself.

Because pictures (60 per second) and ticks (35 per second) are not in step, kDOOM
draws the camera part of the way between the last two ticks. That is called
**interpolation**, and it is what `camera` in `src/main.c` does (Chapter 34).

## Putting it together: one second of kDOOM

1. Windows has loaded `kdoom.exe` from storage into RAM and the CPU is running it.
2. Earlier, `read_file` copied 4196020 bytes of `doom1.wad` from storage into RAM.
3. About 60 times this second, the CPU runs `frame`: it reads the keys, runs a tick
   when one is due (35 times this second in total), draws the 3D view into the
   64000-byte `fb`, converts it into the 256000-byte `rgba`, and hands it to raylib.
4. raylib passes the picture to the graphics card through Windows, and the monitor
   shows it.
5. When you press Esc, `WindowShouldClose` returns true, the loop ends, `main`
   returns 0, and Windows frees all the memory the process used.

## Try it

You have not learned C yet, so type these programs exactly as shown; the next
preambles explain every part. They show two ideas from this preamble: a program
asking the operating system for a file's size, and a game loop running fixed 35 Hz
ticks inside 60 Hz frames.

1. In PowerShell, make a practice folder inside your kDOOM folder and go into it:

   ```sh
   cd C:\Users\<you>\Desktop\kDOOM
   mkdir practice
   cd practice
   ```

2. Open Notepad, type this program, and save it as `size.c` in the `practice`
   folder. (In Notepad's Save dialog, set "Save as type" to "All files" so it does
   not become `size.c.txt`.)

   ```c
   #include <stdio.h>

   int main(void) {
     FILE *f = fopen("../wad/doom1.wad", "rb");
     if (!f) {
       printf("cannot open ../wad/doom1.wad\n");
       return 1;
     }
     fseek(f, 0, SEEK_END);
     long size = ftell(f);
     fclose(f);
     printf("doom1.wad is %ld bytes\n", size);
     printf("that is %.2f megabytes (1 MB = 1048576 bytes)\n", size / 1048576.0);
     return 0;
   }
   ```

   `../wad/doom1.wad` means "go up one folder, then into `wad`". Compile and run it:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic size.c -o size.exe
   .\size.exe
   ```

   Output:

   ```text
   doom1.wad is 4196020 bytes
   that is 4.00 megabytes (1 MB = 1048576 bytes)
   ```

3. Save this as `loop.c`. It is a tiny game loop: six frames of 1/60 second, running
   a 35 Hz tick whenever enough time has built up, the same way kDOOM's `run_ticks`
   does.

   ```c
   #include <stdio.h>

   int main(void) {
     float acc = 0.0f;
     int tics = 0;
     for (int frame = 1; frame <= 6; ++frame) {
       acc += 1.0f / 60.0f;
       while (acc >= 1.0f / 35.0f) {
         acc -= 1.0f / 35.0f;
         ++tics;
       }
       printf("frame %d: tics so far = %d\n", frame, tics);
     }
     return 0;
   }
   ```

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic loop.c -o loop.exe
   .\loop.exe
   ```

   Output:

   ```text
   frame 1: tics so far = 0
   frame 2: tics so far = 1
   frame 3: tics so far = 1
   frame 4: tics so far = 2
   frame 5: tics so far = 2
   frame 6: tics so far = 3
   ```

   After 6 frames (6/60 = 0.1 second), 3 ticks have run (3/35 = 0.0857 second), and
   the rest, 0.0143 second, waits in `acc` for the next frame. Over one whole second
   this gives 60 frames and 35 ticks.

4. Run `size.exe` from a folder where `../wad/doom1.wad` does not exist, for example
   your user folder: `cd $HOME` then `C:\Users\<you>\Desktop\kDOOM\practice\size.exe`.
   It prints `cannot open ../wad/doom1.wad`: `fopen` asked Windows for the file, and
   Windows said there is no such file.

## Checkpoint

You can now:

- say what the CPU, RAM and storage each do, and why data must be copied from
  storage into RAM before a program can use it;
- explain files, folders, extensions and paths in one sentence each;
- describe what the operating system does for a program like kDOOM;
- name the three stages of compiling: preprocessing, compiling, linking;
- describe a game loop (input, update, draw) and point to kDOOM's in
  `src/main.c`;
- explain the difference between kDOOM's frames (usually 60 per second) and ticks
  (always 35 per second).

## Exercises

1. `fb` holds one byte per pixel of a 320 x 200 screen. How many bytes is that? How
   many bytes would a 640 x 400 screen need?
2. `doom1.wad` is 4196020 bytes. How many kilobytes (1 KB = 1024 bytes) is that,
   rounded down?
3. Which is lost when you switch off the computer: what is in RAM, or what is in
   storage?
4. In kDOOM's `frame` function, which line does the "update" job of the game loop?
5. At 35 ticks per second, how many ticks happen in 2 minutes? How many frames does
   a 60 Hz monitor show in the same time?
6. kDOOM's `run_ticks` caps the frame time at 0.25 seconds. If `acc` was 0 before
   the call, at most how many ticks can one call run? (Use 0.25 / (1/35).)
7. What does `main` return to Windows when no IWAD can be found?

## Answers

1. 320 x 200 = 64000 bytes. 640 x 400 = 256000 bytes (four times as many).
2. 4196020 / 1024 = 4097.67..., so 4097 KB.
3. RAM is volatile and loses its contents. Storage keeps them.
4. `run_ticks(GetFrameTime());` `[kDOOM src/main.c:719]`: it moves the game forward
   by as many ticks as the elapsed time allows.
5. 2 minutes is 120 seconds: 120 x 35 = 4200 ticks, and 120 x 60 = 7200 frames.
6. 0.25 x 35 = 8.75, so 8 whole ticks; the remaining 0.75 of a tick stays in `acc`
   for the next frame. (If `acc` already held almost a whole tick from the frame
   before, one more can fit: 9.)
7. `1`, from `return 1;` after `start` fails `[kDOOM src/main.c:726-727]`.

> **Next:** [Preamble 2 - Binary and Hexadecimal](preamble-02-binary-and-hexadecimal.md)
