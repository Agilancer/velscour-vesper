/* match.h: a match. The measures, the ball's weight and bounce, the dribbling with a push now and then, passes that find the nearest in that direction, the after-touch and the places a team takes are Tux Football's;
   fouls, penalties, the shoot-out, keepers who dive, machines that think, sprints and two to four people a side came with this console. A step is a hundredth of a second; a unit is a dot of the original's drawings. */
static const double LE = 200, RI = 2360, TO = 200, BO = 3896, CX = 1280, CY = 2048, POST = 246, BAR = 100, AREA_W = 525, AREA_D = 500, SIX_W = 300, SIX_D = 150, SPOT = 360, CIRCLE = 300, PULL = .06, ROLL = .988;
enum Act { STANDS, WALKS, RUNS, SLIDES, JUMPS, LIES, DIVES }; enum Noise { N_KICK, N_BOUNCE, N_SHORT, N_TWICE, N_END, N_CHEER, N_BOO, N_OOH, N_SELECT, N_BEEP, NOISES };
struct Man { double x, y, z, vx, vy, vz, px, py, pz, wx, wy, gx, gy, t, wind, quick; int dir, act, busy, cool, press, team, no, skin, hair, seat; bool dash; };      // wx, wy: the way he wants to go, 1 long at a run; gx, gy: his place just now; busy: so long he can do nothing else; cool: so long he cannot take the ball
struct Side { int nation, form, goals, shots, on, fouls, corners, had, kicks, in, kit; bool top, person; int row[12]; };      // kicks, in, row: the shoot-out
struct Seat { int pad, team, man; double x, y; unsigned tap, held; int charge, button, want, wkind; double power; int since; };      // someone with a pad; want: so long what was pressed waits for the ball
enum { PASS, SHOT, LOB, THROUGH };
static const int FORM[][3] = {{4, 4, 2}, {4, 3, 3}, {3, 5, 2}, {5, 3, 2}, {3, 4, 3}, {4, 2, 4}}; enum { FORMS = 6 };
static Man man[22]; static Side side[2]; static vector<Seat> seat; static struct { double x, y, z, vx, vy, vz, px, py, pz, turn; } ball;
static int owner = -1, last = -1, target = -1, shooter = -1, scorer = -1; static bool hands;      // who has it, who touched it last, whom a pass is meant for, whose shot it was; hands: a keeper holds it
enum State { LINES, DEAD, LIVE, NET, PAUSE, SHOOT, DONE }; enum Kind { KICKOFF, THROW, CORNER, GOALKICK, FREE, PENALTY }; static State state; static Kind kind;
static int t_state, held_t, clock_, half, ticks, half_ticks = 15000, by_team, taker, first, strength = 1; static double dx_, dy_; static bool set_, fouls_on = true, ready, knock, outs;      // set_: the ball is in play again as soon as he kicks it
static string cry; static int cry_t; static unsigned event; enum { E_GOAL = 1, E_FOUL = 2, E_PENALTY = 4 };
static struct { double x, y; int t; } path_[16]; static int best_[2], best_t[2], second_[2], think, alarm_[2];      // where the ball will be, who gets there first
static void noise(int n, double x, double loud = 1); static int since_kick; static int t_kick() { return since_kick; }

static double att(int t) { return side[t].top ? 1 : -1; } static double own(int t) { return side[t].top ? TO : BO; } static double goal(int t) { return side[t].top ? BO : TO; }
static double hold(double v, double lo, double hi) { return max(lo, min(hi, v)); } static double wild() { return frac() + frac() - 1; }
static double toball(const Man &m) { return dist(m.x, m.y, ball.x, ball.y); } static bool keeper(int i) { return i % 11 == 0; } static bool in_area(double x, double y, double line) { return fabs(x - CX) < AREA_W && fabs(y - line) < AREA_D; }
static double skill(int t) { return side[t].person ? .98 : strength == 0 ? .86 : strength == 1 ? .95 : 1.02; }
static double legs(const Man &m) { return 2.95 * m.quick * skill(m.team) * (m.dash && m.wind > 0 ? 1.2 : 1) * (owner == &m - man ? .89 : 1); }
static int near_(int team, double x, double y, int but = -1, bool field = true) { int b = -1; double d = 1e9; for (int i = team * 11 + field; i < team * 11 + 11; i++) if (i != but && man[i].act != LIES) { double e = dist(man[i].x, man[i].y, x, y); if (e < d) d = e, b = i; } return b; }
static void turns_to(Man &m, double x, double y) { double a = atan2(x, y) * 4 / PI, d = a - m.dir; while (d > 4) d -= 8; while (d < -4) d += 8; if (fabs(d) > .64) m.dir = ((int)floor(a + .5) + 8) % 8; }
static double DX[] = {0, .7071, 1, .7071, 0, -.7071, -1, -.7071}, DY[] = {1, .7071, 0, -.7071, -1, -.7071, 0, .7071};
static void does(Man &m, int a, int busy) { m.act = a; m.t = 0; m.busy = busy; }

