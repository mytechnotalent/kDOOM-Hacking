# Appendix 2 - The WAD Format

> **Part of:** the appendices, after [Appendix 1 - Every raylib Function kDOOM Calls](appendix-01-raylib-functions.md)
>
> **Purpose:** the complete byte layout of a WAD file (header, directory, lump names, lump order and markers), cited from id Software's `w_wad.h` and `w_wad.c`, with the kDOOM function that reads each field.

---

## Words used in this appendix

- **WAD** - one file that holds all the data of a Doom game or mod: maps, pictures,
  sounds, palettes. The name is short for "Where's All the Data?".
- **Lump** - one named piece of data inside a WAD, for example the palette `PLAYPAL` or
  the linedefs of one map. A lump is just a run of bytes; the WAD does not say what kind
  of data it is. Its name and its position in the directory say that.
- **Directory** - the table of contents at the end of a WAD: one 16-byte entry per lump
  giving where the lump starts, how long it is, and its name.
- **Offset** - a position in the file, counted in bytes from the first byte (offset 0).
- **Little-endian** - the byte order Doom uses for numbers: the least significant byte
  comes first. The 4 bytes `f0 04 00 00` mean `0x000004f0` = 1264. Preamble 2 explains
  this in detail. id's source says so directly: "WAD files are stored little endian"
  `[DOOM m_swap.h:33]`.
- **IWAD** - "internal WAD", a complete game (for example `doom1.wad`).
- **PWAD** - "patch WAD", a WAD that adds to or replaces lumps of an IWAD (for example a
  map you made in a map editor).
- **Marker** - a lump with size 0 whose only job is its name and its position, for
  example `E1M1` (start of a map) or `F_START` (start of the flats).

All numbers in a WAD are signed, little-endian integers: `short` is 2 bytes and `int`
is 4 bytes, as the id structures declare them.

---

## The whole file at a glance

```
offset 0                 +-----------------------------+
                         | header (12 bytes)           |
offset 12                +-----------------------------+
                         | lump data, one after        |
                         | another (any order, any     |
                         | size, gaps allowed)         |
offset infotableofs      +-----------------------------+
                         | directory: numlumps entries |
                         | of 16 bytes each            |
end of file              +-----------------------------+
```

The header says how many lumps there are and where the directory is. Each directory
entry says where its lump's bytes are. Nothing else in the file has a fixed place.

---

## The header (12 bytes)

id's declaration `[DOOM w_wad.h:35-42]`:

```c
typedef struct
{
    // Should be "IWAD" or "PWAD".
    char		identification[4];		
    int			numlumps;
    int			infotableofs;
    
} wadinfo_t;
```

| Offset | Size | Type | id field | Meaning | kDOOM reads it in |
|--------|------|------|----------|---------|-------------------|
| 0 | 4 | 4 ASCII chars | `identification` | `IWAD` or `PWAD`, no NUL | `wad_add`, `memcmp(buf + 1, "WAD", 3)` `[kDOOM src/wad.c:120]` |
| 4 | 4 | int32 | `numlumps` | number of directory entries | `wad_add`, `wad_i32(buf + 4)` `[kDOOM src/wad.c:122]`, `[kDOOM src/wad.c:124]` |
| 8 | 4 | int32 | `infotableofs` | offset of the directory | `wad_add`, `wad_i32(buf + 8)` `[kDOOM src/wad.c:122]`, `[kDOOM src/wad.c:124]` |

### Worked example: the header of doom1.wad

`xxd` prints the bytes of a file in hex. The first 16 bytes of the shareware WAD:

```sh
xxd -l 16 wad/doom1.wad
```

Real output:

```
00000000: 4957 4144 f004 0000 b4b7 3f00 0000 001f  IWAD......?.....
```

Byte by byte:

| Offset | Bytes | Decoding | Value |
|--------|-------|----------|-------|
| 0-3 | `49 57 41 44` | ASCII `I` `W` `A` `D` | `"IWAD"` |
| 4-7 | `f0 04 00 00` | `0xf0 + 0x04*256 + 0*65536 + 0*16777216` | 1264 lumps |
| 8-11 | `b4 b7 3f 00` | `0xb4 + 0xb7*256 + 0x3f*65536 + 0` = `180 + 46848 + 4128768` | directory at offset 4175796 |
| 12-15 | `00 00 00 1f` | the first bytes of the first lump (`PLAYPAL`), not part of the header | |

