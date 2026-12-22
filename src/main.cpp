#include "platform.h"
#include <SDL3/SDL_main.h>
#include "preferences.h"
#include "chime.h"
#include "schedule.h"
#include "focus.h"
#include <functional>
using namespace std;

#include "draw.h"
#include "layer.h"
#include "portal.h"
#include <iostream>
Pref pref;
Timer timerModel;
SDL_Window *win;
SDL_Renderer *renderer;
string config;
bool wayland = false, running = true, expanded = false, settings = false, keyboard = false, recording = false,
     conflict = false;
int focusIndex = 2, hover = -1, preview = 1, W, H, baseW, baseH, screenCount = 1;
// The window's position, and the widget's offset within it, in screen units.
int screenX, screenY, widgetX, widgetY;
// The display in use. The preferred one may be unplugged for a while.
int shownScreen = 0;
// Height the controls take, and how much of it is above the widget because there is no room below.
constexpr int controlsHeight = 58;
int controlsAbove = 0;
float coordinates = 1;
Native *native;

int pixels(float length) { return round(length * coordinates); }
// Room for the largest widget, so changing the style or size never moves the settings under the pointer.
constexpr int settingsTop = 95;
bool countingDown() { return timerModel.state == Timer::Run || timerModel.state == Timer::Pause; }
bool pickerOpen() { return timerModel.state == Timer::Pick && !settings; }
void layout() {
    auto state = timerModel.state;
    bool finished = state == Timer::Done && !settings;
    float z = pref.scale();
    baseW = round((finished ? 52 : pref.style == 0 ? 76 : pref.style == 1 ? 176 : 132) * z);
    baseH = round((finished ? 52 : pref.style == 0 ? 76 : pref.style == 1 ? 52 : 42) * z);
    W = baseW;
    H = baseH;
    if (state == Timer::Pick) {
        W = 340;
        H = 170;
    } else if (expanded) {
        W = state == Timer::Done ? 180 : 332;
        H += controlsHeight;
    }
    if (settings) {
        W = 418;
        H = settingsTop + 510;
    }
    widgetX = pixels((W - baseW) * pref.anchor / 2);
    widgetY = controlsAbove = 0;
}
int widgetLeft() { return round(widgetX / coordinates); }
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
void place() {
    int count = 0;
    auto displays = SDL_GetDisplays(&count);
    if (!count) {
        layout();
        return;
    }
    screenCount = count;
    shownScreen = pref.screen < count ? pref.screen : 0;
    SDL_Rect screen{}, d{};
    SDL_GetDisplayBounds(displays[shownScreen], &screen);
    if (!SDL_GetDisplayUsableBounds(displays[shownScreen], &d))
        d = screen;
#ifndef __APPLE__
    if (!wayland)
        coordinates = max(1.f, SDL_GetDisplayContentScale(displays[shownScreen]));
#endif
    SDL_free(displays);
    layout();
    int width = pixels(W), height = pixels(H), margin = pixels(pref.margin);
    // Every size is placed from the same point, so clamping a panel never moves the widget itself.
    bool moved = pref.moved && !wayland && shownScreen == pref.screen;
    int homeX = moved ? screen.x + pref.x : d.x + margin + (d.w - 2 * margin) * pref.anchor / 2;
    int homeY = moved ? screen.y + pref.y : d.y + margin;
    auto left = [&](int w) { return clamp(homeX - w * pref.anchor / 2, d.x, max(d.x, d.x + d.w - w)); };
    auto top = [&](int h) { return clamp(homeY, d.y, max(d.y, d.y + d.h - h)); };
    screenX = left(width);
    screenY = top(height);
    if (!wayland) {
        widgetX = left(pixels(baseW)) - screenX;
        int widgetTop = top(pixels(baseH));
        if (expanded && !settings && widgetTop + height > d.y + d.h) {
            controlsAbove = controlsHeight;
            screenY = max(d.y, widgetTop - pixels(controlsAbove));
        }
        widgetY = widgetTop - screenY;
    }
    SDL_SetWindowSize(win, width, height);
    if (layer.surface && !timerModel.hidden)
        layer.place(W, H, pref, settings || timerModel.state == Timer::Pick || keyboard);
    if (!wayland)
        SDL_SetWindowPosition(win, screenX, screenY);
    if (bool(SDL_GetWindowFlags(win) & SDL_WINDOW_ALWAYS_ON_TOP) != bool(pref.top))
        SDL_SetWindowAlwaysOnTop(win, pref.top);
}
// Makes the place the window was dragged to the widget's home, on whichever display that is.
void adoptPosition() {
    bool picker = pickerOpen();
    SDL_Rect widget{screenX + (picker ? 0 : widgetX), screenY + pixels(controlsAbove), pixels(picker ? W : baseW),
                    pixels(picker ? H : baseH)};
    auto display = SDL_GetDisplayForRect(&widget);
    SDL_Rect screen;
    if (!SDL_GetDisplayBounds(display, &screen))
        return;
    int count = 0;
    auto displays = SDL_GetDisplays(&count);
    for (int i = 0; i < count; i++)
        if (displays[i] == display)
            pref.screen = i;
    SDL_free(displays);
    pref.moved = true;
    pref.x = widget.x + widget.w * pref.anchor / 2 - screen.x;
    pref.y = widget.y - screen.y;
}
struct ControlCell {
    int x, y, w, h;
    function<void()> action;
    bool contains(float pointX, float pointY) const {
        return pointX >= x && pointX < x + w && pointY >= y && pointY < y + h;
    }
};
vector<ControlCell> buttons;
SDL_Rect volumeBar;
// Quit asks once more while a countdown would be lost.
bool quitArmed = false;
void collapse() {
    expanded = settings = keyboard = recording = quitArmed = false;
    focusIndex = hover = -1;
}
Ms morph = 0;
void startPreset(int presetIndex) {
    if (win && timerModel.state == Timer::Pick && !reduceMotion())
        morph = systemMs();
    timerModel.command(presetIndex, nowMs());
    pref.choice = presetIndex;
    collapse();
}
void bindShortcut(int key, int mods) {
    if (wayland && key) {
        conflict = !portal.bind(key, mods);
        recording = false;
        return;
    }
    if (wayland)
        portal.bind(0, 0);
    conflict = !native->bindKey(key, mods);
    if (!conflict) {
        pref.key = key;
        pref.mods = mods;
    }
    recording = false;
}
Canvas paint(Ms now, float scale, Chime &chime) {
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
    if (pickerOpen()) {
        panel(0, 0, W, H, 26);
        c.icon(18, 14, 36);
        c.label(167.5f, 32, "How many minutes?", 18, t.ink);
        for (int i = 0; i < 6; i++)
            button(
                16 + i % 3 * 105, 61 + i / 3 * 48, 98, 41, to_string(lengths[i]), i == pref.choice,
                [i] { startPreset(i); }, 17);
        button(281, 17, 42, 30, "•••", false, [] {
            settings = true;
            focusIndex = 0;
        });
        return c;
    }
    int x = widgetLeft(), mid = x + baseW / 2, widgetTop = controlsAbove;
    panel(x, widgetTop, baseW, baseH, baseH / 2);
    if (state == Timer::Done && !settings) {
        buttons.push_back({x, widgetTop, baseW, baseH, [] { startPreset(pref.choice); }});
        float r = baseH * .19f, y = widgetTop + baseH * .5f;
        if (keyboard && focusIndex == 0)
            c.arc(mid, y, baseH * .42, 2, 1, t.fill);
        c.arc(mid, y, r, baseH * .055f, .87, t.ink);
        for (int i = 0; i < r * .62; i++)
            for (int sign : {1, -1})
                c.box(mid - 1 - i, y - r - 1 + sign * i, 3, 3, 1.5, t.ink);
    } else
        c.widget(mid, widgetTop + baseH * .5, pref.style, state == Timer::Pick ? 1 : timerModel.fraction(now),
                 state == Timer::Pick ? lengths[pref.choice] : timerModel.minutes(now), pref.scale(),
                 state == Timer::Pause);
    if (!expanded && !settings)
        return c;
    int y = controlsAbove ? 0 : (settings ? settingsTop : baseH) + 6;
    panel(0, y, W, settings ? H - y : controlsHeight - 6, 19);
    if (!settings) {
        if (state == Timer::Done)
            button(10, y + 9, 160, 34, "Change time", false, [] {
                timerModel.stop();
                collapse();
            });
        else {
            button(8, y + 9, 95, 34, state == Timer::Pause ? "Resume" : "Pause", true,
                   [] { timerModel.pause(nowMs()); });
            button(109, y + 9, 64, 34, "Stop", false, [] {
                timerModel.stop();
                collapse();
            });
            button(179, y + 9, 63, 34, "Hide", false, [] {
                timerModel.hidden = true;
            });
            button(248, y + 9, 76, 34, "Settings", false, [] {
                settings = true;
                focusIndex = 0;
            });
        }
        return c;
    }
    auto title = [&](int offset, string text) { c.label(18, y + offset, text, 15, t.ink, true); };
    title(23, "Appearance");
    button(188, y + 9, 105, 29, "Done", true, [] { collapse(); });
    button(301, y + 9, 104, 29, quitArmed && countingDown() ? "End timer?" : "Quit",
           quitArmed && countingDown(), [] {
               if (countingDown() && !quitArmed)
                   quitArmed = true;
               else
                   running = false;
           });
    for (int i = 0; i < 3; i++) {
        int l = 13 + i * 133;
        button(l, y + 48, 126, 82, "", false, [i] { pref.style = i; });
        // The indicator's empty track has the hover color, so only the card's edge takes it.
        if (hover == int(buttons.size()) - 1)
            c.box(l + 3, y + 51, 120, 76, 9, t.bg);
        if (pref.style == i)
            c.box(l + 30, y + 124, 66, 3, 1.5, t.fill);
        double frac = preview == 0 ? 1 : preview == 1 ? .5 : .05;
        c.widget(l + 63, y + 78, i, frac, ceil(frac * lengths[pref.choice]), .66, false);
        c.label(l + 63, y + 111, vector<string>{"Ring", "Capsule", "Blocks"}[i], 13, t.ink);
        button(l, y + 138, 126, 27, vector<string>{"100 % left", "50 % left", "5 % left"}[i], preview == i,
               [i] { preview = i; });
        button(l, y + 173, 126, 30, vector<string>{"Mint", "Apricot", "Lilac"}[i], pref.color == i,
               [i] { pref.color = i; });
        c.box(l + 9, y + 182, 12, 12, 6, palettes[i].fill);
        button(l, y + 211, 126, 28, vector<string>{"Size 80 %", "Size 100 %", "Size 125 %"}[i], pref.size == i,
               [i] { pref.size = i; });
    }
    title(260, "Position");
    button(144, y + 246, 123, 28, "Monitor " + to_string(shownScreen + 1), false, [] {
        pref.screen = (shownScreen + 1) % screenCount;
        pref.moved = false;
    });
    button(276, y + 246, 129, 28, "Always on top", pref.top, [] { pref.top = !pref.top; });
    for (int i = 0; i < 3; i++)
        button(13 + i * 95, y + 280, 88, 28, vector<string>{"Left", "Center", "Right"}[i], pref.anchor == i,
               [i] {
                   pref.anchor = i;
                   pref.moved = false;
               });
    button(299, y + 280, 106, 28, "Margin " + to_string(pref.margin) + " px", false, [] {
        pref.margin = (pref.margin + 8) % 40;
        pref.moved = false;
    }, 12);
    c.label(209, y + 323,
            wayland && !layer.surface ? "Use a Wayland window rule for position and pinning." : "", 11,
            t.ink);
    title(350, "Sound");
    button(144, y + 336, 123, 28, "Mute", pref.mute, [] { pref.mute = !pref.mute; });
    button(276, y + 336, 129, 28, "Play sample", false,
           [&chime] { chime.play(pref.volume); }, 12);
    button(13, y + 371, 78, 27, "−", false, [] { pref.volume = max(0, pref.volume - 5); });
    volumeBar = {102, y + 371, 155, 27};
    c.box(volumeBar.x, y + 382, volumeBar.w, 6, 3, t.empty);
    float level = volumeBar.w * pref.volume / 100.f;
    if (pref.volume)
        c.box(volumeBar.x, y + 382, level, 6, 3, t.fill);
    c.box(volumeBar.x + level - 7, y + 378, 14, 14, 7, t.fill);
    c.label(292, y + 385, to_string(pref.volume) + " %", 13, t.ink);
    button(327, y + 371, 78, 27, "+", false, [] { pref.volume = min(100, pref.volume + 5); });
    title(421, "Shortcut");
    string shortcut = pref.key ? string(pref.mods & 1 ? "Ctrl+" : "") + (pref.mods & 2 ? "Alt+" : "") +
                                     (pref.mods & 4 ? "Shift+" : "") + char(pref.key)
                               : "Off";
    button(
        133, y + 407, 147, 29, recording ? "Press keys…" : shortcut, recording, [] { recording = true; }, 12);
    button(285, y + 407, 120, 29, "Disable", false, [] { bindShortcut(0, 0); });
    button(13, y + 445, 117, 30, "Default", false, [] { bindShortcut('M', 3); });
    c.label(268, y + 460,
            wayland && !portal.request.empty() ? "Awaiting approval"
            : wayland && conflict              ? "Bind leo --toggle in system settings"
            : conflict                         ? "Try a different shortcut."
                                               : "Ctrl or Alt + a letter",
            12, t.ink);
    c.label(209, y + 488, "leo", 10, t.fill);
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
void draw(Ms now, Chime &chime) {
    int width, height;
    SDL_GetWindowSizeInPixels(win, &width, &height);
    if (width <= 0)
        return;
    Canvas c(W, H, float(width) / W, palettes[pref.color]);
    if (morph) {
        float a = clamp((systemMs() - morph) / 230.f, 0.f, 1.f);
        float u = a * a * (3 - 2 * a);
        timerModel.state = Timer::Pick;
        c = paint(now, c.s, chime);
        timerModel.state = Timer::Run;
        buttons.clear();
        for (auto &pixel : c.pixels)
            pixel = (pixel & 0xffffff) | (Uint32((pixel >> 24) * (1 - u)) << 24);
        int i = pref.choice;
        float w = 98 + (baseW - 98) * u, h = 41 + (baseH - 41) * u;
        float x = (16 + i % 3 * 105) * (1 - u) + widgetLeft() * u,
              y = (61 + i / 3 * 48) * (1 - u) + widgetY / coordinates * u;
        c.box(x, y, w, h, 12 + (baseH * .5 - 12) * u, c.t.bg);
        if (u < .5)
            c.label(x + w / 2, y + h / 2, to_string(lengths[i]), 17 + u * 5, c.t.ink);
        else
            c.widget(x + w / 2, y + h / 2, pref.style, 1, lengths[i], pref.scale() * (.65f + .35f * u),
                     false);
    } else
        c = paint(now, c.s, chime);
    auto s = surface(c);
    static int lastW = 0, lastH = 0, lastX = -1, lastBaseW = 0, lastBaseH = 0, lastAbove = 0;
    if (lastW != c.w || lastH != c.h || lastX != widgetX || lastBaseW != baseW || lastBaseH != baseH ||
        lastAbove != controlsAbove) {
        if (!layer.surface) {
            // SDL multiplies every frame by the shape, so it must hold only the outline, not this frame's content.
            Canvas outline = c;
            for (auto &pixel : outline.pixels)
                pixel = pixel >> 24 ? 0xffffffff : 0;
            auto shape = surface(outline);
            SDL_SetWindowShape(win, shape);
            SDL_DestroySurface(shape);
        }
        lastW = c.w;
        lastH = c.h;
        lastX = widgetX;
        lastBaseW = baseW;
        lastBaseH = baseH;
        lastAbove = controlsAbove;
    }
    auto tex = SDL_CreateTextureFromSurface(renderer, s);
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    float z = .90f + .1f * visibility.value;
    float side = W > baseW ? float(widgetLeft()) / (W - baseW) : pref.anchor / 2.f;
    SDL_FRect dst{(1 - z) * width * side, (1 - z) * height / 2, width * z, height * z};
    if (visibility.value < 1) {
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaModFloat(tex, visibility.value);
    }
    if (!settings && timerModel.state != Timer::Pick && H > baseH && (drawer.active || !drawer.to)) {
        float edge = (controlsAbove ? controlsAbove : baseH) * float(height) / H;
        SDL_FRect upper{0, 0, float(width), edge}, lower{0, edge, float(width), height - edge};
        auto &widget = controlsAbove ? lower : upper, &controls = controlsAbove ? upper : lower;
        SDL_FRect widgetDst{dst.x, dst.y + widget.y * z, dst.w, widget.h * z};
        SDL_RenderTexture(renderer, tex, &widget, &widgetDst);
        float progress = drawer.value;
        float offset = (8 * (1 - progress) - 1.4f * sin(3.14159265f * progress)) * width / W;
        if (controlsAbove)
            offset = -offset;
        SDL_FRect controlsDst{dst.x, dst.y + (controls.y + offset) * z, dst.w, controls.h * z};
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaModFloat(tex, progress * visibility.value);
        SDL_RenderTexture(renderer, tex, &controls, &controlsDst);
    } else
        SDL_RenderTexture(renderer, tex, nullptr, &dst);
    SDL_RenderPresent(renderer);
    SDL_DestroyTexture(tex);
    SDL_DestroySurface(s);
}
#ifdef LEO_CAPTURE
int main(int, char **) {
    for (string name : {"picker", "running", "paused", "finished", "settings", "capsule", "blocks"}) {
        timerModel = Timer{};
        if (name != "picker")
            timerModel.command(2, 0);
        if (name == "paused")
            timerModel.pause(450000);
        if (name == "finished")
            timerModel.tick(900000);
        settings = name == "settings";
        expanded = name == "paused";
        pref.style = name == "capsule" ? 1 : name == "blocks" ? 2 : 0;
        layout();
        Chime chime;
        auto c = paint(450000, 2, chime);
        auto s = surface(c);
        SDL_SaveBMP(s, ("/tmp/" + name + ".bmp").c_str());
        SDL_DestroySurface(s);
    }
    return 0;
}
#else
struct EventLoop {
    Chime chime;
    bool dirty = true, visible = true, mouseDown = false, dragging = false, pointerInside = false,
         draggingVolume = false;
    Uint64 previousPress = 0, ignorePressesUntil = 0;
    float pressX = 0, pressY = 0;
    int pressedButton = -1;
    Ms hoverDeadline = 0, nextRedraw = 0, lastTick = nowMs();

    int buttonAt(float x, float y) const {
        for (int i = 0; i < int(buttons.size()); i++)
            if (buttons[i].contains(x / coordinates, y / coordinates))
                return i;
        return -1;
    }

    void setVolume(float x) {
        float level = (x / coordinates - volumeBar.x) / volumeBar.w;
        pref.volume = clamp(int(round(level * 20)) * 5, 0, 100);
        dirty = true;
    }

    void commitChanges() {
        if (!expanded || settings)
            drawer = Transition{};
        if (pickerOpen())
            focusIndex = pref.choice;
        SDL_SetWindowTitle(win, timerModel.state == Timer::Done ? "Restart" : "leo");
        pref.save(config);
        if (!morph)
            place();
        dirty = true;
        hoverDeadline = 0;
    }

    void activateButton(int id) {
        if (id >= 0 && id < int(buttons.size())) {
            auto action = buttons[id].action;
            bool confirming = quitArmed;
            recording = false;
            action();
            if (confirming)
                quitArmed = false;
            commitChanges();
        }
    }

    void updateTimer(Ms now) {
        if (morph) {
            dirty = true;
            if (systemMs() - morph >= 230 && !timerModel.hidden) {
                morph = 0;
                place();
            }
        }
        auto before = timerModel.state;
        if (timerModel.tick(now, now - lastTick > 1800))
            chime.play(pref.mute ? 0 : pref.volume);
        lastTick = now;
        if (before != timerModel.state) {
            SDL_SetWindowTitle(win, "Restart");
            if (!settings)
                collapse();
            place();
            dirty = true;
        }
    }

    void updateWindow() {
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
            mouseDown = dragging = false;
            visible = false;
            layer.hide();
            SDL_HideWindow(win);
            // Keep the native window at its original size throughout the fade.
            // A reversed fade keeps the current layout until it actually hides.
            collapse();
            drawer = Transition{};
            morph = 0;
            if (timerModel.state == Timer::Pick)
                focusIndex = pref.choice;
            place();
            pointerInside = false;
            hoverDeadline = 0;
        }
        if (!timerModel.hidden && !drawer.active && !drawer.to && expanded && !settings) {
            expanded = false;
            drawer.value = drawer.to = 1;
            place();
            dirty = true;
        }
        if (hoverDeadline && systemMs() >= hoverDeadline && !settings && !mouseDown && !timerModel.hidden) {
            hoverDeadline = 0;
            if (!morph && !keyboard && timerModel.state != Timer::Pick &&
                (expanded != pointerInside || drawer.active)) {
                if (pointerInside && !expanded) {
                    expanded = true;
                    drawer.value = 0;
                    place();
                }
                drawer.go(pointerInside);
                dirty = true;
            }
        }
    }

    int redrawAndGetTimeout(Ms now) {
        bool live = visible && timerModel.state == Timer::Run;
        if (visible && (dirty || (live && now >= nextRedraw))) {
            draw(now, chime);
            dirty = false;
            nextRedraw = now + (live ? schedule::redrawDelay(timerModel.remaining(now)) : 500);
        }
        int timeout = schedule::timerWait(timerModel, visible, now, nextRedraw);
        if (hoverDeadline && !mouseDown && !settings && !timerModel.hidden)
            timeout = schedule::limitWait(timeout, max(1, int(hoverDeadline - systemMs())));
#ifdef __linux__
        if (displayX || wayland)
            timeout = schedule::limitWait(timeout, 100);
#endif
#ifdef __APPLE__
        // SDL turns SIGTERM into a quit event only between waits, and Cocoa's endless wait never returns.
        timeout = schedule::limitWait(timeout, 500);
#endif
        return visibility.active || drawer.active || morph ? 16 : timeout;
    }

    void handleKey(const SDL_KeyboardEvent &event) {
        if (event.repeat)
            return;
        auto key = event.key;
        if (recording) {
            int modifiers = (event.mod & SDL_KMOD_CTRL ? 1 : 0) | (event.mod & SDL_KMOD_ALT ? 2 : 0) |
                    (event.mod & SDL_KMOD_SHIFT ? 4 : 0);
            if (key == SDLK_ESCAPE)
                recording = false;
            else if (key >= SDLK_A && key <= SDLK_Z && (modifiers & 3))
                bindShortcut(key - SDLK_A + 'A', modifiers);
            commitChanges();
            return;
        }
        if (key == SDLK_ESCAPE) {
            collapse();
            commitChanges();
            return;
        }
        // A global shortcut can deliver its modifier presses to the focused window.
        if (event.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI))
            return;
        int step = key == SDLK_TAB     ? (event.mod & SDL_KMOD_SHIFT ? -1 : 1)
                   : key == SDLK_LEFT  ? -1
                   : key == SDLK_RIGHT ? 1
                   : key == SDLK_UP    ? -3
                   : key == SDLK_DOWN  ? 3
                                     : 0;
        bool activate = key == SDLK_RETURN || key == SDLK_SPACE;
        if (!step && !activate)
            return;
        keyboard = true;
        dirty = true;
        if (!expanded && !settings && timerModel.state != Timer::Pick) {
            if (timerModel.state == Timer::Done && activate)
                activateButton(0);
            else {
                expanded = true;
                focusIndex = 0;
                commitChanges();
            }
            return;
        }
        int buttonCount = buttons.size();
        if (!buttonCount)
            return;
        if (focusIndex < 0 || focusIndex >= buttonCount)
            focusIndex = 0;
        if (activate) {
            activateButton(focusIndex);
            return;
        }
        if (settings && key != SDLK_TAB) {
            focusIndex = nearestCell(buttons, focusIndex, step % 3, step / 3);
            return;
        }
        if (pickerOpen() && key != SDLK_TAB)
            buttonCount = 6;
        if (!settings && timerModel.state != Timer::Pick && abs(step) == 3)
            step /= 3;

        if (step)
            focusIndex = (focusIndex + step + buttonCount) % buttonCount;
    }

    void handleEvent(const SDL_Event &e) {
        if ((morph || timerModel.hidden) && e.type >= SDL_EVENT_KEY_DOWN && e.type <= SDL_EVENT_MOUSE_WHEEL)
            return;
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
            if (e.user.code == ToggleVisibility && recording) {
                // Pressing the current shortcut keeps it.
                recording = false;
                dirty = true;
                break;
            }
            timerModel.command(e.user.code, nowMs());
            if (e.user.code == ToggleVisibility)
                break;
            pref.choice = timerModel.choice;
            collapse();
            commitChanges();
            break;
        case SDL_EVENT_DISPLAY_REMOVED:
        case SDL_EVENT_DISPLAY_ADDED:
        case SDL_EVENT_DISPLAY_CONTENT_SCALE_CHANGED:
            place();
            dirty = true;
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_EXPOSED:
            dirty = true;
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            keyboard = false;
            recording = quitArmed = false;
            if (!pointerInside && expanded)
                hoverDeadline = systemMs() + 300;
            dirty = true;
            break;
        case SDL_EVENT_WINDOW_MOUSE_ENTER:
        case SDL_EVENT_WINDOW_MOUSE_LEAVE:
            pointerInside = e.type == SDL_EVENT_WINDOW_MOUSE_ENTER;
            if (!pointerInside) {
                hover = -1;
                dirty = true;
            }
            if (!settings && !morph)
                hoverDeadline = systemMs() + (pointerInside ? 180 : 300);
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e.button.button != SDL_BUTTON_LEFT)
                break;
            // XTest can deliver the same physical press through core and XI2 events.
            if (previousPress && e.button.timestamp - previousPress < 40000000 && pressX == e.button.x &&
                pressY == e.button.y)
                break;
            if (e.button.timestamp < ignorePressesUntil)
                break;
            previousPress = e.button.timestamp;
            keyboard = false;
            mouseDown = true;
            dragging = false;
            pressX = e.button.x;
            pressY = e.button.y;
            pressedButton = buttonAt(pressX, pressY);
            draggingVolume = settings && pressedButton < 0 && pressX >= (volumeBar.x - 7) * coordinates &&
                             pressX < (volumeBar.x + volumeBar.w + 7) * coordinates &&
                             pressY >= volumeBar.y * coordinates &&
                             pressY < (volumeBar.y + volumeBar.h) * coordinates;
            if (draggingVolume) {
                recording = quitArmed = false;
                setVolume(pressX);
            }
            break;
        case SDL_EVENT_MOUSE_MOTION: {
            if (mouseDown && draggingVolume) {
                if (settings)
                    setVolume(e.motion.x);
                break;
            }
            if (mouseDown && !wayland && (pressedButton < 0 || timerModel.state == Timer::Done) &&
                ((pressY >= controlsAbove * coordinates && pressY < (controlsAbove + baseH) * coordinates) ||
                 pickerOpen())) {
                float dx = e.motion.x - pressX, dy = e.motion.y - pressY;
                if (dragging || abs(dx) + abs(dy) > 4) {
                    dragging = true;
                    screenX += round(dx);
                    screenY += round(dy);
                    SDL_SetWindowPosition(win, screenX, screenY);
                    adoptPosition();
                }
            }
            int hoveredButton = buttonAt(e.motion.x, e.motion.y);
            if (hover != hoveredButton) {
                hover = hoveredButton;
                dirty = true;
            }
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (!mouseDown || e.button.button != SDL_BUTTON_LEFT)
                break;
            mouseDown = false;
            if (draggingVolume) {
                draggingVolume = false;
                commitChanges();
            } else if (dragging) {
                place();
                pref.save(config);
                dirty = true;
            } else if (pressedButton == buttonAt(e.button.x, e.button.y)) {
                if (pressedButton >= 0) {
                    bool picker = pickerOpen(), confirming = quitArmed;
                    activateButton(pressedButton);
                    // The second click of a double click would land on a duration or confirm quitting.
                    if ((!picker && pickerOpen()) || (!confirming && quitArmed))
                        ignorePressesUntil = SDL_GetTicksNS() + 400000000;
                } else if (timerModel.state != Timer::Pick && !settings) {
                    expanded = true;
                    focusIndex = 0;
                    keyboard = bool(layer.surface);
                    commitChanges();
                }
            }
            break;
        case SDL_EVENT_KEY_DOWN:
            handleKey(e.key);
            break;
        }
    }

    void run(Native &platform) {
        while (running) {
            platform.poll();
            portal.poll();
            Ms now = nowMs();
            updateTimer(now);
            updateWindow();
            int timeout = redrawAndGetTimeout(now);
            SDL_Event event;
            if (SDL_WaitEventTimeout(&event, timeout))
                handleEvent(event);
        }
    }
};

