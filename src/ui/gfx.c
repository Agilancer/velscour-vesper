#include "gfx.h"
#include "../common.h"
#include <GLES2/gl2.h>
#include <math.h>
#include <pthread.h>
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
static Vtx V[MAXQ * 4]; static int nq; static GLuint vbo, ibo; enum { P_BOX, P_PIC, P_TXT, P_SKY, P_SPREAD, P_MOON, P_BACK, P_BLUR, P_GLASS, P_SUN, P_HEAT, P_IRIS, P_STREAK, P_RAYS, P_FILM, P_DISC, P_LIGHT, P_N }; static GLuint prog[P_N]; static GLint uS[P_N], uA[P_N]; static int curp = -1; static GLuint curt;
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
  FH "void main(){float d=clamp(.5-length(L.xy)+Q.x,0.,1.),m=length(L.xy-A.xy)-A.z,i=clamp(.5-m,0.,1.),o=max(m,0.);gl_FragColor=vec4(C.rgb*(1.-i)*(.6*exp(-o/A.w)+exp(-o/(A.w*.1))),i)*d;}",
  // the background laid down: sharp, or through frosted glass, or on the way from one to the other; its foot (and a little of its head) in shadow, for what is written there
  FH "uniform sampler2D D;uniform vec3 B;void main(){vec3 c=texture2D(T,U).rgb,b=texture2D(D,U).rgb;c=mix(c,b,A.x);float g=mix(A.y,A.z,smoothstep(A.w,A.w+.36,U.y))*(1.-.35*(1.-smoothstep(0.,.16,U.y)));gl_FragColor=vec4(mix(B,c,g),1.);}",
  FH "void main(){vec3 c=texture2D(T,U).rgb*.204;c+=(texture2D(T,U+A.xy*1.407).rgb+texture2D(T,U-A.xy*1.407).rgb)*.304+(texture2D(T,U+A.xy*3.294).rgb+texture2D(T,U-A.xy*3.294).rgb)*.094;gl_FragColor=vec4(c,1.);}",
  FH "void main(){" SDF "gl_FragColor=vec4(texture2D(T,U).rgb*(1.-C.a)+C.rgb,1.)*(clamp(.5-s,0.,1.)*Q.y);}",
  // a black sun: a thin fierce limb, a corona of streamers that never stands still, dusk all round
  FH "uniform vec4 B;void main(){vec2 p=vec2((U.x-B.x)*A.w,U.y-B.y);float r=length(p),a=atan(p.y,p.x)*.159155,d=r-A.y,q=max(d,0.)/max(A.y,.05)*.27;"
     "float n=texture2D(T,vec2(a*2.+A.x*.011,q*.55-A.x*.031)).r,m=texture2D(T,vec2(a*5.-A.x*.017,q*1.1-A.x*.053)).r,k=texture2D(T,vec2(a*3.+.31,A.x*.013)).r;"
     "float w=exp(-q*(17.-13.*n))*(.22+1.9*n*m),l=exp(-q*130.),f=exp(-q*4.2)*(.10+.34*k*n);vec3 c=w*mix(vec3(.72,.07,.06),vec3(1.,.55,.20),exp(-q*22.))+l*vec3(1.35,1.02,.66)+f*vec3(.42,.05,.07);"
     "float h=texture2D(T,vec2(U.x*.8+A.x*.004,U.y*.5)).r*.6+texture2D(T,vec2(U.x*1.9-A.x*.007,U.y*1.2)).r*.4;vec3 g=mix(vec3(.030,.014,.058),vec3(.085,.022,.060),smoothstep(.2,1.1,U.y))*(.35+1.3*h*h);c=c*B.z+g*B.w;c*=smoothstep(-.0035,.0035,d);gl_FragColor=vec4(sqrt(min(c,1.)),1.);}",
  // metal: cold iron, or gold (A.w), white-hot up to a line that crosses it (A.x, the way Q says) and cooling behind that (A.y), as hot as A.z
  FH "void main(){vec4 t=texture2D(T,U);vec3 m=t.rgb/max(t.a,.004);float l=dot(m,vec3(.40,.45,.15)),d=dot(L.xy,Q)-A.x,h=(d<0.?exp(d/(A.y*.10)):.52+.48*exp(-d/A.y))*A.z,k=h*(.42+.80*l)*min(1.,l*7.);"
     "vec3 c=mix(vec3(.90,.92,1.15)*l*l*.34+.008,m,A.w)*(1.-.7*min(h,1.))+vec3(k*2.5,k*k*1.75,k*k*k*1.35);gl_FragColor=vec4(min(c,1.)*t.a,t.a)*C;}",
  FH "void main(){float d=length(L.xy)-A.x,a=clamp(d+.5,0.,1.);gl_FragColor=vec4(texture2D(T,U).rgb*a+C.rgb*(.75*exp(-abs(d)/A.y)+exp(-abs(d)/(A.y*.12))),a);}",
  // a spark and the way it has just come: bright at its head
  FH "void main(){float v=1.-U.y*U.y;gl_FragColor=vec4(C.rgb*v*v*U.x*U.x*(1.-smoothstep(.86,1.,U.x)),0.);}",
  // light thrown outward from a point: twelve steps toward it, and done twice
  FH "void main(){vec2 s=(A.xy-U)*A.z;vec3 c=vec3(0.);float w=1.;vec2 u=U;for(int i=0;i<10;i++){c+=texture2D(T,u).rgb*w;u+=s;w*=A.w;}gl_FragColor=vec4(c*Q.x,1.);}",
  // the film: what was drawn, bent where a wave of force goes through it, its colours parting there; the light thrown off it; grain, so that no dark shows its steps
  FH "uniform sampler2D D;uniform vec4 B;uniform vec4 E;uniform sampler2D N;void main(){vec2 p=vec2((U.x-A.x)*A.z,U.y-A.y);float r=length(p)+1e-4,d=(r-B.x)/B.z;vec2 n=vec2(p.x/A.z,p.y)/r;float o=B.y*d*exp(-d*d);vec2 q=n*(o+E.x*r*r),k=n*(abs(o)*.16+E.y*r*r);"
     "vec3 c=vec3(texture2D(T,U-q-k).r,texture2D(T,U-q).g,texture2D(T,U-q+k).b);vec3 g=texture2D(D,U).rgb;c=c+g*E.z*(1.-c*.6);c*=1.-.30*smoothstep(.35,1.05,r);c+=E.w*vec3(1.35,1.12,.82)*exp(-r*2.3);float z=texture2D(N,U*vec2(9.1,5.3)+B.w).a-.5;gl_FragColor=vec4(c+z*.012,1.);}",
  // what falls into it: a whirlpool of fire seen from a little above, white near the hole, blood further out, violet at its hem; and the ring of light that has gone round behind
  FH "uniform vec4 B;void main(){vec2 p=vec2((U.x-.5)*A.w,U.y-B.x);p=vec2(p.x*.966+p.y*.259,p.y*.966-p.x*.259);float R=length(p),h=A.y;vec2 e=vec2(p.x,p.y*(3.3-1.6*exp(-R*R/(h*h*3.))));float r=length(e),a=atan(e.y,e.x)*.159155,l=log(r/h+.02),"
     "s=A.x/(.35+r/h);float n=texture2D(T,vec2(a*2.+l*.55+s*.10,l*.8-A.x*.05)).r,m=texture2D(T,vec2(a*5.+l*1.3+s*.17,l*2.1)).r;float w=smoothstep(h*.92,h*1.5,r)*exp(-(r-h)/(h*B.z));float b=w*(.12+2.3*n*m)*(1.-.45*e.x/max(r,h));"
     "vec3 c=b*mix(mix(vec3(.34,.07,.52),vec3(.95,.13,.05),smoothstep(3.6,1.8,r/h)),vec3(1.5,1.02,.52),exp(-(r-h)/(h*.75)));float g=(R-h*1.04)/h;c+=exp(-abs(g)*(g>0.?16.:60.))*vec3(1.3,.75,.38)*(.55+.9*texture2D(T,vec2(a*3.+A.x*.21,.3)).r);if(!(e.y>0.&&r<h*2.6))c*=smoothstep(h*.90,h*1.0,R+step(0.,e.y)*0.);gl_FragColor=vec4(sqrt(min(c*B.y,1.)),1.);}",
  // a picture as light: whole inside its box, dying away beyond it; the grey taken out of it and its colours made stronger, since blurring has left them pale: light, not fog
  FH "void main(){" SDF "float t=clamp(1.-s/Q.y,0.,1.);vec3 c=texture2D(T,U).rgb;c=(c-min(c.r,min(c.g,c.b))*.6)*1.5;c=max(mix(vec3(dot(c,vec3(.3,.5,.2))),c,1.5),0.);gl_FragColor=vec4(c*C.rgb*(t*t),0.);}"};

