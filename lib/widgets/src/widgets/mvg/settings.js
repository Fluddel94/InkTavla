// Departures on the settings page: the station (search or global ID), the
// layout (one list, two directions, two stations) and the lines and
// directions of a station, loaded through the display.

const TYPE_ORDER = "SUTBRZ";
const MAX_LINES = 16;

const mvg = {          // the form
  station: null,       // {id, name, place}
  station2: null,
  mode: "list",
  catalogs: {},        // station id -> {state: "loading"|"ok"|"failed", lines: [...]}
  // Assignment per station: key -> {type, H: value, R: value}
  // list/two: true = shown; dir: 0 / 1 = section, -1 = hidden
  pick: {},
  pick2: {},
  names: ["", ""],
  // Per station (0: first, 1: second): modes of transport switched off,
  // saved assignments of switched-off modes (dir), set-up still to do once
  // the lines are loaded, and whether everything is to be ticked then.
  st: [],
};

function resetStationState(i, fillAll) {
  mvg.st[i] = { off: new Set(), saved: {}, pending: true, fillAll };
}

function parseLines(list, value) {
  const pick = {};
  for (const entry of Array.isArray(list) ? list : []) {
    const p = String(entry).split(":");
    if (p.length !== 3) continue;
    const key = p[0].replace(/\s/g, "").toUpperCase();
    const item = pick[key] || (pick[key] = { type: p[2].toUpperCase(), label: key });
    const d = p[1].toUpperCase();
    if (d === "H" || d === "B") item.H = value;
    if (d === "R" || d === "B") item.R = value;
  }
  return pick;
}

function fill(c) {
  const sections = Array.isArray(c.sections) && c.sections.length === 2 && c.sections.every(isObject) ? c.sections : null;
  const stationOf = (s) => (str(s.station) ? { id: s.station, name: str(s.name) || s.station, place: "" } : null);
  mvg.station = stationOf(c);
  mvg.station2 = null;
  mvg.pick = {};
  mvg.pick2 = {};
  mvg.names = ["", ""];
  let displayName = str(c.name);
  if (sections && sections.some((s) => s.station)) {
    mvg.mode = "two";
    const s1 = sections[0], s2 = sections[1];
    mvg.station = stationOf(s1) || mvg.station;
    mvg.station2 = stationOf(s2);
    mvg.pick = parseLines(s1.lines, true);
    mvg.pick2 = parseLines(s2.lines, true);
    mvg.names = [str(s1.name), str(s2.name)];
    // The title of the first station is the display name (formerly a field
    // of its own: an older setting is kept).
    if (str(s1.name)) displayName = s1.name;
  } else if (sections) {
    mvg.mode = "dir";
    mvg.names = [str(sections[0].name), str(sections[1].name)];
    mvg.pick = parseLines(sections[0].lines, 0);
    const second = parseLines(sections[1].lines, 1);
    for (const [k, v] of Object.entries(second)) {
      const item = mvg.pick[k] || (mvg.pick[k] = { type: v.type, label: v.label });
      if (v.H !== undefined) item.H = 1;
      if (v.R !== undefined) item.R = 1;
    }
  } else {
    mvg.mode = "list";
    mvg.pick = parseLines(c.lines, true);
  }
  // No saved line list = all lines (list and two stations).
  if (mvg.mode === "two") {
    resetStationState(0, !Object.keys(mvg.pick).length);
    resetStationState(1, !Object.keys(mvg.pick2).length);
  } else {
    resetStationState(0, mvg.mode === "list" && !Object.keys(mvg.pick).length);
    resetStationState(1, false);
  }
  $("mvg-name").value = displayName;
  $("mvg-name").placeholder = t("mvg.displayNamePlaceholder");
  segSet($("mvg-mode"), mvg.mode);
  // Up to 0.4 a switch: false = off, true = up to two lines.
  if (typeof c.incidents === "boolean") segSet($("mvg-incidents"), c.incidents ? "2" : "0");
  showMvgStation();
  renderMvgBody();
}

// The station of the widget: chosen card or search.
function showMvgStation() {
  renderStation($("mvg-station"), () => mvg.station, (s) => {
    mvg.station = s;
    mvg.pick = {};
    resetStationState(0, true);
    // The display name follows the station; it stays editable.
    $("mvg-name").value = s.name;
    renderMvgBody();
  });
}