The file is 4196020 bytes long. The directory is `1264 * 16 = 20224` bytes, and
`4175796 + 20224 = 4196020`: the directory ends exactly at the end of the file.

### How id checks the header

`W_AddFile` reads the 12 bytes `[DOOM w_wad.c:184]`, accepts `IWAD`
`[DOOM w_wad.c:185]` or `PWAD` `[DOOM w_wad.c:188]` and otherwise stops the game with
"Wad file %s doesn't have IWAD or PWAD id" `[DOOM w_wad.c:190-191]`. It then converts the
two numbers with `LONG` `[DOOM w_wad.c:196-197]`, seeks to the directory and reads
`numlumps * sizeof(filelump_t)` bytes `[DOOM w_wad.c:198-201]`. `LONG` and `SHORT` do
nothing on a little-endian machine `[DOOM m_swap.h:39-41]`; they swap bytes only on a
big-endian one `[DOOM m_swap.h:34-38]`.

### How kDOOM checks the header

```c
bool wad_add(const char *path) {
  long size = 0;
  uint8_t *buf = read_file(path, &size);
  if (!buf || size < 12 || memcmp(buf + 1, "WAD", 3) != 0)
    return false;
  if (wad_i32(buf + 4) < 0 || wad_i32(buf + 8) + wad_i32(buf + 4) * 16L > size)
    return false;
  add_lumps(buf, wad_i32(buf + 4), wad_i32(buf + 8));
  return true;
}
```

`[kDOOM src/wad.c:117-126]`. kDOOM reads the whole file into memory first
(`read_file`, `[kDOOM src/wad.c:63-72]`), then checks:

1. the file has at least the 12 header bytes;
2. bytes 1-3 are `WAD` (so both `IWAD` and `PWAD` pass; byte 0 is not looked at);
3. the lump count is not negative;
4. the directory fits inside the file (`infotableofs + numlumps * 16 <= size`).

For doom1.wad the last test is `4175796 + 1264 * 16 = 4196020 > 4196020`, which is
false, so the file is accepted. kDOOM treats IWADs and PWADs the same way; the only
difference is the order in which `main.c` loads them (see "IWAD vs PWAD" below).

---

## The directory (16 bytes per lump)

id's declaration `[DOOM w_wad.h:45-51]`:

```c
typedef struct
{
    int			filepos;
    int			size;
    char		name[8];
    
} filelump_t;
```

| Offset in entry | Size | Type | id field | Meaning | kDOOM reads it in |
|-----------------|------|------|----------|---------|-------------------|
| 0 | 4 | int32 | `filepos` | offset of the lump's first byte in the file | `set_lump`, `l->data = buf + wad_i32(e)` `[kDOOM src/wad.c:82]` |
| 4 | 4 | int32 | `size` | lump length in bytes (0 for markers) | `set_lump`, `l->size = wad_i32(e + 4)` `[kDOOM src/wad.c:83]` |
| 8 | 8 | char[8] | `name` | lump name, padded with NUL bytes, not NUL-terminated when 8 long | `set_lump`, `wad_name(l->name, (const char *)e + 8)` `[kDOOM src/wad.c:84]` |

Entry `i` is at file offset `infotableofs + i * 16`. kDOOM computes exactly that:
`buf + dir + i * 16` `[kDOOM src/wad.c:98]`. id copies the three fields into its own
`lumpinfo_t` `[DOOM w_wad.c:216-222]`, copying the name with `strncpy(..., 8)`
`[DOOM w_wad.c:221]`.

kDOOM stores each entry as a `lump_t` `[kDOOM src/wad.h:43-48]`:

```c
typedef struct {
  char name[9];        // Upper-case, NUL-terminated lump name.
  const uint8_t *data; // Lump bytes, owned by the WAD buffer.
  int32_t size;        // Lump size in bytes.
  int file;            // Index of the WAD it came from (0 = IWAD).
} lump_t;
```

The name gets a ninth byte so it is always a proper C string. `data` points straight
into the file buffer, so kDOOM never copies lump bytes. `file` records which WAD the
lump came from (`l->file = num_files` `[kDOOM src/wad.c:85]`).

