# Appendix 1 - Every raylib Function kDOOM Calls

> **Part of:** the appendices, after [Chapter 35 - The Complete Game](chapter-35-the-complete-game.md)
>
> **Purpose:** a complete reference to every raylib function, type and constant kDOOM uses, traced from its declaration in `raylib.h` into its implementation, with every place kDOOM calls it.

## How to read this appendix

kDOOM talks to raylib in only two source files. Both include the header with the same
line:

- `src/main.c` line 37: `#include "raylib.h"` `[kDOOM src/main.c:37]`
- `src/sound.c` line 32: `#include "raylib.h"` `[kDOOM src/sound.c:32]`

No other kDOOM file includes `raylib.h`, so the renderer, the game logic, the WAD reader
and the rest never touch raylib. They work on plain C arrays, and `main.c` and `sound.c`
hand the results to raylib.

The list in this appendix was produced by a script, not by memory. The script took the
name of every function declared with `RLAPI` in raylib 5.5's `raylib.h` (583 names) and
searched `src/*.c` and `src/*.h` for each one as a whole word:

```sh
R=path/to/raylib-5.5/src
grep -oP 'RLAPI\s+[^(]*?\b\K\w+(?=\()' $R/raylib.h | sort -u > fns.txt
for f in $(cat fns.txt); do grep -qw "$f" src/*.c src/*.h && echo "$f"; done
```

It printed exactly 32 names. Every one of them is described below. You can run the same
script yourself to check that nothing is missing.

Each entry has the same parts:

- **Declared:** the exact line from `raylib.h`, with its line number.
- **Implemented:** the file and line where the function body starts.
- **Key lines:** a short quote of the body (the lines that explain the behaviour).
- **What it does:** a plain description.
- **kDOOM calls it at:** every call site, as `file:line`.

Line numbers refer to raylib 5.5 (see [sources.md](sources.md)). `rcore.c`,
`rtextures.c` and `raudio.c` are in raylib's `src/` folder. Functions marked
`platforms/rcore_desktop_glfw.c` live in the desktop platform layer, which is the one
the prebuilt Windows library uses (it opens the window through GLFW).

### What `RLAPI` means

Every declaration starts with the word `RLAPI`. It is a macro defined at the top of
`raylib.h`:

```c
#ifndef RLAPI
    #define RLAPI       // Functions defined as 'extern' by default (implicit specifiers)
#endif
```

`[raylib.h:113-115]`. kDOOM links raylib as a static library (`-lraylib` in the
Makefile), so neither `BUILD_LIBTYPE_SHARED` nor `USE_LIBTYPE_SHARED` is defined and
`RLAPI` expands to nothing `[raylib.h:98-115]`. The declaration
`RLAPI void BeginDrawing(void);` is therefore the ordinary prototype
`void BeginDrawing(void);`.

### What `CORE` and `AUDIO` mean

Many raylib functions read or write one big global variable. In `rcore.c` it is

```c
CoreData CORE = { 0 };                      // Global CORE state context
```

`[rcore.c:373]`. It holds the window size, the keyboard and mouse state and the frame
timer. Because it starts as `{ 0 }`, every field is zero until a function sets it. In
`raudio.c` the audio state lives in a similar global called `AUDIO`; for example
`AUDIO.System.isReady` records whether the sound device opened (`[raudio.c:521]`).

## Summary table

| Function | Module | Declared | Implemented | kDOOM call sites |
|----------|--------|----------|-------------|------------------|
| `SetConfigFlags` | core | `[raylib.h:1095]` | `[rcore.c:1880]` | `src/main.c:368` |
| `InitWindow` | core | `[raylib.h:968]` | `[rcore.c:604]` | `src/main.c:369` |
| `DisableCursor` | core | `[raylib.h:1023]` | `[rcore_desktop_glfw.c:1025]` | `src/main.c:370` |
| `WindowShouldClose` | core | `[raylib.h:970]` | `[rcore_desktop_glfw.c:141]` | `src/main.c:728` |
| `CloseWindow` | core | `[raylib.h:969]` | `[rcore.c:722]` | `src/main.c:732` |
| `GetScreenWidth` | core | `[raylib.h:997]` | `[rcore.c:797]` | `src/main.c:653` |
| `GetScreenHeight` | core | `[raylib.h:998]` | `[rcore.c:803]` | `src/main.c:653` |
| `GetApplicationDirectory` | core | `[raylib.h:1135]` | `[rcore.c:2130]` | `src/main.c:303` |
| `BeginDrawing` | core | `[raylib.h:1028]` | `[rcore.c:870]` | `src/main.c:662` |
| `ClearBackground` | core | `[raylib.h:1027]` | `[rcore.c:863]` | `src/main.c:663` |
| `EndDrawing` | core | `[raylib.h:1029]` | `[rcore.c:887]` | `src/main.c:684` |
| `GetFrameTime` | core | `[raylib.h:1075]` | `[rcore.c:1697]` | `src/main.c:692`, `src/main.c:719` |
| `IsKeyPressed` | core (input) | `[raylib.h:1173]` | `[rcore.c:3118]` | `src/main.c:568`, `278`, `289`, `290`, `291`, `294` |
| `IsKeyDown` | core (input) | `[raylib.h:1175]` | `[rcore.c:3145]` | `src/main.c:601`, `311`, `312`, `313`, `314`, `395` |
| `IsMouseButtonDown` | core (input) | `[raylib.h:1197]` | `[rcore.c:3349]` | `src/main.c:607` |
| `GetMouseDelta` | core (input) | `[raylib.h:1203]` | `[rcore.c:3413]` | `src/main.c:718` |
| `UnloadImage` | textures | `[raylib.h:1331]` | `[rtextures.c:617]` | `src/main.c:373` |
| `GenImageColor` | textures | `[raylib.h:1337]` | `[rtextures.c:800]` | `src/main.c:371` |
| `LoadTextureFromImage` | textures | `[raylib.h:1413]` | `[rtextures.c:4116]` | `src/main.c:372` |
| `UnloadTexture` | textures | `[raylib.h:1417]` | `[rtextures.c:4294]` | `src/main.c:732` |
| `UpdateTexture` | textures | `[raylib.h:1420]` | `[rtextures.c:4335]` | `src/main.c:660` |
| `DrawTexturePro` | textures | `[raylib.h:1433]` | `[rtextures.c:4490]` | `src/main.c:670` |
| `InitAudioDevice` | audio | `[raylib.h:1627]` | `[raudio.c:459]` | `src/sound.c:104` |
| `CloseAudioDevice` | audio | `[raylib.h:1628]` | `[raudio.c:525]` | `src/sound.c:114` |
| `IsAudioDeviceReady` | audio | `[raylib.h:1629]` | `[raudio.c:544]` | `src/sound.c:105` |
| `LoadSoundFromWave` | audio | `[raylib.h:1638]` | `[raudio.c:924]` | `src/sound.c:69` |
| `LoadSoundAlias` | audio | `[raylib.h:1639]` | `[raudio.c:967]` | `src/sound.c:71` |
| `UnloadSound` | audio | `[raylib.h:1643]` | `[raudio.c:1018]` | `src/sound.c:112` |
| `UnloadSoundAlias` | audio | `[raylib.h:1644]` | `[raudio.c:1024]` | `src/sound.c:112` |
| `PlaySound` | audio | `[raylib.h:1649]` | `[raudio.c:1172]` | `src/sound.c:131` |
| `SetSoundVolume` | audio | `[raylib.h:1654]` | `[raudio.c:1206]` | `src/sound.c:129` |
| `SetSoundPan` | audio | `[raylib.h:1656]` | `[raudio.c:1218]` | `src/sound.c:130` |

In the table `rcore_desktop_glfw.c` is short for `platforms/rcore_desktop_glfw.c`.

The order in which kDOOM uses them over one run of the program is:

1. Start-up (`open_window`, `src/main.c:368-559`): `SetConfigFlags`, `InitWindow`,
   `DisableCursor`, then `sound_init` (which calls `InitAudioDevice` and
   `IsAudioDeviceReady`), then `GenImageColor`, `LoadTextureFromImage`, `UnloadImage`.
   `GetApplicationDirectory` is called even earlier, by `load_config` when the settings
   file is read (`src/main.c:303`).
