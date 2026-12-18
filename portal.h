#pragma once
#ifdef MINUTKA_PORTAL
#include <gio/gio.h>
struct Portal {
    static constexpr auto bus = "org.freedesktop.portal.Desktop";
    static constexpr auto object = "/org/freedesktop/portal/desktop";
    static constexpr auto iface = "org.freedesktop.portal.GlobalShortcuts";
    GDBusConnection *conn = nullptr;
    std::string active, pending, request, trigger;
    int key = 0, mods = 0, serial = 0;
    bool down = false;
    void close(std::string &path) {
        if (!path.empty())
            g_dbus_connection_call(conn, bus, path.c_str(), "org.freedesktop.portal.Session", "Close",
                                   nullptr, nullptr, G_DBUS_CALL_FLAGS_NONE, 1000, nullptr, nullptr, nullptr);
        path.clear();
    }
    bool send(const char *method, GVariant *args) {
        auto reply =
            g_dbus_connection_call_sync(conn, bus, object, iface, method, args, G_VARIANT_TYPE("(o)"),
                                        G_DBUS_CALL_FLAGS_NONE, 1200, nullptr, nullptr);
        if (!reply)
            return false;
        const char *path;
        g_variant_get(reply, "(&o)", &path);
        request = path;
        g_variant_unref(reply);
        return true;
    }
    static void signal(GDBusConnection *, const char *, const char *path, const char *, const char *name,
                       GVariant *args, void *context) {
        auto &p = *static_cast<Portal *>(context);
        if (!strcmp(name, "Response")) {
            if (p.request != path)
                return;
            p.request.clear();
            guint code;
            GVariant *values;
            g_variant_get(args, "(u@a{sv})", &code, &values);
            bool ok = false;
            if (!code && p.pending.empty()) {
                const char *session;
                if (g_variant_lookup(values, "session_handle", "&s", &session) &&
                    g_variant_is_object_path(session)) {
                    p.pending = session;
                    GVariantBuilder opts;
                    g_variant_builder_init(&opts, G_VARIANT_TYPE_VARDICT);
                    g_variant_builder_add(&opts, "{sv}", "description",
                                          g_variant_new_string("Zobrazit nebo skrýt Minutku"));
                    g_variant_builder_add(&opts, "{sv}", "preferred_trigger",
                                          g_variant_new_string(p.trigger.c_str()));
                    GVariantBuilder shortcuts;
                    g_variant_builder_init(&shortcuts, G_VARIANT_TYPE("a(sa{sv})"));
                    g_variant_builder_add(&shortcuts, "(sa{sv})", "toggle", &opts);
                    ok = p.send("BindShortcuts",
                                g_variant_new("(oa(sa{sv})sa{sv})", session, &shortcuts, "", nullptr));
                }
            } else if (!code) {
                auto list = g_variant_lookup_value(values, "shortcuts", G_VARIANT_TYPE("a(sa{sv})"));
                if (list) {
                    for (gsize i = 0; i < g_variant_n_children(list); i++) {
                        const char *id;
                        GVariant *props;
                        g_variant_get_child(list, i, "(&s@a{sv})", &id, &props);
                        const char *desc = nullptr;
                        if (!strcmp(id, "toggle") &&
                            g_variant_lookup(props, "trigger_description", "&s", &desc) && *desc)
                            ok = true;
                        g_variant_unref(props);
                    }
                    g_variant_unref(list);
                }
                if (ok) {
                    p.close(p.active);
                    p.active.swap(p.pending);
                    p.down = false;
                    post(101);
                }
            }
            g_variant_unref(values);
            if (!ok) {
                p.close(p.pending);
                post(102);
            }
        } else if (!strcmp(name, "Activated") || !strcmp(name, "Deactivated")) {
            const char *session;
            const char *id;
            g_variant_get_child(args, 0, "&o", &session);
            g_variant_get_child(args, 1, "&s", &id);
            if (p.active != session || strcmp(id, "toggle"))
                return;
            bool press = !strcmp(name, "Activated");
            if (press && !p.down)
                post(-2);
            p.down = press;
        }
    }
    bool bind(int k, int m) {
        if (!k) {
            request.clear();
            close(pending);
            close(active);
            return true;
        }
        if (!request.empty())
            return false;
        if (!conn) {
            conn = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, nullptr);
            if (!conn)
                return false;
            g_dbus_connection_set_exit_on_close(conn, false);
            for (const char *i : {"org.freedesktop.portal.Request", iface})
                g_dbus_connection_signal_subscribe(conn, bus, i, nullptr, nullptr, nullptr,
                                                   G_DBUS_SIGNAL_FLAGS_NONE, signal, this, nullptr);
        }
        key = k;
        mods = m;
        trigger =
            std::string(m & 1 ? "CTRL+" : "") + (m & 2 ? "ALT+" : "") + (m & 4 ? "SHIFT+" : "") + char(k);
        GVariantBuilder opts;
        g_variant_builder_init(&opts, G_VARIANT_TYPE_VARDICT);
        std::string token = "minutka" + std::to_string(++serial);
        g_variant_builder_add(&opts, "{sv}", "session_handle_token", g_variant_new_string(token.c_str()));
        return send("CreateSession", g_variant_new("(a{sv})", &opts));
    }
    void poll() {
        if (conn)
            while (g_main_context_iteration(nullptr, false)) {
            }
    }
};
#else
struct Portal {
    int key = 0, mods = 0;
    std::string request;
    bool bind(int k, int) { return !k; }
    void poll() {}
};
#endif
Portal portal;
