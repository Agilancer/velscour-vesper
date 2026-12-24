#include "gfx.h"
#include "../common.h"
#include <GLES2/gl2.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#include "../../vendor/stb_image.h"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../../vendor/stb_truetype.h"

float SW = 1920, track = 0; static int PW, PH; static float K = 1; static bool flip;   // K: real pixels to a unit; flip: into a picture, which stands on its head
typedef struct { float x, y, u, v, lx, ly, hw, hh, r, s; uint8_t c[4]; } Vtx;  // l: from the quad's middle, h: half its size, r: corner, s: softness (or, below 0, an outline's thickness)
#define MAXQ 1024
static Vtx V[MAXQ * 4]; static int nq; static GLuint vbo, ibo; enum { P_BOX, P_PIC, P_TXT, P_SKY, P_SPREAD, P_MOON, P_N }; static GLuint prog[P_N]; static GLint uS[P_N], uA[8]; static int curp = -1; static GLuint curt;
typedef struct { float a, b, c, d, e, f, o; } Xf; static Xf X[16]; static int xi;   // x' = a x + c y + e, y' = b x + d y + f; o: strength

static const char *VS = "attribute vec2 p;attribute vec2 u;attribute vec4 l;attribute vec2 q;attribute vec4 c;uniform vec4 S;varying vec2 U;varying vec4 L;varying vec2 Q;varying vec4 C;void main(){gl_Position=vec4(p*S.xy+S.zw,0.,1.);U=u;L=l;Q=q;C=c;}";
#define FH "#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\nvarying vec2 U;varying vec4 L;varying vec2 Q;varying vec4 C;uniform sampler2D T;uniform vec4 A;"
#define SDF "vec2 d=abs(L.xy)-L.zw+Q.x;float s=min(max(d.x,d.y),0.)+length(max(d,0.))-Q.x;"
static const char *FS[P_N] = {
  FH "void main(){" SDF "float a;if(Q.y<0.){a=clamp(.5-s,0.,1.)*clamp(.5+s-Q.y,0.,1.);}else if(Q.y>1.5){float t=clamp(1.-s/Q.y,0.,1.);a=t*t*t;}else a=clamp(.5-s,0.,1.);gl_FragColor=C*a;}",
  FH "void main(){" SDF "gl_FragColor=texture2D(T,U)*C*clamp(.5-s,0.,1.);}",
  FH "void main(){gl_FragColor=C*texture2D(T,U).a;}",
  // the deck: violet, lit from its upper left corner as the case is; mist over it; an ember at its foot in the colour of what is in hand
  FH "uniform vec3 B;void main(){vec2 p=U;float t=A.x;float n=texture2D(T,vec2(p.x*.9+t*.006,p.y*.55-t*.002)).r+.6*texture2D(T,vec2(p.x*2.1-t*.011,p.y*1.3+.37)).r-.8;"
     "float h=p.y,x=p.x-.5;vec3 c=mix(vec3(.128,.064,.235),vec3(.062,.034,.128),smoothstep(-.1,1.05,h+n*.05));float l=exp(-(p.x*p.x*2.6+h*h*5.));c+=l*vec3(.075,.040,.085);"
     "float e=exp(-(x*x*4.+(1.08-h)*(1.08-h)*15.));c+=e*(.8+.5*n)*mix(vec3(.40,.05,.05),B,.55)*.55;c+=max(n,0.)*vec3(.030,.016,.050)*(1.-h*.4);"
     "float v=1.-.35*smoothstep(.25,.75,length(vec2(x*1.1,h-.45)));gl_FragColor=vec4(sqrt(max(c*v,0.)),1.);}",
  FH "void main(){vec3 c=texture2D(T,U).rgb;gl_FragColor=vec4(c*c,1.);}",
  FH "void main(){float d=clamp(.5-length(L.xy)+Q.x,0.,1.),m=length(L.xy-A.xy)-A.z,i=clamp(.5-m,0.,1.),o=max(m,0.);gl_FragColor=vec4(C.rgb*(1.-i)*(.6*exp(-o/A.w)+exp(-o/(A.w*.1))),i)*d;}"};

