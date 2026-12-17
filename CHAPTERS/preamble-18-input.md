# Preamble 18 - Input

> **Before you start:** [Preamble 17 - The Window and the Game Loop](preamble-17-the-window-and-the-game-loop.md)
>
> **Goal:** read the keyboard and mouse with raylib, understand exactly when a key
> counts as "down" or "pressed", and see why kDOOM latches presses between ticks.

## Why this matters

A game must react to the player. Some actions last as long as you hold a key (walking
forward with W), and some happen once per press (opening a door with E, switching to
weapon 3). raylib gives you a separate function for each kind. If you use the wrong one
the game feels broken: a door that opens and closes sixty times a second, or a weapon
key that sometimes does nothing.

kDOOM adds one more twist. Its world runs at 35 tics per second, but raylib reports
presses per *frame*. On a 60 Hz monitor many frames run no tic at all (Preamble 17). A
press seen in such a frame would be lost unless the game remembers it. That memory is
called a **latch**, and you will see exactly how kDOOM does it.

## Where input comes from

### Events and callbacks

The operating system tells a program about the keyboard and mouse with **events**:
"key 87 went down", "the mouse moved to (412, 300)", "left button released". GLFW
receives these events and calls functions that raylib registered for them, called
**callbacks**. raylib registers them while creating the window
`[raylib platforms/rcore_desktop_glfw.c:1644]` - `[raylib platforms/rcore_desktop_glfw.c:1648]`:

```c
    // Set input callback events
    glfwSetKeyCallback(platform.handle, KeyCallback);
    glfwSetCharCallback(platform.handle, CharCallback);
    glfwSetMouseButtonCallback(platform.handle, MouseButtonCallback);
    glfwSetCursorPosCallback(platform.handle, MouseCursorPosCallback);   // Track mouse position changes
```

GLFW only calls the callbacks when the program asks for pending events. raylib asks
once per frame, inside `PollInputEvents`, which `EndDrawing` calls
`[rcore.c:958]`; on the GLFW platform the request is
`[raylib platforms/rcore_desktop_glfw.c:1255]`:

```c
    else glfwPollEvents();      // Poll input events: keyboard/mouse/window events (callbacks) -> Update keys state
```

### Two arrays of key states

raylib keeps the keyboard in two arrays inside its global `CORE` struct
`[rcore.c:307]` - `[rcore.c:308]`:

```c
            char currentKeyState[MAX_KEYBOARD_KEYS];        // Registers current frame key state
            char previousKeyState[MAX_KEYBOARD_KEYS];       // Registers previous frame key state
```

`MAX_KEYBOARD_KEYS` is 512 `[rcore.c:221]`. Each element is 1 if that key is held and 0
if not. The index is the **key code**, a number for each key (see below).

The key callback writes `currentKeyState` `[raylib platforms/rcore_desktop_glfw.c:1797]` -
`[raylib platforms/rcore_desktop_glfw.c:1798]`:

```c
    if (action == GLFW_RELEASE) CORE.Input.Keyboard.currentKeyState[key] = 0;
    else if(action == GLFW_PRESS) CORE.Input.Keyboard.currentKeyState[key] = 1;
```

and just before polling, `PollInputEvents` copies the current state into the previous
one `[raylib platforms/rcore_desktop_glfw.c:1144]` -
`[raylib platforms/rcore_desktop_glfw.c:1149]`:

```c
    // Register previous keys states
    for (int i = 0; i < MAX_KEYBOARD_KEYS; i++)
    {
        CORE.Input.Keyboard.previousKeyState[i] = CORE.Input.Keyboard.currentKeyState[i];
        CORE.Input.Keyboard.keyRepeatInFrame[i] = 0;
    }
```

So, during your frame's code:

- `currentKeyState[k]` is the state after the latest poll (end of the previous frame);
- `previousKeyState[k]` is the state after the poll before that.

## IsKeyDown and IsKeyPressed

### The declarations

`[raylib.h:1173]` - `[raylib.h:1177]`:

```c
RLAPI bool IsKeyPressed(int key);                             // Check if a key has been pressed once
RLAPI bool IsKeyPressedRepeat(int key);                       // Check if a key has been pressed again
RLAPI bool IsKeyDown(int key);                                // Check if a key is being pressed
RLAPI bool IsKeyReleased(int key);                            // Check if a key has been released once
RLAPI bool IsKeyUp(int key);                                  // Check if a key is NOT being pressed
```

