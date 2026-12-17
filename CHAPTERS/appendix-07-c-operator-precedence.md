# Appendix 7 - C Operator Precedence

> **Part of:** the appendices, after [Appendix 6 - Thing Types](appendix-06-thing-types.md)
>
> **Purpose:** the full table of C operators, from the operator that binds tightest to the one that binds loosest, derived from the C11 grammar, with a real kDOOM line for every operator kDOOM uses.

## What precedence and associativity mean

An **operator** is a symbol that computes a value from one, two or three **operands**,
for example `+` in `a + b`. An **expression** is a piece of code that has a value.

When an expression contains several operators, C must decide which operands belong to
which operator. Two rules decide it:

- **Precedence** says which operator "grabs" its operands first. `*` has higher
  precedence than `+`, so `2 + 3 * 4` is `2 + (3 * 4)`, which is `14`, not `20`.
- **Associativity** says how operators of the *same* precedence group. `-` groups left
  to right, so `10 - 4 - 3` is `(10 - 4) - 3`, which is `3`, not `9`. `=` groups right
  to left, so `a = b = 0` is `a = (b = 0)`.

Precedence and associativity only decide **grouping**. They do not decide the **order
of evaluation** (which operand the machine computes first). C11 says so directly: "The
grouping of operators and operands is indicated by the syntax. Except as specified
later, side effects and value computations of subexpressions are unsequenced"
`[C11 6.5]` (paragraph 3). Only `&&`, `||`, `?:` and `,` promise an order; see
"Operators that fix the order" below.

## Where the table comes from

The C11 standard has no precedence table. Precedence comes from the **grammar**: the
rules that say what an expression may look like. Footnote 85 of `[C11 6.5]` explains:

```
85) The syntax specifies the precedence of operators in the evaluation of an expression, which is the same
 as the order of the major subclauses of this subclause, highest precedence first. Thus, for example, the
 expressions allowed as the operands of the binary + operator (6.5.6) are those expressions defined in
 6.5.1 through 6.5.6. The exceptions are cast expressions (6.5.4) as operands of unary operators
 (6.5.3), and an operand contained between any of the following pairs of operators: grouping
 parentheses () (6.5.1), subscripting brackets [] (6.5.2.1), function-call parentheses () (6.5.2.2), and
 the conditional operator ? : (6.5.15).
  Within each major subclause, the operators have the same precedence. Left- or right-associativity is
  indicated in each subclause by the syntax for the expressions discussed therein.
```

So the order of the subsections 6.5.1 to 6.5.17 **is** the precedence order. The
associativity is read from each grammar rule:

- A rule like `additive-expression: additive-expression + multiplicative-expression`
  `[C11 6.5.6]` has the same kind of expression on the **left** of the operator. So
  `a - b - c` can only be read as `(a - b) - c`: **left to right**.
- A rule like `assignment-expression: unary-expression assignment-operator
  assignment-expression` `[C11 6.5.16]` has the same kind on the **right**. So
  `a = b = c` can only be read as `a = (b = c)`: **right to left**.

The C11 grammar for expressions, as summarized in Annex A.2.1 of N1570 (copied from the
standard; the number in brackets is the section):