static GLuint shader(GLenum k, const char *s) { GLuint h = glCreateShader(k); glShaderSource(h, 1, &s, NULL); glCompileShader(h); GLint ok; glGetShaderiv(h, GL_COMPILE_STATUS, &ok); if (!ok) { char b[800]; glGetShaderInfoLog(h, sizeof b, NULL, b); vlog("shader: %s", b); } return h; }
static GLuint fbo, small, noise, dither; static GLint uB, uD; static Tex icons;
static unsigned tex_make(int w, int h, GLenum f, const void *p, bool mip, bool wrap) {
  GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, (GLint)f, w, h, 0, f, GL_UNSIGNED_BYTE, p); mip = mip && !(w & (w - 1)) && !(h & (h - 1)); if (mip) glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE); curt = 0; return t;
}

// ---- letters: each drawn once at the very size it is shown, into one sheet ----
#define AT 1024
typedef struct { uint32_t cp; short font, px; short x, y, w, h; float ox, oy, adv; } Glyph;
static struct { stbtt_fontinfo f; unsigned char *data; float asc; bool ok; } font[F_N]; static Glyph gl[2048]; static int ngl; static GLuint atlas; static int ax, ay, arow;
const char *gfx_dir, *gfx_fonts[F_N] = {"NewRocker.ttf", "Barlow-Medium.ttf", "Barlow-SemiBold.ttf"}; static const char *home(void) { return gfx_dir ? gfx_dir : dir_share(); }
static bool font_load(int i, const char *name) { char p[400]; font[i].data = (unsigned char *)read_all(fmts(p, sizeof p, "%s/fonts/%s", home(), name), NULL); font[i].ok = font[i].data && stbtt_InitFont(&font[i].f, font[i].data, 0); if (!font[i].ok) vlog("no font %s", p); return font[i].ok; }
static void flush(void);
static void atlas_clear(void) { flush(); static unsigned char *z; if (!z) z = calloc(1, AT * AT); if (!atlas) atlas = tex_make(AT, AT, GL_ALPHA, z, false, false); else { glBindTexture(GL_TEXTURE_2D, atlas); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, AT, AT, GL_ALPHA, GL_UNSIGNED_BYTE, z); curt = 0; } free(z); z = NULL; ngl = 0; ax = ay = 1; arow = 0; }
static Glyph *glyph(int f, int px, uint32_t cp) {
  unsigned h = (cp * 31u + (unsigned)px * 131u + (unsigned)f * 7919u) & 2047; for (int i = 0; i < 2048; i++) { Glyph *g = &gl[(h + (unsigned)i) & 2047]; if (!g->px) { h = (h + (unsigned)i) & 2047; break; } if (g->cp == cp && g->px == px && g->font == f) return g; }
  if (ngl > 1500) { memset(gl, 0, sizeof gl); atlas_clear(); return glyph(f, px, cp); } int gi = stbtt_FindGlyphIndex(&font[f].f, (int)cp); if (!gi && cp != '?') { Glyph *q = glyph(f, px, cp == 0x2026 ? '.' : cp == 0x2019 ? '\'' : cp == 0x2013 || cp == 0x2014 ? '-' : '?'); return q; }
  float s = stbtt_ScaleForPixelHeight(&font[f].f, 1) * 0 + stbtt_ScaleForMappingEmToPixels(&font[f].f, (float)px); int x0, y0, x1, y1, adv, lsb; stbtt_GetGlyphHMetrics(&font[f].f, gi, &adv, &lsb); stbtt_GetGlyphBitmapBox(&font[f].f, gi, s, s, &x0, &y0, &x1, &y1); int w = x1 - x0, hh = y1 - y0; if (w < 0) w = 0; if (hh < 0) hh = 0;
  if (ax + w + 2 > AT) { ax = 1; ay += arow + 2; arow = 0; } if (ay + hh + 2 > AT) { memset(gl, 0, sizeof gl); atlas_clear(); return glyph(f, px, cp); }
  if (w && hh) { unsigned char *b = malloc((size_t)(w * hh)); stbtt_MakeGlyphBitmap(&font[f].f, b, w, hh, w, s, s, gi); if (curt != atlas) flush();   // (pictures may be waiting to be drawn, with their own texture)
    glBindTexture(GL_TEXTURE_2D, atlas); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexSubImage2D(GL_TEXTURE_2D, 0, ax, ay, w, hh, GL_ALPHA, GL_UNSIGNED_BYTE, b); curt = 0; free(b); }
  Glyph *g = &gl[h]; *g = (Glyph){cp, (short)f, (short)px, (short)ax, (short)ay, (short)w, (short)hh, (float)x0, (float)y0, (float)adv * s}; ax += w + 2; if (hh > arow) arow = hh; ngl++; return g;
}