### IsKeyDown: is it held now?

`[rcore.c:3145]` - `[rcore.c:3155]`:

```c
bool IsKeyDown(int key)
{
    bool down = false;

    if ((key > 0) && (key < MAX_KEYBOARD_KEYS))
    {
        if (CORE.Input.Keyboard.currentKeyState[key] == 1) down = true;
    }

    return down;
}
```

It only looks at `currentKeyState`. If you hold W for one second at 60 frames per
second, `IsKeyDown(KEY_W)` is true in about 60 frames in a row. Note the range check:
a key code of 0 or below, or 512 or above, always gives `false`.

### IsKeyPressed: did it just go down?

`[rcore.c:3118]` - `[rcore.c:3129]`:

```c
bool IsKeyPressed(int key)
{

    bool pressed = false;

    if ((key > 0) && (key < MAX_KEYBOARD_KEYS))
    {
        if ((CORE.Input.Keyboard.previousKeyState[key] == 0) && (CORE.Input.Keyboard.currentKeyState[key] == 1)) pressed = true;
    }

    return pressed;
}
```

"Pressed" means "up at the poll before, down at the latest poll". That is true in
exactly **one** frame per press, however long you hold the key. Holding W for a second
gives one `IsKeyPressed(KEY_W)` and about 60 `IsKeyDown(KEY_W)`.

### A frame-by-frame example

The player taps E, holding it across two polls:

| Frame | previous | current | `IsKeyDown(KEY_E)` | `IsKeyPressed(KEY_E)` |
|-------|----------|---------|--------------------|-----------------------|
| 1 | 0 | 0 | false | false |
| 2 | 0 | 1 | true | **true** |
| 3 | 1 | 1 | true | false |
| 4 | 1 | 0 | false | false |
| 5 | 0 | 0 | false | false |

(`IsKeyReleased` would be true in frame 4.)

### Which one to use

- **Held actions** (move, turn, fire, run/walk): `IsKeyDown`.
- **One-shot actions** (use, jump, pick a weapon, toggle the automap): `IsKeyPressed`.

kDOOM follows this exactly. Movement uses `IsKeyDown` `[kDOOM src/main.c:600]` -
`[kDOOM src/main.c:609]`:

```c
static ticcmd_t read_input(void) {
  float speed = IsKeyDown(KEY_LEFT_SHIFT) ? 0.78f : 1.56f;
  ticcmd_t c = {.use = latch_use, .jump = latch_jump, .weapon = latch_weapon,
               .next = latch_next};
  c.forward = speed * (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
  c.side = speed * 0.8f * (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  c.turn = 0.09f * (float)(IsKeyDown(KEY_LEFT) - IsKeyDown(KEY_RIGHT));
  c.attack = IsKeyDown(KEY_UP) || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  return c;
}
```

Look at `IsKeyDown(KEY_W) - IsKeyDown(KEY_S)`. A `bool` is promoted to `int` in
arithmetic (`true` is 1, `false` is 0) `[C11 6.3.1.1]`, so the difference is +1 (only
W), -1 (only S) or 0 (neither, or both). Multiplied by `speed`, that is the forward
push for this tic. The same trick gives strafing and turning in one line each.

## Key codes

### The KeyboardKey enum

raylib names every key in an enum in `raylib.h`. The values are the ones GLFW uses,
which for letters and digits are their ASCII codes. The keys kDOOM uses:

