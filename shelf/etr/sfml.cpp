// sfml.cpp: the small stand-in for SFML that sfml.h speaks of. The pads are here too: they come to the game as the keys it knows, and as its own kind of stick for the steering
#include "sfml.h"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <GL/gl.h>
#include <algorithm>
#include <cmath>
#include <deque>
#include <fstream>
#include <iterator>
#include <ft2build.h>
#include FT_FREETYPE_H
int pads_place();                                        // pads.inc: 0 a page, 1 a race, 2 the same halted, 3 the page a race is chosen on
namespace sf {
const Color Color::White(255, 255, 255), Color::Black(0, 0, 0), Color::Red(255, 0, 0), Color::Blue(0, 0, 255), Color::Yellow(255, 255, 0), Color::Transparent(0, 0, 0, 0); const Time Time::Zero; const RenderStates RenderStates::Default;
static double now() { return static_cast<double>(SDL_GetPerformanceCounter()) / static_cast<double>(SDL_GetPerformanceFrequency()); }
Clock::Clock() : at(now()) {} Time Clock::getElapsedTime() const { return {now() - at}; } Time Clock::restart() { double n = now(), d = n - at; at = n; return {d}; }
bool FileInputStream::open(const std::string &path) { std::ifstream f(path, std::ios::binary); if (!f) return false; all.assign(std::istreambuf_iterator<char>(f), {}); at = 0; return true; }
long FileInputStream::read(void *to, long n) { n = std::min<long>(n, static_cast<long>(all.size() - at)); std::copy_n(all.data() + at, n, static_cast<char *>(to)); at += n; return n; }
// ---- pictures
bool Image::loadFromFile(const std::string &path) { SDL_Surface *a = IMG_Load(path.c_str()), *b = a ? SDL_ConvertSurfaceFormat(a, SDL_PIXELFORMAT_RGBA32, 0) : nullptr; SDL_FreeSurface(a); if (!b) return false; w = b->w; h = b->h; p.resize(w * h * 4); for (unsigned y = 0; y < h; y++) std::copy_n(static_cast<Uint8 *>(b->pixels) + y * b->pitch, w * 4, &p[y * w * 4]); SDL_FreeSurface(b); return true; }
void Image::flipVertically() { for (unsigned y = 0; y < h / 2; y++) std::swap_ranges(&p[y * w * 4], &p[y * w * 4] + w * 4, &p[(h - 1 - y) * w * 4]); }
bool Texture::loadFromFile(const std::string &path) {
  Image i; if (!i.loadFromFile(path)) { SDL_Log("no picture: %s", path.c_str()); return false; } w = i.w; h = i.h; if (!id) glGenTextures(1, &id); glBindTexture(GL_TEXTURE_2D, id); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); int e = repeated ? GL_REPEAT : GL_CLAMP_TO_EDGE, m = smooth ? GL_LINEAR : GL_NEAREST;
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, e); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, e); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, m); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, repeated ? GL_LINEAR_MIPMAP_LINEAR : m); if (repeated) glTexParameteri(GL_TEXTURE_2D, 0x8191, GL_TRUE);      // (0x8191: the driver makes the smaller ones. The ground, far off, is quicker and calmer with them)
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, i.p.data()); return true; }
Texture::~Texture() { if (id && SDL_GL_GetCurrentContext()) glDeleteTextures(1, &id); }
void Texture::bind(const Texture *t) { glBindTexture(GL_TEXTURE_2D, t ? t->id : 0); }
static void quad(float x, float y, float w, float h, float u0 = 0, float v0 = 0, float u1 = 0, float v1 = 0) { glTexCoord2f(u0, v0); glVertex2f(x, y); glTexCoord2f(u1, v0); glVertex2f(x + w, y); glTexCoord2f(u1, v1); glVertex2f(x + w, y + h); glTexCoord2f(u0, v1); glVertex2f(x, y + h); }
static void ink(const Color &c) { glColor4ub(c.r, c.g, c.b, c.a); }
void Sprite::draw() const { if (!t || !t->id) return; float W = static_cast<float>(t->w), H = static_cast<float>(t->h); glEnable(GL_TEXTURE_2D); Texture::bind(t); ink(c); glBegin(GL_QUADS); quad(at.x, at.y, r.width * k.x, r.height * k.y, r.left / W, r.top / H, (r.left + r.width) / W, (r.top + r.height) / H); glEnd(); }
void RectangleShape::draw() const { glDisable(GL_TEXTURE_2D); glBegin(GL_QUADS); ink(fill); quad(at.x, at.y, size.x, size.y); if (thick > 0) { float t = thick, w = size.x + 2 * t; ink(edge); quad(at.x - t, at.y - t, w, t); quad(at.x - t, at.y + size.y, w, t); quad(at.x - t, at.y, t, size.y); quad(at.x + size.x, at.y, t, size.y); } glEnd(); }
void VertexArray::draw() const { glDisable(GL_TEXTURE_2D); glBegin(GL_TRIANGLE_STRIP); for (const Vertex &q : v) { ink(q.color); glVertex2f(q.position.x, q.position.y); } glEnd(); }
// ---- letters: one page of them for each size of a font, filled as they are met
static FT_Library letters; enum { PW = 1024, PH = 512 };
bool Font::loadFromFile(const std::string &path) { if (!letters && FT_Init_FreeType(&letters)) return false; return !FT_New_Face(letters, path.c_str(), 0, &face); }
Font::~Font() { if (face) FT_Done_Face(face); }
const Glyph &Font::glyph(char32_t c, unsigned size) const {
  Page &p = pages[size]; auto f = p.all.find(c); if (f != p.all.end()) return f->second; if (!p.id) { glGenTextures(1, &p.id); glBindTexture(GL_TEXTURE_2D, p.id); std::vector<Uint8> none(PW * PH); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); for (int n : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, n, GL_CLAMP_TO_EDGE); for (int n : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, n, GL_LINEAR); glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, PW, PH, 0, GL_ALPHA, GL_UNSIGNED_BYTE, none.data()); }
  Glyph g{}; if (face) { FT_Set_Pixel_Sizes(face, 0, size); if (!FT_Load_Char(face, c, FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT)) { FT_GlyphSlot s = face->glyph; int w = static_cast<int>(s->bitmap.width), h = static_cast<int>(s->bitmap.rows); g = {static_cast<float>(s->bitmap_left), static_cast<float>(-s->bitmap_top), static_cast<float>(w), static_cast<float>(h), static_cast<float>(s->advance.x) / 64, 0, 0};
      if (p.x + w + 2 > PW) { p.x = 0; p.y += p.row; p.row = 0; } if (p.y + h + 2 > PH) { p.all.clear(); p.x = p.y = p.row = 0; } g.x = p.x + 1; g.y = p.y + 1; p.x += w + 2; p.row = std::max(p.row, h + 2); glBindTexture(GL_TEXTURE_2D, p.id); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); if (w && h) glTexSubImage2D(GL_TEXTURE_2D, 0, g.x, g.y, w, h, GL_ALPHA, GL_UNSIGNED_BYTE, s->bitmap.buffer); } }
  return p.all[c] = g; }
