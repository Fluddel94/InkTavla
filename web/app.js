// Settings page of InkTavla (served by the display, see
// lib/core/src/core/settings_server.h). Loads the configuration, shows it
// in forms and sends the whole configuration back when saving; the device
// checks it with the same rules as over USB and restarts.
"use strict";

// --- Texts --------------------------------------------------------------------

const TEXTS = {
  de: {
    loading: "Wird geladen …",
    loginHint: "Gib den Code ein, der gerade auf dem Display steht.",
    login: "Anmelden",
    loginQr: "Mit dem QR-Code auf dem Display entfällt dieser Schritt. Nach 5 falschen Codes schließt sich die Seite.",
    loginWrong: "Der Code stimmt nicht.",
    codeExpired: "Der Code aus dem Link gilt nicht mehr. Gib den Code ein, der jetzt auf dem Display steht.",
    loadFailed: "Die Seite ließ sich nicht laden (Fehler {s}). Bitte neu laden.",
    fillFailed: "Die gespeicherten Einstellungen ließen sich nicht anzeigen. Die Seite zeigt die Standardwerte; Speichern ersetzt die gespeicherten.",
    closeAsk: "Nicht gespeicherte Änderungen gehen verloren.",
    closeAnyway: "Trotzdem schließen",
    openNet: "offen",
    closedHint: "Die Einstellungsseite ist geschlossen. Zum Öffnen die Taste am Display drücken; der neue Code steht dann auf dem Display.",
    replacedHint: "Abgemeldet: Ein anderes Gerät hat sich mit dem Code angemeldet. Warst du das nicht, schließe die Seite mit Taste 3 am Display. Zum erneuten Anmelden die Seite neu laden.",
    replacedLogin: "Abgemeldet: Ein anderes Gerät hat sich mit dem Code angemeldet.",
    close: "Schließen",
    openUntil: "Offen bis",
    saveHint: "Änderungen gelten nach dem Speichern; das Display startet dann neu.",
    // Overview and the heads of its pages
    overview: "Übersicht", g_display: "Anzeige", g_widgets: "Aktive Widgets", g_device: "Gerät", g_diag: "Diagnose",
    p_layout: "Layout und Darstellung", p_restart: "Neustart und Zurücksetzen", firmware: "Firmware", time: "Zeit",
    s_backup: "Einstellungen als config.json", s_restart: "Display neu starten, Standardwerte",
    s_system: "Zustand der Quellen, Systemlog (englisch)", s_none: "Ohne Einstellungen",
    noPlace: "kein Ort", versionInstalled: "Version {v} installiert",
    nErrors: "{n} Fehler", oneError: "1 Fehler", setupMark: "Einrichten", changedMark: "geändert",
    placeName: "Platz {n}, {kind} ({step})", placeWide: "breit", placeNarrow: "schmal",
    moveLeft: "{place} nach links", moveRight: "{place} nach rechts",
    yourDisplay: "Dein Display", fromFile: "Aus einer Datei",
    restartTitle: "Display neu starten", restartHint: "Die Einstellungen bleiben. Die Seite lädt sich danach von selbst neu.",
    resetHint: "Stellt die Standardwerte her und löscht die Kalender-Adresse und den TomTom-Schlüssel. Das WLAN bleibt.",
    change: "Ändern",
    search: "Suchen",
    searching: "Suche läuft …",
    noHits: "Nichts gefunden.",
    searchFailed: "Die Suche hat nicht geklappt. Ist das Display mit dem Internet verbunden?",
    latitude: "Breite",
    longitude: "Länge",
    testNoAnswer: "Keine Antwort vom Display.",
    stConnected: "Verbunden mit „{ssid}“", stNoWifi: "Nicht verbunden", stSignal: "Signal {q}", stVersion: "Version {v}",
    stUp: "läuft seit {d}", upMin: "{n} Min.", upH: "{n} Std.", upD1: "1 Tag", upD: "{n} Tagen",
    agoNow: "gerade eben", agoMin: "vor {n} Min.", agoH: "vor {n} Std.", agoD1: "vor 1 Tag", agoD: "vor {n} Tagen",
    stNotSetUp: "nicht eingerichtet", stNoData: "keine Daten", stWaiting: "wartet", stFailing: "Abruf gestört",
    stStale: "veraltet, {ago}",
    display: "Anzeige",
    arrangement: "Aufteilung",
    nWidgets: "Band + {n}",
    exMorning: "Guten Morgen.", exDay: "Guten Tag.", exEvening: "Guten Abend.",
    exMorningAlone: "Guten Morgen und einen schönen {day}.", exDayAlone: "Noch einen schönen {day}.",
    exEveningAlone: "Einen schönen {day}abend.",
    swapWith: "{name} (tauscht mit Platz {n})",
    assignmentHint: "Jedes Widget gibt es einmal. Wählst du eines, das schon auf einem anderen Platz steht, tauschen die beiden. Mit den Pfeilen wandert ein Platz samt Breite nach links oder rechts.",
    language: "Sprache",
    fullRefresh: "Voll-Refresh alle",
    fullRefreshHint: "Voll-Refresh: Das ganze Bild blinkt einmal und entfernt Geisterbilder.",
    dividers: "Gepunktete Linien zwischen den Spalten",
    wifi: "WLAN",
    wifiConnected: "Verbunden mit",
    signal: "Signal",
    address: "Adresse",
    wifiChange: "WLAN wechseln",
    wifiScan: "Netze suchen",
    wifiScanning: "Suche läuft …",
    wifiName: "Name des WLANs",
    wifiPassword: "Passwort",
    wifiHow: "So läuft es ab: Das Display trennt sich vom jetzigen WLAN und probiert das neue. Klappt es, speichert es das neue WLAN und startet neu; die Seite ist dann unter der neuen Adresse auf dem Display erreichbar. Klappt es nicht, kehrt es zum alten WLAN zurück. Diese Seite verliert dabei kurz die Verbindung.",
    wifiTest: "Neues WLAN testen",
    wifiTesting: "Das neue WLAN wird getestet …",
    wifiFailed: "Das neue WLAN hat nicht geklappt (Passwort falsch?). Das Display ist wieder mit dem alten WLAN verbunden.",
    wifiOk: "Verbunden. Das Display startet neu; die neue Adresse steht dann auf dem Display.",
    wifiNameMissing: "Bitte den Namen des WLANs angeben.",
    good: "gut", fair: "mittel", weak: "schwach",
    backup: "Sicherung",
    backupHint: "Die Einstellungen als Datei config.json. Kalender-Adresse, TomTom-Schlüssel und WLAN-Passwort sind nie darin.",
    download: "Herunterladen",
    upload: "Datei laden …",
    uploadLoaded: "Datei geladen. Bitte prüfen und dann speichern.",
    uploadBad: "Die Datei ist keine gültige config.json.",
    firmwareUpdate: "Firmware aktualisieren",
    installedVersion: "Installiert: Version {v}",
    updateHint: "Fragt bei GitHub nach der neuesten veröffentlichten Version – nur, wenn du den Knopf drückst. GitHub sieht dabei die Adresse (IP) deines Internetanschlusses, sonst nichts.",
    updateCheck: "Nach Updates suchen",
    updateChecking: "Wird gesucht …",
    updateAvailable: "Version {v} ist verfügbar (installiert: {i}).",
    updateUpToDate: "Die Firmware ist aktuell ({i}).",
    updateNewerInstalled: "Kein Update: Installiert ist {i}, ein Entwicklungsstand, der neuer ist als die letzte Version {v}.",
    updateNoRelease: "Es gibt noch keine veröffentlichte Version.",
    updateNotFound: "Keine Versionen gefunden – das Projekt ist (noch) nicht öffentlich.",
    updateNoConnection: "GitHub ist nicht erreichbar. Hat das Display Internet?",
    updateUnexpected: "Unerwartete Antwort von GitHub ({s}). Bitte später noch einmal versuchen.",
    updateInstall: "Installieren",
    updateNotes: "Was ist neu?",
    updateDownloading: "Wird geladen: {p} – Display nicht ausschalten.",
    firmwareHint: "Oder eine Datei firmware.bin hochladen (aus einem Release oder aus .pio\\build\\xiao_esp32s3_plus\\). In beiden Fällen prüft das Display, ob es eine InkTavla-Firmware ist, und startet danach neu. Startet die neue Version nicht richtig, kehrt es zur bisherigen zurück.",
    firmwareChoose: "Firmware-Datei wählen …",
    firmwareUploading: "Wird übertragen: {p} % – Display nicht ausschalten.",
    firmwareFailed: "Update fehlgeschlagen: {e}. Die bisherige Firmware bleibt.",
    firmwareNotBin: "Bitte die Datei firmware.bin wählen.",
    advanced: "Erweitert",
    timeZone: "Zeitzone",
    timeZoneHint: "Eigene Zeitzone als POSIX-Text, z. B. CET-1CEST,M3.5.0,M10.5.0/3.",
    tzCustom: "Eigene (POSIX-Text)",
    ntpServer: "Zeitserver",
    restart: "Neu starten",
    reset: "Einstellungen zurücksetzen",
    resetConfirm: "Alle Einstellungen auf die Standardwerte zurücksetzen und Kalender-Adresse und TomTom-Schlüssel löschen? Das WLAN bleibt. Das Display startet danach neu.",
    resetYes: "Zurücksetzen",
    cancel: "Abbrechen",
    save: "Speichern und neu starten",
    saved: "Gespeichert.",
    unsaved: "Ungespeicherte Änderungen",
    noChanges: "Keine Änderungen",
    saving: "Wird gespeichert …",
    saveFailed: "Speichern fehlgeschlagen",
    fixFirst: "Bitte zuerst die markierten Angaben korrigieren.",
    issuesTitle: "Das Display hat Probleme gefunden",
    issuesHint: "Nichts wurde gespeichert. Mit „Trotzdem speichern“ gelten für diese Angaben die Standardwerte.",
    issuesBlocking: "Nichts wurde gespeichert. Bitte die Angaben korrigieren.",
    saveAnyway: "Trotzdem speichern",
    restarting: "Das Display startet neu. Die Seite lädt sich gleich von selbst neu …",
    restartSlow: "Das dauert länger als sonst. Falls die Seite nicht wiederkommt: Taste am Display drücken.",
    connectionLost: "Keine Verbindung zum Display.",
    required: "Bitte ausfüllen.",
    tooLong: "Zu lang (höchstens {n} Zeichen).",
    coordinatesBad: "Breite −90 bis 90, Länge −180 bis 180, beide angeben oder beide leer lassen.",
    days: "Tagen", hours: "Std.", minutesShort: "Min.",
    pathFile: "Datei",
    pathLayout: "Layout", pathDisplay: "Anzeige", pathLanguage: "Sprache", pathTimeZone: "Zeitzone", pathNtp: "Zeitserver",
    system: "System",  // the page itself is English (TEXTS.en, see "System" below)
  },
  en: {
    loading: "Loading …",
    loginHint: "Enter the code that the display shows right now.",
    login: "Log in",
    loginQr: "With the QR code on the display you can skip this step. After 5 wrong codes the page closes.",
    loginWrong: "The code is not correct.",
    codeExpired: "The code from the link is no longer valid. Enter the code the display shows now.",
    loadFailed: "The page could not be loaded (error {s}). Please reload it.",
    fillFailed: "The saved settings could not be shown. The page shows the defaults; saving replaces the saved ones.",
    closeAsk: "Unsaved changes will be lost.",
    closeAnyway: "Close anyway",
    openNet: "open",
    closedHint: "The settings page is closed. Press the button on the display to open it; the new code then appears on the display.",
    replacedHint: "Logged out: another device has logged in with the code. If that was not you, close the page with button 3 on the display. To log in again, reload the page.",
    replacedLogin: "Logged out: another device has logged in with the code.",
    close: "Close",
    openUntil: "Open until",
    saveHint: "Changes apply after saving; the display then restarts.",
    overview: "Overview", g_display: "Display", g_widgets: "Active widgets", g_device: "Device", g_diag: "Diagnostics",
    p_layout: "Layout and display", p_restart: "Restart and reset", firmware: "Firmware", time: "Time",
    s_backup: "Settings as config.json", s_restart: "Restart the display, default settings",
    s_system: "State of the sources, system log", s_none: "No settings",
    noPlace: "no place", versionInstalled: "Version {v} installed",
    nErrors: "{n} errors", oneError: "1 error", setupMark: "Set up", changedMark: "changed",
    placeName: "Slot {n}, {kind} ({step})", placeWide: "wide", placeNarrow: "narrow",
    moveLeft: "{place} to the left", moveRight: "{place} to the right",
    yourDisplay: "Your display", fromFile: "From a file",
    restartTitle: "Restart the display", restartHint: "The settings stay. The page then reloads by itself.",
    resetHint: "Restores the default settings and deletes the calendar address and the TomTom key. The Wi-Fi stays.",
    change: "Change",
    search: "Search",
    searching: "Searching …",
    noHits: "Nothing found.",
    searchFailed: "The search did not work. Is the display connected to the internet?",
    latitude: "Latitude",
    longitude: "Longitude",
    testNoAnswer: "No answer from the display.",
    stConnected: "Connected to “{ssid}”", stNoWifi: "Not connected", stSignal: "Signal {q}", stVersion: "Version {v}",
    stUp: "running for {d}", upMin: "{n} min", upH: "{n} h", upD1: "1 day", upD: "{n} days",
    agoNow: "just now", agoMin: "{n} min ago", agoH: "{n} h ago", agoD1: "1 day ago", agoD: "{n} days ago",
    stNotSetUp: "not set up", stNoData: "no data", stWaiting: "waiting", stFailing: "fetch failing",
    stStale: "outdated, {ago}",
    display: "Display",
    arrangement: "Arrangement",
    nWidgets: "Band + {n}",
    exMorning: "Good morning.", exDay: "Good afternoon.", exEvening: "Good evening.",
    exMorningAlone: "Good morning, have a nice {day}.", exDayAlone: "Good afternoon, enjoy the rest of your {day}.",
    exEveningAlone: "Have a nice {day} evening.",
    swapWith: "{name} (swaps with slot {n})",
    assignmentHint: "Every widget is there once. If you choose one that is in another slot already, the two swap. The arrows move a slot with its width to the left or right.",
    language: "Language",
    fullRefresh: "Full refresh every",
    fullRefreshHint: "Full refresh: the whole picture flashes once and removes ghosting.",
    dividers: "Dotted lines between the columns",
    wifi: "Wi-Fi",
    wifiConnected: "Connected to",
    signal: "Signal",
    address: "Address",
    wifiChange: "Change Wi-Fi",
    wifiScan: "Find networks",
    wifiScanning: "Searching …",
    wifiName: "Name of the Wi-Fi",
    wifiPassword: "Password",
    wifiHow: "How it works: the display leaves the current Wi-Fi and tries the new one. If that works, it saves the new Wi-Fi and restarts; the page is then reachable at the new address shown on the display. Otherwise it goes back to the old Wi-Fi. This page loses the connection for a moment.",
    wifiTest: "Test new Wi-Fi",
    wifiTesting: "Testing the new Wi-Fi …",
    wifiFailed: "The new Wi-Fi did not work (wrong password?). The display is connected to the old Wi-Fi again.",
    wifiOk: "Connected. The display restarts; the new address then appears on the display.",
    wifiNameMissing: "Please enter the name of the Wi-Fi.",
    good: "good", fair: "fair", weak: "weak",
    backup: "Backup",
    backupHint: "The settings as the file config.json. The calendar address, the TomTom key and the Wi-Fi password are never in it.",
    download: "Download",
    upload: "Load file …",
    uploadLoaded: "File loaded. Please check it, then save.",
    uploadBad: "The file is not a valid config.json.",
    firmwareUpdate: "Update firmware",
    installedVersion: "Installed: version {v}",
    updateHint: "Asks GitHub for the newest published version – only when you press the button. GitHub sees the address (IP) of your internet connection, nothing else.",
    updateCheck: "Check for updates",
    updateChecking: "Checking …",
    updateAvailable: "Version {v} is available (installed: {i}).",
    updateUpToDate: "The firmware is up to date ({i}).",
    updateNewerInstalled: "No update: {i} is installed, a development build newer than the last version {v}.",
    updateNoRelease: "There is no published version yet.",
    updateNotFound: "No versions found – the project is not public (yet).",
    updateNoConnection: "GitHub cannot be reached. Does the display have internet?",
    updateUnexpected: "Unexpected answer from GitHub ({s}). Please try again later.",
    updateInstall: "Install",
    updateNotes: "What's new?",
    updateDownloading: "Downloading: {p} – do not switch off the display.",
    firmwareHint: "Or upload a file firmware.bin (from a release or from .pio\\build\\xiao_esp32s3_plus\\). Either way the display checks that it is an InkTavla firmware and then restarts. If the new version does not start properly, it goes back to the previous one.",
    firmwareChoose: "Choose firmware file …",
    firmwareUploading: "Uploading: {p} % – do not switch off the display.",
    firmwareFailed: "Update failed: {e}. The previous firmware stays.",
    firmwareNotBin: "Please choose the file firmware.bin.",
    advanced: "Advanced",
    timeZone: "Time zone",
    timeZoneHint: "Own time zone as a POSIX string, e.g. CET-1CEST,M3.5.0,M10.5.0/3.",
    tzCustom: "Own (POSIX string)",
    ntpServer: "Time server",
    restart: "Restart",
    reset: "Reset settings",
    resetConfirm: "Reset all settings to their defaults and delete the calendar address and the TomTom key? Wi-Fi stays. The display restarts afterwards.",
    resetYes: "Reset",
    cancel: "Cancel",
    save: "Save and restart",
    saved: "Saved.",
    unsaved: "Unsaved changes",
    noChanges: "No changes",
    saving: "Saving …",
    saveFailed: "Saving failed",
    fixFirst: "Please correct the marked entries first.",
    issuesTitle: "The display found problems",
    issuesHint: "Nothing was saved. With “Save anyway” these entries use their defaults.",
    issuesBlocking: "Nothing was saved. Please correct the entries.",
    saveAnyway: "Save anyway",
    restarting: "The display restarts. The page reloads by itself in a moment …",
    restartSlow: "This takes longer than usual. If the page does not come back: press the button on the display.",
    connectionLost: "No connection to the display.",
    required: "Please fill in.",
    tooLong: "Too long (at most {n} characters).",
    coordinatesBad: "Latitude −90 to 90, longitude −180 to 180; give both or leave both empty.",
    days: "days", hours: "h", minutesShort: "min",
    pathFile: "File",
    pathLayout: "Layout", pathDisplay: "Display", pathLanguage: "Language", pathTimeZone: "Time zone", pathNtp: "Time server",
    system: "System", sysSources: "Data sources", sysLog: "Log",
    sysLogHint: "Newest entries first. It holds fixed texts and numbers only – no addresses, Wi-Fi names or calendar titles – and can be shared to get help. Warnings and errors survive a restart; after a power cut it starts again. On the display, KEY2 shows the same.",
    sysAll: "All", sysWarn: "Warnings + errors", sysErrors: "Errors only", sysRefresh: "Refresh",
    sysDownload: "Download (.txt)", sysFirmware: "Firmware", sysUptime: "Uptime",
    sysRestart: "Last restart", sysUnplanned: "unplanned", sysStart: "start {n} since power on",
    sysWifi: "Wi-Fi", sysConnected: "connected, {rssi} dBm ({q})", sysNotConnected: "not connected",
    sysDrops: "Wi-Fi drops", sysDropsText: "{n} · last 24 h {day}",
    sysClock: "Clock", sysClockSet: "set (NTP)", sysClockNotSet: "not set yet",
    sysMemory: "Memory", sysMemoryText: "{free} KB free, lowest {min} KB, largest block {block} KB",
    sysPsram: "PSRAM", sysPsramText: "{free} of {size} MB free", sysCounts: "Log",
    qExcellent: "excellent", qGood: "good", qFair: "fair", qWeak: "weak",
    stateOk: "up to date", stateStale: "outdated", stateWaiting: "waiting", stateNoData: "no data", stateNotSetUp: "not set up",
    sysLastOk: "last {time} ({s} s{kb})", sysNext: "next {time}", sysFailing: "failing since {time}: {problem} ({n}×)", sysLastFailure: "last failure {time}: {problem}",
    sysTotals: "{ok} ok, {failed} failed attempts", sysFails: "Fails {n} · last 24 h {day}", sysNoEntries: "No entries.", sysLoadFailed: "Could not be loaded.",
  },
};

