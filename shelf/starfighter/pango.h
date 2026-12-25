// In the place of <pango/pango-break.h>: where a line may be broken, for a game in English: after a space.
#pragma once
typedef struct { unsigned is_line_break : 1, is_mandatory_break : 1, is_white : 1; } PangoLogAttr;
static inline void pango_get_log_attrs(const char *t, int n, int level, void *lang, PangoLogAttr *a, int m) { (void)level; (void)lang; int k = 0; for (int i = 0; i <= n && k < m; i++) { if ((t[i] & 0xc0) == 0x80) continue; a[k].is_line_break = (i && t[i - 1] == ' ') || i == n; a[k].is_mandatory_break = i == n; a[k].is_white = t[i] == ' '; k++; } }
