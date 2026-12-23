// VeyAmux's start music: one tune in several styles (Opus, in the resources), looped while nothing else plays.
// Played through PulseAudio on its own thread; fades in over the tune's first 3 s and stays at a low volume.
// Paused (with a short fade back in) while VeyAmux plays anything else. The style can change at any time: see MusicTrack.h.
#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "MusicTrack.h"

namespace veyamux {

class StartMusic {
public:
    explicit StartMusic(std::vector<MusicFile> styles);
    ~StartMusic();
    void setPlaying(bool on);      // play / pause (the thread starts the first time)
    void setStyle(int style) { styleWanted_ = style; }   // the tune goes on from where it is
    void setSink(const std::string& sink);   // VeyAmux's sound output ("" = the default)

private:
    void run();
    std::vector<MusicFile> files_;
    std::atomic<int> styleWanted_{0};
    std::thread thread_;
    std::atomic<bool> playing_{false}, quit_{false};
    std::mutex sinkM_;
    std::string sink_;
    std::atomic<int> sinkGen_{0};
};

}  // namespace veyamux