2. Every frame (`frame`, `src/main.c:714-723`, inside the loop at `src/main.c:728`):
   `IsKeyPressed`, `GetMouseDelta`, `GetFrameTime`, `IsKeyDown`, `IsMouseButtonDown`,
   then the drawing calls `UpdateTexture`, `BeginDrawing`, `ClearBackground`,
   `GetScreenWidth`, `GetScreenHeight`, `DrawTexturePro`, `EndDrawing`. Whenever a sound
   starts: `LoadSoundFromWave` and `LoadSoundAlias` (first use only), then
   `SetSoundVolume`, `SetSoundPan`, `PlaySound`.
3. Shut-down (`src/main.c:732`): `UnloadTexture`, then `sound_close` (which calls
   `UnloadSoundAlias`, `UnloadSound` and `CloseAudioDevice`), then `CloseWindow`.

---

## Part 1 - The window and the frame (module `rcore`)

### 1. SetConfigFlags

**Declared:**

```c
RLAPI void SetConfigFlags(unsigned int flags);                    // Setup init configuration flags (view FLAGS)
```

`[raylib.h:1095]`

**Implemented:** `[rcore.c:1880]`

```c
void SetConfigFlags(unsigned int flags)
{
    // Selected flags are set but not evaluated at this point,
    // flag evaluation happens at InitWindow() or SetWindowState()
    CORE.Window.flags |= flags;
}
```

`[rcore.c:1880-1885]`

**What it does:** it ORs the given bits into `CORE.Window.flags` and does nothing else.
The bits take effect later, inside `InitWindow`. That is why it must be called before
`InitWindow`. kDOOM passes `FLAG_VSYNC_HINT` (value `0x00000040`, `[raylib.h:542]`).
When the desktop platform creates the window it checks that bit:

```c
        glfwSwapInterval(0);        // No V-Sync by default
        ...
        if (CORE.Window.flags & FLAG_VSYNC_HINT)
        {
            // WARNING: It seems to hit a critical render path in Intel HD Graphics
            glfwSwapInterval(1);
            TRACELOG(LOG_INFO, "DISPLAY: Trying to enable VSYNC");
        }
```

`[platforms/rcore_desktop_glfw.c:1552-1562]`. A swap interval of 1 asks the graphics
driver to wait for the monitor's next refresh before showing a new picture (V-Sync).
This caps kDOOM's frame rate at the monitor's refresh rate and prevents tearing. kDOOM
never calls `SetTargetFPS` (`[raylib.h:1074]`); grep `src/` finds no call. So
`CORE.Time.target` stays 0 and the wait inside `EndDrawing` (`[rcore.c:947-956]`) never
runs: V-Sync alone paces the loop.

**kDOOM calls it at:** `src/main.c:368`

```c
static void make_texture(void) {
```

### 2. InitWindow

**Declared:**

```c
RLAPI void InitWindow(int width, int height, const char *title);  // Initialize window and OpenGL context
```

`[raylib.h:968]`

**Implemented:** `[rcore.c:604]`. Key lines:

```c
    TRACELOG(LOG_INFO, "Initializing raylib %s", RAYLIB_VERSION);
...
    // Initialize window data
    CORE.Window.screen.width = width;
    CORE.Window.screen.height = height;
    CORE.Window.eventWaiting = false;
    CORE.Window.screenScale = MatrixIdentity();     // No draw scaling required by default
    if ((title != NULL) && (title[0] != 0)) CORE.Window.title = title;

    // Initialize global input state
    memset(&CORE.Input, 0, sizeof(CORE.Input));     // Reset CORE.Input structure to 0
    CORE.Input.Keyboard.exitKey = KEY_ESCAPE;
...
    InitPlatform();
...
    rlglInit(CORE.Window.currentFbo.width, CORE.Window.currentFbo.height);
    isGpuReady = true; // Flag to note GPU has been initialized successfully
```

`[rcore.c:606]`, `[rcore.c:655-667]`, `[rcore.c:671]`, `[rcore.c:676-677]`

**What it does:** it stores the requested size and title in `CORE.Window`, clears all
input state, sets the exit key to Escape, then calls `InitPlatform` (which, in the GLFW
platform layer, creates the operating-system window and the OpenGL context), and
finally `rlglInit`, which prepares raylib's OpenGL drawing layer. It prints several
`INFO:` lines to the console (the first one is "Initializing raylib 5.5"), which is
the log you see in the terminal when kDOOM starts. The line
`CORE.Input.Keyboard.exitKey = KEY_ESCAPE;` (`[rcore.c:664]`) is why pressing Escape
quits kDOOM: see `WindowShouldClose` below.

**kDOOM calls it at:** `src/main.c:369`

```c
  InitWindow(win_w, win_h, "kDOOM");
```

`win_w` and `win_h` start as 2304 and 1728 (`src/main.c:59`, `src/main.c:61`) and can
be changed by `kdoom.cfg`.

### 3. DisableCursor

**Declared:**

```c
RLAPI void DisableCursor(void);                                   // Disables cursor (lock cursor)
```

`[raylib.h:1023]`

**Implemented:** `[platforms/rcore_desktop_glfw.c:1025]`

```c
void DisableCursor(void)
{
    glfwSetInputMode(platform.handle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Set cursor position in the middle
    SetMousePosition(CORE.Window.screen.width/2, CORE.Window.screen.height/2);

    if (glfwRawMouseMotionSupported()) glfwSetInputMode(platform.handle, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);

    CORE.Input.Mouse.cursorHidden = true;
}
```

`[platforms/rcore_desktop_glfw.c:1025-1035]`

**What it does:** it hides the mouse pointer and locks it to the window
(`GLFW_CURSOR_DISABLED`), centres it, and turns on raw mouse motion when the system
supports it. With the cursor disabled, moving the mouse never hits the edge of the
screen, so `GetMouseDelta` keeps reporting movement forever. That is what lets the
player turn without limit.

**kDOOM calls it at:** `src/main.c:370`

```c
  DisableCursor();
```

### 4. WindowShouldClose

**Declared:**

```c
RLAPI bool WindowShouldClose(void);                               // Check if application should close (KEY_ESCAPE pressed or windows close icon clicked)
```

`[raylib.h:970]`

**Implemented:** `[platforms/rcore_desktop_glfw.c:141]`

```c
bool WindowShouldClose(void)
{
    if (CORE.Window.ready) return CORE.Window.shouldClose;
    else return true;
}
```

`[platforms/rcore_desktop_glfw.c:141-145]`

**What it does:** it returns the flag `CORE.Window.shouldClose`. The flag is set once per
frame, at the end of input polling:

```c
    CORE.Window.shouldClose = glfwWindowShouldClose(platform.handle);
```

`[platforms/rcore_desktop_glfw.c:1260]`. GLFW's own "should close" flag becomes true
when the user clicks the window's close button, or when the keyboard callback sees the
exit key:

```c
    if ((key == CORE.Input.Keyboard.exitKey) && (action == GLFW_PRESS)) glfwSetWindowShouldClose(platform.handle, GLFW_TRUE);
```

`[platforms/rcore_desktop_glfw.c:1814]`. kDOOM never calls `SetExitKey`
(`[raylib.h:1180]`), so the exit key stays `KEY_ESCAPE` (`[rcore.c:664]`).

**kDOOM calls it at:** `src/main.c:728`

```c
  while (!WindowShouldClose())
    frame();
```

### 5. CloseWindow

**Declared:**

```c
RLAPI void CloseWindow(void);                                     // Close window and unload OpenGL context
```

`[raylib.h:969]`

**Implemented:** `[rcore.c:722]`. Key lines:

```c
    rlglClose();                // De-init rlgl

    // De-initialize platform
    //--------------------------------------------------------------
    ClosePlatform();
    //--------------------------------------------------------------

    CORE.Window.ready = false;
    TRACELOG(LOG_INFO, "Window closed successfully");
```

