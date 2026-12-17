# Chapter 27 - Texture Sampling, Lighting and Post-processing

> **Before you start:** [Chapter 26 - render.h and the Frame](chapter-26-the-frame.md)
>
> **Goal:** turn palette-indexed pictures and flats into shaded truecolor samples, support nearest/linear/trilinear/anisotropic filtering, add dynamic lights and brightmaps, and understand the GPU post-processing pass.
>
> **Files:** `src/render.c` — palette tables, shading, mip cache, samplers, dynamic lights, `draw_col`, `render_patch`; `src/main.c` — GLSL post shader

## What you'll build

The renderer still reads Doom's palette-indexed pictures, but it converts texels to
RGB **before** filtering and shading blends. This avoids quantizing every filtered
sample back to 256 colors.

The main pieces are:

1. **Palette tables** — `pal_rgb[256]`, `cm_rgb[34][256]` and base brightness.
2. **Shading** — `make_shade` picks either a colormap row or a continuous
   multiplier depending on `gl_lightmode`.
3. **Mipmaps** — `mip_t` chains built lazily from `pic_t` and 64x64 flats.
4. **Sampling** — direct nearest/bilinear and mipmapped trilinear/anisotropic
   sampling, with masked-texture alpha handling.
5. **Dynamic lights and brightmaps** — colored projectile/muzzle lights and
   procedural fullbright pixels on emissive surfaces.
6. **Post-processing** — the single-pass GLSL shader in `main.c` adds bloom,
   depth-based AO and FXAA.

## Palette and colormap tables

`render_set_palette` converts a 768-byte PLAYPAL entry into packed `0xFFRRGGBB`
values and pre-resolves all 34 COLORMAP rows:

```c
void render_set_palette(const uint8_t *pal) {
  for (int i = 0; i < 256; ++i)
    pal_rgb[i] = (uint32_t)pal[i * 3] | ((uint32_t)pal[i * 3 + 1] << 8) |
                 ((uint32_t)pal[i * 3 + 2] << 16) | 0xFF000000u;
  if (g_colormap)
    for (int r = 0; r < 34; ++r) {
      const uint8_t *row = g_colormap + r * 256;
      for (int i = 0; i < 256; ++i)
        cm_rgb[r][i] = pal_rgb[row[i]];
    }
  pal_ready = true;
}
```

`main.c` calls `render_set_palette(g_playpal + hud_palette() * 768)` once per frame
so power-up tints and damage flashes affect world, HUD and automap consistently.

`base_bright[256]` is a simple lookup marking bright palette entries used by
procedural brightmaps. `pal_lut[1 << 18]` caches nearest-palette results when mip
levels are built.

## Shading modes

`shade_t` holds either a colormap row (`cm` plus a pre-resolved `lut`) or a scalar
multiplier (`mul`):

```c
typedef struct {
  const uint8_t *cm;   // Software colormap, or NULL for continuous light.
  const uint32_t *lut; // Pre-resolved colormap colors, or NULL for raw colors.
  float mul;           // Brightness multiplier for continuous light modes.
} shade_t;
```

`make_shade(light, z)` turns a sector light level (0..15) and depth into shading:

- `fixed_cm >= 0` (invulnerability/infrared from HUD) uses that colormap row.
- `light < 0` is full bright.
- `RENDER_LIGHT_SOFTWARE` / `RENDER_LIGHT_VANILLA` use COLORMAP rows with Doom's
  diminishing-light formula.
- `STANDARD`, `BRIGHT`, `DOOM`, `DARK`, `LEGACY` and `BUILD` compute a continuous
  multiplier to avoid 32-step banding while keeping different sector lighting looks.

The shipped default `gl_lightmode = 8` (Software) keeps the authentic COLORMAP
look; selecting a smooth mode with `gl_lightmode` switches the renderer to continuous
shading without changing the sampling or post-processing paths.

## Mipmap chains

A `mip_t` caches levels for a picture or flat:

```c
typedef struct {
  const void *key;           // Source picture or flat pointer.
  char name[9];              // Lump name for brightmaps.
  bool emissive;             // Name is an emissive texture.
  bool masked;               // Chain stores opacity.
  bool own0;                 // Level 0 must be freed.
  int levels;                // Number of levels present.
  int w[MIP_LEVELS], h[MIP_LEVELS];
  uint8_t *px[MIP_LEVELS];   // Palette indices, column-major.
  uint8_t *op[MIP_LEVELS];   // Opacity for masked chains.
} mip_t;
```

`get_pic_mip` and `get_flat_mip` look up/build chains lazily under a mutex because
worker threads can request textures concurrently. `mip_add_level` averages 2x2
blocks of palette colors in RGB, quantizes the result back to a palette index for
compact storage, and handles masked textures by requiring at least two opaque
corners.

The cache is a fixed-size open-addressed hash table (`MIP_HASH_SIZE = 4096`, up to
`MIP_LIMIT = 2048` chains). Entries never move, so pointers returned to threads stay
valid.

## Sampling functions

Sampling is split into several layers:

- `pic_bilinear_direct` / `flat_bilinear_direct` — level-0 bilinear filtering.
- `pic_nearest_direct` / `flat_nearest_direct` — nearest neighbor.
- `mip_bilinear` — bilinear on one mip level.
- `mip_trilinear` — blends two adjacent mip levels.
- `sample_mip` — computes LOD from `deriv_t` and, for anisotropic mode, takes up
  to `vid_aniso` taps along the major footprint axis.
- `sample_pic_color` / `sample_flat_color` — select the right path from the current
  filter mode.

`filter_mode` comes from `vid_filter`:

| Value | Mode | Behavior |
|---|---|---|
| 0 | None | nearest texel |
| 1 | Linear | bilinear at level 0 |
| 2 | Trilinear | mipmapped, blends two levels |
| 3 | Anisotropic | up to `vid_aniso` samples along the footprint |

