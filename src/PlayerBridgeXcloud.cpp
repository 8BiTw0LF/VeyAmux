// VeyAmux for Linux: the Qt side of Xbox Cloud: ungoogled-chromium (BrowserAddon.h) with Better xCloud and VeyAmux's
// bridge (xcloud/extension), headless, its tab as the source "xc:<token>" (Xcloud.h). The browser keeps its own profile
// (the Microsoft sign-in) under ~/.local/share/VeyAmux/xcloud/profile; VeyAmux keeps nothing of the account.
#include "PlayerBridge.h"
#include "BrowserAddon.h"
#include "Xcloud.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QScreen>
#include <QSettings>

#include <thread>

namespace {
QString xcDir() { return QDir::homePath() + "/.local/share/VeyAmux/xcloud"; }
constexpr const char* kPlayUrl = "https://www.xbox.com/play";
}

void PlayerBridge::xcSet(const QString& state, const QString& message) {
    xcState_ = state;
    xcMessage_ = message;
    emit xcChanged();
}

void PlayerBridge::xcOpen() {
    if (xcState_ == "installing" || xcState_ == "signIn") return;
    xcSet(browseraddon::chromePath().isEmpty() ? "missing" : "ready", xcMessage_);
}

void PlayerBridge::xcInstall() {
    if (xcState_ == "installing") return;
    xcProgress_ = 0;
    xcSet("installing");
    std::thread([this, quit = psQuit_] {
        const auto r = browseraddon::install([this, quit](int p) {
            if (!quit->load()) quit->post(this, [this, p] { xcProgress_ = p; emit xcChanged(); });
        });
        if (quit->load()) return;
        quit->post(this, [this, r] { xcSet(r.ok ? "ready" : "missing", r.ok ? QString() : translateMessage(r.message)); });
    }).detach();
}

// The extension, written out fresh for every start: Better xCloud, the bridge, and config.js with this start's port and
// token (port 0: the bridge stays off, for the visible sign-in window)
bool PlayerBridge::xcWriteExtension(int port, const QString& token, QString& dir) {
    dir = xcDir() + "/extension";
    QDir(dir).removeRecursively();
    QDir().mkpath(dir);
    for (const auto& [from, to] : {std::pair<QString, QString>{":/xcloud/extension/manifest.json", "manifest.json"},
                                   {":/xcloud/extension/veyamux.js", "veyamux.js"},
                                   {":/third_party/better-xcloud/better-xcloud.user.js", "better-xcloud.user.js"}})
        if (!QFile::copy(from, dir + "/" + to)) return false;
    QFile cfg(dir + "/config.js");
    if (!cfg.open(QIODevice::WriteOnly)) return false;
    QByteArray js = "window.BX_FLAGS = {CheckForUpdate: false};\n";
    if (port > 0) {
        js += "window.__veyamux = {port: " + QByteArray::number(port) + ", token: \"" + token.toLatin1() + "\", width: 1920, height: 1080};\n";
        // headless Chromium names itself HeadlessChrome in the client hints: the page sees a plain Chromium
        js += "(() => { try { const d = navigator.userAgentData; if (!d || !d.brands.some(b => /Headless/.test(b.brand))) return;\n"
              "  const brands = d.brands.map(b => ({brand: b.brand.replace('HeadlessChrome', 'Chromium'), version: b.version}));\n"
              "  const fake = {brands, mobile: false, platform: d.platform, getHighEntropyValues: (h) => d.getHighEntropyValues(h).then(v => Object.assign(v, {brands})),\n"
              "                toJSON: () => ({brands, mobile: false, platform: d.platform})};\n"
              "  Object.defineProperty(Navigator.prototype, 'userAgentData', {get: () => fake, configurable: true}); } catch (e) {} })();\n";
    }
    cfg.write(js);
    return true;
}

