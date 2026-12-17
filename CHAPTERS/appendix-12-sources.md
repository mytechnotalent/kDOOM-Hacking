# Appendix 12 - Sources

> **Part of:** the appendices, after [Appendix 11 - Glossary](appendix-11-glossary.md)
>
> **Purpose:** list every source the book cites, what each file is used for, and how to find a cited line yourself.

[`sources.md`](sources.md) gives the citation keys and the download links. This
appendix goes one level deeper: for each source it lists the individual files the book
opens, says what they contain, and says which part of kDOOM they explain.

---

## 1. How to read a citation

A citation is a source name and a place in square brackets:

| Citation | Means |
| --- | --- |
| `[raylib.h:974]` | raylib 5.5, file `src/raylib.h`, line 974 |
| `[raylib platforms/rcore_desktop_glfw.c:141]` | raylib 5.5, file `src/platforms/rcore_desktop_glfw.c`, line 141 |
| `[C11 6.5.15]` | the C11 standard draft N1570, section 6.5.15 |
| `[DOOM w_wad.c:141]` | id Software's DOOM source, file `linuxdoom-1.10/w_wad.c`, line 141 |
| `[kDOOM src/wad.c:117]` | this project, file `src/wad.c`, line 117 |
| `[kDOOM Makefile:35]` | this project, file `Makefile`, line 35 |

To check a citation, open the file in an editor that shows line numbers and go to the
line, or print it from a terminal. In Git Bash:

```sh
sed -n 141p linuxdoom-1.10/w_wad.c
```

prints

```
void W_AddFile (char *filename)
```

In PowerShell the same line is `(Get-Content linuxdoom-1.10\w_wad.c)[140]`, because
PowerShell counts lines from 0.

To find where a name is defined, search for it with its line numbers:

```sh
grep -n "^void W_AddFile" linuxdoom-1.10/w_wad.c
```

A line number is only correct for the exact version named in
[`sources.md`](sources.md). If you download a newer raylib or a different DOOM fork,
search for the name instead of trusting the number.

---

## 2. raylib 5.5

raylib is the library that opens kDOOM's window, reads the keyboard and mouse, shows
the picture and plays the sounds. Its version string is `"5.5"` [raylib.h:93]. Only
two kDOOM files include it: `src/main.c` [kDOOM src/main.c:37] and `src/sound.c`
[kDOOM src/sound.c:32]. Every other kDOOM file is plain C and could run without
raylib.

### 2.1 Files in `src/` that the book opens

