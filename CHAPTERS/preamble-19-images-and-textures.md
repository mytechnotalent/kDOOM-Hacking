# Preamble 19 - Images and Textures

> **Before you start:** [Preamble 18 - Input](preamble-18-input.md)
>
> **Goal:** know the difference between a raylib `Image` and a `Texture2D`, upload
> pixels to the graphics card every frame, and draw them scaled into a rectangle, the
> way kDOOM shows its 320x200 picture.

## Why this matters

kDOOM draws its whole 3D world itself, one byte per pixel, into an array of
320 x 200 = 64000 bytes. That array lives in ordinary memory. A monitor cannot show it
directly: the picture must reach the graphics card, be turned into colours, and be
stretched to fill a window that may be 2304 x 1728 pixels.

Four raylib calls do that every frame: `UpdateTexture`, `BeginDrawing`,
`DrawTexturePro`, `EndDrawing`. Three more create and destroy the texture:
`GenImageColor`, `LoadTextureFromImage`, `UnloadImage` (and `UnloadTexture` at exit).
This preamble explains each one and the ideas behind them: pixels, pixel formats, CPU
memory versus GPU memory, and rectangles.

## Pixels and colours

### A picture is an array

A **pixel** (picture element) is one dot of a picture. A picture W pixels wide and H
pixels high is stored as W x H values, row after row, top row first. The pixel at
column `x`, row `y` is element number `y * W + x`.

Worked example for a 320 x 200 picture: the pixel at x = 10, y = 2 is element
2 x 320 + 10 = 650. The last pixel (x = 319, y = 199) is element 199 x 320 + 319 =
63999, the 64000th.

### RGBA colours

raylib describes a colour with the `Color` struct `[raylib.h:246]` - `[raylib.h:252]`:

```c
// Color, 4 components, R8G8B8A8 (32bit)
typedef struct Color {
    unsigned char r;        // Color red value
    unsigned char g;        // Color green value
    unsigned char b;        // Color blue value
    unsigned char a;        // Color alpha value
} Color;
```

Four bytes: **red**, **green**, **blue** (each 0 to 255, how much of that light) and
**alpha** (0 transparent to 255 opaque). (255, 0, 0, 255) is pure red; (0, 0, 0, 255)
is black; (255, 255, 255, 255) is white. kDOOM always uses alpha 255.

### Pixel formats

How many bytes a pixel takes, and what they mean, is the **pixel format**. raylib
lists them in the `PixelFormat` enum `[raylib.h:831]` - `[raylib.h:840]`:

```c
// Pixel formats
// NOTE: Support depends on OpenGL version and platform
typedef enum {
    PIXELFORMAT_UNCOMPRESSED_GRAYSCALE = 1, // 8 bit per pixel (no alpha)
    PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA,    // 8*2 bpp (2 channels)
    PIXELFORMAT_UNCOMPRESSED_R5G6B5,        // 16 bpp
    PIXELFORMAT_UNCOMPRESSED_R8G8B8,        // 24 bpp
    PIXELFORMAT_UNCOMPRESSED_R5G5B5A1,      // 16 bpp (1 bit alpha)
    PIXELFORMAT_UNCOMPRESSED_R4G4B4A4,      // 16 bpp (4 bit alpha)
    PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,      // 32 bpp
```

The list goes on with float and compressed formats. Counting from 1, the one kDOOM
uses, `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8`, has the value 7: 32 bits per pixel, in the
same order as the `Color` struct. So an array of `Color` is exactly a picture in this
format.

### Palette pictures

Doom does not store colours in its pictures. It stores one byte per pixel, an
**index** from 0 to 255 into a **palette**: a table of 256 colours, each 3 bytes (red,
green, blue). The palette is the `PLAYPAL` lump in the WAD (Preamble 22). In
`doom1.wad`, the first palette starts with these bytes (read from the file for this
book):

```
index 0:   0,   0,   0   (black)
index 1:  31,  23,  11   (dark brown)
index 2:  23,  15,   7
index 3:  75,  75,  75   (grey)
...
index 176: 255,  0,  0   (bright red)
```

kDOOM's renderer works with these indices; its framebuffer is
`[kDOOM src/main.c:104]` - `[kDOOM src/main.c:104]`:

```c
// Packed RGBA framebuffer (g_fb_w * g_fb_h).
```

