# Appendix 13 - Exercises Index

> **Part of:** the appendices, after [Appendix 12 - Sources](appendix-12-sources.md)
>
> **Purpose:** every exercise in the book in one place, with a link to the chapter
> that holds it and its answer.

Every preamble and build chapter ends with **Exercises** and **Answers**. This index
lists each exercise by its first sentence, so you can find practice on a topic or
revise a chapter before moving on. Follow the link to read the full exercise and its
answer.

The book has **452 exercises** in 59 preambles and chapters.


## Preambles

### [Preamble 0 - Setup](preamble-00-setup.md)

1. After building, run `make` twice more. What does Make print the second time, and why does it not run GCC again?
2. Open `src\wad.c` in Notepad, add a blank line at the very end, save it, and run `make`. What happens and why?
3. Run the game on E1M5 at skill 3 using `.\kdoom.exe` directly. What do you type?
4. `make run` uses the variables `IWAD` and `MAP` (Makefile lines 29-30). Using `README.md` as a guide, what would you type to make `make run` start E1M2?
5. Rename `vendor` to `vendor-off` and run `make clean` then `make`. Read the first error. Which file can GCC not find?
6. On Linux, what is the name of the program `make` produces, and which two libraries does it link?

### [Preamble 1 - What Is a Computer?](preamble-01-what-is-a-computer.md)

1. `fb` holds one byte per pixel of a 320 x 200 screen. How many bytes is that?
2. `doom1.wad` is 4196020 bytes. How many kilobytes (1 KB = 1024 bytes) is that, rounded down?
3. Which is lost when you switch off the computer: what is in RAM, or what is in storage?
4. In kDOOM's `frame` function, which line does the "update" job of the game loop?
5. At 35 ticks per second, how many ticks happen in 2 minutes?
6. kDOOM's `run_ticks` caps the frame time at 0.25 seconds. If `acc` was 0 before the call, at most how many ticks can one call run?
7. What does `main` return to Windows when no IWAD can be found?

### [Preamble 2 - Binary and Hexadecimal](preamble-02-binary-and-hexadecimal.md)

1. Convert binary 11001000 to decimal and to hex.
2. Convert decimal 200 to hex, and 0x7FFF to decimal.
3. What is -1 as a 16-bit two's complement number, in hex?
4. What is the signed 8-bit value of the byte `0x80`?
5. A 32-bit little-endian number is stored as the bytes `00 2A 00 00`. What is it in decimal?
6. Write the four bytes, in file order, that store the number 4196020 as a little-endian 32-bit value.
7. A PWAD's header begins with which four bytes, in hex?
8. What does `0x8001 & 0x7FFF` give?

### [Preamble 3 - The Terminal](preamble-03-the-terminal.md)

