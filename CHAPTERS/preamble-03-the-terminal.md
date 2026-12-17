# Preamble 3 - The Terminal

> **Before you start:** [Preamble 2 - Binary and Hexadecimal](preamble-02-binary-and-hexadecimal.md)
>
> **Goal:** move around folders, run programs with arguments, and read exit codes in
> PowerShell and Git Bash, and understand the PATH variable that lets you type `gcc`
> from anywhere.

## Why this matters

Every tool in this book is used from a terminal: you compile with `gcc`, build with
`make`, and start kDOOM with options such as `-warp 1 3`. There are no buttons. A
terminal looks bare, but it is the most exact way to talk to a computer: you say
precisely which program to run, in which folder, with which inputs, and it tells you
precisely what happened.

You already typed a few commands in Preamble 0 and Preamble 1. This preamble explains
what was going on, so that when something goes wrong ("not recognized", "No such
file or directory") you know why.

## Folders and paths

### The folder tree

Storage is organized as a **tree** of folders. At the top of each drive is the
**root** folder, named after the drive letter: `C:\`. Inside it are folders such as
`Users` and `Windows`; inside `Users` is a folder for each person who uses the
computer; and so on down.

```text
C:\
  Users\
    <you>\
      Desktop\
        kDOOM\
          Makefile
          src\
            main.c
          wad\
            doom1.wad
          practice\
```

### Paths

A **path** names a file or folder by listing the folders you pass through to reach
it. There are two kinds.

An **absolute path** starts from the root of a drive and works from anywhere:

```text
C:\Users\<you>\Desktop\kDOOM\wad\doom1.wad
```

A **relative path** starts from the folder you are in now, the **current folder**
(also called the working directory). If you are in `C:\Users\<you>\Desktop\kDOOM`,
then the relative path `wad\doom1.wad` names the same file.

Two special names help with relative paths:

- `.` means "this folder".
- `..` means "the folder above this one" (the **parent**).

From `C:\Users\<you>\Desktop\kDOOM\practice`, the path `..\wad\doom1.wad` goes up to
`kDOOM`, then down into `wad`. That is how the `size.c` program in Preamble 1 found
the WAD.

### Backslash or forward slash

Windows separates folder names with a **backslash** `\`. Linux and macOS use a
**forward slash** `/`. Windows also accepts forward slashes in most places, which is
why the same kDOOM source works on every system. kDOOM writes its default WAD paths
with forward slashes:

```c
static const char *const default_iwads[] = {
    "wad/doom.wad", "wad/doom2.wad", "wad/doom1.wad",
    "doom.wad",     "doom2.wad",     "doom1.wad",
};
```

`[kDOOM src/main.c:54-57]`, and the Makefile does too (`vendor/raylib-5.5_win64_mingw-w64`,
`wad/doom1.wad`). When `make run` starts `kdoom.exe -iwad wad/doom1.wad` on Windows,
the file opens fine.

In C source code a backslash inside quotes has a special meaning (you met `\n`, "new
line", in `printf`), which is another good reason kDOOM uses `/` in its paths.

### Spaces in names

A space separates one word of a command from the next. A path that contains a space,
such as `C:\Program Files`, must be put in quotes: `"C:\Program Files"`. It is simpler
to keep your own folders free of spaces, which is why Preamble 0 suggested
`C:\winlibs` and a kDOOM folder on the Desktop.

## Terminals and shells

A **terminal** is the window. The program running inside it that reads your commands
and runs them is the **shell**. Windows 11 gives you two shells, and Git adds a third:

| Shell | How to start it | Prompt looks like |
|-------|-----------------|-------------------|
| PowerShell | Windows key, type `powershell` | `PS C:\Users\<you>>` |
| Command Prompt (`cmd.exe`) | Windows key, type `cmd` | `C:\Users\<you>>` |
| Git Bash | Installed with Git for Windows | `<you>@<computer> MINGW64 ~` then `$` |

This book uses **PowerShell** for commands, as the book's conventions say. Git Bash is
optional; it is useful because it understands the same commands as Linux and macOS,
and it includes tools such as `od` (Preamble 2). It comes with **Git for Windows**
from <https://git-scm.com/>.

You do not need `cmd.exe` yourself, but Make uses it behind the scenes: the kDOOM
Makefile sets `SHELL := cmd.exe` on Windows so its commands behave the same whichever
shell you started `make` from `[kDOOM Makefile:32-35]`.

## PowerShell basics

### Where am I?

```sh
pwd
```

prints the current folder. In PowerShell the output has a heading:

```text
Path
----
C:\Users\<you>\Desktop\kDOOM\practice
```

The prompt shows it too: `PS C:\Users\<you>\Desktop\kDOOM\practice>`.

### Moving: cd

`cd` ("change directory") moves to another folder:

```sh
cd C:\Users\<you>\Desktop\kDOOM
cd practice
cd ..
cd $HOME
```

The first uses an absolute path. The second goes into `practice` inside the current
folder. The third goes up one level. The fourth goes to your user folder: `$HOME` is
a PowerShell variable holding `C:\Users\<you>`.

### Looking: ls and dir

```sh
ls
```

lists what is in the current folder. In PowerShell `ls` and `dir` are both short names
for the command `Get-ChildItem`, so they do the same thing. The output looks like this
(dates and sizes will differ):

```text
    Directory: C:\Users\<you>\Desktop\kDOOM\practice

Mode                 LastWriteTime         Length Name
----                 -------------         ------ ----
-a---          12/16/2026  1:42 PM            179 args.c
-a---          12/16/2026  1:42 PM          60267 args.exe
```

`Length` is the size in bytes. You can list another folder by naming it:
`ls ..\wad`.

### Making folders: mkdir

```sh
mkdir practice
```

creates a folder named `practice` in the current folder. To remove an empty folder,
use `rmdir practice`.

### Typing less

- Press **Tab** while typing a file or folder name and PowerShell completes it. Press
  Tab again to cycle through matches.
- Press the **up arrow** to bring back the previous command; press it again for older
  ones. Edit and press Enter to run again.
- `cls` clears the screen.
- **Ctrl+C** stops the program that is running in the terminal.

### Running a program

To run a program, type its path. In PowerShell, a program in the **current folder**
must be written with `.\` in front:

```sh
.\args.exe
```

If you type just `args.exe`, PowerShell does not look in the current folder; it only
searches the folders on your PATH (below), so you get an error saying the term
`'args.exe' is not recognized`. This is a safety rule: it stops a file that happens
to be in the current folder from taking the place of a real command. You can leave
out the `.exe`: `.\args` works too.

A program elsewhere is run by its path: `..\kdoom.exe`, or
`C:\Users\<you>\Desktop\kDOOM\kdoom.exe`.

### Arguments

Words typed after the program's name are **arguments** (also called command-line
arguments, options or switches). The shell splits the line at spaces and hands the
words to the program. The program decides what they mean.

```sh
.\kdoom.exe -warp 1 3 -skill 4
```

runs `kdoom.exe` with five arguments: `-warp`, `1`, `3`, `-skill` and `4`. Words that
start with `-` are a convention for options; the words after them are the option's
values. kDOOM understands these (see `README.md`):

| Option | Meaning |
|--------|---------|
| `-iwad <file>` | IWAD to use |
| `-file <files...>` | PWADs (extra WADs, such as your maps) to load on top |
| `-warp <e> <m>`, `-warp <mm>`, `-warp <name>` | Start map |
| `-skill <1-5>` | Skill level |
| `-nomonsters` | Leave monsters out |

So `-warp 1 3 -skill 4` starts episode 1 map 3 (E1M3) on skill 4, "hard".

To pass a value containing a space, put it in quotes: `-file "my map.wad"` is two
arguments, `-file` and `my map.wad`.

### How a C program receives arguments

In C the arguments arrive as two parameters of `main`: `argc`, the count of words, and
`argv`, the words themselves, where `argv[0]` represents the program name and
`argv[1]` to `argv[argc-1]` are the arguments `[C11 5.1.2.2.1]`. kDOOM's `main` passes
them on:

```c
int main(int argc, char **argv) {
  if (!start(argc, argv) || !open_window())
```

`[kDOOM src/main.c:725-726]`, and small helper functions search them. For example,
this one finds a switch such as `-skill` and converts the word after it to a number:

```c
static int arg_int(int argc, char **argv, const char *name, int def) {
  for (int i = 1; i < argc - 1; ++i)
    if (strcmp(argv[i], name) == 0)
      return atoi(argv[i + 1]);
  return def;
}
```

`[kDOOM src/main.c:204-209]`. It looks at each argument from `argv[1]` on; when one
equals the name (`strcmp` returns 0 for equal strings), it converts the next word with
`atoi` ("ASCII to integer") and returns it. If the switch is not there it returns the
default, `def`. kDOOM calls it as `arg_int(argc, argv, "-skill", cfg_skill)`
`[kDOOM src/main.c:360]`, so `-skill 4` gives 4 and no `-skill` gives the value from
`kdoom.cfg`. You will understand every symbol in this function by
[Preamble 10](preamble-10-pointers.md); for now, notice that the program simply looks
through a list of words.

## Git Bash basics

Git Bash is a Unix-style shell. The commands are the ones used on Linux and macOS:

| Job | PowerShell | Git Bash |
|-----|------------|----------|
| Where am I? | `pwd` | `pwd` |
| Go to a folder | `cd C:\Users\<you>\Desktop\kDOOM` | `cd /c/Users/<you>/Desktop/kDOOM` |
| Go up | `cd ..` | `cd ..` |
| Home folder | `cd $HOME` | `cd ~` |
| List files | `ls` or `dir` | `ls` (`ls -l` for sizes) |
| Make a folder | `mkdir practice` | `mkdir practice` |
| Run a program here | `.\args.exe` | `./args.exe` |
| Last exit code | `$LASTEXITCODE` | `$?` |

The biggest difference is paths: Git Bash writes `C:\Users` as `/c/Users`, with
forward slashes and the drive letter as a folder. `pwd` in Git Bash prints, for
example, `/c/Users/<you>/Desktop/kDOOM/practice`.

`make` and `gcc` work the same from either shell.

## The PATH variable

### Environment variables

Every running program carries a small set of named text values called **environment
variables**. They are settings that programs inherit from the shell that started
them. You have already used one: Make reads `OS`, which Windows sets to `Windows_NT`,
to decide which half of the Makefile to use `[kDOOM Makefile:34]`.

In PowerShell, read an environment variable with `$env:NAME`:

```sh
$env:OS
```

```text
Windows_NT
```

### PATH

**PATH** is the environment variable that lists the folders the shell searches when
you type a command without a path. On Windows the folders are separated by `;`. When
you type `gcc`, the shell looks in each PATH folder in order for `gcc.exe` and runs the
first one it finds. That is why Preamble 0 had you add the WinLibs `bin` folder to
PATH: without it, `gcc` is "not recognized".

See your PATH one folder per line:

```sh
$env:Path -split ';'
```

Ask where a command comes from:

```sh
where.exe gcc
```

On the computer this book was checked on:

```text
C:\Users\<you>\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin\gcc.exe
```

(With Option B of Preamble 0 you would see `C:\winlibs\mingw64\bin\gcc.exe`.) In Git
Bash, `which gcc` does the same and `echo $PATH` shows the list with `:` between
folders.

A terminal copies PATH when it starts. Changing PATH in Windows settings does not
affect terminals that are already open, which is why you had to open a new one.

## Exit codes

When a program ends it gives the operating system a whole number, its **exit code**
(or exit status). By convention **0 means success** and anything else means some kind
of failure. In C, the value `main` returns becomes the exit code: returning from
`main` "is equivalent to calling the exit function with the value returned by the
main function as its argument" `[C11 5.1.2.2.3]`, and an exit status of zero means
successful termination `[C11 7.22.4.4]`.

kDOOM returns 1 if it cannot start and 0 after a normal quit:

```c
  if (!start(argc, argv) || !open_window())
    return 1;
  while (!WindowShouldClose())
    frame();
  if (post_ready)
    UnloadShader(post_shader);
  UnloadTexture(tex), sound_close(), CloseWindow();
  free(fb);
  return 0;
```

`[kDOOM src/main.c:726-734]`.

In PowerShell, the exit code of the last program is in `$LASTEXITCODE`. In Git Bash
it is in `$?`. Make relies on exit codes: if `gcc` exits with a non-zero code, Make
stops and does not run the next command. That is how a compile error stops a build.

## Try it

1. Go to your practice folder and look around:

   ```sh
   cd C:\Users\<you>\Desktop\kDOOM\practice
   pwd
   ls
   ls ..
   ```

   `ls ..` lists the kDOOM folder: you should see `Makefile`, `src`, `wad` and the
   rest.

2. **See the arguments a program receives.** Save as `args.c`:

   ```c
   #include <stdio.h>

   int main(int argc, char **argv) {
     printf("argc = %d\n", argc);
     for (int i = 0; i < argc; ++i)
       printf("argv[%d] = \"%s\"\n", i, argv[i]);
     return 0;
   }
   ```

   Compile it and run it with the same arguments you would give kDOOM:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic args.c -o args.exe
   .\args.exe -warp 1 3 -skill 4
   ```

   ```text
   argc = 6
   argv[0] = "C:\Users\<you>\Desktop\kDOOM\practice\args.exe"
   argv[1] = "-warp"
   argv[2] = "1"
   argv[3] = "3"
   argv[4] = "-skill"
   argv[5] = "4"
   ```

   Your `argv[0]` shows your own full path to `args.exe`. Note that `1`, `3` and `4`
   arrive as text, not numbers; that is why kDOOM needs `atoi`.

3. Now with quotes:

   ```sh
   .\args.exe -file "my map.wad"
   ```

   ```text
   argc = 3
   argv[0] = "C:\Users\<you>\Desktop\kDOOM\practice\args.exe"
   argv[1] = "-file"
   argv[2] = "my map.wad"
   ```

4. **Exit codes.** Save as `status.c`. It succeeds only when its first argument is
   `ok`. `fprintf(stderr, ...)` prints an error message to the **standard error**
   stream, the terminal's channel for errors, as kDOOM's `fail` does
   `[kDOOM src/main.c:127-130]`.

   ```c
   #include <stdio.h>
   #include <string.h>

   int main(int argc, char **argv) {
     if (argc < 2 || strcmp(argv[1], "ok") != 0) {
       fprintf(stderr, "status: say ok\n");
       return 1;
     }
     printf("status: all good\n");
     return 0;
   }
   ```

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra -Wpedantic status.c -o status.exe
   .\status.exe
   $LASTEXITCODE
   .\status.exe ok
   $LASTEXITCODE
   ```

   ```text
   status: say ok
   1
   status: all good
   0
   ```

   In Git Bash the same test is `./status.exe; echo $?` and `./status.exe ok; echo $?`,
   which print the same lines.

5. **kDOOM's exit code.** From the practice folder, kDOOM cannot find `wad/doom1.wad`
   (it is at `../wad/doom1.wad` from here), so it fails:

   ```sh
   ..\kdoom.exe
   $LASTEXITCODE
   ```

   ```text
   kdoom: no IWAD found, put doom.wad or doom1.wad in wad/
   1
   ```

   Now give it the path explicitly with `-iwad`:

   ```sh
   ..\kdoom.exe -iwad ..\wad\doom1.wad -warp 1 3 -skill 4
   ```

   The game opens on E1M3. Quit with Esc, then check `$LASTEXITCODE`: it is `0`.

6. **PATH.** Run `where.exe gcc` and `where.exe mingw32-make`. Both should be in the
   same WinLibs `bin` folder.

## Checkpoint

You can now:

- tell absolute and relative paths apart, and use `.` and `..`;
- explain why Windows accepts `wad/doom1.wad` as well as `wad\doom1.wad`;
- use `pwd`, `cd`, `ls`/`dir`, `mkdir` and `rmdir` in PowerShell, and their Git Bash
  equivalents;
- run a program in the current folder with `.\` (PowerShell) or `./` (Git Bash);
- pass arguments, including ones with spaces, and see how `argc` and `argv` receive
  them;
- explain what PATH does and find where a command lives with `where.exe`;
- read a program's exit code with `$LASTEXITCODE` or `$?`.

## Exercises

1. You are in `C:\Users\<you>\Desktop\kDOOM\src`. Write a relative path to
   `kdoom.cfg`, which is in the kDOOM folder.
2. Write the Git Bash form of the path `C:\Users\<you>\Desktop\kDOOM\wad`.
3. How many arguments does `kdoom.exe -iwad wad/doom.wad -file mymap.wad -warp 1 1 -skill 4`
   receive, not counting the program name? What is `argc`?
4. Typing `kdoom` (with no `.\`) in the kDOOM folder fails in PowerShell. Why? What
   change would make a plain `kdoom` work from any folder?
5. You changed PATH in Windows settings, but `gcc` is still "not recognized" in the
   PowerShell window you had open. What is the fix?
6. What exit code does `.\status.exe OK` (capital letters) give, and why?
7. kDOOM is started with `-skill` as the very last argument and nothing after it.
   Look at `arg_int` above: what skill does it use, and why?

## Answers

1. `..\kdoom.cfg` (go up from `src` to `kDOOM`, then the file).
2. `/c/Users/<you>/Desktop/kDOOM/wad`.
3. Nine: `-iwad`, `wad/doom.wad`, `-file`, `mymap.wad`, `-warp`, `1`, `1`, `-skill`
   and `4`. `argc` is 10, because `argv[0]` is the program name.
4. Without a path, PowerShell only searches the folders on PATH, and the current
   folder is not one of them; `.\` is a path to the current folder. Adding the kDOOM
   folder to PATH would let the PATH search find `kdoom.exe` from anywhere, like
   `gcc`.
5. Close that PowerShell window and open a new one. A shell reads PATH when it starts.
6. `1`. `strcmp(argv[1], "ok")` compares exactly, so `"OK"` is not equal to `"ok"`;
   the program prints `status: say ok` and returns 1.
7. The default, `cfg_skill` (from `kdoom.cfg`). The loop runs `i` only up to
   `argc - 2` (`i < argc - 1`), so a switch in the last position is never matched:
   it has no value after it, and `argv[i + 1]` would be past the last argument.

> **Next:** [Preamble 4 - Your First C Program](preamble-04-your-first-c-program.md)
