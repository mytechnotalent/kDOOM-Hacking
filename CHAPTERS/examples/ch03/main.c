/**
 * @file main.c
 * @brief Chapter 3 example: print the header and directory of a WAD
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

#include "wad.h"
#include <stdio.h>

// WAD loaded when no path is given on the command line.
#define DEFAULT_WAD "../../../wad/doom1.wad"
// Number of directory entries to print.
#define SHOW 20

/**
 * @brief Read bytes from a file at a byte offset
 *
 * @param path file system path
 * @param pos byte offset from the start of the file
 * @param out destination buffer
 * @param n number of bytes to read
 * @return true if all n bytes were read
 */
static bool read_at(const char *path, long pos, uint8_t *out, size_t n) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  bool ok = fseek(f, pos, SEEK_SET) == 0 && fread(out, 1, n, f) == n;
  return fclose(f), ok;
}

/**
 * @brief Print the three fields of a 12-byte WAD header
 *
 * @param h header bytes
 */
static void print_header(const uint8_t *h) {
  printf("identification: %.4s\n", (const char *)h);
  printf("numlumps:       %d\n", (int)wad_i32(h + 4));
  printf("infotableofs:   %d\n", (int)wad_i32(h + 8));
}

/**
 * @brief Print one directory entry: index, name, file offset and size
 *
 * @param path WAD path, to read the 16-byte entry for its file offset
 * @param dir byte offset of the directory
 * @param i lump index
 */
static void print_lump(const char *path, int32_t dir, int i) {
  uint8_t e[16];
  const lump_t *l = wad_lump(i);
  if (!read_at(path, dir + i * 16L, e, sizeof(e)))
    return;
  printf("%5d  %-8s  %10d  %8d\n", i, l->name, (int)wad_i32(e), (int)l->size);
}

/**
 * @brief Print the first SHOW lumps as a table
 *
 * @param path WAD path
 * @param dir byte offset of the directory
 */
static void print_table(const char *path, int32_t dir) {
  printf("\nindex  name          offset      size\n");
  for (int i = 0; i < SHOW && i < wad_count(); ++i)
    print_lump(path, dir, i);
  printf("\n");
}

/**
 * @brief Look a lump up by name and print the result
 *
 * @param name lump name
 */
static void print_find(const char *name) {
  int i = wad_find(name);
  if (i < 0)
    printf("wad_find(\"%s\") = -1 (not found)\n", name);
  else
    printf("wad_find(\"%s\") = %d, size %d bytes\n", name, i,
           (int)wad_lump(i)->size);
}

/**
 * @brief Program entry point
 *
 * @param argc argument count
 * @param argv arguments; argv[1] is an optional WAD path
 * @return 0 on success, 1 if the WAD cannot be loaded
 */
int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : DEFAULT_WAD;
  uint8_t h[12];
  if (!read_at(path, 0, h, sizeof(h)) || !wad_add(path))
    return fprintf(stderr, "cannot load %s\n", path), 1;
  print_header(h);
  print_table(path, wad_i32(h + 8));
  print_find("PLAYPAL");
  return 0;
}
