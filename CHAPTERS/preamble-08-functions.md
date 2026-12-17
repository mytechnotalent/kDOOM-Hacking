# Preamble 8 - Functions

> **Before you start:** [Preamble 7 - Control Flow](preamble-07-control-flow.md)
>
> **Goal:** define and call functions with parameters and return values, tell
> declarations, definitions and prototypes apart, keep helpers private with `static`,
> write a recursive function like kDOOM's BSP walk, and document every function in
> kDOOM's Doxygen style within the 8-line rule.

## Why this matters

A **function** is a named piece of code that does one job. You have used functions
from the start (`main`, `printf`) and seen many of kDOOM's. kDOOM is built almost
entirely out of small functions: its 13 `.c` files contain hundreds of them, and no
function body is longer than eight lines. That only works if you are fluent with
functions: how values go in, how a result comes out, how one file calls a function
defined in another, and how a function can call itself.

This preamble also introduces the two code-style rules you will see on every page of
the build chapters: the Doxygen comment above each function and the 8-line limit.

## Defining a function

### The parts

A **function definition** has a return type, a name, a parameter list in parentheses,
and a body in braces `[C11 6.9.1]`:

```c
static float lerp(float a, float b, float t) { return a + (b - a) * t; }
```

`[kDOOM src/main.c:634]`

| Part | Here | Meaning |
|------|------|---------|
| storage class | `static` | private to this file (see "static functions") |
| return type | `float` | the type of the value the function gives back |
| name | `lerp` | how callers refer to it |
| parameters | `float a, float b, float t` | named inputs, each with a type |
| body | `{ return a + (b - a) * t; }` | the statements that run |

A **parameter** is a variable that belongs to the function and receives a value from
the caller. Inside the body, `a`, `b` and `t` are ordinary local variables.

### Calling a function

A **call** is the function's name followed by **arguments** in parentheses:
`lerp(prev.x, mo->x, t)` `[kDOOM src/main.c:645]`. "In preparing for the call to a
function, the arguments are evaluated, and each parameter is assigned the value of the
corresponding argument" `[C11 6.5.2.2]`. Then the body runs. The call itself is an
expression whose value is what the function returns.

### Return values

`return expression;` ends the function and gives the value of the expression to the
caller. If the expression has a different type from the function's return type, "the
value is converted as if by assignment" to the return type `[C11 6.8.6.4]`. A function
can have several `return` statements (Preamble 7's early returns).

### void

A function that gives nothing back has the return type **`void`** and uses `return;`
with no value (or just reaches its closing brace). kDOOM's drawing functions are
`void`:

```c
void render_frame(uint32_t *fb, const camera_t *cam);
```

`[kDOOM src/render.h:159]`.

A function that takes **no** parameters is written with `void` in its parameter list:
"The special case of an unnamed parameter of type void as the only item in the list
specifies that the function has no parameters" `[C11 6.7.6.3]`:

```c
int wad_count(void);
```

`[kDOOM src/wad.h:100]`. Always write `(void)`, not `()`. In a declaration that is not
a definition, empty parentheses mean something different and weaker: "no information
about the number or types of the parameters is supplied" `[C11 6.7.6.3]`, so the
compiler could not check calls.

## Pass by value

Each parameter is a **copy** of its argument `[C11 6.5.2.2]`. Changing a parameter
inside the function changes the copy, not the caller's variable:

```c
static void hurt(int health, int damage) {
  health -= damage;
}
```

Calling `hurt(h, 30)` leaves `h` unchanged. (The `Try it` section runs this.) To let a
function change the caller's variable, C passes the variable's **address** instead, a
**pointer**. kDOOM's `read_file` does this to hand back the file size as well as the
buffer: its parameter `long *size` receives the address of the caller's `size`
`[kDOOM src/wad.c:63]`. Pointers are [Preamble 10](preamble-10-pointers.md).

## Declarations, definitions and prototypes

### Declaration versus definition

- A **definition** of a function includes its body. It creates the function. There
  must be exactly one in the whole program.
- A **declaration** without a body only announces the function: its name, return type
  and parameter types. It ends with `;`. There can be many.

```c
int wad_find(const char *name);                 /* declaration */

int wad_find(const char *name) {               /* definition */
  ...
}
```

The declaration is in `src/wad.h` `[kDOOM src/wad.h:67]` and the definition in
`src/wad.c` `[kDOOM src/wad.c:128-135]`.

### Prototypes

A declaration that lists the parameter types is a **prototype** `[C11 6.7.6.3]`. A
definition with a parameter list "also serves as a function prototype for later calls
to the same function in the same translation unit" `[C11 6.9.1]` (a **translation
unit** is one `.c` file with everything it includes).