where `SCREEN_W` is 320 and `SCREEN_H` is 200 `[kDOOM src/render.h:43]` -
`[kDOOM src/render.h:45]`. Before showing it, kDOOM must look every byte up in the
palette. Graphics cards stopped supporting palette textures directly long ago, and
raylib has no 8-bit palette pixel format (`GRAYSCALE` is 8 bits, but it means shades of
grey, not palette indices).

## Image and Texture2D

### Two places for pixels

A computer with a graphics card has two kinds of memory:

- **RAM**, main memory, used by the **CPU**. Your C arrays live here. The CPU can read
  and write any byte quickly.
- **VRAM**, video memory, on the graphics card, used by the **GPU**. The GPU can draw
  from it very fast, scaled and filtered, but the CPU cannot touch it directly. Data
  must be copied there through the graphics driver.

raylib has one struct for each. `[raylib.h:262]` - `[raylib.h:281]`:

```c
// Image, pixel data stored in CPU memory (RAM)
typedef struct Image {
    void *data;             // Image raw data
    int width;              // Image base width
    int height;             // Image base height
    int mipmaps;            // Mipmap levels, 1 by default
    int format;             // Data format (PixelFormat type)
} Image;

// Texture, tex data stored in GPU memory (VRAM)
typedef struct Texture {
    unsigned int id;        // OpenGL texture id
    int width;              // Texture base width
    int height;             // Texture base height
    int mipmaps;            // Mipmap levels, 1 by default
    int format;             // Data format (PixelFormat type)
} Texture;

// Texture2D, same as Texture
typedef Texture Texture2D;
```

Compare the first fields. An `Image` holds a **pointer** to its pixels in RAM
(`void *data`). A `Texture` holds only an **id**, a number the OpenGL driver gave it; the
pixels themselves are somewhere in VRAM where your program cannot point. Both remember
size and format. (**Mipmaps** are smaller pre-shrunk copies used when a texture is drawn
far away; kDOOM always has 1 level, the picture itself.)

`Texture2D` is just another name for `Texture` made with `typedef` `[C11 6.7.8]`.

### GenImageColor: an Image filled with one colour

Declared at `[raylib.h:1337]`:

```c
RLAPI Image GenImageColor(int width, int height, Color color);                                           // Generate image: plain color
```

Implemented at `[rtextures.c:800]` - `[rtextures.c:815]`:

```c
Image GenImageColor(int width, int height, Color color)
{
    Color *pixels = (Color *)RL_CALLOC(width*height, sizeof(Color));

    for (int i = 0; i < width*height; i++) pixels[i] = color;

    Image image = {
        .data = pixels,
        .width = width,
        .height = height,
        .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,
        .mipmaps = 1
    };

    return image;
}
```

It allocates `width*height` `Color`s on the heap (`RL_CALLOC` is `calloc` unless
raylib was built with something else; `calloc` was covered in Preamble 12), fills them,
and returns an `Image` built with a designated initializer `[C11 6.7.9]`. For kDOOM's
320 x 200 that is 64000 x 4 = 256000 bytes.

### LoadTextureFromImage: copy to the GPU

Declared at `[raylib.h:1413]`:

```c
RLAPI Texture2D LoadTextureFromImage(Image image);                                                       // Load texture from image data
```

Implemented at `[rtextures.c:4114]` - `[rtextures.c:4132]`:

```c
// Load a texture from image data
// NOTE: image is not unloaded, it must be done manually
Texture2D LoadTextureFromImage(Image image)
{
    Texture2D texture = { 0 };

    if ((image.width != 0) && (image.height != 0))
    {
        texture.id = rlLoadTexture(image.data, image.width, image.height, image.format, image.mipmaps);
    }
    else TRACELOG(LOG_WARNING, "IMAGE: Data is not valid to load texture");

    texture.width = image.width;
    texture.height = image.height;
    texture.mipmaps = image.mipmaps;
    texture.format = image.format;

    return texture;
}
```

`rlLoadTexture` (in `rlgl.h`) creates an OpenGL texture and copies the pixels into it.
Note the comment: the `Image` is **not** freed. After this call there are two copies of
the pixels, one in RAM and one in VRAM.

`rlLoadTexture` also chooses how the texture is scaled when drawn bigger or smaller
`[rlgl.h:3304]` - `[rlgl.h:3305]`:

```c
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);  // Alternative: GL_LINEAR
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);  // Alternative: GL_LINEAR
```