`[rcore.c:737-745]`

**What it does:** it shuts down the OpenGL drawing layer, destroys the window through the
platform layer, marks the window as not ready and prints "Window closed successfully".
It must come after every texture is unloaded, because unloading a texture needs the
OpenGL context that `CloseWindow` destroys. kDOOM respects that order.

**kDOOM calls it at:** `src/main.c:732`

```c
  UnloadTexture(tex), sound_close(), CloseWindow();
```

The comma operator evaluates the three calls left to right `[C11 6.5.17]`, so the
texture goes first and the window last.

### 6. GetScreenWidth

**Declared:**

```c
RLAPI int GetScreenWidth(void);                                   // Get current screen width
```

`[raylib.h:997]`

**Implemented:** `[rcore.c:797]`

```c
int GetScreenWidth(void)
{
    return CORE.Window.screen.width;
}
```

`[rcore.c:797-800]`

**What it does:** returns the window width in screen pixels as stored in `CORE`
(first set by `InitWindow` at `[rcore.c:656]`).

**kDOOM calls it at:** `src/main.c:653`, inside `fit_rect`:

```c
  float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
```

### 7. GetScreenHeight

**Declared:**

```c
RLAPI int GetScreenHeight(void);                                  // Get current screen height
```

`[raylib.h:998]`

**Implemented:** `[rcore.c:803]`

```c
int GetScreenHeight(void)
{
    return CORE.Window.screen.height;
}
```

`[rcore.c:803-806]`

**What it does:** returns the window height, the twin of `GetScreenWidth`.

**kDOOM calls it at:** `src/main.c:653` (the same line as `GetScreenWidth`). With the
default 2304 x 1728 window, `sw / sh` is exactly 4/3, so `fit_rect` returns the whole
window: `{0, 0, 2304, 1728}`.

### 8. GetApplicationDirectory

**Declared:**

```c
RLAPI const char *GetApplicationDirectory(void);                  // Get the directory of the running application (uses static string)
```

`[raylib.h:1135]`

**Implemented:** `[rcore.c:2130]`. The Windows branch:

```c
    static char appDir[MAX_FILEPATH_LENGTH] = { 0 };
    memset(appDir, 0, MAX_FILEPATH_LENGTH);

#if defined(_WIN32)
    int len = 0;
...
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

`[rcore.c:2132-2154]`. The Linux branch does the same with `readlink("/proc/self/exe")`
and `'/'` (`[rcore.c:2161-2180]`).

**What it does:** it asks the operating system for the full path of the running `.exe`,
then cuts the string just after the last path separator. The result is the folder that
holds the program, ending with `\` on Windows or `/` on Linux, for example
`C:\Users\Kevin\Desktop\kDOOM\`. The string lives in a `static` buffer inside the
function, so the caller must use or copy it before calling the function again.

**kDOOM calls it at:** `src/main.c:303`, inside `open_config`:

```c
  snprintf(path, sizeof(path), "%s%s", GetApplicationDirectory(), CONFIG_FILE);
```

`snprintf` copies the folder and `"kdoom.cfg"` (`src/main.c:44`) into kDOOM's own
`path` buffer, so the static buffer is used once and never kept. This is how kDOOM finds
`kdoom.cfg` next to the program when it is started from another folder.

### 9. BeginDrawing

**Declared:**

```c
RLAPI void BeginDrawing(void);                                    // Setup canvas (framebuffer) to start drawing
```

`[raylib.h:1028]`

**Implemented:** `[rcore.c:870]`

```c
    CORE.Time.current = GetTime();      // Number of elapsed seconds since InitTimer()
    CORE.Time.update = CORE.Time.current - CORE.Time.previous;
    CORE.Time.previous = CORE.Time.current;

    rlLoadIdentity();                   // Reset current matrix (modelview)
    rlMultMatrixf(MatrixToFloat(CORE.Window.screenScale)); // Apply screen scaling
```

`[rcore.c:875-880]`

**What it does:** it records how long the "update" part of the frame took (the time
since the previous `EndDrawing`) and resets the drawing transform. It does not clear the
screen; that is `ClearBackground`'s job.

**kDOOM calls it at:** `src/main.c:662`, inside `present`.

### 10. ClearBackground

**Declared:**

```c
RLAPI void ClearBackground(Color color);                          // Set background color (framebuffer clear color)
```

`[raylib.h:1027]`

**Implemented:** `[rcore.c:863]`

```c
void ClearBackground(Color color)
{
    rlClearColor(color.r, color.g, color.b, color.a);   // Set clear color
    rlClearScreenBuffers();                             // Clear current framebuffers
}
```

`[rcore.c:863-867]`

**What it does:** fills the whole window with one colour. kDOOM passes `BLACK`. This
matters when the window is not 4:3: `fit_rect` then leaves bars at the sides or at the
top and bottom, and those bars stay black.

**kDOOM calls it at:** `src/main.c:663`

```c
  ClearBackground(BLACK);
```

### 11. EndDrawing

**Declared:**

```c
RLAPI void EndDrawing(void);                                      // End canvas drawing and swap buffers (double buffering)
```

`[raylib.h:1029]`

**Implemented:** `[rcore.c:887]`. Key lines:

```c
    rlDrawRenderBatchActive();      // Update and draw internal render batch
...
    SwapScreenBuffer();                  // Copy back buffer to front buffer (screen)

    // Frame time control system
    CORE.Time.current = GetTime();
    CORE.Time.draw = CORE.Time.current - CORE.Time.previous;
    CORE.Time.previous = CORE.Time.current;

    CORE.Time.frame = CORE.Time.update + CORE.Time.draw;
...
    PollInputEvents();      // Poll user events (before next frame update)
```

`[rcore.c:889]`, `[rcore.c:937-944]`, `[rcore.c:958]`

**What it does:** four jobs, in this order.

1. `rlDrawRenderBatchActive` sends all queued drawing (kDOOM's one textured rectangle)
   to the graphics card.
2. `SwapScreenBuffer` shows the finished picture. On the desktop it is
   `glfwSwapBuffers(platform.handle);` `[platforms/rcore_desktop_glfw.c:1038-1040]`.
   With V-Sync on, this is where the program waits for the monitor.
3. It measures the frame time: `CORE.Time.frame` is update time plus draw time. That is
   the value `GetFrameTime` returns.
4. `PollInputEvents` reads the keyboard and mouse for the next frame (see Part 2).

**kDOOM calls it at:** `src/main.c:684`, inside `present`.

### 12. GetFrameTime

**Declared:**

```c
RLAPI float GetFrameTime(void);                                   // Get time in seconds for last frame drawn (delta time)
```

`[raylib.h:1075]`

**Implemented:** `[rcore.c:1697]`

```c
float GetFrameTime(void)
{
    return (float)CORE.Time.frame;
}
```

`[rcore.c:1697-1700]`

**What it does:** returns the length of the previous frame in seconds, as measured by
`EndDrawing`. On a 60 Hz monitor with V-Sync it is close to 1/60 = 0.0167.

**kDOOM calls it at:**

- `src/main.c:719`: `run_ticks(GetFrameTime());` - feeds the fixed 35 Hz tick
  accumulator. With 0.0167 seconds per frame and ticks of 1/35 = 0.0286 seconds, kDOOM
  runs a tick on about 7 frames out of 12.
- `src/main.c:692`: `map_scale *= powf(2.0f, d * GetFrameTime());` - automap zoom that
  doubles once per second while `=` is held.

---

## Part 2 - Keyboard and mouse (module `rcore`, input)

### How raylib's input state works

raylib keeps two arrays for the keyboard, `currentKeyState` and `previousKeyState`,
each `MAX_KEYBOARD_KEYS` (512, `[config.h:80]`) entries long. Two things write them:

1. GLFW calls `KeyCallback` whenever a key changes. It writes the current state:

   ```c
       if (action == GLFW_RELEASE) CORE.Input.Keyboard.currentKeyState[key] = 0;
       else if(action == GLFW_PRESS) CORE.Input.Keyboard.currentKeyState[key] = 1;
   ```

   `[platforms/rcore_desktop_glfw.c:1797-1798]`

2. `PollInputEvents`, called at the end of every `EndDrawing`, first copies current to
   previous and then asks GLFW to deliver the waiting events (which runs the callbacks):

   ```c
       for (int i = 0; i < MAX_KEYBOARD_KEYS; i++)
       {
           CORE.Input.Keyboard.previousKeyState[i] = CORE.Input.Keyboard.currentKeyState[i];
           CORE.Input.Keyboard.keyRepeatInFrame[i] = 0;
       }

       // Register previous mouse states
       for (int i = 0; i < MAX_MOUSE_BUTTONS; i++) CORE.Input.Mouse.previousButtonState[i] = CORE.Input.Mouse.currentButtonState[i];
   ...
       // Register previous mouse position
       CORE.Input.Mouse.previousPosition = CORE.Input.Mouse.currentPosition;
   ...
       else glfwPollEvents();      // Poll input events: keyboard/mouse/window events (callbacks) -> Update keys state
   ```

   `[platforms/rcore_desktop_glfw.c:1145-1159]`, `[platforms/rcore_desktop_glfw.c:1255]`

So between two `EndDrawing` calls the arrays hold a frozen snapshot: "previous" is how
the keys were one frame ago and "current" is how they are now. A "pressed" event is
visible for exactly one frame. kDOOM runs its game logic in ticks, and a frame can have
zero ticks, so it latches presses every frame (`poll_keys`, `src/main.c:581-589`) and
clears the latches only after a tick uses them (`src/main.c:622`).

### 13. IsKeyPressed

**Declared:**

```c
RLAPI bool IsKeyPressed(int key);                             // Check if a key has been pressed once
```

`[raylib.h:1173]`

**Implemented:** `[rcore.c:3118]`

```c
    bool pressed = false;

    if ((key > 0) && (key < MAX_KEYBOARD_KEYS))
    {
        if ((CORE.Input.Keyboard.previousKeyState[key] == 0) && (CORE.Input.Keyboard.currentKeyState[key] == 1)) pressed = true;
    }

    return pressed;