const TIME_ZONES = [
  ["CET-1CEST,M3.5.0,M10.5.0/3", { de: "Mitteleuropa (Berlin, Wien, Zürich)", en: "Central Europe (Berlin, Vienna, Zurich)" }],
  ["GMT0BST,M3.5.0/1,M10.5.0", { de: "Großbritannien (London)", en: "United Kingdom (London)" }],
  ["WET0WEST,M3.5.0/1,M10.5.0", { de: "Westeuropa (Lissabon)", en: "Western Europe (Lisbon)" }],
  ["EET-2EEST,M3.5.0/3,M10.5.0/4", { de: "Osteuropa (Helsinki, Athen)", en: "Eastern Europe (Helsinki, Athens)" }],
  ["EST5EDT,M3.2.0,M11.1.0", { de: "USA Ostküste (New York)", en: "US Eastern (New York)" }],
  ["CST6CDT,M3.2.0,M11.1.0", { de: "USA Mitte (Chicago)", en: "US Central (Chicago)" }],
  ["MST7MDT,M3.2.0,M11.1.0", { de: "USA Rocky Mountains (Denver)", en: "US Mountain (Denver)" }],
  ["PST8PDT,M3.2.0,M11.1.0", { de: "USA Westküste (Los Angeles)", en: "US Pacific (Los Angeles)" }],
];
const DEFAULT_TZ = TIME_ZONES[0][0];
const REFRESH_CHOICES = [15, 30, 60, 120, 180, 360, 720, 1440];

// --- Small helpers ----------------------------------------------------------

const $ = (id) => document.getElementById(id);
let lang = "de";
const withVars = (s, vars) => {
  for (const k of Object.keys(vars || {})) s = s.split("{" + k + "}").join(vars[k]);
  return s;
};
const t = (key, vars) => withVars((TEXTS[lang] && TEXTS[lang][key]) || TEXTS.de[key] || key, vars);
const bytes = (s) => new TextEncoder().encode(s).length;
// At most max bytes, cut between characters.
function clipBytes(s, max) {
  let out = "";
  for (const c of s) {
    if (bytes(out + c) > max) break;
    out += c;
  }
  return out.trimEnd();
}
const isObject = (v) => !!v && typeof v === "object" && !Array.isArray(v);
const str = (v) => (typeof v === "string" ? v : "");
// A configuration (from the display or a file) without the parts the forms
// cannot work with: the sections have to be objects.
function usable(c) {
  const out = isObject(c) ? clone(c) : {};
  for (const k of ["widgets", "layout", "display"]) if (!isObject(out[k])) delete out[k];
  for (const id of Object.keys(out.widgets || {})) if (!isObject(out.widgets[id])) delete out.widgets[id];
  return out;
}
const clone = (o) => JSON.parse(JSON.stringify(o));
function el(tag, attrs, ...children) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs || {})) {
    if (v === undefined || v === null || v === false) continue;
    if (k === "class") e.className = v;
    else if (k.startsWith("on")) e.addEventListener(k.slice(2), v);
    else if (k === "text") e.textContent = v;
    else e.setAttribute(k, v === true ? "" : v);
  }
  for (const c of children.flat()) {
    if (c === null || c === undefined || c === false) continue;
    e.append(c instanceof Node ? c : document.createTextNode(String(c)));
  }
  return e;
}
// Line symbols: 24 grid, stroke 1.75, round ends (drawn in currentColor by
// style.css, svg.i). A widget without a symbol of its own gets "blank", a
// plain square without meaning. "db" keeps the shape of its 512 px
// original: drawn on that grid, scaled down, with its own stroke and square
// ends, and cut at the left edge as if the train ran into the picture.
const ICONS = {
  train: '<rect x="5" y="3" width="14" height="14" rx="3"/><path d="M5 11h14M9 14.5h.01M15 14.5h.01M8 17l-2 4M16 17l2 4"/>',
  db: '<g transform="translate(-8.543 -5.020) scale(0.06571)" stroke-width="20" stroke-linecap="butt"><path d="M40 143H290C318 143 335 150 350 160L465 241C474 248 478 255 478 268V300C478 321 461 338 440 338H40"/><path d="M478 257H368C361 257 355 251 355 244V212C355 195 375 182 392 190"/><rect x="38" y="190" width="259" height="60" rx="30"/><path d="M102 190V250M167 190V250M232 190V250"/><path d="M81 347A27 27 0 0 0 135 347M135 347A27 27 0 0 0 189 347M270 347A27 27 0 0 0 324 347M324 347A27 27 0 0 0 378 347M40 375H445"/></g>',
  cloud: '<path d="M7 18h10a4 4 0 0 0 0-8 6 6 0 0 0-11.5 2A3.5 3.5 0 0 0 7 18z"/>',
  car: '<path d="M5 16h14v-4l-2.2-4.6A2 2 0 0 0 15 6H9a2 2 0 0 0-1.8 1.4L5 12z"/><path d="M5 12h14M5 16v2.5M19 16v2.5M8.5 14h.01M15.5 14h.01"/>',
  cal: '<rect x="4" y="5" width="16" height="16" rx="2"/><path d="M4 10h16M8 3v4M16 3v4"/>',
  layout: '<rect x="3" y="5" width="18" height="14" rx="2"/><path d="M3 10h18M9 10v9M15 10v9"/>',
  wifi: '<path d="M5 12.5a10 10 0 0 1 14 0M8 15.5a6 6 0 0 1 8 0M12 19h.01"/>',
  pulse: '<path d="M3 12h4l3-8 4 16 3-8h4"/>',
  right: '<path d="M9 6l6 6-6 6"/>',
  left: '<path d="M15 6l-6 6 6 6"/>',
  dl: '<path d="M12 4v11M7 11l5 5 5-5M5 20h14"/>',
  file: '<path d="M7 3h7l4 4v14H7zM14 3v4h4"/>',
  clock: '<circle cx="12" cy="12" r="8.5"/><path d="M12 7.5V12l3 2"/>',
  power: '<path d="M12 3v8M7 6.5a7.5 7.5 0 1 0 10 0"/>',
  blank: '<rect x="4" y="4" width="16" height="16" rx="3"/><rect x="10" y="10" width="4" height="4" rx="1"/>',
};
function icon(name, cls) {
  const s = document.createElementNS("http://www.w3.org/2000/svg", "svg");
  s.setAttribute("viewBox", "0 0 24 24");
  s.setAttribute("class", "i" + (cls ? " " + cls : ""));
  s.setAttribute("aria-hidden", "true");
  s.innerHTML = ICONS[name] || ICONS.blank;
  return s;
}
// Word mark: the logo of the display (band on top, two columns, the lower
// left one filled; proportions as drawLogo() in widgets/briefing/start.cpp
// for the cap height of the word, lines at least 2 px) and "InkTavla".
function brand(h) {
  const s = document.createElementNS("http://www.w3.org/2000/svg", "svg");
  s.setAttribute("viewBox", "0 0 20 18");
  s.setAttribute("aria-hidden", "true");
  s.innerHTML = '<path fill-rule="evenodd" d="M0 0h20v18H0zM2 2v5h16V2zM11 9v7h7V9z"/>';
  h.replaceChildren(s, "InkTavla");
}
document.querySelectorAll(".brand").forEach(brand);
// --- Pages of the widgets (widget.json -> web/widgets.js) ---------------------------
// Each widget's page comes from its description: the switch for the band,
// cards of fields, the secret with its test and places with search. What
// fields cannot do, the widget's settings.js draws as parts ("extra").
// Element ids: "<widget>-<key>".

