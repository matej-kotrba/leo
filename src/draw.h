#pragma once
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include "assets.h"
#include <vector>
#include <cmath>
#include <algorithm>
#include <string>
#include <SDL3/SDL.h>

struct Theme {
    int bg, ink, fill, empty;
};
constexpr Theme palettes[] = {{0xE5F4EB, 0x203A33, 0x39816A, 0xC9DED4},
                              {0xFCE8DA, 0x482F29, 0xB96143, 0xEBCDBF},
                              {0xEEE9FC, 0x352D50, 0x7963BA, 0xD8CFED}};
struct Canvas {
    int w, h;
    float s;
    std::vector<Uint32> pixels;
    Theme t;
    Canvas(int width, int height, float scale, Theme theme)
        : w(std::round(width * scale)), h(std::round(height * scale)), s(scale), pixels(w * h), t(theme) {}

    void dot(int x, int y, int color, int alpha = 255) {
        if (x < 0 || y < 0 || x >= w || y >= h || alpha <= 0)
            return;
        auto &pixel = pixels[y * w + x];
        if (alpha >= 255) {
            pixel = 0xff000000 | color;
            return;
        }
        int remainingAlpha = (pixel >> 24) * (255 - alpha) / 255;
        auto blendChannel = [&](int shift) {
            int foreground = ((color >> shift) & 255) * alpha;
            int background = ((pixel >> shift) & 255) * remainingAlpha;
            return ((foreground + background) / (alpha + remainingAlpha)) << shift;
        };
        pixel = Uint32(alpha + remainingAlpha) << 24 | blendChannel(16) | blendChannel(8) | blendChannel(0);
    }

    void box(float x, float y, float width, float height, float radius, int color, int alpha = 255,
             float fillFraction = 1) {
        // Without this, a bottom edge between two pixels still gets a row painted.
        if (fillFraction <= 0)
            return;
        x *= s;
        y *= s;
        width *= s;
        height *= s;
        radius *= s;
        for (int j = std::max(0, int(y + height * (1 - fillFraction))); j < y + height; j++)
            for (int i = std::max(0, int(x)); i < x + width; i++) {
                float dx = std::max(0.f, std::abs(i + .5f - x - width / 2) - width / 2 + radius),
                      dy = std::max(0.f, std::abs(j + .5f - y - height / 2) - height / 2 + radius);
                dot(i, j, color, alpha * std::clamp(radius + .5f - std::sqrt(dx * dx + dy * dy), 0.f, 1.f));
            }
    }

    void label(float x, float y, const std::string &text, float size, int color,
               bool leftAligned = false) {
        static stbtt_fontinfo font{};
        static int init = stbtt_InitFont(&font, fontData, 0);
        (void)init;
        float scale = stbtt_ScaleForMappingEmToPixels(&font, size * s);
        std::vector<int> codepoints;
        const char *cursor = text.c_str();
        float width = 0;
        while (*cursor) {
            int codepoint = SDL_StepUTF8(&cursor, nullptr);
            codepoints.push_back(codepoint);
            int advance;
            stbtt_GetCodepointHMetrics(&font, codepoint, &advance, nullptr);
            width += advance * scale;
        }
        float penX = x * s - (leftAligned ? 0 : width / 2);
        for (int codepoint : codepoints) {
            int widthPx, heightPx, offsetX, offsetY, advance;
            auto bitmap = stbtt_GetCodepointBitmap(&font, scale, scale, codepoint, &widthPx, &heightPx,
                                                   &offsetX, &offsetY);
            for (int j = 0; j < heightPx; j++)
                for (int i = 0; i < widthPx; i++)
                    dot(std::round(penX) + offsetX + i, std::round((y + size * .36f) * s) + offsetY + j,
                        color, bitmap[j * widthPx + i]);
            stbtt_FreeBitmap(bitmap, nullptr);
            stbtt_GetCodepointHMetrics(&font, codepoint, &advance, nullptr);
            penX += advance * scale;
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

    void arc(float x, float y, float radius, float thickness, double fraction, int color) {
        if (fraction <= 0)
            return;
        int steps = std::ceil(7 * radius * s * fraction);
        for (int i = 0; i <= steps; i++) {
            double angle = 6.28318530718 * fraction * i / steps;
            box(x - radius * std::sin(angle) - thickness / 2,
                y - radius * std::cos(angle) - thickness / 2, thickness,
                thickness, thickness / 2, color);
        }
    }

    void widget(float x, float y, int style, double fraction, int minutes, float scale, bool paused) {
        if (style == 0) {
            arc(x, y, 30 * scale, 4 * scale, 1, t.empty);
            arc(x, y, 30 * scale, 4 * scale, fraction, t.fill);
        } else
            for (int i = 0; i < 10; i++) {
                float left = x + ((style == 1 ? -18 : -54) + i * (style == 1 ? 9 : 11)) * scale,
                      height = (style == 1 ? 21 : 9) * scale, width = (style == 1 ? 6 : 9) * scale;
                box(left, y - height / 2, width, height, width / 2, t.empty);
                box(left, y - height / 2, width, height, width / 2, t.fill, 255,
                    std::clamp(fraction * 10 - i, 0., 1.));
            }
        if (style != 2)
            label(x - (style ? 51 * scale : 0), y - (paused && !style ? 4 * scale : 0),
                  std::to_string(minutes),
                  (minutes > 99 ? 21 : 26) * scale, t.ink);
        if (paused)
            for (int dx : {-3, 1})
                box(x + dx * scale, y + (style == 0 ? 12 : style == 1 ? 14 : 8) * scale,
                    2 * scale, 6 * scale, scale, t.ink);
    }
};
