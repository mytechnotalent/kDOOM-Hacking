# Preamble 4 - Your First C Program

> **Before you start:** [Preamble 3 - The Terminal](preamble-03-the-terminal.md)
>
> **Goal:** write, compile and run a C program; know what `#include`, `main`,
> `printf` and `return 0` mean; read compiler errors and warnings; and understand
> every option kDOOM's Makefile passes to GCC.

## Why this matters

kDOOM is about 7300 lines of C. Every one of them is built from the few pieces in this
preamble: a header included at the top, functions made of statements, a `main`
function where the program starts, and calls to library functions such as `printf`.
Once you can write, compile and fix a ten-line program, the only difference with
kDOOM is size.

You will also learn to read what the compiler tells you. Beginners often see a
compiler error as a failure. It is the opposite: the compiler is a free, instant
reviewer that points at the exact line and column of a mistake. kDOOM turns on every
common warning, and compiles with none.

## C in one paragraph

**C** is a programming language created in the early 1970s at Bell Labs. It is small,
fast and close to the hardware: a C variable is a few bytes of memory, and C
operations map almost one-to-one onto CPU instructions. It has been standardized by
ISO several times; this book uses the 2011 version, **C11**, and cites its final
public draft, called **N1570**, as `[C11 section]`. id Software wrote the original
Doom in C, and raylib is written in C, which is why kDOOM is too.

## Hello, kDOOM

Here is the smallest useful C program. It prints one line.

```c
#include <stdio.h>

int main(void) {
  printf("Hello, kDOOM!\n");
  return 0;
}
```

Six lines. Here is what each part means.

### `#include <stdio.h>`

A line that starts with `#` is a **preprocessing directive**. The preprocessor runs
before the compiler proper (it is translation phase 4 of 8, `[C11 5.1.1.2]`).
`#include <stdio.h>` is replaced by "the entire contents of the header"
`[C11 6.10.2]`: the text of the file `stdio.h`, which comes with the compiler.

`stdio.h` ("standard input/output") **declares** the input and output functions of
the C standard library, including `printf`. A **declaration** tells the compiler that
a function exists, what it is called, what it takes and what it gives back. Without
it, the compiler does not know what `printf` is (see "Errors" below).

The angle brackets `< >` mean "a standard or system header: look in the compiler's
own folders". Quotes, as in kDOOM's `#include "wad.h"` `[kDOOM src/wad.c:30]`, mean
"look next to this source file first", which is how kDOOM includes its own headers.
kDOOM's `main.c` includes both kinds:

```c
#include "wad.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
```

`[kDOOM src/main.c:36-41]`. (`raylib.h` is found through the `-I` folder the Makefile
adds, Preamble 0.)

### `int main(void) {`

This begins the definition of a **function** named `main`. A function is a named block
of code that can be run ("called"). Every C program has exactly one `main`, and it is
where the program starts. The standard says "The function called at program startup
is named main" and that it shall be defined either with no parameters,
`int main(void)`, or with two, `int main(int argc, char *argv[])` `[C11 5.1.2.2.1]`.

- `int` is the **return type**: `main` gives back an integer to whoever started the
  program.
- `main` is the name.
- `(void)` means "takes no parameters". kDOOM's `main` uses the other form,
  `int main(int argc, char **argv)` `[kDOOM src/main.c:725]`, because it reads its
  command-line arguments (Preamble 3).
- `{` opens the function's **body**, a **compound statement** (a block): the
  statements between `{` and the matching `}` `[C11 6.8.2]`.

### `printf("Hello, kDOOM!\n");`

This is a **statement**: one instruction, ended by a semicolon `;`. It **calls** the
function `printf` with one **argument**, the text in double quotes.

- Text in double quotes is a **string literal** `[C11 6.4.5]`.
- `\n` inside it is an **escape sequence** meaning "new line" `[C11 6.4.4.4]`. Without
  it the terminal's prompt would appear right after the text on the same line.
- `printf` ("print formatted") writes text to the **standard output**, normally the
  terminal. "The printf function is equivalent to fprintf with the argument stdout
  interposed before the arguments to printf" `[C11 7.21.6.3]`, and `fprintf` is
  described in `[C11 7.21.6.1]`.

The first argument of `printf` is a **format string**. Most characters in it are
printed as they are, but a `%` starts a **conversion specification**, a placeholder
that is replaced by the next argument `[C11 7.21.6.1]`:

| Specification | Prints | Example call | Output |
|---------------|--------|--------------|--------|
| `%d` | an `int` in decimal | `printf("%d", 100)` | `100` |
| `%02d` | an `int`, at least 2 digits, padded with 0 | `printf("MAP%02d", 7)` | `MAP07` |
| `%f` | a floating-point number, 6 decimals | `printf("%f", 1.56)` | `1.560000` |
| `%.2f` | the same, 2 decimals | `printf("%.2f", 1.56)` | `1.56` |
| `%s` | a string | `printf("%s", "PLAYPAL")` | `PLAYPAL` |
| `%c` | one character | `printf("%c", 'W')` | `W` |
| `%X` | an unsigned number in hex | `printf("%X", 255)` | `FF` |
| `%%` | a `%` sign | `printf("100%%")` | `100%` |

kDOOM uses exactly these. Its error printer is:

```c
static bool fail(const char *msg) {
  fprintf(stderr, "kdoom: %s\n", msg);
  return false;
}
```

`[kDOOM src/main.c:127-130]`, which writes to `stderr`, the standard **error**
stream, instead of standard output. And it builds map names with
`snprintf(out, 9, "MAP%02d", atoi(a) % 100)` `[kDOOM src/main.c:178]`, a relative of
`printf` that writes into memory instead of the terminal.

### `return 0;`

`return` ends the function and hands a value back. For `main`, the value becomes the
program's exit code: a return from the first call to `main` "is equivalent to calling
the exit function with the value returned by the main function as its argument"
`[C11 5.1.2.2.3]`, and 0 means success (Preamble 3).

The same paragraph adds that "reaching the } that terminates the main function returns
a value of 0", so `return 0;` at the end of `main` is optional. kDOOM writes it
anyway, `[kDOOM src/main.c:734]`, and so does this book: it says what is meant.

### `}`

Closes the body of `main`.

### Layout

C does not care about spaces, tabs or line breaks between words, except inside string
literals. This would compile the same:

```c
#include <stdio.h>
int main(void){printf("Hello, kDOOM!\n");return 0;}
```

(The `#include` must still be on its own line: a preprocessing directive ends at the
end of its line.) People indent for people. kDOOM uses two spaces per level and puts
the `{` at the end of the line that opens the block, as above.

### Comments

Text the compiler ignores, for the reader. `/*` starts a comment that runs to `*/`,
and `//` starts one that runs to the end of the line `[C11 6.4.9]`. kDOOM uses both:
`/** ... */` blocks above functions, and `//` lines above file-scope variables, for
example:

```c
// Every lump from every loaded WAD, in load order.
static lump_t *lumps = NULL;
```

`[kDOOM src/wad.c:36-37]`. [Preamble 23](preamble-23-the-code-style.md) covers the
rules.

## Compiling and running

Save the program as `hello.c` in your practice folder, then:

```sh
gcc hello.c -o hello.exe
.\hello.exe
```

```text
Hello, kDOOM!
```

- `gcc` runs the compiler.
- `hello.c` is the input source file.
- `-o hello.exe` names the **output** file. Without `-o`, GCC on Windows names it
  `a.exe`.

GCC did three jobs from Preamble 1 in that one command: preprocessing (pasting in
`stdio.h`), compiling, and linking with the C library so that `printf` has code
behind it. You can stop after the first job with `-E` and see how much text the one
`#include` line pulled in:

```sh
(gcc -E hello.c | Measure-Object -Line).Lines
```

```text
1243
```

That is the number of non-blank lines GCC actually compiled for your 6-line program
(the exact number depends on the GCC version). Almost all of it is declarations from
`stdio.h` and the headers it includes.

## Errors

An **error** means the code breaks a rule of the language. The compiler reports it
and makes no program.

### A missing semicolon

Save this as `broken.c` (the `;` after the `printf` call is missing):

```c
#include <stdio.h>

int main(void) {
  printf("Hello, kDOOM!\n")
  return 0;
}
```

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic broken.c -o broken.exe
```

```text
broken.c: In function 'main':
broken.c:4:28: error: expected ';' before 'return'
    4 |   printf("Hello, kDOOM!\n")
      |                            ^
      |                            ;
    5 |   return 0;
      |   ~~~~~~
```

How to read it:

- `broken.c:4:28` is **file:line:column**: line 4, character 28.
- `error:` is the kind of message.
- `expected ';' before 'return'` is the problem. GCC even shows where to put the `;`.
- The lines under it quote your source with a `^` under the spot.

GCC exits with code 1 and `broken.exe` is not created. Always fix the **first**
error first: one mistake can confuse the compiler into reporting several more after
it.

### A missing header

Save as `nohdr.c`, the hello program without its `#include`:

```c
int main(void) {
  printf("Hello, kDOOM!\n");
  return 0;
}
```

