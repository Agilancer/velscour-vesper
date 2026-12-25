/* pages.h: what is seen, and the pages around the game */
struct High { string name; int level, secs; }; struct Mark { string name; int score; };
static vector<High> high; static vector<Mark> marks[2];      // ten of the levels; twenty of the training, without and with chain reaction
static string home;
static string safe(string s) { for (char &c : s) if (c < 33 || c > 90) c = c == ' ' ? '_' : '*'; return s.empty() ? "_" : s.substr(0, 10); }
static string shown(string s) { for (char &c : s) if (c == '_') c = ' '; return s; }
static void save() {
  if (demo) return;
  string f = home + "/kept", n = f + ".new"; FILE *o = fopen(n.c_str(), "w"); if (!o) return;
  fprintf(o, "music %d\nsound %d\nwins %d\nchain %d\nhurry %d\nsigns %d\nmachine %d\nreached %d\nname %s\n", set.music, set.sound, set.wins, set.chain, set.hurry, set.signs, set.machine, set.reached, safe(set.name).c_str());
  for (auto &h : high) fprintf(o, "high %s %d %d\n", safe(h.name).c_str(), h.level, h.secs);
  for (int i = 0; i < 2; i++) for (auto &m : marks[i]) fprintf(o, "mark%d %s %d\n", i, safe(m.name).c_str(), m.score);
  if (fflush(o) == 0 && !ferror(o)) { fclose(o); rename(n.c_str(), f.c_str()); } else fclose(o);
}
static void sorted() {
  std::stable_sort(high.begin(), high.end(), [](const High &a, const High &b) { return a.level != b.level ? a.level > b.level : a.secs < b.secs; }); if (high.size() > 10) high.resize(10);
  for (auto &m : marks) { std::stable_sort(m.begin(), m.end(), [](const Mark &a, const Mark &b) { return a.score > b.score; }); if (m.size() > 10) m.resize(10); }
}
static void load() {
  FILE *f = fopen((home + "/kept").c_str(), "r"); char l[200], k[20], w[40]; int a, b; if (!f) return;
  struct { const char *k; int *v, lo, hi; } N[] = {{"music", &set.music, 0, 10}, {"sound", &set.sound, 0, 10}, {"wins", &set.wins, 0, 99}, {"chain", &set.chain, 0, 1}, {"hurry", &set.hurry, 0, 1}, {"signs", &set.signs, 0, 1}, {"machine", &set.machine, 0, 2}, {"reached", &set.reached, 1, 100}};
  while (fgets(l, sizeof l, f)) {
    if (sscanf(l, "high %39s %d %d", w, &a, &b) == 3) { if (high.size() < 10 && a >= 1 && a <= 101 && b >= 0) high.push_back({shown(safe(w)), a, b}); }
    else if (sscanf(l, "mark%d %39s %d", &b, w, &a) == 3) { if ((b == 0 || b == 1) && marks[b].size() < 10 && a >= 0) marks[b].push_back({shown(safe(w)), a}); }
    else if (sscanf(l, "name %39s", w) == 1) set.name = shown(safe(w));
    else if (sscanf(l, "%19s %d", k, &a) == 2) for (auto &n : N) if (!strcmp(k, n.k) && a >= n.lo && a <= n.hi) *n.v = a;
  }
  fclose(f); sorted();
}

