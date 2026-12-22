// Renders every state x style x theme x size through the app's own paint(),
// composited over a light and a dark desktop colour. Usage: render <outdir>
#define main leo_capture_main
#include "main.cpp"
#undef main

static void save(const string &path, Canvas &c) {
    const int pad = 24, w = c.w + 2 * pad, h = c.h + 2 * pad;
    vector<Uint32> out(size_t(w) * 2 * h);
    for (int half = 0; half < 2; half++) {
        Uint32 bg = half ? 0x1e1e24 : 0xf5f5f5;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                Uint32 p = 0;
                if (x >= pad && x < pad + c.w && y >= pad && y < pad + c.h)
                    p = c.pixels[size_t(y - pad) * c.w + x - pad];
                Uint32 a = p >> 24, mix = 0xff000000;
                for (int s = 0; s < 24; s += 8)
                    mix |= ((((p >> s) & 255) * a + ((bg >> s) & 255) * (255 - a)) / 255) << s;
                out[size_t(y) * w * 2 + half * w + x] = mix;
            }
    }
    auto s = SDL_CreateSurfaceFrom(2 * w, h, SDL_PIXELFORMAT_ARGB8888, out.data(), 8 * w);
    SDL_SaveBMP(s, path.c_str());
    SDL_DestroySurface(s);
}

int main(int argc, char **argv) {
    if (argc != 2)
        return 2;
    const string dir = argv[1];
    const string styles[] = {"ring", "capsule", "blocks"}, colors[] = {"mint", "apricot", "lilac"},
                 sizes[] = {"80", "100", "125"};
    Chime chime;
    // name, minutes preset, elapsed ms, paused, expanded, settings
    struct Case {
        const char *name;
        int preset;
        Ms elapsed;
        bool paused, expanded, settings;
    };
    const Case cases[] = {
        {"picker", -1, 0, false, false, false},      {"full-60", 5, 0, false, false, false},
        {"half", 2, 450000, false, false, false},    {"last30s", 2, 870000, false, false, false},
        {"expanded", 2, 450000, false, true, false}, {"paused", 2, 450000, true, true, false},
        {"done", 2, 900000, false, false, false},    {"done-expanded", 2, 900000, false, true, false},
        {"settings", 2, 450000, false, false, true},
    };
    for (int style = 0; style < 3; style++)
        for (int color = 0; color < 3; color++)
            for (int size = 0; size < 3; size++)
                for (auto &k : cases) {
                    pref = Pref{};
                    pref.style = style;
                    pref.color = color;
                    pref.size = size;
                    timerModel = Timer{};
                    if (k.preset >= 0)
                        timerModel.command(k.preset, 0);
                    if (k.paused)
                        timerModel.pause(k.elapsed);
                    else if (k.elapsed)
                        timerModel.tick(k.elapsed);
                    expanded = k.expanded;
                    settings = k.settings;
                    layout();
                    auto c = paint(k.elapsed, 2, chime);
                    save(dir + "/" + k.name + "_" + styles[style] + "_" + colors[color] + "_" + sizes[size] + ".bmp",
                         c);
                }
    return 0;
}
