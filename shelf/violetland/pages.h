/* pages.h: what stands over the game, and the pages around it */
struct Mark { string name; int xp, level, secs, kills; }; static vector<Mark> marks[4];      // survival alone, waves alone, survival together, waves together: ten of each
static string home;
static string safe(string s) { for (char &c : s) if (c < 33 || c > 90) c = c == ' ' ? '_' : '*'; return s.empty() ? "_" : s.substr(0, 10); }
static string shown(string s) { for (char &c : s) if (c == '_') c = ' '; return s; }
static struct { const char *k; int *v, hi; } KEPT[] = {{"music", &set.music, 10}, {"sound", &set.sound, 10}, {"help", &set.help, 1}, {"stick", &set.stick, 1}, {"reload", &set.reload, 1}, {"take", &set.take, 1}, {"lamp", &set.lamp, 1}, {"friends", &set.friends, 1}};
static void save() {
  string f = home + "/kept", n = f + ".new"; FILE *o = fopen(n.c_str(), "w"); if (!o) return;
  for (auto &k : KEPT) fprintf(o, "%s %d\n", k.k, *k.v);
  fprintf(o, "name %s\n", safe(set.name).c_str()); for (int i = 0; i < 4; i++) for (auto &m : marks[i]) fprintf(o, "mark%d %s %d %d %d %d\n", i, safe(m.name).c_str(), m.xp, m.level, m.secs, m.kills);
  if (fflush(o) == 0 && !ferror(o)) { fclose(o); rename(n.c_str(), f.c_str()); } else fclose(o);
}
static void sorted() { for (auto &m : marks) { std::stable_sort(m.begin(), m.end(), [](const Mark &a, const Mark &b) { return a.xp > b.xp; }); if (m.size() > 10) m.resize(10); } }
static void load() {
  FILE *f = fopen((home + "/kept").c_str(), "r"); char l[200], k[20], w[40]; int i, a, b, c, d; if (!f) return;
  while (fgets(l, sizeof l, f)) {
    if (sscanf(l, "mark%d %39s %d %d %d %d", &i, w, &a, &b, &c, &d) == 6) { if (i >= 0 && i < 4 && marks[i].size() < 10 && a >= 0 && b >= 0 && c >= 0 && d >= 0) marks[i].push_back({shown(safe(w)), a, b, c, d}); }
    else if (sscanf(l, "name %39s", w) == 1) set.name = shown(safe(w)); else if (sscanf(l, "%19s %d", k, &a) == 2) for (auto &q : KEPT) if (!strcmp(k, q.k) && a >= 0 && a <= q.hi) *q.v = a;
  }
  fclose(f); sorted();
}

enum Page { TITLE, OPTIONS, HELP, SCORES, NAME, PLAY }; static Page page = TITLE; static enum Over { NONE, HALT, SHEET } over; static int row, sheet_of, mark_new = -1, whose; static Uint32 since, ended;
static SDL_Texture *still; static bool stale;      // the game as it stood when a page came over it
static string clock(double ms) { int s = (int)(ms / 1000); return str("%d:%02d", s / 60, s % 60); }
static int table() { return (int)mode + (hero.size() > 1 ? 2 : 0); }
static Mark result() { Mark m = {set.name, 0, 0, (int)(played / 1000), 0}; for (auto &h : hero) m.xp += h.xp, m.level = max(m.level, h.level), m.kills += h.kills; return m; }