// ---- a board ----
static void ball(int col, double x, double y, bool ice = false) { if (ice || col > 8) put(P_frozen, (float)x - 1, (float)y - 1); else if (col > 0) put((set.signs ? P_sign1 : P_ball1) + col - 1, (float)x, (float)y); }
static void penguin(int hue, int n, float x, float y, bool turned, float s = 1) {      // n from 1
  SDL_Texture *t = pic(T_PING + hue); n--; SDL_Rect f = {n % 24 * 84 + 2, n / 24 * 64 + 2, 80, 60}; SDL_FRect d = place(x, y, 80 * s, 60 * s); if (t) SDL_RenderCopyExF(R, t, &f, &d, 0, nullptr, turned ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}
static int hue(const Board &b) { return mode == VERSUS ? b.seat : 1; }
static void board(const Board &b, double t) {
  int n = (int)bd.size(), h = hue(b); bool two = mode == VERSUS && n == 2, cols = n > 2; float k = n > 3 ? .75f : 1;
  if (cols) at((854 - 284 * n * k) / 2 + 284 * k * b.seat, n > 3 ? 70 : 0, k); else at(107 + (two ? b.seat ? 354 : 30 : 190), 0, 1);
  if (cols) { SDL_FRect d = place(0, 0, 284, 480); SDL_RenderCopyF(R, pic(T_BOARD + h), nullptr, &d); ox += 14 * k; }
  auto mid = [t](double a, double z) { return a + (z - a) * t; };
  if (mode != VERSUS) { float y = TOP + b.root * 28 - 51; { for (float u = y + 3 - 28; u > -28; u -= 28) put(P_rods, 128 - 94, u); put(P_press, 128 - 126, y); } }
  for (int c = 0; c < ALL; c++) if (b.cell[c]) ball(b.cell[c], cell_x(b, c), TOP + cell_y(c), b.ice[c]);
  if (b.light && b.light_at <= 8) for (int c = 0; c < ALL; c++) if (b.cell[c] && (c & 7) == b.light_at - 1) put(P_light, (float)cell_x(b, c), (float)(TOP + cell_y(c)));
  put(P_ring, 108, 437); ball(b.next, 112, 440); if (b.next < 9) put(P_ring, 108, 437);
  for (int i = 0; i <= rows_after; i++) put(i == b.shots ? P_dot_on : P_dot_off, two && b.seat ? -9 : 257, 28 + i * 8);
  if (b.sign) put(P_hurry_g + h, 10, 265);
  if (!b.flies || b.loaded != 9) ball(b.loaded, 112, 390);
  if (b.flies) ball(b.shot.col, mid(b.shot.px, b.shot.x), TOP + mid(b.shot.py, b.shot.y));
  if (b.glow >= 0) put(P_glow0 + b.glow_at / 2, (float)cell_x(b, b.glow), (float)(TOP + cell_y(b.glow)));
  put(P_gun, 78, 356, 255, 1, (PI / 2 - mid(b.was, b.angle)) * 180 / PI);
  auto &p = POSE[b.pose]; bool own = two && !b.seat; penguin(h, p.from + p.step * min(b.img, p.n - 1), own ? -35 : cols ? 182 : mode == VERSUS ? 210 : 214, 420, h == 0 && !own);
  if (mode == VERSUS || mode == TRAIN) { int m = (int)b.malus.size(); float y = 402, x = two ? b.seat ? -23 : 278 : cols ? 262 : -9; while (m > 0) { int g = m >= 7 ? P_tomato : P_banana; m -= m >= 7 ? 7 : 1; y -= high_of(g); put(g, x - wide_of(g) / 2, y); y++; if (y < 60) break; } }
  for (auto &r : b.rises) ball(r.col, r.x, TOP + mid(r.py, r.y));
  for (auto &f : b.falls) ball(f.col, mid(f.px, f.x), TOP + mid(f.py, f.y));
  for (auto &u : b.bursts) ball(u.col, mid(u.px, u.x), TOP + mid(u.py, u.y));
  if (mode == VERSUS) { string who = b.strong >= 0 ? "MACHINE" : str("PLAYER %d", b.seat + 1); letters(who, 22, 11, .8f); letters(str("%d", b.wins), 238, 11, .8f, 2, GOLD); }
}
static float middle() { return (W - 341) / 2.f; }
static void panel(int p, float y) { at(0, 0, 1); put(p, (W - wide_of(p)) / 2, y); }
static void little(const vector<int> &c, float x, float y, float k) {      // a level in small
  float a = ox, b = oy, q = ok; ox += x * ok; oy += y * ok; ok *= k; for (int i = 0; i < 80; i++) if (c[(size_t)i]) ball(c[(size_t)i], (i & 7) * 32 + ((i >> 3) & 1) * 16, (i >> 3) * 28); ox = a; oy = b; ok = q;
}
static string clock(int s) { return str("%d'%02d\"", s / 60, s % 60); }
static void hint(const string &s) { shade(0, 452, W, 28, 150); words(s, 427, 456, 1, 1); }
static void game(double t) {
  back(mode != VERSUS ? T_ONE : bd.size() == 2 ? T_TWO : T_FOUR); at(0, 0, 1);
  if (mode == LEVELS) letters(str("LEVEL %d", level), 107 + 76, 103, .9f, 1); else if (mode == RANDOM) letters("RANDOM LEVEL", 107 + 76, 104, .72f, 1);
  else if (mode == TRAIN) { letters(str("SCORE %d", bd[0].score), 107 + 76, 103, .85f, 1); put(P_clock, 107 + 32, 152); letters(clock(max(0, 120 - frame / 50)), 107 + 32 + 48, 177, .85f, 1); }
  if (mode != VERSUS && chain) words("chain reaction", 107 + 76, 142, 0, 1);
  if (bd.size() > 3) { put(P_logo, 377, 1, 255, .53f); if (set.wins && !demo) letters(str("FIRST TO %d", set.wins), 40, 24, .8f, 0, GOLD); }
  for (auto &b : bd) board(b, t);
  at(0, 0, 1);
  if (demo) { shade(277, 440, 300, 24, 120); words("Press any button", 427, 442, 1, 1); return; }
  if (mode != VERSUS && over == WON) panel(P_won, 190);
  if (over == LOST && bd[0].order.empty()) panel(P_lost, 178);
  if (over != NOT && settled()) hint(over == LOST ? "A  Once more      BACK  Leave" : mode == VERSUS && over == WON && set.wins && bd[(size_t)winner].wins >= set.wins ? "A  Go on" : mode == VERSUS ? "A  Next round      BACK  Leave" : "A  Next level      BACK  Leave");
  if (mode == VERSUS && over != NOT && settled()) {
    if (over == DRAW) { panel(P_panel, 100); letters("DRAW GAME!", 427, 226, 1.1f, 1); return; }
    const Board &w = bd[(size_t)winner]; panel((bd.size() == 2 ? P_won2_g : P_won_g) + winner, 190);
    if (bd.size() > 2) { letters(w.strong >= 0 ? "MACHINE" : str("PLAYER %d", winner + 1), 262 + 210, 302, .85f, 1); float x = 262 + 199 + (4 - (float)bd.size()) * 16; for (int i = 0; i < (int)bd.size(); i++) if (i != winner) put(P_sad_g + i, x, 264), x += 32; }
    if (set.wins && w.wins >= set.wins) { shade(227, 352, 400, 40, 170); letters(w.strong >= 0 ? "THE MACHINE WINS THE MATCH" : str("PLAYER %d WINS THE MATCH", winner + 1), 427, 361, .85f, 1, GOLD); }
  }
}

// ---- the pages ----
enum Page { TITLE, SOLO, CHOOSE, SEATS, OPTIONS, HELP, SCORES, NAME, PLAY }; static Page page = TITLE, after = TITLE; static int row, sheet_of, mark_new = -1; static bool halted; static Uint32 since, idle; static double t_part;
static struct { int who; } seat[4]; static int seats;      // who: a pad's number, or -1 for the machine
static SDL_Texture *old; static Uint32 wipe_at; static bool wiping; static float order_of[32 * 18];
static void draw();
static void wipe() {      // from one picture to the next, as the original does it: in squares, by chance, from the side, from the middle
  if (!old) { int w, h; SDL_GetRendererOutputSize(R, &w, &h); old = SDL_CreateTexture(R, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, w, h); }
  if (!old || SDL_SetRenderTarget(R, old)) return;
  draw(); SDL_SetRenderTarget(R, nullptr); int how = rnd(4); double a = frac() * 6, q = 3 + frac() * 4;
  for (int y = 0; y < 18; y++) for (int x = 0; x < 32; x++) { double u = x / 31., v = y / 17., d = how == 0 ? frac() : how == 1 ? (y & 1 ? u : 1 - u) : how == 2 ? hypot(u - .5, (v - .5) * .6) / .6 : .5 + .25 * sin(u * q + a) + .25 * cos(v * q - a + u * 2); order_of[y * 32 + x] = (float)max(0., min(1., d)); }
  wiping = true; wipe_at = now;
}
static void go(Page p, int r = 0) { wipe(); page = p; row = r; since = idle = now; let_go(); halted = false; if (p != PLAY) music("introzik"); }
static void begin(Mode m) { mode = m; if (m != VERSUS) { bd.assign(1, Board()); for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].tap) bd[0].pad = i; } deal(); go(PLAY); if (!demo) music(m == VERSUS ? "frozen-mainzik-2p" : "frozen-mainzik-1p"); played = 0; }
static void again_() { wipe(); deal(); since = now; }
static int any_pad() { for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].tap) return i; return -1; }
static void leave() {      // out of a game: is it one of the best?
  mark_new = -1; demo = mute = false;
  if (mode == LEVELS && level > first && (high.size() < 10 || level > high.back().level || (level == high.back().level && played < high.back().secs))) { sheet_of = 0; go(NAME); snd(CLAP); return; }
  go(mode == VERSUS ? SEATS : SOLO);
}
static void enter() {      // the name is written
  if (after == PLAY) { marks[set.chain].push_back({set.name, bd[0].score}); sheet_of = 1 + set.chain; } else high.push_back({set.name, level, (int)played});
  sorted(); mark_new = -1; if (after == PLAY) { for (size_t i = 0; i < marks[set.chain].size(); i++) if (marks[set.chain][i].name == set.name && marks[set.chain][i].score == bd[0].score) mark_new = (int)i; } else for (size_t i = 0; i < high.size(); i++) if (high[i].name == set.name && high[i].level == level && high[i].secs == (int)played) mark_new = (int)i;
  after = TITLE; save(); go(SCORES);
}
static void show() {      // nobody is there: four of the machine's pilots play a round
  demo = mute = true; bd.clear(); for (int i = 0; i < 4; i++) { Board b; b.seat = i; b.strong = i & 1 ? 2 : 1; bd.push_back(b); } begin(VERSUS);
}
static const char *const ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-!' ";
enum { LETTERS_IN = 41 };
static int turn(int v, int by, int n) { return ((v + by) % n + n) % n; }
static void tick(Uint32 ms) {
  bool ok_ = on(A) || on(START), no = on(B) || on(BACK); int ud = on(DOWN) - on(UP), lr = on(RIGHT) - on(LEFT); if (key || way) idle = now;
  switch (page) {
  case TITLE:
    if (ud) row = turn(row, ud, 6), snd(MOVE);
    if (ok_) { snd(PICK); if (row == 0) go(SOLO); else if (row == 1) { seats = 0; int p = any_pad(); seat[seats++].who = max(0, p); go(SEATS); } else if (row == 2) { sheet_of = 0; mark_new = -1; go(SCORES); } else if (row == 3) go(OPTIONS); else if (row == 4) go(HELP); else quit = true; }
    else if (now - idle > 25000) show();
    break;
  case SOLO:
    if (ud) row = turn(row, ud, 4), snd(MOVE);
    if (on(X)) set.chain = !set.chain, snd(MOVE), save();
    if (no) snd(CANCEL), go(TITLE);
    else if (ok_) { snd(PICK); if (row == 0) level = first = 1, begin(LEVELS); else if (row == 1) level = set.reached, go(CHOOSE); else begin(row == 2 ? RANDOM : TRAIN); }
    break;
  case CHOOSE: {
    int by = lr + ud * -1 + 10 * (on(RB) - on(LB)); if (by) { int l = max(1, min(set.reached, level + by)); if (l != level) snd(MOVE); level = l; }
    if (no) snd(CANCEL), go(SOLO, 1); else if (ok_) snd(PICK), first = level, begin(LEVELS);
    break; }
  case SEATS: {
    for (int s = seats - 1; s >= 0 && seats > 1; s--) if (seat[s].who >= 0 && !pad[seat[s].who].c) { for (int q = s; q + 1 < seats; q++) seat[q] = seat[q + 1]; seats--; }
    for (int i = 0; i < 4; i++) if (pad[i].c) {
      int mine = -1; for (int s = 0; s < seats; s++) if (seat[s].who == i) mine = s;
      if (pad[i].tap & (BIT(A) | BIT(START)) && mine < 0 && seats < 4) { seat[seats++].who = i; snd(STICK); return; }
      else if (pad[i].tap & BIT(B)) { if (mine >= 0 && seats > 1 && mine > 0) { for (int s = mine; s + 1 < seats; s++) seat[s] = seat[s + 1]; seats--; snd(CANCEL); } else { snd(CANCEL); go(TITLE, 1); } return; }
    }
    if (on(Y) && seats < 4) seat[seats++].who = -1, snd(MALUS);
    if (on(X)) for (int s = seats - 1; s >= 0; s--) if (seat[s].who < 0) { for (int q = s; q + 1 < seats; q++) seat[q] = seat[q + 1]; seats--; snd(BURST); break; }
    int by = on(RB) - on(LB) + lr; if (by) set.machine = max(0, min(2, set.machine + by)), snd(MOVE), save();
    if (on(BACK)) snd(CANCEL), go(TITLE, 1);
    else if (ok_) { if (seats < 2) snd(NOH); else { snd(PICK); bd.clear(); for (int s = 0; s < seats; s++) { Board b; b.seat = s; if (seat[s].who < 0) b.strong = set.machine; else b.pad = seat[s].who; bd.push_back(b); } begin(VERSUS); } }
    break; }
  case OPTIONS: {
    if (ud) row = turn(row, ud, 7), snd(MOVE);
    int by = lr ? lr : on(A) ? 1 : 0; static const int WINS[] = {1, 2, 3, 5, 10, 0};
    if (by) {
      if (row == 0) { int i = 0; while (i < 5 && WINS[i] != set.wins) i++; set.wins = WINS[on(A) ? turn(i, 1, 6) : max(0, min(5, i + by))]; }
      int *v[] = {nullptr, &set.chain, &set.hurry, &set.signs, &set.music, &set.sound}; if (row > 0 && row < 4) *v[row] = !*v[row]; else if (row == 4 || row == 5) *v[row] = on(A) ? turn(*v[row], 1, 11) : max(0, min(10, *v[row] + by));
      loud(); snd(MOVE);
    }
    if (no || on(START) || (row == 6 && on(A))) save(), snd(CANCEL), go(TITLE, 3);
    break; }
  case HELP: if (ok_ || no) snd(CANCEL), go(TITLE, 4); break;
  case SCORES: if (lr || on(LB) || on(RB)) sheet_of = turn(sheet_of, lr + on(RB) - on(LB), 3), snd(MOVE), mark_new = -1; if (ok_ || no) snd(CANCEL), go(TITLE, 2); break;
  case NAME: {
    int n = LETTERS_IN + 2; if (lr) row = turn(row, lr, n); if (ud) { row += ud * 11; if (row < 0) row = min(n - 1, row + 44); if (row >= n) row %= 11; } if (lr || ud) snd(MOVE);
    bool full = set.name.size() >= 10; if (since == now) break;
    if (on(START) || (on(A) && row == LETTERS_IN + 1)) { while (!set.name.empty() && set.name.back() == ' ') set.name.pop_back(); if (set.name.empty()) set.name = "PLAYER"; snd(PICK); enter(); }
    else if (on(X) || on(B) || (on(A) && row == LETTERS_IN)) { if (!set.name.empty()) set.name.pop_back(); snd(TYPE); }
    else if (on(A) && !full) set.name += ALPHABET[row], snd(TYPE); else if (on(A)) row = LETTERS_IN + 1;
    break; }
  case PLAY: {
    if (demo) { if (key || way || (over != NOT && settled() && now - since > 4000)) demo = mute = false, go(TITLE); if (over == NOT || !settled()) since = now; }
    bool mine = false; for (auto &b : bd) mine |= b.strong < 0 && b.live && !pad[b.pad].c;
    if (gone && mine && !demo && !halted) halted = true, snd(PAUSE), Mix_PauseMusic(), since = now, let_go();
    if (halted) {
      if (now - since > 300) { if (on(BACK)) Mix_ResumeMusic(), snd(CANCEL), leave(); else if (ok_ || on(B)) { snd(PICK); halted = false; Mix_ResumeMusic(); let_go(); } }
      break;
    }
    static double acc; acc += min(ms, 60u); while (acc >= STEP && page == PLAY && !halted) { step(); acc -= STEP; } t_part = max(0., min(1., acc / STEP)); if (demo) break;
    if (over == NOT) played += min(ms, 60u) / 1000.;
    if (mode == TRAIN && over == NOT && frame >= 120 * 50 + 49) {
      vector<Mark> &m = marks[set.chain]; snd(CANCEL);
      if (bd[0].score > 0 && (m.size() < 10 || bd[0].score > m.back().score)) after = PLAY, go(NAME), snd(CLAP); else mark_new = -1, sheet_of = 1 + set.chain, go(SCORES);
      break;
    }
    static Uint32 done; if (over == NOT || !settled()) done = now;
    bool match = mode == VERSUS && over == WON && set.wins && bd[(size_t)winner].wins >= set.wins, press = on(A) || on(START) || on(X) || on(B);
    if ((on(START) || on(BACK)) && over == NOT) { halted = true; since = now; snd(PAUSE); Mix_PauseMusic(); let_go(); }
    else if (over != NOT && now - done > 350 && on(BACK)) snd(CANCEL), leave();
    else if (over != NOT && now - done > (match ? 1200u : 350u) && press) {
      if (over == WON && mode == LEVELS) { if (level == 100) { level = 101; leave(); break; } level++; if (level > set.reached) set.reached = level, save(); }
      if (match) leave(); else again_();
    }
    break; }
  }
}
static void bar(int i, int n, float y, const string &a, const string &b = "") { bool me = i == n; put(me ? P_bar_over : P_bar_off, 278, y); if (!me) shade(280, y + 2, 292, 32, 120); letters(a, 290, y + 6, .8f); if (!b.empty()) letters(b, 536, y + 6, .8f, 2, GOLD); }
static void arrow(float x, float y, int to) { SDL_Vertex v[3]; const float P[3][2] = {{x + to * 14.f, y}, {x - to * 8.f, y - 16}, {x - to * 8.f, y + 16}}; for (int i = 0; i < 3; i++) v[i] = {{(ox + P[i][0] * ok) * Z, (oy + P[i][1] * ok) * Z}, GOLD, {0, 0}}; SDL_RenderGeometry(R, nullptr, v, 3, nullptr, 0); }
static void logo(float x, float y) {      // it sways, in strips
  const Art &r = ART[P_logo]; double t = now / 1000.; int how = (int)(t / 12) % 3; SDL_Texture *p = pic(r.sheet);
  if (how == 1) { put(P_logo, x, y, 255, 1, sin(t * 1.6) * 5); return; }
  SDL_Vertex v[78]; int n[38 * 6], k = 0; float tw, th; { int a, b; SDL_QueryTexture(p, nullptr, nullptr, &a, &b); tw = (float)a; th = (float)b; }
  for (int i = 0; i < 39; i++) {
    double w = sin(t * 3 + i * .22), u = min(1., fmod(t, 12)) * min(1., 12 - fmod(t, 12)), s = how ? 1 + .06 * w * u : 1; SDL_FRect d = place(x + i * 5, y + (float)((how ? 0 : 5 * w * u) + 119 * (1 - s) / 2), 0, (float)(119 * s));
    for (int e = 0; e < 2; e++) v[i * 2 + e] = {{d.x, d.y + e * d.h}, {255, 255, 255, 255}, {(r.x + i * 10) / tw, (r.y + e * r.h) / th}};
    if (i < 38) for (int c : {0, 1, 2, 2, 1, 3}) n[k++] = i * 2 + c;
  }
  SDL_RenderGeometry(R, p, v, 78, n, k);
}
static void title() {
  static const struct { const char *t; int icon, n; } M[] = {{"START 1P GAME", P_i_one0, 30}, {"START 2-4P GAME", P_i_more0, 30}, {"HIGH SCORES", P_i_high0, 89}, {"OPTIONS", P_i_opt0, 30}, {"HOW TO PLAY", P_i_keys0, 80}, {"LEAVE", P_i_net0, 89}};
  back(T_MENU); at(107, 0, 1); put(P_stamp, 490, 142);
  for (int i = 0; i < 6; i++) { bool me = page == TITLE && i == row; float y = 34 + i * 70; put(me ? P_over : P_off, 89, y); letters(M[i].t, 98, y + 13, .82f, 0, me ? WHITE : PLUM); put(M[i].icon + (me ? (int)(now / 20 % (Uint32)M[i].n) : 0), 248, y + 8, me ? 255 : 110); }
  SDL_Rect c = {(int)((107 + 304) * Z), 0, (int)(292 * Z), (int)(480 * Z)}; SDL_RenderSetClipRect(R, &c); float all = 0, off = (float)(now / 20 % 100000); for (int i = 0; i < 4; i++) all += wide_of(P_credit0 + i) + 80;
  float x = 596 - fmodf(off, all + 292); for (int i = 0; i < 4; i++) put(P_credit0 + i, x, 243), x += wide_of(P_credit0 + i) + 80;
  SDL_RenderSetClipRect(R, nullptr); auto shut = [](Uint32 u, Uint32 v) { Uint32 t = (now + v) % u; return t < 90 || (t > 190 && t < 270); };
  if (shut(4100, 0)) put(P_eye0, 411, 385), put(P_eye1, 434, 378);
  if (shut(5300, 1700)) put(P_eye2, 522, 356), put(P_eye3, 535, 356);
  logo(400, 15); at(0, 0, 1);
}
static void draw() {
  SDL_SetRenderDrawColor(R, 0, 0, 0, 255); SDL_RenderClear(R); at(0, 0, 1);
  switch (page) {
  case TITLE: title(); break;
  case SOLO: {
    static const char *const M[] = {"PLAY THE LEVELS", "PICK A START LEVEL", "PLAY RANDOM LEVELS", "MULTIPLAYER TRAINING"}; title(); shade(0, 0, W, H, 110); put(P_plank, 256, 84); letters("START 1P GAME", 427, 100, .8f, 1); for (int i = 0; i < 4; i++) bar(i, row, 174 + i * 41, M[i]);
    letters(str("CHAIN REACTION: %s", set.chain ? "ON" : "OFF"), 427, 339, .55f, 1, set.chain ? GOLD : DIM); hint("A  Play      X  Chain reaction in random levels and in training      B  Back"); break; }
  case CHOOSE: title(); shade(0, 0, W, H, 110); put(P_panel, 256, 84); letters(str("LEVEL %d", level), 427, 106, 1.1f, 1); at(0, 0, 1); shade(343, 146, 168, 176, 90); little(LEVEL[(size_t)level - 1], 347, 150, .62f); letters(str("OF %d", set.reached), 427, 334, .6f, 1, DIM); if (level > 1) arrow(306, 232, -1); if (level < set.reached) arrow(548, 232, 1); hint("Left, right  A level      LB, RB  Ten levels      A  Play      B  Back"); break;
  case SEATS: {
    back(T_FOUR); at(0, 0, 1); letters("WHO PLAYS?", 427, 20, 1.2f, 1); static const char *const S[] = {"EASY", "NORMAL", "HARD"};
    for (int i = 0; i < 4; i++) {
      float x = 37 + i * 200.f, k = .63f; at(x, 78, k); SDL_FRect d = place(0, 0, 284, 480); SDL_RenderCopyF(R, pic(T_BOARD + i), nullptr, &d); bool in = i < seats; if (!in) shade(0, 0, 284, 480, 150); auto &p = POSE[in ? WIN_AT : WAIT_AT]; int m = (int)((now / 20 + (Uint32)i * 17) % (Uint32)p.n); if (in) penguin(i, p.from + m, 62, 400, i == 0, 1); else penguin(i, p.from + m, 62, 400, i == 0, 1);
      letters(in ? seat[i].who < 0 ? "MACHINE" : str("PLAYER %d", i + 1) : "", 142, 9, 1.05f, 1); letters(!in ? "PRESS A" : seat[i].who < 0 ? S[set.machine] : str("PAD %d", seat[i].who + 1), 142, 200, 1.3f, 1, in ? GOLD : WHITE);
    }
    at(0, 0, 1); words(set.wins ? str("First to %d%s", set.wins, set.chain ? ", with chain reaction" : "") : set.chain ? "Without an end, with chain reaction" : "Without an end", 427, 392, 1, 1, GOLD); words("What you burst beyond three bubbles, or let fall, shoots up into the others' boards.", 427, 412, 0, 1); hint("A  Join, then play     B  Leave     Y  Add a machine     X  Take it away     LB, RB  How good it is"); break; }
  case OPTIONS: {
    title(); shade(0, 0, W, H, 150); static const char *const M[] = {"VICTORIES TO WIN", "CHAIN REACTION", "TIME LIMIT, 1P", "SIGNS ON BUBBLES", "MUSIC", "SOUNDS", "DONE"}; letters("OPTIONS", 427, 44, 1.2f, 1);
    string v[] = {set.wins ? str("%d", set.wins) : "NO END", set.chain ? "ON" : "OFF", set.hurry ? "ON" : "OFF", set.signs ? "ON" : "OFF", str("%d", set.music), str("%d", set.sound), ""}; for (int i = 0; i < 7; i++) bar(i, row, 92 + i * 44, M[i], v[i]);
    static const char *const T[] = {"How many rounds a match between two to four lasts.", "Falling bubbles leap back up to a group of their own colour. Not in the levels.", "Alone: whoever waits too long shoots all the same. Among several it always holds.", "A moon, squares, a triangle, bars, a cross, a ring: each colour can be told by its sign.", "", "", ""}; words(T[row], 427, 410, 1, 1); if (row == 3) for (int i = 0; i < 8; i++) ball(i + 1, 660 + (i & 1) * 40, 200 + (i / 2) * 40); hint("Left, right  Change      B  Back"); break; }
  case HELP: {
    back(T_MENU); shade(0, 0, W, H, 205); letters("HOW TO PLAY", 427, 18, 1.2f, 1); static const char *const L[][2] = {{"Left stick, cross", "Turn the arrow: a little for the fine aim, all the way for speed"}, {"Right stick", "Point where the arrow shall go"}, {"A, X, RB, RT, up", "Shoot"}, {"B, LB, LT, down", "Turn the arrow to the middle"}, {"START", "Halt; then BACK leaves the game"}}; float y = 62;
    for (auto &l : L) words(l[0], 300, y, 1, 2, GOLD), words(l[1], 320, y), y += 23;
    static const char *const P[] = {"Three or more bubbles of one colour burst. What hung from them falls.", "Bubbles bounce off the walls. If one stays below the wooden line, the game is lost.", "", "Alone, a press comes down every nine shots: the red lamp at the side counts them.", "Two to four: a new row comes every twelve shots, and what you burst beyond three", "or let fall is shot into the others' boards. A banana stands for one bubble, a tomato for seven.", "Once HURRY is flashing, the arrow will soon shoot by itself.", "", "Training: alone for two minutes by the rules for several. A point for each bubble", "you would have sent. Any pad may join the game for two to four; machines fill the seats."};
    y += 12; for (auto *p : P) { if (*p) words(p, 427, y, 1, 1); y += *p ? 22 : 10; } hint("B  Back"); break; }
  case SCORES: {
    back(T_SCORES); at(0, 0, 1); shade(107, 440, 640, 40, 0);
    if (!sheet_of) {
      letters("THE LEVELS", 427, 36, .9f, 1); for (int i = 0; i < 10; i++) { float x = 151 + (i % 5) * 113.f, y = 74 + (i / 5) * 188.f; put(P_frame, x, y); { SDL_Rect f = {594, 60, 512, 680}; SDL_FRect d = place(x + 8, y + 8, 65, 83); SDL_RenderCopyF(R, pic(T_ONE), &f, &d); } if (i >= (int)high.size()) { shade(x + 8, y + 8, 65, 83, 110); continue; } const High &h = high[(size_t)i]; if (h.level <= 100) little(LEVEL[(size_t)h.level - 1], x + 9, y + 10, .235f); else penguin(1, POSE[WIN_AT].from + (int)(now / 20 % 68), x, y + 20, false); SDL_Color c = i == mark_new ? GOLD : WHITE; words(h.name, x + 40, y + 102, 1, 1, i == mark_new ? WHITE : GOLD); words(h.level > 100 ? "all of them" : str("level %d", h.level), x + 40, y + 121, 1, 1, c); words(clock(h.secs), x + 40, y + 139, 1, 1, c); }
    } else { letters(sheet_of == 1 ? "TRAINING" : "TRAINING, CHAIN REACTION", 427, 36, .9f, 1); auto &m = marks[sheet_of - 1]; for (int i = 0; i < 10; i++) { float y = 80 + i * 33.f; SDL_Color c = i == mark_new ? GOLD : WHITE; letters(str("%d", i + 1), 280, y, .75f, 2, DIM); letters(i < (int)m.size() ? m[(size_t)i].name : "-", 310, y, .75f, 0, c); if (i < (int)m.size()) letters(str("%d", m[(size_t)i].score), 590, y, .75f, 2, c); } }
    hint("Left, right  Another table      B  Back"); break; }
  case NAME: {
    back(T_SCORES); at(0, 0, 1); shade(0, 0, W, H, 90); letters("A HIGH SCORE!", 427, 44, 1.2f, 1, GOLD); letters(after == PLAY ? str("%d", bd[0].score) : level > 100 ? "ALL THE LEVELS" : str("LEVEL %d", level), 427, 84, .9f, 1); shade(287, 124, 280, 44, 140); letters(set.name + (now / 400 & 1 ? "-" : " "), 427, 134, 1.1f, 1);
    for (int i = 0; i < LETTERS_IN + 2; i++) { float x = 427 + ((i % 11) - 5) * 40.f, y = 200 + (i / 11) * 50.f; if (i >= LETTERS_IN) x += (i - LETTERS_IN) * 24 + 12; string s = i == LETTERS_IN ? "DEL" : i > LETTERS_IN ? "OK" : ALPHABET[i] == ' ' ? "SPC" : string(1, ALPHABET[i]); float k = s.size() > 1 ? .7f : 1; if (i == row) shade(x - (s.size() > 1 ? 24 : 18), y - 7, s.size() > 1 ? 48 : 36, 38, 220, 160, 40, 120); letters(s, x, y + (1 - k) * 12, k, 1, i == row ? WHITE : GOLD); }
    hint("A  Write      X  Take back      START  Done"); break; }
  case PLAY:
    if (halted) { back(T_HALT); at(0, 0, 1); int i = (int)((now - since) / 40); put(P_pause0 + (i < 35 ? i : 11 + (i - 35) % 24), 427 - 95 - 5, 240 - 71 - 4); hint(gone ? "A pad has gone      A  Go on      BACK  Leave the game" : "A  Go on      BACK  Leave the game"); }
    else game(t_part);
  }
}
static void over_it() {      // what is left of the picture before
  if (!wiping) return;
  double t = (now - wipe_at) / 550.; if (t >= 1.25) { wiping = false; return; }
  int w, h; SDL_GetRendererOutputSize(R, &w, &h);
  for (int y = 0; y < 18; y++) for (int x = 0; x < 32; x++) { float s = (float)min(1., (order_of[y * 32 + x] + .25 - t) / .25); if (s <= 0) continue; float cw = w / 32.f, ch = h / 18.f, m = (1 - s) / 2; SDL_Rect f = {(int)((x + m) * cw), (int)((y + m) * ch), (int)ceilf(cw * s), (int)ceilf(ch * s)}; SDL_Rect d = f; SDL_RenderCopy(R, old, &f, &d); }
}
static void levels() {
  FILE *f = fopen("art/levels", "r"); if (!f) return;
  char l[200]; vector<int> v; int y = 0; auto end = [&] { if (y) { v.resize(ALL); LEVEL.push_back(v); } v.assign(ALL, 0); y = 0; }; v.assign(ALL, 0);
  while (fgets(l, sizeof l, f)) { int x = 0; char *s = l, *w; bool any = false; while ((w = strtok(s, " \t\r\n"))) { s = nullptr; any = true; if (x < 8 && y < 11 && *w >= '0' && *w <= '7') v[(size_t)(y * 8 + x)] = *w - '0' + 1; x++; } if (any) y++; else end(); }
  end(); fclose(f);
}
int main(int, char **) {
  const char *d = getenv("OWN_DRIVE"), *h = getenv("HOME"); FILE *f = d && *d == '2' ? nullptr : fopen("/dev/urandom", "rb"); if (f) { if (fread(&dice, sizeof dice, 1, f) != 1 || !dice) dice = 1; fclose(f); }      // (the console has no clock to begin from; under test every game is the same)
  home = string(h ? h : ".") + "/.frozenbubble"; mkdir(home.c_str(), 0755); load(); levels(); if (LEVEL.size() < 100) return 1;
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1"); if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER)) return 1;
  win = SDL_CreateWindow("Frozen Bubble", 0, 0, W, H, 0); R = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE); if (!R) return 1;
  int w, hi; SDL_GetRendererOutputSize(R, &w, &hi); Z = min(w / (float)W, hi / (float)H); if (w / (float)W < hi / (float)H * 1.002f && w / (float)W > hi / (float)H * .998f) Z = max(w / (float)W, hi / (float)H);
  SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG); TTF_Init(); if (Z < hi / (float)H - .02f || Z < w / (float)W - .02f) { SDL_Rect v = {(int)((w - W * Z) / 2), (int)((hi - H * Z) / 2), (int)(W * Z), (int)(H * Z)}; SDL_RenderSetViewport(R, &v); }
  if (!Mix_OpenAudio(44100, AUDIO_S16SYS, 2, 1024)) { Mix_AllocateChannels(20); for (int i = 0; i < SOUNDS; i++) sound[i] = Mix_LoadWAV((string("snd/") + SOUND[i] + ".ogg").c_str()); }
  for (auto &s : ready) s = SDL_CreateSemaphore(0);
  SDL_Thread *th = SDL_CreateThread(decode, "art", nullptr); faces(); loud(); music("introzik"); now = SDL_GetTicks(); since = idle = now; look(); let_go();
  Uint32 last = now; while (!quit) {
    Uint32 t = SDL_GetTicks(), ms = min(t - last, 100u); last = t; now += ms;      // (while the console's own menu is up, no time goes by here)
    look(); tick(ms); gone = gone && halted; draw(); over_it(); SDL_RenderPresent(R);
  }
  save(); SDL_WaitThread(th, nullptr); Mix_HaltMusic(); if (song) Mix_FreeMusic(song); Mix_CloseAudio(); SDL_Quit(); return 0;
}