```

`[rcore.c:3121-3128]`

**What it does:** true only in the one frame in which the key went from up (0) to down
(1). Holding the key does not repeat it. A key number outside 1-511 gives false.

**kDOOM calls it at:**

- `src/main.c:568`: `show_map ^= IsKeyPressed(KEY_TAB);` - toggle the automap.
- `src/main.c:571`: `if (!IsKeyPressed(KEY_Z))` - god mode toggle.
- `src/main.c:582`: `latch_use |= IsKeyPressed(KEY_E);` - use.
- `src/main.c:583`: `latch_jump |= IsKeyPressed(KEY_SPACE);` - jump.
- `src/main.c:584`: `latch_next |= IsKeyPressed(KEY_DOWN);` - next weapon.
- `src/main.c:587`: `if (IsKeyPressed(KEY_ZERO + k))` - weapon keys 1 to 7. This works
  because the digit keys have consecutive codes: `KEY_ZERO` is 48 (`[raylib.h:584]`), so
  `KEY_ZERO + 1` is 49, the code of key `1`.

### 14. IsKeyDown

**Declared:**

```c
RLAPI bool IsKeyDown(int key);                                // Check if a key is being pressed
```

`[raylib.h:1175]`

**Implemented:** `[rcore.c:3145]`

```c
    bool down = false;

    if ((key > 0) && (key < MAX_KEYBOARD_KEYS))
    {
        if (CORE.Input.Keyboard.currentKeyState[key] == 1) down = true;
    }

    return down;
```

`[rcore.c:3147-3154]`

**What it does:** true in every frame while the key is held.

**kDOOM calls it at:**

- `src/main.c:601`: `float speed = IsKeyDown(KEY_LEFT_SHIFT) ? 0.78f : 1.56f;` - walk.
- `src/main.c:604`: `c.forward = speed * (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S));`
- `src/main.c:605`: `c.side = speed * 0.8f * (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));`
- `src/main.c:606`: `c.turn = 0.09f * (float)(IsKeyDown(KEY_LEFT) - IsKeyDown(KEY_RIGHT));`
- `src/main.c:607`: `c.attack = IsKeyDown(KEY_UP) || IsMouseButtonDown(MOUSE_BUTTON_LEFT);`
- `src/main.c:691`: `float d = (float)(IsKeyDown(KEY_EQUAL) - IsKeyDown(KEY_MINUS));`

The pattern `IsKeyDown(A) - IsKeyDown(B)` subtracts two `bool` values. Each is promoted
to `int` (0 or 1) `[C11 6.3.1.1]`, so the result is -1, 0 or +1: one axis from two
keys.

### 15. IsMouseButtonDown

**Declared:**

```c
RLAPI bool IsMouseButtonDown(int button);                     // Check if a mouse button is being pressed
```

`[raylib.h:1197]`

**Implemented:** `[rcore.c:3349]`

```c
    bool down = false;

    if (CORE.Input.Mouse.currentButtonState[button] == 1) down = true;

    // NOTE: Touches are considered like mouse buttons
    if (CORE.Input.Touch.currentTouchState[button] == 1) down = true;

    return down;
```

`[rcore.c:3351-3358]`

**What it does:** true while the given button is held. The state is written by
`MouseButtonCallback`:
`CORE.Input.Mouse.currentButtonState[button] = action;`
`[platforms/rcore_desktop_glfw.c:1841]`. Unlike `IsKeyDown`, there is no range check,
so the caller must pass a valid button number; kDOOM passes `MOUSE_BUTTON_LEFT` (0,
`[raylib.h:700]`).

**kDOOM calls it at:** `src/main.c:607` (fire).

### 16. GetMouseDelta

**Declared:**

```c
RLAPI Vector2 GetMouseDelta(void);                            // Get mouse delta between frames
```

`[raylib.h:1203]`

**Implemented:** `[rcore.c:3413]`

```c
Vector2 GetMouseDelta(void)
{
    Vector2 delta = { 0 };

    delta.x = CORE.Input.Mouse.currentPosition.x - CORE.Input.Mouse.previousPosition.x;
    delta.y = CORE.Input.Mouse.currentPosition.y - CORE.Input.Mouse.previousPosition.y;

    return delta;
}
```

`[rcore.c:3413-3421]`

**What it does:** returns how far the mouse moved since the previous frame, in pixels.
`currentPosition` is written by `MouseCursorPosCallback`
(`[platforms/rcore_desktop_glfw.c:1873-1876]`) and `previousPosition` is copied in
`PollInputEvents` (`[platforms/rcore_desktop_glfw.c:1159]`). Positive `x` means the
mouse moved right.

**kDOOM calls it at:** `src/main.c:718`

```c
    g_player.mo->angle -= GetMouseDelta().x * 0.003f;
```

Moving the mouse right by 100 pixels subtracts 0.3 radians (about 17 degrees) from the
player's angle, which turns the view to the right.
Mouse turning is applied once per frame, not per tick, so it feels immediate.

---

## Part 3 - Images and textures (module `rtextures`)

An `Image` lives in ordinary memory (RAM) and the CPU can read and write it. A
`Texture2D` lives on the graphics card (VRAM) and only the GPU can draw it
(`[raylib.h:262]`, `[raylib.h:271]`). kDOOM creates one 320 x 200 texture at start-up,
and every frame replaces its pixels and draws it stretched over the window.

### 17. GenImageColor

**Declared:**

```c
RLAPI Image GenImageColor(int width, int height, Color color);                                           // Generate image: plain color
```

`[raylib.h:1337]`

**Implemented:** `[rtextures.c:800]`

```c
Image GenImageColor(int width, int height, Color color)
{
    Color *pixels = (Color *)RL_CALLOC(width*height, sizeof(Color));

    for (int i = 0; i < width*height; i++) pixels[i] = color;

    Image image = {
        .data = pixels,
        .width = width,
        .height = height,
        .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,
        .mipmaps = 1
    };

    return image;
}
```

`[rtextures.c:800-815]`

**What it does:** allocates `width * height` pixels of 4 bytes each on the heap, fills
them with one colour, and returns an `Image` whose format is
`PIXELFORMAT_UNCOMPRESSED_R8G8B8A8` (32 bits per pixel, `[raylib.h:840]`). For kDOOM:
320 x 200 = 64000 pixels, 256000 bytes, all black.

**kDOOM calls it at:** `src/main.c:371`

```c
  Image img = GenImageColor(g_fb_w, g_fb_h, BLACK);