| File | Lines | What it is | What the book uses it for |
| --- | --- | --- | --- |
| `raylib.h` | 1708 | The public header: every type, constant and function a program may use | The declarations of all 32 functions kDOOM calls, the types `Image`, `Texture2D`, `Rectangle`, `Vector2`, `Color`, `Wave`, `Sound`, the `KEY_*` and `MOUSE_*` constants, `FLAG_VSYNC_HINT`, the colours `BLACK` and `WHITE`. Appendix 1 lists them all with line numbers. |
| `rcore.c` | 4070 | The core module: window, drawing frame, timing, input state | `InitWindow` [rcore.c:604], `CloseWindow`, `BeginDrawing`, `EndDrawing`, `ClearBackground`, `GetFrameTime`, `GetScreenWidth`, `GetScreenHeight`, `GetApplicationDirectory`, `SetConfigFlags`, `IsKeyDown`, `IsKeyPressed`, `IsMouseButtonDown`, `GetMouseDelta`. |
| `platforms/rcore_desktop_glfw.c` | 1933 | The desktop platform layer, included into `rcore.c` [rcore.c:540] | `WindowShouldClose` [raylib platforms/rcore_desktop_glfw.c:141], `DisableCursor`, and how keyboard and mouse events arrive from GLFW. |
| `rtextures.c` | 5548 | Images (pixels in memory) and textures (pixels on the graphics card) | `GenImageColor` [rtextures.c:800], `LoadTextureFromImage` [rtextures.c:4116], `UpdateTexture` [rtextures.c:4335], `DrawTexturePro` [rtextures.c:4490], `UnloadImage`, `UnloadTexture`. |
| `raudio.c` | 2879 | The audio module, built on miniaudio | `InitAudioDevice` [raudio.c:459], `IsAudioDeviceReady`, `CloseAudioDevice`, `LoadSoundFromWave`, `LoadSoundAlias`, `PlaySound`, `SetSoundVolume`, `SetSoundPan`, `UnloadSound`, `UnloadSoundAlias`. |
| `rlgl.h` | 5262 | raylib's thin layer over OpenGL | What `LoadTextureFromImage` and `UpdateTexture` do underneath: `rlLoadTexture` [rlgl.h:3177] and `rlUpdateTexture` [rlgl.h:3485]. It includes the GLAD OpenGL loader [rlgl.h:858]. `rcore.c` compiles it in with `RLGL_IMPLEMENTATION` [rcore.c:113-114]. |
| `config.h` | 303 | Compile-time switches for building raylib | Which modules are built, for example `SUPPORT_MODULE_RTEXTURES` [config.h:36] and `SUPPORT_MODULE_RAUDIO` [config.h:39], and `SUPPORT_TRACELOG` [config.h:269], which turns the `INFO:` messages on. |
| `utils.c` | 510 | Logging and file helpers | `TraceLog` [utils.c:105], which prints every `INFO:` and `WARNING:` line kDOOM's terminal shows. The default level is `LOG_INFO` [utils.c:62]. |
| `rglfw.c` | 148 | A single file that compiles the whole GLFW library into raylib | Explains why kDOOM needs no separate GLFW download: the GLFW sources are `#include`d, for example `external/glfw/src/window.c` [rglfw.c:77] and, on Windows, `external/glfw/src/win32_window.c` [rglfw.c:85]. |

### 2.2 Libraries inside raylib

raylib bundles the libraries it depends on in `src/external/`. The header names them
in its `DEPENDENCIES (included)` list [raylib.h:29-33].

| Library | Where | Role for kDOOM |
| --- | --- | --- |
| GLFW 3.4.0 | `src/external/glfw/` (version: `GLFW_VERSION_MAJOR` 3, `GLFW_VERSION_MINOR` 4, `GLFW_VERSION_REVISION` 0 in `include/GLFW/glfw3.h`, lines 287, 294, 301) | Creates the window and the OpenGL context and delivers keyboard and mouse events. |
| GLAD | `src/external/glad.h` | Loads the OpenGL 3.3 functions at run time [raylib.h:32]. |
| miniaudio v0.11.21 | `src/external/miniaudio.h` (version on its line 3) | Opens the sound device and mixes sounds; `raudio.c` compiles it with `MINIAUDIO_IMPLEMENTATION` [raudio.c:178-180]. |

### 2.3 The prebuilt release

kDOOM does not compile raylib. It links the prebuilt MinGW release in
`vendor/raylib-5.5_win64_mingw-w64/`: `include/raylib.h` (identical in content to the
5.5 source header) and `lib/libraylib.a`, the static library the Makefile links with
`-lraylib` [kDOOM Makefile:38]. The source files above are read to understand what
that library does; they are the same code it was built from.

---

## 3. The C11 standard (N1570)

N1570 is the last public draft of ISO/IEC 9899:2011, the C language standard known
as C11, dated April 12, 2011. kDOOM is compiled as C11 (`-std=c11`
[kDOOM Makefile:19]). The book cites it by section number, not by page.

