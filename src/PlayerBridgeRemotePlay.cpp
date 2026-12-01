// VeyAmux for Linux: the Qt side of PlayStation Remote Play (RemotePlay.h): the consoles, the PSN login,
// registration, wake-up and starting the stream. Registered consoles are kept in QSettings under ps/consoles/<id>.
#include "PlayerBridge.h"
#include "RemotePlay.h"
#include "BrowserAddon.h"
#include "Xcloud.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QVariantMap>

#include <QTimer>

#include <chrono>
#include <cstdio>
#include <thread>

namespace rp = veyamux::remoteplay;

namespace {

rp::Registered loadConsole(const QString& id) {
    QSettings q;
    q.beginGroup("ps/consoles/" + id);
    rp::Registered r;
    r.id = id.toStdString();
    r.name = q.value("name").toString().toStdString();
    r.host = q.value("host").toString().toStdString();
    r.ps5 = q.value("ps5").toBool();
    r.target = q.value("target").toInt();
    r.registKey = q.value("registKey").toString().toStdString();
    r.morning = q.value("morning").toString().toStdString();
    return r;
}

void saveConsole(const rp::Registered& r) {
    QSettings q;
    q.beginGroup("ps/consoles/" + QString::fromStdString(r.id));
    q.setValue("name", QString::fromStdString(r.name));
    q.setValue("host", QString::fromStdString(r.host));
    q.setValue("ps5", r.ps5);
    q.setValue("target", r.target);
    q.setValue("registKey", QString::fromStdString(r.registKey));
    q.setValue("morning", QString::fromStdString(r.morning));
}

QStringList registeredIds() {
    QSettings q;
    q.beginGroup("ps/consoles");
    return q.childGroups();
}

// consoles typed in by address: "address|ps5" (ps5 = 1 / 0)
struct Manual { QString host; bool ps5; };
QList<Manual> manualHosts() {
    QList<Manual> out;
    for (const QString& e : QSettings().value("ps/manualHosts").toStringList()) {
        const QStringList p = e.split('|');
        if (!p.isEmpty() && !p[0].isEmpty()) out << Manual{p[0], p.value(1) != "0"};
    }
    return out;
}
void pushManualHosts() {
    std::vector<std::string> v;
    for (const Manual& m : manualHosts()) v.push_back(m.host.toStdString());
    rp::setManualHosts(v);
}

const rp::Console* findSeen(const std::vector<rp::Console>& list, const std::string& id) {
    for (const auto& c : list) if (c.id == id) return &c;
    return nullptr;
}

} // namespace

// ------------------------------------------------------------------ state

QVariantList PlayerBridge::psConsoles() const {
    QVariantList out;
    const auto seen = rp::consoles();
    QSettings q;
    QStringList done;
    for (const QString& id : registeredIds()) {
        q.beginGroup("ps/consoles/" + id);
        QVariantMap m;
        m["id"] = id;
        m["name"] = q.value("name").toString();
        m["host"] = q.value("host").toString();
        m["ps5"] = q.value("ps5").toBool();
        m["registered"] = true;
        m["passcode"] = q.value("passcode").toString();
        q.endGroup();
        const rp::Console* c = findSeen(seen, id.toStdString());
        m["found"] = c != nullptr;
        m["ready"] = c && c->ready;
        m["app"] = c ? QString::fromStdString(c->runningApp) : QString();
        if (c) m["host"] = QString::fromStdString(c->host);
        out << m;
        done << id;
    }
    for (const auto& c : seen) {
        const QString id = QString::fromStdString(c.id);
        if (done.contains(id)) continue;
        QVariantMap m;
        m["id"] = id;
        m["name"] = QString::fromStdString(c.name);
        m["host"] = QString::fromStdString(c.host);
        m["ps5"] = c.ps5;
        m["registered"] = false;
        m["found"] = true;
        m["ready"] = c.ready;
        m["app"] = QString::fromStdString(c.runningApp);
        m["passcode"] = QString();
        out << m;
    }
    // addresses typed in that no console has answered from yet (and no registered console uses)
    for (const Manual& mh : manualHosts()) {
        bool known = false;
        for (const QVariant& v : out) if (v.toMap().value("host").toString() == mh.host) known = true;
        if (known) continue;
        QVariantMap m;
        m["id"] = "ip:" + mh.host;
        m["name"] = mh.host;
        m["host"] = mh.host;
        m["ps5"] = mh.ps5;
        m["registered"] = false;
        m["found"] = false;
        m["ready"] = false;
        m["app"] = QString();
        m["passcode"] = QString();
        m["manual"] = true;
        out << m;
    }
    return out;
}