`GL_NEAREST` means each screen pixel takes the colour of the nearest texture pixel, with
no blending. When kDOOM's 320 x 200 picture is stretched to 2304 x 1728, every game pixel
becomes a sharp block of about 7.2 x 8.64 screen pixels (2304 / 320 by 1728 / 200): the chunky look of the original
game, not a blur. (raylib's `SetTextureFilter` `[raylib.h:1425]` could change this;
kDOOM does not call it.)

### UnloadImage and UnloadTexture

`[raylib.h:1331]` and `[raylib.h:1417]`:

```c
RLAPI void UnloadImage(Image image);                                                                     // Unload image from CPU memory (RAM)
```

```c
RLAPI void UnloadTexture(Texture2D texture);                                                             // Unload texture from GPU memory (VRAM)
```

`UnloadImage` is one line, `RL_FREE(image.data);` `[rtextures.c:617]` -
`[rtextures.c:620]`. `UnloadTexture` asks rlgl to delete the GPU texture if its id is
valid `[rtextures.c:4294]` - `[rtextures.c:4298]`:

```c
void UnloadTexture(Texture2D texture)
{
    if (texture.id > 0)
    {
        rlUnloadTexture(texture.id);
```

Every `GenImageColor` needs one `UnloadImage`, and every `LoadTextureFromImage` needs one
`UnloadTexture`, exactly like `malloc` and `free`.

### How kDOOM creates its screen texture

The end of `open_window` `[kDOOM src/main.c:371]` - `[kDOOM src/main.c:373]`:

```c
  Image img = GenImageColor(g_fb_w, g_fb_h, BLACK);
  tex = LoadTextureFromImage(img);
  UnloadImage(img);
```

1. Make a black 320 x 200 RGBA picture in RAM.
2. Make a GPU texture of the same size and format from it. This is the only reason the
   `Image` exists: `LoadTextureFromImage` needs one to learn the size and format.
3. Free the RAM copy immediately. From now on kDOOM keeps only the texture, in a
   file-scope variable `[kDOOM src/main.c:106]` - `[kDOOM src/main.c:109]`:

```c
// GPU texture the framebuffer is uploaded to.
static Texture2D tex = {0};
// Post-processing shader and its uniform locations.
static Shader post_shader = {0};
```

This must happen after `InitWindow`, because a texture needs the OpenGL context that
`InitWindow` creates.

## Updating a texture every frame

### UpdateTexture

Declared at `[raylib.h:1420]`:

```c
RLAPI void UpdateTexture(Texture2D texture, const void *pixels);                                         // Update GPU texture with new data
```

Implemented at `[rtextures.c:4333]` - `[rtextures.c:4338]`:

```c
// Update GPU texture with new data
// NOTE: pixels data must match texture.format
void UpdateTexture(Texture2D texture, const void *pixels)
{
    rlUpdateTexture(texture.id, 0, 0, texture.width, texture.height, texture.format, pixels);
}
```

It replaces the whole texture (from (0, 0), full width and height) with the pixels you
pass. Inside rlgl that becomes OpenGL's `glTexSubImage2D` `[rlgl.h:3494]`. The pointer
is `const void *` because raylib only reads your array, and accepts any pixel format;
the **NOTE** is the important rule: the bytes must be in the texture's format. For
kDOOM's texture that means 320 x 200 `Color` values, 256000 bytes.

Updating an existing texture is much cheaper than creating a new one every frame with
`LoadTextureFromImage` and `UnloadTexture`, which would allocate and free GPU memory 60
times a second.

### kDOOM's conversion: palette to RGBA

kDOOM keeps a second array, of colours `[kDOOM src/main.c:105]` -
`[kDOOM src/main.c:105]`:

```c
static uint32_t *fb = NULL;
```

and fills it from the byte framebuffer every frame in `convert`
`[kDOOM src/main.c:654]` - `[kDOOM src/main.c:655]`:

```c
 * occlusion. If the post-processing shader is unavailable, force it opaque
 * so raylib's default blending cannot discard pixels.
```

Conceptually (Chapter 34 explains each token):

- `g_playpal` points to the `PLAYPAL` lump, which holds several 768-byte palettes one
  after another (256 colours x 3 bytes = 768). `hud_palette()` picks which one: 0 is
  normal, others are tinted red when you are hurt, gold when you pick something up, or
  green with the radiation suit (Chapter 32). So `pal` points at the chosen palette.
- For each of the 64000 pixels, the index `fb[i]` selects 3 bytes at
  `pal[fb[i] * 3]`, `+ 1` and `+ 2`: red, green, blue. A compound literal
  `[C11 6.5.2.5]` builds the `Color` with alpha 255.

