// VeyAmux for Linux: the Qt side of GeForce NOW. OpenNOW's core (the add-on's opennow-core, MIT) runs as a child
// process and does the NVIDIA account, the library and the sessions over its newline-delimited JSON protocol (protocol
// 6, OpenNOW docs/core-protocol.md); the add-on's streamer (Gfn.h) plays the session as the source "gfn:<session id>".
// The core keeps its own data (the sign-in in the system's credential store or its own file) under
// ~/.local/share/VeyAmux/geforcenow; VeyAmux keeps no NVIDIA token.
//
// The way to a stream, as OpenNOW's own shell does it: catalog.launch.inspect (is the exact game version playable for
// this account?), session.create (with the streamer's capabilities), session.poll until the seat is ready (the queue),
// streamer.prepare (the start context), then the streamer's "start".
#include "PlayerBridge.h"
#include "Gfn.h"
#include "GfnAddon.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QProcessEnvironment>
#include <QScreen>
#include <QSettings>
#include <QVariantMap>

#include <thread>

namespace {
constexpr int kProtocol = 6;
QString dataDir() { return QDir::homePath() + "/.local/share/VeyAmux/geforcenow"; }
}

void PlayerBridge::gfnSet(const QString& state, const QString& message) {
    gfnState_ = state;
    gfnMessage_ = message;
    emit gfnChanged();
}

void PlayerBridge::gfnOpen() {
    if (gfnCore_ && gfnCore_->state() != QProcess::NotRunning) {
        if (gfnState_ == "ready") gfnLoadLibrary();
        return;
    }
    if (gfnState_ == "installing") return;
    if (gfnaddon::installedDir().isEmpty()) {
        gfnSet("missing", gfnaddon::available() ? QString() : L("The GeForce NOW add-on is not published yet", "GeForce NOW-tilføjelsen er ikke udgivet endnu"));
        return;
    }
    gfnStartCore();
}

void PlayerBridge::gfnInstall() {
    if (gfnState_ == "installing") return;
    gfnProgress_ = 0;
    gfnSet("installing");
    std::thread([this, quit = psQuit_] {
        const auto r = gfnaddon::install([this, quit](int p) {
            if (!quit->load()) quit->post(this, [this, p] { gfnProgress_ = p; emit gfnChanged(); });
        });
        if (quit->load()) return;
        quit->post(this, [this, r] {
            if (!r.ok) { gfnSet("missing", translateMessage(r.message)); return; }
            gfnStartCore();
        });
    }).detach();
}

void PlayerBridge::gfnStartCore() {
    const QString dir = gfnaddon::installedDir();
    if (dir.isEmpty()) { gfnSet("missing"); return; }
    gfnSet("starting", L("Starting GeForce NOW...", "Starter GeForce NOW..."));
    if (!gfnCore_) {
        gfnCore_ = new QProcess(this);
        connect(gfnCore_, &QProcess::readyReadStandardOutput, this, &PlayerBridge::gfnRead);
        connect(gfnCore_, &QProcess::readyReadStandardError, this, [this] {
            for (const QByteArray& line : gfnCore_->readAllStandardError().split('\n'))
                if (!line.trimmed().isEmpty()) qInfo("geforcenow: %s", line.constData());   // (the core's own diagnostics are redacted)
        });
        connect(gfnCore_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
            for (auto it = gfnPending_.begin(); it != gfnPending_.end(); ++it) it.value()(false, {}, "The GeForce NOW core stopped");
            gfnPending_.clear();
            if (gfnState_ != "missing") gfnSet("error", L("GeForce NOW stopped (code %1)", "GeForce NOW stoppede (kode %1)").arg(code));
        });
    }
    QDir().mkpath(dataDir());
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("OPENNOW_DATA_DIR", dataDir());
    gfnCore_->setProcessEnvironment(env);
    gfnCore_->setWorkingDirectory(dir);
    gfnBuf_.clear();
    gfnCore_->start(dir + "/opennow-core", {});
    if (!gfnCore_->waitForStarted(5000)) { gfnSet("error", L("GeForce NOW could not start", "GeForce NOW kunne ikke starte")); return; }
    gfnRequest("core.hello", {{"protocolVersion", kProtocol}, {"shell", "qt"}, {"shellVersion", "0.5.4"}},
               [this](bool ok, const QJsonObject&, const QString& msg) {
                   if (!ok) { gfnSet("error", msg); return; }
                   gfnAfterHello();
               }, 5000);
}