bool PlayerBridge::psAddHost(const QString& address, bool ps5) {
    QString a = address.trimmed();
    a.remove(QRegularExpression("^[a-z]+://")).remove(QRegularExpression("[:/].*$"));   // "http://x/" or "x:9295"
    static const QRegularExpression ok(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9.-]{0,252}$"));
    if (!ok.match(a).hasMatch()) { psSay(L("Type the console's IP address, for example 192.168.1.50", "Skriv konsollens IP-adresse, for eksempel 192.168.1.50"), true); return false; }
    QStringList list;
    for (const Manual& m : manualHosts()) if (m.host != a) list << m.host + "|" + (m.ps5 ? "1" : "0");
    list << a + "|" + (ps5 ? "1" : "0");
    QSettings().setValue("ps/manualHosts", list);
    pushManualHosts();
    rp::startDiscovery();
    psSay(L("Asking %1 directly. If it answers, it shows its name and state", "Spørger %1 direkte. Hvis den svarer, vises dens navn og tilstand").arg(a), false);
    return true;
}

void PlayerBridge::psRemoveHost(const QString& address) {
    QStringList list;
    for (const Manual& m : manualHosts()) if (m.host != address) list << m.host + "|" + (m.ps5 ? "1" : "0");
    QSettings().setValue("ps/manualHosts", list);
    pushManualHosts();
    emit psChanged();
}

bool PlayerBridge::psHasAccount() const { return !QSettings().value("ps/accountId").toString().isEmpty(); }
int PlayerBridge::psHeight() const { return QSettings().value("ps/height", 1080).toInt() <= 720 ? 720 : 1080; }
void PlayerBridge::setPsHeight(int h) { QSettings().setValue("ps/height", h <= 720 ? 720 : 1080); emit psChanged(); }
int PlayerBridge::psFps() const { return QSettings().value("ps/fps", 60).toInt() <= 30 ? 30 : 60; }
void PlayerBridge::setPsFps(int f) { QSettings().setValue("ps/fps", f <= 30 ? 30 : 60); emit psChanged(); }
bool PlayerBridge::psHdr() const { return QSettings().value("ps/hdr", false).toBool(); }
void PlayerBridge::setPsHdr(bool v) { QSettings().setValue("ps/hdr", v); emit psChanged(); }
bool PlayerBridge::psActive() const {
    return engine_.isOpen() && (engine_.info().videoCodec == "Remote Play" || engine_.info().videoCodec == "Moonlight" ||
                                engine_.info().videoCodec == "GeForce NOW" || engine_.info().videoCodec == "Xbox Cloud");
}

void PlayerBridge::psSay(const QString& message, bool error) {
    psMessage_ = error ? translateMessage(message) : message;   // (the engine's and Moonlight's English messages)
    psMessageError_ = error;
    if (!message.isEmpty()) qInfo("Remote Play window: %s%s", error ? "(error) " : "", qPrintable(message));
    emit psChanged();
}

void PlayerBridge::psRun(const QString& busy, std::function<void(QString&, bool&)> work, std::function<void()> done) {
    if (!psBusy_.isEmpty()) return;
    if (psWorker_.joinable()) psWorker_.join();
    psBusy_ = busy;
    psMessage_.clear();
    emit psChanged();
    psWorker_ = std::thread([this, quit = psQuit_, work = std::move(work), done = std::move(done)] {
        QString message;
        bool error = false;
        work(message, error);
        if (quit->load()) return;   // VeyAmux closed meanwhile
        quit->post(this, [this, message, error, done] {
            psBusy_.clear();
            psSay(message, error);
            if (done) done();
        });
    });
}

// ------------------------------------------------------------------ discovery

