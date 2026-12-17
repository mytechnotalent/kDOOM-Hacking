# Chapter 34 - main.c

> **Before you start:** [Chapter 33 - The Game](chapter-33-the-game.md)
>
> **Goal:** write the entry point: parse `kdoom.cfg` and command-line overrides, create a resizable/high-DPI window, pick the dynamic render resolution, upload the truecolor framebuffer to the GPU, run the GLSL post-processing shader, and drive fixed 35 Hz ticks with interpolated rendering.
>
> **Files:** `src/main.c` lines 1-735

## What you'll build

`main.c` is still the only file besides `sound.c` that includes `raylib.h`, but it
now owns more than palette conversion and a fixed window. It is responsible for:

- reading `kdoom.cfg` and command-line options for video and game settings;
- creating a resizable, high-DPI window (optionally borderless fullscreen);
- calculating the internal render target from the physical display size,
  `vid_scalefactor`, or `vid_setsize`;
- allocating the truecolor framebuffer and reallocating it when the window/DPI
  changes;
- compiling and running the GPU post-processing shader (bloom, depth AO, FXAA);
- uploading the framebuffer with `UpdateTexture` and drawing it into the largest
  4:3 fit rectangle;
- running input, ticks, camera interpolation, automap, HUD and the main loop.

## Settings and command-line options

The top of `main.c` declares the built-in defaults:

```c
static int win_w = 1280;
static int win_h = 960;
static int cfg_skill = 1;
static int cfg_fullscreen = 0;
static int cfg_filter = 3;
static int cfg_aniso = 16;
static int cfg_lightmode = RENDER_LIGHT_SOFTWARE;
static int cfg_dlights = 1;
static int cfg_brightmaps = 1;
static float cfg_bloom = 0.22f, cfg_ao = 0.40f;
static int cfg_fxaa = 1;
static float vid_scale = 1.0f;
static int vid_set_w = 0, vid_set_h = 0;
```

`cfg_keys` maps the integer settings to their variables. Floating-point settings
(`vid_scalefactor`, `vid_bloom`, `vid_ao`) are handled directly in `apply_config`,
and `vid_setsize = W H` has its own `sscanf` branch in `config_line`:

```c
static void config_line(const char *line) {
  char key[32];
  double v;
  int w, h;
  if (sscanf(line, " vid_setsize = %d %d", &w, &h) == 2)
    vid_set_w = w, vid_set_h = h;
  else if (sscanf(line, " %31[a-z0-9_] = %lf", key, &v) == 2)
    apply_config(key, v);
}
```

`video_args` then applies command-line overrides for the video/quality options
(`-vid_scalefactor`, `-vid_setsize`, `-fullscreen`, `-vid_filter`, `-vid_aniso`,
`-gl_lightmode`, `-vid_dlights`, `-vid_brightmaps`, `-vid_fxaa`, `-vid_bloom`,
`-vid_ao`) and pushes them into the renderer:

```c
render_set_filter(cfg_filter);
render_set_aniso(cfg_aniso);
render_set_lightmode(cfg_lightmode);
render_set_dlights(cfg_dlights != 0);
render_set_brightmaps(cfg_brightmaps != 0);
```

## Window and render target

`open_window` sets `FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI`,
calls `InitWindow`, optionally `ToggleBorderlessWindowed`, disables the cursor,
loads the post shader, starts audio and calls `sync_render_size`.

`fit_rect` returns the largest 4:3 rectangle centered in the logical window (raylib
applies its high-DPI screen scale when drawing). `render_target` computes the
internal buffer size from the **physical** render size (`GetRenderWidth/Height`)
so Retina/HiDPI displays render at native pixels by default:

```c
static void render_target(int *w, int *h) {
  float sw = (float)GetRenderWidth(), sh = (float)GetRenderHeight();
  float fw = sh <= 0.0f || sw / sh <= 4.0f / 3.0f ? sw : sh * 4.0f / 3.0f;
  float scale = vid_scale > 0.0f ? vid_scale : 1.0f;
  int ew = vid_set_w >= 16 && vid_set_h >= 10 ? vid_set_w : 0;
  *w = ew ? ew : (int)lroundf(fw * scale);
  *h = ew ? vid_set_h : (int)lroundf(*w * (float)SCREEN_H / SCREEN_W);
  *w = *w < 16 ? 16 : *w > MAX_RES ? MAX_RES : *w;
  *h = *h < 10 ? 10 : *h > MAX_RES ? MAX_RES : *h;
}
```

