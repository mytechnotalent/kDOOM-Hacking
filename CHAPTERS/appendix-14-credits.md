# Appendix 14 - Credits

> **Part of:** the appendices, after [Appendix 13 - Exercises Index](appendix-13-exercises-index.md)
>
> **Purpose:** name everyone whose work kDOOM and this book are built on, with the exact license of each piece.

A **license** is the legal permission that says what you may do with someone else's
work: use it, change it, share it, sell it. Each piece below has its own. Every license
statement in this appendix was read from the file named next to it; where no such file
was available, the appendix says so instead of guessing.

---

## kDOOM

**kDOOM** and this book are by **Kevin Thomas**, 2026.

License: the **MIT License**. Every source file in `src/` begins with it, for example:

```c
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
```

[kDOOM src/wad.c:7-19]. In plain words: anyone may use, copy, change and sell kDOOM,
as long as the copyright notice and the permission notice stay with every copy, and
the software comes with no warranty. The `Makefile`, `kdoom.cfg` and `res/kdoom.rc`
carry a banner naming the same author (for example `# AUTHOR: Kevin Thomas`
[kDOOM Makefile:12]).

kDOOM is written from scratch. It uses the id Software source only as a reference for
what the data means and how the original game behaves; see
[Appendix 12 - Sources](appendix-12-sources.md).

---

## raylib

**raylib** is by **Ramon Santamaria** (GitHub: **raysan5**) and its contributors.
kDOOM uses raylib 5.5 for the window, input, the screen texture and sound.

License: the **zlib/libpng license**. The `LICENSE` file at the top of the raylib 5.5
source (16 lines; the copy in `vendor/raylib-5.5_win64_mingw-w64/LICENSE` is the same
text) reads:

```
Copyright (c) 2013-2024 Ramon Santamaria (@raysan5)

This software is provided "as-is", without any express or implied warranty. In no event 
will the authors be held liable for any damages arising from the use of this software.

Permission is granted to anyone to use this software for any purpose, including commercial 
applications, and to alter it and redistribute it freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not claim that you 
  wrote the original software. If you use this software in a product, an acknowledgment 
  in the product documentation would be appreciated but is not required.

  2. Altered source versions must be plainly marked as such, and must not be misrepresented
  as being the original software.

  3. This notice may not be removed or altered from any source distribution.
```

The header says the same: "LICENSE: zlib/libpng" and "raylib is licensed under an
unmodified zlib/libpng license, which is an OSI-certified, BSD-like license that allows
static linking with closed source software" [raylib.h:61-64]. kDOOM links raylib
statically (`libraylib.a`), which this license allows.

The raylib `README.md` thanks its contributors and links the full list at
<https://github.com/raysan5/raylib/graphs/contributors>.

### GLFW (inside raylib)

**GLFW** creates the window and the OpenGL context and delivers keyboard and mouse
events. raylib 5.5 bundles GLFW 3.4.0 in `src/external/glfw/` and compiles it through
`rglfw.c` [rglfw.c:73-77].

License: the **zlib/libpng license**, in `src/external/glfw/LICENSE.md`. Its copyright
lines are "Copyright (c) 2002-2006 Marcus Geelnard" and "Copyright (c) 2006-2019
Camilla Lowy" (the original spelling of the surname has an o with two dots, written
here in ASCII). The three conditions are the same as raylib's above.

### miniaudio (inside raylib)

**miniaudio** opens the sound device and mixes kDOOM's sounds. raylib 5.5 bundles
miniaudio v0.11.21 by **David Reid** in `src/external/miniaudio.h`, compiled into
`raudio.c` [raudio.c:178-180].

License: "Choice of public domain or MIT-0" (line 2 of `miniaudio.h`). The license
text at the end of the file offers "ALTERNATIVE 1 - Public Domain
(www.unlicense.org)" and "ALTERNATIVE 2 - MIT No Attribution", with
"Copyright 2023 David Reid".

---

## The DOOM source code

