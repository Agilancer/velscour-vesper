// fakepad <vid> <pid> <name>: a controller made of nothing, for tests on a machine that has none. It takes lines from
// its input: "a 1", "a 0", "lx -20000", "hat -1 0", and says "rumble <strong> <weak>" when it is made to shake.
#include <errno.h>
#include <fcntl.h>
#include <linux/uinput.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
static int fd; static void put(int t, int c, int v) { struct input_event e = {.type = (__u16)t, .code = (__u16)c, .value = v}; if (write(fd, &e, sizeof e) < 0) perror("write"); }
int main(int argc, char **argv) {
  if (argc < 4 || (fd = open("/dev/uinput", O_RDWR | O_NONBLOCK)) < 0) { perror("uinput"); return 1; } setvbuf(stdout, NULL, _IOLBF, 0);
  static const struct { const char *n; int c; } B[] = {{"a", BTN_A}, {"b", BTN_B}, {"x", BTN_X}, {"y", BTN_Y}, {"lb", BTN_TL}, {"rb", BTN_TR}, {"back", BTN_SELECT}, {"start", BTN_START}, {"guide", BTN_MODE}, {"l3", BTN_THUMBL}, {"r3", BTN_THUMBR}}; static const struct { const char *n; int c, lo, hi; } A[] = {{"lx", ABS_X, -32768, 32767}, {"ly", ABS_Y, -32768, 32767}, {"rx", ABS_RX, -32768, 32767}, {"ry", ABS_RY, -32768, 32767}, {"lt", ABS_Z, 0, 255}, {"rt", ABS_RZ, 0, 255}, {"hx", ABS_HAT0X, -1, 1}, {"hy", ABS_HAT0Y, -1, 1}};
  ioctl(fd, UI_SET_EVBIT, EV_KEY); ioctl(fd, UI_SET_EVBIT, EV_ABS); ioctl(fd, UI_SET_EVBIT, EV_FF); ioctl(fd, UI_SET_FFBIT, FF_RUMBLE); for (size_t i = 0; i < sizeof B / sizeof *B; i++) ioctl(fd, UI_SET_KEYBIT, B[i].c);
  for (size_t i = 0; i < sizeof A / sizeof *A; i++) { ioctl(fd, UI_SET_ABSBIT, A[i].c); struct uinput_abs_setup a = {.code = (__u16)A[i].c, .absinfo = {.minimum = A[i].lo, .maximum = A[i].hi}}; ioctl(fd, UI_ABS_SETUP, &a); }
  struct uinput_setup u = {.id = {.bustype = BUS_USB, .vendor = (__u16)strtol(argv[1], NULL, 16), .product = (__u16)strtol(argv[2], NULL, 16), .version = 0x114}, .ff_effects_max = 16}; snprintf(u.name, sizeof u.name, "%s", argv[3]); if (ioctl(fd, UI_DEV_SETUP, &u) || ioctl(fd, UI_DEV_CREATE)) { perror("create"); return 1; } puts("ready");
  struct ff_effect fx[16]; memset(fx, 0, sizeof fx); struct pollfd p[2] = {{.fd = 0, .events = POLLIN}, {.fd = fd, .events = POLLIN}};
  while (poll(p, 2, -1) >= 0) {
    if (p[1].revents) { struct input_event e; while (read(fd, &e, sizeof e) == sizeof e) { if (e.type == EV_UINPUT && e.code == UI_FF_UPLOAD) { struct uinput_ff_upload q = {.request_id = (__u32)e.value}; ioctl(fd, UI_BEGIN_FF_UPLOAD, &q); if (q.effect.id >= 0 && q.effect.id < 16) fx[q.effect.id] = q.effect; q.retval = 0; ioctl(fd, UI_END_FF_UPLOAD, &q); } else if (e.type == EV_UINPUT && e.code == UI_FF_ERASE) { struct uinput_ff_erase q = {.request_id = (__u32)e.value}; ioctl(fd, UI_BEGIN_FF_ERASE, &q); q.retval = 0; ioctl(fd, UI_END_FF_ERASE, &q); } else if (e.type == EV_FF && e.code < 16) printf("rumble %d %d\n", e.value ? fx[e.code].u.rumble.strong_magnitude : 0, e.value ? fx[e.code].u.rumble.weak_magnitude : 0); } }
    if (p[0].revents) { static char l[4000]; static size_t n; ssize_t k = read(0, l + n, sizeof l - n - 1); if (k <= 0) break; n += (size_t)k; l[n] = 0; char *q; while ((q = strchr(l, '\n'))) { *q = 0; char w[20]; int v; if (sscanf(l, "%19s %d", w, &v) == 2) { for (size_t i = 0; i < sizeof B / sizeof *B; i++) if (!strcmp(w, B[i].n)) put(EV_KEY, B[i].c, v); for (size_t i = 0; i < sizeof A / sizeof *A; i++) if (!strcmp(w, A[i].n)) put(EV_ABS, A[i].c, v); put(EV_SYN, SYN_REPORT, 0); } n -= (size_t)(q + 1 - l); memmove(l, q + 1, n + 1); } }
  }
  ioctl(fd, UI_DEV_DESTROY); return 0;
}