QStringList PlayerBridge::xcCommonArgs() const {
    // (VEYAMUX_XCLOUD_ARGS: more arguments for the browser, e.g. --no-sandbox in a test container running as root)
    return QProcess::splitCommand(qEnvironmentVariable("VEYAMUX_XCLOUD_ARGS")) + QStringList{"--user-data-dir=" + xcDir() + "/profile", "--no-first-run", "--no-default-browser-check",
            "--disable-features=DisableLoadExtensionCommandLineSwitch", "--autoplay-policy=no-user-gesture-required",
            "--password-store=basic"};
}

void PlayerBridge::xcStopBrowser() {
    if (!xcBrowser_) return;
    xcStopping_ = true;
    xcBrowser_->terminate();
    if (!xcBrowser_->waitForFinished(3000)) xcBrowser_->kill();
    xcStopping_ = false;
}

void PlayerBridge::xcSignIn() {
    const QString chrome = browseraddon::chromePath();
    if (chrome.isEmpty()) { xcSet("missing"); return; }
    if (engine_.isOpen() && veyamux::CaptureSource::isXcloud(curDevice_.toStdString())) closeMedia();
    xcStopBrowser();
    QString ext;
    if (!xcWriteExtension(0, {}, ext)) { xcSet("ready", L("Could not prepare the browser", "Kunne ikke gøre browseren klar")); return; }
    if (!xcBrowser_) {
        xcBrowser_ = new QProcess(this);
        xcBrowser_->setProcessChannelMode(QProcess::ForwardedErrorChannel);
        connect(xcBrowser_, &QProcess::finished, this, [this](int, QProcess::ExitStatus) {
            if (xcState_ == "signIn") xcSet("ready");
            else if (!xcStopping_) veyamux::xcloud::browserExited("Xbox Cloud's browser closed");
        });
    }
    xcBrowser_->start(chrome, xcCommonArgs() + QStringList{"--load-extension=" + ext, "--app=" + QString(kPlayUrl)});
    xcSet("signIn");
}

void PlayerBridge::xcPlay() {
    const QString chrome = browseraddon::chromePath();
    if (chrome.isEmpty()) { xcSet("missing"); return; }
    if (engine_.isOpen()) closeMedia();   // (its closing would otherwise stop the browser started below)
    xcStopBrowser();
    int port = 0;
    std::string token, err;
    if (!veyamux::xcloud::listen(port, token, err)) { xcSet("ready", translateMessage(QString::fromStdString(err))); return; }
    QString ext;
    if (!xcWriteExtension(port, QString::fromStdString(token), ext)) { xcSet("ready", L("Could not prepare the browser", "Kunne ikke gøre browseren klar")); return; }
    if (!xcBrowser_) {
        xcBrowser_ = new QProcess(this);
        xcBrowser_->setProcessChannelMode(QProcess::ForwardedErrorChannel);
        connect(xcBrowser_, &QProcess::finished, this, [this](int, QProcess::ExitStatus) {
            if (xcState_ == "signIn") xcSet("ready");
            else if (!xcStopping_) veyamux::xcloud::browserExited("Xbox Cloud's browser closed");
        });
    }
    // headless (nothing on screen), sound muted (the bridge sends the game's sound to VeyAmux), a 1920x1080 page, and
    // the tab capture accepted without a dialog; never throttled although nothing shows it
    const QStringList args = xcCommonArgs() + QStringList{
        "--headless=new", "--mute-audio", "--auto-accept-this-tab-capture", "--window-size=1920,1080", "--screen-info={0,0 2560x1440}",
        "--load-extension=" + ext, "--disable-background-timer-throttling", "--disable-renderer-backgrounding",
        "--disable-backgrounding-occluded-windows",
        "--user-agent=Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/154.0.0.0 Safari/537.36",
        "--app=" + QString(kPlayUrl)};
    xcBrowser_->start(chrome, args);
    if (!xcBrowser_->waitForStarted(5000)) { xcSet("ready", L("The browser could not start", "Browseren kunne ikke starte")); return; }
    if (portal_) portal_->closeSession();
    xcSet("ready");
    if (!startCapture("xc:" + QString::fromStdString(token), veyamux::CaptureMode{}, QStringLiteral("@ps"))) {
        xcStopBrowser();
        xcSet("ready", status_);
    }
}