void PlayerBridge::psStartSearch() {
    pushManualHosts();
    rp::startDiscovery();
    if (!psTimer_) {
        psTimer_ = new QTimer(this);
        psTimer_->setInterval(1000);
        connect(psTimer_, &QTimer::timeout, this, [this] {   // only when the list really changed
            const QVariantList now = psConsoles();
            if (now != psSeen_) { psSeen_ = now; emit psChanged(); }
        });
    }
    psTimer_->start();
    emit psChanged();
}

void PlayerBridge::psStopSearch() {
    if (psTimer_) psTimer_->stop();
    // (discovery keeps running while a console is being woken)
    if (psBusy_.isEmpty()) rp::stopDiscovery();
}

// ------------------------------------------------------------------ PSN account

// The PSN sign-in: in VeyAmux's own browser (ungoogled-chromium, the Xbox Cloud add-on) when it is installed, which
// hands the address the sign-in ends on straight back (xcloud/psn); otherwise the desktop's browser, and the address is
// pasted by hand.
void PlayerBridge::psOpenLogin() {
    const QString url = QString::fromStdString(rp::psnLoginUrl());
    if (!psPsnBrowser(url, false)) QDesktopServices::openUrl(QUrl(url));
}

bool PlayerBridge::psPsnBrowser(const QString& url, bool headless) {
    const QString chrome = browseraddon::chromePath();
    const bool xboxBusy = xcBrowser_ && xcBrowser_->state() != QProcess::NotRunning;   // (it has the local server)
    if (chrome.isEmpty() || xboxBusy) return false;
    int port = 0;
    std::string token, err;
    if (!veyamux::xcloud::listen(port, token, err)) return false;
    const QString dir = QDir::homePath() + "/.local/share/VeyAmux/xcloud/psn-extension";
    QDir(dir).removeRecursively();
    QDir().mkpath(dir);
    bool ok = true;
    for (const char* f : {"manifest.json", "rules.json", "psn.js"}) ok = ok && QFile::copy(QString(":/xcloud/psn/") + f, dir + "/" + f);
    QFile cfg(dir + "/config.js");
    ok = ok && cfg.open(QIODevice::WriteOnly) &&
         cfg.write("window.__veyamux = {psn: true, port: " + QByteArray::number(port) + ", token: \"" + QByteArray::fromStdString(token) + "\"};\n") > 0;
    cfg.close();
    if (!ok) return false;
    // the address comes back once: the window closes, and the account ID is asked for with it
    veyamux::xcloud::setStateCallback([this, quit = psQuit_](const std::string& json) {
        if (quit->load()) return;
        const QJsonObject o = QJsonDocument::fromJson(QByteArray::fromStdString(json)).object();
        // the sign-in's cookie: traded for the game list's token (names and pictures), then the window closes
        if (o.contains("psnNpsso")) {
            const std::string npsso = o.value("psnNpsso").toString().toStdString();
            quit->post(this, [this] { psSsoPending_ = false; psCloseLoginBrowser(); });
            if (npsso.empty()) { qWarning("PlayStation: PSN's cookie page has no sign-in"); return; }
            std::thread([this, npsso, quit] {
                std::string refresh, e;
                const bool ok = rp::psnGameToken(npsso, refresh, e);
                if (quit->load()) return;
                quit->post(this, [this, ok, refresh, e] {
                    if (!ok) { qWarning("PlayStation: the game list's sign-in failed (from PSN's cookie page): %s", e.c_str()); return; }
                    QSettings().setValue("ps/psnGameToken", QString::fromStdString(refresh));
                    qInfo("PlayStation: game names and pictures from PlayStation Network are on");
                    emit psChanged();
                });
            }).detach();
            return;
        }
        const QString redirect = o.value("psnRedirect").toString();
        // (a test browser, VEYAMUX_XCLOUD_CHROME, serves a stand-in page on 127.0.0.1)
        const bool test = qEnvironmentVariableIsSet("VEYAMUX_XCLOUD_CHROME") && redirect.startsWith(QLatin1String("http://127.0.0.1:"));
        if ((!redirect.startsWith(QLatin1String("https://remoteplay.dl.playstation.net/")) && !test) || !redirect.contains(QLatin1String("code="))) return;
        quit->post(this, [this, redirect] {
            if (!psLoginBrowser_) return;
            qInfo("PlayStation: the sign-in came back from VeyAmux's browser");
            psSetLogin(redirect);
            // the same sign-in gives the game list: the window closes (the browser writes its cookies then), and the
            // sign-in's cookie is read from its profile
            psCloseLoginBrowser();
            QTimer::singleShot(1500, this, [this] { psTokenFromProfile(true); });
        });
    });
    if (!psLoginBrowser_) {
        psLoginBrowser_ = new QProcess(this);
        psLoginBrowser_->setProcessChannelMode(QProcess::SeparateChannels);
        psLoginBrowser_->setStandardOutputFile(QProcess::nullDevice());
        psLoginBrowser_->setReadChannel(QProcess::StandardError);
        // the browser's own log: the extension's "veyamux:" lines and its errors (no page content: it may hold account data)
        connect(psLoginBrowser_, &QProcess::readyReadStandardError, this, [this] {
            static int lines = 0;
            while (psLoginBrowser_->canReadLine()) {
                const QString l = QString::fromUtf8(psLoginBrowser_->readLine()).trimmed();
                if (const int at = l.indexOf(QLatin1String("veyamux: ")); at >= 0 && l.contains(QLatin1String("CONSOLE")))
                    qInfo("PlayStation sign-in: %s", qPrintable(l.mid(at + 9).section(QLatin1String("\", source:"), 0, 0).left(200)));
                else if (l.contains(QLatin1String(":ERROR:")) && !l.contains(QLatin1String("dbus/")) && ++lines <= 60)
                    qInfo("PlayStation sign-in browser: %s", qPrintable(l.left(300)));
            }
        });
        connect(psLoginBrowser_, &QProcess::finished, this, [] { qInfo("PlayStation: the sign-in window closed"); });
    }
    if (psLoginBrowser_->state() != QProcess::NotRunning) { psLoginBrowser_->kill(); psLoginBrowser_->waitForFinished(2000); }
    psLoginBrowser_->setProcessEnvironment(QProcessEnvironment::systemEnvironment());
    psLoginBrowser_->start(chrome, QProcess::splitCommand(qEnvironmentVariable("VEYAMUX_XCLOUD_ARGS")) + QStringList{
        "--user-data-dir=" + QDir::homePath() + "/.local/share/VeyAmux/xcloud/psn-profile", "--no-first-run", "--no-default-browser-check", "--password-store=basic",
        "--enable-logging=stderr", "--log-level=0",
        "--disable-features=DisableLoadExtensionCommandLineSwitch,LocalNetworkAccessChecks,LocalNetworkAccessChecksWebSockets",
        "--load-extension=" + dir, "--window-size=900,900", "--app=" + url} + (headless ? QStringList{"--headless=new"} : QStringList{}));
    qInfo(headless ? "PlayStation: VeyAmux's browser asks PSN for the kept sign-in (no window)" : "PlayStation: the sign-in opens in VeyAmux's browser");
    return true;
}

