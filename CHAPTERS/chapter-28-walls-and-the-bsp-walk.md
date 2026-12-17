# Chapter 28 - Walls and the BSP Walk

> **Before you start:** [Chapter 27 - Texture Sampling, Lighting and Post-processing](chapter-27-columns-and-light.md)
>
> **Goal:** project segs to the screen, apply Doom's texture pegging, clip wall columns against the current open rows, and walk the BSP front to back.
>
> **Files:** `src/render.c` — wall projection, wall drawing, BSP traversal

## What you'll build

This chapter covers the wall half of the renderer. The functions keep their
original roles, but now pass extra data for truecolor scaling, depth, dynamic lights
and brightmaps:

| Function | Role |
|---|---|
| `anchors` | Doom's upper/lower texture pegging (`ML_DONTPEGTOP/BOTTOM`) |
| `wall_textures` | Fetch `mid`/`top`/`bot` textures and mark emissive candidates |
| `setup` | Resolve front/back sectors, fake contrast, light level and textures |
| `wall_part` | Draw one vertical strip of a wall texture |
| `make_span` | Interpolate per-column `u`, scale, depth, world position and shading |
| `draw_planes` | Draw ceiling/sky above and floor below a wall column |
| `one_sided` / `upper` / `lower` / `two_sided` | Clip wall pieces and update the column gap |
| `wall_column` | Draw planes and the middle wall for one screen column |
| `add_masked` | Queue a two-sided mid-texture for the deferred vis pass |
| `render_seg` | Project a seg, draw its columns, queue masked middle |
| `render_sub` / `render_node` | Walk subsectors and BSP nodes front to back |

The global column state is now inside `render_ctx_t`, one per worker thread:
`ctop`, `cbot`, `pool`, `vis`, `open_cols`, `num_vis`, `pool_used` and `fuzz_pos`
are macros for fields of the current thread's `rc`.

## Wall records

`wall_t` stores the projected seg:

```c
typedef struct {
  const seg_t *seg;          // Seg.
  const side_t *sd;          // Sidedef facing the viewer.
  const sector_t *f, *b;     // Front and back sectors (b NULL if solid).
  float sx1, sx2;            // Screen x of the ends.
  float iz1, iz2, uz1, uz2;  // 1/z and u/z at the ends.
  int xa, xb;                // Covered columns.
  int light;                 // Light level 0..15.
  float fc;                  // Front ceiling (lowered between two skies).
  float vm, vt, vb;          // Texture row at the eye: middle, upper, lower.
  const pic_t *tm, *tt, *tb; // Middle, upper and lower textures.
  bool em[3];                // Brightmap candidate: middle, upper, lower.
} wall_t;
```

`anchors` is unchanged in meaning. `wall_textures` fetches textures and records
whether each name is emissive for procedural brightmaps.

`setup` applies the classic fake-contrast trick from Doom: horizontal and vertical
linedefs receive the traditional ±1 light adjustment, then `wall_textures` and
`anchors` run and the linedef is marked mapped for the automap.

## Projecting a seg

`to_view`, `clip_near`, `screen_span` and `project` still perform the same floating
point projection as the original kDOOM:

```c
static bool project(wall_t *w) {
  const seg_t *s = w->seg;
  float e[6] = {0, 0, s->offset + w->sd->xoff, 0, 0, 0};
  e[5] = e[2] + hypotf(s->v2->x - s->v1->x, s->v2->y - s->v1->y);
  to_view(s->v1, &e[0], &e[1]);
  to_view(s->v2, &e[3], &e[4]);
  clip_near(&e[0], &e[1], &e[2], e[3], e[4], e[5]);
  clip_near(&e[3], &e[4], &e[5], e[0], e[1], e[2]);
  return e[1] >= NEAR && e[4] >= NEAR && screen_span(w, e);
}
```

The important change is inside `screen_span`: `first_col` and `last_col` clamp to
`rc->x_lo..rc->x_hi`, the current worker's column slice, so each thread only
rasterizes its own columns.

## Drawing a wall column

`make_span` computes all per-column values at once:

```c
static span_t make_span(const wall_t *w, int x) {
  float t = (x + 0.5f - w->sx1) / (w->sx2 - w->sx1);
  float iz = w->iz1 + (w->iz2 - w->iz1) * t;
  float u = (w->uz1 + (w->uz2 - w->uz1) * t) / iz;
  float dudx = fabsf(((w->uz2 - w->uz1) - u * (w->iz2 - w->iz1)) /
                     ((w->sx2 - w->sx1) * iz));
  float depth = 1.0f / iz;
  float tx = ((float)x + 0.5f - focal_x) / focal_x * depth;
  float wx = vx + tx * vsin + depth * vcos;
  float wy = vy - tx * vcos + depth * vsin;
  return (span_t){x, u, ctop[x], cbot[x], focal_y * iz, dudx, depth,
                  wx, wy, make_shade(w->light, depth)};
}
```

Compared with the old renderer, `span_t` also carries:

- `dudx` — how fast the texture column changes per screen column, used for mip LOD
  and anisotropic filtering;
- `depth` — stored in the alpha channel of every pixel;
- `wx, wy` — world position used for dynamic-light distance attenuation;
- `shade` — a `shade_t` from `make_shade` instead of a raw colormap pointer.

`wall_part` builds a `column_t` and calls `draw_col`:

```c
static void wall_part(const span_t *sp, int y1, int y2, const pic_t *p,
                      float vbase, bool emissive) {
  column_t c = {
      .x = sp->x, .y1 = y1, .y2 = y2, .pic = p,
      .mip = filter_mode >= RENDER_FILTER_TRILINEAR && p ? get_pic_mip(p) : NULL,
      .u = sp->u, .vbase = vbase, .scale = sp->scale, .dudx = sp->dudx,
      .depth = sp->depth, .wx = sp->wx, .wy = sp->wy, .shade = sp->shade,
      .masked = false, .wrap_u = true, .fuzz = false, .bright = emissive,
      .world = true};
  draw_col(&c);
}
```

Wall textures wrap horizontally (`wrap_u = true`) and do not clip transparent
pixels (`masked = false`). `get_pic_mip` returns the cached mip chain only when
trilinear or anisotropic filtering is active.

## Clipping the column gap

The walls are drawn front to back and each column keeps only the rows that are
still uncovered:

- `one_sided` draws a solid wall and closes the column:
  `ctop[x] = 1; cbot[x] = 0; --open_cols`.
- `upper` computes `yb = row(w->b->ceil, scale)`, draws the upper texture from
  `yc` to `yb - 1`, and returns the new top row.
- `lower` computes `yb = row(w->b->floor, scale)`, draws the lower texture from
  `yb` to `yf`, and returns the new bottom row.
- `two_sided` runs `upper` when the back ceiling is lower and `lower` when the back
  floor is higher, then decrements `open_cols` only if the gap became empty.

`draw_planes` runs before the wall strip: it draws the ceiling (or sky) above the
wall and the floor below it, restricted to the rows still open in that column.

## Masked middle textures

Two-sided linedefs with a middle texture (`w->b && w->tm`) are queued with
`add_masked`. The queue entry records the screen span, reciprocal depth, `u/z`
values, `vbase`, light level, mip chain and brightmap flag. It is drawn later by
`draw_vis` (Chapter 30) after all opaque walls, so masked grates and bars sort
correctly with sprites.

## Walking the BSP

`render_seg` projects one seg and draws its covered columns:

```c
static void render_seg(const seg_t *s) {
  wall_t w = {.seg = s, .sd = &g_map.sides[s->line->side[s->side]]};
  if (!project(&w))
    return;
  for (int x = (setup(&w), w.xa); x <= w.xb; ++x)
    if (ctop[x] <= cbot[x])
      wall_column(&w, x);
  if (w.b && w.tm)
    add_masked(&w);
}
```

`render_sub` queues all sprites in the subsector, then renders its segs.
`render_node` walks the BSP front to back:

```c
static void render_node(int n) {
  if (open_cols <= 0 || (n & 0x8000)) {
    if (open_cols > 0)
      render_sub(n & 0x7FFF);
    return;
  }
  int side = map_node_side(&g_map.nodes[n], vx, vy);
  render_node(g_map.nodes[n].child[side]);
  render_node(g_map.nodes[n].child[side ^ 1]);
}
```

Because `open_cols` counts only the current worker's columns, a worker stops as
soon as its slice is fully covered, even while other workers continue drawing
their columns.

## Key ideas to remember

1. Doom's pegging, fake contrast, clipping and BSP front-to-back traversal are
   preserved.
2. Each column now also computes texture derivatives, depth, world position and a
   light-mode shading table.
3. Wall strips carry mip chains and brightmap flags into `draw_col`.
4. Masked mid-textures are deferred to the vis queue.
5. Per-thread contexts make the BSP walk column-slice parallel.