```
(6.5.3) unary-expression:
               postfix-expression
               ++ unary-expression
               -- unary-expression
               unary-operator cast-expression
               sizeof unary-expression
               sizeof ( type-name )
               _Alignof ( type-name )

(6.5.3) unary-operator: one of
               & * + - ~ !

(6.5.4) cast-expression:
               unary-expression
               ( type-name ) cast-expression

(6.5.5) multiplicative-expression:
               cast-expression
               multiplicative-expression * cast-expression
               multiplicative-expression / cast-expression
               multiplicative-expression % cast-expression

(6.5.6) additive-expression:
               multiplicative-expression
               additive-expression + multiplicative-expression
               additive-expression - multiplicative-expression

(6.5.7) shift-expression:
               additive-expression
               shift-expression << additive-expression
               shift-expression >> additive-expression

(6.5.8) relational-expression:
               shift-expression
               relational-expression < shift-expression
               relational-expression > shift-expression
               relational-expression <= shift-expression
               relational-expression >= shift-expression

(6.5.9) equality-expression:
               relational-expression
               equality-expression == relational-expression
               equality-expression != relational-expression

(6.5.10) AND-expression:
               equality-expression
               AND-expression & equality-expression

(6.5.11) exclusive-OR-expression:
               AND-expression
               exclusive-OR-expression ^ AND-expression

(6.5.12) inclusive-OR-expression:
               exclusive-OR-expression
               inclusive-OR-expression | exclusive-OR-expression

(6.5.13) logical-AND-expression:
               inclusive-OR-expression
               logical-AND-expression && inclusive-OR-expression

(6.5.14) logical-OR-expression:
               logical-AND-expression
               logical-OR-expression || logical-AND-expression

(6.5.15) conditional-expression:
               logical-OR-expression
               logical-OR-expression ? expression : conditional-expression

(6.5.16) assignment-expression:
               conditional-expression
               unary-expression assignment-operator assignment-expression

(6.5.16) assignment-operator: one of
               = *= /= %= += -= <<= >>= &= ^= |=

(6.5.17) expression:
               assignment-expression
               expression , assignment-expression
```

The postfix rules `[C11 6.5.2]` follow the same pattern: `postfix-expression [
expression ]`, `postfix-expression ( argument-expression-list opt )`,
`postfix-expression . identifier`, `postfix-expression -> identifier`,
`postfix-expression ++`, `postfix-expression --` and the compound literal
`( type-name ) { initializer-list }`. The postfix expression is on the left, so postfix
operators group left to right: `a.b[2].c` is `((a.b)[2]).c`.

## The table

Level 1 binds tightest. Operators on the same level have the same precedence.
"L->R" means left to right, "R->L" means right to left.

| Level | Operators | Name | Assoc. | C11 |
|-------|-----------|------|--------|-----|
| 1 | `( )` `x` `"s"` | grouping, identifiers, constants, string literals | - | `[C11 6.5.1]` |
| 1 | `_Generic( )` | generic selection | - | `[C11 6.5.1.1]` |
| 2 | `a[i]` | array subscript | L->R | `[C11 6.5.2.1]` |
| 2 | `f(args)` | function call | L->R | `[C11 6.5.2.2]` |
| 2 | `s.m` `p->m` | structure and union member | L->R | `[C11 6.5.2.3]` |
| 2 | `x++` `x--` | postfix increment and decrement | L->R | `[C11 6.5.2.4]` |
| 2 | `(type){ list }` | compound literal | L->R | `[C11 6.5.2.5]` |
| 3 | `++x` `--x` | prefix increment and decrement | R->L | `[C11 6.5.3.1]` |
| 3 | `&x` `*p` | address and indirection | R->L | `[C11 6.5.3.2]` |
| 3 | `+x` `-x` `~x` `!x` | unary plus, minus, bitwise NOT, logical NOT | R->L | `[C11 6.5.3.3]` |
| 3 | `sizeof` `_Alignof` | size and alignment | R->L | `[C11 6.5.3.4]` |
| 4 | `(type)x` | cast | R->L | `[C11 6.5.4]` |
| 5 | `*` `/` `%` | multiply, divide, remainder | L->R | `[C11 6.5.5]` |
| 6 | `+` `-` | add, subtract | L->R | `[C11 6.5.6]` |
| 7 | `<<` `>>` | shift left, shift right | L->R | `[C11 6.5.7]` |
| 8 | `<` `>` `<=` `>=` | relational | L->R | `[C11 6.5.8]` |
| 9 | `==` `!=` | equality | L->R | `[C11 6.5.9]` |
| 10 | `&` | bitwise AND | L->R | `[C11 6.5.10]` |
| 11 | `^` | bitwise exclusive OR | L->R | `[C11 6.5.11]` |
| 12 | `\|` | bitwise inclusive OR | L->R | `[C11 6.5.12]` |
| 13 | `&&` | logical AND | L->R | `[C11 6.5.13]` |
| 14 | `\|\|` | logical OR | L->R | `[C11 6.5.14]` |
| 15 | `? :` | conditional | R->L | `[C11 6.5.15]` |
| 16 | `=` `*=` `/=` `%=` `+=` `-=` `<<=` `>>=` `&=` `^=` `\|=` | assignment | R->L | `[C11 6.5.16]` |
| 17 | `,` | comma | L->R | `[C11 6.5.17]` |

