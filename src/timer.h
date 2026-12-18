#pragma once
#include <algorithm>
#include <string>
#include <cstdint>
using Ms = int64_t;
constexpr int ToggleVisibility = -2;
constexpr int InvalidCommand = -3;
constexpr int lengths[] = {5, 10, 15, 30, 45, 60};
inline int parseCommand(std::string argument) {
    if (argument == "--toggle")
        return ToggleVisibility;
    for (int presetIndex = 0; presetIndex < 6; presetIndex++)
        if (argument == std::to_string(lengths[presetIndex]))
            return presetIndex;
    return InvalidCommand;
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
    void command(int commandCode, Ms now) {
        if (commandCode == ToggleVisibility) {
            hidden = !hidden;
            return;
        }
        hidden = false;
        if (commandCode >= 0 && (state == Pick || state == Done)) {
            choice = commandCode;
            end = now + total();
            state = Run;
        }
    }
    bool tick(Ms now, bool resumedFromSleep = false) {
        if (state != Run || now < end)
            return false;
        state = Done;
        left = 0;
        return !resumedFromSleep && now - end < 1500;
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
