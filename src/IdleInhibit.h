// VeyAmux for Linux: keeps the screen on (no blanking, no lock, no sleep) while something plays, as video players do.
// A capture card played with a controller sends the desktop no input, so it would otherwise blank mid-game.
// Asks the desktop portal (org.freedesktop.portal.Inhibit, KDE, GNOME and others), else org.freedesktop.ScreenSaver,
// and holds a systemd-logind "idle" lock as well (what `systemd-inhibit --what=idle` does).
#pragma once
#include <QDBusUnixFileDescriptor>
#include <QString>

namespace veyamux {

class IdleInhibit {
public:
    ~IdleInhibit() { set(false); }
    void set(bool on);
    bool active() const { return on_; }
    QString how() const { return how_; }   // what holds it (for the report)

private:
    bool on_ = false;
    QString portalHandle_;
    uint saverCookie_ = 0;
    QDBusUnixFileDescriptor logindFd_;
    QString how_;
};

} // namespace veyamux
