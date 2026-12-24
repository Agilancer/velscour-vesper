#!/usr/bin/env python3
"""iwd and BlueZ, made up, for a desk that has neither: Wi-Fi networks to join (the password is "lantern99") and controllers to
pair. Start a private bus and point both sides at it:
   export DBUS_SYSTEM_BUS_ADDRESS=$(dbus-daemon --session --fork --print-address=1)
   python3 tests/fake_radio.py >radio.log &     tools/desk.sh start          (needs python3-dbus and python3-gi)
It says on its output what it is asked."""
import os, sys, dbus, dbus.service, dbus.mainloop.glib; from gi.repository import GLib
dbus.mainloop.glib.DBusGMainLoop(set_as_default=True); W, B = 'net.connman.iwd', 'org.bluez'
buses = {n: dbus.bus.BusConnection(os.environ['DBUS_SYSTEM_BUS_ADDRESS']) for n in (W, B)}; world = {W: {}, B: {}}; agent = {}   # (each service on a connection of its own, as they are)
OM, PR = 'org.freedesktop.DBus.ObjectManager', 'org.freedesktop.DBus.Properties'; log = lambda *a: print(*a, flush=True)
class Thing(dbus.service.Object):
    def __init__(s, path, faces): n = W if path.startswith('/net') else B; s.path, s.faces = path, faces; world[n][path] = s; super().__init__(buses[n], path)
    @dbus.service.method(PR, 'ssv')
    def Set(s, f, k, v): s.put(f, k, v); log('set', s.path, k, v)
    @dbus.service.signal(PR, 'sa{sv}as')
    def PropertiesChanged(s, f, c, i): pass
    def put(s, f, k, v): s.faces[f][k] = v; s.PropertiesChanged(f, {k: v}, [])
class Error(dbus.DBusException):
    def __init__(s, n): super().__init__(n); s._dbus_error_name = n
class Root(dbus.service.Object):
    def __init__(s, name, path): s.n = name; super().__init__(buses[name], path)
    @dbus.service.method(OM, '', 'a{oa{sa{sv}}}')
    def GetManagedObjects(s): return {dbus.ObjectPath(p): {f: dbus.Dictionary(v, signature='sv') for f, v in t.faces.items()} for p, t in world[s.n].items()}
    @dbus.service.signal(OM, 'oa{sa{sv}}')
    def InterfacesAdded(s, p, f): pass
class Agents(Root):
    @dbus.service.method(W + '.AgentManager', 'o', '', sender_keyword='who')
    def RegisterAgent(s, p, who=None): agent['w'] = (who, p); log('iwd agent', p)
class BtAgents(Root):
    @dbus.service.method(B + '.AgentManager1', 'os', '', sender_keyword='who')
    def RegisterAgent(s, p, c, who=None): agent['b'] = (who, p); log('bluez agent', p, c)
    @dbus.service.method(B + '.AgentManager1', 'o', '')
    def RequestDefaultAgent(s, p): log('default agent')
class Station(Thing):
    @dbus.service.method(W + '.Station')
    def Scan(s): log('scan'); s.put(W + '.Station', 'Scanning', True); GLib.timeout_add(700, lambda: s.put(W + '.Station', 'Scanning', False))
    @dbus.service.method(W + '.Station', '', 'a(on)')
    def GetOrderedNetworks(s): return dbus.Array([(dbus.ObjectPath(n.path), dbus.Int16(n.dbm * 100)) for n in nets], signature='(on)')