bool gfx_init(void) {
  GLuint vs = shader(GL_VERTEX_SHADER, VS); static const char *const at[] = {"p", "u", "l", "q", "c"};
  for (int i = 0; i < P_N; i++) { prog[i] = glCreateProgram(); glAttachShader(prog[i], vs); GLuint fs; if (i == P_SPREAD) { fs = shader(GL_FRAGMENT_SHADER, FH "uniform sampler2D D;void main(){vec3 c=texture2D(T,U).rgb;float n=texture2D(D,gl_FragCoord.xy/128.).a;gl_FragColor=vec4(c*c+(n-.5)/255.,1.)*A.x;}"); } else fs = shader(GL_FRAGMENT_SHADER, FS[i]); glAttachShader(prog[i], fs); for (unsigned a = 0; a < 5; a++) glBindAttribLocation(prog[i], a, at[a]); glLinkProgram(prog[i]); GLint ok; glGetProgramiv(prog[i], GL_LINK_STATUS, &ok); if (!ok) return false; uS[i] = glGetUniformLocation(prog[i], "S"); uA[i] = glGetUniformLocation(prog[i], "A"); }
  uB = glGetUniformLocation(prog[P_SKY], "B"); uD = glGetUniformLocation(prog[P_SPREAD], "D"); static uint16_t ix[MAXQ * 6]; for (int i = 0; i < MAXQ; i++) { static const uint16_t k[6] = {0, 1, 2, 2, 1, 3}; for (int j = 0; j < 6; j++) ix[i * 6 + j] = (uint16_t)(i * 4 + k[j]); }
  glGenBuffers(1, &ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof ix, ix, GL_STATIC_DRAW); glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, sizeof V, NULL, GL_STREAM_DRAW);
  static const struct { int n, o, t; } A[] = {{2, 0, GL_FLOAT}, {2, 8, GL_FLOAT}, {4, 16, GL_FLOAT}, {2, 32, GL_FLOAT}, {4, 40, GL_UNSIGNED_BYTE}}; for (unsigned i = 0; i < 5; i++) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, A[i].n, (GLenum)A[i].t, A[i].t == GL_UNSIGNED_BYTE, sizeof(Vtx), (void *)(intptr_t)A[i].o); }
  glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); for (int i = 0; i < F_N; i++) if (!font_load(i, gfx_fonts[i])) return false; atlas_clear();
  char p[400]; int w, h, c; size_t n; char *b = read_all(fmts(p, sizeof p, "%s/art/icons.png", home()), &n); unsigned char *d = b ? stbi_load_from_memory((stbi_uc *)b, (int)n, &w, &h, &c, 1) : NULL; if (d) { icons = (Tex){tex_make(w, h, GL_ALPHA, d, true, false), w, h}; stbi_image_free(d); } free(b);
  b = read_all(fmts(p, sizeof p, "%s/art/noise.png", home()), &n); d = b ? stbi_load_from_memory((stbi_uc *)b, (int)n, &w, &h, &c, 2) : NULL; if (d) { noise = tex_make(w, h, GL_LUMINANCE_ALPHA, d, true, true); unsigned char *q = malloc((size_t)(w * h)); for (int i = 0; i < w * h; i++) q[i] = d[i * 2 + 1]; dither = tex_make(w, h, GL_ALPHA, q, false, true); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); free(q); stbi_image_free(d); } free(b);
  small = tex_make(320, 180, GL_RGBA, NULL, false, false); glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, small, 0); glBindFramebuffer(GL_FRAMEBUFFER, 0); return glGetError() == GL_NO_ERROR;
}

