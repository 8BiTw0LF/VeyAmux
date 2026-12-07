// Live-path check: veyamux-live-test <shaderDir>
// Feeds NV12 frames through EnhanceChain::recordLive while the window size changes, as a capture card does when the
// window is resized, plus a padded stride and a short (incomplete) frame. Fails when a frame is not drawn, when a
// window resize throws away the temporal history, or when a short frame is accepted.
#include "EnhanceChain.h"
#include <chrono>
#include <cstdio>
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
    std::printf("%s\n", failures ? "FAILED" : "OK");
    return failures ? 1 : 0;
}
