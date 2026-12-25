/* game.h: the land, who lives on it and what flies about: the original's rules (src/program.cpp, src/game), its numbers unchanged where nothing is said */
enum { STRENGTH, AGILITY, VITALITY, UNSTOPPABLE, POISON, CALIBRE, TELEKINESIS, NIGHT, LOOTING, WIDE, MAGNETO, TALENTS };      // what a point can be spent on
enum { PEN, VITA, AGIL, STRE, FREEZE, SHIELD, BONUSES };
enum { BULLET, LASER, ROCKET, FLAMES, THROWN };
static const struct Gun { const char *name; int type, shell, clip; double damage; int delay, reload, range; double speed, force; int once; double dx, dy; } GUN[8] = {
  {"AK-47", BULLET, 1, 30, 1, 200, 2900, 1500, 3, 4, 1, 50, -7}, {"flamethrower", FLAMES, 0, 80, .005, 50, 2000, 500, 1, 0, 1, 45, 10}, {"laser", LASER, 0, 5, 1.5, 500, 1500, 1500, 0, 0, 1, 40, -3}, {"M-32", ROCKET, 1, 6, 5, 1000, 4000, 1600, 2, 4, 1, 50, -12},
  {"Remington 870", BULLET, 1, 8, .25, 1000, 2300, 1000, 3, 7, 16, 50, -8}, {"sawed-off shotgun", BULLET, 1, 10, .25, 900, 2200, 700, 3, 16, 16, 42, -10}, {"UZI", BULLET, 1, 40, .28, 100, 2000, 1000, 3, 2, 1, 35, -7}, {"PM", BULLET, 1, 8, .9, 600, 2000, 1500, 2.8, 0, 1, 55, 0}};
enum { PM = 7 };
static const struct Kind { const char *name; double str, agi, vit; int walk, rest, go, gon, die, dien, growl, growls; } KIND[3] = {
  {"runner", 1, .6, 1, 0, 0, RUNNER_WALK, RUNNER_WALK_N, RUNNER_DEATH, RUNNER_DEATH_N, GROWL, 1}, {"spider", 1.7, 1, .7, 4000, 2000, SPIDER_WALK, SPIDER_WALK_N, SPIDER_DEATH, SPIDER_DEATH_N, GROWL + 1, 3}, {"zombie", 1.1, .3, 2.5, 10000, 3000, ZOMBIE_WALK, ZOMBIE_WALK_N, ZOMBIE_DEATH, ZOMBIE_DEATH_N, GROWL + 4, 1}};

struct Life {      // what a monster and a heroine have in common
  double x = 0, y = 0, ang = 0, speed = 0, scale = 1, str = 1, agi = 1, vit = 1, bs = 1, ba = 1, bv = 1, health = 0, rolled = 0, struck = -1e9, since = 0; Ink ink; int frame = 0, level = 1; bool walking = false;
  double S() const { return str * bs; } double G() const { return agi * ba; } double V() const { return vit * bv; }
  double most() const { return V() + S() > .6 ? (4 * V() + S()) / (S() + V() + 3) : .2; }
  double evade() const { return max(0., (G() + S() - 2) / (G() + S() + 2)); }
  double blow() const { return S() / (S() + 6); }
  double pause() const { return (1 - (G() - 1) / 2) * 1000; }
  double fastest() const { return 1.5 * G() / (G() + 7.5); }
  double heals() const { return V() > 1 ? (V() - 1) * .000006 : 0; }
  void heal(double v) { health = max(0., min(most(), health + v)); }
};
struct Mob : Life { int kind = 0, owner = -1, prey = -1, frozen = 0; double walk = 0, rest = 0, tx = 0, ty = 0, bleeds = 0, bled = 0; bool poisoned = false, burning = false, dying = false, dead = false; };
struct Shell { double x, y, ang, rolled; int frame; };
enum { ALIVE, FALLING, DOWN_ };
struct Hero : Life {
  int hue = 0, by = 0, state = ALIVE, points = 0, xp = 0, last = 0, next = 200, kills = 0, grenades = 2, teleports = 1, gun = PM, ammo = 8, falls = 0; double arm = 0, tx = 0, ty = 0, stick = 0, reach = 300, idle = 0, delay = 0, reload = 0, wild = 0, bonus[BONUSES] = {}, down = 0, mind = 0, msg_t = 0;
  bool talent[TALENTS] = {}, lamp = false, lamp_by = false, laser = false, jumps = false; vector<Shell> shells; string msg, info; unsigned held = 0;
};
struct Shot { int type = BULLET, owner = 0, frame = 0; double x = 0, y = 0, px = 0, py = 0, sx = 0, sy = 0, dx = 0, dy = 0, ang = 0, speed = 0, damage = 0, range = 0, most = 0, alpha = 1, tx = 0, ty = 0, far = 0, scale = 0, rolled = 0, warm = 0; bool active = true, gone = false, boom = false, poison = false, big = false, pen = false; };
enum { L_MEDI, L_GRENADE, L_FREEZE, L_NUKE, L_PEN, L_VITA, L_STRE, L_AGIL, L_TELE, L_SHIELD, L_GUN };
struct Loot { int kind = 0, gun = 0; double x = 0, y = 0, scale = .4, ang = 0, dir = 1, time = 15000, value = 0; Ink ink; };
struct Speck { int art; float x, y, vx, vy, scale, ds, ang, da; Ink ink; float dr, dg, db, fade; };
struct Stain { int art; float x, y, ang, scale; Ink ink; };

static enum Mode { SURVIVAL, WAVES } mode; static vector<Mob> mob; static vector<Hero> hero; static vector<Shot> shot; static vector<Loot> loot; static vector<Speck> speck; static vector<Stain> stain;
static double hard, played, tod, area, news_t; static bool lost; static int wave, soil; static string news;
static SDL_Texture *tile[8][8];