// ---- kicks ----
static void kick(int i, double vx, double vy, double vz, double loud = 1) {
  Man &m = man[i]; since_kick = 0; owner = -1; hands = false; last = i; target = shooter = -1; m.cool = 30; m.press = 0; ball.vx = vx; ball.vy = vy; ball.vz = vz; turns_to(m, vx, vy); noise(N_KICK, ball.x, .35 + .65 * loud); alarm_[0] = alarm_[1] = 0; think = 0;
  if (state == DEAD) { state = LIVE; t_state = 0; for (auto &o : man) o.busy = 0; m.cool = 60; }
}
static double lane(int team, double x, double y, double u, double v) {      // how far the nearest of the others stands from that line
  double d = dist(x, y, u, v), b = 400; if (d < 1) return b; double ax = (u - x) / d, ay = (v - y) / d;
  for (int i = (1 - team) * 11; i < (1 - team) * 11 + 11; i++) { double p = (man[i].x - x) * ax + (man[i].y - y) * ay; if (p < 8 || p > d + 30) continue; b = min(b, fabs((man[i].x - x) * ay - (man[i].y - y) * ax) + p * .02 - 4); } return b;
}
static int mate(int i, double x, double y, int what, double power = 0) {      // whom would he find in that direction?
  const Man &m = man[i]; int b = -1; double best = 1e9, l = hypot(x, y); if (l < .01) return -1; x /= l; y /= l;
  for (int j = m.team * 11; j < m.team * 11 + 11; j++) if (j != i && man[j].act != LIES) {
    double ax = man[j].x + man[j].vx * 25 - m.x, ay = man[j].y + man[j].vy * 25 - m.y, d = hypot(ax, ay); if (d < 45 || d > 1500) continue; double off = acos(hold((ax * x + ay * y) / d, -1, 1)); if (off > (what == LOB ? .6 : .85)) continue;
    double c = off * 520 + (what == LOB ? fabs(d - 380 - 620 * power) * .8 : what == THROUGH ? -.5 * ay * att(m.team) + d * .3 : d * .55) + (keeper(j) ? 350 : 0) + (what == LOB ? 0 : max(0., 40 - lane(m.team, m.x, m.y, man[j].x, man[j].y)) * 3); if (c < best) best = c, b = j;
  } return b;
}
static void hit(int i, double u, double v, double arrive) { double d = max(1., dist(ball.x, ball.y, u, v)), s = min(10.8, arrive + d * (1 - ROLL)); kick(i, (u - ball.x) / d * s, (v - ball.y) / d * s, s > 7 ? .9 : .3, s / 11); }
static void lift(int i, double u, double v, double T) { double d = dist(ball.x, ball.y, u, v); kick(i, (u - ball.x) / T * 1.06, (v - ball.y) / T * 1.06, PULL / 2 * T - ball.z / T, min(1., d / 900)); }
static void lead(int j, double pace, double &u, double &v, double more = .8) { u = man[j].x; v = man[j].y; for (int k = 0; k < 2; k++) { double t = dist(ball.x, ball.y, u, v) / pace; u = man[j].x + man[j].vx * t * more; v = man[j].y + man[j].vy * t * more; } u = hold(u, LE + 25, RI - 25); v = hold(v, TO + 25, BO - 25); }
static void pass(int i, double x, double y, int what, double power = 0) {
  Man &m = man[i]; double l = hypot(x, y), u, v; if (l < .01) x = DX[m.dir], y = DY[m.dir], l = 1; x /= l; y /= l; double err = (1.12 - skill(m.team)) * 60, wing = fabs(m.x - CX), deep = fabs(m.y - goal(m.team)); int j = mate(i, x, y, what, power);
  if (what == LOB) {
    if (wing > 380 && deep < 750 && (x * (CX - m.x) > 0 || fabs(x) < .4)) { u = CX + (m.x > CX ? 1 : -1) * (power > .5 ? -90 : 70); v = goal(m.team) - att(m.team) * 175; j = near_(m.team, u, v, i); }      // a cross into the area
    else if (j >= 0) lead(j, 6.5, u, v); else u = m.x + x * (350 + 650 * power), v = m.y + y * (350 + 650 * power);
    double d = dist(m.x, m.y, u, v); u += wild() * (err + d * .05); v += wild() * (err + d * .05); lift(i, u, v, 62 + d * .075);
  } else if (what == THROUGH && j >= 0) {
    u = man[j].x + man[j].vx * 30; v = man[j].y + att(m.team) * 230; v = hold(v, TO + 130, BO - 130); hit(i, u + wild() * err, v, 2.2);
  } else { if (j >= 0) { double pace = 6; lead(j, pace, u, v); u += wild() * err * .6; v += wild() * err * .6; } else u = m.x + x * 330, v = m.y + y * 330; hit(i, u, v, 3); }
  target = j;
}
static void shoot(int i, double x, double y, double power) {
  Man &m = man[i]; double l = hypot(x, y), gy = goal(m.team), gx = CX, d = dist(m.x, m.y, gx, gy); if (l < .01) x = DX[m.dir], y = DY[m.dir], l = 1; x /= l; y /= l;
  double s = 6.4 + 4.8 * power, turn = x * (gy - m.y) / d - y * (gx - m.x) / d, ahead = (x * (gx - m.x) + y * (gy - m.y)) / d;      // how far the stick leans away from the goal's middle
  if (ahead > .35 && d < 1250) {
    gx = CX + hold(turn * (gy > m.y ? 1 : -1) * 1.7, -1, 1) * POST * .84; gx += wild() * (20 + d * .3) * (.55 + power * .8) * (1.5 - .6 * skill(m.team)); d = dist(ball.x, ball.y, gx, gy);
    double T = d / s, h = 8 + 70 * power * power + wild() * (12 + 44 * power) + (power > .97 ? 16 : 0); h = max(2., h); kick(i, (gx - ball.x) / T, (gy - ball.y) / T, (h - ball.z) / T + PULL / 2 * T, 1); side[m.team].shots++; shooter = i;
  } else kick(i, x * s, y * s, .8 + 2 * power, power);
}
static bool nods(int i, double x, double y, int what) {      // with the head
  Man &m = man[i]; if (m.busy || m.cool || owner >= 0 || ball.z < 30 || ball.z > 92 || toball(m) > 36) return false; double l = hypot(x, y); if (l < .01) x = DX[m.dir], y = DY[m.dir], l = 1; double gy = goal(m.team), d = dist(m.x, m.y, CX, gy);
  int j = -1; double u, v, s = 6.6; if (what == SHOT && d < 750) { u = CX + hold(x / l * 1.2, -1, 1) * POST * .8 + wild() * d * .16; v = gy; side[m.team].shots++; } else { j = mate(i, x, y, PASS); if (j >= 0) lead(j, 6, u, v), s = min(6.6, 2.5 + dist(m.x, m.y, u, v) * .012); else u = m.x + x / l * 300, v = m.y + y / l * 300; }
  d = max(1., dist(ball.x, ball.y, u, v)); kick(i, (u - ball.x) / d * s, (v - ball.y) / d * s, what == SHOT ? -.35 : .5, .6); target = j; if (what == SHOT) shooter = i; does(m, JUMPS, 62); m.vz = 1.7; m.vx = (u - m.x) / d * 2.4; m.vy = (v - m.y) / d * 2.4; return true;
}
static void slides(Man &m, double x, double y) { if (m.busy) return; double l = hypot(x, y); if (l < .01) x = DX[m.dir], y = DY[m.dir], l = 1; m.dir = ((int)floor(atan2(x, y) * 4 / PI + .5) + 8) % 8; does(m, SLIDES, 80); m.vx = x / l * 5.6; m.vy = y / l * 5.6; m.press = 0; }

