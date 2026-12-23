// Zero-copy live path. The capture thread hands over raw frames; the Qt scene-graph render thread records the whole
// enhancement chain into Qt's own frame command buffer (beforeRendering) on the SAME Vulkan device Qt renders with,
// and the resulting VkImage is shown directly as a texture. No CPU colour conversion, no readback, no extra copies
// (the same design as the Windows D3D12 capture path).
#pragma once
#include "CaptureSource.h"
#include "EnhanceChain.h"
#include <QImage>
#include <QObject>
#include <functional>
#include <thread>
#include <QSize>
#include <QString>
#include <atomic>
#include <vector>
#include <deque>
#include <chrono>
#include <memory>
#include <mutex>
#include <condition_variable>

class QQuickWindow;

// One drawn picture's timing (ms), for the diagnostic report: see onBeforeRendering
struct PaceSample { double due = 0, handed = 0, draw = 0, total = 0, gap = 0; };

class LiveVulkan : public QObject {
    Q_OBJECT
public:
    LiveVulkan(QQuickWindow* window, veyamux::VkContext* ctx, const QString& shaderDir, QObject* parent = nullptr);
    // the timing of the last drawn pictures (up to ~900), oldest first
    std::vector<PaceSample> paceSamples() { std::lock_guard l(paceM_); return {pace_.begin(), pace_.end()}; }
    veyamux::VkContext* context() const { return ctx_; }
    // the benchmark: GPU time per frame, unsmoothed, since resetGpuSums()
    veyamux::GpuTimer::Sums gpuSums() const;
    void resetGpuSums();
    veyamux::FsrFrameGen::Parts fgParts() const;
    // VeyAmux Debug: hardware counters around the live work (EnhanceChain / GpuCounters)
    bool countersAvailable() const;
    void setFsr4Dir(const QString& dir);
    // ScreenTiming: the capture time (steady_clock ns) of a new picture drawn in the frame being rendered, 0 if none
    int64_t takeDrawnCaptured() { return drawnCaptured_.exchange(0); }
    bool fsr4Supported(QString* why) const;
    bool fsr4Fp8Supported(QString* why) const;
    QString fsr4Path() const;      // "FP8" / "INT8" while FSR 4 runs
    QString fsr4Fp8Why() const;    // why it is not FP8
    bool setCountersEnabled(bool on);
    std::vector<veyamux::GpuCounters::Value> counterValues() const;
    ~LiveVulkan() override;

    bool init(std::string& error);                         // load pipelines (call before the window renders)
    void submit(veyamux::RawFrame& frame);
    void dropPending();   // any thread: a picture waiting to be drawn gives its capture buffer back                   // capture thread; swaps: `frame` gets a used buffer back
    void setSettings(const veyamux::EnhanceSettings& s);
    // Lossless Scaling: the window is only drawn together with a new picture (lsfg-vk takes every frame it is shown for a
    // new one, and a copy spoils the frames in between). What changes in the menus waits for the next picture; when none
    // has come for a while (a pause, a still menu) the window is drawn as usual.
    void setPictureOnly(bool on) { pictureOnly_ = on; }
    // The window is shown with VSync (FIFO: every picture handed over gets a refresh of its own, none is replaced).
    void setVsync(bool on) { vsync_ = on; }
    bool vsync() const { return vsync_.load(); }
    // how the in-between frames are shown: 0 no frame generation, 1 one per refresh, 2 by VeyAmux's clock
    int fgPacing() const { return fgPacing_.load(); }
    bool eventFilter(QObject* o, QEvent* e) override;   // on the window
    void setLayered(bool on) { layered_ = on; }   // the picture goes through a layer (HDR output): see drawWanted
    void setActive(bool on);
    bool active() const { return active_.load(); }

