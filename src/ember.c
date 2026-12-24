// vesper-ember: the screen while the console starts, before there is anything to draw it with: the V V, and under it, in words,
// what is being done (whoever does it writes a line into /run/vesper-note). It draws straight onto the kernel's own picture, so it
// is there a few seconds after power, needs no graphics driver, and shows again whenever the compositor goes. "." rests it.
//   vesper-ember [note]        VV_EMBER=<WxH:out.ppm:seconds> draws into a file, for the desk
#define _GNU_SOURCE
#include "common.h"
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/kd.h>
#include <math.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "../vendor/stb_image.h"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../vendor/stb_truetype.h"

static int W, H, bpp, line_; static uint8_t *fb; static uint32_t *px, *under; static struct fb_var_screeninfo vi; static stbtt_fontinfo font; static bool letters; static float K;   // K: real pixels to a unit, 1080 to the height
static void show(int y0, int y1) {                       // our picture onto the screen's, in the screen's own kind of pixel
  if (y0 < 0) y0 = 0; if (y1 > H) y1 = H; if (!fb) return;
  for (int y = y0; y < y1; y++) { uint8_t *o = fb + (size_t)(y + (int)vi.yoffset) * (size_t)line_; const uint32_t *s = px + (size_t)y * (size_t)W;
    for (int x = 0; x < W; x++) { uint32_t c = s[x], r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255, v = r >> (8 - vi.red.length) << vi.red.offset | g >> (8 - vi.green.length) << vi.green.offset | b >> (8 - vi.blue.length) << vi.blue.offset; if (bpp == 32) ((uint32_t *)(void *)o)[x] = v; else ((uint16_t *)(void *)o)[x] = (uint16_t)v; } }
}
static uint32_t blend(uint32_t a, uint32_t b, int k) { uint32_t o = 0; for (int s = 0; s < 24; s += 8) { int p = (int)(a >> s & 255), q = (int)(b >> s & 255); o |= (uint32_t)(p + (q - p) * k / 255) << s; } return o; }
static void clean(int y0, int y1) { if (y0 < 0) y0 = 0; if (y1 > H) y1 = H; if (y1 > y0) memcpy(px + (size_t)y0 * (size_t)W, under + (size_t)y0 * (size_t)W, (size_t)(y1 - y0) * (size_t)W * 4); }
static void words(const char *s, float size, float base, uint32_t col, float a) {   // one line, in the middle
  if (!letters) return; float z = stbtt_ScaleForPixelHeight(&font, size * K), w = 0; for (const char *c = s; *c; c++) { int adv, l; stbtt_GetCodepointHMetrics(&font, *c, &adv, &l); w += (float)adv * z; } float x = ((float)W - w) / 2;
  for (const char *c = s; *c; c++) { int adv, l, gw, gh, ox, oy; stbtt_GetCodepointHMetrics(&font, *c, &adv, &l); unsigned char *b = stbtt_GetCodepointBitmapSubpixel(&font, z, z, x - floorf(x), 0, *c, &gw, &gh, &ox, &oy);
    for (int j = 0; b && j < gh; j++) for (int i = 0; i < gw; i++) { int X = (int)floorf(x) + ox + i, Y = (int)(base * K) + oy + j; if (X >= 0 && X < W && Y >= 0 && Y < H) { uint32_t *p = &px[(size_t)Y * (size_t)W + (size_t)X]; *p = blend(*p, col, (int)((float)b[j * gw + i] * a)); } }
    if (b) stbtt_FreeBitmap(b, NULL); x += (float)adv * z; }
}
static void bar(float t) {                               // a light that goes to and fro: something is being done, and nobody knows how long it takes
  int y0 = (int)(962 * K), y1 = y0 + (K > .8f ? 3 : 2), w = (int)(320 * K), x0 = (W - w) / 2; clean(y0, y1); float at = .5f - .5f * cosf(t * 1.9f);
  for (int y = y0; y < y1; y++) for (int x = 0; x < w; x++) { float d = ((float)x / (float)w - at) / .16f, k = expf(-d * d); uint32_t *p = &px[(size_t)y * (size_t)W + (size_t)(x0 + x)]; *p = blend(blend(*p, 0xffffff, 26), 0xe8bc55, (int)(k * 255)); } show(y0, y1);
}
static void ground(void) {                               // the very picture the kernel has shown and the screens go on with (share/art/splash.png), laid over the whole height
  char p[400]; size_t n; int w = 0, h = 0, c; char *b = read_all(fmts(p, sizeof p, "%s/art/splash.png", dir_share()), &n); unsigned char *d = b ? stbi_load_from_memory((stbi_uc *)b, (int)n, &w, &h, &c, 3) : NULL; free(b); memset(under, 0, (size_t)W * (size_t)H * 4); if (!d) return; float z = (float)h / (float)H;
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float u = ((float)x + .5f - (float)W / 2) * z + (float)w / 2 - .5f, v = ((float)y + .5f) * z - .5f; if (u < 0 || v < 0 || u >= (float)(w - 1) || v >= (float)(h - 1)) continue; int i = (int)u, j = (int)v; float fu = u - (float)i, fv = v - (float)j; const unsigned char *q = d + (j * w + i) * 3; uint32_t o = 0;
    for (int k = 0; k < 3; k++) { float a = (float)q[k] * (1 - fu) + (float)q[k + 3] * fu, e = (float)q[k + w * 3] * (1 - fu) + (float)q[k + 3 + w * 3] * fu; o = o << 8 | (uint32_t)(a * (1 - fv) + e * fv + .5f); } under[(size_t)y * (size_t)W + (size_t)x] = o; } stbi_image_free(d);
}
static size_t mapped; static ino_t mine;                  // the picture we draw on. The firmware's is there first; the graphics driver then puts its own in its place, under the same name
static bool screen(void) {
  struct stat st; if (stat("/dev/fb0", &st) || st.st_ino == mine) return false; int f = open("/dev/fb0", O_RDWR | O_CLOEXEC); if (f < 0) return false; struct fb_fix_screeninfo fi; struct fb_var_screeninfo v; if (ioctl(f, FBIOGET_VSCREENINFO, &v) || ioctl(f, FBIOGET_FSCREENINFO, &fi) || v.xres < 320 || v.yres < 200 || (v.bits_per_pixel != 32 && v.bits_per_pixel != 16)) { close(f); return false; }
  uint8_t *m = mmap(NULL, fi.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0); close(f); if (m == MAP_FAILED) { mine = st.st_ino; vlog("the picture cannot be written to"); return false; } if (fb) munmap(fb, mapped); fb = m; mapped = fi.smem_len; mine = st.st_ino; vi = v; bpp = (int)v.bits_per_pixel; line_ = (int)fi.line_length; W = (int)v.xres; H = (int)v.yres; vlog("drawing on %.16s, %dx%d, %d bits, after %d ms", fi.id, W, H, bpp, (int)now_ms()); return true;
}
static bool ready(void) { K = (float)H / 1080; free(px); free(under); px = malloc((size_t)W * (size_t)H * 4); under = malloc((size_t)W * (size_t)H * 4); if (!px || !under) return false; ground(); memcpy(px, under, (size_t)W * (size_t)H * 4); return true; }
int main(int argc, char **argv) {
  const char *note = argc > 1 ? argv[1] : NOTE, *desk = getenv("VV_EMBER"); char out[300] = "", line[200] = "", was[200] = ""; float secs = 0; int tty = -1;
  if (desk) { if (sscanf(desk, "%dx%d:%299[^:]:%f", &W, &H, out, &secs) != 4) return 2; }
  else {
    for (int i = 0; i < 1200 && !screen(); i++) usleep(50000); if (!fb) { vlog("no picture of the kernel's to draw on"); return 0; } tty = open("/dev/tty0", O_RDWR | O_CLOEXEC | O_NOCTTY);
  }
  signal(SIGCHLD, SIG_IGN); if (!desk) read_ahead("warm");      // while the card is looked over, the screens' programs are fetched
  if (!ready()) return 1; char p[400]; char *ttf = read_all(fmts(p, sizeof p, "%s/fonts/Barlow-Medium.ttf", dir_share()), NULL); letters = ttf && stbtt_InitFont(&font, (unsigned char *)ttf, 0);
  bool fresh = true, weak = false; int long_ = 0; int64_t t0 = now_ms(), since = t0, asked = 0; bool whole = true; float in = 0;
  for (;;) {
    int64_t now = now_ms(); if (now - asked > 200) { asked = now; if (!desk && screen()) { if (!ready()) return 1; whole = fresh = true; } if (read_line(note, line, sizeof line) <= 0) snprintf(line, sizeof line, "Starting"); int v = low_power(); if ((v > 0) != weak) { weak = v > 0; fresh = true; } }
    bool rest = !strcmp(line, "."); if (rest) { snprintf(was, sizeof was, "."); usleep(500000); continue; }
    int mode = KD_GRAPHICS; if (tty >= 0 && !ioctl(tty, KDGETMODE, &mode) && mode == KD_TEXT) { ioctl(tty, KDSETMODE, KD_GRAPHICS); whole = fresh = true; }   // the kernel's letters would be written over us; when the compositor goes, it leaves them on
    if (strcmp(line, was)) { since = now; in = 0; long_ = 0; snprintf(was, sizeof was, "%s", line); fresh = true; } int s = (int)((now - since) / 1000); if (s >= 10 && s != long_) { long_ = s; fresh = true; }
    if (fresh || in < 1) { bool all = whole; whole = false; in = fminf(1, in + .2f); fresh = false; int y0 = (int)(890 * K), y1 = H; clean(y0, y1); words(line, 34, 932, 0xd8d0e4, in); if (long_) { char q[60]; words(fmts(q, sizeof q, "%d s", long_), 24, 1002, 0x8d86a0, 1); } if (weak) words("Low power: the console runs slowly. It wants 5 V and 2.5 A, and a short cable", 26, 1046, 0xf0a840, 1); show(all ? 0 : y0, y1); }
    bar((float)(now - t0) / 1000); if (desk && (float)(now - t0) / 1000 > secs) { FILE *f = fopen(out, "wb"); if (!f) return 1; fprintf(f, "P6 %d %d 255\n", W, H); for (int i = 0; i < W * H; i++) { fputc((int)(px[i] >> 16 & 255), f); fputc((int)(px[i] >> 8 & 255), f); fputc((int)(px[i] & 255), f); } fclose(f); return 0; } usleep(50000);
  }
}