### Worked example: directory entries 6 and 7 of doom1.wad

Entry 6 starts at `4175796 + 6 * 16 = 4175892`; entry 7 at `4175908`. Their bytes:

```
dir entry 6  ac 07 01 00  00 00 00 00  45 31 4d 31 00 00 00 00
dir entry 7  ac 07 01 00  64 05 00 00  54 48 49 4e 47 53 00 00
```

| Entry | filepos bytes | filepos | size bytes | size | name bytes | name |
|-------|---------------|---------|------------|------|------------|------|
| 6 | `ac 07 01 00` | `0x000107ac` = 67500 | `00 00 00 00` | 0 | `45 31 4d 31 00 00 00 00` | `E1M1` |
| 7 | `ac 07 01 00` | 67500 | `64 05 00 00` | `0x564` = 1380 | `54 48 49 4e 47 53 00 00` | `THINGS` |

`E1M1` is a marker: size 0. Its `filepos` is the same as the next lump's, because a
marker has no bytes of its own. `THINGS` is 1380 bytes = 138 records of 10 bytes
(Appendix 3).

---

## Lump names

- A name is at most 8 characters. The 8-byte field is padded with NUL (0) bytes. A name
  of exactly 8 characters, such as `TEXTURE1`, has no NUL at all.
- Names are compared without regard to case. id copies the requested name into a 9-byte
  buffer, sets byte 8 to 0, upper-cases it `[DOOM w_wad.c:363-370]` and compares the
  two 4-byte halves `[DOOM w_wad.c:381-382]`.
- kDOOM normalizes every name the same way with `wad_name`
  `[kDOOM src/wad.c:102-108]`: it copies up to 8 characters or up to the first NUL,
  upper-cases them with `toupper`, and fills the rest of the 9 bytes with 0. Two names
  are then equal exactly when their 9 bytes are equal (`memcmp(..., 9)`
  `[kDOOM src/wad.c:132]`).

Worked example: the raw name bytes `46 4c 4f 4f 52 34 5f 38` (8 characters, no NUL)
become the 9 bytes `F L O O R 4 _ 8 \0`, the C string `"FLOOR4_8"`.

---

## Reading numbers

The two helpers every kDOOM parser uses:

```c
int wad_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }

int32_t wad_i32(const uint8_t *p) {
  return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                   ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}
```

`[kDOOM src/wad.c:110-115]`. They build the number from single bytes, so they give the
same answer on any computer and never read a misaligned `int` (id instead casts the
bytes to `short` and `int` and relies on `SHORT` and `LONG` `[DOOM m_swap.h:37-41]`).

Worked example: `wad_i16` of the bytes `e0 f1` is `0xe0 | (0xf1 << 8)` = `0xf1e0` =
61920; the cast to `int16_t` makes it `61920 - 65536 = -3616`. That is the y coordinate
of the first thing of E1M1 (Appendix 3).

Map indices that may be larger than 32767 are read unsigned in `map.c` with
`u16(p) = wad_i16(p) & 0xFFFF` `[kDOOM src/map.c:50]`.

---

## Finding a lump: later lumps win

When several loaded lumps have the same name, the one loaded **last** is used. id
states the rule in its comment: "The name searcher looks backwards, so a later file
does override all earlier ones" `[DOOM w_wad.c:289-290]`, and `W_CheckNumForName` scans
from the end of the table `[DOOM w_wad.c:376-386]`.

kDOOM does the same in `wad_find` `[kDOOM src/wad.c:128-135]`:

```c
int wad_find(const char *name) {
  char key[9];
  wad_name(key, name);
  for (int i = num_lumps - 1; i >= 0; --i)
    if (memcmp(lumps[i].name, key, 9) == 0)
      return i;
  return -1;
}
```

`wad_find_in` `[kDOOM src/wad.c:137-144]` does the same search but only among the lumps
of one WAD file. `gfx.c` uses it to pair each `TEXTURE1`/`TEXTURE2` with the `PNAMES` of
the same WAD (`pnames_for`, `[kDOOM src/gfx.c:247-252]`), because the patch numbers in a
texture definition are indices into that WAD's own `PNAMES` (Appendix 4).

---

## IWAD vs PWAD

