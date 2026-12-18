#include "timer.h"
#include "preferences.h"
#include <filesystem>
#undef NDEBUG
#include <cassert>
int main() {
    for (int i = 0; i < 6; i++) {
        Timer t;
        assert(parse(std::to_string(lengths[i])) == i);
        t.command(i, 123);
        assert(t.minutes(123) == lengths[i]);
        auto e = t.end;
        t.command(-2, 200);
        assert(t.hidden);
        t.command((i + 1) % 6, 201);
        assert(!t.hidden && e == t.end && t.choice == i);
        assert(t.minutes(e - 61000) == 2 && t.minutes(e - 60000) == 1 && t.minutes(e - 1) == 1);
        if (i == 2) {
            assert(t.fraction(e - 450000) == .5 && t.minutes(e - 450000) == 8);
            assert(t.fraction(e - 30000) == 1. / 30);
        }
        t.pause(e - 321);
        t.command(-2, e);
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
    auto path = std::filesystem::temp_directory_path() / "minutka-pref-test.txt";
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
    assert(parse("015") == -3 && parse("1") == -3 && parse("--toggle") == -2);
}