// ---- the ground: what falls on it stays on it ----
static void print(const vector<Stain> &s, Sheet &from, bool all) {      // into the tiles it touches; all: every tile, from the bare soil on
  int n = (int)(area * 2 / TILE); auto o = eye; int l = lights; lights = 0; auto reach_ = [](const Stain &q) { return 91 * q.scale; };
  for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
    float x = (float)(i * TILE - area), y = (float)(j * TILE - area); bool any = all; for (auto &q : s) if (any) break; else any = q.x + reach_(q) > x && q.x - reach_(q) < x + TILE && q.y + reach_(q) > y && q.y - reach_(q) < y + TILE;
    if (!any || !tile[i][j]) continue;
    flush(); SDL_SetRenderTarget(R, tile[i][j]); eye = {-x, -y, 1};
    if (all) { use(ground); SDL_Rect f = {soil * 256, 0, 256, 256}; for (int k = 0; k < 4; k++) { SDL_Rect d = {(k & 1) * 256, (k >> 1) * 256, 256, 256}; SDL_RenderCopy(R, ground.t, &f, &d); } }
    for (auto &q : s) if (q.x + reach_(q) > x && q.x - reach_(q) < x + TILE && q.y + reach_(q) > y && q.y - reach_(q) < y + TILE) {
      if (all) { int c = q.art; use(ground); quad({(float)(c % 8 * 128) + 1, (float)(256 + c / 8 * 128) + 1, 126, 126}, -63, -63, q.x, q.y, q.ang, q.scale, q.ink, false); } else { use(from); put(q.art, q.x, q.y, q.ang, q.scale, q.ink); }
    }
    flush();
  }
  SDL_SetRenderTarget(R, nullptr); eye = o; lights = l;
}
static void settle() {      // with every fourth picture: the oldest stain, and all that lie on the same tiles; the others are drawn over the ground until their turn comes
  static int n; if (stain.empty() || ++n & 3) return;
  auto on_ = [](const Stain &s, int *q) { float r = 91 * s.scale; q[0] = (int)floorf((float)(s.x - r + area) / TILE); q[1] = (int)floorf((float)(s.x + r + area) / TILE); q[2] = (int)floorf((float)(s.y - r + area) / TILE); q[3] = (int)floorf((float)(s.y + r + area) / TILE); };
  int o[4], q[4]; on_(stain[0], o); static vector<Stain> now_, rest; now_.clear(); rest.clear(); for (auto &s : stain) { on_(s, q); (q[0] >= o[0] && q[1] <= o[1] && q[2] >= o[2] && q[3] <= o[3] ? now_ : rest).push_back(s); } print(now_, sheet, false); stain.swap(rest);
}
static void land() {
  soil = rnd(4); int n = (int)(area * 2 / TILE); vector<Stain> s;
  for (int i = 0; i < 8; i++) for (int j = 0; j < 8; j++) { if (tile[i][j] && (i >= n || j >= n)) SDL_DestroyTexture(tile[i][j]), tile[i][j] = nullptr; if (!tile[i][j] && i < n && j < n) { tile[i][j] = SDL_CreateTexture(R, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, TILE, TILE); if (tile[i][j]) SDL_SetTextureBlendMode(tile[i][j], SDL_BLENDMODE_NONE); } }
  for (int k = 0; k < SPLAT[soil][1]; k++) for (int i = 0; i < area / 4; i++) s.push_back({SPLAT[soil][0] + k, (float)(frac() * area * 2 - area), (float)(frac() * area * 2 - area), (float)rnd(360), 1, {1, 1, 1, 1 - (float)rnd(50) / 100}});
  print(s, ground, true);
}
static void blood(double x, double y, double ang, double scale, bool poison) {
  float hi = 1 - rnd(200) / 1000.f, lo = rnd(200) / 1000.f; if (stain.size() < 400) stain.push_back({BLOOD + rnd(3), (float)x, (float)y, (float)ang, (float)scale, poison ? Ink{lo, hi, lo, 1} : Ink{hi, lo, lo, 1}});
}

// ---- what flies about ----
static void puff(int art, double x, double y, double vx, double vy, double scale, Ink c, double fade, double ds = 0, double da = 0, double dr = 0, double dg = 0) { if (speck.size() < 2600) speck.push_back({art, (float)x, (float)y, (float)vx, (float)vy, (float)scale, (float)ds, 0, (float)da, c, (float)dr, (float)dg, 0, (float)fade}); }
static double cent(int n) { return rnd(n) / 100.; }
static void blast(bool nuclear, double x, double y, int range) {
  for (int j = 0; j < 3; j++) {
    for (int i = 0; i < 15; i++) puff(I_EXPL_1, x + rnd(range) - range * .5, y + rnd(range) - range * .5, (rnd(100) - 50) / 1000., (rnd(100) - 50) / 1000., (double)rnd((int)(range * .8)) / range + .2, {(float)cent(30) + .3f, (float)cent(30), 0, (float)cent(50) + .2f}, -.0003, .0001, (rnd(20) - 10) / 100., -.0001, -.0001);
    for (int i = 0; i < 10; i++) puff(I_EXPL_0, x + rnd((int)(range * .6)) - range * .3, y + rnd((int)(range * .6)) - range * .3, (rnd(250) - 125) / 1000., (rnd(250) - 125) / 1000., (double)rnd((int)(range * .4)) / range, {1, 1, .6f, (float)cent(40) + .6f}, -.001, -.0002);
  }
  if (nuclear) puff(I_EXPL_0, x, y, 0, 0, range * .02, {.8f, 1, .6f, .8f}, -.0002, -.0002); else puff(I_EXPL_0, x, y, 0, 0, range * .01, {1, 1, .8f, .5f}, -.0003);
}
static void spray(double x, double y, double ang, double scale, bool poison) {      // somebody bursts
  for (int k = 0; k < 6; k++) { double a = (ang - (45 + rnd(90))) * PI / 180, d = rnd(200); blood(x - d * cos(a), y - d * sin(a), rnd(360), scale, poison); }
  for (int k = 0; k < 12; k++) { double a = (ang - (45 + rnd(90))) * PI / 180, s = max(.05, cent(150) * scale); float c = 1 - rnd(200) / 1000.f; puff(BLOOD + rnd(3), x, y, -cos(a) / s * .2, -sin(a) / s * .2, s, poison ? Ink{0, c, 0, 1} : Ink{c, 0, 0, 1}, -.0015 / s); speck.empty() ? void() : void(speck.back().ang = (float)rnd(360)); }
}