static GLuint shader(GLenum k, const char *s) { GLuint h = glCreateShader(k); glShaderSource(h, 1, &s, NULL); glCompileShader(h); GLint ok; glGetShaderiv(h, GL_COMPILE_STATUS, &ok); if (!ok) { char b[800]; glGetShaderInfoLog(h, sizeof b, NULL, b); vlog("shader: %s", b); } return h; }
static GLuint fbo, small, noise, dither; static GLint uB, uD, uKD, uKB, uSB, uFB, uFE, uFD, uFN, uDB; static Tex icons;
static unsigned tex_make(int w, int h, GLenum f, const void *p, bool mip, bool wrap) {
  GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, (GLint)f, w, h, 0, f, GL_UNSIGNED_BYTE, p); mip = mip && !(w & (w - 1)) && !(h & (h - 1)); if (mip) glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE); curt = 0; return t;
}

// ---- letters: each drawn once at the very size it is shown, into one sheet ----
#define AT 1024
typedef struct { uint32_t cp; short font, px; short x, y, w, h; float ox, oy, adv; } Glyph;
static struct { stbtt_fontinfo f; unsigned char *data; float asc; bool ok; } font[F_N]; static Glyph gl[2048]; static int ngl; static GLuint atlas; static int ax, ay, arow;
const char *gfx_dir, *gfx_fonts[F_N] = {"Marcellus.ttf", "Barlow-Medium.ttf", "Barlow-SemiBold.ttf"}; static const char *home(void) { return gfx_dir ? gfx_dir : dir_share(); }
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

