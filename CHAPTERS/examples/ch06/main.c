/**
 * @file main.c
 * @brief Chapter 6 example: show the wall textures of a WAD with raylib
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "gfx.h"
#include "raylib.h"
#include "wad.h"
#include <stdlib.h>
#include <string.h>

// Most texture indices the list can hold.
#define MAX_LIST 8192

// Texture index of every record in every TEXTURE1 and TEXTURE2 lump.
static int tex_list[MAX_LIST];
// Number of entries in `tex_list`.
static int tex_count = 0;
// Position in `tex_list` of the texture on screen.
static int cur = 0;
// GPU copy of the texture on screen (id 0 until the first upload).
static Texture2D shown = {0};

/**
 * @brief Add the texture of every record in one TEXTUREx lump to the list
 *
 * @param l TEXTURE1 or TEXTURE2 lump
 */
static void list_lump(const lump_t *l) {
  for (int i = 0; i < wad_i32(l->data) && tex_count < MAX_LIST; ++i) {
    int t = gfx_texture((const char *)l->data + wad_i32(l->data + 4 + i * 4));
    if (t >= 0)
      tex_list[tex_count++] = t;
  }
}

/**
 * @brief Build the list from every TEXTURE1 and TEXTURE2 lump in load order
 */
static void list_textures(void) {
  for (int i = 0; i < wad_count(); ++i)
    if (strcmp(wad_lump(i)->name, "TEXTURE1") == 0 ||
        strcmp(wad_lump(i)->name, "TEXTURE2") == 0)
      list_lump(wad_lump(i));
}

/**
 * @brief Colour of one picture pixel through PLAYPAL palette 0
 *
 * @param p picture
 * @param x column
 * @param y row
 * @return RGBA colour, alpha 0 where no patch covered the pixel
 */
static Color pixel(const pic_t *p, int x, int y) {
  const uint8_t *c = g_playpal + p->px[x * p->h + y] * 3;
  return (Color){c[0], c[1], c[2], p->op[x * p->h + y] ? 255 : 0};
}

/**
 * @brief Convert a column-major picture into a row-major RGBA image
 *
 * @param p picture
 * @return image whose pixels are on the heap (free with UnloadImage)
 */
static Image to_image(const pic_t *p) {
  Color *rgba = malloc(sizeof(Color) * (size_t)(p->w * p->h));
  for (int y = 0; y < p->h; ++y)
    for (int x = 0; x < p->w; ++x)
      rgba[y * p->w + x] = pixel(p, x, y);
  return (Image){rgba, p->w, p->h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}

/**
 * @brief Make a list entry current and upload its texture to the GPU
 *
 * @param i list position, wrapped around at both ends
 */
static void show(int i) {
  cur = (i + tex_count) % tex_count;
  UnloadTexture(shown);
  Image img = to_image(gfx_tex(tex_list[cur]));
  shown = LoadTextureFromImage(img);
  UnloadImage(img);
}

/**
 * @brief Draw one frame: the texture scaled up and its name, index and size
 */
static void draw(void) {
  const pic_t *p = gfx_tex(tex_list[cur]);
  int s = 440 / p->h < 760 / p->w ? 440 / p->h : 760 / p->w;
  BeginDrawing();
  ClearBackground(DARKGRAY);
  DrawTextureEx(shown, (Vector2){20, 70}, 0.0f, (float)(s > 0 ? s : 1), WHITE);
  DrawText(TextFormat("%d/%d  index %d  %s  %dx%d", cur + 1, tex_count,
                      tex_list[cur], p->name, p->w, p->h), 20, 20, 20, RAYWHITE);
  EndDrawing();
}

/**
 * @brief Run the window until it is closed, or for 3 frames with -shot
 *
 * @param shot true to save ch06.png after 3 frames and stop
 */
static void run(bool shot) {
  for (int f = 0; !WindowShouldClose() && !(shot && f == 3); ++f) {
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_LEFT))
      show(cur + (IsKeyPressed(KEY_RIGHT) ? 1 : -1));
    draw();
  }
  if (shot)
    TakeScreenshot("ch06.png");
}

/**
 * @brief Load the WAD and graphics, then browse the wall textures
 *
 * @param argc argument count
 * @param argv [WAD path] [-shot]
 * @return 0 on success, 1 if the WAD or its graphics could not be loaded
 */
int main(int argc, char **argv) {
  bool shot = argc > 1 && strcmp(argv[argc - 1], "-shot") == 0;
  const char *path = argc > 1 + shot ? argv[1] : "../../../wad/doom1.wad";
  if (!wad_add(path) || !gfx_init() || (list_textures(), tex_count == 0))
    return 1;
  InitWindow(800, 540, "kDOOM chapter 6 - wall textures");
  SetTargetFPS(60);
  show(0);
  return run(shot), CloseWindow(), 0;
}