void PlayerBridge::psSetLogin(const QString& input) {
    const QString t = input.trimmed();
    // an account ID typed in directly: 8 bytes in base64
    if (!t.contains("code=") && QByteArray::fromBase64(t.toLatin1()).size() == 8) {
        QSettings().setValue("ps/accountId", t);
        psSay(L("PlayStation account saved", "PlayStation-konto gemt"), false);
        return;
    }
    const std::string url = t.toStdString();
    psRun(L("Asking PlayStation Network for your account ID...", "Spørger PlayStation Network om dit konto-ID..."),
          [this, url, quit = psQuit_](QString& msg, bool& err) {
              std::string id, e;
              if (rp::psnAccountId(url, id, e)) {
                  const QString acc = QString::fromStdString(id);
                  quit->post(this, [acc] { QSettings().setValue("ps/accountId", acc); });
                  msg = L("PlayStation account saved", "PlayStation-konto gemt");
              } else {
                  msg = L("Login failed: ", "Login mislykkedes: ") + translateMessage(QString::fromStdString(e));
                  err = true;
              }
          });
}

// ------------------------------------------------------------------ registration

void PlayerBridge::psRegister(const QString& id, const QString& pin) {
    const QString digits = QString(pin).remove(QRegularExpression("[^0-9]"));
    if (digits.size() != 8) { psSay(L("The PIN has 8 digits", "PIN-koden har 8 cifre"), true); return; }
    const auto seen = rp::consoles();
    const rp::Console* c = findSeen(seen, id.toStdString());
    rp::Console console;
    if (c) {
        console = *c;
    } else if (id.startsWith("ip:")) {   // typed in, not answering the search: register straight at the address
        console.host = id.mid(3).toStdString();
        for (const Manual& m : manualHosts()) if (m.host == id.mid(3)) console.ps5 = m.ps5;
    } else {
        psSay(L("The console is not on the network any more", "Konsollen er ikke på netværket længere"), true);
        return;
    }
    const std::string account = QSettings().value("ps/accountId").toString().toStdString();
    if (account.empty()) { psSay(L("Log in to PlayStation Network first", "Log ind på PlayStation Network først"), true); return; }
    const uint32_t p = digits.toUInt();
    psRun(L("Registering with the console...", "Registrerer hos konsollen..."), [this, console, account, p, quit = psQuit_](QString& msg, bool& err) {
        rp::Registered r;
        std::string e;
        if (rp::registerConsole(console, account, p, r, e)) {
            quit->post(this, [this, r] { saveConsole(r); emit psChanged(); });
            msg = L("Registered: ", "Registreret: ") + QString::fromStdString(r.name);
        } else {
            msg = translateMessage(QString::fromStdString(e));
            err = true;
        }
    });
}

