// Velscour Vesper: what every program of the console shares. Paths, small text files of key=value, clocks, logging.
#ifndef VV_COMMON_H
#define VV_COMMON_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>

#define VV_VERSION "0.10.1"
#define VV_USER "vesper"             // who the screens and the games run as; vesperd alone is root

const char *dir_data(void);          // what outlives the power: /data/vesper        ($VV_DATA)
const char *dir_run(void);           // what does not:            /run/vesper         ($VV_RUN)
const char *dir_share(void);         // pictures, fonts, library: /usr/share/vesper   ($VV_SHARE)
const char *dir_lib(void);           // the console's programs:   /usr/lib/vesper     ($VV_LIB)
bool tell_console(const char *m);        // one word to vesperd, from any program of the console's or a native game ("shown": my picture is up)

#define NOTE "/run/vesper-note"     // one line: what the console is doing while it starts (vesper-ember shows it)
void note(const char *s);            // ... written by whoever does it ("." when there is nothing more to say); $VV_DEV keeps it in dir_run()
pid_t read_ahead(const char *list);  // a child that reads what share/<list> names into memory, out of everybody's way, and is gone
int low_power(void);                 // is the supply too weak? 2 now, 1 it has been, 0 no, -1 nobody knows

int64_t now_ms(void);                // a clock that only goes forward
void vlog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
char *fmts(char *out, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));   // snprintf that returns `out`
bool mkdirs(const char *path);       // the folder and all above it
bool mkparent(const char *path);     // the folder a file is to stand in
char *read_all(const char *path, size_t *len);                    // a whole file, NUL-terminated; free() it
bool write_atomic(const char *path, const void *data, size_t n);  // written beside, flushed, then moved into place: never half a file
int read_line(const char *path, char *out, size_t n);             // the first line of a small file, trimmed; its length or -1
void trim(char *s);
bool safe_id(const char *s);         // a name that may be part of a path: letters, digits, - _ .

// key=value files (settings, a game's entry in the library). '#' begins a comment line.
typedef struct { char *k, *v; } KvPair;
typedef struct { KvPair *a; int n, cap; } Kv;
bool kv_load(Kv *kv, const char *path);
const char *kv_get(const Kv *kv, const char *k, const char *def);
int kv_int(const Kv *kv, const char *k, int def);
void kv_set(Kv *kv, const char *k, const char *v);                // v NULL takes the key out
bool kv_save(const Kv *kv, const char *path);
void kv_free(Kv *kv);

// A game's entry: <data>/library/<id>.game over the one the console ships with (<share>/library/<id>.game).
bool game_load(Kv *kv, const char *id);
char *game_path(char *out, size_t n, const char *id);             // where a change to it is written

typedef struct { char name[64]; int ram_mb, gen; } Machine;       // gen: 3, 4, 5 (the Pi's), 0 anything else
const Machine *machine(void);
#endif
