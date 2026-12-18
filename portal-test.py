"""Private D-Bus only. Run inside dbus-run-session with a headless compositor."""
import dbus
import dbus.service
import dbus.mainloop.glib
import subprocess
from gi.repository import GLib

dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
name = dbus.service.BusName("org.freedesktop.portal.Desktop", bus, do_not_queue=True)
iface = "org.freedesktop.portal.GlobalShortcuts"
root = "/org/freedesktop/portal/desktop"
session = root + "/session/test/minutka"
loop = GLib.MainLoop()
passed = False

class Request(dbus.service.Object):
    @dbus.service.signal("org.freedesktop.portal.Request", signature="ua{sv}")
    def Response(self, status, result):
        pass

class Mock(dbus.service.Object):
    @dbus.service.method(iface, in_signature="a{sv}", out_signature="o")
    def CreateSession(self, options):
        assert options["session_handle_token"]
        GLib.timeout_add(100, create.Response, 0, {"session_handle":session})
        return create.__dbus_object_path__

    @dbus.service.method(iface, in_signature="oa(sa{sv})sa{sv}", out_signature="o")
    def BindShortcuts(self, handle, shortcuts, parent, options):
        assert handle == session
        assert shortcuts[0][0] == "toggle"
        assert shortcuts[0][1]["preferred_trigger"] == "CTRL+ALT+M"
        info = dbus.Array([("toggle", {"trigger_description":"Ctrl+Alt+M"})], signature="(sa{sv})")
        GLib.timeout_add(100, bind.Response, 0, {"shortcuts":info})
        GLib.timeout_add(1200, self.check)
        return bind.__dbus_object_path__

    @dbus.service.signal(iface, signature="osta{sv}")
    def Activated(self, session, shortcut, timestamp, options):
        pass

    @dbus.service.signal(iface, signature="osta{sv}")
    def Deactivated(self, session, shortcut, timestamp, options):
        pass

    def check(self):
        subprocess.run(["grim","/tmp/before.png"],check=True)
        self.Activated(session,"toggle",1,{})
        self.Activated(session,"toggle",2,{})
        GLib.timeout_add(600, self.reveal)

    def reveal(self):
        subprocess.run(["grim","/tmp/during.png"],check=True)
        self.Deactivated(session,"toggle",3,{})
        self.Activated(session,"toggle",4,{})
        GLib.timeout_add(600, self.done)

    def done(self):
        global passed
        subprocess.run(["grim","/tmp/after.png"],check=True)
        passed = True
        loop.quit()

create = Request(bus, root+"/request/test/create")
bind = Request(bus, root+"/request/test/bind")
mock = Mock(bus, root)
GLib.timeout_add(8000, loop.quit)
app = subprocess.Popen(["/tmp/b/minutka","15"])
try:
    loop.run()
    assert passed and app.poll() is None
finally:
    app.terminate()
    app.wait()