| | IWAD | PWAD |
|-|------|------|
| Header bytes 0-3 | `IWAD` | `PWAD` |
| Contents | a whole game: palette, colormaps, textures, sprites, sounds, maps | only what it adds or replaces |
| id accepts it | yes `[DOOM w_wad.c:185]` | yes `[DOOM w_wad.c:188]` |
| kDOOM accepts it | yes (`WAD` at bytes 1-3) | yes |
| kDOOM loads it | first: `-iwad FILE`, else the first of `wad/doom.wad`, `wad/doom2.wad`, `wad/doom1.wad`, `doom.wad`, `doom2.wad`, `doom1.wad` that loads `[kDOOM src/main.c:54-57]`, `[kDOOM src/main.c:139-147]` | after the IWAD, every file after `-file` `[kDOOM src/main.c:156-162]` |

Because PWADs are loaded after the IWAD and searches run backwards, a PWAD lump with the
same name as an IWAD lump replaces it. A map called `E1M1` in your PWAD replaces the
shareware `E1M1`. This is the documented contract of `wad_add`: "Lumps added later
override earlier ones with the same name, so load the IWAD first and any Ultimate Doom
Builder PWADs after it" `[kDOOM src/wad.h:53-54]`.

id's `W_AddFile` can also load a file that is not a WAD as one single lump named after
the file `[DOOM w_wad.c:172-180]`. kDOOM does not support that: a file without `WAD` at
bytes 1-3 is rejected.

---

## Lump order rules

A WAD's directory may list lumps in any order, with two exceptions that the engines
depend on.

### 1. A map is a marker followed by its lumps in a fixed order

id's comment and enum `[DOOM doomdata.h:41-56]`:

```c
// Lump order in a map WAD: each map needs a couple of lumps
// to provide a complete scene geometry description.
enum
{
  ML_LABEL,		// A separator, name, ExMx or MAPxx
  ML_THINGS,		// Monsters, items..
  ML_LINEDEFS,		// LineDefs, from editing
  ML_SIDEDEFS,		// SideDefs, from editing
  ML_VERTEXES,		// Vertices, edited and BSP splits generated
  ML_SEGS,		// LineSegs, from LineDefs split by BSP
  ML_SSECTORS,		// SubSectors, list of LineSegs
  ML_NODES,		// BSP nodes
  ML_SECTORS,		// Sectors, from editing
  ML_REJECT,		// LUT, sector-sector visibility	
  ML_BLOCKMAP		// LUT, motion clipping, walls/grid element
};
```

| Position after marker | Lump | id constant |
|-----------------------|------|-------------|
| +0 | `E1M1` / `MAP01` marker (size 0) | `ML_LABEL` |
| +1 | `THINGS` | `ML_THINGS` |
| +2 | `LINEDEFS` | `ML_LINEDEFS` |
| +3 | `SIDEDEFS` | `ML_SIDEDEFS` |
| +4 | `VERTEXES` | `ML_VERTEXES` |
| +5 | `SEGS` | `ML_SEGS` |
| +6 | `SSECTORS` | `ML_SSECTORS` |
| +7 | `NODES` | `ML_NODES` |
| +8 | `SECTORS` | `ML_SECTORS` |
| +9 | `REJECT` | `ML_REJECT` |
| +10 | `BLOCKMAP` | `ML_BLOCKMAP` |

id finds the marker by name (`W_GetNumForName(lumpname)` `[DOOM p_setup.c:644]`) and
then finds every map lump by **position**: `lumpnum+ML_BLOCKMAP`, `lumpnum+ML_VERTEXES`
and so on `[DOOM p_setup.c:649-664]`. The names of the ten lumps are never checked.

kDOOM finds the marker by name too (`wad_find(name)` in `map_load`
`[kDOOM src/map.c:261]`) but finds each map lump by **name**, among the 11 lumps that
follow the marker `[kDOOM src/wad.c:146-151]`:

```c
const lump_t *wad_map_lump(int marker, const char *name) {
  for (int i = marker + 1; i < num_lumps && i <= marker + 11; ++i)
    if (strcmp(lumps[i].name, name) == 0)
      return &lumps[i];
  return NULL;
}
```

So in kDOOM the order of the map lumps does not matter, as long as they directly follow
the marker. A map without `SSECTORS` or `NODES` is refused (`map_load` returns false
`[kDOOM src/map.c:262-263]`), because kDOOM does not build nodes itself: your editor's
node builder must.

