#pragma once
#include <fstream>
#include <string>
struct Pref {
    int choice = 2, style = 0, color = 0, size = 1, screen = 0, anchor = 2, top = 1, volume = 20, mute = 0,
        key = 'M', mods = 3, margin = 16;
    float scale() const { return size == 0 ? .8f : size == 1 ? 1.f : 1.25f; }
    void load(std::string path) {
        Pref p;
        if (std::ifstream(path) >> p.choice >> p.style >> p.color >> p.size >> p.screen >> p.anchor >>
                p.top >> p.volume >> p.mute >> p.key >> p.mods >> p.margin &&
            unsigned(p.choice) < 6 && unsigned(p.style) < 3 && unsigned(p.color) < 3 &&
            unsigned(p.size) < 3 && unsigned(p.screen) < 100 && unsigned(p.anchor) < 3 &&
            unsigned(p.top) < 2 && unsigned(p.volume) <= 100 && unsigned(p.mute) < 2 &&
            (!p.key || (p.key >= 'A' && p.key <= 'Z')) && unsigned(p.mods) < 8 && unsigned(p.margin) <= 64)
            *this = p;
    }
    void save(std::string path) {
        std::ofstream(path) << choice << ' ' << style << ' ' << color << ' ' << size << ' ' << screen << ' '
                            << anchor << ' ' << top << ' ' << volume << ' ' << mute << ' ' << key << ' '
                            << mods << ' ' << margin;
    }
};
