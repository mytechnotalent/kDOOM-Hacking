# Preamble 6 - Operators and Expressions

> **Before you start:** [Preamble 5 - Variables and Types](preamble-05-variables-and-types.md)
>
> **Goal:** read and write every kind of C expression kDOOM uses: arithmetic and `%`,
> comparisons, `&&` `||` `!` with short-circuiting, the bitwise operators, compound
> assignment, `++` and `--`, the conditional `?:` and the comma operator, and know
> how integer promotion and precedence decide the result.

## Why this matters

An **expression** is a piece of code that computes a value: `2 + 3`, `health > 0`,
`n & 0x8000`. An **operator** is the symbol that does the computing (`+`, `>`, `&`).
The values it works on are its **operands**.

kDOOM's functions are short (at most eight lines each, Preamble 8), so a lot happens
inside single expressions. Its code uses the conditional operator `?:` and the comma
operator far more than most C programs. For example, one line of the renderer clamps
a value to a range:

```c
  return v < lo ? lo : v > hi ? hi : v;
```

`[kDOOM src/render.c:294]`. After this preamble you will read that line at a glance.

## Arithmetic

### The five arithmetic operators

| Operator | Meaning | Example | Value |
|----------|---------|---------|-------|
| `+` | add | `2 + 3` | 5 |
| `-` | subtract (or negate: `-x`) | `2 - 3` | -1 |
| `*` | multiply | `2 * 3` | 6 |
| `/` | divide | `7 / 2` | 3 |
| `%` | remainder (integers only) | `7 % 2` | 1 |

kDOOM's linear interpolation, used to place the camera between two ticks, is pure
arithmetic:

```c
static float lerp(float a, float b, float t) { return a + (b - a) * t; }
```

`[kDOOM src/main.c:634]`. With a = 64, b = 96, t = 0.5: 96 - 64 = 32, 32 x 0.5 = 16,
64 + 16 = 80, halfway between.

### Division and remainder

Integer division discards the fraction: "the result of the / operator is the algebraic
quotient with any fractional part discarded", which the standard notes "is often
called truncation toward zero" `[C11 6.5.5]`. The remainder `%` is defined so that
`(a/b)*b + a%b` equals `a` `[C11 6.5.5]`.

That rule settles the sign of `%` with negative numbers:

| Expression | `/` | `%` | Check `(a/b)*b + a%b` |
|------------|-----|-----|------------------------|
| `7, 2` | 3 | 1 | 3 x 2 + 1 = 7 |
| `-7, 2` | -3 | -1 | -3 x 2 + (-1) = -7 |
| `7, -2` | -3 | 1 | -3 x -2 + 1 = 7 |

So in C the remainder has the **sign of the left operand**: `-7 % 2` is -1, not 1.
Code that uses `%` to wrap a value into a range, such as "which of 10 digits", must
therefore keep the left operand non-negative. kDOOM does. Its status-bar number
printer only takes the remainder of positive values:

```c
    snprintf(name, sizeof(name), "%s%d", font, n > 0 ? n % 10 : 0);
```

`[kDOOM src/hud.c:72]`: for a negative `n` it draws the digit 0 instead of asking for
`n % 10`, which would be negative and name a lump that does not exist.

kDOOM uses `%` to cycle through animation frames:

```c
    xlat[i] = a->first + (i - a->first + tic / a->speed) % n;
```

`[kDOOM src/gfx.c:331]`. Every operand is non-negative, so the result is always 0 to
`n - 1`. And for random numbers: `rand() % 256` is a number from 0 to 255
`[kDOOM src/mobj.c:77]`.

## Comparisons

| Operator | Meaning |
|----------|---------|
| `<` `>` `<=` `>=` | less, greater, less or equal, greater or equal |
| `==` | equal (two `=` signs) |
| `!=` | not equal |

A comparison yields the `int` 1 if it is true and 0 if it is false `[C11 6.5.8]`,
`[C11 6.5.9]`. That result is an ordinary number, and kDOOM uses it as one. This
function says which side of a BSP partition line a point is on:

```c
int map_node_side(const node_t *n, float x, float y) {
  return (y - n->y) * n->dx >= n->dy * (x - n->x);
}
```

`[kDOOM src/map.c:207-209]`: the comparison's 1 or 0 is returned directly as the child
index. And this comparator for sorting returns -1, 0 or 1 by subtracting two
comparisons:

```c
  return (da < db) - (da > db);
```

`[kDOOM src/render.c:2278]`. If `da` is 5 and `db` is 9: (1) - (0) = 1. If equal:
0 - 0 = 0. If `da` is 9 and `db` is 5: 0 - 1 = -1.

`=` and `==` are different operators. `x = 5` stores 5 in `x`; `x == 5` asks whether
`x` is 5. Writing `=` by mistake in a test is a classic bug; GCC's `-Wall` warns
"suggest parentheses around assignment used as truth value" when it sees one.

The standard warns about chains: `a < b < c` is not maths notation; it means
`(a < b) < c`, comparing 0 or 1 with `c` `[C11 6.5.8]`. Write `a < b && b < c`.

## Logical operators

### And, or, not

| Operator | Yields 1 when |
|----------|---------------|
| `a && b` | both `a` and `b` are non-zero `[C11 6.5.13]` |
| `a \|\| b` | at least one of them is non-zero `[C11 6.5.14]` |
| `!a` | `a` is zero; `!E` is the same as `(0==E)` `[C11 6.5.3.3]` |

In C, any non-zero value counts as true and zero as false.

kDOOM decides whether to spawn a map thing with three conditions joined by `&&`:

```c
  else if ((t->flags & bit) && !(t->flags & 16) && !left_out(t->type))
```

`[kDOOM src/game.c:69]`: the thing must be present on this skill, must not have
flag 16 set (multiplayer-only things), and must not be left out by `-nomonsters`.

### Short-circuit evaluation

`&&` and `||` evaluate left to right and **stop as soon as the answer is known**. For
`&&`: "If the first operand compares equal to 0, the second operand is not evaluated"
`[C11 6.5.13]`. For `||`, if the first operand is non-zero, the second is not
evaluated `[C11 6.5.14]`. There is also a sequence point between the two operands:
everything on the left is finished before the right starts.

This is not just a speed-up. kDOOM uses it to guard against invalid data:

```c
  const info_t *in = info_find(type);
  return g_nomonsters && in && (in->flags & MF_COUNTKILL);
```

`[kDOOM src/game.c:55-56]`. `info_find` returns `NULL` (no information) for an
unknown thing type. If `in` is `NULL`, `in && ...` stops there, so `in->flags` is never
read from a null pointer (which would crash).

The same guard protects WAD loading:

```c
  if (!buf || size < 12 || memcmp(buf + 1, "WAD", 3) != 0)
    return false;
```

`[kDOOM src/wad.c:120-121]`: if the file could not be read (`!buf`), the size and the
bytes are never looked at.

Short-circuiting also controls **side effects** (changes such as decrementing a
variable). In the object animator:

```c
  if (mo->tics < 0 || --mo->tics > 0)
    return;
```

`[kDOOM src/mobj.c:611-612]`. A negative `tics` means "this frame lasts forever". In
that case the `||` is already true and `--mo->tics` is not evaluated, so the counter
is not touched. Otherwise the counter is decremented and the function returns while
it is still above zero.

## Bitwise operators

### Bits as flags

A single `int` holds 32 bits, and each bit can be a yes/no **flag**. kDOOM stores
object properties this way:

```c
#define MF_SOLID 1
...
#define MF_SHOOTABLE 2
...
#define MF_COUNTKILL 16
...
#define MF_FLOAT 32
```

`[kDOOM src/info.h:38-48]` (comment lines between them left out). Each constant is a
power of two, so each has exactly one bit set: 1 is bit 0, 2 is bit 1, 16 is bit 4,
32 is bit 5.

The bitwise operators work on each bit position separately:

| Operator | Each result bit is 1 when | Example | Value |
|----------|---------------------------|---------|-------|
| `a & b` | both bits are 1 `[C11 6.5.10]` | `0x8003 & 0x7FFF` | 3 |
| `a \| b` | at least one bit is 1 `[C11 6.5.12]` | `1 \| 2 \| 16` | 19 |
| `a ^ b` | exactly one bit is 1 `[C11 6.5.11]` | `1 ^ 1` | 0 |
| `~a` | the bit is 0 (every bit flipped) `[C11 6.5.3.3]` | `~2` | ...11111101 |
| `a << n` | bits moved left n places, zeros in `[C11 6.5.7]` | `1 << 2` | 4 |
| `a >> n` | bits moved right n places `[C11 6.5.7]` | `200 >> 4` | 12 |

