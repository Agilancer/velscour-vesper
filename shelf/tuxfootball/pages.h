/* pages.h: what stands over a match, and the pages around it */
struct Tie { int a, b, x, y, pa, pb; };      // two teams, their goals (-1: not played yet), their penalties (-1: none)
static vector<Tie> ties[4]; static int cup_team = -1, cup_round, cups_won;      // the cup: eight, four, two and one
static int liked[2];      // how each side is told to line up
static struct { const char *k; int *v, hi; } KEPT[] = {{"music", &set_to.music, 10}, {"sound", &set_to.sound, 10}, {"length", &set_to.length, 3}, {"strength", &set_to.strength, 2}, {"fouls", &set_to.fouls, 1}, {"replay", &set_to.replay, 1}, {"left", &choice[0], TEAMS - 1}, {"right", &choice[1], TEAMS - 1}, {"formleft", &liked[0], FORMS - 1}, {"formright", &liked[1], FORMS - 1}, {"won", &cups_won, 9999}, {"cup", &cup_team, TEAMS - 1}, {"round", &cup_round, 4}};
static void save() {
  string f = home + "/kept", n = f + ".new"; FILE *o = fopen(n.c_str(), "w"); if (!o) return; for (auto &k : KEPT) fprintf(o, "%s %d\n", k.k, *k.v);
  if (cup_team >= 0) for (int r = 0; r < 4; r++) for (auto &t : ties[r]) fprintf(o, "tie%d %d %d %d %d %d %d\n", r, t.a, t.b, t.x, t.y, t.pa, t.pb); if (fflush(o) == 0 && !ferror(o)) { fclose(o); rename(n.c_str(), f.c_str()); } else fclose(o);
}
static void load() {
  for (int i = 0; i < 2; i++) liked[i] = TEAM[choice[i]].form;
  FILE *f = fopen((home + "/kept").c_str(), "r"); char l[200], k[20]; int v, r; Tie t; if (!f) return;
  while (fgets(l, sizeof l, f)) if (sscanf(l, "tie%d %d %d %d %d %d %d", &r, &t.a, &t.b, &t.x, &t.y, &t.pa, &t.pb) == 7) { if (r >= 0 && r < 4 && ties[r].size() < (size_t)(8 >> r) && t.a >= 0 && t.a < TEAMS && t.b >= 0 && t.b < TEAMS && t.x < 100 && t.y < 100 && t.x >= -1 && t.y >= -1 && t.pa < 100 && t.pb < 100) ties[r].push_back(t); } else if (sscanf(l, "%19s %d", k, &v) == 2) for (auto &q : KEPT) if (!strcmp(k, q.k) && v >= 0 && v <= q.hi) *q.v = v;
  fclose(f); bool good = cup_team >= 0 && cup_round < 4; for (int q = 0; good && q <= cup_round; q++) good = ties[q].size() == (size_t)(8 >> q); if (good) { good = false; for (auto &t_ : ties[cup_round]) good |= t_.a == cup_team || t_.b == cup_team; } if (!good) cup_team = -1;      // (a file that makes no sense is no cup)
}
static int turn(int v, int by, int n) { return ((v + by) % n + n) % n; }
static void go(Page p, int r = 0) { page = p; row = r; since = now; only = -1; let_go(); }
static double pace(int team, bool person) { return .955 + .018 * TEAM[team].stars + (person ? .01 : 0); }
static bool alike(int a, int b) { auto f = [](int q, int r) { return (q >> r & 255) / 255.; }; return hypot(f(a, 16) - f(b, 16), hypot(f(a, 8) - f(b, 8), f(a, 0) - f(b, 0))) < .5; }
static void starts(int a, int b, bool cup, bool show) {
  demo = show; seat.clear(); if (!show) for (int i = 0; i < 4; i++) if (pad[i].c && side_of[i] >= 0) seat.push_back({i, side_of[i], 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}); bool p[2] = {}; for (auto &s : seat) p[s.team] = true; double q[2] = {pace(a, p[0]), pace(b, p[1])};
  side[0].form = show || !p[0] ? TEAM[a].form : liked[0]; side[1].form = show || !p[1] ? TEAM[b].form : liked[1]; strength = show ? 1 : set_to.strength; fouls_on = set_to.fouls; half_ticks = MINUTES[show ? 1 : set_to.length] * 3000; side[0].kit = 0; side[1].kit = alike(TEAM[a].shirt, TEAM[b].shirt); match(a, b, q, cup);
  halted = again = false; reel = 0; left_over = 0; event = 0; cam_x = CX; cam_y = CY + (show ? 0 : -500); cam_k = 1; cup_match = cup && !show; sign_t = 0;
}
static void title(int r) { go(TITLE, r); int a = rnd(TEAMS), b = (a + 1 + rnd(TEAMS - 1)) % TEAMS; starts(a, b, false, true); music("titlemusic.ogg"); }
static Tie *my_tie() { for (auto &t : ties[cup_round]) if (t.a == cup_team || t.b == cup_team) return &t; return nullptr; }
static void draws_cup(int me) {
  vector<int> n; for (int i = 0; i < TEAMS; i++) if (i != me) n.push_back(i); for (size_t i = n.size(); i > 1; i--) swap(n[i - 1], n[(size_t)rnd((int)i)]); n.resize(CUP - 1); n.insert(n.begin() + rnd(CUP), me); for (auto &t : ties) t.clear(); for (int i = 0; i < CUP; i += 2) ties[0].push_back({n[(size_t)i], n[(size_t)i + 1], -1, -1, -1, -1}); cup_team = me; cup_round = 0; save();
}
static void others() {      // the round's other matches are played by the dice, and the winners meet
  auto &r = ties[cup_round]; for (auto &t : r) if (t.x < 0) { int d = TEAM[t.a].stars - TEAM[t.b].stars; auto g = [](double m) { int n = 0; while (n < 7 && luck(m / (m + 1))) n++; return n; }; t.x = g(1.2 + d * .22); t.y = g(1.2 - d * .22); if (t.x == t.y) { t.pa = 3 + rnd(3); t.pb = t.pa + (luck(.5 - d * .05) ? 1 : -1); } }
  auto wins = [](const Tie &t) { return t.x != t.y ? (t.x > t.y ? t.a : t.b) : t.pa > t.pb ? t.a : t.b; }; if (cup_round < 3) { ties[cup_round + 1].clear(); for (size_t i = 0; i < r.size(); i += 2) ties[cup_round + 1].push_back({wins(r[i]), wins(r[i + 1]), -1, -1, -1, -1}); }
}
static bool lost_cup, won_cup;
static void ended() {      // the last whistle of a match has gone, and someone has pressed a button
  if (!cup_match) { go(TEAMS_, 0); pick = 0; title(0); return; }
  Tie *t = my_tie(); if (!t) { cup_team = -1; title(1); return; } int us = t->a == cup_team ? 0 : 1; (us ? t->y : t->x) = side[0].goals; (us ? t->x : t->y) = side[1].goals; if (outs) (us ? t->pb : t->pa) = side[0].in, (us ? t->pa : t->pb) = side[1].in; bool good = won() == 0; others();
  lost_cup = !good; won_cup = good && cup_round == 3; if (won_cup) cups_won++; if (good && cup_round < 3) cup_round++; starts(rnd(TEAMS / 2), TEAMS / 2 + rnd(TEAMS / 2), false, true); music("titlemusic.ogg"); if (lost_cup || won_cup) { int c = cup_team; cup_team = -1; save(); cup_team = c; } else save(); go(TIES);
}

