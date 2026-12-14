// Route widget on the settings page: search over TomTom (through the display,
// which adds the key), "Route testen" with the map and the time window.
// The key never comes back from the display.

const DAY_KEYS = ["mon", "tue", "wed", "thu", "fri", "sat", "sun"];
const DAY_PRESETS = [["mon-fri", "MonFri"], ["mon-sat", "MonSat"], ["daily", "Daily"], ["sat-sun", "Weekend"],
  ["own", "Own"]];
const DEFAULT_WINDOW = { days: "mon-fri", from: "06:00", to: "09:30" };
const tr = (key, vars) => t("route." + key, vars);
const $r = (id) => $("route-" + id);
let previewData = null;  // the last test answer, drawn again when "north up" changes

// Members every request to the display gets: the key typed in (else the
// display takes the saved one) and the language.
function request(w, extra) {
  const r = Object.assign({ lang }, extra);
  if (w.secretChange) r.key = w.secretChange;
  return r;
}
const error = (e) => tr(TEXTS.de["route.routeErr_" + e] ? "routeErr_" + e : "routeErr_network");
const message = (id, text, ok) => say($r(id), text, ok);

// Time window: "always", or days and hours. Days are a range like the
// configuration knows them ("mon-fri", also "sat-sun"); "bis 00:00" is
// midnight (24:00).
function windowOf() {
  if ($r("always").checked) return "always";
  let days = $r("days").value;
  if (days === "own") {
    const a = $r("dayFrom").value, b = $r("dayTo").value;
    days = a === b ? a : a + "-" + b;
  }
  const to = $r("timeTo").value === "00:00" ? "24:00" : $r("timeTo").value;
  return { days, from: $r("timeFrom").value, to };
}
const clockMin = (s) => { const m = /^(\d\d):(\d\d)$/.exec(s || ""); return m ? Number(m[1]) * 60 + Number(m[2]) : -1; };
function windowDays(days) {
  if (days === "daily") return 7;
  const [a, b] = days.split("-").map((d) => DAY_KEYS.indexOf(d));
  return b === undefined ? 1 : ((b - a + 7) % 7) + 1;
}
// Requests a month: like the display, every 2 minutes in the window, every
// 3 if it is always or longer than 20 hours a day (widgets/route/config.cpp),
// and one without traffic after each window.
function requests(w) {
  const perMonth = 365.25 / 12;
  if (w === "always") return perMonth * 1440 / 3;
  const minutes = clockMin(w.to) - clockMin(w.from);
  if (minutes <= 0) return null;
  const every = minutes > 20 * 60 ? 3 : 2;
  return { every, count: windowDays(w.days) * perMonth / 7 * (minutes / every + 1) };
}
function showWindow() {
  const always = $r("always").checked;
  $r("windowBox").hidden = always;
  $r("daysOwn").hidden = $r("days").value !== "own";
  const w = windowOf();
  const r = requests(w);
  const round = (n) => Math.max(100, Math.round(n / 100) * 100).toLocaleString(lang === "en" ? "en-GB" : "de-DE");
  $r("windowError").hidden = true;
  if (always) $r("requests").textContent = tr("routeRequestsAlways", { count: round(r) });
  else if (!r) $r("requests").textContent = "";
  else $r("requests").textContent = tr("routeRequests", { n: r.every, count: round(r.count) });
}