### The four flag operations

**Set flags** with `|`: `MF_SOLID | MF_SHOOTABLE | MF_COUNTKILL` is 1 + 2 + 16 = 19,
binary 10011. kDOOM gives the player a key with

```c
  p->keys |= bit;
```

`[kDOOM src/player.c:207]`.

**Test a flag** with `&`: `flags & MF_COUNTKILL` is 16 (non-zero, true) if the bit is
set and 0 otherwise, as in `(in->flags & MF_COUNTKILL)` above. kDOOM draws a key icon
only for keys the player has:

```c
    if (keys & (1 << i))
```

`[kDOOM src/hud.c:105]`: `1 << i` is the flag for key `i` (1, 2 or 4).

**Clear flags** with `& ~`: `~(MF_SHOOTABLE | MF_SOLID | MF_FLOAT)` has every bit set
except those three, so `&` with it keeps everything else and clears them. When a
thing dies:

```c
  t->flags &= ~(MF_SHOOTABLE | MF_SOLID | MF_FLOAT);
```

`[kDOOM src/mobj.c:234]`.

**Flip a flag** with `^`: `x ^ 1` turns 0 into 1 and 1 into 0. The BSP walk visits
the near child, then the other one:

```c
  render_node(g_map.nodes[n].child[side]);
  render_node(g_map.nodes[n].child[side ^ 1]);
```

`[kDOOM src/render.c:2265-2266]`. And Tab toggles the automap with
`show_map ^= IsKeyPressed(KEY_TAB);` `[kDOOM src/main.c:568]`: when the key was
pressed this frame, `IsKeyPressed` returns true (1) and the flag flips.

### Shifts as multiplication and division

For non-negative values, `x << n` is `x` times 2^n and `x >> n` is `x` divided by 2^n,
rounded down `[C11 6.5.7]`. kDOOM turns a Doom light level (0 to 255) into one of 16
light bands with `>> 4` (divide by 16):

```c
  return mo->bright ? -1 : mo->sector->light >> 4;
```

`[kDOOM src/render.c:2192]`: light 200 gives 200 >> 4 = 12. Skill 1 halves damage with
`dmg >> 1` `[kDOOM src/player.c:703]`. And `wad_i16`/`wad_i32` use `<< 8`, `<< 16` and
`<< 24` to put bytes in place (Preamble 2).

### Shift rules that matter

The standard sets limits on shifts `[C11 6.5.7]`:

- Shifting by a negative amount, or by the width of the type or more (32 or more for
  a 32-bit `int`), is undefined.
- `E1 << E2` on a signed `E1` is defined only if `E1` is non-negative and the result
  fits; otherwise it is undefined.
- `E1 >> E2` on a negative signed `E1` gives an implementation-defined result.

This is why `wad_i32` converts every byte to `uint32_t` before shifting:
`(uint32_t)p[3] << 24`. A byte of 0x80 or more shifted left 24 places as a signed
`int` would not fit in an `int`, which is undefined; as an unsigned value it is fine.
`wad_i16` needs no cast, because a byte shifted 8 places is at most 0xFF00 = 65280,
which fits in an `int` easily.

## Assignment

### Simple and chained assignment

`x = e` stores the value of `e` in `x`. It is itself an expression whose value is the
new value of `x` `[C11 6.5.16]`, and `=` groups right to left. So
`a = b = 0` means `a = (b = 0)`: both become 0. kDOOM uses this to set two fields at
once:

```c
    mo->angle = mo->movedir = t->angle * (float)M_PI / 180.0f;
```

`[kDOOM src/game.c:72]`.

### Compound assignment

`x op= e` is short for `x = x op (e)`, except `x` is evaluated only once
`[C11 6.5.16.2]`. Every arithmetic and bitwise operator has one: `+=`, `-=`, `*=`,
`/=`, `%=`, `&=`, `|=`, `^=`, `<<=`, `>>=`.

```c
  latch_use |= IsKeyPressed(KEY_E);
```

`[kDOOM src/main.c:582]`: once a key press is seen, `latch_use` stays true until the
next tick uses it and clears it.

```c
  map_scale *= powf(2.0f, d * GetFrameTime());
```

`[kDOOM src/main.c:692]`: the automap zoom is multiplied, so holding `=` for one
second doubles it.

