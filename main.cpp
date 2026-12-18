#include "platform.h"
#include <SDL3/SDL_main.h>
#include "preferences.h"
#include "draw.h"
#include "layer.h"
#include "portal.h"
#include <iostream>
Pref pref;
Timer timerModel;
SDL_Window *win;
SDL_Renderer *renderer;
SDL_AudioStream *stream;
string config;
bool wayland = false, running = true, expanded = false, settings = false, keyboard = false, recording = false,
     conflict = false;
int focusIndex = 2, hover = -1, preview = 1, W, H, baseW, baseH, screenCount = 1;
int screenX, screenY;
bool moved = false;
Native *native;
void sound() {
    if (pref.mute || !pref.volume)
        return;
    if (!stream) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
            return;
        SDL_AudioSpec spec{SDL_AUDIO_F32, 1, 48000};
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!stream)
            return;
        SDL_ResumeAudioStreamDevice(stream);
    }
    vector<float> samples(38400);
    for (int i = 0; i < 38400; i++)
        for (int k = 0; k < 2; k++) {
            double t = i / 48000. - .15 * k;
            if (t > 0)
                samples[i] += pref.volume * .0038 * sin(6.2831853 * (k ? 659.255 : 523.251) * t) *
                              (1 - exp(-65 * t)) * exp(-9 * t) * min(1., (38400 - i) / 1400.);
        }
    SDL_PutAudioStreamData(stream, samples.data(), samples.size() * sizeof(float));
    SDL_FlushAudioStream(stream);
}
void layout() {
    auto state = timerModel.state;
    float z = pref.scale();
    baseW = round((state == Timer::Done ? 52 : pref.style == 0 ? 76 : pref.style == 1 ? 176 : 132) * z);
    baseH = round((state == Timer::Done ? 52 : pref.style == 0 ? 76 : pref.style == 1 ? 52 : 42) * z);
    W = baseW;
    H = baseH;
    if (state == Timer::Pick) {
        W = 340;
        H = 170;
    } else if (expanded) {
        W = state == Timer::Done ? 180 : 332;
        H += 58;
    }
    if (settings) {
        W = 418;
        H = baseH + 510;
    }
}
int anchorX(int width) { return (W - width) * pref.anchor / 2; }
void showPassive() {
#ifdef __linux__
    if (displayX) {
        auto props = SDL_GetWindowProperties(win);
        auto d = static_cast<Display *>(
            SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr));
        Window id = SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
        unsigned long zero = 0;
        XChangeProperty(d, id, XInternAtom(d, "_NET_WM_USER_TIME", False), XInternAtom(d, "CARDINAL", False),
                        32, PropModeReplace, reinterpret_cast<unsigned char *>(&zero), 1);
    }
