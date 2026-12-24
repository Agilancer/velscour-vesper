// Wi-Fi through iwd and Bluetooth through BlueZ. Both keep their world as objects on the system bus; we ask for the lot,
// ask again (not too often) whenever either says something has changed, and never wait for an answer.
#define _GNU_SOURCE
#include "ui.h"
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <stdlib.h>
#include <string.h>
#include <systemd/sd-bus.h>
#define IWD "net.connman.iwd"
#define BLZ "org.bluez"
Net N; static sd_bus *bus; static bool stale_w = true, stale_b = true; static int64_t asked_w, asked_b, looked; static char station[100], adapter[60], pass[80], passfor[160]; static char busy[100]; static struct { char path[160], known[160]; } knowns[48]; static int nknowns;

// one property's value, whatever its kind: a word into s, a number or yes/no into i
static int prop(sd_bus_message *m, char *s, size_t n, int *i) {
  const char *c; char t; if (sd_bus_message_peek_type(m, &t, &c) < 0) return -1; *i = 0; if (n) *s = 0; int r; if (!c || strlen(c) != 1 || !strchr("bsonqiuy", *c)) return sd_bus_message_skip(m, "v"); if ((r = sd_bus_message_enter_container(m, 'v', c)) < 0) return r;
  if (*c == 's' || *c == 'o') { const char *v; if ((r = sd_bus_message_read_basic(m, *c, &v)) < 0) return r; snprintf(s, n, "%s", v); } else { union { int32_t i; uint32_t u; int16_t n; uint16_t q; uint8_t y; } v = {0}; if ((r = sd_bus_message_read_basic(m, *c, &v)) < 0) return r; *i = *c == 'n' ? v.n : *c == 'q' ? v.q : *c == 'y' ? v.y : v.i; } return sd_bus_message_exit_container(m);
}
typedef void (*Each)(const char *path, const char *iface, const char *key, const char *s, int i);
static bool walk(sd_bus_message *m, Each fn) {   // a{oa{sa{sv}}}
  if (sd_bus_message_is_method_error(m, NULL) || sd_bus_message_enter_container(m, 'a', "{oa{sa{sv}}}") < 0) return false; const char *path, *iface, *key; char s[200]; int i;
  while (sd_bus_message_enter_container(m, 'e', "oa{sa{sv}}") > 0) { if (sd_bus_message_read(m, "o", &path) < 0 || sd_bus_message_enter_container(m, 'a', "{sa{sv}}") < 0) return false;
    while (sd_bus_message_enter_container(m, 'e', "sa{sv}") > 0) { if (sd_bus_message_read(m, "s", &iface) < 0 || sd_bus_message_enter_container(m, 'a', "{sv}") < 0) return false; fn(path, iface, NULL, NULL, 0); while (sd_bus_message_enter_container(m, 'e', "sv") > 0) { if (sd_bus_message_read(m, "s", &key) < 0 || prop(m, s, sizeof s, &i) < 0) return false; fn(path, iface, key, s, i); sd_bus_message_exit_container(m); } sd_bus_message_exit_container(m); sd_bus_message_exit_container(m); } sd_bus_message_exit_container(m); sd_bus_message_exit_container(m); } return true;
}

