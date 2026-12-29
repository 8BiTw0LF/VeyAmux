// AudioDrift: hours of capture-card sound with clocks that differ, in simulated time. No sound hardware needed.
#include "AudioDrift.h"
#include <cstdio>
#include <cstdlib>

namespace {
int failed = 0;
void check(bool ok, const char* what, double value) { std::printf("%s %s (%.4f)\n", ok ? "ok  " : "FAIL", what, value); failed += !ok; }

struct Run { double endBehind, maxBehind, maxStep; long gaps; };
// ppm: how much faster the card's clock is. chunk: frames the sound server hands over at a time. fixed: latency that is always
// there. stallAt: the program stops for a second then
Run run(double ppm, double hours, int chunk, double fixed, bool correct, double stallAt = -1) {
    constexpr int kRate = 48000, kBlock = 240, kQueue = 960;
    const double in = kRate * (1 + ppm * 1e-6);
    AudioDrift d(kRate, kBlock);
    std::vector<int16_t> b(kBlock * 2), o;
    static const std::vector<int16_t> tone = [] { std::vector<int16_t> t; for (int i = 0; i < 218; ++i) t.push_back(int16_t(std::lround(8000 * std::sin(i * 6.283185307179586 / 218)))); return t; }();   // 220 Hz
    double now = 0, queued = 0; int16_t last = 0; long taken = 0; Run r{};
    const auto arrived = [&](double t) { return long(t * in / chunk) * chunk; };
    const auto tick = [&](double t) { const double gone = (t - now) * kRate; if (gone > queued && now > 1) ++r.gaps; queued = std::max(0.0, queued - gone); now = t; };
    while (now < hours * 3600) {
        const auto read = [&] {
            double waited = 0;
            if (arrived(now) < taken + kBlock) { const double t = (std::ceil(double(taken + kBlock) / chunk) * chunk + 0.01) / in; waited = std::max(0.0, t - now); tick(std::max(t, now)); }
            for (int i = 0; i < kBlock; ++i) { b[size_t(i) * 2] = b[size_t(i) * 2 + 1] = tone[size_t((taken + i) % 218)]; }
            taken += kBlock; return waited; };
        if (stallAt > 0 && now > stallAt) { tick(now + 1); stallAt = -1; }
        const double waited = read();
        if (correct) d.play(b, o); else o = b;
        for (size_t i = 0; i < o.size(); i += 2) { r.maxStep = std::max(r.maxStep, double(std::abs(o[i] - last))); last = o[i]; }
        // the queue takes a block when there is room for it
        const double n = double(o.size() / 2);
        if (queued + n > kQueue) tick(now + (queued + n - kQueue) / kRate);
        queued += n;
        const double behind = double(arrived(now) - taken) / kRate;
        if (now > 60) r.maxBehind = std::max(r.maxBehind, behind);
        r.endBehind = behind;
        if (correct) for (int s = d.measure(waited, behind + fixed); s > 0; s -= kBlock) read();
    }
    return r;
}
}

int main() {
    // as it was: 100 ppm is a third of a second after an hour
    const double before = run(100, 1, 240, 0, false).endBehind;
    check(before > 0.3, "without it, the sound is behind after an hour", before);
    for (double ppm : { 0.0, 20.0, 100.0, 500.0, 2000.0, -100.0 }) for (int chunk : { 240, 1024 }) for (double fixed : { 0.0, 0.03 }) {
        const Run r = run(ppm, 0.4, chunk, fixed, true);
        char what[120]; std::snprintf(what, sizeof(what), "%+.0f ppm, %d at a time, %.0f ms always there: most behind in 24 minutes", ppm, chunk, fixed * 1000);
        check(r.maxBehind < 0.045, what, r.maxBehind);
        check(r.maxStep < 300, "   no click", r.maxStep);        // (the tone itself moves 231 a sample)
        const Run old = run(ppm, 0.4, chunk, fixed, false);
        check(r.gaps <= old.gaps + 2, "   no more gaps than before", double(r.gaps - old.gaps));
    }
    const Run s = run(100, 1, 1024, 0.03, true, 1800);
    check(s.endBehind < 0.045, "a second's stop is caught up", s.endBehind);
    check(s.maxStep < 400, "   without a click", s.maxStep);
    // nothing to catch up: not a bit is changed
    AudioDrift d(48000, 240); std::vector<int16_t> in(480), out; bool same = true;
    for (int k = 0; k < 2000; ++k) { for (auto& v : in) v = int16_t(std::rand()); d.play(in, out); same = same && in == out; d.measure(0.004, 0.01); }
    check(same, "untouched when the clocks agree", 0);
    std::printf(failed ? "%d FAILED\n" : "all ok\n", failed);
    return failed != 0;
}
