#include "schedule.h"
#include "timer.h"
#include "preferences.h"
#include "focus.h"
#include <vector>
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

void testDroppedPosition() {
    auto path = (std::filesystem::temp_directory_path() / "leo-position-test.txt").string();
    auto load = [&](std::string text) {
        std::ofstream(path) << text;
        Pref loaded;
        loaded.load(path);
        return loaded;
    };
    const std::string old = "4 1 2 0 1 0 0 35 1 75 2 24";
    auto valid = [](const Pref &p) {
        return p.choice == 4 && p.style == 1 && p.screen == 1 && p.key == 'K' && p.margin == 24;
    };
    Pref p = load(old);
    assert(valid(p) && !p.moved);
    p.save(path);
    std::string saved;
    std::getline(std::ifstream(path), saved);
    assert(saved == old);
    p.moved = true;
    p.x = -120;
    p.y = 340;
    p.save(path);
    Pref q;
    q.load(path);
    assert(valid(q) && q.moved && q.x == -120 && q.y == 340);
    for (std::string extra : {" ", " garbage", " 5", " 5 x", " 99999999999 5", " 5 -100000"}) {
        p = load(old + extra);
        assert(valid(p) && !p.moved && !p.x && !p.y);
    }
    std::filesystem::remove(path);
}

void testArrowFocus() {
    struct Cell {
        int x, y, w, h;
    };
    // Three columns above a row that starts further right, as in Settings.
    std::vector<Cell> cells = {{0, 0, 100, 50},    {0, 60, 100, 20},   {110, 0, 100, 50},
                               {110, 60, 100, 20}, {220, 0, 100, 50},  {220, 60, 100, 20},
                               {105, 90, 100, 20}, {0, 120, 100, 20}};
    assert(nearestCell(cells, 0, 1, 0) == 2 && nearestCell(cells, 2, 1, 0) == 4);
    assert(nearestCell(cells, 4, -1, 0) == 2 && nearestCell(cells, 0, 0, 1) == 1);
    assert(nearestCell(cells, 1, 0, 1) == 7 && nearestCell(cells, 3, 0, 1) == 6);
    assert(nearestCell(cells, 7, 0, -1) == 1 && nearestCell(cells, 5, 0, 1) == 6);
    assert(nearestCell(cells, 4, 1, 0) == 4 && nearestCell(cells, 0, 0, -1) == 0);
}

int main() {
    testScheduling();
    testDroppedPosition();
    testArrowFocus();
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