float Font::kern(char32_t a, char32_t b, unsigned size) const { if (!a || !face || !FT_HAS_KERNING(face)) return 0; FT_Set_Pixel_Sizes(face, 0, size); FT_Vector v{}; FT_Get_Kerning(face, FT_Get_Char_Index(face, a), FT_Get_Char_Index(face, b), FT_KERNING_DEFAULT, &v); return static_cast<float>(v.x) / 64; }
float Font::line(unsigned size) const { if (!face) return 0; FT_Set_Pixel_Sizes(face, 0, size); return static_cast<float>(face->size->metrics.height) / 64; }
void Text::walk(const std::function<void(std::size_t, const Glyph *, float, float)> &each) const { float x = 0, y = static_cast<float>(size); char32_t last = 0; std::size_t i = 0; if (f) for (char32_t c : s.s) { if (c == '\n') { each(i++, nullptr, x, y); x = 0; y += f->line(size); last = 0; continue; } x += f->kern(last, c, size); const Glyph &g = f->glyph(c, size); each(i++, &g, x, y); x += g.step; last = c; } each(i, nullptr, x, y); }
FloatRect Text::getLocalBounds() const { float a = 1e9, b = 1e9, c = 0, d = 0; walk([&](std::size_t, const Glyph *g, float x, float y) { if (!g) return; if (g->w <= 0) { a = std::min(a, x); c = std::max(c, x + g->step); return; } a = std::min(a, x + g->left); c = std::max(c, x + g->left + g->w); b = std::min(b, y + g->top); d = std::max(d, y + g->top + g->h); }); if (a > c) a = c; if (b > d) b = d; return {a, b, c - a, d - b}; }
Vector2f Text::findCharacterPos(std::size_t i) const { Vector2f o = at; walk([&](std::size_t n, const Glyph *, float x, float y) { if (n <= i) o = {at.x + x, at.y + y - static_cast<float>(size)}; }); return o; }
void Text::draw() const {
  if (!f || s.isEmpty()) return; for (char32_t c : s.s) if (c != '\n') f->glyph(c, size);      // (any that are new, before the drawing begins)
  glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, f->pages[size].id); ink(c); float X = std::round(at.x), Y = std::round(at.y); glBegin(GL_QUADS); walk([&](std::size_t, const Glyph *g, float x, float y) { if (g && g->w > 0) quad(X + std::round(x) + g->left, Y + y + g->top, g->w, g->h, static_cast<float>(g->x) / PW, static_cast<float>(g->y) / PH, (static_cast<float>(g->x) + g->w) / PW, (static_cast<float>(g->y) + g->h) / PH); }); glEnd(); }
