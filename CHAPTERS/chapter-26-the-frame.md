# Chapter 26 - render.h and the Frame

> **Before you start:** [Chapter 25 - Sound](chapter-25-sound.md)
>
> **Goal:** write the renderer's public header, the resolution-independent truecolor framebuffer API, the camera/projection maths and the multithreaded frame driver.
>
> **Files:** `src/render.h` lines 1-187; selected parts of `src/render.c`

## What you'll build

The current kDOOM renderer is still a software BSP renderer, but it is no longer a
fixed 320x200 palette-index renderer. It draws into a dynamically sized **32-bit RGBA
framebuffer** and is split into five revised chapters:

| Chapter | Topic | Key functions |
|---------|-------|---------------|
| 26 (this one) | API, framebuffer, projection and frame driver | `render_resize`, `project`, `begin_frame`, `render_run`, `render_frame` |
| [27](chapter-27-columns-and-light.md) | Texture sampling, lighting, mipmaps and post-processing | `make_shade`, `gather_dlights`, `sample_mip`, `render_patch` |
| [28](chapter-28-walls-and-the-bsp-walk.md) | Walls and the BSP walk | `wall_textures`, `setup`, `wall_part`, `make_span`, `render_seg`, `render_node` |
| [29](chapter-29-floors-ceilings-sky.md) | Floors, ceilings and the sky | `draw_sky`, `plane_pixel`, `draw_plane`, `draw_planes` |
| [30](chapter-30-sprites-and-masked-walls.md) | Sprites and masked walls | `snapshot`, `add_vis`, `add_masked`, `queue_sprite`, `vis_column`, `draw_vis` |

## Logical layout versus render target

Doom's 4:3 screen is still described in logical units so the HUD, status bar and
automap keep their original layout:

```c
#define SCREEN_W 320
#define SCREEN_H 200
#define VIEW_H 168
```

`SCREEN_W * SCREEN_H` is the 16:10 logical picture stretched to the 4:3 display area
by `main.c`, and the bottom 32 logical rows are the status bar. The constants are
now only logical proportions; the actual pixel buffer is sized dynamically:

```c
int g_fb_w = SCREEN_W;
int g_fb_h = SCREEN_H;
int g_view_h = VIEW_H;
```

`main.c` computes `g_fb_w`/`g_fb_h` from the window's physical render size, the
4:3 fit, `vid_scalefactor` or an explicit `vid_setsize` pair, then calls
`render_resize`. `render_resize` allocates the per-thread column clip arrays and
recomputes the projection constants (`focal_x`, `focal_y`, `center_y`).

## Public API in `render.h`

`render.h` defines the drawable camera and the renderer settings:

```c
typedef struct {
  float x, y, z;         // Eye position.
  float angle;           // View angle in radians (0 = east, CCW).
  int sky;               // Sky texture index.
  const mobj_t *viewer;  // Object not drawn (the player's body).
  int fixed;             // Colormap used for everything, -1 for normal light.
} camera_t;
```

The public functions are:

- `render_resize(w, h)` — resize the render target (1..`MAX_RES`).
- `render_set_palette(pal)` / `render_color(idx)` — active tinted PLAYPAL entry and
  packed colors for the automap.
- `render_set_filter(mode)` — `0` none, `1` linear, `2` trilinear, `3` anisotropic.
- `render_set_aniso(n)` — maximum anisotropic samples (1..16).
- `render_set_lightmode(mode)` — sector light mode.
- `render_set_dlights(on)` / `render_set_brightmaps(on)` — dynamic lights and
  procedural brightmaps.
- `render_frame(fb, cam)` — render the 3D view into `uint32_t *fb`.
- `render_shade(light, z)` — colormap lookup retained for HUD/weapon patches.
- `render_patch(fb, x, y, p, cm)` — draw a scaled HUD/weapon patch.

## The truecolor framebuffer

`fb` is now `uint32_t *`:

- the low three bytes are red, green and blue;
- the high byte is **alpha used as a depth channel** for GPU ambient occlusion.

World pixels store `depth_alpha(z)`, a normalized reverse depth in `1..255` so that
near surfaces have high bytes and distant surfaces have low bytes. HUD, weapon and
automap pixels are written with alpha 0 so the shader can skip ambient occlusion on
them. `main.c` uploads the buffer directly with `UpdateTexture`; there is no CPU
palette conversion pass any more.

## Projection and view data

The camera still uses the same transforms as the original renderer:

```c
static void to_view(const vertex_t *v, float *tx, float *tz) {
  float x = v->x - vx, y = v->y - vy;
  *tx = x * vsin - y * vcos;
  *tz = x * vcos + y * vsin;
}
```