Because an assignment has a value, it can sit inside a larger expression. The
status-bar number printer divides `n` by 10 and tests the new value in one go:

```c
  } while ((n /= 10) > 0);
```

`[kDOOM src/hud.c:75]`. The parentheses are needed: without them, `>` would bind first
(see "Precedence").

## Increment and decrement

`++x` adds 1 to `x` and its value is the **new** `x`; it is the same as `x += 1`
`[C11 6.5.3.1]`. `x++` also adds 1, but its value is the **old** `x`
`[C11 6.5.2.4]`. `--x` and `x--` subtract 1 the same way.

```c
int i = 5;
int a = i++;   /* a = 5, then i = 6 */
int b = ++i;   /* i = 7, then b = 7 */
```

When only the side effect matters, both forms do the same; kDOOM writes the prefix
form, as in `++num_files;` `[kDOOM src/wad.c:99]` and `--open_cols;`
`[kDOOM src/render.c:2059]`. It uses the postfix form where the old value is wanted:

```c
    set_lump(&lumps[num_lumps++], buf, buf + dir + i * 16);
```

`[kDOOM src/wad.c:98]`: fill in entry number `num_lumps`, and move `num_lumps` on to
the next free entry.

**Never** use a variable twice in one expression where one use changes it, such as
`i++ + i` or `a[i] = i++`. If a side effect on a variable is unsequenced relative to
another use of the same variable, "the behavior is undefined" `[C11 6.5]`.

## The conditional operator ?:

`c ? a : b` is an expression with three operands. "The first operand is evaluated";
then "the second operand is evaluated only if the first compares unequal to 0; the
third operand is evaluated only if the first compares equal to 0", and the result is
the value of whichever was evaluated `[C11 6.5.15]`. It is an `if`/`else` that gives a
value.

```c
  float speed = IsKeyDown(KEY_LEFT_SHIFT) ? 0.78f : 1.56f;
```

`[kDOOM src/main.c:601]`: walk speed with Shift held, run speed otherwise.

`?:` groups right to left, so it chains without parentheses. Read a chain as a list of
"if this, then that; else":

```c
static int clampi(int v, int lo, int hi) {
  return v < lo ? lo : v > hi ? hi : v;
}
```

`[kDOOM src/render.c:293-295]` reads "if `v < lo`, `lo`; else if `v > hi`, `hi`;
else `v`". So `clampi(-4, 0, 15)` is 0, `clampi(9, 0, 15)` is 9 and
`clampi(40, 0, 15)` is 15.

Another chain finds the sector on the other side of a line:

```c
  return l->front == s ? l->back : l->back == s ? l->front : NULL;
```

`[kDOOM src/map.c:226]`.

Because only one of the last two operands is evaluated, `?:` also guards, like `&&`.
In the damage roll, `dice > 0 ? dice : 1` makes sure `%` never divides by zero:

```c
  return damage * (1 + rand() % (dice > 0 ? dice : 1));
```

`[kDOOM src/mobj.c:67]`.

## The comma operator

`a, b` evaluates `a`, throws its value away, then evaluates `b`; the result is `b`.
"The left operand of a comma operator is evaluated as a void expression; there is a
sequence point between its evaluation and that of the right operand. Then the right
operand is evaluated; the result has its type and value" `[C11 6.5.17]`.

kDOOM uses the comma operator to keep functions within eight lines and without braces.
Four patterns:

**Several assignments as one statement:**

```c
  vx = cam->x, vy = cam->y, vz = cam->z, va = cam->angle;
  fixed_cm = cam->fixed, vcos = cosf(va), vsin = sinf(va);
```

`[kDOOM src/render.c:2352-2353]`.

**Do something, then return a value:**

```c
  return fclose(f), buf;
```

`[kDOOM src/wad.c:71]`: close the file, then return the buffer. And
`return spec_load(), g_player.mo != NULL;` `[kDOOM src/game.c:89]`: set up the map's
specials, then report whether a player was spawned.

**Do something, then assign a value:**

```c
    buf = (free(buf), NULL);
```

`[kDOOM src/wad.c:70]`: free the buffer, then set `buf` to `NULL`. The parentheses are
required, because `=` binds tighter than `,`; without them this would parse as
`(buf = free(buf)), NULL`, which is an error since `free` returns nothing.

**Do something inside a condition:**

```c
  if (!load_iwad(argc, argv) || (load_pwads(argc, argv), !gfx_init()))
```