The compiler uses the prototype to check every call: the number of arguments, and that
each can be converted to the parameter's type. Without one, GCC refuses the call. In
`noproto.c` below, `main` calls `twice` before the compiler has seen it:

```c
#include <stdio.h>

int main(void) {
  printf("%d\n", twice(21));
  return 0;
}

int twice(int x) { return 2 * x; }
```

```text
noproto.c: In function 'main':
noproto.c:4:18: error: implicit declaration of function 'twice' [-Wimplicit-function-declaration]
    4 |   printf("%d\n", twice(21));
      |                  ^~~~~
```

There are two fixes: define `twice` above `main`, or put a prototype
`int twice(int x);` above `main`.

### How kDOOM arranges them

kDOOM uses both fixes, by rule:

1. **Public functions** (called from other files) have their prototype in the file's
   header. `wad.h` declares `wad_add`, `wad_find`, `wad_i16`, `wad_i32` and the rest
   `[kDOOM src/wad.h:59-124]`. Any `.c` file that does `#include "wad.h"` can call
   them.
2. **Private helpers** in a `.c` file are defined **above** the functions that call
   them, so no separate prototype is needed. In `wad.c`, `file_size` (line 49) comes
   before `read_file` (line 63), which calls it, and `read_file` comes before
   `wad_add` (line 117).
3. When a helper must be used **before** its definition, kDOOM writes a prototype near
   the top of the file. `player.c` builds a table of pickup handlers at line 94, but
   the handlers are defined later, so it declares them first:

   ```c
   static bool give_health(player_t *p, int amount, int limit);
   static bool give_armor(player_t *p, int amount, int type);
   ```

   `[kDOOM src/player.c:75-76]` (seven more follow, to line 83).

## static functions

### Linkage

Every function name has a **linkage**, which says whether the same name in another
file means the same function:

- **External linkage:** the name is shared across the whole program. A function
  declared without a storage class gets this: its linkage is "as if it were declared
  with the storage-class specifier extern" `[C11 6.2.2]`.
- **Internal linkage:** the name is private to its translation unit. "If the
  declaration of a file scope identifier for an object or a function contains the
  storage-class specifier static, the identifier has internal linkage"
  `[C11 6.2.2]`.

So `static` in front of a function means **"only this `.c` file can call it."**

### Why kDOOM makes every helper static

In `wad.c`, the four helpers are `static` and the public API is not:

```text
49:  static long file_size(FILE *f) {
63:  static uint8_t *read_file(const char *path, long *size) {
81:  static void set_lump(lump_t *l, const uint8_t *buf, const uint8_t *e) {
95:  static void add_lumps(const uint8_t *buf, int32_t count, int32_t dir) {
102: void wad_name(char out[9], const char *in) {
117: bool wad_add(const char *path) {
128: int wad_find(const char *name) {
```

(line numbers in `src/wad.c`). This has three benefits:

1. **No name clashes.** `render.c` and `automap.c` can each have a private helper with
   the same name without the linker complaining.
2. **A clear interface.** The header lists exactly what other files may use;
   everything else can change freely.
3. **The compiler knows every caller,** so it can warn about unused helpers and
   optimize more.

The same goes for file-scope variables: `static int num_lumps = 0;`
`[kDOOM src/wad.c:39]` cannot be touched from any other file.