for (const l of ["de", "en"]) Object.assign(TEXTS[l], WIDGET_TEXTS[l]);
const PAGES = {};  // widget id -> state of its page
const fieldId = (w, key) => w.id + "-" + key;
const hintOf = (f) => f.hint && el("p", { class: "hint", "data-t": f.hint });

function pageState(id, page) {
  const w = { id, page, extra: page.extra || {}, places: {}, secretChange: undefined };
  w.fields = (page.groups || []).flatMap((g) => g.fields.flatMap((f) => (f.type === "advanced" ? f.fields : f.mode ? [f.mode, f] : [f])));
  w.secret = w.fields.find((f) => f.type === "secret");
  w.input = (key) => $(fieldId(w, key));
  // undefined: unchanged, null: remove, text: new value.
  w.hasSecret = () => (w.secretChange === null ? false : !!w.secretChange || !!S.secrets[page.secret]);
  // Coordinates of a place from its fields (also the "Advanced" ones), if valid.
  w.coords = (key) => {
    const lat = parseNumber(w.input((key || "place") + "-lat").value), lon = parseNumber(w.input((key || "place") + "-lon").value);
    return lat !== null && lon !== null && lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180 ? { lat, lon } : null;
  };
  return w;
}

const FIELD_ELS = {
  text: (w, f) => [el("label", { for: fieldId(w, f.key), "data-t": f.label }),
    el("input", { id: fieldId(w, f.key), type: "text", maxlength: f.max }), hintOf(f)],
  switch: (w, f) => [el("div", { class: "sw" }, el("label", { for: fieldId(w, f.key), "data-t": f.label }),
    el("input", { id: fieldId(w, f.key), type: "checkbox", role: "switch" })), hintOf(f)],
  choice: (w, f) => (f.style === "seg" ? [el("span", { class: f.sep ? "label sep" : "label", "data-t": f.label }),
    el("div", { class: "seg", id: fieldId(w, f.key), onclick: (e) => {
      const b = e.target.closest("button");
      if (b) { segSet(e.currentTarget, b.dataset.v); setDirty(true); }
    } }, f.choices.map(([v, label, small]) => el("button", { type: "button", "data-v": String(v) },
      el("span", { "data-t": label }), small && el("small", {}, small)))), hintOf(f)]
    : [el("label", { for: fieldId(w, f.key), "data-t": f.label }), el("select", { id: fieldId(w, f.key) }), hintOf(f)]),
  // Room for the words, commas and spaces; a mode ("all except" / "only")
  // as a list box in the same row.
  list: (w, f) => [el("label", { for: fieldId(w, f.key), "data-t": f.label }),
    ((input) => (f.mode ? el("div", { class: "row" },
      el("select", { id: fieldId(w, f.mode.key), class: "mode", "data-label": f.mode.label }), input) : input))(
      el("input", { id: fieldId(w, f.key), type: "text", maxlength: f.max_items * (f.max_length + 8) })),
    el("p", { id: fieldId(w, f.key + "-err"), class: "err", hidden: true, "data-err": "" }), hintOf(f)],
  hint: (w, f) => [el("p", { class: "hint", "data-t": f.text })],
  part: (w, f) => w.extra.part(f.name, w),
  place: (w, f) => [f.label && el("span", { class: f.sep ? "label sep" : "label", "data-t": f.label }),
    el("div", { id: fieldId(w, (f.key || "place") + "-box") })],
  // Folded away: coordinates of a place, or ordinary fields.
  advanced: (w, f) => [el("details", {}, el("summary", { "data-t": "advanced" }), f.fields.flatMap((c) => {
    if (c.type !== "coords") return FIELD_ELS[c.type](w, c);
    const id = fieldId(w, c.place || "place");
    const coord = (which, label) => el("div", {}, el("label", { for: id + "-" + which, "data-t": label }),
      el("input", { id: id + "-" + which, type: "text", inputmode: "decimal", onchange: () => {
        const pos = w.coords(c.place);
        w.places[c.place || "place"] = pos ? { name: "", region: "", lat: pos.lat, lon: pos.lon } : null;
        renderPlace(w, w.fields.find((f) => f.type === "place" && f.key === c.place));
      } }));
    return [c.label && el("span", { class: "label", "data-t": c.label }),
      el("div", { class: "row" }, coord("lat", "latitude"), coord("lon", "longitude"))];
  }), f.fields.some((c) => c.type === "coords") && el("p", { id: fieldId(w, "coords-err"), class: "err", hidden: true, "data-err": "" }))],
  secret: (w, f) => {
    const id = fieldId(w, "secret");
    const input = el("input", { id, type: "password", autocomplete: "off", spellcheck: "false", placeholder: f.placeholder,
      oninput: () => { const v = w.page.spaces ? input.value : input.value.trim(); w.secretChange = v ? v : undefined; secretChanged(w); } });
    const test = f.test && el("button", { id: id + "-test", type: "button", "data-t": f.test, onclick: () => testSecret(w, test) });
    const remove = el("button", { class: "danger", id: id + "-remove", type: "button", "data-t": f.remove,
      onclick: () => { w.secretChange = null; input.value = ""; secretChanged(w); } });
    return [el("div", { class: "labelrow" }, el("label", { for: id, "data-t": f.label }), el("span", { class: "pill", id: id + "-state" })),
      input, hintOf(f),
      f.help && el("details", { id: id + "-help" }, el("summary", { "data-t": f.help.title }),
        el("ol", { class: "steps" }, f.help.steps.map((s) => el("li", { "data-h": s }))),
        el("p", { class: "hint", "data-t": f.help.note })),
      el("div", { class: "actions" }, test, remove), el("p", { id: id + "-result", role: "status", hidden: true })];
  },
};

// The page of a widget, built once at the start; the texts come with
// applyTexts() ("data-h" may hold links; a text that is no key is shown as
// it is, see t()).
function widgetSection(w) {
  const p = w.page;
  const section = el("section", { class: "page", "data-page": w.id, "data-title": p.name });
  if (p.band) {
    section.append(el("div", { class: "card", "data-band": w.id, hidden: true },
      el("div", { class: "sw" }, el("label", { for: "band-" + w.id, "data-t": p.band.label }),
        el("input", { id: "band-" + w.id, type: "checkbox", role: "switch", onchange: updateBandHints })),
      p.band.hint && el("p", { class: "hint", "data-t": p.band.hint, "data-hint-off": p.band.hint_off })));
  }
  for (const g of p.groups) {
    section.append(el("h2", { "data-t": g.title }),
      el("div", { class: "card" }, g.fields.flatMap((f) => FIELD_ELS[f.type](w, f))));
  }
  if (p.foot) section.append(el("p", { class: "hint foot", "data-h": p.foot }));
  return section;
}
for (const [id, page] of Object.entries(WIDGET_PAGES)) {
  const w = PAGES[id] = pageState(id, page);
  if (page.groups) $("secWifi").before(widgetSection(w));
  if (w.extra.init) w.extra.init(w);
}

// A note on the band switch that is only for when it is off (the weather).
function updateBandHints() {
  document.querySelectorAll("p[data-hint-off]").forEach((hint) => {
    const id = hint.closest("[data-band]").dataset.band, info = widgetInfo(id);
    hint.hidden = !(info && info.band) || $("band-" + id).checked;
  });
}

// Place: chosen card or search; the search stays open while the secret
// changes, a chosen hit closes it.
function renderPlace(w, f, keepClosed) {
  const key = f.key || "place", box = w.input(key + "-box"), place = w.places[key];
  const wasOpen = !keepClosed && box.querySelector(".search") && !box.querySelector(".search").hidden && place;
  box.replaceChildren();
  const results = el("div");
  const input = el("input", { type: "text", placeholder: t(f.placeholder),
    "aria-label": t(f.label || w.page.groups.find((g) => g.fields.includes(f)).title) });
  const searchButton = el("button", { type: "button", style: "flex:0 0 auto", onclick: () => run() }, t("search"));
  const locked = w.extra.locked && w.extra.locked(w);
  const form = el("div", { class: "search", hidden: !!place && !wasOpen },
    locked ? el("p", { class: "hint" }, locked) : el("div", { class: "row" }, input, searchButton),
    results);
  input.addEventListener("keydown", (e) => { if (e.key === "Enter") { e.preventDefault(); run(); } });
  async function run() {
    const q = input.value.trim();
    if (q.length < 2 || searchButton.classList.contains("busy")) return;
    results.replaceChildren(el("p", { class: "hint" }, el("span", { class: "spin" }), t("searching")));
    busy(searchButton, true);
    try {
      const hits = f.search ? await api(f.search + "?q=" + encodeURIComponent(q) + "&lang=" + lang) : await w.extra.search(q, f.key, w);
      if (!Array.isArray(hits)) { results.replaceChildren(el("p", { class: "err" }, hits)); return; }
      if (!hits.length) { results.replaceChildren(el("p", { class: "hint" }, t("noHits"))); return; }
      results.replaceChildren(el("div", { class: "hits" }, hits.map((h) =>
        el("button", { type: "button", onclick: () => {
          w.places[key] = h;
          if (f.name_key) w.input(f.name_key).value = clipBytes(h.name, w.fields.find((x) => x.key === f.name_key).max);
          w.input(key + "-lat").value = String(h.lat);
          w.input(key + "-lon").value = String(h.lon);
          if (w.extra.changed) w.extra.changed(w);
          setDirty(true);
          renderPlace(w, f, true);
        } }, el("b", {}, h.name), " ", el("small", {}, [h.region, h.country].filter(Boolean).join(", "))))));
    } catch (e) {
      if (e.status !== 401) results.replaceChildren(el("p", { class: "err" }, t("searchFailed")));
    } finally {
      busy(searchButton, false);
    }
  }
  if (place) {
    box.append(el("div", { class: "chosen" },
      el("div", {}, el("b", {}, place.name || (f.name_key && w.input(f.name_key).value) || "–"),
        el("small", {}, [place.region, fmtCoord(place.lat) + " / " + fmtCoord(place.lon)].filter(Boolean).join(" · "))),
      el("button", { type: "button", class: "quiet", onclick: () => { form.hidden = !form.hidden; if (!form.hidden) input.focus(); } }, t("change"))));
  } else {
    box.append(el("div", { class: "empty" }, t(f.empty)));
  }
  box.append(form);
}

