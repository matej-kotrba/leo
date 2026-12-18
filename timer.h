#pragma once
#include <algorithm>
#include <string>
#include <cstdint>
using Ms = int64_t;
constexpr int lengths[] = {5, 10, 15, 30, 45, 60};
inline int parse(std::string s) {
    if (s == "--toggle")
        return -2;
    for (int i = 0; i < 6; i++)
        if (s == std::to_string(lengths[i]))
            return i;
    return -3;
}
struct Timer {
    enum State { Pick, Run, Pause, Done } state = Pick;
    int choice = 2;
    bool hidden = false;
    Ms end = 0, left = 0;
    Ms total() const { return lengths[choice] * 60000LL; }
    Ms remaining(Ms now) const { return state == Run ? std::max<Ms>(0, end - now) : left; }
    int minutes(Ms now) const { return int((remaining(now) + 59999) / 60000); }
    double fraction(Ms now) const { return double(remaining(now)) / total(); }
    void command(int i, Ms now) {
        if (i == -2) {
            hidden = !hidden;
            return;
        }
        hidden = false;
        if (i >= 0 && (state == Pick || state == Done)) {
            choice = i;
            end = now + total();
            state = Run;
        }
    }
    bool tick(Ms now, bool slept = false) {
        if (state != Run || now < end)
            return false;
        state = Done;
        left = 0;
        return !slept && now - end < 1500;
    }
    void pause(Ms now) {
        if (state == Run && now < end) {
            left = end - now;
            state = Pause;
        } else if (state == Pause) {
            end = now + left;
            state = Run;
        }
    }
    void stop() {
        left = 0;
        state = Pick;
    }
};