static void flush(void) { if (!nq) return; glBufferSubData(GL_ARRAY_BUFFER, 0, nq * 4 * (GLsizeiptr)sizeof(Vtx), V); glDrawElements(GL_TRIANGLES, nq * 6, GL_UNSIGNED_SHORT, NULL); nq = 0; }
static void use(int p, GLuint t) { if (p == curp && (t == curt || !t)) return; flush(); if (p != curp) { glUseProgram(prog[p]); glUniform4f(uS[p], 2 * K / (float)PW, (flip ? 2 : -2) * K / (float)PH, -1, flip ? -1 : 1); curp = p; } if (t && t != curt) { glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, t); curt = t; } }
static void premul(Col c, float o, uint8_t out[4]) { float a = (float)(c & 255) / 255 * o; bool light = (c & 255) == 1; float m = light ? o : a; out[0] = (uint8_t)((float)(c >> 24) * m + .5f); out[1] = (uint8_t)((float)(c >> 16 & 255) * m + .5f); out[2] = (uint8_t)((float)(c >> 8 & 255) * m + .5f); out[3] = light ? 0 : (uint8_t)(a * 255 + .5f); }
static void quad(float x, float y, float w, float h, float pad, float u0, float v0, float u1, float v1, float r, float s, Col ct, Col cb) {   // pad: how far past its edge it is drawn (a soft edge needs room)
  if (nq == MAXQ) flush(); Vtx *q = &V[nq++ * 4]; const Xf *t = &X[xi]; float z = K * sqrtf(t->c * t->c + t->d * t->d), hw = w / 2, hh = h / 2; uint8_t a[4], b[4]; premul(ct, t->o, a); premul(cb, t->o, b);
  for (int i = 0; i < 4; i++) { float sx = i & 1 ? 1 : -1, sy = i & 2 ? 1 : -1, lx = sx * (hw + pad), ly = sy * (hh + pad), px = x + hw + lx, py = y + hh + ly; q[i] = (Vtx){t->a * px + t->c * py + t->e, t->b * px + t->d * py + t->f, i & 1 ? u1 : u0, i & 2 ? v1 : v0, lx * z, ly * z, hw * z, hh * z, r * z, s > 1.5f || s < 0 ? s * z : s, {0}}; memcpy(q[i].c, i & 2 ? b : a, 4); }
}
void gfx_begin(int pw, int ph, bool clear) { PW = pw; PH = ph; K = (float)ph / 1080; SW = (float)pw / K; glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, pw, ph); glDisable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, clear ? 0 : 1); glClear(GL_COLOR_BUFFER_BIT); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); curp = -1; curt = 0; xi = 0; X[0] = (Xf){1, 0, 0, 1, 0, 0, 1}; nq = 0; track = 0; }
void gfx_end(void) { flush(); }
void gfx_sky(float t, const float tint[3], float a) {
  a *= X[xi].o; if (a <= 0) return; flush(); static float last = -1;
  if (fabsf(t - last) > .03f) { last = t; glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, 320, 180); glDisable(GL_BLEND); glUseProgram(prog[P_SKY]); glUniform4f(uS[P_SKY], 2, 2, -1, -1); glUniform4f(uA[P_SKY], t, 0, 0, 0); glUniform3f(uB, tint[0], tint[1], tint[2]); glBindTexture(GL_TEXTURE_2D, noise); memset(V, 0, 4 * sizeof *V); for (int i = 0; i < 4; i++) { V[i].x = V[i].u = (float)(i & 1); V[i].y = V[i].v = (float)(i >> 1); } nq = 1; flush(); glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, PW, PH); }
  if (a >= 1) glDisable(GL_BLEND); else glEnable(GL_BLEND); glUseProgram(prog[P_SPREAD]); glUniform4f(uA[P_SPREAD], a < 1 ? a : 1, 0, 0, 0); glUniform4f(uS[P_SPREAD], 2, -2, -1, 1); glUniform1i(uD, 1); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, dither); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, small);
  memset(V, 0, 4 * sizeof *V); for (int i = 0; i < 4; i++) { V[i].x = V[i].u = (float)(i & 1); V[i].y = V[i].v = (float)(i >> 1); } nq = 1; flush(); glEnable(GL_BLEND); curp = -1; curt = 0;
}
void push(void) { if (xi < 15) { X[xi + 1] = X[xi]; xi++; } } void pop(void) { if (xi) xi--; }
void move(float x, float y) { Xf *t = &X[xi]; t->e += t->a * x + t->c * y; t->f += t->b * x + t->d * y; }
void zoom(float s, float cx, float cy) { move(cx, cy); Xf *t = &X[xi]; t->a *= s; t->b *= s; t->c *= s; t->d *= s; move(-cx, -cy); }
void turn(float r, float cx, float cy) { move(cx, cy); Xf *t = &X[xi]; float c = cosf(r), s = sinf(r); *t = (Xf){t->a * c + t->c * s, t->b * c + t->d * s, t->c * c - t->a * s, t->d * c - t->b * s, t->e, t->f, t->o}; move(-cx, -cy); }
void slant(float k, float cx) { move(cx, 0); Xf *t = &X[xi]; t->a += t->c * k; t->b += t->d * k; move(-cx, 0); }   // y grows by k for each unit of x
void lean(float k, float cy) { move(0, cy); Xf *t = &X[xi]; t->c += t->a * k; t->d += t->b * k; move(0, -cy); }        // x grows by k for each unit of y
void squash(float sx, float sy, float cx, float cy) { move(cx, cy); Xf *t = &X[xi]; t->a *= sx; t->b *= sx; t->c *= sy; t->d *= sy; move(-cx, -cy); }
void fade(float a) { X[xi].o *= a < 0 ? 0 : a > 1 ? 1 : a; }
void clip(float x, float y, float w, float h) { flush(); const Xf *t = &X[xi]; float x0 = (t->a * x + t->e) * K, y0 = (t->d * y + t->f) * K, x1 = (t->a * (x + w) + t->e) * K, y1 = (t->d * (y + h) + t->f) * K; glEnable(GL_SCISSOR_TEST); glScissor((int)x0, PH - (int)y1, (int)(x1 - x0) + 1, (int)(y1 - y0) + 1); }
void unclip(void) { flush(); glDisable(GL_SCISSOR_TEST); }

