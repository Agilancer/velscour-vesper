// oldgl.c: OpenGL as it was before there were shaders (glBegin and glEnd), for a game that draws with it. Our SDL knows only OpenGL ES, and no card has a libGL; but the drivers of every Raspberry Pi (Mesa's vc4 and v3d) speak OpenGL 2.1 as well, through the libEGL that is
// there. So SDL makes its window and its context, and beside that context another is made on the same window and taken instead. The functions themselves: GLS, a list that tools/shelf.sh writes of all that the game calls (`oldgl` in a build.sh), each a jump to where the driver has it.
#include <SDL.h>
#include <SDL_egl.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
static long nothing(void) { return 0; }                  // (one that is called before there is a context, or that the driver has not)
#if defined(__aarch64__)
#define G(n) void *own_##n = (void *)nothing; __asm__(".text\n.globl " #n "\n.type " #n ", %function\n" #n ":\n adrp x16, own_" #n "\n ldr x16, [x16, :lo12:own_" #n "]\n br x16\n");
#else
#define G(n) void *own_##n = (void *)nothing; __asm__(".text\n.globl " #n "\n.type " #n ", @function\n" #n ":\n jmp *own_" #n "(%rip)\n");
#endif
#include GLS
#undef G
#define G(n) {#n, &own_##n},
static const struct { const char *name; void **at; } all[] = {
#include GLS
  {NULL, NULL}};
static struct { EGLBoolean (*BindAPI)(EGLenum); void *(*GetProcAddress)(const char *); EGLDisplay (*GetCurrentDisplay)(void); EGLSurface (*GetCurrentSurface)(EGLint); EGLBoolean (*QuerySurface)(EGLDisplay, EGLSurface, EGLint, EGLint *);
  EGLBoolean (*ChooseConfig)(EGLDisplay, const EGLint *, EGLConfig *, EGLint, EGLint *); EGLContext (*CreateContext)(EGLDisplay, EGLConfig, EGLContext, const EGLint *); EGLBoolean (*MakeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext); } egl; static EGLContext old;
SDL_GLContext __real_SDL_GL_CreateContext(SDL_Window *), __wrap_SDL_GL_CreateContext(SDL_Window *); int __real_SDL_GL_MakeCurrent(SDL_Window *, SDL_GLContext), __wrap_SDL_GL_MakeCurrent(SDL_Window *, SDL_GLContext); void *__real_SDL_GL_GetProcAddress(const char *), *__wrap_SDL_GL_GetProcAddress(const char *);
int __real_SDL_GL_SetAttribute(SDL_GLattr, int), __wrap_SDL_GL_SetAttribute(SDL_GLattr, int);
int __wrap_SDL_GL_SetAttribute(SDL_GLattr a, int v) { return a == SDL_GL_CONTEXT_PROFILE_MASK || a == SDL_GL_CONTEXT_MAJOR_VERSION || a == SDL_GL_CONTEXT_MINOR_VERSION || a == SDL_GL_CONTEXT_FLAGS || a == SDL_GL_MULTISAMPLEBUFFERS || a == SDL_GL_MULTISAMPLESAMPLES || a == SDL_GL_ACCELERATED_VISUAL ? 0 : __real_SDL_GL_SetAttribute(a, v); }
void *__wrap_SDL_GL_GetProcAddress(const char *n) { return egl.GetProcAddress ? egl.GetProcAddress(n) : NULL; }
static int take(void) { return old && egl.MakeCurrent(egl.GetCurrentDisplay(), egl.GetCurrentSurface(EGL_DRAW), egl.GetCurrentSurface(EGL_READ), old) ? 0 : -1; }
int __wrap_SDL_GL_MakeCurrent(SDL_Window *w, SDL_GLContext c) { int r = __real_SDL_GL_MakeCurrent(w, c); return r || !c ? r : take(); }
SDL_GLContext __wrap_SDL_GL_CreateContext(SDL_Window *w) {
  __real_SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); __real_SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); __real_SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0); SDL_GLContext c = __real_SDL_GL_CreateContext(w); if (!c) return NULL; if (old) { take(); return c; }
  void *l = dlopen("libEGL.so.1", RTLD_NOW); if (!l) { fprintf(stderr, "oldgl: %s\n", dlerror()); return NULL; }
#define E(n) *(void **)&egl.n = dlsym(l, "egl" #n);
  E(BindAPI) E(GetProcAddress) E(GetCurrentDisplay) E(GetCurrentSurface) E(QuerySurface) E(ChooseConfig) E(CreateContext) E(MakeCurrent)
  EGLDisplay d = egl.GetCurrentDisplay(); EGLSurface s = egl.GetCurrentSurface(EGL_DRAW); EGLint id = 0, n = 0; EGLConfig f; egl.QuerySurface(d, s, EGL_CONFIG_ID, &id); const EGLint this_one[] = {EGL_CONFIG_ID, id, EGL_NONE}, plain[] = {EGL_NONE};
  if (!egl.ChooseConfig(d, this_one, &f, 1, &n) || !n || !egl.BindAPI(EGL_OPENGL_API) || !(old = egl.CreateContext(d, f, EGL_NO_CONTEXT, plain)) || !egl.MakeCurrent(d, s, s, old)) { fprintf(stderr, "oldgl: the driver has no such OpenGL\n"); return NULL; }
  for (int i = 0; all[i].name; i++) { void *p = egl.GetProcAddress(all[i].name); if (p) *all[i].at = p; else fprintf(stderr, "oldgl: no %s\n", all[i].name); }
  const char *(*get)(unsigned) = (const char *(*)(unsigned))egl.GetProcAddress("glGetString"); if (get) fprintf(stderr, "oldgl: %s, %s\n", get(0x1F01), get(0x1F02)); return c; }
