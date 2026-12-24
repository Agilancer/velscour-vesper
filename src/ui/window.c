#define _GNU_SOURCE
#include "window.h"
#include "../../build/xdg-shell.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <string.h>
#include <unistd.h>
#include <wayland-client.h>
#include <wayland-egl.h>
static struct wl_display *dpy; static struct wl_compositor *comp; static struct wl_seat *seat; static struct wl_pointer *mouse; static struct xdg_wm_base *wm; static struct wl_surface *sf; static struct xdg_surface *xs; static struct xdg_toplevel *top; static struct wl_egl_window *ew; static struct wl_callback *cb;
static EGLDisplay ed; static EGLContext ec; static EGLSurface es; static int W, H, nw, nh; static bool configured, alive, clear_; const char *win_name = "Velscour Vesper"; static int64_t sent;

static void ping(void *d, struct xdg_wm_base *b, uint32_t s) { (void)d; xdg_wm_base_pong(b, s); } static const struct xdg_wm_base_listener wml = {ping};
static void nope(void) {}
static void m_enter(void *d, struct wl_pointer *p, uint32_t s, struct wl_surface *f, wl_fixed_t x, wl_fixed_t y) { (void)d; (void)f; (void)x; (void)y; wl_pointer_set_cursor(p, s, NULL, 0, 0); }   // no arrow over these screens
static const struct wl_pointer_listener ml = {.enter = m_enter, .leave = (void *)nope, .motion = (void *)nope, .button = (void *)nope, .axis = (void *)nope, .frame = (void *)nope, .axis_source = (void *)nope, .axis_stop = (void *)nope, .axis_discrete = (void *)nope};
void (*win_key)(int code, bool down);   // a keyboard, for a game that asks for it (on these screens vesperd reads it)
static void k_map(void *d, struct wl_keyboard *k, uint32_t f, int32_t fd, uint32_t n) { (void)d; (void)k; (void)f; (void)n; close(fd); }
static void k_key(void *d, struct wl_keyboard *k, uint32_t s, uint32_t t, uint32_t c, uint32_t st) { (void)d; (void)k; (void)s; (void)t; if (win_key) win_key((int)c, st == 1); }
static const struct wl_keyboard_listener kl = {.keymap = k_map, .enter = (void *)nope, .leave = (void *)nope, .key = k_key, .modifiers = (void *)nope, .repeat_info = (void *)nope}; static struct wl_keyboard *keys;
static void s_caps(void *d, struct wl_seat *s, uint32_t c) { (void)d; if ((c & WL_SEAT_CAPABILITY_KEYBOARD) && !keys && win_key) { keys = wl_seat_get_keyboard(s); wl_keyboard_add_listener(keys, &kl, NULL); } if ((c & WL_SEAT_CAPABILITY_POINTER) && !mouse) { mouse = wl_seat_get_pointer(s); wl_pointer_add_listener(mouse, &ml, NULL); } } static const struct wl_seat_listener sl = {.capabilities = s_caps, .name = (void *)nope};
static void glob(void *d, struct wl_registry *r, uint32_t id, const char *i, uint32_t v) {
  (void)d; if (!strcmp(i, "wl_compositor")) comp = wl_registry_bind(r, id, &wl_compositor_interface, v < 4 ? v : 4); else if (!strcmp(i, "xdg_wm_base")) { wm = wl_registry_bind(r, id, &xdg_wm_base_interface, 1); xdg_wm_base_add_listener(wm, &wml, NULL); } else if (!strcmp(i, "wl_seat")) { seat = wl_registry_bind(r, id, &wl_seat_interface, v < 5 ? v : 5); wl_seat_add_listener(seat, &sl, NULL); } }