// ---- monsters ----
static int living() { int n = 0; for (auto &h : hero) n += h.state == ALIVE; return n; }
static double level_() { double s = 0; int n = 0; for (auto &h : hero) if (h.state == ALIVE) s += h.level, n++; return n ? s / n : 1; }      // the level the monsters go by: the original's one player's; here that of all who stand
static void spawn(double x, double y, double r, double base, int lvl) {
  if (mob.size() >= 340) return;
  Mob m; m.kind = rnd(3); const Kind &k = KIND[m.kind]; double t = k.str + k.agi + k.vit, a = frac() * 2 * PI; m.level = lvl; m.str = k.str + .03 * lvl * k.str / t; m.agi = k.agi + .03 * lvl * k.agi / t; m.vit = k.vit + .03 * lvl * k.vit / t;
  if (rnd(100) > 95) m.str *= 2, m.ink = {.2f, .7f, .2f, 1}; else if (rnd(100) > 95) m.agi *= 1.8, m.ink = {.3f, .4f, .7f, 1}; else if (rnd(100) > 95) m.vit *= 2, m.ink = {1, .2f, .2f, 1}; else m.ink = {.8f, .7f, .4f, 1};
  m.scale = pow(lvl / max(1., base), .2); m.health = m.most(); if (k.walk) m.walk = rnd(k.walk); m.x = x + r * cos(a); m.y = y + r * sin(a); m.ang = rnd(360); m.frame = rnd(k.gon);
  if (!hero.empty()) { const Hero &h = hero[(size_t)rnd((int)hero.size())]; m.tx = h.x; m.ty = h.y; }
  mob.push_back(m);
}
static void say(Hero &h, const string &s) { h.msg = s; h.msg_t = 3000; }
static void tell(const string &s) { news = s; news_t = 3500; }
static void drop(double x, double y, double chance, bool gun) {
  Loot l; l.x = max(-area + 40, min(area - 40, x)); l.y = max(-area + 40, min(area - 40, y)); auto is = [&](int k, Ink c = {}) { l.kind = k; l.ink = c; };
  if (gun || luck(chance * 2.5)) is(L_GUN), l.gun = rnd(PM), l.scale = 1;
  else if (luck(chance * 5)) is(L_MEDI, {.2f, 1, .2f}), l.value = .1, l.scale = .3; else if (luck(chance * 2.5)) is(L_MEDI, {.4f, .4f, 1}), l.value = .2; else if (luck(chance)) is(L_MEDI, {1, .2f, .2f}), l.value = .6, l.scale = .5;
  else if (luck(chance * 2)) is(L_GRENADE); else if (luck(chance * 2)) is(L_FREEZE); else if (luck(chance * 2)) is(L_NUKE); else if (luck(chance * 2)) is(L_PEN);
  else if (luck(chance * 2)) is(L_VITA, {.2f, 1, .2f}); else if (luck(chance * 2)) is(L_STRE, {1, .2f, .2f}); else if (luck(chance * 2)) is(L_AGIL, {.2f, .2f, 1}); else if (luck(chance * 2)) is(L_TELE); else if (luck(chance * 2)) is(L_SHIELD); else return;
  loot.push_back(l);
}
static void won(Mob &m) {      // it is dead: whoever hurt it last has the points for it, whatever it died of (the original forgets those that burn, bleed or burst)
  if (m.owner < 0 || m.owner >= (int)hero.size()) return;
  Hero &h = hero[(size_t)m.owner]; drop(m.x, m.y, .01 * (h.talent[LOOTING] ? 2 : 1) * (h.gun == PM ? 4 : 1), h.kills == 0); if (h.state != ALIVE) return;
  h.kills++; int xp = (int)((1.5 + tod * .5) * (m.S() + m.G() + m.V()) * 3); h.xp += xp; for (auto &o : hero) if (&o != &h && o.state == ALIVE) o.xp += xp / 3;      // a third of it for each who stands by
}
static void hit(Mob &m, double damage, int by, bool poison, bool stop) {
  if (m.dying || m.dead) return;
  m.heal(-damage); m.owner = by; m.since = 0; m.bleeds += damage * 5; m.poisoned |= poison; if (stop) m.speed = 0; m.ang += (rnd(50) - 25) * damage; if (m.rest > 0) m.rest = 1;
  const Kind &k = KIND[m.kind]; snd(k.growl + rnd(k.growls), 12 + rnd(3), m.x); if (m.health <= 0) m.dying = true, m.frame = 0, m.rolled = 0, won(m);
}
static void blows(Hero &h, double damage, bool burst = false) {      // a heroine is hurt
  if (h.state != ALIVE) return;
  h.since = 0; if (h.bonus[SHIELD] > 0) return;
  h.heal(-damage); h.ink = {1, 0, 0, 1}; if (!h.talent[UNSTOPPABLE]) h.speed = 0;
  if (h.health <= 0) { h.state = burst ? DOWN_ : FALLING; h.frame = 0; h.rolled = 0; h.falls++; h.down = 10000 + 10000 * h.falls; h.shells.clear(); h.lamp = h.jumps = false; h.msg = h.info = ""; for (double &b : h.bonus) b = 0; snd(KILLED, 18, h.x); if (Mix_Playing(8 + h.hue)) Mix_HaltChannel(8 + h.hue); }
  else if (!Mix_Playing(8 + h.hue)) snd(HURT + min(2, (int)((h.health - .001) / h.most() * 3)), 8 + h.hue, h.x);
}
static void explode(double x, double y, double damage, double range, int by) {
  for (auto &m : mob) if (!m.dead) {
    double d = dist(x, y, m.x, m.y) - .3 * m.scale * 128; if (d >= range) continue;
    m.heal(-(range - d) / range * damage); if (!m.dying) m.owner = by; spray(m.x, m.y, angle(m.x, m.y, x, y), m.scale, m.poisoned); if (m.health <= 0) { if (!m.dying) won(m); m.dead = true; }
  }
  if (set.friends) for (auto &h : hero) if (h.state == ALIVE) { double d = dist(x, y, h.x, h.y) - .28 * 128; if (d < range) blows(h, (range - d) / range * damage, true), spray(h.x, h.y, angle(h.x, h.y, x, y), 1, false); }
}
static void glide(Life &l, double dt) { double a = (l.ang + 90) * PI / 180; l.x -= cos(a) * l.speed * dt; l.y -= sin(a) * l.speed * dt; }
static void rolls(Life &l, int n, bool on_, double dt) { l.rolled += dt; if (l.rolled > 40) { l.rolled = fmod(l.rolled, 40); l.frame = ((l.frame + (on_ ? 1 : -1)) % n + n) % n; } }
static bool meets(double x, double y, double u, double v, double cx, double cy, double r, double &t) {      // does the way from x, y to u, v meet the circle, and how far along
  double dx = u - x, dy = v - y, fx = x - cx, fy = y - cy, a = dx * dx + dy * dy, b = 2 * (fx * dx + fy * dy), c = fx * fx + fy * fy - r * r; if (c <= 0) { t = 0; return true; }
  double q = b * b - 4 * a * c; if (q < 0 || a <= 0) return false; t = (-b - sqrt(q)) / (2 * a); return t >= 0 && t <= 1;
}
static void think(Mob &m, double dt) {
  const Kind &k = KIND[m.kind]; double f = dt / 16.67;
  if (m.bleeds > 0) { m.bled += dt; if (m.bled > 600 && !m.frozen) m.bled = 0, m.bleeds--, blood(m.x, m.y, m.ang, rnd(10) / 50. + .1, m.poisoned); }
  if (m.burning) for (int n = (int)(3 * f + frac()); n > 0; n--) puff(I_EXPL_0, m.x + rnd(50) - 25, m.y + rnd(50) - 25, 0, -(rnd(400) - 150) / 1000., cent(45) * m.scale, {1, (float)cent(50) + .4f, .3f, .7f}, -.002);
  if (m.prey >= 0) { Hero &h = hero[(size_t)m.prey]; if (h.state != ALIVE || dist(m.x, m.y, h.x, h.y) > 800) m.prey = -1; }
  double near_ = m.prey < 0 ? 800 : dist(m.x, m.y, hero[(size_t)m.prey].x, hero[(size_t)m.prey].y) * .7; for (size_t i = 0; i < hero.size(); i++) if (hero[i].state == ALIVE) { double d = dist(m.x, m.y, hero[i].x, hero[i].y); if (d < near_) near_ = d, m.prey = (int)i; }
  if (m.prey < 0) { if (dist(m.x, m.y, m.tx, m.ty) < 128 * m.scale * .3 * 5) m.tx = frac() * area * 2 - area, m.ty = frac() * area * 2 - area; }
  else {
    Hero &h = hero[(size_t)m.prey]; double d = dist(m.x, m.y, h.x, h.y); m.tx = h.x; m.ty = h.y; if (d >= 400 && h.speed > 0 && m.speed > 0) { double a = (h.ang + 90) * PI / 180, q = d / 2 / m.speed * h.speed; m.tx -= cos(a) * q; m.ty -= sin(a) * q; }      // from afar it cuts off the way
    if (d < .3 * m.scale * 128 + .28 * 128) {
      if (!m.frozen && played - m.struck > m.pause()) { m.struck = played; if (rnd(100) > h.evade() * 100) blows(h, m.blow()); }
      if (h.state == ALIVE && played - h.struck > h.pause()) { h.struck = played; if (rnd(100) > m.evade() * 100) hit(m, h.blow(), m.prey, false, true); }
      m.speed = 0; return;
    }
  }
  if (m.frozen) return;
  if (m.rest <= 0) { m.walking = true; m.speed = min(m.fastest(), m.speed + .0004 * dt); m.ang = turned(m.ang, angle(m.x, m.y, m.tx, m.ty), m.fastest() * dt); } if (m.speed > m.fastest() / 4) rolls(m, k.gon, true, dt);
}
static void lives(Mob &m, double dt) {
  const Kind &k = KIND[m.kind]; double f = dt / 16.67;
  if (m.frozen > 0) m.frozen = max(0, m.frozen - (int)(dt + .5));
  if (m.dying) { m.rolled += dt; if (m.rolled > 40) { m.rolled -= 40; if (++m.frame >= k.dien - 1) { m.dead = true; if (fabs(m.x) < area && fabs(m.y) < area) stain.push_back({k.die + k.dien - 1, (float)m.x, (float)m.y, (float)m.ang, (float)m.scale, m.ink}); } } return; }
  if (!m.frozen) {
    m.heal(m.heals() * dt); if (m.poisoned) m.heal(-.0004 * dt);
    if (m.burning) { float q = (float)(.02 / m.most() * f); m.ink.r = max(0.f, m.ink.r - q); m.ink.g = max(0.f, m.ink.g - q); m.ink.b = max(0.f, m.ink.b - q); m.heal(-.0005 * dt); }
    if (!m.walking) m.speed = max(0., m.speed - .0004 * dt); m.walking = false; glide(m, dt); if (m.health <= 0) { m.dying = true; m.frame = 0; m.rolled = 0; won(m); return; }
  }
  if (m.walk > 0) { m.walk -= dt; if (m.walk <= 0) m.walk = 0, m.rest = k.rest; } if (m.rest > 0) { m.rest -= dt; if (m.rest <= 0) m.walk = k.walk, m.rest = 0; }
}