static void wash_make(void); static bool frosted;
static bool lame; bool gfx_lame(void) { return lame; }     // an effect this graphics chip would not take
static GLuint pg(int i) {                                // each program is made when it is first wanted: the first picture needs three of them, not sixteen
  if (prog[i]) return prog[i]; static GLuint vs; if (!vs) vs = shader(GL_VERTEX_SHADER, VS); static const char *const at[] = {"p", "u", "l", "q", "c"}; GLuint p = glCreateProgram(), fs = shader(GL_FRAGMENT_SHADER, i == P_SPREAD ? FH "uniform sampler2D D;void main(){vec3 c=texture2D(T,U).rgb;float n=texture2D(D,gl_FragCoord.xy/128.).a;gl_FragColor=vec4(c*c+(n-.5)/255.,1.)*A.x;}" : FS[i]);
  glAttachShader(p, vs); glAttachShader(p, fs); for (unsigned a = 0; a < 5; a++) glBindAttribLocation(p, a, at[a]); glLinkProgram(p); GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { char b[400] = ""; glGetProgramInfoLog(p, sizeof b, NULL, b); vlog("effect %d: %s", i, b); lame = true; if (i > P_TXT) { prog[i] = pg(P_PIC); return prog[i]; } }
  prog[i] = p; uS[i] = glGetUniformLocation(p, "S"); uA[i] = glGetUniformLocation(p, "A"); GLint B = glGetUniformLocation(p, "B"), D = glGetUniformLocation(p, "D");
  switch (i) { case P_SKY: uB = B; break; case P_SPREAD: uD = D; break; case P_BACK: uKB = B; uKD = D; break; case P_SUN: uSB = B; break; case P_DISC: uDB = B; break; case P_FILM: uFB = B; uFD = D; uFE = glGetUniformLocation(p, "E"); uFN = glGetUniformLocation(p, "N"); break; default: break; } return p;
}

static void corners(void) { glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glBindBuffer(GL_ARRAY_BUFFER, vbo); static const struct { int n, o, t; } A[] = {{2, 0, GL_FLOAT}, {2, 8, GL_FLOAT}, {4, 16, GL_FLOAT}, {2, 32, GL_FLOAT}, {4, 40, GL_UNSIGNED_BYTE}}; for (unsigned i = 0; i < 5; i++) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, A[i].n, (GLenum)A[i].t, A[i].t == GL_UNSIGNED_BYTE, sizeof(Vtx), (void *)(intptr_t)A[i].o); } }
bool gfx_init(void) {
  static uint16_t ix[MAXQ * 6]; for (int i = 0; i < MAXQ; i++) { static const uint16_t k[6] = {0, 1, 2, 2, 1, 3}; for (int j = 0; j < 6; j++) ix[i * 6 + j] = (uint16_t)(i * 4 + k[j]); }
  glGenBuffers(1, &ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof ix, ix, GL_STATIC_DRAW); glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, sizeof V, NULL, GL_STREAM_DRAW);
  corners();
  glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); for (int i = 0; i < F_N; i++) if (!font_load(i, gfx_fonts[i])) return false; atlas_clear();
  char p[400]; int w, h, c; size_t n; char *b = read_all(fmts(p, sizeof p, "%s/art/icons.png", home()), &n); unsigned char *d = b ? stbi_load_from_memory((stbi_uc *)b, (int)n, &w, &h, &c, 1) : NULL; if (d) { icons = (Tex){tex_make(w, h, GL_ALPHA, d, true, false), w, h}; stbi_image_free(d); } free(b);
  b = read_all(fmts(p, sizeof p, "%s/art/noise.png", home()), &n); d = b ? stbi_load_from_memory((stbi_uc *)b, (int)n, &w, &h, &c, 2) : NULL; if (d) { noise = tex_make(w, h, GL_LUMINANCE_ALPHA, d, true, true); unsigned char *q = malloc((size_t)(w * h)); for (int i = 0; i < w * h; i++) q[i] = d[i * 2 + 1]; dither = tex_make(w, h, GL_ALPHA, q, false, true); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); free(q); stbi_image_free(d); } free(b);
  small = tex_make(320, 180, GL_RGBA, NULL, false, false); glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, small, 0); glBindFramebuffer(GL_FRAMEBUFFER, 0); return glGetError() == GL_NO_ERROR;
}