// The secret: never shown, the display only tells whether it is set.
function secretChanged(w) {
  secretResult(w, "");
  secretState(w);
  for (const f of w.fields) if (f.type === "place") renderPlace(w, f);
  setDirty(true);
}
function secretState(w) {
  const id = fieldId(w, "secret"), saved = !!S.secrets[w.page.secret];
  let state = saved ? "set" : "unset";
  if (w.secretChange === null) state = "removing";
  else if (w.secretChange) state = "replacing";
  const pill = $(id + "-state");
  pill.textContent = t(w.secret.states[state]);
  pill.className = "pill" + (state === "set" ? "" : " off");
  $(id + "-remove").hidden = !saved || w.secretChange === null;
  if (w.secret.test) $(id + "-test").hidden = !w.hasSecret();
  // Without the secret the guide is open.
  const help = $(id + "-help");
  if (help && !w.hasSecret() && !help.dataset.seen) { help.open = true; help.dataset.seen = "1"; }
}
// A message below a button: ok (green) or an error, none without a text.
function say(out, text, ok) {
  out.textContent = text || "";
  out.className = ok ? "okmsg" : "err";
  out.hidden = !text;
}
const secretResult = (w, text, ok) => say($(fieldId(w, "secret-result")), text, ok);
const secretBad = (w, value) => !!value && !new RegExp(w.secret.check.pattern, "i").test(value);
// The test: the display tries the value typed in (without saving it), else
// the saved one; settings.js tells what the answer means.
async function testSecret(w, b) {
  if (b.classList.contains("busy")) return;
  const value = w.secretChange || "";
  if (secretBad(w, value)) return secretResult(w, t(w.secret.check.message));
  busy(b, true);
  secretResult(w, "");
  try {
    // The display stops after 30 s.
    secretResult(w, ...await w.extra.test(value, AbortSignal.timeout(45000), w));
  } catch (e) {
    if (!(e instanceof HttpError && e.status === 401)) secretResult(w, t("testNoAnswer"));
  } finally {
    busy(b, false);
  }
}

const FILL = {
  text: (w, f, c) => { w.input(f.key).value = typeof c[f.key] === "string" && c[f.key].trim() ? c[f.key] : f.default ? t(f.default) : ""; },
  switch: (w, f, c) => { w.input(f.key).checked = f.default ? c[f.key] !== false : c[f.key] === true; },
  choice: (w, f, c) => {
    const values = f.choices.map((ch) => (Array.isArray(ch) ? ch[0] : ch));
    let v = c[f.key];
    // Plain numbers keep a value of their own (from a file written by hand).
    if (!values.includes(v)) v = f.unit && Number.isInteger(v) ? v : f.default;
    if (f.style === "seg") return segSet(w.input(f.key), String(v));
    const all = values.includes(v) ? values : [...values, v].sort((a, b) => a - b);
    w.input(f.key).replaceChildren(...all.map((x) => {
      const ch = f.choices.find((y) => Array.isArray(y) && y[0] === x);
      return el("option", { value: x, selected: x === v }, ch ? t(ch[1]) : minutesText(x));
    }));
  },
  list: (w, f, c) => { w.input(f.key).value = Array.isArray(c[f.key]) ? c[f.key].filter((x) => typeof x === "string").join(", ") : ""; },
  secret: (w) => {
    w.secretChange = undefined;
    w.input("secret").value = "";
    secretResult(w, "");
    secretState(w);
  },
  place: (w, f, c) => {
    const key = f.key || "place", p = f.key ? c[f.key] || {} : c;
    const set = typeof p.latitude === "number" && typeof p.longitude === "number";
    w.places[key] = set ? { name: str(f.name_key ? c[f.name_key] : p.name), region: "", lat: p.latitude, lon: p.longitude } : null;
    w.input(key + "-lat").value = set ? String(p.latitude) : "";
    w.input(key + "-lon").value = set ? String(p.longitude) : "";
  },
};
function fillPage(w) {
  const c = sec(w.id);
  for (const f of w.fields) if (FILL[f.type]) FILL[f.type](w, f, c);
  for (const f of w.fields) if (f.type === "place") renderPlace(w, f);
  if (w.extra.fill) w.extra.fill(c, w);
}

// Only what differs from the defaults is stored.
const COLLECT = {
  text: (w, f, k, errors) => {
    const v = w.input(f.key).value.trim();
    if (bytes(v) > f.max) errors.push([fieldId(w, f.key), t("tooLong", { n: f.max })]);
    if (!v || (f.default && v === t(f.default))) delete k[f.key]; else k[f.key] = v;
  },
  switch: (w, f, k) => { if (w.input(f.key).checked === f.default) delete k[f.key]; else k[f.key] = !f.default; },
  choice: (w, f, k) => {
    let v = f.style === "seg" ? segValue(w.input(f.key)) : w.input(f.key).value;
    v = v === "" ? f.default : typeof f.default === "number" ? Number(v) : v;
    if (v === f.default && !f.keep) delete k[f.key]; else k[f.key] = v;
  },
  list: (w, f, k, errors) => {
    const words = w.input(f.key).value.split(",").map((x) => x.trim()).filter((x) => x);
    const err = fieldId(w, f.key + "-err");
    if (words.length > f.max_items) errors.push([err, t(f.too_many, { n: f.max_items })]);
    if (words.some((x) => bytes(x) > f.max_length)) errors.push([err, t("tooLong", { n: f.max_length })]);
    if (words.length) k[f.key] = words; else delete k[f.key];
  },
  secret: (w, f, k, errors) => { if (secretBad(w, w.secretChange)) errors.push([fieldId(w, "secret"), t(f.check.message)]); },
  place: (w, f, k, errors) => {
    const key = f.key || "place", pos = w.coords(f.key);
    if (!pos && (parseNumber(w.input(key + "-lat").value) !== null || parseNumber(w.input(key + "-lon").value) !== null)) {
      errors.push([fieldId(w, "coords-err"), t("coordinatesBad")]);
    } else if (!f.key) {
      if (pos) { k.latitude = pos.lat; k.longitude = pos.lon; } else { delete k.latitude; delete k.longitude; }
    } else if (!pos) {
      delete k[f.key];
    } else {
      const p = {}, name = w.places[key] && w.places[key].name;
      if (name) p.name = clipBytes(name, 32);
      p.latitude = pos.lat;
      p.longitude = pos.lon;
      k[f.key] = p;
    }
  },
};
function collectPage(w, c, errors) {
  const k = c.widgets[w.id] = c.widgets[w.id] || {};
  for (const f of w.fields) if (COLLECT[f.type]) COLLECT[f.type](w, f, k, errors);
  if (w.extra.collect) w.extra.collect(k, errors, w);
  if (!Object.keys(k).length) delete c.widgets[w.id];
}

// Line on the overview: the provider and the secret (whether it is set) or
// the place.
function widgetSummary(w) {
  if (w.extra.summary) return w.extra.summary(w);
  const place = w.fields.find((f) => f.type === "place" && f.name_key);
  if (w.secret) return [w.page.provider, t(w.secret.states[w.hasSecret() ? "set" : "unset"])];
  if (!place) return [w.page.provider];
  const lat = parseNumber(w.input("place-lat").value), lon = parseNumber(w.input("place-lon").value);
  return [w.page.provider, lat === null ? t("noPlace")
    : short(w.input(place.name_key).value.trim() || (w.places.place && w.places.place.name) || fmtCoord(lat) + " / " + fmtCoord(lon))];
}
// Widgets that cannot show anything yet: a required secret or place is
// missing.
const needsSetup = (w) => (w.extra.needsSetup ? w.extra.needsSetup(w)
  : w.fields.some((f) => f.required && (f.type === "secret" ? !w.hasSecret() : !w.coords(f.key))));

function parseNumber(text) {
  const s = String(text).trim().replace(",", ".");
  if (!s) return null;
  const v = Number(s);
  return Number.isFinite(v) ? v : NaN;
}
function fmtCoord(v) { return Number(v).toLocaleString(lang === "en" ? "en-GB" : "de-DE", { maximumFractionDigits: 4 }); }
function minutesText(m) {
  return m % 60 === 0 && m >= 60 ? m / 60 + " h" : m + " min";
}

// Head of every page but the overview: back link and title.
document.querySelectorAll("main .page[data-title]").forEach((p) => {
  p.prepend(el("header", { class: "ph" },
    el("a", { class: "back", href: "#/", onclick: back }, icon("left"), el("span", { "data-t": "overview" })),
    el("h1", { tabindex: "-1", "data-t": p.dataset.title })));
});

function applyTexts() {
  document.documentElement.lang = lang;
  // The page "System" is always English (see te() below).
  document.querySelectorAll("[data-t]").forEach((e) => {
    e.textContent = e.closest("#secSystem") ? te(e.dataset.t) : t(e.dataset.t);
  });
  // Names of controls without a visible label of their own.
  document.querySelectorAll("[data-label]").forEach((e) => { e.setAttribute("aria-label", t(e.dataset.label)); });
  // Texts of widget.json that may hold links.
  document.querySelectorAll("[data-h]").forEach((e) => { e.innerHTML = t(e.dataset.h); });
}
function show(id) {
  for (const v of ["loading", "login", "closed", "restarting", "main"]) $(v).hidden = v !== id;
  $("bar").hidden = id !== "main";
  if (id === "main" && page !== null) updateBar();
}
function segSet(seg, value) {
  seg.querySelectorAll("button").forEach((b) => b.setAttribute("aria-pressed", String(b.dataset.v === value)));
}
function segValue(seg) {
  const b = seg.querySelector("button[aria-pressed=true]");
  return b ? b.dataset.v : "";
}
function hhmm(date) {
  return date.toLocaleTimeString(lang === "en" ? "en-GB" : "de-DE", { hour: "2-digit", minute: "2-digit" });
}

// --- Talking to the display -----------------------------------------------------

class HttpError extends Error {
  constructor(status, body) { super("HTTP " + status); this.status = status; this.body = body; }
}
async function api(path, options) {
  const o = options || {};
  const init = { method: o.method || "GET", headers: {}, credentials: "same-origin" };
  if (o.json !== undefined) {
    init.headers["Content-Type"] = "application/json";
    init.body = JSON.stringify(o.json);
  }
  if (o.signal) init.signal = o.signal;
  const r = await fetch(path, init);
  const text = await r.text();
  let body = null;
  try { body = text ? JSON.parse(text) : null; } catch (e) { body = text; }
  if (r.status === 401) { pageClosed(body); throw new HttpError(401, body); }
  if (!r.ok) throw new HttpError(r.status, body);
  if (!o.passive) touched();
  return body;
}

// Feedback for buttons. Every button gets the class "pressed" for at least
// 150 ms after a press (a tap is often shorter than :active, and Safari
// shows :active on touch only with a touch listener); the style is in
// style.css. busy() shows a spinner in a button while it waits for the
// display; a busy button cannot be pressed again.
document.addEventListener("pointerdown", (e) => {
  const b = e.target.closest("button");
  if (!b || b.disabled) return;
  b.classList.add("pressed");
  const release = () => setTimeout(() => b.classList.remove("pressed"), 150);
  document.addEventListener("pointerup", release, { once: true });
  document.addEventListener("pointercancel", release, { once: true });
});
document.addEventListener("touchstart", () => {}, { passive: true });
function busy(button, on) {
  if (!button) return;
  button.classList.toggle("busy", on);
  if (on) button.setAttribute("aria-busy", "true");
  else button.removeAttribute("aria-busy");
}

// --- State ----------------------------------------------------------------------

let S = null;          // state from the display
let config = {};       // configuration as loaded (other settings are kept as they are)
let closesAt = 0;      // ms (local clock)
let dirty = false;
let saving = false;
function touched() {
  if (S) closesAt = Date.now() + S.timeout_s * 1000;
  showOpenUntil();
}
function showOpenUntil() {
  $("openUntil").textContent = closesAt ? t("openUntil") + " " + hhmm(new Date(closesAt)) : "";
}
function setDirty(on) {
  dirty = on;
  if (!on) armClose(false);
  const bar = $("bar");
  bar.className = "bar" + (on ? " dirty" : "");
  $("barText").textContent = on ? t("unsaved") : t("noChanges");
  $("save").disabled = !on || saving;
  updateBar();
  if (page !== null) refreshHome();
}
// body: the reply to a request (401); "replaced" means another device has
// logged in with the code, which ends this session.
function pageClosed(body) {
  if ($("restarting").hidden === false) return;
  if (S && !$("main").hidden) {
    show("closed");
    $("closed").querySelector(".hint").textContent = t(body && body.replaced ? "replacedHint" : "closedHint");
  }
}

// --- Start ------------------------------------------------------------------------

async function start() {
  applyTexts();
  const params = new URLSearchParams(location.search);
  const code = params.get("code");
  let refused = false;
  if (code) {
    history.replaceState(null, "", location.pathname + location.hash);
    try { await api("api/login", { method: "POST", json: { code } }); } catch (e) { refused = e.status === 403; }
  }
  await loadState();
  if (refused && !$("login").hidden) {
    $("loginError").textContent = t("codeExpired");
    $("loginError").hidden = false;
  }
}

