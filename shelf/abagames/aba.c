// What Kenta Cho's games ask of the machine beside SDL and OpenGL: three things of GLU, which no card has, and the sticks of a pad as they are on ours.
#define _GNU_SOURCE
#include <SDL.h>
#include <SDL_opengl.h>
#include <math.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
void gluPerspective(double fov, double aspect, double n, double f) { double h = n * tan(fov * M_PI / 360), w = h * aspect; glFrustum(-w, w, -h, h, n, f); }
static void unit(double *v) { double l = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (l > 0) for (int i = 0; i < 3; i++) v[i] /= l; }
static void cross(const double *a, const double *b, double *o) { o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0]; }
void gluLookAt(double ex, double ey, double ez, double cx, double cy, double cz, double ux, double uy, double uz) {
  double f[3] = {cx - ex, cy - ey, cz - ez}, u[3] = {ux, uy, uz}, s[3]; unit(f); cross(f, u, s); unit(s); cross(s, f, u);
  float m[16] = {(float)s[0], (float)u[0], (float)-f[0], 0, (float)s[1], (float)u[1], (float)-f[1], 0, (float)s[2], (float)u[2], (float)-f[2], 0, 0, 0, 0, 1}; glMultMatrixf(m); glTranslatef((float)-ex, (float)-ey, (float)-ez); }
int gluBuild2DMipmaps(GLenum t, GLint in, GLsizei w, GLsizei h, GLenum f, GLenum k, const void *p) { glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexParameteri(t, GL_GENERATE_MIPMAP, GL_TRUE); glTexImage2D(t, 0, in == 3 ? GL_RGB : in == 4 ? GL_RGBA : in, w, h, 0, f, k, p); return 0; }
static SDL_GameController *pad(int p) { static SDL_GameController *c[4]; if (p < 0 || p > 3) return NULL; if (c[p] && !SDL_GameControllerGetAttached(c[p])) { SDL_GameControllerClose(c[p]); c[p] = NULL; } if (!c[p]) c[p] = SDL_GameControllerOpen(p); return c[p]; }
int aba_axis(int p, int a); int aba_axis(int p, int a) { SDL_GameController *c = pad(p); return c ? SDL_GameControllerGetAxis(c, (SDL_GameControllerAxis)a) : 0; }
int aba_held(int p, int b); int aba_held(int p, int b) { SDL_GameController *c = pad(p); return c && SDL_GameControllerGetButton(c, (SDL_GameControllerButton)b); }
char *at_home(const char *name); char *at_home(const char *name) {            // for the C ones, as own.d for the D ones: ~/.local/share/<game>/<name>; the folders are made
  static char p[600]; const char *h = getenv("HOME"); snprintf(p, sizeof p, "%s/.local/share/%s/%s", h ? h : "/tmp", program_invocation_short_name, name); for (char *q = p + 1; (q = strchr(q, '/')); q++) { *q = 0; mkdir(p, 0755); *q = '/'; } return p; }
