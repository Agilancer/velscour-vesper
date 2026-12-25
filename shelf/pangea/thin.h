// thin.h: a picture with nothing to be seen through in it goes to the graphics chip in sixteen bits, not thirty-two, with a grain laid in so that no bands show. The console has 1 GB for everything, and the later games have some 200 MB of pictures a level
#pragma once
#include <malloc.h>
// and what a level gave back goes back to the machine: big pieces of memory each on their own, not in one heap that only grows
__attribute__((constructor)) static void thin_memory(void) { mallopt(M_MMAP_THRESHOLD, 1 << 16); mallopt(M_TRIM_THRESHOLD, 1 << 20); }
static void thin_picture(GLenum to, GLint level, GLint form, GLsizei w, GLsizei h, GLint edge, GLenum from, GLenum type, const void *px) {
  static const unsigned char grain[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  const unsigned char *p = px; const int n = w * h, four = from == GL_RGBA; unsigned short *few = 0; int i = n;
  if (px && type == GL_UNSIGNED_BYTE && (four || from == GL_RGB) && n >= 64 * 64) { for (i = four ? 0 : n; i < n && p[i * 4 + 3] == 255; i++) {} if (i == n) few = (unsigned short *)SDL_malloc(n * 2); }
  if (!few) { glTexImage2D(to, level, form, w, h, edge, from, type, px); return; }
  for (int y = i = 0; y < h; y++) for (int x = 0; x < w; x++, i++, p += four ? 4 : 3) { const int g = grain[y & 3][x & 3], r = p[0] + g / 2, v = p[1] + g / 4, b = p[2] + g / 2; few[i] = (r > 255 ? 255 : r) >> 3 << 11 | (v > 255 ? 255 : v) >> 2 << 5 | (b > 255 ? 255 : b) >> 3; }
  glPixelStorei(GL_UNPACK_ALIGNMENT, 2); glTexImage2D(to, level, GL_RGB5, w, h, edge, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, few); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); SDL_free(few); }
#define glTexImage2D thin_picture
