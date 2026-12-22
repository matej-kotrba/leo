#pragma once
#include <SDL3/SDL.h>
#include "timer.h"
#include <type_traits>
#ifdef LEO_PORTAL
#include <gio/gio.h>
#endif
#include <atomic>
#include <thread>
#include <fstream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <poll.h>
#include <fcntl.h>
#ifdef __APPLE__
#include <Carbon/Carbon.h>
#include <mach/mach_time.h>
#include <objc/message.h>
#include <objc/runtime.h>
#else
#include <X11/Xlib.h>
#include <X11/keysym.h>
#undef None
#endif
#endif
inline Ms systemMs() {
#ifdef _WIN32
    return GetTickCount64();
#elif defined(__APPLE__)
    static mach_timebase_info_data_t t = []() {
        mach_timebase_info_data_t v;
        mach_timebase_info(&v);
        return v;
    }();
    return mach_continuous_time() * double(t.numer) / t.denom / 1e6;
#else
    timespec t;
    clock_gettime(CLOCK_BOOTTIME, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
#endif
}
inline Ms nowMs() {
#ifdef LEO_FAST_TEST
    static Ms start = systemMs();
    return (systemMs() - start) * 30;
#else
    return systemMs();
#endif
}
void post(int cmd) {
    SDL_Event event{};
    event.type = SDL_EVENT_USER;
    event.user.code = cmd;
    SDL_PushEvent(&event);
}
#ifdef _WIN32
constexpr auto channel = L"Local\\leo.Cmd.1";
HANDLE mutexHandle;
bool primary(int cmd) {
    mutexHandle = CreateMutexW(nullptr, FALSE, channel);
    if (GetLastError() != ERROR_ALREADY_EXISTS)
        return true;
    for (int i = 0; i < 100; i++) {
        HWND w = FindWindowW(nullptr, L"leo");
        if (!w)
            w = FindWindowW(nullptr, L"Restart");
        if (w) {
            PostMessage(w, WM_APP + 112, cmd + 2, 0);
            return false;
        }
        Sleep(20);
    }
    return false;
}
bool WinHook(void *, MSG *msg) {
    if (msg->message == WM_APP + 112 && msg->wParam <= 7)
        post(int(msg->wParam) - 2);
    if (msg->message == WM_HOTKEY && msg->wParam == 811)
        post(ToggleVisibility);
    return true;
}
#else
int sockfd = -1;
bool primary(int cmd) {
    std::string dir = "/tmp/leo-" + std::to_string(getuid());
    if (mkdir(dir.c_str(), 0700) && errno != EEXIST)
        return false;
    struct stat st{};
    if (lstat(dir.c_str(), &st) || !S_ISDIR(st.st_mode) || st.st_uid != getuid() || (st.st_mode & 077))
        return false;
    int lock = open((dir + "/lock").c_str(), O_CREAT | O_RDWR, 0600);
    if (lock < 0)
        return false;
    sockaddr_un a{};
    a.sun_family = AF_UNIX;
    strcpy(a.sun_path, (dir + "/ctl").c_str());
    sockfd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (flock(lock, LOCK_EX | LOCK_NB)) {
        for (int i = 0; i < 100; i++) {
            if (sendto(sockfd, &cmd, sizeof cmd, 0, (sockaddr *)&a, sizeof a) > 0)
                break;
            usleep(10000);
        }
        return false;
    }
    unlink(a.sun_path);
    return bind(sockfd, (sockaddr *)&a, sizeof a) == 0;
}
#endif
#ifdef __APPLE__
// Finder and the Dock send a reopen event to the running bundle.
BOOL reopenLeo(id, SEL, id, BOOL) {
    post(-1);
    return NO;
}
void installReopen() {
    auto app = reinterpret_cast<id (*)(Class, SEL)>(objc_msgSend)(objc_getClass("NSApplication"),
                                                                  sel_registerName("sharedApplication"));
    auto delegate = reinterpret_cast<id (*)(id, SEL)>(objc_msgSend)(app, sel_registerName("delegate"));
    if (delegate)
        class_addMethod(object_getClass(delegate),
                        sel_registerName("applicationShouldHandleReopen:hasVisibleWindows:"),
                        reinterpret_cast<IMP>(reopenLeo), std::is_same_v<BOOL, bool> ? "B@:@B" : "c@:@c");
}
EventHotKeyRef keyRef = nullptr;
OSStatus keyCallback(EventHandlerCallRef, EventRef e, void *) {
    static bool down = false;
    bool press = GetEventKind(e) == kEventHotKeyPressed;
    if (press && !down)
        post(ToggleVisibility);
    down = press;
    return noErr;
}
#elif !defined(_WIN32)
Display *displayX = nullptr;
bool collision = false;
int xerror(Display *, XErrorEvent *) {
    collision = true;
    return 0;
}
#endif
struct Native {
    // Not std::jthread: the Apple libc++ on the release runner lacks it.
    std::thread listener;
    std::atomic<bool> stopping{false};
#ifndef _WIN32
    int wake[2]{};
#endif
    Native() {
#ifdef _WIN32
        SDL_SetWindowsMessageHook(WinHook, nullptr);
#else
        if (pipe(wake))
            return;
        listener = std::thread([this] {
            while (!stopping) {
                int c;
                pollfd fds[] = {{sockfd, POLLIN, 0}, {wake[0], POLLIN, 0}};
                if (::poll(fds, 2, -1) <= 0 || stopping)
                    continue;
                if (recv(sockfd, &c, sizeof c, 0) == sizeof c && c >= ToggleVisibility && c < 6 && !stopping)
                    post(c);
            }
        });
#ifdef __APPLE__
        installReopen();
        EventTypeSpec events[] = {{kEventClassKeyboard, kEventHotKeyPressed},
                                  {kEventClassKeyboard, kEventHotKeyReleased}};
        InstallApplicationEventHandler(keyCallback, 2, events, nullptr, nullptr);
#else
        if (std::string(SDL_GetCurrentVideoDriver()) == "x11")
            displayX = XOpenDisplay(nullptr);
#endif
#endif
    }
    ~Native() {
        bindKey(0, 0);
#ifndef _WIN32
        if (listener.joinable()) {
            stopping = true;
            write(wake[1], "q", 1);
            listener.join();
            close(wake[0]);
            close(wake[1]);
        }
        close(sockfd);
#ifdef __linux__
        if (displayX) {
            XCloseDisplay(displayX);
            displayX = nullptr;
        }
#endif
#endif
    }
    bool bindKey(int letter, int mods) {
        static int old = 0, mask = 0;
        if (letter == old && mods == mask)
            return true;
#ifdef __APPLE__
        constexpr int keys[] = {0,  11, 8,  2,  14, 3, 5,  4,  34, 38, 40, 37, 46,
                                45, 31, 35, 12, 15, 1, 17, 32, 9,  13, 7,  16, 6};
        EventHotKeyRef next = nullptr;
        if (letter && RegisterEventHotKey(keys[letter - 'A'],
                                          (mods & 1 ? controlKey : 0) | (mods & 2 ? optionKey : 0) |
                                              (mods & 4 ? shiftKey : 0),
                                          {'Mint', 1}, GetApplicationEventTarget(), 0, &next) != noErr)
            return false;
        if (keyRef)
            UnregisterEventHotKey(keyRef);
        keyRef = next;
#elif defined(_WIN32)
        auto reg = [](int k, int m) {
            return RegisterHotKey(nullptr, 811,
                                  MOD_NOREPEAT | (m & 1 ? MOD_CONTROL : 0) | (m & 2 ? MOD_ALT : 0) |
                                      (m & 4 ? MOD_SHIFT : 0),
                                  k);
        };
        if (old)
            UnregisterHotKey(nullptr, 811);
        if (letter && !reg(letter, mods)) {
            if (old)
                reg(old, mask);
            return false;
        }
#else
        if (!displayX)
            return !letter;
        auto grab = [](int k, int m, bool add) {
            auto root = DefaultRootWindow(displayX);
            auto code = XKeysymToKeycode(displayX, k);
            for (int extra : {0, 2, 16, 18}) {
                int flags =
                    (m & 1 ? ControlMask : 0) | (m & 2 ? Mod1Mask : 0) | (m & 4 ? ShiftMask : 0) | extra;
                if (add)
                    XGrabKey(displayX, code, flags, root, False, GrabModeAsync, GrabModeAsync);
                else
                    XUngrabKey(displayX, code, flags, root);
            }
            XSync(displayX, False);
        };
        auto prev = XSetErrorHandler(xerror);
        collision = false;
        if (letter)
            grab(letter, mods, true);
        bool ok = !collision;
        if (!ok)
            grab(letter, mods, false);
        else if (old)
            grab(old, mask, false);
        XSetErrorHandler(prev);
        if (!ok)
            return false;
#endif
        old = letter;
        mask = mods;
        return true;
    }
    void poll() {
#if defined(__linux__)
        static bool down = false;
        while (displayX && XPending(displayX)) {
            XEvent e;
            XNextEvent(displayX, &e);
            if (e.type == KeyPress && !down) {
                post(ToggleVisibility);
                down = true;
            }
            if (e.type == KeyRelease) {
                if (XPending(displayX)) {
                    XEvent n;
                    XPeekEvent(displayX, &n);
                    if (n.type == KeyPress && n.xkey.time == e.xkey.time)
                        continue;
                }
                down = false;
            }
        }
#endif
    }
};

bool reduceMotion() {
#ifdef __APPLE__
    auto workspace = reinterpret_cast<id (*)(Class, SEL)>(objc_msgSend)(objc_getClass("NSWorkspace"),
                                                                        sel_registerName("sharedWorkspace"));
    return reinterpret_cast<BOOL (*)(id, SEL)>(objc_msgSend)(
        workspace, sel_registerName("accessibilityDisplayShouldReduceMotion"));
#elif defined(_WIN32)
    BOOL enabled = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
    return !enabled;
#elif defined(LEO_PORTAL)
    auto source = g_settings_schema_source_get_default();
    if (!source)
        return true;
    auto schema = g_settings_schema_source_lookup(source, "org.gnome.desktop.interface", true);
    if (!schema)
        return true;
    bool reduced = true;
    if (g_settings_schema_has_key(schema, "enable-animations")) {
        auto settings = g_settings_new_full(schema, nullptr, nullptr);
        reduced = !g_settings_get_boolean(settings, "enable-animations");
        g_object_unref(settings);
    }
    g_settings_schema_unref(schema);
    return reduced;
#else
    return true;
#endif
}
