# Preamble 17 - The Window and the Game Loop

> **Before you start:** [Preamble 16 - What Is raylib?](preamble-16-what-is-raylib.md)
>
> **Goal:** open a raylib window, draw frames in a loop, measure time, and understand
> how kDOOM runs its game at a fixed 35 ticks per second while drawing as many frames
> as the screen allows.

## Why this matters

Every game is a loop. Roughly sixty times a second it reads the input, moves the world
forward, draws a picture and shows it. The loop runs until the player quits.

kDOOM's loop is three lines long `[kDOOM src/main.c:728]` - `[kDOOM src/main.c:729]`:

```c
  while (!WindowShouldClose())
    frame();
```

To understand those lines you need to know what raylib does when you open a window,
what happens inside one frame, and how long a frame takes. Then you need one more idea
that is not raylib at all: Doom's world runs at exactly 35 steps per second, while the
screen refreshes at 60, 75, 144 or some other rate. This preamble explains how kDOOM
joins the two.

## Opening the window

### SetConfigFlags: wishes before the window exists

kDOOM opens its window in `open_window` `[kDOOM src/main.c:368]` - `[kDOOM src/main.c:369]`:

```c
static void make_texture(void) {
  if (tex.id > 0)
```

`SetConfigFlags` is declared at `[raylib.h:1095]`:

```c
RLAPI void SetConfigFlags(unsigned int flags);                    // Setup init configuration flags (view FLAGS)
```

and implemented at `[rcore.c:1880]` - `[rcore.c:1885]`:

```c
void SetConfigFlags(unsigned int flags)
{
    // Selected flags are set but not evaluated at this point,
    // flag evaluation happens at InitWindow() or SetWindowState()
    CORE.Window.flags |= flags;
}
```

So it does almost nothing: it ORs the bits into a variable. `CORE` is one big global
struct in `rcore.c` that holds all of raylib's state `[rcore.c:373]`:

```c
CoreData CORE = { 0 };                      // Global CORE state context
```

The flag kDOOM sets is defined in an enum in `raylib.h` `[raylib.h:542]`:

```c
    FLAG_VSYNC_HINT         = 0x00000040,   // Set to try enabling V-Sync on GPU
```

`0x40` is binary `0100 0000`, a single bit. Because every flag is a different bit, you
can combine flags with `|` (bitwise OR) `[C11 6.5.12]`.

**V-Sync** (vertical synchronisation) means: when the program hands a finished picture
to the screen, wait until the monitor starts its next refresh. On a 60 Hz monitor that
holds the loop to 60 frames per second and stops "tearing" (half of one picture and
half of the next on screen at once). The flag is called a *hint* because the graphics
driver may ignore it.

The flag must be set **before** `InitWindow`, because it is read while the window is
created, in the GLFW platform code `[raylib platforms/rcore_desktop_glfw.c:1552]` -
`[raylib platforms/rcore_desktop_glfw.c:1562]`:

```c
        glfwSwapInterval(0);        // No V-Sync by default

        // Try to enable GPU V-Sync, so frames are limited to screen refresh rate (60Hz -> 60 FPS)
        // NOTE: V-Sync can be enabled by graphic driver configuration, it doesn't need
        // to be activated on web platforms since VSync is enforced there.
        if (CORE.Window.flags & FLAG_VSYNC_HINT)
        {
            // WARNING: It seems to hit a critical render path in Intel HD Graphics
            glfwSwapInterval(1);
            TRACELOG(LOG_INFO, "DISPLAY: Trying to enable VSYNC");
        }
```

`glfwSwapInterval(1)` asks GLFW to wait for one monitor refresh on every buffer swap.

### InitWindow

Declared at `[raylib.h:968]`:

```c
RLAPI void InitWindow(int width, int height, const char *title);  // Initialize window and OpenGL context
```

Implemented at `[rcore.c:604]`. The important lines are:

```c
    // Initialize window data
    CORE.Window.screen.width = width;
    CORE.Window.screen.height = height;
```

`[rcore.c:655]` - `[rcore.c:657]`: remember the requested size.

```c
    // Initialize global input state
    memset(&CORE.Input, 0, sizeof(CORE.Input));     // Reset CORE.Input structure to 0
    CORE.Input.Keyboard.exitKey = KEY_ESCAPE;
```

