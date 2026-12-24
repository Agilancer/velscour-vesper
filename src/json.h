// The least JSON reader that does: walk an object or an array, take the strings and numbers wanted, step over the rest.
#ifndef VV_JSON_H
#define VV_JSON_H
#include <stdlib.h>
#include <string.h>
static inline const char *js_ws(const char *p) { while (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r' || *p == ',' || *p == ':') p++; return p; }
static inline const char *js_str(const char *p, char *out, size_t n) {      // p at the opening quote; past the closing one is returned
  size_t o = 0; p++;
  while (*p && *p != '"') {
    unsigned c = (unsigned char)*p++; char u[4]; int k = 1; u[0] = (char)c;
    if (c == '\\' && *p) {
      c = (unsigned char)*p++; u[0] = c == 'n' || c == 'r' || c == 't' ? ' ' : (char)c;
      if (c == 'u' && strlen(p) >= 4) {
        char h[5] = {p[0], p[1], p[2], p[3], 0}; unsigned v = (unsigned)strtoul(h, NULL, 16); p += 4;
        if (v >= 0xD800 && v < 0xDC00 && p[0] == '\\' && p[1] == 'u' && strlen(p) >= 6) { char g[5] = {p[2], p[3], p[4], p[5], 0}; v = 0x10000 + ((v - 0xD800) << 10) + ((unsigned)strtoul(g, NULL, 16) - 0xDC00); p += 6; }
        if (v < 0x80) u[0] = (char)(v ? v : ' '); else if (v < 0x800) { u[0] = (char)(0xC0 | v >> 6); u[1] = (char)(0x80 | (v & 63)); k = 2; }
        else if (v < 0x10000) { u[0] = (char)(0xE0 | v >> 12); u[1] = (char)(0x80 | (v >> 6 & 63)); u[2] = (char)(0x80 | (v & 63)); k = 3; } else { u[0] = (char)(0xF0 | v >> 18); u[1] = (char)(0x80 | (v >> 12 & 63)); u[2] = (char)(0x80 | (v >> 6 & 63)); u[3] = (char)(0x80 | (v & 63)); k = 4; }
      }
    }
    if (out && o + (size_t)k < n) { memcpy(out + o, u, (size_t)k); o += (size_t)k; }
  }
  if (out && n) out[o] = 0; return *p ? p + 1 : p;
}
static inline const char *js_skip(const char *p) {                          // over one whole value
  p = js_ws(p); if (*p == '"') return js_str(p, NULL, 0);
  if (*p == '{' || *p == '[') { int d = 0; do { if (*p == '"') { p = js_str(p, NULL, 0); continue; } if (*p == '{' || *p == '[') d++; else if (*p == '}' || *p == ']') d--; p++; } while (*p && d); return p; }
  while (*p && !strchr(",]} \n\t\r", *p)) p++; return p;
}
static inline const char *js_key(const char *p, char *key, size_t n) { p = js_ws(p); if (*p != '"') return NULL; return js_ws(js_str(p, key, n)); }   // in an object: the next key, p at its value; NULL at the end
static inline const char *js_val(const char *p, char *out, size_t n) {       // a string, number or word as text; an object or array is stepped over as ""
  if (*p == '"') return js_str(p, out, n); const char *e = js_skip(p); if (n) { size_t k = *p == '{' || *p == '[' ? 0 : (size_t)(e - p); if (k >= n) k = n - 1; memcpy(out, p, k); out[k] = 0; if (!strcmp(out, "null")) *out = 0; } return e;
}
#endif
