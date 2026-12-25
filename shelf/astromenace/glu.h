// glu.h: the three of GLU's functions that AstroMenace wants
#pragma once
#include <GL/gl.h>
#include <cmath>
static inline void gluPerspective(double fov, double aspect, double n, double f) { double t = std::tan(fov * M_PI / 360) * n; glFrustum(-t * aspect, t * aspect, -t, t, n, f); }
static inline void gluLookAt(double ex, double ey, double ez, double cx, double cy, double cz, double ux, double uy, double uz) {
  double f[3] = {cx - ex, cy - ey, cz - ez}, l = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]); for (double &v : f) v /= l; double s[3] = {f[1] * uz - f[2] * uy, f[2] * ux - f[0] * uz, f[0] * uy - f[1] * ux}; l = std::sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]); for (double &v : s) v /= l;
  double u[3] = {s[1] * f[2] - s[2] * f[1], s[2] * f[0] - s[0] * f[2], s[0] * f[1] - s[1] * f[0]}, m[16] = {s[0], u[0], -f[0], 0, s[1], u[1], -f[1], 0, s[2], u[2], -f[2], 0, 0, 0, 0, 1}; glMultMatrixd(m); glTranslated(-ex, -ey, -ez); }
static inline int gluBuild2DMipmaps(GLenum target, GLint inside, GLsizei w, GLsizei h, GLenum format, GLenum type, const void *p) { glTexParameteri(target, 0x8191, GL_TRUE); glTexImage2D(target, 0, inside, w, h, 0, format, type, p); return 0; }      // (0x8191: the driver makes the smaller ones)