// The preview: the column of the display in black and white (step L), with
// the map turned like on the display (start left, goal right, or north up).
const SVGNS = "http://www.w3.org/2000/svg";
function svg(tag, attrs) {
  const e = document.createElementNS(SVGNS, tag);
  for (const [k, v] of Object.entries(attrs || {})) e.setAttribute(k, v);
  return e;
}
const mins = (s) => Math.round(s / 60);
function routeMap(w, routes, width, height) {
  const main = routes[0].shape;
  const end = main[main.length - 1];
  const a = w.input("north_up").checked ? 0 : -Math.atan2(end[1], end[0]);
  const turn = (p) => [p[0] * Math.cos(a) - p[1] * Math.sin(a), -(p[0] * Math.sin(a) + p[1] * Math.cos(a))];
  const all = routes.flatMap((r) => r.shape.map(turn));
  const xs = all.map((p) => p[0]), ys = all.map((p) => p[1]);
  const pad = 10, minX = Math.min(...xs), minY = Math.min(...ys);
  const spanX = Math.max(1, Math.max(...xs) - minX), spanY = Math.max(1, Math.max(...ys) - minY);
  const k = Math.min((width - 2 * pad) / spanX, (height - 2 * pad) / spanY);
  const ox = (width - spanX * k) / 2, oy = (height - spanY * k) / 2;
  const xy = (p) => { const q = turn(p); return [ox + (q[0] - minX) * k, oy + (q[1] - minY) * k]; };
  // On the screen, rounded like on the display (Chaikin, 3 passes: each
  // segment becomes its points at 1/4 and 3/4, the ends stay); the third
  // value is the distance along the route, for the jams.
  const smooth = (shape) => {
    let pts = shape.map((p) => [...xy(p), p[2]]);
    for (let n = 0; n < 3 && pts.length >= 3; n++) {
      const next = [pts[0]];
      for (let i = 1; i < pts.length; i++) {
        const a = pts[i - 1], b = pts[i];
        for (const f of [0.25, 0.75]) next.push(a.map((v, j) => v + f * (b[j] - v)));
      }
      next.push(pts[pts.length - 1]);
      pts = next;
    }
    return pts;
  };
  const line = (pts) => pts.map((p) => p[0].toFixed(1) + "," + p[1].toFixed(1)).join(" ");
  // The part of a line between two distances, the ends interpolated.
  const part = (pts, f, tEnd) => {
    const out = [];
    for (let i = 1; i < pts.length; i++) {
      const a = pts[i - 1], b = pts[i];
      if (b[2] < f || a[2] > tEnd) continue;
      const at = (d) => { const u = b[2] > a[2] ? (d - a[2]) / (b[2] - a[2]) : 0; return [a[0] + u * (b[0] - a[0]), a[1] + u * (b[1] - a[1])]; };
      if (!out.length) out.push(at(Math.max(f, a[2])));
      out.push(at(Math.min(tEnd, b[2])));
    }
    return out;
  };
  const mainPts = smooth(main);
  const alts = routes.slice(1).map((r) => smooth(r.shape));
  const s = svg("svg", { viewBox: "0 0 " + width + " " + height, width, height, class: "map" });
  alts.forEach((pts) => s.append(svg("polyline", { points: line(pts), class: "alt" })));
  s.append(svg("polyline", { points: line(mainPts), class: "main" }));
  for (const [f, tEnd, full] of routes[0].jams) {
    const pts = part(mainPts, f, tEnd);
    if (pts.length < 2) continue;
    s.append(svg("polyline", { points: line(pts), class: full ? "jam" : "jam hollow-o" }));
    if (!full) s.append(svg("polyline", { points: line(pts), class: "jam hollow-i" }));
  }
  // Marks of the alternatives as on the display: the point farthest from all
  // other lines, the ends and the marks before it, so a number never sits
  // where routes share their way or split.
  const distance = (p, pts) => Math.min(...pts.slice(1).map((b, i) => {
    const a = pts[i], dx = b[0] - a[0], dy = b[1] - a[1];
    const t = Math.max(0, Math.min(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / (dx * dx + dy * dy || 1)));
    return Math.hypot(p[0] - a[0] - t * dx, p[1] - a[1] - t * dy);
  }));
  const placed = [mainPts[0], mainPts[mainPts.length - 1]];
  alts.forEach((pts, i) => {
    let best = null, score = -1;
    for (let j = 1; j < pts.length; j++) {
      const a = pts[j - 1], b = pts[j], len = Math.hypot(b[0] - a[0], b[1] - a[1]);
      for (let d = 0; d < len; d += 2) {
        const q = [a[0] + (b[0] - a[0]) * d / len, a[1] + (b[1] - a[1]) * d / len];
        if (q[0] < 8 || q[0] > width - 8 || q[1] < 8 || q[1] > height - 8) continue;
        let far = Math.min(distance(q, mainPts), ...placed.map((o) => Math.hypot(q[0] - o[0], q[1] - o[1]) - 7));
        for (const other of alts) if (other !== pts && far > score) far = Math.min(far, distance(q, other));
        if (far > score) { score = far; best = q; }
      }
    }
    if (!best) return;
    placed.push(best);
    const [x, y] = best;
    s.append(svg("circle", { cx: x, cy: y, r: 7, class: "mark" }));
    const n = svg("text", { x, y: y + 3.5, class: "markn" });
    n.textContent = String(i + 1);
    s.append(n);
  });
  const [sx, sy] = mainPts[0], [gx, gy] = mainPts[mainPts.length - 1];
  s.append(svg("circle", { cx: sx, cy: sy, r: 4.5, class: "start" }));
  s.append(svg("rect", { x: gx - 4.5, y: gy - 4.5, width: 9, height: 9, class: "goal" }));
  return s;
}
function renderPreview(w, routes, at) {
  previewData = [routes, at];
  const box = $r("preview");
  const main = routes[0];
  const jam = (r) => (mins(r.delay_s) > 0 ? tr("jamText", { n: Math.min(99, mins(r.delay_s)) }) : "");
  const arrival = hhmm(new Date(at.getTime() + main.travel_s * 1000));
  const left = el("div", { class: "lead" },
    el("b", {}, main.name || "–"),
    el("span", { class: "big" }, mins(main.travel_s) + " min"),
    jam(main) ? el("span", { class: "badge" }, jam(main)) : "",
    el("span", {}, tr("arrivalText", { t: arrival })));
  const rows = routes.slice(1).map((r, i) => el("div", { class: "altrow" },
    el("i", {}, String(i + 1)), el("span", {}, r.name || "–"), el("span", {}, mins(r.travel_s) + " min"),
    el("span", {}, jam(r) ? "(" + jam(r) + ")" : "")));
  const title = w.input("title").value.trim() || t(w.fields.find((f) => f.key === "title").default);
  const screen = el("div", { class: "eink", "aria-label": tr("routePreviewTitle") },
    el("div", { class: "etitle" }, el("span", {}, title.toLocaleUpperCase(lang === "en" ? "en" : "de")), el("small", {}, "© TomTom")),
    el("div", { class: "top" }, left, el("div", { class: "mapbox" }, routeMap(w, routes, 210, rows.length ? 120 : 170))),
    rows.length ? el("div", { class: "alts" }, el("div", { class: "ahead" }, tr("routeAltTitle")), rows) : "");
  box.replaceChildren(screen, el("p", { class: "hint" }, tr("routeTestNote", {
    km: (main.length_m / 1000).toLocaleString(lang === "en" ? "en-GB" : "de-DE", { maximumFractionDigits: 1 }),
    free: mins(main.no_traffic_s), time: hhmm(at) })));
  box.hidden = false;
}