int main(int argc, char **argv) {
    int cmd = argc == 1 ? -1 : argc == 2 ? parseCommand(argv[1]) : InvalidCommand;
    if (cmd == InvalidCommand) {
        const char *message = "Usage: leo [5 | 10 | 15 | 30 | 45 | 60 | --toggle]";
        cerr << message << endl;
#ifdef _WIN32
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "leo", message, nullptr);
#endif
        return 2;
    }
    if (!primary(cmd) || cmd == ToggleVisibility)
        return 0;
    SDL_SetAppMetadata("leo", LEO_VERSION, "cz.mako.leo");
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
    SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
    SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR, "0");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        cerr << SDL_GetError();
        return 1;
    }
    wayland = string(SDL_GetCurrentVideoDriver()) == "wayland";
    auto path = SDL_GetPrefPath("leo", "leo");
    if (path) {
        config = string(path) + "settings";
        SDL_free(path);
    }
    pref.load(config);
    timerModel.choice = pref.choice;
    focusIndex = pref.choice;
    if (cmd >= 0) {
        startPreset(cmd);
        pref.save(config);
    }
    if (wayland)
        win = layer.create();
    if (!win)
        win = SDL_CreateWindow("leo", 100, 100,
                               SDL_WINDOW_TRANSPARENT | SDL_WINDOW_HIGH_PIXEL_DENSITY |
                                   SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN);
    if (!win)
        win = SDL_CreateWindow("leo", 100, 100, SDL_WINDOW_BORDERLESS | SDL_WINDOW_HIDDEN);
    if (!win) {
        cerr << SDL_GetError();
        return 1;
    }
#ifndef __APPLE__
    // On macOS this would replace the padded bundle icon in the Dock.
    auto ic = SDL_CreateSurfaceFrom(128, 128, SDL_PIXELFORMAT_RGBA32, seal, 512);
    SDL_SetWindowIcon(win, ic);
    SDL_DestroySurface(ic);
#endif
    renderer = SDL_CreateRenderer(win, nullptr);
    if (!renderer && layer.surface) {
        layer.surface = nullptr;
        SDL_DestroyWindow(win);
        win = SDL_CreateWindow("leo", 100, 100,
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
        bindShortcut(pref.key, pref.mods);
        place();
        if (cmd < 0) {
            SDL_ShowWindow(win);
            SDL_RaiseWindow(win);
        } else
            showPassive();
        EventLoop{}.run(platform);
    }
    layer.hide();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
#endif
