// hop.inc: Azimuth's pages were made for a mouse. On a pad the stick goes from button to button of whatever page is there (they all come by az_tick_button), and A presses. In src/azimuth/gui/event.c.
static struct { int x, y; } hop_b[2][64]; static int hop_n[2], hop_w, hop_x = -9999, hop_y = -9999; static bool hop_up;
void hop_button(int x, int y) { if (hop_n[hop_w] < 64) { hop_b[hop_w][hop_n[hop_w]].x = x; hop_b[hop_w][hop_n[hop_w]++].y = y; } }      // its middle, on the screen
static int hop_near(int dx, int dy) {                    // the button that lies that way (or simply the nearest one)
  int at = -1; float best = 1e9f; for (int i = 0; i < hop_n[!hop_w]; i++) { float x = hop_b[!hop_w][i].x - hop_x, y = hop_b[!hop_w][i].y - hop_y, along = x * dx + y * dy, across = x * dy + y * dx; if (dx || dy ? along < 3 : false) continue; float d = dx || dy ? along + 2.2f * fabsf(across) : x * x + y * y; if (d < best) best = d, at = i; } return at; }
static bool hop_to(int i) { if (i < 0) return false; hop_x = hop_b[!hop_w][i].x; hop_y = hop_b[!hop_w][i].y; return true; }
void hop_picture(void) {                                 // a picture is done: which buttons there are now
  hop_w = !hop_w; hop_n[hop_w] = 0; if (!hop_n[!hop_w]) return; for (int i = 0; i < hop_n[!hop_w]; i++) if (abs(hop_b[!hop_w][i].x - hop_x) < 3 && abs(hop_b[!hop_w][i].y - hop_y) < 3) return; if (hop_x < 0) hop_x = 0, hop_y = 0; hop_to(hop_near(0, 0)); }
static bool hop_page(void) { return hop_n[!hop_w] > 0; }
static bool hop_key(SDL_Keycode k, az_event_t *event) {  // true: `event` says what comes of it
  if (!hop_page()) { hop_up = k == SDLK_RETURN; return false; }      // (in space, A is the engine as well as "go on")
  switch (k) { case SDLK_UP: hop_to(hop_near(0, -1)); break; case SDLK_DOWN: hop_to(hop_near(0, 1)); break; case SDLK_LEFT: hop_to(hop_near(-1, 0)); break; case SDLK_RIGHT: hop_to(hop_near(1, 0)); break;
    case SDLK_x: event->kind = AZ_EVENT_KEY_DOWN; event->key.id = AZ_KEY_ESCAPE; return true;
    case SDLK_RETURN: event->kind = AZ_EVENT_MOUSE_DOWN; event->mouse.x = hop_x; event->mouse.y = hop_y; return true; default: return false; }
  event->kind = AZ_EVENT_KEY_UP; event->key.id = AZ_KEY_TAB; return true; }
bool az_get_mouse_position(int *x, int *y) { *x = hop_x; *y = hop_y; return hop_page(); }
bool az_is_mouse_held(void) { return false; }
