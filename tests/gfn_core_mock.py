#!/usr/bin/env python3
# A pretend OpenNOW core (protocol 6, newline-delimited JSON on stdin/stdout) for testing VeyAmux's GeForce NOW flow
# without NVIDIA: a signed-in account, one game, inspect, a free-tier session that asks for one ad, the ad reports
# (logged to stderr), the queue, then a ready seat and streamer.prepare. Used with VEYAMUX_OPENNOW_DIR pointing at a
# folder with this file as "opennow-core" and VEYAMUX_TEST_GFN_NO_STREAMER=1.   env GFN_MOCK_AD_URL: the ad's video
import json, os, sys, time
AD = os.environ.get("GFN_MOCK_AD_URL", "https://127.0.0.1:8443/ad.mp4")
state = {"polls": 0, "adDone": False}
def session():
    s = {"sessionId": "mock-session", "streamingBaseUrl": "https://example.invalid/", "status": 1, "queuePosition": 3}
    if not state["adDone"]:
        s["adState"] = {"isAdsRequired": True, "sessionAdsRequired": True, "isQueuePaused": True,
                        "sessionAds": [{"adId": "ad-1", "adMediaFiles": [{"mediaFileUrl": AD}], "title": "Test ad"}]}
    elif state["polls"] >= 2:
        s["status"] = 2
        s["queuePosition"] = 0
    return s
def reply(i, result):
    sys.stdout.write(json.dumps({"type": "response", "id": i, "ok": True, "result": result}) + "\n"); sys.stdout.flush()
for line in sys.stdin:
    m = json.loads(line); i, meth, p = m["id"], m["method"], m.get("params", {})
    if meth == "core.hello": reply(i, {"protocolVersion": 6})
    elif meth == "auth.session.get": reply(i, {"session": {"user": {"displayName": "Mock User"}}})
    elif meth == "catalog.library.list":
        reply(i, {"games": [{"id": "app-1", "title": "Mock Game", "selectedVariantIndex": 0, "variants": [{"id": "var-1", "store": "Steam", "inLibrary": True}]}]})
    elif meth == "catalog.launch.inspect": reply(i, {"decision": {"status": "ready"}, "scope": {"generation": 1}})
    elif meth == "session.create": reply(i, {"session": session()})
    elif meth == "session.poll":
        if state["adDone"]: state["polls"] += 1
        reply(i, {"session": session()})
    elif meth == "session.ad.report":
        print("mock-core: ad", p.get("action"), p.get("adId"), "watched", p.get("watchedTimeInMs"), file=sys.stderr, flush=True)
        if p.get("action") == "finish": state["adDone"] = True
        reply(i, {"session": session()})
    elif meth == "streamer.prepare":
        print("mock-core: streamer.prepare", file=sys.stderr, flush=True)
        reply(i, {"context": {"settings": {"width": 1280, "height": 720, "fps": 60}}, "session": session()})
    elif meth == "session.stop":
        print("mock-core: session.stop", file=sys.stderr, flush=True); reply(i, {})
    else: reply(i, {})