// ---- the window
static SDL_Window *win; static SDL_GLContext gl; static bool pushed; static std::deque<Event> waiting;
void Window::create(VideoMode m, const std::string &title, Uint32, const ContextSettings &) {
  if (win) return; SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24); SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8); SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  win = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, m.width, m.height, SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP); gl = win ? SDL_GL_CreateContext(win) : nullptr; if (!gl) { SDL_Log("no window: %s", SDL_GetError()); exit(1); } SDL_GL_SetSwapInterval(1); SDL_ShowCursor(SDL_DISABLE);
  if (Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 1024)) SDL_Log("no sound: %s", Mix_GetError()); Mix_AllocateChannels(24); }
static bool still;                      // the sound is closed: the game frees its sounds after its window
void Window::close() { Mix_HaltMusic(); Mix_CloseAudio(); still = true; SDL_GL_DeleteContext(gl); SDL_DestroyWindow(win); win = nullptr; gl = nullptr; }
Vector2u Window::getSize() const { int w = 0, h = 0; SDL_GL_GetDrawableSize(win, &w, &h); return {static_cast<unsigned>(w), static_cast<unsigned>(h)}; }
void Window::display() { SDL_GL_SwapWindow(win); }
void RenderWindow::clear(const Color &c) { glClearColor(c.r / 255.f, c.g / 255.f, c.b / 255.f, 1); glClear(GL_COLOR_BUFFER_BIT); }
void RenderWindow::pushGLStates() {      // (everything the game has set is put by, and flat drawing begins)
  if (pushed) return; pushed = true; glPushAttrib(GL_ALL_ATTRIB_BITS); glPushClientAttrib(GL_CLIENT_ALL_ATTRIB_BITS); Vector2u s = getSize(); glMatrixMode(GL_TEXTURE); glPushMatrix(); glLoadIdentity(); glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrtho(0, s.x, s.y, 0, -1, 1); glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity(); glViewport(0, 0, s.x, s.y);
  for (int n : {GL_CULL_FACE, GL_LIGHTING, GL_DEPTH_TEST, GL_ALPHA_TEST, GL_STENCIL_TEST, GL_FOG, GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_COLOR_MATERIAL}) glDisable(n); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glShadeModel(GL_SMOOTH); glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE); }
void RenderWindow::popGLStates() { if (!pushed) return; pushed = false; glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopMatrix(); glMatrixMode(GL_TEXTURE); glPopMatrix(); glPopClientAttrib(); glPopAttrib(); }
void RenderWindow::draw(const Drawable &d, const RenderStates &) { bool mine = !pushed; if (mine) pushGLStates(); d.draw(); if (mine) popGLStates(); }
// ---- what is pressed. Every pad counts alike; on a page a direction that is held goes on
static void key(Keyboard::Key k, bool down) { Event e{}; e.type = down ? Event::KeyPressed : Event::KeyReleased; e.key.code = k; waiting.push_back(e); }
static void pads() {
  typedef Keyboard K; static const K::Key all[] = {K::Up, K::Down, K::Left, K::Right, K::Return, K::Escape, K::Space, K::T, K::P, K::R, K::Num1, K::F1}; enum { UP, DOWN, LEFT, RIGHT, ENTER, BACK, JUMP, TRICK, HALT, RESET, VIEW, GO, N }; static bool was[N], quiet[N]; static Uint32 since[4]; static int place = 0, view = 2; static float steer = 0;
  bool is[N] = {}; float x = 0; int at = pads_place(); auto axis = [](SDL_GameController *c, SDL_GameControllerAxis a) { return static_cast<float>(SDL_GameControllerGetAxis(c, a)) / 32767; };
  for (int i = 0; i < SDL_NumJoysticks(); i++) { SDL_GameController *c = SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i)); if (!c) { if (SDL_IsGameController(i)) SDL_GameControllerOpen(i); continue; }
    auto b = [&](SDL_GameControllerButton n) { return SDL_GameControllerGetButton(c, n) != 0; }; float sx = axis(c, SDL_CONTROLLER_AXIS_LEFTX), sy = axis(c, SDL_CONTROLLER_AXIS_LEFTY); bool A = b(SDL_CONTROLLER_BUTTON_A), B = b(SDL_CONTROLLER_BUTTON_B), X = b(SDL_CONTROLLER_BUTTON_X), S = b(SDL_CONTROLLER_BUTTON_START), race = at == 1;
    is[UP] |= b(SDL_CONTROLLER_BUTTON_DPAD_UP) || sy < -.6f || (race && (axis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > .3f || b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER))); is[DOWN] |= b(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || sy > .6f || (race && (axis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > .3f || b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || B));
    is[LEFT] |= b(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || (!race && sx < -.6f); is[RIGHT] |= b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || (!race && sx > .6f); if (std::fabs(sx) > std::fabs(x)) x = sx;
    if (race) { is[JUMP] |= A; is[TRICK] |= X; is[HALT] |= S; is[RESET] |= b(SDL_CONTROLLER_BUTTON_BACK); is[VIEW] |= b(SDL_CONTROLLER_BUTTON_Y); } else { is[ENTER] |= A || (S && at != 3); is[GO] |= S && at == 3; is[BACK] |= B; is[RESET] |= X && at == 2; } }
  if (at != place) { place = at; for (int i = 0; i < N; i++) { if (was[i]) key(all[i], false); was[i] = false; quiet[i] = is[i] && (at != 1 || i > RIGHT); } }      // (a button that is still down from the page before does nothing here)
  Uint32 t = SDL_GetTicks();
  for (int i = 0; i < N; i++) { if (!is[i]) quiet[i] = false; bool on = is[i] && !quiet[i]; if (on != was[i]) { was[i] = on; if (i < 4) since[i] = t + 380; if (i == VIEW) { if (on) { key(static_cast<K::Key>(K::Num1 + view), true); view = (view + 1) % 3; } } else key(all[i], on); } else if (on && i < 4 && at != 1 && static_cast<Sint32>(t - since[i]) > 0) { since[i] = t + 90; key(all[i], true); } }
  if (at != 1) x = 0; else if (std::fabs(x) < .2f) x = 0; if (x != steer) { steer = x; Event e{}; e.type = Event::JoystickMoved; e.joystickMove = {Joystick::X, x * 100}; waiting.push_back(e); } }