function showClosed(text) {
  show("closed");
  $("closed").querySelector(".hint").textContent = text;
}
async function loadState() {
  let r;
  try {
    r = await fetch("api/state", { credentials: "same-origin" });
  } catch (e) {
    return showClosed(t("connectionLost"));
  }
  const body = await r.json().catch(() => null);
  if (!body || (!r.ok && r.status !== 401)) return showClosed(t("loadFailed", { s: r.status }));
  if (r.status === 401) {
    lang = body.lang === "en" ? "en" : "de";
    applyTexts();
    show(body.open ? "login" : "closed");
    if (body.open && body.replaced) {
      $("loginError").textContent = t("replacedLogin");
      $("loginError").hidden = false;
    }
    if (body.open) $("code").focus();
    return;
  }
  S = body;
  lang = S.lang === "en" ? "en" : "de";
  applyTexts();
  closesAt = Date.now() + S.closes_in_s * 1000;
  config = usable(S.config);
  // The card "Zustand" first: the display answers one request after the
  // other, and the forms ask for slow things (the lines of a station).
  loadStatus();
  let broken = false;
  try {
    fillForm();
  } catch (e) {
    console.error(e);
    broken = true;
    config = {};
    fillForm();
  }
  show("main");
  setDirty(false);
  baseline = areaState();
  if (broken) {
    $("issues").replaceChildren(el("p", {}, t("fillFailed")));
    $("issues").hidden = false;
    setDirty(true);
  }
  route();
  showOpenUntil();
}

$("login").addEventListener("submit", async (e) => {
  e.preventDefault();
  $("loginError").hidden = true;
  try {
    await api("api/login", { method: "POST", json: { code: $("code").value } });
    await loadState();
  } catch (err) {
    if (err.status === 403) {
      $("loginError").textContent = t("loginWrong");
      $("loginError").hidden = false;
      $("code").select();
    } else {
      show("closed");
    }
  }
});

async function closePage() {
  try { await api("api/close", { method: "POST", passive: true }); } catch (e) { /* closed anyway */ }
  S = null;
  dirty = false;  // discarded: leaving the browser needs no warning now
  show("closed");
}
// With unsaved changes the first tap only warns: the button turns red and
// reads "Close anyway". Any other tap (except on Save) or Esc takes it back.
function armClose(on) {
  const b = $("closeButton");
  b.classList.toggle("armed", on);
  b.dataset.t = on ? "closeAnyway" : "close";
  b.textContent = t(b.dataset.t);
  $("closeAsk").hidden = !on;
  document.querySelector("header.top .open").classList.toggle("armed", on);
}
$("closeButton").addEventListener("click", () => {
  if (!dirty || $("closeButton").classList.contains("armed")) return closePage();
  armClose(true);
});
document.addEventListener("click", (e) => {
  if (e.target.closest("#closeButton, #save")) return;
  armClose(false);
}, true);
document.addEventListener("keydown", (e) => { if (e.key === "Escape") armClose(false); });

// Checks once a minute whether the page is still open (does not count as
// an action).
setInterval(async () => {
  if (!S || $("main").hidden) return;
  try {
    const r = await api("api/ping", { passive: true });
    closesAt = Date.now() + r.closes_in_s * 1000;
    showOpenUntil();
  } catch (e) { /* 401 shows "closed" */ }
}, 60000);

// --- Filling the forms ------------------------------------------------------------

const sec = (name) => (config.widgets && config.widgets[name]) || {};

// The switch "widgets.<id>.band" at the top of a widget's page, only for
// widgets that tell they have something for the band (default: on, unless
// the widget says "band_default": false); only the other value is stored.
const bandDefault = (info) => info.band_default !== false;
function fillBand() {
  document.querySelectorAll("[data-band]").forEach((row) => {
    const id = row.dataset.band, info = widgetInfo(id);
    row.hidden = !(info && info.band);
    const band = sec(id).band;
    row.querySelector("input").checked = typeof band === "boolean" ? band : !!info && bandDefault(info);
  });
  updateBandHints();
}
function collectBand(c) {
  document.querySelectorAll("[data-band] input").forEach((box) => {
    const id = box.closest("[data-band]").dataset.band, info = widgetInfo(id);
    if (!info || !info.band) return;  // nothing to switch: the entry stays as it is
    const section = c.widgets[id] = c.widgets[id] || {};
    if (box.checked === bandDefault(info)) delete section.band; else section.band = box.checked;
  });
}

function fillForm() {
  fillBand();
  for (const w of Object.values(PAGES)) fillPage(w);
  fillDisplay();
  fillWifi();
  fillDevice();
  $("issues").hidden = true;
}

// --- Display -----------------------------------------------------------------------

// Widgets of the columns from left to right; their number is the layout
// (two: band + 2, three: band + 3). In band + 3 wideAt is the column that
// is wide.
let slotIds = [];
let wideAt = 0;

function fillDisplay() {
  const layout = config.layout || {};
  const slots = Array.isArray(layout.slots) ? layout.slots.filter((id) => typeof id === "string") : [];
  slotIds = S.layouts.some((l) => l.steps.length === slots.length) ? slots : ["mvg", "calendar", "weather"];
  // "wide" counts from 1; a file without it: where a widget needs the wide
  // column, otherwise the first - the same rule as on the display.
  const need = slotIds.findIndex((id) => widgetInfo(id) && STEPS.indexOf(widgetInfo(id).min) >= 1);
  wideAt = Number.isInteger(layout.wide) && layout.wide >= 1 && layout.wide <= slotIds.length ? layout.wide - 1 : Math.max(need, 0);
  renderLayout();
  $("language").value = config.language === "en" ? "en" : "de";
  const refresh = (config.display && config.display.full_refresh_minutes) || 360;
  const choices = REFRESH_CHOICES.includes(refresh) ? REFRESH_CHOICES : [...REFRESH_CHOICES, refresh].sort((a, b) => a - b);
  $("fullRefresh").replaceChildren(...choices.map((m) =>
    el("option", { value: m, selected: m === refresh }, minutesText(m))));
  $("dividers").checked = layout.dividers !== false;  // on by default
}

// --- Layout ------------------------------------------------------------------------
// The display tells which layouts there are, how wide their columns are
// (steps S, M, L) and the smallest step of every widget (S.layouts, S.steps,
// S.widgets, S.screen); the sketches are drawn from that.

const STEPS = ["S", "M", "L"];
function widgetInfo(id) { return S.widgets.find((w) => w.id === id); }
// Steps of the columns: in band + 3 the wide step at wideAt.
function columnSteps() {
  const layout = S.layouts.find((l) => l.steps.length === slotIds.length) || S.layouts[0];
  if (!layout.wide) return layout.steps.slice();
  const steps = layout.steps.filter((s) => s !== layout.wide);
  steps.splice(wideAt, 0, layout.wide);
  return steps;
}
// Unknown widgets (a file written by hand) fit everywhere here; the display
// reports them.
function fits(id, step) { return !widgetInfo(id) || STEPS.indexOf(widgetInfo(id).min) <= STEPS.indexOf(step); }
// Columns of a sketch; their widths include the margins and half the gaps,
// like the areas of the display.
function sketchColumns(steps, content) {
  const m = S.screen.margin, g = S.screen.gap / 2;
  return el("div", { class: "cols" }, steps.map((step, i) => {
    const w = (i ? g : m) + S.steps[step] + (i < steps.length - 1 ? g : m);
    return el("div", { class: "col", style: "flex:" + w + " 0 0" }, content ? content(step, i) : null);
  }));
}
// Band of the sketch: an example in the language of the display, like the
// band of the display (date and time of this device, the sentence, the
// weather picture). The sentence follows the switches "... im Satz des
// Bands nennen"; without a place for the weather the display shows a
// placeholder instead of the weather picture. Like the
// display (2026-11-24) one widget alone tells more, with two or three each
// takes its form from widget.json ("sketch"), in the order of the rank.
// With nothing to say the greeting names the weekday (fixed examples, not
// measured).
function bandSketch() {
  const l = $("language").value === "en" ? "en" : "de", x = (key) => TEXTS[l][key];
  const loc = l === "en" ? "en-GB" : "de-DE", now = new Date(), h = now.getHours();
  const date = now.toLocaleDateString(loc, { weekday: "long" }) + ", " + now.getDate() + (l === "en" ? " " : ". ") +
    now.toLocaleDateString(loc, { month: "long" }) + " · " + hhmm(now);
  const has = (id) => slotIds.includes(id), on = (id) => !!widgetInfo(id) && widgetInfo(id).band && $("band-" + id).checked;
  const greeting = h < 11 ? "exMorning" : h < 18 ? "exDay" : "exEvening";
  const parts = S.widgets.filter((w) => PAGES[w.id] && on(w.id) && (has(w.id) || w.band_alone))
    .map((w) => PAGES[w.id].page.sketch).sort((a, b) => a.rank - b.rank);
  const form = parts.length === 1 ? "alone" : parts.length === 2 ? "pair" : "many";
  const sentence = parts.length
    ? [x(greeting), ...parts.map((p) => x(p[form]))]
    : [x(greeting + "Alone").replace("{day}", now.toLocaleDateString(loc, { weekday: "long" }))];
  const none = !S.widgets.some((w) => w.band_alone && PAGES[w.id] && !needsSetup(PAGES[w.id]));
  return el("div", { class: "band" + (none ? " none" : ""), "aria-hidden": "true" },
    el("div", {}, el("small", {}, date), el("p", {}, sentence.join(" "))),
    el("div", { class: "bw" }, icon("cloud"), el("span", {}, none ? "–°" : "6°")));
}
function renderLayout() {
  $("layouts").replaceChildren(...S.layouts.map((l) => {
    const n = l.steps.length;
    return el("button", { type: "button", "aria-pressed": String(n === slotIds.length), onclick: () => chooseLayout(n) },
      el("div", { class: "mini" }, el("div", { class: "band" }), sketchColumns(l.steps)), t("nWidgets", { n }));
  }));
  const steps = columnSteps(), n = slotIds.length;
  const placeName = (i) => t("placeName", { n: i + 1, kind: t(steps[i] === "S" ? "placeNarrow" : "placeWide"), step: steps[i] });
  // One row per place: its width and a select with the widgets that fit;
  // one from another place swaps with this one if it fits there.
  $("slotPick").replaceChildren(...slotIds.map((current, i) => {
    const options = S.widgets.filter((w) => {
      const j = slotIds.indexOf(w.id);
      return fits(w.id, steps[i]) && (j < 0 || j === i || fits(current, steps[j]));
    }).map((w) => {
      const j = slotIds.indexOf(w.id);
      const name = j >= 0 && j !== i ? t("swapWith", { name: widgetNameWithProvider(w.id), n: j + 1 })
        : widgetNameWithProvider(w.id);
      return el("option", { value: w.id, selected: w.id === current }, name);
    });
    // From a file written by hand: an unknown widget or one that does not fit.
    if (!options.some((o) => o.selected)) options.push(el("option", { value: current, selected: true }, widgetName(current)));
    const select = el("select", { id: "slot" + i, "aria-label": placeName(i), onchange: () => {
      const j = slotIds.indexOf(select.value);
      if (j >= 0 && j !== i) slotIds[j] = slotIds[i];
      slotIds[i] = select.value;
      layoutChanged();
      $("slot" + i).focus();
    } }, options);
    return el("div", { class: "place" }, el("span", { class: "num", "aria-hidden": "true" }, String(i + 1)),
      el("label", { for: "slot" + i, "aria-hidden": "true" }, el("b", {}, t(steps[i] === "S" ? "placeNarrow" : "placeWide")), " (" + steps[i] + ")"),
      select);
  }));
  // The sketch, true to scale; below it arrows move a place with its width.
  $("sketch").replaceChildren(bandSketch(), sketchColumns(steps, (step, i) =>
    el("div", { class: "slot" }, icon(pageIcon(slotIds[i])), el("b", {}, widgetName(slotIds[i])),
      widgetProvider(slotIds[i]) && el("small", { class: "provider" }, widgetProvider(slotIds[i])),
      el("small", {}, S.steps[step] + " px"))));
  $("moves").replaceChildren(sketchColumns(steps, (step, i) => el("div", { class: "pair" },
    el("button", { type: "button", disabled: i === 0, "aria-label": t("moveLeft", { place: placeName(i) }), onclick: () => movePlace(i, -1) }, icon("left")),
    el("button", { type: "button", disabled: i === n - 1, "aria-label": t("moveRight", { place: placeName(i) }), onclick: () => movePlace(i, 1) }, icon("right")))));
}
// Swaps place i with its neighbour: the widget and the width go together.
function movePlace(i, d) {
  const k = i + d;
  [slotIds[i], slotIds[k]] = [slotIds[k], slotIds[i]];
  if (wideAt === i) wideAt = k; else if (wideAt === k) wideAt = i;
  layoutChanged();
  const next = $("moves").querySelectorAll("button")[2 * k + (d > 0 ? 1 : 0)];
  (next && !next.disabled ? next : $("moves").querySelectorAll("button")[2 * k + (d > 0 ? 0 : 1)]).focus();
}
// Another layout. Band + 2: the wide place and the first other one stay.
// Band + 3: the place of a widget that needs the wide column becomes the
// wide one (a second such widget goes), otherwise the first; a widget that
// is not shown yet and fits narrow fills the third place.
function chooseLayout(n) {
  if (n === slotIds.length) return;
  const wide = (id) => !fits(id, "S");
  if (n === 2) {
    const other = slotIds.findIndex((id, i) => i !== wideAt);
    slotIds = slotIds.filter((id, i) => i === wideAt || i === other);
  } else {
    const first = slotIds.findIndex(wide);
    const ids = slotIds.filter((id, i) => !wide(id) || i === first);
    for (const w of S.widgets) if (ids.length < n && !ids.includes(w.id) && fits(w.id, "S")) ids.push(w.id);
    slotIds = ids;
    wideAt = Math.max(slotIds.findIndex(wide), 0);
  }
  layoutChanged();
}
$("language").addEventListener("change", renderLayout);
function layoutChanged() {
  renderLayout();
  setDirty(true);
}
function widgetName(id) {
  return PAGES[id] ? t(PAGES[id].page.name) : id;
}
// The service a widget's data comes from ("MVG", "Open-Meteo"), shown small
// on the layout page so that "Departures" is not taken for any city. Left
// out where the name says it already ("WLAN" in "WLAN-QR-Code").
function widgetProvider(id) {
  const provider = PAGES[id] ? PAGES[id].page.provider : "";
  return provider && !widgetName(id).toLowerCase().includes(provider.toLowerCase()) ? provider : "";
}
function widgetNameWithProvider(id) {
  const provider = widgetProvider(id);
  return provider ? widgetName(id) + " · " + provider : widgetName(id);
}