`clip_near` clips a seg against the near plane, `screen_span` computes the screen
range and the reciprocal-depth interpolation values, and `project` ties them
together. The focal lengths are now dynamic:

```c
static void set_projection(void) {
  focal_x = g_fb_w / 2.0f;
  focal_y = 160.0f * g_fb_h / SCREEN_H;
  center_y = g_view_h / 2.0f;
}
```

`first_col` and `last_col` clamp to the current thread's column range rather than
the full framebuffer, which lets worker threads rasterize columns in parallel.

## Renderer records

The important file-scope records in `src/render.c` are:

- `shade_t` — either a colormap lookup row (`cm`, `lut`) for Software/Vanilla
  modes, or a scalar multiplier (`mul`) for smooth light modes.
- `deriv_t` — texture-coordinate derivatives used for mip selection and
  anisotropic sampling.
- `column_t` — one wall/sprite column: picture, mip chain, texture coordinates,
  scale, depth, world position, shading and flags.
- `vis_t` — deferred sprite or masked wall with depth, clip snapshot and texture
  mapping.
- `wall_t` / `span_t` — projected wall and per-column wall values.
- `dlight_t` — one dynamic light source.
- `mip_t` — cached mipmap chain for a `pic_t` or a 64x64 flat.
- `render_ctx_t` — per-thread rasterizer state: clip rows, snapshot pool, deferred
  vis list, fuzz offset and column range.
- `dlights`, `num_dlights`, `pal_rgb`, `cm_rgb`, `base_bright`, `pal_lut`, and the
  filter/light settings.

The cache and dynamic-light tables are declared before the rasterizer functions so
that headers and sampling helpers can use them throughout the file.

## Beginning a frame

`begin_frame` runs once on the main thread before workers are spawned:

```c
static void begin_frame(const camera_t *cam) {
  ensure_palette();
  vx = cam->x, vy = cam->y, vz = cam->z, va = cam->angle;
  fixed_cm = cam->fixed, vcos = cosf(va), vsin = sinf(va);
  sky_pic = gfx_tex(cam->sky);
  sky_mip = filter_mode >= RENDER_FILTER_TRILINEAR && sky_pic
                ? get_pic_mip(sky_pic)
                : NULL;
  memset(fb, 0, (size_t)g_fb_w * (size_t)g_fb_h * sizeof(uint32_t));
  if (brightmaps_on)
    ensure_base_bright();
  gather_dlights(cam);
}
```

It activates the palette, stores the camera, fetches the sky texture and its mip
chain, clears the framebuffer (alpha 0), builds the procedural brightmap table if
needed, and collects this frame's dynamic lights from projectiles, explosions and
the player's muzzle flash.

## Rendering a frame across CPU cores

`render_run` initializes one `render_ctx_t` and walks the BSP:

```c
static void render_run(int id) {
  render_ctx_t *c = &ctxs[id];
  rc = c;
  c->cols_open = c->x_hi - c->x_lo + 1;
  c->vis_count = 0, c->clip_used = 0, c->fuzz_phase = 0;
  for (int x = c->x_lo; x <= c->x_hi; ++x)
    c->col_top[x] = 0, c->col_bot[x] = g_view_h - 1;
  render_node(g_map.num_nodes > 0 ? g_map.num_nodes - 1 : 0x8000);
  draw_vis();
}
```

`render_frame` splits the screen into contiguous column ranges across worker
threads (`pthread` on POSIX, `CreateThread` on Windows). Each range has its own
clip rows and vis queue, so columns are independent and the output is identical to
a single-threaded render. The main thread acts as worker 0, joins the workers and
returns; `main.c` then draws the HUD and uploads the framebuffer.

```c
void render_frame(uint32_t *out, const camera_t *cam) {
  fb = out;
  begin_frame(cam);
  link_mobjs(cam->viewer);
  /* choose 1..MAX_RENDER_THREADS ranges, spawn workers, render_run(0), join */
}
```

The renderer uses a `_Thread_local render_ctx_t *rc` pointer so all helper functions
can refer to the current thread's clip rows, pool, vis list and fuzz phase through
short names (`ctop`, `cbot`, `pool`, `vis`, ...).

## Key ideas to remember

1. Logical 320x200/168 coordinates remain for Doom layout, while the actual RGBA
   render target is arbitrary size.
2. The CPU renderer writes truecolor pixels; alpha stores depth for GPU AO.
3. Filter, anisotropy, light mode, dynamic lights and brightmaps are runtime
   settings passed in through small `render_set_*` functions.
4. Rasterization is column-parallel and produces the same pixels regardless of
   thread count.
5. `main.c` owns the window, the config and the GPU post-processing shader.