// ---- what a player has to know while playing ----
static void panel(double x, double y, double w, double h, float a = .62f) {      // in pieces: SDL's own drawing, which the tests use, leaves out what is too large
  int n = (int)ceil(w / 160), m = (int)ceil(h / 60); auto c = [&](int i) { float v = i / (float)n; return Ink{.09f + .07f * v, .05f + .03f * v, .13f + .09f * v, a}; }; for (int j = 0; j < m; j++) for (int i = 0; i < n; i++) box(x + w * i / n, y + h * j / m, w / n, h / m, c(i), c(i + 1));
}
static void bar(double x, double y, double w, double h, double v, Ink a, Ink b) { box(x, y, w, h, {1, 1, 1, .22f}, {1, 1, 1, .22f}); v = max(0., min(1., v)); if (v > 0) { Ink e = {(float)(a.r + (b.r - a.r) * v), (float)(a.g + (b.g - a.g) * v), (float)(a.b + (b.b - a.b) * v), 1}; box(x, y, w * v, h, a, e); } }
static void hud() {
  static const int ART_OF[BONUSES] = {I_PENBULLETS, I_PILL, I_PILL, I_PILL, I_FREEZE, I_SHIELD}; static const Ink INK[BONUSES] = {{}, {.2f, 1, .2f}, {.2f, .2f, 1}, {1, .2f, .2f}, {}, {}}; auto land_ = eye; eye = {0, 0, Z}; lights = 0; bool several = hero.size() > 1, up = hero.size() > 2; const float w = 184;
  for (int pass = 0; pass < 2; pass++) {
    for (size_t i = 0; i < hero.size(); i++) {
      const Hero &h = hero[i]; float x = i & 1 ? W - 12 - w : 12, y = i >> 1 ? H - 12 - 58 : 10; const Gun &g = GUN[h.gun]; double life = h.health / h.most(), beat = fabs(sin(now / (life < .25 ? 110. : 260.)));
      if (!pass) {
        panel(x, y, w, 58); if (several) box(x, y, 3, 58, HUE[h.hue], HUE[h.hue]);
        put(I_HEALTH, x + 14, y + 12, 0, life < .4 ? .13 + .04 * beat : .13, life < .4 ? Ink{1, (float)(1 - beat), (float)(1 - beat), 1} : Ink{1, 1, 1, .8f}); bar(x + 26, y + 8, w - 34, 8, h.state == ALIVE ? life : 0, {1, 0, 0}, {1, 1, 0});
        put(I_LEVELUP, x + 14, y + 27, 0, h.points ? .13 + .05 * beat : .11, h.points ? Ink{1, .9f, (float)(.3 + .7 * beat), 1} : Ink{1, 1, 1, .8f}); bar(x + 26, y + 25, w - 62, 4, (h.xp - h.last) / (double)max(1, h.next - h.last), {0, 0, 1}, {0, 1, 1});
        put(GUN_PIC + h.gun, x + 22, y + 46, 0, .24); if (h.reload > 0) bar(x + 42, y + 43, 34, 5, 1 - h.reload / (g.reload / h.G()), WHITE, WHITE);
        put(I_GRENADE, x + 106, y + 45, 0, .13); put(I_TELEPORT, x + 144, y + 45, 0, .13); int n = 0; for (int b = 0; b < BONUSES; b++) if (h.bonus[b] > 0) { float u = x + 10 + n * 36, v = y + (i >> 1 ? -12 : 70); put(ART_OF[b], u, v, 0, .15, INK[b]); bar(u + 11, v - 2, 20, 4, h.bonus[b] / 10000, WHITE, WHITE); n++; }
      } else {
        words(str("%d", h.level), x + w - 8, y + 18, 1, 2, h.points ? GOLD : WHITE); if (h.reload <= 0) words(str("%d/%d", h.ammo, g.clip), x + 40, y + 37, 1, 0, h.ammo ? WHITE : RED); words(str("%d", h.grenades), x + 116, y + 37, 1, 0, h.grenades ? WHITE : DIM); words(str("%d", h.teleports), x + 154, y + 37, 1, 0, h.teleports ? WHITE : DIM);
        bool any = false; for (double b : h.bonus) any |= b > 0; float v = i >> 1 ? y - 19 - (any ? 20 : 0) : y + 60 + (any ? 20 : 0); int side = i & 1 ? 2 : 0; float u = i & 1 ? x + w : x;
        if (h.state != ALIVE && !lost && several) words(str("Back in %d", (int)(h.down / 1000) + 1), u, v, 1, side, RED); else if (h.points && h.state == ALIVE && now / 500 & 1) words(h.points > 1 ? str("%d points: BACK", h.points) : "A point: BACK", u, v, 1, side, GOLD); else if (!h.msg.empty()) { Ink c; c.a = (float)min(1., h.msg_t / 600); words(h.msg, u, v, 0, side, c); }
        if (!h.info.empty() && h.state == ALIVE) { Ink c = GOLD; words(h.info, (land_.x + (float)h.tx * land_.k) / Z, (land_.y + (float)h.ty * land_.k) / Z + 16, 1, 1, c); }
      }
    }
    if (pass) {
      words(clock(played), W / 2, up ? 8 : 8, 2, 1); Mark m = result(); words(str("%d XP", m.xp), W / 2, 32, 1, 1, DIM); if (!news.empty() && !lost) { Ink c; c.a = (float)min(1., news_t / 700); words(news, W / 2, 84, 2, 1, c); }
      int n = 0; for (int i = 0; i < 4; i++) { bool in = false; for (auto &h : hero) in |= h.by == i; n += pad[i].c && !in; } if (n && !lost && hero.size() < 4) words("START on another pad: play along", W / 2, H - 22, 0, 1, DIM);
    } else panel(W / 2 - 62, 5, 124, 46, .4f);
  }
  flush();
}

