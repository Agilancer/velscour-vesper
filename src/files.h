// Files: what the page (src/ui/files.c) and the one who does its work (src/files.c, vesper-files) must agree on: where the places are, what in them is the console's own and only to be looked at, and
// which names a drive can hold. The page asks these to say so beforehand; the helper asks them again, because it runs as root and believes nobody.
#ifndef VV_FILES_H
#define VV_FILES_H
#include "common.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
enum { PL_DATA, PL_CARD, PL_USB, PL_SYS };               // games and saves; the part of the card any computer can read; a USB drive; all the rest, which is only read
static const char *files_usb(void) { static char p[300]; if (!*p) { if (getenv("VV_DEV")) snprintf(p, sizeof p, "%s/usb", dir_run()); else snprintf(p, sizeof p, "/run/vesper-usb"); } return p; }      // (as src/ui/roms.c has them)
static const char *files_card(void) { static char p[300]; if (!*p) { if (getenv("VV_DEV")) snprintf(p, sizeof p, "%s/card", dir_data()); else snprintf(p, sizeof p, "/boot/firmware"); } return p; }
static const char *files_out(void) { static char p[300]; if (!*p) snprintf(p, sizeof p, "%s.out", files_usb()); return p; }      // a name in it: that drive was let go and is not to be laid out again while it is in (system/bin/vesper-sticks)
static bool files_under(const char *path, const char *root, const char **rel) { size_t n = strlen(root); if (strncmp(path, root, n) || (path[n] && path[n] != '/')) return false; *rel = path[n] ? path + n + 1 : path + n; return true; }
static int files_place(const char *path, char *root, size_t n, const char **rel) {      // which place a whole path lies in, where that place begins, and the way from there; -1: no path of ours
  const char *r; if (*path != '/') return -1;
  if (files_under(path, files_usb(), &r) && *r) { size_t l = strcspn(r, "/"); if (l > 200 || *r == '.') return -1; snprintf(root, n, "%s/%.*s", files_usb(), (int)l, r); *rel = r[l] ? r + l + 1 : r + l; return PL_USB; }
  if (files_under(path, files_card(), rel)) { snprintf(root, n, "%s", files_card()); return PL_CARD; } if (files_under(path, dir_data(), rel)) { snprintf(root, n, "%s", dir_data()); return PL_DATA; }
  snprintf(root, n, "/"); *rel = path + 1; return PL_SYS;
}
static bool files_tail(const char *s, const char *end) { size_t a = strlen(s), b = strlen(end); return a >= b && !strcasecmp(s + a - b, end); }
// Why a thing may only be looked at, in words for the person; NULL: it is theirs to do with as they like. `rel` is its way from the place's root ("" is the root itself, in which things may be made).
static const char *files_kept(int place, const char *rel) {
  char top[256]; snprintf(top, sizeof top, "%.*s", (int)strcspn(rel, "/"), rel); if (place == PL_SYS) return "The system is only to be looked at: it is the same on every console, and an update brings it anew"; if (place == PL_USB || !*top) return NULL;
  if (place == PL_DATA) { static const char *const OWN[] = {"settings.conf", "library", "games", "web", "shelf", "pads", "residents", "residents.new", NULL}; for (int i = 0; OWN[i]; i++) if (!strcmp(top, OWN[i])) return "The console keeps this itself: its settings, its library and the games it has fetched"; if (!strcmp(rel, "home") || !strcmp(rel, "roms")) return "The folder itself stays: every save, or every game you brought, lies in it. What is in it is yours to do with as you like"; return *top == '.' ? "The console keeps this itself" : NULL; }
  if (!strcasecmp(top, "vesper.txt") || !strcasecmp(top, "roms") || !strcasecmp(top, "sounds")) return NULL;      // (the card's small part: what the console is told, the games and the sounds brought to it)
  static const char *const ENDS[] = {".dtb", ".dtbo", ".img", ".elf", ".dat", ".bin", ".cpio", ".tga", ".sig", ".gz", ".xz", NULL}, *const NAMES[] = {"config.txt", "cmdline.txt", "overlays", "issue.txt", "LICENCE.broadcom", "COPYING.linux", "READ ME.txt", "os", "version", NULL};
  for (int i = 0; ENDS[i]; i++) if (files_tail(top, ENDS[i])) return "The console starts from this: it is only to be looked at"; for (int i = 0; NAMES[i]; i++) if (!strcasecmp(top, NAMES[i])) return "The console starts from this: it is only to be looked at";
  return !strncasecmp(top, "splash", 6) || !strncasecmp(top, "kernel", 6) || !strncasecmp(top, "initr", 5) || !strncasecmp(top, "bcm27", 5) || !strncasecmp(top, "start", 5) || !strncasecmp(top, "fixup", 5) || !strncasecmp(top, "bootcode", 8) ? "The console starts from this: it is only to be looked at" : NULL;
}
// A name as such: NULL if it will do; else why not. `strict`: for a drive that any computer reads (FAT, exFAT, NTFS), which holds fewer signs than the card does.
static const char *files_name(const char *s, bool strict) {
  size_t n = strlen(s); if (!n) return "A name cannot be empty"; if (n > 255) return "That name is too long"; if (!strcmp(s, ".") || !strcmp(s, "..") || strchr(s, '/')) return "A name cannot have a / in it, nor be dots alone"; if (!strncmp(s, ".vesper-part-", 13)) return "That name is kept for what is being written";
  if (!strict) return NULL; for (const unsigned char *c = (const unsigned char *)s; *c; c++) if (*c < 32 || strchr("\\:*?\"<>|", *c)) return "A drive of this kind cannot hold a name with \\ : * ? \" < > | in it"; if (s[n - 1] == '.' || s[n - 1] == ' ') return "A drive of this kind cannot hold a name that ends in a dot or a space";
  size_t u = 0; for (const unsigned char *c = (const unsigned char *)s; *c; u++) { int k = *c >= 0xF0 ? 4 : *c >= 0xE0 ? 3 : *c >= 0xC0 ? 2 : 1; if (*c >= 0x80 && *c < 0xC0) return "A drive of this kind cannot hold this name: its letters are damaged"; for (int i = 1; i < k; i++) if ((c[i] & 0xC0) != 0x80) return "A drive of this kind cannot hold this name: its letters are damaged"; c += k; if (k == 4) u++; }
  return u > 255 ? "That name is too long" : NULL;
}
static bool files_part(const char *name) { return !strncmp(name, ".vesper-part-", 13); }      // what was being written when the power went, or the stick: never copied, and it may be deleted
#define FILES_JOB "files.job"                            // in dir_run(): what is to be done, its words parted by NUL: the deed (copy move delete mkdir rename eject), what to do when a name is there already (ask replace both skip), where to, then each thing
#define FILES_STATUS "files.status"                      // how far it is, key=value: phase (counting working asking done stopped failed), op, n, of, bytes, ofbytes, name, ask, error, left (links and the like that were left out)
#define FILES_ANSWER "files.answer"                      // the answer to `ask`: replace, both or skip, and " all" after it for the rest
#endif
