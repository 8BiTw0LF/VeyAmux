// Keeps the sound of a capture card beside its picture for hours.
//
// The card and the speakers each have a clock of their own, a few thousandths of a percent apart. When the card's is the
// faster, its sound arrives quicker than it is played, and what is left over waits in front of us, in the recording stream:
// a third of a second after an hour, and more with a poorer clock. (The queue to the speakers never shows it: it is full,
// and stays as long as it was asked to be.) So the sound is played a hair faster while something waits: at most 0.5 %, a
// twelfth of a semitone. After a long stop, such as a suspended computer, the old sound is skipped instead.
//
// How much waits: the recording stream's latency, less what it is when nothing waits. Nothing waits when a read had to.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

class AudioDrift {
public:
    explicit AudioDrift(int rate, int blockFrames) : rate_(rate), windowBlocks_(std::max(1, rate / 2 / std::max(1, blockFrames))) {}

    // After every read: how long it had to wait and the recording stream's latency after it (seconds).
    // The answer is how many frames to read and throw away now (nearly always 0).
    int measure(double waited, double latency) {
        waited_ += waited;
        floor_ = blocks_ == 0 ? latency : std::min(floor_, latency);
        if (++blocks_ < windowBlocks_) return 0;
        const bool empty = waited_ > 0.002;
        blocks_ = 0; waited_ = 0;
        if (empty) {   // (upward only slowly: one stutter of a busy computer is not to be taken for an empty stream)
            idle_ = idle_ < 0 ? floor_ : std::min(floor_, idle_ + 0.001);
            speed_ *= 0.5;
            if (speed_ < 1e-5) speed_ = 0;
            behind_ = std::max(0.0, floor_ - idle_);
        } else {
            behind_ = std::max(0.0, floor_ - std::max(0.0, idle_));
            speed_ = std::min(kMost, behind_ / 2);
        }
        if (behind_ <= (idle_ < 0 ? 0.4 : 0.12)) return 0;
        join_ = true; speed_ = 0;
        return int((behind_ - 0.01) * rate_);
    }

    // The block as it is to be played. Untouched, to the bit, until something has had to be caught up.
    void play(const std::vector<int16_t>& in, std::vector<int16_t>& out) {
        const size_t n = in.size() / 2;
        out.clear();
        if (n == 0) return;
        if (speed_ == 0 && at_ < 0) out = in;
        else {
            if (at_ < 0) at_ = 2;   // the sample after the last one played
            // through four samples (Catmull-Rom), the first three of them from the block before
            const auto s = [&](size_t i, int c) { return double(i < 3 ? past_[i * 2 + size_t(c)] : in[(i - 3) * 2 + size_t(c)]); };
            for (; at_ < double(n); at_ += 1 + speed_) {
                const size_t i = size_t(at_);
                const double t = at_ - double(i);
                for (int c = 0; c < 2; ++c) {
                    const double a = s(i, c), b = s(i + 1, c), d = s(i + 2, c), e = s(i + 3, c);
                    const double v = b + 0.5 * t * (d - a + t * (2 * a - 5 * b + 4 * d - e + t * (3 * (b - d) + e - a)));
                    out.push_back(int16_t(std::clamp(std::lround(v), -32768L, 32767L)));
                }
            }
            at_ -= double(n);
        }
        if (n >= 3) std::copy(in.end() - 6, in.end(), past_);
        if (join_ && !out.empty()) {   // after a skip: from where the sound was to where it is now, without a click
            const size_t m = out.size() / 2;
            for (size_t i = 0; i < m; ++i) for (int c = 0; c < 2; ++c) {
                int16_t& v = out[i * 2 + size_t(c)];
                const double k = double(i + 1) / double(m);
                v = int16_t(std::lround(last_[c] * (1 - k) + v * k));
            }
            join_ = false;
        }
        if (!out.empty()) std::copy(out.end() - 2, out.end(), last_);
    }

    double speed() const { return speed_; }     // 0.001 = 0.1 % faster
    double behind() const { return behind_; }   // seconds

private:
    static constexpr double kMost = 0.005;
    int rate_, windowBlocks_, blocks_ = 0;
    double waited_ = 0, floor_ = 0, idle_ = -1, behind_ = 0, speed_ = 0;
    double at_ = -1;                            // where the next sample is taken; -1 = never needed
    int16_t past_[6] = {}, last_[2] = {};
    bool join_ = false;
};
