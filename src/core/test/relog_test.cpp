// relog.hpp's tests: a logout and the next login told from a zone change.
// From a Visual Studio developer prompt (x86):
//   cl /EHsc /std:c++20 /W4 /nologo relog_test.cpp
#include <cstdio>

#include "../relog.hpp"

using vanacore::relog::Now;
using vanacore::relog::Step;
using vanacore::relog::Watch;

namespace {

int g_failures = 0;
void check(bool ok, const char* what)
{
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

constexpr unsigned kAnn = 11, kBob = 22;

// A watch with Ann in play at 1000 ms
Watch in_play()
{
    Watch watch;
    check(watch.step({0, 0, false, false}) == Step::None, "the title screen at the start is no logout");
    check(watch.step({1000, kAnn, false, false}) == Step::None, "the first login is boot.txt's own");
    return watch;
}

} // namespace

int main()
{
    {
        Watch w = in_play();
        check(w.step({2000, kAnn, false, true}) == Step::Left, "the logout packet: left, the character still there");
        check(w.step({2016, kAnn, false, false}) == Step::None, "the same character for a moment more is no login");
        check(w.step({3000, 0, false, false}) == Step::None, "gone: not left twice");
        check(w.step({60000, 0, false, false}) == Step::None, "still at the title");
        check(w.step({61000, kBob, false, false}) == Step::Entered, "the next character is in");
        check(w.step({61016, kBob, false, false}) == Step::None, "in once");
        check(w.step({62000, kBob, false, true}) == Step::Left, "and it can log out too");
    }
    {
        Watch w = in_play();
        w.step({2000, kAnn, false, true});
        w.step({3000, 0, false, false});
        check(w.step({9000, kAnn, false, false}) == Step::Entered, "the same character back in counts");
    }
    {
        Watch w = in_play();
        check(w.step({2000, 0, true, false}) == Step::None, "a zone change");
        check(w.step({90000, 0, true, false}) == Step::None, "a slow one");
        check(w.step({90016, kAnn, false, false}) == Step::None, "back from it");
        check(w.step({90032, 0, false, false}) == Step::None, "gone for a frame");
        check(w.step({90048, kAnn, false, false}) == Step::None, "and back: nothing");
    }
    {
        Watch w = in_play();
        check(w.step({2000, 0, false, false}) == Step::None, "a lost connection isn't a logout at once");
        check(w.step({4999, 0, false, false}) == Step::None, "nor just before 3 s");
        check(w.step({5000, 0, false, false}) == Step::Left, "it is after 3 s");
        check(w.step({9000, kAnn, false, false}) == Step::Entered, "and back in");
    }
    {
        Watch w = in_play();
        check(w.step({2000, kBob, false, false}) == Step::Left, "another character, the logout never seen");
        check(w.step({2016, kBob, false, false}) == Step::Entered, "is in on the next frame");
    }
    {
        Watch w = in_play();
        w.step({2000, kAnn, false, true});
        check(w.step({31999, kAnn, false, false}) == Step::None, "announced but not gone yet");
        check(w.step({32000, kAnn, false, false}) == Step::Entered, "never went: its addons come back after 30 s");
    }
    std::printf("%s (%d failed)\n", g_failures == 0 ? "PASS" : "FAIL", g_failures);
    return g_failures == 0 ? 0 : 1;
}