// --- Wi-Fi ----------------------------------------------------------------------------

// Signal strength as four bars (drawn by CSS) and a word.
function bars(rssi) {
  const level = rssi >= -60 ? 4 : rssi >= -70 ? 3 : rssi >= -80 ? 2 : 1;
  const icon = el("span", { class: "bars", "data-level": String(level), "aria-hidden": "true" },
    el("i"), el("i"), el("i"), el("i"));
  return [icon, t(level === 4 ? "good" : level === 3 ? "fair" : "weak")];
}
function fillWifi() {
  const w = S.wifi || {};
  const [b, word] = bars(w.rssi || -100);
  $("wifiInfo").replaceChildren(
    el("dt", {}, t("wifiConnected")), el("dd", {}, w.ssid || "–"),
    el("dt", {}, t("signal")), el("dd", {}, w.rssi ? [b, " " + word + " (" + w.rssi + " dBm)"] : "–"),
    el("dt", {}, t("address")), el("dd", {}, w.ip || "–"));
  $("wifiNets").replaceChildren();
  $("wifiNets").hidden = true;
  $("wifiResult").hidden = true;
}
$("wifiScan").addEventListener("click", async () => {
  const box = $("wifiNets");
  box.hidden = false;
  box.replaceChildren(el("p", { class: "hint", style: "padding:8px 10px;margin:0" }, el("span", { class: "spin" }), t("wifiScanning")));
  busy($("wifiScan"), true);
  try {
    const nets = await api("api/wifi/scan");
    box.replaceChildren(...nets.map((n) => {
      const [b] = bars(n.rssi);
      return el("button", { type: "button", "aria-pressed": "false", onclick: (e) => {
        box.querySelectorAll("button").forEach((x) => x.setAttribute("aria-pressed", String(x === e.currentTarget)));
        $("wifiSsid").value = n.ssid;
        $("wifiPassword").focus();
      } }, n.ssid + (n.secure ? "" : " (" + t("openNet") + ")"), b);
    }));
    if (!nets.length) box.replaceChildren(el("p", { class: "hint", style: "padding:8px 10px;margin:0" }, t("noHits")));
  } catch (e) {
    if (e.status !== 401) box.replaceChildren(el("p", { class: "err", style: "padding:8px 10px;margin:0" }, t("searchFailed")));
  } finally {
    busy($("wifiScan"), false);
  }
});
$("wifiTest").addEventListener("click", async () => {
  const result = $("wifiResult");
  const ssid = $("wifiSsid").value.trim();
  if (!ssid) { result.textContent = t("wifiNameMissing"); result.className = "err"; result.hidden = false; return; }
  result.className = "hint";
  result.replaceChildren(el("span", { class: "spin" }), t("wifiTesting"));
  result.hidden = false;
  $("wifiTest").disabled = true;
  try {
    await api("api/wifi", { method: "POST", json: { ssid, password: $("wifiPassword").value } });
  } catch (e) {
    $("wifiTest").disabled = false;
    if (e.status !== 401) { result.className = "err"; result.textContent = t("wifiFailed"); }
    return;
  }
  // The display leaves the network now: ask until it answers again (old
  // network) or give up (it restarted in the new network).
  const startedAt = Date.now();
  const poll = async () => {
    try {
      const r = await fetch("api/wifi/status", { credentials: "same-origin" });
      const s = await r.json();
      if (s.state === "testing") { setTimeout(poll, 2000); return; }
      $("wifiTest").disabled = false;
      result.className = s.state === "failed" ? "err" : "hint";
      result.textContent = s.state === "failed" ? t("wifiFailed") : t("wifiOk");
    } catch (e) {
      if (Date.now() - startedAt < 60000) { setTimeout(poll, 2000); return; }
      result.className = "hint";
      result.textContent = t("wifiOk");
    }
  };
  setTimeout(poll, 3000);
});

// --- Device -----------------------------------------------------------------------------

function duration(s, tr = t) {
  const d = Math.floor(s / 86400), h = Math.floor((s % 86400) / 3600), m = Math.floor((s % 3600) / 60);
  if (d) return d + " " + tr("days") + ", " + h + " " + tr("hours");
  if (h) return h + " " + tr("hours") + " " + m + " " + tr("minutesShort");
  return m + " " + tr("minutesShort");
}
function fillDevice() {
  // Uptime, memory and the like are in the tab "System" (state); here only
  // what is needed to act: the installed version next to the update.
  $("firmwareVersion").textContent = t("installedVersion", { v: (S.device || {}).firmware || "–" });
  const tz = config.time_zone || DEFAULT_TZ;
  const known = TIME_ZONES.some(([v]) => v === tz);
  $("timeZone").replaceChildren(
    ...TIME_ZONES.map(([v, names]) => el("option", { value: v, selected: v === tz }, names[lang])),
    el("option", { value: "", selected: !known }, t("tzCustom")));
  $("timeZoneCustom").value = known ? "" : tz;
  $("timeZoneCustom").hidden = known;
  $("timeZoneHint").hidden = known;
  $("ntpServer").value = config.ntp_server || "pool.ntp.org";
  $("uploadResult").hidden = true;
  $("firmwareResult").hidden = true;
  $("updateResult").hidden = true;
  $("updateOffer").hidden = true;
  $("resetConfirm").hidden = true;
}
$("timeZone").addEventListener("change", (e) => {
  const custom = e.target.value === "";
  $("timeZoneCustom").hidden = !custom;
  $("timeZoneHint").hidden = !custom;
  if (custom) $("timeZoneCustom").focus();
});
$("uploadButton").addEventListener("click", () => $("uploadFile").click());
$("uploadFile").addEventListener("change", async (e) => {
  const file = e.target.files[0];
  e.target.value = "";
  if (!file) return;
  const out = $("uploadResult");
  out.hidden = false;
  try {
    const parsed = JSON.parse(await file.text());
    if (!isObject(parsed)) throw new Error("not an object");
    const before = buildConfig().config;
    try {
      config = usable(parsed);
      fillForm();
    } catch (err) {
      config = before;
      fillForm();
      throw err;
    }
    setDirty(true);
    out.className = "hint";
    out.textContent = t("uploadLoaded");
  } catch (err) {
    out.className = "err";
    out.textContent = t("uploadBad");
  }
});
// Reasons from the display (core/firmware_writer.h, settings_server.cpp).
const FIRMWARE_ERRORS = {
  "not an InkTavla firmware": { de: "keine InkTavla-Firmware", en: "not an InkTavla firmware" },
  "not an ESP32-S3 firmware image": { de: "keine Firmware für den ESP32-S3", en: "not a firmware for the ESP32-S3" },
  "the image is not valid": { de: "die Datei ist beschädigt", en: "the file is damaged" },
  "the file is too large": { de: "die Datei ist zu groß", en: "the file is too large" },
  "cannot start the update": { de: "das Update ließ sich nicht starten", en: "the update could not start" },
  "cannot write to flash": { de: "Schreiben in den Speicher fehlgeschlagen", en: "writing to the flash failed" },
  "upload aborted": { de: "Übertragung abgebrochen", en: "upload aborted" },
  "an update is already running": { de: "es läuft schon ein Update", en: "an update is already running" },
  "check for updates first": { de: "bitte zuerst nach Updates suchen", en: "please check for updates first" },
  "the release has no firmware.bin": { de: "das Release enthält keine firmware.bin", en: "the release has no firmware.bin" },
  "no connection": { de: "keine Verbindung zu GitHub", en: "no connection to GitHub" },
  "download incomplete": { de: "Download unvollständig", en: "download incomplete" },
  "not enough memory": { de: "zu wenig Speicher", en: "not enough memory" },
};
function firmwareError(error) {
  return FIRMWARE_ERRORS[error] ? FIRMWARE_ERRORS[error][lang] : error;
}

// Update button: asks the display, which asks GitHub (core/update_check.h).
let offeredVersion = null;
function firmwareButtons(enabled) {
  $("updateCheck").disabled = !enabled;
  $("updateInstall").disabled = !enabled;
  $("firmwareButton").disabled = !enabled;
}
$("updateCheck").addEventListener("click", async () => {
  const out = $("updateResult");
  out.hidden = false;
  out.className = "hint";
  out.textContent = t("updateChecking");
  $("updateOffer").hidden = true;
  offeredVersion = null;
  firmwareButtons(false);
  busy($("updateCheck"), true);
  try {
    const r = await api("api/update/check");
    const vars = { i: r.installed || "–", v: r.latest || "–", s: r.http_status || "?" };
    const texts = {
      available: "updateAvailable", up_to_date: "updateUpToDate", newer_installed: "updateNewerInstalled",
      no_release: "updateNoRelease", not_found: "updateNotFound", no_connection: "updateNoConnection",
    };
    out.textContent = t(texts[r.status] || "updateUnexpected", vars);
    out.className = r.status === "no_connection" || !texts[r.status] ? "err" : "hint";
    if (r.status === "available") {
      offeredVersion = r.latest;
      const notes = typeof r.notes_url === "string" && r.notes_url.startsWith("https://github.com/");
      $("updateNotes").hidden = !notes;
      if (notes) $("updateNotes").href = r.notes_url;
      $("updateOffer").hidden = false;
    }
  } catch (e) {
    if (e.status === 401) return;
    out.className = "err";
    let error = e.body && e.body.error;
    out.textContent = error ? t("firmwareFailed", { e: firmwareError(error) }) : t("connectionLost");
  } finally {
    busy($("updateCheck"), false);
    firmwareButtons(true);
  }
});
$("updateInstall").addEventListener("click", async () => {
  if (!offeredVersion) return;
  const out = $("updateResult");
  out.className = "hint";
  out.textContent = t("updateDownloading", { p: "0 %" });
  firmwareButtons(false);
  const failed = (error) => {
    out.className = "err";
    out.textContent = t("firmwareFailed", { e: firmwareError(error) });
    firmwareButtons(true);
  };
  try {
    await api("api/update/install", { method: "POST", json: { version: offeredVersion } });
  } catch (e) {
    if (e.status !== 401) failed((e.body && e.body.error) || t("connectionLost"));
    return;
  }
  let misses = 0;
  const poll = async () => {
    try {
      const s = await api("api/update/status", { passive: true });
      misses = 0;
      if (s.state === "done") { waitForRestart(); return; }
      if (s.state === "failed") { failed(s.error || "?"); return; }
      const p = s.total ? Math.floor((s.bytes / s.total) * 100) + " %" : Math.floor(s.bytes / 1024) + " KB";
      out.textContent = t("updateDownloading", { p });
    } catch (e) {
      if (e.status === 401) return;
      // The display may already be restarting.
      if (++misses >= 5) { waitForRestart(); return; }
    }
    setTimeout(poll, 1000);
  };
  setTimeout(poll, 1000);
});

