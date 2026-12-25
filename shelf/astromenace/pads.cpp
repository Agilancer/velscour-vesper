// pads.cpp: AstroMenace on a pad, in place of its src/platform/joystick.cpp. It was made for a mouse: every button and every line of a list asks "is the mouse over me?" (vw_MouseOverRect). So each that asks is noted, and the stick goes from one to the next: the "mouse" is where the stick has
// put it. A is its click, B whatever button of the page leads back, LB and RB its wheel (the next ship, weapon, page). In space the stick flies, A or RT fires the guns, B or LT the missiles, LB, RB and Y change how, START opens the menu.
#include "../core/core.h"
#include "../config/config.h"
#include "../platform/platform.h"
#include "../ui/cursor.h"
#include "../assets/texture.h"
#include "../enum.h"
#include "../game.h"
#include "SDL2/SDL.h"
#include <cmath>
#include <cstdlib>
#include <unordered_map>
namespace viewizard {
namespace astromenace { extern float GameContentTransp; extern eMenuStatus MenuStatus; extern int NeedCheck, CurrentProfile; }
namespace {
struct sSpot { sRECT r; int back; };
std::vector<sSpot> now, was; sSpot at{}; int fx{-1}, fy{-1}, liked{-1}, back{0}, rows[2]{0, 0}; bool in_dialog{false}, carrying{false}, pressed{false}; int page{-1}, last_x{-9}, last_y{-9};
SDL_GameController *c[4]; float stick[2]; bool held[6]; int had{0}; Uint32 again{0};
bool dialog() { return astromenace::isDialogBoxDrawing(); }
bool playing() { return astromenace::MenuStatus == astromenace::eMenuStatus::GAME && astromenace::GameContentTransp < .5f && !dialog() && !astromenace::GetShowGameCursor(); }
int mid(int a, int b) { return (a + b) / 2; }
void go(const sSpot &s) { at = s; fx = mid(s.r.left, s.r.right); fy = mid(s.r.top, s.r.bottom); }
const sSpot *near(int dx, int dy) {                      // the one that lies that way: how far, and how much beside it
    const sSpot *best{nullptr}; float least{1e9f}; int L{at.r.left}, R{at.r.right}, T{at.r.top}, B{at.r.bottom}; if (R <= L) { L = R = fx; T = B = fy; }
    for (const auto &s : was) { int x{mid(s.r.left, s.r.right) - fx}, y{mid(s.r.top, s.r.bottom) - fy}; if ((dx || dy) && x * dx + y * dy < 4) continue; if (!dx && !dy && !x && !y) return &s;
        int gx{s.r.left > R ? s.r.left - R : L > s.r.right ? L - s.r.right : 0}, gy{s.r.top > B ? s.r.top - B : T > s.r.bottom ? T - s.r.bottom : 0}; if ((dx && !gx) || (dy && !gy)) continue;      // (beside each other, not that way)
        float d{dx ? gx + 3.f * gy + .1f * std::abs(y) : dy ? gy + 1.2f * gx + .1f * std::abs(x) : float(x) * x + float(y) * y}; if (d < least) { least = d; best = &s; } }
    return best; }
void find() {                                            // pads come and go
    for (auto &p : c) if (p && !SDL_GameControllerGetAttached(p)) { SDL_GameControllerClose(p); p = nullptr; }
    for (int j = 0; j < SDL_NumJoysticks(); j++) { SDL_JoystickID id{SDL_JoystickGetDeviceInstanceID(j)}; SDL_GameController **room{nullptr}; bool there{false}; for (auto &p : c) { if (p && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(p)) == id) there = true; if (!p && !room) room = &p; } if (!there && room && SDL_IsGameController(j)) *room = SDL_GameControllerOpen(j); } }
void step(int dx, int dy) { if (dy > 0 && rows[1] && std::abs(fy - rows[1]) < 9) { vw_ChangeWheelStatus(1); return; } if (dy < 0 && rows[0] && std::abs(fy - rows[0]) < 9) { vw_ChangeWheelStatus(-1); return; } if (const sSpot *s = near(dx, dy)) go(*s); }
} // unnamed namespace
void vw_GetMousePos(int &X, int &Y) { X = fx; Y = fy; }
bool vw_SpotOverRect(const sRECT &r) { if ((!dialog() || in_dialog) && now.size() < 200) { now.push_back({r, back > 0 ? back : 0}); if (back < 0) liked = static_cast<int>(now.size()) - 1; } back = 0; return fx >= r.left && fx <= r.right && fy >= r.top && fy <= r.bottom; }
bool vw_MouseOverRect(const sRECT &r) { if (carrying) { back = 0; return false; } return vw_SpotOverRect(r); }      // (what is carried goes only into a slot)
void pads_like() { liked = static_cast<int>(now.size()) - 1; }      // the one just noted is the page's first
void pads_back(const std::u32string &t) { static const char *const words[]{"MAIN MENU", "GAME MENU", "BACK", "RESUME", "NO", "No", "Cancel", "CANCEL", "MISSION LIST", "Close", "CLOSE"}; back = 0; for (int i = 0; i < 11; i++) if (t == vw_GetTextUTF32(words[i])) back = i == 8 ? 1 : 2; if (t == vw_GetTextUTF32("START")) back = -1; }      // (a word that leads back; of two, the stronger)
void pads_dialog(bool on) { in_dialog = on; }
void pads_rows(int first, int last) { rows[0] = first; rows[1] = last; }
bool pads_press() { bool p{pressed}; pressed = false; return p; }      // A, once: takes up what is carried, and puts it down
void pads_carry(bool on) { carrying = on; }
namespace astromenace {
float pads_stick(int axis) { return stick[axis]; }
void pads_frame() {                                      // round what the stick is on, for what does not light up by itself
    if (!GetShowGameCursor() || at.r.right <= at.r.left || was.empty()) return; static const unsigned hash{constexpr_hash_djb2a("menu/whitepoint.tga")}; GLtexture t{GetPreloadedTextureAsset(hash)}; sRECT s(0, 0, 2, 2); const sRECT &r = at.r; float a{.55f + .25f * std::sin(SDL_GetTicks() / 260.f)};
    sRECT line[4]; line[0](r.left - 3, r.top - 3, r.right + 3, r.top - 1); line[1](r.left - 3, r.bottom + 1, r.right + 3, r.bottom + 3); line[2](r.left - 3, r.top - 1, r.left - 1, r.bottom + 1); line[3](r.right + 1, r.top - 1, r.right + 3, r.bottom + 1);
    for (auto &l : line) vw_Draw2D(l, s, t, true, a, 0.0f, sRGBCOLOR{eRGBCOLOR::orange}); }
bool pads_tip(int n) { bool &w = ChangeGameConfig().NeedShowHint[n]; const bool y{w}; w = false; return y; }
bool JoystickInit(float) { SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); find(); return true; }
void JoystickClose() { for (auto &p : c) { if (p) SDL_GameControllerClose(p); p = nullptr; } }
bool isJoystickAvailable() { return true; }
int GetJoystickButtonsQuantity() { return 6; }
void SetJoystickButton(int b, bool on) { if (b >= 0 && b < 6) held[b] = on; }
bool GetJoystickButton(int b) { return b >= 0 && b < 6 && held[b]; }
std::string JoystickButtonName(int b) { static const char *const n[]{"A", "B", "X", "Y", "LB", "RB"}; return b >= 0 && b < 6 ? n[b] : "?"; }
void JoystickEmulateMouseMovement(float) {               // once a picture, before it is drawn
    was.swap(now); now.clear(); int like{liked}; liked = -1; const bool on_it{like >= 0 && like < static_cast<int>(was.size()) && fx == mid(was[like].r.left, was[like].r.right) && fy == mid(was[like].r.top, was[like].r.bottom)}; pressed = false; float x{0}, y{0}; int b{0};
    find();
    for (auto &p : c) { if (!p) continue; static const SDL_GameControllerButton of[]{SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_BACK};
        for (int i = 0; i < 8; i++) if (SDL_GameControllerGetButton(p, of[i])) b |= 1 << i; if (SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 9000) b |= 256; if (SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 9000) b |= 512;
        float sx{SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f}, sy{SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTY) / 32767.f}; if (std::sqrt(sx * sx + sy * sy) > .2f) { x += sx; y += sy; }
        x += SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) - SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT); y += SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN) - SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_UP); }
    x = x > 1 ? 1 : x < -1 ? -1 : x; y = y > 1 ? 1 : y < -1 ? -1 : y; int fresh{b & ~had}; had = b; bool play{playing()}; static bool shut{false}; if (!play) shut = true; else if (!(b & 1023)) shut = false;      // (the A that chose "resume" is no shot)
    stick[0] = play ? x : 0; stick[1] = play ? y : 0; for (int i = 0; i < 6; i++) held[i] = play && !shut ? b >> i & 1 : fresh >> i & 1; if (play && !shut) { held[0] = held[0] || b & 256; held[1] = held[1] || b & 512; }
    if (play && CurrentProfile >= 0) { static const int key[]{SDLK_F8, SDLK_F9, SDLK_F10}; for (int i = 3; i < 6; i++) if (fresh >> i & 1) { bool own{false}; const auto &q = GameConfig().Profile[CurrentProfile]; for (unsigned w = 0; w < config::MAX_WEAPONS; w++) own = own || (q.WeaponAltControl[w] == 3 && q.WeaponAltControlData[w] == i); if (!own) vw_KeyStatusUpdate(key[i - 3], true); } }      // (unless a weapon has that button for itself)
    if (fresh & 64) vw_KeyStatusUpdate(SDLK_ESCAPE, MenuStatus == eMenuStatus::GAME); if (play) { vw_SetMouseLeftClick(false); vw_SetMouseRightClick(false); at = sSpot{}; page = -2; return; }
    if (NeedCheck > 0 || (was.empty() && !dialog())) return; int p{dialog() ? 1000 : static_cast<int>(MenuStatus)}; bool there{false}; for (const auto &s : was) if (mid(s.r.left, s.r.right) == fx && mid(s.r.top, s.r.bottom) == fy) { there = true; at = s; }
    static int seen{-3}; if (p != seen) { seen = p; return; }      // (what was noted before the page changed is not its own)
    static std::unordered_map<int, std::pair<int, int>> mind; auto word = [&] { const sSpot *w{&was[0]}; if (dialog()) for (const auto &q : was) if (q.back > w->back) w = &q; return w; };
    if (!was.empty() && p != page) { if (page >= 0) mind[page] = {fx, fy}; page = p; const sSpot *s{word()}; if (like >= 0 && like < static_cast<int>(was.size())) s = &was[like]; else if (!dialog() && mind.count(p)) for (const auto &q : was) if (mid(q.r.left, q.r.right) == mind[p].first && mid(q.r.top, q.r.bottom) == mind[p].second) s = &q; go(*s); }      // (where one was when one left it)
    else if (!was.empty() && !there) { if (const sSpot *s = near(0, 0)) go(*s); }
    int dx{x > .5f ? 1 : x < -.5f ? -1 : 0}, dy{y > .5f ? 1 : y < -.5f ? -1 : 0}; if (std::fabs(x) > std::fabs(y)) dy = 0; else dx = 0; static int old{0}; int way{dx * 3 + dy}; Uint32 t{SDL_GetTicks()}; if (way != old) { old = way; again = t + 380; if (way) step(dx, dy); } else if (way && t >= again) { again = t + 130; step(dx, dy); }
    if (fresh & 16) vw_ChangeWheelStatus(-1); if (fresh & 32) vw_ChangeWheelStatus(1);
    if (!(b & 1)) { vw_SetMouseLeftClick(false); vw_SetMouseLeftDoubleClick(false); } vw_SetMouseRightClick(false);
    if (fresh & 2) { const sSpot *s{nullptr}; for (const auto &w : was) if (w.back > (s ? s->back : 0)) s = &w; if (carrying) pressed = true; else if (s) { go(*s); vw_SetMouseLeftClick(true); } else if (dialog()) vw_SetMouseRightClick(true); else vw_KeyStatusUpdate(SDLK_ESCAPE, true); }
    if (fresh & (1 | 64) && !(fresh & 64 && MenuStatus == eMenuStatus::GAME)) { pressed = true; vw_SetMouseLeftClick(true); vw_SetMouseLeftDoubleClick(MenuStatus == eMenuStatus::MISSION || on_it || (fx == last_x && fy == last_y)); last_x = fx; last_y = fy; }
    else if (way) last_x = -9; }
} // astromenace namespace
} // viewizard namespace
