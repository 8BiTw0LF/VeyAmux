// VeyAmux for Linux: webcam overlay (see Webcam.h).
#include "Webcam.h"
#include "CaptureSource.h"

#include <QPainter>
#include <algorithm>
#include <chrono>
#include <cmath>

namespace veyamux {

static int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void Webcam::start(const std::string& path) {
    if (running() && path == path_) return;
    stop();
    if (path.empty()) return;
    path_ = path;
    quit_ = false;
    th_ = std::thread([this, path] {
        while (!quit_) {
            // a modest mode: up to 1280 wide, at least 24 fps (a corner picture needs no more)
            auto modes = listCaptureModes(path);
            CaptureMode pick;
            for (const auto& m : modes)
                if (m.w <= 1280 && m.fps >= 24 && m.w > pick.w) pick = m;
            if (!pick.w && !modes.empty()) pick = modes.back();
            CaptureSource cs;
            std::string err;
            if (!pick.w || !cs.open(path, pick, err)) {
                { std::lock_guard l(m_); err_ = pick.w ? err : "no picture modes"; }
                for (int i = 0; i < 20 && !quit_; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            { std::lock_guard l(m_); err_.clear(); }
            std::vector<uint8_t> rgba;
            while (!quit_) {
                const auto r = cs.read(rgba, 300, err);
                if (r == CaptureSource::Result::Error) { std::lock_guard l(m_); err_ = err; break; }
                if (r != CaptureSource::Result::Frame) continue;
                const int w = cs.width(), h = cs.height();
                if (w <= 0 || h <= 0 || rgba.size() < size_t(w) * size_t(h) * 4) continue;
                QImage img(rgba.data(), w, h, w * 4, QImage::Format_RGBA8888);
                QImage copy = img.convertToFormat(QImage::Format_RGB888);
                std::lock_guard l(m_);
                cam_ = std::move(copy);
                ++gen_;
                lastMs_ = nowMs();
            }
            cs.close();
        }
    });
}

void Webcam::stop() {
    quit_ = true;
    if (th_.joinable()) th_.join();
    std::lock_guard l(m_);
    cam_ = QImage();
    path_.clear();
}

void Webcam::feed(QImage img) {
    std::lock_guard l(m_);
    cam_ = img.convertToFormat(QImage::Format_RGB888);
    ++gen_;
    lastMs_ = nowMs();
}

QImage Webcam::latest(uint64_t& gen) {
    std::lock_guard l(m_);
    gen = gen_;
    if (nowMs() - lastMs_.load() > 2000) return QImage();   // the camera stopped: nothing (no frozen face)
    return cam_;
}

void Webcam::place(int w, int h, int camW, int camH, int corner, int sizePct, int& x, int& y, int& pw, int& ph) {
    pw = std::max(2, (w * std::clamp(sizePct, 5, 50) / 100) & ~1);
    ph = std::max(2, int(std::lround(double(pw) * camH / std::max(1, camW))) & ~1);
    if (ph > h / 2) { ph = (h / 2) & ~1; pw = std::max(2, int(std::lround(double(ph) * camW / std::max(1, camH))) & ~1); }
    const int mg = std::max(2, (std::min(w, h) / 40) & ~1);
    x = (corner == 1 || corner == 3) ? mg : w - pw - mg;
    y = (corner == 2 || corner == 3) ? mg : h - ph - mg;
    x &= ~1; y &= ~1;
}

void Webcam::drawNv12(uint8_t* nv12, int w, int h, int pitch) {
    if (pitch <= 0) pitch = w;
    if (!nv12 || w < 16 || h < 16) return;
    uint64_t gen = 0;
    QImage cam = latest(gen);
    if (cam.isNull()) return;
    int x, y, pw, ph;
    place(w, h, cam.width(), cam.height(), corner_, size_, x, y, pw, ph);
    std::lock_guard l(nvM_);
    if (gen != nvGen_ || w != nvW_ || h != nvH_ || pw != nvPw_ || ph != nvPh_) {
        const QImage s = cam.scaled(pw, ph, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGB888);
        nvY_.resize(size_t(pw) * ph);
        nvUV_.resize(size_t(pw) * (ph / 2));
        // BT.709, limited range (as the recorder encodes)
        for (int j = 0; j < ph; ++j) {
            const uint8_t* p = s.constScanLine(j);
            for (int i = 0; i < pw; ++i) {
                const float r = p[3 * i], g = p[3 * i + 1], b = p[3 * i + 2];
                nvY_[size_t(j) * pw + i] = uint8_t(std::clamp(16.0f + 0.1826f * r + 0.6142f * g + 0.0620f * b, 0.0f, 255.0f));
            }
        }
        for (int j = 0; j < ph / 2; ++j) {
            const uint8_t* a = s.constScanLine(2 * j);
            const uint8_t* c = s.constScanLine(2 * j + 1);
            for (int i = 0; i < pw / 2; ++i) {
                float r = 0, g = 0, b = 0;
                for (const uint8_t* q : {a + 6 * i, a + 6 * i + 3, c + 6 * i, c + 6 * i + 3}) { r += q[0]; g += q[1]; b += q[2]; }
                r *= 0.25f; g *= 0.25f; b *= 0.25f;
                nvUV_[size_t(j) * pw + 2 * i] = uint8_t(std::clamp(128.0f - 0.1006f * r - 0.3386f * g + 0.4392f * b, 0.0f, 255.0f));
                nvUV_[size_t(j) * pw + 2 * i + 1] = uint8_t(std::clamp(128.0f + 0.4392f * r - 0.3989f * g - 0.0403f * b, 0.0f, 255.0f));
            }
        }
        nvGen_ = gen; nvW_ = w; nvH_ = h; nvPw_ = pw; nvPh_ = ph;
    }
    uint8_t* Y = nv12;
    uint8_t* UV = nv12 + size_t(pitch) * h;
    for (int j = 0; j < ph; ++j) std::copy_n(&nvY_[size_t(j) * pw], pw, Y + size_t(y + j) * pitch + x);
    for (int j = 0; j < ph / 2; ++j) std::copy_n(&nvUV_[size_t(j) * pw], pw, UV + size_t(y / 2 + j) * pitch + x);
}

void Webcam::draw(QImage& img) {
    if (img.isNull()) return;
    uint64_t gen = 0;
    QImage cam = latest(gen);
    if (cam.isNull()) return;
    int x, y, pw, ph;
    place(img.width(), img.height(), cam.width(), cam.height(), corner_, size_, x, y, pw, ph);
    QPainter p(&img);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(QRect(x, y, pw, ph), cam);
}

} // namespace veyamux