void PlayerBridge::gfnRequest(const QString& method, const QJsonObject& params, std::function<void(bool, const QJsonObject&, const QString&)> done,
                              int timeoutMs) {
    if (!gfnCore_ || gfnCore_->state() != QProcess::Running) { if (done) done(false, {}, "GeForce NOW is not running"); return; }
    const QString id = QString::number(++gfnSeq_);
    gfnPending_.insert(id, std::move(done));
    const QJsonObject req{{"type", "request"}, {"id", id}, {"method", method}, {"params", params}};
    gfnCore_->write(QJsonDocument(req).toJson(QJsonDocument::Compact) + "\n");
    QTimer::singleShot(timeoutMs, this, [this, id] {
        auto cb = gfnPending_.take(id);
        if (cb) cb(false, {}, L("GeForce NOW did not answer in time", "GeForce NOW svarede ikke i tide"));
    });
}

void PlayerBridge::gfnRead() {
    gfnBuf_ += gfnCore_->readAllStandardOutput();
    for (int nl; (nl = gfnBuf_.indexOf('\n')) >= 0;) {
        const QByteArray line = gfnBuf_.left(nl);
        gfnBuf_.remove(0, nl + 1);
        const QJsonObject m = QJsonDocument::fromJson(line).object();
        if (m.value("type") == "response") {
            auto cb = gfnPending_.take(m.value("id").toString());
            if (!cb) continue;
            if (m.value("ok").toBool()) cb(true, m.value("result").toObject(), {});
            else cb(false, {}, m.value("error").toObject().value("message").toString());
        } else if (m.value("type") == "event") {
            const QString name = m.value("name").toString();
            if (name == "auth.session.changed") {
                const QJsonObject s = m.value("payload").toObject().value("session").toObject();
                if (s.isEmpty() && gfnState_ != "signIn") { gfnUser_.clear(); gfnGames_.clear(); gfnSet("signedOut"); }
            }
        }
    }
}

void PlayerBridge::gfnAfterHello() {
    // the streamer first (it decides which codecs the session asks for); it is loaded once per VeyAmux
    const QString lib = gfnaddon::installedDir() + "/libopennow_streamer_ffi.so";
    auto caps = std::make_shared<std::string>();
    auto err = std::make_shared<std::string>();
    gfnSet("starting", L("Checking the graphics card...", "Tjekker grafikkortet..."));
    std::thread([this, quit = psQuit_, lib, caps, err] {
        const bool ok = veyamux::gfn::load(lib.toStdString(), *caps, *err);
        if (quit->load()) return;
        quit->post(this, [this, ok, caps, err] {
            if (!ok) { gfnSet("error", translateMessage(QString::fromStdString(*err))); return; }
            gfnCaps_ = QString::fromStdString(*caps);
            gfnRequest("auth.session.get", {}, [this](bool ok, const QJsonObject& r, const QString& msg) {
                if (!ok) { gfnSet("error", msg); return; }
                const QJsonObject s = r.value("session").toObject();
                if (s.isEmpty()) { gfnSet("signedOut"); return; }
                gfnUser_ = s.value("user").toObject().value("displayName").toString();
                gfnLoadLibrary();
            }, 25000);
        });
    }).detach();
}