Col mix(Col a, Col b, float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; Col o = 0; for (int i = 0; i < 32; i += 8) { float x = (float)(a >> i & 255), y = (float)(b >> i & 255); o |= (Col)(x + (y - x) * t + .5f) << i; } return o; }
Col alpha(Col c, float a) { a = a < 0 ? 0 : a > 1 ? 1 : a; unsigned v = (unsigned)((float)(c & 255) * a + .5f); return (c & ~255u) | (v == 1 ? 2 : v); }
Col glow(Col c, float a) { a = a < 0 ? 0 : a > 1 ? 1 : a; Col o = 1; for (int i = 8; i < 32; i += 8) o |= (Col)((float)(c >> i & 255) * a + .5f) << i; return o; }   // alpha 1 means: light, added to what is there
void box2(float x, float y, float w, float h, float r, Col a, Col b) { use(P_BOX, 0); quad(x, y, w, h, 1, 0, 0, 0, 0, r, 0, a, b); }
void box(float x, float y, float w, float h, float r, Col c) { box2(x, y, w, h, r, c, c); }
void rule(float x, float y, float w, float h, float r, float th, Col c) { use(P_BOX, 0); quad(x, y, w, h, 1, 0, 0, 0, 0, r, -th, c, c); }
void soft2(float x, float y, float w, float h, float r, float sp, Col a, Col b) { use(P_BOX, 0); quad(x, y, w, h, sp, 0, 0, 0, 0, r, sp, a, b); }
void soft(float x, float y, float w, float h, float r, float sp, Col c) { soft2(x, y, w, h, r, sp, c, c); }
static Tex load(const char *path, int most) {
  Tex t = {0}; size_t n; char *b = read_all(path, &n); int c; if (!b) return t; unsigned char *d = stbi_load_from_memory((stbi_uc *)b, (int)n, &t.w, &t.h, &c, 4); free(b); if (!d) { t.w = t.h = 0; return t; }
  while (t.w > most || t.h > most) { int w = t.w / 2, h = t.h / 2; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int k = 0; k < 4; k++) d[(y * w + x) * 4 + k] = (unsigned char)((d[(y * 2 * t.w + x * 2) * 4 + k] + d[(y * 2 * t.w + x * 2 + 1) * 4 + k] + d[((y * 2 + 1) * t.w + x * 2) * 4 + k] + d[((y * 2 + 1) * t.w + x * 2 + 1) * 4 + k]) / 4); t.w = w; t.h = h; }
  for (int i = 0; i < t.w * t.h; i++) { unsigned a = d[i * 4 + 3]; if (a < 255) for (int k = 0; k < 3; k++) d[i * 4 + k] = (unsigned char)(d[i * 4 + k] * a / 255); } flush(); t.id = tex_make(t.w, t.h, GL_RGBA, d, true, false); stbi_image_free(d); return t;
}
Tex tex_load(const char *path) { return load(path, 1024); } Tex tex_load_full(const char *path) { return load(path, 2048); }
void tex_free(Tex *t) { if (t->id) { flush(); glDeleteTextures(1, &t->id); if (curt == t->id) curt = 0; } *t = (Tex){0}; }
Tex tex_from(int w, int h, const void *rgba) { flush(); return (Tex){tex_make(w, h, GL_RGBA, rgba, true, false), w, h}; }
void quad4(const Tex *t, const float xy[8], const float uv[8], const Col c[4]) {
  if (!t->id) return; use(P_PIC, t->id); if (nq == MAXQ) flush(); Vtx *q = &V[nq++ * 4]; const Xf *m = &X[xi];
  for (int i = 0; i < 4; i++) { float x = xy[i * 2], y = xy[i * 2 + 1]; q[i] = (Vtx){m->a * x + m->c * y + m->e, m->b * x + m->d * y + m->f, uv[i * 2], uv[i * 2 + 1], 0, 0, 1e4f, 1e4f, 0, 0, {0}}; premul(c[i], m->o, q[i].c); }
}
bool gfx_bake(Tex *t, void (*draw)(void *), void *u) {
  flush(); static GLuint fb; if (!fb) glGenFramebuffers(1, &fb); if (t->id && (t->w != PW || t->h != PH)) tex_free(t); if (!t->id) *t = (Tex){tex_make(PW, PH, GL_RGBA, NULL, false, false), PW, PH};
  glBindFramebuffer(GL_FRAMEBUFFER, fb); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t->id, 0); bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
  if (ok) { Xf was = X[xi]; X[xi] = (Xf){1, 0, 0, 1, 0, 0, 1}; flip = true; curp = -1; curt = 0; glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); draw(u); flush(); flip = false; X[xi] = was; } glBindFramebuffer(GL_FRAMEBUFFER, 0); curp = -1; curt = 0; return ok;
}
void pic(const Tex *t, float x, float y, float w, float h, float r, Col c) { if (!t->id) return; use(P_PIC, t->id); quad(x, y, w, h, 0, 0, 0, 1, 1, r, 0, c, c); }
void pic_fill(const Tex *t, float x, float y, float w, float h, float r, Col c) { if (!t->id) return; float a = (float)t->w / (float)t->h, b = w / h, u = 0, v = 0; if (a > b) u = (1 - b / a) / 2; else v = (1 - a / b) / 2; use(P_PIC, t->id); quad(x, y, w, h, 0, u, v, 1 - u, 1 - v, r, 0, c, c); }
void pic_part(const Tex *t, float x, float y, float w, float h, float u0, float v0, float u1, float v1, Col c) { if (!t->id) return; use(P_PIC, t->id); quad(x, y, w, h, 0, u0, v0, u1, v1, 0, 0, c, c); }
void moon(float cx, float cy, float r, float dx, float mr, float sp, Col c) { use(P_MOON, 0); flush(); const Xf *t = &X[xi]; float z = K * sqrtf(t->c * t->c + t->d * t->d); glUniform4f(uA[P_MOON], dx * z, 0, mr * z, sp * z); quad(cx - r, cy - r, r * 2, r * 2, 1, 0, 0, 0, 0, r, 0, c, c); flush(); }
void icon(int i, float x, float y, float s, Col c) { if (!icons.id) return; float u = (float)(i % 8) / 8, v = (float)(i / 8) / 4; use(P_TXT, icons.id); quad(x, y, s, s, 0, u, v, u + .125f, v + .25f, 0, 0, c, c); }

