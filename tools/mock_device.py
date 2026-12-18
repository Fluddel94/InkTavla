"""Stand-in for the display's settings server, to try the settings page
(web/) in a browser without the device.

    python tools/mock_device.py [--port 8080]

then open http://localhost:8080/ (or http://localhost:8080/?code=123456
to skip the login; the code is always 123456). Serves web/ as it is (no
embedding) and answers the routes of lib/core/src/core/settings_server.cpp
with made-up data (Marienplatz, Munich, "Heimnetz"). The widgets come from
their widget.json files; a widget's mock.json may hold an example section of
the configuration ("config"), answers to GET requests of the settings page
("answers", path below /api/ -> answer) and its own data (the route widget:
"routes"). Nothing is written anywhere; a saved configuration only lives
until the server stops.

Switches for checks (GET, answer "ok"):
    /_mock/closed      next requests get 401 (page closed)
    /_mock/issues      the next save answers 422 with a problem
    /_mock/blocking    same, with a blocking problem
    /_mock/extra       adds a made-up widget "quote" without a symbol or page
                       of its own (in place 2)
    /_mock/failing     sources in trouble: departures failing, weather without data
    /_mock/tomtom      a TomTom key is saved
    /_mock/reset       back to the start state

"Adresse testen" (POST /api/calendar/test) answers from the address typed
in: one containing "reject", "html", "offline" or "slow" gives that error,
any other one works (12 events); without an address the saved one is
tested (3 events).

TomTom route widget (POST /api/route/places, /api/route/keytest,
/api/route/test) answers with invented routes and places, never TomTom's.
A key typed in containing "reject", "norouting", "nosearch", "quota" or
"offline" gives that error, any other one works; without a typed key the
saved one is used (none at the start: /_mock/tomtom sets one).

DB departures widget: the station search (GET /api/db/stations) looks up
the built-in list, simpler than the display (part of the name or the EVA
number). "Zugang testen" and "Bahnhof prüfen" (POST /api/db/test) answer
like the route widget: a key typed in containing "reject", "quota"
or "offline" gives that error; a station starting with "0" is unknown,
8099999 has no departures, others get a name.

Python standard library only. Used by hand and by Playwright checks; it is
not part of the firmware.
"""

import argparse
import copy
import json
import os
import re
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

from gen_widgets import WIDGETS_DIR, load
from inktavla_config import SECRETS

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
WEB = os.path.join(ROOT, "web")
CODE = "123456"
WIDGETS = load(ROOT)
MOCKS = {}
for w in WIDGETS:
    path = os.path.join(ROOT, WIDGETS_DIR, w["id"], "mock.json")
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            MOCKS[w["id"]] = json.load(f)
ANSWERS = {path: answer for m in MOCKS.values() for path, answer in m.get("answers", {}).items()}


def firmware_version():
    """The version of the real firmware (lib/core/src/core/version.h)."""
    path = os.path.join(os.path.dirname(WEB), "lib", "core", "src", "core", "version.h")
    try:
        with open(path, encoding="utf-8") as f:
            return re.search(r'kFirmwareVersion\[\] = "([^"]+)"', f.read()).group(1)
    except (OSError, AttributeError):
        return "0.0.0-mock"


STARTED = time.time()

CONFIG = {
    "version": 1,
    "language": "de",
    "layout": {"slots": ["mvg", "calendar", "weather"]},
    "display": {"full_refresh_minutes": 360},
    "widgets": {
        w["id"]: MOCKS[w["id"]]["config"] for w in WIDGETS if "config" in MOCKS.get(w["id"], {})},
}

LAYOUT = {
    "widgets": [dict({"id": w["id"], "min": w["min_step"], "band": w["band"]},
                     **({"band_alone": True} if w.get("band_alone") else {}),
                     **({"band_default": False} if w.get("band_default") is False else {}))
                for w in WIDGETS],
    "layouts": [{"steps": ["M", "S", "S"], "wide": "M"}, {"steps": ["L", "L"]}],
    "steps": {"S": 214, "M": 280, "L": 367},
    "screen": {"width": 800, "height": 480, "band": 205, "margin": 20, "gap": 26},
}

LOG = "\n".join([
    "2026-11-21 08:00:01 INFO  core     start 1 since power on, reason power on",
    "2026-11-21 08:00:04 INFO  wifi     connected, -58 dBm",
    "2026-11-21 08:12:30 WARN  mvg      request failed: timeout",
    "2026-11-21 08:13:31 INFO  mvg      ok again",
])

