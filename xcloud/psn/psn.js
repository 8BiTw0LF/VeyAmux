// VeyAmux: the PlayStation Network sign-in ends on remoteplay.dl.playstation.net/remoteplay/redirect?code=...; this
// hands that address, and then the sign-in's NPSSO cookie (ca.account.sony.com/api/v1/ssocookie, for the game list), to VeyAmux over its local WebSocket (port and token from config.js, written per sign-in), which
// asks PSN for the account ID with it and closes the window. The address is sent only to 127.0.0.1, never logged.
(() => {
    "use strict";
    const cfg = window.__veyamux;
    try { delete window.__veyamux; } catch (e) {}
    if (!cfg || !cfg.psn) return;
    const sso = location.pathname.startsWith("/api/v1/ssocookie");
    // (VeyAmux reads these from the browser's log: where the sign-in is, never its codes)
    console.info("veyamux: on " + location.host + location.pathname);
    if (!sso && !/[?&]code=/.test(location.search)) return;
    // the page's Content-Security-Policy is taken off by rules.json; a page loaded before the browser applied the
    // rules still has it: loaded once more (counted per sign-in)
    document.addEventListener("securitypolicyviolation", (e) => {
        if (!String(e.blockedURI || "").startsWith("ws://127.0.0.1")) return;
        const key = "veyamux.psnReload." + cfg.token;
        let n = 0;
        try { n = Number(sessionStorage.getItem(key) || 0); sessionStorage.setItem(key, String(n + 1)); } catch (x) {}
        if (n < 3) setTimeout(() => location.reload(), 500 * (n + 1));
    });
    let tries = 0;
    const send = () => {
        const ws = new WebSocket("ws://127.0.0.1:" + cfg.port + "/" + cfg.token);
        ws.onopen = () => {
            if (!sso) {
                ws.send(JSON.stringify({psnRedirect: location.href}));
                // then the sign-in's cookie for the game list (names and pictures in "Continue playing")
                setTimeout(() => { location.href = "https://ca.account.sony.com/api/v1/ssocookie"; }, 300);
                return;
            }
            const read = () => {
                let npsso = "";
                // (the JSON as the page shows it; Chromium's JSON viewer may add its own text around it)
                const raw = (document.querySelector("pre") || document.body || {}).innerText || "";
                const m = /"npsso"\s*:\s*"([^"]+)"/.exec(raw);
                if (m) npsso = m[1];
                if (!npsso) console.info("veyamux: no npsso on the cookie page (" + raw.length + " characters)");
                ws.send(JSON.stringify({psnNpsso: npsso}));
            };
            if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", read, {once: true}); else read();
        };
        ws.onerror = () => { if (++tries < 20) setTimeout(send, 1000); };
    };
    send();
})();
