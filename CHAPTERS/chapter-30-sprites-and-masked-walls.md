# Chapter 30 - Sprites and Masked Walls

> **Before you start:** [Chapter 29 - Floors, Ceilings and the Sky](chapter-29-floors-ceilings-sky.md)
>
> **Goal:** queue sprites and masked mid-textures while walls are drawn, then render them back to front with clipping, mip/aniso sampling, brightmaps and fuzz.
>
> **Files:** `src/render.c` — `snapshot`, `add_vis`, `add_masked`, sprite functions, `vis_column`, `draw_vis`, `link_mobjs`

## What you'll build

Sprites and masked middle textures are transparent in places, so they cannot be
written immediately during the front-to-back wall pass. Instead, kDOOM snapshots the
open row range for each covered column and stores a `vis_t` entry. After all opaque
walls are drawn, `draw_vis` sorts those entries far-to-near and draws them using
the saved clip rows.

The parallel renderer stores vis entries and clip snapshots in `render_ctx_t`, so
each worker has its own deferred queue and snapshot pool.

## The vis entry

```c
typedef struct {
  float depth;      // Sort key, distance from the viewer.
  int x1, x2;       // Screen column range.
  int16_t *clip;    // Clip rows: tops then bottoms, from the pool.
  const pic_t *pic; // Picture to draw.
  const mip_t *mip; // Mip chain when mipmapping is active.
  float sx1, sx2;   // Screen x of the left and right edges.
  float iz1, iz2;   // 1/z at sx1 and sx2.
  float uz1, uz2;   // Texture u/z at sx1 and sx2.
  float vbase;      // Texture row at the eye height.
  int light;        // Light level 0..15, -1 for full bright.
  bool wrap_u;      // Wrap horizontally for masked textures.
  bool bright;      // Texture has procedural brightmap pixels.
} vis_t;
```

The new `mip` and `bright` fields let the deferred pass use the same filtered,
brightmap-aware sampling as walls. `depth` is also used for alpha depth output.

## Snapshotting open rows

Each vis entry copies the current open top/bottom row for every column it covers:

```c
static int16_t *snapshot(int xa, int xb) {
  int n = xb - xa + 1;
  if (num_vis >= MAX_VIS || (size_t)(pool_used + n * 2) > pool_cap)
    return NULL;
  memcpy(&pool[pool_used], &ctop[xa], sizeof(int16_t) * (size_t)n);
  memcpy(&pool[pool_used + n], &cbot[xa], sizeof(int16_t) * (size_t)n);
  pool_used += n * 2;
  return &pool[pool_used - n * 2];
}
```

