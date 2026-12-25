// Lists taken apart by place. `[a, b, c]` in a `let` or among a function's parameters asks the list for its iterator, one value after the other. The script engine's second compiler (JavaScriptCore 2.52's DFG)
// has a fault there: a function that was made fast with lists of two, and then gets one of three, forgets on its way back to the slow code that it was walking a plain list, and says "undefined is not a
// function", in every picture from then on (Vesperwrithe's rain did, December 2026). So before a game's scripts are run, such patterns are written as `{0: a, 1: b, 2: c}`: the same values, no iterator, and
// no slower. Left as they are: patterns with a rest (`...r`), lists that come from an iterator, and whatever is not surely a pattern. If anything looks odd, the whole text is given back untouched.
#include "page.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
typedef struct { char *b; size_t n, cap; bool bad; } Out;
static void put(Out *o, const char *s, size_t n) { if (o->n + n + 1 > o->cap) { size_t c = (o->n + n) * 5 / 4 + 4096; char *b = realloc(o->b, c); if (!b) { o->bad = true; return; } o->b = b; o->cap = c; } memcpy(o->b + o->n, s, n); o->n += n; }
static bool id_(int c) { return isalnum((unsigned char)c) || c == '_' || c == '$' || (c & 0x80); }
static const char *blank_(const char *p) { for (;;) { while (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r') p++; if (*p == '/' && p[1] == '/') { while (*p && *p != '\n') p++; } else if (*p == '/' && p[1] == '*') { const char *e = strstr(p + 2, "*/"); if (!e) return p; p = e + 2; } else return p; } }
static const char *quoted(const char *p) { char q = *p++; while (*p && *p != q && *p != '\n') p += *p == '\\' && p[1] ? 2 : 1; return *p == q ? p + 1 : NULL; }
static const char *value(const char *p) {      // what stands after a `=` in a pattern, up to the comma or bracket behind it. NULL: too much for this
  int deep = 0; for (; *p; p++) { if (*p == '"' || *p == '\'') { p = quoted(p); if (!p) return NULL; p--; } else if (*p == '`' || *p == '/') return NULL; else if (strchr("([{", *p)) deep++; else if (strchr(")]}", *p)) { if (!deep) return p; deep--; } else if (*p == ',' && !deep) return p; } return NULL; }
static const char *pattern(const char *p, Out *o, int *many) {      // at a `[`: the pattern written into `o`, and where it ends. NULL: it is none
  char t[16]; int i = 0; put(o, "{", 1); p = blank_(p + 1); for (;; i++) { if (*p == ',') { p = blank_(p + 1); continue; } if (*p == ']') break; if (put(o, t, (size_t)snprintf(t, sizeof t, "%s%d:", many[0] ? "," : "", i)), 0) return NULL;
    if (*p == '[') { int m = 0; p = pattern(p, o, &m); if (!p) return NULL; } else if (id_(*p) && !isdigit((unsigned char)*p)) { const char *a = p; while (id_(*p)) p++; put(o, a, (size_t)(p - a)); } else return NULL;
    many[0]++; p = blank_(p); if (*p == '=' && p[1] != '=' && p[1] != '>') { const char *a = p; p = value(p + 1); if (!p) return NULL; put(o, a, (size_t)(p - a)); } if (*p == ',') { p = blank_(p + 1); continue; } if (*p != ']') return NULL; break; }
  put(o, "}", 1); return p + 1;
}
static bool word(const char *a, size_t n, const char *l) { char w[16]; if (n > 12) return false; w[0] = ' '; memcpy(w + 1, a, n); w[n + 1] = ' '; w[n + 2] = 0; return strstr(l, w); }
static bool params(const char *p) {      // behind a pattern in round brackets: do they end, and is what follows a function's body?
  int deep = 0; for (const char *e = p + 4000; *p && p < e; p++) { if (*p == '"' || *p == '\'') { p = quoted(p); if (!p) return false; p--; } else if (*p == '`') return false; else if (strchr("([{", *p)) deep++; else if (strchr(")]}", *p)) { if (!deep) { if (*p != ')') return false; p = blank_(p + 1); return (*p == '=' && p[1] == '>') || *p == '{'; } deep--; } } return false; }
char *lists_plain(const char *s, int *n) {
  Out o = {0}, q = {0}; char open[4000]; int deep = 0; const char *p = s, *from = s, *w = NULL; size_t wn = 0; char was = 0; bool ok = true; *n = 0;      // was: the last sign that counts; w: the word it ended, if it was one. open: the brackets that stand open; `i`: round ones behind if, for ...; `t`: the ${ of a template
  while (*p && ok) {
    const char *a = p; if (strchr(" \n\t\r", *p)) { p++; continue; } if (*p == '/' && (p[1] == '/' || p[1] == '*')) { p = blank_(p); if (p == a) { ok = false; break; } continue; }
    if (id_(*p)) { while (id_(*p) || (*p == '.' && isdigit((unsigned char)*a) && isalnum((unsigned char)p[1]))) p++; w = a; wn = (size_t)(p - a); if (was == '.') wn = 99; was = 'w'; continue; }
    if (*p == '"' || *p == '\'') { p = quoted(p); if (!p) { ok = false; break; } was = '"'; continue; }
    if (*p == '`' || (*p == '}' && deep && open[deep - 1] == 't')) { if (*p == '}') deep--; for (p++; *p && *p != '`' && !(*p == '$' && p[1] == '{'); p++) if (*p == '\\' && p[1]) p++; if (!*p) { ok = false; break; } if (*p == '$') { if (deep >= 3999) { ok = false; break; } open[deep++] = 't'; p += 2; was = '{'; } else { p++; was = '"'; } continue; }
    if (*p == '/' && (was == 'w' ? word(w, wn, " return typeof case in of delete void throw new else do await yield instanceof ") : was != ')' && was != ']' && was != '"')) { bool set = false; for (p++; *p && *p != '\n' && (*p != '/' || set); p++) { if (*p == '\\' && p[1]) p++; else if (*p == '[') set = true; else if (*p == ']') set = false; } if (*p != '/') { ok = false; break; } p++; was = '"'; continue; }
    if (*p == '[') { bool let = was == 'w' && word(w, wn, " let const var "), in = !let && deep && open[deep - 1] == '(' && (was == '(' || was == ','), next = was == ',' || was == '('; int many = 0; q.n = 0; const char *e = let || next ? pattern(p, &q, &many) : NULL;
      if (e && many > 1) { const char *f = blank_(e); bool eq = *f == '=' && f[1] != '=' && f[1] != '>'; const char *r = f + 1, *end = r; while (*end && *end != ';' && end - r < 160) end++; char rest[164] = ""; if (eq) memcpy(rest, r, (size_t)(end - r)); bool walks = eq && (strstr(rest, "new Set") || strstr(rest, "new Map") || strstr(rest, ".values(") || strstr(rest, ".keys(") || strstr(rest, ".entries(") || strstr(rest, "matchAll("));
        if (!walks && ((let && (eq || (f[0] == 'o' && f[1] == 'f' && !id_(f[2])))) || (in && (*f == ',' || *f == ')' || eq) && params(f)))) { put(&o, from, (size_t)(p - from)); if (p > s && id_(p[-1])) put(&o, " ", 1); put(&o, q.b, q.n); from = p = e; was = '}'; ++*n; if (*f == 'o') { put(&o, " ", 1); } continue; } } }
    if (strchr("([{", *p)) { if (deep >= 3999) { ok = false; break; } open[deep++] = *p == '(' && was == 'w' && word(w, wn, " if for while switch with ") ? 'i' : *p; } else if (strchr(")]}", *p)) { if (!deep) { ok = false; break; } char k = open[--deep]; if ((*p == ')' && k != '(' && k != 'i') || (*p == ']' && k != '[') || (*p == '}' && k != '{')) { ok = false; break; } }
    was = *p++;
  }
  put(&o, from, (size_t)(p - from)); put(&o, "", 1); free(q.b); if (!ok || deep || o.bad || q.bad) { vlog("its lists are left as they are (%s, at %ld)", o.bad || q.bad ? "no memory" : "not understood", (long)(p - s)); free(o.b); *n = 0; return NULL; } return o.b;
}
