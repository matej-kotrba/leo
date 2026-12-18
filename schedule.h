#pragma once
#include "timer.h"

namespace schedule {
// The countdown rounds up, so the label changes exactly on the minute.
inline Ms redrawDelay(Ms remaining) {
    return std::min<Ms>(500, (remaining - 1) % 60000 + 1);
}

// SDL uses a negative timeout to wait indefinitely.
inline int limitWait(int timeout, int limit) {
    return timeout < 0 ? limit : std::min(timeout, limit);
}

inline int timerWait(const Timer &timer, bool visible, Ms now, Ms nextRedraw) {
    if (timer.state != Timer::Run)
        return -1;
    if (!visible)
        return int(std::min<Ms>(1000, timer.remaining(now)));
    return std::max(1, int(nextRedraw - now));
}
} // namespace schedule
