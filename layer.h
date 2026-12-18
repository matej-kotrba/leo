#pragma once
#ifdef MINUTKA_LAYER
#include <wayland-client.h>
#include "layer-client.h"
#include <vector>
struct Layer {
    wl_display *display = nullptr;
    wl_registry *registry = nullptr;
    zwlr_layer_shell_v1 *shell = nullptr;
    zwlr_layer_surface_v1 *role = nullptr;
    wl_surface *surface = nullptr;
    std::vector<std::pair<uint32_t, wl_output *>> outputs;
    int screen = -1;
    bool configured = false, closed = false;
    static void add(void *ptr, wl_registry *registry, uint32_t name, const char *iface, uint32_t version) {
        auto &l = *static_cast<Layer *>(ptr);
        if (!strcmp(iface, "zwlr_layer_shell_v1") && version >= 4)
            l.shell =
                (zwlr_layer_shell_v1 *)wl_registry_bind(registry, name, &zwlr_layer_shell_v1_interface, 4);
        if (!strcmp(iface, "wl_output"))
            l.outputs.emplace_back(name,
                                   (wl_output *)wl_registry_bind(registry, name, &wl_output_interface, 1));
    }
    static void remove(void *ptr, wl_registry *, uint32_t name) {
        auto &l = *static_cast<Layer *>(ptr);
        for (auto i = l.outputs.begin(); i != l.outputs.end(); ++i)
            if (i->first == name) {
                wl_output_destroy(i->second);
                l.outputs.erase(i);
                l.screen = -1;
                break;
            }
    }
    SDL_Window *create() {
        display = (wl_display *)SDL_GetPointerProperty(
            SDL_GetGlobalProperties(), SDL_PROP_GLOBAL_VIDEO_WAYLAND_WL_DISPLAY_POINTER, nullptr);
        if (!display)
            return nullptr;
        registry = wl_display_get_registry(display);
        static const wl_registry_listener events = {add, remove};
        wl_registry_add_listener(registry, &events, this);
        wl_display_roundtrip(display);
        if (!shell)
            return nullptr;
        auto p = SDL_CreateProperties();
        SDL_SetBooleanProperty(p, SDL_PROP_WINDOW_CREATE_WAYLAND_SURFACE_ROLE_CUSTOM_BOOLEAN, true);
        SDL_SetBooleanProperty(p, SDL_PROP_WINDOW_CREATE_HIGH_PIXEL_DENSITY_BOOLEAN, true);
        SDL_SetBooleanProperty(p, SDL_PROP_WINDOW_CREATE_TRANSPARENT_BOOLEAN, true);
        SDL_SetBooleanProperty(p, SDL_PROP_WINDOW_CREATE_OPENGL_BOOLEAN, true);
        SDL_SetNumberProperty(p, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, 100);
        SDL_SetNumberProperty(p, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, 100);
        auto window = SDL_CreateWindowWithProperties(p);
        SDL_DestroyProperties(p);
        if (window)
            surface = (wl_surface *)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
                                                           SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
        return window;
    }
    void hide() {
        if (!role)
            return;
        zwlr_layer_surface_v1_destroy(role);
        role = nullptr;
        configured = false;
        wl_surface_attach(surface, nullptr, 0, 0);
        wl_surface_commit(surface);
        wl_display_flush(display);
    }
    void place(int width, int height, const Pref &p, bool interactive) {
        if (!surface || p.screen != screen || closed)
            hide();
        if (!surface)
            return;
        if (!role) {
            screen = p.screen;
            closed = false;
            role = zwlr_layer_shell_v1_get_layer_surface(
                shell, surface, screen < int(outputs.size()) ? outputs[screen].second : nullptr,
                p.top ? 2 : 1, "minutka");
            static const zwlr_layer_surface_v1_listener listener = {
                [](void *data, zwlr_layer_surface_v1 *role, uint32_t serial, uint32_t, uint32_t) {
                    zwlr_layer_surface_v1_ack_configure(role, serial);
                    static_cast<Layer *>(data)->configured = true;
                },
                [](void *data, zwlr_layer_surface_v1 *) { static_cast<Layer *>(data)->closed = true; }};
            zwlr_layer_surface_v1_add_listener(role, &listener, this);
        }
        zwlr_layer_surface_v1_set_size(role, width, height);
        zwlr_layer_surface_v1_set_layer(role, p.top ? 2 : 1);
        zwlr_layer_surface_v1_set_anchor(role, 1 | (p.anchor == 0 ? 4 : p.anchor == 2 ? 8 : 0));
        zwlr_layer_surface_v1_set_margin(role, p.margin, p.margin, 0, p.margin);
        zwlr_layer_surface_v1_set_exclusive_zone(role, 0);
        zwlr_layer_surface_v1_set_keyboard_interactivity(role, interactive ? 2 : 0);
        if (!configured) {
            wl_surface_commit(surface);
            wl_display_roundtrip(display);
        }
    }
};
#else
struct Layer {
    void *surface = nullptr;
    SDL_Window *create() { return nullptr; }
    void hide() {}
    void place(int, int, const Pref &, bool) {}
};
#endif
Layer layer;
