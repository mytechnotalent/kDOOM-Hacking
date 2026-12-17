# Appendix 6 - Thing Types

> **Part of:** the appendices, after [Appendix 5 - Linedef Specials](appendix-05-linedef-specials.md)
>
> **Purpose:** list every thing type defined in `src/info.c`, with its DoomEd number, sprite, flags, health, speed and size, and whether the shareware `doom1.wad` contains its sprite.

## What a thing type is

A **thing** is anything placed on a map that is not a wall or floor: the player
start, monsters, weapons, ammo, keys, lamps, corpses. Each THINGS record in a map
(Appendix 3) stores a **type** number. Map editors call it the **DoomEd number**
because id Software's own editor, DoomEd, used it; the original table stores it in
the `doomednum` field of every `mobjinfo` entry, for example the zombieman's
`3004,		// doomednum` `[DOOM info.c:1135]`.

kDOOM keeps one table of `info_t` records, `infos`, in `src/info.c` lines 56-174.
`info_find` looks a type up by number `[kDOOM src/info.c:176]`:

```c
const info_t *info_find(int type) {
  for (size_t i = 0; i < sizeof(infos) / sizeof(infos[0]); ++i)
    if (infos[i].type == type)
      return &infos[i];
  return NULL;
}
```

`mobj_spawn` only creates an object when `info_find` returns a record
(`mobj_t *mo = in ? free_slot() : NULL;` `[kDOOM src/mobj.c:801]`), so a type that is
not in the table is silently skipped. The original stops with an error instead
(`I_Error ("P_SpawnMapThing: Unknown type %i at (%i, %i)",` `[DOOM p_mobj.c:758]`).

## The fields

The record is declared in `src/info.h` lines 75-89. The columns of the big table
below come from these fields:

| Column | Field | Meaning |
| --- | --- | --- |
| DoomEd | `type` | The number in the THINGS record. Negative numbers are kDOOM's internal types (projectiles and effects) that never appear in a map: `T_PUFF = -1` to `T_FATB = -12` `[kDOOM src/info.h:92]`. |
| Sprite | `spr` | The 4-letter sprite name. The renderer adds a frame letter and a rotation digit (Appendix 4). |
| Flags | `flags` | `MF_` bits, below. |
| Health | `health` | Starting hit points. 0 for things that cannot be hurt. |
| Speed | `speed` | Map units per tic. |
| Radius, Height | `radius`, `height` | The collision box: a square `2 * radius` wide and `height` tall. |

The flags are defined in `src/info.h` lines 38-56:

| Flag | Value | Meaning (the comment in `info.h`) |
| --- | ---: | --- |
| `MF_SOLID` | 1 | Blocks movement. |
| `MF_SHOOTABLE` | 2 | Can be damaged. |
| `MF_SPECIAL` | 4 | Can be picked up. |
| `MF_MISSILE` | 8 | Flying projectile. |
| `MF_COUNTKILL` | 16 | Counts as a monster. |
| `MF_FLOAT` | 32 | Flies (no gravity, moves toward the target's height). |
| `MF_HANG` | 64 | Spawns hanging from the ceiling. |
| `MF_EXPLODE` | 128 | Deals radius damage when it dies. |
| `MF_REFIRE` | 256 | Keeps attacking while the target is visible. |
| `MF_SHADOW` | 512 | Partially invisible: drawn as fuzz, makes attackers miss. |

Most rows are written with a macro that fills in the fixed fields
(`src/info.c` lines 32-53):

- `MON(...)` - a monster. Its flags are `MON_F | (fl)`, and
  `#define MON_F (MF_SOLID | MF_SHOOTABLE | MF_COUNTKILL)` `[kDOOM src/info.c:34]`.
  In the table, `MON_F` stands for those three bits.
- `PRJ(...)` - a projectile: health 1, radius 6, height 8, flags `MF_MISSILE | (fl)`
  `[kDOOM src/info.c:43]`.
- `DEC(t, s, a, r, h, fl)` - a decoration or item with the given radius, height and
  flags, health 0, speed 0 `[kDOOM src/info.c:47]`.
- `ITEM(t, s, a)` - `DEC(t, s, a, 20, 16, MF_SPECIAL)` `[kDOOM src/info.c:51]`.
- `SOLID(t, s, a)` - `DEC(t, s, a, 16, 16, MF_SOLID)` `[kDOOM src/info.c:53]`.

Two rows are written out in full: the player (line 57) and the barrel (line 126).

## Things that are not in the table

Some map thing types have no `infos` row on purpose:

- **2, 3, 4** (player 2-4 starts) and **11** (deathmatch start). kDOOM is single
  player. The original records them in `P_SpawnMapThing` (`if (mthing->type == 11)`
  `[DOOM p_mobj.c:718]`, `if (mthing->type <= 4)` `[DOOM p_mobj.c:729]`).
  In kDOOM, only type 1 is special: `spawn_thing` calls `player_spawn` for
  `T_PLAYER` `[kDOOM src/game.c:67]`.
- **14** (teleport destination, `MT_TELEPORTMAN` `[DOOM info.c:2175]`). It is never
  spawned. The teleport action searches the map's raw thing list for type 14
  (`g_map.things[i].type == 14` `[kDOOM src/spec.c:976]`).
- **87, 89** (`MT_BOSSTARGET` `[DOOM info.c:1811]`, `MT_BOSSSPIT`
  `[DOOM info.c:1785]`) and **79, 80, 81** (`MT_MISC84` to `MT_MISC86`,
  `[DOOM info.c:4593]`-`[DOOM info.c:4645]`). These have no kDOOM row, so
  `mobj_spawn` skips them.

## Which things the shareware WAD can show

`doom1.wad` is the shareware IWAD: it holds only episode 1, and only the pictures
episode 1 needs. A thing whose sprite is missing from the WAD can still be placed on
a map, and kDOOM still runs its logic, but nothing is drawn: `gfx_patch` returns
`NULL` for a missing lump `[kDOOM src/gfx.c:473]`, and `add_sprite` only queues a
sprite when it got a picture (`if (p)` `[kDOOM src/render.c:2236]`).

Sprites are the lumps between the `S_START` and `S_END` markers. The original finds
them with `firstspritelump = W_GetNumForName ("S_START") + 1;` and
`lastspritelump = W_GetNumForName ("S_END") - 1;` `[DOOM r_data.c:608]`,
`[DOOM r_data.c:609]`. A sprite lump name is the 4-letter sprite, a frame letter and
a rotation digit, optionally followed by a second frame letter and rotation for the
mirrored view (Appendix 4); `TROOA2A8` is frame A of `TROO` seen from rotation 2,
and mirrored for rotation 8. (kDOOM's own search does not look at the markers: it
scans every lump name from the last to the first, `sprite_search`
`[kDOOM src/gfx.c:423]`.)

### The checker script

This Python script reads a WAD's header and directory (Appendix 2), walks the lumps
between `S_START` and `S_END`, and prints every sprite prefix it finds. If you give
it extra names such as `SKULA`, it also says whether that sprite and frame letter
exist, counting the mirrored half of 8-character names.

```python
# sprites.py - list the sprite name prefixes stored in a WAD.
# Usage: python sprites.py wad/doom1.wad
import struct
import sys

data = open(sys.argv[1], "rb").read()
kind, count, offset = struct.unpack_from("<4sii", data, 0)
names = []
for i in range(count):
    pos, size, name = struct.unpack_from("<ii8s", data, offset + 16 * i)
    names.append(name.rstrip(b"\0").decode("ascii"))
inside = False
prefixes = set()
frames = set()
for name in names:
    if name in ("S_START", "SS_START"):
        inside = True
    elif name in ("S_END", "SS_END"):
        inside = False
    elif inside:
        prefixes.add(name[:4])
        frames.add(name[:5])
        if len(name) == 8:
            frames.add(name[:4] + name[6])
print(kind.decode("ascii"), count, "lumps,", len(prefixes), "sprite prefixes")
print(" ".join(sorted(prefixes)))
if len(sys.argv) > 2:
    for want in sys.argv[2:]:
        print(want, "yes" if want in frames else "no")
```

How it works, line by line in short:

- `struct.unpack_from("<4sii", data, 0)` reads the 12-byte header: 4 characters
  (`IWAD` or `PWAD`), then two little-endian 32-bit integers, the number of lumps and
  the offset of the directory. `<` means little-endian, `4s` is 4 bytes, `i` is a
  4-byte signed integer.
- Each directory entry is 16 bytes: `<ii8s` is the lump's file position, its size
  and its 8-byte name padded with zero bytes, which `rstrip(b"\0")` removes.
- The loop sets `inside` between the markers (also accepting the `SS_START` and
  `SS_END` spellings some PWADs use) and records the first four characters
  (`name[:4]`) of every lump inside.
- `name[:5]` is sprite plus frame letter; for an 8-character name, `name[4:6]` is
  one frame and rotation and `name[6:8]` the mirrored one, so `name[:4] + name[6]`
  is the mirrored frame.

Save it outside the `wad` folder and run it from the project folder:

```sh
python sprites.py wad/doom1.wad SKULA TROOA PLAYW
```

Real output with the `doom1.wad` that ships with kDOOM:

```
IWAD 1264 lumps, 61 sprite prefixes
AMMO APBX APLS ARM1 ARM2 BAL1 BAL2 BAL7 BAR1 BEXP BKEY BLUD BON1 BON2 BOSF BOSS BPAK BROK CAND CBRA CHGF CHGG CLIP COLU CSAW ELEC IFOG LAUN MANF MEDI MGUN MISF MISG MISL PINS PISF PISG PLAY PMAP POL5 POSS PUFF PUNG PVIS RKEY ROCK SARG SAWG SBOX SHEL SHOT SHTF SHTG SOUL SPOS STIM SUIT TFOG TRED TROO YKEY
SKULA no
TROOA yes
PLAYW yes
```

So the shareware WAD has the imp (`TROO`) but not the lost soul (`SKUL`). Some
prefixes in the list are not thing sprites at all: `PISG`, `SHTG`, `CHGG`, `SAWG`,
`PUNG` and `MISG` are the weapons held in front of the view, and `PISF`, `SHTF`,
`CHGF`, `MISF` their muzzle flashes.

The last column of the table below was produced the same way, by checking the
thing's sprite with the first frame letter of its spawn sequence (for example
`PLAYW` for the bloody mess, type 10, whose spawn frames are `"W"`).