// ---- the ball lies still: who stands where ----
static void places(int team, double by, bool have) {      // each one's place, as the ball stands and as they have it or not
  const int *f = FORM[side[team].form]; double b = (by - own(team)) * att(team) / (BO - TO); int i = team * 11; man[i].gx = CX; man[i].gy = own(team) + att(team) * 40; i++;
  for (int line = 0; line < 3; line++) for (int k = 0; k < f[line]; k++, i++) {
    double w = have ? .84 : .66, lane_ = f[line] == 1 ? 0 : (k / (double)(f[line] - 1) * 2 - 1) * (f[line] < 3 ? .42 : 1), at_ = line == 0 ? hold(b * (have ? .62 : .52), .07, .56) : line == 1 ? hold(have ? b * .85 + .1 : b * .78 + .04, .13, .82) : hold(have ? b + .15 + (k & 1) * .05 : b * .62 + .2, .3, .92);
    if (line == 0 && have && (k == 0 || k == f[0] - 1)) at_ += .09; if (line == 1 && k & 1) at_ -= .03; man[i].gx = CX + lane_ * w * (RI - LE) / 2 + (hold(ball.x, LE, RI) - CX) * (have ? .16 : .36); man[i].gx = hold(man[i].gx, LE + 40, RI - 40); man[i].gy = own(team) + att(team) * at_ * (BO - TO);
  }
}
static void away(double r, int from) { for (int i = 0; i < 22; i++) if (i / 11 == from) { double d = dist(man[i].gx, man[i].gy, dx_, dy_); if (d < r) { double ux = d > 1 ? (man[i].gx - dx_) / d : 0, uy = d > 1 ? (man[i].gy - dy_) / d : -att(from); man[i].gx = dx_ + ux * r; man[i].gy = dy_ + uy * r; } if (man[i].gx < LE - 10 || man[i].gx > RI + 10) man[i].gx = CX + (man[i].gx - CX) * .8, man[i].gy -= att(from) * r * .6; } }
static void dead(Kind k, int team, double x, double y) {
  state = DEAD; kind = k; by_team = team; dx_ = x; dy_ = y; t_state = 0; set_ = ready = false; owner = target = shooter = -1; hands = false; int foe = 1 - team; if (k != KICKOFF) noise(k == FREE || k == PENALTY ? N_SHORT : N_TWICE, x);
  double save_ = ball.x; ball.x = x; places(team, y, true); places(foe, y, false); ball.x = save_;
  if (k == KICKOFF) {
    for (int i = 0; i < 22; i++) if (!keeper(i)) { int t = i / 11; const int *f = FORM[side[t].form]; int n = i % 11 - 1, line = n < f[0] ? 0 : n < f[0] + f[1] ? 1 : 2; double at_ = line == 0 ? .16 : line == 1 ? .31 : .445; man[i].gy = own(t) + att(t) * at_ * (BO - TO); if (dist(man[i].gx, man[i].gy, CX, CY) < CIRCLE + 20) man[i].gy = CY - att(t) * (CIRCLE + 20); }
    taker = team * 11 + 10; int o = team * 11 + 9; man[taker].gx = CX; man[taker].gy = CY - att(team) * 6; man[o].gx = CX - 110; man[o].gy = CY - att(team) * 30;
  } else if (k == GOALKICK) { taker = team * 11; for (int i = foe * 11 + 1; i < foe * 11 + 11; i++) if (in_area(man[i].gx, man[i].gy, own(team))) man[i].gy = own(team) + att(team) * (AREA_D + 40); }
  else if (k == CORNER) {
    double g = goal(team), a = -att(team); static const double BX[] = {-190, -90, 10, 110, 200, -40, 60}, BY[] = {150, 230, 170, 240, 160, 330, 420}; int n = 0, q = 0; for (int i = team * 11 + 10; i > team * 11 + 3 && n < 6; i--, n++) man[i].gx = CX + BX[n], man[i].gy = g + a * BY[n];
    for (int i = foe * 11 + 1; i < foe * 11 + 9; i++, q++) man[i].gx = CX + BX[q % 7] + 22, man[i].gy = g + a * (BY[q % 7] - 26 + q / 7 * 200); taker = near_(team, x, y); side[team].corners++;
  } else if (k == PENALTY) {
    taker = team * 11 + 10; int n = 0; for (int i = 0; i < 22; i++) if (i != taker && !keeper(i)) { double g = goal(team); if (fabs(man[i].gy - g) < AREA_D + 70) man[i].gy = g - att(team) * (AREA_D + 45 + 34 * (n % 3)), man[i].gx = CX - 420 + n * 60, n++; } man[foe * 11].gx = CX; man[foe * 11].gy = goal(team) - att(team) * 6;
  } else taker = near_(team, x, y);
  if (k == FREE) { taker = near_(team, x, y); double gy = own(foe), d = dist(x, y, CX, gy); if (d < 1000) { double ux = (CX - x) / d, uy = (gy - y) / d; int w = d < 800 ? 4 : 2; for (int n = 0; n < w; n++) { Man &o = man[foe * 11 + 5 + n]; double s = (n - (w - 1) / 2.) * 19; o.gx = x + ux * 150 - uy * s; o.gy = y + uy * 150 + ux * s; } } }
  away(k == KICKOFF ? 0 : k == THROW ? 90 : k == PENALTY ? 0 : 145, foe); man[taker].gx = x + (k == THROW ? (x < CX ? -8 : 8) : 0); man[taker].gy = y - (k == CORNER || k == THROW ? 0 : att(team) * 14);
  for (auto &s : seat) { s.charge = s.want = 0; if (s.team == team) { bool taken = false; for (auto &o : seat) taken |= &o != &s && o.man == taker; if (!taken) s.man = taker; } }
}
static void foul(int by, int on) {
  Man &m = man[by], &o = man[on]; side[m.team].fouls++; noise(N_TWICE, m.x); double line = own(m.team), x = o.x, y = hold(o.y, TO + 60, BO - 60); bool pen = in_area(x, y, line); cry = pen ? "penalty" : "foul"; cry_t = 170; event |= pen ? E_PENALTY : E_FOUL;
  if (pen) dead(PENALTY, o.team, CX, line + att(m.team) * SPOT); else dead(FREE, o.team, hold(x, LE + 20, RI - 20), y);
}
static void kickoff(int team) { dead(KICKOFF, team, CX, CY); }
static void rest(int s) { state = (State)s; t_state = 0; owner = target = -1; hands = false; }
static void goes_in() {
  if (outs) { side[by_team].in++; side[by_team].row[min(11, side[by_team].kicks)] = 1; side[by_team].kicks++; int t = by_team; cry = "goal"; cry_t = 100; rest(NET); by_team = 1 - t; scorer = -1; noise(side[t].person || !side[1 - t].person ? N_CHEER : N_BOO, CX); return; }
  int t = ball.y < CY ? (side[0].top ? 1 : 0) : (side[0].top ? 0 : 1); side[t].goals++; scorer = last >= 0 && man[last].team == t ? last : shooter >= 0 && man[shooter].team == t ? shooter : -1; if (scorer >= 0) side[t].on++; by_team = 1 - t; cry = "goal"; cry_t = 230; event |= E_GOAL; rest(NET); noise(side[t].person || !side[1 - t].person ? N_CHEER : N_BOO, CX);
}
static void looks() {      // where will it be? who is there first?
  double x = ball.x, y = ball.y, vx = ball.vx, vy = ball.vy, z = ball.z, vz = ball.vz; int n = 0; for (int t = 0; n < 16; t++) { if (t % 8 == 0) path_[n++] = {x, y, z < 34 ? t : t + 1000}; vz -= PULL; z += vz; x += vx; y += vy; if (z < 0) { z = 0; vz = vz < -.4 ? vz * -.6 : 0; vx *= vz > 0 ? .9 : ROLL; vy *= vz > 0 ? .9 : ROLL; } }
  for (int t = 0; t < 2; t++) {
    best_[t] = second_[t] = -1; int bt = 9999, st = 9999;
    for (int i = t * 11 + 1; i < t * 11 + 11; i++) { const Man &m = man[i]; if (m.act == LIES) continue; int mine = 2000; for (auto &w : path_) if (w.t < 1000) { double d = dist(m.x, m.y, w.x, w.y) - 14; if (d <= w.t * 3.) { mine = w.t; break; } mine = min(mine, w.t + (int)((d - w.t * 3.) / 3.) + 6); } mine += m.busy / 2; if (mine < bt) st = bt, second_[t] = best_[t], bt = mine, best_[t] = i; else if (mine < st) st = mine, second_[t] = i; }
    best_t[t] = bt;
  }
}
static void meets(Man &m, double &u, double &v) { u = ball.x; v = ball.y; for (auto &w : path_) if (w.t < 1000) { u = w.x; v = w.y; if (dist(m.x, m.y, u, v) - 12 <= w.t * 3.) break; } }
static void go_to(Man &m, double u, double v, double pace = 1) { double d = dist(m.x, m.y, u, v); if (d < 5) { m.wx = m.wy = 0; return; } double k = min(1., d / 45) * pace; m.wx = (u - m.x) / d * k; m.wy = (v - m.y) / d * k; }