| Name | Value | Line | kDOOM action |
|------|-------|------|--------------|
| `KEY_SPACE` | 32 | `[raylib.h:627]` | Jump |
| `KEY_MINUS` | 45 | `[raylib.h:581]` | Zoom automap out |
| `KEY_ZERO` | 48 | `[raylib.h:584]` | Base for 1-7 |
| `KEY_EQUAL` | 61 | `[raylib.h:595]` | Zoom automap in |
| `KEY_A` | 65 | `[raylib.h:596]` | Strafe left |
| `KEY_D` | 68 | `[raylib.h:599]` | Strafe right |
| `KEY_E` | 69 | `[raylib.h:600]` | Use |
| `KEY_S` | 83 | `[raylib.h:614]` | Move back |
| `KEY_W` | 87 | `[raylib.h:618]` | Move forward |
| `KEY_Z` | 90 | `[raylib.h:621]` | God mode toggle |
| `KEY_ESCAPE` | 256 | `[raylib.h:628]` | Quit (raylib's default exit key) |
| `KEY_TAB` | 258 | `[raylib.h:630]` | Automap on/off |
| `KEY_RIGHT` | 262 | `[raylib.h:634]` | Turn right |
| `KEY_LEFT` | 263 | `[raylib.h:635]` | Turn left |
| `KEY_DOWN` | 264 | `[raylib.h:636]` | Next weapon |
| `KEY_UP` | 265 | `[raylib.h:637]` | Fire |
| `KEY_LEFT_SHIFT` | 340 | `[raylib.h:659]` | Walk |

For example `[raylib.h:618]` reads:

```c
    KEY_W               = 87,       // Key: W | w
```

87 is the ASCII code of capital `W`. The comment `W | w` reminds you that the key code
is the same whether Caps Lock is on or not: key codes name physical keys, not
characters.

### Arithmetic on key codes

Because `KEY_ONE` to `KEY_SEVEN` follow `KEY_ZERO` (ASCII `'0'` to `'7'` are 48 to
55), kDOOM reads the weapon keys with a loop `[kDOOM src/main.c:586]` -
`[kDOOM src/main.c:588]`:

```c
  for (int k = 1; k <= 7; ++k)
    if (IsKeyPressed(KEY_ZERO + k))
      latch_weapon = k;
```

`KEY_ZERO + 3` is 51, the code of the `3` key. An enum constant is just an `int`
`[C11 6.7.2.2]`, so this addition is ordinary integer arithmetic.

### Keyboard layouts

GLFW's header states the rule for naming its key codes: "The US keyboard layout is
used" `[raylib external/glfw/include/GLFW/glfw3.h:381]`. The codes name physical key
positions as they are labelled on a US keyboard. On a French AZERTY keyboard the key in
the US W position is labelled Z, and it reports `KEY_W`; that is usually what a game
wants for WASD movement, because the four keys keep their shape under your fingers.

## The mouse

### Buttons

`[raylib.h:1196]` - `[raylib.h:1197]`:

```c
RLAPI bool IsMouseButtonPressed(int button);                  // Check if a mouse button has been pressed once
RLAPI bool IsMouseButtonDown(int button);                     // Check if a mouse button is being pressed
```

The button names are in another enum; the left button is
`MOUSE_BUTTON_LEFT = 0` `[raylib.h:700]`. The button callback stores GLFW's action
(1 for press, 0 for release) directly `[raylib platforms/rcore_desktop_glfw.c:1841]`:

```c
    CORE.Input.Mouse.currentButtonState[button] = action;
```

and `IsMouseButtonDown` checks it `[rcore.c:3349]` - `[rcore.c:3359]`:

```c
bool IsMouseButtonDown(int button)
{
    bool down = false;

    if (CORE.Input.Mouse.currentButtonState[button] == 1) down = true;

    // NOTE: Touches are considered like mouse buttons
    if (CORE.Input.Touch.currentTouchState[button] == 1) down = true;

    return down;
}
```

Unlike `IsKeyDown`, it does not check the range of `button`; always pass one of the
`MOUSE_BUTTON_` names. kDOOM fires while the up arrow **or** the left button is held:
`c.attack = IsKeyDown(KEY_UP) || IsMouseButtonDown(MOUSE_BUTTON_LEFT);`.

### Movement: GetMouseDelta

`[raylib.h:1203]`:

```c
RLAPI Vector2 GetMouseDelta(void);                            // Get mouse delta between frames
```

`Vector2` is two floats, `x` and `y` `[raylib.h:215]` - `[raylib.h:218]`. The
cursor-position callback stores the new position
`[raylib platforms/rcore_desktop_glfw.c:1875]` - `[raylib platforms/rcore_desktop_glfw.c:1876]`:

```c
    CORE.Input.Mouse.currentPosition.x = (float)x;
    CORE.Input.Mouse.currentPosition.y = (float)y;
```

`PollInputEvents` saves the old one before polling
`[raylib platforms/rcore_desktop_glfw.c:1159]`:

```c
    CORE.Input.Mouse.previousPosition = CORE.Input.Mouse.currentPosition;
```

and `GetMouseDelta` subtracts `[rcore.c:3413]` - `[rcore.c:3421]`:

```c
Vector2 GetMouseDelta(void)
{
    Vector2 delta = { 0 };

    delta.x = CORE.Input.Mouse.currentPosition.x - CORE.Input.Mouse.previousPosition.x;
    delta.y = CORE.Input.Mouse.currentPosition.y - CORE.Input.Mouse.previousPosition.y;

    return delta;
}
```

So the delta is how far the mouse moved during the last frame, in pixels; positive `x`
means it moved right. kDOOM turns the player with it once per frame
`[kDOOM src/main.c:717]` - `[kDOOM src/main.c:718]`:

```c
  if (g_player.mo->health > 0)
    g_player.mo->angle -= GetMouseDelta().x * 0.003f;
```

Worked example: you move the mouse 50 pixels to the right in one frame. The angle
changes by -50 x 0.003 = -0.15 radians, about -8.6 degrees. kDOOM's angles grow
counter-clockwise (Preamble 21), so a negative change is a turn to the right, as you
would expect. Turning is done per frame, not per tic, so aiming follows the hand with
no delay.

### DisableCursor: capturing the mouse

A normal cursor stops at the edge of the screen, which would stop you turning. kDOOM
calls `DisableCursor` right after opening the window `[kDOOM src/main.c:370]`. It is
declared at `[raylib.h:1023]` and implemented on GLFW at
`[raylib platforms/rcore_desktop_glfw.c:1025]` -
`[raylib platforms/rcore_desktop_glfw.c:1035]`:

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

- `GLFW_CURSOR_DISABLED` hides the cursor and locks it to the window. The position
  GLFW reports is then "virtual": it keeps growing as you move, never hitting an edge,
  so the delta always works.
- The cursor starts in the middle of the window.
- **Raw mouse motion**, when available, gives the mouse's own movement without the
  operating system's acceleration curve, which feels more consistent when aiming.

To get the cursor back (for example to click on another window), press Alt+Tab, or Esc
to quit. raylib's `EnableCursor` `[raylib.h:1022]` undoes it, but kDOOM never needs it.

## Why kDOOM latches presses

### The problem

`IsKeyPressed` is true for one *frame*. kDOOM's world reads input once per *tic*, in
`read_input`, called from `run_ticks`. On a 60 Hz monitor, roughly 5 frames in 12 run
no tic (Preamble 17). If the frame in which E becomes "pressed" is one of those, and
`read_input` simply called `IsKeyPressed(KEY_E)`, the next frame that does run a tic
would see `IsKeyPressed(KEY_E)` as false again. The door would not open. On a 144 Hz
monitor most presses would be lost.

The opposite problem happens on a slow computer: one frame may run two tics. A press
read directly in both tics would act twice (switch weapon twice, jump twice).

### The latch

kDOOM checks for presses **every frame** and stores them in `bool` variables
`[kDOOM src/main.c:116]` - `[kDOOM src/main.c:119]`:

```c
// Presses latched between ticks.
static bool latch_use = false, latch_jump = false, latch_next = false;
// Weapon key latched between ticks, 0 for none.
static int latch_weapon = 0;
```

`poll_keys` runs at the start of every frame `[kDOOM src/main.c:581]` -
`[kDOOM src/main.c:589]`:

```c
static void poll_keys(void) {
  latch_use |= IsKeyPressed(KEY_E);
  latch_jump |= IsKeyPressed(KEY_SPACE);
  latch_next |= IsKeyPressed(KEY_DOWN);
  poll_toggles();
  for (int k = 1; k <= 7; ++k)
    if (IsKeyPressed(KEY_ZERO + k))
      latch_weapon = k;
}
```

`|=` is "OR into": once `latch_use` is true it stays true until something clears it,
even if later frames report no press. `read_input` copies the latches into the tic
command (`.use = latch_use`, ...), and `run_ticks` clears them right after the tic that
used them `[kDOOM src/main.c:622]`:

```c
    latch_use = latch_jump = latch_next = false, latch_weapon = 0;
```

### The same example with a latch

At 60 Hz, using the tic pattern from Preamble 17 (tics in frames 2, 4, 6):

| Frame | E pressed this frame? | `latch_use` after `poll_keys` | Tic runs? | Tic sees use? | `latch_use` after |
|-------|------------------------|-------------------------------|-----------|---------------|-------------------|
| 1 | no | false | no | - | false |
| 2 | no | false | yes | no | false |
| 3 | **yes** | true | no | - | true |
| 4 | no | true | yes | **yes** | false |
| 5 | no | false | no | - | false |

The press in frame 3 is delivered to the tic in frame 4, exactly once. If frame 4 had
run two tics, the first would see `use` and the second would not, because the latch is
cleared after the first.

### Per-frame toggles

Two keys are not latched because they do not touch the simulation: the automap toggle
and the god-mode cheat. They are handled directly every frame in `poll_toggles`
`[kDOOM src/main.c:567]` - `[kDOOM src/main.c:568]`:

```c
static void poll_toggles(void) {
  show_map ^= IsKeyPressed(KEY_TAB);
```

`^=` is exclusive OR `[C11 6.5.11]`: `show_map ^ true` flips it, `show_map ^ false`
leaves it. Since `IsKeyPressed` is true in only one frame per press, each Tab press
flips the automap exactly once.

## kDOOM's controls

From kDOOM's `README.md` (written here with words instead of arrow symbols):

| Input | Action | raylib call |
|-------|--------|-------------|
| W / S | Move forward / back | `IsKeyDown` |
| A / D | Strafe left / right | `IsKeyDown` |
| Mouse, Left / Right arrows | Turn | `GetMouseDelta`, `IsKeyDown` |
| Space | Jump | `IsKeyPressed` (latched) |
| Up arrow, left mouse button | Shoot | `IsKeyDown`, `IsMouseButtonDown` |
| Down arrow | Next weapon | `IsKeyPressed` (latched) |
| E | Use (doors, switches); after dying, restart the map | `IsKeyPressed` (latched) |
| 1-7 | Weapon slot | `IsKeyPressed` (latched) |
| Tab | Automap on/off | `IsKeyPressed` (per frame) |
| - / = | Zoom the automap out / in | `IsKeyDown` (per frame) |
| Shift | Walk (running is the default) | `IsKeyDown` |
| Esc | Quit | raylib's exit key |

The README also mentions a hidden god-mode toggle on Z (`IsKeyPressed`, per frame).

## Try it

This program shows the difference between "pressed" and "down", turns an angle with
the mouse, and shows a red square while W or the left mouse button is held. It closes
itself after 4 seconds (or on Esc) and prints its counters.

1. Create `input.c` in your experiment folder:

   ```c
   #include "raylib.h"
   #include <stdio.h>

   int main(void) {
     int presses = 0, held_frames = 0;
     float angle = 0.0f;
     InitWindow(640, 480, "Preamble 18: input");
     DisableCursor();
     SetTargetFPS(60);
     while (!WindowShouldClose() && GetTime() < 4.0) {
       presses += IsKeyPressed(KEY_SPACE);
       held_frames += IsKeyDown(KEY_SPACE);
       angle -= GetMouseDelta().x * 0.003f;
       BeginDrawing();
       ClearBackground(DARKGRAY);
       DrawText(TextFormat("SPACE pressed %d times", presses), 20, 20, 20, WHITE);
       DrawText(TextFormat("SPACE held for %d frames", held_frames), 20, 50, 20,
                WHITE);
       DrawText(TextFormat("mouse angle %.3f rad", angle), 20, 80, 20, WHITE);
       if (IsKeyDown(KEY_W) || IsMouseButtonDown(MOUSE_BUTTON_LEFT))
         DrawRectangle(300, 220, 40, 40, RED);
       EndDrawing();
     }
     printf("presses=%d held_frames=%d angle=%.3f\n", presses, held_frames, angle);
     CloseWindow();
     return 0;
   }
   ```

   New names: `SetTargetFPS(60)` caps the loop at 60 frames per second
   `[raylib.h:1074]` (it sets the `CORE.Time.target` that `EndDrawing` waits for,
   `[rcore.c:1648]`); `TextFormat` formats like `printf` into a string
   `[raylib.h:1504]`; `DrawText` draws text with raylib's built-in font
   `[raylib.h:1474]`. kDOOM uses none of these three; they only make the test visible.

2. Compile:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra input.c -o input.exe -I C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/include -L C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
   ```

3. Run `./input.exe` (in Git Bash, `timeout 5 ./input.exe`) and, during the 4
   seconds: tap Space quickly, then hold it for a second, hold W, click and hold the
   left button, and move the mouse left and right.

4. What to expect: tapping Space adds 1 to "pressed" and a few frames to "held";
   holding Space for one second adds 1 to "pressed" and about 60 to "held". The red
   square shows only while W or the button is held. Moving the mouse right makes the
   angle smaller (more negative). The cursor is invisible and never reaches the window
   edge.

   When we ran it for this book without touching anything, it printed:

   ```
   presses=0 held_frames=0 angle=0.000
   ```

   which is what an untouched run must print. Your numbers will reflect what you did.

## Checkpoint

You can now:

- explain how raylib collects input with GLFW callbacks once per frame;
- say exactly what `IsKeyDown` and `IsKeyPressed` compare;
- choose the right function for held and one-shot actions;
- use key codes, including arithmetic like `KEY_ZERO + k`;
- read mouse buttons and movement, and capture the mouse with `DisableCursor`;
- explain why a fixed-tick game must latch presses, and how kDOOM does it.

## Exercises

1. You hold Shift for 2 seconds at 60 frames per second. Roughly how many frames return
   true for `IsKeyDown(KEY_LEFT_SHIFT)`, and how many for
   `IsKeyPressed(KEY_LEFT_SHIFT)`?
2. What does `IsKeyDown(0)` return, and why?
3. A player holds both A and D. What is `c.side` in `read_input`? And with only A held
   while walking (Shift held)?
4. What value does `KEY_ZERO + 7` have, and which key is it?
5. Why does kDOOM read the mouse delta every frame rather than inside `read_input`?
6. Suppose `poll_keys` used `latch_use = IsKeyPressed(KEY_E);` (plain `=` instead of
   `|=`). Using the table in "The same example with a latch", what goes wrong?
7. Why is the automap toggle not latched?
8. In which raylib function is `previousKeyState` updated, and what calls it?

## Answers

1. About 120 frames for `IsKeyDown` (every frame while held) and 1 for `IsKeyPressed`
   (only the frame where the previous state was 0 and the current state 1,
   `[rcore.c:3125]`).
2. `false`: the code checks `(key > 0) && (key < MAX_KEYBOARD_KEYS)` before reading the
   array `[rcore.c:3149]`. 0 is `KEY_NULL`, "used for no key pressed" `[raylib.h:577]`.
3. Both held: `IsKeyDown(KEY_D) - IsKeyDown(KEY_A)` = 1 - 1 = 0, so `c.side = 0`.
   Only A with Shift: `speed` = 0.78, and 0.78 x 0.8 x (0 - 1) = -0.624.
4. 48 + 7 = 55, the ASCII code of `'7'`: the 7 key (`KEY_SEVEN`).
5. Turning per frame makes aiming follow the mouse with no wait for the next tic and no
   stepping between tics; the delta is also only meaningful per frame, because
   `previousPosition` is overwritten at every poll
   `[raylib platforms/rcore_desktop_glfw.c:1159]`.
6. In frame 3 the latch becomes true, but in frame 4 `poll_keys` overwrites it with
   `IsKeyPressed(KEY_E)`, which is false in frame 4 (the key was already down at the
   previous poll). The tic in frame 4 would not see the press: the press is lost.
7. It does not change the game world, only what is drawn, so it does not need to reach
   a tic. Handling it per frame with `^=` and `IsKeyPressed` flips it exactly once per
   press.
8. In `PollInputEvents` `[raylib platforms/rcore_desktop_glfw.c:1147]`, which
   `EndDrawing` calls at the end of every frame `[rcore.c:958]`.

> **Next:** [Preamble 19 - Images and Textures](preamble-19-images-and-textures.md)