// ---- sign-in: a code for nvidia.com, confirmed on any device
void PlayerBridge::gfnSignIn() {
    gfnRequest("auth.device.start", {}, [this](bool ok, const QJsonObject& r, const QString& msg) {
        if (!ok) { gfnSet("signedOut", msg); return; }
        gfnAttempt_ = r.value("attemptId").toString();
        gfnCode_ = r.value("userCode").toString();
        gfnUrl_ = r.value("verificationUriComplete").toString();
        if (gfnUrl_.isEmpty()) gfnUrl_ = r.value("verificationUri").toString();
        gfnSet("signIn");
        if (!gfnSignInTimer_) {
            gfnSignInTimer_ = new QTimer(this);
            gfnSignInTimer_->setSingleShot(true);
            connect(gfnSignInTimer_, &QTimer::timeout, this, [this] {
                if (gfnState_ != "signIn") return;
                gfnRequest("auth.device.poll", {{"attemptId", gfnAttempt_}}, [this](bool ok, const QJsonObject& r, const QString& msg) {
                    if (gfnState_ != "signIn") return;
                    if (!ok) { gfnSet("signedOut", msg); return; }
                    const QString st = r.value("status").toString();
                    if (st == "authorized") {
                        gfnRequest("auth.device.complete", {{"attemptId", gfnAttempt_}, {"staySignedIn", true}},
                                   [this](bool ok, const QJsonObject& r, const QString& msg) {
                                       if (!ok) { gfnSet("signedOut", msg); return; }
                                       gfnCode_.clear();
                                       gfnUser_ = r.value("session").toObject().value("user").toObject().value("displayName").toString();
                                       gfnLoadLibrary();
                                   });
                    } else if (st == "pending") {
                        gfnSignInTimer_->start(std::max(1000, r.value("retryAfterMs").toInt(5000)));
                    } else {
                        gfnSet("signedOut", r.value("error").toString().isEmpty() ? L("The sign-in expired", "Login udløb") : r.value("error").toString());
                    }
                }, 30000);
            });
        }
        gfnSignInTimer_->start(std::max(1000, r.value("intervalSeconds").toInt(5) * 1000));
    });
}

void PlayerBridge::gfnCancelSignIn() {
    if (!gfnAttempt_.isEmpty()) gfnRequest("auth.device.cancel", {{"attemptId", gfnAttempt_}}, {});
    gfnAttempt_.clear();
    gfnCode_.clear();
    gfnSet("signedOut");
}

void PlayerBridge::gfnSignOut() {
    gfnRequest("auth.logout", {}, [this](bool, const QJsonObject&, const QString&) {
        gfnUser_.clear();
        gfnGames_.clear();
        gfnGameData_.clear();
        gfnSet("signedOut");
    });
}

void PlayerBridge::gfnRefresh() { gfnLoadLibrary(); }

// ---- the account's library (the games it owns and has added), first page
void PlayerBridge::gfnLoadLibrary() {
    gfnSet("ready", L("Loading your library...", "Henter dit bibliotek..."));
    gfnRequest("catalog.library.list", {{"limit", 100}}, [this](bool ok, const QJsonObject& r, const QString& msg) {
        if (!ok) { gfnSet("ready", msg); return; }
        gfnGames_.clear();
        gfnGameData_.clear();
        for (const QJsonValue& g : r.value("games").toArray()) {
            const QJsonObject o = g.toObject();
            const QJsonArray variants = o.value("variants").toArray();
            const int sel = std::clamp(o.value("selectedVariantIndex").toInt(), 0, std::max(0, int(variants.size()) - 1));
            const QJsonObject v = variants.isEmpty() ? QJsonObject() : variants.at(sel).toObject();
            gfnGameData_ << o;
            gfnGames_ << QVariantMap{{"title", o.value("title").toString()}, {"store", v.value("store").toString()},
                                     {"image", o.value("boxArtUrl").toString().isEmpty() ? o.value("imageUrl").toString() : o.value("boxArtUrl").toString()}};
        }
        gfnSet("ready", gfnGames_.isEmpty() ? L("Your GeForce NOW library is empty: add games on play.geforcenow.com",
                                                "Dit GeForce NOW-bibliotek er tomt: tilføj spil på play.geforcenow.com") : QString());
    }, 60000);
}