state = {}


def reset():
    state.clear()
    state.update(config=copy.deepcopy(CONFIG), secrets=dict.fromkeys(SECRETS, False), logged_in=False, closed=False,
                 issues=None, extra=False, failing=False, touched=time.time())


reset()


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def send(self, status, body, kind="application/json"):
        data = body if isinstance(body, bytes) else (
            json.dumps(body).encode() if kind == "application/json" else body.encode())
        self.send_response(status)
        self.send_header("Content-Type", kind + ("; charset=utf-8" if "text" in kind or "json" in kind else ""))
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def body(self):
        n = int(self.headers.get("Content-Length") or 0)
        raw = self.rfile.read(n) if n else b""
        try:
            return json.loads(raw or b"null")
        except ValueError:
            return None

    def allowed(self):
        if state["closed"]:
            self.send(401, {"open": False, "lang": state["config"].get("language", "de")})
            return False
        if not state["logged_in"]:
            self.send(401, {"open": True, "lang": state["config"].get("language", "de")})
            return False
        return True

    def closes_in(self):
        return max(0, int(1800 - (time.time() - state["touched"])))

    def do_GET(self):
        url = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(url.query).items()}
        p = url.path
        if p.startswith("/_mock/"):
            what = p[len("/_mock/"):]
            if what == "closed":
                state["closed"] = True
            elif what in ("issues", "blocking"):
                state["issues"] = what
            elif what == "extra":
                state["extra"] = True
                state["config"]["layout"]["slots"] = ["mvg", "quote", "weather"]
            elif what == "tomtom":
                state["secrets"]["tomtom_key"] = True
            elif what == "failing":
                state["failing"] = True
            elif what == "reset":
                reset()
            return self.send(200, "ok", "text/plain")
        if not p.startswith("/api/"):
            name = "index.html" if p in ("/", "") else p.lstrip("/")
            path = os.path.normpath(os.path.join(WEB, name))
            if not path.startswith(os.path.normpath(WEB)) or not os.path.isfile(path):
                return self.send(404, "not found", "text/plain")
            kind = {"html": "text/html", "css": "text/css", "js": "text/javascript"}.get(name.rsplit(".", 1)[-1],
                                                                                      "application/octet-stream")
            with open(path, "rb") as f:
                return self.send(200, f.read(), kind)
        route = p[len("/api/"):]
        if route == "state":
            if not self.allowed():
                return
            s = {"lang": state["config"].get("language", "de"), "closes_in_s": self.closes_in(), "timeout_s": 1800,
                 "config": state["config"], "config_problem": "", "secrets": dict(state["secrets"]),
                 "wifi": {"ssid": "Heimnetz", "rssi": -58, "ip": "192.168.178.42"},
                 "device": {"firmware": firmware_version()}}
            s.update(copy.deepcopy(LAYOUT))
            if state["extra"]:
                s["widgets"].append({"id": "quote", "min": "S", "band": False})
            return self.send(200, s)
        if not self.allowed():
            return
        if route == "ping":
            return self.send(200, {"closes_in_s": self.closes_in()})
        # Looking is no action (like on the display): the time limit stays.
        if route == "system":
            up = int(time.time() - STARTED) + 3 * 86400
            report = {
                "device": {"firmware": firmware_version(), "uptime_s": up, "restart_reason": "power on", "boot": 1,
                           "wifi_connected": True, "rssi": -58, "time_valid": True, "heap_free": 180000,
                           "heap_min_free": 150000, "heap_largest": 90000, "psram_free": 7000000,
                           "psram_size": 8388608},
                "wifi": {"drops": 0, "drops_24h": 0},
                "log": {"warnings": 1, "errors": 0},
                "sources": [
                    {"name": "mvg", "state": "ok", "last_success": int(time.time()) - 60, "duration_ms": 900,
                     "bytes": 21500, "next_fetch": int(time.time()) + 40,
                     "successes": 400, "failures": 1, "fails": 1, "fails_24h": 1,
                     "last_failure": int(time.time()) - 3000, "problem": "timeout"},
                    {"name": "weather", "state": "ok", "last_success": int(time.time()) - 700, "duration_ms": 600,
                     "successes": 30, "failures": 0},
                    {"name": "calendar", "state": "ok" if state["secrets"]["calendar_url"] else "not set up",
                     "last_success": int(time.time()) - 300, "successes": 0, "failures": 0}]}
            if state["failing"]:
                mvg, weather = report["sources"][0], report["sources"][1]
                mvg.update(failures_in_row=3, last_failure=int(time.time()) - 30)
                weather.update(state="no data", last_success=0)
            return self.send(200, report)
        if route == "log":
            return self.send(200, LOG, "text/plain")
        state["touched"] = time.time()
        if route in ANSWERS:
            time.sleep(0.4)  # the display takes its time, the page shows that it waits
            return self.send(200, ANSWERS[route])
        if route == "db/stations":
            return self.send(200, db_stations(q.get("q", "")))
        if route == "mvg/station":
            return self.send(200, {"id": q.get("id", ""), "name": "Haltestelle " + q.get("id", "")})
        if route == "wifi/scan":
            time.sleep(0.5)
            return self.send(200, [{"ssid": "Heimnetz", "rssi": -58, "secure": True},
                                   {"ssid": "Gast", "rssi": -77, "secure": False}])
        if route == "wifi/status":
            return self.send(200, {"state": "failed"})
        if route == "config/download":
            return self.send(200, state["config"])
        if route == "update/check":
            return self.send(200, {"status": "up_to_date", "installed": "0.4.0-dev", "latest": "0.3.0"})
        if route == "update/status":
            return self.send(200, {"state": "idle"})
        return self.send(404, {"error": "unknown route"})

    def do_POST(self):
        p = urlparse(self.path).path
        body = self.body()
        if p == "/api/login":
            if state["closed"]:
                return self.send(401, {"open": False})
            if isinstance(body, dict) and str(body.get("code", "")).replace(" ", "") == CODE:
                state["logged_in"] = True
                state["touched"] = time.time()
                return self.send(200, {"ok": True})
            return self.send(403, {"error": "wrong code"})
        if not self.allowed():
            return
        if p == "/api/close":
            state["closed"] = True
            return self.send(200, {"ok": True})
        state["touched"] = time.time()
        if p == "/api/config":
            if state["issues"] and not (body or {}).get("force"):
                blocking = state["issues"] == "blocking"
                state["issues"] = None
                return self.send(422, {"issues": [{"path": "widgets.mvg.sections", "blocking": blocking,
                                                   "message": "section 2 has no lines"}]})
            state["config"] = body.get("config", state["config"])
            for name, value in (body.get("secrets") or {}).items():
                if name in state["secrets"]:
                    state["secrets"][name] = value is not None
            return self.send(200, {"ok": True})
        if p in ("/api/restart", "/api/reset"):
            if p == "/api/reset":
                state["config"] = copy.deepcopy(CONFIG)
            return self.send(200, {"ok": True})
        if p == "/api/wifi":
            return self.send(200, {"ok": True})
        if p == "/api/calendar/test":
            url = (body or {}).get("url") or ""
            time.sleep(0.8)
            if not url:
                answer = {"ok": True, "events": 3, "days": 7} if state["secrets"]["calendar_url"] else {"ok": False, "error": "no_address"}
            elif not url.lower().startswith(("https://", "webcal://")):
                answer = {"ok": False, "error": "invalid"}
            else:
                error = next((e for w, e in (("reject", "address"), ("html", "not_ical"), ("offline", "network"),
                                             ("slow", "timeout")) if w in url), None)
                answer = {"ok": False, "error": error} if error else {"ok": True, "events": 12, "days": 7}
            return self.send(200, answer)
        if p == "/api/db/test":
            return self.send(200, db_answer(body or {}))
        if p.startswith("/api/route/"):
            return self.send(200, route_answer(p[len("/api/route/"):], body or {}))
        if p == "/api/update/install":
            return self.send(200, {"ok": True})
        if p == "/api/firmware":
            self.rfile.read(int(self.headers.get("Content-Length") or 0))
            return self.send(400, {"error": "not an InkTavla firmware"})
        return self.send(404, {"error": "unknown route"})


