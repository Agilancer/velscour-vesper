// tools/sky_cost.c: has the graphics chip's own compiler make the program of every background, for tools/sky_cost.sh to count. It is no part of the console.
#define _GNU_SOURCE
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <fcntl.h>
#include <gbm.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/ui/ui.h"
#include "../src/ui/skies.h"
float T = 3, DT = .016f; bool moving; Kv set; Col scene_tone(float a) { (void)a; return 0x8040c0ff; } void clock_text(char *o, size_t n) { snprintf(o, n, "6:15 PM"); } float ease(float *v, float to, float r) { (void)r; *v = to; return to; }
int main(void) {
  int fd = open("/dev/dri/renderD128", O_RDWR); struct gbm_device *g = gbm_create_device(fd); EGLDisplay d = eglGetPlatformDisplay(EGL_PLATFORM_GBM_KHR, g, NULL); EGLint a, b; if (!eglInitialize(d, &a, &b)) return 1;
  EGLint ca[] = {EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE}; EGLConfig c; EGLint n; eglChooseConfig(d, ca, &c, 1, &n); EGLint xa[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE}; eglBindAPI(EGL_OPENGL_ES_API); EGLContext x = eglCreateContext(d, c, EGL_NO_CONTEXT, xa); eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, x);
  GLuint t, f; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1280, 720, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL); glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
  if (!gfx_init()) return 2; static const char *const ids[] = {"moon", "eye", "rift", "rose", "silk", "drive", "forge", "fall", "clock", "nave", "chart", "wyrm"}; gfx_begin(1280, 720, false); for (int i = 0; i < 12; i++) { float W = back_begin(480, 360, false); fprintf(stderr, "== %s\n", ids[i]); sky_draw(ids[i], W, 360, 0); glFinish(); back_end(); fprintf(stderr, "== end lame %d gl %x\n", gfx_lame(), glGetError()); }
  fprintf(stderr, "== sun\n"); back_begin(480, 360, false); sun(100, 100, 60, 3, 1, 1); glFinish(); return 0;
}