// ---- a game: inspect, create, the queue, prepare, stream
void PlayerBridge::gfnPlay(int index) {
    if (index < 0 || index >= gfnGameData_.size() || gfnState_ == "launching" || gfnState_ == "queue") return;
    const QJsonObject game = gfnGameData_.at(index);
    const QJsonArray variants = game.value("variants").toArray();
    const int sel = std::clamp(game.value("selectedVariantIndex").toInt(), 0, std::max(0, int(variants.size()) - 1));
    const QJsonObject variant = variants.isEmpty() ? QJsonObject() : variants.at(sel).toObject();
    const QString appId = game.value("id").toString(), variantId = variant.value("id").toString();
    if (appId.isEmpty() || variantId.isEmpty()) { gfnSet("ready", L("This game cannot be started from here", "Dette spil kan ikke startes herfra")); return; }
    gfnTitle_ = game.value("title").toString();
    gfnSet("launching", L("Looking for %1 on GeForce NOW...", "Leder efter %1 på GeForce NOW...").arg(gfnTitle_));
    gfnRequest("catalog.launch.inspect", {{"appId", appId}, {"variantId", variantId}},
               [this, appId, variantId, variant](bool ok, const QJsonObject& r, const QString& msg) {
        if (!ok) { gfnSet("ready", msg); return; }
        const QJsonObject decision = r.value("decision").toObject();
        if (decision.value("status").toString() != "ready") {
            gfnSet("ready", decision.value("message").toString().isEmpty() ? L("This game cannot be played now", "Dette spil kan ikke spilles nu")
                                                                            : decision.value("message").toString());
            return;
        }
        gfnScope_ = r.value("scope").toObject();
        QScreen* scr = window_ ? window_->screen() : nullptr;
        QJsonObject p{{"appId", variantId}, {"catalogAppId", appId}, {"variantId", variantId}, {"scope", gfnScope_},
                      {"title", gfnTitle_}, {"store", variant.value("store").toString()},
                      {"accountLinked", variant.value("inLibrary").toBool()},
                      {"supportsInGameSettingsPersistence", variant.value("supportsInGameSettingsPersistence").toBool()},
                      {"appLaunchMode", "gamepadFriendly"},
                      {"runtimeCapabilities", QJsonDocument::fromJson(gfnCaps_.toUtf8()).object()},
                      {"maxEntitledFps", 60},
                      {"screenDpi", scr ? scr->physicalDotsPerInch() : 96.0},
                      {"devicePixelRatio", scr ? scr->devicePixelRatio() : 1.0}};
        gfnSet("launching", L("Asking for a cloud PC...", "Beder om en cloud-pc..."));
        gfnRequest("session.create", p, [this](bool ok, const QJsonObject& r, const QString& msg) {
            if (!ok) { gfnSet("ready", msg); return; }
            gfnSession_ = r.value("session").toObject();
            if (gfnSession_.isEmpty()) { gfnSet("ready", L("GeForce NOW sent no session", "GeForce NOW sendte ingen session")); return; }
            gfnPoll();
        }, 60000);
    });
}