def mock_shape(corners, step=600):
    """Points about every step metres along the corners: [x, y, along]."""
    out, along = [], 0.0
    for (x0, y0), (x1, y1) in zip(corners, corners[1:]):
        n = max(1, int(((x1 - x0) ** 2 + (y1 - y0) ** 2) ** 0.5 / step))
        for i in range(n):
            x, y = x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n
            if out:
                along += ((x - out[-1][0]) ** 2 + (y - out[-1][1]) ** 2) ** 0.5
            out.append([round(x), round(y), round(along)])
    x, y = corners[-1]
    along += ((x - out[-1][0]) ** 2 + (y - out[-1][1]) ** 2) ** 0.5
    out.append([x, y, round(along)])
    return out


def db_stations(query):
    """The station search of the DB widget, simplified: part of the name or
    the EVA number, in the built-in list (station_list.cpp)."""
    path = os.path.join(ROOT, WIDGETS_DIR, "db", "station_list.cpp")
    with open(path, encoding="utf-8") as f:
        lines = [m.split(";", 2) for m in re.findall(r'^    "(.*)\\n"', f.read(), re.M)]
    query = query.strip().casefold()
    hits = [l for l in lines if query == l[0] or (len(query) >= 2 and query in l[2].casefold())]
    return [{"eva": eva, "name": name} for eva, _, name in sorted(hits, key=lambda l: (l[1] if l[1].isdigit() else "9", len(l[2])))[:10]]