// "Route testen": one request with the places of the form; the display
// sends the routes back without keeping them (TomTom terms, clause 11.4).
async function test(w, b) {
  if (b.classList.contains("busy")) return;
  const from = w.coords("from"), to = w.coords("to");
  message("testResult", "");
  $r("preview").hidden = true;
  if (!from || !to) return message("testResult", error("no_places"));
  if (!w.hasSecret()) return message("testResult", error("no_key"));
  busy(b, true);
  try {
    const r = await api("api/route/test", { method: "POST", signal: AbortSignal.timeout(45000), json: request(w, {
      from_lat: String(from.lat), from_lon: String(from.lon), to_lat: String(to.lat), to_lon: String(to.lon),
      alternatives: segValue(w.input("alternatives")) || "2" }) });
    if (!r.ok || !r.routes || !r.routes.length) return message("testResult", error(r.error || "places"));
    renderPreview(w, r.routes, new Date());
  } catch (e) {
    if (!(e instanceof HttpError && e.status === 401)) message("testResult", t("testNoAnswer"));
  } finally {
    busy(b, false);
  }
}

const parts = {
  test: (w) => {
    const b = el("button", { id: "route-test", type: "button", "data-t": "route.routeTest", onclick: () => test(w, b) });
    return [el("span", { class: "label sep", "data-t": "route.routePreviewTitle" }),
      el("p", { class: "hint", "data-t": "route.routeTestHint" }),
      el("div", { class: "actions" }, b),
      el("p", { id: "route-testResult", role: "status", hidden: true }),
      el("div", { id: "route-preview", hidden: true })];
  },
  window: () => {
    const field = (id, label, control) => el("div", {}, el("label", { for: "route-" + id, "data-t": "route." + label }), control);
    const select = (id) => el("select", { id: "route-" + id });
    const time = (id) => el("input", { id: "route-" + id, type: "time", step: 300 });
    const box = el("div", { id: "route-windowBox" },
      el("label", { for: "route-days", "data-t": "route.routeDays" }), select("days"),
      el("div", { class: "row", id: "route-daysOwn", hidden: true },
        field("dayFrom", "routeDayFrom", select("dayFrom")), field("dayTo", "routeDayTo", select("dayTo"))),
      el("div", { class: "row" },
        field("timeFrom", "routeTimeFrom", time("timeFrom")), field("timeTo", "routeTimeTo", time("timeTo"))));
    const out = [el("div", { class: "sw" }, el("label", { for: "route-always", "data-t": "route.routeAlways" }),
      el("input", { id: "route-always", type: "checkbox", role: "switch" })),
    box, el("p", { id: "route-windowError", class: "err", hidden: true, "data-err": "" }),
    el("p", { class: "hint", id: "route-requests" })];
    for (const e of out) {
      e.addEventListener("change", showWindow);
      e.addEventListener("input", showWindow);
    }
    return out;
  },
};

