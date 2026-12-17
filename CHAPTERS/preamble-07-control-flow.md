# Preamble 7 - Control Flow

> **Before you start:** [Preamble 6 - Operators and Expressions](preamble-06-operators-and-expressions.md)
>
> **Goal:** make programs choose and repeat with `if`/`else`, `for`, `while`,
> `do`-`while` and `switch`, leave loops and functions early with `break`,
> `continue` and `return`, and recognize each pattern in kDOOM's real loops.

## Why this matters

So far every program ran its statements once, top to bottom. Real programs must
**choose** (is the player alive? is this lump the one we want?) and **repeat** (for
every lump, for every screen column, for every frame until Esc). The statements that
do this are called **control flow**.

kDOOM's whole structure is control flow: a `while` loop runs one frame after another
`[kDOOM src/main.c:728-729]`, a `for` loop runs 35 ticks per second
`[kDOOM src/main.c:617]`, and nested `for` loops visit every pixel of every picture.
Because kDOOM's functions are at most eight lines, each one usually holds one loop or
one decision, which makes them good examples.

## Statements and blocks

A **statement** is one complete instruction. An expression followed by `;` is an
**expression statement** `[C11 6.8.3]`, for example `++num_files;`. A **block** (a
**compound statement**) is a list of statements inside `{ }`, and it counts as one
statement wherever one is allowed `[C11 6.8.2]`.

That last point matters for everything below: `if`, `for` and `while` each control
**one** statement. To control several, put them in a block. kDOOM leaves out the
braces when the controlled statement is a single one, which is most of the time:

```c
  if (!f)
    return NULL;
```

`[kDOOM src/wad.c:65-66]`.

## if and else

### if

```c
if (condition)
  statement
```

The statement runs only if the condition is non-zero: "the first substatement is
executed if the expression compares unequal to 0" `[C11 6.8.4.1]`. The condition
needs parentheses.

### if ... else

```c
if (condition)
  statement1
else
  statement2
```

"In the else form, the second substatement is executed if the expression compares
equal to 0" `[C11 6.8.4.1]`. Exactly one of the two runs. kDOOM draws either the
automap or the 3D view, never both:

```c
  if (show_map)
    automap_draw(fb, &cam, map_scale);
  else
    render_frame(fb, &cam);
```

`[kDOOM src/main.c:704-707]`.

### else if chains

`else` followed by another `if` makes a chain that tests conditions in order and runs
the first one that is true. The `-warp` handler has three cases:

```c
static void warp(char out[9], const char *a, const char *b) {
  bool two = b && b[0] >= '0' && b[0] <= '9';
  if (a[0] < '0' || a[0] > '9')
    snprintf(out, 9, "%s", a);
  else if (out[0] == 'E')
    snprintf(out, 9, "E%dM%d", two ? atoi(a) % 10 : 1, atoi(two ? b : a) % 10);
  else
    snprintf(out, 9, "MAP%02d", atoi(a) % 100);
}
```

`[kDOOM src/main.c:171-179]`. In words:

1. If the first word does not start with a digit, it is a map name (`-warp MAP07`):
   copy it.
2. Otherwise, if the game's maps are `ExMy` (the default map name starts with `E`),
   build `E1M3` from `1 3`, or `E1M3` from a single `3`.
3. Otherwise it is a Doom II game: build `MAP07` from `07`.

Trace `-warp 1 3` with `doom1.wad`: `a` is `"1"`, `b` is `"3"`, `two` is true. `a[0]`
is `'1'`, a digit, so case 1 is skipped. `out` was set to `"E1M1"` before, so
`out[0] == 'E'` and case 2 runs: `atoi("1") % 10` is 1 and `atoi("3") % 10` is 3,
giving `"E1M3"`.

### Which if does an else belong to?

"An else is associated with the lexically nearest preceding if that is allowed by the
syntax" `[C11 6.8.4.1]`. Indentation does not count. In

```c
if (a)
  if (b)
    x();
else
  y();
```

the `else` belongs to `if (b)`, not `if (a)`, despite the indentation. Use braces
when you mean the other one. (GCC's `-Wall` warns about this case:
"suggest explicit braces to avoid ambiguous 'else'".)

### Conditions are numbers