static void flush(void) { if (!nq) return; glBufferData(GL_ARRAY_BUFFER, nq * 4 * (GLsizeiptr)sizeof(Vtx), V, GL_STREAM_DRAW); glDrawElements(GL_TRIANGLES, nq * 6, GL_UNSIGNED_SHORT, NULL); nq = 0; }   // (new memory each time: written over, a Pi would first have to finish all it has drawn so far)
static void use(int p, GLuint t) { if (p == curp && (t == curt || !t)) return; flush(); if (p != curp) { glUseProgram(pg(p)); glUniform4f(uS[p], 2 * K / (float)PW, (flip ? 2 : -2) * K / (float)PH, -1, flip ? -1 : 1); curp = p; } if (t && t != curt) { glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, t); curt = t; } }
static void premul(Col c, float o, uint8_t out[4]) { float a = (float)(c & 255) / 255 * o; bool light = (c & 255) == 1; float m = light ? o : a; out[0] = (uint8_t)((float)(c >> 24) * m + .5f); out[1] = (uint8_t)((float)(c >> 16 & 255) * m + .5f); out[2] = (uint8_t)((float)(c >> 8 & 255) * m + .5f); out[3] = light ? 0 : (uint8_t)(a * 255 + .5f); }
static void quad(float x, float y, float w, float h, float pad, float u0, float v0, float u1, float v1, float r, float s, Col ct, Col cb) {   // pad: how far past its edge it is drawn (a soft edge needs room)
  if (nq == MAXQ) flush(); Vtx *q = &V[nq++ * 4]; const Xf *t = &X[xi]; float z = K * sqrtf(t->c * t->c + t->d * t->d), hw = w / 2, hh = h / 2; uint8_t a[4], b[4]; premul(ct, t->o, a); premul(cb, t->o, b);
  for (int i = 0; i < 4; i++) { float sx = i & 1 ? 1 : -1, sy = i & 2 ? 1 : -1, lx = sx * (hw + pad), ly = sy * (hh + pad), px = x + hw + lx, py = y + hh + ly; q[i] = (Vtx){t->a * px + t->c * py + t->e, t->b * px + t->d * py + t->f, i & 1 ? u1 : u0, i & 2 ? v1 : v0, lx * z, ly * z, hw * z, hh * z, r * z, s > 1.5f || s < 0 ? s * z : s, {0}}; memcpy(q[i].c, i & 2 ? b : a, 4); }
}
void gfx_begin(int pw, int ph, bool clear) { PW = pw; PH = ph; K = (float)ph / 1080; SW = (float)pw / K; glDisable(GL_SCISSOR_TEST); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); nq = 0; wash_make(); glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, pw, ph); glClearColor(0, 0, 0, clear ? 0 : 1); glClear(GL_COLOR_BUFFER_BIT); curp = -1; curt = 0; xi = 0; X[0] = (Xf){1, 0, 0, 1, 0, 0, 1}; track = 0; frosted = false; }      // (what is made beside the screen is made before anything is drawn on it: a Pi's chip would else have to put the half-drawn picture away and fetch it again)
void gfx_over(int pw, int ph) { corners(); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); PW = pw; PH = ph; K = (float)ph / 1080; SW = (float)pw / K; glViewport(0, 0, pw, ph); curp = -1; curt = 0; xi = 0; X[0] = (Xf){1, 0, 0, 1, 0, 0, 1}; nq = 0; track = 0; }
void gfx_end(void) { flush(); }
void gfx_sky(float t, const float tint[3], float a) {
  a *= X[xi].o; if (a <= 0) return; flush(); static float last = -1;
  if (fabsf(t - last) > .03f) { last = t; glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, 320, 180); glDisable(GL_BLEND); glUseProgram(pg(P_SKY)); glUniform4f(uS[P_SKY], 2, 2, -1, -1); glUniform4f(uA[P_SKY], t, 0, 0, 0); glUniform3f(uB, tint[0], tint[1], tint[2]); glBindTexture(GL_TEXTURE_2D, noise); memset(V, 0, 4 * sizeof *V); for (int i = 0; i < 4; i++) { V[i].x = V[i].u = (float)(i & 1); V[i].y = V[i].v = (float)(i >> 1); } nq = 1; flush(); glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, PW, PH); }
  if (a >= 1) glDisable(GL_BLEND); else glEnable(GL_BLEND); glUseProgram(pg(P_SPREAD)); glUniform4f(uA[P_SPREAD], a < 1 ? a : 1, 0, 0, 0); glUniform4f(uS[P_SPREAD], 2, -2, -1, 1); glUniform1i(uD, 1); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, dither); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, small);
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
void rule2(float x, float y, float w, float h, float r, float th, Col a, Col b) { use(P_BOX, 0); quad(x, y, w, h, 1, 0, 0, 0, 0, r, -th, a, b); }
void rule(float x, float y, float w, float h, float r, float th, Col c) { rule2(x, y, w, h, r, th, c, c); }
void soft2(float x, float y, float w, float h, float r, float sp, Col a, Col b) { use(P_BOX, 0); quad(x, y, w, h, sp, 0, 0, 0, 0, r, sp, a, b); }
void soft(float x, float y, float w, float h, float r, float sp, Col c) { soft2(x, y, w, h, r, sp, c, c); }
typedef struct { unsigned char *d; int w, h; } Pix;
static Pix decode(const char *path, int most) {
  Pix t = {0}; size_t n; char *b = read_all(path, &n); int c; if (!b) return t; unsigned char *d = t.d = stbi_load_from_memory((stbi_uc *)b, (int)n, &t.w, &t.h, &c, 4); free(b); if (!d) return t;
  while (t.w > most || t.h > most) { int w = t.w / 2, h = t.h / 2; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int k = 0; k < 4; k++) d[(y * w + x) * 4 + k] = (unsigned char)((d[(y * 2 * t.w + x * 2) * 4 + k] + d[(y * 2 * t.w + x * 2 + 1) * 4 + k] + d[((y * 2 + 1) * t.w + x * 2) * 4 + k] + d[((y * 2 + 1) * t.w + x * 2 + 1) * 4 + k]) / 4); t.w = w; t.h = h; }
  for (int i = 0; i < t.w * t.h; i++) { unsigned a = d[i * 4 + 3]; if (a < 255) for (int k = 0; k < 3; k++) d[i * 4 + k] = (unsigned char)(d[i * 4 + k] * a / 255); } return t;
}
unsigned char *pic_dots(const char *path, int *w, int *h) { Pix p = decode(path, 512); *w = p.w; *h = p.h; return p.d; }
// Pictures wanted soon are read and unpacked by a hand of their own, so that no frame waits for one.
enum { Q_FREE, Q_ASKED, Q_BUSY, Q_DONE }; static struct { char path[400]; int most, st; Pix p; } Q[24]; static pthread_mutex_t qm = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t qc = PTHREAD_COND_INITIALIZER; static bool hand;
static void *work(void *u) {
  (void)u; pthread_mutex_lock(&qm); for (;;) { int k = -1; for (int i = 0; i < 24 && k < 0; i++) if (Q[i].st == Q_ASKED) k = i; if (k < 0) { pthread_cond_wait(&qc, &qm); continue; } Q[k].st = Q_BUSY; char f[400]; memcpy(f, Q[k].path, sizeof f); int m = Q[k].most; pthread_mutex_unlock(&qm); Pix p = decode(f, m); pthread_mutex_lock(&qm); Q[k].p = p; Q[k].st = Q_DONE; pthread_cond_broadcast(&qc); } return NULL;
}
static int asked(const char *path) { for (int i = 0; i < 24; i++) if (Q[i].st && !strcmp(Q[i].path, path)) return i; return -1; }
void tex_ahead(const char *path, int most) {
  if (!path || !*path) return; pthread_mutex_lock(&qm); if (asked(path) < 0) for (int i = 0; i < 24; i++) if (!Q[i].st) { snprintf(Q[i].path, sizeof Q[i].path, "%s", path); Q[i].most = most; Q[i].st = Q_ASKED; if (!hand) { pthread_t th; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED); hand = !pthread_create(&th, &a, work, NULL); if (!hand) Q[i].st = Q_FREE; } pthread_cond_broadcast(&qc); break; } pthread_mutex_unlock(&qm);
}
bool tex_waiting(const char *path) { pthread_mutex_lock(&qm); int i = asked(path); bool w = path ? i >= 0 && Q[i].st != Q_DONE : false; pthread_mutex_unlock(&qm); return w; }
static Tex load(const char *path, int most, bool dots) {
  Pix p = {0}; bool had = false; pthread_mutex_lock(&qm); int i = asked(path); if (i >= 0) { if (Q[i].st == Q_ASKED) Q[i].st = Q_FREE; else { while (Q[i].st == Q_BUSY) pthread_cond_wait(&qc, &qm); p = Q[i].p; Q[i].p = (Pix){0}; Q[i].st = Q_FREE; had = true; } } pthread_mutex_unlock(&qm);
  if (!had) p = decode(path, most); if (!p.d) return (Tex){0}; flush(); Tex t = {tex_make(p.w, p.h, GL_RGBA, p.d, !dots, false), p.w, p.h}; if (dots) { glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); } stbi_image_free(p.d); return t;
}
Tex tex_load(const char *path) { return load(path, 1024, false); } Tex tex_load_full(const char *path) { return load(path, 2048, false); } Tex tex_dots(const char *path) { return load(path, 2048, true); }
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
float fill_zoom = 1, fill_x, fill_y; void pic_fill(const Tex *t, float x, float y, float w, float h, float r, Col c) { if (!t->id) return; float a = (float)t->w / (float)t->h, b = w / h, u = 0, v = 0, dx, dy; if (a > b) u = (1 - b / a) / 2; else v = (1 - a / b) / 2; u = .5f - (.5f - u) / fill_zoom; v = .5f - (.5f - v) / fill_zoom; dx = u * fill_x; dy = v * fill_y; use(P_PIC, t->id); quad(x, y, w, h, 0, u + dx, v + dy, 1 - u + dx, 1 - v + dy, r, 0, c, c); }
void pic_under(const Tex *t, float x, float y, float w, float h, float r, float part, Col top, Col bottom) { if (!t->id) return; float a = (float)t->w / (float)t->h, b = w / h, u = 0, v = 0, dx, dy; if (a > b) u = (1 - b / a) / 2; else v = (1 - a / b) / 2; u = .5f - (.5f - u) / fill_zoom; v = .5f - (.5f - v) / fill_zoom; dx = u * fill_x; dy = v * fill_y; use(P_PIC, t->id); quad(x, y, w, h * part, 0, u + dx, 1 - v + dy, 1 - u + dx, 1 - v + dy - (1 - 2 * v) * part, r, 0, top, bottom); }
void pic_part(const Tex *t, float x, float y, float w, float h, float u0, float v0, float u1, float v1, Col c) { if (!t->id) return; use(P_PIC, t->id); quad(x, y, w, h, 0, u0, v0, u1, v1, 0, 0, c, c); }
void moon(float cx, float cy, float r, float dx, float mr, float sp, Col c) { use(P_MOON, 0); flush(); const Xf *t = &X[xi]; float z = K * sqrtf(t->c * t->c + t->d * t->d); glUniform4f(uA[P_MOON], dx * z, 0, mr * z, sp * z); quad(cx - r, cy - r, r * 2, r * 2, 1, 0, 0, 0, 0, r, 0, c, c); flush(); }