**DOOM** was created by **id Software**. The source code release
(`linuxdoom-1.10`, from <https://github.com/id-Software/DOOM>) is the reference this
book cites as `[DOOM file.c:N]`.

License, exactly as found in the release:

- `LICENSE.TXT` at the top of the repository is the **GNU General Public License,
  Version 2, June 1991**. Its first lines are:

  ```
  		    GNU GENERAL PUBLIC LICENSE
  		       Version 2, June 1991
  ```

- `README.TXT` ends with the line "Copyright (c) ZeniMax Media Inc." (README.TXT line
  80). It begins "The DOOM source code is released for your non-profit use." (line 3),
  in John Carmack's note dated 12-23-97 (lines 77-78).
- The individual source files still carry their original 1997 header, for example:

  ```
  // Copyright (C) 1993-1996 by id Software, Inc.
  //
  // This source is available for distribution and/or modification
  // only under the terms of the DOOM Source Code License as
  // published by id Software. All rights reserved.
  ```

  [DOOM w_wad.c:6-10]. 124 of the `.c` files in `linuxdoom-1.10/` mention the "DOOM
  Source Code License".

So the repository as distributed today is under the GPL version 2 (`LICENSE.TXT`),
and the file headers are left over from the first, non-profit release. kDOOM does not
include or copy any of this code; it only cites it.

---

## doom1.wad (shareware DOOM)

`wad/doom1.wad` is the **shareware** episode of DOOM (episode 1), made by
**id Software**. It is the game data: the maps of episode 1, the graphics, the
sounds. kDOOM ships it so the game runs out of the box.

What can be checked here:

- It is an IWAD: its first four bytes are `IWAD`, and its header says 1264 lumps
  with the directory at offset 4175796. The file is 4196020 bytes, with MD5
  `f0cefca49926d00903cf57551d901abe`.
- The original engine treats `doom1.wad` as the shareware game: `IdentifyVersion`
  builds the path `"%s/doom1.wad"` [DOOM d_main.c:596] and sets
  `gamemode = shareware` [DOOM d_main.c:619]. The shareware game mode is described as
  "DOOM 1 shareware, E1, M9" [DOOM doomdef.h:40].
- The project `README.md` describes it as "the official shareware IWAD (v1.9, freely
  redistributable)". The shareware license text itself is not part of the WAD or of
  the id source release, so this book does not quote it.

The full games (`DOOM.WAD`, `DOOM2.WAD`) are commercial products. Buy them (for
example on Steam or GOG) to play the other episodes; they are never included with
kDOOM, and `.gitignore` ignores every `.wad` except `wad/doom1.wad`.

---

## OTEX

**OTEX** is a texture pack of more than 2600 wall textures and 1300 flats by
**Ola Bjorling (ukiro)**. The original spelling of the surname has an o with two dots
over it; it is written here in ASCII. The tutorial uses OTEX 1.1 in WAD format, from
<https://doom.ukiro.com/otex-downloads/>.

License, from `OTEX_1.1.TXT` (Copyright / Permissions), as quoted in `TUTORIAL.md`
section 3.2:

> You are free to redistribute, wholly or partially, these assets with your levels,
> but I ask that you please do not modify lump or texture names.
>
> You are free to modify these textures as you see fit, but please consider using
> patches to form new textures where possible, rather than adding new lumps.
>
> Kindly also mention me in the credits as "Ola Bjorling (ukiro)".
>
> You may not use the material for commercial purposes.

(The requested credit line uses the o with two dots; write it that way in your own
map's text file if your editor allows it.) OTEX is not shipped with kDOOM.

---

## a map editor

**a map editor** (the editor) is the map editor the tutorial uses, developed by
the UltimateDoomBuilder project and its contributors, continuing the Doom Builder
line of editors. Source and releases: <https://github.com/UltimateDoomBuilder/UltimateDoomBuilder>.
Its game configurations (`Assets/Common/Configurations/`) are cited as `[the editor]`. No
copy of its license file was available while this book was checked, so its license
is not stated here; read the `LICENSE` file in its repository.

---

## Tools

- **GCC** and **GNU Make**, from the **WinLibs** distribution by Brecht Sanders
  (<https://winlibs.com/>). The build used for this book reports
  `gcc.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r2) 16.1.0`
  and `GNU Make 4.4.1`.
- **GLAD**, the OpenGL loader inside raylib, credited in raylib's header to David
  Herberth [raylib.h:32].

---

## The book format

The structure of this book (preambles, build chapters with every line explained,
checkpoints, exercises and answers, appendices) is modelled on the
**Atari-Development** book by **mytechnotalent**:
<https://github.com/mytechnotalent/Atari-Development>.

---

## The C standard

The C language is defined by ISO/IEC 9899:2011 (C11). The book cites the public
committee draft **N1570** (April 12, 2011) from ISO/IEC JTC1/SC22/WG14, available at
<https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf>.

> **Next:** [Back to the contents](README.md)