`add_vis` computes the covered columns with `first_col`/`last_col` (clamped to the
worker's range), takes a snapshot, and appends the entry to the thread's `vis`
array. If the vis limit or snapshot pool is exhausted the entry is dropped, just
like the original fixed-size queue.

## Masked middle textures

`add_masked` queues a two-sided wall's middle texture. Its vertical anchor follows
Doom's pegging rules, and its queue entry stores `w->tm`, the mip chain, brightmap
flag and original screen-edge projection:

```c
static void add_masked(const wall_t *w) {
  int fl = w->seg->line->flags;
  float anchor = fl & ML_DONTPEGBOTTOM
                     ? fmaxf(w->f->floor, w->b->floor) + w->tm->h
                     : fminf(w->fc, w->b->ceil);
  vis_t v = {2.0f / (w->iz1 + w->iz2), 0, 0, NULL, w->tm,
             filter_mode >= RENDER_FILTER_TRILINEAR ? get_pic_mip(w->tm) : NULL,
             w->sx1, w->sx2, w->iz1, w->iz2, w->uz1, w->uz2,
             anchor + w->sd->yoff - vz, w->light, true, w->em[0]};
  add_vis(&v);
}
```

## Sprites

`sprite_pic` chooses the sprite rotation from the angle between the object's
facing and the vector to the viewer, using `gfx_sprite` and `gfx_patch`. The gfx
caches are now mutex-protected because workers look up sprite frames in parallel.

`sprite_light` returns:

- `RENDER_FUZZ` for spectres and other `MF_SHADOW` objects;
- `-1` (full bright) when the current frame is a lowercase/bright frame;
- otherwise the object's sector light level.

`queue_sprite` projects the billboard to screen space using `focal_x / tz`, stores
`1/tz` and `u/z` values, and queues a `vis_t` entry with `wrap_u = false`:

```c
static void queue_sprite(const mobj_t *mo, const pic_t *p, bool flip, float tx,
                         float tz) {
  float scale = focal_x / tz;
  float sx = focal_x + (tx - (flip ? p->w - p->ox : p->ox)) * scale;
  vis_t v = {tz, 0, 0, NULL, p,
             filter_mode >= RENDER_FILTER_TRILINEAR ? get_pic_mip(p) : NULL,
             sx, sx + p->w * scale, 1 / tz, 1 / tz,
             (flip ? p->w : 0) / tz, (flip ? 0 : p->w) / tz,
             mo->z + p->oy - vz, sprite_light(mo), false, false};
  add_vis(&v);
}
```

`add_sprite` ignores objects closer than 4 units to the eye, then calls
`queue_sprite`.

## Linking objects to subsectors

`link_mobjs` builds the per-subsector object linked lists used by `render_sub`:

```c
static void link_mobjs(const mobj_t *viewer) {
  heads = realloc(heads, sizeof(int) * (size_t)(g_map.num_subs + 1));
  memset(heads, 0xFF, sizeof(int) * (size_t)(g_map.num_subs + 1));
  for (int i = 0; i < MAX_MOBJS; ++i) {
    mobj_t *mo = &g_mobjs[i];
    int s = mo->info && mo != viewer ? map_subsector(mo->x, mo->y) : -1;
    mo->next = s >= 0 ? heads[s] : -1;
    heads[s >= 0 ? s : g_map.num_subs] = s >= 0 ? i : -1;
  }
}
```

This runs once on the main thread before workers are spawned, so workers only read
the resulting `heads`/`next` links.

## Drawing queued entries

`vis_cmp` sorts entries by descending depth (`qsort` far to near). For each entry
`vis_column` computes the interpolation parameter `t`, reciprocal depth, `u`,
`dudx`, `depth`, and world position for dynamic lights:

```c
static void vis_column(const vis_t *v, int x) {
  float t = ((float)x + 0.5f - v->sx1) / (v->sx2 - v->sx1);
  float iz = v->iz1 + (v->iz2 - v->iz1) * t;
  int i = x - v->x1, n = v->x2 - v->x1 + 1;
  float u = (v->uz1 + (v->uz2 - v->uz1) * t) / iz;
  float dudx = fabsf(((v->uz2 - v->uz1) - u * (v->iz2 - v->iz1)) /
                     ((v->sx2 - v->sx1) * iz));
  float depth = 1.0f / iz;
  float tx = ((float)x + 0.5f - focal_x) / focal_x * depth;
  float wx = vx + tx * vsin + depth * vcos;
  float wy = vy - tx * vcos + depth * vsin;
  column_t c = {
      .x = x, .y1 = v->clip[i], .y2 = v->clip[n + i], .pic = v->pic,
      .mip = v->mip, .u = u, .vbase = v->vbase, .scale = focal_y * iz,
      .dudx = dudx, .depth = depth, .wx = wx, .wy = wy,
      .shade = make_shade(v->light, depth), .masked = true,
      .wrap_u = v->wrap_u, .fuzz = v->light == RENDER_FUZZ,
      .bright = v->bright, .world = v->light != RENDER_FUZZ};
  draw_col(&c);
}
```

Masked textures (`masked = true`) skip transparent corners during sampling.
Spectres and the invisible weapon use `fuzz = true`, which invokes `plot_fuzz` and
ignores the texture color while still writing depth alpha. The depth alpha for a
sprite is computed from `depth`; HUD/weapon sprite patches drawn later use alpha 0.

`draw_vis` sorts and draws every entry in the current worker's queue:

```c
static void draw_vis(void) {
  qsort(vis, (size_t)num_vis, sizeof(vis_t), vis_cmp);
  for (int i = 0; i < num_vis; ++i)
    for (int x = vis[i].x1; x <= vis[i].x2; ++x)
      vis_column(&vis[i], x);
}
```

## Key ideas to remember

1. Sprites and masked walls are deferred until after opaque walls.
2. Each entry snapshots only its covered columns; parallel workers have separate
   queues and pools.
3. Entries carry mip chains, brightness flags, world positions and depth for the
   new truecolor pipeline.
4. Masked sampling discards transparent corners; fuzz writes depth alpha and
   darkens the pixel behind it.
5. Sprite frame lookup is now thread-safe through a mutex in `gfx.c`.
