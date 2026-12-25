// console.cpp: Armagetron Advanced by pads (included by its gGame.cpp): what a pad says, the pages of one television, and who rides
#include <SDL/pads.h>
#include "rViewport.h"
#include "ePlayer.h"
#include "eCamera.h"
#include "eTeam.h"

// ---- pads: every pad's buttons become the keys of its own rider, or a page's own keys while one is open ----
enum { KEYS = 160 };      // (keys no keyboard has: seven a rider, in the order of share/config/autoexec.cfg)
enum { LEFT, RIGHT, BRAKE, LOOK_LEFT, LOOK_RIGHT, LOOK_BACK, VIEW, SCORES, MENU, NO = 0 };
static int way(int p, int less, int more, int axis, int b1, int b2) { int v = axis < 0 ? 0 : vv_pad_axis(p, axis); return (v < less || (b1 >= 0 && vv_pad_button(p, b1)) ? 1 : 0) | (v > more || (b2 >= 0 && vv_pad_button(p, b2)) ? 2 : 0); }

bool vv_pad_event(SDL_Event *e) {      // is there one more? (uInputQueue.cpp asks before it asks SDL)
  static int held[4][14];      // the key each of them pressed, for its release
  for (int p = 0; p < 4; p++) {
    bool there = vv_pad_there(p); int k = held[p][1] || held[p][0] ? 11000 : 17000;
    int x = there ? way(p, -k, k, VV_LX, VV_LEFT, VV_RIGHT) : 0, y = there ? way(p, -17000, 17000, VV_LY, VV_UP, VV_DOWN) : 0, look = there ? way(p, -17000, 17000, VV_RX, VV_LB, VV_RB) : 0;
    bool a = there && vv_pad_button(p, VV_A), brake = a || (there && (vv_pad_button(p, VV_B) || vv_pad_axis(p, VV_RT) > 9000 || vv_pad_axis(p, VV_LT) > 9000)), page = uMenu::MenuActive(); int r = KEYS + p * 7;
#define B(b) (there && vv_pad_button(p, b))
    struct { bool down; int game, page; } now[14] = {{!!(x & 1), r + LEFT, SDLK_LEFT}, {!!(x & 2), r + RIGHT, SDLK_RIGHT}, {!!(y & 1), NO, SDLK_UP}, {!!(y & 2), NO, SDLK_DOWN}, {a, NO, SDLK_RETURN}, {B(VV_B), NO, SDLK_ESCAPE}, {brake, r + BRAKE, NO},
      {!!(look & 1), r + LOOK_LEFT, NO}, {!!(look & 2), r + LOOK_RIGHT, NO}, {there && vv_pad_axis(p, VV_RY) > 17000, r + LOOK_BACK, NO}, {B(VV_X) || B(VV_Y), r + VIEW, NO}, {B(VV_BACK), SDLK_TAB, SDLK_ESCAPE}, {B(VV_START), SDLK_ESCAPE, sg_IngameMenu ? SDLK_ESCAPE : SDLK_RETURN}};
    for (int i = 0; i < 14; i++) if (now[i].down != !!held[p][i]) {
      int key = held[p][i] ? held[p][i] : page ? now[i].page : now[i].game; bool down = now[i].down; held[p][i] = down ? key ? key : -1 : 0; if (key <= 0) continue;
      memset(e, 0, sizeof *e); e->type = down ? SDL_KEYDOWN : SDL_KEYUP; e->key.state = down ? SDL_PRESSED : SDL_RELEASED; e->key.keysym.sym = (SDLKey)key; e->key.keysym.unicode = key; return true;
    }
  }
  return false;
}

// ---- who rides, in which colour, and how the screen is shared ----
static int riders = 1, across = 0; static tConfItem<int> across_("VV_ACROSS", across);
static const struct { const char *name; int r, g, b; } COLOURS[] = {{"Red", 15, 3, 3}, {"Orange", 15, 8, 1}, {"Yellow", 15, 14, 2}, {"Green", 3, 14, 4}, {"Ice", 4, 14, 15}, {"Blue", 4, 7, 15}, {"Violet", 10, 4, 15}, {"Pink", 15, 6, 11}, {"White", 15, 15, 15}};
enum { NC = sizeof COLOURS / sizeof *COLOURS };
static void seats() {      // a part of the screen for each rider, a rider for each part
  static const int way[] = {0, 0, 1, 3, 5}; rViewportConfiguration::next_conf_num = riders == 2 && across ? 2 : riders == 3 && across ? 4 : way[riders];
  for (int i = 0; i < MAX_VIEWPORTS; i++) s_newViewportBelongsToPlayer[i] = i;
  rViewport::Update(MAX_PLAYERS);
}
static void pads_seen() { static int had = -1; int n = vv_pads(); if (n < 1) n = 1; if (n > 4) n = 4; if (n != had) riders = had = n; }      // as many ride as there are pads, until told otherwise