void PlayerBridge::psSetPasscode(const QString& id, const QString& passcode) {
    QSettings().setValue("ps/consoles/" + id + "/passcode", QString(passcode).remove(QRegularExpression("[^0-9]")));
    emit psChanged();
}

void PlayerBridge::psForget(const QString& id) {
    QSettings q;
    q.remove("ps/consoles/" + id);
    emit psChanged();
}

// ------------------------------------------------------------------ connecting

bool PlayerBridge::psStart(const QString& id, QString& error) {
    rp::StreamConfig cfg;
    cfg.console = loadConsole(id);
    if (cfg.console.registKey.empty()) { error = L("Register the console first", "Registrér konsollen først"); return false; }
    // the address may have changed since the registration (DHCP)
    for (const auto& c : rp::consoles()) if (c.id == cfg.console.id) cfg.console.host = c.host;
    cfg.height = psHeight();
    cfg.fps = psFps();
    cfg.hdr = cfg.console.ps5 && psHdr();
    cfg.passcode = QSettings().value("ps/consoles/" + id + "/passcode").toString().toStdString();
    rp::setStreamConfig(cfg);
    if (portal_) portal_->closeSession();
    if (!startCapture("ps:" + id, veyamux::CaptureMode{}, QStringLiteral("@ps"))) { error = status_; return false; }
    // the game running on it, when the console says (its search answer); the console's name otherwise
    QString game, titleId;
    for (const auto& c : rp::consoles())
        if (c.id == cfg.console.id) { game = QString::fromStdString(c.runningApp); titleId = QString::fromStdString(c.runningTitleId); }
    const QString console = QString::fromStdString(cfg.console.name);
    rememberRemote("ps:" + id, {{"service", "ps"}, {"tab", 0}, {"id", id}, {"title", game.isEmpty() ? console : game},
                                {"sub", game.isEmpty() ? (cfg.console.ps5 ? QStringLiteral("PlayStation 5") : QStringLiteral("PlayStation 4")) : console}});
    if (!titleId.isEmpty()) psGameCard(id, titleId);
    // A console just woken can take the connection and send no picture (a black screen): when no video has come
    // 12 s after the start, the stream is started again, twice at most
    const uint64_t packetsAtStart = rp::videoPackets();
    const QString dev = "ps:" + id;
    QTimer::singleShot(12000, this, [this, id, dev, packetsAtStart] {
        if (curDevice_ != dev || !engine_.isOpen()) return;
        const uint64_t got = rp::videoPackets() - packetsAtStart;
        qInfo("Remote Play: %llu video packets in the first 12 s", (unsigned long long)got);
        if (got > 0) { psNoPictureRetries_ = 0; return; }
        if (psNoPictureRetries_ >= 2) {
            closeMedia();
            psSay(L("The console sends no picture. Wake it with its own controller or the power button, then connect again",
                    "Konsollen sender intet billede. Væk den med dens egen controller eller tænd-knappen, og forbind igen"), true);
            emit remoteStreamFailed(0);
            psNoPictureRetries_ = 0;
            return;
        }
        ++psNoPictureRetries_;
        qWarning("Remote Play: no picture from the console; connecting again (%d of 2)", psNoPictureRetries_);
        closeMedia();
        psSay(L("The console sends no picture yet; connecting again (%1 of 2)...", "Konsollen sender endnu intet billede; forbinder igen (%1 af 2)...")
                  .arg(psNoPictureRetries_), false);
        emit remoteStreamFailed(0);
        QTimer::singleShot(4000, this, [this, id] { QString e; if (!psStart(id, e)) psSay(e, true); });
    });
    return true;
}