// Station by its global ID: format check here, the name from the MVG through
// the display (also confirms that the station exists).
const STATION_ID = /^[a-z]{2}(:[A-Za-z0-9_]+)+$/;

// Station: chosen card or search. Below the search a link opens a field for
// the global ID (for stations the search does not find).
function renderStation(box, get, set) {
  box.replaceChildren();
  const current = get();
  const choose = (s) => { set(s); setDirty(true); renderStation(box, get, set); };
  const results = el("div");
  const input = el("input", { type: "text", placeholder: t("mvg.searchPlaceholder"), "aria-label": t("mvg.station") });
  const idInput = el("input", { type: "text", autocapitalize: "off", autocomplete: "off", spellcheck: "false",
    placeholder: "de:09162:10", "aria-label": t("mvg.globalId") });
  const idStatus = el("p", { role: "status", hidden: true });
  const idButton = el("button", { type: "button", style: "flex:0 0 auto", onclick: () => applyId() }, t("mvg.globalIdApply"));
  const idForm = el("div", { class: "globalid", hidden: true },
    el("label", {}, t("mvg.globalId")),
    el("div", { class: "row" }, idInput, idButton),
    el("p", { class: "hint" }, t("mvg.globalIdHint")),
    idStatus);
  const idLink = el("button", { type: "button", class: "quiet small",
    onclick: () => { idForm.hidden = false; idLink.hidden = true; idInput.focus(); } }, t("mvg.globalIdSet"));
  const searchButton = el("button", { type: "button", style: "flex:0 0 auto", onclick: () => run() }, t("search"));
  const form = el("div", { hidden: !!current },
    el("div", { class: "row" }, input, searchButton),
    results, idLink, idForm);
  input.addEventListener("keydown", (e) => { if (e.key === "Enter") { e.preventDefault(); run(); } });
  idInput.addEventListener("keydown", (e) => { if (e.key === "Enter") { e.preventDefault(); applyId(); } });
  async function run() {
    const q = input.value.trim();
    if (q.length < 2 || searchButton.classList.contains("busy")) return;
    results.replaceChildren(el("p", { class: "hint" }, el("span", { class: "spin" }), t("searching")));
    busy(searchButton, true);
    try {
      const hits = await api("api/mvg/stations?q=" + encodeURIComponent(q));
      if (!hits.length) { results.replaceChildren(el("p", { class: "hint" }, t("noHits"))); return; }
      results.replaceChildren(el("div", { class: "hits" }, hits.map((h) =>
        el("button", { type: "button", onclick: () => choose({ id: h.id, name: h.name, place: h.place }) },
          el("b", {}, h.name), " ", el("small", {}, [h.place, typesText(h.types)].filter(Boolean).join(" · "))))));
    } catch (e) {
      if (e.status !== 401) results.replaceChildren(el("p", { class: "err" }, t("searchFailed")));
    } finally {
      busy(searchButton, false);
    }
  }
  async function applyId() {
    const id = idInput.value.trim();
    const say = (cls, ...content) => { idStatus.className = cls; idStatus.replaceChildren(...content); idStatus.hidden = false; };
    if (!STATION_ID.test(id) || id.length > 32) { say("err", t("mvg.globalIdBad")); return; }
    if (idButton.classList.contains("busy")) return;
    say("hint", el("span", { class: "spin" }), t("mvg.globalIdChecking"));
    busy(idButton, true);
    try {
      const found = await api("api/mvg/station?id=" + encodeURIComponent(id));
      choose({ id: found.id, name: found.name, place: "" });
    } catch (e) {
      if (e.status !== 401) say("err", t("mvg.globalIdUnknown"));
    } finally {
      busy(idButton, false);
    }
  }
  if (current) {
    box.append(el("div", { class: "chosen" },
      el("div", {}, el("b", {}, current.name), el("small", {}, [current.place, current.id].filter(Boolean).join(" · "))),
      el("button", { type: "button", class: "quiet", onclick: () => { form.hidden = !form.hidden; if (!form.hidden) input.focus(); } }, t("change"))));
  } else {
    box.append(el("div", { class: "empty" }, t("mvg.stationNone")));
  }
  box.append(form);
  if (!current) form.hidden = false;
}

function typesText(types) {
  return (types || "").split("").map((c) => t("mvg.type" + c)).join(", ");
}

