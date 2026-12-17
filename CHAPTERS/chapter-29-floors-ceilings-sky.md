# Chapter 29 - Floors, Ceilings and the Sky

> **Before you start:** [Chapter 28 - Walls and the BSP Walk](chapter-28-walls-and-the-bsp-walk.md)
>
> **Goal:** draw perspective-correct floors and ceilings, scrolling sky, dynamic lights on flats, and mipmapped/anisotropic flat sampling.
>
> **Files:** `src/render.c` — `draw_sky`, `plane_pixel`, `draw_plane`, `draw_planes`

## What you'll build

Floors and ceilings are still drawn as columns by intersecting each screen row with
the horizontal plane:

```text
z = (eye height - plane height) * focal_y / (screen y - center_y)
world x = eye x + dir_x * z
world y = eye y + dir_y * z
```

The difference from the original renderer is that each pixel now computes:

- RGB color through the decoder, light mode and dynamic-light path;
- derivatives of `(u, v)` for mipmap selection and anisotropic filtering;
- an alpha depth byte for GPU ambient occlusion;
- flat emissive/brightmap status and a cached mip chain.

## Sky columns

`draw_sky` maps the viewing angle to the sky texture's horizontal coordinate:

```c
static void draw_sky(int x, int y1, int y2) {
  if (!sky_pic)
    return;
  float u = (va + atanf((focal_x - x - 0.5f) / focal_x)) * 512.0f / M_PI;
  float step = g_fb_h / (float)SCREEN_H;
  float scale = g_fb_h / (float)SCREEN_H;
  float dudx = (512.0f / (float)M_PI) * focal_x /
               (focal_x * focal_x + (focal_x - x) * (focal_x - x));
  column_t c = {
      .x = x, .y1 = y1, .y2 = y2, .pic = sky_pic, .mip = sky_mip,
      .u = u, .vbase = 100.0f, .scale = scale, .dudx = dudx,
      .depth = 1.0e9f, .shade = {NULL, NULL, 1.0f},
      .masked = false, .wrap_u = true, .fuzz = false, .bright = false,
      .world = false};
  draw_col(&c);
}
```

Sky pixels are full bright (`mul = 1`), ignore dynamic lights (`world = false`) and
store far depth (`depth_alpha(1e9) = 1`). `sky_mip` is resolved once per frame in
`begin_frame` so worker threads do not repeatedly lock the mip cache.

## Plane pixels

`plane_pixel` is the floor/ceiling analog of `draw_col`:

```c
static void plane_pixel(int x, int y, float h, const float dir[2],
                        const uint8_t *fl, const mip_t *mip, int light,
                        bool emissive) {
  float dy = (float)y + 0.5f - center_y;
  float z = (vz - h) * focal_y / dy;
  float tx = vx + dir[0] * z, ty = vy + dir[1] * z;
  float tz = (float)y + 0.5f - center_y;
  float dzdy = -z / tz;
  float dtxdx = vsin * z / focal_x, dtydx = -vcos * z / focal_x;
  float dtxdy = dir[0] * dzdy, dtydy = dir[1] * dzdy;
  deriv_t d = {dtxdx, -dtydx, dtxdy, -dtydy};
  shade_t sh = make_shade(light, z);
  float dl[3];
  const float *dyn = NULL;
  if (dlights_on && num_dlights > 0) {
    dyn_at(tx, ty, h, dl);
    dyn = dl;
  }
  float rgb[3];
  if (sample_flat_color(fl, mip, tx, -ty, &sh, dyn, emissive, &d, rgb))
    plot_rgb(x, y, rgb, depth_alpha(z));
}
```

Derivatives follow the perspective mapping:

- along screen x: `d(tx)/dx = vsin * z / focal_x`,
  `d(ty)/dx = -vcos * z / focal_x`;
- along screen y: `dz/dy = -z / (y + 0.5 - center_y)`, then
  `d(tx)/dy = dir[0] * dzdy`, `d(ty)/dy = dir[1] * dzdy`.

The sample's `v` coordinate is `-ty` because Doom's flat rows run opposite to map
`y`. `plane_pixel` then converts RGB + depth through `plot_rgb`.

## Drawing a plane column

`draw_plane` selects the flat lump, its name, emissive flag and mip chain once per
wall column, then loops rows:

```c
static void draw_plane(int x, int y1, int y2, const sector_t *s, bool ceil) {
  int lump = ceil ? s->cflat : s->fflat;
  const uint8_t *fl = gfx_flat(lump);
  const char *name = gfx_flat_name(lump);
  bool emissive = name_emissive(name);
  const mip_t *mip =
      filter_mode >= RENDER_FILTER_TRILINEAR ? get_flat_mip(fl, name) : NULL;
  float h = ceil ? s->ceil : s->floor, r = (x + 0.5f - focal_x) / focal_x;
  float dir[2] = {vcos + r * vsin, vsin - r * vcos};
  for (int y = y1; fl && y <= y2; ++y)
    plane_pixel(x, y, h, dir, fl, mip, s->light >> 4, emissive);
}
```

`gfx_flat_name` is the small addition to `gfx.h`/`gfx.c` that lets the renderer's
procedural brightmap lookup see flat names such as `NUKAGE3` or `LAVA1`. The flat
mip cache is keyed by the flat pixel pointer, so animated flats naturally get a
separate cache entry for each animation frame.

## Where planes are called

`draw_planes` is called from `wall_column` before the wall strip is drawn:

```c
static void draw_planes(const wall_t *w, const span_t *sp, int yc, int yf) {
  int ce = yc - 1 < sp->bot ? yc - 1 : sp->bot;
  if (w->f->sky)
    draw_sky(sp->x, sp->top, ce);
  else if (vz < w->fc)
    draw_plane(sp->x, sp->top, ce, w->f, true);
  if (vz > w->f->floor)
    draw_plane(sp->x, yf + 1 > sp->top ? yf + 1 : sp->top, sp->bot, w->f,
               false);
}
```

It only draws rows still open in that column (`sp->top..sp->bot`):

- ceiling rows from `sp->top` through `yc - 1`, stopped at `sp->bot`;
- floor rows from `yf + 1` (or `sp->top` if that is lower) through `sp->bot`.

Because `draw_plane` and `draw_sky` write to `sp->x` in the current worker's
column slice, the parallel BSP traversal needs no locking or row ownership changes.

## Smooth light modes on flat pixels

With `gl_lightmode` set to a smooth mode (`0`, `1`, `3`, `4` or `5`), `make_shade`
returns a scalar `mul` based on sector light and distance, and
`sample_flat_color` multiplies the blended RGB by that factor. The Software (`8`)
and Vanilla (`16`) modes instead select a COLORMAP row in `shade_t.lut` and the
sampler resolves each texel through that row, preserving Doom's original banded
look. Dynamic lights are added to the raw texture color in either case.

## Key ideas to remember

1. Flat sampling is perspective-correct and now carries derivatives for mip/aniso
   filtering.
2. Every world pixel stores a reverse-depth alpha value for GPU AO.
3. Flats use the same truecolor `shade_t` and dynamic-light path as walls.
4. Sky columns are full bright and use a cached sky mip chain.
5. `gfx_flat_name` and the flat mip cache make brightmaps/animation coexist.