void PlayerBridge::psConnect(const QString& id) {
    psInUseRetries_ = 0;
    psNoPictureRetries_ = 0;
    const rp::Registered r = loadConsole(id);
    if (r.registKey.empty()) { psSay(L("Register the console first", "Registrér konsollen først"), true); return; }
    rp::startDiscovery();   // to see when it is awake
    const auto seen = rp::consoles();
    const rp::Console* c = findSeen(seen, r.id);
    if (c && c->ready) {
        QString e;
        if (!psStart(id, e)) psSay(e, true);
        else psSay({}, false);
        return;
    }
    // in rest mode (or not seen yet): wake it and wait until it answers as ready
    psRun(L("Waking the console...", "Vækker konsollen..."), [r, quit = psQuit_](QString& msg, bool& err) {
        std::string e;
        if (!rp::wake(r, e)) { msg = QString::fromStdString(e); err = true; return; }   // (translated in the done step)
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(40);
        int resend = 0;
        bool seenAny = false;
        const auto t0 = std::chrono::steady_clock::now();
        while (std::chrono::steady_clock::now() < until && !quit->load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            for (const auto& s : rp::consoles())
                if (s.id == r.id) {
                    seenAny = true;
                    if (s.ready) {
                        const auto secs = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - t0).count();
                        std::fprintf(stderr, "Remote Play: the console is awake after %lld s\n", (long long)secs);
                        // (it says "ready" a little before its Remote Play takes a stream with a picture)
                        std::this_thread::sleep_for(std::chrono::seconds(4));
                        return;
                    }
                }
            if (++resend % 10 == 0) rp::wake(r, e);   // again every 5 s
            if (!seenAny && resend >= 16) break;      // not visible to discovery at all: do not wait the full time
        }
        // not seen as ready (another network segment, or discovery blocked by a firewall): connect anyway; if the
        // console really is asleep, the connection fails with the console's own reason
        std::fprintf(stderr, "Remote Play: the console was %s; connecting anyway\n", seenAny ? "seen but not ready" : "not seen by the search");
    }, [this, id] {
        if (psMessageError_) { psSay(translateMessage(psMessage_), true); return; }
        QString e;
        if (!psStart(id, e)) psSay(e, true);
    });
}


// ------------------------------------------------------------------ "Continue playing" for every service
//
// The start screen's last played row has the retro games (GameLibrary) and these: the last streams of every Remote
// Play service, kept in QSettings remote/recent as a JSON array, newest first, at most 12. Each knows how to start
// again where it left off: the console, the PC's app, the GeForce NOW game, the Xbox Cloud game's launch page.

namespace {
QJsonArray loadRemoteRecent() {
    return QJsonDocument::fromJson(QSettings().value("remote/recent").toString().toUtf8()).array();
}
}

void PlayerBridge::rememberRemote(const QString& key, const QVariantMap& item) {
    QJsonArray list = loadRemoteRecent(), out;
    QJsonObject o = QJsonObject::fromVariantMap(item);
    // a picture (and a game's name) found before stay when this start has none
    for (const QJsonValue& v : list) {
        const QJsonObject old = v.toObject();
        if (old.value("key").toString() != key) continue;
        if (o.value("image").toString().isEmpty() && !old.value("image").toString().isEmpty()) o.insert("image", old.value("image"));
    }
    o.insert("key", key);
    o.insert("kind", "remote");
    o.insert("at", double(QDateTime::currentMSecsSinceEpoch()));
    out.append(o);
    for (const QJsonValue& v : list)
        if (v.toObject().value("key").toString() != key && out.size() < 12) out.append(v);
    QSettings().setValue("remote/recent", QString::fromUtf8(QJsonDocument(out).toJson(QJsonDocument::Compact)));
    emit remoteRecentChanged();
}

