// The title and the choices before the game: a hand is moved over buttons there. With a pad it goes from button to button, in the direction pressed, and stands on one from the start
static int middle(int i, int *x, int *y, int h) { rect b; if (i < 1 || i > last_sprite_created || !spr[i].active || spr[i].touch_damage != -1 || !spr[i].script) return 0; rect_copy(&b, &k[getpic(i)].hardbox); rect_offset(&b, spr[i].x, spr[i].y); *x = (b.left + b.right) / 2; *y = (b.top + b.bottom) / 2; return *x < 0 || *x >= 640 || *y < 0 || *y >= 480 ? 0 : inside_box(spr[h].x, spr[h].y, b) ? 2 : 1; }      // (2: the hand is on it. A button that lights up is another size)
static int to_button(int h) {
  static int was; int now = (sjoy.right != 0) | (sjoy.left != 0) << 1 | (sjoy.down != 0) << 2 | (sjoy.up != 0) << 3, new_ = now & ~was; was = now;      // (its own look at what is new: the hand is not asked at every picture)
  int dx = new_ & 1 ? 1 : new_ & 2 ? -1 : 0, dy = dx ? 0 : new_ & 4 ? 1 : new_ & 8 ? -1 : 0, any = 0, on = 0, best = 0, bx = 0, by = 0, least = 1 << 30, x, y;
  for (int i = 1; i <= last_sprite_created; i++) if (i != h) if (int is = middle(i, &x, &y, h)) { any = 1; if (is == 2) on = i; }
  if (!any) return 0;      // (nothing here is pressed: it may go where it will)
  for (int i = 1; i <= last_sprite_created; i++) if (i != h && i != on && middle(i, &x, &y, h)) { int X = x - spr[h].x, Y = y - spr[h].y, along = X * dx + Y * dy, d = on ? along + 2 * abs(X * dy + Y * dx) : x + y; if (on && ((!dx && !dy) || along < 9 || abs(X * dy + Y * dx) > along * 2)) continue; if (d < least) least = d, best = i, bx = x, by = y; }
  if (best) { spr[h].x = spr[h].lpx[0] = bx; spr[h].y = spr[h].lpy[0] = by; }      // (lpx, lpy: where it was last let stand; or it is put back there)
  return 1; }