Any scalar value works as a condition: zero is false, anything else is true. `if (!f)`
means "if `f` is a null pointer", and `if (mo)` means "if `mo` is not null"
`[kDOOM src/game.c:71]`. `if (keys & (1 << i))` means "if that bit is set"
`[kDOOM src/hud.c:105]`.

## Loops

A loop repeats its **body** (one statement or a block) "until the controlling
expression compares equal to 0" `[C11 6.8.5]`. C has three loops.

### while

```c
while (condition)
  body
```

The condition is tested **before** each pass. If it is false the first time, the body
never runs. kDOOM's main loop is a `while`:

```c
  while (!WindowShouldClose())
    frame();
```

`[kDOOM src/main.c:728-729]`: keep drawing frames until the window should close.

Reading a settings file line by line is another:

```c
  while (fgets(line, sizeof(line), f))
    config_line(line);
```

`[kDOOM src/main.c:315-316]`. `fgets` reads one line and returns a null pointer at the
end of the file, which ends the loop.

A `while` is right when you do not know in advance how many passes there will be.
Finding which subsector of a map a point is in means walking down the BSP tree until a
leaf is reached, however deep that is:

```c
  while (!(n & 0x8000))
    n = g_map.nodes[n].child[map_node_side(&g_map.nodes[n], x, y)];
  return n & 0x7FFF;
```

`[kDOOM src/map.c:215-217]`. While `n` is a node (bit 15 clear), step to the child on
the point's side. When bit 15 is set, `n` is a subsector: remove the flag and return
it.

### for

```c
for (init; condition; step)
  body
```

The usual counting loop. `init` runs once at the start; `condition` is tested before
each pass; `step` runs after each pass `[C11 6.8.5.3]`. If `init` declares a variable,
as in `for (int i = 0; ...)`, that variable exists only inside the loop
`[C11 6.8.5.3]`.

Count up from 0 to `count - 1`:

```c
  for (int i = 0; i < count; ++i)
    set_lump(&lumps[num_lumps++], buf, buf + dir + i * 16);
```

`[kDOOM src/wad.c:97-98]`: one pass for each directory entry; entry `i` is at byte
`dir + i * 16`.

Count down, from the last to the first:

```c
  for (int i = num_lumps - 1; i >= 0; --i)
    if (memcmp(lumps[i].name, key, 9) == 0)
      return i;
```

`[kDOOM src/wad.c:131-133]`. Searching backwards finds the **most recently loaded**
lump with a name first, which is how a PWAD's lumps replace the IWAD's.

Nested loops visit two dimensions. Drawing a picture column by column:

```c
  if (!p)
    return;
  patch_rect(x - p->ox, y - p->oy, g_fb_w / (float)SCREEN_W,
```

`[kDOOM src/render.c:2661-2663]`. For a 3-pixel-wide, 2-pixel-high picture, the inner
call runs 6 times: (i, j) = (0,0), (0,1), (1,0), (1,1), (2,0), (2,1). Note the
condition `p && i < p->w`: if `p` is null the loop does not run at all, and thanks to
`&&` short-circuiting `p->w` is never read.

When the body is more than one statement, use a block:

```c
  for (int i = 0; i < 3; ++i) {
    snprintf(name, sizeof(name), "STKEYS%d", i);
    if (keys & (1 << i))
      patch(fb, 239, 171 + i * 10, name);
  }
```

`[kDOOM src/hud.c:103-107]`.

Any of the three parts may be left empty. When the counter is set up before the loop,
`init` is empty:

```c
  int i = 0;
  for (; i < 8 && in[i]; ++i)
    out[i] = (char)toupper((unsigned char)in[i]);
  for (; i < 9; ++i)
    out[i] = 0;
```

`[kDOOM src/wad.c:103-107]`. The first loop copies up to 8 characters and stops early
at a 0 byte; the second continues from wherever the first stopped and fills the rest
with zeros. Because `i` is declared outside, its final value carries over.

A `for` does not have to count at all. The tick loop accumulates time:

```c
  for (acc += fminf(dt, 0.25f); acc >= 1.0f / TICRATE; acc -= 1.0f / TICRATE) {
```

`[kDOOM src/main.c:617]`: `init` adds this frame's time, the condition says "a whole
tick is waiting", and `step` removes one tick's worth.