void PlayerBridge::gfnPoll() {
    if (gfnSession_.isEmpty()) return;
    const int status = gfnSession_.value("status").toInt();
    const QJsonObject ads = gfnSession_.value("adState").toObject();
    if (ads.value("sessionAdsRequired").toBool() || ads.value("isAdsRequired").toBool()) {
        // GeForce NOW's free tier shows ads before the game; VeyAmux cannot show them yet
        gfnEndSession();
        gfnSet("ready", L("This account needs ads before playing (the free tier): not supported in VeyAmux yet",
                          "Denne konto skal se reklamer før spillet (gratis-niveauet): understøttes ikke i VeyAmux endnu"));
        return;
    }
    if (status >= 2 && status <= 3) { gfnPrepare(); return; }
    if (status >= 4 && status != 6) { gfnSession_ = {}; gfnSet("ready", L("The cloud PC could not be started", "Cloud-pc'en kunne ikke startes")); return; }
    const int pos = gfnSession_.value("queuePosition").toInt();
    gfnSet("queue", pos > 0 ? L("In the queue: place %1", "I køen: plads %1").arg(pos) : L("Preparing the cloud PC...", "Gør cloud-pc'en klar..."));
    if (!gfnPollTimer_) {
        gfnPollTimer_ = new QTimer(this);
        gfnPollTimer_->setSingleShot(true);
        connect(gfnPollTimer_, &QTimer::timeout, this, [this] {
            if (gfnSession_.isEmpty()) return;
            gfnRequest("session.poll", {{"sessionId", gfnSession_.value("sessionId")}, {"streamingBaseUrl", gfnSession_.value("streamingBaseUrl")}},
                       [this](bool ok, const QJsonObject& r, const QString& msg) {
                if (gfnSession_.isEmpty()) return;
                if (!ok) { gfnSession_ = {}; gfnSet("ready", msg); return; }
                const QJsonObject s = r.value("session").toObject();
                if (s.isEmpty()) { gfnSession_ = {}; gfnSet("ready", L("The session ended", "Sessionen sluttede")); return; }
                gfnSession_ = s;
                gfnPoll();
            }, 35000);
        });
    }
    gfnPollTimer_->start(2000);
}

void PlayerBridge::gfnPrepare() {
    gfnSet("launching", L("Connecting to the cloud PC...", "Forbinder til cloud-pc'en..."));
    gfnRequest("streamer.prepare", {{"session", gfnSession_}, {"runtimeCapabilities", QJsonDocument::fromJson(gfnCaps_.toUtf8()).object()}},
               [this](bool ok, const QJsonObject& r, const QString& msg) {
        if (gfnSession_.isEmpty()) return;
        if (!ok || !r.value("context").isObject()) { gfnEndSession(); gfnSet("ready", msg.isEmpty() ? L("The stream could not be prepared", "Streamen kunne ikke gøres klar") : msg); return; }
        if (r.value("session").isObject()) gfnSession_ = r.value("session").toObject();
        const QJsonObject ctx = r.value("context").toObject();
        const QJsonObject st = ctx.value("settings").toObject();
        const QString id = gfnSession_.value("sessionId").toString();
        veyamux::gfn::setStartContext(id.toStdString(), QJsonDocument(ctx).toJson(QJsonDocument::Compact).toStdString(),
                                      st.value("width").toInt(1920), st.value("height").toInt(1080), st.value("fps").toInt(60),
                                      gfnTitle_.toStdString());
        if (portal_) portal_->closeSession();
        if (engine_.isOpen()) {   // (its closing would otherwise end the session started here)
            const QJsonObject keep = gfnSession_;
            gfnSession_ = {};
            closeMedia();
            gfnSession_ = keep;
        }
        gfnSet("ready");
        if (!startCapture("gfn:" + id, veyamux::CaptureMode{}, QString())) { gfnEndSession(); gfnSet("ready", status_); }
    }, 15000);
}

void PlayerBridge::gfnCancel() {
    if (gfnPollTimer_) gfnPollTimer_->stop();
    gfnEndSession();
    gfnSet("ready");
}

// the seat is given back (a stream closed, a queue left); the core tells NVIDIA
void PlayerBridge::gfnEndSession() {
    if (gfnSession_.isEmpty()) return;
    const QJsonObject s = gfnSession_;
    gfnSession_ = {};
    gfnRequest("session.stop", {{"sessionId", s.value("sessionId")}, {"streamingBaseUrl", s.value("streamingBaseUrl")}}, {}, 35000);
}