// ---- from page to page ----
static void go(Page p, int r = 0) { page = p; row = r; since = now; over = NONE; only = -1; let_go(); if (p != PLAY) music(4); }
static void comes(Over o, int who) { over = o; whose = who; row = 0; since = now; only = o == SHEET ? hero[(size_t)who].by : -1; stale = true; Mix_PauseMusic(); let_go(); }
static void goes_on() { over = NONE; only = -1; since = now; Mix_ResumeMusic(); let_go(); }
static void songs() {      // the original's five: one to begin with, one for a laser in hand, one for whoever is nearly dead
  static Uint32 at_; bool weak = false, laser_ = false; for (auto &h : hero) if (h.state == ALIVE) weak |= h.health < h.most() * .4, laser_ |= h.gun == 2; int n = lost ? 4 : weak ? 3 : played < 100000 ? 5 : laser_ ? 2 : 1;
  if (n != playing && (now - at_ > 5000 || playing == 4)) at_ = now, music(n);
}
static void gone_(size_t i) {      // a player leaves the others
  for (auto &s : shot) if (s.owner == (int)i) s.gone = true; else if (s.owner > (int)i) s.owner--;
  for (auto &m : mob) { if (m.owner == (int)i) m.owner = -1; else if (m.owner > (int)i) m.owner--; if (m.prey == (int)i) m.prey = -1; else if (m.prey > (int)i) m.prey--; }
  shot.erase(std::remove_if(shot.begin(), shot.end(), [](const Shot &s) { return s.gone; }), shot.end()); hero.erase(hero.begin() + (long)i);
}
static void leave() {      // is it one of the best?
  Mark m = result(); auto &t = marks[table()]; Mix_ResumeMusic(); if (m.xp > 0 && (t.size() < 10 || m.xp > t.back().xp)) { sheet_of = table(); go(NAME); } else go(TITLE, mode);
}
static const char *const ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-!' "; enum { LETTERS_IN = 41 };
static int turn(int v, int by, int n) { return ((v + by) % n + n) % n; }
static const struct { const char *name, *what; } CAN[TALENTS] = {
  {"Strength", "Hit harder with bare hands, hold a gun steadier, block more blows."}, {"Agility", "Walk faster, reload faster, block more blows, strike back sooner."}, {"Vitality", "Have more health; it also comes back by itself."},
  {"Unstoppable", "Enemies can't block your movement anymore, but they still can hurt you."}, {"Poison bullets", "After getting hit by your bullet, enemies slowly lose health until they die."}, {"Big calibre", "Your bullets can wound a few monsters in a row."}, {"Telekinesis", "You can touch items through your eyes: look at one for two seconds."},
  {"Night vision", "You can see in the dark."}, {"Looting", "Monsters will drop more bonuses."}, {"Wide sight", "You see much more of the land around you."}, {"Magneto", "Useful things slowly move towards you."}};