```

`SCREEN_W` is 320 and `SCREEN_H` is 200 (`src/render.h:43`, `src/render.h:45`). kDOOM
only needs the image to get a texture of the right size and format.

### 18. LoadTextureFromImage

**Declared:**

```c
RLAPI Texture2D LoadTextureFromImage(Image image);                                                       // Load texture from image data
```

`[raylib.h:1413]`

**Implemented:** `[rtextures.c:4116]`

```c
    Texture2D texture = { 0 };

    if ((image.width != 0) && (image.height != 0))
    {
        texture.id = rlLoadTexture(image.data, image.width, image.height, image.format, image.mipmaps);
    }
    else TRACELOG(LOG_WARNING, "IMAGE: Data is not valid to load texture");

    texture.width = image.width;
    texture.height = image.height;
    texture.mipmaps = image.mipmaps;
    texture.format = image.format;

    return texture;
```

`[rtextures.c:4118-4131]`

**What it does:** copies the image's pixels to the graphics card and returns a
`Texture2D` that records the OpenGL texture number (`id`), size and format. The comment
above it says "image is not unloaded, it must be done manually" (`[rtextures.c:4115]`).
Inside `rlLoadTexture` (`[rlgl.h:3177]`) the texture gets nearest-neighbour filtering:

```c
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);  // Alternative: GL_LINEAR
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);  // Alternative: GL_LINEAR
```

`[rlgl.h:3304-3305]`. Nearest filtering is why the 320 x 200 picture, stretched to a
large window, shows sharp square pixels like the original game instead of a blur. On
success rlgl prints a line such as
`INFO: TEXTURE: [ID 3] Texture loaded successfully (320x200 | R8G8B8A8 | 1 mipmaps)`
(format string at `[rlgl.h:3323]`; the id number depends on the run).

**kDOOM calls it at:** `src/main.c:372`

```c
  tex = LoadTextureFromImage(img);
```

`tex` is the file-scope `static Texture2D tex;` at `src/main.c:109`.

### 19. UnloadImage

**Declared:**

```c
RLAPI void UnloadImage(Image image);                                                                     // Unload image from CPU memory (RAM)
```

`[raylib.h:1331]`

**Implemented:** `[rtextures.c:617]`

```c
void UnloadImage(Image image)
{
    RL_FREE(image.data);
}
```

`[rtextures.c:617-620]`

**What it does:** frees the pixel memory. `RL_FREE(ptr)` is `free(ptr)` by default
(`[raylib.h:141-143]`). After `LoadTextureFromImage` the GPU has its own copy, so the RAM
copy can go.

**kDOOM calls it at:** `src/main.c:373`

```c
  UnloadImage(img);
```

### 20. UpdateTexture

**Declared:**

```c
RLAPI void UpdateTexture(Texture2D texture, const void *pixels);                                         // Update GPU texture with new data
```

`[raylib.h:1420]`

**Implemented:** `[rtextures.c:4335]`

```c
// NOTE: pixels data must match texture.format
void UpdateTexture(Texture2D texture, const void *pixels)
{
    rlUpdateTexture(texture.id, 0, 0, texture.width, texture.height, texture.format, pixels);
}
```

`[rtextures.c:4334-4338]`. `rlUpdateTexture` binds the texture and calls OpenGL:

```c
        glTexSubImage2D(GL_TEXTURE_2D, 0, offsetX, offsetY, width, height, glFormat, glType, data);
```

`[rlgl.h:3494]`

**What it does:** replaces every pixel of the texture with the data at `pixels`. The
data must be in the texture's format, so for kDOOM it must be `width * height` values of
4 bytes (R, G, B, A). kDOOM's `rgba` array is exactly that: `static Color
rgba[SCREEN_W * SCREEN_H];` (`src/main.c:105`), filled by `convert`
(`src/main.c:654-655`) from the 8-bit framebuffer and the palette.

**kDOOM calls it at:** `src/main.c:660`

```c
      fb[i] |= 0xFF000000u;
