/**
 * @file main.c
 * @brief Chapter 25 example: play DSPISTOL from doom1.wad with sound.c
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

#include "raylib.h"
#include "sound.h"
#include "wad.h"
#include <stdio.h>
#include <time.h>

/**
 * @brief Wait for a number of seconds using the C11 wall clock
 *
 * @param seconds time to wait
 */
static void wait_seconds(double seconds) {
  struct timespec a, b;
  timespec_get(&a, TIME_UTC);
  do
    timespec_get(&b, TIME_UTC);
  while ((double)(b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9 <
         seconds);
}

/**
 * @brief Play one shot, report it and wait for it to finish
 *
 * @param what text to print
 * @param x source x (the listener is at 0, 0 facing east)
 * @param y source y
 */
static void shot(const char *what, float x, float y) {
  printf("PISTOL %s at (%.0f, %.0f)\n", what, x, y);
  sound_play("PISTOL", x, y);
  wait_seconds(0.8);
}

/**
 * @brief Load doom1.wad, open audio and play DSPISTOL from three places
 *
 * @param argc argument count
 * @param argv argv[1] is an optional WAD path
 * @return 0 on success, 1 if the WAD cannot be loaded
 */
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "../../../wad/doom1.wad";
  if (!wad_add(path))
    return printf("cannot load %s\n", path), 1;
  int i = wad_find("DSPISTOL");
  printf("DSPISTOL is lump %d, %d bytes\n", i, (int)wad_lump(i)->size);
  sound_init();
  sound_listener(0.0f, 0.0f, 0.0f);
  shot("center", 0.0f, 0.0f);
  shot("left", 0.0f, 400.0f);
  shot("right, far", 0.0f, -900.0f);
  sound_close();
  return 0;
}