A `for` loop is the same as a `while` loop with the parts moved: `for (a; b; c) s`
behaves like `a; while (b) { s c; }` (except for how `continue` behaves, below).

### do ... while

```c
do
  body
while (condition);
```

The condition is tested **after** each pass: "The evaluation of the controlling
expression takes place after each execution of the loop body" `[C11 6.8.5.2]`. So the
body always runs at least once. Note the `;` after the closing parenthesis.

kDOOM uses it once, to draw a number digit by digit from the right:

```c
  do {
    snprintf(name, sizeof(name), "%s%d", font, n > 0 ? n % 10 : 0);
    x -= gfx_patch_named(name) ? gfx_patch_named(name)->w : 4;
    patch(fb, x, y, name);
  } while ((n /= 10) > 0);
```

`[kDOOM src/hud.c:71-75]`. Trace `n = 200`: draw 200 % 10 = 0; `n` becomes 20, which
is > 0, so loop; draw 0; `n` becomes 2; draw 2; `n` becomes 0, stop. Digits drawn: 0,
0, 2, each to the left of the one before, so the screen shows `200`. Why `do`? For
`n = 0`, a `while` loop would draw nothing at all; the `do` loop draws one `0`, which
is what a status bar showing zero ammo needs.

## switch

`switch` jumps to one of several labelled places depending on an integer value:

```c
switch (expression) {
case 1:
  statements
  break;
case 2:
case 3:
  statements
  break;
default:
  statements
}
```

The controlling expression must have integer type, and each `case` label must be an
integer constant, all different `[C11 6.8.4.2]`. Control "jumps to the statement
following the matched case label"; if none matches it jumps to `default`, and if there
is no `default`, nothing in the body runs `[C11 6.8.4.2]`.

`switch` **jumps** to a label; it does not stop at the next one. Execution continues
through the following `case` labels ("falls through") until a `break` or the end of
the body. That is why each case normally ends with `break`. Two labels in a row
(`case 2: case 3:`) share the same code. GCC's `-Wextra` turns on
`-Wimplicit-fallthrough`, which warns when one case falls into the next without a
comment saying it is meant (see `Try it`).

**kDOOM has no `switch` statements.** Where another program would switch on a type
number, kDOOM looks the number up in a table. For example, each pickup's DoomEd
number is a row in a table, `pickups` `[kDOOM src/player.c:94]`, and a short loop finds
the row:

```c
static const pickup_t *find_pickup(int type) {
  for (size_t i = 0; i < sizeof(pickups) / sizeof(pickups[0]); ++i)
    if (pickups[i].type == type)
      return &pickups[i];
  return NULL;
}
```

`[kDOOM src/player.c:270-275]`. Adding an item means adding a row of data, not a new
`case`, and the function stays well within eight lines. You will still meet `switch`
in other C code, so learn it here.

## Jumping out: break, continue, return

### break

"A break statement terminates execution of the smallest enclosing switch or iteration
statement" `[C11 6.8.6.3]`. Inside a loop, `break` leaves the loop at once.

### continue

`continue` skips the rest of the current pass and goes to "the loop-continuation
portion of the smallest enclosing iteration statement; that is, to the end of the loop
body" `[C11 6.8.6.2]`. In a `for` loop, the `step` part still runs.

**kDOOM uses neither `break` nor `continue`.** It puts the stopping test in the loop
condition instead. This loop stops as soon as `pn` has been found:

```c
  for (int i = li; pn < 0 && i >= 0; --i)
    pn = strcmp(wad_lump(i)->name, "PNAMES") == 0 ? i : -1;
```

`[kDOOM src/gfx.c:249-250]`: "go backwards from lump `li` while no `PNAMES` has been
found". And where a `break` would be followed by returning a result, kDOOM returns
directly from inside the loop.

### return and early return

`return` "terminates execution of the current function and returns control to its
caller", and a function may have any number of `return` statements `[C11 6.8.6.4]`.
Returning from inside a loop ends the loop and the function together, as in
`find_pickup` above.

An **early return** handles a special case at the top of a function and gets it out
of the way, so the rest of the function deals only with the normal case:

```c
static void load_config(void) {
  char line[256];
  FILE *f = open_config();
  if (!f)
    return;
  while (fgets(line, sizeof(line), f))
    config_line(line);
  fclose(f);
}
```

