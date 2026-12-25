/* Chromium B.S.U. on the Velscour Vesper: its window, its pads, its clock, its letters, its pictures and its sounds, in place of MainSDL, MainGLUT, TextFTGL, TextGLC, Image and AudioOpenAL. Free to use, change and pass on, like the changes in console.patch.
   In the menu: stick or cross chooses and changes, A takes, START or B goes back to a game that waits. In flight: stick or cross flies, A, X, RT or RB fires, B twice blows the ship up, START halts, and BACK then opens the menu.
   The game was made for fifty steps a second and goes by one for each picture; on a screen of sixty it has always taken sixty and let everything go by 50/60 of its way (speedAdj). So here: sixty steps a second, by the clock */
#include "extern.h"
#include "define.h"
#include "Config.h"
#include "Global.h"
#include "HiScore.h"
#include "HeroAircraft.h"
#include "MainGL.h"
#include "MenuGL.h"
#include "Audio.h"
#include "Text.h"
#include "Image.h"
#include "MainToolkit.h"
#include <SDL/SDL.h>
#include <SDL/SDL_image.h>
#include <SDL/SDL_mixer.h>
#include <SDL/SDL_ttf.h>
#include <SDL/pads.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
int vv_due = 1; float vv_half = 11.25;

const char *dataLoc(const char *name, bool) { static char s[256]; snprintf(s, sizeof s, "data/%s", name); return s; }
const char *alterPathForPlatform(char *name) { return name; }
void printExtensions(FILE *, const char *) {}
unsigned vv_chance() { unsigned n = 1; const char *d = getenv("OWN_DRIVE"); FILE *f = d && *d == '2' ? NULL : fopen("/dev/urandom", "rb"); if(f) { if(!fread(&n, sizeof n, 1, f)) n = 1; fclose(f); } return n; }      /* (the console has no clock to begin from; under test every flight is the same) */
void Config::setScreenSize(int w, int h) { m_screenW = w; m_screenH = h; m_screenA = (float)w / h; vv_half = tanf(m_screenFOV * M_PI / 360) * (-m_zTrans - HERO_Z) * m_screenA; }

// Pictures
GLuint Image::load(const char *name, ImageMipMap small, ImageBlend mix, GLint wrap, GLint less, GLint more) {
    SDL_Surface *s = IMG_Load(name); if(!s) { fprintf(stderr, "no %s: %s\n", name, SDL_GetError()); return 0; }
    unsigned char *all = new unsigned char[s->w * s->h * 4], *o = all;
    for(int y = 0; y < s->h; y++) for(int x = 0; x < s->w; x++, o += 4) {
        const unsigned char *p = (unsigned char *)s->pixels + y * s->pitch + x * s->format->BytesPerPixel; int b = s->format->BytesPerPixel;
        Uint32 v = b == 1 ? *p : b == 2 ? *(Uint16 *)p : b == 3 ? p[0] | p[1] << 8 | p[2] << 16 : *(Uint32 *)p;
        SDL_GetRGBA(v, s->format, o, o + 1, o + 2, o + 3); if((s->flags & SDL_SRCCOLORKEY) && v == s->format->colorkey) o[3] = 0;
        int sum = o[0] + o[1] + o[2];
        if(mix == IMG_SOLID) o[3] = 255; else if(mix == IMG_BLEND1) o[3] = sum > 255 ? 255 : sum; else if(mix == IMG_BLEND2) o[3] = sum > 510 ? 255 : sum / 2; else if(mix == IMG_BLEND3) o[3] = sum / 3; }
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); if(wrap == GL_CLAMP) wrap = GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, less); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, more);
    if(small != IMG_NOMIPMAPS) glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, s->w, s->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, all); delete[] all; SDL_FreeSurface(s); return t; }