// ---- Wi-Fi ----
static Net F;                                           // the picture being put together; it is shown when it is whole
static WifiNet *wnet(const char *p) { for (int i = 0; i < F.nnets; i++) if (!strcmp(F.nets[i].path, p)) return &F.nets[i]; if (F.nnets == 48) return NULL; WifiNet *w = &F.nets[F.nnets++]; memset(w, 0, sizeof *w); snprintf(w->path, sizeof w->path, "%s", p); w->dbm = -100; return w; }
static void each_w(const char *p, const char *f, const char *k, const char *s, int i) {
  if (!strcmp(f, IWD ".Station")) { snprintf(station, sizeof station, "%s", p); F.wifi = true; if (k && !strcmp(k, "State")) snprintf(F.state, sizeof F.state, "%.23s", s); if (k && !strcmp(k, "Scanning")) F.scanning = i; }
  else if (!strcmp(f, IWD ".Network")) { WifiNet *w = wnet(p); if (!w || !k) return; if (!strcmp(k, "Name")) snprintf(w->name, sizeof w->name, "%.69s", s); else if (!strcmp(k, "Type")) snprintf(w->type, sizeof w->type, "%.11s", s); else if (!strcmp(k, "Connected")) w->on = i; else if (!strcmp(k, "KnownNetwork")) { w->known = true; if (nknowns < 48) { snprintf(knowns[nknowns].path, 160, "%s", p); snprintf(knowns[nknowns++].known, 160, "%s", s); } } }
}
static int by_strength(const void *a, const void *b) { const WifiNet *x = a, *y = b; if (x->on != y->on) return y->on - x->on; return y->dbm - x->dbm; }
static int got_order(sd_bus_message *m, void *u, sd_bus_error *e) {
  (void)u; (void)e; const char *p; int16_t d; if (!sd_bus_message_is_method_error(m, NULL) && sd_bus_message_enter_container(m, 'a', "(on)") >= 0) while (sd_bus_message_read(m, "(on)", &p, &d) > 0) { WifiNet *w = wnet(p); if (w) w->dbm = d / 100; }
  qsort(F.nets, (size_t)F.nnets, sizeof *F.nets, by_strength); int o = 0; for (int i = 0; i < F.nnets; i++) if (F.nets[i].name[0] && (F.nets[i].dbm > -100 || F.nets[i].on)) F.nets[o++] = F.nets[i]; F.nnets = o; memcpy(N.nets, F.nets, sizeof N.nets); N.nnets = o; N.wifi = F.wifi; N.scanning = F.scanning; memcpy(N.state, F.state, sizeof N.state); N.ssid[0] = 0; if (o && N.nets[0].on) memcpy(N.ssid, N.nets[0].name, sizeof N.ssid); moving = true; return 0;
}
static int got_w(sd_bus_message *m, void *u, sd_bus_error *e) { (void)u; (void)e; F.nnets = 0; F.wifi = F.scanning = false; F.state[0] = 0; nknowns = 0; if (!walk(m, each_w) || !F.wifi) { N.wifi = false; N.nnets = 0; return 0; } sd_bus_call_method_async(bus, NULL, IWD, station, IWD ".Station", "GetOrderedNetworks", got_order, NULL, ""); return 0; }
static int joined(sd_bus_message *m, void *u, sd_bus_error *e) {
  (void)u; (void)e; const sd_bus_error *x = sd_bus_message_get_error(m); if (x) { bool no = strstr(x->name, "Failed") || strstr(x->name, "InvalidFormat"); if (!strstr(x->name, "Aborted")) { snprintf(N.note, sizeof N.note, "%s", no ? "That password was not taken" : strstr(x->name, "InProgress") ? "Still busy with the last one" : "Could not join that network"); sound(S_NO); } } else { snprintf(N.note, sizeof N.note, "Joined"); sound(S_OK); } memset(pass, 0, sizeof pass); stale_w = true; return 0;
}
static int a_pass(sd_bus_message *m, void *u, sd_bus_error *e) { (void)u; const char *p; if (sd_bus_message_read(m, "o", &p) < 0 || !*pass || strcmp(p, passfor)) return sd_bus_error_set(e, IWD ".Agent.Error.Canceled", "no password"); return sd_bus_reply_method_return(m, "s", pass); }
static int a_ok(sd_bus_message *m, void *u, sd_bus_error *e) { (void)u; (void)e; return sd_bus_reply_method_return(m, NULL); }
static const sd_bus_vtable w_agent[] = {SD_BUS_VTABLE_START(0), SD_BUS_METHOD("Release", "", "", a_ok, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("RequestPassphrase", "o", "s", a_pass, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("Cancel", "s", "", a_ok, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_VTABLE_END};
static int nothing(sd_bus_message *m, void *u, sd_bus_error *e) { (void)m; (void)u; (void)e; return 0; }
void wifi_scan(void) { if (bus && N.wifi && !N.scanning) { sd_bus_call_method_async(bus, NULL, IWD, station, IWD ".Station", "Scan", nothing, NULL, ""); N.scanning = true; } }
void wifi_join(const WifiNet *w, const char *p) { if (!bus) return; snprintf(pass, sizeof pass, "%s", p ? p : ""); snprintf(passfor, sizeof passfor, "%s", w->path); snprintf(N.note, sizeof N.note, "Joining %.60s", w->name); sd_bus_message *m = NULL; if (sd_bus_message_new_method_call(bus, &m, IWD, w->path, IWD ".Network", "Connect") >= 0) sd_bus_call_async(bus, NULL, m, joined, NULL, 60 * 1000000ull); sd_bus_message_unref(m); }
void wifi_forget(const WifiNet *w) { for (int i = 0; bus && i < nknowns; i++) if (!strcmp(knowns[i].path, w->path)) sd_bus_call_method_async(bus, NULL, IWD, knowns[i].known, IWD ".KnownNetwork", "Forget", nothing, NULL, ""); stale_w = true; }

// ---- Bluetooth ----
static BtDev *bdev(const char *p) { for (int i = 0; i < F.ndevs; i++) if (!strcmp(F.devs[i].path, p)) return &F.devs[i]; if (F.ndevs == 32) return NULL; BtDev *d = &F.devs[F.ndevs++]; memset(d, 0, sizeof *d); snprintf(d->path, sizeof d->path, "%s", p); d->rssi = -127; return d; }
static bool powered, trusted_[32];
static void each_b(const char *p, const char *f, const char *k, const char *s, int i) {
  if (!strcmp(f, BLZ ".Adapter1")) { if (F.bt && strcmp(adapter, p)) return; snprintf(adapter, sizeof adapter, "%s", p); F.bt = true; if (k && !strcmp(k, "Powered")) powered = i; if (k && !strcmp(k, "Discovering")) F.finding = i; }
  else if (!strcmp(f, BLZ ".Device1")) { BtDev *d = bdev(p); if (!d || !k) return; if (!strcmp(k, "Name")) snprintf(d->name, sizeof d->name, "%.79s", s); else if (!strcmp(k, "Icon")) snprintf(d->icon, sizeof d->icon, "%.29s", s); else if (!strcmp(k, "Address")) snprintf(d->addr, sizeof d->addr, "%.19s", s); else if (!strcmp(k, "Paired")) d->paired = i; else if (!strcmp(k, "Connected")) d->on = i; else if (!strcmp(k, "RSSI")) d->rssi = i; else if (!strcmp(k, "Trusted")) trusted_[d - F.devs] = i; }
}
static int by_use(const void *a, const void *b) { const BtDev *x = a, *y = b; int p = (x->on * 8 + x->paired * 4 + x->pad * 2), q = (y->on * 8 + y->paired * 4 + y->pad * 2); return p != q ? q - p : y->rssi - x->rssi; }
static void trust(const char *path) { sd_bus_call_method_async(bus, NULL, BLZ, path, "org.freedesktop.DBus.Properties", "Set", nothing, NULL, "ssv", BLZ ".Device1", "Trusted", "b", 1); }
static int got_b(sd_bus_message *m, void *u, sd_bus_error *e) {
  (void)u; (void)e; F.ndevs = 0; F.bt = F.finding = powered = false; memset(trusted_, 0, sizeof trusted_); if (!walk(m, each_b)) { N.bt = false; return 0; } if (F.bt && !powered) sd_bus_call_method_async(bus, NULL, BLZ, adapter, "org.freedesktop.DBus.Properties", "Set", nothing, NULL, "ssv", BLZ ".Adapter1", "Powered", "b", 1);
  static const char *const known[] = {"controller", "gamepad", "xbox", "8bitdo", "dualsense", "dualshock", "joy-con", "pro control", "joystick", "stadia", "luna"}; int o = 0;
  for (int i = 0; i < F.ndevs; i++) { BtDev *d = &F.devs[i]; if (d->paired && !trusted_[i]) trust(d->path); d->pad = !strcmp(d->icon, "input-gaming"); for (size_t k = 0; k < sizeof known / sizeof *known; k++) if (strcasestr(d->name, known[k])) d->pad = true; d->busy = !strcmp(d->path, busy); if (d->name[0] && (d->paired || d->pad || !strncmp(d->icon, "input", 5))) F.devs[o++] = *d; }
  F.ndevs = o; qsort(F.devs, (size_t)o, sizeof *F.devs, by_use); memcpy(N.devs, F.devs, sizeof N.devs); N.ndevs = o; N.bt = F.bt; N.finding = F.finding; moving = true; return 0;
}
static int linked(sd_bus_message *m, void *u, sd_bus_error *e) { (void)u; (void)e; const sd_bus_error *x = sd_bus_message_get_error(m); if (x && !strstr(x->name, "AlreadyConnected")) { snprintf(N.note, sizeof N.note, "It did not answer. Hold its pairing button and try again"); sound(S_NO); } else { snprintf(N.note, sizeof N.note, "Controller connected"); sound(S_OK); bt_find(false); } *busy = 0; stale_b = true; return 0; }
static void connect_to(const char *path) { sd_bus_message *m = NULL; trust(path); if (sd_bus_message_new_method_call(bus, &m, BLZ, path, BLZ ".Device1", "Connect") >= 0) sd_bus_call_async(bus, NULL, m, linked, NULL, 30 * 1000000ull); sd_bus_message_unref(m); }
static int paired(sd_bus_message *m, void *u, sd_bus_error *e) { const sd_bus_error *x = sd_bus_message_get_error(m); if (x && !strstr(x->name, "AlreadyExists")) return linked(m, u, e); connect_to(busy); return 0; }
void bt_join(const BtDev *d) { if (!bus || *busy) return; snprintf(busy, sizeof busy, "%s", d->path); snprintf(N.note, sizeof N.note, "Pairing with %.70s", d->name); if (d->paired) { connect_to(busy); return; } sd_bus_message *m = NULL; if (sd_bus_message_new_method_call(bus, &m, BLZ, d->path, BLZ ".Device1", "Pair") >= 0) sd_bus_call_async(bus, NULL, m, paired, NULL, 40 * 1000000ull); sd_bus_message_unref(m); }
void bt_forget(const BtDev *d) { if (bus) sd_bus_call_method_async(bus, NULL, BLZ, adapter, BLZ ".Adapter1", "RemoveDevice", nothing, NULL, "o", d->path); stale_b = true; }
void bt_find(bool on) { if (!bus || !N.bt || on == N.finding) return; sd_bus_call_method_async(bus, NULL, BLZ, adapter, BLZ ".Adapter1", on ? "StartDiscovery" : "StopDiscovery", nothing, NULL, ""); N.finding = on; }
static int a_pin(sd_bus_message *m, void *u, sd_bus_error *e) { (void)u; (void)e; return sd_bus_reply_method_return(m, "s", "0000"); } static int a_key(sd_bus_message *m, void *u, sd_bus_error *e) { (void)u; (void)e; return sd_bus_reply_method_return(m, "u", 0u); }
static int a_auth(sd_bus_message *m, void *u, sd_bus_error *e) { (void)u; const char *p; if (sd_bus_message_read(m, "o", &p) < 0) return -1; for (int i = 0; i < N.ndevs; i++) if (!strcmp(N.devs[i].path, p) && (N.devs[i].paired || !strcmp(p, busy))) return sd_bus_reply_method_return(m, NULL); return !strcmp(p, busy) ? sd_bus_reply_method_return(m, NULL) : sd_bus_error_set(e, BLZ ".Error.Rejected", "not asked for"); }   // only what was chosen on the screen may come in
static const sd_bus_vtable b_agent[] = {SD_BUS_VTABLE_START(0), SD_BUS_METHOD("Release", "", "", a_ok, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("Cancel", "", "", a_ok, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("RequestPinCode", "o", "s", a_pin, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("RequestPasskey", "o", "u", a_key, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("DisplayPinCode", "os", "", a_ok, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("DisplayPasskey", "ouq", "", a_ok, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("RequestConfirmation", "ou", "", a_auth, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("RequestAuthorization", "o", "", a_auth, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_METHOD("AuthorizeService", "os", "", a_auth, SD_BUS_VTABLE_UNPRIVILEGED), SD_BUS_VTABLE_END};

// ---- the whole ----
static void agents(void) { sd_bus_call_method_async(bus, NULL, IWD, "/net/connman/iwd", IWD ".AgentManager", "RegisterAgent", nothing, NULL, "o", "/vesper/wifi"); sd_bus_call_method_async(bus, NULL, BLZ, "/org/bluez", BLZ ".AgentManager1", "RegisterAgent", nothing, NULL, "os", "/vesper/bt", "NoInputNoOutput"); sd_bus_call_method_async(bus, NULL, BLZ, "/org/bluez", BLZ ".AgentManager1", "RequestDefaultAgent", nothing, NULL, "o", "/vesper/bt"); }
static int stir_w(sd_bus_message *m, void *u, sd_bus_error *e) { (void)m; (void)u; (void)e; stale_w = true; return 0; } static int stir_b(sd_bus_message *m, void *u, sd_bus_error *e) { (void)m; (void)u; (void)e; stale_b = true; return 0; }
static int came(sd_bus_message *m, void *u, sd_bus_error *e) { (void)u; (void)e; const char *n, *a, *b; if (sd_bus_message_read(m, "sss", &n, &a, &b) >= 0 && (!strcmp(n, IWD) || !strcmp(n, BLZ))) { stale_w = stale_b = true; if (*b) agents(); } return 0; }
static int64_t next_; static int tries_;
static void bus_open(void) {                               // (while the console starts there may be no bus yet: it is asked for again every second)
  next_ = now_ms() + (tries_ < 60 ? 1000 : 30000); if (sd_bus_open_system(&bus) < 0) { bus = NULL; if (++tries_ == 60) vlog("no system bus: no Wi-Fi or Bluetooth here"); return; } sd_bus_add_object_vtable(bus, NULL, "/vesper/wifi", IWD ".Agent", w_agent, NULL); sd_bus_add_object_vtable(bus, NULL, "/vesper/bt", BLZ ".Agent1", b_agent, NULL);
  sd_bus_match_signal_async(bus, NULL, IWD, NULL, NULL, NULL, stir_w, NULL, NULL); sd_bus_match_signal_async(bus, NULL, BLZ, NULL, NULL, NULL, stir_b, NULL, NULL); sd_bus_match_signal_async(bus, NULL, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "NameOwnerChanged", came, NULL, NULL); agents();
}
void net_open(int in) { next_ = now_ms() + in; if (!in) bus_open(); }
void net_close(void) { next_ = 0; if (!bus) return; if (N.finding) bt_find(false); sd_bus_flush(bus); sd_bus_close_unref(bus); bus = NULL; }
int net_poll(struct pollfd *p) { if (!bus) return 0; int e = sd_bus_get_events(bus); *p = (struct pollfd){.fd = sd_bus_get_fd(bus), .events = (short)(e < 0 ? POLLIN : e)}; return 1; }
void net_pump(void) {
  int64_t t = now_ms(); if (!bus && next_ && t >= next_) bus_open(); if (bus) { for (int i = 0; i < 200; i++) { int r = sd_bus_process(bus, NULL); if (r < 0) { vlog("the bus is gone"); sd_bus_unref(bus); bus = NULL; return; } if (!r) break; }
    if (stale_w && t - asked_w > 400) { stale_w = false; asked_w = t; sd_bus_call_method_async(bus, NULL, IWD, "/", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects", got_w, NULL, ""); } if (stale_b && t - asked_b > 400) { stale_b = false; asked_b = t; sd_bus_call_method_async(bus, NULL, BLZ, "/", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects", got_b, NULL, ""); } }
  if (t - looked < 2000 && looked) return; looked = t; struct ifaddrs *a = NULL; bool wired = false, on = false; char ip[48] = ""; if (!getifaddrs(&a)) { for (struct ifaddrs *i = a; i; i = i->ifa_next) if (i->ifa_addr && i->ifa_addr->sa_family == AF_INET && (i->ifa_flags & IFF_RUNNING) && !(i->ifa_flags & IFF_LOOPBACK)) { on = true; bool w = strncmp(i->ifa_name, "wl", 2); if (w || !*ip) inet_ntop(AF_INET, &((struct sockaddr_in *)(void *)i->ifa_addr)->sin_addr, ip, sizeof ip); wired |= w; } freeifaddrs(a); } if (on != N.online || wired != N.wired) moving = true; N.online = on; N.wired = wired; memcpy(N.ip, ip, sizeof ip);
}