// Lines of a station (cached; loading takes several requests on the
// display).
async function loadCatalog(id, rerender) {
  if (!id) return;
  const c = mvg.catalogs[id];
  if (c && (c.state === "ok" || c.state === "loading")) return;
  // No rerender here: the caller draws the "loading" state itself (a nested
  // rerender inside renderMvgBody() drew status and table twice).
  mvg.catalogs[id] = { state: "loading", lines: [] };
  try {
    const lines = await api("api/mvg/lines?station=" + encodeURIComponent(id));
    mvg.catalogs[id] = { state: "ok", lines };
  } catch (e) {
    mvg.catalogs[id] = { state: "failed", lines: [] };
  }
  rerender();
  if (!dirty && S) baseline = areaState();
}

// Lines to show: those of the catalog and those already selected.
function rowsFor(id, pick) {
  const cat = mvg.catalogs[id];
  const lines = cat && cat.state === "ok" ? cat.lines.map((l) => ({ ...l })) : [];
  for (const [key, v] of Object.entries(pick)) {
    if (!lines.some((l) => l.key === key)) lines.push({ key, label: v.label || key, type: v.type, H: [], R: [] });
  }
  lines.sort((a, b) => TYPE_ORDER.indexOf(a.type) - TYPE_ORDER.indexOf(b.type));
  return lines;
}

// Directions listed for a line: those with departures in the next 12 hours
// or already selected; a line without any departures lists both (in the
// closed group at the end).
const isInactive = (line) => !["H", "R"].some((d) => (line[d] || []).length);
function dirsOf(line, pick) {
  if (isInactive(line)) return ["H", "R"];
  return ["H", "R"].filter((d) => (line[d] || []).length || (!!pick[line.key] && pick[line.key][d] !== undefined));
}

// Modes of transport that run at a station (in display order).
function modesOf(rows) {
  return [...TYPE_ORDER].filter((type) => rows.some((l) => l.type === type));
}

function catalogReady(id) {
  const cat = mvg.catalogs[id];
  return !!cat && cat.state === "ok";
}

// Sets up the mode buttons of a station once its lines are known. A new
// station or one without a saved line list starts with everything selected;
// a saved selection switches off the modes without a selected line.
function initStationState(i, id, pick) {
  const st = mvg.st[i];
  if (!st.pending || !catalogReady(id)) return;
  st.pending = false;
  const rows = rowsFor(id, pick);
  st.off = new Set();
  if (mvg.mode === "dir") {
    for (const type of modesOf(rows)) {
      if (Object.keys(pick).length && !rows.some((l) => l.type === type && pick[l.key])) st.off.add(type);
    }
    return;
  }
  if (st.fillAll) {
    for (const line of rows) setLine(pick, line, true);
    st.fillAll = false;
    return;
  }
  for (const type of modesOf(rows)) {
    if (!rows.some((l) => l.type === type && pick[l.key])) st.off.add(type);
  }
}

// list/two: ticks every listed direction of a line (on) or clears it.
function setLine(pick, line, on) {
  if (!on) { delete pick[line.key]; return; }
  const it = pick[line.key] || (pick[line.key] = { type: line.type, label: line.label });
  for (const d of dirsOf(line, pick)) it[d] = true;
}

// list/two: everything ticked = no line list is saved (all lines, also
// future ones). Before the lines are loaded, a station without a saved list
// counts as "all".
function allTicked(i, id, pick) {
  const st = mvg.st[i];
  if (st.pending && st.fillAll) return true;
  // Lines not loaded (failed): the saved selection stays as it is.
  if (!catalogReady(id)) return !Object.keys(pick).length;
  const rows = rowsFor(id, pick);
  return rows.every((line) => dirsOf(line, pick).every((d) => !!pick[line.key] && pick[line.key][d] === true));
}