The `Try it` section shows the linker refusing to let another file call a `static`
function.

## Unused parameters

Sometimes a function must accept a parameter it does not need. In `player.c`, every
pickup handler has the same type, so that they can all sit in one table:

```c
typedef bool (*give_fn)(player_t *p, int amount, int arg);
```

`[kDOOM src/player.c:49]` (a pointer-to-function type, explained in
[Preamble 10](preamble-10-pointers.md)). The bonus armor handler never uses the third
argument. With `-Wextra`, GCC would warn "unused parameter". kDOOM silences that by
casting the parameter to `void`, which uses its value and throws it away:

```c
static bool give_bonus_armor(player_t *p, int amount, int unused) {
  (void)unused;
  p->armor = p->armor + amount > 200 ? 200 : p->armor + amount;
  p->armortype = p->armortype ? p->armortype : 1;
  return true;
}
```

`[kDOOM src/player.c:155-160]`. Two can be silenced in one statement with the comma
operator: `(void)amount, (void)unused;` `[kDOOM src/player.c:222]`.

## Recursion

### A function that calls itself

A function may call itself, directly or through other functions: "Recursive function
calls shall be permitted, both directly and indirectly through any chain of other
functions" `[C11 6.5.2.2]`. This is **recursion**. Each call gets its own fresh set of
parameters and local variables: "If the block is entered recursively, a new instance
of the object is created each time" `[C11 6.2.4]`.

A recursive function needs:

1. a **base case** that returns without calling itself, and
2. a **recursive case** that calls itself on a smaller part of the problem, so that the
   base case is always reached.

The classic example is the factorial, n! = n x (n-1) x ... x 1:

```c
static int factorial(int n) { return n <= 1 ? 1 : n * factorial(n - 1); }
```

`factorial(3)` calls `factorial(2)`, which calls `factorial(1)`, which returns 1 (the
base case). Then `factorial(2)` returns 2 x 1 = 2, and `factorial(3)` returns
3 x 2 = 6.

### kDOOM's recursive BSP walk

Doom maps come with a **BSP tree** ([Preamble 22](preamble-22-what-is-doom.md)): each
**node** splits part of the map in two with a line and has two children; each child is
either another node or a **subsector**, a convex piece of floor that is a leaf of the
tree. A child number with bit 15 (`0x8000`) set is a subsector (Preamble 2). To draw
walls from nearest to farthest, the renderer visits the child on the viewer's side
first, then the other child. Trees are naturally recursive, and so is this function:

```c
/**
 * @brief Walk the BSP front to back
 *
 * @param n node index, or subsector index with bit 0x8000
 */
static void render_node(int n) {
  if (open_cols <= 0 || (n & 0x8000)) {
    if (open_cols > 0)
      render_sub(n & 0x7FFF);
    return;
  }
  int side = map_node_side(&g_map.nodes[n], vx, vy);
  render_node(g_map.nodes[n].child[side]);
  render_node(g_map.nodes[n].child[side ^ 1]);
}
```

`[kDOOM src/render.c:2253-2267]`. Reading it as base case and recursive case:

- **Base case** (lines 651-655): if `n` is a subsector, draw it (unless every screen
  column is already filled, `open_cols <= 0`), then return. Also return at once when
  the screen is full, even at a node: nothing behind can be visible, so the rest of
  the tree is skipped.
- **Recursive case** (lines 656-658): find which side of node `n`'s line the viewer
  (`vx`, `vy`) is on, 0 or 1. Walk that child first, then the other one
  (`side ^ 1` flips 0 and 1, Preamble 6).

The walk starts at the root, which in Doom's data is the **last** node:

```c
  render_node(g_map.num_nodes > 0 ? g_map.num_nodes - 1 : 0x8000);
```

`[kDOOM src/render.c:2433]`. A map with no nodes has a single subsector, so the call
passes `0x8000`, "subsector 0".

