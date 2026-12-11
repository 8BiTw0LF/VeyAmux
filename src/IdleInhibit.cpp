// VeyAmux for Linux: keep the screen on while something plays (see IdleInhibit.h).
#include "IdleInhibit.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusObjectPath>
#include <QStringList>
#include <QVariantMap>

namespace veyamux {

void IdleInhibit::set(bool on) {
    if (on == on_) return;
    on_ = on;
    QStringList how;
    if (on) {
        const QString why = QStringLiteral("VeyAmux is playing");
        // the desktop portal: 4 = suspend, 8 = idle (blanking / lock)
        QDBusInterface portal("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                              "org.freedesktop.portal.Inhibit", QDBusConnection::sessionBus());
        if (portal.isValid()) {
            QDBusReply<QDBusObjectPath> r = portal.call("Inhibit", QString(), uint(4 | 8), QVariantMap{{"reason", why}});
            if (r.isValid()) { portalHandle_ = r.value().path(); how << "portal"; }
        }
        if (portalHandle_.isEmpty()) {
            QDBusInterface saver("org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver", "org.freedesktop.ScreenSaver",
                                 QDBusConnection::sessionBus());
            if (saver.isValid()) {
                QDBusReply<uint> r = saver.call("Inhibit", QStringLiteral("VeyAmux"), why);
                if (r.isValid()) { saverCookie_ = r.value(); how << "ScreenSaver"; }
            }
        }
        QDBusInterface logind("org.freedesktop.login1", "/org/freedesktop/login1", "org.freedesktop.login1.Manager",
                              QDBusConnection::systemBus());
        if (logind.isValid()) {
            QDBusReply<QDBusUnixFileDescriptor> r = logind.call("Inhibit", QStringLiteral("idle"), QStringLiteral("VeyAmux"), why, QStringLiteral("block"));
            if (r.isValid() && r.value().isValid()) { logindFd_ = r.value(); how << "logind"; }
        }
        how_ = how.join(", ");
        return;
    }
    if (!portalHandle_.isEmpty()) {
        QDBusInterface req("org.freedesktop.portal.Desktop", portalHandle_, "org.freedesktop.portal.Request", QDBusConnection::sessionBus());
        req.call("Close");
        portalHandle_.clear();
    }
    if (saverCookie_) {
        QDBusInterface saver("org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver", "org.freedesktop.ScreenSaver",
                             QDBusConnection::sessionBus());
        saver.call("UnInhibit", saverCookie_);
        saverCookie_ = 0;
    }
    logindFd_ = QDBusUnixFileDescriptor();   // (closing the descriptor ends logind's lock)
    how_.clear();
}

} // namespace veyamux
