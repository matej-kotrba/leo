#pragma once
#include <fstream>
#include <string>
struct Pref {
    int choice = 2, style = 0, color = 0, size = 1, screen = 0, anchor = 2, top = 1, volume = 20, mute = 0,
        key = 'M', mods = 3, margin = 16;
    // Where the widget was dropped, from the corner of its display: the top edge
    // and the side (or center) it is anchored by.
    bool moved = false;
    int x = 0, y = 0;
    float scale() const { return size == 0 ? .8f : size == 1 ? 1.f : 1.25f; }
    void load(std::string path) {
        Pref candidate;
        std::ifstream input(path);
        if (input >> candidate.choice >> candidate.style >> candidate.color >> candidate.size >>
                candidate.screen >> candidate.anchor >> candidate.top >> candidate.volume >>
                candidate.mute >> candidate.key >> candidate.mods >> candidate.margin &&
            unsigned(candidate.choice) < 6 && unsigned(candidate.style) < 3 &&
            unsigned(candidate.color) < 3 && unsigned(candidate.size) < 3 &&
            unsigned(candidate.screen) < 100 && unsigned(candidate.anchor) < 3 &&
            unsigned(candidate.top) < 2 && unsigned(candidate.volume) <= 100 &&
            unsigned(candidate.mute) < 2 &&
            (!candidate.key || (candidate.key >= 'A' && candidate.key <= 'Z')) &&
            unsigned(candidate.mods) < 8 && unsigned(candidate.margin) <= 64) {
            constexpr int limit = 100000;
            int droppedX, droppedY;
            if (input >> droppedX >> droppedY && droppedX > -limit && droppedX < limit && droppedY > -limit &&
                droppedY < limit) {
                candidate.moved = true;
                candidate.x = droppedX;
                candidate.y = droppedY;
            }
            *this = candidate;
        }
    }
    void save(std::string path) {
        std::ofstream output(path);
        output << choice << ' ' << style << ' ' << color << ' ' << size << ' ' << screen << ' ' << anchor
               << ' ' << top << ' ' << volume << ' ' << mute << ' ' << key << ' ' << mods << ' ' << margin;
        if (moved)
            output << ' ' << x << ' ' << y;
    }
};