// One button per mode of transport at this station. list/two: pressing an
// active mode clears all its lines and hides its list; pressing it again
// shows the list with all its lines ticked. dir: pressing an active mode
// hides all its lines and closes the list; pressing it again restores the
// previous assignment.
function modeButtons(i, id, pick, rows) {
  const st = mvg.st[i];
  const modes = modesOf(rows);
  if (!modes.length) return null;
  const toggle = (type) => {
    const mine = rows.filter((l) => l.type === type);
    if (!st.off.has(type)) {
      st.off.add(type);
      if (mvg.mode === "dir") {
        const keep = {};
        for (const line of mine) if (pick[line.key]) keep[line.key] = { ...pick[line.key] };
        st.saved[type] = keep;
      }
      for (const line of mine) delete pick[line.key];
    } else {
      st.off.delete(type);
      if (mvg.mode === "dir") {
        for (const [key, v] of Object.entries(st.saved[type] || {})) pick[key] = v;
        delete st.saved[type];
      } else {
        for (const line of mine) setLine(pick, line, true);
      }
    }
    setDirty(true);
    renderMvgBody();
  };
  return el("div", {},
    el("span", { class: "label" }, t("mvg.transportModes")),
    el("div", { class: "chips" }, modes.map((type) => el("button", {
      type: "button", class: "chip", "aria-pressed": String(!st.off.has(type)), onclick: () => toggle(type),
    }, t("mvg.type" + type)))),
    el("p", { class: "hint" }, t(mvg.mode === "dir" ? "mvg.transportHintDir" : "mvg.transportHint")));
}

// Departures part of one station: status, mode buttons and the table.
function stationLines(i, id, pick, control, rerender) {
  const box = el("div");
  loadCatalog(id, rerender);
  initStationState(i, id, pick);
  const status = catalogStatus(id, rerender);
  if (status) box.append(status);
  const rows = rowsFor(id, pick);
  if (!mvg.st[i].pending) {
    const buttons = modeButtons(i, id, pick, rows);
    if (buttons) box.append(buttons);
  }
  box.append(linesTable(i, rows, pick, control));
  return box;
}

function catalogStatus(id, rerender) {
  const cat = mvg.catalogs[id];
  if (!cat || cat.state === "loading") {
    return el("p", { class: "hint" }, el("span", { class: "spin" }), t("mvg.loadingLines"));
  }
  if (cat.state === "failed") {
    return el("p", { class: "err" }, t("mvg.linesFailed"), " ",
      el("button", { type: "button", class: "quiet", onclick: () => { delete mvg.catalogs[id]; loadCatalog(id, rerender); rerender(); } }, t("mvg.retry")));
  }
  return null;
}

function sym(line) {
  return el("span", { class: "sym " + line.type }, line.label.replace(/\s/g, ""));
}

// Table of lines and directions, one open list per mode of transport that
// is switched on; lines without any departures go into a closed group at
// the end. control(line, dir) returns the input.
function linesTable(i, rows, pick, control) {
  const off = mvg.st[i].off;
  const box = el("div", { class: "lines" });
  const row = (line, dir) => {
    const dest = (line[dir] || []).join(", ");
    return el("div", { class: "line" }, sym(line),
      el("div", { class: "dest" }, dest || el("i", {}, t("mvg.noDestinations")), el("small", {}, t("mvg.direction") + " " + dir)),
      control(line, dir));
  };
  const inactive = [];
  let group = null;
  let details = null;
  for (const line of rows) {
    if (off.has(line.type)) continue;
    if (isInactive(line)) { inactive.push(line); continue; }
    if (line.type !== group) {
      group = line.type;
      details = el("details", { open: true }, el("summary", { class: "grp" }, t("mvg.type" + group)));
      box.append(details);
    }
    for (const dir of dirsOf(line, pick)) details.append(row(line, dir));
  }
  if (inactive.length) {
    // Open when only some of these lines are chosen (so the choice is seen).
    const ticked = inactive.filter((l) => pick[l.key]).length;
    const rest = el("details", { open: (ticked && ticked < inactive.length) || undefined }, el("summary", { class: "grp" }, t("mvg.inactiveLines") + " (" + inactive.length + ")"));
    for (const line of inactive) for (const dir of ["H", "R"]) rest.append(row(line, dir));
    box.append(rest);
  }
  return box;
}

