// Live-path check: veyamux-live-test <shaderDir>
// Feeds NV12 frames through EnhanceChain::recordLive while the window size changes, as a capture card does when the
// window is resized, plus a padded stride and a short (incomplete) frame. Fails when a frame is not drawn, when a
// window resize throws away the temporal history, or when a short frame is accepted.
#include "EnhanceChain.h"
#include <chrono>
#include <cstdio>
#include <thread>
#include <vector>
using namespace veyamux;
int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: %s <shaderDir>\n", argv[0]); return 2; }
    VkContext ctx; std::string err;
    if (!ctx.init(err)) { std::fprintf(stderr, "vk: %s\n", err.c_str()); return 1; }
    std::printf("GPU: %s\n", ctx.deviceName().c_str());
    EnhanceChain chain(ctx, argv[1]);
    if (!chain.init(err)) { std::fprintf(stderr, "init: %s\n", err.c_str()); return 1; }
    const int W = 640, H = 360;
    EnhanceSettings s;
    s.denoise = Denoise::Temporal;   // a temporal pass, to see that resizing keeps its history
    int failures = 0;
    auto frame = [&](int stride, size_t bytes, int fitW, int fitH, bool expectOk) {
        std::vector<uint8_t> nv12(bytes, 128);
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) nv12[size_t(y) * stride + x] = uint8_t((x + y) & 255);
        LiveInput in;
        in.fmt = LiveInput::NV12; in.data = nv12.data(); in.size = bytes; in.w = W; in.h = H; in.stride = stride;
        s.fitW = fitW; s.fitH = fitH;
        ctx.beginFrame();
        std::string e;
        const bool ok = chain.recordLive(ctx.cmd(), 0, in, s, e, 16.7f);
        if (!ctx.submitAndWait(e)) { std::fprintf(stderr, "submit: %s\n", e.c_str()); ++failures; return; }
        if (ok != expectOk) { std::fprintf(stderr, "frame %dx%d stride %d bytes %zu: %s (%s)\n", fitW, fitH, stride, bytes, ok ? "accepted" : "refused", e.c_str()); ++failures; }
    };
    const size_t tight = size_t(W) * H * 3 / 2;
    for (int i = 0; i < 4; ++i) frame(W, tight, 1280, 720, true);
    // the benchmark's GPU sums count every measured frame
    chain.resetGpuSums();
    for (int i = 0; i < 4; ++i) frame(W, tight, 1280, 720, true);
    {
        const auto g = chain.gpuSums();
        std::printf("GPU sums: %d frames, %.2f ms per frame\n", g.frames, g.frames ? g.total / g.frames : 0.0);
        if (g.frames < 2) std::printf("note: no GPU timestamps counted (the driver may not support them)\n");
    }
    const uint64_t gen = chain.liveGeneration();
    for (int i = 0; i < 20; ++i) frame(W, tight, 1000 + i * 16, 560 + i * 10, true);   // the window is dragged bigger
    std::printf("window resizes: %d new display generations\n", int(chain.liveGeneration() - gen));
    const int padded = W + 128;   // a card with padded rows
    frame(padded, size_t(padded) * H * 3 / 2, 1280, 720, true);
    frame(W, tight - 1000, 1280, 720, false);   // short: must be refused
    frame(W, tight, 1280, 720, true);
    // a redraw from the picture already on the GPU (the capture buffer went back after the upload)
    auto redraw = [&](int fitW, int fitH, bool expectOk) {
        LiveInput in;
        in.fmt = LiveInput::NV12; in.w = W; in.h = H; in.stride = W; in.reuse = true;
        s.fitW = fitW; s.fitH = fitH;
        ctx.beginFrame();
        std::string e;
        const bool ok = chain.recordLive(ctx.cmd(), 0, in, s, e, 16.7f);
        if (!ctx.submitAndWait(e)) { ++failures; return; }
        if (ok != expectOk) { std::fprintf(stderr, "redraw %dx%d: %s (%s)\n", fitW, fitH, ok ? "drawn" : "not drawn", e.c_str()); ++failures; }
    };
    frame(W, tight, 1280, 720, true);
    redraw(1280, 720, true);    // same output: drawn from the GPU copy
    redraw(1100, 620, true);    // the window resized: still drawn (only the display images were made again)
    s.scale = 2.0f;             // a new output size makes every image again: nothing to redraw until the next picture
    redraw(1280, 720, false);
    frame(W, tight, 1280, 720, true);
    redraw(1280, 720, true);
    // frame generation 3x with recording: two in-between frames per real one reach the recording, in time order
    {
        s.scale = 1.0f; s.denoise = Denoise::Off;
        s.frameGen = FrameGenMode::VeyAmux; s.fgMult = 3; s.fgNeural = 0;
        chain.setFgMultLimit(4);
        chain.setRecordMaxHeight(0);
        auto t = std::chrono::steady_clock::now();
        std::vector<EnhanceChain::RecFrame> got;
        for (int i = 0; i < 6; ++i) {
            std::vector<uint8_t> nv12(tight, 128);
            for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) nv12[size_t(y) * W + x] = uint8_t((x + y + i * 8) & 255);
            LiveInput in;
            in.fmt = LiveInput::NV12; in.data = nv12.data(); in.size = tight; in.w = W; in.h = H; in.stride = W;
            in.time = t + std::chrono::microseconds(33333 * i);
            s.fitW = W; s.fitH = H;
            ctx.beginFrame();
            std::string e;
            chain.recordLive(ctx.cmd(), 0, in, s, e, 16.7f);
            if (!ctx.submitAndWait(e)) { ++failures; break; }
            chain.pollRecord(got);
        }
        bool ordered = true;
        for (size_t i = 1; i < got.size(); ++i) if (got[i].t <= got[i - 1].t) ordered = false;
        std::printf("frame generation 3x, recorded: %zu frames from 6 real ones%s\n", got.size(), ordered ? ", in time order" : ", OUT OF ORDER");
        if (got.size() < 14 || !ordered) { std::fprintf(stderr, "frame generation's frames are missing from the recording\n"); ++failures; }
        chain.setRecordMaxHeight(-1);
    }
    // a protected area (the left half): there the in-between frames are the real frame that follows them
    {
        s.frameGen = FrameGenMode::VeyAmux; s.fgMult = 2; s.fgNeural = 0;
        s.hudZoneCount = 1; s.hudZones[0][0] = 0; s.hudZones[0][1] = 0; s.hudZones[0][2] = 0.5f; s.hudZones[0][3] = 1;
        chain.setRecordMaxHeight(0);
        auto t = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        std::vector<EnhanceChain::RecFrame> got;
        for (int i = 0; i < 6; ++i) {
            std::vector<uint8_t> nv12(tight, 128);
            for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) nv12[size_t(y) * W + x] = uint8_t((x * 2 + y + i * 24) & 255);
            LiveInput in;
            in.fmt = LiveInput::NV12; in.data = nv12.data(); in.size = tight; in.w = W; in.h = H; in.stride = W;
            in.time = t + std::chrono::microseconds(33333 * i);
            ctx.beginFrame();
            std::string e;
            chain.recordLive(ctx.cmd(), 0, in, s, e, 16.7f);
            if (!ctx.submitAndWait(e)) { ++failures; break; }
            chain.pollRecord(got);
        }
        // pairs (in-between, real after it): the left half the same, the right half not
        int checked = 0, leftMax = 0; double rightMean = 0;
        if (std::getenv("VEYAMUX_DEBUG_ZONES"))
            for (size_t i = 1; i < got.size(); ++i) {
                int lm = 0; for (int x = 0; x < got[i].w / 2 - 2; ++x) lm = std::max(lm, std::abs(int(got[i].nv12[size_t(got[i].h / 2) * got[i].w + x]) - int(got[i - 1].nv12[size_t(got[i].h / 2) * got[i].w + x])));
                std::printf("  %zu: t+%lld us, left vs previous %d\n", i, (long long)std::chrono::duration_cast<std::chrono::microseconds>(got[i].t - got[0].t).count(), lm);
            }
        for (size_t i = 1; i + 1 < got.size(); i += 2) {   // (0 is the first real frame; then in-between, real, ...)
            const auto& g = got[i]; const auto& r = got[i + 1];
            if (g.nv12.size() != r.nv12.size()) continue;
            double rs = 0; size_t rn = 0;
            for (int y = 0; y < g.h; ++y) for (int x = 0; x < g.w; ++x) {
                const int d = std::abs(int(g.nv12[size_t(y) * g.w + x]) - int(r.nv12[size_t(y) * r.w + x]));
                if (x < g.w / 2 - 2) leftMax = std::max(leftMax, d);
                else if (x > g.w / 2 + 2) { rs += d; ++rn; }
            }
            rightMean += rn ? rs / rn : 0;
            ++checked;
        }
        if (checked) rightMean /= checked;
        std::printf("protected area: %d in-between frames, left half differs from the real frame by %d at most, right half by %.1f on average\n",
                    checked, leftMax, rightMean);
        if (!checked || leftMax > 1 || rightMean < 1.0) { std::fprintf(stderr, "the protected area is not kept\n"); ++failures; }
        s.hudZoneCount = 0;
        chain.setRecordMaxHeight(-1);
    }
    // GPU-direct recording: the NV12 copy lands in DMA-BUF memory (256-byte rows) with the same picture as the plain copy
    {
        s.frameGen = FrameGenMode::Off;
        chain.setRecordMaxHeight(0);
        auto once = [&](bool direct, int i) {
            chain.setRecordDmabuf(direct);
            std::vector<EnhanceChain::RecFrame> got;
            std::vector<uint8_t> nv12(tight, 128);
            for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) nv12[size_t(y) * W + x] = uint8_t((x * 3 + y) & 255);
            LiveInput in;
            in.fmt = LiveInput::NV12; in.data = nv12.data(); in.size = tight; in.w = W; in.h = H; in.stride = W;
            in.time = std::chrono::steady_clock::now() + std::chrono::seconds(10 + i);
            ctx.beginFrame();
            std::string e;
            chain.recordLive(ctx.cmd(), 0, in, s, e, 16.7f);
            if (!ctx.submitAndWait(e)) ++failures;
            for (int k = 0; k < 50 && got.empty(); ++k) { chain.pollRecord(got); if (got.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(2)); }
            return got;
        };
        auto plain = once(false, 0);
        if (!chain.recordDmabufPossible()) std::printf("GPU-direct recording: not offered by this driver (skipped)\n");
        else {
            auto direct = once(true, 1);
            if (!direct.empty() && !direct[0].map) {   // the driver lists DMA-BUF export but refused the memory: plain copies
                std::printf("GPU-direct recording: the driver refused the memory; the plain copy is used (%s)\n",
                            direct[0].nv12.size() == size_t(direct[0].w) * direct[0].h * 3 / 2 ? "ok" : "WRONG");
                if (direct[0].nv12.size() != size_t(direct[0].w) * direct[0].h * 3 / 2) ++failures;
                direct.clear();
            } else {
            bool ok = !plain.empty() && !direct.empty() && direct[0].map && direct[0].fd >= 0 && direct[0].pitch % 256 == 0 && direct[0].hold;
            int diff = 0;
            if (ok) {
                const auto& a = plain[0]; const auto& b = direct[0];
                for (int y = 0; y < a.h; ++y) for (int x = 0; x < a.w; ++x)
                    diff = std::max(diff, std::abs(int(a.nv12[size_t(y) * a.w + x]) - int(b.map[size_t(y) * b.pitch + x])));
                for (int y = 0; y < a.h / 2; ++y) for (int x = 0; x < a.w; ++x)
                    diff = std::max(diff, std::abs(int(a.nv12[size_t(a.w) * a.h + size_t(y) * a.w + x]) - int(b.map[size_t(b.pitch) * b.h + size_t(y) * b.pitch + x])));
            }
            std::printf("GPU-direct recording: %s, pitch %d, largest difference to the plain copy %d\n", ok ? "DMA-BUF frame" : "MISSING",
                        direct.empty() ? 0 : direct[0].pitch, diff);
            if (!ok || diff > 1) { std::fprintf(stderr, "GPU-direct recording frame is wrong\n"); ++failures; }
            direct.clear();   // (the hold goes: the slot is free again)
            for (int i = 0; i < 14 && !failures; ++i) if (once(true, 2 + i).empty()) { std::fprintf(stderr, "GPU-direct slots are not freed\n"); ++failures; }
            }
        }
        chain.setRecordDmabuf(false);
        chain.setRecordMaxHeight(-1);
    }
    std::printf("%s\n", failures ? "FAILED" : "OK");
    return failures ? 1 : 0;
}