void PlayerBridge::updateRemote(const QString& key, const QVariantMap& fields) {
    QJsonArray list = loadRemoteRecent();
    bool changed = false;
    for (int i = 0; i < list.size(); ++i) {
        QJsonObject o = list.at(i).toObject();
        if (o.value("key").toString() != key) continue;
        for (auto it = fields.begin(); it != fields.end(); ++it)
            if (o.value(it.key()).toVariant() != it.value()) { o.insert(it.key(), QJsonValue::fromVariant(it.value())); changed = true; }
        list[i] = o;
    }
    if (!changed) return;
    QSettings().setValue("remote/recent", QString::fromUtf8(QJsonDocument(list).toJson(QJsonDocument::Compact)));
    emit remoteRecentChanged();
}

QVariantList PlayerBridge::remoteRecent() const {
    QVariantList out;
    for (const QJsonValue& v : loadRemoteRecent()) out << v.toObject().toVariantMap();
    return out;
}

void PlayerBridge::psCloseLoginBrowser() {
    if (psLoginBrowser_ && psLoginBrowser_->state() != QProcess::NotRunning) psLoginBrowser_->terminate();
    if (!(xcBrowser_ && xcBrowser_->state() != QProcess::NotRunning)) veyamux::xcloud::stopListening();
}

// The game list's token from the PSN sign-in kept in VeyAmux's browser profile, without any window (Asobi reads its own
// web view's sign-in the same way): after a sign-in there, and at start when the token is missing.
void PlayerBridge::psTokenFromProfile(bool afterSignIn) {
    if (psCovers() && !afterSignIn) return;
    if (psSsoPending_) return;
    // PSN's own cookie page in VeyAmux's browser, without a window (what PSN says now); the browser's cookie store if
    // that gives nothing in 20 s
    psSsoPending_ = true;
    if (!psPsnBrowser("https://ca.account.sony.com/api/v1/ssocookie", true)) { psSsoPending_ = false; psTokenFromCookieStore(afterSignIn); return; }
    QTimer::singleShot(20000, this, [this, afterSignIn] {
        if (!psSsoPending_) return;
        psSsoPending_ = false;
        psCloseLoginBrowser();
        qInfo("PlayStation: PSN's cookie page gave nothing; trying the browser's cookie store");
        psTokenFromCookieStore(afterSignIn);
    });
}

void PlayerBridge::psTokenFromCookieStore(bool afterSignIn) {
    const std::string profile = (QDir::homePath() + "/.local/share/VeyAmux/xcloud/psn-profile").toStdString();
    std::thread([this, quit = psQuit_, profile, afterSignIn] {
        std::vector<rp::PsnCookie> cookies;
        std::string refresh, e;
        bool ok = rp::psnNpssoFromProfile(profile, cookies, e);
        if (ok) {
            // newest first; a sign-in Sony no longer knows is passed over (its host in the log, never its value)
            ok = false;
            std::string tried;
            for (const auto& c : cookies) {
                std::string ce;
                if (rp::psnGameToken(c.value, refresh, ce)) { ok = true; break; }
                tried += (tried.empty() ? "" : "; ") + c.host + ": " + ce;
            }
            if (!ok) e = std::to_string(cookies.size()) + " kept, " + tried;
        }
        if (quit->load()) return;
        quit->post(this, [this, ok, refresh, e, afterSignIn] {
            if (!ok) {
                if (afterSignIn) qWarning("PlayStation: no game list from the sign-in: %s", e.c_str());
                else qInfo("PlayStation: no game list sign-in kept (%s)", e.c_str());
                return;
            }
            QSettings().setValue("ps/psnGameToken", QString::fromStdString(refresh));
            qInfo("PlayStation: game names and pictures from PlayStation Network are on");
            emit psChanged();
        });
    }).detach();
}