bool Window::pollEvent(Event &out) {
  static bool fresh = true; if (waiting.empty() && fresh) { fresh = false; SDL_Event e; while (SDL_PollEvent(&e)) { typedef Keyboard K; if (e.type == SDL_QUIT) { Event q{}; q.type = Event::Closed; waiting.push_back(q); } else if (e.type == SDL_TEXTINPUT) { Event q{}; q.type = Event::TextEntered; for (char32_t u : String(e.text.text).s) { q.text.unicode = u; waiting.push_back(q); } }
      else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { SDL_Keycode k = e.key.keysym.sym; K::Key c = k >= 'a' && k <= 'z' ? static_cast<K::Key>(k - 'a') : k >= '0' && k <= '9' ? static_cast<K::Key>(K::Num0 + (k - '0')) : k == SDLK_UP ? K::Up : k == SDLK_DOWN ? K::Down : k == SDLK_LEFT ? K::Left : k == SDLK_RIGHT ? K::Right : k == SDLK_RETURN ? K::Return : k == SDLK_ESCAPE ? K::Escape : k == SDLK_SPACE ? K::Space : k == SDLK_BACKSPACE ? K::BackSpace : k == SDLK_DELETE ? K::Delete : k == SDLK_TAB ? K::Tab : K::Unknown; if (c != K::Unknown) key(c, e.type == SDL_KEYDOWN); } } pads(); }
  if (waiting.empty()) { fresh = true; return false; } out = waiting.front(); waiting.pop_front(); return true; }
// ---- sound
static int loud(float v) { return static_cast<int>(std::max(0.f, std::min(100.f, v)) * MIX_MAX_VOLUME / 100); }
SoundBuffer::~SoundBuffer() {} bool SoundBuffer::loadFromFile(const std::string &path) { c = Mix_LoadWAV(path.c_str()); return c != nullptr; }
void Sound::setVolume(float v) { volume = v; if (own >= 0) Mix_Volume(own, loud(v)); }
void Sound::play() { static int next; if (!b || !b->c) return; if (own < 0) own = next++ % 24; Mix_Volume(own, loud(volume)); Mix_PlayChannel(own, b->c, loop ? -1 : 0); }
void Sound::stop() { if (own >= 0 && !still) Mix_HaltChannel(own); } Sound::Status Sound::getStatus() const { return own >= 0 && !still && Mix_Playing(own) ? Playing : Stopped; }
static Music *on; bool Music::openFromFile(const std::string &p) { path = p; return std::ifstream(p).good(); }
void Music::setVolume(float v) { volume = v; if (on == this) Mix_VolumeMusic(loud(v)); }
void Music::play() { if (on && on != this) on->stop(); if (!m) m = Mix_LoadMUS(path.c_str()); on = this; Mix_VolumeMusic(loud(volume)); if (!m || Mix_PlayMusic(m, loop ? -1 : 0)) SDL_Log("no music: %s", Mix_GetError()); }
void Music::stop() { if (still) return; if (on == this) { Mix_HaltMusic(); on = nullptr; } if (m) Mix_FreeMusic(m); m = nullptr; } Music::~Music() {}
}