// ---- those nobody leads ----
static void with_ball(int i) {      // a machine has it
  Man &m = man[i]; int t = m.team; double gy = goal(t), gd = dist(m.x, m.y, CX, gy), a = att(t), sk = skill(t); int f = near_(1 - t, m.x, m.y, -1, false); double press_ = f < 0 ? 999 : dist(man[f].x, man[f].y, m.x, m.y);
  if (hands) { m.wx = m.wy = 0; if (++held_t < 90) return; int j = -1; double b = 60; for (int k = t * 11 + 1; k < t * 11 + 11; k++) { int o = near_(1 - t, man[k].x, man[k].y); double free = dist(man[o].x, man[o].y, man[k].x, man[k].y), d = dist(m.x, m.y, man[k].x, man[k].y); if (d < 900 && min(free, 260.) - d * .1 > b) b = min(free, 260.) - d * .1, j = k; } if (j >= 0 && luck(.75)) { double u, v; lead(j, 6, u, v); double d = dist(m.x, m.y, u, v); if (d < 380) hit(i, u, v, 2.8); else lift(i, u, v, 62 + d * .075); target = j; } else { double u = CX + wild() * 700, v = own(t) + a * (1500 + 500 * frac()); lift(i, u, v, 190); target = near_(t, u, v); } return; }
  if (++think % (sk > 1 ? 9 : sk > .9 ? 14 : 22) == 0) {
    double open = lane(t, m.x, m.y, CX, gy), wing = fabs(m.x - CX); double range = 480 + 330 * sk;
    if (gd < range && fabs(m.y - gy) > 40 && (wing < 330 || gd < 420) && luck((gd < 380 ? .5 : .2) * (open > 16 ? 1.4 : .3) + (press_ < 60 ? .06 : 0))) { double corner_ = luck(.5) ? 1 : -1, k = man[(1 - t) * 11].x > CX ? -1 : 1; if (luck(sk - .3)) corner_ = k; double tx = CX + corner_ * POST * (.5 + .45 * sk * frac()); shoot(i, tx - m.x, gy - m.y, hold(.3 + gd / 1100 + wild() * .3 / sk, .2, .95)); return; }
    if (wing > 420 && fabs(m.y - gy) < 560 && luck(.3)) { pass(i, CX - m.x, a * 20, LOB, frac()); return; }
    int best = -1; double b = -9; for (int j = t * 11 + 1; j < t * 11 + 11; j++) if (j != i && man[j].act != LIES) {
      double d = dist(m.x, m.y, man[j].x, man[j].y); if (d < 110 || d > 820) continue; int o = near_(1 - t, man[j].x, man[j].y); double free = min(220., dist(man[o].x, man[o].y, man[j].x, man[j].y)), clear = min(90., lane(t, m.x, m.y, man[j].x, man[j].y)), on_ = (man[j].y - m.y) * a; double s = on_ / 420 + clear / 45 + free / 160 - d / 800 + wild() * (1.25 - sk); if (clear < 14) s -= 2; if (s > b) b = s, best = j;
    }
    double ahead = 260; for (int o = (1 - t) * 11 + 1; o < (1 - t) * 11 + 11; o++) { double q = (man[o].y - m.y) * a; if (q > -20) ahead = min(ahead, dist(man[o].x, man[o].y, m.x, m.y)); }
    if (best >= 0 && think > (press_ < 80 ? 12 : 55) && b > (press_ < 80 ? .9 : 1.7 + ahead / 260) + frac() * .5) { double u = man[best].x - m.x, v = man[best].y - m.y; bool run_ = (man[best].y - m.y) * a > 60 && lane(t, m.x, m.y, man[best].x, man[best].y + a * 200) > 40 && luck(.45); if (dist(0, 0, u, v) > 560 && lane(t, m.x, m.y, man[best].x, man[best].y) < 40) pass(i, u, v, LOB, hold((dist(0, 0, u, v) - 380) / 620, 0, 1)); else pass(i, u, v, run_ ? THROUGH : PASS); return; }
    if (press_ < 60 && fabs(m.y - own(t)) < 700 && luck(.3)) { pass(i, wild(), a, LOB, .8); return; }
    double bx = 0, by = a, bc = 1e9; for (int q = -4; q <= 4; q++) {      // the way past them
      double ga = atan2(CX - m.x, gy - m.y); if (fabs(m.y - gy) > 700) ga = atan2((m.x < CX ? 1 : -1) * (wing > 780 ? .5 : -.1), a); double an = ga + q * .36, x = sin(an), y = cos(an), c = abs(q) * 16; for (int o = (1 - t) * 11; o < (1 - t) * 11 + 11; o++) for (double r : {50., 110., 180.}) { double d = dist(man[o].x + man[o].vx * 8, man[o].y + man[o].vy * 8, m.x + x * r, m.y + y * r); if (d < 85) c += (85 - d) * (r < 60 ? 2 : r < 120 ? 1.3 : .7); } double ex = m.x + x * 130, ey = m.y + y * 130; if (ex < LE + 20 || ex > RI - 20 || ey < TO + 10 || ey > BO - 10) c += 400; if (c < bc) bc = c, bx = x, by = y;
    }
    m.wx = bx; m.wy = by; m.dash = press_ > 70 && ahead > 120 && m.wind > 60 && sk > .9;
  }
}
static void keeps(int i) {
  Man &k = man[i]; int t = k.team; double line = own(t), a = att(t); if (k.busy || owner == i) return;
  if (owner < 0 && ball.vy * a < -1.2) {      // it comes
    double T = (ball.y - (line + a * 14)) / -ball.vy; if (T < 1) T = 1; double cx = ball.x + ball.vx * T, h = ball.z + ball.vz * T - PULL / 2 * T * T; if (h < 0) h = 6;
    if (T < 130 && fabs(cx - CX) < POST + 70 && h < BAR + 50) {
      if (kind == PENALTY && side[t].person && t_state < 90) { for (auto &s : seat) if (s.team == t && fabs(s.x) > .4) { does(k, DIVES, 95); k.dir = s.x > 0 ? 2 : 6; k.vx = s.x > 0 ? 5 : -5; k.vy = 0; k.vz = s.y < -.3 ? 1.75 : 1; return; } if (T > 8) return; }      // (it is for whoever leads the side to say which way)
      alarm_[t]++; double sk = side[t].person ? .95 : skill(t), late = 18 - 13 * sk + (shooter >= 0 ? 0 : 6) + (kind == PENALTY && t_state < 90 ? 19 : 0); if (alarm_[t] < late) return; double kT = max(1., (ball.y - k.y) / -ball.vy), kx = ball.x + ball.vx * kT, dx = kx - k.x;
      if (T > 60 && fabs(k.y - line) > 60) { go_to(k, cx, line + a * 26); return; }
      if (fabs(dx) > 24 && kT < 46 && fabs(dx) / kT > 1.6) { double can = 4.1 + .9 * sk; does(k, DIVES, 95); k.dir = dx > 0 ? 2 : 6; k.vx = hold(dx / max(8., kT * .92), -can, can); k.vy = 0; k.vz = h > 40 ? 1.75 : .9; k.dash = false; return; }
      k.wx = hold(dx / 24, -1, 1); k.wy = 0; if (h > 62 && kT < 16 && fabs(dx) < 26) does(k, JUMPS, 40), k.vz = 1.7, k.vx = k.vy = 0, k.dir = side[t].top ? 0 : 4; return;
    }
  } else alarm_[t] = 0;
  double bd = dist(ball.x, ball.y, CX, line); bool foe = owner >= 0 && man[owner].team != t; double kd = toball(k); int d = near_(t, ball.x, ball.y); double dd = toball(man[d]);
  if (in_area(ball.x, ball.y, line) && ball.z < 60 && ((owner < 0 && kd < 330 && kd < toball(man[near_(1 - t, ball.x, ball.y)]) + 40) || (foe && (bd < 330 || dd > 120) && kd < dd + 60))) { double u = ball.x, v = ball.y; if (owner < 0) meets(k, u, v); go_to(k, u, v); k.dash = true; return; }
  k.dash = false; double out = hold(bd * .13, 18, 150), ux = (ball.x - CX) / max(1., bd), uy = (ball.y - line) / max(1., bd); go_to(k, CX + hold(ux * out * 1.5, -POST * .8, POST * .8), line + max(12., uy * a * out) * a, .8);
}
static void minds(int t) {      // all of a side whom no one leads
  bool have = owner >= 0 ? man[owner].team == t : last >= 0 && man[last].team == t && best_t[t] <= best_t[1 - t] + 10; places(t, hold(ball.y, TO, BO), have); int foe = 1 - t;
  for (int i = t * 11; i < t * 11 + 11; i++) {
    Man &m = man[i]; if (m.seat >= 0 || m.busy) continue; if (owner == i) { with_ball(i); continue; } if (keeper(i)) { keeps(i); continue; } m.dash = false;
    if (ball.z > 30 && ball.z < 90 && owner < 0 && toball(m) < 34 && !m.cool && luck(.12)) { double gd = dist(m.x, m.y, CX, goal(t)); if (nods(i, gd < 520 ? wild() : wild(), att(t), gd < 520 ? SHOT : PASS)) continue; }
    if (owner < 0 && (i == target || (i == best_[t] && (target < 0 || man[target].team != t)))) { double u, v; meets(m, u, v); go_to(m, u, v); m.dash = m.wind > 40; continue; }
    if (!have && i == best_[t]) {
      bool led = false; for (auto &s : seat) if (s.team == t && toball(man[s.man]) < toball(m) + 60) led = true;
      double back = led ? 95 : 0, u = ball.x + ball.vx * 7, v = ball.y + ball.vy * 7, d = max(1., dist(u, v, CX, own(t))); u += (CX - u) / d * back; v += (own(t) - v) / d * back; go_to(m, u, v); m.dash = toball(m) > 160 && m.wind > 80; if (!led) { if (toball(m) < 34) m.press = 6; double sl = toball(m); if (owner >= 0 && sl > 32 && sl < 72 && !side[t].person && luck(.0035 * skill(t))) slides(m, ball.x + ball.vx * 6 - m.x, ball.y + ball.vy * 6 - m.y); }
      continue;
    }
    double u = m.gx, v = m.gy; if (!have && i == second_[t]) { double d = max(1., dist(ball.x, ball.y, CX, own(t))), r = min(190., d * .4); u = ball.x + (CX - ball.x) / d * r; v = ball.y + (own(t) - ball.y) / d * r; }
    else if (!have) { int o = near_(foe, u, v); if (o >= 0 && dist(man[o].x, man[o].y, u, v) < 240) { double q = .55; u += (man[o].x - u) * q; v += (man[o].y - att(t) * 34 - v) * q; } }
    else { int o = near_(foe, u, v); if (o >= 0) { double d = dist(man[o].x, man[o].y, u, v); if (d < 90) u += (u > man[o].x ? 1 : -1) * (90 - d) * .8; } int line = m.no > 10 - FORM[side[t].form][2] ? 2 : 1; if (line == 2 && (ticks / 260 + i) % 3 == 0 && owner >= 0) v += att(t) * 190, m.dash = m.wind > 120; if (owner >= 0 && i == near_(t, ball.x, ball.y, owner)) { double q = m.x > ball.x ? 1 : -1; u = ball.x + q * 210; v = ball.y + att(t) * 70; } }
    for (int j = t * 11 + 1; j < t * 11 + 11; j++) if (j != i) { double d = dist(m.x, m.y, man[j].x, man[j].y); if (d < 90 && d > .1) u += (m.x - man[j].x) / d * (90 - d), v += (m.y - man[j].y) / d * (90 - d); }
    u = hold(u, LE + 15, RI - 15); v = hold(v, TO + 15, BO - 15); double d = dist(m.x, m.y, u, v); if (d < 22 && hypot(m.vx, m.vy) < .4) m.wx = m.wy = 0; else go_to(m, u, v, d > 130 ? 1 : .62);
  }
}

