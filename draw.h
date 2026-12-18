#pragma once
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include "assets.h"
#include <vector>
#include <cmath>
#include <functional>
#include <SDL3/SDL.h>
using namespace std;
struct Theme {
    int bg, ink, fill, empty;
};
constexpr Theme palettes[] = {{0xE5F4EB, 0x203A33, 0x39816A, 0xC9DED4},
                              {0xFCE8DA, 0x482F29, 0xB96143, 0xEBCDBF},
                              {0xEEE9FC, 0x352D50, 0x7963BA, 0xD8CFED}};
struct Canvas {
    int w, h;
    float s;
    vector<Uint32> pixels;
    Theme t;
    Canvas(int W, int H, float scale, Theme theme)
        : w(round(W * scale)), h(round(H * scale)), s(scale), pixels(w * h), t(theme) {}
    void dot(int x, int y, int c, int a = 255) {
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 0)
            return;
        auto &p = pixels[y * w + x];
        if (a >= 255) {
            p = 0xff000000 | c;
            return;
        }
        int b = (p >> 24) * (255 - a) / 255;
        auto mix = [&](int i) { return ((((c >> i) & 255) * a + ((p >> i) & 255) * b) / (a + b)) << i; };
        p = Uint32(a + b) << 24 | mix(16) | mix(8) | mix(0);
    }
    void box(float x, float y, float W, float H, float r, int c, int a = 255, float amount = 1) {
        x *= s;
        y *= s;
        W *= s;
        H *= s;
        r *= s;
        for (int j = max(0, int(y + H * (1 - amount))); j < y + H; j++)
            for (int i = max(0, int(x)); i < x + W; i++) {
                float dx = max(0.f, abs(i + .5f - x - W / 2) - W / 2 + r),
                      dy = max(0.f, abs(j + .5f - y - H / 2) - H / 2 + r);
                dot(i, j, c, a * clamp(r + .5f - sqrt(dx * dx + dy * dy), 0.f, 1.f));
            }
    }
    void label(float x, float y, string str, float size, int c) {
        static stbtt_fontinfo f{};
        static int init = stbtt_InitFont(&f, fontData, 0);
        (void)init;
        float scale = stbtt_ScaleForMappingEmToPixels(&f, size * s);
        vector<int> codes;
        const char *p = str.c_str();
        float width = 0;
        while (*p) {
            int cp = SDL_StepUTF8(&p, nullptr);
            codes.push_back(cp);
            int advance;
            stbtt_GetCodepointHMetrics(&f, cp, &advance, nullptr);
            width += advance * scale;
        }
        float pos = x * s - width / 2;
        for (int cp : codes) {
            int W, H, l, b, advance;
            auto bitmap = stbtt_GetCodepointBitmap(&f, scale, scale, cp, &W, &H, &l, &b);
            for (int j = 0; j < H; j++)
                for (int i = 0; i < W; i++)
                    dot(round(pos) + l + i, round((y + size * .36f) * s) + b + j, c, bitmap[j * W + i]);
            stbtt_FreeBitmap(bitmap, nullptr);
            stbtt_GetCodepointHMetrics(&f, cp, &advance, nullptr);
            pos += advance * scale;
        }
    }
    void icon(int x, int y, int size) {
        int n = size * s;
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++) {
                auto p = seal + 4 * (128 * (128 * j / n) + 128 * i / n);
                dot(x * s + i, y * s + j, p[0] << 16 | p[1] << 8 | p[2], p[3]);
            }
    }
    void arc(float x, float y, float radius, float thickness, double part, int color) {
        if (part <= 0)
            return;
        int steps = ceil(7 * radius * s * part);
        for (int i = 0; i <= steps; i++) {
            double a = 6.28318530718 * part * i / steps;
            box(x - radius * sin(a) - thickness / 2, y - radius * cos(a) - thickness / 2, thickness,
                thickness, thickness / 2, color);
        }
    }
    void widget(float x, float y, int kind, double frac, int minutes, float z, bool paused) {
        if (kind == 0) {
            arc(x, y, 30 * z, 4 * z, 1, t.empty);
            arc(x, y, 30 * z, 4 * z, frac, t.fill);
        } else
            for (int i = 0; i < 10; i++) {
                float X = x + ((kind == 1 ? -18 : -54) + i * (kind == 1 ? 9 : 11)) * z,
                      H = (kind == 1 ? 21 : 9) * z, W = (kind == 1 ? 6 : 9) * z;
                box(X, y - H / 2, W, H, W / 2, t.empty);
                box(X, y - H / 2, W, H, W / 2, t.fill, 255, clamp(frac * 10 - i, 0., 1.));
            }
        if (kind != 2)
            label(x - (kind ? 51 * z : 0), y - (paused && !kind ? 4 * z : 0), to_string(minutes),
                  (minutes > 99 ? 21 : 26) * z, t.ink);
        if (paused)
            for (int dx : {-3, 1})
                box(x + dx * z, y + (kind == 0 ? 12 : kind == 1 ? 14 : 8) * z, 2 * z, 6 * z, z, t.ink);
    }
};