The hot opaque path is `sample_level_opaque` / `sample_flat_opaque`. It resolves
four corners through `texel_fast` and blends them with fixed-point weights. Fast
paths skip branches for non-emissive, non-dynamic-light pixels; masked textures and
continuous-mode emissive surfaces use the generic `blend_t` accumulator.

`texel_fast` returns either the pre-resolved colormap color, the raw palette color,
or the fullbright palette color when brightmaps are enabled on an emissive
texture. `texel_slow` handles emissive surfaces in continuous light modes where a
bright texel must bypass the sector multiplier.

Derivatives are computed by the callers:

- walls/sprites: `dudx` from the perspective-correct `u` interpolation and
  `dvdy = 1 / scale`;
- flats: from the ray/plane intersection formula in `plane_pixel`;
- sky: from the angular mapping in `draw_sky`.

`fast_log2` uses a bit-level float exponent plus a short polynomial series, which
keeps per-pixel LOD selection inexpensive.

## Dynamic lights and brightmaps

`gather_dlights` scans live objects and adds `dlight_t` entries for:

- Imp/fireball projectiles (`T_BAL1`, `T_BAL2`, `T_BAL7`),
- rockets (`T_ROCKET`),
- plasma bolts (`T_PLASMA`, `T_APLS`),
- BFG balls (`T_BFG`),
- Mancubus/Fatso shots (`T_MANF`, `T_FATB`),
- the player's muzzle flash (`g_player.flash`).

Each light stores position, radius, color and power. `dyn_at` evaluates quadratic
falloff at a world position and produces an RGB multiplier. The pixel sampler adds
that multiplier against the raw texture color after sector shading, so dynamic
lights brighten dark surfaces instead of merely tinting an already darkened sample.

`name_emissive` recognizes texture/flat names such as `LITE`, `LIGHT`, `FIRE`,
`FLAM`, `LAVA`, `NUKAGE`, `SLIME`, `BFALL`, `SFALL`, `WFALL`, `DBRAIN`, `GST`,
`ROCKRED` and `TEKWALL`. When brightmaps are enabled, texels whose palette entry
is in `base_bright` bypass sector shading.

## Columns, sky and planes

`draw_col` iterates rows of a `column_t`, computes dynamic light at the world
position, chooses mip/direct sampling, and calls `plot_rgb`:

```c
static void draw_col(const column_t *c) {
  if (!c->pic)
    return;
  float step = 1.0f / c->scale;
  float v = c->vbase + (c->y1 + 0.5f - center_y) * step;
  const float *dyn = NULL;
  uint8_t alpha = depth_alpha(c->depth);
  bool use_dyn = c->world && dlights_on && num_dlights > 0;
  deriv_t d = {c->dudx, 0.0f, 0.0f, step};
  for (int y = c->y1; y <= c->y2; ++y, v += step) {
    if (c->fuzz) { plot_fuzz(c->x, y, alpha); continue; }
    float dl[3];
    if (use_dyn) {
      float wz = vz + (center_y - ((float)y + 0.5f)) * step;
      dyn_at(c->wx, c->wy, wz, dl);
      dyn = dl;
    }
    float rgb[3];
    if (sample_pic_color(c->pic, c->mip, c->u, v, c->masked, c->wrap_u,
                         &c->shade, dyn, c->bright, &d, rgb))
      plot_rgb(c->x, y, rgb, alpha);
  }
}
```

`plot_rgb` packs RGB with the depth alpha; `plot_fuzz` darkens the color found a
few rows away to emulate Doom's spectre/invisible weapon effect.

Floors and ceilings use `plane_pixel`/`draw_plane` (Chapter 29), which compute
flat `u/v` derivatives and sample 64x64 flats through the same mip cache.

## HUD and weapon patches

`render_patch` draws a picture at logical 320x200 coordinates scaled to the render
target. HUD/weapon pixels are written with alpha 0 so post-processing knows they
are not world geometry:

```c
void render_patch(uint32_t *out, int x, int y, const pic_t *p,
                  const uint8_t *cm) {
  fb = out;
  ensure_palette();
  if (!p)
    return;
  patch_rect(x - p->ox, y - p->oy, g_fb_w / (float)SCREEN_W,
             g_fb_h / (float)SCREEN_H, cm, p);
}
```

`sample_patch` uses nearest sampling for `vid_filter = 0` and bilinear sampling
otherwise. A `NULL` colormap means fuzz (invisible weapon), and a colormap from
`render_shade` applies the palette remap to each texel before blending.

## GPU post-processing in `main.c`

After the renderer finishes, `present()` uploads the RGBA framebuffer directly to a
single `Texture2D` and draws it through `post_shader`. The shader:

- reads RGB color and the alpha depth channel;
- applies FXAA to non-HUD pixels (`alpha > 0`);
- computes a cheap ambient-occlusion factor from neighboring depth values;
- samples a ring of bright neighbors for bloom;
- writes opaque RGB (`finalColor = vec4(color, 1.0)`).

Its uniforms are exposed through `vid_bloom`, `vid_ao` and `vid_fxaa`. If the shader
cannot be compiled, `main.c` forces alpha to 255 and falls back to raylib's default
textured quad.

## Key ideas to remember

1. Palette indices are resolved to RGB before sampling; filtering blends truecolor.
2. Mip levels are built lazily and shared safely between rasterizer threads.
3. Software/Vanilla light modes use the original COLORMAP rows; smooth modes use a
   continuous multiplier.
4. Dynamic lights and brightmaps are additive on top of sector shading.
5. Alpha stores depth for the GPU post-process shader; HUD pixels use alpha 0.