`[kDOOM src/main.c:355]`: if the IWAD loaded, load the PWADs and then use the result of
`gfx_init` as the test.

Not every comma is the comma operator. The commas between function arguments,
between declared variables and inside initializer lists are **separators**. The
standard's example: in `f(a, (t=3, t+2), c)` the function has three arguments, and
the second is 5 `[C11 6.5.17]`.

## Integer promotion and conversions

### Small types become int

Before arithmetic, C converts small integer types (`char`, `short`, `uint8_t`,
`int16_t`, `bool`, ...) to `int`: "If an int can represent all values of the original
type ..., the value is converted to an int ... These are called the integer
promotions" `[C11 6.3.1.1]`. So arithmetic is never done in 8 or 16 bits.

```c
uint8_t p = 200, q = 100;
int sum = p + q;              /* 300: computed as int */
uint8_t stored = (uint8_t)(p + q);   /* 44: 300 wrapped into 8 bits */
```

This is why `p[0] | (p[1] << 8)` in `wad_i16` works: `p[1]` is a `uint8_t`, promoted
to `int` before the shift, so `0xF1 << 8` is 61696 rather than being cut to 8 bits.

### Mixing types

When the two operands of an operator have different types, the **usual arithmetic
conversions** convert both to a common type `[C11 6.3.1.8]`. The two cases you need
now: if either operand is `float` (and neither is `double`), the other becomes
`float`; and two integer operands are both promoted, then converted to the larger
type. So `t->angle * (float)M_PI / 180.0f` (an `int` times a `float`) is computed in
`float`.

## Precedence and associativity

When an expression has several operators, **precedence** decides which go first, like
multiplication before addition in school maths. The C standard expresses it through
its grammar: the precedence of operators "is the same as the order of the major
subclauses of this subclause, highest precedence first" (footnote 85 of
`[C11 6.5]`). **Associativity** decides the order of equal-precedence operators:
`a - b - c` is `(a - b) - c` (left to right), while `a = b = c` is `a = (b = c)`
(right to left).

From highest to lowest:

| Level | Operators | Groups |
|-------|-----------|--------|
| 1 | `x()` `x[]` `x.y` `x->y` `x++` `x--` | left to right |
| 2 | `++x` `--x` `+x` `-x` `!` `~` `(type)` `*x` `&x` `sizeof` | right to left |
| 3 | `*` `/` `%` | left to right |
| 4 | `+` `-` | left to right |
| 5 | `<<` `>>` | left to right |
| 6 | `<` `<=` `>` `>=` | left to right |
| 7 | `==` `!=` | left to right |
| 8 | `&` | left to right |
| 9 | `^` | left to right |
| 10 | `\|` | left to right |
| 11 | `&&` | left to right |
| 12 | `\|\|` | left to right |
| 13 | `?:` | right to left |
| 14 | `=` `+=` `-=` `*=` `/=` `%=` `<<=` `>>=` `&=` `^=` `\|=` | right to left |
| 15 | `,` | left to right |

[Appendix 7](appendix-07-c-operator-precedence.md) has the full table.

### The trap: & below ==

The bitwise `&`, `^` and `|` are **below** `==` and `!=`. So

```c
flags & 16 == 0
```

means `flags & (16 == 0)`, that is `flags & 0`, which is always 0. GCC warns
"suggest parentheses around comparison in operand of '&'" (`-Wparentheses`, part of
`-Wall`). That is why kDOOM always wraps a flag test in parentheses before combining
it: `(t->flags & bit) && !(t->flags & 16)` `[kDOOM src/game.c:69]`.

### When in doubt, add parentheses

Parentheses cost nothing and make the meaning certain. kDOOM's style uses them where
the grouping is not obvious, and leaves them out of the common cases (`*` before `+`,
comparisons before `&&`).

## Try it