`resize_frame` allocates a `uint32_t` framebuffer of `w * h` pixels, calls
`render_resize(w, h)` and recreates the GPU texture with `make_texture`.
`sync_render_size` is called every frame and reallocates only when the target size
changes (window resize, DPI change, fullscreen toggle or a scalar/scale change).

## GPU post-processing shader

`post_vs` is the standard raylib vertex layout. `post_fs` is a GLSL 330 fragment
shader with uniforms:

- `bloomStrength`
- `aoStrength`
- `fxaaStrength`
- `pixelScale`

The shader reads `texture0` (the framebuffer). RGB is color; alpha is the depth
channel written by the software renderer (0 for HUD/weapon/automap). It performs:

1. **FXAA** edge-directed blending for pixels with alpha > 0.
2. **Ambient occlusion** by comparing depth alpha in eight directions around the
   current world pixel.
3. **Bloom** by sampling bright neighbors around the pixel in two rings.
4. Opaque output: `finalColor = vec4(clamp(color, 0, 1), 1.0)`.

`load_post_shader` calls `LoadShaderFromMemory` and stores uniform locations;
`post_ready` tracks whether the shader compiled. On failure the game still runs with
default raylib presentation.

## Presenting the frame

`present` uploads the framebuffer directly to `tex`; no CPU palette conversion is
needed any more:

```c
static void present(void) {
  if (!post_ready)
    for (size_t i = 0; i < (size_t)g_fb_w * (size_t)g_fb_h; ++i)
      fb[i] |= 0xFF000000u;
  UpdateTexture(tex, fb);
  BeginDrawing();
  ClearBackground(BLACK);
  Rectangle dst = fit_rect();
  if (post_ready) {
    float scale = (float)g_fb_w / (float)SCREEN_W;
    if (loc_bloom >= 0)
      SetShaderValue(post_shader, loc_bloom, &cfg_bloom, SHADER_UNIFORM_FLOAT);
    if (loc_ao >= 0)
      SetShaderValue(post_shader, loc_ao, &cfg_ao, SHADER_UNIFORM_FLOAT);
    float fxaa = cfg_fxaa ? 1.0f : 0.0f;
    if (loc_fxaa >= 0)
      SetShaderValue(post_shader, loc_fxaa, &fxaa, SHADER_UNIFORM_FLOAT);
    if (loc_pixelscale >= 0)
      SetShaderValue(post_shader, loc_pixelscale, &scale, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(post_shader);
    DrawTexturePro(tex, (Rectangle){0, 0, (float)g_fb_w, (float)g_fb_h}, dst,
                   (Vector2){0, 0}, 0.0f, WHITE);
    EndShaderMode();
  } else {
    DrawTexturePro(tex, (Rectangle){0, 0, (float)g_fb_w, (float)g_fb_h}, dst,
                   (Vector2){0, 0}, 0.0f, WHITE);
  }
  EndDrawing();
}
```

If the shader is unavailable, the fallback sets every alpha byte to 255 so
raylib's default blend mode cannot discard depth-alpha pixels.

## Input, ticks and the frame loop

`poll_toggles` handles Tab (automap), F11 (borderless fullscreen) and Z (god mode).
`poll_keys` latches E, Space, Down and weapon keys 1-7. `read_input` builds a
`ticcmd_t` from WASD, arrows, mouse button and Shift. `run_ticks` advances the
35 Hz simulation using an accumulator, remembering the previous eye position for
interpolation. `camera` returns the interpolated `camera_t`.

`draw_world` selects the active palette first:

```c
static void draw_world(void) {
  camera_t cam = camera();
  render_set_palette(g_playpal + hud_palette() * 768);
  sound_listener(cam.x, cam.y, cam.angle);
  if (show_map)
    automap_draw(fb, &cam, map_scale);
  else
    render_frame(fb, &cam);
  hud_draw(fb, !show_map);
}
```

`frame` calls `sync_render_size`, polls input, applies mouse turn, runs ticks, zooms
the automap, draws the world and calls `present`. `main` starts the game and window,
loops until `WindowShouldClose`, then unloads the shader/texture, closes audio and
frees the framebuffer.

## Key ideas to remember

1. Config and CLI now control resolution scaling, filtering, light mode, dynamic
   lights, brightmaps and GPU post effects.
2. The internal render target is independent of the window and follows physical
   display pixels unless `vid_scalefactor` or `vid_setsize` overrides it.
3. The framebuffer is uploaded directly; colour conversion happens during software
   rendering and post-processing happens in GLSL.
4. The fallback path keeps the game playable if the post shader cannot load.
5. Simulation still runs at 35 Hz with interpolated camera rendering.