// ---- heroines ----
static void arms(Hero &h, int gun) { h.gun = gun; h.ammo = GUN[gun].clip; h.delay = h.reload = h.wild = 0; }
static void reloads(Hero &h) { if (h.reload > 0 || h.ammo == GUN[h.gun].clip) return; snd(RELOAD + h.gun, 4 + h.hue, h.x); h.reload = GUN[h.gun].reload / h.G(); h.wild = 0; }
static void fire(Hero &h) {
  const Gun &g = GUN[h.gun]; if (h.ammo < 1) { if (set.reload) reloads(h); return; } if (h.reload > 0 || h.delay > 0) return;
  double a = (h.arm - 90) * PI / 180, mx = h.x + g.dx * cos(a) - g.dy * sin(a), my = h.y + g.dx * sin(a) + g.dy * cos(a); if (h.wild < 25) h.wild += g.once > 1 ? g.force : g.force * (1 - (h.S() - 1) / (h.S() + 1));
  for (int i = 0; i < g.once; i++) {
    Shot s; s.type = g.type == ROCKET ? BULLET : g.type; s.boom = g.type == ROCKET; s.owner = (int)(&h - &hero[0]); s.x = s.px = s.sx = h.x; s.y = s.py = s.sy = h.y; s.dx = mx; s.dy = my; s.damage = g.damage * (h.talent[CALIBRE] ? 1.1 : 1); s.speed = g.speed; s.most = g.range; s.alpha = g.type == LASER ? .75 : 1;
    s.poison = g.type == BULLET && h.talent[POISON]; s.big = g.type == BULLET && h.talent[CALIBRE]; s.pen = g.type == BULLET && h.bonus[PEN] > 0; s.ang = h.arm + (h.wild < 1 ? 0 : (frac() * 2 - 1) * h.wild); s.warm = cent(50) + .4; if (shot.size() < 500) shot.push_back(s);
  }
  if (g.once > 1) h.wild = 0; if (g.shell) h.shells.push_back({h.x, h.y, h.arm, 0, 0}); snd(SHOT + h.gun, h.hue, h.x); h.ammo--; h.delay = g.delay; if (!h.ammo && set.reload) reloads(h);
}
static void jump(Hero &h) {
  for (int i = 0; i < 50; i++) puff(I_EXPL_0, h.x + rnd(200) - 100, h.y + rnd(200) - 100, -(rnd(250) - 125) / 1000., -(rnd(250) - 125) / 1000., rnd(60) / 300. + .05, {.6f, .6f, 1, (float)cent(40) + .6f}, -.0003);
  h.teleports--; h.x = h.tx; h.y = h.ty; h.ink = {0, 1, 1, 1}; h.speed = 0;
}
static void aims(Hero &h, const Pad &p, double dt, bool firing) {      // the original aims with a mouse at a place; here the right stick gives the way and how far, and a little help the rest
  double m = hypot(p.rx, p.ry); bool held = m > .3; if (held) h.stick = atan2(p.rx, -p.ry) * 180 / PI, h.idle = 0; else h.idle += dt;
  double far = h.jumps ? 160 + 640 * (held ? min(1., (m - .3) / .65) : .3) : held ? 150 + 450 * pow(min(1., (m - .3) / .65), 1.5) : 300, dir; if (!held && !firing && h.idle > 450 && h.speed > .03) h.stick = turned(h.stick, h.ang, .45 * dt);
  dir = h.stick; double best = 1e9; bool found = false;
  if (set.help && !h.jumps) {
    auto one = [&](double x, double y, double r) { double d = dist(h.x, h.y, x, y), q = fix(angle(h.x, h.y, x, y) - h.stick), wide = atan2(r, max(1., d)) * 180 / PI + (held ? 4 : firing ? 16 : 6); if (d > 900 || fabs(x - camx) > view / 2 || fabs(y - camy) > view / 2 * H / W || fabs(q) > wide) return; double c = fabs(q) * d * .0175 + d * .15; if (c < best) best = c, found = true, far = max(60., d), dir = h.stick + q * min(1., (wide - fabs(q)) / (wide * .5)); };
    for (auto &q : mob) if (!q.dying && !q.dead) one(q.x, q.y, 34 * q.scale); if (!found && h.talent[TELEKINESIS]) for (auto &l : loot) one(l.x, l.y, 60);
  }
  h.reach += (far - h.reach) * min(1., dt * .015); double a = (dir + 90) * PI / 180; double dx = -cos(a) * h.reach, dy = -sin(a) * h.reach, in = 1, hw = view / 2 - 40, hh = view / 2 * H / W - 40;
  auto keep = [&](double o, double d, double mid, double half) { double z = d < 0 ? max(-area, mid - half) : min(area, mid + half); if (fabs(d) > 1 && (d < 0 ? o + d < z : o + d > z)) in = min(in, max(.05, (z - o) / d)); }; keep(h.x, dx, camx, hw); keep(h.y, dy, camy, hh); h.tx = h.x + dx * in; h.ty = h.y + dy * in;      // never past the screen or the land
  h.arm = fix(dir);
}
static void leads(Hero &h, Pad &p, double dt) {
  unsigned b = p.now & ~p.asleep, hit_ = p.tap & ~p.asleep; auto held = [&](int k) { return b >> k & 1; }; auto tap = [&](int k) { return hit_ >> k & 1; };
  double x = p.x, y = p.y, m = hypot(x, y); if (m < .22) { x = held(RIGHT) - held(LEFT); y = held(DOWN) - held(UP); m = hypot(x, y); }
  if (m > .2) { double top = h.fastest() * min(1., m / .9); h.walking = true; h.speed = h.speed > top ? max(top, h.speed - .0008 * dt) : min(top, h.speed + .0006 * dt); h.ang = turned(h.ang, atan2(x, -y) * 180 / PI, h.fastest() * dt * (h.speed < .05 ? 8 : 3)); }      // (she turns faster than the original's: a stick is not four keys)
  bool firing = held(RT) || held(RB) || (set.take && held(A)) || (set.stick && hypot(p.rx, p.ry) > .55); aims(h, p, dt, firing);
  if (tap(Y) && h.teleports > 0) h.jumps = true;
  if (h.jumps) { if (tap(B)) h.jumps = false; else if (!held(Y)) jump(h), h.jumps = false; } else if (firing) fire(h);
  if (tap(LB)) h.lamp = !h.lamp, h.lamp_by = true; if (tap(B) && !h.jumps) h.laser = !h.laser; if (tap(X)) reloads(h);
  if (tap(LT) && h.grenades > 0) { Shot s; s.type = THROWN; s.owner = (int)(&h - &hero[0]); s.x = h.x; s.y = h.y; s.tx = h.tx; s.ty = h.ty; s.far = max(1., dist(h.x, h.y, h.tx, h.ty)); s.damage = 5; s.speed = h.fastest() * 5; h.grenades--; shot.push_back(s); }
}
static void lives(Hero &h, double dt) {
  double f = dt / 16.67; if (h.msg_t > 0 && (h.msg_t -= dt) <= 0) h.msg = "";
  if (h.state == FALLING) { h.rolled += dt; int n = h.hue & 1 ? FALL1_N : FALL0_N; static const int F[] = {FALL0, FALL1, FALL2, FALL3}; if (h.rolled > 40) { h.rolled -= 40; if (++h.frame >= n - 1) { h.state = DOWN_; stain.push_back({F[h.hue] + n - 1, (float)h.x, (float)h.y, (float)h.ang, 1, WHITE}); } } }
  if (h.state != ALIVE) {
    int with = -1; for (size_t i = 0; i < hero.size(); i++) if (hero[i].state == ALIVE) with = (int)i; if (with < 0 || h.state == FALLING) return;
    if ((h.down -= dt) <= 0) { Hero &o = hero[(size_t)with]; h.state = ALIVE; h.x = max(-area, min(area, o.x + (o.x > 0 ? -90 : 90))); h.y = o.y; h.health = h.most() * .6; h.ink = {0, 1, 1, 1}; h.frame = 8; h.bonus[SHIELD] = 4000; h.speed = 0; arms(h, h.gun); say(h, "Back again!"); }
    return;
  }
  h.since += dt; h.heal(h.heals() * dt); if (!h.walking) h.speed = max(0., h.speed - .0008 * dt); h.walking = false; glide(h, dt); h.x = max(-area, min(area, h.x)); h.y = max(-area, min(area, h.y));
  if (h.speed > h.fastest() / 4) rolls(h, LEGS_N, true, dt); else if (h.frame != 8 && h.frame != 20) rolls(h, LEGS_N, !((h.frame > 8 && h.frame < 16) || h.frame > 20), dt);
  float q = (float)(.01 * f); h.ink.r = min(1.f, h.ink.r + q); h.ink.g = min(1.f, h.ink.g + q); h.ink.b = min(1.f, h.ink.b + q);
  if (h.delay > 0) h.delay -= dt; if (h.reload > 0 && (h.reload -= dt) <= 0) h.ammo = GUN[h.gun].clip; h.wild = max(0., h.wild - dt * .01);
  for (double &b : h.bonus) b = max(0., b - dt); double part = h.health / h.most(); h.bs = h.bonus[STRE] > 0 ? 1.2 : 1; h.ba = h.bonus[AGIL] > 0 ? 1.2 : 1; h.bv = h.bonus[VITA] > 0 ? 1.2 : 1; h.health = part * h.most();
  for (size_t i = h.shells.size(); i-- > 0;) { Shell &s = h.shells[i]; s.rolled += dt; if (s.rolled > 40) { s.rolled -= 40; if (++s.frame >= SHELL_N) h.shells.erase(h.shells.begin() + (long)i); } }
  bool dark = tod < .42; if (dark != h.lamp_by) { if (set.lamp) h.lamp = dark; h.lamp_by = dark; }      // the light comes on by itself at dusk; LB has the last word
  if (h.xp >= h.next) {
    if (mode == SURVIVAL) spawn(0, 0, area * 1.5, h.level, h.level * 2 + 15);
    h.last = h.next; h.next = (int)(h.next * 1.3); h.level++; h.points++; say(h, "You have reached a new level."); h.health = h.most();
  }
}
static bool learn(Hero &h, int what) {
  if (h.points < 1 || h.talent[what]) return false;
  if (what == STRENGTH) h.str += .1; else if (what == AGILITY) h.agi += .1; else if (what == VITALITY) { double p = h.health / h.most(); h.vit += .1; h.health = p * h.most(); } else h.talent[what] = true;
  h.points--; return true;
}