## Every thing type

The rows are in the order of `src/info.c`. "Original" is the `doomednum` line of the
`mobjinfo` entry with the same number in id Software's `info.c`; internal kDOOM types
have no DoomEd number, so the column shows `-`. The common names are the names map
editors show; the source code itself has no names, only the `MT_` identifiers.

| DoomEd | `src/info.c` line | Original `mobjinfo` entry | Common name | Sprite | Flags | Health | Speed | Radius | Height | doom1.wad |
| --- | --- | --- | --- | --- | --- | ---: | ---: | ---: | ---: | --- |
| 1 (`T_PLAYER`) | 57 | [DOOM info.c:1109] `MT_PLAYER` (doomednum -1) | Player 1 start | `PLAY` | `MF_SOLID \| MF_SHOOTABLE` | 100 | 0 | 16 | 56 | yes |
| 3004 | 60 | [DOOM info.c:1135] `MT_POSSESSED` | Zombieman | `POSS` | `MON_F` | 20 | 2 | 20 | 56 | yes |
| 9 | 62 | [DOOM info.c:1161] `MT_SHOTGUY` | Shotgun guy | `SPOS` | `MON_F` | 30 | 2 | 20 | 56 | yes |
| 65 | 64 | [DOOM info.c:1369] `MT_CHAINGUY` | Heavy weapon dude (chaingunner) | `CPOS` | `MON_F \| MF_REFIRE` | 70 | 2 | 20 | 56 | no |
| 84 | 67 | [DOOM info.c:1707] `MT_WOLFSS` | Wolfenstein SS | `SSWV` | `MON_F \| MF_REFIRE` | 50 | 2 | 20 | 56 | no |
| 3001 | 70 | [DOOM info.c:1395] `MT_TROOP` | Imp | `TROO` | `MON_F` | 60 | 2 | 20 | 56 | yes |
| 3002 | 72 | [DOOM info.c:1421] `MT_SERGEANT` | Demon | `SARG` | `MON_F` | 150 | 5 | 30 | 56 | yes |
| 58 | 74 | [DOOM info.c:1447] `MT_SHADOWS` | Spectre | `SARG` | `MON_F \| MF_SHADOW` | 150 | 5 | 30 | 56 | yes |
| 3006 (`T_SKULL`) | 76 | [DOOM info.c:1577] `MT_SKULL` | Lost soul | `SKUL` | `MON_F \| MF_FLOAT` | 100 | 4 | 16 | 56 | no |
| 3005 | 79 | [DOOM info.c:1473] `MT_HEAD` | Cacodemon | `HEAD` | `MON_F \| MF_FLOAT` | 400 | 2.7 | 31 | 56 | no |
| 3003 | 82 | [DOOM info.c:1499] `MT_BRUISER` | Baron of Hell | `BOSS` | `MON_F` | 1000 | 2.7 | 24 | 64 | yes |
| 69 | 85 | [DOOM info.c:1551] `MT_KNIGHT` | Hell knight | `BOS2` | `MON_F` | 500 | 2.7 | 24 | 64 | no |
| 16 | 88 | [DOOM info.c:1655] `MT_CYBORG` | Cyberdemon | `CYBR` | `MON_F` | 4000 | 5.3 | 40 | 110 | no |
| 7 | 91 | [DOOM info.c:1603] `MT_SPIDER` | Spider Mastermind | `SPID` | `MON_F \| MF_REFIRE` | 3000 | 4 | 128 | 100 | no |
| 68 | 94 | [DOOM info.c:1629] `MT_BABY` | Arachnotron | `BSPI` | `MON_F \| MF_REFIRE` | 500 | 4 | 64 | 64 | no |
| 71 | 97 | [DOOM info.c:1681] `MT_PAIN` | Pain elemental | `PAIN` | `MON_F \| MF_FLOAT` | 400 | 2.7 | 31 | 56 | no |
| 66 | 99 | [DOOM info.c:1239] `MT_UNDEAD` | Revenant | `SKEL` | `MON_F` | 300 | 5 | 20 | 56 | no |
| 67 | 101 | [DOOM info.c:1317] `MT_FATSO` | Mancubus | `FATT` | `MON_F` | 600 | 2 | 48 | 64 | no |
| 64 | 104 | [DOOM info.c:1187] `MT_VILE` | Arch-vile | `VILE` | `MON_F` | 700 | 7.5 | 20 | 56 | no |
| 72 | 107 | [DOOM info.c:1733] `MT_KEEN` | Commander Keen | `KEEN` | `MON_F \| MF_HANG` | 100 | 0 | 16 | 72 | no |
| 88 | 109 | [DOOM info.c:1759] `MT_BOSSBRAIN` | Icon of Sin brain | `BBRN` | `MON_F` | 250 | 0 | 16 | 16 | no |
| `T_BAL1` | 111 | - | Imp fireball | `BAL1` | `MF_MISSILE` | 1 | 10 | 6 | 8 | yes |
| `T_BAL2` | 112 | - | Cacodemon fireball | `BAL2` | `MF_MISSILE` | 1 | 10 | 6 | 8 | yes |
| `T_BAL7` | 113 | - | Baron / Hell knight fireball | `BAL7` | `MF_MISSILE` | 1 | 15 | 6 | 8 | yes |
| `T_ROCKET` | 114 | - | Rocket | `MISL` | `MF_MISSILE \| MF_EXPLODE` | 1 | 20 | 6 | 8 | yes |
| `T_PLASMA` | 116 | - | Plasma ball | `PLSS` | `MF_MISSILE` | 1 | 25 | 6 | 8 | no |
| `T_BFG` | 118 | - | BFG ball | `BFS1` | `MF_MISSILE \| MF_EXPLODE` | 1 | 25 | 6 | 8 | no |
| `T_APLS` | 120 | - | Arachnotron plasma | `APLS` | `MF_MISSILE` | 1 | 25 | 6 | 8 | yes |
| `T_MANF` | 121 | - | Mancubus fireball | `MANF` | `MF_MISSILE` | 1 | 20 | 6 | 8 | yes |
| `T_FATB` | 122 | - | Revenant missile | `FATB` | `MF_MISSILE` | 1 | 10 | 6 | 8 | no |
| `T_PUFF` | 123 | - | Bullet puff | `PUFF` | `0` | 0 | 0 | 1 | 1 | yes |
| `T_BLOOD` | 124 | - | Blood | `BLUD` | `0` | 0 | 0 | 1 | 1 | yes |
| `T_TFOG` | 125 | - | Teleport fog | `TFOG` | `0` | 0 | 0 | 1 | 1 | yes |
| 2035 | 126 | [DOOM info.c:1889] `MT_BARREL` | Explosive barrel | `BAR1` | `MF_SOLID \| MF_SHOOTABLE \| MF_EXPLODE` | 20 | 0 | 10 | 42 | yes |
| 2001 | 129 | [DOOM info.c:3111] `MT_SHOTGUN` | Shotgun | `SHOT` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 82 | 129 | [DOOM info.c:3137] `MT_SUPERSHOTGUN` | Super shotgun | `SGN2` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 2002 | 129 | [DOOM info.c:3007] `MT_CHAINGUN` | Chaingun | `MGUN` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2003 | 130 | [DOOM info.c:3059] `MT_MISC27` | Rocket launcher | `LAUN` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2004 | 130 | [DOOM info.c:3085] `MT_MISC28` | Plasma gun | `PLAS` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 2005 | 130 | [DOOM info.c:3033] `MT_MISC26` | Chainsaw | `CSAW` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2006 | 131 | [DOOM info.c:2981] `MT_MISC25` | BFG 9000 | `BFUG` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 2007 | 131 | [DOOM info.c:2747] `MT_CLIP` | Clip | `CLIP` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2048 | 131 | [DOOM info.c:2773] `MT_MISC17` | Box of bullets | `AMMO` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2008 | 132 | [DOOM info.c:2903] `MT_MISC22` | 4 shells | `SHEL` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2049 | 132 | [DOOM info.c:2929] `MT_MISC23` | Box of shells | `SBOX` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2010 | 132 | [DOOM info.c:2799] `MT_MISC18` | Rocket | `ROCK` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2046 | 133 | [DOOM info.c:2825] `MT_MISC19` | Box of rockets | `BROK` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2047 | 133 | [DOOM info.c:2851] `MT_MISC20` | Cell | `CELL` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 17 | 133 | [DOOM info.c:2877] `MT_MISC21` | Cell pack | `CELP` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 8 | 134 | [DOOM info.c:2955] `MT_MISC24` | Backpack | `BPAK` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2011 | 134 | [DOOM info.c:2487] `MT_MISC10` | Stimpack | `STIM` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2012 | 134 | [DOOM info.c:2513] `MT_MISC11` | Medikit | `MEDI` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2014 | 135 | [DOOM info.c:2279] `MT_MISC2` | Health bonus | `BON1` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2015 | 135 | [DOOM info.c:2305] `MT_MISC3` | Armor bonus | `BON2` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2018 | 136 | [DOOM info.c:2227] `MT_MISC0` | Green armor | `ARM1` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2019 | 136 | [DOOM info.c:2253] `MT_MISC1` | Blue armor | `ARM2` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 83 | 137 | [DOOM info.c:2721] `MT_MEGA` | Megasphere | `MEGA` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 2013 | 137 | [DOOM info.c:2539] `MT_MISC12` | Soulsphere | `SOUL` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2022 | 138 | [DOOM info.c:2565] `MT_INV` | Invulnerability | `PINV` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 2023 | 138 | [DOOM info.c:2591] `MT_MISC13` | Berserk | `PSTR` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 2024 | 139 | [DOOM info.c:2617] `MT_INS` | Partial invisibility | `PINS` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2025 | 139 | [DOOM info.c:2643] `MT_MISC14` | Radiation suit | `SUIT` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2026 | 140 | [DOOM info.c:2669] `MT_MISC15` | Computer area map | `PMAP` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 2045 | 140 | [DOOM info.c:2695] `MT_MISC16` | Light amplification visor | `PVIS` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 5 | 141 | [DOOM info.c:2331] `MT_MISC4` | Blue keycard | `BKEY` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 6 | 141 | [DOOM info.c:2383] `MT_MISC6` | Yellow keycard | `YKEY` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 13 | 141 | [DOOM info.c:2357] `MT_MISC5` | Red keycard | `RKEY` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | yes |
| 38 | 142 | [DOOM info.c:2435] `MT_MISC8` | Red skull key | `RSKU` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 39 | 142 | [DOOM info.c:2409] `MT_MISC7` | Yellow skull key | `YSKU` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 40 | 142 | [DOOM info.c:2461] `MT_MISC9` | Blue skull key | `BSKU` | `MF_SPECIAL` | 0 | 0 | 20 | 16 | no |
| 70 | 143 | [DOOM info.c:4411] `MT_MISC77` | Burning barrel | `FCAN` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 48 | 143 | [DOOM info.c:3657] `MT_MISC48` | Tall techno column | `ELEC` | `MF_SOLID` | 0 | 0 | 16 | 16 | yes |
| 30 | 143 | [DOOM info.c:3241] `MT_MISC32` | Tall green pillar | `COL1` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 31 | 144 | [DOOM info.c:3267] `MT_MISC33` | Short green pillar | `COL2` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 32 | 144 | [DOOM info.c:3293] `MT_MISC34` | Tall red pillar | `COL3` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 33 | 144 | [DOOM info.c:3319] `MT_MISC35` | Short red pillar | `COL4` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 36 | 145 | [DOOM info.c:3371] `MT_MISC37` | Short green pillar with heart | `COL5` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 37 | 145 | [DOOM info.c:3345] `MT_MISC36` | Short red pillar with skull | `COL6` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 47 | 145 | [DOOM info.c:3631] `MT_MISC47` | Stalagmite | `SMIT` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 43 | 146 | [DOOM info.c:3449] `MT_MISC40` | Burnt tree | `TRE1` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 54 | 146 | [DOOM info.c:4385] `MT_MISC76` | Large brown tree | `TRE2` | `MF_SOLID` | 0 | 0 | 32 | 16 | no |
| 2028 | 147 | [DOOM info.c:3215] `MT_MISC31` | Floor lamp | `COLU` | `MF_SOLID` | 0 | 0 | 16 | 16 | yes |
| 35 | 147 | [DOOM info.c:3709] `MT_MISC50` | Candelabra | `CBRA` | `MF_SOLID` | 0 | 0 | 16 | 16 | yes |
| 44 | 148 | [DOOM info.c:3475] `MT_MISC41` | Tall blue torch | `TBLU` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 45 | 148 | [DOOM info.c:3501] `MT_MISC42` | Tall green torch | `TGRN` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 46 | 149 | [DOOM info.c:3527] `MT_MISC43` | Tall red torch | `TRED` | `MF_SOLID` | 0 | 0 | 16 | 16 | yes |
| 55 | 149 | [DOOM info.c:3553] `MT_MISC44` | Short blue torch | `SMBT` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 56 | 150 | [DOOM info.c:3579] `MT_MISC45` | Short green torch | `SMGT` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 57 | 150 | [DOOM info.c:3605] `MT_MISC46` | Short red torch | `SMRT` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 85 | 151 | [DOOM info.c:3163] `MT_MISC29` | Tall techno floor lamp | `TLMP` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 86 | 151 | [DOOM info.c:3189] `MT_MISC30` | Short techno floor lamp | `TLP2` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 41 | 152 | [DOOM info.c:3397] `MT_MISC38` | Evil eye | `CEYE` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 42 | 152 | [DOOM info.c:3423] `MT_MISC39` | Floating skull rock | `FSKU` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 25 | 153 | [DOOM info.c:4333] `MT_MISC74` | Impaled human | `POL1` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 26 | 153 | [DOOM info.c:4359] `MT_MISC75` | Twitching impaled human | `POL6` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 27 | 153 | [DOOM info.c:4281] `MT_MISC72` | Skull on a pole | `POL4` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 28 | 154 | [DOOM info.c:4229] `MT_MISC70` | Five skulls shish kebab | `POL2` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 29 | 154 | [DOOM info.c:4307] `MT_MISC73` | Pile of skulls and candles | `POL3` | `MF_SOLID` | 0 | 0 | 16 | 16 | no |
| 34 | 154 | [DOOM info.c:3683] `MT_MISC49` | Candle | `CAND` | `0` | 0 | 0 | 20 | 16 | yes |
| 24 | 155 | [DOOM info.c:4255] `MT_MISC71` | Pool of blood and flesh | `POL5` | `0` | 0 | 0 | 20 | 16 | yes |
| 10 | 155 | [DOOM info.c:4177] `MT_MISC68` | Bloody mess | `PLAY` | `0` | 0 | 0 | 20 | 16 | yes |
| 12 | 156 | [DOOM info.c:4203] `MT_MISC69` | Bloody mess | `PLAY` | `0` | 0 | 0 | 20 | 16 | yes |
| 15 | 156 | [DOOM info.c:4021] `MT_MISC62` | Dead player | `PLAY` | `0` | 0 | 0 | 20 | 16 | yes |
| 18 | 157 | [DOOM info.c:4047] `MT_MISC63` | Dead zombieman | `POSS` | `0` | 0 | 0 | 20 | 16 | yes |
| 19 | 157 | [DOOM info.c:4151] `MT_MISC67` | Dead shotgun guy | `SPOS` | `0` | 0 | 0 | 20 | 16 | yes |
| 20 | 158 | [DOOM info.c:4125] `MT_MISC66` | Dead imp | `TROO` | `0` | 0 | 0 | 20 | 16 | yes |
| 21 | 158 | [DOOM info.c:4073] `MT_MISC64` | Dead demon | `SARG` | `0` | 0 | 0 | 20 | 16 | yes |
| 22 | 159 | [DOOM info.c:3995] `MT_MISC61` | Dead cacodemon | `HEAD` | `0` | 0 | 0 | 20 | 16 | no |
| 23 | 159 | [DOOM info.c:4099] `MT_MISC65` | Dead lost soul | `SKUL` | `0` | 0 | 0 | 20 | 16 | no |
| 49 | 160 | [DOOM info.c:3735] `MT_MISC51` | Hanging victim, twitching | `GOR1` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 68 | no |
| 50 | 161 | [DOOM info.c:3761] `MT_MISC52` | Hanging victim, arms out | `GOR2` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 84 | no |
| 51 | 162 | [DOOM info.c:3787] `MT_MISC53` | Hanging victim, one-legged | `GOR3` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 84 | no |
| 52 | 163 | [DOOM info.c:3813] `MT_MISC54` | Hanging pair of legs | `GOR4` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 68 | no |
| 53 | 164 | [DOOM info.c:3839] `MT_MISC55` | Hanging leg | `GOR5` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 52 | no |
| 59 | 165 | [DOOM info.c:3865] `MT_MISC56` | Hanging victim, arms out | `GOR2` | `MF_HANG` | 0 | 0 | 20 | 84 | no |
| 60 | 165 | [DOOM info.c:3891] `MT_MISC57` | Hanging pair of legs | `GOR4` | `MF_HANG` | 0 | 0 | 20 | 68 | no |
| 61 | 166 | [DOOM info.c:3917] `MT_MISC58` | Hanging victim, one-legged | `GOR3` | `MF_HANG` | 0 | 0 | 20 | 52 | no |
| 62 | 166 | [DOOM info.c:3943] `MT_MISC59` | Hanging leg | `GOR5` | `MF_HANG` | 0 | 0 | 20 | 52 | no |
| 63 | 167 | [DOOM info.c:3969] `MT_MISC60` | Hanging victim, twitching | `GOR1` | `MF_HANG` | 0 | 0 | 20 | 68 | no |
| 73 | 168 | [DOOM info.c:4437] `MT_MISC78` | Hanging victim, guts removed | `HDB1` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 88 | no |
| 74 | 169 | [DOOM info.c:4463] `MT_MISC79` | Hanging victim, guts and brain removed | `HDB2` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 88 | no |
| 75 | 170 | [DOOM info.c:4489] `MT_MISC80` | Hanging torso, looking down | `HDB3` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 64 | no |
| 76 | 171 | [DOOM info.c:4515] `MT_MISC81` | Hanging torso, open skull | `HDB4` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 64 | no |
| 77 | 172 | [DOOM info.c:4541] `MT_MISC82` | Hanging torso, looking up | `HDB5` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 64 | no |
| 78 | 173 | [DOOM info.c:4567] `MT_MISC83` | Hanging torso, brain removed | `HDB6` | `MF_SOLID \| MF_HANG` | 0 | 0 | 16 | 64 | no |