| Section | Topic | Used for |
| --- | --- | --- |
| 5.1.2.2.1 | Program startup | `main`, `argc`, `argv` |
| 5.2.4.2.1 | Sizes of integer types | the ranges of `char`, `int`, `long` |
| 6.2.4 | Storage durations of objects | static, automatic and allocated objects |
| 6.2.5 | Types | integer, floating, pointer, array, struct types |
| 6.3.1.1 - 6.3.1.8 | Arithmetic conversions | integer promotion, `int` to `float` |
| 6.4.4 | Constants | `0x` hex constants, `1.0f`, character constants |
| 6.5.1 - 6.5.17 | Expressions | every operator and its precedence (Appendix 7) |
| 6.5.2.5 | Compound literals | `(Rectangle){0, 0, SCREEN_W, SCREEN_H}` |
| 6.7.1 | Storage-class specifiers | `static`, `extern` |
| 6.7.2.1 | Structure and union specifiers | `struct` fields, layout |
| 6.7.2.2 | Enumeration specifiers | `enum` constants |
| 6.7.3 | Type qualifiers | `const` |
| 6.7.8 | Type definitions | `typedef` |
| 6.7.9 | Initialization | designated initializers such as `.use = latch_use` |
| 6.8 | Statements | `if`, `for`, `while`, `switch`, `return` |
| 6.10 | Preprocessing directives | `#include`, `#define`, include guards |
| 7.21 | `<stdio.h>` | `fopen`, `fread`, `fgets`, `fprintf`, `snprintf`, `sscanf` |
| 7.22 | `<stdlib.h>` | `malloc`, `calloc`, `realloc`, `free`, `atoi`, `rand` |
| 7.24 | `<string.h>` | `memcmp`, `memcpy`, `strcmp`, `strlen` |
| 7.12 | `<math.h>` | `sinf`, `cosf`, `atan2f`, `floorf`, `hypotf`, `fminf` |
| 7.4 | `<ctype.h>` | `toupper` and the character tests |
| 7.18 | `<stdbool.h>` | `bool`, `true`, `false` |
| 7.20 | `<stdint.h>` | `uint8_t`, `int16_t`, `int32_t` |

To find a section in the HTML copy, search for its number, for example `6.5.15`.

---

## 4. The DOOM source code (linuxdoom-1.10)

id Software released the source of the Linux version of DOOM. The release's
`README.TXT` begins: "Here it is, at long last. The DOOM source code is released for
your non-profit use." and is signed John Carmack, 12-23-97 (README.TXT lines 3 and
77-78). The current license is described in
[Appendix 14 - Credits](appendix-14-credits.md).

kDOOM is written from scratch in floating point; it does not copy this code. The book
opens the id source for two reasons:

1. **What the data means.** A WAD file is only bytes. The structs in `doomdata.h`,
   `r_defs.h` and `w_wad.h` say what each byte is.
2. **How the original behaves.** When kDOOM opens a door at a given speed or makes an
   imp throw a fireball, the id source is the reference for what the original game
   did.

### 4.1 Every file in `linuxdoom-1.10/`

The "Says" column quotes the file's own `DESCRIPTION:` comment (line 17-20 of each
file) where it has one; for files with an empty description, a defining name and its
line are given instead. The "kDOOM" column says which kDOOM file or chapter it
informs; "-" means the book does not need it.

#### Data formats and the WAD