struct Title : uMenu { bool first; Title(const tOutput &t, bool f) : uMenu(t, false), first(f) {} void OnRender() { pads_seen(); gLogo::SetBig(first); uMenu::OnRender(); } };      // (its picture stands behind the first page alone)
struct Colour : uMenuItemSelection<int> {
  int *rgb, now;
  Colour(uMenu *m, const tOutput &t, const tOutput &help, int *c) : uMenuItemSelection<int>(m, t, help, now), rgb(c), now(0) {
    long best = 1 << 20; for (int i = 0; i < NC; i++) { long a = c[0] - COLOURS[i].r, b = c[1] - COLOURS[i].g, d = c[2] - COLOURS[i].b, s = a * a + b * b + d * d; if (s < best) best = s, now = i; tColoredString w; w << tColoredString::ColorString(COLOURS[i].r / 15., COLOURS[i].g / 15., COLOURS[i].b / 15.) << COLOURS[i].name; NewChoice(w, "", i); }
  }
  void LeftRight(int d) { uMenuItemSelection<int>::LeftRight(d); rgb[0] = COLOURS[now].r; rgb[1] = COLOURS[now].g; rgb[2] = COLOURS[now].b; }
};

static void riders_page() {
  gLogo::SetBig(false);
  uMenu m("Riders"); uMenuItem *of[MAX_PLAYERS * 2]; int n = 0;
  uMenuItemSelection<int> a(&m, "The screen for two or three", "Left or right changes it", across); a.NewChoice("One above the other", "", 0); a.NewChoice("Side by side", "", 1);
  for (int p = riders - 1; p >= 0; p--) {
    ePlayer *who = ePlayer::PlayerConfig(p); tString t; t << "Rider " << p + 1 << ": the view"; uMenuItemSelection<eCamMode> *v = new uMenuItemSelection<eCamMode>(&m, t, "X changes it on the ride", who->startCamera); of[n++] = v;
    v->NewChoice("Behind", "", CAMERA_CUSTOM); v->NewChoice("Looks around by itself", "", CAMERA_SMART); v->NewChoice("From above", "", CAMERA_FOLLOW); v->NewChoice("From the seat", "", CAMERA_IN);
    tString c; c << "Rider " << p + 1 << ": the colour"; of[n++] = new Colour(&m, c, "", who->rgb);
  }
  m.Enter(); while (n) delete of[--n];
}

// ---- the match ----
static int rivals, skill; static const int SKILLS[] = {25, 45, 65, 85, 100};
struct Told : uMenuItemSelection<int> { void (*say)(); Told(uMenu *m, const char *t, const char *help, int &v, void (*s)()) : uMenuItemSelection<int>(m, t, help, v), say(s) {} void LeftRight(int d) { uMenuItemSelection<int>::LeftRight(d); say(); } };
static void say_rivals() { singlePlayer.autoNum = rivals < 0; if (rivals >= 0) singlePlayer.numAIs = rivals; }
static void say_skill() { singlePlayer.autoIQ = skill < 0; if (skill >= 0) singlePlayer.AI_IQ = SKILLS[skill]; }
static int arena, turns; static tConfItem<int> arena_("VV_ARENA", arena), turns_("VV_TURNS", turns); static const char *const ARENAS[] = {"square", "diamond", "octagon", "cross", "pillars"}, *const TURNS[] = {"4", "6", "8"};      // (share/resource/included/vesper/arena: maps.py)
static void ground() { tCurrentAccessLevel owner(tAccessLevel_Owner, true); std::stringstream s; s << "MAP_FILE vesper/arena/" << ARENAS[arena] << "-1.aamap.xml\nARENA_AXES " << TURNS[turns] << "\n"; bool told = tConfItemBase::printChange; tConfItemBase::printChange = false; tConfItemBase::LoadAll((std::istream &)s, false); tConfItemBase::printChange = told; }
template<class T> struct Of { const char *name; T v; }; template<class T, int N> static void choices(uMenuItemSelection<T> &i, const Of<T> (&all)[N]) { for (int k = 0; k < N; k++) i.NewChoice(all[k].name, "", all[k].v); }