That is 125 rows: 1 player, 20 monsters, 9 projectiles, 3 effects, 1 barrel, 36
pickups and 55 decorations. 55 rows have their sprite in `doom1.wad`.

## Reading a row

Take the imp, `src/info.c` line 70:

```c
    MON(3001, "TROO", "AB", "ABCD", "EFG", "H", "IJKLM", 60, 2, 20, 56, 200, 0,
```

- `3001` is the DoomEd number; the original imp is `MT_TROOP` with
  `3001,		// doomednum` `[DOOM info.c:1395]`.
- `"TROO"` is the sprite, so its pictures are the lumps `TROOA1`, `TROOB1` and so
  on.
- The five strings are the frame letters of the spawn, chase, attack, pain and death
  sequences (`SEQ_SPAWN` to `SEQ_DEATH`, `[kDOOM src/info.h:65]`).
- `60` health, `2` units per tic, radius `20`, height `56`, pain chance `200` out of
  256, extra flags `0` (so only `MON_F`).

## Notes on a few rows

- **58, the spectre**, is the demon (`SARG` sprite, same numbers) with `MF_SHADOW`
  added, so it is drawn as fuzz.
- **72, Commander Keen** and **88, the Icon of Sin brain** are written with `MON`
  but have speed 0 and `ATK_NONE`; Keen also has `MF_HANG`.
- **15, 18-23** reuse a monster or player sprite with one fixed frame letter: the
  last frame of that monster's death sequence, so they look like corpses. **10** and
  **12** use the player's frame `W`, the last frame of the original's gibbed death
  (`S_PLAY_XDIE9`, frame 22 = `W`, `[DOOM info.c:309]`; type 10 spawns in it,
  `[DOOM info.c:4178]`).
- **59-63** are the same pictures as **49-53** without `MF_SOLID`, so the player can
  walk under them.
- **2035, the barrel**, has health 20 and `MF_EXPLODE`; its death sequence uses the
  separate sprite `BEXP` (the `dspr` field).

> **Next:** [Appendix 7 - C Operator Precedence](appendix-07-c-operator-precedence.md)