// ---- what a player has to know while playing ----
static string clock_shown() { double len = length_(), base = half == 1 ? 0 : half == 2 ? 45 : half == 3 ? 90 : 105, part = half > 2 ? 15 : 45, m = base + part * min(1., clock_ / len); int s = (int)(m * 60); return str("%d:%02d", s / 60, s % 60); }
static void flat(double x, double y, double w, double h, Ink c) { box(x, y, w, h, c, c); }
static void stripes(int t, double x, double y, double h) { flat(x, y, 7, h * .62, ink(kit(t, 0))); flat(x, y + h * .62, 7, h * .38, ink(kit(t, 1))); }
static void radar(const Moment &f) {
  double h = 104, w = h * (RI - LE) / (BO - TO), x = W - 12 - w, y = H - 12 - h, k = h / (BO - TO); flat(x - 3, y - 3, w + 6, h + 6, {0, .1f, .03f, .62f}); Ink l = {1, 1, 1, .3f}; flat(x, y + h / 2 - .5, w, 1, l); for (double q : {0., h - 13}) { flat(x + w / 2 - 15, y + (q > 0 ? q : 13), 30, 1, l); }
  for (int i = 0; i < 22; i++) { double u = x + (f.m[i].x / 8. - LE) * k, v = y + (f.m[i].y / 8. - TO) * k; bool led = false; for (auto &s : seat) if (s.man == i) led = true, flat(u - 3, v - 3, 6, 6, HUE[s.pad]); if (!led) flat(u - 1.5, v - 1.5, 3.4, 3.4, ink(kit(i / 11, 0))); } flat(x + (f.bx / 8. - LE) * k - 1.6, y + (f.by / 8. - TO) * k - 1.6, 3.2, 3.2, {1, 1, 1, 1}); flat(x + (f.bx / 8. - LE) * k - .8, y + (f.by / 8. - TO) * k - .8, 1.6, 1.6, {0, 0, 0, 1});
}
static void score(const Moment &f) {
  eye = {0, 0, Z}; const float x = 12, y = 10, w = 236; panel(x, y, w, 26, PANEL, PANEL2); stripes(0, x, y, 26); stripes(1, x + 163, y, 26); flat(x + 63, y, 38, 26, {1, 1, 1, .92f}); radar(f); int n = 0; for (auto &s : seat) if (state == LIVE || state == DEAD) { const Man &m = man[s.man]; double u = 12 + n++ * 92, v = H - 22; flat(u, v, 84, 10, {0, .08f, .03f, .6f}); flat(u + 2, v + 2, 80 * m.wind / 200, 6, m.wind < 60 ? RED : HUE[s.pad]); }
  words(TEAM[side[0].nation].tag, x + 36, y + 4, 1, 1); words(str("%d - %d", side[0].goals, side[1].goals), x + 82, y + 4, 1, 1, {.04f, .1f, .06f, 1}); words(TEAM[side[1].nation].tag, x + 134, y + 4, 1, 1); words(outs ? "Penalties" : clock_shown(), x + 203, y + 4, 1, 1, clock_ >= length_() && !outs ? GOLD : WHITE);
  if (outs) { flush(); for (int t = 0; t < 2; t++) for (int i = 0; i < max(5, side[t].kicks); i++) { Ink c = i >= side[t].kicks ? Ink{1, 1, 1, .25f} : side[t].row[min(11, i)] == 1 ? Ink{.3f, .95f, .4f, 1} : Ink{1, .3f, .25f, 1}; ring(x + 14 + i * 17, y + 40 + t * 17, 3, 6, c); } }
}
static const char *what_now() { static const char *const K[] = {"Kick-off", "Throw-in", "Corner", "Goal kick", "Free kick", "Penalty"}; return K[kind]; }
static void tells(const string &t, Ink c) { float w = words(t, 0, 0, 1, -1) + 28; panel(W / 2 - w / 2, H - 52, w, 28, PANEL, PANEL2); words(t, W / 2, H - 48, 1, 1, c); }
static void over_it() {
  if (cry_t > 0 && !again) { int w = cry == "goal" ? W_GOAL : cry == "foul" ? W_FOUL : cry == "penalty" ? W_PENALTY : W_HALFTIME; double in = min(1., (cry == "goal" ? 230 - cry_t : 170 - cry_t) / 14.); put(sheet, ART[w], W / 2, 120, 0, .55 * (1.6 - .6 * in), {1, 1, 1, (float)min(1., cry_t / 25.)}); flush(); if (cry == "goal" && state == NET && !outs) { string s = TEAM[side[1 - by_team].nation].name; words(scorer >= 0 ? str("%s, number %d", s.c_str(), scorer % 11 + 1) : s + ", an own goal", W / 2, 158, 2, 1); } }
  if (state == DEAD && set_) { Seat *s = nullptr; for (auto &q : seat) if (q.man == taker) s = &q; if (s) { bool pen = kind == PENALTY; tells(str("%s: %s", what_now(), pen ? "aim with the stick, hold B and let go" : kind == THROW ? "aim, A throws, hold X to throw far" : "aim, A passes, hold X or B to kick far"), HUE[s->pad]); } else if (kind == PENALTY) for (auto &q : seat) if (q.team != by_team) { tells("Your keeper dives where you push the stick when the ball is kicked", HUE[q.pad]); break; } }
}
static void figures() {      // half time, full time
  panel(207, 92, 440, 262, PANEL, PANEL2); put(sheet, ART[state == DONE || half == 2 || half == 4 ? W_FULLTIME : W_HALFTIME], W / 2, 60, 0, .5); stripes(0, 227, 106, 30); stripes(1, 620, 106, 30); words(TEAM[side[0].nation].name, 244, 110, 2, 0); words(TEAM[side[1].nation].name, 610, 110, 2, 2); words(str("%d - %d", side[0].goals, side[1].goals), W / 2, 104, 3, 1); if (outs) words(str("%d - %d on penalties", side[0].in, side[1].in), W / 2, 142, 1, 1, GOLD);
  int a = side[0].had + side[1].had; struct { const char *n; string l, r; } q[] = {{"Ball", str("%d%%", a ? side[0].had * 100 / a : 50), str("%d%%", a ? 100 - side[0].had * 100 / a : 50)}, {"Shots", str("%d", side[0].shots), str("%d", side[1].shots)}, {"On goal", str("%d", side[0].on), str("%d", side[1].on)}, {"Corners", str("%d", side[0].corners), str("%d", side[1].corners)}, {"Fouls", str("%d", side[0].fouls), str("%d", side[1].fouls)}};
  float y = 172; for (auto &r : q) { words(r.l, 300, y, 1, 1); words(r.n, W / 2, y, 1, 1, DIM); words(r.r, 554, y, 1, 1); y += 24; }
  string n = state == DONE ? "A  Go on" : half == 1 ? "A  Second half" : half == 2 ? (knock && level() ? "A  Extra time" : "A  Go on") : half == 3 ? "A  Change ends" : level() ? "A  Penalties" : "A  Go on"; if (state == DONE && won() >= 0) words(str("%s win", TEAM[side[won()].nation].name), W / 2, 298, 2, 1, GOLD); words(n, W / 2, 328, 1, 1);
}