1. You are in `C:\Users\<you>\Desktop\kDOOM\src`.
2. Write the Git Bash form of the path `C:\Users\<you>\Desktop\kDOOM\wad`.
3. How many arguments does `kdoom.exe -iwad wad/doom.wad -file mymap.wad -warp 1 1 -skill 4` receive, not counting the program name?
4. Typing `kdoom` (with no `.\`) in the kDOOM folder fails in PowerShell. Why?
5. You changed PATH in Windows settings, but `gcc` is still "not recognized" in the PowerShell window you had open. What is the fix?
6. What exit code does `.\status.exe OK` (capital letters) give, and why?
7. kDOOM is started with `-skill` as the very last argument and nothing after it. Look at `arg_int` above: what skill does it use, and why?

### [Preamble 4 - Your First C Program](preamble-04-your-first-c-program.md)

1. Change `hello.c` to print two lines, `Hello, kDOOM!` and `E1M1`, using one `printf` call.
2. What does `printf("%d-%d\n", 7, 42);` print?
3. Which `printf` call prints `MAP09` from the number 9?
4. Remove the `\n` from `hello.c`, compile and run it. What changes?
5. Change `return 0;` in `hello.c` to `return 3;`. What does `$LASTEXITCODE` show after running it?
6. Delete the closing `}` of `main` in `hello.c` and compile with the kDOOM options. What does the error say?
7. Why does kDOOM's `Makefile` use `-Wall -Wextra -Wpedantic` and not just `-Wall`?

### [Preamble 5 - Variables and Types](preamble-05-variables-and-types.md)

1. Which type would you use for: (a) a palette index, (b) a Doom map x coordinate read from a WAD, (c) the player's angle in radians, (d) whether the automap is shown?
2. What is `17 / 5`?
3. What value does `uint8_t x = 300;` store?
4. What does `(int)-0.5f` give?
5. `int nums[10];` What is `sizeof(nums)` with 4-byte `int`s?
6. Why does kDOOM write `0.2f` and not `0.2`?
7. In `hud.c`, what pain level does `(100 - health) * 5 / 101` give for 1 health?
8. Why is `unsigned` acceptable for `sprite_hash` when `int` would not be?

### [Preamble 6 - Operators and Expressions](preamble-06-operators-and-expressions.md)

1. What are `-13 / 4` and `-13 % 4`?
2. Doom light level 255: what is `255 >> 4`?
3. `int keys = 0;` Write the statements that give key 0 and key 2 (flags `1 << 0` and `1 << 2`). What is `keys` then?
4. What is the value of `clampi(15, 0, 15)`?
5. In `if (mo->tics < 0 // --mo->tics > 0) return;`, what happens to `mo->tics` when it is 3?
6. What does `return fclose(f), buf;` return, and is `fclose` called?
7. Rewrite `x = x * 2;` with a compound assignment, and `x = x + 1;` in two other ways.
8. Why does `wad_i16` not need to cast `p[1]` to a wider type before `<< 8`, while `wad_i32` casts every byte to `uint32_t`?

### [Preamble 7 - Control Flow](preamble-07-control-flow.md)

1. How many times does `patch_pixel` run in `render_patch` for a picture 16 wide and 16 high?
2. Rewrite `for (int i = 0; i < 3; ++i) printf("%d\n", i);` as a `while` loop.
3. In `warp`, what map name does `-warp 07` give when the IWAD is `doom2.wad` (default map `MAP01`)?
4. What does this print?
5. Why does `wad_find` loop from `num_lumps - 1` down to 0 and not from 0 up?
6. Rewrite this loop without `break`, the kDOOM way, by moving the test into the condition: ```c int found = -1; for (int i = 0; i < n; ++i) { if (list[i] == want) { found = i; break; } } ```
7. In `skill.c`, what is printed for skill 1 if you add `break;` after `printf("half damage, ");`?

### [Preamble 8 - Functions](preamble-08-functions.md)

1. Write a function `int clamp_light(int light)` that returns `light` limited to 0 to 255, using `?
2. Which of these are declarations only, and which are definitions?
3. A file `a.c` defines `static int helper(void)`, and `b.c` also defines `static int helper(void)`. Do they clash when linked together?
4. What is printed by this program?
5. Write a recursive function `int count_leaves(int n)` for the `child` table in `bsp.c` that returns how many subsectors are below `n`. What does `count_leaves(2)` return?
6. In `render_node`, what happens on the very first call if `open_cols` is already 0?
7. Why does `map_subsector` use a `while` loop while `render_node` uses recursion?

### [Preamble 9 - Arrays and Strings](preamble-09-arrays-and-strings.md)

1. An array is declared `float speeds[12];`. A `float` is 4 bytes. What is `sizeof(speeds)`, what is the last valid index, and what is `sizeof(speeds) / sizeof(speeds[0])`?
2. In kDOOM's 320 x 200 framebuffer, what is the index of the pixel at x = 10, y = 3?
3. A wall texture is 64 pixels wide and 128 pixels high, stored column-major. What is the index in `px` of the pixel at x = 2, y = 5?
4. Write down the 9 bytes (as numbers) that `wad_name` writes into `out` for the input `"sky1"` (followed by a zero byte).
5. Why does `wad_name` test `i < 8` before it tests `in[i]` in the first loop?
6. `wad_find` in `src/wad.c` compares names with `memcmp(lumps[i].name, key, 9)`. Why is comparing 9 bytes with `memcmp` safe here, when `memcmp` does not stop at a zero?
7. Write a program that declares `char name[] = "TROOA1";`, prints `sizeof(name)` and `strlen(name)`, then changes `name[4]` to `'B'` and prints the name.
8. Using `strncmp`, write an `if` that is true when a `char *n` starts with `"E1"`.

### [Preamble 10 - Pointers](preamble-10-pointers.md)

1. After `int a = 5; int *p = &a; *p = *p * 2;`, what is `a`?
2. `post` points at a post whose bytes start `03 04 00`. How many pixels does the post have, which rows do they go to, and how many bytes does `post += post[1] + 4` move?
3. Given `int nums[4] = {10, 20, 30, 40}; int *p = nums + 1;`, what are `*p`, `p[2]` and `*(p - 1)`?
4. Why does `lump_t` declare `const uint8_t *data;` rather than `uint8_t *data;`?
5. Write the declaration of a function pointer type `think_fn` for functions that take a `mobj_t *` and return nothing, in the style of `src/mobj.c` line 50.
6. In `src/spec.c` line 1072, `actions[e->kind](l, NULL, e->fast);` passes `NULL` for the sector.
7. Write a function `void clamp_health(int *h)` that sets `*h` to 200 if it is greater than 200, and a `main` that tests it.
8. What does `gfx_sprite` do with its `flip` argument, and why can it not simply `return` the flip value as well?

### [Preamble 11 - Structs, Enums and Typedef](preamble-11-structs-enums-typedef.md)

1. What values do `A`, `B`, `C` and `D` have in `enum { A, B = 10, C, D = B };`?
2. A monster has `flags == 147`. Which `MF_*` flags are set?
3. Write the expression that is true when a line `l` has `ML_SECRET` set but not `ML_DONTDRAW`.
4. Why does `src/mobj.h` write `typedef struct mobj_s { ... } mobj_t;` with a tag, when `src/map.h` writes `typedef struct { ... } vertex_t;` without one?
5. Rewrite `anims[num_anims++] = (anim_t){a, b, flat, speed > 0 ?
6. In `lights[18]` (`src/spec.c` lines 1172-1176), what is `lights[5]` and why?
7. Write a `typedef struct` called `button_t` with an `int *tex` and an `int timer`, then write the statement that stores a button for texture slot `t` with a timer of 35 into `buttons[i]` using a compound literal.
8. `flags` is 19. What is `flags & ~MF_COUNTKILL`?

### [Preamble 12 - Memory](preamble-12-memory.md)

1. For each, give the storage duration: (a) `num_lumps` in `src/wad.c` line 39; (b) `i` in `for (int i = 0; ...)` in `wad_find`; (c) the bytes `read_file` returns; (d) the unnamed `anim_t` made by `(anim_t){...}` inside ...
2. `malloc(10 * sizeof(int))` and `calloc(10, sizeof(int))` both give room for 10 `int`s. What is the difference?
3. Write a `realloc` line that grows `int *ids` from `n` to `n + 5` elements.
4. After `lumps = realloc(lumps, ...)` in `add_lumps`, a pointer `const lump_t *l` obtained earlier from `wad_lump(3)` may be invalid. Why?
5. What is wrong with this function, and how does kDOOM's style avoid it?
6. Why can `free_map` call `free(g_map.verts)` on the first map, before any map was ever loaded?
7. kDOOM's `pic_alloc` allocates `w * h + 1` bytes, not `w * h`. What would `calloc(0, 1)` return for a 0 x 0 picture, and why does the `+ 1` avoid the question?
8. A function is called once per frame and does `int *tmp = malloc(1024);` but never frees it. How much memory has leaked after one minute at 60 frames per second?

### [Preamble 13 - Many Files](preamble-13-many-files.md)

1. In which file and on which line is `g_tic` defined, and in which header is it declared?
2. What would happen if `src/wad.c` declared `lumps` without `static`, and another file also had a file-scope variable `lumps` with external linkage?
3. A beginner puts `int g_count = 0;` in `count.h` and includes it from `a.c` and `b.c`. Which error appears, and from which tool?
4. Why do kDOOM headers wrap their contents in `#ifdef __cplusplus extern "C" { ...` when kDOOM is written in C?
5. You build kDOOM and get `undefined reference to 'gfx_init'`.
6. Which of these belong in a header: (a) `typedef struct { float x, y; } vertex_t;`, (b) `map_t g_map;`, (c) `bool map_load(const char *name);`, (d) the body of `map_load`, (e) `#define SCREEN_W 320`?
7. Why does the Makefile put `-lraylib -lopengl32 -lgdi32 -lwinmm` at the end of the command instead of the start?
8. `nm wad.o` shows `U memcmp` at `-O0` but not at `-O2`. Where did the call go?

### [Preamble 14 - The Standard Library](preamble-14-the-standard-library.md)

1. List the `<stdio.h>` functions kDOOM calls, then the `<stdlib.h>` ones, and check that the per-header counts add up to the 35 in the table.
2. What does `snprintf(out, 9, "MAP%02d", 123 % 100)` write into `out`, and what does it return?
3. What does `sscanf(" skill=3", " %15[a-z] = %d", key, &v)` return, and what are `key` and `v`?
4. `atoi("12abc")` and `atoi("abc12")`: what does each return?
5. What do `floorf(-0.5f)`, `ceilf(-0.5f)`, `roundf(-0.5f)` and `(int)-0.5f` give?
6. In which quadrant is the angle `atan2f(-1, -1)`, and what is its value in degrees?
7. Why does kDOOM write `toupper((unsigned char)in[i])` and not `toupper(in[i])`?
8. Write a comparator for `qsort` that sorts an array of `float` from largest to smallest.

### [Preamble 15 - Make](preamble-15-make.md)

1. You edit `src/render.h` and run `make`. Which rule's recipe runs, and why?
2. What does `make -n run MAP=E1M5` print in the kDOOM folder?
3. Why is `RES` empty in the non-Windows branch, and what would go wrong on Linux if it were `kdoom.res`?
4. What would `make clean` do on Windows if the `SHELL := cmd.exe` line were removed and make chose a Unix-style shell from Git Bash?
5. A user has an environment variable `RAYLIB=D:/libs/raylib`. Which raylib does `make` use, and why?
6. Add a target `debug` to your score Makefile that builds `score_debug.exe` with `-O0 -g` instead of `-O2`. Should it be in `.PHONY`?
7. What does `-O coff` mean in the `windres` command, and why can `kdoom.res` then be given to `gcc` like a source file?
8. Why does `all` come before every other rule in the file?

### [Preamble 16 - What Is raylib?](preamble-16-what-is-raylib.md)

1. Which two kDOOM source files include `raylib.h`, and what does that tell you about the rest of the program?
2. `raylib.h` declares `RLAPI void InitWindow(...)`. What does `RLAPI` expand to when you link the static `libraylib.a` on Windows?
3. Why is there no `rlgl.o` in `libraylib.a`?
4. Write down what `BLACK` expands to after the preprocessor has run, in a C program.
5. You copy `kdoom.exe` to another Windows computer that has never had raylib installed. Does it need `raylib.dll`?
6. A friend's link line is `gcc main.c -lgdi32 -lwinmm -lraylib`.
7. Find the `config.h` switch that would remove the audio module. What would happen to kDOOM if raylib were built with it set to 0?
8. In `config.h`, find `MAX_KEYBOARD_KEYS`. What is its value and line?

### [Preamble 17 - The Window and the Game Loop](preamble-17-the-window-and-the-game-loop.md)

1. What does `WindowShouldClose` return if it is called before `InitWindow`?
2. A frame takes 0.1 s (10 frames per second). Starting from `acc = 0`, how many tics does `run_ticks` run in that frame and what is left in `acc`?
3. The game freezes for 3 seconds while Windows does something. How many tics does the next `run_ticks` call run, and why not 105?
4. In kDOOM, why does `GetFrameTime()` called inside `frame()` describe the previous frame?
5. The player was at y = -200 before the last tic and is at y = -180 now; `acc` is 0.02 s. Where is the camera drawn?
6. Why would `SetConfigFlags(FLAG_VSYNC_HINT)` placed *after* `InitWindow` not turn on V-Sync?
7. Name the raylib function that actually shows the new picture on the GLFW platform, and the GLFW call inside it.

### [Preamble 18 - Input](preamble-18-input.md)

1. You hold Shift for 2 seconds at 60 frames per second. Roughly how many frames return true for `IsKeyDown(KEY_LEFT_SHIFT)`, and how many for `IsKeyPressed(KEY_LEFT_SHIFT)`?
2. What does `IsKeyDown(0)` return, and why?
3. A player holds both A and D. What is `c.side` in `read_input`?
4. What value does `KEY_ZERO + 7` have, and which key is it?
5. Why does kDOOM read the mouse delta every frame rather than inside `read_input`?
6. Suppose `poll_keys` used `latch_use = IsKeyPressed(KEY_E);` (plain `=` instead of `/=`). Using the table in "The same example with a latch", what goes wrong?
7. Why is the automap toggle not latched?
8. In which raylib function is `previousKeyState` updated, and what calls it?

### [Preamble 19 - Images and Textures](preamble-19-images-and-textures.md)

1. In a 320 x 200 picture stored row by row, which element is the pixel at x = 100, y = 50?
2. How many bytes does `UpdateTexture` read from kDOOM's `rgba` array each frame?
3. Why does kDOOM call `UnloadImage(img)` straight after `LoadTextureFromImage`?
4. Using the first palette bytes shown above, what `Color` does `convert` produce for a framebuffer byte of 3?
5. Compute `fit_rect()` for a 1280 x 1024 window.
6. What would go wrong if kDOOM passed its byte array `fb` to `UpdateTexture` instead of `rgba`?
7. Why does each game pixel look like a sharp block rather than a blur when kDOOM's window is large?

### [Preamble 20 - Sound](preamble-20-sound.md)

1. `DSITEMUP` in `doom1.wad` starts with `03 00 11 2b d7 08 00 00` and is 2271 bytes long.
2. Why must kDOOM never call `UnloadWave` on the `Wave` it builds in `load_sfx`?
3. An imp fires three fireballs in quick succession, all within 0.3 seconds, and the sound lasts 0.5 seconds. How many overlapping copies can kDOOM play?
4. With volume 1.0 and pan 0.25, compute the left and right levels used by the mixer.
5. A barrel explodes 900 units from the player. What volume does `sound_play` set?
6. What does `SetSoundPan(v, 1.7f)` do?
7. What happens if the audio device fails to open?

### [Preamble 21 - Maths for a 3D Game](preamble-21-maths-for-a-3d-game.md)

1. Convert 225 degrees to radians and to BAM (hex).
2. A player at (0, 0) faces 30 degrees and walks 10 units. Where is she?
3. What does `atan2f(-1.0f, 0.0f)` return, in radians and degrees?
4. Compute the length of (-6, 8) and the dot product of (-6, 8) with (1, 0). What does the sign of the dot product say?
5. A partition starts at (64, 64) with direction (0, 128) (pointing north). Which side does `map_node_side` return for the point (0, 100)?
6. Using `map_cross`, does a path from (0, 0) moving (0, 100) cross the wall from (-20, 30) to (20, 30)?
7. The eye is at (0, 0) facing north (a = 90 degrees). Where on the 320-pixel screen does the vertex (-40, 200) appear?
8. Why is `HW` both the focal length and the centre column, and what field of view does that give?

### [Preamble 22 - What Is Doom?](preamble-22-what-is-doom.md)

1. A WAD starts with `50 57 41 44 0b 00 00 00 40 1f 00 00`. What kind of WAD is it, how many lumps does it have, and where is the directory?
2. A directory entry is `9c 1b 01 00 64 05 00 00 54 48 49 4e 47 53 00 00`.
3. A map's LINEDEFS lump is 1386 bytes. How many linedefs does it have?
4. Two WADs are loaded: `doom1.wad`, then `mymap.wad`, which also contains a lump named `E1M1`. Which E1M1 is played, and which line of the id source explains why?
5. A pixel has palette index 100 and lies in a sector with light level 31 (of the 32 levels). How does Doom find its colour, in words?
6. In a node's `children[2]`, the value 0x8005 appears. What does it mean?
7. Why can't kDOOM play a map saved with a GL or UDMF node builder?
8. A thing has `options = 4`. On which skill levels does it appear?

### [Preamble 23 - The Code Style](preamble-23-the-code-style.md)

1. You create `src/fx.c` and `src/fx.h`.
2. Why does the `extern "C"` wrapper have no effect when GCC compiles kDOOM as C?
3. In `src/wad.c`, `wad_find` has no Doxygen block above its definition, but `read_file` does. Why?
4. Is `g_` used for the variable `acc` in `main.c`?
5. Rewrite this body in kDOOM style (at most 8 lines, no blank lines or comments): ```c static int sign(int v) { // negative if (v < 0) { return -1; } // positive if (v > 0) { return 1; } return 0; } ```
6. What three facts does the name `spec_tick` tell you before you open any file?
7. Which C rule makes `return fclose(f), buf;` return `buf` and not the result of `fclose`?


## Build chapters

### [Chapter 1 - The Project Skeleton](chapter-01-the-project-skeleton.md)

1. Without running it, write the command `make run IWAD=wad/doom2.wad MAP=7` would run on Windows.
2. Remove `-D_USE_MATH_DEFINES` from a copy of the compile command from `Try it` step 2 (do not edit the `Makefile`) and run it. Which error do you get, and in which files?
3. You add a new file `src/fx.c`. Which lines of the `Makefile` must you change so it is compiled and linked?
4. The icon directory entry for image 4 in `kdoom.ico` is the 16 bytes `30 30 00 00 00 00 20 00 D1 0C 00 00 F1 0F 00 00`.
5. A friend writes `Width = 1024` in `kdoom.cfg`. What happens, and why?
6. Line 41 puts round brackets around each `if`.
7. What would the window and taskbar icon be if line 17 of `res/kdoom.rc` read `KDOOM_ICON ICON "res/kdoom.ico"`?
8. Why does `wad/doom1.wad` end up tracked by Git even though `*.wad` is ignored?

### [Chapter 2 - wad.h](chapter-02-wad-h.md)

1. The directory entry `0c 2a 00 00 00 22 00 00 43 4f 4c 4f 52 4d 41 50` is the second entry of `doom1.wad`.
2. Why can `lump_t.name` not be `char name[8]` if kDOOM wants to print it with `printf("%s", l->name)`?
3. What would go wrong if `wad.h` had no include guard and a `.c` file included it twice?
4. A PWAD you made contains a lump named `E1M1`, and you load it after `doom1.wad`. Which `E1M1` does `wad_find("E1M1")` return, and which rule in the header says so?
5. Why is the parameter of `wad_count` written `(void)` and not `()`?
6. Decode the two bytes `ff 7f` and `00 80` with the rule of `wad_i16`.
7. `wad_map_lump` returns a pointer while `wad_find` returns an index. What value means "not found" for each?

### [Chapter 3 - wad.c](chapter-03-wad-c.md)

1. Change the example's `SHOW` to 30 and run it again. Which lump is number 28, and what is its offset?
2. `wad_i16` is given the bytes `00 80`. What does it return?
3. Why does `wad_name` use `i < 8 && in[i]` and not `in[i] && i < 8`?
4. A PWAD's header says `numlumps = 3` and `infotableofs = 100`, and the file is 140 bytes long. Does `wad_add` accept it?
5. Extend the example: after `print_find("PLAYPAL")`, also print `wad_map_lump(wad_find("E1M1"), "NODES")->size`. What number do you expect from the table above?
6. What would change if `wad_find` searched forwards (from 0 up) instead of backwards?
7. In `read_file`, what is the value of `buf` after line 70 if `fread` read only half the file, and what happens to the memory?
8. Why does `set_lump` use `num_files` without adding 1?

### [Chapter 4 - gfx.h](chapter-04-gfx-h.md)

1. Write a one-line Python (or C) program that prints bytes 528, 529 and 530 of the `PLAYPAL` lump. Which colour is palette index 176?
2. A picture is 64 wide and 128 high. Where in `px` is the pixel at column 10, row 3?
3. Which palette number would the game use for the fourth gold "bonus" tint, and at what byte offset inside `PLAYPAL` does that palette start?
4. Remove the include guard from a copy of `gfx.h` and include the copy twice in a small test file. What does the compiler say, and why?
5. Why is `g_playpal` declared `extern` in the header and not defined there?
6. `gfx_texture("-")` returns -1 in kDOOM. What does the original `R_CheckTextureNumForName` return, and why can that be a problem?

### [Chapter 5 - Patches and Textures](chapter-05-patches-and-textures.md)

1. Column 1 of `WALL00_3` starts at byte 225. Using the post rules, at which byte must column 0 end, and why is that consistent with the walk shown above?
2. A patch reference in a `TEXTUREx` record holds the bytes `f0 ff 08 00 03 00 01 00 00 00`.
3. Where in a `PNAMES` lump does the name of patch number 349 start?
4. In `blit_patch`, what would go wrong if the `p->op[...]` test were removed?
5. Why does `pic_alloc` allocate `w * h + 1` bytes instead of `w * h`?
6. `gfx_tex(5)` is called twice.
7. A PWAD contains `TEXTURE1` but no `PNAMES`. Which `PNAMES` does `pnames_for` use?
8. Rewrite the body of `add_texture` without the compound literal. How many lines does it take, and does it still fit the 8-line rule?

### [Chapter 6 - Animations, Switches and Sprites](chapter-06-animations-switches-sprites.md)

1. At which tick does the nukage floor (`NUKAGE1`, lumps 1258-1260, speed 8) first show `NUKAGE2` in kDOOM?
2. Write the 23 bytes of an `ANIMATED` record for a flat animation `FIRE1` to `FIRE4` at 4 ticks per frame. What does kDOOM do if the speed bytes are all zero?
3. An `ANIMATED` record has type byte 3. What does kDOOM treat it as, and why?
4. A PWAD adds a texture `SW1LAVA` but no `SW2LAVA`. What does `gfx_switch` return for it?
5. Which lump does `gfx_sprite("TROO", 'A', 7, &f)` return in `doom1.wad`, and what is `f`?
6. Compute `sprite_hash("TROOA8")` by continuing the `TROOA1` table (the first five characters are the same).
7. In the example, change `show(0)` so the viewer starts at `STARTAN3`.
8. Why does `parse_animated` test `r + 23 <= l->data + l->size` before `r[0]`?

### [Chapter 7 - map.h](chapter-07-map-h.md)

1. A linedef has `flags = 0x0011`. Which `ML_*` flags are set?
2. Why does `line_t` keep both `side[2]` and the `front` / `back` pointers?
3. A BSP child is 32768. Is it a node or a subsector, and which number?
4. The `THINGS` lump of a map is 1380 bytes. How many things does the map have?
5. A thing has `angle = 225`. Which direction does it face?
6. Why can `vertex_t` use `float` without losing precision compared with the file?
7. What would go wrong if `map.h` had no include guard and a file included it twice?
8. Write the test that is true when linedef `l` blocks monsters but is not blocking for everybody.

### [Chapter 8 - Loading a Map](chapter-08-loading-a-map.md)

1. A `SIDEDEFS` lump is 19440 bytes. How many sidedefs is that, and how many bytes does `load` allocate for them on this compiler (where `sizeof(side_t)` is 32)?
2. Decode this `VERTEXES` record: `00 fd 80 08`.
3. Why does `parse_sector` copy the ceiling name into `cname` but pass the floor name straight to `wad_find`?
4. What would happen if `load_geometry` loaded `SIDEDEFS` before `SECTORS`?
5. A `LINEDEFS` record ends in `05 00 ff ff`. What are `side[0]`, `side[1]` and `back`?
6. Why does `load` allocate `*count + 1` elements?
7. Write a parser `parse_vertex2` with the `parse_fn` shape that stores only the x coordinate into a `float`. How would you call `load` with it?
8. A seg record has bytes 4-5 `00 40`. What angle is that in degrees?

### [Chapter 9 - Map Geometry](chapter-09-map-geometry.md)

1. Node 128 of E1M1 is (1344, -3360, 0, 96).
2. Why does `map_subsector` start at `num_nodes - 1` and not at 0?
3. A path goes from (0, 0) by (10, 0). A linedef goes from (5, -5) to (5, 5). What does `map_cross` return?
4. With the same linedef, is the point (0, 0) on its front side?
5. What does `map_dist` return for the linedef from (0, 0) to (10, 0) and the point (13, 4)?
6. `map_other(l, s)` returns `NULL`.
7. Change the example so two-sided lines whose sectors have different floor heights are drawn in yellow.
8. Why can the example not call `map_load` before `gfx_init`?

### [Chapter 10 - The Thing Table](chapter-10-the-thing-table.md)

1. Run `gcc -E src/info.c` and find the expansion of the Zombieman row. How many values does the expanded initializer contain, and what number has `MON_F / (0)` become?
2. Write the `MON` row for a made-up monster: type 3100, sprite `TROO`, the Imp's frames, 200 health, speed 3, radius 20, height 56, pain 100, no extra flags, melee only, 5 x (1..6), Imp sounds, drops a stimpack.
3. How many tics does a Zombieman's attack sequence last in kDOOM, and how many in Doom?
4. The Imp's attack string is `"EFG"`. On which frame does it attack, and why?
5. The Chaingunner has `MF_SOLID / MF_SHOOTABLE / MF_COUNTKILL / MF_REFIRE`. What is the numeric value of its `flags`?
6. What does `info_find(-7)` return?
7. Why does a `PRJ` row put the flight frames in `SEQ_SPAWN` and the explosion in `SEQ_DEATH`?
8. A health bonus's frames are `"ABCDCB"` with 8 tics each (kDOOM's spawn sequence). How long is one cycle in tics and in seconds?

### [Chapter 11 - mobj.h](chapter-11-mobj-h.md)

1. A Baron of Hell (type 3003) has 1000 health in its table row. A player hits one Baron for 70. Which field changes, in which structure, and what are the values of `mo->health` and `mo->info->health` afterwards?
2. Write a tiny program that includes `mobj.h` and prints `sizeof(mobj_t)` and `sizeof(mobj_t) * MAX_MOBJS`. What do you get on 64-bit Windows with GCC?
3. Why does `struct mobj_s` need a tag, while `info_t` in `info.h` does not?
4. An Imp stands on a floor of height 32. What is its `z`?
5. Why is `flags` copied into each object instead of always reading `mo->info->flags`?
6. A Cacodemon fires a ball that hits an Imp. Which field of the ball says who to blame, and what does the Imp do as a result?
7. What would go wrong if `mobj_remove` did not clear `target` pointers?
8. `ONFLOOR` is `-1.0e9f`. Write it as an ordinary decimal number. Why can it never be confused with a real floor height?

### [Chapter 12 - Spawning and States](chapter-12-spawning-and-states.md)

1. A Lost Soul's death sequence is `"fghijk-"` [kDOOM src/info.c:76]. How many ticks after death does the Lost Soul disappear, and which frames are drawn full bright?
2. What does `roll(4, 10)` return at least and at most?
3. Trace `hiwater` and the slots used: on an empty pool spawn A, B, C, D, then remove A and C, then spawn E, F, G.
4. The Mancubus attack is `"GhIGhIGh"` with 8 ticks per frame. How long does the attack take, and on which ticks (counted from the start) does it fire?
5. Why does `think` test `if (mo->info)` before calling `animate`, when `mobj_tick_all` already tested `g_mobjs[i].info` before calling `think`?
6. If `seq_end` used `mobj_set_seq(mo, SEQ_CHASE)` for every sequence, what would go wrong for items such as a medikit?
7. What would happen if `mobj_remove` did not clear `target` and `owner`?
8. `spread(0.79f)` is used when the target is partly invisible (Chapter 15).

### [Chapter 13 - Movement and Collision](chapter-13-movement-and-collision.md)

1. A Baron of Hell (radius 24, height 64) stands at `z = 0` next to a two-sided line. Front sector: floor 0, ceiling 128. Back sector: floor 16, ceiling 72. Does `blocking` stop him?
2. A Cacodemon fireball (height 8) flies at `z = 20` toward a line whose sectors have floors 0 and 16 and ceilings 128 and 28. Is it blocked?
3. Why does `thing_blocks` compute `r` as 0 for a free slot instead of simply testing `if (!o->info) return false;`?
4. Two Demons (radius 30) are at A = (0, 0) and B = (40, 10). A wants to move to (3, -4). Is the move blocked?
5. A projectile moves 25 units per tick and a one-sided wall is 3 units thick on the map (it is a single line, so it has no thickness at all).
6. Swap the two loops in `blocked` so objects are checked before lines. Does the result change?
7. Why must `mobj_try_move` update `mo->sector`?
8. In Doom a non-missile object is infinitely tall for the thing-versus-thing test.

### [Chapter 14 - Sight, Shots and Damage](chapter-14-sight-shots-and-damage.md)

1. A rocket explodes 30 units from the centre of a zombieman (radius 20) that it can see. How much splash damage does the zombieman take?
2. The player at `(0, 0)` fires east with range 2048. A demon (radius 30) stands at `(300, 25)`. Does `ray_hit` report a hit, and at what fraction and distance?
3. Why does `blocks_sight` test `!l->back` *before* reading `l->back->ceil`?
4. The Spider Mastermind has `pain` 40. What is the chance that one hit makes it flinch?
5. A Cacodemon spits a fireball (speed 10) at the player. The Cacodemon's feet are at 40, the player's at 0 (height 56), and they are 400 units apart. What `momz` does `launch` give the fireball?
6. The player's fist and chainsaw fire a hitscan with range 80 (`[kDOOM src/player.c:406]`). Such a shot hits a wall at fraction 0.75. Where is the puff, in units from the shooter?
7. Explain why a barrel that is caught in another barrel's explosion does not hurt itself with its own blast.
8. Describe which single line you would change so that bullets show puffs (not blood) on barrels, using the barrel's type number 2035.

### [Chapter 15 - Monster AI](chapter-15-monster-ai.md)

1. A Baron of Hell (radius 24) attacks the player (radius 16). Up to what distance between their centres does it use its claw instead of a fireball?
2. A Zombieman is 264 units from the player and its reaction time is 0. What is the chance that one call to `try_attack` starts an attack (assume the player is visible)?
3. A monster is in slot 13 of `g_mobjs`. On which of the ticks 0 to 20 does `look` go past its first `return`?
4. `new_dir` computes `a` = 2.0 radians. What is `movedir`, in radians and in degrees?
5. A Cacodemon (height 56) is at z = 10 in a sector with floor 0 and ceiling 100.
6. Why does `attack` copy `mo->info->attack` into a local variable instead of writing `mo->info->attack = ATK_MELEE` when the target is close?
7. What would happen if `chase` tested `try_attack(mo)` first, as in `if (!try_attack(mo) // mo->tics != seq_tics[SEQ_CHASE])`?
8. A Shotgun Guy fires at the player standing 500 units away, perfectly visible. What is the largest total damage one volley can do, and what is the widest angle a pellet can leave at, relative to the line to the player?

### [Chapter 16 - player.h](chapter-16-player-h.md)

1. Doom's walking speed is `forwardmove[0] = 0x19` `[DOOM g_game.c:175]`.
2. A player holds W and D, running. What are `forward` and `side` in the ticcmd?
3. Why is `weapon` an `int` and not a `bool`?
4. The player has the blue skull key and the red key card. What is the value of `keys`?
5. `damage` is 5 and `dice` is 3. What are the smallest and the largest damage of one pellet?
6. Why does `player_t` have its own `health` when the body `mo` already has one?
7. Suppose `main.c` did not latch `IsKeyPressed(KEY_E)` but only called it when it builds the ticcmd. The screen runs at 140 frames per second. Roughly what fraction of use presses would be lost?
8. What would go wrong if line 31 (`#define PLAYER_H`) were deleted?

### [Chapter 17 - Player Movement](chapter-17-player-movement.md)

1. With Shift held (walking, `forward = 0.78`), what is the top distance moved per tick on the floor?
2. In `move`, why is the friction factor `1.0` in the air?
3. Change `jump` to give `momz = 10`. How high does the jump go and how many ticks does it last?
4. The player faces west (`angle = pi`) and presses only D (strafe right, running). Which way does the momentum grow?
5. The player walks up a 24-unit step. What is `view` right after `fall`, and after the `view_tick` of the same tick?
6. Why does `slide` try the x-only step before the y-only step?
7. Why does `player_spawn` set `wframe = -1`?
8. In Doom a player standing on a lift that moves down keeps its feet on the floor. Look at `fall`: what happens in kDOOM when the floor drops by 8 units in one tick?

### [Chapter 18 - Weapons](chapter-18-weapons.md)

1. How many ticks does one full animation of the shotgun take, and how many shotgun blasts per second does a held fire button give?
2. Write the firing string for a weapon that fires three times per animation, with frames A, B and C.
3. What is the largest damage one super shotgun blast can do?
4. The player holds the chainsaw, owns the fist, and presses 1 twice. What is in the hand after each press?
5. Why is the test `g_weapons[w].ammo < 0` written on the left of `//` in `has_ammo`?
6. Suppose line 445 were only `p->flash = islower((unsigned char)c);`, without `&& has_ammo(p, p->weapon)`.
7. Holding fire with the BFG and 80 cells: how many shots, and what does `weapon_tick` do after the second one?
8. Why does `next_weapon` loop `k` from 1 and not from 0?

### [Chapter 19 - Pickups, Power-ups and Use](chapter-19-pickups-powerups-use.md)

1. The player has 30 shells (limit 50) on skill 1 and picks up a box of shells. How many shells does the player have after it?
2. Add a row to `pickups` that makes thing type 2016 give 50 health up to 150. Which existing handler do you use?
3. With 100 points of blue armor, an attack of 41 reaches `player_absorb` on skill 3. How much health is lost, and how much armor is left?
4. Why does `use_frac` return 2 and not -1 for a line that does not stop the ray?
5. Why can `give_power` not just write `p->allmap = true` for every power-up?
6. The player stands still and a monster dies on top of the player, dropping a clip. Is it picked up in kDOOM?
7. Suppose line 246 did not set `p->wframe = -1`. The player is firing the super shotgun (`"AbCDEFGHA"`) and is at `wframe` 6 when the berserk is picked up. What would go wrong?
8. Show that `p->invuln -= p->invuln > 0` never makes `invuln` negative.

### [Chapter 20 - spec.h and the Specials Table](chapter-20-specials-table.md)

1. What are the values of `K_RAISE_512`, `K_ONCE`, `K_CRUSH_STOP` and `K_SECRET`?
2. Decode the row `{123, 'S', K_LIFT, 1, 1, 0}` in words.
3. Write the row you would add for a hypothetical special 200: a walk-over line, usable once, that opens a door fast and needs the yellow key.
4. A sector has floor 32 and ceiling 128.
5. Why does `add_mover` set `back` to `*h` and not leave it 0?
6. Why can `mover_t` move both floors and ceilings with the same code?
7. Which original constant matches `MAX_BUTTONS`, and which matches the one-second switch pop-back?
8. What does `shortest_lower` return for a sector with no two-sided lines, and why is that safer than the original's behaviour?

### [Chapter 21 - Movers: Doors and Lifts](chapter-21-doors-and-lifts.md)

1. A lift's floor is at 128 and the lowest neighbouring floor is 0. How many tics does the normal lift take to go down?
2. In `arrive`, what would happen to a normal door if the condition were only `m->wait`?
3. Why does `squashing` use `m->s->ceil - m->speed` for floors as well as ceilings?
4. Trace `act_close30` when a monster stands in the doorway while the door is closing. Where does the door end up?
5. Why does `door` test `m->door` before reversing a mover?
6. In `run_mover`, why is the timer decremented inside the condition rather than in a separate statement?
7. A perpetual lift is stopped by special 54 halfway up, then special 87 is crossed. What does the new mover do first?

### [Chapter 22 - Floors, Ceilings, Crushers and Stairs](chapter-22-floors-ceilings-crushers-stairs.md)

1. A sector with floor 16 and ceiling 128 has neighbours with floors 0, 40 and 64 and ceilings 96, 128 and 160. What heights do specials 23, 19, 36, 5, 18, 40, 41 and 44 move it to?
2. Why does `act_stairs` need `!s->busy` in its loop condition when `next_stair` already skips busy sectors?
3. How many tics does a fast crusher (special 77) need for one full cycle in a sector with floor 0 and ceiling 128?
4. A crusher started by special 73 is stopped by special 74 when its ceiling is at 40, with floor 0 and a starting ceiling of 128. Special 73 is then crossed again. Between which heights does the new crusher move?
5. Why does `raise_by` use `&&` and not two separate `if` statements?
6. What does `act_donut` do if the pillar sector has no neighbours at all?
7. Rewrite `act_raise_512` without `raise_by`, calling `add_mover` directly. Is the result the same?
8. In `act_crush`, what would happen if `wait` were left at 0?

### [Chapter 23 - Lights and Sector Effects](chapter-23-lights-and-sector-effects.md)

1. A sector has light 176 and its neighbours have 112, 144 and 208. What do `act_light_max`, `act_light_min` and `dimmest` return for it?
2. With `light_slow`, how many ticks per cycle is the light bright, and how many seconds is one full cycle?
3. Compute `light_glow(100, 200, 10)`.
4. Why does `lights_tick` test `sp > 0 && sp < 18` before `lights[sp]`, and why must that test come first?
5. A player stands in a special 5 sector from tick 0 to tick 100 with no suit. On which ticks is damage dealt, and how much in total?
6. What would happen if `timed_door` did not set `m->returned = true`?
7. Special 4 is in both `lights` and `floor_hurt`. What two things happen in a special 4 sector, and what does `act_blink` change if it is run on that sector?
8. Why does `scroll_tick` add to `xoff` and not to `yoff`?

### [Chapter 24 - Triggers](chapter-24-triggers.md)

1. A line has special 103 (`{103, 'S', K_OPEN, 0, 0, 0}`) and tag 0. The player uses it. What does `run_action` do, and what happens to the switch texture?
2. Which index of `actions[]` holds `act_teleport`, and how do you know without counting the table?
3. A monster walks over a special 88 line, then over a special 2 line. What does `cross` do in each case?
4. The player presses an SR switch (special 62) twice, 10 ticks apart.
5. Why does `spec_move` stop looping when `who->x != nx`?
6. A teleport destination faces 180 degrees and stands at (512, 256). Where does the second fog appear?
7. Which `bosses[]` rule fires when the Icon of Sin (88) dies on a map called MAP30?
8. What would change if `activate` called `press_switch` before `run_action`?

### [Chapter 25 - Sound](chapter-25-sound.md)

1. The lump `DSSHOTGN` in `doom1.wad` is 10325 bytes long and its rate is 11025. How many playable samples does kDOOM give raylib, and how long does the sound last?
2. A PWAD contains a sound lump whose bytes 0-7 are `03 00 22 56 28 00 00 00`. What `sampleRate` and `frameCount` does `load_sfx` put in the `Wave`?
3. The listener is at (0, 0) facing north (`la` = pi/2 = 1.5708). A sound plays at (500, 0). Compute `d`, the volume set, and the pan. Which ear hears it more?
4. What would happen if `sound_close` counted `k` upwards from 0 to 3 instead?
5. Change `VOICES` to 1 in your copy. What do you hear when the chaingun fires, and why?
6. Why does `find_sfx` not need its own `ready` check, while `sound_close` does?
7. Change the example so the listener faces west (`sound_listener(0, 0, 3.14159f)`). Which ear hears the shot at (0, 400) now?

### [Chapter 26 - render.h and the Frame](chapter-26-the-frame.md)

1. Which framebuffer index holds the pixel at column 0, row 167?
2. The camera is at `(0, 0)` facing north (`a = 90` degrees).
3. What would the horizontal field of view be if `HW` were 80 but the screen were still 320 wide and centered at 160?
4. Compute `row(64, 0.5)` with the eye at `vz = 41`.
5. Compute `first_col` and `last_col` for a wall from `sx1 = 10.5` to `sx2 = 11.4`. How many columns does it cover?
6. A wall goes from view `(tx, tz) = (20, -10)` to `(-40, 50)`, `u` from 0 to 100.
7. Why does `begin_frame` clear only `SCREEN_W * VIEW_H` bytes and not the whole framebuffer?
8. Why is `first_col` clamped to `0..SCREEN_W` (320) but `last_col` to `-1..SCREEN_W - 1`?

### [Chapter 27 - Columns and Light](chapter-27-columns-and-light.md)

1. Compute `texel`'s column for `u = -130` on a 64-wide texture, step by step.
2. A sector has light 200. Which table does `render_shade` return at `z = 32`, `z = 256` and `z = 5000`?
3. Why does `texel` check `i < 0 // i >= p->h` before reading `p->op`?
4. In the `draw_col` worked example, which screen row first shows texture row 10?
5. A spectre is drawn while the player is invulnerable. Which branch of `render_shade` decides its colors, and what does it return?
6. Why does `plot` clamp the fuzz row to `VIEW_H - 1` and not `SCREEN_H - 1`?
7. The `STFST00` face patch is 24x29 with offsets (-5, -2). Where does its top-left pixel land if `render_patch` is called with origin (143, 168)?
8. What would change on screen if `draw_col` used `(int)v` instead of `(int)floorf(v)`?

### [Chapter 28 - Walls and the BSP Walk](chapter-28-walls-and-the-bsp-walk.md)

1. A wall at constant depth 256 spans screen x 120 to 200, with `u` from 0 to 64.
2. With the eye at `vz = 41` and scale 0.625 (depth 256), which rows does a one-sided wall from floor 0 to ceiling 128 cover?
3. Why does `render_seg` test `ctop[x] <= cbot[x]` before calling `wall_column`, when `wall_column` would draw nothing into a closed column anyway?
4. In `two_sided`, what happens to the column when the back sector's floor and ceiling equal the front sector's (an invisible trigger line)?
5. A lower texture with `ML_DONTPEGBOTTOM` on a step from floor 0 (front) to floor 24 (back), front ceiling 128, eye 41, `yoff` 0: compute `vb`. Which texture row is drawn at world height 24?
6. Rewrite the last statement of `wall_column` with an `if`/`else`. Why does the real code not do that?
7. `render_node` with a map of 0 nodes is called with `0x8000`.
8. A diagonal wall (neither horizontal nor vertical) in a sector of light 200: what is `w->light`?

### [Chapter 29 - Floors, Ceilings and the Sky](chapter-29-floors-ceilings-sky.md)

1. Compute the depth `z` that `plane_pixel` finds for row 167 and row 85 when the eye is at height 41 and the floor at height 0. Which one is closer to the eye?
2. The eye is at height 41 and the ceiling at height 128. Which rows can show the ceiling?
3. The eye is at `(0, 0)` facing north (`va = pi / 2`).
4. What would go wrong if `plane_pixel` used `(int)(vx + dir[0] * z) & 63` without `floorf`?
5. With `va = pi / 2`, which sky column `u` does screen column 160 show?
6. In `draw_planes`, why is the floor test a separate `if` instead of `else if`?
7. Why does `draw_sky` pass `g_colormap` instead of calling `render_shade`?
8. Doom stops with "R_FindPlane: no more visplanes" on complicated maps. Can kDOOM run out of planes?

### [Chapter 30 - Sprites and Masked Walls](chapter-30-sprites-and-masked-walls.md)

1. A monster at (0, 0) faces north (`mo->angle = pi/2`). The viewer stands at (0, 100). Compute `a` and `rot` in `sprite_pic`. What do you see?
2. Project `TROOA1` (the imp, `w = 41`, `h = 57`, `ox = 19`, `oy = 52`) standing on the floor at `tx = 0`, `tz = 128`, eye at 41: give `scale`, `sx1`, `sx2`, `vbase` and the first and last covered columns.
3. The pool holds 327680 values. How many entries 40 columns wide fit, and which limit is reached first, the pool or `MAX_VIS`?
4. Why does `vis_cmp` not simply return `(int)(db - da)`?
5. A masked wall's ends are at depths 64 and 512. What is its `depth`?
6. What would go wrong if `link_mobjs` left out the `mo != viewer` test?
7. In `link_mobjs`, what does the `+ 1` in `g_map.num_subs + 1` protect against?
8. A two-sided line has front floor 0, back floor 24, both ceilings 128, the `ML_DONTPEGBOTTOM` flag, and a 64-high middle texture; the eye is at 41 and `yoff` is 0.

### [Chapter 31 - The Automap](chapter-31-the-automap.md)

1. A line goes from `(5.0, 5.0)` to `(5.0, 9.6)`. What is `n` in `line`, and which pixels does it set?
2. A two-sided line has front floor 0, ceiling 128, back floor 0, ceiling 96, flags 0, and has been seen. What colour is it?
3. The camera is at `(0, 0)`, the scale is 0.5. Where on the screen is the vertex `(-100, 40)`?
4. Compute the screen end points of the arrow's shaft when the player faces west (`angle = pi`).
5. Why is the check `x >= 0 && ...` in `put` needed, when `map_line` could check the end points instead?
6. Doom zooms by 1.02 per tick.
7. The player has not picked up the computer map. A one-sided wall with `mapped` false and flags 0: what does `line_color` return?

### [Chapter 32 - The Status Bar](chapter-32-the-status-bar.md)

1. The player has 45 health. Which `STFST` lump is drawn at `g_tic = 150`?
2. What does `number` draw, and where, for `n = 7` at right edge 288 in `STYSNUM`?
3. `damagecount` is 3 and `bonuscount` is 6. Which palette does `hud_palette` return?
4. Berserk was picked up 300 ticks ago and `damagecount` is 0. What is `red_count`, and which palette is shown?
5. The radiation suit has 120 ticks left. Is the screen green this tick?
6. Why is the weapon drawn before `STBAR` and not after?
7. The player owns the super shotgun but not the shotgun. What colour is the 3 on the arms panel?
8. The light amplification visor and invulnerability are both active with 1000 ticks left each. Which colormap does `hud_colormap` return?

### [Chapter 33 - The Game](chapter-33-the-game.md)

1. A thing has flags 3. On which kDOOM skills does it appear?
2. A thing has flags 23 (16 + 4 + 2 + 1). Does it appear on skill 4?
3. What does `next_episode_map` produce for `E3M9` after a normal exit?
4. What does `next_doom2_map` produce for MAP30 after a normal exit?
5. Which sky texture do `E4M2`, `MAP11` and `MAP21` use?
6. The player has 37 health and a shotgun and walks over an exit line.
7. Why does `game_tick` check `cmd->use` only when the player is dead, instead of restarting on any Use press?

### [Chapter 34 - main.c](chapter-34-main-c.md)

1. `kdoom -warp 2 5` with `doom.wad`: what is the start map?
2. A `kdoom.cfg` line reads ` height=1200 # tall`. What does `config_line` do with it?
3. The monitor refreshes at 144 Hz. About how many frames run no tick?
4. The game freezes for 2 seconds. How many ticks run in the next frame?
5. What rectangle does `fit_rect` return for a 1280 x 1024 window?
6. Why is `GetApplicationDirectory` called even when `kdoom.cfg` was found in the current folder?
7. You press E and release it within the same frame at 144 Hz. Will Use happen?
8. What happens if you start kDOOM with `-file` and no file names after it?

### [Chapter 35 - The Complete Game](chapter-35-the-complete-game.md)

1. Run `make` twice in a row after a clean build. What does the second run print, and why?
2. Touch (re-save without changes) `src/hud.h` and run `make`. What gets rebuilt?
3. Change `kdoom.cfg` to `width = 1600` and `height = 1200` and run the game. Which line of raylib's log changes?
4. Which modules would you have to change to replace raylib with another library?
5. In your own map, a monster never appears on skill 1. What is the most likely reason?
6. Put the module layers in order from "knows the least" to "knows the most" about the rest of the program.


> **Next:** [Appendix 14 - Credits](appendix-14-credits.md)