// ---- those whom someone leads ----
static void leads_(Seat &s, int i) { s.man = i; s.since = 0; if (s.charge && s.button != 2) s.charge = 0; }
static Seat *whose(int i) { for (auto &s : seat) if (s.man == i) return &s; return nullptr; }
static void change(Seat &s) { int b = -1; double d = 1e9; for (int i = s.team * 11 + 1; i < s.team * 11 + 11; i++) if (!whose(i) && man[i].act != LIES) { double e = dist(man[i].x, man[i].y, ball.x + ball.vx * 20, ball.y + ball.vy * 20 + att(s.team) * -40); if (e < d) d = e, b = i; } if (b >= 0) leads_(s, b); }
static void follows() {      // the pad goes to whom the ball goes to
  for (int t = 0; t < 2; t++) {
    int n = 0; Seat *near = nullptr, *other = nullptr; for (auto &s : seat) if (s.team == t) { n++; if (!near || toball(man[s.man]) < toball(man[near->man])) near = &s; } if (!n) continue;
    int to = owner >= 0 && man[owner].team == t ? owner : owner < 0 && target >= 0 && man[target].team == t ? target : -1;
    if (to >= 0 && !whose(to)) { for (auto &s : seat) if (s.team == t && s.man != last && (!other || toball(man[s.man]) < toball(man[other->man]))) other = &s; leads_(n > 1 && other ? *other : *near, to); }
    else if (to < 0) {
      for (auto &s : seat) if (s.team == t && keeper(s.man) && best_[t] >= 0) change(s);
      Man &m = man[near->man]; if (best_[t] >= 0 && !whose(best_[t]) && near->since > 70 && !m.press && !m.busy && !near->charge && toball(m) > 170 && best_t[t] + 40 < toball(m) / 3) leads_(*near, best_[t]);
    }
  }
}
static void fires(Seat &s, int what, double power) {
  Man &m = man[s.man]; double x = s.x, y = s.y; if (hypot(x, y) < .3) x = y = 0; bool goalwards = !x && !y; if (goalwards) x = DX[m.dir], y = DY[m.dir]; s.want = 0;
  if (what == SHOT) shoot(s.man, x, y, power); else pass(s.man, x, y, what, power);
}
static void leads(Seat &s) {
  Man &m = man[s.man]; unsigned tap = s.tap; s.tap = 0; s.since++; double l = hypot(s.x, s.y), x = l < .25 ? 0 : s.x, y = l < .25 ? 0 : s.y; if (l > .8) x /= l, y /= l; bool mine = owner == s.man, foe = owner >= 0 && man[owner].team != s.team; if (s.want) s.want--; bool ready_ = state == DEAD && set_ && taker == s.man;
  auto hit_ = [&](int b) { return tap >> b & 1; }; m.wx = x; m.wy = y; m.dash = s.held & (BIT(RT) | BIT(LT));
  if (state == DEAD && !ready_) { m.wx = m.wy = 0; if (!s.charge) return; }
  if (ready_) { m.wx = m.wy = 0; if (x || y) { if (kind != PENALTY) turns_to(m, x, y); } }
  if (state == LIVE && (hit_(LB) || hit_(RB)) && !mine) { change(s); return; }
  if (hit_(A)) {
    if (ready_) { if (kind == PENALTY) fires(s, SHOT, .5); else fires(s, PASS, 0); return; }
    if (mine) { fires(s, PASS, 0); return; } if (foe) { if (toball(m) < 170) m.press = 45; else { change(s); return; } } else if (target == s.man || best_[s.team] == s.man || toball(m) < 220) s.want = 70, s.wkind = PASS; else { change(s); return; }
  }
  if (hit_(Y)) { if (mine || (ready_ && kind != PENALTY)) { fires(s, THROUGH, 0); return; } if (!foe) s.want = 70, s.wkind = THROUGH; }
  for (int b : {B, X}) if (hit_(b)) { if (foe && state == LIVE) { if (toball(m) < 260 && !m.busy) { double u = ball.x + ball.vx * 9 - m.x, v = ball.y + ball.vy * 9 - m.y, d = max(1., hypot(u, v)); if ((x || y) && (u * x + v * y) / d < .5) u = x, v = y; slides(m, u, v); } } else s.charge = 1, s.button = b == B ? 1 : 2; }
  if (s.charge) {
    bool held = s.held & (s.button == 1 ? BIT(B) : BIT(X)); if (held && s.charge < 60) s.charge++;
    if (!held || s.charge >= 60) { double p = s.charge / 60.; int w = s.button == 1 ? SHOT : LOB; s.charge = 0; if (ready_ && kind == THROW) w = LOB; if (ready_ && kind == PENALTY) w = SHOT; if (ready_ && w == SHOT && dist(m.x, m.y, CX, goal(s.team)) > 1150) w = LOB; if (mine || ready_) { fires(s, w, p); return; } s.want = 80; s.wkind = w; s.power = p; }
  }
  if (s.want && owner < 0 && state == LIVE && nods(s.man, x, y, s.wkind == SHOT ? SHOT : PASS)) { s.want = 0; return; }
  if (s.want && mine && !hands) { fires(s, s.wkind, s.power); return; }
  if (target == s.man && owner < 0) { double u, v; meets(m, u, v); double d = max(1., dist(m.x, m.y, u, v)); u = (u - m.x) / d * (d > 12 ? 1.3 : 0) + x; v = (v - m.y) / d * (d > 12 ? 1.3 : 0) + y; d = hypot(u, v); if (d > .1) m.wx = u / max(1., d), m.wy = v / max(1., d); m.dash |= dist(m.x, m.y, ball.x, ball.y) > 90 && m.wind > 60; }
  if (hands && mine && ++held_t > 600) pass(s.man, 0, att(s.team), LOB, .8);
}