// Letters: all of them on one picture, 64 dots high, told to the game as if they were 24
class Letters : public Text {
    enum { W = 1024, H = 512, BIG = 64 }; GLuint tex; float step[128], high, rise; struct { float u, v, w, h, x; } at[128];
public:
    Letters() {
        static unsigned char all[W * H]; memset(all, 0, sizeof all); memset(at, 0, sizeof at); memset(step, 0, sizeof step); if(!TTF_WasInit()) TTF_Init();
        TTF_Font *f = TTF_OpenFont("data/letters.ttf", BIG); if(!f) { fprintf(stderr, "no letters: %s\n", TTF_GetError()); exit(1); }
        SDL_Color white = {255, 255, 255, 0}; int x = 1, y = 1, line = TTF_FontHeight(f) + 2; high = TTF_FontLineSkip(f) * 24.f / BIG; rise = TTF_FontAscent(f) * 24.f / BIG;
        for(int c = 32; c < 127; c++) {
            char one[2] = {(char)c, 0}; int x0, x1, y0, y1, a; TTF_GlyphMetrics(f, c, &x0, &x1, &y0, &y1, &a); step[c] = a * 24.f / BIG; if(c == 32) continue;
            SDL_Surface *s = TTF_RenderText_Blended(f, one, white); if(!s) continue;
            if(x + s->w + 1 > W) { x = 1; y += line; } if(y + s->h > H) { SDL_FreeSurface(s); break; }
            for(int j = 0; j < s->h; j++) for(int i = 0; i < s->w; i++) all[(y + j) * W + x + i] = ((Uint32 *)((char *)s->pixels + j * s->pitch))[i] >> 24;
            at[c].u = x; at[c].v = y; at[c].w = s->w; at[c].h = s->h; at[c].x = x0 < 0 ? x0 : 0; x += s->w + 2; SDL_FreeSurface(s); }
        TTF_CloseFont(f); glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, W, H, 0, GL_ALPHA, GL_UNSIGNED_BYTE, all); }
    ~Letters() { glDeleteTextures(1, &tex); }
    float Advance(const char *s, const int n = -1) { float x = 0; for(int i = 0; s[i] && i != n; i++) x += step[s[i] & 127]; return x; }
    float LineHeight(const char * = " ", const int = -1) { return high; }
    void Render(const char *s, const int n = -1) {
        if(!n) return;
        const float k = 24.f / BIG; float x = 0; glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_TEXTURE_BIT); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glBindTexture(GL_TEXTURE_2D, tex); glBegin(GL_QUADS);
        for(int i = 0; s[i] && i != n; i++) {
            int c = s[i] & 127; float l = x + at[c].x * k, r = l + at[c].w * k, b = rise - at[c].h * k, u = at[c].u / W, v = at[c].v / H, p = u + at[c].w / W, q = v + at[c].h / H;
            if(at[c].w) { glTexCoord2f(u, v); glVertex2f(l, rise); glTexCoord2f(u, q); glVertex2f(l, b); glTexCoord2f(p, q); glVertex2f(r, b); glTexCoord2f(p, v); glVertex2f(r, rise); }
            x += step[c]; }
        glEnd(); glPopAttrib(); } };
Text *vv_letters() { return new Letters; }
void vv_middle(const char *line, float y, float size, float alpha) {
    Text *t = Global::getInstance()->text; glPushMatrix(); glTranslatef(-t->Advance(line) * size / 2, y, HERO_Z); glScalef(size, size * .85f, 1); glColor4f(1, 1, 1, alpha); t->Render(line); glPopMatrix(); }
void vv_menu() { if(Global::getInstance()->gameFrame) vv_middle("START flies on where you were", -6.6f, .02f, .6f); }

