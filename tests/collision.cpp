#include "platform.h"
#include <cassert>
int main() {
    if (!SDL_Init(SDL_INIT_VIDEO))
        return 1;
    Display *other = XOpenDisplay(nullptr);
    auto code = XKeysymToKeycode(other, XK_f);
    XGrabKey(other, code, ControlMask | Mod1Mask, DefaultRootWindow(other), False, GrabModeAsync,
             GrabModeAsync);
    XSync(other, False);
    if (!primary(-1))
        return 2;
    Native n;
    if (!n.bindKey('M', 3) || n.bindKey('F', 3))
        return 3;
    collision = false;
    XSetErrorHandler(xerror);
    XGrabKey(other, XKeysymToKeycode(other, XK_m), ControlMask | Mod1Mask, DefaultRootWindow(other), False,
             GrabModeAsync, GrabModeAsync);
    XSync(other, False);
    if (!collision)
        return 4;
    XCloseDisplay(other);
    SDL_Log("Collision detected, original binding retained");
    return 0;
}