Worked example: `fb[i]` is 176 and the palette is the normal one. `fb[i] * 3` = 528, so
red = `pal[528]` = 255, green = `pal[529]` = 0, blue = `pal[530]` = 0 (the bytes shown
earlier for index 176). The pixel becomes `(Color){255, 0, 0, 255}`, bright red.

Changing the palette costs nothing extra: the same loop simply reads from a different
768-byte table. That is how Doom does its full-screen red flash without redrawing the
world.

## Drawing a texture scaled

### Rectangles

`[raylib.h:254]` - `[raylib.h:260]`:

```c
// Rectangle, 4 components
typedef struct Rectangle {
    float x;                // Rectangle top-left corner position x
    float y;                // Rectangle top-left corner position y
    float width;            // Rectangle width
    float height;           // Rectangle height
} Rectangle;
```

Screen and texture coordinates in raylib start at the top-left corner, with x growing
to the right and y growing **down**.

### DrawTexturePro

Declared at `[raylib.h:1433]`:

```c
RLAPI void DrawTexturePro(Texture2D texture, Rectangle source, Rectangle dest, Vector2 origin, float rotation, Color tint); // Draw a part of a texture defined by a rectangle with 'pro' parameters
```

The parameters:

| Parameter | Meaning | kDOOM passes |
|-----------|---------|--------------|
| `texture` | What to draw | `tex` |
| `source` | Which part of the texture, in texture pixels | `{0, 0, 320, 200}`: all of it |
| `dest` | Where on the screen, in window pixels; the source is stretched to fill it | `fit_rect()` |
| `origin` | Rotation centre, relative to `dest` | `{0, 0}` |
| `rotation` | Degrees | `0.0f` |
| `tint` | Colour multiplied with the texture; `WHITE` leaves it unchanged | `WHITE` |

The implementation starts at `[rtextures.c:4490]`. With rotation 0 it only computes the
four corners of `dest` `[rtextures.c:4512]` - `[rtextures.c:4520]`:

```c
        if (rotation == 0.0f)
        {
            float x = dest.x - origin.x;
            float y = dest.y - origin.y;
            topLeft = (Vector2){ x, y };
            topRight = (Vector2){ x + dest.width, y };
            bottomLeft = (Vector2){ x, y + dest.height };
            bottomRight = (Vector2){ x + dest.width, y + dest.height };
        }
```

and then draws one quad (four-cornered shape) with the texture, giving each corner a
texture coordinate made by dividing the source rectangle by the texture size
`[rtextures.c:4543]` - `[rtextures.c:4552]`:

```c
        rlSetTexture(texture.id);
        rlBegin(RL_QUADS);

            rlColor4ub(tint.r, tint.g, tint.b, tint.a);
            rlNormal3f(0.0f, 0.0f, 1.0f);                          // Normal vector pointing towards viewer

            // Top-left corner for texture and quad
            if (flipX) rlTexCoord2f((source.x + source.width)/width, source.y/height);
            else rlTexCoord2f(source.x/width, source.y/height);
            rlVertex2f(topLeft.x, topLeft.y);
```

For kDOOM's full source rectangle the top-left texture coordinate is (0/320, 0/200) =
(0, 0) and the bottom-right is (320/320, 200/200) = (1, 1): the whole texture, stretched
over the destination rectangle by the GPU. The quad is added to raylib's batch and
actually drawn when `EndDrawing` flushes it (Preamble 17).

### kDOOM's present

`[kDOOM src/main.c:657]` - `[kDOOM src/main.c:685]`:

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

Bytes -> colours (CPU) -> texture (GPU) -> clear window to black -> stretched quad ->
swap to screen.

### The largest 4:3 rectangle

Doom's 320 x 200 picture was shown on 4:3 monitors (for example 640 x 480), so its
pixels were not square: each one was 20% taller than wide (200 rows stretched over the
height that 240 square pixels would fill, 240 / 200 = 1.2). kDOOM keeps that shape by
always drawing into a 4:3 rectangle, as large as fits, centred `[kDOOM src/main.c:653]` -
`[kDOOM src/main.c:653]`:

```c
 * The alpha channel of the software framebuffer stores depth for ambient
```

The idea:

- If the window is wider than 4:3 (`sw / sh > 4/3`), height is the limit: the picture is
  as tall as the window and `sh * 4/3` wide, with black bars left and right.
- Otherwise width is the limit: the picture is as wide as the window, `w * 0.75` (= 3/4)
  tall, with bars above and below (or none if the window is exactly 4:3).