// ---- things that lie about, and what is shot ----
static const char *const LOOT[] = {"a medikit", "a hand grenade", "a nitrogen bomb", "nuke!", "penetration bullets", "vitality boost", "strength boost", "agility boost", "a teleport", "a shield"};
static const int LOOT_ART[] = {I_MEDIKIT, I_GRENADE, I_FREEZE, I_BON_NUKE, I_PENBULLETS, I_PILL, I_PILL, I_PILL, I_TELEPORT, I_SHIELD};
static bool take(Loot &l, Hero &h) {
  switch (l.kind) {
  case L_MEDI: if (h.health >= h.most()) return false; h.heal(l.value); say(h, "You have taken a medical kit."); break;
  case L_GRENADE: h.grenades++; say(h, "You have taken a grenade."); break;
  case L_FREEZE: for (auto &m : mob) if (!m.dying) m.frozen = 10000, m.burning = false, m.speed = 0; h.bonus[FREEZE] = 10000; tell("All have been frozen around you."); break;
  case L_NUKE: tell("Boom!"); explode(l.x, l.y, 12, 400, (int)(&h - &hero[0])); snd(BOOM + 1, 16, l.x); blast(true, l.x, l.y, 400); break;
  case L_PEN: h.bonus[PEN] = 10000; say(h, "Powerful penetration bullets."); break;
  case L_VITA: h.bonus[VITA] += 10000; say(h, "You got a vitality boost."); break;
  case L_STRE: h.bonus[STRE] += 10000; say(h, "You got a strength boost."); break;
  case L_AGIL: h.bonus[AGIL] += 10000; say(h, "You got an agility boost."); break;
  case L_TELE: h.teleports++; say(h, "You have taken a teleport."); break;
  case L_SHIELD: h.bonus[SHIELD] = 5000; say(h, "You have taken a shield."); break;
  case L_GUN: if (!set.take && !(h.held >> A & 1)) return false; arms(h, l.gun); say(h, str("You have taken the %s.", GUN[l.gun].name)); break;
  }
  return true;
}
static void things(double dt) {
  for (auto &h : hero) h.info = ""; vector<char> seen(hero.size());
  for (size_t i = loot.size(); i-- > 0;) {
    Loot l = loot[i]; bool go = false; l.time -= dt; if (l.kind != L_GUN) { l.ang += dt * .05 * l.dir; if (l.ang > 45) l.dir = -1; if (l.ang < -45) l.dir = 1; }
    if (l.time <= 0) go = true;
    double r = (l.kind == L_GUN ? .5 : 1) * l.scale * 128;
    for (size_t k = 0; k < hero.size() && !go; k++) {
      Hero &h = hero[k]; if (h.state != ALIVE) continue;
      double d = dist(l.x, l.y, h.x, h.y); if (h.talent[MAGNETO] && d > 1) l.x += (h.x - l.x) / d * dt * .05, l.y += (h.y - l.y) / d * dt * .05;
      if (dist(l.x, l.y, h.tx, h.ty) < r) {
        h.info = l.kind == L_GUN ? GUN[l.gun].name : LOOT[l.kind]; seen[k] = 1;
        if (h.talent[TELEKINESIS]) { h.mind += dt; h.info += str(" (%d%%)", min(100, (int)(h.mind / 200) * 10)); if (h.mind >= 2000) { h.mind = 0; unsigned o = h.held; h.held |= BIT(A); go = take(l, h); h.held = o; if (go) break; } }
      }
      if (d < r + .28 * 128) { go = take(l, h); if (!go && l.kind == L_GUN) h.info = str("A: take the %s", GUN[l.gun].name); }
    }
    if (go) loot.erase(loot.begin() + (long)i); else loot[i] = l;
  }
  for (size_t k = 0; k < hero.size(); k++) if (!seen[k]) hero[k].mind = 0;
}
static void strikes(Shot &s, Mob &m, double dt) {
  if (s.type == FLAMES) m.frozen = 0, m.burning = true;
  if (s.type == BULLET && stain.size() < 60) for (int k = 0; k < 3; k++) { double a = (s.ang + 60 + rnd(60)) * PI / 180, d = rnd(100); blood(m.x - cos(a) * d, m.y - sin(a) * d, m.ang, m.scale * .5, m.poisoned); }
  if (s.type != FLAMES) {
    if (m.frozen) for (int k = 0; k < 5; k++) puff(I_CRYSTAL, m.x + rnd(50) - 25, m.y + rnd(50) - 25, (rnd(400) - 200) / 1000., (rnd(400) - 200) / 1000., cent(50) * m.scale, WHITE, -.002);
    else for (int k = 0; k < 15; k++) { double a = (s.ang + 60 + rnd(60)) * PI / 180; float c = 1 - rnd(200) / 1000.f; puff(BLOOD + rnd(3), m.x + rnd(50) - 25, m.y + rnd(50) - 25, -cos(a) / 3, -sin(a) / 3, cent(15) * m.scale, m.poisoned ? Ink{0, c, 0, 1} : Ink{c, 0, 0, 1}, -.004); }
  }
  if (s.boom) { s.active = false; s.gone = true; explode(s.x, s.y, s.damage, 100, s.owner); snd(BOOM + 1, 16, s.x); blast(false, s.x, s.y, 100); return; }
  double had = m.health; hit(m, s.damage * (s.type == FLAMES ? dt / 16.67 : 1), s.owner, s.poison, s.type != FLAMES); if (s.big && !s.pen && (s.damage -= had) <= 0) s.active = false;
}
static void flies(Shot &s, double dt) {
  double a = (s.ang + 90) * PI / 180, t; static vector<std::pair<double, size_t>> met; met.clear();
  if (s.type == BULLET) {
    if (s.active) s.px = s.x, s.py = s.y, s.x -= cos(a) * dt * s.speed, s.y -= sin(a) * dt * s.speed;
    s.range += s.speed * dt; s.alpha = 1 - s.range / s.most; if (s.alpha <= 0) { s.gone = true; return; } if (!s.active) return;
    for (size_t i = 0; i < mob.size(); i++) if (!mob[i].dying && !mob[i].dead && meets(s.px, s.py, s.x, s.y, mob[i].x, mob[i].y, .3 * mob[i].scale * 128, t)) met.push_back({t, i});
    std::sort(met.begin(), met.end()); double ex = s.x, ey = s.y;
    for (auto &q : met) { s.x = s.px + (ex - s.px) * q.first; s.y = s.py + (ey - s.py) * q.first; if (!s.big && !s.pen) s.active = false; strikes(s, mob[q.second], dt); if (!s.active) return; } s.x = ex; s.y = ey;
  } else if (s.type == LASER) {
    bool first = s.range == 0; s.range = 1; s.x = s.sx - cos(a) * s.most; s.y = s.sy - sin(a) * s.most; s.alpha -= .002 * dt; if (s.alpha <= 0) s.gone = true;
    if (first) for (auto &m : mob) if (!m.dying && !m.dead && meets(s.sx, s.sy, s.x, s.y, m.x, m.y, .3 * m.scale * 128, t)) strikes(s, m, dt);
  } else if (s.type == FLAMES) {
    double d = s.range / s.most; if (d >= .7) s.active = false; if (d >= 1) { s.gone = true; return; } double v = (1 - d) * s.speed; s.x -= cos(a) * dt * v; s.y -= sin(a) * dt * v; s.range += v * dt; if (v < .002) s.gone = true; s.scale = 2.5 * d; s.alpha = d < .5 ? d : 1 - d;
    if (s.active) for (auto &m : mob) if (!m.dying && !m.dead && dist(s.x, s.y, m.x, m.y) < .3 * m.scale * 128 + s.scale * 76) strikes(s, m, dt);
  } else {
    double k = .75 - fabs(.5 - dist(s.x, s.y, s.tx, s.ty) / s.far), q = (angle(s.x, s.y, s.tx, s.ty) + 90) * PI / 180, by = dt * s.speed * k; s.x -= cos(q) * by; s.y -= sin(q) * by; s.range += by; s.scale = k; s.rolled += dt; s.frame = (int)(s.rolled / 40) % GRENADE_N;
    if (s.range >= s.far || by <= 0) { s.gone = true; explode(s.x, s.y, s.damage, 150, s.owner); snd(BOOM, 17, s.x); blast(false, s.x, s.y, 150); }
  }
}