Two notes on the table:

- The cast (level 4) sits **below** the unary operators in the grammar, but the
  grammar rule `unary-operator cast-expression` lets a cast be the operand of a unary
  operator. Footnote 85 names this as an exception. In practice: `-(int)x` and
  `(int)-x` both work, and a cast binds tighter than `*`: `(float)a * b` is
  `((float)a) * b`.
- In `a ? b : c` the middle operand `b` is a full `expression` (it may even contain a
  comma), while the right operand `c` is a `conditional-expression`. So
  `x ? 1 : y = 2` is an error: the left operand of `=` must be a
  `unary-expression` `[C11 6.5.16]`, and `x ? 1 : y` is not one. It is not an lvalue
  either (footnote 110 of `[C11 6.5.15]`: "A conditional expression does not yield an
  lvalue").

## Every operator kDOOM uses, with a real line

Each example is copied from the kDOOM source. The citation names the file and line.

### Level 2: postfix operators

Array subscript, `a[i]` `[C11 6.5.2.1]`:

```c
    out[i] = (char)toupper((unsigned char)in[i]);
```

`[kDOOM src/wad.c:105]`. `in[i]` is the `i`-th character of the name.

Function call, `f(args)` `[C11 6.5.2.2]`:

```c
  wad_name(key, name);
```

`[kDOOM src/wad.c:130]`.

Member of a structure, `s.m` `[C11 6.5.2.3]`:

```c
    if (memcmp(lumps[i].name, key, 9) == 0)
```

`[kDOOM src/wad.c:132]`. `lumps[i]` is a `lump_t`, and `.name` picks its `name` field.
Because subscript and `.` are on the same level and group left to right, this is
`(lumps[i]).name`.

Member through a pointer, `p->m` `[C11 6.5.2.3]`:

```c
  l->data = buf + wad_i32(e);
```

`[kDOOM src/wad.c:82]`. `l` is a `lump_t *`; `l->data` is the same as `(*l).data`.

Postfix increment, `x++` `[C11 6.5.2.4]`:

```c
    set_lump(&lumps[num_lumps++], buf, buf + dir + i * 16);
```

`[kDOOM src/wad.c:98]`. The value of `num_lumps++` is the **old** value of
`num_lumps`; the variable is increased by one as a side effect. If `num_lumps` was
`0`, this line fills `lumps[0]` and leaves `num_lumps` equal to `1`.

Compound literal, `(type){ list }` `[C11 6.5.2.5]`:

```c
  tex_src[num_textures++] = (texsrc_t){def, pnames};
```

`[kDOOM src/gfx.c:221]`. `(texsrc_t){def, pnames}` creates an unnamed `texsrc_t`
whose two fields are `def` and `pnames`, and the assignment copies it into the array.

kDOOM does not use postfix `--`.

### Level 3: unary operators

Prefix increment, `++x` `[C11 6.5.3.1]`:

```c
  ++num_files;
```

`[kDOOM src/wad.c:99]`. The value of `++x` is the **new** value.

Prefix decrement, `--x` `[C11 6.5.3.1]`:

```c
  for (int i = num_lumps - 1; i >= 0; --i)
```

`[kDOOM src/wad.c:131]`. This walks the lumps from the last one to the first.

Address-of, `&x` `[C11 6.5.3.2]`:

```c
  uint8_t *buf = read_file(path, &size);
```

`[kDOOM src/wad.c:119]`. `&size` is the address of the local variable `size`, so
`read_file` can store the file size into it.

Indirection, `*p` `[C11 6.5.3.2]`:

```c
  *size = file_size(f);
```

`[kDOOM src/wad.c:67]`. Inside `read_file`, `size` is a `long *`; `*size` is the
`long` it points to (the caller's variable).

Unary minus, `-x` `[C11 6.5.3.3]`:

```c
  return -1;
```

`[kDOOM src/wad.c:134]`. Strictly, `-1` is the unary `-` applied to the constant `1`;
the grammar of an integer constant has no sign `[C11 6.4.4.1]`.

Bitwise NOT, `~x` `[C11 6.5.3.3]`:

```c
  t->flags &= ~(MF_SHOOTABLE | MF_SOLID | MF_FLOAT);
```

`[kDOOM src/mobj.c:234]`. `~` flips every bit, so the mask has a `0` exactly where
the three flags are, and `&=` clears those three flags while keeping all others.

Logical NOT, `!x` `[C11 6.5.3.3]`:

```c
  if (!f)
```

`[kDOOM src/wad.c:65]`. `!f` is `1` when `f` is a null pointer (the file did not open)
and `0` otherwise.

`sizeof` on an expression and on a type `[C11 6.5.3.4]`:

```c
  memset(tex, 0, sizeof(*tex));
```

`[kDOOM src/gfx.c:179]`.

```c
  patches = calloc((size_t)wad_count(), sizeof(pic_t *));
```

`[kDOOM src/gfx.c:488]`. `sizeof(*tex)` is the size of the object `tex` points to;
the operand is not evaluated, so `tex` is never read. `sizeof(pic_t *)` is the size
of a pointer.

kDOOM does not use unary `+` or `_Alignof`.

### Level 4: cast

Cast, `(type)x` `[C11 6.5.4]`:

```c
    out[i] = (char)toupper((unsigned char)in[i]);
```

`[kDOOM src/wad.c:105]`. Two casts: `in[i]` is converted to `unsigned char` before
`toupper` sees it, and the `int` result is converted to `char`. Because postfix binds
tighter than a cast, `(unsigned char)in[i]` casts the element `in[i]`, not the array.

### Level 5: multiplicative

`*` `[C11 6.5.5]`:

```c
    set_lump(&lumps[num_lumps++], buf, buf + dir + i * 16);
```

`[kDOOM src/wad.c:98]`. `buf + dir + i * 16` is `(buf + dir) + (i * 16)`: each
directory entry is 16 bytes.

`/` `[C11 6.5.5]`:

```c
  for (size_t i = 0; i < sizeof(default_iwads) / sizeof(*default_iwads); ++i)
```

`[kDOOM src/main.c:143]`. Total size of the array divided by the size of one element
is the number of elements.

`%` `[C11 6.5.5]`:

```c
  int nm = secret ? 9 : m == 9 ? after_secret[e > 4 ? 0 : e] : m % 8 + 1;
```

`[kDOOM src/game.c:101]`. `m % 8 + 1` is `(m % 8) + 1`: after map 8 comes map 1.

### Level 6: additive

`+` and `-` `[C11 6.5.6]`:

```c
  l->size = wad_i32(e + 4);
```

`[kDOOM src/wad.c:83]`.

```c
  for (int i = num_lumps - 1; i >= 0; --i)
```

`[kDOOM src/wad.c:131]`. `e + 4` is pointer arithmetic: the address 4 bytes after
`e`.

### Level 7: shift

`<<` `[C11 6.5.7]`:

```c
int wad_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }
```

`[kDOOM src/wad.c:110]`. Worked example with the bytes `f0 04` (the lump count at
offset 4 of `doom1.wad`, see Appendix 9): `p[1] << 8` is `0x04 << 8 = 0x0400`, and
`0xf0 | 0x0400 = 0x04f0 = 1264`. The inner parentheses are not needed (`<<` binds
tighter than `|`) but make the intent plain.

`>>` `[C11 6.5.7]`:

```c
  return powered(p->invis) ? RENDER_FUZZ : p->mo->sector->light >> 4;
```

`[kDOOM src/hud.c:181]`. `light >> 4` divides a light level 0-255 by 16. The whole
right operand of `:` is `(p->mo->sector->light) >> 4`, because `->` (level 2) binds
tighter than `>>` (level 7), which binds tighter than `?:` (level 15).

### Level 8: relational

`<`, `>`, `<=`, `>=` `[C11 6.5.8]`:

```c
  if (!buf || size < 12 || memcmp(buf + 1, "WAD", 3) != 0)
```

`[kDOOM src/wad.c:120]`.

```c
  if (wad_i32(buf + 4) < 0 || wad_i32(buf + 8) + wad_i32(buf + 4) * 16L > size)
```

`[kDOOM src/wad.c:122]`. The second test is
`((wad_i32(buf + 8)) + (wad_i32(buf + 4) * 16L)) > size`. With `doom1.wad`:
`4175796 + 1264 * 16 = 4196020`, and the file size is `4196020`, so `>` gives `0`
(false) and the header is accepted.

```c
  for (int i = marker + 1; i < num_lumps && i <= marker + 11; ++i)
```

`[kDOOM src/wad.c:147]`.

```c
  for (int i = num_lumps - 1; i >= 0; --i)
```

`[kDOOM src/wad.c:131]`.

### Level 9: equality

`==` and `!=` `[C11 6.5.9]`:

```c
    if (lumps[i].file == file && memcmp(lumps[i].name, key, 9) == 0)
```

`[kDOOM src/wad.c:141]`. `==` binds tighter than `&&`, so this is
`(lumps[i].file == file) && (memcmp(...) == 0)`.

```c
  if (!buf || size < 12 || memcmp(buf + 1, "WAD", 3) != 0)
```

`[kDOOM src/wad.c:120]`.

### Levels 10 to 12: bitwise AND, XOR, OR

`&` `[C11 6.5.10]`:

```c
    if (keys & (1 << i))
```

`[kDOOM src/hud.c:105]`.

`^` `[C11 6.5.11]`:

```c
  int other = s->line->side[s->side ^ 1];
```

`[kDOOM src/render.c:1959]`. `x ^ 1` turns `0` into `1` and `1` into `0`: the other
side of the line.

`|` `[C11 6.5.12]`:

```c
int wad_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }
```

`[kDOOM src/wad.c:110]`.

**The classic trap.** The bitwise operators bind *looser* than `==` and `!=`. So
`flags & ML_SECRET == 0` would mean `flags & (ML_SECRET == 0)`, which is `flags & 0`,
which is always `0`. kDOOM always puts a bit test in parentheses:

```c
  if ((l->flags & ML_DONTDRAW) || (!l->mapped && !g_player.allmap))
```

`[kDOOM src/automap.c:112]`.

### Levels 13 and 14: logical AND and OR

`&&` `[C11 6.5.13]` and `||` `[C11 6.5.14]`:

```c
  if (x >= 0 && y >= 0 && x < g_fb_w && y < g_view_h)
```

`[kDOOM src/automap.c:63]`. Left to right: `((x >= 0 && y >= 0) && x < g_fb_w) &&
y < g_view_h`.

```c
  return !l->back || (l->flags & ML_SECRET) ? RED : step_color(l);
```

`[kDOOM src/automap.c:116]`. `||` binds tighter than `?:`, so this is
`(!l->back || (l->flags & ML_SECRET)) ? RED : step_color(l)`. Also `!l->back` is
`!(l->back)`, because postfix `->` binds tighter than unary `!`.

### Level 15: conditional

`? :` `[C11 6.5.15]`:

```c
  int bit = g_skill <= 2 ? 1 : g_skill == 3 ? 2 : 4;
```

`[kDOOM src/game.c:82]`. Right to left grouping makes a chain:
`(g_skill <= 2) ? 1 : ((g_skill == 3) ? 2 : 4)`. With `g_skill = 1`: `1`. With
`g_skill = 3`: the first test is false, the second is true, `2`. With `g_skill = 5`:
`4`.

### Level 16: assignment

Every assignment operator kDOOM uses `[C11 6.5.16]`:

| Operator | kDOOM line | Where |
|----------|------------|-------|
| `=` | `l->file = num_files;` | `[kDOOM src/wad.c:85]` |
| `*=` | `map_scale *= powf(2.0f, d * GetFrameTime());` | `[kDOOM src/main.c:692]` |
| `/=` | `} while ((n /= 10) > 0);` | `[kDOOM src/hud.c:75]` |
| `+=` | `for (; post[0] != 0xFF; post += post[1] + 4)` | `[kDOOM src/gfx.c:142]` |
| `-=` | `for (acc += fminf(dt, 0.25f); acc >= 1.0f / TICRATE; acc -= 1.0f / TICRATE) {` | `[kDOOM src/main.c:617]` |
| `&=` | `t->flags &= ~(MF_SHOOTABLE \| MF_SOLID \| MF_FLOAT);` | `[kDOOM src/mobj.c:234]` |
| `^=` | `show_map ^= IsKeyPressed(KEY_TAB);` | `[kDOOM src/main.c:568]` |
| `\|=` | `latch_use \|= IsKeyPressed(KEY_E);` | `[kDOOM src/main.c:582]` |

`a op= b` means `a = a op (b)`, except that `a` is evaluated only once
`[C11 6.5.16.2]`. Note the parentheses: `post += post[1] + 4` adds `post[1] + 4`.
And `(n /= 10) > 0` needs its parentheses, because without them `n /= 10 > 0` would
be `n /= (10 > 0)`, which divides by `1`.

kDOOM does not use `%=`, `<<=` or `>>=`.

### Level 17: comma

The comma operator `[C11 6.5.17]`:

```c
  return fclose(f), buf;
```

`[kDOOM src/wad.c:71]`. The left operand is evaluated first and its value is thrown
away; then the right operand is evaluated, and its value is the result. This closes
the file and then returns `buf`.

```c
    buf = (free(buf), NULL);
```

`[kDOOM src/wad.c:70]`. The parentheses are required: the comma has the lowest
precedence of all, so `buf = free(buf), NULL` would be `(buf = free(buf)), NULL`,
an attempt to assign the result of a `void` function, which is an error.

```c
  wad_name(g_mapname, name), g_tic = 0, exiting = false, g_player.mo = NULL;
```

`[kDOOM src/game.c:85]`. Four expressions in one statement, run left to right.

Not every comma is the comma operator. The commas between function arguments
(`wad_name(key, name)`) and between declarators (`float cx = SCREEN_W / 2.0f, cy =
VIEW_H / 2.0f;` `[kDOOM src/automap.c:129]`) are separators. `[C11 6.5.17]`
paragraph 3 says so: the comma operator "cannot appear in contexts where a comma is
used to separate items in a list (such as arguments to functions or lists of
initializers)".

## Operators that fix the order

Grouping is not order. In `f() + g()` C does not say whether `f` or `g` runs first.
Four operators do fix an order:

| Operator | Rule | C11 |
|----------|------|-----|
| `a && b` | `a` first; if `a` is `0`, `b` is not evaluated at all | `[C11 6.5.13]` |
| `a \|\| b` | `a` first; if `a` is not `0`, `b` is not evaluated at all | `[C11 6.5.14]` |
| `a ? b : c` | `a` first, then only one of `b` or `c` | `[C11 6.5.15]` |
| `a , b` | `a` first, then `b` | `[C11 6.5.17]` |

kDOOM relies on the first rule in `[kDOOM src/wad.c:120]`:
`!buf || size < 12 || memcmp(buf + 1, "WAD", 3) != 0`. If `buf` is null, `!buf` is
`1`, and `memcmp` is never called with a null pointer.

The standard's words for `&&` `[C11 6.5.13]` (paragraph 4): "Unlike the bitwise binary
& operator, the && operator guarantees left-to-right evaluation; if the second operand
is evaluated, there is a sequence point between the evaluations of the first and
second operands. If the first operand compares equal to 0, the second operand is not
evaluated."

## How to read a long expression

1. Find the operator with the **lowest** precedence that is not inside parentheses.
   It is the last one applied; it splits the expression in two.
2. Repeat on each half.

Worked example, `[kDOOM src/game.c:101]`:

```c
  int nm = secret ? 9 : m == 9 ? after_secret[e > 4 ? 0 : e] : m % 8 + 1;
```

- The `=` here is part of a declaration (an initializer), so the value is everything
  after it.
- Lowest operator outside brackets: the first `?:`. Split:
  `secret ? 9 : (m == 9 ? after_secret[...] : m % 8 + 1)`.
- In the false branch, the lowest is the second `?:`: `(m == 9) ? after_secret[...] :
  (m % 8 + 1)`.
- Inside `[ ]` is a separate expression: `(e > 4) ? 0 : e`.
- `m % 8 + 1` is `(m % 8) + 1`.

With `secret = false`, `m = 3`: `m == 9` is false, so `nm = 3 % 8 + 1 = 4`.

When in doubt, add parentheses. They never change the meaning of a correct
expression, and they make the grouping visible to the next reader.

> **Next:** [Appendix 8 - The Code Style](appendix-08-code-style.md)