function renderMvgBody() {
  const body = $("mvg-modeBody");
  body.replaceChildren();
  const rerender = () => renderMvgBody();
  const id = mvg.station && mvg.station.id;
  if (mvg.mode === "list") {
    body.append(el("h3", {}, t("mvg.linesAndDirections")), el("p", { class: "hint" }, t("mvg.listHint")));
    if (!id) return;
    body.append(stationLines(0, id, mvg.pick, (line, dir) => checkbox(mvg.pick, line, dir), rerender));
    body.append(el("p", { class: "err", id: "mvg-linesError", hidden: true, "data-err": "" }));
  } else if (mvg.mode === "dir") {
    body.append(el("div", { class: "pair" },
      [0, 1].map((i) => el("div", {},
        el("label", { for: "secName" + i }, t("mvg.section") + " " + (i + 1)),
        el("input", { id: "secName" + i, type: "text", maxlength: 24, value: mvg.names[i],
          placeholder: t(i === 0 ? "mvg.sectionDefault1" : "mvg.sectionDefault2"),
          oninput: (e) => { mvg.names[i] = e.target.value; setDirty(true); } })))));
    body.append(el("h3", {}, t("mvg.linesAndDirections")), el("p", { class: "hint" }, t("mvg.dirHint")));
    if (!id) return;
    body.append(stationLines(0, id, mvg.pick, (line, dir) => sectionSelect(line, dir), rerender));
    body.append(el("p", { class: "err", id: "mvg-linesError", hidden: true, "data-err": "" }));
  } else {
    body.append(el("p", { class: "hint" }, t("mvg.twoHint")));
    [0, 1].forEach((i) => {
      const station = i === 0 ? mvg.station : mvg.station2;
      const pick = i === 0 ? mvg.pick : mvg.pick2;
      body.append(el("h3", {}, t("mvg.section") + " " + (i + 1)));
      if (i === 0) {
        body.append(el("p", { class: "hint" }, t("mvg.station") + ": " + (station ? station.name : "–") +
          ". " + t("mvg.firstSectionTitle")));
      }
      if (i === 1) {
        const box = el("div");
        body.append(el("span", { class: "label" }, t("mvg.secondStation")), box);
        renderStation(box, () => mvg.station2, (s) => {
          mvg.station2 = s;
          mvg.pick2 = {};
          resetStationState(1, true);
          renderMvgBody();
        });
        body.append(el("label", { for: "secName1" }, t("mvg.sectionName")),
          el("input", { id: "secName1", type: "text", maxlength: 24, value: mvg.names[1], placeholder: station ? station.name : "",
            oninput: (e) => { mvg.names[1] = e.target.value; setDirty(true); } }));
      }
      if (station) body.append(stationLines(i, station.id, pick, (line, dir) => checkbox(pick, line, dir), rerender));
    });
    body.append(el("p", { class: "err", id: "mvg-linesError", hidden: true, "data-err": "" }));
  }
}

function checkbox(pick, line, dir) {
  const item = pick[line.key];
  return el("input", { type: "checkbox", "aria-label": line.label + " " + dir, checked: !!(item && item[dir]),
    onchange: (e) => {
      const it = pick[line.key] || (pick[line.key] = { type: line.type, label: line.label });
      if (e.target.checked) it[dir] = true; else delete it[dir];
      if (it.H === undefined && it.R === undefined) delete pick[line.key];
      setDirty(true);
    } });
}

function sectionSelect(line, dir) {
  const item = mvg.pick[line.key];
  const value = item && item[dir] !== undefined ? item[dir] : -1;
  const name = (i) => mvg.names[i] || t("mvg.section") + " " + (i + 1);
  return el("select", { "aria-label": line.label + " " + dir,
    onchange: (e) => {
      const v = Number(e.target.value);
      const it = mvg.pick[line.key] || (mvg.pick[line.key] = { type: line.type, label: line.label });
      if (v < 0) delete it[dir]; else it[dir] = v;
      if (it.H === undefined && it.R === undefined) delete mvg.pick[line.key];
      setDirty(true);
    } },
  el("option", { value: 0, selected: value === 0 }, name(0)),
  el("option", { value: 1, selected: value === 1 }, name(1)),
  el("option", { value: -1, selected: value === -1 }, t("mvg.hidden")));
}

// Another layout: the lines start empty (the meaning differs).
function chooseMode(e) {
  const b = e.target.closest("button");
  if (!b || b.dataset.v === mvg.mode) return;
  mvg.mode = b.dataset.v;
  mvg.pick = {};
  mvg.pick2 = {};
  mvg.names = ["", ""];
  resetStationState(0, mvg.mode !== "dir");
  resetStationState(1, true);
  segSet($("mvg-mode"), mvg.mode);
  renderMvgBody();
  setDirty(true);
}

