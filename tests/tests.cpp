#include "schedule.h"
#include "timer.h"
#include "preferences.h"
#include <filesystem>
#undef NDEBUG
#include <cassert>
void testScheduling() {
    assert(schedule::redrawDelay(60001) == 1);
    assert(schedule::redrawDelay(60000) == 500);
    assert(schedule::redrawDelay(200) == 200);
    Timer timer;
    assert(schedule::timerWait(timer, true, 0, 0) == -1);
    timer.command(0, 0);
    assert(schedule::timerWait(timer, false, 0, 0) == 1000);
    assert(schedule::timerWait(timer, false, timer.end - 25, 0) == 25);
    assert(schedule::timerWait(timer, true, 100, 100) == 1);
    int wait = schedule::timerWait(timer, true, 100, 300);
    assert(schedule::limitWait(wait, 180) == 180);
    assert(schedule::limitWait(wait, 300) == 200);
    assert(schedule::limitWait(-1, 100) == 100);
}

int main() {
    testScheduling();
    for (int i = 0; i < 6; i++) {
        Timer t;
        assert(parseCommand(std::to_string(lengths[i])) == i);
        t.command(i, 123);
        assert(t.minutes(123) == lengths[i]);
        auto e = t.end;
        t.command(ToggleVisibility, 200);
        assert(t.hidden);
        t.command((i + 1) % 6, 201);
        assert(!t.hidden && e == t.end && t.choice == i);
        assert(t.minutes(e - 61000) == 2 && t.minutes(e - 60000) == 1 && t.minutes(e - 1) == 1);
        if (i == 2) {
            assert(t.fraction(e - 450000) == .5 && t.minutes(e - 450000) == 8);
            assert(t.fraction(e - 30000) == 1. / 30);
        }
        t.pause(e - 321);
        t.command(ToggleVisibility, e);
        assert(!t.tick(e + 10000, true) && t.remaining(e + 10000) == 321);
        t.pause(e + 10000);
        assert(t.tick(e + 10321) && t.hidden && !t.tick(e + 10322));
        t.command(-1, e + 10323);
        assert(t.state == Timer::Done && !t.hidden && t.minutes(e + 10323) == 0);
        t.command(i, e + 20000);
        assert(!t.tick(t.end, true) && t.state == Timer::Done);
        t.command(i, t.end);
        t.stop();
        assert(!t.tick(t.end) && t.state == Timer::Pick);
    }
    auto path = std::filesystem::temp_directory_path() / "leo-pref-test.txt";
    Pref p;
    p.choice = 4;
    p.volume = 55;
    p.color = 2;
    p.save(path.string());
    Pref q;
    q.load(path.string());
    assert(q.choice == 4 && q.volume == 55 && q.color == 2);
    std::ofstream(path) << "broken";
    Pref safe;
    safe.load(path.string());
    assert(safe.choice == 2 && safe.volume == 20);
    std::filesystem::remove(path);
    assert(parseCommand("015") == InvalidCommand && parseCommand("1") == InvalidCommand && parseCommand("--toggle") == ToggleVisibility);
}