// ---- from page to page ----
static const char *const HALT[] = {"Go on", "Who plays for whom", "Give up"};
static bool from_match;
static bool anyone() { for (int i = 0; i < 4; i++) if (pad[i].c && side_of[i] >= 0) return true; return false; }
static void seats_again() { for (int t = 0; t < 2; t++) side[t].person = false; vector<Seat> n; for (int i = 0; i < 4; i++) if (pad[i].c && side_of[i] >= 0) { Seat s = {}; s.pad = i; s.team = side_of[i]; s.man = -1; for (auto &o : seat) if (o.pad == i && o.team == s.team) s.man = o.man; n.push_back(s); side[s.team].person = true; } seat = n; for (auto &s : seat) if (s.man < 0) { s.man = s.team * 11 + 1 + (int)(&s - &seat[0]); change(s); } }
static void match_tick(int ms) {
  double w = ms * (demo ? 1 : 1) / 10. + left_over; int n = (int)w; left_over = w - n;
  for (auto &s : seat) { Pad &p = pad[s.pad]; s.x = p.x; s.y = p.y; unsigned c = p.now; if (c & (BIT(LEFT) | BIT(RIGHT) | BIT(UP) | BIT(DOWN))) s.x = !!(c & BIT(RIGHT)) - !!(c & BIT(LEFT)), s.y = !!(c & BIT(DOWN)) - !!(c & BIT(UP)); s.held = p.now & ~p.asleep; s.tap |= p.tap & ~p.asleep; }
  for (int i = 0; i < n; i++) {
    step(); film[(size_t)(reel++ % (int)film.size())] = now_(1);
    if (state == NET && ready && !outs) { ready = false; if (set_to.replay && !demo && reel > 420) { again = true; again_to = reel - 215; again_at = max(0, reel - 575); let_go(); break; } kickoff(by_team); }
    if (state == PAUSE || state == DONE) { if (demo) { if (t_state > 100) { if (state == DONE) title(row); else next_half(); } } else if (t_state == 40) let_go(); }
  }
  alpha_ = left_over;
}
static void tick(int ms) {
  bool ok = on(A) || on(START), no = on(B) || on(BACK); int ud = on(DOWN) - on(UP), lr = on(RIGHT) - on(LEFT); if (now - since < 200) ok = no = false; if (page != PLAY && (ud || lr) && now - since > 200) snd(N_BEEP, 20, 0, .35);
  if (page != PLAY) match_tick(ms), follow(ms); if (page != PLAY && ok) snd(N_SELECT, 21, 0, .6);
  switch (page) {
  case TITLE: row = turn(row, ud, 5); if (!ok) break; if (row == 4) quit = true; else if (row == 2) go(OPTIONS); else if (row == 3) go(HELP); else { cup_match = row == 1; from_match = false; lost_cup = won_cup = false; int who = 0; for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].tap & (BIT(A) | BIT(START))) who = i; if (!anyone()) side_of[who] = 0; if (cup_match) for (int &s : side_of) if (s == 1) s = -1; if (cup_match && !anyone()) side_of[who] = 0; go(WHO); } break;
  case OPTIONS: { row = turn(row, ud, 7); int by = lr ? lr : on(A) ? 1 : 0; static int *const V[] = {&set_to.length, &set_to.strength, &set_to.fouls, &set_to.replay, &set_to.music, &set_to.sound}; static const int HI[] = {3, 2, 1, 1, 10, 10}; if (by && row < 6) { *V[row] = HI[row] < 10 || on(A) ? turn(*V[row], by, HI[row] + 1) : max(0, min(10, *V[row] + by)); vol_music = set_to.music; vol_sound = set_to.sound; loud(); if (row == 5) snd(N_KICK); } if (no || on(START) || (row == 6 && ok)) save(), go(TITLE, 2); break; }
  case HELP: if (ok || no) go(TITLE, 3); break;
  case WHO:
    for (int i = 0; i < 4; i++) if (pad[i].c) { int by = !!(pad[i].way & BIT(RIGHT)) - !!(pad[i].way & BIT(LEFT)), &s = side_of[i]; if (!by) continue; int at_ = s == 0 ? -1 : s == 1 ? 1 : 0; at_ = max(-1, min(cup_match ? 0 : 1, at_ + by)); s = at_ < 0 ? 0 : at_ > 0 ? 1 : -1; }
    if (no) { if (from_match) go(PLAY), halted = true, row = 1; else go(TITLE, cup_match); } else if (ok && anyone()) { save(); if (from_match) { seats_again(); go(PLAY); halted = true; } else if (cup_match && cup_team >= 0) go(TIES); else { pick = 0; go(TEAMS_); } } break;
  case TEAMS_: { int &c = choice[pick]; if (lr) { do c = turn(c, lr, TEAMS); while (pick && c == choice[0]); liked[pick] = TEAM[c].form; } if (ud) liked[pick] = turn(liked[pick], ud, FORMS); if (no) { if (pick) pick = 0; else go(WHO); } else if (ok) { if (cup_match) { draws_cup(choice[0]); go(TIES); } else if (!pick) { pick = 1; if (choice[0] == choice[1]) choice[1] = turn(choice[1], 1, TEAMS), liked[1] = TEAM[choice[1]].form; let_go(); } else { save(); go(PLAY); starts(choice[0], choice[1], false, false); music("ingame.ogg"); } } break; }
  case TIES:
    if (lost_cup || won_cup) { if (ok || no) { cup_team = -1; lost_cup = won_cup = false; save(); title(1); } break; }
    if (on(X)) { cup_team = -1; save(); pick = 0; go(TEAMS_); } else if (no) go(WHO); else if (ok) { Tie *t = my_tie(); if (!t) { cup_team = -1; go(TITLE, 1); break; } int foe = t->a == cup_team ? t->b : t->a; go(PLAY); starts(cup_team, foe, true, false); music("ingame.ogg"); } break;
  case PLAY:
    if (halted) { row = turn(row, ud, 3); if (on(B) || on(START) || (ok && row == 0)) { bool all = true; for (auto &s : seat) all &= pad[s.pad].c != nullptr; if (!all) { for (int i = 0; i < 4; i++) if (!pad[i].c) side_of[i] = -1; if (!anyone()) for (int i = 0; i < 4; i++) if (pad[i].c && pad[i].tap) side_of[i] = seat.empty() ? 0 : seat[0].team; seats_again(); } halted = false; Mix_ResumeMusic(); let_go(); } else if (ok && row == 1) { from_match = true; go(WHO); } else if (ok) { halted = false; Mix_ResumeMusic(); save(); title(cup_match); } break; }
    if (again) { again_at += ms / 10. * .5; bool skip = false; for (auto &p : pad) skip |= p.c && p.tap & (BIT(A) | BIT(B) | BIT(START)); if (again_at >= again_to || (skip && now - since > 400)) { again = false; since = now; kickoff(by_team); let_go(); } break; }
    { bool halt = false; for (auto &s : seat) if (!pad[s.pad].c || (pad[s.pad].tap & ~pad[s.pad].asleep & BIT(START) && state != PAUSE && state != DONE)) halt = true; if (halt) { halted = true; row = 0; since = now; gone = false; Mix_PauseMusic(); let_go(); break; } }
    if ((state == PAUSE || state == DONE) && t_state > 60 && ok) { if (state == PAUSE) { next_half(); let_go(); if (state != DONE) break; } else { ended(); break; } }
    match_tick(ms); follow(ms); break;
  }
}