```

### 21. DrawTexturePro

**Declared:**

```c
RLAPI void DrawTexturePro(Texture2D texture, Rectangle source, Rectangle dest, Vector2 origin, float rotation, Color tint); // Draw a part of a texture defined by a rectangle with 'pro' parameters
```

`[raylib.h:1433]`

**Implemented:** `[rtextures.c:4490]`. Key lines (the no-rotation path kDOOM uses):

```c
    if (texture.id > 0)
    {
        float width = (float)texture.width;
        float height = (float)texture.height;
...
        if (rotation == 0.0f)
        {
            float x = dest.x - origin.x;
            float y = dest.y - origin.y;
            topLeft = (Vector2){ x, y };
            topRight = (Vector2){ x + dest.width, y };
            bottomLeft = (Vector2){ x, y + dest.height };
            bottomRight = (Vector2){ x + dest.width, y + dest.height };
        }
...
        rlSetTexture(texture.id);
        rlBegin(RL_QUADS);

            rlColor4ub(tint.r, tint.g, tint.b, tint.a);
...
            else rlTexCoord2f(source.x/width, source.y/height);
            rlVertex2f(topLeft.x, topLeft.y);
```

`[rtextures.c:4493-4497]`, `[rtextures.c:4512-4520]`, `[rtextures.c:4543-4552]`

**What it does:** draws one rectangle (a "quad") on the screen at `dest`, painted with
the part of the texture given by `source`. Texture coordinates are `source` divided by
the texture size, so a `source` of `{0, 0, 320, 200}` on a 320 x 200 texture is the
whole texture (0.0 to 1.0 in both directions). `origin` is subtracted from the
destination corner, `rotation` is in degrees, and every texel is multiplied by `tint`;
`WHITE` (255, 255, 255, 255) leaves the colours unchanged.

**kDOOM calls it at:** `src/main.c:670-677`

```c
      SetShaderValue(post_shader, loc_ao, &cfg_ao, SHADER_UNIFORM_FLOAT);
    float fxaa = cfg_fxaa ? 1.0f : 0.0f;
    if (loc_fxaa >= 0)
      SetShaderValue(post_shader, loc_fxaa, &fxaa, SHADER_UNIFORM_FLOAT);
    if (loc_pixelscale >= 0)
      SetShaderValue(post_shader, loc_pixelscale, &scale, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(post_shader);
    DrawTexturePro(tex, (Rectangle){0, 0, (float)g_fb_w, (float)g_fb_h}, dst,
```

The source is the whole 320 x 200 framebuffer, the destination is the largest 4:3
rectangle that fits the window (`fit_rect`, `src/main.c:653-653`), no origin offset, no
rotation, no tint. Note that the framebuffer is 320 x 200 (16:10) but it is shown at 4:3,
which stretches each pixel to be 1.2 times taller than wide.

### 22. UnloadTexture

**Declared:**

```c
RLAPI void UnloadTexture(Texture2D texture);                                                             // Unload texture from GPU memory (VRAM)
```

`[raylib.h:1417]`

**Implemented:** `[rtextures.c:4294]`

```c
void UnloadTexture(Texture2D texture)
{
    if (texture.id > 0)
    {
        rlUnloadTexture(texture.id);

        TRACELOG(LOG_INFO, "TEXTURE: [ID %i] Unloaded texture data from VRAM (GPU)", texture.id);
    }
}
```

`[rtextures.c:4294-4302]`

**What it does:** frees the texture on the graphics card and prints an `INFO:` line.

**kDOOM calls it at:** `src/main.c:732`

```c
  UnloadTexture(tex), sound_close(), CloseWindow();
```

---

## Part 4 - Sound (module `raudio`)

raudio plays sound through miniaudio. The output device is opened as 32-bit float,
2 channels (stereo), at the device's own sample rate:

```c
#define AUDIO_DEVICE_FORMAT    ma_format_f32    // Device output format (miniaudio: float-32bit)
#define AUDIO_DEVICE_CHANNELS              2    // Device output channels: stereo
#define AUDIO_DEVICE_SAMPLE_RATE           0    // Device sample rate (device default)
```

`[config.h:256-258]`. Every `Sound` is converted to that format when it is loaded.

### 23. InitAudioDevice

**Declared:**

```c
RLAPI void InitAudioDevice(void);                                     // Initialize audio device and context
```

`[raylib.h:1627]`

**Implemented:** `[raudio.c:459]`. Key lines:

```c
    ma_result result = ma_context_init(NULL, 0, &ctxConfig, &AUDIO.System.context);
    if (result != MA_SUCCESS)
    {
        TRACELOG(LOG_WARNING, "AUDIO: Failed to initialize context");
        return;
    }
...
    config.playback.format = AUDIO_DEVICE_FORMAT;
    config.playback.channels = AUDIO_DEVICE_CHANNELS;
...
    config.sampleRate = AUDIO_DEVICE_SAMPLE_RATE;
    config.dataCallback = OnSendAudioDataToDevice;
...
    result = ma_device_start(&AUDIO.System.device);
...
    TRACELOG(LOG_INFO, "AUDIO: Device initialized successfully");
...
    AUDIO.System.isReady = true;
```

`[raudio.c:465-470]`, `[raudio.c:476-482]`, `[raudio.c:505]`, `[raudio.c:514]`,
`[raudio.c:521]`

**What it does:** opens the default playback device with miniaudio and starts it. From
then on miniaudio calls `OnSendAudioDataToDevice` on its own thread whenever the sound
card needs more samples, and raylib mixes all playing sounds into that buffer. If any
step fails, it prints a `WARNING:` line and returns early, leaving
`AUDIO.System.isReady` false. It never stops the program, so a computer with no sound
device still runs kDOOM, silently.

**kDOOM calls it at:** `src/sound.c:104`, in `sound_init`.

### 24. IsAudioDeviceReady

**Declared:**

```c
RLAPI bool IsAudioDeviceReady(void);                                  // Check if audio device has been initialized successfully
```

`[raylib.h:1629]`

**Implemented:** `[raudio.c:544]`

```c
bool IsAudioDeviceReady(void)
{
    return AUDIO.System.isReady;
}
```

`[raudio.c:544-547]`

**What it does:** reports whether `InitAudioDevice` got all the way to
`AUDIO.System.isReady = true`.

**kDOOM calls it at:** `src/sound.c:105`

```c
  ready = IsAudioDeviceReady();
```

kDOOM stores the answer in its own `ready` flag (`src/sound.c:56`), and `sound_play`
and `sound_close` do nothing when it is false (`src/sound.c:109-114`,
`src/sound.c:124`).

### 25. LoadSoundFromWave

**Declared:**

```c
RLAPI Sound LoadSoundFromWave(Wave wave);                             // Load sound from wave data
```

`[raylib.h:1638]`

**Implemented:** `[raudio.c:924]`. Key lines:

```c
    if (wave.data != NULL)
    {
...
        ma_format formatIn = ((wave.sampleSize == 8)? ma_format_u8 : ((wave.sampleSize == 16)? ma_format_s16 : ma_format_f32));
        ma_uint32 frameCountIn = wave.frameCount;

        ma_uint32 frameCount = (ma_uint32)ma_convert_frames(NULL, 0, AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, NULL, frameCountIn, formatIn, wave.channels, wave.sampleRate);
...
        AudioBuffer *audioBuffer = LoadAudioBuffer(AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, frameCount, AUDIO_BUFFER_USAGE_STATIC);
...
        frameCount = (ma_uint32)ma_convert_frames(audioBuffer->data, frameCount, AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, wave.data, frameCountIn, formatIn, wave.channels, wave.sampleRate);
```

`[raudio.c:928]`, `[raudio.c:939-945]`, `[raudio.c:952]`

**What it does:** converts the whole wave, once, into the device format (float, stereo,
device rate) inside a new audio buffer that the `Sound` owns. A `sampleSize` of 8 means
unsigned 8-bit samples (`ma_format_u8`). The `Wave`'s own memory is only read, never
kept or freed, so it can point straight into a WAD lump.

**kDOOM calls it at:** `src/sound.c:69`, in `load_sfx`:

```c
  int count = wad_i32(l->data + 4) - 32;
  Wave w = {(unsigned)(count > 0 ? count : 0),
            (unsigned)(wad_i16(l->data + 2) & 0xFFFF), 8, 1,
            (void *)(l->data + 24)};
  s->voice[0] = LoadSoundFromWave(w);
```

`src/sound.c:65-69`. The five values fill the `Wave` fields in order: frame count,
sample rate, sample size 8 bits, 1 channel (mono), and a pointer to the samples inside
the lump (see the `Wave` type below).

### 26. LoadSoundAlias

**Declared:**

```c
RLAPI Sound LoadSoundAlias(Sound source);                             // Create a new sound that shares the same sample data as the source sound, does not own the sound data
```

`[raylib.h:1639]`

**Implemented:** `[raudio.c:967]`. Key lines:

```c
    if (source.stream.buffer->data != NULL)
    {
        AudioBuffer *audioBuffer = LoadAudioBuffer(AUDIO_DEVICE_FORMAT, AUDIO_DEVICE_CHANNELS, AUDIO.System.device.sampleRate, 0, AUDIO_BUFFER_USAGE_STATIC);
...
        audioBuffer->sizeInFrames = source.stream.buffer->sizeInFrames;
        audioBuffer->volume = source.stream.buffer->volume;
        audioBuffer->data = source.stream.buffer->data;
```

`[raudio.c:971-983]`

**What it does:** makes a second `Sound` with its own playback state (its own position,
volume, pan and playing flag) but pointing to the same sample data as the source. One
`Sound` can only play once at a time (`PlaySound` restarts it); aliases let the same
effect overlap with itself without copying the samples.

**kDOOM calls it at:** `src/sound.c:71`

```c
    s->voice[i] = LoadSoundAlias(s->voice[0]);
```

for `i` from 1 to 3, giving `VOICES` = 4 voices per effect (`src/sound.c:38`).

### 27. UnloadSoundAlias

**Declared:**

```c
RLAPI void UnloadSoundAlias(Sound alias);                             // Unload a sound alias (does not deallocate sample data)
```

`[raylib.h:1644]`

**Implemented:** `[raudio.c:1024]`

```c
void UnloadSoundAlias(Sound alias)
{
    // Untrack and unload just the sound buffer, not the sample data, it is shared with the source for the alias
    if (alias.stream.buffer != NULL)
    {
        UntrackAudioBuffer(alias.stream.buffer);
        ma_data_converter_uninit(&alias.stream.buffer->converter, NULL);
        RL_FREE(alias.stream.buffer);
    }
}
```

`[raudio.c:1024-1033]`

**What it does:** frees the alias's own buffer record but not the shared samples.

**kDOOM calls it at:** `src/sound.c:112` (see the next entry).

### 28. UnloadSound

**Declared:**

```c
RLAPI void UnloadSound(Sound sound);                                  // Unload sound
```

`[raylib.h:1643]`

**Implemented:** `[raudio.c:1018]`

```c
void UnloadSound(Sound sound)
{
    UnloadAudioBuffer(sound.stream.buffer);
    //TRACELOG(LOG_INFO, "SOUND: Unloaded sound data from RAM");
}
```

`[raudio.c:1018-1022]`

**What it does:** frees the sound's buffer, including the sample data it owns.

**kDOOM calls it at:** `src/sound.c:112`

```c
    for (int k = VOICES - 1; sfx[i].loaded && k >= 0; --k)
      k ? UnloadSoundAlias(sfx[i].voice[k]) : UnloadSound(sfx[i].voice[k]);
```

`src/sound.c:111-112`. The loop counts down from 3 to 0. Voices 3, 2 and 1 are aliases
and go through `UnloadSoundAlias`; voice 0 owns the samples and goes last through
`UnloadSound`, so the shared data is freed only after nothing points to it.

### 29. CloseAudioDevice

**Declared:**

```c
RLAPI void CloseAudioDevice(void);                                    // Close the audio device and context
```

`[raylib.h:1628]`

**Implemented:** `[raudio.c:525]`

```c
    if (AUDIO.System.isReady)
    {
        ma_mutex_uninit(&AUDIO.System.lock);
        ma_device_uninit(&AUDIO.System.device);
        ma_context_uninit(&AUDIO.System.context);

        AUDIO.System.isReady = false;
...
        TRACELOG(LOG_INFO, "AUDIO: Device closed successfully");
    }
    else TRACELOG(LOG_WARNING, "AUDIO: Device could not be closed, not currently initialized");
```

`[raudio.c:527-540]`

**What it does:** stops and releases the audio device. Calling it when the device never
opened prints a warning, which is why kDOOM guards the call.

**kDOOM calls it at:** `src/sound.c:114`

```c
  if (ready)
    CloseAudioDevice();
```

### 30. SetSoundVolume

**Declared:**

```c
RLAPI void SetSoundVolume(Sound sound, float volume);                 // Set volume for a sound (1.0 is max level)
```

`[raylib.h:1654]`

**Implemented:** `[raudio.c:1206]` calls `SetAudioBufferVolume(sound.stream.buffer,
volume);` (`[raudio.c:1208]`), which stores the value under the mixing lock:

```c
        ma_mutex_lock(&AUDIO.System.lock);
        buffer->volume = volume;
        ma_mutex_unlock(&AUDIO.System.lock);
```

`[raudio.c:692-694]`

**What it does:** sets the gain used when this voice is mixed: 1.0 is full level, 0.0 is
silent. The mixer multiplies each sample by it (`localVolume`, `[raudio.c:2587]`).

**kDOOM calls it at:** `src/sound.c:129`

```c
  SetSoundVolume(v, d < 160.0f ? 1.0f : vol);
```

Within 160 map units the sound is at full volume; farther away it falls off linearly to
0 at `CLIP_DIST` = 1200 units (`vol = 1.0f - d / CLIP_DIST`, `src/sound.c:125`). At
d = 600 the volume is 0.5.

### 31. SetSoundPan

**Declared:**

```c
RLAPI void SetSoundPan(Sound sound, float pan);                       // Set pan for a sound (0.5 is center)
```

`[raylib.h:1656]`

**Implemented:** `[raudio.c:1218]` calls `SetAudioBufferPan(sound.stream.buffer, pan);`
(`[raudio.c:1220]`), which clamps and stores it:

```c
    if (pan < 0.0f) pan = 0.0f;
    else if (pan > 1.0f) pan = 1.0f;
```

`[raudio.c:719-720]`. The mixer turns pan into left and right levels:

```c
        const float left = buffer->pan;
        const float right = 1.0f - left;

        // Fast sine approximation in [0..1] for pan law: y = 0.5f*x*(3 - x*x);
        const float levels[2] = { localVolume*0.5f*left*(3.0f - left*left), localVolume*0.5f*right*(3.0f - right*right) };
```

`[raudio.c:2592-2596]`

**What it does:** places the voice between the speakers. Because `left = pan`, a pan of
1.0 is fully left, 0.0 fully right and 0.5 the centre. At 0.5 each side gets
0.5 * 0.5 * (3 - 0.25) = 0.6875 of the volume; at 1.0 the left side gets
0.5 * 1 * (3 - 1) = 1.0 and the right side 0.

**kDOOM calls it at:** `src/sound.c:130`

```c
  SetSoundPan(v, d < 1.0f ? 0.5f : pan_for(x, y));
```

`pan_for` (`src/sound.c:99-101`) returns `0.5f + 0.4f * sinf(angle to the source minus
the listener's facing)`, so a sound exactly to the left (90 degrees, sine 1) gets 0.9.

### 32. PlaySound

**Declared:**

```c
RLAPI void PlaySound(Sound sound);                                    // Play a sound
```

`[raylib.h:1649]`

**Implemented:** `[raudio.c:1172]` calls `PlayAudioBuffer(sound.stream.buffer);`
(`[raudio.c:1174]`):

```c
    if (buffer != NULL)
    {
        ma_mutex_lock(&AUDIO.System.lock);
        buffer->playing = true;
        buffer->paused = false;
        buffer->frameCursorPos = 0;
        ma_mutex_unlock(&AUDIO.System.lock);
    }
```

`[raudio.c:647-654]`

**What it does:** marks the voice as playing from its first frame. The function returns
immediately; the mixing thread does the actual playback. If the voice was already
playing, it restarts from the beginning (`frameCursorPos = 0`).

**kDOOM calls it at:** `src/sound.c:131`

```c
  PlaySound(v);
```

`v` is the next of the four voices in rotation:
`Sound v = s->voice[s->next++ % VOICES];` (`src/sound.c:128`). A fifth overlapping copy
of the same effect therefore restarts the oldest one.

---

## Part 5 - Types

kDOOM names seven raylib types in its code: `Color`, `Rectangle`, `Vector2`, `Image`,
`Texture2D`, `Wave` and `Sound`. All are plain C structs passed by value.

### Vector2

```c
// Vector2, 2 components
typedef struct Vector2 {
    float x;                // Vector x component
    float y;                // Vector y component
} Vector2;
```

`[raylib.h:214-218]`. Size: 8 bytes. kDOOM uses it as the return of `GetMouseDelta`
(`src/main.c:718`) and as the zero origin `(Vector2){0, 0}` (`src/main.c:677`).

### Color

```c
// Color, 4 components, R8G8B8A8 (32bit)
typedef struct Color {
    unsigned char r;        // Color red value
    unsigned char g;        // Color green value
    unsigned char b;        // Color blue value
    unsigned char a;        // Color alpha value
} Color;
```

`[raylib.h:246-252]`. Four bytes in the order red, green, blue, alpha, which is exactly
the memory layout of `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8`. That is why an array of
`Color` can be handed to `UpdateTexture` directly. kDOOM uses it for the converted
framebuffer `static Color rgba[SCREEN_W * SCREEN_H];` (`src/main.c:105`) and builds each
pixel with a compound literal:

```c
 * so raylib's default blending cannot discard pixels.
```

`src/main.c:655-655`. Alpha 255 means fully opaque.

### Rectangle

```c
// Rectangle, 4 components
typedef struct Rectangle {
    float x;                // Rectangle top-left corner position x
    float y;                // Rectangle top-left corner position y
    float width;            // Rectangle width
    float height;           // Rectangle height
} Rectangle;
```

`[raylib.h:254-260]`. kDOOM uses it as the return type of `fit_rect`
(`src/main.c:653`, `src/main.c:653`) and as the source rectangle
`(Rectangle){0, 0, SCREEN_W, SCREEN_H}` (`src/main.c:670`).

### Image

```c
// Image, pixel data stored in CPU memory (RAM)
typedef struct Image {
    void *data;             // Image raw data
    int width;              // Image base width
    int height;             // Image base height
    int mipmaps;            // Mipmap levels, 1 by default
    int format;             // Data format (PixelFormat type)
} Image;
```

`[raylib.h:262-269]`. kDOOM uses it once, for the temporary black image
(`src/main.c:371`).

### Texture and Texture2D

```c
// Texture, tex data stored in GPU memory (VRAM)
typedef struct Texture {
    unsigned int id;        // OpenGL texture id
    int width;              // Texture base width
    int height;             // Texture base height
    int mipmaps;            // Mipmap levels, 1 by default
    int format;             // Data format (PixelFormat type)
} Texture;

// Texture2D, same as Texture
typedef Texture Texture2D;
```

`[raylib.h:271-281]`. The struct holds no pixels, only the number OpenGL uses to find
them on the graphics card. Copying a `Texture2D` copies that number, not the image.
kDOOM keeps one: `static Texture2D tex;` (`src/main.c:109`).

### Wave

```c
// Wave, audio wave data
typedef struct Wave {
    unsigned int frameCount;    // Total number of frames (considering channels)
    unsigned int sampleRate;    // Frequency (samples per second)
    unsigned int sampleSize;    // Bit depth (bits per sample): 8, 16, 32 (24 not supported)
    unsigned int channels;      // Number of channels (1-mono, 2-stereo, ...)
    void *data;                 // Buffer data pointer
} Wave;
```

`[raylib.h:449-456]`. kDOOM fills it positionally at `src/sound.c:66-68` (see
`LoadSoundFromWave`). A worked example: a sound lump whose bytes 2-3 hold the rate
11025 and whose bytes 4-7 hold 5000 gives `{4968, 11025, 8, 1, data + 24}`, because
kDOOM subtracts 32 from the count (`src/sound.c:65`) and skips the first 24 bytes of the
lump (`src/sound.c:68`). The format of DMX sound lumps is covered in Chapter 25.

### Sound and AudioStream

```c
// AudioStream, custom audio stream
typedef struct AudioStream {
    rAudioBuffer *buffer;       // Pointer to internal data used by the audio system
    rAudioProcessor *processor; // Pointer to internal data processor, useful for audio effects

    unsigned int sampleRate;    // Frequency (samples per second)
    unsigned int sampleSize;    // Bit depth (bits per sample): 8, 16, 32 (24 not supported)
    unsigned int channels;      // Number of channels (1-mono, 2-stereo, ...)
} AudioStream;

// Sound
typedef struct Sound {
    AudioStream stream;         // Audio stream
    unsigned int frameCount;    // Total number of frames (considering channels)
} Sound;
```

`[raylib.h:463-477]`. kDOOM never writes `AudioStream` itself, but every `Sound`
contains one. The important field is `stream.buffer`: every sound function
(`PlaySound`, `SetSoundVolume`, `SetSoundPan`) passes it to the internal buffer
functions. A `Sound` is small and is passed by value, but all copies point to the same
buffer, so `Sound v = s->voice[...]` (`src/sound.c:128`) followed by `PlaySound(v)`
plays the stored voice. kDOOM stores `Sound voice[VOICES];` in each `sfx_t`
(`src/sound.c:46`).

---

## Part 6 - Constants

### Colours

```c
#define WHITE      CLITERAL(Color){ 255, 255, 255, 255 }   // White
#define BLACK      CLITERAL(Color){ 0, 0, 0, 255 }         // Black
```

`[raylib.h:197-198]`. In C, `CLITERAL(type)` expands to `(type)`
(`[raylib.h:150-151]`), so `BLACK` is the compound literal `(Color){ 0, 0, 0, 255 }`
`[C11 6.5.2.5]`.

| Constant | Value | Used at |
|----------|-------|---------|
| `BLACK` | `(Color){0, 0, 0, 255}` | `src/main.c:371` (`GenImageColor`), `src/main.c:663` (`ClearBackground`) |
| `WHITE` | `(Color){255, 255, 255, 255}` | `src/main.c:677` (`DrawTexturePro` tint) |

Careful: `src/automap.c` line 45 has its own `#define WHITE 209`. That is a palette
index for the automap, not raylib's `WHITE`. `automap.c` does not include `raylib.h`, so
the two never meet.

### Configuration flag

| Constant | Value | Declared | Used at |
|----------|-------|----------|---------|
| `FLAG_VSYNC_HINT` | `0x00000040` | `[raylib.h:542]` | `src/main.c:368` |

### Keyboard keys

All are members of the `KeyboardKey` enumeration (`[raylib.h:691]` closes it). Letter and
digit keys use their ASCII codes; the special keys use GLFW's numbers.

| Constant | Value | Declared | kDOOM meaning | Used at |
|----------|-------|----------|---------------|---------|
| `KEY_SPACE` | 32 | `[raylib.h:627]` | jump | `src/main.c:583` |
| `KEY_MINUS` | 45 | `[raylib.h:581]` | automap zoom out | `src/main.c:691` |
| `KEY_ZERO` | 48 | `[raylib.h:584]` | base for weapon keys 1-7 | `src/main.c:587` |
| `KEY_EQUAL` | 61 | `[raylib.h:595]` | automap zoom in | `src/main.c:691` |
| `KEY_A` | 65 | `[raylib.h:596]` | strafe left | `src/main.c:605` |
| `KEY_D` | 68 | `[raylib.h:599]` | strafe right | `src/main.c:605` |
| `KEY_E` | 69 | `[raylib.h:600]` | use | `src/main.c:582` |
| `KEY_S` | 83 | `[raylib.h:614]` | move back | `src/main.c:604` |
| `KEY_W` | 87 | `[raylib.h:618]` | move forward | `src/main.c:604` |
| `KEY_Z` | 90 | `[raylib.h:621]` | god mode toggle | `src/main.c:571` |
| `KEY_TAB` | 258 | `[raylib.h:630]` | automap toggle | `src/main.c:568` |
| `KEY_RIGHT` | 262 | `[raylib.h:634]` | turn right | `src/main.c:606` |
| `KEY_LEFT` | 263 | `[raylib.h:635]` | turn left | `src/main.c:606` |
| `KEY_DOWN` | 264 | `[raylib.h:636]` | next weapon | `src/main.c:584` |
| `KEY_UP` | 265 | `[raylib.h:637]` | fire | `src/main.c:607` |
| `KEY_LEFT_SHIFT` | 340 | `[raylib.h:659]` | walk (slow) | `src/main.c:601` |

`KEY_ESCAPE` (256, `[raylib.h:628]`) is never named in kDOOM, but it matters: it is
raylib's default exit key (`[rcore.c:664]`), so it closes kDOOM.

### Mouse button

| Constant | Value | Declared | Used at |
|----------|-------|----------|---------|
| `MOUSE_BUTTON_LEFT` | 0 | `[raylib.h:700]` | `src/main.c:607` (fire) |

### Pixel format

| Constant | Value | Declared | Where it matters |
|----------|-------|----------|------------------|
| `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8` | 7 | `[raylib.h:840]` | set by `GenImageColor` (`[rtextures.c:810]`), copied into `tex.format` by `LoadTextureFromImage` (`[rtextures.c:4129]`), and therefore the format `UpdateTexture` expects for `rgba` |

kDOOM never writes this constant itself. Its value is 7 because the `PixelFormat`
enumeration starts with `PIXELFORMAT_UNCOMPRESSED_GRAYSCALE = 1` (`[raylib.h:834]`)
and each following member is one more `[C11 6.7.2.2]`; R8G8B8A8 is the seventh.

---

## Part 7 - The raylib log lines you see when kDOOM runs

The functions above print the `INFO:` and `WARNING:` lines that appear in the terminal.
The ones that come from kDOOM's calls are:

| Line starts with | Printed by | Source |
|------------------|------------|--------|
| `INFO: Initializing raylib 5.5` | `InitWindow` | `[rcore.c:606]` |
| `INFO: DISPLAY: Trying to enable VSYNC` | window creation with `FLAG_VSYNC_HINT` | `[platforms/rcore_desktop_glfw.c:1561]` |
| `INFO: AUDIO: Device initialized successfully` | `InitAudioDevice` | `[raudio.c:514]` |
| `WARNING: AUDIO: Failed to initialize ...` | `InitAudioDevice` on failure | `[raudio.c:468]`, `[raudio.c:488]` |
| `INFO: TEXTURE: [ID n] Texture loaded successfully ...` | `LoadTextureFromImage` via `rlLoadTexture` | `[rlgl.h:3323]` |
| `INFO: TEXTURE: [ID n] Unloaded texture data from VRAM (GPU)` | `UnloadTexture` | `[rtextures.c:4300]` |
| `INFO: AUDIO: Device closed successfully` | `CloseAudioDevice` | `[raudio.c:538]` |
| `INFO: Window closed successfully` | `CloseWindow` | `[rcore.c:745]` |

Appendix 9 explains how to use these lines when debugging.

> **Next:** [Appendix 2 - The WAD Format](appendix-02-wad-format.md)