static void rules_page() {
  gLogo::SetBig(false);
  uMenu m("The match"); rivals = singlePlayer.autoNum ? -1 : singlePlayer.numAIs; skill = -1; if (!singlePlayer.autoIQ) for (skill = 0; skill < 4 && SKILLS[skill] < singlePlayer.AI_IQ; ) skill++;
  static const Of<REAL> SPEED[] = {{"Slow", -2}, {"As it was made", 0}, {"Fast", 2}, {"Very fast", 4}}, SIZE[] = {{"Small", -5}, {"Middling", -3}, {"Large", -1}, {"Huge", 1}}, LONG[] = {{"As long as the ride", -1}, {"400 metres", 400}, {"200 metres", 200}, {"100 metres", 100}}, STAY[] = {{"Stay", -1}, {"Fall after 4 seconds", 4}, {"Fall at once", 0}}, HOLE[] = {{"None", 0}, {"Small", 4}, {"Large", 16}};
  static const Of<int> MANY[] = {{"More as you win", -1}, {"None", 0}, {"One", 1}, {"Two", 2}, {"Three", 3}, {"Four", 4}, {"Five", 5}, {"Six", 6}, {"Seven", 7}}, HOW[] = {{"Better as you win", -1}, {"Beginners", 0}, {"Fair", 1}, {"Good", 2}, {"Very good", 3}, {"The best", 4}};
  static const Of<int> TURN[] = {{"A quarter", 0}, {"A sixth", 1}, {"An eighth", 2}}, WHERE[] = {{"The square", 0}, {"The diamond", 1}, {"The octagon", 2}, {"The cross", 3}, {"Four pillars", 4}};
  uMenuItemSelection<REAL> hole(&m, "The hole a crash blows", "In the walls about it", singlePlayer.explosionRadius), stay(&m, "Walls of the fallen", "", singlePlayer.wallsStayUpDelay), len(&m, "Walls", "How much of a wall stands behind its rider", singlePlayer.wallsLength);
  uMenuItemSelection<int> turn(&m, "A turn is", "of the whole way round", turns), where(&m, "The arena", "", arena);
  uMenuItemSelection<REAL> size(&m, "Its size", "", singlePlayer.sizeFactor), speed(&m, "Speed", "", singlePlayer.speedFactor); Told how(&m, "The rivals' skill", "", skill, say_skill), many(&m, "Rivals", "Riders of the machine's own", rivals, say_rivals);
  choices(hole, HOLE); choices(stay, STAY); choices(len, LONG); choices(turn, TURN); choices(where, WHERE); choices(size, SIZE); choices(speed, SPEED); choices(how, HOW); choices(many, MANY); m.SetSelected(m.NumItems() - 1); m.Enter(); ground();
}

static void ride() { seats(); ground(); sg_SinglePlayerGame(); }
static void help() {
  gLogo::SetBig(false);
  uMenu::Message("How to ride", "Left stick or cross: a turn, left or right\nA, B or a trigger: the brake (it empties, and fills again)\nLB, RB or the right stick: look about\nX: another view\nBACK, held: the scores\nSTART: the pages\n\nRide close along a wall, and you go faster.\nWho hits a wall is out; the last one riding wins the round.", 600);
}

void MainMenu(bool ingame) {
  if (ingame) { sr_con.SetHeight(2); se_UserShowScores(false); } else { pads_seen(); seats(); }
  gLogo::SetDisplayed(true);
  Title m(tOutput(ingame ? "The ride stands still" : " "), !ingame); if (!ingame) m.SetTop(.25); if (ingame) sg_IngameMenu = &m;
  uMenuItemExit out(&m, ingame ? "Ride on" : "Leave the game", "");
  if (ingame) { m.RemoveItem(&out); }
  uMenuItemFunction *back = ingame ? new uMenuItemFunction(&m, "To the title", "The match ends here", &ret_to_MainMenu) : NULL, *anew = ingame ? new uMenuItemFunction(&m, "A new match", "After this round, from nothing", &StartNewMatch) : NULL;
  uMenuItemFunction h(&m, "How to ride", "", &help), rule(&m, "The match", "Rivals, speed, the arena and its walls", &rules_page), who(&m, "Riders", "Colours, views, and how the screen is shared", &riders_page);
  uMenuItemInt n(&m, "How many ride", "A pad each", riders, 1, 4); uMenuItemFunction *go = ingame ? NULL : new uMenuItemFunction(&m, "Ride", "", &ride);
  if (ingame) m.AddItem(&out);
  m.SetSelected(m.NumItems() - 1); m.Enter(); delete go; delete back; delete anew;
  if (ingame) { sg_IngameMenu = NULL; seats(); gLogo::SetDisplayed(false); sr_con.SetHeight(3); }
}