Map marker names: `ExMy` (episode x, map y) in Doom 1 and `MAPxx` in Doom 2. id builds
the name from the episode and map numbers `[DOOM p_setup.c:628-642]`. kDOOM accepts any
marker name passed to `map_load`.

The E1M1 entries of doom1.wad, listed with the script at the end of this appendix:

```
    6 E1M1        67500      0
    7 THINGS      67500   1380
    8 LINEDEFS    68880   6650
    9 SIDEDEFS    75532  19440
   10 VERTEXES    94972   1868
   11 SEGS        96840   8784
   12 SSECTORS   105624    948
   13 NODES      106572   6608
   14 SECTORS    113180   2210
   15 REJECT     115392    904
   16 BLOCKMAP   116296   6922
   17 E1M2       123220      0
```

Note that `LINEDEFS` ends at `68880 + 6650 = 75530` but `SIDEDEFS` starts at 75532: two
unused bytes lie between them. Gaps are allowed because each lump has its own
`filepos`.

### 2. Flats and sprites live between markers (in id's engine)

id's renderer does not search for flats and sprites by name in the whole WAD. It takes
everything between two markers:

| Markers | id code | What lies between |
|---------|---------|-------------------|
| `F_START` ... `F_END` | `firstflat = W_GetNumForName ("F_START") + 1;` `lastflat = W_GetNumForName ("F_END") - 1;` `[DOOM r_data.c:585-587]` | flats: floor and ceiling pictures, 4096 bytes each |
| `S_START` ... `S_END` | `firstspritelump = W_GetNumForName ("S_START") + 1;` `lastspritelump = W_GetNumForName ("S_END") - 1;` `[DOOM r_data.c:608-611]` | sprites: patches named `NNNNFR` or `NNNNFRFR` (Appendix 4) |
| `P_START` ... `P_END` | not read by linuxdoom-1.10 (only a comment `// P_???????` next to the `S_START` lookup `[DOOM r_data.c:493]`) | wall patches |

Because flats are numbered from `F_START`, id's flat animations (Appendix 4) work by lump
order: "The full animation sequence is given using all the flats between the start and
end entry, in the order found in the WAD file" `[DOOM p_spec.c:96-99]`.

The markers in doom1.wad (lump index on the left):

| Index | Marker | | Index | Marker |
|-------|--------|-|-------|--------|
| 552 | `S_START` | | 1205 | `P_END` |
| 1036 | `S_END` | | 1206 | `F_START` |
| 1037 | `P_START` | | 1207 | `F1_START` |
| 1038 | `P1_START` | | 1262 | `F1_END` |
| 1204 | `P1_END` | | 1263 | `F_END` |

So doom1.wad has 1036 - 552 - 1 = 483 sprite lumps. Inside `P_START`/`P_END` and
`F_START`/`F_END` it has a second level of markers, `P1_START`/`P1_END` and
`F1_START`/`F1_END`. doom1.wad has no `P2_` or `F2_` markers, no `TEXTURE2`, and no
`ANIMATED` or `SWITCHES` lump.

### Markers in PWADs: `FF_START`, `PP_START`, `SS_START`

`FF_START`/`FF_END`, `PP_START`/`PP_END` and `SS_START`/`SS_END` are names that PWAD
authors and tools use for flats, patches and sprites added by a PWAD. They do not occur
in id's linuxdoom-1.10 source (a grep for `FF_START` or `PP_START` finds nothing). The
OTEX texture pack, for example, keeps "patches between `PP_START`/`PP_END` and flats
between `FF_START`/`FF_END`" `[kDOOM TUTORIAL.md:126]`.

### What kDOOM does with markers

Nothing. A grep for `_START` in `src/` finds no match. kDOOM looks up every flat, patch
and sprite **by name** in the whole directory:

- flats: `wad_find` of the sector's flat name (`parse_sector` `[kDOOM src/map.c:76]`);
- wall patches: `wad_find` of the `PNAMES` entry (`patches_exist`
  `[kDOOM src/gfx.c:200]`, `gfx_patch_named` `[kDOOM src/gfx.c:477-479]`);
- sprites: a backward scan of every lump name (`sprite_search`
  `[kDOOM src/gfx.c:423-428]`).