// ---- a step ----
static void take(int i) { if (owner != i) think = 0, held_t = 0; owner = last = i; target = shooter = -1; }
static void falls(Man &m, double vx, double vy) { does(m, LIES, 95); m.vx = vx; m.vy = vy; m.z = m.vz = 0; m.press = 0; m.cool = 95; }
static void touches() {
  double sp = hypot(ball.vx, ball.vy);
  if (owner >= 0) {
    Man &o = man[owner]; if (hands) return; if (o.act == LIES || o.act == SLIDES || toball(o) > 50 || ball.z > 42) { owner = -1; return; } int t = o.team;
    for (int i = (1 - t) * 11; i < (1 - t) * 11 + 11; i++) {
      Man &e = man[i]; double d = toball(e), n = dist(e.x, e.y, o.x, o.y); if (e.act == LIES || e.act == DIVES || e.act == JUMPS) { if (e.act == DIVES && d < 30 && in_area(e.x, e.y, own(e.team))) { take(i); hands = true; return; } continue; }
      if (e.act == SLIDES) {
        if (e.t > 34 || e.press < 0) continue;
        if (d < 27) { e.press = -1; last = i; owner = -1; ball.vx = e.vx * .9 + wild(); ball.vy = e.vy * .9 + wild(); ball.vz = .6; e.cool = 12; noise(N_KICK, ball.x, .6); if (n < 34) falls(o, o.vx * .8, o.vy * .8); else o.cool = 40; return; }
        if (n < 19) { e.press = -1; double from = e.vx * o.vx + e.vy * o.vy; falls(o, o.vx * .7, o.vy * .7); if (fouls_on && luck(from > 0 ? .85 : .5)) { foul(i, owner); return; } owner = -1; return; }
        continue;
      }
      if (d < 20 && !e.cool) { double p = (keeper(i) && in_area(e.x, e.y, own(e.team)) ? .3 : e.press ? .05 : .007) * skill(e.team) / skill(t) * (o.dash ? 1.5 : 1); if (luck(p)) { take(i); o.cool = 55; e.press = 0; hands = keeper(i) && in_area(e.x, e.y, own(e.team)); noise(N_KICK, ball.x, .3); return; } }
    } return;
  }
  int b = -1; double bd = 1e9;
  for (int i = 0; i < 22; i++) { Man &m = man[i]; if (m.cool || m.act == LIES) continue; bool grip = keeper(i) && in_area(m.x, m.y, own(m.team)); double r = grip ? (m.act == DIVES ? 33 : 25) : m.act == SLIDES ? 26 : 18, top = grip ? (m.act == DIVES || m.act == JUMPS ? m.z + 72 : 66) : 34, d = toball(m); if (d < r && ball.z < top && d < bd) bd = d, b = i; }
  if (b < 0) return;
  Man &m = man[b]; bool grip = keeper(b) && in_area(m.x, m.y, own(m.team)), theirs = last >= 0 && man[last].team != m.team;
  if (grip) {
    if (shooter >= 0 && theirs) side[1 - m.team].on++, noise(N_OOH, ball.x);
    if (sp > 6.8 && luck(.1 + (sp - 6.8) * .11 + (m.act == DIVES ? .22 : 0))) {      // he only gets a hand to it: past the post, over the bar, or back into play
      double way_ = m.act == DIVES ? (m.vx > 0 ? 1 : -1) : ball.x > CX ? 1 : -1, a = att(m.team); bool wide = fabs(ball.x - CX) > POST - 150 && way_ * (ball.x - CX) > 0, over = ball.z > 46; if (outs) last = b;
      if (over && luck(.8)) ball.vx *= .5, ball.vy *= .55, ball.vz = 4.6; else if (wide && luck(.85)) ball.vx = way_ * 6, ball.vy = -a * 1.4, ball.vz = 1; else ball.vx = way_ * (2 + 3 * frac()), ball.vy = a * sp * (.1 + .2 * frac()), ball.vz = .8 + 1.4 * frac();
      last = b; target = shooter = -1; m.cool = 26; noise(N_KICK, ball.x, .5); return;
    }
    take(b); hands = true; return;
  }
  if (m.act == SLIDES) { ball.vx = m.vx * .9 + wild(); ball.vy = m.vy * .9 + wild(); ball.vz = .5; last = b; target = shooter = -1; m.cool = 14; noise(N_KICK, ball.x, .5); return; }
  if (theirs && sp > 7.6) { double a = atan2(ball.vy, ball.vx) + wild() * 1.4, v = sp * .4; if (luck(.5)) v = -v * 1.3; ball.vx = -cos(a) * v; ball.vy = -sin(a) * v; ball.vz = 1 + 2 * frac(); last = b; target = shooter = -1; m.cool = 22; noise(N_BOUNCE, ball.x, .7); return; }
  if (!theirs && sp > 9.5 && b != target) return;      // (his own side's shot: he lets it pass)
  take(b);
}
static void moves(Man &m) {
  if (m.cool) m.cool--; if (m.press > 0) m.press--; double fast = state == DEAD || state == NET ? 1.45 : 1;
  if (m.busy) {
    m.busy--; m.t++; m.z += m.vz; m.vz -= PULL; if (m.z <= 0) m.z = m.vz = 0; double f = m.act == SLIDES ? .972 : m.z > 0 ? 1 : m.act == DIVES || m.act == LIES ? .93 : .97; m.vx *= f; m.vy *= f; if (!m.busy) m.act = STANDS, m.t = 0, m.press = max(0, m.press);
  } else {
    double top = legs(m) * fast * (m.press > 0 ? 1.12 : 1), w = hypot(m.wx, m.wy), k = w > 1 ? 1 / w : 1; m.vx += (m.wx * k * top - m.vx) * .16; m.vy += (m.wy * k * top - m.vy) * .16; double sp = hypot(m.vx, m.vy); int a = sp < .3 ? STANDS : sp < (m.act == RUNS ? 1.7 : 2.1) ? WALKS : RUNS; if (a != m.act) m.act = a, m.t = 0; m.t += sp * (a == RUNS ? .143 : .096);
    if (sp < .3) { if (!(state == DEAD && set_ && taker == &m - man)) turns_to(m, ball.x - m.x, ball.y - m.y); } else turns_to(m, m.vx, m.vy); if (m.dash && sp > 2.4) m.wind = max(0., m.wind - .34); else m.wind = min(200., m.wind + .15);
  }
  m.x = hold(m.x + m.vx, LE - 70, RI + 70); m.y = hold(m.y + m.vy, TO - 66, BO + 66);
}
static void flies() {
  ball.vz -= PULL; double nx = ball.x + ball.vx, ny = ball.y + ball.vy, nz = ball.z + ball.vz; bool in_net = state == NET;
  if (!in_net) for (double line : {TO, BO}) if ((ball.y - line) * (ny - line) <= 0 && ball.y != ny) {      // the woodwork
    double f = (line - ball.y) / (ny - ball.y), cx = ball.x + (nx - ball.x) * f, cz = ball.z + (nz - ball.z) * f, side_ = fabs(cx - CX); bool post = fabs(side_ - POST) < 11 && cz < BAR + 8, bar_ = side_ < POST && fabs(cz - BAR) < 9;
    if (post || bar_) { if (post) ball.vx = (side_ > POST ? 1 : -1) * (cx > CX ? 1 : -1) * (fabs(ball.vx) * .5 + 1 + frac()); else ball.vz = cz > BAR ? 1.5 : -1; ball.vy *= -.6; target = -1; noise(N_BOUNCE, cx); noise(N_OOH, cx, .8); return; }
  }
  ball.x = nx; ball.y = ny; ball.z = nz;
  if (in_net) { double line = ball.y < CY ? TO : BO, s = ball.y < CY ? -1 : 1, deep = (ball.y - line) * s; if (deep > 40) ball.y = line + 40 * s, ball.vy *= -.1, ball.vx *= .3; if (fabs(ball.x - CX) > POST - 14) ball.x = CX + (ball.x > CX ? 1 : -1) * (POST - 14), ball.vx *= -.2; if (ball.z > BAR - 12) ball.z = BAR - 12, ball.vz = 0; if (deep < 6 && ball.vy * s < 0) ball.vy = 0; }
  if (ball.z < 0) { ball.z = 0; if (ball.vz < -.4) { if (ball.vz < -.9) noise(N_BOUNCE, ball.x, min(1., -ball.vz * .3)); ball.vz *= -.6; ball.vx *= .9; ball.vy *= .9; } else ball.vz = 0, ball.vx *= ROLL, ball.vy *= ROLL; } else ball.vx *= .9985, ball.vy *= .9985;
  ball.turn += hypot(ball.vx, ball.vy) * 7;
}
static void after_touch() { if (last < 0 || owner >= 0 || t_kick() > 45) return; Seat *s = nullptr; for (auto &q : seat) if (q.team == man[last].team) s = &q; if (!s || shooter < 0) return; double v = hypot(ball.vx, ball.vy); if (v < 3) return; double c = (ball.vx * s->y - ball.vy * s->x) / v, a = (ball.vx * s->x + ball.vy * s->y) / v; ball.vx += -ball.vy / v * c * .045; ball.vy += ball.vx / v * c * .045; ball.vz -= a * .012; }
static void goes_out() {
  int t = last >= 0 ? man[last].team : 0; if (outs) { if ((ball.y < TO || ball.y > BO) && fabs(ball.x - CX) < POST && ball.z < BAR) goes_in(); return; }
  if (ball.y < TO || ball.y > BO) {
    if (fabs(ball.x - CX) < POST && ball.z < BAR) { goes_in(); return; } double line = ball.y < CY ? TO : BO; int guard = own(0) == line ? 0 : 1; if (shooter >= 0) noise(N_OOH, ball.x);
    if (t == guard) dead(CORNER, 1 - guard, ball.x < CX ? LE + 6 : RI - 6, line + (line < CY ? 6 : -6)); else dead(GOALKICK, guard, CX + (ball.x < CX ? -SIX_W / 2 : SIX_W / 2), line + att(guard) * SIX_D * .8);
  } else if (ball.x < LE || ball.x > RI) dead(THROW, 1 - t, ball.x < CX ? LE : RI, hold(ball.y, TO + 30, BO - 30));
}
static void machine_kicks() {
  int t = by_team; Man &m = man[taker]; double a = att(t), gd = dist(m.x, m.y, CX, goal(t));
  if (kind == PENALTY) { double c = (luck(.5) ? 1 : -1) * (.45 + .5 * frac()); shoot(taker, CX + c * POST - m.x, goal(t) - m.y, .4 + .4 * frac()); }
  else if (kind == CORNER) pass(taker, CX - m.x, a * -40, LOB, frac()); else if (kind == KICKOFF) pass(taker, man[t * 11 + 9].x - m.x, man[t * 11 + 9].y - m.y, PASS);
  else if (kind == FREE && gd < 640) shoot(taker, CX + (luck(.5) ? 1 : -1) * POST * .7 - m.x, goal(t) - m.y, .55 + .35 * frac());
  else { int best = -1; double b = -1e9; for (int j = t * 11 + 1; j < t * 11 + 11; j++) if (j != taker) { double d = dist(m.x, m.y, man[j].x, man[j].y); int o = near_(1 - t, man[j].x, man[j].y); double s = min(240., dist(man[o].x, man[o].y, man[j].x, man[j].y)) + (man[j].y - m.y) * a * .25 - fabs(d - (kind == THROW ? 200 : 420)) * .4 + frac() * 90; if (d > 90 && d < (kind == THROW ? 420 : 1000) && s > b) b = s, best = j; } double u = best < 0 ? CX - m.x : man[best].x - m.x, v = best < 0 ? a * 300 : man[best].y - m.y, d = hypot(u, v); if (kind == GOALKICK && luck(.5)) pass(taker, wild() * .5, a, LOB, .7 + .3 * frac()); else pass(taker, u, v, d > 430 ? LOB : PASS, hold((d - 380) / 620, 0, 1)); }
}
static void kick_out(int t);
static double length_() { return half > 2 ? half_ticks / 3. : half_ticks; }
static void step() {
  for (auto &m : man) m.px = m.x, m.py = m.y, m.pz = m.z, m.seat = -1; for (size_t i = 0; i < seat.size(); i++) man[seat[i].man].seat = (int)i;
  ball.px = ball.x; ball.py = ball.y; ball.pz = ball.z; ticks++; t_state++; since_kick++; if (cry_t) cry_t--; if (ticks % 4 == 0) looks();
  if ((state == LIVE || (state == DEAD && kind != KICKOFF)) && !outs) clock_++;
  switch (state) {
  case LINES: for (auto &m : man) go_to(m, m.gx, m.gy, .8); if (t_state > 260) kickoff(first); break;
  case DEAD: {
    bool all = true; for (int i = 0; i < 22; i++) { Man &m = man[i]; if (m.busy && m.act != LIES) continue; double d = dist(m.x, m.y, m.gx, m.gy); if (!set_) go_to(m, m.gx, m.gy); else m.wx = m.wy = 0; if (i == taker ? d > 7 : d > 60) all = false; }
    if (!set_) { ball.vx = ball.vy = ball.vz = 0; double k = t_state < 25 ? 0 : .12; ball.x += (dx_ - ball.x) * k; ball.y += (dy_ - ball.y) * k; ball.z += ((kind == THROW ? 44 : 0) - ball.z) * k; }
    if (!set_ && ((all && t_state > 80) || t_state > 340)) { for (auto &m : man) { if (dist(m.x, m.y, m.gx, m.gy) > 60 || &m == man + taker) m.x = m.gx, m.y = m.gy; m.busy = 0; m.z = m.vz = 0; if (m.act > RUNS) m.act = STANDS; } set_ = true; t_state = 0; ball.x = dx_; ball.y = dy_; ball.z = kind == THROW ? 44 : 0; if (kind == KICKOFF || kind == PENALTY || kind == FREE) noise(N_SHORT, ball.x); Man &k = man[taker]; if (kind == CORNER) turns_to(k, CX - k.x, 0); else if (kind == THROW) turns_to(k, CX - k.x, 0); else turns_to(k, 0, att(by_team)); }
    if (set_) { Seat *s = whose(taker); if (!s) { for (auto &q : seat) if (q.team == by_team && !s) { q.man = taker; s = &q; } } if (s) man[taker].seat = 0; for (auto &q : seat) if (state == DEAD) leads(q); if (state == DEAD && t_state > (s ? 1200 : 50) && luck(s ? 1 : .03)) machine_kicks(); }
    else for (auto &q : seat) q.tap = 0, q.charge = 0;
    break; }
  case LIVE: {
    if (outs) { for (auto &m : man) if (!m.busy) m.wx = m.wy = 0; keeps((1 - by_team) * 11); if (t_state > 230 || hands || (last == (1 - by_team) * 11 && t_state > 30) || ball.y < TO - 30) { side[by_team].row[min(11, side[by_team].kicks)] = 2; side[by_team].kicks++; noise(N_OOH, CX); rest(SHOOT); break; } }
    else { minds(0); minds(1); follows(); for (size_t i = 0; i < seat.size() && state == LIVE; i++) { for (auto &m : man) m.seat = -1; for (size_t j = 0; j < seat.size(); j++) man[seat[j].man].seat = (int)j; if (man[seat[i].man].busy) { seat[i].tap &= ~(BIT(A) | BIT(B) | BIT(X) | BIT(Y)); } leads(seat[i]); } }
    break; }
  case NET: {
    double cx = ball.x < CX ? LE + 60 : RI - 60; int t = 1 - by_team; for (int i = 0; i < 22; i++) { Man &m = man[i]; if (i / 11 != t || keeper(i) || outs) { m.wx = m.wy = 0; if (i / 11 != t && !m.busy && t_state > 60) go_to(m, CX + (m.x - CX) * .9, CY - att(i / 11) * 500, .35); continue; } if (i == scorer || scorer < 0) go_to(m, cx, goal(t) - att(t) * 160); else go_to(m, scorer < 0 ? cx : man[scorer].x + DX[i % 8] * 46, scorer < 0 ? CY : man[scorer].y + DY[i % 8] * 46); }
    if (outs) { if (t_state > 110) rest(SHOOT); } else if (t_state > 300) ready = true;
    break; }
  case PAUSE: case DONE: for (int i = 0; i < 22; i++) go_to(man[i], RI + 60, CY + (i / 11 ? 30 : -30) + i, .55); break;
  case SHOOT: if (t_state > 70) kick_out(-1); break;
  }
  for (auto &m : man) moves(m);
  for (int i = 0; i < 22; i++) for (int j = i + 1; j < 22; j++) { double x = man[j].x - man[i].x, y = man[j].y - man[i].y; if (fabs(x) > 17 || fabs(y) > 17) continue; double d = hypot(x, y); if (d > 17 || d < .01 || man[i].act >= SLIDES || man[j].act >= SLIDES) continue; d = (17 - d) / d / 2 * .5; man[i].x -= x * d; man[i].y -= y * d; man[j].x += x * d; man[j].y += y * d; }
  if (state == LIVE) {
    after_touch(); touches(); if (state != LIVE) return;
    if (owner >= 0) {
      Man &m = man[owner]; side[m.team].had++; double sp = hypot(m.vx, m.vy), ux = sp > .4 ? m.vx / sp : DX[m.dir], uy = sp > .4 ? m.vy / sp : DY[m.dir], r = hands ? 9 : 13 + sp * (m.dash ? 5.2 : 3.2), u = m.x + ux * r, v = m.y + uy * r; ball.vx = (u - ball.x) * (hands ? .5 : .17) + m.vx * (hands ? .5 : .83); ball.vy = (v - ball.y) * (hands ? .5 : .17) + m.vy * (hands ? .5 : .83);
      if (hands) { double line = own(m.team); m.x = hold(m.x, CX - AREA_W + 20, CX + AREA_W - 20); m.y = line < CY ? min(m.y, line + AREA_D - 20) : max(m.y, line - AREA_D + 20); ball.x += ball.vx; ball.y += ball.vy; ball.z += (24 - ball.z) * .3; ball.vz = 0; } else { if (ball.z < 3) ball.z = 0, ball.vz = PULL; flies(); }
    } else flies();
    if (hands) { if (dist(ball.x, ball.y, CX, own(man[owner].team)) < POST) ball.y = own(man[owner].team) < CY ? max(ball.y, TO + 4) : min(ball.y, BO - 4); } else goes_out();
    if (state == LIVE && !outs && clock_ >= length_()) { bool hot = fabs(ball.y - CY) > 1050 && owner >= 0 && (ball.y - CY) * att(man[owner].team) > 0; if ((!hot && shooter < 0) || clock_ > length_() + 600) { noise(half == 2 || half == 4 ? N_END : N_TWICE, CX); rest(PAUSE); } }
  } else if (state == NET || state == SHOOT || state == PAUSE || state == DONE) flies();
}