class Network(Thing):
    def __init__(s, i, name, kind, dbm, known=False):
        s.dbm = dbm; f = {'Name': name, 'Type': kind, 'Connected': False}
        if known: f['KnownNetwork'] = dbus.ObjectPath(f'/net/connman/iwd/known{i}')
        super().__init__(f'/net/connman/iwd/0/3/net{i}', {W + '.Network': f})
    @dbus.service.method(W + '.Network', '', '', async_callbacks=('yes', 'no'))
    def Connect(s, yes, no):
        log('connect', s.faces[W + '.Network']['Name']); sta.put(W + '.Station', 'State', 'connecting')
        def end(good, err=None):
            if not good: sta.put(W + '.Station', 'State', 'disconnected'); return no(Error(err))
            for n in nets: n.put(W + '.Network', 'Connected', n is s)
            s.put(W + '.Network', 'KnownNetwork', dbus.ObjectPath('/net/connman/iwd/known9')); sta.put(W + '.Station', 'State', 'connected'); yes()
        if s.faces[W + '.Network']['Type'] == 'open' or 'KnownNetwork' in s.faces[W + '.Network']: return GLib.timeout_add(500, lambda: end(True) and False) and None
        who, p = agent['w']; buses[W].get_object(who, p, introspect=False).RequestPassphrase(dbus.ObjectPath(s.path), dbus_interface=W + '.Agent', reply_handler=lambda w: (log('password', 'right' if w == 'lantern99' else 'wrong'), GLib.timeout_add(500, lambda: end(w == 'lantern99', W + '.Failed') and False)), error_handler=lambda e: (log('no password', e), end(False, W + '.Aborted')))
class Known(Thing):
    @dbus.service.method(W + '.KnownNetwork')
    def Forget(s):
        log('forget', s.path); world[W].pop(s.path, None)
        for n in nets: n.faces[W + '.Network'].pop('KnownNetwork', None); n.PropertiesChanged(W + '.Network', {}, ['KnownNetwork'])
class Adapter(Thing):
    @dbus.service.method(B + '.Adapter1', 'a{sv}')
    def SetDiscoveryFilter(s, f): log('filter', dict(f))
    @dbus.service.method(B + '.Adapter1')
    def StartDiscovery(s): log('discovery on'); s.put(B + '.Adapter1', 'Discovering', True); GLib.timeout_add(600, lambda: found() and False)
    @dbus.service.method(B + '.Adapter1')
    def StopDiscovery(s): log('discovery off'); s.put(B + '.Adapter1', 'Discovering', False)
    @dbus.service.method(B + '.Adapter1', 'o')
    def RemoveDevice(s, p): log('remove', p); world[B].pop(str(p), None); s.PropertiesChanged(B + '.Adapter1', {}, [])
class Device(Thing):
    def __init__(s, mac, name, icon, **k): super().__init__('/org/bluez/hci0/dev_' + mac.replace(':', '_'), {B + '.Device1': {'Address': mac, 'Name': name, 'Alias': name, 'Icon': icon, 'Paired': False, 'Trusted': False, 'Connected': False, 'RSSI': dbus.Int16(-60)} | k})
    @dbus.service.method(B + '.Device1', '', '', async_callbacks=('yes', 'no'))
    def Pair(s, yes, no): log('pair', s.faces[B + '.Device1']['Name']); GLib.timeout_add(700, lambda: (s.put(B + '.Device1', 'Paired', True), yes()) and False)
    @dbus.service.method(B + '.Device1')
    def Connect(s): log('connect', s.faces[B + '.Device1']['Name']); s.put(B + '.Device1', 'Connected', True)
def found():
    for a in (('AA:BB:CC:00:00:01', 'Xbox Wireless Controller', 'input-gaming'), ('AA:BB:CC:00:00:02', 'Somebody\'s Headphones', 'audio-headset'), ('AA:BB:CC:00:00:03', 'DualSense Wireless Controller', 'input-gaming')):
        if '/org/bluez/hci0/dev_' + a[0].replace(':', '_') not in world[B]: d = Device(*a); slash[B].InterfacesAdded(dbus.ObjectPath(d.path), d.faces)
slash = {n: Root(n, '/') for n in (W, B)}; iwdagents, btagents = Agents(W, '/net/connman/iwd'), BtAgents(B, '/org/bluez')
sta = Station('/net/connman/iwd/0/3', {W + '.Station': {'State': 'disconnected', 'Scanning': False}})
nets = [Network(0, 'Bellmourn', 'psk', -48), Network(1, 'The Library (guests)', 'open', -61), Network(2, 'A neighbour whose network has quite a long name', 'psk', -74), Network(3, 'Offices', '8021x', -83)]
known = Known('/net/connman/iwd/known9', {W + '.KnownNetwork': {'Name': 'Bellmourn'}})
adapter = Adapter('/org/bluez/hci0', {B + '.Adapter1': {'Address': '00:11:22:33:44:55', 'Powered': False, 'Discovering': False}})
names = [dbus.service.BusName(n, buses[n]) for n in (W, B)]; log('ready'); GLib.MainLoop().run()
