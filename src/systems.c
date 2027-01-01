#define _GNU_SOURCE
#include "systems.h"
#include <ctype.h>
#include <dirent.h>
#include <fnmatch.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
const Sys SYS[] = {
  {"gb",      "Game Boy",         "mgba",            NULL,         "gb gbc sgb|",               "gb gbc gameboy gameboycolor nintendogameboy nintendogameboycolor",       NULL,                       TWO,   false, 0, false},
  {"gba",     "Game Boy Advance", "mgba",            NULL,         "gba agb|",                  "gba gameboyadvance nintendogameboyadvance",                              "gba_bios.bin",             TWO,   false, 0, false},
  {"nes",     "NES",              "fceumm",          NULL,         "nes unf unif fds|",         "nes famicom nintendo nintendoentertainmentsystem fds",                   "disksys.rom",              TWO,   false, 0, false},
  {"snes",    "Super Nintendo",   "snes9x",          "snes9x2010", "sfc smc swc fig|",          "snes sfc supernintendo superfamicom superness supernintendoentertainmentsystem", NULL,               FOUR,  false, 0, false},
  {"sms",     "Master System",    "genesis_plus_gx", NULL,         "sms sg gg|",                "sms mastersystem segamastersystem gamegear segagamegear sg1000",          NULL,                       SEGA2, false, 0, false},
  {"genesis", "Genesis",          "genesis_plus_gx", NULL,         "gen md smd|bin 68k",        "genesis megadrive segagenesis segamegadrive md gen",                      NULL,                       SEGA6, false, 0, false},
  {"psx",     "PlayStation",      "pcsx_rearmed",    NULL,         "pbp|cue chd m3u ccd iso img exe", "psx ps1 playstation sonyplaystation playstation1 psone",            "scph5501.bin scph1001.bin scph7001.bin scph5500.bin scph5502.bin psxonpsp660.bin", DISC, true, 0, false},
  {"saturn",  "Sega Saturn",      "yabause",         NULL,         "|cue chd m3u ccd iso mds",  "saturn segasaturn",                                                       "saturn_bios.bin mpr-17933.bin sega_101.bin sega1003.bin mpr-18811.bin", DISC,  true,  1, false},
  {"n64",     "Nintendo 64",      "mupen64plus_next", NULL,        "n64 z64 v64 ndd|bin rom",   "n64 nintendo64 ultra64",                                                  NULL,                       DISC,  false, 1, true},
  {"gc",      "GameCube",         "dolphin",         NULL,         "gcm gcz rvz|iso ciso dol",  "gc gcn ngc gamecube nintendogamecube",                                    NULL,                       CUBE,  true,  2, true},
  {"dc",      "Dreamcast",        "flycast",         NULL,         "gdi cdi|cue chd m3u elf",      "dc dreamcast segadreamcast",                                              "dc_boot.bin dc_flash.bin", DISC,  true,  1, true},
  {"ps2",     "PlayStation 2",    "ps2",             NULL,         "|iso chd cso zso bin cue gz m3u elf", "ps2 playstation2 sonyplaystation2",                            "+scph[1-9][0-9][0-9][0-9][0-9]*.bin scph-[1-9][0-9][0-9][0-9][0-9]*.bin ps2*.bin", DISC, true, 2, true},
  {"wswan",   "WonderSwan",       "wswan",           NULL,         "ws wsc pc2|",               "ws wsc wswan wonderswan wonderswancolor bandaiwonderswan bandaiwonderswancolor swancrystal", NULL,   TWO,   false, 0, true},
  {"psp",     "PSP",              "ppsspp",          NULL,         "cso|iso pbp chd prx",       "psp playstationportable sonypsp sonyplaystationportable",                 NULL,                       DISC,  true,  1, true},
  {"ngp",     "Neo Geo Pocket",   "ngp",             NULL,         "ngp|",                      "ngp neogeopocket snkneogeopocket",                                        NULL,                       FOUR,  false, 0, true},
  {"ngpc",    "Neo Geo Pocket Color", "ngp",         NULL,         "ngc ngpc npc|",             "ngpc neogeopocketcolor neogeopocketcolour snkneogeopocketcolor",          NULL,                       FOUR,  false, 0, true},
  {"ds",      "Nintendo DS",      "melonds",         NULL,         "nds|",                      "ds nds nintendods",                                                       "bios7.bin bios9.bin firmware.bin", DISC, false, 1, true},
};
_Static_assert(sizeof SYS / sizeof *SYS == NSYS, "systems.h counts them");
const Sys *sys_get(const char *id) { for (int i = 0; i < NSYS; i++) if (id && !strcmp(SYS[i].id, id)) return &SYS[i]; return NULL; }
bool sys_there(const Sys *s) { char p[500]; if (s->late && machine()->gen == 3) return false; if (!access(fmts(p, sizeof p, "%s/cores/%s.so", dir_lib(), s->core), F_OK) || access(fmts(p, sizeof p, "%s/rest.due", dir_share()), F_OK)) return true; return !access(fmts(p, sizeof p, "%s/rest.here", dir_share()), F_OK); }
static const char *ending(const char *f) { const char *s = strrchr(f, '/'), *d = strrchr(s ? s : f, '.'); return d && d[1] ? d + 1 : ""; }
static bool among(const char *list, const char *w, size_t end) { size_t n = strlen(w); if (!n) return false; for (const char *p = list; p < list + end;) { size_t l = strcspn(p, " |"); if (l == n && !strncasecmp(p, w, n)) return true; p += l; while (*p == ' ' || *p == '|') p++; } return false; }
bool sys_takes(const Sys *s, const char *file, bool in) { const char *e = ending(file); return among(s->ext, e, in ? strlen(s->ext) : strcspn(s->ext, "|")) || (in && !s->disc && !strcasecmp(e, "zip")); }
const Sys *sys_of_file(const char *file) { for (int i = 0; i < NSYS; i++) if (sys_takes(&SYS[i], file, false)) return &SYS[i]; return NULL; }
const Sys *sys_of_folder(const char *f) { char b[80]; size_t n = 0; for (; *f && n < sizeof b - 1; f++) if (isalnum((unsigned char)*f)) b[n++] = (char)tolower((unsigned char)*f); b[n] = 0; for (int i = 0; i < NSYS; i++) if (among(SYS[i].folders, b, strlen(SYS[i].folders))) return &SYS[i]; return NULL; }
bool sys_part(const char *file) { const char *e = ending(file); static const char l[] = "bin sub img mdf wav ecm"; return among(l, e, sizeof l - 1); }
void sys_clean(char *o, size_t n, const char *file) {
  const char *s = strrchr(file, '/'); s = s ? s + 1 : file; const char *e = strrchr(s, '.'); if (!e) e = s + strlen(s); size_t k = 0; int deep = 0; for (; s < e && k < n - 1; s++) { if (*s == '(' || *s == '[') deep++; else if (*s == ')' || *s == ']') { if (deep) deep--; } else if (!deep) { char c = *s == '_' ? ' ' : *s; if (c != ' ' || (k && o[k - 1] != ' ')) o[k++] = c; } } while (k && o[k - 1] == ' ') k--; o[k] = 0;
  char *t = strstr(o, ", The"); if (t && (t[5] == 0 || !strncmp(t + 5, " - ", 3))) { char r[200]; *t = 0; snprintf(r, sizeof r, "The %s%s", o, t + 5); snprintf(o, n, "%s", r); } if (!*o) snprintf(o, n, "%.*s", (int)(n - 1), file);
}
static bool asked(const char *list, const char *f) { char w[64]; for (const char *p = list + (*list == '+'); *p;) { size_t l = strcspn(p, " "); if (l < sizeof w) { memcpy(w, p, l); w[l] = 0; if (!fnmatch(w, f, FNM_CASEFOLD)) return true; } p += l; while (*p == ' ') p++; } return false; }
bool sys_lacks(const Sys *s) { if (!s->ask || *s->ask != '+') return false; char p[500]; DIR *d = opendir(fmts(p, sizeof p, "%s/roms/bios", dir_data())); bool there = false; struct dirent *e; while (d && !there && (e = readdir(d))) there = asked(s->ask, e->d_name); if (d) closedir(d); return !there; }
const char *sys_own(const Sys *s, const char *file) {      // (the Saturn's goes by many names, and its core knows one)
  static _Thread_local char o[64]; const char *f = strrchr(file, '/'); f = f ? f + 1 : file; if (!s->ask || strlen(f) >= sizeof o || strchr(f, ' ') || !asked(s->ask, f)) return NULL; size_t n = strcspn(s->ask, " "); if (!strcmp(s->id, "saturn")) { memcpy(o, s->ask, n); o[n] = 0; } else { for (n = 0; f[n]; n++) o[n] = (char)tolower((unsigned char)f[n]); o[n] = 0; } return o;
}