// pick map -> line entries; a line with both directions of the same value
// becomes one entry "B".
function linesOf(pick, value) {
  const out = [];
  for (const [key, it] of Object.entries(pick)) {
    const h = it.H === value, r = it.R === value;
    if (h && r) out.push(key + ":B:" + it.type);
    else if (h) out.push(key + ":H:" + it.type);
    else if (r) out.push(key + ":R:" + it.type);
  }
  return out;
}

function setOrDelete(obj, key, value) {
  if (value === "" || value === undefined || value === null) delete obj[key];
  else obj[key] = value;
}

// Station, layout and lines; name, time format and incidents are fields of
// widget.json and already in m.
function collect(m, errors) {
  delete m.lines;
  delete m.sections;
  delete m.direction;
  delete m.transport_types;  // the ticked lines say it all
  const usesMvg = slotIds.includes("mvg");
  const lineError = (msg) => errors.push(["mvg-linesError", msg]);
  if (mvg.mode === "list") {
    setOrDelete(m, "station", mvg.station ? mvg.station.id : "");
    if (mvg.station && !allTicked(0, mvg.station.id, mvg.pick)) {
      const lines = linesOf(mvg.pick, true);
      if (lines.length > MAX_LINES) lineError(t("mvg.tooManyLines"));
      if (!lines.length) lineError(t("mvg.noLinesChosen"));
      m.lines = lines;
    }
    if (!mvg.station && usesMvg) errors.push(["mvg-station", t("mvg.stationMissing")]);
  } else if (mvg.mode === "dir") {
    setOrDelete(m, "station", mvg.station ? mvg.station.id : "");
    if (!mvg.station && usesMvg) errors.push(["mvg-station", t("mvg.stationMissing")]);
    m.sections = [0, 1].map((i) => {
      const name = (mvg.names[i] || $("secName" + i).placeholder).trim();
      if (bytes(name) > 24) errors.push(["secName" + i, t("tooLong", { n: 24 })]);
      const lines = linesOf(mvg.pick, i);
      if (lines.length > MAX_LINES) lineError(t("mvg.tooManyLines"));
      if (!lines.length && mvg.station) lineError(t("mvg.noLinesInSection", { name }));
      return { name, lines };
    });
  } else {
    if (!mvg.station && usesMvg) errors.push(["mvg-station", t("mvg.stationMissing")]);
    if (!mvg.station2 && usesMvg) lineError(t("mvg.secondStationMissing"));
    const stations = [mvg.station, mvg.station2];
    // The widget's station is the first one.
    setOrDelete(m, "station", mvg.station ? mvg.station.id : "");
    m.sections = [0, 1].map((i) => {
      const st = stations[i];
      // The first station's title is the display name above.
      const own = i === 0 ? $("mvg-name").value : mvg.names[i];
      // A name that is only the station's is cut to the limit; an own one is
      // checked.
      const station = st ? st.name : "";
      const typed = own.trim() === station ? "" : own.trim();
      const name = typed || clipBytes(station, 24) || t("mvg.section") + " " + (i + 1);
      if (bytes(name) > 24) errors.push([i === 0 ? "mvg-name" : "secName" + i, t("tooLong", { n: 24 })]);
      const pick = i === 0 ? mvg.pick : mvg.pick2;
      const s = { name };
      if (st) s.station = st.id;
      if (st && !allTicked(i, st.id, pick)) {
        const lines = linesOf(pick, true);
        if (lines.length > MAX_LINES) lineError(t("mvg.tooManyLines"));
        if (!lines.length) lineError(t("mvg.noLinesInSection", { name }));
        s.lines = lines;
      }
      return s;
    });
  }
}

return {
  part: (name) => (name === "station" ? [el("div", { id: "mvg-station" })] : [
    el("div", { class: "seg", id: "mvg-mode", onclick: chooseMode },
      ["list", "dir", "two"].map((v) => el("button", { type: "button", "data-v": v, "data-t": "mvg.mode" + v[0].toUpperCase() + v.slice(1) }))),
    el("div", { id: "mvg-modeBody" })]),
  fill,
  collect,
  summary: (w) => [w.page.provider, short($("mvg-name").value.trim() || (mvg.station ? mvg.station.name : "") || t("mvg.noStation")),
    t({ list: "mvg.modeList", dir: "mvg.modeDir", two: "mvg.modeTwo" }[mvg.mode])],
  needsSetup: () => !mvg.station || (mvg.mode === "two" && !mvg.station2),
};