- Centre it: the leftover space is split equally, `(sw - w) / 2` and `(sh - h) / 2`.

Worked examples:

| Window | `sw / sh` | `w` | `h` | `dest` rectangle |
|--------|-----------|-----|-----|------------------|
| 2304 x 1728 | 1.333 (not > 1.333) | 2304 | 1728 | (0, 0, 2304, 1728): fills the window |
| 1920 x 1080 | 1.778 | 1080 x 4/3 = 1440 | 1080 | (240, 0, 1440, 1080): bars of 240 left and right |
| 800 x 480 | 1.667 | 640 | 480 | (80, 0, 640, 480) |
| 1000 x 1000 | 1.0 | 1000 | 750 | (0, 125, 1000, 750): bars of 125 above and below |

`ClearBackground(BLACK)` paints the bars.

## Try it

This program does what kDOOM does with a made-up palette and a made-up "renderer": it
fills a 320 x 200 byte framebuffer with a moving diagonal pattern, converts it through a
256-colour palette into RGBA, uploads it, and draws it into the largest 4:3 rectangle of
an 800 x 480 window.

1. Create `image.c` in your experiment folder:

   ```c
   #include "raylib.h"
   #include <stdint.h>
   #include <stdio.h>

   #define W 320
   #define H 200

   static uint8_t fb[W * H];
   static uint8_t pal[256 * 3];
   static Color rgba[W * H];

   static Rectangle fit_rect(void) {
     float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
     float w = sw / sh > 4.0f / 3.0f ? sh * 4.0f / 3.0f : sw, h = w * 0.75f;
     return (Rectangle){(sw - w) / 2, (sh - h) / 2, w, h};
   }

   int main(void) {
     for (int i = 0; i < 256; ++i)
       pal[i * 3] = (uint8_t)i, pal[i * 3 + 1] = (uint8_t)(255 - i),
       pal[i * 3 + 2] = 128;
     InitWindow(800, 480, "Preamble 19: images and textures");
     Image img = GenImageColor(W, H, BLACK);
     Texture2D tex = LoadTextureFromImage(img);
     UnloadImage(img);
     int frame = 0;
     while (!WindowShouldClose() && GetTime() < 3.0) {
       for (int y = 0; y < H; ++y)
         for (int x = 0; x < W; ++x)
           fb[y * W + x] = (uint8_t)(x + y + frame);
       for (int i = 0; i < W * H; ++i)
         rgba[i] = (Color){pal[fb[i] * 3], pal[fb[i] * 3 + 1],
                           pal[fb[i] * 3 + 2], 255};
       UpdateTexture(tex, rgba);
       BeginDrawing();
       ClearBackground(BLACK);
       DrawTexturePro(tex, (Rectangle){0, 0, W, H}, fit_rect(), (Vector2){0, 0},
                      0.0f, WHITE);
       EndDrawing();
       ++frame;
     }
     Rectangle r = fit_rect();
     printf("texture id %u, %dx%d, format %d\n", tex.id, tex.width, tex.height,
            tex.format);
     printf("dest rectangle x=%.0f y=%.0f w=%.0f h=%.0f\n", r.x, r.y, r.width,
            r.height);
     printf("fb[0]=%d -> rgba(%d,%d,%d,%d)\n", fb[0], rgba[0].r, rgba[0].g,
            rgba[0].b, rgba[0].a);
     UnloadTexture(tex);
     CloseWindow();
     return 0;
   }
   ```

   The palette is invented: index `i` is red `i`, green `255 - i`, blue 128. The
   "renderer" writes `x + y + frame` into each byte; the cast to `uint8_t` keeps only
   the low 8 bits (the value modulo 256, `[C11 6.3.1.3]`), so the pattern wraps around
   and slides one step per frame.

2. Compile:

   ```sh
   gcc -std=c11 -O2 -Wall -Wextra image.c -o image.exe -I C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/include -L C:/Users/you/Desktop/kDOOM/vendor/raylib-5.5_win64_mingw-w64/lib -lraylib -lopengl32 -lgdi32 -lwinmm
   ```

3. Run it (`timeout 5 ./image.exe` in Git Bash). You should see an 800 x 480 window
   with black bars 80 pixels wide on the left and right, and between them a 640 x 480
   area of diagonal colour bands moving across it. It closes after 3 seconds.