Compile each program in your practice folder with the kDOOM options:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic arith.c -o arith.exe
```

1. **Division and remainder.** `arith.c`:

   ```c
   #include <stdio.h>

   int main(void) {
     printf(" 7 / 2 = %d,  7 %% 2 = %d\n", 7 / 2, 7 % 2);
     printf("-7 / 2 = %d, -7 %% 2 = %d\n", -7 / 2, -7 % 2);
     printf(" 7 / -2 = %d, 7 %% -2 = %d\n", 7 / -2, 7 % -2);
     printf("1234 %% 10 = %d, 1234 / 10 = %d\n", 1234 % 10, 1234 / 10);
     printf("2 + 3 * 4 = %d, (2 + 3) * 4 = %d\n", 2 + 3 * 4, (2 + 3) * 4);
     return 0;
   }
   ```

   ```text
    7 / 2 = 3,  7 % 2 = 1
   -7 / 2 = -3, -7 % 2 = -1
    7 / -2 = -3, 7 % -2 = 1
   1234 % 10 = 4, 1234 / 10 = 123
   2 + 3 * 4 = 14, (2 + 3) * 4 = 20
   ```

2. **Short-circuit.** `logic.c` counts how often a function is called:

   ```c
   #include <stdbool.h>
   #include <stdio.h>

   static int calls = 0;

   static bool expensive(void) {
     ++calls;
     return true;
   }

   int main(void) {
     bool alive = false;
     if (alive && expensive())
       printf("not printed\n");
     printf("after &&: calls = %d\n", calls);
     if (!alive || expensive())
       printf("|| was true\n");
     printf("after ||: calls = %d\n", calls);
     printf("3 < 5 is %d, 3 == 5 is %d, !0 is %d, !7 is %d\n", 3 < 5, 3 == 5, !0, !7);
     return 0;
   }
   ```

   ```text
   after &&: calls = 0
   || was true
   after ||: calls = 0
   3 < 5 is 1, 3 == 5 is 0, !0 is 1, !7 is 0
   ```

   `expensive` was never called: `alive` false ended the `&&`, and `!alive` true
   ended the `||`.

3. **Flags and bits.** `bits.c` uses kDOOM's flag values. `%#x` prints hex with a
   `0x` in front.

   ```c
   #include <stdio.h>

   #define MF_SOLID 1
   #define MF_SHOOTABLE 2
   #define MF_COUNTKILL 16
   #define MF_FLOAT 32

   int main(void) {
     int flags = MF_SOLID | MF_SHOOTABLE | MF_COUNTKILL;
     printf("flags = %d\n", flags);
     printf("countkill? %d\n", (flags & MF_COUNTKILL) != 0);
     printf("float?     %d\n", (flags & MF_FLOAT) != 0);
     flags &= ~(MF_SHOOTABLE | MF_SOLID);
     printf("after clearing: %d\n", flags);
     printf("1 << 2 = %d, 200 >> 4 = %d\n", 1 << 2, 200 >> 4);
     printf("0x8003 & 0x8000 = %#x, 0x8003 & 0x7FFF = %d\n", 0x8003 & 0x8000, 0x8003 & 0x7FFF);
     printf("0 ^ 1 = %d, 1 ^ 1 = %d\n", 0 ^ 1, 1 ^ 1);
     return 0;
   }
   ```

   ```text
   flags = 19
   countkill? 1
   float?     0
   after clearing: 16
   1 << 2 = 4, 200 >> 4 = 12
   0x8003 & 0x8000 = 0x8000, 0x8003 & 0x7FFF = 3
   0 ^ 1 = 1, 1 ^ 1 = 0
   ```

4. **Increment, compound assignment, `?:`, comma, promotion.** `misc.c`:

   ```c
   #include <stdint.h>
   #include <stdio.h>

   static int clampi(int v, int lo, int hi) {
     return v < lo ? lo : v > hi ? hi : v;
   }

   int main(void) {
     int i = 5;
     int a = i++;
     int b = ++i;
     printf("a = %d, b = %d, i = %d\n", a, b, i);
     int n = 1234;
     n /= 10;
     n -= 3;
     printf("n = %d\n", n);
     printf("clampi(-4, 0, 15) = %d\n", clampi(-4, 0, 15));
     printf("clampi(9, 0, 15)  = %d\n", clampi(9, 0, 15));
     printf("clampi(40, 0, 15) = %d\n", clampi(40, 0, 15));
     int x, y;
     x = 1, y = 2;
     int z = (x += 10, x * y);
     printf("x = %d, y = %d, z = %d\n", x, y, z);
     uint8_t p = 200, q = 100;
     int sum = p + q;
     uint8_t stored = (uint8_t)(p + q);
     printf("p + q = %d, stored in uint8_t = %d\n", sum, stored);
     return 0;
   }
   ```

   ```text
   a = 5, b = 7, i = 7
   n = 120
   clampi(-4, 0, 15) = 0
   clampi(9, 0, 15)  = 9
   clampi(40, 0, 15) = 15
   x = 11, y = 2, z = 22
   p + q = 300, stored in uint8_t = 44
   ```

   `(x += 10, x * y)`: first `x` becomes 11, then the value of the whole
   parenthesized expression is 11 x 2 = 22.

