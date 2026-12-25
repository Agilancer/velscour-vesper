// gles.c: OpenGL ES 2 for a game that calls it by name. No card has the files to link with, but SDL loads the driver's libGLESv2 for its window in any case: here it is opened first, and each function is a jump into it.
#include <dlfcn.h>
#include <stdio.h>
static long nothing(void) { return 0; }
#if defined(__aarch64__)
#define G(n) void *es_##n = (void *)nothing; __asm__(".text\n.globl " #n "\n.type " #n ", %function\n" #n ":\n adrp x16, es_" #n "\n ldr x16, [x16, :lo12:es_" #n "]\n br x16\n");
#else
#define G(n) void *es_##n = (void *)nothing; __asm__(".text\n.globl " #n "\n.type " #n ", @function\n" #n ":\n jmp *es_" #n "(%rip)\n");
#endif
#include GLS
#undef G
#define G(n) {#n, &es_##n},
static const struct { const char *name; void **at; } all[] = {
#include GLS
  {NULL, NULL}};
__attribute__((constructor)) static void open_it(void) { void *l = dlopen("libGLESv2.so.2", RTLD_NOW | RTLD_GLOBAL), *f; if (!l) { fprintf(stderr, "gles: %s\n", dlerror()); return; } for (int i = 0; all[i].name; i++) if ((f = dlsym(l, all[i].name))) *all[i].at = f; }