That is why a PWAD works in kDOOM whichever of these marker conventions it uses, and why
a PWAD flat with the name of an IWAD flat replaces it. The one place where order still
matters is a flat animation: `add_anim` takes the lump indices of the first and last
flat and requires `first < last` `[kDOOM src/gfx.c:286-289]`, and the cycle runs over
every lump index in between (`animate_one` `[kDOOM src/gfx.c:327-332]`).

---

## Field-to-code summary

| Field | Defined in | id reads it in | kDOOM reads it in |
|-------|-----------|----------------|-------------------|
| `identification` | `[DOOM w_wad.h:38]` | `W_AddFile` `[DOOM w_wad.c:185-192]` | `wad_add` `[kDOOM src/wad.c:120]` |
| `numlumps` | `[DOOM w_wad.h:39]` | `W_AddFile` `[DOOM w_wad.c:196]` | `wad_add` `[kDOOM src/wad.c:122-124]` |
| `infotableofs` | `[DOOM w_wad.h:40]` | `W_AddFile` `[DOOM w_wad.c:197-200]` | `wad_add` `[kDOOM src/wad.c:122-124]`, `add_lumps` `[kDOOM src/wad.c:98]` |
| `filepos` | `[DOOM w_wad.h:47]` | `W_AddFile` `[DOOM w_wad.c:219]` | `set_lump` `[kDOOM src/wad.c:82]` |
| `size` | `[DOOM w_wad.h:48]` | `W_AddFile` `[DOOM w_wad.c:220]` | `set_lump` `[kDOOM src/wad.c:83]` |
| `name` | `[DOOM w_wad.h:49]` | `W_AddFile` `[DOOM w_wad.c:221]` | `set_lump` -> `wad_name` `[kDOOM src/wad.c:84]` |
| map lump order | `[DOOM doomdata.h:43-56]` | `P_SetupLevel` `[DOOM p_setup.c:649-664]` | `wad_map_lump` by name `[kDOOM src/wad.c:146-151]` |
| `F_START`/`F_END` | | `R_InitFlats` `[DOOM r_data.c:585-587]` | not used |
| `S_START`/`S_END` | | `R_InitSpriteLumps` `[DOOM r_data.c:608-611]` | not used |

---

## A script to list any WAD

Save this as `wadlist.py` (it needs Python 3, which is not part of the kDOOM build; any
Python 3 works). It decodes the header and prints every directory entry, or only the
entries whose name starts with a prefix you give.

```python
import struct
import sys

data = open(sys.argv[1], "rb").read()
ident, numlumps, infotableofs = struct.unpack_from("<4sii", data, 0)
print(ident.decode(), numlumps, infotableofs)
for i in range(numlumps):
    filepos, size, name = struct.unpack_from("<ii8s", data, infotableofs + i * 16)
    name = name.rstrip(b"\0").decode()
    if len(sys.argv) < 3 or name.startswith(sys.argv[2]):
        print(f"{i:5d} {name:8s} {filepos:8d} {size:6d}")
```

`"<4sii"` means: little-endian (`<`), 4 bytes of text, then two 4-byte signed integers -
exactly the header. `"<ii8s"` is one directory entry.

```sh
python wadlist.py wad/doom1.wad F_
```

Real output:

```
IWAD 1264 4175796
 1206 F_START         0      0
 1261 F_SKY1    4171700   4096
 1263 F_END           0      0
```

`F_SKY1` is the special ceiling flat that means "draw the sky here" (kDOOM tests for it
in `parse_sector`, `strcmp(cname, "F_SKY1") == 0` `[kDOOM src/map.c:77]`). It is 4096
bytes, like every flat. The markers have `filepos` 0 in this file; for a size-0 lump the
position does not matter.

```sh
python wadlist.py wad/doom1.wad E1M
```

Real output:

```
IWAD 1264 4175796
    6 E1M1        67500      0
   17 E1M2       123220      0
   28 E1M3       237700      0
   39 E1M4       348912      0
   50 E1M5       436460      0
   61 E1M6       525784      0
   72 E1M7       677812      0
   83 E1M8       783332      0
   94 E1M9       840580      0
```

The maps are 11 lumps apart: one marker plus the ten lumps of the table above.

> **Next:** [Appendix 3 - The Map Lumps](appendix-03-map-lumps.md)
