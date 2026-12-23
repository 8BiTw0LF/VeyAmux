// The start music's styles: the same length, a style change that goes on from the same sample, and a loop.
//   veyamux-music-test assets/music
#include "MusicTrack.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

using namespace veyamux;

static int fails = 0;
static void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) ++fails; }
static double diff(const std::vector<float>& a, const std::vector<float>& b) {   // relative to the sound itself
    double d = 0, e = 1e-9;
    for (size_t i = 0; i < a.size(); ++i) { d += (a[i] - b[i]) * (a[i] - b[i]); e += a[i] * a[i]; }
    return std::sqrt(d / e);
}

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "assets/music";
    std::vector<std::string> raw;
    for (const char* n : {"nexus3", "nexus3-code", "nexus3-inferno", "nexus3-retro"}) {
        std::ifstream f(dir + "/" + n + ".opus", std::ios::binary);
        raw.emplace_back(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }
    std::vector<MusicFile> files;
    for (const auto& r : raw) files.push_back({reinterpret_cast<const uint8_t*>(r.data()), r.size()});

    constexpr int block = 960, second = 48000;
    std::vector<float> b(block * 2);
    // every style from its start: 120 s in one go against a jump to the same place, and where it begins again
    int64_t length[4] = {};
    for (size_t s = 0; s < files.size(); ++s) {
        auto t = MusicTrack::open(files[s], 0);
        check(t != nullptr, "the style opens");
        if (!t) return 1;
        std::vector<float> run(second * 2), jump(second * 2);
        const int64_t at = 120 * second + 137;
        std::vector<float> skip(137 * 2);
        for (int i = 0; i < 120 * 50; ++i) t->read(b.data(), block);
        t->read(skip.data(), 137);
        t->read(run.data(), second);
        auto j = MusicTrack::open(files[s], at);
        check(j && j->read(jump.data(), second) && diff(run, jump) < 0.02, "a jump lands on the same sample");
        int64_t before = t->position();
        while (t->read(b.data(), block) && t->position() > before && before < int64_t(1000) * second) before = t->position();
        length[s] = before - t->position() + block;
        std::printf("      %.4f s\n", double(length[s]) / second);
        check(length[s] == length[0], "the same length as the first style");
        auto again = MusicTrack::open(files[s], 0);     // and after its end it is the same music from the start
        const int from = int(t->position());
        std::vector<float> head(size_t(from) * 2 + 2);
        if (from > 0) again->read(head.data(), from);
        t->read(run.data(), second); again->read(jump.data(), second);
        check(from < block && diff(jump, run) < 0.02, "the loop starts again from the first sample");
    }
    // changes on the way: the place in the tune goes on, and after the crossfade the sound is the new style's at that place
    StyledMusic m(files);
    int64_t frames = 0;
    auto run = [&](int style, int blocks) { for (int i = 0; i < blocks; ++i) { if (!m.render(b.data(), block, style)) { check(false, "render"); return; } frames += block; } };
    run(0, 500);
    for (const int s : {1, 2, 3, 0, 2}) {
        run(s, 100);
        check(m.style() == s && m.position() == frames, "a change of style goes on from the same place");
        auto t = MusicTrack::open(files[size_t(s)], m.position());
        std::vector<float> want(block * 2);
        t->read(want.data(), block);
        run(s, 1);
        check(diff(want, b) < 0.02, "and is then exactly the new style");
    }
    run(1, 5); run(3, 5); run(2, 5); run(3, 150);   // clicking through the themes
    check(m.style() == 3 && m.position() == frames, "quick changes end in the last one");
    while (frames < length[0] - 20 * block) run(3, 1);
    run(1, 200);                                    // a change across the end of the tune
    check(m.style() == 1 && m.position() == frames - length[0], "a change across the loop stays together");
    StyledMusic broken({files[0], MusicFile{}});
    check(broken.render(b.data(), block, 0) && broken.render(b.data(), block, 1) && broken.style() == 0, "an unreadable style leaves the old one playing");
    std::printf("%s\n", fails ? "FAILED" : "all passed");
    return fails ? 1 : 0;
}
