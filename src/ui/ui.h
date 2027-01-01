// The console's screens: what its parts say to each other.
#ifndef VV_UI_H
#define VV_UI_H
#include "../common.h"
#include "../pads.h"
#include "gfx.h"
#include <poll.h>
#include <stdarg.h>

// ---- the look ----
#define INK    0x07040dff                                // (night, gold, blood)
#define NIGHT  0x120825ff
#define PANEL  0x1d0f33f4
#define IVORY  0xf3eef0ff
#define DIM    0xe9e0efb0
#define FAINT  0xe9e0ef66
#define HAIR   0xe9e0ef22
#define GOLD   0xe8bc55ff
#define PALE   0xfbe6a2ff                                // gold where the light falls on it
#define BRONZE 0xb67a26ff                                // and where it does not
#define EMBER  0xa81a22ff
enum { I_WIFI0, I_WIFI1, I_WIFI2, I_WIFI3, I_CABLE, I_PAD, I_BLUE, I_LOCK, I_SOUND, I_SCREEN, I_CHIP, I_POWER, I_PLUS, I_GLOBE, I_DOWN, I_CHECK, I_WARN, I_CHEV, I_BKSP, I_SHIFT, I_TRASH, I_REFRESH, I_PLAY, I_OUT, I_FIND, I_METER, I_CLOCK, I_GEAR, I_PICTURE };   // the order they are painted in (tools/make_art.py)

// ---- window.c: the screen, by way of the compositor ----
#include "window.h"

// ---- sound.c ----
enum { S_MOVE, S_OK, S_BACK, S_NO, S_OPEN, S_LAUNCH, S_OFF, S_BOOT, S_N };
const char *sound_key(int s); const char *sounds_own(void); void sounds_chosen(void); void sound_try(int s, const char *id);      // which sound each of them is: settings `sound_move=...`; the folder of somebody's own; read the settings again; hear one
extern bool rows_hush;
void sound_open(void); void sound_follow(void); void sound_close(void); void sound(int which); void volume_set(int percent);
void sound_ready(int s); bool sound_awake(void); float sound_heard(void); void sound_shape(int s, float low[], float high[], int n); void sound_film(int16_t *o, int n); bool filming(void);

// ---- net.c: Wi-Fi (iwd) and Bluetooth (BlueZ), over the system bus; nothing here ever waits ----
typedef struct { char path[160], name[70], type[12]; int dbm; bool on, known; } WifiNet;
typedef struct { char path[100], name[80], icon[30], addr[20]; bool paired, on, pad, busy; int rssi; } BtDev;
typedef struct { bool wifi, bt, scanning, finding, wired, online; char state[24], ip[48], ssid[70]; WifiNet nets[48]; int nnets; BtDev devs[32]; int ndevs; char note[120]; } Net;
extern Net N;
void net_open(int in); void net_close(void); int net_poll(struct pollfd *p); void net_pump(void);
void wifi_scan(void); void wifi_join(const WifiNet *w, const char *pass); void wifi_forget(const WifiNet *w);
void bt_find(bool on); void bt_join(const BtDev *d); void bt_forget(const BtDev *d);

// ---- main.c ----
extern float T, DT;                                    // seconds since the start; since the last picture
extern bool moving;                                    // something is on its way: draw the next one at once
extern Kv set;                                         // settings.conf
typedef struct { char id[104], title[90], by[80], line[160]; char cover[400], icon[400], face[400], hero[400]; float tint[3]; bool web, kept, fresh, ships, renews, both, absent, sys, own, port; int order; long long played; Tex tex, round; int tried; } Game;   // absent: one of the console's own whose files are not here yet; renews: it comes with the console and its repository may have a newer one (vesper-web renew); both: it can be played by the console's own player or in the browser; face: a square picture, for its tile while it is small; hero: a wide one, for the background
enum { GAMES = 200 }; extern Game games[GAMES]; extern int ngames;      // port: a game of somebody else's that runs here by itself, neither web page nor console of old
typedef struct { int slot, bat; char name[80], id[12]; bool guessed; } PadInfo; extern PadInfo padi[8]; extern int npads;
float ease(float *v, float to, float rate);            // toward `to`, quicker or slower; the same at any frame rate
void ask(const char *fmt, ...) __attribute__((format(printf, 1, 2)));      // to vesperd
void setting(const char *k, const char *v);            // kept at once
void games_load(void); Tex *game_tex(Game *g); Tex *game_face(Game *g); void draw_cover(Game *g, float x, float y, float w, float h, float r, Col tint);
pid_t run_web(const char *verb, const char *arg); bool kept_child(pid_t p, int code); void fetch_first(Game *g); bool web_status(const char *id, Kv *out);
void leave(int code); void clock_text(char *out, size_t n); const char *day_text(char *out, size_t n); void apply_zone(void);
typedef struct { void (*open)(void); void (*draw)(void); void (*key)(int k, bool again); void (*tick)(void); int deep; float blur, head, foot, from; bool bar, own; } Page;   // deep: how far from home, so that what comes slides in from the right side; then how the background lies under it (gfx.h, back_lay); bar: with the clock over it; own: it sees to its own coming
extern const Page HOME, LIBRARY, FIND, SETTINGS, BACKS, SOUNDS, ROMS, ADDROM, RESIDENTS, PORTS, SHOP, UPDATE, FILER, LOADING, MENU, BOOT; extern const Page *page; extern float page_in;
void go(const Page *p); void start(Game *g);