static uint32_t utf(const char **s) { const unsigned char *p = (const unsigned char *)*s; uint32_t c = *p++; int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0; if (n) c &= 0x3Fu >> n; while (n-- && (*p & 0xC0) == 0x80) c = c << 6 | (*p++ & 0x3F); *s = (const char *)p; return c; }
static float scale(void) { const Xf *t = &X[xi]; return t->b == 0 ? t->d : sqrtf(t->a * t->a + t->b * t->b); }
static int pxof(float size) { int p = (int)(size * K * scale() + .5f); return p < 6 ? 6 : p > 260 ? 260 : p; }
float textw(int f, float size, const char *s) { int px = pxof(size); float z = K * scale(), w = 0; while (*s) { Glyph *g = glyph(f, px, utf(&s)); w += g->adv + track * (float)px; } return (w - track * (float)px) / z; }
float text2(int f, float size, float x, float y, int al, Col c, Col c2, const char *s) {
  if (!*s) return 0; float w = textw(f, size, s); if (al == CENTER) x -= w / 2; else if (al == RIGHT) x -= w; int px = pxof(size); const Xf t = X[xi]; float z = K * scale(), bx = x * z, by = y; if (t.b == 0) { bx = roundf((t.a * x + t.e) * K); by = roundf((t.d * y + t.f) * K); }   // upright text stands on whole pixels
  while (*s) { Glyph *g = glyph(f, px, utf(&s)); if (g->w) { use(P_TXT, atlas); float cap = (float)px * .74f, q0 = 1 + g->oy / cap, q1 = q0 + (float)g->h / cap; Col a = c == c2 ? c : mix(c, c2, q0), b = c == c2 ? c : mix(c, c2, q1); float u = (float)g->x / AT, v = (float)g->y / AT, u1 = (float)(g->x + g->w) / AT, v1 = (float)(g->y + g->h) / AT; if (t.b == 0) { push(); X[xi] = (Xf){1 / K, 0, 0, 1 / K, 0, 0, t.o}; quad(floorf(bx + .5f) + g->ox, by + g->oy, g->w, g->h, 0, u, v, u1, v1, 0, 0, a, b); pop(); } else quad((bx + g->ox) / z, by + g->oy / z, (float)g->w / z, (float)g->h / z, 0, u, v, u1, v1, 0, 0, c, c); } bx += g->adv + track * (float)px; }
  return w;
}
float text(int f, float size, float x, float y, int al, Col c, const char *s) { return text2(f, size, x, y, al, c, c, s); }
void text_arc(int f, float size, float cx, float cy, float r, Col c, const char *s) { float w = textw(f, size, s), at = -w / 2, tr = track; while (*s) { char g[5]; const char *q = s; utf(&q); size_t n = (size_t)(q - s); memcpy(g, s, n); g[n] = 0; s = q; float gw = textw(f, size, g); push(); turn(-(at + gw / 2) / r, cx, cy); text(f, size, cx, cy + r, CENTER, c, g); pop(); at += gw + tr * size; } }
void text_fit(int f, float size, float x, float y, float w, int al, Col c, const char *s) { if (textw(f, size, s) <= w) { text(f, size, x, y, al, c, s); return; } char b[300]; snprintf(b, sizeof b - 4, "%s", s); size_t n = strlen(b); do { while (n && (b[--n] & 0xC0) == 0x80) { } while (n && b[n - 1] == ' ') n--; strcpy(b + n, "..."); } while (n && textw(f, size, b) > w); text(f, size, x, y, al, c, b); }
int text_wrap(int f, float size, float x, float y, float w, float lead, int al, Col c, const char *s) {
  char l[500] = ""; int lines = 0; while (*s) { size_t n = strcspn(s, " \n"); char t[500]; snprintf(t, sizeof t, "%s%s%.*s", l, *l ? " " : "", (int)n, s); if (*l && textw(f, size, t) > w) { text(f, size, x, y + (float)lines++ * lead, al, c, l); snprintf(l, sizeof l, "%.*s", (int)n, s); } else memcpy(l, t, sizeof l); s += n; if (*s == '\n') { text(f, size, x, y + (float)lines++ * lead, al, c, l); *l = 0; } if (*s) s++; } if (*l) text(f, size, x, y + (float)lines++ * lead, al, c, l); return lines;
}
