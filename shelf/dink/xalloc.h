// (gnulib's, as far as the game asks for it)
#pragma once
#include <stdlib.h>
#include <string.h>
void xalloc_die(void);
static inline void *xmalloc(size_t n) { void *p = malloc(n ? n : 1); if (!p) xalloc_die(); return p; }
static inline void *xrealloc(void *a, size_t n) { void *p = realloc(a, n ? n : 1); if (!p) xalloc_die(); return p; }
#define XZALLOC(t) ((t *)memset(xmalloc(sizeof(t)), 0, sizeof(t)))
