// VeyAmux for Linux: netplay between two peers in one process (a made-up emulator whose state is a running sum of
// both controllers). Checks: they start together, stay identical, a different game is refused, and a side that drifts
// is put right by the host's state.
#include "RetroNetplay.h"

#include <arpa/inet.h>
#include <cstdio>
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>
#include <thread>

using namespace veyamux::retro;

struct Fake {
    uint64_t sum = 1; uint32_t frames = 0;
    void run(const NetInput& in) { sum = sum * 1000003u + in.buttons[0] * 7u + in.buttons[1] * 13u + uint16_t(in.axes[1][0]); ++frames; }
};

static Netplay::Hooks hooks(Fake& f, const char* who, uint32_t crc) {
    Netplay::Hooks h;
    h.core = "Fake 1.0"; h.romSize = 1234; h.romCrc = crc; h.fps = 60;
    h.serialize = [&f](std::vector<uint8_t>& o) { o.resize(sizeof f); std::memcpy(o.data(), &f, sizeof f); return true; };
    h.unserialize = [&f](const std::vector<uint8_t>& i) { if (i.size() != sizeof f) return false; std::memcpy(&f, i.data(), sizeof f); return true; };
    h.runSilent = [&f](const NetInput& in) { f.run(in); };
    h.abort = [] { return false; };
    h.say = [who](const std::string& m) { std::printf("  [%s] %s\n", who, m.c_str()); };
    return h;
}

int main() {
    int fails = 0;
    // a different game: refused
    {
        Netplay a, b; Fake fa, fb;
        auto ha = hooks(fa, "host", 1), hb = hooks(fb, "join", 2);
        std::string e;
        if (!a.host(0, e)) { std::printf("host: %s\n", e.c_str()); return 1; }
        b.join("127.0.0.1", a.localPort(), e);
        NetInput o; int16_t ax[4]{};
        for (int i = 0; i < 200 && b.active(); ++i) { a.step(ha, 0, ax, o); b.step(hb, 0, ax, o); std::this_thread::sleep_for(std::chrono::milliseconds(2)); }
        std::printf("different game: %s\n", !b.active() && !a.playing() ? "refused" : "NOT REFUSED");
        if (b.active() || a.playing()) ++fails;
    }
    // a stranger who skips the hello, or connects and says nothing: gets no state, and the real player still gets in
    {
        Netplay a, b; Fake fa, fb;
        auto ha = hooks(fa, "host", 7), hb = hooks(fb, "join", 7);
        std::string e;
        a.host(0, e);
        auto knock = [&] {
            sockaddr_in s{}; s.sin_family = AF_INET; s.sin_port = htons(uint16_t(a.localPort())); s.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            const int c = ::socket(AF_INET, SOCK_STREAM, 0);
            if (::connect(c, reinterpret_cast<sockaddr*>(&s), sizeof s) != 0) std::perror("connect");
            return c;
        };
        NetInput o; int16_t ax[4]{};
        const int c = knock();
        const uint8_t pong[13] = {4, 8, 0, 0, 0};   // "the answer to your ping", without a hello
        bool sent = ::send(c, pong, sizeof pong, MSG_NOSIGNAL) == ssize_t(sizeof pong);
        for (int i = 0; i < 20; ++i) { a.step(ha, 0, ax, o); std::this_thread::sleep_for(std::chrono::milliseconds(2)); }
        uint8_t buf[256];
        const ssize_t got = ::recv(c, buf, sizeof buf, MSG_DONTWAIT);
        const bool refused = sent && got <= 0 && !a.playing() && a.active();
        std::printf("a stranger without a hello: %s\n", refused ? "refused" : "LET IN");
        if (!refused) ++fails;
        ::close(c);
        const int quiet = knock();
        for (int i = 0; i < 5; ++i) { a.step(ha, 0, ax, o); std::this_thread::sleep_for(std::chrono::milliseconds(2)); }
        b.join("127.0.0.1", a.localPort(), e);
        const auto t0 = std::chrono::steady_clock::now();
        std::thread bt([&] { int16_t bx[4]{}; NetInput bo; while (b.active() && !b.playing() && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(9)) { b.step(hb, 0, bx, bo); std::this_thread::sleep_for(std::chrono::milliseconds(2)); } });
        bool in = false;
        ha.say = [&](const std::string& m) { in |= m.find("player 2 joined") != std::string::npos; };
        ha.abort = [] { return true; };   // (only the start is tested here: no waiting for controllers)
        while (!in && a.active() && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(9)) {
            a.step(ha, 0, ax, o);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        a.stop();
        bt.join();
        std::printf("a silent connection: the real player %s\n", in ? "still got in" : "WAS KEPT OUT");
        if (!in) ++fails;
        ::close(quiet);
    }
    // the same game: both run the same frames
    Netplay a, b; Fake fa, fb;
    fa.sum = 42;   // the host's game is somewhere already; the one joining gets its state
    auto ha = hooks(fa, "host", 7), hb = hooks(fb, "join", 7);
    std::string e;
    a.host(0, e);
    b.join("localhost", a.localPort(), e);
    const int N = 1500;
    std::thread th([&] {
        int16_t ax[4]{};
        for (int i = 0; i < N * 3 && fa.frames < N; ++i) {
            NetInput in;
            if (a.step(ha, uint32_t(i % 17), ax, in)) { fa.run(in); a.after(ha); }
            else if (!a.playing()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });
    int16_t ax[4]{};
    bool drifted = false;
    for (int i = 0; i < N * 3 && fb.frames < N; ++i) {
        NetInput in;
        ax[0] = int16_t(i * 31);
        if (b.step(hb, uint32_t((i * 5) % 23), ax, in)) {
            fb.run(in);
            if (fb.frames == 500 && !drifted) { fb.sum ^= 0xdead; drifted = true; }   // something went different here
            b.after(hb);
        } else if (!b.playing()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    th.join();
    // a few more frames so the last state from the host is in
    std::printf("same game: host %u frames, joined %u frames, delay %d, %s\n", fa.frames, fb.frames, a.delay(),
                fa.sum == fb.sum ? "identical (the drift was put right)" : "DIFFERENT");
    if (fa.sum != fb.sum || fa.frames < N) ++fails;
    std::puts(fails ? "netplay FAILED" : "netplay ok");
    return fails ? 1 : 0;
}