| File | Says | kDOOM |
| --- | --- | --- |
| `w_wad.h` | "WAD I/O functions." Defines `wadinfo_t` [DOOM w_wad.h:35-42], `filelump_t` [DOOM w_wad.h:45-51], `lumpinfo_t` [DOOM w_wad.h:56-62]. | `wad.h`; Appendix 2 |
| `w_wad.c` | "Handles WAD file header, directory, lump I/O." `W_AddFile` [DOOM w_wad.c:141], `W_CheckNumForName` [DOOM w_wad.c:351], `W_CacheLumpName` [DOOM w_wad.c:508]. | `wad.c` |
| `doomdata.h` | "all external data is defined here". The map lump order `ML_LABEL` ... `ML_REJECT` [DOOM doomdata.h:45-54] and every map record struct. | `map.h`, `map.c`; Appendix 3 |
| `p_setup.c` | "Do all the WAD I/O, get map description, set up initial state and misc. LUTs." `P_LoadVertexes` [DOOM p_setup.c:122], `P_LoadSegs` [DOOM p_setup.c:159], `P_LoadSubsectors` [DOOM p_setup.c:202], `P_LoadSectors` [DOOM p_setup.c:231], `P_LoadNodes` [DOOM p_setup.c:264], `P_LoadThings` [DOOM p_setup.c:301], `P_LoadLineDefs` [DOOM p_setup.c:357], `P_LoadSideDefs` [DOOM p_setup.c:438], `P_LoadBlockMap` [DOOM p_setup.c:469], `P_GroupLines` [DOOM p_setup.c:499], `P_SetupLevel` [DOOM p_setup.c:584]. | `map.c` (Chapter 8) |
| `r_defs.h` | "Refresh/rendering module, shared data struct definitions." Patch, post and column layouts. | `gfx.h`; Appendix 4 |
| `r_data.c` | "Preparation of data for rendering, generation of lookups, caching, retrieval by name." `R_GetColumn` [DOOM r_data.c:383], `R_InitTextures` [DOOM r_data.c:411], `R_InitFlats` [DOOM r_data.c:581], `R_InitColormaps` [DOOM r_data.c:633], `R_InitData` [DOOM r_data.c:654]. | `gfx.c` (Chapters 5-6) |
| `r_data.h` | "Refresh module, data I/O, caching, retrieval of graphics by name." | `gfx.h` |
| `d_textur.h` | "Typedefs related to to textures etc." | `gfx.h` |
| `v_video.c` | "Functions to draw patches (by post) directly to screen." `V_DrawPatch` [DOOM v_video.c:204]. | `hud.c`, patch decoding |
| `v_video.h` | "Gamma correction LUT. Functions to draw patches (by post) directly to screen." | - |
| `doomtype.h` | "Simple basic typedefs". | - |
| `m_swap.c`, `m_swap.h` | "Endianess handling, swapping 16bit and 32bit." | `wad_i16`, `wad_i32` (little-endian reads) |

#### Things and their behaviour

| File | Says | kDOOM |
| --- | --- | --- |
| `info.c` | "Thing frame/state LUT, generated by multigen utilitiy." `sprnames` [DOOM info.c:40], `states` [DOOM info.c:135], `mobjinfo` [DOOM info.c:1106]. | `info.c` (Chapter 10); Appendix 6 |
| `info.h` | Same description; the enums for sprites, states and thing types. | `info.h` |
| `d_think.h` | "MapObj data. Map Objects or mobjs are actors, entities, thinker..." | `mobj.h` |
| `p_mobj.h` | "Map Objects, MObj, definition and handling." `mobj_t` ends at [DOOM p_mobj.h:286]. | `mobj.h` (Chapter 11) |
| `p_mobj.c` | "Moving object handling. Spawn functions." `P_XYMovement` [DOOM p_mobj.c:114], `P_SpawnMobj` [DOOM p_mobj.c:480]. | `mobj.c` (Chapters 12-13) |
| `p_map.c` | "Movement, collision handling. Shooting and aiming." `P_TryMove` [DOOM p_map.c:451], `P_SlideMove` [DOOM p_map.c:695], `P_LineAttack` [DOOM p_map.c:1063]. | `mobj.c` (Chapters 13-14) |
| `p_maputl.c` | "Movement/collision utility functions ... BLOCKMAP Iterator functions". | `map.c` geometry helpers (Chapter 9) |
| `p_sight.c` | "LineOfSight/Visibility checks, uses REJECT Lookup Table." `P_CheckSight` [DOOM p_sight.c:300]. | `mobj.c` sight (Chapter 14) |
| `p_enemy.c` | "Enemy thinking, AI. Action Pointer Functions that are associated with states/frames." `A_Look` [DOOM p_enemy.c:604], `A_Chase` [DOOM p_enemy.c:672]. | `mobj.c` AI (Chapter 15) |
| `p_inter.c` | "Handling interactions (i.e., collisions)." `P_TouchSpecialThing` [DOOM p_inter.c:339], `P_DamageMobj` [DOOM p_inter.c:775]. | `player.c` pickups, `mobj.c` damage (Chapters 14, 19) |
| `p_inter.h` | `P_GivePower` [DOOM p_inter.h:32]. | `player.c` |
| `m_random.c` | "Random number LUT." `rndtable` [DOOM m_random.c:31], `P_Random` [DOOM m_random.c:57], `M_Random` [DOOM m_random.c:63]. | kDOOM uses C's `rand` instead |
| `m_random.h` | `M_Random` [DOOM m_random.h:33]. | - |