The original Doom does the same thing in `R_RenderBSPNode`, "Renders all subsectors
below a given node, traversing subtree recursively":

```c
    // Recursively divide front space.
    R_RenderBSPNode (bsp->children[side]); 

    // Possibly divide back space.
    if (R_CheckBBox (bsp->bbox[side^1]))	
	R_RenderBSPNode (bsp->children[side^1]);
```

`[DOOM r_bsp.c:572-577]`, with `#define NF_SUBSECTOR 0x8000` as the leaf flag
`[DOOM doomdata.h:178]`. Doom skips the back child when its bounding box is not
visible; kDOOM instead stops as soon as no screen column is open.

### Recursion or a loop?

Every call uses some memory (a **stack frame**) until it returns, so recursion depth
should stay modest. For the BSP walk the depth is the height of the tree. In the nine
maps of `doom1.wad` the deepest path from the root to a subsector passes through 19
nodes (E1M5, E1M7 and E1M8), so at most 20 calls of `render_node` are active at once,
which is nothing. When only **one** branch is followed, a loop
does the same job without recursion. That is what `map_subsector` does to find the
subsector under a point: it only goes down one side, so it is a `while` loop
`[kDOOM src/map.c:211-218]` (Preamble 7). Use recursion when you must visit **both**
branches, as `render_node` does.

## kDOOM's function style

### The Doxygen comment

Every kDOOM function has a comment block in **Doxygen** format directly above it.
Doxygen is a tool that builds documentation from such comments; the format is also
easy to read as plain text:

```c
/**
 * @brief Find the most recently loaded lump with a name
 *
 * @param name lump name (case-insensitive, up to 8 characters)
 * @return lump index or -1 if not found
 */
int wad_find(const char *name);
```

`[kDOOM src/wad.h:61-67]`.

- The block starts with `/**` (two stars) and ends with `*/`. Each line in between
  starts with ` * `.
- `@brief` gives a one-line summary.
- `@param name description` documents each parameter, in order.
- `@return description` says what comes back. A `void` function has no `@return`.

Where the comment goes:

- A **public** function is documented once, in the **header**, above its prototype,
  as `wad_find` above. Its definition in the `.c` file has no comment block: in
  `wad.c`, `wad_find` starts at line 128 right after a blank line.
- A **static** function is documented in the **`.c` file**, above its definition, as
  `render_node` above.

### The 8-line rule

Every function body in kDOOM is **at most 8 lines**, counting the lines between the
opening line (with `{`) and the closing `}`. Inside a body there are **no blank lines
and no comments**: the Doxygen block above says what the function does, and the code
is short enough to read at once. A check of every function in `src/*.c` while writing
this book found the longest bodies at exactly 8 lines (for example `read_file` and
`wad_add` in `wad.c`) and none longer.

You have already seen the tools kDOOM uses to stay within eight lines:

- **Small helper functions** with good names, such as `clampi`, `lerp` and
  `file_size`. When a body grows, part of it becomes a new `static` function.
- **Early returns** for special cases (`if (!f) return NULL;`).
- **`?:` and `&&`/`||`** instead of `if`/`else` blocks when choosing a value.
- **The comma operator** to do several small things in one statement.
- **Tables plus a loop** instead of long `if`/`else` chains or `switch`.
- **No braces** around single statements.

A function that follows the rules, from `player.c`:

```c
/**
 * @brief Give health up to a limit
 *
 * @param p player
 * @param amount health to add
 * @param limit maximum health
 * @return false if already at the limit
 */
static bool give_health(player_t *p, int amount, int limit) {
  if (p->mo->health >= limit)
    return false;
  p->mo->health = p->mo->health + amount > limit ? limit
                                                 : p->mo->health + amount;
  return true;
}
```

`[kDOOM src/player.c:115-129]`: a summary, every parameter, the meaning of the return
value, and a 5-line body. [Preamble 23](preamble-23-the-code-style.md) covers the
whole style.

## Try it

