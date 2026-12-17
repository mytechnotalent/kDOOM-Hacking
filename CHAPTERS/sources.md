# Sources

Every fact in this book is checked against one of the sources below. A citation in
square brackets names the source and the place in it.

## Citation keys

| Key | Source | Example |
|-----|--------|---------|
| `[raylib.h:N]`, `[rcore.c:N]`, `[rtextures.c:N]`, `[raudio.c:N]`, `[rlgl.h:N]`, `[config.h:N]`, `[rglfw.c:N]` | raylib 5.5 source, `src/` folder, line `N` | `[rcore.c:640]` |
| `[raylib platforms/rcore_desktop_glfw.c:N]` | raylib 5.5 desktop platform layer, line `N` | |
| `[C11 X.Y.Z]` | ISO/IEC 9899:201x committee draft N1570 (the C11 standard), section `X.Y.Z` | `[C11 6.5.15]` |
| `[DOOM file.c:N]` | id Software, DOOM source code release, `linuxdoom-1.10/` folder, line `N` | `[DOOM w_wad.c:120]` |
| `[OTEX]` | `OTEX_1.1.TXT`, the text file shipped with OTEX 1.1 | |
| `[the editor]` | a map editor source, `Assets/Common/Configurations/` | |
| `[kDOOM file:N]` | this project's source, line `N` | `[kDOOM src/wad.c:105]` |

Line numbers refer to the exact versions listed below. A different version of a file
may have different line numbers.

## Where to get each source

| Source | Version | Where |
|--------|---------|-------|
| raylib | 5.5 (tag `5.5`) | <https://github.com/raysan5/raylib/tree/5.5/src> |
| raylib prebuilt for MinGW | `raylib-5.5_win64_mingw-w64` | <https://github.com/raysan5/raylib/releases/tag/5.5> |
| C11 draft N1570 | April 12, 2011 | <https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf> (HTML copy: <https://port70.net/~nsz/c/c11/n1570.html>) |
| DOOM source code | id Software release, `linuxdoom-1.10` | <https://github.com/id-Software/DOOM> |
| GCC for Windows | WinLibs (GCC 16, MinGW-w64, UCRT) | <https://winlibs.com/> |
| GNU Make | 4.x | included with WinLibs as `mingw32-make`, or <https://www.gnu.org/software/make/> |
| a map editor | latest release | <https://github.com/UltimateDoomBuilder/UltimateDoomBuilder> |
| OTEX | 1.1 | <https://doom.ukiro.com/otex-downloads/> |

## What each source gives the book

### raylib 5.5

The window, the game loop, keyboard and mouse input, textures, and audio. Every raylib
function kDOOM calls is quoted from `raylib.h` and traced into its implementation
(`rcore.c` for the window and input, `rtextures.c` for images and textures,
`raudio.c` for sound). Appendix 1 lists them all.

### The C11 standard (N1570)

The exact meaning of every C construct the game uses: types and their sizes,
integer promotion, operators and their precedence, the comma and conditional
operators, compound literals, designated initializers, `static`, `extern`, the
standard library functions (`fopen`, `fread`, `malloc`, `realloc`, `memcmp`,
`strcmp`, `sscanf`, `snprintf`, `atan2f`, `floorf` and the rest).

### The DOOM source code

The meaning of every byte in a WAD file: the header and directory (`w_wad.h`,
`w_wad.c`), the map lumps (`doomdata.h`, `p_setup.c`), patches and textures
(`r_defs.h`, `r_data.c`), the renderer kDOOM reimplements in floating point
(`r_main.c`, `r_bsp.c`, `r_segs.c`, `r_plane.c`, `r_things.c`, `r_draw.c`), the
thing table (`info.c`), monster behaviour (`p_enemy.c`), movement (`p_map.c`,
`p_mobj.c`, `p_user.c`), weapons (`p_pspr.c`), pickups (`p_inter.c`) and line
specials (`p_spec.c`, `p_doors.c`, `p_plats.c`, `p_floor.c`, `p_ceilng.c`,
`p_lights.c`, `p_switch.c`, `p_telept.c`). kDOOM is written from scratch; the id source
is a reference for what the data means and how the original behaves.