static const struct wl_registry_listener rl = {glob, (void *)nope};
static void x_conf(void *d, struct xdg_surface *s, uint32_t n) { (void)d; xdg_surface_ack_configure(s, n); configured = true; } static const struct xdg_surface_listener xl = {x_conf};
static void t_conf(void *d, struct xdg_toplevel *t, int32_t w, int32_t h, struct wl_array *a) { (void)d; (void)t; (void)a; if (w > 0 && h > 0) { nw = w; nh = h; } } static void t_close(void *d, struct xdg_toplevel *t) { (void)d; (void)t; alive = false; } static const struct xdg_toplevel_listener tl = {.configure = t_conf, .close = t_close};
static void done(void *d, struct wl_callback *c, uint32_t t) { (void)d; (void)t; wl_callback_destroy(c); if (c == cb) cb = NULL; } static const struct wl_callback_listener cl = {done};

bool win_open(bool clear) {
  clear_ = clear; dpy = wl_display_connect(NULL); if (!dpy) { vlog("no compositor"); return false; } struct wl_registry *r = wl_display_get_registry(dpy); wl_registry_add_listener(r, &rl, NULL); wl_display_roundtrip(dpy); if (!comp || !wm) return false;
  sf = wl_compositor_create_surface(comp); xs = xdg_wm_base_get_xdg_surface(wm, sf); xdg_surface_add_listener(xs, &xl, NULL); top = xdg_surface_get_toplevel(xs); xdg_toplevel_add_listener(top, &tl, NULL); xdg_toplevel_set_title(top, win_name); xdg_toplevel_set_app_id(top, "vesper"); xdg_toplevel_set_fullscreen(top, NULL); wl_surface_commit(sf);
  while (!configured) if (wl_display_dispatch(dpy) < 0) return false; if (!nw) { nw = 1280; nh = 720; } W = nw; H = nh; alive = true;
  PFNEGLGETPLATFORMDISPLAYEXTPROC gpd = (void *)eglGetProcAddress("eglGetPlatformDisplayEXT"); ed = gpd ? gpd(EGL_PLATFORM_WAYLAND_KHR, dpy, NULL) : eglGetDisplay((EGLNativeDisplayType)dpy); if (!eglInitialize(ed, NULL, NULL)) { vlog("no EGL"); return false; } eglBindAPI(EGL_OPENGL_ES_API);
  EGLint ca[] = {EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 0, EGL_NONE}, n = 0; EGLConfig c; if (!eglChooseConfig(ed, ca, &c, 1, &n) || !n) return false;
  EGLint xa[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE}; ec = eglCreateContext(ed, c, EGL_NO_CONTEXT, xa); ew = wl_egl_window_create(sf, W, H); es = eglCreateWindowSurface(ed, c, (EGLNativeWindowType)ew, NULL); if (!eglMakeCurrent(ed, es, es, ec)) return false; eglSwapInterval(ed, 0); return gfx_init();
}
void win_close(void) { if (!dpy) return; eglMakeCurrent(ed, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT); eglTerminate(ed); wl_display_flush(dpy); wl_display_disconnect(dpy); dpy = NULL; }
int win_fd(void) { return wl_display_get_fd(dpy); }
bool win_pump(void) {   // read what has come, without waiting for more
  while (wl_display_prepare_read(dpy)) if (wl_display_dispatch_pending(dpy) < 0) return false; wl_display_flush(dpy); struct pollfd p = {.fd = win_fd(), .events = POLLIN}; if (poll(&p, 1, 0) > 0) { if (wl_display_read_events(dpy) < 0) return false; } else wl_display_cancel_read(dpy); return wl_display_dispatch_pending(dpy) >= 0 && alive;
}
bool win_ready(void) { return !cb; }
void win_size(int *w, int *h) { if (nw != W || nh != H) { W = nw; H = nh; wl_egl_window_resize(ew, W, H, 0, 0); } *w = W; *h = H; }
void win_swap(void) { if (!clear_) { struct wl_region *r = wl_compositor_create_region(comp); wl_region_add(r, 0, 0, W, H); wl_surface_set_opaque_region(sf, r); wl_region_destroy(r); } cb = wl_surface_frame(sf); wl_callback_add_listener(cb, &cl, NULL); eglSwapBuffers(ed, es); sent = now_ms(); }
int64_t win_waiting(void) { return cb ? now_ms() - sent : 0; }