// Sounds: as AudioOpenAL played them (one voice for most, a few for the explosions, no two of a kind in one step, some a while later), from the left or the right; a song for each level, in turn
class Sound : public Audio {
    enum { POPS = 6, BANGS = 4, LOOP = NumSoundTypes, VOICES = LOOP + 1 + BANGS + POPS }; Mix_Chunk *c[NumSoundTypes]; Mix_Music *song; SoundInfo *late; int asked[NumSoundTypes], bang, pop, now; float loud, tune; bool on, playing;
    static float gain(int t) { return t == PowerUp || t == MusicGame || t == MusicMenu ? .7f : t == ExploPop ? .8f : 1; }
    void forget() { while(late) { SoundInfo *n = late->next; delete late; late = n; } }
public:
    Sound() : song(NULL), late(NULL), bang(0), pop(0), now(-1), loud(.9f), tune(.5f), on(false), playing(false) {
        memset(c, 0, sizeof c); memset(asked, 0, sizeof asked); musicMax = 3; on = Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 1024) == 0; if(!on) { fprintf(stderr, "no sound: %s\n", SDL_GetError()); return; }
        Mix_AllocateChannels(VOICES); for(int i = 0; i < NumSoundTypes; i++) if(i != HeroAmmo00 && i != MusicGame) c[i] = Mix_LoadWAV(dataLoc(fileNames[i])); setSoundVolume(Config::instance()->volSound()); setMusicVolume(Config::instance()->volMusic()); }
    ~Sound() { forget(); if(!on) return; Mix_HaltMusic(); Mix_HaltChannel(-1); if(song) Mix_FreeMusic(song); for(int i = 0; i < NumSoundTypes; i++) if(c[i]) Mix_FreeChunk(c[i]); Mix_CloseAudio(); }
    void update() {
        for(SoundInfo **s = &late; *s;) { SoundInfo *t = *s; t->age += 2; if(t->age < 0) { s = &t->next; continue; } *s = t->next; playSound(t->type, t->pos); delete t; }
        memset(asked, 0, sizeof asked); }
    void playSound(SoundType t, float *p, int age = 0) {
        if(!on || !c[t]) return;
        if(age < 0) { SoundInfo *s = new SoundInfo(t, p, age); s->next = late; late = s; return; }
        if(asked[t]++) return;
        int v = t == Explosion ? LOOP + 1 + (bang = (bang + 1) % BANGS) : t == ExploPop ? LOOP + 1 + BANGS + (pop = (pop + 1) % POPS) : (int)t; float x = p[0] / 14; x = x < -.8f ? -.8f : x > .8f ? .8f : x;
        Mix_HaltChannel(v); Mix_Volume(v, (int)(MIX_MAX_VOLUME * .33f * loud * gain(t))); Mix_SetPanning(v, (Uint8)(255 * (x > 0 ? 1 - x : 1)), (Uint8)(255 * (x < 0 ? 1 + x : 1))); Mix_PlayChannel(v, c[t], 0); }
    void setSoundVolume(float v) { loud = v; }
    void setMusicVolume(float v) { tune = v; if(on) { Mix_VolumeMusic((int)(MIX_MAX_VOLUME * .75f * tune)); Mix_Volume(LOOP, (int)(MIX_MAX_VOLUME * .7f * tune)); } }
    void stopMusic() { if(on) { Mix_HaltMusic(); Mix_HaltChannel(LOOP); } playing = false; }
    void pauseGameMusic(bool halt) { if(on) { if(halt) Mix_PauseMusic(); else Mix_ResumeMusic(); } }
    void setMusicMode(SoundType m) {
        if(!on) return;
        if(m == MusicMenu) { Mix_PauseMusic(); if(c[MusicMenu] && !Mix_Playing(LOOP)) Mix_PlayChannel(LOOP, c[MusicMenu], -1); setMusicVolume(tune); return; }
        Mix_HaltChannel(LOOP); setMusicVolume(Config::instance()->volMusic()); if(playing) Mix_ResumeMusic(); else if(song) { Mix_PlayMusic(song, -1); playing = true; } if(Global::getInstance()->game_pause) Mix_PauseMusic(); }
    void setMusicIndex(int i) {
        musicIndex = i % musicMax; if(!on) return; bool was = playing && !Mix_PausedMusic(); Mix_HaltMusic(); playing = false;
        if(now != musicIndex) { if(song) Mix_FreeMusic(song); char n[32]; snprintf(n, sizeof n, "songs/%d.ogg", (now = musicIndex) + 1); if(!(song = Mix_LoadMUS(dataLoc(n)))) fprintf(stderr, "no %s: %s\n", n, SDL_GetError()); }
        if(was && song) { Mix_PlayMusic(song, -1); playing = true; } } };
Audio *vv_sound() { return new Sound; }