```text
nohdr.c: In function 'main':
nohdr.c:2:3: error: implicit declaration of function 'printf' [-Wimplicit-function-declaration]
    2 |   printf("Hello, kDOOM!\n");
      |   ^~~~~~
nohdr.c:1:1: note: include '<stdio.h>' or provide a declaration of 'printf'
  +++ |+#include <stdio.h>
    1 | int main(void) {
nohdr.c:2:3: warning: incompatible implicit declaration of built-in function 'printf' [-Wbuiltin-declaration-mismatch]
    2 |   printf("Hello, kDOOM!\n");
      |   ^~~~~~
nohdr.c:2:3: note: include '<stdio.h>' or provide a declaration of 'printf'
```

C requires a function to be declared before it is called. The `note:` lines are
GCC's suggestion, and it is right.

## Warnings

A **warning** means the code is legal C but probably not what you meant. GCC still
makes a program. By default GCC prints few warnings; options turn more on.

Save as `warn.c`:

```c
#include <stdio.h>

int main(int argc, char **argv) {
  int health = 100;
  int armor;
  printf("health %d armor %d\n", health, armor);
  return 0;
}
```

Compile it with no options:

```sh
gcc warn.c -o warn.exe
```

It prints nothing at all. Now compile it the way kDOOM is compiled:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic warn.c -o warn.exe
```

```text
warn.c: In function 'main':
warn.c:3:14: warning: unused parameter 'argc' [-Wunused-parameter]
    3 | int main(int argc, char **argv) {
      |          ~~~~^~~~
warn.c:3:27: warning: unused parameter 'argv' [-Wunused-parameter]
    3 | int main(int argc, char **argv) {
      |                    ~~~~~~~^~~~
warn.c:6:3: warning: 'armor' is used uninitialized [-Wuninitialized]
    6 |   printf("health %d armor %d\n", health, armor);
      |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
warn.c:5:7: note: 'armor' was declared here
    5 |   int armor;
      |       ^~~~~
```

The third warning is a real bug: `armor` was never given a value, so the program
would print whatever happened to be in that memory. The name in square brackets at
the end, such as `[-Wuninitialized]`, is the option that turned the warning on.

Treat every warning as an error you must fix. kDOOM compiles with **zero** warnings
under the options below. When a kDOOM function really must ignore a parameter, it says
so explicitly with `(void)name;`, for example `(void)unused;`
`[kDOOM src/player.c:156]`; Preamble 8 explains why.

## The kDOOM compiler options

The Makefile compiles kDOOM with:

```make
CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -D_USE_MATH_DEFINES
```

`[kDOOM Makefile:18-19]`. Each option, and what it did in the experiments above:

| Option | Meaning |
|--------|---------|
| `-std=c11` | Compile the C11 language as the standard defines it, not GCC's extended dialect. |
| `-O2` | Optimize: spend more compile time to make faster code. The game renders every pixel on the CPU, so speed matters. |
| `-Wall` | Turn on a large set of common warnings (for example `-Wuninitialized`, `-Wparentheses`). |
| `-Wextra` | Turn on more warnings that `-Wall` leaves off (for example `-Wunused-parameter`). |
| `-Wpedantic` | Warn about anything the C standard does not allow, even if GCC would accept it. |
| `-D_USE_MATH_DEFINES` | Define the name `_USE_MATH_DEFINES` before compiling, as if each file started with `#define _USE_MATH_DEFINES`. |

### Why `-D_USE_MATH_DEFINES`

kDOOM uses the constant `M_PI` (the number pi), for example to turn a map thing's
angle in degrees into radians: `t->angle * (float)M_PI / 180.0f`
`[kDOOM src/game.c:72]`. `M_PI` is not part of standard C, so with `-std=c11` the
MinGW-w64 `math.h` hides it, unless `_USE_MATH_DEFINES` is defined. The guard in
WinLibs' `x86_64-w64-mingw32/include/math.h` (line 39) is:

```c
#if !defined(__STRICT_ANSI__) || defined(_POSIX_C_SOURCE) || defined(_POSIX_SOURCE) || defined(_XOPEN_SOURCE) || defined(_GNU_SOURCE) || defined(_BSD_SOURCE) || defined(_USE_MATH_DEFINES)
```

and `#define M_PI 3.14159265358979323846` follows a few lines later (line 45). The
`Try it` section shows the error you get without the option.

### What `-Wpedantic` catches

```c
#include <stdio.h>

int main(void) {
  int empty[0];
  printf("size %zu\n", sizeof(empty));
  return 0;
}
```

GCC accepts a zero-length array as an extension and, without options, says nothing.
With kDOOM's options:

```text
pedantic.c: In function 'main':
pedantic.c:4:7: warning: ISO C forbids zero-size array 'empty' [-Wpedantic]
    4 |   int empty[0];
      |       ^~~~~
```

Standard C requires an array size greater than zero. Code that passes `-Wpedantic`
is portable to other standard C compilers.

## Try it

Work in your practice folder. Type each program; do not copy and paste. Typing is how
your fingers learn C's punctuation.

1. Type `hello.c` from the start of this preamble. Compile it with the kDOOM options
   and run it:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic hello.c -o hello.exe
   .\hello.exe
   $LASTEXITCODE
   ```

   ```text
   Hello, kDOOM!
   0
   ```

   No warnings, and exit code 0.

2. Type `fmt.c` to try the `printf` conversions from the table:

   ```c
   #include <stdio.h>

   int main(void) {
     printf("health %d\n", 100);
     printf("map E%dM%d\n", 1, 3);
     printf("map MAP%02d\n", 7);
     printf("speed %f, short %.2f\n", 1.56, 1.56);
     printf("name %s, letter %c, hex %X\n", "PLAYPAL", 'W', 255);
     printf("100%% done\n");
     return 0;
   }
   ```

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic fmt.c -o fmt.exe
   .\fmt.exe
   ```

   ```text
   health 100
   map E1M3
   map MAP07
   speed 1.560000, short 1.56
   name PLAYPAL, letter W, hex FF
   100% done
   ```

   `E%dM%d` with 1 and 3 is how kDOOM spells a Doom 1 map name
   `[kDOOM src/main.c:176]`.

3. Type `broken.c`, `nohdr.c` and `warn.c` from above, compile each with the kDOOM
   options, and compare the messages with the ones in this preamble. Then fix each
   one: add the `;`, add the `#include`, and in `warn.c` give `armor` a value
   (`int armor = 0;`) and change `main` to `int main(void)`. Compile again until GCC
   prints nothing.

4. **`M_PI` and `-D`.** Type `pi.c`:

   ```c
   #include <math.h>
   #include <stdio.h>

   int main(void) {
     printf("pi = %f\n", M_PI);
     return 0;
   }
   ```

   Compile it in strict C11 mode without the define:

   ```sh
   gcc -std=c11 -Wall pi.c -o pi.exe
   ```

   ```text
   pi.c: In function 'main':
   pi.c:5:23: error: 'M_PI' undeclared (first use in this function)
       5 |   printf("pi = %f\n", M_PI);
         |                       ^~~~
   ```

   Now add the option from the kDOOM Makefile:

   ```sh
   gcc -std=c11 -Wall -D_USE_MATH_DEFINES pi.c -o pi.exe
   .\pi.exe
   ```

   ```text
   pi = 3.141593
   ```

## Checkpoint

You can now:

- write a C program with `#include`, `main`, `printf` and `return 0`, and say what
  each part does, with its C11 section;
- compile with `gcc file.c -o file.exe` and run the result;
- use `printf` conversions `%d`, `%02d`, `%f`, `%.2f`, `%s`, `%c`, `%X` and `%%`;
- read an error or warning by its file, line, column and message, and fix the first
  one first;
- explain each option in kDOOM's `CFLAGS`, including why `-D_USE_MATH_DEFINES` is
  there.

## Exercises

1. Change `hello.c` to print two lines, `Hello, kDOOM!` and `E1M1`, using one
   `printf` call.
2. What does `printf("%d-%d\n", 7, 42);` print?
3. Which `printf` call prints `MAP09` from the number 9?
4. Remove the `\n` from `hello.c`, compile and run it. What changes?
5. Change `return 0;` in `hello.c` to `return 3;`. What does `$LASTEXITCODE` show
   after running it?
6. Delete the closing `}` of `main` in `hello.c` and compile with the kDOOM options.
   What does the error say?
7. Why does kDOOM's `Makefile` use `-Wall -Wextra -Wpedantic` and not just `-Wall`?

## Answers

1. `printf("Hello, kDOOM!\nE1M1\n");` A `\n` can appear anywhere in a string.
2. `7-42` followed by a new line.
3. `printf("MAP%02d\n", 9);` (`%02d` pads to two digits with a zero), the same
   format kDOOM uses at `[kDOOM src/main.c:178]`.
4. The text is printed without a line break, so the next prompt (or the next output)
   appears right after `Hello, kDOOM!` on the same line.
5. `3`. The value returned from `main` becomes the exit code `[C11 5.1.2.2.3]`.
6. GCC reports `error: expected declaration or statement at end of input`, pointing
   at `return 0;` on line 5, the last thing in the file: it reached the end of the
   file while still inside `main`'s block, waiting for a `}`.
7. Each turns on different warnings. `-Wall` alone did not report the unused
   parameters in `warn.c` (`-Wextra` did), and only `-Wpedantic` reported the
   zero-size array. Together they catch the most mistakes.

> **Next:** [Preamble 5 - Variables and Types](preamble-05-variables-and-types.md)