5. **The precedence trap.** `prec.c`:

   ```c
   #include <stdio.h>

   int main(void) {
     int flags = 3;
     printf("flags & 16 == 0   -> %d\n", flags & 16 == 0);
     printf("(flags & 16) == 0 -> %d\n", (flags & 16) == 0);
     return 0;
   }
   ```

   GCC warns:

   ```text
   prec.c: In function 'main':
   prec.c:5:45: warning: suggest parentheses around comparison in operand of '&' [-Wparentheses]
       5 |   printf("flags & 16 == 0   -> %d\n", flags & 16 == 0);
         |                                             ^
   ```

   and the program prints:

   ```text
   flags & 16 == 0   -> 0
   (flags & 16) == 0 -> 1
   ```

   Bit 4 is **not** set in 3, so the correct answer is 1. Only the parenthesized
   version gets it.

## Checkpoint

You can now:

- predict `/` and `%` for positive and negative integers, and explain why kDOOM keeps
  `%`'s left operand non-negative;
- use comparison results as the numbers 0 and 1;
- explain short-circuit evaluation and use `&&`, `||` and `?:` to guard against
  invalid values;
- set, test, clear and flip flags with `|`, `&`, `& ~` and `^`, and use shifts;
- read compound assignments, `++`/`--` (prefix and postfix), chained `?:` and the
  comma operator in kDOOM's code;
- explain integer promotion and why `wad_i32` casts to `uint32_t` before shifting;
- avoid the `&` versus `==` precedence trap.

## Exercises

1. What are `-13 / 4` and `-13 % 4`? Check with `(a/b)*b + a%b`.
2. Doom light level 255: what is `255 >> 4`? And 7?
3. `int keys = 0;` Write the statements that give key 0 and key 2 (flags `1 << 0` and
   `1 << 2`). What is `keys` then? Then write the test for key 1.
4. What is the value of `clampi(15, 0, 15)`? Of `clampi(-1, -1, 31)`?
5. In `if (mo->tics < 0 || --mo->tics > 0) return;`, what happens to `mo->tics` when
   it is 3? When it is -1? When it is 1?
6. What does `return fclose(f), buf;` return, and is `fclose` called?
7. Rewrite `x = x * 2;` with a compound assignment, and `x = x + 1;` in two other
   ways.
8. Why does `wad_i16` not need to cast `p[1]` to a wider type before `<< 8`, while
   `wad_i32` casts every byte to `uint32_t`?

## Answers

1. `-13 / 4` is -3 (truncated toward zero) and `-13 % 4` is -1. Check: -3 x 4 + (-1)
   = -13.
2. `255 >> 4` is 15 (255 / 16 = 15.9, rounded down). `7 >> 4` is 0.
3. `keys |= 1 << 0;` and `keys |= 1 << 2;` give 1 + 4 = 5. Test key 1 with
   `if (keys & (1 << 1))`, which is `5 & 2` = 0: not owned.
4. 15 (it is not above `hi`) and -1 (it is not below `lo`).
5. With 3: `3 < 0` is false, so `--mo->tics` runs: `tics` becomes 2, `2 > 0` is true,
   return. With -1: `-1 < 0` is true, the right side is skipped, `tics` stays -1,
   return. With 1: `tics` becomes 0, `0 > 0` is false, so the function does not
   return and goes on to change the frame.
6. It returns `buf`. `fclose(f)` is evaluated first, as the left operand of the comma
   operator, so the file is closed `[C11 6.5.17]`.
7. `x *= 2;`. `x += 1;`, `++x;` (or `x++;`).
8. Integer promotion turns `p[1]` into an `int`, and the largest result, 0xFF00, fits
   in an `int`. In `wad_i32`, `p[3] << 24` with `p[3]` of 0x80 or more would not fit
   in a signed `int`, which is undefined `[C11 6.5.7]`; shifting a `uint32_t` is
   always defined.

> **Next:** [Preamble 7 - Control Flow](preamble-07-control-flow.md)
