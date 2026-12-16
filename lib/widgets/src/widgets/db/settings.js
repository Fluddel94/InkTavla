// DB departures widget on the settings page: "Zugang testen" and "Bahnhof
// prüfen" ask the display, which sends one small request to OpenBoards with
// the values of the form (the API key typed in, else the saved one). The key
// never comes back from the display.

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

const parts = {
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
  init(w) { w.input("station").addEventListener("input", () => say($("db-checkResult"), "")); },
  fill() { say($("db-checkResult"), ""); },
  // Without the client ID, the key or the station the display shows nothing.
  needsSetup: (w) => !w.hasSecret() || !w.input("client_id").value.trim() || !w.input("station").value.trim(),
  test: (typed, signal, w) => check(w, "", signal),
};
