/* files.c: Maelstrom's utils/files.c for a console: its data beside it, what it keeps under $HOME. No packs of other pictures and sounds */
#include "more.h"
#include "../utils/files.h"
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
static char data[512], home[512];
typedef struct { Uint8 *p; size_t n, at, room; } Mem;
static Mem *mem(SDL_RWops *f) { return (Mem *)f->hidden.unknown.data1; }
void *own_mem(SDL_RWops *f) { return mem(f)->p; }
static Sint64 SDLCALL m_size(SDL_RWops *f) { return (Sint64)mem(f)->n; }
static Sint64 SDLCALL m_seek(SDL_RWops *f, Sint64 to, int from) { Mem *m = mem(f); Sint64 at = to + (from == RW_SEEK_CUR ? (Sint64)m->at : from == RW_SEEK_END ? (Sint64)m->n : 0); if (at < 0 || at > (Sint64)m->n) return -1; return (Sint64)(m->at = (size_t)at); }
static size_t SDLCALL m_read(SDL_RWops *f, void *p, size_t s, size_t n) { (void)f, (void)p, (void)s, (void)n; return 0; }
static size_t SDLCALL m_write(SDL_RWops *f, const void *p, size_t s, size_t n) {
  Mem *m = mem(f); size_t l = s * n; if (m->at + l + 1 > m->room) { size_t r = (m->at + l + 1) * 2; Uint8 *q = (Uint8 *)SDL_realloc(m->p, r); if (!q) return 0; m->p = q; m->room = r; }
  SDL_memcpy(m->p + m->at, p, l); m->at += l; if (m->at > m->n) m->n = m->at; return n; }
static int SDLCALL m_close(SDL_RWops *f) { SDL_free(mem(f)->p); SDL_free(mem(f)); SDL_FreeRW(f); return 0; }
SDL_RWops *SDL_IOFromDynamicMem(void) { SDL_RWops *f = SDL_AllocRW(); if (!f) return NULL; f->size = m_size; f->seek = m_seek; f->read = m_read; f->write = m_write; f->close = m_close; f->type = SDL_RWOPS_UNKNOWN; f->hidden.unknown.data1 = SDL_calloc(1, sizeof(Mem)); return f; }
bool InitFilesystem(const char *me, const char *org, const char *app) { (void)me, (void)org, (void)app; char *b = SDL_GetBasePath(); SDL_snprintf(data, sizeof data, "%sData/", b ? b : ""); SDL_free(b); const char *h = SDL_getenv("HOME"); SDL_snprintf(home, sizeof home, "%s/", h && *h ? h : "."); return true; }
void QuitFilesystem(void) {}
bool SetModFile(const char *f) { return !f || !*f; }
SDL_IOStream *OpenRead(const char *f) { char p[1024]; SDL_snprintf(p, sizeof p, "%s%s", data, f); return SDL_RWFromFile(p, "rb"); }
char *LoadFile(const char *f) { SDL_RWops *s = OpenRead(f); return s ? (char *)SDL_LoadFile_RW(s, NULL, 1) : NULL; }
SDL_Storage *OpenUserStorage(void) { return (SDL_Storage *)home; }
SDL_IOStream *OpenUserFile(const char *f) { char p[1024]; SDL_snprintf(p, sizeof p, "%s%s", home, f); return SDL_RWFromFile(p, "rb"); }
char *LoadUserFile(const char *f) { SDL_RWops *s = OpenUserFile(f); return s ? (char *)SDL_LoadFile_RW(s, NULL, 1) : NULL; }
bool SaveUserFile(const char *f, SDL_IOStream *s) {      /* (beside, then in its place: the plug may be pulled) */
  char p[1024], q[1040]; SDL_snprintf(p, sizeof p, "%s%s", home, f); for (char *c = p + SDL_strlen(home); (c = SDL_strchr(c, '/')); c++) { *c = 0; mkdir(p, 0755); *c = '/'; } SDL_snprintf(q, sizeof q, "%s.new", p);
  bool ok = false; FILE *o = fopen(q, "wb"); if (o) { ok = fwrite(mem(s)->p, 1, mem(s)->n, o) == mem(s)->n; ok = fflush(o) == 0 && fsync(fileno(o)) == 0 && ok; ok = fclose(o) == 0 && ok; ok = ok && rename(q, p) == 0; if (!ok) remove(q); }
  if (!ok) SDL_SetError("%s was not written", p); SDL_RWclose(s); return ok; }
bool SDL_EnumerateStorageDirectory(SDL_Storage *s, const char *dir, SDL_EnumerationResult (*f)(void *, const char *, const char *), void *ud) {
  char p[1024]; (void)s; SDL_snprintf(p, sizeof p, "%s%s", home, dir); DIR *d = opendir(p); if (!d) return false; SDL_snprintf(p, sizeof p, "%s/", dir);
  for (struct dirent *e; (e = readdir(d));) { size_t n = SDL_strlen(e->d_name); if (e->d_name[0] != '.' && !(n > 4 && !SDL_strcmp(e->d_name + n - 4, ".new"))) f(ud, p, e->d_name); } closedir(d); return true; }
bool SDL_RemoveStoragePath(SDL_Storage *s, const char *f) { char p[1024]; (void)s; SDL_snprintf(p, sizeof p, "%s%s", home, f); return remove(p) == 0; }
