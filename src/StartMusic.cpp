#include "StartMusic.h"

#include <pulse/simple.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

namespace veyamux {

namespace {
constexpr double kVolume = 0.10;     // never louder than 10 %
constexpr double kFadeIn = 3.0;      // the track's first seconds
constexpr double kResumeFade = 0.8;  // back from a pause
}  // namespace

StartMusic::StartMusic(std::vector<MusicFile> styles) : files_(std::move(styles)) {}

StartMusic::~StartMusic() {
    quit_ = true;
    if (thread_.joinable()) thread_.join();
}

void StartMusic::setPlaying(bool on) {
    if (on == playing_.load()) return;
    playing_ = on;
    if (on && !thread_.joinable() && !files_.empty()) thread_ = std::thread([this] { run(); });
}

void StartMusic::setSink(const std::string& sink) {
    { std::lock_guard l(sinkM_); sink_ = sink; }
    ++sinkGen_;
}

void StartMusic::run() {
    constexpr int rate = 48000;
    pa_simple* out = nullptr;
    int outGen = -1;
    auto openOut = [&] {
        if (out) { pa_simple_free(out); out = nullptr; }
        pa_sample_spec ss{PA_SAMPLE_FLOAT32LE, rate, 2};
        pa_buffer_attr a{};
        a.maxlength = uint32_t(-1); a.prebuf = uint32_t(-1); a.minreq = uint32_t(-1); a.fragsize = uint32_t(-1);
        a.tlength = uint32_t(pa_usec_to_bytes(150000, &ss));   // (a pause is heard within 0.15 s)
        std::string sink;
        { std::lock_guard l(sinkM_); sink = sink_; }
        outGen = sinkGen_;
        int err = 0;
        out = pa_simple_new(nullptr, "VeyAmux", PA_STREAM_PLAYBACK, sink.empty() ? nullptr : sink.c_str(), "start music", &ss, nullptr, &a, &err);
        if (!out && !sink.empty()) out = pa_simple_new(nullptr, "VeyAmux", PA_STREAM_PLAYBACK, nullptr, "start music", &ss, nullptr, &a, &err);
        if (!out) std::fprintf(stderr, "Start music: no sound output\n");
    };

    StyledMusic music(files_);
    constexpr int kBlock = 960;    // 20 ms
    std::vector<float> buf(kBlock * 2);
    int64_t played = 0;            // samples since the start
    int64_t resumed = -1;          // where the fade from a pause began, or -1
    bool wasPlaying = true;
    while (!quit_) {
        if (!playing_) {
            if (out && wasPlaying) pa_simple_flush(out, nullptr);
            wasPlaying = false;
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }
        if (!wasPlaying) { wasPlaying = true; resumed = played; }
        if (!out || outGen != sinkGen_) openOut();
        if (!out) { std::this_thread::sleep_for(std::chrono::milliseconds(500)); continue; }
        const int64_t at = music.position();
        if (!music.render(buf.data(), kBlock, styleWanted_)) { std::fprintf(stderr, "Start music: the tune could not be read\n"); break; }
        for (int i = 0; i < kBlock; ++i) {
            double g = kVolume * std::min(1.0, double(at + i) / rate / kFadeIn);
            if (resumed >= 0) g *= std::min(1.0, double(played + i - resumed) / rate / kResumeFade);
            buf[size_t(i) * 2] = float(buf[size_t(i) * 2] * g);
            buf[size_t(i) * 2 + 1] = float(buf[size_t(i) * 2 + 1] * g);
        }
        played += kBlock;
        if (resumed >= 0 && double(played - resumed) / rate > kResumeFade) resumed = -1;
        int err = 0;
        if (pa_simple_write(out, buf.data(), buf.size() * sizeof(float), &err) < 0) { pa_simple_free(out); out = nullptr; }
    }
    if (out) pa_simple_free(out);
}

}  // namespace veyamux