def db_answer(body):
    """"Zugang testen" and "Bahnhof prüfen" of the DB widget (made up, see the top)."""
    key = body.get("key") or ""
    if not key and not state["secrets"]["db_api_key"]:
        return {"ok": False, "error": "no_key"}
    if not (body.get("client_id") or "").strip():
        return {"ok": False, "error": "no_client"}
    time.sleep(0.6)
    error = next((e for w, e in (("reject", "access"), ("quota", "quota"), ("offline", "network")) if w in key),
                 None)
    if error:
        return {"ok": False, "error": error}
    station = body.get("station") or ""
    if station.startswith("0"):
        return {"ok": False, "error": "station"}
    names = {"8000105": "Frankfurt(Main)Hbf", "8000261": "München Hbf", "8099999": ""}
    return {"ok": True, "station": names.get(station or "8000105", "Talheim Hbf")}


def route_answer(what, body):
    """Answers of the route widget (made up, see the top)."""
    key = body.get("key") or ""
    if not key and not state["secrets"]["tomtom_key"]:
        return {"ok": False, "error": "no_key"}
    time.sleep(0.6)
    error = next((e for w, e in (("reject", "key"), ("quota", "quota"), ("offline", "network")) if w in key),
                 None)
    if what == "keytest":
        routing = "key" if "norouting" in key else error or "ok"
        search = "key" if "nosearch" in key else error or "ok"
        if routing == search == "ok":
            return {"ok": True}
        return {"ok": False, "routing": routing, "search": search}
    if what == "places":
        if error or "nosearch" in key:
            return {"ok": False, "error": error or "key"}
        q = (body.get("q") or "").strip()
        return [{"name": q[:1].upper() + q[1:], "region": "Altstadt, München", "lat": 48.13743, "lon": 11.57549},
                {"name": q[:1].upper() + q[1:] + " 1", "region": "Schwabing, München", "lat": 48.16123, "lon": 11.58607},
                {"name": "Flughafen München", "region": "Freising", "lat": 48.35378, "lon": 11.78609}]
    if what == "test":
        if error or "norouting" in key:
            return {"ok": False, "error": error or "key"}
        try:
            [float(body[k].replace(",", ".")) for k in ("from_lat", "from_lon", "to_lat", "to_lon")]
        except (KeyError, ValueError, AttributeError):
            return {"ok": False, "error": "no_places"}
        n = 1 + int(body.get("alternatives") or 2)
        routes = []
        # Invented routes (route/mock.json), start (0, 0), goal 24 km east and 9 km north.
        for r in MOCKS["route"]["routes"][:n]:
            shape = mock_shape(r["corners"])
            routes.append({"name": r["name"], "travel_s": r["travel_s"], "delay_s": r["delay_s"],
                           "no_traffic_s": r["no_traffic_s"], "length_m": shape[-1][2], "shape": shape,
                           "jams": [list(j) for j in r["jams"]]})
        return {"ok": True, "routes": routes}
    return {"ok": False, "error": "network"}


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--port", type=int, default=8080)
    args = parser.parse_args()
    print("Settings page: http://localhost:%d/?code=%s" % (args.port, CODE))
    ThreadingHTTPServer(("127.0.0.1", args.port), Handler).serve_forever()


if __name__ == "__main__":
    main()
