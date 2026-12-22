// VeyAmux for Linux: sound devices through libpulse (see PulseDevices.h).
#include "PulseDevices.h"

#include <pulse/pulseaudio.h>

#include <chrono>
#include <cstdlib>
#include <thread>

namespace veyamux::pulse {

namespace {

struct Query {
    bool sinks = true;
    bool done = false;
    bool failed = false;
    std::vector<Device> out;
};

void onSink(pa_context*, const pa_sink_info* i, int eol, void* u) {
    auto* q = static_cast<Query*>(u);
    if (eol) { q->done = true; return; }
    if (i && i->name) q->out.push_back({i->name, i->description ? i->description : i->name, false});
}

void onSource(pa_context*, const pa_source_info* i, int eol, void* u) {
    auto* q = static_cast<Query*>(u);
    if (eol) { q->done = true; return; }
    if (i && i->name)
        q->out.push_back({i->name, i->description ? i->description : i->name, i->monitor_of_sink != PA_INVALID_INDEX});
}

std::vector<Device> list(bool sinks, int timeoutMs) {
    Query q;
    q.sinks = sinks;
    pa_mainloop* ml = pa_mainloop_new();
    if (!ml) return {};
    pa_proplist* props = pa_proplist_new();
    pa_proplist_sets(props, PA_PROP_APPLICATION_NAME, "VeyAmux");
    pa_context* ctx = pa_context_new_with_proplist(pa_mainloop_get_api(ml), "VeyAmux", props);
    pa_proplist_free(props);
    if (!ctx || pa_context_connect(ctx, nullptr, PA_CONTEXT_NOAUTOSPAWN, nullptr) < 0) {
        if (ctx) pa_context_unref(ctx);
        pa_mainloop_free(ml);
        return {};
    }
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    pa_operation* op = nullptr;
    while (!q.done && !q.failed && std::chrono::steady_clock::now() < end) {
        // one loop round, waiting at most 50 ms for an event (so the timeout holds)
        if (pa_mainloop_prepare(ml, 50000) < 0 || pa_mainloop_poll(ml) < 0 || pa_mainloop_dispatch(ml) < 0) break;
        const pa_context_state_t st = pa_context_get_state(ctx);
        if (st == PA_CONTEXT_FAILED || st == PA_CONTEXT_TERMINATED) { q.failed = true; break; }
        if (st == PA_CONTEXT_READY && !op)
            op = sinks ? pa_context_get_sink_info_list(ctx, onSink, &q) : pa_context_get_source_info_list(ctx, onSource, &q);
    }
    if (op) { if (!q.done) pa_operation_cancel(op); pa_operation_unref(op); }
    pa_context_disconnect(ctx);
    pa_context_unref(ctx);
    pa_mainloop_free(ml);
    if (!q.done) return {};
    return q.out;
}

struct DsQuery {
    int step = 0;              // 0 cards, 1 profile being set, 2 sinks, 3 done
    bool failed = false;
    uint32_t card = PA_INVALID_INDEX;
    std::string profile;       // fallback only if the active sink cannot carry haptics
    std::string sink;
    int tries = 0;
    bool retry = false;        // the sink of a card whose profile just changed can take a moment to appear
};

bool isDualSense(const pa_proplist* p) {
    const char* bus = pa_proplist_gets(p, PA_PROP_DEVICE_BUS);
    if (bus && std::string(bus) != "usb") return false;
    // Both the DualShock 4 and older DualSense firmware can say just
    // "Wireless Controller". Use the USB IDs when the server exposes them.
    const char* vendor = pa_proplist_gets(p, PA_PROP_DEVICE_VENDOR_ID);
    const char* product = pa_proplist_gets(p, PA_PROP_DEVICE_PRODUCT_ID);
    if (vendor && product) {
        const auto id = std::strtoul(product, nullptr, 16);
        return std::strtoul(vendor, nullptr, 16) == 0x054c && (id == 0x0ce6 || id == 0x0df2);
    }
    for (const char* k : {PA_PROP_DEVICE_PRODUCT_NAME, PA_PROP_DEVICE_DESCRIPTION}) {
        const char* v = pa_proplist_gets(p, k);
        if (v && (std::string(v).find("DualSense") != std::string::npos || std::string(v).find("Wireless Controller") != std::string::npos))
            return true;
    }
    return false;
}

void onCard(pa_context*, const pa_card_info* i, int eol, void* u) {
    auto* q = static_cast<DsQuery*>(u);
    if (eol) { q->step = q->card == PA_INVALID_INDEX ? 3 : 2; return; }
    if (!i || q->card != PA_INVALID_INDEX || !isDualSense(i->proplist)) return;
    // PipeWire UCM can expose FL/FR/RL/RR as Direct or SpeakerHaptic, without
    // any PulseAudio surround profile. Inspect the existing sink first.
    q->card = i->index;
    int best = 0;
    for (uint32_t k = 0; i->profiles2 && k < i->n_profiles; ++k) {
        const pa_card_profile_info2* pr = i->profiles2[k];
        if (!pr || !pr->available || !pr->name) continue;
        const std::string name = pr->name;
        int rank = 0;
        if (name == "Direct") rank = 4;
        else if (name.starts_with("output:analog-surround-40")) rank = name.find("+input") != std::string::npos ? 3 : 2;
        else if (name.find("SpeakerHaptic") != std::string::npos) rank = 1;
        if (rank > best) { best = rank; q->profile = name; }
    }
    if (i->active_profile2 && i->active_profile2->name && q->profile == i->active_profile2->name)
        q->profile.clear();
}

void onProfileSet(pa_context*, int ok, void* u) {
    auto* q = static_cast<DsQuery*>(u);
    q->profile.clear();
    if (!ok) q->failed = true; else q->step = 2;
}

void onDsSink(pa_context*, const pa_sink_info* i, int eol, void* u) {
    auto* q = static_cast<DsQuery*>(u);
    if (eol) {
        if (!q->sink.empty() || eol < 0) q->step = 3;
        else if (!q->profile.empty()) q->step = 1;
        else if (++q->tries < 10) q->retry = true;
        else q->step = 3;
        return;
    }
    if (!i || !i->name || i->card != q->card || !q->sink.empty()) return;
    const auto& map = i->channel_map;
    if (map.channels == 4 && map.map[0] == PA_CHANNEL_POSITION_FRONT_LEFT &&
        map.map[1] == PA_CHANNEL_POSITION_FRONT_RIGHT && map.map[2] == PA_CHANNEL_POSITION_REAR_LEFT &&
        map.map[3] == PA_CHANNEL_POSITION_REAR_RIGHT)
        q->sink = i->name;
}

} // namespace

std::string dualSenseHapticSink(int timeoutMs) {
    DsQuery q;
    pa_mainloop* ml = pa_mainloop_new();
    if (!ml) return {};
    pa_context* ctx = pa_context_new(pa_mainloop_get_api(ml), "VeyAmux");
    if (!ctx || pa_context_connect(ctx, nullptr, PA_CONTEXT_NOAUTOSPAWN, nullptr) < 0) {
        if (ctx) pa_context_unref(ctx);
        pa_mainloop_free(ml);
        return {};
    }
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    int asked = -1;
    while (q.step < 3 && !q.failed && std::chrono::steady_clock::now() < end) {
        if (pa_mainloop_prepare(ml, 50000) < 0 || pa_mainloop_poll(ml) < 0 || pa_mainloop_dispatch(ml) < 0) break;
        const pa_context_state_t st = pa_context_get_state(ctx);
        if (st == PA_CONTEXT_FAILED || st == PA_CONTEXT_TERMINATED) break;
        if (q.retry) { q.retry = false; asked = -1; std::this_thread::sleep_for(std::chrono::milliseconds(150)); }
        if (st != PA_CONTEXT_READY || asked == q.step) continue;
        asked = q.step;
        pa_operation* op = q.step == 0 ? pa_context_get_card_info_list(ctx, onCard, &q)
                         : q.step == 1 ? pa_context_set_card_profile_by_index(ctx, q.card, q.profile.c_str(), onProfileSet, &q)
                                       : pa_context_get_sink_info_list(ctx, onDsSink, &q);
        if (op) pa_operation_unref(op);
    }
    pa_context_disconnect(ctx);
    pa_context_unref(ctx);
    pa_mainloop_free(ml);
    return q.sink;
}

std::vector<Device> sinks(int timeoutMs) { return list(true, timeoutMs); }
std::vector<Device> sources(int timeoutMs) { return list(false, timeoutMs); }

} // namespace veyamux::pulse