#### The player and weapons

| File | Says | kDOOM |
| --- | --- | --- |
| `d_player.h` | `player_t` ends at [DOOM d_player.h:166]. | `player.h` (Chapter 16) |
| `d_ticcmd.h` | The tick command sent each tic. | `ticcmd_t` in `player.h` |
| `d_event.h` | `event_t` ends at [DOOM d_event.h:50]. | - |
| `d_items.h` | "Items: key cards, artifacts, weapon, ammunition." | `player.c` |
| `d_items.c` | `weaponinfo` [DOOM d_items.c:47]. | `player.c` weapon table (Chapter 18) |
| `p_user.c` | "Player related stuff. Bobbing POV/weapon, movement. Pending weapon." `P_MovePlayer` [DOOM p_user.c:148], `P_PlayerThink` [DOOM p_user.c:236]. | `player.c` (Chapter 17) |
| `p_pspr.c` | "Weapon sprite animation, weapon objects. Action functions for weapons." `P_FireWeapon` [DOOM p_pspr.c:246]. | `player.c` (Chapter 18) |
| `p_pspr.h` | "Sprite animation." | `player.h` |

#### Line specials and sector effects

| File | Says | kDOOM |
| --- | --- | --- |
| `p_spec.c` | "Implements special effects: Texture animation, height or lighting changes according to adjacent sectors ... Line Tag handling. Line and Sector triggers." `animdefs` [DOOM p_spec.c:101], `P_CrossSpecialLine` [DOOM p_spec.c:492], `P_UpdateSpecials` [DOOM p_spec.c:1083], `P_SpawnSpecials` [DOOM p_spec.c:1239]. | `spec.c` (Chapters 20, 23, 24), `gfx.c` animations (Chapter 6); Appendix 5 |
| `p_spec.h` | Same description; the special enums. | `spec.h` |
| `p_doors.c` | "Door animation code (opening/closing)". `EV_DoDoor` [DOOM p_doors.c:264]. | `spec.c` (Chapter 21) |
| `p_plats.c` | "Plats (i.e. elevator platforms) code, raising/lowering." `EV_DoPlat` [DOOM p_plats.c:139]. | `spec.c` (Chapter 21) |
| `p_floor.c` | "Floor animation: raising stairs." `EV_DoFloor` [DOOM p_floor.c:260]. | `spec.c` (Chapter 22) |
| `p_ceilng.c` | "Ceiling aninmation (lowering, crushing, raising)". `EV_DoCeiling` [DOOM p_ceilng.c:172]. | `spec.c` (Chapter 22) |
| `p_lights.c` | "Handle Sector base lighting effects." `P_SpawnLightFlash` [DOOM p_lights.c:124]. | `spec.c` (Chapter 23) |
| `p_switch.c` | "Switches, buttons. Two-state animation. Exits." `alphSwitchList` [DOOM p_switch.c:48], `P_UseSpecialLine` [DOOM p_switch.c:276]. | `spec.c` (Chapter 24), `gfx.c` switches (Chapter 6) |
| `p_telept.c` | "Teleportation." `EV_Teleport` [DOOM p_telept.c:48]. | `spec.c` (Chapter 24) |
| `p_tick.c`, `p_tick.h` | "Thinker, Ticker." | the per-tick update order (Chapter 33) |
| `p_local.h` | "Play functions, animation, global header." Movement constants. | `mobj.h`, `player.h` |

#### The renderer