Compile each program in your practice folder with the kDOOM options:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic lerp.c -o lerp.exe
```

1. **A prototype and a documented static function.** `lerp.c` calls `lerp` before its
   definition, so it declares it first:

   ```c
   #include <stdio.h>

   static float lerp(float a, float b, float t);

   int main(void) {
     printf("lerp(0, 10, 0.25) = %.2f\n", lerp(0.0f, 10.0f, 0.25f));
     printf("lerp(64, 96, 0.5) = %.2f\n", lerp(64.0f, 96.0f, 0.5f));
     return 0;
   }

   /**
    * @brief Linear interpolation
    *
    * @param a value at t = 0
    * @param b value at t = 1
    * @param t fraction
    * @return interpolated value
    */
   static float lerp(float a, float b, float t) { return a + (b - a) * t; }
   ```

   ```text
   lerp(0, 10, 0.25) = 2.50
   lerp(64, 96, 0.5) = 80.00
   ```

   Delete the prototype line and compile again: GCC reports an implicit declaration
   of `lerp` (and, because the later definition then does not match the guess, an
   error about conflicting types).

2. **Pass by value.** `byvalue.c`:

   ```c
   #include <stdio.h>

   static void hurt(int health, int damage) {
     health -= damage;
     printf("inside hurt: health = %d\n", health);
   }

   int main(void) {
     int health = 100;
     hurt(health, 30);
     printf("back in main: health = %d\n", health);
     return 0;
   }
   ```

   ```text
   inside hurt: health = 70
   back in main: health = 100
   ```

   `hurt` changed its own copy. `main`'s `health` is untouched.

3. **Recursion, step by step.** `bsp.c` is `render_node` without the drawing: it
   prints each call, indented by its depth, on the same small tree as Preamble 7's
   `tree.c`. `%*s` with `depth * 2` and `""` prints `depth * 2` spaces.

   ```c
   #include <stdio.h>

   static const int child[3][2] = {{0x8000, 0x8001}, {0x8002, 0x8003}, {0, 1}};

   /**
    * @brief Visit every leaf below a node, front child first
    *
    * @param n node index, or leaf index with bit 0x8000
    * @param depth how many calls deep this call is
    */
   static void walk(int n, int depth) {
     printf("%*scall walk(0x%04X)\n", depth * 2, "", (unsigned)n);
     if (n & 0x8000) {
       printf("%*s  draw subsector %d\n", depth * 2, "", n & 0x7FFF);
       return;
     }
     walk(child[n][0], depth + 1);
     walk(child[n][1], depth + 1);
   }

   int main(void) {
     walk(2, 0);
     return 0;
   }
   ```

   ```text
   call walk(0x0002)
     call walk(0x0000)
       call walk(0x8000)
         draw subsector 0
       call walk(0x8001)
         draw subsector 1
     call walk(0x0001)
       call walk(0x8002)
         draw subsector 2
       call walk(0x8003)
         draw subsector 3
   ```

   Every subsector is visited exactly once, the first child's whole subtree before
   the second's. Change `walk(child[n][0], ...)` and `walk(child[n][1], ...)` to visit
   child 1 first: the order becomes 3, 2, 1, 0. That is what `side` does in kDOOM: it
   picks which subtree comes first depending on where the viewer stands.

4. **Factorial.** `fact.c`:

   ```c
   #include <stdio.h>

   static int factorial(int n) { return n <= 1 ? 1 : n * factorial(n - 1); }

   int main(void) {
     for (int n = 0; n <= 5; ++n)
       printf("%d! = %d\n", n, factorial(n));
     return 0;
   }
   ```

   ```text
   0! = 1
   1! = 1
   2! = 2
   3! = 6
   4! = 24
   5! = 120
   ```

5. **static stops the linker.** Make two files. `helper.c`:

   ```c
   static int secret(void) { return 42; }

   int shared(void) { return secret() + 1; }
   ```

   `usehelper.c`, which tries to call both:

   ```c
   #include <stdio.h>

   int shared(void);
   int secret(void);

   int main(void) {
     printf("shared() = %d\n", shared());
     printf("secret() = %d\n", secret());
     return 0;
   }
   ```

   Compile both files into one program:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic usehelper.c helper.c -o usehelper.exe
   ```

   Both files compile, but linking fails. The message starts with the long path of the
   linker `ld.exe` inside your WinLibs folder; shortened, it reads:

   ```text
   .../ld.exe: ...usehelper.c:(.text.startup+0x1d): undefined reference to `secret'
   collect2.exe: error: ld returned 1 exit status
   ```

   `shared` has external linkage, so the linker connects the call in `usehelper.c` to
   it. `secret` is `static` in `helper.c`, so outside that file it does not exist.
   Delete the line that calls `secret()` in `main` (and its prototype), and the program
   links and prints `shared() = 43`.

## Checkpoint

You can now:

- define a function with a return type, parameters and a body, and call it;
- explain pass by value and why `hurt` cannot change the caller's variable;
- tell a declaration from a definition, write a prototype, and say why kDOOM puts
  public prototypes in headers and defines private helpers before their callers;
- write `(void)` for an empty parameter list and `(void)name;` for an unused
  parameter;
- make a helper private with `static` and explain internal linkage;
- write a recursive function with a base case, and trace `render_node`;
- write the Doxygen block for a function and keep its body within eight lines.

## Exercises

1. Write a function `int clamp_light(int light)` that returns `light` limited to 0 to
   255, using `?:` as `clampi` does. Give it a Doxygen comment.
2. Which of these are declarations only, and which are definitions?
   (a) `int wad_count(void);` (b) `int wad_count(void) { return num_lumps; }`
   (c) `static bool fail(const char *msg);`
3. A file `a.c` defines `static int helper(void)`, and `b.c` also defines
   `static int helper(void)`. Do they clash when linked together? What if neither were
   `static`?
4. What is printed by this program?

   ```c
   static void twice(int x) { x = x * 2; }

   int main(void) {
     int v = 21;
     twice(v);
     printf("%d\n", v);
     return 0;
   }
   ```

5. Write a recursive function `int count_leaves(int n)` for the `child` table in
   `bsp.c` that returns how many subsectors are below `n`. What does
   `count_leaves(2)` return?
6. In `render_node`, what happens on the very first call if `open_cols` is already 0?
7. Why does `map_subsector` use a `while` loop while `render_node` uses recursion?

## Answers

1. ```c
   /**
    * @brief Limit a light level to the valid range
    *
    * @param light light level
    * @return light clamped to 0..255
    */
   static int clamp_light(int light) {
     return light < 0 ? 0 : light > 255 ? 255 : light;
   }
   ```
2. (a) declaration (a prototype); (b) definition, which is also a prototype for the
   rest of the file `[C11 6.9.1]`; (c) declaration of a static function, which must
   then be defined later in the same file.
3. No clash: each `static` name has internal linkage and is private to its file
   `[C11 6.2.2]`. Without `static` both would have external linkage, there would be
   two definitions of `helper`, and the linker would report a multiple definition
   error.
4. `21`. `twice` doubles its own copy `x`; `v` is unchanged `[C11 6.5.2.2]`.
5. ```c
   static int count_leaves(int n) {
     if (n & 0x8000)
       return 1;
     return count_leaves(child[n][0]) + count_leaves(child[n][1]);
   }
   ```
   `count_leaves(2)` is 4: node 2 has nodes 0 and 1 below it, each with two
   subsectors.
6. The condition `open_cols <= 0 || (n & 0x8000)` is true, the inner `if` is false
   (nothing to draw), and the function returns at once without walking the tree.
7. `map_subsector` follows only one child at each node (the one the point is on), so
   a loop that replaces `n` with that child is enough. `render_node` must visit both
   children, and the second visit has to happen after the whole first subtree is
   done; recursion remembers where to come back to.

> **Next:** [Preamble 9 - Arrays and Strings](preamble-09-arrays-and-strings.md)