bool PlayerBridge::psCovers() const { return !QSettings().value("ps/psnGameToken").toString().isEmpty(); }

void PlayerBridge::psClosedConsole(const QString& id) {
    const rp::Registered r = loadConsole(id);
    QString titleId;
    for (const auto& c : rp::consoles())
        if (c.id == r.id) {
            titleId = QString::fromStdString(c.runningTitleId);
            if (!c.runningApp.empty())
                updateRemote("ps:" + id, {{"title", QString::fromStdString(c.runningApp)}, {"sub", QString::fromStdString(r.name)}});
        }
    psSay({}, false);
    psGameCard(id, titleId);
}

// The card's game and picture from the account's game list: the title the console runs, or the one played last
// (within the last six hours: the stream's game)
void PlayerBridge::psGameCard(const QString& id, const QString& titleId) {
    std::string refresh = QSettings().value("ps/psnGameToken").toString().toStdString();
    if (refresh.empty()) { qInfo("PlayStation: no game list token for the card"); psTokenFromProfile(false); return; }
    const QString console = QString::fromStdString(loadConsole(id).name);
    std::thread([this, quit = psQuit_, refresh, id, titleId, console]() mutable {
        std::vector<rp::PsnTitle> titles;
        std::string e;
        const bool ok = rp::psnRecentGames(refresh, titles, e);
        if (quit->load()) return;
        quit->post(this, [this, ok, refresh, titles, e, id, titleId, console] {
            if (!ok) { qWarning("PlayStation: the game list failed: %s", e.c_str()); return; }
            QSettings().setValue("ps/psnGameToken", QString::fromStdString(refresh));   // (it may have been replaced)
            const rp::PsnTitle* pick = nullptr;
            for (const auto& t : titles) if (!titleId.isEmpty() && QString::fromStdString(t.titleId) == titleId) pick = &t;
            if (!pick)
                for (const auto& t : titles) {
                    const QDateTime at = QDateTime::fromString(QString::fromStdString(t.lastPlayed), Qt::ISODateWithMs);
                    if (at.isValid() && at.secsTo(QDateTime::currentDateTimeUtc()) < 6 * 3600 && (!pick || t.lastPlayed > pick->lastPlayed)) pick = &t;
                }
            if (!pick) return;
            updateRemote("ps:" + id, {{"title", QString::fromStdString(pick->name)}, {"sub", console},
                                      {"image", QString::fromStdString(pick->image)}});
        });
    }).detach();
}

void PlayerBridge::forgetRemote(const QString& key) {
    QJsonArray out;
    for (const QJsonValue& v : loadRemoteRecent()) if (v.toObject().value("key").toString() != key) out.append(v);
    QSettings().setValue("remote/recent", QString::fromUtf8(QJsonDocument(out).toJson(QJsonDocument::Compact)));
    emit remoteRecentChanged();
}

void PlayerBridge::resumeRemote(const QString& key) {
    QJsonObject it;
    for (const QJsonValue& v : loadRemoteRecent()) if (v.toObject().value("key").toString() == key) it = v.toObject();
    const QString service = it.value("service").toString();
    qInfo("Continue playing: %s on %s", qPrintable(it.value("title").toString()), qPrintable(service));
    if (service == "ps") {
        psConnect(it.value("id").toString());
    } else if (service == "moonlight") {
        mlLoad();
        mlPlay(it.value("host").toString(), it.value("appId").toInt(), it.value("appName").toString());
    } else if (service == "gfn") {
        // once the core is up and the library loaded (gfnLibraryPage), the game is started from it
        gfnResumeApp_ = it.value("appId").toString();
        if (gfnCore_ && gfnCore_->state() != QProcess::NotRunning && gfnState_ == "ready" && !gfnGameData_.isEmpty()) {
            for (int i = 0; i < gfnGameData_.size(); ++i)
                if (gfnGameData_.at(i).value("id").toString() == gfnResumeApp_) { gfnResumeApp_.clear(); gfnPlay(i); return; }
        }
        gfnOpen();
    } else if (service == "xbox") {
        xcAutoSignIn_ = false;
        xcPlayUrl_ = it.value("url").toString();
        xcPlay();
    }
}