typedef struct { float v, d; } Spr; float spr(Spr *s, float to, float k, float z);      // a spring: k how stiff, z how much it is held back (1: it never passes its mark)
void from_at(float x, float y, float w, float h, float r); void game_away(Game *g);      // the tile a game is opened from; it leaves the library, and its files the card

// ---- ports.c: what stands on home, and the folder of the ports ----
enum { SHELF = 28 };                                   // so many games and consoles of old stand on home, the owner's own first (by_played in main.c), then the last played; the Web Player has them all
extern Game *home[SHELF + 1]; extern int nhome; void home_list(void); bool is_folder(const Game *g); void folder_tile(float x, float y, float w, float h, float r, float wide);
const Page *page_of(const char *id);                   // where one comes back to from a game: its console's page, the folder, or home
bool home_is(const char *id, int *i);                  // where on home it stands: its own tile, or the folder it is in (then false)

// ---- shelf.c: games that can be had besides ----
void shop_from(const Page *p);                         // the page it goes back to
void shelf_tick(void); bool shelf_child(pid_t p, int code);

// ---- files.c: the card and the USB drives, looked into and put in order with a controller ----
void files_from(const Page *p); void files_ended(int code);      // the page it goes back to; vesper-files (src/files.c) has done its errand, or has not: 0 done, 4 stopped, 5 never begun

// ---- update.c: the console's own newer versions ----
void update_tick(void); void update_ended(int code); void update_notice(void); void update_from(const Page *p); const char *update_new(void); bool update_ready(void);      // (from: the page it goes back to; new: the number of one that is not here yet, or NULL)

// ---- roms.c: the consoles of old (Game.sys), a page each ----
bool roms_for(const char *id); int roms_count(const char *id); void roms_name(Game *g); bool roms_child(pid_t p); float seg_(float t);      // the page is to be this one's; how many games it has; the game that is in it, for a title

// ---- scene.c: the living backgrounds ----
int scenes(void); const char *scene_id(int i); const char *scene_name(int i); int scene_find(const char *id);
void scene_set(int i, Game *g); bool scene_ready(void); bool scene_warm(void);                    // fetched meanwhile, then faded to; g: the game in hand, for the one that shows it
void scene_cam(float x, float y);                      // where one looks: what is near slides further than what is far
void scene_draw(float blur, float head, float foot, float from); Col scene_tone(float a);    // the light its sky throws on things
Col tint_col(const float t[3], float a);
bool show_begin(void); bool show_ready(void); void show_end(void); void show_draw(float light);      // show.c: the screensaver
void boot_over(void);                                  // the last of the start-up, over the home it opens on

// ---- resident.c: the one who lives on Home ----
typedef struct { float x, w, y; } Ledge;               // what can be stood on: from where, how wide, how high its top is
void resident_home(const Ledge *tiles, int nt, const Ledge *cards, int nc, float words, float title, int chosen, const Game *g);      // words, title: how far to the right the line over the tiles goes, and the name over that
void resident_event(const char *what); int resident_shook(void); const char *resident_name(void), *resident_say(void); void resident_save(void);      // what has happened (doings.txt, `on=`); the tile it has jumped on, or -1; who is here, NULL if nobody is; who was chosen; what was seen, kept

// ---- shine.c: light that runs, sparks that fly, dust that hangs in it. calm(): none of it is wanted; rich(): this machine can draw the costlier form (a Pi 5) ----
bool calm(void); bool rich(void); void motes(int layer, float kick, float a); float light_of(const Tex *t); void comet(float x, float y, float w, float h, float r, int n, float len, float k); void sparks_draw(void);
void spark(float x, float y, float vx, float vy, float life, float w, Col c); void sparks_off(float x, float y, float w, float h, float r, int n, float push_, Col c); void sparks_by(float x, float y, float h, float dir, int n, Col c);
void name_in_(int font, float size, float x, float y, float w, float t, const char *s); void sweep(float k, float dir); extern float page_t;      // page_t: seconds since this page was gone to

// ---- widgets.c ----
typedef struct { int icon; char label[100], value[90]; int id, arg; enum { R_ACT, R_PICK, R_SLIDE, R_INFO, R_HEAD } kind; float at; Col tone; } Row;   // PICK: < value >; SLIDE: at 0..1
typedef struct { Row r[160]; int n, sel; float y, glow; } Rows;
Row *row(Rows *l, int kind, int id, int icon, const char *label, const char *fmt, ...) __attribute__((format(printf, 6, 7)));
void rows_draw(Rows *l, float x, float y, float w, float h, bool lit); int rows_key(Rows *l, int k);      // the id acted on: +1000 with RIGHT, +2000 with LEFT, +3000 with X; -1 none
void topbar(const char *title); void status(float a); extern float hint_y; void hints(const char *const *h);       // pairs: button, what it does; NULL ends
Tex *mark(void); void panel(float x, float w, bool right, float in);       // a slab of glass with one edge cut to the slope of the V
void lit(float x, float y, float w, float h, float r, float k); void button(const char *b, float x, float y, float s, Col c);
void toast(const char *fmt, ...) __attribute__((format(printf, 1, 2))); void toasts(void);
void ask_yes(const char *title, const char *body, const char *yes, void (*fn)(void));
void ask_text(const char *title, const char *hint, const char *start, bool secret, void (*fn)(const char *));
void sheet_open(Game *g);
bool modal(void); void modal_draw(void); void modal_key(int k, bool again, int pad); void modal_text(const char *s);
void learn_open(void); void learn_raw(int dev, const char *what); bool learning_now(void);
void name(int font, float size, float x, float y, float w, int align, Col c, const char *s);      // no wider than w: smaller letters sooner than fewer
#endif