// ---- a step ----
static void step(double dt) {
  int n = max(1, living()), all_ = max(1, (int)hero.size()); double base = level_();
  if (!lost) hard -= dt * .00012, played += dt;
  auto lvl = [&] { return max(1, (int)(base * .5 + base * pow(rnd(100) / 125., 2))); };
  if (!lost && mode == SURVIVAL) { double p = max(0., 9999 - floor(hard)) / 1e4 * dt * (1 + .7 * (all_ - 1)); while (p > 0) { if (luck(min(1., p))) spawn(0, 0, area * 1.5, base, lvl()); p -= 1; } }
  if (!lost && mode == WAVES && mob.size() < (size_t)(3 + all_)) { wave++; tell(wave > 1 ? str("Get ready for wave %d!", wave) : "Get ready!"); for (int i = 0; i < (10000 - hard) * 5 * (1 + .7 * (all_ - 1)); i++) { Hero *h = nullptr; for (auto &q : hero) if (q.state == ALIVE && (!h || luck(1. / n))) h = &q; if (h) spawn(h->x, h->y, view, base, 1); } }
  for (auto &h : hero) { if (h.state == ALIVE) { h.held = pad[h.by].now & ~pad[h.by].asleep; leads(h, pad[h.by], dt); } lives(h, dt); }
  for (size_t i = 0; i < mob.size(); i++) { Mob &m = mob[i]; if (!m.dying && !m.dead) think(m, dt); if (!m.dead) lives(m, dt); }
  things(dt); for (size_t i = 0; i < shot.size(); i++) { Shot s = shot[i]; flies(s, dt); shot[i] = s; } shot.erase(std::remove_if(shot.begin(), shot.end(), [](const Shot &s) { return s.gone; }), shot.end()); mob.erase(std::remove_if(mob.begin(), mob.end(), [](const Mob &m) { return m.dead; }), mob.end());
  float d = (float)dt; for (auto &s : speck) { s.x += s.vx * d; s.y += s.vy * d; s.scale += s.ds * d; s.ink.r = max(0.f, s.ink.r + s.dr * d); s.ink.g = max(0.f, s.ink.g + s.dg * d); s.ink.a += s.fade * d; s.ang += s.da * d; } speck.erase(std::remove_if(speck.begin(), speck.end(), [](const Speck &s) { return s.scale < 0 || s.ink.a <= 0; }), speck.end());
  for (auto &h : hero) for (auto &p : pad) p.tap = &p == &pad[h.by] ? 0 : p.tap;      // (a press counts for one step)
  if (news_t > 0 && (news_t -= dt) <= 0) news = "";
  if (!living()) { bool falls = false; for (auto &h : hero) falls |= h.state == FALLING; if (!falls && !lost) lost = true, tell("You are gobbled up."); }
}
static void camera(double dt, bool now_) {      // it holds all who stand
  double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9; bool wide = false; for (auto &h : hero) if (h.state == ALIVE || (h.state == FALLING && living() == 0)) x0 = min(x0, h.x), x1 = max(x1, h.x), y0 = min(y0, h.y), y1 = max(y1, h.y), wide |= h.talent[WIDE]; if (x0 > x1) return;
  double most = min(2560., area * 2), v = max(wide ? FULL * 1.2 : FULL, min(most, max(x1 - x0 + 560, (y1 - y0 + 420) * W / H))), k = now_ ? 1 : 1 - exp(-dt * .006); if (v > area * 2) v = area * 2;
  view += (v - view) * (now_ ? 1 : 1 - exp(-dt * .003)); camx += ((x0 + x1) / 2 - camx) * k; camy += ((y0 + y1) / 2 - camy) * k; double hw = view / 2, hh = hw * H / W; camx = max(-area + hw, min(area - hw, camx)); camy = max(-area + hh, min(area - hh, camy));
  if (hero.size() > 1) for (auto &h : hero) if (h.state == ALIVE) h.x = max((x0 + x1) / 2 - most / 2 + 40, min((x0 + x1) / 2 + most / 2 - 40, h.x)), h.y = max((y0 + y1) / 2 - most * H / W / 2 + 40, min((y0 + y1) / 2 + most * H / W / 2 - 40, h.y));      // nobody leaves the others' screen
}
static Hero fresh(int by) { Hero h; h.by = by; bool taken[4] = {}; for (auto &o : hero) taken[o.hue] = true; while (h.hue < 3 && taken[h.hue]) h.hue++; h.frame = 8; h.health = h.most(); return h; }
static void start(Mode m, const vector<int> &pads) {
  mode = m; area = m == SURVIVAL ? 2048 : 1024; mob.clear(); shot.clear(); loot.clear(); speck.clear(); stain.clear(); hero.clear(); hard = 9995; played = 0; lost = false; wave = 0; tod = 1; news = ""; news_t = 0;
  for (size_t i = 0; i < pads.size(); i++) { Hero h = fresh(pads[i]); h.x = ((double)i - (pads.size() - 1) / 2.) * 120; h.tx = h.x; h.ty = -300; hero.push_back(h); }
  land(); view = FULL; camx = camy = 0; camera(0, true); if (m == SURVIVAL) for (int i = 0; i < 12; i++) spawn(0, 0, view, 1, 1); tell("Try to survive as long as you can.");
}
static void joins(int by) {      // somebody comes in while the others play: with the points of the weakest of them to spend
  int l = 99; for (auto &h : hero) l = min(l, h.level); Hero h = fresh(by), *o = nullptr; for (auto &q : hero) if (q.state == ALIVE) o = &q; if (!o || hero.size() > 3) return;
  while (h.level < l) h.last = h.next, h.next = (int)(h.next * 1.3), h.level++, h.points++; h.xp = h.last; h.x = o->x + (o->x > 0 ? -90 : 90); h.y = o->y; h.bonus[SHIELD] = 4000; h.health = h.most(); say(h, "Here I am!"); hero.push_back(h);
}

