#include "MusicTrack.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswresample/swresample.h>
}

#include <algorithm>
#include <cmath>
#include <cstring>

namespace veyamux {

namespace { constexpr int64_t kNone = INT64_MIN; constexpr int kRate = 48000; constexpr int kPreroll = kRate / 5; }   // (Opus settles within 80 ms)

int MusicTrack::readMem(void* o, uint8_t* buf, int size) {
    auto* t = static_cast<MusicTrack*>(o);
    const int64_t left = int64_t(t->f_.size) - t->at_;
    if (left <= 0) return AVERROR_EOF;
    const int n = int(std::min<int64_t>(size, left));
    std::memcpy(buf, t->f_.data + t->at_, size_t(n));
    t->at_ += n;
    return n;
}
int64_t MusicTrack::seekMem(void* o, int64_t off, int whence) {
    auto* t = static_cast<MusicTrack*>(o);
    if (whence == AVSEEK_SIZE) return int64_t(t->f_.size);
    whence &= ~AVSEEK_FORCE;
    const int64_t base = whence == SEEK_CUR ? t->at_ : whence == SEEK_END ? int64_t(t->f_.size) : 0;
    return t->at_ = std::clamp<int64_t>(base + off, 0, int64_t(t->f_.size));
}

std::unique_ptr<MusicTrack> MusicTrack::open(MusicFile f, int64_t sample) {
    if (!f.data || !f.size) return nullptr;
    std::unique_ptr<MusicTrack> t(new MusicTrack);
    t->f_ = f;
    constexpr int ioSize = 32768;
    auto* ioBuf = static_cast<uint8_t*>(av_malloc(ioSize));
    if (!ioBuf) return nullptr;
    t->io_ = avio_alloc_context(ioBuf, ioSize, 0, t.get(), readMem, nullptr, seekMem);
    if (!t->io_) { av_free(ioBuf); return nullptr; }
    t->fmt_ = avformat_alloc_context();
    t->pkt_ = av_packet_alloc();
    t->frame_ = av_frame_alloc();
    if (!t->fmt_ || !t->pkt_ || !t->frame_) return nullptr;
    t->fmt_->pb = t->io_;
    if (avformat_open_input(&t->fmt_, nullptr, nullptr, nullptr) != 0 || avformat_find_stream_info(t->fmt_, nullptr) < 0) return nullptr;
    t->stream_ = av_find_best_stream(t->fmt_, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    if (t->stream_ < 0) return nullptr;
    const AVCodecParameters* par = t->fmt_->streams[t->stream_]->codecpar;
    const AVCodec* c = avcodec_find_decoder(par->codec_id);
    t->dec_ = c ? avcodec_alloc_context3(c) : nullptr;
    if (!t->dec_ || avcodec_parameters_to_context(t->dec_, par) < 0) return nullptr;
    t->dec_->pkt_timebase = t->fmt_->streams[t->stream_]->time_base;
    if (avcodec_open2(t->dec_, c, nullptr) != 0 || t->dec_->sample_rate != kRate) return nullptr;   // (Opus always decodes to 48 kHz)
    AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
    if (swr_alloc_set_opts2(&t->swr_, &stereo, AV_SAMPLE_FMT_FLT, kRate, &t->dec_->ch_layout, t->dec_->sample_fmt, kRate, 0, nullptr) != 0 ||
        swr_init(t->swr_) != 0) return nullptr;
    if (sample > 0 && !t->seek(sample)) return nullptr;
    return t;
}

MusicTrack::~MusicTrack() {
    av_frame_free(&frame_);
    av_packet_free(&pkt_);
    swr_free(&swr_);
    avcodec_free_context(&dec_);
    avformat_close_input(&fmt_);
    if (io_) { av_freep(&io_->buffer); avio_context_free(&io_); }
}

bool MusicTrack::seek(int64_t sample) {
    const AVRational tb = fmt_->streams[stream_]->time_base;
    const int64_t from = std::max<int64_t>(0, sample - kPreroll);
    if (av_seek_frame(fmt_, stream_, av_rescale_q(from, {1, kRate}, tb), AVSEEK_FLAG_BACKWARD) < 0) return false;
    avcodec_flush_buffers(dec_);
    buf_.clear(); used_ = 0;
    drop_ = sample; next_ = kNone;
    pos_ = sample;
    return true;
}

// drop_ >= 0: everything before that sample is left out (after a seek; the frames' times say where a piece lies)
bool MusicTrack::decode() {
    buf_.clear(); used_ = 0;
    for (;;) {
        const int r = avcodec_receive_frame(dec_, frame_);
        if (r == 0) {
            const int max = swr_get_out_samples(swr_, frame_->nb_samples);
            buf_.resize(size_t(std::max(max, 0)) * 2);
            uint8_t* o = reinterpret_cast<uint8_t*>(buf_.data());
            const int n = swr_convert(swr_, &o, max, const_cast<const uint8_t**>(frame_->extended_data), frame_->nb_samples);
            int64_t at = next_;
            if (drop_ >= 0 && at == kNone) at = frame_->pts == AV_NOPTS_VALUE ? 0 : av_rescale_q(frame_->pts, fmt_->streams[stream_]->time_base, {1, kRate});
            av_frame_unref(frame_);
            buf_.resize(size_t(std::max(n, 0)) * 2);
            if (n <= 0) continue;
            if (drop_ >= 0) {
                next_ = at + n;
                if (next_ <= drop_) { buf_.clear(); continue; }
                used_ = size_t(std::max<int64_t>(0, drop_ - at)) * 2;
                drop_ = -1;
            }
            return true;
        }
        if (r != AVERROR(EAGAIN)) return false;   // the end
        if (av_read_frame(fmt_, pkt_) < 0) { avcodec_send_packet(dec_, nullptr); continue; }
        if (pkt_->stream_index == stream_) avcodec_send_packet(dec_, pkt_);
        av_packet_unref(pkt_);
    }
}

bool MusicTrack::read(float* out, int frames) {
    size_t want = size_t(frames) * 2;
    bool again = false;
    while (want > 0) {
        if (used_ >= buf_.size() && !decode()) {
            if (again || !seek(0)) return false;   // (nothing between two ends: not a tune)
            again = true;
            continue;
        }
        const size_t n = std::min(want, buf_.size() - used_);
        std::memcpy(out, buf_.data() + used_, n * sizeof(float));
        out += n; want -= n; used_ += n; pos_ += int64_t(n / 2);
        if (n > 0) again = false;
    }
    return true;
}

bool StyledMusic::render(float* out, int frames, int style) {
    if (files_.empty()) return false;
    if (style < 0 || style >= int(files_.size())) style = 0;
    if (!now_) {
        now_ = MusicTrack::open(files_[size_t(style)], 0);
        style_ = style;
        if (!now_ && style != 0) { bad_ = style; now_ = MusicTrack::open(files_[0], 0); style_ = 0; }
        if (!now_) return false;
    }
    if (!next_ && style != style_ && style != bad_) {   // (a change during a crossfade waits for its end)
        next_ = MusicTrack::open(files_[size_t(style)], now_->position());
        if (next_) { nextStyle_ = style; faded_ = 0; } else bad_ = style;
    }
    if (!now_->read(out, frames)) return false;
    if (next_) {
        mix_.resize(size_t(frames) * 2);
        if (!next_->read(mix_.data(), frames)) { next_.reset(); bad_ = nextStyle_; return true; }
        for (int i = 0; i < frames; ++i) {   // equal power: no dip in the middle
            const float x = std::min(1.f, float(faded_ + i) / float(kFade)) * 1.5707963f, a = std::cos(x), b = std::sin(x);
            for (int c = 0; c < 2; ++c) out[i * 2 + c] = out[i * 2 + c] * a + mix_[size_t(i) * 2 + size_t(c)] * b;
        }
        faded_ += frames;
        if (faded_ >= kFade) { now_ = std::move(next_); style_ = nextStyle_; }
    }
    return true;
}

}  // namespace veyamux