static const char *const OPT[][2] = {{"Music", ""}, {"Sounds", ""}, {"Help with aiming", "The gun leans towards what stands near its line."}, {"Right stick shoots", "Pushed all the way it fires by itself. Otherwise RT, RB or A fires."}, {"Reload by itself", "When the last bullet is gone. X reloads at any time."}, {"Take guns by itself", "By walking over them. Otherwise with A."}, {"Flashlight at dusk", "It goes on and off by itself. LB does it at any time."}, {"Blasts hurt friends", "Grenades and nukes hurt the heroines too."}, {"Done", ""}};
static void tick(double ms) {
  bool ok = on(A) || on(START), no = on(B) || on(BACK); int ud = on(DOWN) - on(UP), lr = on(RIGHT) - on(LEFT); if (page != PLAY && now - since < 200) ok = no = false;
  switch (page) {
  case TITLE:
    row = turn(row, ud, 6); if (!ok) break;
    if (row < 2) { int who = 0; for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].tap & (BIT(A) | BIT(START))) who = i; Mode m = (Mode)row; go(PLAY); start(m, {who}); snd(SHOT + PM, 16); songs(); }
    else if (row == 2) { sheet_of = 0; mark_new = -1; go(SCORES); } else if (row == 5) quit = true; else go(row == 3 ? OPTIONS : HELP);
    break;
  case OPTIONS: {
    row = turn(row, ud, 9); int by = lr ? lr : on(A) ? 1 : 0; if (by && row < 8) { int &v = *KEPT[row].v, hi = KEPT[row].hi; v = hi == 1 ? !v : on(A) ? turn(v, 1, 11) : max(0, min(10, v + by)); loud(); if (row == 1) snd(SHOT + PM, 16); }
    if (no || on(START) || (row == 8 && ok)) save(), go(TITLE, 3);
    break; }
  case HELP: if (lr || on(LB) || on(RB) || (ok && !row)) row = !row; else if (ok || no) go(TITLE, 4); break;
  case SCORES: if (lr || on(LB) || on(RB)) sheet_of = turn(sheet_of, lr + on(RB) - on(LB), 4), mark_new = -1; if (ok || no) go(TITLE, 2); break;
  case NAME: {
    int n = LETTERS_IN + 2; if (lr) row = turn(row, lr, n); if (ud) { row += ud * 11; if (row < 0) row = min(n - 1, row + 44); if (row >= n) row %= 11; }
    if (now - since < 200) break;
    if (on(START) || (on(A) && row == LETTERS_IN + 1)) {
      while (!set.name.empty() && set.name.back() == ' ') set.name.pop_back(); if (set.name.empty()) set.name = "VIOLET";
      Mark m = result(); m.name = shown(safe(set.name)); auto &t = marks[sheet_of]; t.push_back(m); sorted(); mark_new = -1; for (size_t i = 0; i < t.size(); i++) if (t[i].xp == m.xp && t[i].name == m.name && t[i].secs == m.secs) mark_new = (int)i; save(); int i = mark_new; go(SCORES); mark_new = i;
    } else if (on(X) || on(B) || (on(A) && row == LETTERS_IN)) { if (!set.name.empty()) set.name.pop_back(); } else if (on(A) && set.name.size() < 10) set.name += ALPHABET[row]; else if (on(A)) row = LETTERS_IN + 1;
    break; }
  case PLAY: {
    if (over == NONE) {
      if (lost) {
        double was = ms; while (was > 0) { step(min(was, 20.)); was -= 20; } camera(ms, false); songs(); if (now - ended < 1500) break;
        Mark m = result(); auto &t = marks[table()]; bool best = m.xp > 0 && (t.size() < 10 || m.xp > t.back().xp); if (best && (ok || no)) leave(); else if (ok) { vector<int> p; for (auto &h : hero) p.push_back(h.by); Mode q = mode; go(PLAY); start(q, p); } else if (no) go(TITLE, mode);
        break;
      }
      for (size_t i = 0; i < hero.size(); i++) { const Pad &p = pad[hero[i].by]; if (!p.c) { comes(HALT, (int)i); return; } if (p.tap & ~p.asleep & BIT(START)) { gone = false; comes(HALT, (int)i); return; } if (p.tap & ~p.asleep & BIT(BACK) && hero[i].state == ALIVE) { comes(SHEET, (int)i); return; } }
      for (int i = 0; i < 4 && hero.size() < 4; i++) if (pad[i].c && pad[i].tap & (BIT(START) | BIT(A))) { bool in = false; for (auto &h : hero) in |= h.by == i; if (!in) joins(i), pad[i].asleep = pad[i].now, pad[i].tap = 0; }
      double left = ms; while (left > 0 && !lost) { step(min(left, 20.)); left -= 20; } camera(ms, false); songs(); if (lost) ended = now, let_go();
      break;
    }
    if (now - since < 300) break;
    if (over == SHEET) {
      Hero &h = hero[(size_t)whose]; if (!pad[h.by].c) { comes(HALT, whose); return; }
      for (size_t i = 0; i < hero.size(); i++) if ((int)i != whose && hero[i].state == ALIVE && pad[hero[i].by].tap & BIT(BACK)) { bool s = stale; comes(SHEET, (int)i); stale = s; return; }
      if (lr) row = row < 3 ? 3 + min(7, row * 2 + 1) : min(2, (row - 3) / 2); if (ud) row = row < 3 ? turn(row, ud, 3) : 3 + turn(row - 3, ud, 8);
      if (on(A) && learn(h, row)) snd(RELOAD + PM, 16); if (no || on(START)) goes_on();
      break;
    }
    if (on(BACK)) { leave(); break; }
    if (ok || on(B)) {
      if (hero.size() == 1 && !pad[hero[0].by].c) { for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].tap) hero[0].by = i; } else for (size_t i = hero.size(); i-- > 0;) if (!pad[hero[i].by].c && hero.size() > 1) gone_(i);
      gone = false; goes_on();
    }
    break; }
  }
}