// The window, the clock and the pads
class Console : public MainToolkit {
    Uint32 last, rest, next[4]; bool was[8]; float x, y; int since; Global::GameMode mode;
    enum { UP, DOWN, LEFT, RIGHT, A, B, START, BACK };
    static int far(int axis) { int v = 0; for(int p = 0; p < 4; p++) if(vv_pad_there(p)) { int a = vv_pad_axis(p, axis); if(abs(a) > abs(v)) v = a; } return v; }
    static bool held(int button) { for(int p = 0; p < 4; p++) if(vv_pad_there(p) && vv_pad_button(p, button)) return true; return false; }
    static int there() { int n = 0; vv_pads(); for(int p = 0; p < 4; p++) n += !!vv_pad_there(p); return n; }
    static float reach(int a, bool less, bool more) { if(less != more) return more ? 1 : -1; float v = (abs(a) - 5000) / 26000.f; v = v < 0 ? 0 : v > 1 ? 1 : v; v *= .45f + .55f * v; return a < 0 ? -v : v; }
    void clock() {      /* (a picture that came in step counts as one; the while that the console's menu had the game halted counts as none) */
        Uint32 now = SDL_GetTicks(), d = now - last; last = now; rest += d > 250 ? 1000 : d >= 15 && d <= 18 ? 1000 : d >= 32 && d <= 35 ? 2000 : d * 60; vv_due = rest / 1000; rest %= 1000; }
    bool hit(int k) {
        static const int b[] = {VV_UP, VV_DOWN, VV_LEFT, VV_RIGHT, VV_A, VV_B, VV_START, VV_BACK}; bool d = held(b[k]); int v = k < 2 ? far(VV_LY) : k < 4 ? far(VV_LX) : 0;
        if(k < 4 && abs(far(k < 2 ? VV_LX : VV_LY)) < abs(v)) d |= k & 1 ? v > 17000 : v < -17000;
        bool go = d && !was[k]; if(k < 4) { if(go) next[k] = last + 420; else if(d && (int)(last - next[k]) >= 0) { go = true; next[k] = last + 120; } } was[k] = d; return go; }
    void fly() {
        Global *g = Global::getInstance(); float tx = reach(far(VV_LX), held(VV_LEFT), held(VV_RIGHT)), ty = reach(far(VV_LY), held(VV_UP), held(VV_DOWN));
        for(int n = 0; n < vv_due; n++) { x += (tx - x) * .4f; y += (ty - y) * .4f; g->hero->moveEvent(x * 16 * g->speedAdj, y * 16 * g->speedAdj); }
        bool fire = held(VV_A) || held(VV_X) || held(VV_RB) || far(VV_RT) > 9000; if(fire != g->hero->firing()) g->hero->fireGun(fire); }
    void menu() { Global *g = Global::getInstance(); g->hero->fireGun(false); g->gameMode = Global::Menu; g->menu->startMenu(); g->audio->setMusicMode(Audio::MusicMenu); }
    void halt(bool on) { Global *g = Global::getInstance(); if(g->game_pause == on) return; g->game_pause = on; g->audio->pauseGameMusic(on); if(on) g->hero->fireGun(false); }
public:
    Console() : last(0), rest(0), x(0), y(0), since(0), mode(Global::Menu) { memset(was, 1, sizeof was); memset(next, 0, sizeof next); }
    bool checkErrors() { return false; }
    void grabMouse(bool, bool = true) {}
    bool setVideoMode() {
        const SDL_VideoInfo *i = SDL_GetVideoInfo(); int w = i->current_w, h = i->current_h; SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
        if(!SDL_SetVideoMode(w, h, 32, SDL_OPENGL | SDL_FULLSCREEN)) { fprintf(stderr, "no window: %s\n", SDL_GetError()); return false; }
        SDL_ShowCursor(0); Config::instance()->setScreenSize(w, h); return true; }
    bool run() {
        Global *g = Global::getInstance(); last = SDL_GetTicks();
        while(!g->game_quit) {
            g->mainGL->drawGL(); SDL_GL_SwapBuffers(); clock(); g->frame += vv_due; for(SDL_Event e; SDL_PollEvent(&e);) if(e.type == SDL_QUIT) g->game_quit = true;
            int pads = there(); bool k[8]; for(int i = 0; i < 8; i++) k[i] = hit(i);
            if(g->gameMode != mode) { mode = g->gameMode; since = 0; } since += vv_due;
            switch(g->gameMode) {
                case Global::Game:
                    if(!g->game_pause) { fly(); if(k[B]) g->hero->useItem(); if(k[START] || k[BACK] || !pads) halt(true); }
                    else if(k[BACK]) menu(); else if(k[START] || k[A]) halt(false);
                    break;
                case Global::LevelOver: fly(); if(since > 90 && (k[A] || k[START])) { g->gotoNextLevel(); g->gameMode = Global::Game; g->audio->setMusicMode(Audio::MusicGame); } break;
                case Global::HeroDead:
                    if(since < 90) break;
                    if(k[A] || k[START]) { g->gameMode = Global::Game; g->newGame(); g->audio->setMusicMode(Audio::MusicGame); } else if(k[B] || k[BACK]) { g->newGame(); menu(); }
                    break;
                default:
                    if(k[START] || (g->gameFrame && (k[B] || k[BACK]))) { g->gameMode = Global::Game; g->audio->setMusicMode(Audio::MusicGame); halt(false); Config::instance()->saveFile(); }
                    else { static const MainToolkit::Key K[] = {KeyUp, KeyDown, KeyLeft, KeyRight, KeyEnter}; for(int i = 0; i < 5; i++) if(k[i]) g->menu->keyHit(K[i]); if(g->gameMode == Global::Game) Config::instance()->saveFile(); } } }
        return false; } };

int main(int, char **) {
    if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0 && SDL_Init(SDL_INIT_VIDEO) < 0) { fprintf(stderr, "no SDL: %s\n", SDL_GetError()); return 1; }
    Config *config = Config::init(); Global *g = Global::init(); HiScore::init(); srand(vv_chance()); g->generateRandom(); g->randIndex = rand() % 256; g->speedAdj = 50 / 60.f; g->fps = 60;
    Console *c = new Console; g->toolkit = c; if(!c->setVideoMode()) return 1;
    g->createGame(); c->run(); HiScore::getInstance()->set(config->intSkill(), g->hero->getScore()); g->deleteGame(); HiScore::getInstance()->destroy(); config->destroy(); g->destroy(); SDL_Quit(); return 0; }
