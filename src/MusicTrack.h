// The start music's sound: one tune in several styles, all with the same tempo and length. The styles are Opus files in
// memory, decoded with FFmpeg. A new style takes over at the very sample the old one has reached, with a short crossfade.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

struct AVFormatContext;
struct AVCodecContext;
struct AVIOContext;
struct AVPacket;
struct AVFrame;
struct SwrContext;

namespace veyamux {

struct MusicFile { const uint8_t* data = nullptr; size_t size = 0; };   // (the memory outlives the music)

// one file as 48 kHz stereo floats; at its end it goes on from its beginning
class MusicTrack {
public:
    static std::unique_ptr<MusicTrack> open(MusicFile f, int64_t sample);   // at that sample; null = unreadable
    ~MusicTrack();
    bool read(float* out, int frames);    // false = nothing more can be read
    int64_t position() const { return pos_; }   // of the next sample

private:
    MusicTrack() = default;
    bool seek(int64_t sample);
    bool decode();                        // the next piece into buf_
    static int readMem(void* o, uint8_t* buf, int size);
    static int64_t seekMem(void* o, int64_t off, int whence);
    MusicFile f_;
    int64_t at_ = 0, pos_ = 0, drop_ = -1, next_ = 0;
    AVIOContext* io_ = nullptr;
    AVFormatContext* fmt_ = nullptr;
    AVCodecContext* dec_ = nullptr;
    SwrContext* swr_ = nullptr;
    AVPacket* pkt_ = nullptr;
    AVFrame* frame_ = nullptr;
    int stream_ = -1;
    std::vector<float> buf_;
    size_t used_ = 0;                     // floats of buf_ already given out
};

class StyledMusic {
public:
    explicit StyledMusic(std::vector<MusicFile> styles) : files_(std::move(styles)) {}
    // the next samples (48 kHz stereo floats) in this style; false = the music cannot be read
    bool render(float* out, int frames, int style);
    int style() const { return style_; }
    int64_t position() const { return now_ ? now_->position() : 0; }
    static constexpr int kFade = 48000 * 12 / 10;   // samples of a crossfade

private:
    std::vector<MusicFile> files_;
    std::unique_ptr<MusicTrack> now_, next_;
    std::vector<float> mix_;
    int style_ = -1, nextStyle_ = -1, faded_ = 0, bad_ = -1;
};

}  // namespace veyamux