// ---- how the pages look ----
static void hint(const string &s) { panel(0, H - 26, W, 26, .8f); words(s, W / 2, H - 22, 1, 1); }
static void dim(float a) { flush(); SDL_FRect d = {0, 0, W * Z, H * Z}; SDL_SetRenderDrawColor(R, 12, 5, 20, byte(a)); SDL_RenderFillRectF(R, &d); }
static void behind(int n) { flush(); SDL_RenderCopy(R, title_[n].t, nullptr, nullptr); }
static void sheet_page() {
  const Hero &h = hero[(size_t)whose]; panel(70, 40, 714, 392, .85f); words(hero.size() > 1 ? str("Player %d, level %d", h.by + 1, h.level) : str("Level %d", h.level), 100, 56, 3, 0, HUE[h.hue]); words(h.points ? str("Points to spend: %d", h.points) : str("%d XP to the next point", max(0, h.next - h.xp)), 754, 66, 1, 2, h.points ? GOLD : DIM);
  double v[] = {h.str, h.agi, h.vit}; for (int i = 0; i < TALENTS; i++) { bool me = i == row, left = i < 3, has = h.talent[i]; float x = left ? 96 : 470, y = 116 + (left ? i : i - 3) * 30.f; if (me) box(x - 6, y - 4, 300, 28, {.45f, .2f, .6f, 1}, {.32f, .13f, .45f, 1}); words(CAN[i].name, x + 4, y, 1, 0, has ? GOLD : h.points ? WHITE : DIM); if (left) words(str("%.0f", v[i] * 100), x + 284, y, 1, 2); else if (has) words("yours", x + 284, y, 1, 2, GOLD); }
  const Gun &g = GUN[h.gun]; string s[][2] = {{"Health", str("%.0f of %.0f", h.health * 100, h.most() * 100)}, {"Comes back in a minute", str("%.1f", h.heals() * 6000000)}, {"Strikes with bare hands", str("%.0f", h.blow() * 100)}, {"Blocks a blow", str("%.0f%%", h.evade() * 100)}, {"Reloads", str("%.0f%% of the time", 100 / h.G())}, {"Kills", str("%d", h.kills)}, {"In hand", string(g.name)}}; float y = 216; for (auto &q : s) words(q[0], 100, y, 0, 0, DIM), words(q[1], 380, y, 0, 2), y += 18;
  words(CAN[row].what, 427, 374, 1, 1); hint(h.points ? "A  Spend a point on it      B  Back to the game" : "B  Back to the game");
}
static void draw() {
  eye = {0, 0, Z}; lights = 0; amb[0] = amb[1] = amb[2] = 1; cur = &sheet; SDL_SetRenderDrawColor(R, 0, 0, 0, 255);
  switch (page) {
  case TITLE: {
    static const char *const M[] = {"Survival", "Waves", "High scores", "Options", "How to play", "Leave"}, *const T[] = {"More and more of them, without an end", "One horde after the other, on a small field", "", "", "", ""}; behind(0);
    for (int i = 0; i < 6; i++) { float y = 142 + i * 42.f; if (i == row) box(46, y - 5, 330, 34, {.36f, .14f, .5f, 1}, {.29f, .11f, .41f, 1}); words(M[i], 58, y, 2, 0, i == row ? WHITE : DARK); } if (*T[row]) words(T[row], 58, 398, 1, 0, DARK);
    words("By Nikita Makarov, Sergey Fedoseev and others. Graphics: kleinepanzer, bOHeLi. Music: Titanovye Yaitsa.", 12, 458, 0, 0, DARK); break; }
  case OPTIONS: behind(1); panel(40, 40, 520, 390, .88f); words("Options", 64, 52, 3); for (int i = 0; i < 9; i++) { float y = 104 + i * 30.f; if (i == row) box(56, y - 5, 488, 28, {.45f, .2f, .6f, 1}, {.32f, .13f, .45f, 1}); words(OPT[i][0], 66, y, 1); if (i < 8) words(KEPT[i].hi == 1 ? *KEPT[i].v ? "On" : "Off" : str("%d", *KEPT[i].v), 532, y, 1, 2, GOLD); } words(OPT[row][1], 300, 392, 0, 1); hint("Left, right  Change      B  Back"); break;
  case HELP: {
    behind(1); panel(30, 24, 794, 418, .9f); words("How to play", 54, 34, 3); words(str("%d of 2", row + 1), 800, 44, 1, 2, DIM);
    static const char *const L[][2] = {{"Left stick, cross", "Walk"}, {"Right stick", "Aim: the way, and how far"}, {"RT, RB, A", "Shoot"}, {"LT", "Throw a hand grenade to where you aim"}, {"X", "Reload"}, {"Y", "Teleport: hold it, choose a place, let go. B calls it off"}, {"LB", "Flashlight"}, {"B", "Laser sight"}, {"BACK", "Spend the points you have won, one a level"}, {"START", "Halt; then BACK leaves. On another pad: play along, up to four"}};
    if (!row) { float y = 90; for (auto &l : L) words(l[0], 230, y, 1, 2, GOLD), words(l[1], 250, y), y += 27; words("In the dark you see what your light falls on. Whoever touches a monster fights it with bare hands.", 427, 374, 1, 1); words("Together: whoever falls comes back after a while, as long as one of you stands.", 427, 398, 1, 1); }
    else {
      static const struct { int art; Ink ink; const char *t; } I[] = {{I_MEDIKIT, {.2f, 1, .2f}, "Medikits: green a little, blue more, red a lot"}, {I_GRENADE, {}, "A hand grenade"}, {I_TELEPORT, {}, "A teleport"}, {I_SHIELD, {}, "A shield: nothing hurts you for five seconds"}, {I_FREEZE, {}, "A nitrogen bomb: all stand frozen for ten seconds"}, {I_BON_NUKE, {}, "A nuke: whoever touches it bursts all that is near"}, {I_PENBULLETS, {}, "Bullets that go through everybody, for ten seconds"}, {I_PILL, {.2f, 1, .2f}, "Vitality for ten seconds; blue: agility; red: strength"}, {GUN_PIC, {}, "A gun. Every one but the pistol lies about somewhere"}};
      float y = 96; for (auto &i : I) put(i.art, 76, y + 8, 0, i.art == GUN_PIC ? .4 : .2, i.ink), y += 31; y = 96; for (auto &i : I) words(i.t, 108, y, 1), y += 31; words("What lies about fades within fifteen seconds. Monsters drop more while you hold the pistol.", 427, 398, 1, 1);
    }
    hint("Left, right  The other page      B  Back"); break; }
  case SCORES: {
    static const char *const T[] = {"Survival, alone", "Waves, alone", "Survival, together", "Waves, together"}; behind(1); panel(40, 24, 774, 418, .88f); words(T[sheet_of], 427, 36, 3, 1); static const char *const C[] = {"XP", "level", "time", "kills"}; for (int i = 0; i < 4; i++) words(C[i], 440 + i * 105.f, 82, 1, 2, DIM);
    auto &m = marks[sheet_of]; for (int i = 0; i < 10; i++) { float y = 108 + i * 31.f; bool in = i < (int)m.size(); Ink c = i == mark_new ? GOLD : in ? WHITE : DIM; words(str("%d", i + 1), 96, y, 1, 2, DIM); words(in ? m[(size_t)i].name : "-", 116, y, 2, 0, c); if (in) { const Mark &q = m[(size_t)i]; words(str("%d", q.xp), 440, y + 2, 1, 2, c); words(str("%d", q.level), 545, y + 2, 1, 2, c); words(clock(q.secs * 1000.), 650, y + 2, 1, 2, c); words(str("%d", q.kills), 755, y + 2, 1, 2, c); } }
    hint("Left, right  Another table      B  Back"); break; }
  case NAME: {
    behind(1); panel(140, 30, 574, 408, .9f); words("A high score!", 427, 42, 3, 1, GOLD); words(str("%d XP", result().xp), 427, 82, 2, 1); box(287, 122, 280, 40, {0, 0, 0, .5f}, {0, 0, 0, .5f}); words(set.name + (now / 400 & 1 ? "-" : " "), 427, 129, 2, 1);
    for (int i = 0; i < LETTERS_IN + 2; i++) { float x = 427 + ((i % 11) - 5) * 42.f, y = 198 + (i / 11) * 48.f; if (i >= LETTERS_IN) x += (i - LETTERS_IN) * 24 + 12; string s = i == LETTERS_IN ? "Del" : i > LETTERS_IN ? "OK" : ALPHABET[i] == ' ' ? "Spc" : string(1, ALPHABET[i]); if (i == row) box(x - (s.size() > 1 ? 26 : 19), y - 7, s.size() > 1 ? 52 : 38, 38, {.6f, .28f, .8f, 1}, {.45f, .2f, .6f, 1}); words(s, x, y + (s.size() > 1 ? 4 : 0), s.size() > 1 ? 1 : 2, 1); }
    hint("A  Write      X  Take back      START  Done"); break; }
  case PLAY:
    if (over != NONE) {
      if (stale) { if (!still) { int w, h; SDL_GetRendererOutputSize(R, &w, &h); still = SDL_CreateTexture(R, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, w, h); } if (still && !SDL_SetRenderTarget(R, still)) { SDL_RenderClear(R); scene(); SDL_SetRenderTarget(R, nullptr); } stale = false; eye = {0, 0, Z}; lights = 0; amb[0] = amb[1] = amb[2] = 1; }
      if (still) SDL_RenderCopy(R, still, nullptr, nullptr); dim(.6f); if (over == SHEET) { sheet_page(); break; }
      bool away = false; for (auto &h : hero) away |= !pad[h.by].c; words(away ? "A pad has gone" : "Halt", 427, 150, 3, 1); words(str("%s, %s, %d XP", mode == WAVES ? str("Wave %d", wave).c_str() : "Survival", clock(played).c_str(), result().xp), 427, 200, 1, 1, DIM); hint(away && hero.size() > 1 ? "A  Go on without it      BACK  Leave the game" : "A  Go on      BACK  Leave the game"); break;
    }
    settle(); scene(); hud();
    if (lost && now - ended > 700) {
      Mark m = result(); auto &t = marks[table()]; bool best = m.xp > 0 && (t.size() < 10 || m.xp > t.back().xp); panel(227, 130, 400, 200, .85f); words("You are gobbled up.", 427, 146, 3, 1, RED); string s[][2] = {{"XP", str("%d", m.xp)}, {"Level", str("%d", m.level)}, {"Time", clock(played)}, {"Kills", str("%d", m.kills)}}; float y = 200; for (auto &q : s) words(q[0], 330, y, 1, 0, DIM), words(q[1], 524, y, 1, 2), y += 24; if (now - ended > 1500) hint(best ? "A  One of the best: write your name" : "A  Once more      B  Leave");
    }
  }
  flush(); if (now - since < 220 && over == NONE) dim(1 - (now - since) / 220.f);
}