| File | Says | kDOOM |
| --- | --- | --- |
| `r_main.c` | "Rendering main loop and setup functions, utility functions (BSP, geometry, trigonometry)." `R_PointInSubsector` [DOOM r_main.c:801], `R_RenderPlayerView` [DOOM r_main.c:870]. | `render.c` (Chapter 26), `map.c` point lookup (Chapter 9) |
| `r_bsp.c` | "BSP traversal, handling of LineSegs for rendering." `R_RenderBSPNode` [DOOM r_bsp.c:552]. | `render.c` (Chapter 28) |
| `r_segs.c` | "All the clipping: columns, horizontal spans, sky columns." `R_StoreWallRange` [DOOM r_segs.c:375]. | `render.c` (Chapter 28) |
| `r_plane.c` | "drawing the floors and ceilings, while maintaining a per column clipping list only. Moreover, the sky areas have to be determined." `R_MapPlane` [DOOM r_plane.c:121], `R_DrawPlanes` [DOOM r_plane.c:367]. | `render.c` (Chapter 29) |
| `r_draw.c` | "The actual span/column drawing functions." `R_DrawColumn` [DOOM r_draw.c:105], `R_DrawSpan` [DOOM r_draw.c:520]. | `render.c` (Chapter 27) |
| `r_things.c` | "Refresh of things, i.e. objects represented by sprites." `R_InstallSpriteLump` [DOOM r_things.c:106], `R_InitSpriteDefs` [DOOM r_things.c:177], `R_DrawMaskedColumn` [DOOM r_things.c:351], `R_DrawMasked` [DOOM r_things.c:958]. | `render.c` (Chapter 30), `gfx.c` sprite lookup (Chapter 6) |
| `r_sky.c` | "Sky rendering. The DOOM sky is a texture map like any wall, wrapping around. A 1024 columns equal 360 degrees." `R_InitSkyMap` [DOOM r_sky.c:57]. | `render.c` sky (Chapter 29) |
| `r_local.h`, `r_state.h`, `r_bsp.h`, `r_segs.h`, `r_plane.h`, `r_draw.h`, `r_things.h`, `r_sky.h`, `r_main.h` | Headers of the refresh module. | `render.h` |
| `tables.c`, `tables.h` | "Lookup tables." `finesine` [DOOM tables.c:584]. | kDOOM uses `sinf` and `cosf` instead |
| `m_fixed.c`, `m_fixed.h` | "Fixed point arithemtics". `FRACBITS` [DOOM m_fixed.h:35], `fixed_t` [DOOM m_fixed.h:38], `FixedMul` [DOOM m_fixed.c:44]. | kDOOM uses `float`; the book converts fixed-point values by dividing by 65536 |
| `m_bbox.c`, `m_bbox.h` | Bounding boxes. | node bounding boxes (Chapter 9) |

#### Sound, status bar, automap, game flow

| File | Says | kDOOM |
| --- | --- | --- |
| `sounds.c`, `sounds.h` | "Created by a sound utility." `S_music` [DOOM sounds.c:37], `S_sfx` [DOOM sounds.c:114]. | `sound.c` names (Chapter 25) |
| `s_sound.c` | `S_StartSound` [DOOM s_sound.c:398]. | `sound.c` (Chapter 25) |
| `s_sound.h`, `i_sound.c`, `i_sound.h` | "The not so system specific sound interface"; "System interface for sound." | `sound.c` |
| `st_stuff.c` | "Status bar code. Does the face/direction indicator animatin. Does palette indicators as well (red pain/berserk, bright pickup)". `ST_Drawer` [DOOM st_stuff.c:1108]. | `hud.c` (Chapter 32) |
| `st_lib.c`, `st_lib.h`, `st_stuff.h` | "The status bar widget code." | `hud.c` |
| `am_map.c` | "the automap code". `AM_Drawer` [DOOM am_map.c:1332]. | `automap.c` (Chapter 31) |
| `am_map.h` | "AutoMap module." | `automap.h` |
| `g_game.c` | `G_DoLoadLevel` [DOOM g_game.c:445], `G_Ticker` [DOOM g_game.c:605], `G_ExitLevel` [DOOM g_game.c:1002], `G_DoCompleted` [DOOM g_game.c:1020]. | `game.c` (Chapter 33) |
| `g_game.h` | "Duh." | `game.h` |
| `d_main.c` | "DOOM main program (D_DoomMain) and game loop (D_DoomLoop), plus functions to determine game mode (shareware, registered), parse command line parameters". `IdentifyVersion` [DOOM d_main.c:563], `D_DoomMain` [DOOM d_main.c:796]. | `main.c` IWAD search and `-file` (Chapter 34) |
| `m_argv.c` | `M_CheckParm` [DOOM m_argv.c:41]. | `main.c` `has_arg`, `arg_int` |
| `doomdef.h` | "key definitions, lots of other stuff." `TICRATE` is 35 [DOOM doomdef.h:122]. | `game.h` `TICRATE` |
| `doomdef.c`, `doomstat.c`, `doomstat.h` | Global defines and game state variables. | - |
| `i_system.c` | `I_GetTime` [DOOM i_system.c:88]. | `main.c` timing uses `GetFrameTime` instead |