// ---- from the first whistle to the last ----
static bool settled(int &winner) {      // the shoot-out: five each, then one each until one has more
  int a = side[0].in, b = side[1].in, ka = side[0].kicks, kb = side[1].kicks; bool done = ka <= 5 && kb <= 5 ? a > b + max(0, 5 - kb) || b > a + max(0, 5 - ka) : ka == kb && a != b; winner = a > b ? 0 : 1; return done;
}
static void kick_out(int t) {
  int w; if (t < 0) { if (settled(w)) { rest(DONE); noise(N_END, CX); noise(side[w].person || !side[1 - w].person ? N_CHEER : N_BOO, CX); return; } t = side[0].kicks == side[1].kicks ? first : 1 - first; if (side[0].kicks == side[1].kicks && side[0].kicks == 0) t = first; }
  outs = true; side[t].top = false; side[1 - t].top = true; dead(PENALTY, t, CX, TO + SPOT); taker = t * 11 + 10 - side[t].kicks % 10; int n = 0;
  for (int i = 0; i < 22; i++) if (i != taker && i != (1 - t) * 11) man[i].gx = CX - 500 + n * 48, man[i].gy = TO + 760 + (i / 11 ? 40 : 0), n++; man[taker].gx = CX; man[taker].gy = TO + SPOT + 14; man[(1 - t) * 11].gx = CX; man[(1 - t) * 11].gy = TO + 6;
  for (auto &s : seat) if (s.team == t) { s.man = taker; break; } for (auto &s : seat) if (s.team != t) s.man = s.team * 11 + 1 + (int)(&s - &seat[0]);
}
static bool level() { return side[0].goals == side[1].goals; }
static int won() { if (!level()) return side[0].goals > side[1].goals ? 0 : 1; int w = -1; if (outs) settled(w); return w; }
static void next_half() {      // after a pause
  if (half == 2 && (!knock || !level())) { rest(DONE); return; } if (half == 4) { if (level()) { first = rnd(2); kick_out(-1); } else rest(DONE); return; }
  half++; clock_ = 0; swap(side[0].top, side[1].top); kickoff(half & 1 ? first : 1 - first);
}
static void match(int a, int b, const double *quick, bool cup_) {      // quick: how fast each side's men are
  int form[2] = {side[0].form, side[1].form}, kit[2] = {side[0].kit, side[1].kit}; side[0] = side[1] = {}; side[0].nation = a; side[1].nation = b; for (int t = 0; t < 2; t++) side[t].form = form[t], side[t].kit = kit[t]; side[0].top = luck(.5); side[1].top = !side[0].top; for (auto &s : seat) side[s.team].person = true;
  for (int i = 0; i < 22; i++) { Man &m = man[i]; m = {}; m.team = i / 11; m.no = i % 11; m.quick = quick[m.team] + wild() * .025; m.wind = 200; m.seat = -1; double k = frac(); m.skin = k < .4 ? 0 : k < .65 ? 1 : k < .85 ? 2 : 3; m.hair = m.skin > 1 ? 0 : rnd(5); m.gx = CX - 200 + m.no * 40; m.gy = CY + (side[m.team].top ? -1 : 1) * 40; m.x = m.gx + (m.no - 5) * 14; m.y = m.gy + (side[m.team].top ? -1 : 1) * (260 + rnd(60)); m.px = m.x; m.py = m.y; }
  ball = {}; ball.x = ball.px = CX; ball.y = ball.py = CY; owner = last = target = shooter = scorer = -1; hands = outs = ready = false; half = 1; clock_ = 0; cry_t = 0; knock = cup_; first = rnd(2); state = LINES; t_state = 0; int n[2] = {}; for (auto &s : seat) { s.man = s.team * 11 + 10 - n[s.team]++; s.want = s.charge = s.since = 0; s.tap = 0; } looks();
}