// ---- the background: drawn small into a picture of its own, spread over the screen, and a blurred copy of it kept for the glass that lies over it ----
typedef struct { GLuint fb; Tex t; bool dots; } Canvas; static Canvas bg_, old_, bl[2]; static struct { int pw, ph; float k, sw; Xf x; } was;
static void canvas(Canvas *c, int w, int h, bool dots) {
  if (c->t.id && (c->t.w != w || c->t.h != h)) tex_free(&c->t); if (!c->fb) glGenFramebuffers(1, &c->fb); if (!c->t.id) { flush(); c->t = (Tex){tex_make(w, h, GL_RGBA, NULL, false, false), w, h}; c->dots = false; glBindFramebuffer(GL_FRAMEBUFFER, c->fb); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, c->t.id, 0); glBindFramebuffer(GL_FRAMEBUFFER, 0); }
  if (c->dots != dots) { flush(); c->dots = dots; glBindTexture(GL_TEXTURE_2D, c->t.id); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, dots ? GL_NEAREST : GL_LINEAR); curt = 0; }
}
static void into(GLuint fb, int w, int h) { flush(); glBindFramebuffer(GL_FRAMEBUFFER, fb); glViewport(0, 0, w, h); glUseProgram(0); curp = -1; curt = 0; }
static void whole(void) { memset(V, 0, 4 * sizeof *V); for (int i = 0; i < 4; i++) { V[i].x = V[i].u = (float)(i & 1); V[i].y = V[i].v = (float)(i >> 1); } nq = 1; flush(); curp = -1; curt = 0; }
float back_begin(int h, float tall, bool dots) {   // from here on everything is drawn into the background, `tall` units high and h pixels; returns its width in those units
  int w = (int)((float)h * (float)PW / (float)PH + .5f); canvas(&bg_, w, h, dots); was.pw = PW; was.ph = PH; was.k = K; was.sw = SW; was.x = X[xi]; into(bg_.fb, w, h); PW = w; PH = h; K = (float)h / tall; SW = (float)w / K; flip = true; X[xi] = (Xf){1, 0, 0, 1, 0, 0, 1}; return SW;
}
void back_end(void) {
  into(bl[0].fb, 0, 0); PW = was.pw; PH = was.ph; K = was.k; SW = was.sw; flip = false; X[xi] = was.x; canvas(&bl[0], 160, 90, false); canvas(&bl[1], 160, 90, false); glDisable(GL_BLEND); glUseProgram(pg(P_BLUR)); glUniform4f(uS[P_BLUR], 2, 2, -1, -1);
  const Tex *from = &bg_.t; for (int i = 0; i < 6; i++) { Canvas *c = &bl[i & 1]; glBindFramebuffer(GL_FRAMEBUFFER, c->fb); glViewport(0, 0, 160, 90); glUseProgram(pg(P_BLUR)); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, from->id); if (!i && bg_.dots) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); float s = 1 + (float)(i / 2) * .55f; glUniform4f(uA[P_BLUR], i & 1 ? 0 : s / 160, i & 1 ? s / 90 : 0, 0, 0); whole(); from = &c->t; }
  glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, PW, PH); glEnable(GL_BLEND);
}
void back_keep(void) { Canvas c = old_; old_ = bg_; bg_ = c; }                                 // what is there now is remembered, to be faded out of
void back_old(float a) { if (old_.t.id && a > 0) { use(P_PIC, old_.t.id); quad(0, 0, SW, (float)PH / K, 0, 0, 0, 1, 1, 0, 0, alpha(0xffffffff, a), alpha(0xffffffff, a)); } }
// ---- a picture's own colours as light (the game in hand, round its tile and on the floor under it), and everything out of focus behind what is asked ----
static Canvas ws[2]; static GLuint wash_from; static bool wash_is;
void wash_of(const Tex *t) { wash_from = t ? t->id : 0; if (!wash_from) wash_is = false; }
static void wash_make(void) {                            // sixty-four dots by thirty-six, blurred until nothing but its colours is left: eight small passes, once for each picture
  if (!wash_from) return; canvas(&ws[0], 64, 36, false); canvas(&ws[1], 64, 36, false); glDisable(GL_BLEND); glUseProgram(pg(P_BLUR)); glUniform4f(uS[P_BLUR], 2, 2, -1, -1); glActiveTexture(GL_TEXTURE0); GLuint from = wash_from;
  for (int i = 0; i < 8; i++) { Canvas *c = &ws[i & 1]; glBindFramebuffer(GL_FRAMEBUFFER, c->fb); glViewport(0, 0, 64, 36); glBindTexture(GL_TEXTURE_2D, from); float s = 1 + (float)(i / 2); glUniform4f(uA[P_BLUR], i & 1 ? 0 : s / 64, i & 1 ? s / 36 : 0, 0, 0); whole(); from = c->t.id; } glEnable(GL_BLEND); wash_from = 0; wash_is = true;
}
void wash(float x, float y, float w, float h, float r, float spread, float a) { if (!wash_is || a <= .004f) return; use(P_LIGHT, ws[1].t.id); Col c = alpha(0xffffffff, a); quad(x, y, w, h, spread, 0, 0, 1, 1, r, spread, c, c); }
static Canvas fr[2]; static Tex shot;
void frost(float a) {                                    // the screen as it is now is taken, made a quarter as large and blurred there, and laid back over itself: only a chip with room to spare is asked for this
  if (a <= .004f || flip) return; if (a > 1) a = 1; flush(); int w = PW / 4, h = PH / 4; if (shot.id && (shot.w != PW || shot.h != PH)) tex_free(&shot); if (!shot.id) shot = (Tex){tex_make(PW, PH, GL_RGB, NULL, false, false), PW, PH};
  glDisable(GL_SCISSOR_TEST); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, shot.id); glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, PW, PH); canvas(&fr[0], w, h, false); canvas(&fr[1], w, h, false); glDisable(GL_BLEND); glUseProgram(pg(P_BLUR)); glUniform4f(uS[P_BLUR], 2, 2, -1, -1); GLuint from = shot.id;
  for (int i = 0; i < 6; i++) { Canvas *c = &fr[i & 1]; glBindFramebuffer(GL_FRAMEBUFFER, c->fb); glViewport(0, 0, w, h); glBindTexture(GL_TEXTURE_2D, from); float s = (.5f + (float)(i / 2) * .75f) * (.35f + .65f * a); glUniform4f(uA[P_BLUR], i & 1 ? 0 : s / (float)w, i & 1 ? s / (float)h : 0, 0, 0); whole(); from = c->t.id; }
  glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, PW, PH); glEnable(GL_BLEND); frosted = true; Col c = alpha(0xffffffff, fminf(1, a * 2.2f)); Xf was_ = X[xi]; X[xi] = (Xf){1, 0, 0, 1, 0, 0, 1}; use(P_PIC, fr[1].t.id); quad(0, 0, SW, (float)PH / K, 0, 0, 1, 1, 0, 0, 0, c, c); flush(); X[xi] = was_;      // (it stands on its head, as everything does that was read back from the screen)
}
float back_zoom = 1; void back_lay(float blur, float head, float foot, float from, Col under) {
  if (!bg_.t.id) return; flush(); glDisable(GL_BLEND); glUseProgram(pg(P_BACK)); glUniform4f(uS[P_BACK], 2, -2, -1, 1); glUniform4f(uA[P_BACK], blur, head, foot, from); glUniform3f(uKB, (float)(under >> 24) / 255, (float)(under >> 16 & 255) / 255, (float)(under >> 8 & 255) / 255); glUniform1i(uKD, 1); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, bl[1].t.id); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, bg_.t.id); if (back_zoom != 1) { memset(V, 0, 4 * sizeof *V); for (int i = 0; i < 4; i++) { V[i].x = (float)(i & 1); V[i].y = (float)(i >> 1); V[i].u = .5f + (V[i].x - .5f) / back_zoom; V[i].v = .42f + (V[i].y - .42f) / back_zoom; } nq = 1; flush(); curp = -1; curt = 0; } else whole(); glEnable(GL_BLEND);
}
void glass(float x, float y, float w, float h, float r, Col c) {
  if (!frosted && !bl[1].t.id) { box(x, y, w, h, r, 0x140d1cf0); return; } use(P_GLASS, frosted ? fr[1].t.id : bl[1].t.id); float o = X[xi].o; X[xi].o = 1; quad(x, y, w, h, 1, 0, 0, 1, 1, r, 0, c, c); X[xi].o = o; Vtx *q = &V[(nq - 1) * 4]; for (int i = 0; i < 4; i++) { q[i].u = q[i].x * K / (float)PW; q[i].v = q[i].y * K / (float)PH; if (frosted) q[i].v = 1 - q[i].v; q[i].s = o; }
}
void sun(float cx, float cy, float r, float t, float fire, float dusk) {   // over the whole of what is being drawn into
  flush(); float h = (float)PH / K; glDisable(GL_BLEND); glUseProgram(pg(P_SUN)); glUniform4f(uS[P_SUN], 2, flip ? 2 : -2, -1, flip ? -1 : 1); glUniform4f(uA[P_SUN], t, r / h, 0, SW / h); glUniform4f(uSB, cx / SW, cy / h, fire, dusk); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, noise); whole(); glEnable(GL_BLEND);
}
void effect(int i, const char *f, const float u[12]) {   // made when first wanted; one the chip will not take is a dark sky
  static struct { GLuint p; GLint S, A, B, D; bool bad; } E[16]; if (i < 0 || i > 15) return; flush();
  if (!E[i].p && !E[i].bad) { char *s = malloc(strlen(f) + 700); strcat(strcpy(s, FH "uniform vec4 B;uniform vec4 D;"), f); static GLuint vs; if (!vs) vs = shader(GL_VERTEX_SHADER, VS); static const char *const at[] = {"p", "u", "l", "q", "c"}; GLuint p = glCreateProgram(), fs = shader(GL_FRAGMENT_SHADER, s); free(s); glAttachShader(p, vs); glAttachShader(p, fs); for (unsigned a = 0; a < 5; a++) glBindAttribLocation(p, a, at[a]); glLinkProgram(p); GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char b[400] = ""; glGetProgramInfoLog(p, sizeof b, NULL, b); vlog("sky %d: %s", i, b); lame = E[i].bad = true; } else { E[i].p = p; E[i].S = glGetUniformLocation(p, "S"); E[i].A = glGetUniformLocation(p, "A"); E[i].B = glGetUniformLocation(p, "B"); E[i].D = glGetUniformLocation(p, "D"); } }
  if (E[i].bad) { box2(0, 0, SW, (float)PH / K, 0, 0x0a0614ff, 0x2a0a1eff); return; }
  glDisable(GL_BLEND); glUseProgram(E[i].p); glUniform4f(E[i].S, 2, flip ? 2 : -2, -1, flip ? -1 : 1); glUniform4fv(E[i].A, 1, u); glUniform4fv(E[i].B, 1, u + 4); glUniform4fv(E[i].D, 1, u + 8); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, noise); whole(); glEnable(GL_BLEND);
}
void forged(const Tex *t, float x, float y, float w, float h, float ax, float ay, float line, float tail, float heat, float gold, Col c) {
  if (!t->id) return; use(P_HEAT, t->id); flush(); const Xf *m = &X[xi]; float z = K * sqrtf(m->c * m->c + m->d * m->d); glUniform4f(uA[P_HEAT], line * z, tail * z, heat, gold); quad(x, y, w, h, 0, 0, 0, 1, 1, ax, ay, c, c); flush();
}
void iris(float cx, float cy, float r, float r0, float sp, Col c) { if (!old_.t.id) return; use(P_IRIS, old_.t.id); flush(); const Xf *m = &X[xi]; float z = K * sqrtf(m->c * m->c + m->d * m->d), b = 2600, h = (float)PH / K, q = b * r0 / r; glUniform4f(uA[P_IRIS], r * z, sp * z, 0, 0); quad(cx - b, cy - b, b * 2, b * 2, 0, (cx - q) / SW, (cy - q) / h, (cx + q) / SW, (cy + q) / h, 0, 0, c, c); flush(); }
void light_dart(float x0, float y0, float x1, float y1, float w, Col c) {   // from where it was to where it is
  use(P_STREAK, 0); if (nq == MAXQ) flush(); float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < .01f) { dx = 1; dy = 0; l = 1; } dx /= l; dy /= l; x1 += dx * w; y1 += dy * w; x0 -= dx * w * .6f; y0 -= dy * w * .6f; const Xf *m = &X[xi]; uint8_t a[4]; premul(c, m->o, a); Vtx *q = &V[nq++ * 4]; memset(q, 0, 4 * sizeof *q);
  for (int i = 0; i < 4; i++) { float s = i & 1 ? 1 : -1, x = (i > 1 ? x1 : x0) - dy * w * s, y = (i > 1 ? y1 : y0) + dx * w * s; q[i].x = m->a * x + m->c * y + m->e; q[i].y = m->b * x + m->d * y + m->f; q[i].u = i > 1 ? 1 : 0; q[i].v = s; memcpy(q[i].c, a, 4); }
}
void whirl(float cy, float r, float t, float wide, float k) { flush(); float h = (float)PH / K; glDisable(GL_BLEND); glUseProgram(pg(P_DISC)); glUniform4f(uS[P_DISC], 2, flip ? 2 : -2, -1, flip ? -1 : 1); glUniform4f(uA[P_DISC], t, r / h, 0, SW / h); glUniform4f(uDB, cy / h, k, wide, 0); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, noise); whole(); glEnable(GL_BLEND); }
void film_lay(float cx, float cy, Film f) {              // the canvas, as the lens has it
  if (!bg_.t.id) return; flush(); float h = (float)PH / K, x = cx / SW, y = cy / h; glDisable(GL_BLEND); glUseProgram(pg(P_RAYS)); glUniform4f(uS[P_RAYS], 2, 2, -1, -1); glViewport(0, 0, 160, 90);
  for (int i = 0; i < 2; i++) { glBindFramebuffer(GL_FRAMEBUFFER, bl[i].fb); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, bl[1 - i].t.id); glUniform4f(uA[P_RAYS], x, y, f.reach * (i ? .1f : 1) * .1f, i ? 1 : .86f); memset(V, 0, 4 * sizeof *V); for (int k = 0; k < 4; k++) { V[k].x = V[k].u = (float)(k & 1); V[k].y = V[k].v = (float)(k >> 1); V[k].r = i ? .1f : .17f; } nq = 1; flush(); }
  glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, PW, PH); glUseProgram(pg(P_FILM)); glUniform4f(uS[P_FILM], 2, -2, -1, 1); glUniform4f(uA[P_FILM], x, y, SW / h, 0); glUniform4f(uFB, f.ring, f.force, f.width, fmodf(f.t * 7.31f, 1)); glUniform4f(uFE, f.bulge, f.part, f.light, f.flash); glUniform1i(uFD, 1); glUniform1i(uFN, 2);
  glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, noise); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, bl[1].t.id); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, bg_.t.id); whole(); glEnable(GL_BLEND);
}
void light_line(float cx, float cy, float w, float h, Col c) { push(); move(cx, cy); X[xi].a *= w / h; X[xi].b *= w / h; move(-cx, -cy); soft(cx - 1, cy - 1, 2, 2, 1, h, c); pop(); }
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
void gfx_read(unsigned char *b, int w, int h) { flush(); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, b); }
