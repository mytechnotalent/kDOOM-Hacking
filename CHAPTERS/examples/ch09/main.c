/**
 * @file main.c
 * @brief Chapter 9 example: draw the linedefs of E1M1 as a 2D map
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
#include "map.h"
#include "raylib.h"
#include "wad.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Window width in pixels.
#define WIN_W 1024
// Window height in pixels.
#define WIN_H 768
// Empty border around the map in pixels.
#define MARGIN 20.0f
// WAD used when no path is given on the command line.
#define DEFAULT_WAD "../../../wad/doom1.wad"

// Pixels per map unit.
static float scale = 1.0f;
// Smallest vertex x in the map (starts above any real x).
static float min_x = 1e9f;
// Largest vertex y in the map (starts below any real y).
static float max_y = -1e9f;

/**
 * @brief Convert a map point to a window point (map y grows up, window y down)
 *
 * @param x map x
 * @param y map y
 * @return window position in pixels
 */
static Vector2 to_screen(float x, float y) {
  return (Vector2){MARGIN + (x - min_x) * scale, MARGIN + (max_y - y) * scale};
}

/**
 * @brief Choose scale, min_x and max_y so the whole map fits the window
 */
static void fit_map(void) {
  float max_x = -1e9f, min_y = 1e9f;
  for (int i = 0; i < g_map.num_verts; ++i)
    min_x = fminf(min_x, g_map.verts[i].x),
    max_x = fmaxf(max_x, g_map.verts[i].x),
    min_y = fminf(min_y, g_map.verts[i].y),
    max_y = fmaxf(max_y, g_map.verts[i].y);
  scale = fminf((WIN_W - 2 * MARGIN) / (max_x - min_x),
                (WIN_H - 2 * MARGIN) / (max_y - min_y));
}

/**
 * @brief Draw one linedef: red if one-sided, gray if two-sided
 *
 * @param l linedef
 */
static void draw_line(const line_t *l) {
  DrawLineV(to_screen(l->v1->x, l->v1->y), to_screen(l->v2->x, l->v2->y),
            l->back ? GRAY : RED);
}

/**
 * @brief Draw every linedef and the player 1 start
 */
static void draw_map(void) {
  for (int i = 0; i < g_map.num_lines; ++i)
    draw_line(&g_map.lines[i]);
  for (int i = 0; i < g_map.num_things; ++i)
    if (g_map.things[i].type == 1)
      DrawCircleV(to_screen(g_map.things[i].x, g_map.things[i].y), 4.0f,
                  YELLOW);
}

/**
 * @brief Draw one frame: background, map and a caption
 */
static void draw_frame(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_map();
  DrawText(TextFormat("E1M1: %d lines, %d sectors", g_map.num_lines,
                      g_map.num_sectors), 10, 10, 20, RAYWHITE);
  EndDrawing();
}

/**
 * @brief Load the WAD, its graphics and the map E1M1
 *
 * @param path WAD file path
 * @return true on success
 */
static bool load_map(const char *path) {
  return wad_add(path) && gfx_init() && map_load("E1M1");
}

/**
 * @brief Run the window until it is closed, or for 3 frames with -shot
 *
 * @param shot true to save ch09.png after the third frame and stop
 */
static void run(bool shot) {
  for (int frame = 0; !WindowShouldClose() && !(shot && frame == 3); ++frame)
    draw_frame();
  if (shot)
    TakeScreenshot("ch09.png");
}

/**
 * @brief Program entry point
 *
 * @param argc argument count
 * @param argv arguments: optional WAD path, optional -shot last
 * @return 0 on success, 1 if E1M1 could not be loaded
 */
int main(int argc, char **argv) {
  bool shot = argc > 1 && strcmp(argv[argc - 1], "-shot") == 0;
  if (!load_map(argc > 1 + shot ? argv[1] : DEFAULT_WAD))
    return printf("could not load E1M1\n"), 1;
  fit_map();
  InitWindow(WIN_W, WIN_H, "kDOOM chapter 9 - E1M1 line map");
  SetTargetFPS(35);
  run(shot);
  CloseWindow();
  return 0;
}