#### Not used by the book

| Files | Says |
| --- | --- |
| `d_net.c`, `d_net.h`, `i_net.c`, `i_net.h` | Network play. `I_InitNetwork` [DOOM i_net.c:244]. |
| `i_main.c` | "Main program, simply calls D_DoomMain high level loop." |
| `i_video.c`, `i_video.h` | "DOOM graphics stuff for X11, UNIX." raylib replaces it. |
| `i_system.h`, `d_main.h` | System interfaces. |
| `f_finale.c`, `f_finale.h` | "Game completion, final screen animation." |
| `f_wipe.c`, `f_wipe.h` | "Mission begin melt/wipe screen special effect." |
| `wi_stuff.c`, `wi_stuff.h` | "Intermission screens." |
| `hu_lib.c`, `hu_lib.h`, `hu_stuff.c`, `hu_stuff.h` | "heads-up text and input code"; "Heads-up displays". |
| `m_menu.c`, `m_menu.h` | "DOOM selection menu, options, episode etc." |
| `m_misc.c`, `m_misc.h` | "Main loop menu stuff. Default Config File. PCX Screenshots." |
| `m_cheat.c`, `m_cheat.h` | "Cheat sequence checking." |
| `p_saveg.c`, `p_saveg.h` | "Archiving: SaveGame I/O." |
| `z_zone.c`, `z_zone.h` | "Zone Memory Allocation." `Z_Init` [DOOM z_zone.c:93]. kDOOM uses `malloc`. |
| `dstrings.c`, `dstrings.h`, `d_englsh.h`, `d_french.h` | Printed strings and translations. |

---

## 5. Other sources

| Source | Key | What the book uses it for |
| --- | --- | --- |
| `TUTORIAL.md` in this project | - | a map editor setup, OTEX, the linedef action summary (section 11.1) and troubleshooting (section 12). |
| `OTEX_1.1.TXT` | `[OTEX]` | The OTEX license, quoted in `TUTORIAL.md` section 3.2 and in [Appendix 14 - Credits](appendix-14-credits.md). |
| a map editor configurations | `[the editor]` | The test parameters `-iwad "%WP" -skill "%S" -file "%AP" "%F" -warp %L1 %L2 %NM` that kDOOM's command line accepts. |
| GCC and GNU Make manuals | - | Compiler flags (`-std=c11`, `-Wall`, `-g`, `-O0`) and Make syntax (`:=`, `?=`, `$(wildcard)`). The book states only behaviour it has run and shown. |
| `wad/doom1.wad` | - | The real bytes every worked example decodes. |

---

## 6. When a source and kDOOM differ

kDOOM is not a port. Where it deliberately does something different from the id
source, the book says so, cites the id line, and cites the kDOOM line. Examples:
floating point instead of `fixed_t`; C's `rand` instead of `rndtable`; `malloc`
instead of the zone allocator; raylib instead of `i_video.c` and `i_sound.c`; no
limit on the number of lumps, textures or visplanes.

> **Next:** [Appendix 13 - Exercises Index](appendix-13-exercises-index.md)