// Firmware: upload with progress (XMLHttpRequest reports it, fetch does not).
$("firmwareButton").addEventListener("click", () => $("firmwareFile").click());
$("firmwareFile").addEventListener("change", (e) => {
  const file = e.target.files[0];
  e.target.value = "";
  if (!file) return;
  const out = $("firmwareResult");
  out.hidden = false;
  if (!/\.bin$/i.test(file.name)) { out.className = "err"; out.textContent = t("firmwareNotBin"); return; }
  const form = new FormData();
  form.append("firmware", file, file.name);
  const xhr = new XMLHttpRequest();
  xhr.open("POST", "api/firmware");
  $("firmwareButton").disabled = true;
  out.className = "hint";
  out.textContent = t("firmwareUploading", { p: 0 });
  xhr.upload.onprogress = (p) => {
    if (p.lengthComputable) out.textContent = t("firmwareUploading", { p: Math.floor((p.loaded / p.total) * 100) });
  };
  xhr.onload = () => {
    $("firmwareButton").disabled = false;
    if (xhr.status === 200) { waitForRestart(); return; }
    if (xhr.status === 401) { pageClosed(); return; }
    let error = "HTTP " + xhr.status;
    try { error = JSON.parse(xhr.responseText).error || error; } catch (err) { /* keep */ }
    out.className = "err";
    out.textContent = t("firmwareFailed", { e: firmwareError(error) });
  };
  xhr.onerror = () => {
    $("firmwareButton").disabled = false;
    out.className = "err";
    out.textContent = t("firmwareFailed", { e: t("connectionLost") });
  };
  xhr.send(form);
});

$("restart").addEventListener("click", async () => {
  try { await api("api/restart", { method: "POST" }); waitForRestart(); } catch (e) { /* shown */ }
});
$("reset").addEventListener("click", () => { $("resetConfirm").hidden = false; });
$("resetNo").addEventListener("click", () => { $("resetConfirm").hidden = true; });
$("resetYes").addEventListener("click", async () => {
  try { await api("api/reset", { method: "POST" }); waitForRestart(); } catch (e) { /* shown */ }
});

// Any change in a form field counts.
document.querySelector("main").addEventListener("input", (e) => {
  if (e.target.closest("#wifiChange") || e.target.type === "file" || e.target.id === "code") return;
  setDirty(true);
});
document.querySelector("main").addEventListener("change", (e) => {
  if (e.target.closest("#wifiChange") || e.target.type === "file") return;
  setDirty(true);
});

// --- Building and checking the configuration -------------------------------------

// The configuration from the forms; settings without a form field stay as
// they were. Returns {config, errors: [[element id or null, message]]}.
function buildConfig() {
  const c = clone(config);
  const errors = [];
  const check = (id, max) => {
    const v = $(id).value.trim();
    if (bytes(v) > max) errors.push([id, t("tooLong", { n: max })]);
    return v;
  };
  c.version = 1;
  c.widgets = c.widgets || {};

  collectBand(c);

  for (const w of Object.values(PAGES)) collectPage(w, c, errors);

  // Display
  c.layout = c.layout || {};
  c.layout.slots = slotIds.slice();
  if (slotIds.length === 3) c.layout.wide = wideAt + 1; else delete c.layout.wide;
  if ($("dividers").checked) delete c.layout.dividers; else c.layout.dividers = false;
  c.language = $("language").value;
  c.display = c.display || {};
  c.display.full_refresh_minutes = Number($("fullRefresh").value);

  // Device
  const tz = $("timeZone").value || $("timeZoneCustom").value.trim();
  if (!tz) errors.push(["timeZoneCustom", t("required")]);
  if (tz === DEFAULT_TZ) delete c.time_zone; else c.time_zone = tz;
  const ntp = $("ntpServer").value.trim();
  if (!ntp || ntp === "pool.ntp.org") delete c.ntp_server; else c.ntp_server = ntp;
  return { config: c, errors };
}

// --- System (core/system_report.h, core/syslog.h) ------------------------------------------

// The tab is always English, like the log itself and the system page on the
// display (KEY2), so a screenshot or the download can be shared to get help.
const te = (key, vars) => withVars(TEXTS.en[key] || key, vars);
const STATE_KEYS = { "ok": "stateOk", "stale": "stateStale", "waiting": "stateWaiting", "no data": "stateNoData", "not set up": "stateNotSetUp" };
// One line of GET /api/log (core::formatLogLine()).
const LOG_LINE = /^(.{19}) (INFO |WARN |ERROR) (\S+) +(.*)$/;
let sysLines = [];      // the log, oldest first
let sysFilter = "all";
let sysLoading = false;

const num = (v, digits) => Number(v).toLocaleString("en-GB", { maximumFractionDigits: digits || 0 });
function quality(rssi) {
  return te(rssi >= -55 ? "qExcellent" : rssi >= -67 ? "qGood" : rssi >= -75 ? "qFair" : "qWeak");
}
const two = (n) => String(n).padStart(2, "0");
// "07:41" today, "11-06 07:41" (month-day, like the log) on another day.
function sysTime(unix) {
  if (!unix) return "–";
  const d = new Date(unix * 1000);
  const today = new Date().toDateString() === d.toDateString();
  return today ? hhmm(d) : two(d.getMonth() + 1) + "-" + two(d.getDate()) + " " + hhmm(d);
}
function kv(label, value, cls) { return [el("dt", {}, label), el("dd", { class: cls }, value)]; }

function renderSystem(r) {
  const d = r.device || {};
  $("sysInfo").replaceChildren(
    ...kv(te("sysFirmware"), d.firmware || "–"),
    ...kv(te("sysUptime"), duration(d.uptime_s || 0, te)),
    ...kv(te("sysRestart"), (d.restart_reason || "–") + (d.restart_unplanned ? " – " + te("sysUnplanned") : "") + " · " + te("sysStart", { n: d.boot || 1 }),
      d.restart_unplanned ? "error" : ""),
    // A warning only without a connection; a weak signal is said in words.
    ...kv(te("sysWifi"), d.wifi_connected ? te("sysConnected", { rssi: d.rssi ?? "–", q: d.rssi ? quality(d.rssi) : "–" }) : te("sysNotConnected"),
      d.wifi_connected ? "" : "warn"),
    ...kv(te("sysDrops"), te("sysDropsText", { n: (r.wifi || {}).drops || 0, day: (r.wifi || {}).drops_24h || 0 })),
    ...kv(te("sysClock"), te(d.time_valid ? "sysClockSet" : "sysClockNotSet"), d.time_valid ? "" : "warn"),
    ...kv(te("sysMemory"), te("sysMemoryText", { free: Math.round(d.heap_free / 1024), min: Math.round(d.heap_min_free / 1024), block: Math.round(d.heap_largest / 1024) })),
    ...kv(te("sysPsram"), te("sysPsramText", { free: num(d.psram_free / 1048576, 1), size: num(d.psram_size / 1048576, 1) })),
    ...kv(te("sysCounts"), r.log.warnings + (r.log.warnings === 1 ? " warning, " : " warnings, ") + r.log.errors + (r.log.errors === 1 ? " error" : " errors"), r.log.errors ? "error" : r.log.warnings ? "warn" : ""));
  $("sysSources").replaceChildren(...(r.sources || []).flatMap((s) => {
    const parts = [te(STATE_KEYS[s.state] || s.state)];
    if (s.last_success) parts.push(te("sysLastOk", { time: sysTime(s.last_success), s: num((s.duration_ms || 0) / 1000, 1), kb: s.bytes ? ", " + Math.round(s.bytes / 1024) + " KB" : "" }));
    if (s.failures_in_row) parts.push(te("sysFailing", { time: sysTime(s.last_failure), problem: s.problem || "–", n: s.failures_in_row }));
    else if (s.failures) parts.push(te("sysLastFailure", { time: sysTime(s.last_failure), problem: s.problem || "–" }));
    if (s.next_fetch) parts.push(te("sysNext", { time: sysTime(s.next_fetch) }));
    const bad = s.state === "stale" || s.state === "no data" || s.failures_in_row > 0;
    // Second line, like on the display: the fails (a fail is a series of
    // failed attempts until the source works again) and the attempts.
    const counts = te("sysFails", { n: s.fails || 0, day: s.fails_24h || 0 }) + " · " +
      te("sysTotals", { ok: s.successes || 0, failed: s.failures || 0 });
    return kv(PAGES[s.name] ? te(PAGES[s.name].page.name) : s.name, [parts.join(" · "), el("br"), counts], bad ? "warn" : "");
  }));
}

function parseLog(text) {
  const lines = [];
  for (const line of text.split("\n")) {
    const m = LOG_LINE.exec(line);
    if (!m) continue;  // the header ("# ...") and empty lines
    lines.push({ time: m[1].trim(), level: m[2].trim(), area: m[3], text: m[4] });
  }
  return lines;
}
// "2026-11-06 07:42:05" -> "11-06 07:42:05"; "+0:00:12" (before the clock was set) as it is.
function logTime(s) {
  const m = /^(\d{4})-(\d\d)-(\d\d) (.*)$/.exec(s);
  return m ? m[2] + "-" + m[3] + " " + m[4] : s;
}
function renderLog() {
  const keep = sysFilter === "error" ? ["ERROR"] : sysFilter === "warn" ? ["WARN", "ERROR"] : ["INFO", "WARN", "ERROR"];
  const rows = [];
  for (let i = sysLines.length - 1; i >= 0; i--) {
    const l = sysLines[i];
    if (!keep.includes(l.level)) continue;
    // A start begins with the entry "start ..." of the area "system"; a dashed
    // line below it separates the start before.
    const boot = l.area === "system" && l.text.startsWith("start ");
    rows.push(el("div", { class: (l.level === "ERROR" ? "error" : l.level === "WARN" ? "warn" : "") + (boot ? " boot" : "") },
      el("span", {}, logTime(l.time)), el("span", {}, l.level), el("span", {}, l.area), el("span", {}, l.text)));
  }
  $("sysLog").replaceChildren(...(rows.length ? rows : [el("p", {}, te("sysNoEntries"))]));
}
async function loadSystem() {
  if (sysLoading) return;
  sysLoading = true;
  busy($("sysRefresh"), true);
  $("sysProblem").hidden = true;
  try {
    renderSystem(await fetchSystem());
    const text = await api("api/log", { passive: true });
    sysLines = parseLog(typeof text === "string" ? text : "");
    renderLog();
  } catch (e) {
    if (!(e instanceof HttpError && e.status === 401)) {
      $("sysProblem").textContent = te("sysLoadFailed");
      $("sysProblem").hidden = false;
    }
  } finally {
    sysLoading = false;
    busy($("sysRefresh"), false);
  }
}
segSet($("sysFilter"), sysFilter);
$("sysFilter").addEventListener("click", (e) => {
  const b = e.target.closest("button");
  if (!b) return;
  sysFilter = b.dataset.v;
  segSet($("sysFilter"), sysFilter);
  renderLog();
});
$("sysRefresh").addEventListener("click", loadSystem);

// --- Pages ---------------------------------------------------------------------------
// The overview lists the pages; the address chooses the page shown (#/,
// #/mvg, #/wifi ...), so the browser's back button leads to the overview and
// reloading stays on the page. All pages stay in the document.

let page = null;           // name of the page shown ("" = overview)
let fromOverview = false;  // the page was opened from the overview (back = history.back())
let pageErrors = {};       // page -> number of entries to correct
const pageEl = (name) => document.querySelector('main .page[data-page="' + CSS.escape(name) + '"]');
function hashPage() {
  const m = /^#\/([a-z0-9_]*)$/.exec(location.hash);
  return m && pageEl(m[1]) ? m[1] : "";
}
// Wide window (style.css, same width): overview on the left, the page on
// the right; without a page chosen, "Layout und Darstellung" is open.
const WIDE = window.matchMedia("(min-width: 860px)");
const wide = () => WIDE.matches;
const shownPage = () => (wide() ? page || "layout" : page);
function route() {
  const name = hashPage();
  fromOverview = page === "" && name !== "";
  const changed = name !== page;
  page = name;
  document.body.classList.toggle("wide", wide());
  const shown = shownPage();
  document.querySelectorAll("main .page").forEach((p) => {
    p.hidden = p.dataset.page !== shown && !(wide() && p.dataset.page === "");
  });
  if (!name || wide()) {
    renderHome();
    renderStatus();
    loadStatus();
  }
  if (shown === "layout") renderLayout();
  if (shown === "system") loadSystem();
  updateBar();
  if (!changed && wide()) return;
  window.scrollTo(0, 0);
  const title = pageEl(wide() && !name ? "" : shown).querySelector("h1");
  title.tabIndex = -1;
  title.focus({ preventScroll: true });
}
WIDE.addEventListener("change", () => { if (S) route(); });
window.addEventListener("hashchange", () => { if (S) route(); });
function go(name) {
  if (hashPage() === name && page === name) route();
  else location.hash = "#/" + name;
}
// "‹ Übersicht": back in the history if the overview came before (so the
// back button does not lead into the page again).
function back(e) {
  if (!fromOverview) return;
  e.preventDefault();
  history.back();
}

// Rows of the overview. The widgets come from S.widgets: those of the places
// in their order, then one the band shows without a column (the weather,
// always: the band shows its picture) and one with an entry to correct.
const HOME = [["g_display", ["layout"]], ["g_widgets", null],
  ["g_device", ["wifi", "firmware", "backup", "time", "restart"]], ["g_diag", ["system"]]];