4. The program printed this for us (between raylib's log lines):

   ```
   INFO: TEXTURE: [ID 3] Texture loaded successfully (320x200 | R8G8B8A8 | 1 mipmaps)
   texture id 3, 320x200, format 7
   dest rectangle x=80 y=0 w=640 h=480
   fb[0]=254 -> rgba(254,1,128,255)
   INFO: TEXTURE: [ID 3] Unloaded texture data from VRAM (GPU)
   ```

   - Texture id 3: ids 1 and 2 were taken by raylib's own default texture and font
     texture, created in `InitWindow`.
   - Format 7 is `PIXELFORMAT_UNCOMPRESSED_R8G8B8A8`, set by `GenImageColor`.
   - The destination rectangle matches the 800 x 480 row of the table above.
   - The `fb[0]` value depends on how many frames ran (it is `frame` modulo 256 for the
     last frame), so yours will differ; check that the colour is (value, 255 - value,
     128, 255).

5. Experiments:
   - Change `fit_rect()` in the `DrawTexturePro` call to
     `(Rectangle){0, 0, 800, 480}`. The picture now fills the window but is stretched
     sideways.
   - Change the source rectangle to `(Rectangle){0, 0, 160, 100}`. Only the top-left
     quarter of the texture is drawn, magnified to fill the same area. Look closely:
     the pixels are sharp squares, because of `GL_NEAREST`.
   - Remove `UnloadTexture(tex);`. The program still works, but raylib no longer logs
     that texture being unloaded: a GPU memory leak (harmless here only because the
     program ends right after).

## Checkpoint

You can now:

- locate a pixel in a row-by-row array;
- explain RGBA colours, pixel formats and palette pictures;
- say what lives in an `Image` and what lives in a `Texture2D`;
- create a texture with `GenImageColor` + `LoadTextureFromImage` + `UnloadImage`;
- update it every frame with `UpdateTexture`, with data in the texture's format;
- draw it scaled with `DrawTexturePro` and its source and destination rectangles;
- compute the largest centred 4:3 rectangle for any window size.

## Exercises

1. In a 320 x 200 picture stored row by row, which element is the pixel at x = 100,
   y = 50? Which pixel is element 32160?
2. How many bytes does `UpdateTexture` read from kDOOM's `rgba` array each frame? How
   many bytes is `fb`?
3. Why does kDOOM call `UnloadImage(img)` straight after `LoadTextureFromImage`? What
   would happen if it called `UnloadTexture(tex)` there instead?
4. Using the first palette bytes shown above, what `Color` does `convert` produce for a
   framebuffer byte of 3?
5. Compute `fit_rect()` for a 1280 x 1024 window.
6. What would go wrong if kDOOM passed its byte array `fb` to `UpdateTexture` instead of
   `rgba`?
7. Why does each game pixel look like a sharp block rather than a blur when kDOOM's
   window is large?

## Answers

1. 50 x 320 + 100 = 16100. Element 32160: 32160 / 320 = 100 remainder 160, so x = 160,
   y = 100, the centre of the picture.
2. 320 x 200 x 4 = 256000 bytes (`sizeof(Color)` is 4: four `unsigned char` fields).
   `fb` is 64000 bytes.
3. The `Image` was only needed to create the texture; `LoadTextureFromImage` copies the
   pixels to the GPU and does not free the image `[rtextures.c:4115]`, so kDOOM frees
   the RAM copy itself to avoid a 256000-byte leak. Unloading the texture instead would
   delete the GPU copy, and every later `UpdateTexture` and `DrawTexturePro` would refer
   to a texture that no longer exists.
4. Index 3 is (75, 75, 75), so `(Color){75, 75, 75, 255}`: grey.
5. 1280 / 1024 = 1.25, not greater than 1.333, so `w` = 1280 and `h` = 1280 x 0.75 =
   960; `dest` = ((1280 - 1280) / 2, (1024 - 960) / 2, 1280, 960) = (0, 32, 1280, 960):
   bars of 32 pixels above and below.
6. `UpdateTexture` expects data in the texture's format, R8G8B8A8
   (`// NOTE: pixels data must match texture.format`, `[rtextures.c:4334]`). It would
   read 256000 bytes starting at `fb`, which is only 64000 bytes long: it would read
   past the end of the array (undefined behaviour), and the bytes it did read would be
   misinterpreted as RGBA.
7. The texture is created with `GL_NEAREST` for magnification `[rlgl.h:3304]`, so each
   screen pixel copies the nearest texture pixel without blending.

> **Next:** [Preamble 20 - Sound](preamble-20-sound.md)
