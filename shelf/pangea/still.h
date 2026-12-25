// still.h: shapes that do not change (the ground, the models) lie with the graphics chip and are not handed over anew for every picture. The game knows a shape by where its points are: still_keep(points) once they are made, still_change(points) when they are written again, still_drop(points) before
// they are given back. Corners by 16 bits, which is what the Pi 3's chip counts in. Included by the one file that draws
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
typedef struct Still { struct Still *next; const void *key; GLuint at[2]; int fresh, bad; ptrdiff_t part[8]; } Still;
static Still *stills[1024];
static Still **still_of(const void *p) { Still **s = &stills[((size_t)p >> 4 ^ (size_t)p >> 15) & 1023]; while (*s && (*s)->key != p) s = &(*s)->next; return s; }
void still_keep(const void *p) { Still **s = still_of(p); if (!p || *s) return; *s = (Still *)calloc(1, sizeof **s); (*s)->key = p; }
void still_change(const void *p) { Still *s = p ? *still_of(p) : NULL; if (s) s->fresh = 0; }
void still_drop(const void *p) { Still **s = still_of(p), *o = *s; if (!p || !o) return; *s = o->next; if (o->at[0]) glDeleteBuffers(2, o->at); free(o); }
// for one that is kept: its lists are taken from the chip until still_done(), and `list` holds where each of them begins there (NULL stays NULL). 0: not kept, drawn as ever
static int still_bind(int points, int corners, const GLuint *corner, int n, const void **list, const int *size) {
  Still *s = *still_of(list[0]);
  if (!s || s->bad || corners <= 0) return 0;
  if (!s->at[0]) glGenBuffers(2, s->at);
  glBindBuffer(GL_ARRAY_BUFFER, s->at[0]); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s->at[1]);
  if (!s->fresh) {
    ptrdiff_t all = 0; GLushort *c = (GLushort *)malloc(corners * sizeof *c); if (points > 65535 || !c) { s->bad = 1; free(c); glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); return 0; }
    for (int i = 0; i < n; i++) if (list[i]) { s->part[i] = all; all += (ptrdiff_t)points * size[i]; }
    glBufferData(GL_ARRAY_BUFFER, all, NULL, GL_STATIC_DRAW); for (int i = 0; i < n; i++) if (list[i]) glBufferSubData(GL_ARRAY_BUFFER, s->part[i], (ptrdiff_t)points * size[i], list[i]);
    for (int i = 0; i < corners; i++) c[i] = (GLushort)corner[i];
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, corners * sizeof *c, c, GL_STATIC_DRAW); free(c); s->fresh = 1; }
  for (int i = 0; i < n; i++) if (list[i]) list[i] = (const void *)s->part[i];
  return 1; }
static void still_done(void) { glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); }