const PAGE_ICONS = { layout: "layout", wifi: "wifi",
  firmware: "dl", backup: "file", time: "clock", restart: "power", system: "pulse" };
const pageIcon = (name) => (PAGES[name] ? PAGES[name].page.icon : PAGE_ICONS[name]);
function homeWidgets() {
  const shown = [];
  for (const id of slotIds) if (!shown.includes(id)) shown.push(id);
  for (const w of S.widgets) if ((w.band_alone || pageErrors[w.id]) && !shown.includes(w.id)) shown.push(w.id);
  return shown;
}
// Second line of a row, from the forms as they are now (not as saved).
const short = (s, n = 26) => (s.length > n ? s.slice(0, n - 1).trimEnd() + "…" : s);
function summary(name) {
  const tzName = () => {
    const known = TIME_ZONES.find(([v]) => v === $("timeZone").value);
    return known ? known[1][lang].replace(/ \(.*/, "") : short($("timeZoneCustom").value.trim() || "–", 20);
  };
  const lines = {
    layout: () => [t("nWidgets", { n: slotIds.length }), slotIds.map((id) => short(widgetName(id), 18)).join(", "),
      $("language").selectedOptions[0].textContent],
    wifi: () => [short((S.wifi || {}).ssid || "–"), (S.wifi || {}).ip || "–"],
    firmware: () => [t("versionInstalled", { v: (S.device || {}).firmware || "–" })],
    time: () => [tzName(), short($("ntpServer").value.trim() || "pool.ntp.org")],
  };
  if (PAGES[name] && PAGES[name].page.groups) return widgetSummary(PAGES[name]).join(" · ");
  if (lines[name]) return lines[name]().join(" · ");
  return t(pageEl(name) ? "s_" + name : "s_none");
}
// Parts of the configuration per row, to tell which ones differ from the
// state as loaded ("geändert"). The baseline is taken from the forms
// themselves (as long as nothing was changed), so defaults the forms add do
// not count as a change.
const AREAS = {
  layout: (c) => [c.layout, c.language, c.display],
  time: (c) => [c.time_zone, c.ntp_server],
};
let baseline = null;
function areaState() {
  const c = buildConfig().config, out = {};
  for (const [name, part] of Object.entries(AREAS)) out[name] = JSON.stringify(part(c));
  for (const w of S.widgets) {
    out[w.id] = JSON.stringify(PAGES[w.id] ? [c.widgets[w.id], PAGES[w.id].secretChange !== undefined] : c.widgets[w.id]);
  }
  return out;
}
function homeRow(name, title, now) {
  const n = pageErrors[name] || 0;
  const own = !!pageEl(name);
  let mark = null;
  if (n) mark = el("span", { class: "mark" }, n === 1 ? t("oneError") : t("nErrors", { n }));
  else if (PAGES[name] && needsSetup(PAGES[name])) mark = el("span", { class: "mark setup" }, t("setupMark"));
  else if (baseline && name in now && now[name] !== baseline[name]) mark = el("span", { class: "mark changed" }, t("changedMark"));
  return el("a", { class: "item", href: own ? "#/" + name : null, "aria-disabled": own ? null : "true",
    "aria-current": shownPage() === name ? "page" : null },
  icon(pageIcon(name)),
  el("span", {}, el("b", {}, title), el("small", {}, summary(name))),
  mark, own ? icon("right", "go") : null);
}
function renderHome() {
  const now = areaState();
  if (!dirty) baseline = now;
  $("home").replaceChildren(...HOME.flatMap(([group, names]) => {
    const rows = names ? names.map((n) => homeRow(n, t(n === "layout" || n === "restart" ? "p_" + n : n), now))
      : homeWidgets().map((id) => homeRow(id, widgetName(id), now));
    return rows.length ? [el("h2", {}, t(group)), el("div", { class: "card list" }, rows)] : [];
  }));
}
// Wide window: the overview stays on the left and is redrawn shortly after
// every change on the right.
let homeTimer = 0;
function refreshHome() {
  if (!wide()) return;
  clearTimeout(homeTimer);
  homeTimer = setTimeout(renderHome, 150);
}

// Card "Zustand" on top of the overview (in the language of the page,
// unlike the tab "System"): Wi-Fi, version, running time and the state of
// the sources, from GET /api/system. Asked for when the page loads (before
// anything else, see loadState()) and on every change of page (route()),
// never in a rhythm and not after an entry; looking is no action (the time
// limit stays).
let status = null, systemRequest = null;
// One request at a time: the card and the tab "System" are often loaded
// together and share it.
function fetchSystem() {
  systemRequest = systemRequest || api("api/system", { passive: true })
    .then((r) => (status = r))
    .finally(() => { systemRequest = null; });
  return systemRequest;
}
async function loadStatus() {
  try {
    await fetchSystem();
  } catch (e) { /* the card keeps what it has */ }
  if (!$("main").hidden) renderStatus();
}
function ago(unix) {
  const m = Math.max(0, Math.floor((Date.now() / 1000 - unix) / 60));
  if (m < 1) return t("agoNow");
  if (m < 60) return t("agoMin", { n: m });
  if (m < 1440) return t("agoH", { n: Math.floor(m / 60) });
  const d = Math.floor(m / 1440);
  return d === 1 ? t("agoD1") : t("agoD", { n: d });
}
function upFor(s) {
  const m = Math.floor(s / 60);
  if (m < 60) return t("upMin", { n: m });
  if (m < 1440) return t("upH", { n: Math.floor(m / 60) });
  const d = Math.floor(m / 1440);
  return d === 1 ? t("upD1") : t("upD", { n: d });
}
function renderStatus() {
  const d = (status && status.device) || {}, w = S.wifi || {};
  const connected = status ? d.wifi_connected : !!w.ssid, rssi = d.rssi || w.rssi;
  const line = [];
  if (connected && rssi) line.push(t("stSignal", { q: bars(rssi)[1] }));
  line.push(t("stVersion", { v: d.firmware || (S.device || {}).firmware || "–" }));
  if (status) line.push(t("stUp", { d: upFor(d.uptime_s || 0) }));
  const sources = ((status && status.sources) || []).map((src) => {
    const failing = src.failures_in_row > 0;
    const kind = src.state === "no data" || failing ? "bad" : src.state === "ok" ? "ok" : "warn";
    const text = src.state === "not set up" ? t("stNotSetUp") : src.state === "no data" ? t("stNoData")
      : src.state === "waiting" ? t("stWaiting") : failing ? t("stFailing")
        : src.state === "stale" ? t("stStale", { ago: ago(src.last_success) }) : ago(src.last_success);
    return el("div", {}, el("b", {}, el("i", { class: "dot " + kind }), widgetName(src.name)), el("small", {}, text));
  });
  $("status").replaceChildren(el("div", { class: "card status" },
    el("div", { class: "top" }, icon("wifi"), el("span", {},
      el("b", {}, connected ? t("stConnected", { ssid: w.ssid || "–" }) : t("stNoWifi")), el("small", {}, line.join(" · ")))),
    sources.length ? el("div", { class: "src" }, sources) : ""));
}

// The save bar is on every page; on the overview only when there is
// something to say (changes, a failed save).
function updateBar() {
  const bar = $("bar");
  bar.hidden = $("main").hidden || (page === "" && !wide() && bar.className === "bar");
}

// Pages with entries to correct get a mark "n Fehler" on the overview.
function markPages(counts) {
  pageErrors = counts;
  if (page === "" || wide()) renderHome();
}
function markPageErrors(errors) {
  const counts = {};
  for (const [id] of errors) {
    const p = $(id) && $(id).closest("[data-page]");
    if (p) counts[p.dataset.page] = (counts[p.dataset.page] || 0) + 1;
  }
  markPages(counts);
  return counts;
}
// Page of a setting the display reports.
function pageOfPath(path) {
  const widget = /^widgets\.([a-z0-9_]+)/.exec(path);
  if (widget) return pageEl(widget[1]) ? widget[1] : "layout";
  const secret = /^secrets\.([a-z0-9_]+)/.exec(path);
  const owner = secret && Object.values(PAGES).find((w) => w.page.secret === secret[1]);
  if (owner) return owner.id;
  if (/^(time_zone|ntp_server)/.test(path)) return "time";
  return "layout";
}

function showFieldErrors(errors) {
  document.querySelectorAll(".bad").forEach((e) => { e.classList.remove("bad"); e.removeAttribute("aria-invalid"); });
  document.querySelectorAll("[data-err]").forEach((e) => { e.hidden = true; });
  document.querySelectorAll(".fielderr").forEach((e) => e.remove());
  for (const [id, msg] of errors) {
    const target = $(id);
    if (!target) continue;
    if (target.classList.contains("err")) {
      target.setAttribute("role", "alert");
      target.textContent = msg;
      target.hidden = false;
    } else {
      if (target.tagName === "INPUT" || target.tagName === "SELECT") {
        target.classList.add("bad");
        target.setAttribute("aria-invalid", "true");
      }
      target.after(el("p", { class: "err fielderr", role: "alert" }, msg));
    }
  }
  markPageErrors(errors);
  if (errors.length) {
    // The page of the first entry opens and shows it.
    const first = $(errors[0][0]);
    if (first) {
      const own = first.closest("[data-page]");
      if (own && own.dataset.page !== page) go(own.dataset.page);
      const details = first.closest("details");
      if (details) details.open = true;
      setTimeout(() => first.scrollIntoView({ block: "center", behavior: "smooth" }), 50);
    }
  }
}

// German (or English) name of a setting the display reports.
function pathName(path) {
  const at = (prefix) => path === prefix || path.startsWith(prefix + ".");
  for (const w of Object.values(PAGES)) {
    if (w.secret && at("secrets." + w.page.secret)) return t(w.page.groups.find((g) => g.fields.includes(w.secret)).title);
    if (at("widgets." + w.id)) return widgetName(w.id);
  }
  const map = [
    ["layout", "pathLayout"], ["display", "pathDisplay"],
    ["language", "pathLanguage"], ["time_zone", "pathTimeZone"], ["ntp_server", "pathNtp"],
  ];
  for (const [prefix, key] of map) if (at(prefix)) return t(key);
  return path ? path : t("pathFile");
}

function showIssues(issues) {
  const box = $("issues");
  const blocking = issues.some((i) => i.blocking);
  box.replaceChildren(
    el("h2", {}, t("issuesTitle")),
    el("ul", {}, issues.map((i) => el("li", {},
      el("button", { type: "button", class: "link", onclick: () => go(pageOfPath(i.path)) }, pathName(i.path)),
      el("small", {}, (i.path ? i.path + ": " : "") + i.message)))),
    el("p", { class: "hint" }, blocking ? t("issuesBlocking") : t("issuesHint")),
    blocking ? null : el("div", { class: "actions" }, el("button", { type: "button", class: "danger", onclick: () => save(true) }, t("saveAnyway"))));
  box.hidden = false;
  // The box is on the overview; the pages of these settings are marked there.
  const counts = {};
  for (const i of issues) counts[pageOfPath(i.path)] = (counts[pageOfPath(i.path)] || 0) + 1;
  markPages(counts);
  go("");
}

async function save(force) {
  if (saving) return;
  const built = buildConfig();
  showFieldErrors(built.errors);
  const bar = $("bar");
  if (built.errors.length) {
    bar.className = "bar fail";
    $("barText").textContent = t("fixFirst");
    updateBar();
    return;
  }
  const request = { config: built.config, force: !!force };
  for (const w of Object.values(PAGES)) {
    if (w.secretChange !== undefined) (request.secrets = request.secrets || {})[w.page.secret] = w.secretChange;
  }
  saving = true;
  $("save").disabled = true;
  $("barText").textContent = t("saving");
  try {
    await api("api/config", { method: "POST", json: request });
    $("issues").hidden = true;
    waitForRestart();
  } catch (e) {
    saving = false;
    $("save").disabled = false;
    bar.className = "bar fail";
    $("barText").textContent = t("saveFailed");
    updateBar();
    if (e.status === 422 && e.body && e.body.issues) showIssues(e.body.issues);
  }
}
$("save").addEventListener("click", () => save(false));

// After saving or restarting: wait until the display answers again, then
// load the page anew (the session survives the restart).
function waitForRestart() {
  show("restarting");
  $("restartText").textContent = t("restarting");
  const startedAt = Date.now();
  const poll = async () => {
    try {
      const r = await fetch("api/ping", { credentials: "same-origin" });
      if (r.ok || r.status === 401) { location.replace(location.pathname); return; }
    } catch (e) { /* not back yet */ }
    if (Date.now() - startedAt > 45000) $("restartText").textContent = t("restartSlow");
    setTimeout(poll, 2000);
  };
  setTimeout(poll, 6000);
}

window.addEventListener("beforeunload", (e) => {
  if (dirty && !saving) { e.preventDefault(); e.returnValue = ""; }
});

start();