`[kDOOM src/main.c:310-318]`. No settings file? Nothing to do; return. Otherwise read
it. Without the early return the loop and `fclose` would have to be nested inside an
`if`.

`main` uses an early return for failure: `if (!start(argc, argv)) return 1;`
`[kDOOM src/main.c:726-727]`. And `poll_toggles` stops early when Z was not pressed:

```c
  if (!IsKeyPressed(KEY_Z))
    return;
```

`[kDOOM src/main.c:571-572]`.

In a function that returns nothing (`void`), `return;` has no value. In a function
that returns a value, every `return` must give one `[C11 6.8.6.4]`.

### goto

C also has `goto label;`, which jumps to a labelled statement in the same function
`[C11 6.8.6.1]`. kDOOM never uses it, and neither does this book.

## Try it

Compile each program with the kDOOM options in your practice folder:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic face.c -o face.exe
```

1. **else if.** `face.c` computes the status-bar face's pain level the way
   `hud.c` does, for several health values:

   ```c
   #include <stdio.h>

   int main(void) {
     int healths[] = {100, 80, 42, 1, 0, -20};
     for (int i = 0; i < 6; ++i) {
       int h = healths[i];
       if (h <= 0)
         printf("health %3d: dead\n", h);
       else if (h >= 100)
         printf("health %3d: pain 0\n", h);
       else
         printf("health %3d: pain %d\n", h, (100 - h) * 5 / 101);
     }
     return 0;
   }
   ```

   ```text
   health 100: pain 0
   health  80: pain 0
   health  42: pain 2
   health   1: pain 4
   health   0: dead
   health -20: dead
   ```

2. **do-while.** `digits.c` peels digits off from the right like `number` in
   `hud.c`:

   ```c
   #include <stdio.h>

   int main(void) {
     int values[] = {200, 7, 0};
     for (int i = 0; i < 3; ++i) {
       int n = values[i];
       printf("%d ->", n);
       do {
         printf(" %d", n % 10);
       } while ((n /= 10) > 0);
       printf("\n");
     }
     return 0;
   }
   ```

   ```text
   200 -> 0 0 2
   7 -> 7
   0 -> 0
   ```

   Change `do { ... } while (...)` into an equivalent-looking `while ((n /= 10) > 0)`
   loop and see what `0` prints now: nothing, because the body never runs.

3. **A while loop down a tree.** `tree.c` is a three-node BSP tree stored as a table:
   each node has two children, and a child with bit 15 set is a subsector. It always
   takes the second child, the way `map_subsector` takes the child on the point's
   side:

   ```c
   #include <stdio.h>

   int main(void) {
     int child[3][2] = {{0x8000, 0x8001}, {0x8002, 0x8003}, {0, 1}};
     int n = 2;
     int steps = 0;
     while (!(n & 0x8000)) {
       n = child[n][1];
       ++steps;
     }
     printf("reached subsector %d after %d steps\n", n & 0x7FFF, steps);
     return 0;
   }
   ```

   ```text
   reached subsector 3 after 2 steps
   ```

   Node 2 (the root, the last node, as in Doom) leads to node 1, which leads to
   `0x8003`: subsector 3.

4. **switch and fall-through.** `skill.c`:

   ```c
   #include <stdio.h>

   int main(void) {
     for (int skill = 0; skill <= 6; ++skill) {
       printf("skill %d: ", skill);
       switch (skill) {
       case 1:
         printf("half damage, ");
       case 2:
         printf("easy\n");
         break;
       case 3:
         printf("medium\n");
         break;
       case 4:
       case 5:
         printf("hard\n");
         break;
       default:
         printf("not a skill\n");
       }
     }
     return 0;
   }
   ```

   GCC warns about the deliberate fall-through from `case 1` into `case 2`:

   ```text
   skill.c: In function 'main':
   skill.c:8:7: warning: this statement may fall through [-Wimplicit-fallthrough=]
       8 |       printf("half damage, ");
         |       ^~~~~~~~~~~~~~~~~~~~~~~
   skill.c:9:5: note: here
       9 |     case 2:
         |     ^~~~
   ```

   The program still runs:

   ```text
   skill 0: not a skill
   skill 1: half damage, easy
   skill 2: easy
   skill 3: medium
   skill 4: hard
   skill 5: hard
   skill 6: not a skill
   ```

   Skill 1 printed both texts because it fell through into `case 2`, matching the
   README's table (skill 1 is "easy" plus half damage). To silence the warning when
   you really mean to fall through, put the comment `/* fall through */` on its own
   line just before `case 2:`.

5. **break, continue and an early return.** `jumps.c`:

   ```c
   #include <stdio.h>

   static int find(const int *list, int count, int want) {
     for (int i = 0; i < count; ++i)
       if (list[i] == want)
         return i;
     return -1;
   }

   int main(void) {
     int types[] = {1, 3004, 2001, 9, 3004};
     for (int i = 0; i < 5; ++i) {
       if (types[i] == 1)
         continue;
       if (types[i] == 9)
         break;
       printf("spawn thing type %d\n", types[i]);
     }
     printf("first 3004 at index %d\n", find(types, 5, 3004));
     printf("first 42 at index %d\n", find(types, 5, 42));
     return 0;
   }
   ```

   ```text
   spawn thing type 3004
   spawn thing type 2001
   first 3004 at index 1
   first 42 at index -1
   ```

   Type 1 (the player start) was skipped by `continue`; type 9 stopped the loop with
   `break`, so the second 3004 was never reached. `find` returns from inside its loop,
   the kDOOM way, and returns -1 when nothing matches, like `wad_find`.

## Checkpoint

You can now:

- write `if`, `if`/`else` and `else if` chains, and know which `if` an `else` belongs
  to;
- choose between `while` (unknown count), `for` (counting, or any init/test/step
  pattern) and `do`-`while` (at least once);
- write nested loops and loops with empty parts, and trace them by hand;
- write a `switch` with `break`, shared cases and `default`, and explain fall-through
  and GCC's warning about it;
- use `break`, `continue`, `return` and early return, and explain how kDOOM avoids
  `break` and `continue` by putting the stopping test in the loop condition.

## Exercises

1. How many times does `patch_pixel` run in `render_patch` for a picture 16 wide and
   16 high? For a null `p`?
2. Rewrite `for (int i = 0; i < 3; ++i) printf("%d\n", i);` as a `while` loop.
3. In `warp`, what map name does `-warp 07` give when the IWAD is `doom2.wad`
   (default map `MAP01`)? And `-warp 2` with `doom1.wad`?
4. What does this print?

   ```c
   int n = 5;
   while (n > 0)
     n -= 2;
   printf("%d\n", n);
   ```

5. Why does `wad_find` loop from `num_lumps - 1` down to 0 and not from 0 up?
6. Rewrite this loop without `break`, the kDOOM way, by moving the test into the
   condition:

   ```c
   int found = -1;
   for (int i = 0; i < n; ++i) {
     if (list[i] == want) {
       found = i;
       break;
     }
   }
   ```

7. In `skill.c`, what is printed for skill 1 if you add `break;` after
   `printf("half damage, ");`?

## Answers

1. 16 x 16 = 256 times. For a null `p`, zero times: the outer condition
   `p && i < p->w` is false at once.
2. ```c
   int i = 0;
   while (i < 3) {
     printf("%d\n", i);
     ++i;
   }
   ```
3. `-warp 07`: `a` is `"07"`, which starts with a digit; `out` is `"MAP01"`, so not
   `'E'`; the last case gives `MAP%02d` with 7: `MAP07`. `-warp 2` with `doom1.wad`:
   there is no second number, so `two` is false, and the `E` case gives
   `E1M2` (episode 1, map `atoi("2") % 10` = 2).
4. `-1`. `n` goes 5, 3, 1, -1; the loop stops when `n > 0` is false.
5. Later WADs are loaded after earlier ones, so their lumps have higher indices.
   Searching from the end finds a PWAD's lump before the IWAD's lump of the same
   name, so the PWAD wins.
6. ```c
   int found = -1;
   for (int i = 0; found < 0 && i < n; ++i)
     found = list[i] == want ? i : -1;
   ```
   The same shape as `pnames_for` `[kDOOM src/gfx.c:249-250]`.
7. `skill 1: half damage, ` with no `easy` and no new line, so the next output,
   `skill 2: easy`, continues on the same line. The `break` ends the `switch` before
   `case 2` is reached.

> **Next:** [Preamble 8 - Functions](preamble-08-functions.md)