// ---- how it looks ----
static const Ink HUE[] = {{.85f, .45f, 1}, {1, .6f, .2f}, {.35f, .95f, .4f}, {.35f, .65f, 1}};
static void sunlight() {      // the original's day: some nine minutes from light to dark and back, red at one end and blue at the other; a night here is not quite black, for a room with a lamp in it
  tod = fabs(cos(played / 180000)); double v = cos((played + 90000) / 90000); amb[0] = (float)max(.18, min(1., tod + (v < 0 ? -v / 3 : 0))); amb[1] = (float)max(.16, tod); amb[2] = (float)max(.25, min(1., tod + (v > 0 ? v / 3 : 0))); lights = 0;
  for (auto &h : hero) if (h.state == ALIVE) { if (h.lamp) light[lights++] = {(float)h.tx, (float)h.ty, 1, 1, .92f, .6f, .0001f}; if (h.talent[NIGHT]) light[lights++] = {(float)h.x, (float)h.y, .3f, 1, .3f, .5f, .00001f}; }
}
static void soil_() {
  int n = (int)(area * 2 / TILE); flush();
  for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) if (tile[i][j]) {
    float x = (float)(i * TILE - area), y = (float)(j * TILE - area); auto dot = [](float o, float v) { return roundf(o + v * eye.k); }; SDL_FRect d = {dot(eye.x, x), dot(eye.y, y), 0, 0}; d.w = dot(eye.x, x + TILE) - d.x; d.h = dot(eye.y, y + TILE) - d.y; if (d.x > W * Z || d.y > H * Z || d.x + d.w < 0 || d.y + d.h < 0) continue;
    if (!lights) { SDL_SetTextureColorMod(tile[i][j], byte(amb[0]), byte(amb[1]), byte(amb[2])); SDL_RenderCopyF(R, tile[i][j], nullptr, &d); continue; }
    const int C = 16, S = TILE / C; float l0 = -eye.x / eye.k - x, t0 = -eye.y / eye.k - y, l1 = l0 + W * Z / eye.k, t1 = t0 + H * Z / eye.k; int a0 = max(0, (int)floorf(l0 / S)), a1 = min(C, (int)ceilf(l1 / S)), b0 = max(0, (int)floorf(t0 / S)), b1 = min(C, (int)ceilf(t1 / S)), w = a1 - a0 + 1; if (a1 <= a0 || b1 <= b0) continue;
    for (int b = b0; b <= b1; b++) for (int a = a0; a <= a1; a++) { Ink c; lit(x + a * S, y + b * S, &c.r); SDL_Vertex q = at(x + a * S, y + b * S, a / (float)C, b / (float)C, c); q.position = {roundf(q.position.x), roundf(q.position.y)}; vert.push_back(q); }
    for (int b = 0; b < b1 - b0; b++) for (int a = 0; a < a1 - a0; a++) { int k = b * w + a; for (int q : {k, k + 1, k + w, k + w, k + 1, k + w + 1}) nail.push_back(q); }
    SDL_SetTextureColorMod(tile[i][j], 255, 255, 255); SDL_RenderGeometry(R, tile[i][j], vert.data(), (int)vert.size(), nail.data(), (int)nail.size()); vert.clear(); nail.clear();
  }
}
static void scene() {
  static const int ARM[] = {ARMS0, ARMS1, ARMS2, ARMS3}, FALLS[] = {FALL0, FALL1, FALL2, FALL3}; bool several = hero.size() > 1; eye.k = (float)(W * Z / view); eye.x = W * Z / 2 - (float)camx * eye.k; eye.y = H * Z / 2 - (float)camy * eye.k; sunlight(); soil_(); double px = 1.6 / eye.k * Z / 1.5;
  for (auto &s : stain) put(s.art, s.x, s.y, s.ang, s.scale, s.ink, true);
  for (auto &l : loot) { Ink c = l.ink; c.a = (float)(l.time / 15000); if (l.kind == L_GUN) put(I_EXPL_0, l.x, l.y, 0, 1.1, {1, 1, 1, c.a * .25f}); put(l.kind == L_GUN ? GUN_PIC + l.gun : LOOT_ART[l.kind], l.x, l.y, l.ang, l.scale, c, true); }
  if (several) for (auto &h : hero) if (h.state == ALIVE) { Ink c = HUE[h.hue]; c.a = .75f; ring(h.x, h.y, 37, 5, c); }
  for (auto &m : mob) { const Kind &k = KIND[m.kind]; put((m.dying ? k.die : k.go) + m.frame, m.x, m.y, m.ang, m.scale, m.ink, true); if (m.frozen && !m.dying) put(I_CRYSTAL, m.x, m.y, m.ang, m.scale, {1, 1, 1, m.frozen / 10000.f}, true); }
  for (auto &h : hero) {
    if (h.state == FALLING) put(FALLS[h.hue] + h.frame, h.x, h.y, h.ang, 1, h.ink, true); if (h.state != ALIVE) continue;
    put(LEGS + h.frame, h.x, h.y, h.ang, 1, h.ink, true); put(ARM[h.hue] + h.gun, h.x, h.y, h.arm, 1, h.ink, true); if (h.bonus[SHIELD] > 0) put(BUBBLE, h.x, h.y, 0, 1, {1, 1, 1, .2f + .7f * (float)max(0., 500 - h.since) / 500}); for (auto &s : h.shells) put(SHELL + s.frame, s.x, s.y, s.ang, 1, WHITE, true);
  }
  for (auto &s : shot) {
    if (s.type == BULLET) { Ink c = {1, s.pen ? .5f : 1, s.pen ? .2f : 1, (float)s.alpha}, d = c; d.a = 0; line(s.x, s.y, s.dx, s.dy, (s.big || s.pen ? 2.6 : 1.3) * px, c, d); }
    else if (s.type == LASER) line(s.x, s.y, s.dx, s.dy, 2.4 * px, {.3f, 1, .3f, (float)s.alpha / 3}, {.3f, 1, .3f, (float)s.alpha}); else if (s.type == FLAMES) put(FLAME, s.x, s.y, 0, s.scale, {1, (float)s.warm, .3f, (float)s.alpha}); else put(GRENADE + s.frame, s.x, s.y, 0, s.scale, WHITE);
  }
  for (auto &s : speck) put(s.art, s.x, s.y, s.ang, s.scale, s.ink);
  for (auto &h : hero) if (h.state == ALIVE) {
    const Gun &g = GUN[h.gun]; double a = (h.arm - 90) * PI / 180, mx = h.x + g.dx * cos(a) - g.dy * sin(a), my = h.y + g.dx * sin(a) + g.dy * cos(a);
    if (h.laser) { double len = view, t; for (auto &m : mob) if (!m.dying && meets(mx, my, mx + cos(a) * len, my + sin(a) * len, m.x, m.y, .3 * m.scale * 128, t)) len *= t; line(mx, my, mx + cos(a) * len, my + sin(a) * len, px, {1, 0, 0, .75f}, {1, 0, 0, (float)(max(0., view - len) / view * .75)}); }
    if (h.lamp) { double f = min(.3, 1 - tod), len = dist(h.x, h.y, h.tx, h.ty), w = max(.25, .75 - len / view); Ink c = {1, 1, .92f, (float)f}, d = c; d.a = 0; use(sheet); vert.push_back(at((float)mx, (float)my, WU, WV, c)); vert.push_back(at((float)(h.x + len * cos(a - w)), (float)(h.y + len * sin(a - w)), WU, WV, d)); vert.push_back(at((float)(h.x + len * cos(a + w)), (float)(h.y + len * sin(a + w)), WU, WV, d)); int n = (int)vert.size(); nail.push_back(n - 3); nail.push_back(n - 2); nail.push_back(n - 1); }
    double s = 1 + tan(h.wild * PI / 180) * dist(h.x, h.y, h.tx, h.ty) / 25, back = GUN[h.gun].reload / h.G(), q = h.reload > 0 ? .2 + h.reload / back : .2; Ink c = h.jumps ? Ink{.1f, 1, 1, 1} : several ? HUE[h.hue] : Ink{1, 1, 1, 1}; ring(h.tx, h.ty, 25 * s, 4.4 * px, {0, 0, 0, .7f}); ring(h.tx, h.ty, 25 * s, 1.8 * px, c); ring(h.tx, h.ty, 10 * q, 20 * q, c);
  }
  flush();
}