`[rcore.c:662]` - `[rcore.c:664]`: clear all keyboard and mouse state, and make **Esc**
the key that closes the program. That is why kDOOM quits on Esc without any code of
its own for it (the README's control table lists "Esc - Quit").

```c
    InitPlatform();
```

`[rcore.c:671]`: the platform layer (GLFW on Windows) creates the real window and the
OpenGL context. Inside it, `glfwInit()` is called `[raylib platforms/rcore_desktop_glfw.c:1303]`,
the window is created with `glfwCreateWindow`
`[raylib platforms/rcore_desktop_glfw.c:1506]`, the keyboard and mouse callbacks are
registered (Preamble 18), and the timer is started with `InitTimer()`
`[raylib platforms/rcore_desktop_glfw.c:1664]`.

```c
    rlglInit(CORE.Window.currentFbo.width, CORE.Window.currentFbo.height);
```

`[rcore.c:676]`: rlgl sets up its OpenGL buffers and default shader.

When `InitWindow` returns, there is a window on the screen and raylib is ready to draw.
raylib prints its progress to the terminal; you will see those `INFO:` lines in the
Try-it below.

kDOOM's window size comes from `kdoom.cfg`, with defaults
`[kDOOM src/main.c:58]` - `[kDOOM src/main.c:61]`:

```c
// Window width in pixels (resizable; set in kdoom.cfg).
static int win_w = 1280;
// Window height in pixels (resizable; set in kdoom.cfg).
static int win_h = 960;
```

2304 / 1728 = 4 / 3, the shape of the original Doom screen.

### CloseWindow

Declared at `[raylib.h:969]`, implemented at `[rcore.c:722]`. It unloads raylib's
default font, then `rlglClose()` `[rcore.c:737]` and `ClosePlatform()`
`[rcore.c:741]`, which destroys the window. kDOOM calls it last, after freeing its own
texture and sounds `[kDOOM src/main.c:732]`:

```c
  UnloadTexture(tex), sound_close(), CloseWindow();
```

(The commas are the comma operator from Preamble 6: the three calls run left to right.)

### GetScreenWidth and GetScreenHeight

Declared at `[raylib.h:997]` - `[raylib.h:998]` and implemented at `[rcore.c:797]` -
`[rcore.c:806]`:

```c
int GetScreenWidth(void)
{
    return CORE.Window.screen.width;
}

// Get current screen height
int GetScreenHeight(void)
{
    return CORE.Window.screen.height;
}
```

They return the size stored by `InitWindow`. kDOOM uses them to work out where to put
the scaled game picture (`fit_rect`, Preamble 19).

### GetApplicationDirectory

kDOOM reads `kdoom.cfg` from the current folder, or else from the folder the program
is in `[kDOOM src/main.c:300]` - `[kDOOM src/main.c:305]`:

```c
static FILE *open_config(void) {
  char path[1024];
  FILE *f = fopen(CONFIG_FILE, "r");
  snprintf(path, sizeof(path), "%s%s", GetApplicationDirectory(), CONFIG_FILE);
  return f ? f : fopen(path, "r");
}
```

`GetApplicationDirectory` is declared at `[raylib.h:1135]`:

```c
RLAPI const char *GetApplicationDirectory(void);                  // Get the directory of the running application (uses static string)
```

On Windows it asks for the full path of the running `.exe` and cuts it after the last
backslash `[rcore.c:2132]` - `[rcore.c:2153]`:

```c
    static char appDir[MAX_FILEPATH_LENGTH] = { 0 };
    memset(appDir, 0, MAX_FILEPATH_LENGTH);

#if defined(_WIN32)
    int len = 0;
#if defined(UNICODE)
    unsigned short widePath[MAX_PATH];
    len = GetModuleFileNameW(NULL, widePath, MAX_PATH);
    len = WideCharToMultiByte(0, 0, widePath, len, appDir, MAX_PATH, NULL, NULL);
#else
    len = GetModuleFileNameA(NULL, appDir, MAX_PATH);
#endif
    if (len > 0)
    {
        for (int i = len; i >= 0; --i)
        {
            if (appDir[i] == '\\')
            {
                appDir[i + 1] = '\0';
                break;
            }
        }
    }
```

Worked example: if the program is `C:\Games\kDOOM\kdoom.exe`, the loop walks back from
the end, finds the `\` before `kdoom.exe`, and writes a NUL byte just after it, so the
string becomes `C:\Games\kDOOM\`. kDOOM then appends `kdoom.cfg` with `snprintf`,
giving `C:\Games\kDOOM\kdoom.cfg`. The result is kept in a `static` array, so it
survives after the function returns `[C11 6.2.4]`; the next call overwrites it.

Note that `open_config` is reached from `start` (through `load_config`,
`[kDOOM src/main.c:358]`) before `open_window` runs, so this raylib function works
without a window.

## One frame

### WindowShouldClose

Declared at `[raylib.h:970]`:

```c
RLAPI bool WindowShouldClose(void);                               // Check if application should close (KEY_ESCAPE pressed or windows close icon clicked)
```

Implemented in the GLFW platform file `[raylib platforms/rcore_desktop_glfw.c:141]` -
`[raylib platforms/rcore_desktop_glfw.c:145]`:

```c
bool WindowShouldClose(void)
{
    if (CORE.Window.ready) return CORE.Window.shouldClose;
    else return true;
}
```

It only reads a flag. The flag is set when events are polled at the end of each frame
`[raylib platforms/rcore_desktop_glfw.c:1260]`:

```c
    CORE.Window.shouldClose = glfwWindowShouldClose(platform.handle);
```

GLFW's "should close" becomes true when you click the window's X button, or when
raylib's key callback sees the exit key `[raylib platforms/rcore_desktop_glfw.c:1814]`:

```c
    if ((key == CORE.Input.Keyboard.exitKey) && (action == GLFW_PRESS)) glfwSetWindowShouldClose(platform.handle, GLFW_TRUE);
```

### BeginDrawing

Declared at `[raylib.h:1028]`, implemented at `[rcore.c:870]` - `[rcore.c:884]`:

```c
void BeginDrawing(void)
{
    // WARNING: Previously to BeginDrawing() other render textures drawing could happen,
    // consequently the measure for update vs draw is not accurate (only the total frame time is accurate)

    CORE.Time.current = GetTime();      // Number of elapsed seconds since InitTimer()
    CORE.Time.update = CORE.Time.current - CORE.Time.previous;
    CORE.Time.previous = CORE.Time.current;

    rlLoadIdentity();                   // Reset current matrix (modelview)
    rlMultMatrixf(MatrixToFloat(CORE.Window.screenScale)); // Apply screen scaling
```

Two jobs: measure how long the program spent since the end of the previous frame (the
"update" time), and reset the drawing transform so that coordinates are plain window
pixels, with (0, 0) at the top-left corner and y growing downwards.

### ClearBackground

Declared at `[raylib.h:1027]`, implemented at `[rcore.c:863]` - `[rcore.c:867]`:

```c
void ClearBackground(Color color)
{
    rlClearColor(color.r, color.g, color.b, color.a);   // Set clear color
    rlClearScreenBuffers();                             // Clear current framebuffers
}
```

Fills the whole window with one colour. kDOOM clears to `BLACK`, which becomes the
black bars around the game picture when the window is not 4:3.

### EndDrawing

Declared at `[raylib.h:1029]`:

```c
RLAPI void EndDrawing(void);                                      // End canvas drawing and swap buffers (double buffering)
```

This is where most of the work of a frame happens. Implemented at `[rcore.c:887]`. Its
key lines, in order:

```c
    rlDrawRenderBatchActive();      // Update and draw internal render batch
```

`[rcore.c:889]`: raylib does not draw immediately when you call a draw function. It
collects shapes in a "batch" and sends them to the GPU here, all at once.

```c
#if !defined(SUPPORT_CUSTOM_FRAME_CONTROL)
    SwapScreenBuffer();                  // Copy back buffer to front buffer (screen)
```

`[rcore.c:936]` - `[rcore.c:937]`: **double buffering**. The GPU keeps two pictures: the
*front buffer* the monitor is showing and the *back buffer* you draw into. Swapping
them shows the new frame all at once, so the player never sees a half-drawn picture.
On the GLFW platform, `SwapScreenBuffer` is one call
`[raylib platforms/rcore_desktop_glfw.c:1038]` - `[raylib platforms/rcore_desktop_glfw.c:1041]`:

```c
void SwapScreenBuffer(void)
{
    glfwSwapBuffers(platform.handle);
}
```

With V-Sync on, this is the call that waits for the monitor.

```c
    // Frame time control system
    CORE.Time.current = GetTime();
    CORE.Time.draw = CORE.Time.current - CORE.Time.previous;
    CORE.Time.previous = CORE.Time.current;

    CORE.Time.frame = CORE.Time.update + CORE.Time.draw;
```

`[rcore.c:939]` - `[rcore.c:944]`: the frame time is the "update" part (measured in
`BeginDrawing`) plus the "draw" part (from `BeginDrawing` to now, including the swap).

```c
    // Wait for some milliseconds...
    if (CORE.Time.frame < CORE.Time.target)
    {
        WaitTime(CORE.Time.target - CORE.Time.frame);
```

`[rcore.c:946]` - `[rcore.c:949]`: if you asked for a frame rate cap with `SetTargetFPS`,
sleep the rest of the frame. `CORE.Time.target` starts at 0 (all of `CORE` is zeroed
`[rcore.c:373]`), and `SetTargetFPS` sets it to `1.0/(double)fps`
`[rcore.c:1648]`. kDOOM never calls `SetTargetFPS`; it relies on V-Sync instead.

```c
    PollInputEvents();      // Poll user events (before next frame update)
#endif
```

`[rcore.c:958]` - `[rcore.c:959]`: ask the operating system for new keyboard, mouse and
window events. Preamble 18 shows that this is also where "pressed this frame" is
decided.

Then, if F12 was pressed, a screenshot is saved `[rcore.c:961]` - `[rcore.c:997]`, and
the frame counter is increased `[rcore.c:999]`.

So **one call to `EndDrawing` = draw + show + measure time + (maybe wait) + read input.**

### GetFrameTime and GetTime

Declared at `[raylib.h:1075]` - `[raylib.h:1076]`:

```c
RLAPI float GetFrameTime(void);                                   // Get time in seconds for last frame drawn (delta time)
RLAPI double GetTime(void);                                       // Get elapsed time in seconds since InitWindow()
```

`GetFrameTime` just returns the value computed in `EndDrawing` `[rcore.c:1697]` -
`[rcore.c:1700]`:

```c
float GetFrameTime(void)
{
    return (float)CORE.Time.frame;
}
```

`GetTime` asks GLFW for the clock `[raylib platforms/rcore_desktop_glfw.c:1048]` -
`[raylib platforms/rcore_desktop_glfw.c:1052]`:

```c
double GetTime(void)
{
    double time = glfwGetTime();   // Elapsed time since glfwInit()
    return time;
}
```

At 60 frames per second, `GetFrameTime()` returns about 1/60 = 0.0167 seconds. This
number is often called **delta time** or `dt`.

## The plain game loop

Put together, the smallest raylib program has this shape:

```c
InitWindow(640, 480, "title");
while (!WindowShouldClose()) {
  /* read input, update the world using GetFrameTime() */
  BeginDrawing();
  ClearBackground(BLACK);
  /* draw */
  EndDrawing();
}
CloseWindow();
```

One pass through the `while` body is one **frame**.

## A fixed 35 Hz tick

### Why not just move by dt?

The simplest way to move something is `x += speed * GetFrameTime()`. That works for a
rectangle. It does not work well for Doom, for three reasons:

1. **Doom's numbers are per tic.** id Software's Doom advances its world in steps
   called **tics**, 35 per second: `#define TICRATE 35` `[DOOM doomdef.h:122]`. Monster
   speeds, door timers, animation lengths and weapon delays are all counted in tics.
   For example, the invulnerability sphere lasts `INVULNTICS = (30*TICRATE)`
   `[DOOM doomdef.h:235]`, 30 seconds. kDOOM keeps the same unit:
   `#define TICRATE 35` `[kDOOM src/game.h:41]`.
2. **Same result on every computer.** If the world moves in steps of exactly 1/35 s,
   a fast PC and a slow PC compute the same positions.
3. **Collision is easier** with a fixed step: an object never jumps a huge distance in
   one go because a frame took long.

So kDOOM separates **ticks** (world updates, always 1/35 s of game time) from
**frames** (pictures, as many as the monitor shows).

### The accumulator

kDOOM keeps the time it has not simulated yet in `acc` `[kDOOM src/main.c:114]` -
`[kDOOM src/main.c:115]`:

```c
// Unsimulated time in seconds.
static float acc = 0.0f;
```

and once per frame runs `run_ticks` `[kDOOM src/main.c:616]` -
`[kDOOM src/main.c:624]`:

```c
static void run_ticks(float dt) {
  for (acc += fminf(dt, 0.25f); acc >= 1.0f / TICRATE; acc -= 1.0f / TICRATE) {
    ticcmd_t cmd = read_input();
    const mobj_t *mo = g_player.mo;
    prev = (eye_t){mo->x, mo->y, mo->z + g_player.view};
    game_tick(&cmd);
    latch_use = latch_jump = latch_next = false, latch_weapon = 0;
  }
}
```

The idea, ignoring the details that Chapter 34 explains line by line:

- add this frame's time to `acc`, but never more than 0.25 s (`fminf` returns the
  smaller of its arguments `[C11 7.12.12.3]`). If the window was dragged or the
  computer stalled for 2 seconds, the game does not try to catch up 70 tics at once;
- while at least one tic's worth of time (1/35 = 0.028571 s) is stored, run one tic
  and remove 1/35 s from `acc`;
- whatever is left over (less than one tic) stays in `acc` for the next frame.

### Worked example at 60 Hz

Suppose every frame takes exactly 1/60 = 0.016667 s. One tic is 0.028571 s.

| Frame | `acc` after adding dt | Tics run | `acc` left | `t = acc * 35` |
|-------|----------------------|----------|-----------|----------------|
| 1 | 0.016667 | 0 | 0.016667 | 0.583 |
| 2 | 0.033333 | 1 | 0.004762 | 0.167 |
| 3 | 0.021429 | 0 | 0.021429 | 0.750 |
| 4 | 0.038095 | 1 | 0.009524 | 0.333 |
| 5 | 0.026190 | 0 | 0.026190 | 0.917 |
| 6 | 0.042857 | 1 | 0.014286 | 0.500 |

Over 12 frames (0.2 s) exactly 7 tics run, because 0.2 s x 35 = 7. Some frames run a
tic and some do not. On a 144 Hz monitor most frames run no tic at all. On a slow
machine at 20 frames per second, a frame (0.05 s) runs one or two tics.

### Interpolation

If kDOOM drew the player exactly where the last tic left them, the picture would only
change on frames that ran a tic: at 60 Hz, motion would stutter (move, stay, move,
stay...). The fix is **interpolation**: draw the camera *between* where it was before
the latest tic and where it is now.

Before each tic, `run_ticks` saves the eye position in `prev` (the line
`prev = (eye_t){...}`). After the tics, `acc` holds the time since the latest tic, and
`acc * TICRATE` is that time as a fraction of a tic, from 0 up to (almost) 1. That is
the `t` column in the table above. kDOOM then blends with `lerp` ("linear
interpolation", Preamble 21) `[kDOOM src/main.c:634]` and `camera`
`[kDOOM src/main.c:641]` - `[kDOOM src/main.c:648]`:

```c
static float lerp(float a, float b, float t) { return a + (b - a) * t; }
```

```c
static camera_t camera(void) {
  const mobj_t *mo = g_player.mo;
  float jump = hypotf(mo->x - prev.x, mo->y - prev.y);
  float t = jump > 64.0f ? 1.0f : acc * TICRATE;
  return (camera_t){lerp(prev.x, mo->x, t), lerp(prev.y, mo->y, t),
                    lerp(prev.z, mo->z + g_player.view, t), mo->angle,
                    game_sky(), mo, hud_colormap()};
}
```

Example: during the last tic the player moved from x = 100 to x = 110. In frame 3 of
the table, `t` = 0.75, so the camera is drawn at 100 + (110 - 100) x 0.75 = 107.5. In
frame 4 a new tic runs (110 -> 120), `t` = 0.333, and the camera is at 113.3. The
camera now moves smoothly, at the cost of showing the world about one tic (28.6 ms)
behind the simulation.

The `jump > 64.0f` test is a safety catch: if the player moved more than 64 units in
one tic, it was a teleport, and the camera snaps (`t = 1`) instead of sliding across
the map.

### kDOOM's frame, in order

Here is `frame` `[kDOOM src/main.c:714]` - `[kDOOM src/main.c:723]`:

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

1. `poll_keys` remembers key presses (Preamble 18).
2. The mouse turns the player immediately, every frame, for smooth aiming.
3. `run_ticks(GetFrameTime())` runs 0, 1 or more tics.
4. `zoom_map` handles the automap zoom keys.
5. `draw_world` renders the 3D view (or automap) and status bar into the 320x200 byte
   array, using the interpolated camera.
6. `present` converts that array to colours and shows it with `BeginDrawing` ...
   `EndDrawing` (Preamble 19).

Note that `GetFrameTime()` in step 3 returns the time of the *previous* frame, because
the measurement is made inside `EndDrawing` at the end of that frame. That is the
normal way to use it.

## Try it

This program opens a window and moves a red square with the same fixed-tick and
interpolation scheme as kDOOM. It closes itself after 3 seconds and prints how many
frames and tics ran.

1. In your experiment folder (outside the kDOOM project), create `loop.c`:

   ```c
   #include "raylib.h"
   #include <math.h>
   #include <stdio.h>

   #define TICRATE 35

   int main(void) {
     float x = 0.0f, prev_x = 0.0f, acc = 0.0f;
     int frames = 0, ticks = 0;
     SetConfigFlags(FLAG_VSYNC_HINT);
     InitWindow(640, 480, "Preamble 17: the game loop");
     while (!WindowShouldClose() && GetTime() < 3.0) {
       acc += fminf(GetFrameTime(), 0.25f);
       while (acc >= 1.0f / TICRATE) {
         prev_x = x;
         x += 4.0f;
         if (x > 600.0f)
           x = prev_x = 0.0f;
         acc -= 1.0f / TICRATE;
         ++ticks;
       }
       float t = acc * TICRATE;
       float draw_x = prev_x + (x - prev_x) * t;
       BeginDrawing();
       ClearBackground(BLACK);
       DrawRectangle((int)draw_x, 200, 40, 40, RED);
       EndDrawing();
       ++frames;
     }
     printf("window %dx%d, %d frames, %d ticks in %.2f s\n", GetScreenWidth(),
            GetScreenHeight(), frames, ticks, GetTime());
     CloseWindow();
     return 0;
   }
   ```

   New raylib names here: `DrawRectangle` draws a filled rectangle
   `[raylib.h:1265]` (it is in the shapes module; kDOOM itself never uses it), and `RED`
   is `CLITERAL(Color){ 230, 41, 55, 255 }` `[raylib.h:182]`. The square moves 4 pixels
   per tic, which is 4 x 35 = 140 pixels per second, whatever the frame rate.

2. Compile (adjust the kDOOM path):

   ```sh
   gcc -std=c11 -O2 loop.c -o loop.exe -I C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/include -L C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
   ```

3. Run it. In Git Bash you can use `timeout 5 ./loop.exe` so it is stopped after 5
   seconds even if something goes wrong; in PowerShell just run `./loop.exe`.

4. What you should see: a black 640x480 window titled "Preamble 17: the game loop"
   with a red square sliding smoothly to the right. After 3 seconds it closes by
   itself. The terminal shows raylib's log, including (from our run):

   ```
   INFO: Initializing raylib 5.5
   INFO: Platform backend: DESKTOP (GLFW)
   ...
   INFO: DISPLAY: Trying to enable VSYNC
   ...
   window 640x480, 174 frames, 101 ticks in 3.00 s
   ...
   INFO: Window closed successfully
   ```

   Your frame count depends on your monitor: we got 174 frames in 3 s on a 60 Hz
   display (58 per second; the first frames are slower while the window appears). The
   tic count should be close to 35 x 3 = 105 on any machine; ours was 101 (102 on a
   second run). It is a little lower because `GetTime()` starts counting when the
   window is created, while `acc` only receives frame times: the very first
   `GetFrameTime()` returns 0 (no frame has been measured yet), and the last frame's
   time is never added.

   Your exact numbers will differ from run to run.

5. Experiments:
   - Remove `SetConfigFlags(FLAG_VSYNC_HINT);` and run again. The frame count jumps
     to hundreds or thousands (as fast as the GPU can go), but the tic count stays
     near 105 and the square moves at the same speed. When we tried it the program
     printed `window 640x480, 18453 frames, 102 ticks in 3.00 s`.
   - Replace `float t = acc * TICRATE;` with `float t = 1.0f;`. The square now jumps
     4 pixels at a time and looks less smooth, especially on a fast monitor.
   - Press Esc while it runs: the window closes early, because Esc is the default exit
     key.

## Checkpoint

You can now:

- open and close a raylib window and say what `InitWindow` sets up;
- explain why `SetConfigFlags` must come before `InitWindow`;
- list what `EndDrawing` does: flush the batch, swap buffers, measure time, wait,
  poll input;
- use `GetFrameTime` and `GetTime`;
- explain a fixed-rate tick with an accumulator, and why kDOOM uses 35 Hz;
- compute the interpolation fraction `t` and an interpolated position.

## Exercises

1. What does `WindowShouldClose` return if it is called before `InitWindow`? Cite the
   line.
2. A frame takes 0.1 s (10 frames per second). Starting from `acc = 0`, how many tics
   does `run_ticks` run in that frame and what is left in `acc`?
3. The game freezes for 3 seconds while Windows does something. How many tics does the
   next `run_ticks` call run, and why not 105?
4. In kDOOM, why does `GetFrameTime()` called inside `frame()` describe the previous
   frame?
5. The player was at y = -200 before the last tic and is at y = -180 now; `acc` is
   0.02 s. Where is the camera drawn?
6. Why would `SetConfigFlags(FLAG_VSYNC_HINT)` placed *after* `InitWindow` not turn on
   V-Sync?
7. Name the raylib function that actually shows the new picture on the GLFW platform,
   and the GLFW call inside it.

## Answers

1. `true`: `if (CORE.Window.ready) return CORE.Window.shouldClose; else return true;`
   `[raylib platforms/rcore_desktop_glfw.c:143]` - `[raylib platforms/rcore_desktop_glfw.c:144]`.
   `CORE.Window.ready` is only set once the window's OpenGL context works
   `[raylib platforms/rcore_desktop_glfw.c:1550]`.
2. `acc` becomes 0.1. 0.1 / 0.028571 = 3.5, so 3 tics run, and 0.1 - 3 x 0.028571 =
   0.014286 s stays in `acc` (half a tic).
3. `fminf(dt, 0.25f)` adds at most 0.25 s, so 0.25 x 35 = 8.75: 8 tics run, and 0.25 -
   8/35 = 0.021429 s remains. The game loses the rest of the frozen time instead of
   fast-forwarding through 105 tics.
4. The frame time is measured inside `EndDrawing` `[rcore.c:939]` - `[rcore.c:944]`,
   which runs at the end of the previous frame. `GetFrameTime` only returns that stored
   value `[rcore.c:1699]`.
5. `t = 0.02 x 35 = 0.7`; `lerp(-200, -180, 0.7) = -200 + 20 x 0.7 = -186`.
6. V-Sync is applied with `glfwSwapInterval(1)` while the platform creates the window,
   only if the flag is already set at that moment
   `[raylib platforms/rcore_desktop_glfw.c:1557]` - `[raylib platforms/rcore_desktop_glfw.c:1562]`.
   `SetConfigFlags` itself only stores the bits `[rcore.c:1884]`. (To change it after
   creation raylib offers `SetWindowState`, which kDOOM does not use.)
7. `SwapScreenBuffer`, called from `EndDrawing` `[rcore.c:937]`; it calls
   `glfwSwapBuffers(platform.handle)` `[raylib platforms/rcore_desktop_glfw.c:1040]`.

> **Next:** [Preamble 18 - Input](preamble-18-input.md)
