#pragma once
#include <algorithm>
#include <cstdlib>
#include <tuple>

// The nearest cell in the direction (dx, dy), first among those level with the current one.
// Stays on the current cell when nothing lies that way.
template <class Cells> int nearestCell(const Cells &cells, int current, int dx, int dy) {
    auto &from = cells[current];
    int nearest = current;
    std::tuple<bool, int, int> lowest;
    for (int i = 0; i < int(cells.size()); i++) {
        auto &to = cells[i];
        int left = from.x - to.x - to.w, right = to.x - from.x - from.w;
        int above = from.y - to.y - to.h, below = to.y - from.y - from.h;
        int ahead = dx < 0 ? left : dx > 0 ? right : dy < 0 ? above : below;
        if (ahead < 0)
            continue;
        int aside = std::max(0, dx ? std::max(above, below) : std::max(left, right));
        int offCenter = dx ? 2 * to.y + to.h - 2 * from.y - from.h : 2 * to.x + to.w - 2 * from.x - from.w;
        std::tuple cost{aside > 0, ahead + aside, std::abs(offCenter)};
        if (nearest == current || cost < lowest) {
            nearest = i;
            lowest = cost;
        }
    }
    return nearest;
}
