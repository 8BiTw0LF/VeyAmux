// VeyAmux for Linux: a webcam picture in a corner of recordings, the instant replay and the OBS / live stream (not on
// the screen itself). The camera runs only while one of those takes pictures, so its light is off otherwise.
#pragma once
#include <QImage>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace veyamux {

class Webcam {
public:
    ~Webcam() { stop(); }
    void start(const std::string& path);   // (again with the same path: nothing)
    void stop();
    bool running() const { return th_.joinable(); }
    std::string error() const { std::lock_guard l(m_); return err_; }
    // corner 0 bottom right, 1 bottom left, 2 top right, 3 top left; size: the camera's width in % of the picture's
    void setLayout(int corner, int sizePct) { corner_ = corner; size_ = sizePct; }
    // draws the newest camera picture (worker threads): limited-range BT.709 NV12 (recordings) and RGB (the stream)
    void drawNv12(uint8_t* nv12, int w, int h, int pitch = 0);   // pitch: bytes per row (0: w)
    void draw(QImage& img);
    // where it goes in a w x h picture (even numbers)
    // a picture as if the camera had delivered it (tests)
    void feed(QImage img);
    static void place(int w, int h, int camW, int camH, int corner, int sizePct, int& x, int& y, int& pw, int& ph);

private:
    QImage latest(uint64_t& gen);
    std::thread th_;
    std::atomic<bool> quit_{false};
    std::string path_;
    mutable std::mutex m_;
    QImage cam_;
    uint64_t gen_ = 0;
    std::string err_;
    std::atomic<int64_t> lastMs_{0};
    std::atomic<int> corner_{0}, size_{22};
    // the camera picture converted for the recording's size
    std::mutex nvM_;
    uint64_t nvGen_ = ~0ull;
    int nvW_ = 0, nvH_ = 0, nvPw_ = 0, nvPh_ = 0;
    std::vector<uint8_t> nvY_, nvUV_;
};

} // namespace veyamux