#endif
    SDL_SetWindowFocusable(win, false);
    SDL_ShowWindow(win);
    SDL_SyncWindow(win);
    SDL_SetWindowFocusable(win, true);
}
float coordinates = 1;
int nativeWidth = 0;
void place() {
    int oldW = nativeWidth;
    layout();
    int count = 0;
    auto displays = SDL_GetDisplays(&count);
    if (!count)
        return;
    screenCount = count;
    if (pref.screen >= count) {
        pref.screen = 0;
        moved = false;
    }
    SDL_Rect d{};
    if (!SDL_GetDisplayUsableBounds(displays[pref.screen], &d))
        SDL_GetDisplayBounds(displays[pref.screen], &d);
#ifndef __APPLE__
    if (!wayland)
        coordinates = max(1.f, SDL_GetDisplayContentScale(displays[pref.screen]));
#endif
    SDL_free(displays);
    int width = round(W * coordinates), height = round(H * coordinates),
        margin = round(pref.margin * coordinates);
    nativeWidth = width;
    if (!moved) {
        screenX = d.x + margin + (d.w - 2 * margin - width) * pref.anchor / 2;
        screenY = d.y + margin;
    } else
        screenX += (oldW - width) * pref.anchor / 2;
    screenX = clamp(screenX, d.x, max(d.x, d.x + d.w - width));
    screenY = clamp(screenY, d.y, max(d.y, d.y + d.h - height));
    SDL_SetWindowSize(win, width, height);
    if (layer.surface && !timerModel.hidden)
        layer.place(W, H, pref, settings || timerModel.state == Timer::Pick || keyboard);
    if (!wayland)
        SDL_SetWindowPosition(win, screenX, screenY);
    if (bool(SDL_GetWindowFlags(win) & SDL_WINDOW_ALWAYS_ON_TOP) != bool(pref.top))
        SDL_SetWindowAlwaysOnTop(win, pref.top);
}
struct ControlCell {
    int x, y, w, h;
    function<void()> action;
    bool contains(float a, float b) { return a >= x && a < x + w && b >= y && b < y + h; }
};
vector<ControlCell> buttons;
void collapse() {
    expanded = settings = keyboard = recording = false;
    focusIndex = hover = -1;
}
Ms morph = 0;
void start(int i) {
    if (win && timerModel.state == Timer::Pick && !reduceMotion())
        morph = systemMs();
    timerModel.command(i, nowMs());
    pref.choice = i;
    collapse();
}
void changeKey(int k, int mods) {
    if (wayland && k) {
        conflict = !portal.bind(k, mods);
        recording = false;
        return;
    }
    if (wayland)
        portal.bind(0, 0);
    conflict = !native->bindKey(k, mods);
    if (!conflict) {
        pref.key = k;
        pref.mods = mods;
    }
    recording = false;
}
Canvas paint(Ms now, float scale) {
    auto t = palettes[pref.color];
    Canvas c(W, H, scale, t);
    buttons.clear();
    auto button = [&](int x, int y, int w, int h, string text, bool selected, function<void()> action,
                      int size = 13) {
        int id = buttons.size();
        buttons.push_back({x, y, w, h, action});
        if (keyboard && focusIndex == id)
            c.box(x - 3, y - 3, w + 6, h + 6, 15, t.fill);
        c.box(x, y, w, h, 12, selected ? t.ink : hover == id ? t.empty : 0xffffff);
        c.label(x + w * .5, y + h * .5, text, size, selected ? t.bg : t.ink);
    };
    auto panel = [&](int x, int y, int w, int h, int radius) {
        c.box(x, y, w, h, radius, t.fill, 110);
        c.box(x + 1, y + 1, w - 2, h - 2, radius - 1, t.bg, 236);
    };
    auto state = timerModel.state;
    if (state == Timer::Pick && !settings) {
        panel(0, 0, W, H, 26);
        c.icon(18, 14, 36);
        c.label(134, 32, "Kolik minut?", 18, t.ink);
        for (int i = 0; i < 6; i++)
            button(
                16 + i % 3 * 105, 61 + i / 3 * 48, 98, 41, to_string(lengths[i]), i == pref.choice,
                [i] { start(i); }, 17);
        button(281, 17, 42, 30, "•••", false, [] {
            settings = true;
            focusIndex = 0;
        });
        return c;
    }
    int x = anchorX(baseW), mid = x + baseW / 2;
    panel(x, 0, baseW, baseH, baseH / 2);
    if (state == Timer::Done && !settings) {
        buttons.push_back({x, 0, baseW, baseH, [] { start(pref.choice); }});
        float r = baseH * .19f, y = baseH * .5f;
        if (keyboard && focusIndex == 0)
            c.arc(mid, y, baseH * .42, 2, 1, t.fill);
        c.arc(mid, y, r, baseH * .055f, .87, t.ink);
        for (int i = 0; i < r * .62; i++)
            for (int sign : {1, -1})
                c.box(mid - 1 - i, y - r - 1 + sign * i, 3, 3, 1.5, t.ink);
    } else
        c.widget(mid, baseH * .5, pref.style, state == Timer::Pick ? 1 : timerModel.fraction(now),
                 state == Timer::Pick ? lengths[pref.choice] : timerModel.minutes(now), pref.scale(),
                 state == Timer::Pause);
    if (!expanded && !settings)
        return c;
    int y = baseH + 6;
    panel(0, y, W, H - y, 19);
    if (!settings) {
        if (state == Timer::Done)
            button(10, y + 9, 160, 34, "Změnit čas", false, [] {
                timerModel.stop();
                collapse();
            });
        else {
            button(8, y + 9, 95, 34, state == Timer::Pause ? "Pokračovat" : "Pauza", true,
                   [] { timerModel.pause(nowMs()); });
            button(109, y + 9, 64, 34, "Stop", false, [] {
                timerModel.stop();
                collapse();
            });
            button(179, y + 9, 63, 34, "Skrýt", false, [] {
                timerModel.hidden = true;
                collapse();
            });
            button(248, y + 9, 76, 34, "Nastavit", false, [] {
                settings = true;
                focusIndex = 0;
            });
        }
        return c;
    }
    auto title = [&](int offset, string text) { c.label(76, y + offset, text, 15, t.ink); };
    title(23, "Vzhled");
    button(188, y + 9, 105, 29, "Hotovo", true, [] { collapse(); });
    button(301, y + 9, 104, 29, "Ukončit", false, [] { running = false; });
    for (int i = 0; i < 3; i++) {
        int l = 13 + i * 133;
        button(l, y + 48, 126, 82, "", false, [i] { pref.style = i; });
        if (pref.style == i)
            c.box(l + 30, y + 124, 66, 3, 1.5, t.fill);
        double frac = preview == 0 ? 1 : preview == 1 ? .5 : .05;
        c.widget(l + 63, y + 78, i, frac, ceil(frac * lengths[pref.choice]), .66, false);
        c.label(l + 63, y + 111, vector<string>{"Kruh", "Kapsle", "Kostky"}[i], 13, t.ink);
        button(l, y + 138, 126, 27, vector<string>{"100 %", "50 %", "5 %"}[i], preview == i,
               [i] { preview = i; });
        button(l, y + 173, 126, 30, vector<string>{"Máta", "Meruňka", "Šeřík"}[i], pref.color == i,
               [i] { pref.color = i; });
        c.box(l + 9, y + 182, 12, 12, 6, palettes[i].fill);
        button(l, y + 211, 126, 28, vector<string>{"80 %", "100 %", "125 %"}[i], pref.size == i,
               [i] { pref.size = i; });
    }
    title(260, "Umístění");
    button(144, y + 246, 123, 28, "Monitor " + to_string(pref.screen + 1), false, [] {
        pref.screen = (pref.screen + 1) % screenCount;
        moved = false;
    });
    button(276, y + 246, 129, 28, "Vždy nahoře", pref.top, [] { pref.top = !pref.top; });
    for (int i = 0; i < 3; i++)
        button(13 + i * 95, y + 280, 88, 28, vector<string>{"Vlevo", "Střed", "Vpravo"}[i], pref.anchor == i,
               [i] {
                   pref.anchor = i;
                   moved = false;
               });
    button(299, y + 280, 106, 28, to_string(pref.margin) + " px", false, [] {
        pref.margin = (pref.margin + 8) % 40;
        moved = false;
    });
    c.label(209, y + 323,
            wayland && !layer.surface ? "Wayland řídí polohu i připnutí. Použijte pravidlo okna." : "", 11,
            t.ink);
    title(350, "Zvuk");
    button(144, y + 336, 123, 28, "Ztlumit", pref.mute, [] { pref.mute = !pref.mute; });
    button(276, y + 336, 129, 28, "Přehrát ukázku", false, sound, 12);
    button(13, y + 371, 78, 27, "−", false, [] { pref.volume = max(0, pref.volume - 5); });
    c.box(102, y + 382, 155, 6, 3, t.empty);
    if (pref.volume)
        c.box(102, y + 382, 1.55 * pref.volume, 6, 3, t.fill);
    c.label(292, y + 385, to_string(pref.volume) + " %", 13, t.ink);
    button(327, y + 371, 78, 27, "+", false, [] { pref.volume = min(100, pref.volume + 5); });
    title(421, "Zkratka");
    string shortcut = pref.key ? string(pref.mods & 1 ? "Ctrl+" : "") + (pref.mods & 2 ? "Alt+" : "") +
                                     (pref.mods & 4 ? "Shift+" : "") + char(pref.key)
                               : "Vypnuto";
    button(
        133, y + 407, 147, 29, recording ? "Stiskněte…" : shortcut, recording, [] { recording = true; }, 12);
    button(285, y + 407, 120, 29, "Vypnout", false, [] { changeKey(0, 0); });
    button(13, y + 445, 117, 30, "Výchozí", false, [] { changeKey('M', 3); });
    c.label(268, y + 460,
            wayland && !portal.request.empty() ? "Čekám na schválení"
            : wayland && conflict              ? "Přiřaďte minutka --toggle v systému"
            : conflict                         ? "Nelze přiřadit. Zkuste jinou zkratku."
                                               : "Ctrl nebo Alt + písmeno",
            12, t.ink);
    c.label(209, y + 488, "Minutka", 10, t.fill);
    return c;
}
SDL_Surface *surface(Canvas &c) {
    return SDL_CreateSurfaceFrom(c.w, c.h, SDL_PIXELFORMAT_ARGB8888, c.pixels.data(), 4 * c.w);
}
struct Transition {
    float value = 1, from = 1, to = 1;
    Ms began = 0;
    bool active = false;
    void update() {
        if (!active)
            return;
        float u = clamp((systemMs() - began) / 210.f, 0.f, 1.f);
        value = from + (to - from) * (1 - (1 - u) * (1 - u) * (1 - u));
        if (u >= 1) {
            value = to;
            active = false;
        }
    }
    void go(bool on) {
        update();
        from = value;
        to = on;
        began = systemMs();
        active = !reduceMotion() && from != to;
        if (!active)
            value = to;
    }
} visibility, drawer;
void draw(Ms now) {
    int width, height;
    SDL_GetWindowSizeInPixels(win, &width, &height);
    if (width <= 0)
        return;
    Canvas c(W, H, float(width) / W, palettes[pref.color]);
    if (morph) {
        float a = clamp((systemMs() - morph) / 230.f, 0.f, 1.f);
        float u = a * a * (3 - 2 * a);
        timerModel.state = Timer::Pick;
        c = paint(now, c.s);
        timerModel.state = Timer::Run;
        buttons.clear();
        for (auto &pixel : c.pixels)
            pixel = (pixel & 0xffffff) | (Uint32((pixel >> 24) * (1 - u)) << 24);
        int i = pref.choice;
        float w = 98 + (baseW - 98) * u, h = 41 + (baseH - 41) * u;
        float x = (16 + i % 3 * 105) * (1 - u) + anchorX(baseW) * u, y = (61 + i / 3 * 48) * (1 - u);
        c.box(x, y, w, h, 12 + (baseH * .5 - 12) * u, c.t.bg);
        if (u < .5)
            c.label(x + w / 2, y + h / 2, to_string(lengths[i]), 17 + u * 5, c.t.ink);
        else
            c.widget(x + w / 2, y + h / 2, pref.style, 1, lengths[i], pref.scale() * (.65f + .35f * u),
                     false);
    } else
        c = paint(now, c.s);
    auto s = surface(c);
    static int lastW = 0, lastH = 0, lastAnchor = -1;
    if (lastW != c.w || lastH != c.h || lastAnchor != pref.anchor) {
        if (!layer.surface)
            SDL_SetWindowShape(win, s);
        lastW = c.w;
        lastH = c.h;
        lastAnchor = pref.anchor;
    }
    auto tex = SDL_CreateTextureFromSurface(renderer, s);
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    float z = .90f + .1f * visibility.value;
    SDL_FRect dst{(1 - z) * width * pref.anchor / 2, (visibility.value - 1) * 8 * width / W, width * z,
                  height * z};
    if (visibility.value < 1) {
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaModFloat(tex, visibility.value);
    }
    if (!settings && timerModel.state != Timer::Pick && H > baseH && drawer.active) {
        float edge = baseH * float(height) / H;
        SDL_FRect top{0, 0, float(width), edge}, panel{0, edge, float(width), height - edge};
        SDL_RenderTexture(renderer, tex, &top, &top);
        float progress = drawer.value;
        panel.y += (8 * (1 - progress) - 1.4f * sin(3.14159265f * progress)) * width / W;
        auto src = panel;
        src.y = edge;
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaModFloat(tex, progress);
        SDL_RenderTexture(renderer, tex, &src, &panel);
    } else
        SDL_RenderTexture(renderer, tex, nullptr, &dst);
    SDL_RenderPresent(renderer);
    SDL_DestroyTexture(tex);
    SDL_DestroySurface(s);
}
#ifdef MINUTKA_CAPTURE
int main(int, char **) {
    for (string name : {"vyber", "beh", "pauza", "konec", "nastaveni", "kapsle", "kostky"}) {
        timerModel = Timer{};
        if (name != "vyber")
            timerModel.command(2, 0);
        if (name == "pauza")
            timerModel.pause(450000);
        if (name == "konec")
            timerModel.tick(900000);
        settings = name == "nastaveni";
        expanded = name == "pauza";
        pref.style = name == "kapsle" ? 1 : name == "kostky" ? 2 : 0;
        layout();
        auto c = paint(450000, 2);
        auto s = surface(c);
        SDL_SaveBMP(s, ("/tmp/" + name + ".bmp").c_str());
        SDL_DestroySurface(s);
    }
    return 0;
}
#else
int main(int argc, char **argv) {
    int cmd = argc == 1 ? -1 : argc == 2 ? parse(argv[1]) : -3;
    if (cmd == -3) {
        const char *message = "Použijte minutka [5 | 10 | 15 | 30 | 45 | 60 | --toggle]";
        cerr << message << endl;
#ifdef _WIN32
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Minutka", message, nullptr);
#endif
        return 2;
    }
    if (!primary(cmd) || cmd == -2)
        return 0;
    SDL_SetAppMetadata("Minutka", "0.1", "cz.mako.minutka");
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
    SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
    SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR, "0");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        cerr << SDL_GetError();
        return 1;
    }
    wayland = string(SDL_GetCurrentVideoDriver()) == "wayland";
    auto path = SDL_GetPrefPath("Minutka", "Minutka");
    if (path) {
        config = string(path) + "settings";
        SDL_free(path);
    }
    pref.load(config);
    timerModel.choice = pref.choice;
    focusIndex = pref.choice;
    if (cmd >= 0) {
        start(cmd);
        pref.save(config);
    }
    if (wayland)
        win = layer.create();
    if (!win)
        win = SDL_CreateWindow("Minutka", 100, 100,
                               SDL_WINDOW_TRANSPARENT | SDL_WINDOW_HIGH_PIXEL_DENSITY |
                                   SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN);
    if (!win)
        win = SDL_CreateWindow("Minutka", 100, 100, SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN);
    if (!win) {
        cerr << SDL_GetError();
        return 1;
    }
    auto ic = SDL_CreateSurfaceFrom(128, 128, SDL_PIXELFORMAT_RGBA32, seal, 512);
    SDL_SetWindowIcon(win, ic);
    SDL_DestroySurface(ic);
    renderer = SDL_CreateRenderer(win, nullptr);
    if (!renderer && layer.surface) {
        layer.surface = nullptr;
        SDL_DestroyWindow(win);
        win = SDL_CreateWindow("Minutka", 100, 100,
                               SDL_WINDOW_TRANSPARENT | SDL_WINDOW_HIGH_PIXEL_DENSITY |
                                   SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN);
        if (win)
            renderer = SDL_CreateRenderer(win, nullptr);
    }
    if (!renderer) {
        cerr << SDL_GetError();
        return 1;
    }
    {
        Native platform;
        native = &platform;
        changeKey(pref.key, pref.mods);
        place();
        if (cmd < 0) {
            SDL_ShowWindow(win);
            SDL_RaiseWindow(win);
        } else
            showPassive();
        bool dirty = true, visible = true, down = false, drag = false, inside = false;
        Uint64 previousPress = 0;
        float px = 0, py = 0;
        int pressed = -1;
        Ms deadline = 0, next = 0, last = nowMs();
        auto hit = [](float x, float y) {
            for (int i = 0; i < int(buttons.size()); i++)
                if (buttons[i].contains(x / coordinates, y / coordinates))
                    return i;
            return -1;
        };
        auto apply = [&] {
            if (!expanded || settings)
                drawer = Transition{};
            if (timerModel.state == Timer::Pick && !settings)
                focusIndex = pref.choice;
            SDL_SetWindowTitle(win, timerModel.state == Timer::Done ? "Spustit znovu" : "Minutka");
            pref.save(config);
            if (!morph)
                place();
            dirty = true;
            deadline = 0;
        };
        auto activate = [&](int id) {
            if (id >= 0 && id < int(buttons.size())) {
                auto action = buttons[id].action;
                action();
                apply();
            }
        };
        while (running) {
            platform.poll();
            portal.poll();
            Ms now = nowMs();
            if (morph) {
                dirty = true;
                if (systemMs() - morph >= 230 || timerModel.hidden) {
                    morph = 0;
                    place();
                }
            }
            auto before = timerModel.state;
            if (timerModel.tick(now, now - last > 1800))
                sound();
            last = now;
            if (before != timerModel.state) {
                SDL_SetWindowTitle(win, "Spustit znovu");
                if (!settings)
                    collapse();
                place();
                dirty = true;
            }
            if (bool(visibility.to) == timerModel.hidden) {
                visibility.go(!timerModel.hidden);
                dirty = true;
                if (!timerModel.hidden && !visible) {
                    visible = true;
                    place();
                    showPassive();
                }
            }
            if (visibility.active || drawer.active) {
                visibility.update();
                drawer.update();
                dirty = true;
            }
            if (visible && timerModel.hidden && !visibility.active) {
                down = drag = false;
                visible = false;
                layer.hide();
                SDL_HideWindow(win);
                inside = false;
                deadline = 0;
            }
            if (!drawer.active && !drawer.to && expanded && !settings) {
                expanded = false;
                drawer.value = drawer.to = 1;
                place();
                dirty = true;
            }
            if (deadline && systemMs() >= deadline && !settings && !down && !timerModel.hidden) {
                deadline = 0;
                if (!morph && !keyboard && timerModel.state != Timer::Pick &&
                    (expanded != inside || drawer.active)) {
                    if (inside && !expanded) {
                        expanded = true;
                        drawer.value = 0;
                        place();
                    }
                    drawer.go(inside);
                    dirty = true;
                }
            }
            bool live = visible && timerModel.state == Timer::Run;
            if (visible && (dirty || (live && now >= next))) {
                draw(now);
                dirty = false;
                next = now + 500;
                if (live)
                    next = min(next, now + (timerModel.remaining(now) - 1) % 60000 + 1);
            }
            int timeout = live                             ? max(1, int(next - now))
                          : timerModel.state == Timer::Run ? min<Ms>(1000, timerModel.remaining(now))
                                                           : -1;
            if (deadline && !down && !settings && !timerModel.hidden)
                timeout = timeout < 0 ? max(1, int(deadline - systemMs()))
                                      : min(timeout, max(1, int(deadline - systemMs())));
#ifdef __linux__
            if (displayX || wayland)
                timeout = timeout < 0 ? 100 : min(100, timeout);
#endif
            SDL_Event e;
            if (visibility.active || drawer.active || morph)
                timeout = 16;
            if (!SDL_WaitEventTimeout(&e, timeout))
                continue;
            if (morph && e.type >= SDL_EVENT_KEY_DOWN && e.type <= SDL_EVENT_MOUSE_WHEEL)
                continue;
            if (timerModel.hidden && e.type >= SDL_EVENT_MOUSE_MOTION && e.type <= SDL_EVENT_MOUSE_WHEEL)
                continue;
            switch (e.type) {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                running = false;
                break;
            case SDL_EVENT_USER:
                if (e.user.code >= 101) {
                    conflict = e.user.code == 102;
                    if (!conflict) {
                        pref.key = portal.key;
                        pref.mods = portal.mods;
                        pref.save(config);
                    }
                    dirty = true;
                    break;
                }
                timerModel.command(e.user.code, nowMs());
                pref.choice = timerModel.choice;
                collapse();
                apply();
                break;
            case SDL_EVENT_DISPLAY_REMOVED:
            case SDL_EVENT_DISPLAY_ADDED:
            case SDL_EVENT_DISPLAY_CONTENT_SCALE_CHANGED:
                moved = false;
                place();
                dirty = true;
                break;
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            case SDL_EVENT_WINDOW_EXPOSED:
                dirty = true;
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                keyboard = false;
                recording = false;
                if (!inside && expanded)
                    deadline = systemMs() + 300;
                dirty = true;
                break;
            case SDL_EVENT_WINDOW_MOUSE_ENTER:
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
                inside = e.type == SDL_EVENT_WINDOW_MOUSE_ENTER;
                if (!inside) {
                    hover = -1;
                    dirty = true;
                }
                if (!settings && !morph)
                    deadline = systemMs() + (inside ? 180 : 300);
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (e.button.button != SDL_BUTTON_LEFT)
                    break;
                // XTest can deliver the same physical press through core and XI2 events.
                if (previousPress && e.button.timestamp - previousPress < 40000000 && px == e.button.x &&
                    py == e.button.y)
                    break;
                previousPress = e.button.timestamp;
                keyboard = false;
                down = true;
                drag = false;
                px = e.button.x;
                py = e.button.y;
                pressed = hit(px, py);
                break;
            case SDL_EVENT_MOUSE_MOTION: {
                if (down && !wayland && (pressed < 0 || timerModel.state == Timer::Done) &&
                    py < baseH * coordinates) {
                    float dx = e.motion.x - px, dy = e.motion.y - py;
                    if (drag || abs(dx) + abs(dy) > 4) {
                        drag = moved = true;
                        screenX += round(dx);
                        screenY += round(dy);
                        SDL_SetWindowPosition(win, screenX, screenY);
                    }
                }
                int h = hit(e.motion.x, e.motion.y);
                if (hover != h) {
                    hover = h;
                    dirty = true;
                }
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (!down || e.button.button != SDL_BUTTON_LEFT)
                    break;
                down = false;
                if (!drag && pressed == hit(e.button.x, e.button.y)) {
                    if (pressed >= 0)
                        activate(pressed);
                    else if (timerModel.state != Timer::Pick && !settings) {
                        expanded = true;
                        focusIndex = 0;
                        keyboard = bool(layer.surface);
                        apply();
                    }
                }
                break;
            case SDL_EVENT_KEY_DOWN: {
                if (e.key.repeat)
                    break;
                auto k = e.key.key;
                if (recording) {
                    int m = (e.key.mod & SDL_KMOD_CTRL ? 1 : 0) | (e.key.mod & SDL_KMOD_ALT ? 2 : 0) |
                            (e.key.mod & SDL_KMOD_SHIFT ? 4 : 0);
                    if (k == SDLK_ESCAPE)
                        recording = false;
                    else if (k >= SDLK_A && k <= SDLK_Z && (m & 3))
                        changeKey(k - SDLK_A + 'A', m);
                    apply();
                    break;
                }
                if (k == SDLK_ESCAPE) {
                    collapse();
                    apply();
                    break;
                }
                keyboard = true;
                dirty = true;
                if (!expanded && !settings && timerModel.state != Timer::Pick) {
                    if (timerModel.state == Timer::Done && (k == SDLK_RETURN || k == SDLK_SPACE))
                        activate(0);
                    else {
                        expanded = true;
                        focusIndex = 0;
                        apply();
                    }
                    break;
                }
                int n = buttons.size();
                if (!n)
                    break;
                if (focusIndex < 0)
                    focusIndex = 0;
                if (k == SDLK_RETURN || k == SDLK_SPACE) {
                    activate(focusIndex);
                    break;
                }
                int step = k == SDLK_TAB     ? (e.key.mod & SDL_KMOD_SHIFT ? -1 : 1)
                           : k == SDLK_LEFT  ? -1
                           : k == SDLK_RIGHT ? 1
                           : k == SDLK_UP    ? -3
                           : k == SDLK_DOWN  ? 3
                                             : 0;
                if (!settings && timerModel.state == Timer::Pick && k != SDLK_TAB)
                    n = 6;
                if (!settings && timerModel.state != Timer::Pick && abs(step) == 3)
                    step /= 3;

                if (step)
                    focusIndex = (focusIndex + step + n) % n;
                break;
            }
            }
        }
    }
    if (stream)
        SDL_DestroyAudioStream(stream);
    layer.hide();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
#endif
