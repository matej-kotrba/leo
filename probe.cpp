#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
int main(int, char **) {
    if (!SDL_Init(SDL_INIT_VIDEO))
        return 1;
    auto w = SDL_CreateWindow("Minutka", 76, 76,
                              SDL_WINDOW_TRANSPARENT | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_BORDERLESS |
                                  SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_NOT_FOCUSABLE);
    if (!w) {
        SDL_Log("%s", SDL_GetError());
        return 2;
    }
    auto r = SDL_CreateRenderer(w, nullptr);
    SDL_Rect d;
    SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &d);
    SDL_SetWindowPosition(w, d.x + d.w - 92, d.y + 16);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 0);
    SDL_RenderClear(r);
    SDL_SetRenderDrawColor(r, 57, 129, 106, 255);
    SDL_FRect b{20, 20, 60, 60};
    SDL_RenderFillRect(r, &b);
    SDL_RenderPresent(r);
    for (int i = 0; i < 20; i++) {
        SDL_PumpEvents();
        SDL_Delay(25);
    }
    int x, y;
    SDL_GetWindowPosition(w, &x, &y);
    SDL_Log("%d %d expected %d %d scale %.2f focus %d top %d", x, y, d.x + d.w - 92, d.y + 16,
            SDL_GetWindowDisplayScale(w), SDL_GetKeyboardFocus() == w,
            bool(SDL_GetWindowFlags(w) & SDL_WINDOW_ALWAYS_ON_TOP));
    SDL_Quit();
    return 0;
}