    uint64_t imageHandle() const { return image_.load(); }  // VkImage as integer (published by the render thread)
    QSize imageSize() const { return QSize(imgW_.load(), imgH_.load()); }
    // The exact pixel size the picture covers in the window (VideoItem, GUI thread); the chain resamples to it.
    void setDisplayFit(QSize px);
    std::atomic<int> fitW_{0}, fitH_{0};
    uint64_t generation() const { return gen_.load(); }
    double lastMs() const { return lastMs_.load(); }
    // VeyAmux's share of the latency: capture driver timestamp -> GPU work done (smoothed), 0 = unknown
    double pipelineMs() const { return pipeMs_.load(); }
    float gpuMs() const { std::lock_guard l(m_); return gpuMs_; }
    std::array<float, veyamux::GpuTimer::kStages> gpuStageMs() const { std::lock_guard l(m_); return gpuStages_; }
    uint64_t framesShown() const { return shown_.load(); }   // frames handed to the display
    // steady-clock times (ms) of the last pictures put on screen (real and generated), for the frame-time overlay
    std::vector<double> shownTimes() const;
    // OBS stream: maxHeight -1 = off, 0 = original size. The sink gets every displayed picture
    // from a worker thread, with the delay that keeps the on-screen pacing.
    void setStream(int maxHeight, std::function<void(QImage, int)> sink);
    // Recording: maxHeight -1 = off, 0 = original. The sink gets every displayed picture as NV12 (worker thread).
    void setRecord(int maxHeight, std::function<void(veyamux::EnhanceChain::RecFrame&&)> sink);
    void setRecordFg(bool on) { chain_->setRecordFg(on); }
    void setRecordDmabuf(bool on) { chain_->setRecordDmabuf(on); }   // GPU-direct recording (VA-API reads the GPU's copy)
    bool recordDmabufPossible() const { return chain_->recordDmabufPossible(); }   // frame generation's in-between frames in the recording
    // Comparison clips (EnhanceChain::setCompare): 0 off, 1 split, 2 side by side, 3 vertical, 4 reveal; labels RGBA8888.
    void setCompare(int mode, const QImage& labelOriginal = QImage(), const QImage& labelVeyamux = QImage());
    // The next displayed picture at full size, delivered once to the callback (worker thread).
    void requestScreenshot(std::function<void(QImage)> cb);
    QString lastError() const;
    QString lastUpError() const;

signals:
    void drawWanted();   // HDR output: the picture's item has to be marked (its layer is cached), which draws the window
    void outputChanged();                                  // a new image/size/active state: items must re-sync

public slots:
    void onBeforeRendering();                              // direct connection, scene-graph render thread

private:
    QQuickWindow* win_;
    veyamux::VkContext* ctx_;
    std::unique_ptr<veyamux::EnhanceChain> chain_;
    mutable std::mutex m_;
    veyamux::RawFrame mailbox_, current_;
    bool hasNew_ = false, haveCurrent_ = false, redraw_ = false;
    veyamux::EnhanceSettings settings_;
    std::string error_;
    std::string upError_;
    std::atomic<bool> active_{false}, layered_{false}, pictureOnly_{false};
    bool heldUpdate_ = false;   // (this object's thread) the window asked to be drawn and waits for a picture
    std::atomic<int64_t> drawnCaptured_{0};   // capture time (steady_clock ns) of the new picture drawn in this frame
    std::atomic<uint64_t> image_{0}, gen_{0};
    std::atomic<int> imgW_{0}, imgH_{0};
    std::atomic<double> lastMs_{0};
    std::atomic<double> pipeMs_{0};
    float gpuMs_ = -1;
    std::array<float, veyamux::GpuTimer::kStages> gpuStages_{};
    uint64_t seenGen_ = 0;
    // frame generation pacing
    std::chrono::steady_clock::time_point lastArrival_{};
    void requestFrame();   // draw a new picture as soon as possible
    void poke();           // (this object's thread) draw the window again
    std::chrono::steady_clock::time_point prevDrawStart_{};
    std::mutex paceM_;
    std::deque<PaceSample> pace_;
    double frameMs_ = 1000.0 / 60.0;     // smoothed capture interval
    std::atomic<uint64_t> seq_{0};        // bumps for every real frame rendered
    std::atomic<uint64_t> lastHandle_{0};
    std::atomic<uint64_t> shown_{0};
    void noteShown(std::chrono::steady_clock::time_point at = std::chrono::steady_clock::now());
    mutable std::mutex timesM_;
    std::deque<double> shownTimes_;
    std::mutex sinkM_;
    std::function<void(QImage, int)> sink_;
    std::function<void(veyamux::EnhanceChain::RecFrame&&)> recSink_;
    std::function<void(QImage)> shotCb_;
    int fgStepUs_ = 8000;   // between the frames shown
    std::chrono::steady_clock::time_point realDue_{};   // frame generation: when the next in-between / real frame is shown
    // Showing the frames after the first (3x / 4x: the other in-between frames, then the real one). Render thread sets the
    // time, the pacer thread asks for the drawing then: not a GUI timer (whole milliseconds, behind other events) and not
    // QQuickWindow::update() (on Wayland it waits for the compositor's clock).
    std::atomic<bool> vsync_{false}, followNow_{false};
    std::atomic<int> fgPacing_{0};
    std::thread fgThread_;
    std::mutex fgM_;
    std::condition_variable fgCv_;
    bool fgQuit_ = false, fgArmed_ = false;
    std::chrono::steady_clock::time_point fgAt_{}, fgShownAt_{};
    void fgLoop();
    void scheduleFollowUp();
    std::thread streamThread_;
    std::atomic<bool> streamQuit_{false};
    void streamLoop();
    void publish(uint64_t handle, int w, int h, bool recreated, bool newPicture);
};