// ---- how the pages look ----
static void hint(const string &s) { panel(0, H - 26, W, 26, {.02f, .06f, .04f, .9f}, {.02f, .06f, .04f, .9f}); words(s, W / 2, H - 22, 1, 1); }
static void head(const string &s) { eye = {0, 0, Z}; dim(.45f, .01f, .05f, .03f); words(s, W / 2, 20, 3, 1); }
static void chosen(double x, double y, double w, double h) { box(x, y, w, h, ROW, ROW2); }
static void stands(int t, int team, double x, double y, double k) { const Team &a = TEAM[team]; bool two = t && alike(TEAM[choice[0]].shirt, TEAM[choice[1]].shirt); put(sheet, ART[MAN[CLIP[1].at + (int)(now / 40 % 10)][6]], x, y, 0, 2 * k); body(x, y, 0, 1, (int)(now / 40 % 10), two ? a.shirt2 : a.shirt, two ? a.shorts2 : a.shorts, two ? a.shirt2 : a.socks, SKINS[team % 4 == 0 ? 0 : team % 3], HAIRS[0], k); }
static void stars(double x, double y, int n) { for (int i = 0; i < 5; i++) { Ink c = i < n ? GOLD : Ink{1, 1, 1, .2f}; double u = x + i * 18; for (int k = 0; k < 5; k++) { double a = -PI / 2 + k * PI * .4, r = 7.5, q = 3; four(u, y, u + cos(a - PI * .2) * q, y + sin(a - PI * .2) * q, u + cos(a + PI * .2) * q, y + sin(a + PI * .2) * q, u + cos(a) * r, y + sin(a) * r, c, c); } } }
static void menu(const char *const *m, int n, float x, float y, float w) { for (int i = 0; i < n; i++) { if (i == row) chosen(x - 14, y + i * 36 - 4, w, 32); words(m[i], x, y + i * 36.f, 2, 0, i == row ? WHITE : Ink{.86f, .9f, .86f, 1}); } }
static void cup_page() {
  static const char *const R_[] = {"The last sixteen", "Quarter-finals", "Semi-finals", "The final"}; head(won_cup ? "You have won the cup!" : lost_cup ? "Out of the cup" : R_[cup_round]); int last = won_cup || lost_cup ? cup_round : cup_round;
  for (int r = 0; r <= 3; r++) for (size_t i = 0; i < (size_t)(8 >> r); i++) {
    float w = 188, x = 24 + r * 206.f, h = 336.f / (float)(8 >> r), y = 72 + h * ((float)i + .5f) - 18; bool there = r <= last + (lost_cup && r <= 3 ? 1 : 0) && i < ties[r].size(); const Tie *t = there ? &ties[r][i] : nullptr; bool me = t && (t->a == cup_team || t->b == cup_team); box(x, y, w, 36, me ? ROW : PANEL, me ? ROW2 : PANEL2); if (!t) continue;
    for (int k = 0; k < 2; k++) { int n = k ? t->b : t->a; bool win = t->x >= 0 && (t->x != t->y ? (k ? t->y > t->x : t->x > t->y) : k ? t->pb > t->pa : t->pa > t->pb); flat(x + 5, y + 4 + k * 16, 9, 12, ink(TEAM[n].shirt)); words(TEAM[n].name, x + 20, y + 2 + k * 16, 0, 0, n == cup_team ? GOLD : t->x < 0 || win ? WHITE : DIM); if (t->x >= 0) words(t->pa >= 0 ? str("%d (%d)", k ? t->y : t->x, k ? t->pb : t->pa) : str("%d", k ? t->y : t->x), x + w - 7, y + 2 + k * 16, 0, 2, win ? WHITE : DIM); }
  }
  if (won_cup) { for (int i = 0; i < 40; i++) { double a = i * 2.4 + now * .0004, y = fmod(now * .05 + i * 37, H + 40.) - 20; box(W / 2 + cos(a) * (60 + i * 9), y, 5, 8, HUE[i % 4], HUE[(i + 1) % 4]); } words(str("Cups won: %d", cups_won), W / 2, 418, 2, 1, GOLD); hint("A  To the title"); } else hint(lost_cup ? "A  To the title" : "A  Play the next match      X  A new cup      B  Back");
}
static void draw() {
  const Moment f = again ? film[(size_t)((int)again_at % (int)film.size())] : now_(alpha_); SDL_SetRenderDrawColor(R, 22, 24, 30, 255); SDL_RenderClear(R);
  if (again) where(1.35, f.bx / 8. , f.by / 8. - 10); looks_at(f, page == PLAY && !again && state != PAUSE && state != DONE); words_on_boards(); flush();
  switch (page) {
  case TITLE: { eye = {0, 0, Z}; dim(.38f, .01f, .05f, .03f); put(sheet, ART[W_TUXFOOTBALL], W / 2, 84, 0, .85); const char *const M[] = {"Friendly match", cup_team >= 0 ? "The cup: go on" : "The cup", "Options", "How to play", "Leave"}; panel(287, 156, 280, 200, PANEL, PANEL2); menu(M, 5, 317, 170, 252); words("By Jason Wood and Christoph Brill. Free software: GPL 2 or later.", W / 2, 458, 0, 1); break; }
  case OPTIONS: {
    head("Options"); panel(177, 84, 500, 288, PANEL, PANEL2); static const char *const M[] = {"Length of a match", "The machine plays", "Fouls", "Goals seen again", "Music", "Sounds", "Back"}, *const S[] = {"gently", "well", "very well"}; menu(M, 7, 207, 102, 452); string v[] = {str("%d minutes", MINUTES[set_to.length]), S[set_to.strength], set_to.fouls ? "whistled" : "never", set_to.replay ? "yes" : "no", str("%d", set_to.music), str("%d", set_to.sound), ""}; for (int i = 0; i < 7; i++) words(v[i], 632, 102 + i * 36.f, 2, 2, i == row ? GOLD : WHITE); hint("Left and right change it      B  Back"); break; }
  case HELP: {
    head("How to play"); panel(47, 70, 760, 372, PANEL, PANEL2); static const char *const L[][3] = {{"", "With the ball", "Without it"}, {"Stick, cross", "Run", "Run"}, {"A", "Pass to whom you look at", "Go for the ball; far from it: the next man"}, {"B", "Hold and let go: shoot", "Slide; when a ball comes: shoot or head it"}, {"X", "Hold and let go: a long high ball", "Slide; when a ball comes: play it on high"}, {"Y", "A pass into the run of a man ahead", "The same, when a ball comes"}, {"RT, LT", "Sprint, as long as the breath lasts", "Sprint"}, {"LB, RB", "", "The next man"}, {"START", "Halt; also: who plays for whom", ""}};
    for (int i = 0; i < 9; i++) { words(L[i][0], 72, 84 + i * 27.f, 1, 0, GOLD); words(L[i][1], 172, 84 + i * 27.f, 1, 0, i ? WHITE : GOLD); words(L[i][2], 458, 84 + i * 27.f, 1, 0, i ? WHITE : GOLD); }
    words("The stick bends a shot while it flies, and picks its corner before. Near the wing X is a cross into the area.", W / 2, 342, 1, 1, DIM); words("At a penalty your keeper dives to where you push the stick. A slide that meets the man and not the ball is a foul.", W / 2, 364, 1, 1, DIM); words("The ring under a man says whose he is; the thin one, who gets your pass.", W / 2, 386, 1, 1, DIM); words("One to four can play: with each other, against each other, against the machine.", W / 2, 408, 1, 1, DIM); hint("A  Back"); break; }
  case WHO: {
    head("Who plays for whom"); static const char *const N[] = {"Left", "Watching", "Right"}; for (int c = 0; c < (cup_match ? 2 : 3); c++) { panel(cup_match ? 197 + c * 235 : 62 + c * 250, 84, 230, 320, PANEL, PANEL2); words(from_match && c != 1 ? TEAM[side[c / 2].nation].name : cup_match && !c ? "Your team" : N[c], (cup_match ? 312 + c * 235 : 177 + c * 250.f), 98, 2, 1, c == 1 ? DIM : WHITE); }
    for (int i = 0; i < 4; i++) { int c = side_of[i] == 0 ? 0 : side_of[i] == 1 ? 2 : 1; float x = cup_match ? 312 + min(c, 1) * 235.f : 177 + c * 250.f, y = 142 + i * 62.f; if (!pad[i].c) { if (!i || pad[i - 1].c) words("Switch on another pad to play too", W / 2, 372, 0, 1, DIM); continue; } Ink k = HUE[i]; if (c == 1) k.a = .45f; flat(x - 84, y, 168, 46, k); words(str("Pad %d", i + 1), x, y + 11, 2, 1, {.03f, .08f, .05f, 1}); if (c != 0) words("<", x - 74, y + 11, 2, 0, {.03f, .08f, .05f, 1}); if (c != (cup_match ? 1 : 2)) words(">", x + 74, y + 11, 2, 2, {.03f, .08f, .05f, 1}); }
    hint(anyone() ? "Left and right: each with their own pad      A  Go on      B  Back" : "Someone must play: left or right"); break; }
  case TEAMS_: {
    head(cup_match ? "Your team for the cup" : pick ? "The team on the right" : "The team on the left"); for (int t = 0; t < (cup_match ? 1 : 2); t++) { double x = cup_match ? 257 : t ? 447 : 67; const Team &a = TEAM[choice[t]]; bool me = t == pick; box(x, 84, 340, 330, me ? Ink{.08f, .3f, .15f, .93f} : PANEL, me ? Ink{.06f, .2f, .11f, .93f} : PANEL2); stands(t, choice[t], x + 170, 290, 3.1); stars(x + 134, 332, a.stars); words(a.name, (float)x + 170, 98, 3, 1, me ? WHITE : DIM); bool p = false; for (int i = 0; i < 4; i++) p |= pad[i].c && side_of[i] == t; const int *q = FORM[p ? liked[t] : a.form]; words(str("%d-%d-%d", q[0], q[1], q[2]), (float)x + 170, 350, 2, 1); words(p ? "Up and down: how they line up" : "Played by the machine", (float)x + 170, 382, 0, 1, DIM); if (me) words("<", (float)x + 22, 220, 3, 0), words(">", (float)x + 318, 220, 3, 2); }
    hint(pick || cup_match ? "Left and right: the team      A  Go on      B  Back" : "Left and right: the team      A  Now the other one      B  Back"); break; }
  case TIES: cup_page(); break;
  case PLAY:
    eye = {0, 0, Z}; if (!again) score(f), over_it(); else { flat(0, 0, W, 34, {0, 0, 0, 1}); flat(0, H - 34, W, 34, {0, 0, 0, 1}); words("Seen again", 20, 7, 1, 0, now / 500 & 1 ? WHITE : DIM); words("A  Go on", W - 20, H - 27, 1, 2); }
    if ((state == PAUSE || state == DONE) && t_state > 40) figures(); if (halted) { dim(.5f, .01f, .05f, .03f); panel(267, 130, 320, 190, PANEL, PANEL2); words("Halt", W / 2, 142, 3, 1); menu(HALT, 3, 297, 196, 292); bool all = true; for (auto &s : seat) all &= pad[s.pad].c != nullptr; if (!all) words("A pad has gone", W / 2, 336, 1, 1, GOLD); hint("A  Choose      B  Back to the match"); } break;
  }
  flush();
}
