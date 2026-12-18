// DB departures widget on the settings page: the station search (the
// display's built-in list of DB stations), "Zugang testen" and "Bahnhof
// prüfen", which ask the display to send one small request to OpenBoards
// with the values of the form (the API key typed in, else the saved one).
// The key never comes back from the display.

const tr = (key, vars) => t("db." + key, vars);

// One test: the station (none for the access test) with the client ID and
// the key of the form. Returns [message, ok].
async function check(w, station, signal) {
  const body = { lang, client_id: w.input("client_id").value.trim() };
  if (w.secretChange) body.key = w.secretChange;
  if (station) body.station = station;
  const r = await api("api/db/test", { method: "POST", json: body, signal });
  if (!r.ok) return [tr(TEXTS.de["db.err_" + r.error] ? "err_" + r.error : "err_network")];
  if (!station) return [tr("accessOk"), true];
  return r.station ? [tr("stationOk", { name: r.station }), true] : [tr("stationEmpty")];
}

const stations = (q) => api("api/db/stations?q=" + encodeURIComponent(q));

// The chosen station (name from the list, or only its number) or the search;
// a hit goes into the EVA field under "Advanced".
function renderStation(w) {
  const box = $("db-stationPick"), eva = w.input("station").value.trim();
  const results = el("div");
  const input = el("input", { type: "text", placeholder: tr("searchPlaceholder"), "aria-label": tr("station") });
  const searchButton = el("button", { type: "button", style: "flex:0 0 auto", onclick: () => run() }, t("search"));
  const form = el("div", { class: "search", hidden: !!eva }, el("div", { class: "row" }, input, searchButton), results);
  input.addEventListener("keydown", (e) => { if (e.key === "Enter") { e.preventDefault(); run(); } });
  async function run() {
    const q = input.value.trim();
    if (q.length < 2 || searchButton.classList.contains("busy")) return;
    results.replaceChildren(el("p", { class: "hint" }, el("span", { class: "spin" }), t("searching")));
    busy(searchButton, true);
    try {
      const hits = await stations(q);
      results.replaceChildren(hits.length ? el("div", { class: "hits" }, hits.map((h) =>
        el("button", { type: "button", onclick: () => {
          w.input("station").value = h.eva;
          w.input("station").dispatchEvent(new Event("input"));
          setDirty(true);
          renderStation(w);
        } }, el("b", {}, h.name), " ", el("small", {}, h.eva)))) : el("p", { class: "hint" }, t("noHits")));
    } catch (e) {
      if (e.status !== 401) results.replaceChildren(el("p", { class: "err" }, t("searchFailed")));
    } finally {
      busy(searchButton, false);
    }
  }
  const name = el("b", {}, "…");
  box.replaceChildren(eva
    ? el("div", { class: "chosen" }, el("div", {}, name, el("small", {}, "EVA " + eva)),
      el("button", { type: "button", class: "quiet", onclick: () => { form.hidden = !form.hidden; if (!form.hidden) input.focus(); } }, t("change")))
    : el("div", { class: "empty" }, tr("noStation")), form);
  // The name of a number from the list; a station outside it keeps "–".
  if (eva) stations(eva).then((hits) => { name.textContent = hits.length ? hits[0].name : "–"; if (!hits.length) box.firstChild.after(el("p", { class: "hint" }, tr("notListed"))); },
    () => { name.textContent = "–"; });
}

const parts = {
  station: () => [el("div", { id: "db-stationPick" })],
  check: (w) => {
    const out = el("p", { id: "db-checkResult", role: "status", hidden: true });
    const b = el("button", { id: "db-check", type: "button", "data-t": "db.checkStation", onclick: async () => {
      if (b.classList.contains("busy")) return;
      const station = w.input("station").value.trim();
      if (!station) return say(out, tr("stationNone"));
      busy(b, true);
      say(out, "");
      try {
        say(out, ...await check(w, station, AbortSignal.timeout(45000)));
      } catch (e) {
        if (!(e instanceof HttpError && e.status === 401)) say(out, t("testNoAnswer"));
      } finally {
        busy(b, false);
      }
    } });
    return [el("div", { class: "actions" }, b), out];
  },
};

return {
  part: (name, w) => parts[name](w),
  init(w) {
    w.input("station").addEventListener("input", () => say($("db-checkResult"), ""));
    w.input("station").addEventListener("change", () => renderStation(w));
  },
  fill(c, w) { say($("db-checkResult"), ""); renderStation(w); },
  // Without the client ID, the key or the station the display shows nothing.
  needsSetup: (w) => !w.hasSecret() || !w.input("client_id").value.trim() || !w.input("station").value.trim(),
  test: (typed, signal, w) => check(w, "", signal),
};