return {
  part: (name, w) => parts[name](w),
  init(w) {
    w.input("north_up").addEventListener("change", () => {
      if (previewData && !$r("preview").hidden) renderPreview(w, ...previewData);
    });
  },
  fill(c) {
    message("testResult", "");
    $r("preview").hidden = true;
    const w = c.window === "always" ? null : Object.assign({}, DEFAULT_WINDOW, typeof c.window === "object" ? c.window : {});
    $r("always").checked = !w;
    const win = w || DEFAULT_WINDOW;
    const preset = DAY_PRESETS.some(([v]) => v === win.days) ? win.days : "own";
    $r("days").replaceChildren(...DAY_PRESETS.map(([v, key]) => el("option", { value: v, selected: v === preset }, tr("routeDays" + key))));
    const [a, b] = String(win.days).split("-");
    const dayOptions = (sel) => DAY_KEYS.map((d, i) => el("option", { value: d, selected: d === sel },
      new Date(2026, 10, 30 + i).toLocaleDateString(lang === "en" ? "en-GB" : "de-DE", { weekday: "long" })));
    const own = preset === "own" ? [a, b || a] : ["mon", "fri"];
    $r("dayFrom").replaceChildren(...dayOptions(DAY_KEYS.includes(own[0]) ? own[0] : "mon"));
    $r("dayTo").replaceChildren(...dayOptions(DAY_KEYS.includes(own[1]) ? own[1] : "fri"));
    $r("timeFrom").value = win.from;
    $r("timeTo").value = win.to === "24:00" ? "00:00" : win.to;
    showWindow();
  },
  collect(k, errors) {
    const win = windowOf();
    if (win !== "always" && !(clockMin(win.from) >= 0 && clockMin(win.to) > clockMin(win.from))) {
      errors.push(["route-windowError", tr("routeWindowBad")]);
    }
    if (JSON.stringify(win) === JSON.stringify(DEFAULT_WINDOW)) delete k.window; else k.window = win;
  },
  // Like the calendar: only whether the key is set (and the route chosen).
  summary(w) {
    if (!w.hasSecret()) return [w.page.provider, t(w.secret.states.unset)];
    if (!w.coords("from") || !w.coords("to")) return [w.page.provider, tr("routePlacesMissing")];
    return [w.page.provider, t(w.secret.states.set)];
  },
  // The search: near the other place, if it is set.
  async search(q, which, w) {
    const other = w.coords(which === "from" ? "to" : "from");
    const body = request(w, { q });
    if (other) { body.near_lat = String(other.lat); body.near_lon = String(other.lon); }
    const hits = await api("api/route/places", { method: "POST", json: body, signal: AbortSignal.timeout(30000) });
    return Array.isArray(hits) ? hits : error(hits.error);
  },
  changed: () => { $r("preview").hidden = true; },
  // Without the key there is no search.
  locked: (w) => (w.hasSecret() ? "" : tr("routeSearchNeedsKey")),
  // The display tests the key typed in (request()), else the saved one.
  async test(typed, signal, w) {
    const r = await api("api/route/keytest", { method: "POST", json: request(w, {}), signal });
    if (r.ok) return [tr("routeKeyOk"), true];
    if (r.error) return [error(r.error)];
    let key2 = "routeErr_network";
    if (r.routing === "quota" || r.search === "quota") key2 = "routeErr_quota";
    else if (r.routing === "key" && r.search === "key") key2 = "routeKeyBoth";
    else if (r.routing === "key") key2 = "routeKeyNoRouting";
    else if (r.search === "key") key2 = "routeKeyNoSearch";
    return [tr(key2)];
  },
};
