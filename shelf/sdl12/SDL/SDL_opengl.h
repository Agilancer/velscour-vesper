/* OpenGL for a game of SDL 1.2: the header our SDL 2 brings, and beside it the few functions of GLU such games ask for (the console has no GLU) */
#ifndef VV_SDL12_OPENGL_H
#define VV_SDL12_OPENGL_H
#include <SDL2/SDL_opengl.h>
#include <math.h>
#include <stdlib.h>
#ifdef __cplusplus
extern "C" {
#endif
static inline const GLubyte *gluErrorString(GLenum e) { return (const GLubyte *)(e ? "an OpenGL error" : "no error"); }
static inline void gluPerspective(double fov, double aspect, double n, double f) { double t = tan(fov * M_PI / 360) * n; glFrustum(-t * aspect, t * aspect, -t, t, n, f); }
static inline void gluOrtho2D(double l, double r, double b, double t) { glOrtho(l, r, b, t, -1, 1); }
static inline void gluLookAt(double ex, double ey, double ez, double cx, double cy, double cz, double ux, double uy, double uz) {
  double f[3] = {cx - ex, cy - ey, cz - ez}, l = sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]), s[3], u[3]; for (int i = 0; i < 3; i++) f[i] /= l; s[0] = f[1] * uz - f[2] * uy; s[1] = f[2] * ux - f[0] * uz; s[2] = f[0] * uy - f[1] * ux; l = sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
  for (int i = 0; i < 3; i++) s[i] /= l; u[0] = s[1] * f[2] - s[2] * f[1]; u[1] = s[2] * f[0] - s[0] * f[2]; u[2] = s[0] * f[1] - s[1] * f[0]; double m[16] = {s[0], u[0], -f[0], 0, s[1], u[1], -f[1], 0, s[2], u[2], -f[2], 0, 0, 0, 0, 1}; glMultMatrixd(m); glTranslated(-ex, -ey, -ez); }
static inline int gluBuild2DMipmaps(GLenum target, GLint inside, GLsizei w, GLsizei h, GLenum format, GLenum type, const void *p) { glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexParameteri(target, 0x8191, GL_TRUE); glTexImage2D(target, 0, inside, w, h, 0, format, type, p); return 0; }      /* (0x8191: the smaller ones are made by the driver) */
typedef struct GLUquadric { int none; } GLUquadric; typedef GLUquadric GLUquadricObj;
static inline GLUquadric *gluNewQuadric(void) { return (GLUquadric *)calloc(1, sizeof(GLUquadric)); }
static inline void gluDeleteQuadric(GLUquadric *q) { free(q); }
static inline void gluSphere(GLUquadric *q, double r, int slices, int stacks) { (void)q;
  for (int i = 0; i < stacks; i++) { double a = M_PI * i / stacks, b = M_PI * (i + 1) / stacks; glBegin(GL_QUAD_STRIP);
    for (int j = 0; j <= slices; j++) { double t = 2 * M_PI * j / slices, x = -sin(t), y = cos(t); glNormal3d(x * sin(a), y * sin(a), cos(a)); glVertex3d(r * x * sin(a), r * y * sin(a), r * cos(a)); glNormal3d(x * sin(b), y * sin(b), cos(b)); glVertex3d(r * x * sin(b), r * y * sin(b), r * cos(b)); } glEnd(); } }
#ifdef __cplusplus
}
#endif
#endif
