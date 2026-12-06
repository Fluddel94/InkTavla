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
    noStation: "keine Haltestelle", noPlace: "kein Ort", versionInstalled: "Version {v} installiert",
    nErrors: "{n} Fehler", oneError: "1 Fehler", setupMark: "Einrichten", changedMark: "geändert",
    tapHint: "Tippe auf einen Platz und wähle darunter das Widget für diesen Platz.",
    slotPos: "Platz {n} ({pos})", posLeft: "linke Spalte", posMid: "mittlere Spalte", posRight: "rechte Spalte",
    openSettings: "Einstellungen von „{name}“ öffnen",
    yourDisplay: "Dein Display", calendarAddress: "Kalender-Adresse", fromFile: "Aus einer Datei",
    restartTitle: "Display neu starten", restartHint: "Die Einstellungen bleiben. Die Seite lädt sich danach von selbst neu.",
    resetHint: "Stellt die Standardwerte her und löscht die Kalender-Adresse und den TomTom-Schlüssel. Das WLAN bleibt.",
    transportModes: "Verkehrsmittel an dieser Haltestelle",
    transportHint: "Ein Knopf wählt alle Linien des Verkehrsmittels ab und blendet sie aus; erneut gedrückt sind alle wieder gewählt. Einzelne Linien lassen sich danach in den Listen ändern.",
    transportHintDir: "Ein Knopf blendet alle Linien des Verkehrsmittels aus; erneut gedrückt gilt wieder die vorherige Zuordnung.",
    sectionDefault1: "Zentrum", sectionDefault2: "Auswärts",
    station: "Haltestelle",
    stationNone: "Noch keine Haltestelle gewählt.",
    choose: "Auswählen",
    change: "Ändern",
    search: "Suchen",
    searchPlaceholder: "Name der Haltestelle",
    searching: "Suche läuft …",
    noHits: "Nichts gefunden.",
    searchFailed: "Die Suche hat nicht geklappt. Ist das Display mit dem Internet verbunden?",
    displayName: "Anzeigename",
    displayNamePlaceholder: "wie bei der MVG",
    globalId: "Global-ID",
    globalIdHint: "Für Haltestellen, die die Suche nicht findet: die MVG-Global-ID, z. B. de:09162:10.",
    globalIdApply: "Übernehmen",
    globalIdBad: "Format: zwei Kleinbuchstaben, dann durch Doppelpunkte getrennte Teile, z. B. de:09162:10.",
    globalIdChecking: "Haltestelle wird geprüft …",
    globalIdUnknown: "Unter dieser ID hat die MVG keine Haltestelle gefunden (oder das Display ist nicht mit dem Internet verbunden).",
    globalIdSet: "Global-ID setzen",
    noLinesChosen: "Noch keine Linie gewählt.",
    firstSectionTitle: "Überschrift: der Anzeigename oben.",
    layout: "Darstellung",
    modeList: "Eine Liste",
    modeDir: "Zwei Richtungen",
    modeTwo: "Zwei Haltestellen",
    section: "Abschnitt",
    linesAndDirections: "Linien und Richtungen",
    dirHint: "Je Richtung auswählen, in welchem Abschnitt sie erscheint. Die Ziele sind Beispiele aus den Abfahrten der nächsten Stunden.",
    listHint: "Haken bei den Richtungen, die angezeigt werden. Sind alle angehakt, erscheinen auch Linien, die später hinzukommen.",
    twoHint: "Jeder Abschnitt zeigt eine Haltestelle. Sind alle angehakt, erscheinen auch Linien, die später hinzukommen.",
    secondStation: "Zweite Haltestelle",
    sectionName: "Überschrift",
    hidden: "ausblenden",
    direction: "Richtung",
    noDestinations: "keine Abfahrten in den nächsten 12 Stunden",
    inactiveLines: "Ohne Abfahrten in den nächsten 12 Stunden",
    loadLines: "Linien laden",
    loadingLines: "Linien werden geladen (dauert einige Sekunden) …",
    linesFailed: "Die Linien konnten nicht geladen werden.",
    retry: "Nochmal",
    typeS: "S-Bahn", typeU: "U-Bahn", typeT: "Tram", typeB: "Bus", typeR: "Regionalbus", typeZ: "Regionalzug",
    timeFormat: "Abfahrtszeit als",
    mvgIncidents: "Störungsmeldungen unter der Haltestelle",
    incidentsOff: "Aus",
    incidentsOne: "1 Zeile",
    incidentsTwo: "2 Zeilen",
    bandMvg: "Ausfälle im Satz des Bands nennen",
    bandCalendar: "Nächsten Termin im Satz des Bands nennen",
    bandRoute: "Stau im Satz des Bands nennen",
    bandRouteHint: "Ab 5 Minuten Stau oder bei einer Sperrung auf TomToms Route, nur im Zeitfenster.",
    bandWeather: "Wetter im Satz des Bands nennen",
    bandWeatherHint: "Das Wetterbild rechts im Band bleibt. Steht das Wetter auf keinem Platz und ist der Haken aus, wird es nicht abgerufen, und das Band zeigt dort einen Platzhalter.",
    clock: "Uhrzeit",
    minutes: "Minuten",
    mvgUnofficial: "Inoffizielle MVG-Schnittstelle; sie kann sich jederzeit ändern.",
    weather: "Wetter",
    place: "Ort",
    placeNone: "Noch kein Ort gewählt.",
    placePlaceholder: "Name des Orts",
    latitude: "Breite",
    longitude: "Länge",
    calendar: "Kalender",
    calendarSet: "Adresse gesetzt",
    calendarUnset: "keine Adresse",
    calendarRemoving: "wird beim Speichern entfernt",
    calendarReplacing: "wird beim Speichern ersetzt",
    calendarHint: "Private iCal-Adresse, z. B. aus Google Kalender („Privatadresse im iCal-Format“). Sie wird nie angezeigt und lässt sich nicht auslesen, nur ersetzen oder entfernen.",
    calendarNew: "Neue Adresse",
    calendarRemove: "Adresse entfernen",
    calendarTest: "Adresse testen",
    testOk: "Die Adresse funktioniert: {n} Termine in den nächsten {days} Tagen.",
    testOne: "Die Adresse funktioniert: 1 Termin in den nächsten {days} Tagen.",
    testNone: "Die Adresse funktioniert, in den nächsten {days} Tagen stehen keine Termine.",
    test_address: "Der Kalender lehnt die Adresse ab. Kopiere die Privatadresse im iCal-Format neu.",
    test_not_ical: "Unter dieser Adresse liegt kein Kalender. Ist es die „Privatadresse im iCal-Format“?",
    test_network: "Der Kalender war nicht erreichbar. Versuche es gleich noch einmal.",
    test_timeout: "Der Abruf dauerte zu lange (über 30 s).",
    test_no_time: "Das Display kennt die Uhrzeit noch nicht. Versuche es in einer Minute noch einmal.",
    test_no_address: "Es ist keine Adresse gesetzt.",
    testNoAnswer: "Keine Antwort vom Display.",
    stConnected: "Verbunden mit „{ssid}“", stNoWifi: "Nicht verbunden", stSignal: "Signal {q}", stVersion: "Version {v}",
    stUp: "läuft seit {d}", upMin: "{n} Min.", upH: "{n} Std.", upD1: "1 Tag", upD: "{n} Tagen",
    agoNow: "gerade eben", agoMin: "vor {n} Min.", agoH: "vor {n} Std.", agoD1: "vor 1 Tag", agoD: "vor {n} Tagen",
    stNotSetUp: "nicht eingerichtet", stNoData: "keine Daten", stWaiting: "wartet", stFailing: "Abruf gestört",
    stStale: "veraltet, {ago}",
    calShow: "Anzeige",
    calDays: "Zeitraum",
    calDaysOne: "Heute",
    calDaysTwo: "Heute und morgen",
    calDaysThree: "Nächste 3 Tage",
    calDaysWeek: "Nächste 7 Tage",
    calAllDay: "Ganztägige und mehrtägige Termine anzeigen",
    calPast: "Vergangene Termine von heute bis Mitternacht anzeigen",
    calLocation: "Ort unter dem Titel anzeigen (heute und am nächsten Tag)",
    calMore: "„+ 2 weitere Termine“ anzeigen, wenn nicht alle Termine passen",
    calWrap: "Lange Titel in zwei Zeilen",
    calSpaceHint: "Ort und zweite Zeilen kommen nur dazu, wo Platz ist; dafür kann der nächste Tag entfallen.",
    calFilter: "Filter",
    calExclude: "Termine ausblenden mit diesen Wörtern im Titel",
    calExcludeHint: "Durch Komma getrennt, z. B. „Geburtstag, Müll“. Groß- und Kleinschreibung egal, ein Teil des Titels genügt.",
    calExcludeTooMany: "Höchstens {n} Wörter.",
    calFetch: "Abruf",
    calRefresh: "Kalender abrufen alle",
    calRefreshHint: "Änderungen im Kalender erscheinen beim nächsten Abruf. Jeder Abruf lädt die ganze Kalenderdatei und hält die Anzeige einige Sekunden an.",
    display: "Anzeige",
    arrangement: "Aufteilung",
    nWidgets: "Band + {n}",
    exMorning: "Guten Morgen.", exDay: "Guten Tag.", exEvening: "Guten Abend.",
    exRouteLong: "9\u00a0Minuten Stau auf der A99.", exRoute: "9\u00a0min Stau auf der A99.", exRouteShort: "+9\u00a0min Stau.",
    exMvgLong: "Die S2 um\u00a007:54 nach Dachau fällt aus, die nächste fährt um\u00a008:14.", exMvg: "Die S2 um\u00a007:54 nach Dachau fällt aus.", exMvgShort: "S2 um\u00a007:54 fällt aus.",
    exWeatherLong: "Mal Sonne, mal Wolken, bis 12°. Am Abend noch 8°.", exWeather: "Mal Sonne, mal Wolken, bis 12°.", exWeatherShort: "Mal Sonne, mal Wolken.",
    exCalendarLong: "Heute um 18:30: Kino mit Lena, danach um 21:00 Essen.", exCalendarShort: "18:30 Kino mit Lena.",
    exMorningAlone: "Guten Morgen und einen schönen {day}.", exDayAlone: "Guten Tag und noch einen schönen {day}.",
    exEveningAlone: "Guten Abend und einen schönen {day}abend.",
    swapWith: "{name} (tauscht mit Platz {n})",
    assignmentHint: "Jedes Widget gibt es einmal. Wählst du eines, das schon auf einem anderen Platz steht, tauschen die beiden.",
    wideHint: "Der breite Platz liegt dort, wo ein Widget ihn braucht ({names}).",
    widgetMvg: "Abfahrten",
    widgetWeather: "Wetter",
    widgetCalendar: "Kalender",
    widgetRoute: "Fahrzeit",
    routeKeyTitle: "TomTom-Schlüssel",
    routeKeyNew: "Neuer Schlüssel",
    routeKeySet: "Schlüssel gesetzt",
    routeKeyUnset: "kein Schlüssel",
    routeKeyRemoving: "wird beim Speichern gelöscht",
    routeKeyReplacing: "wird beim Speichern ersetzt",
    routeKeyHint: "Jeder braucht einen eigenen, kostenlosen Schlüssel von TomTom. Er wird nie angezeigt und lässt sich nicht auslesen, nur ersetzen oder löschen.",
    routeKeyHow: "So bekommst du einen Schlüssel",
    routeKeyStep1: "Kostenloses Konto bei MyTomTom anlegen (ohne Kreditkarte):",
    routeKeyStep2: "Unter „Keys“ → „API & SDK Keys“ auf „Create Key“ klicken und einen Namen eingeben (der fertige „My First API key“ geht auch, gibt aber alles frei).",
    routeKeyStep3: "Unter „Products“ nur „Routing API“ und „Search API“ anhaken, dann „Create key“ – so richtet ein verlorener Schlüssel wenig Schaden an.",
    routeKeyStep4: "Den Schlüssel in der Spalte „Key“ anklicken (kopiert ihn), hier einfügen und „Schlüssel testen“ drücken.",
    routeKeyFree: "Frei sind je Konto und Monat 20.000 Routen und 2.500 Suchen; ohne Guthaben sperrt TomTom darüber, es kostet nichts. Mit dem Schlüssel gelten TomToms Bedingungen für dich.",
    routeKeyTest: "Schlüssel testen",
    routeKeyRemove: "Schlüssel löschen",
    routeKeyBad: "Der Schlüssel darf keine Leerzeichen enthalten.",
    routeKeyOk: "Der Schlüssel funktioniert für Routen und Suche.",
    routeKeyBoth: "TomTom lehnt den Schlüssel ab. Ist er vollständig kopiert?",
    routeKeyNoRouting: "Die Suche geht, Routen nicht: Gib beim Schlüssel die „Routing API“ frei.",
    routeKeyNoSearch: "Routen gehen, die Suche nicht: Gib beim Schlüssel die „Search API“ frei.",
    routeErr_no_key: "Es ist noch kein Schlüssel gesetzt.",
    routeErr_key: "TomTom lehnt den Schlüssel ab. Teste ihn oben.",
    routeErr_quota: "Das TomTom-Kontingent ist für diesen Monat aufgebraucht.",
    routeErr_network: "TomTom war nicht erreichbar. Versuche es gleich noch einmal.",
    routeErr_places: "TomTom hat keine Route gefunden. Liegen Start und Ziel an einer Straße?",
    routeErr_no_places: "Wähle zuerst Start und Ziel.",
    routeWay: "Strecke",
    routeFrom: "Start",
    routeTo: "Ziel",
    routeTitle: "Name für die Anzeige",
    routeTitleDefault: "Arbeit",
    routeTitleHint: "Steht auf dem Display neben dem Auto, z. B. „Arbeit“ oder „Büro“.",
    routePlaceHint: "Gesucht wird bei TomTom: Adresse, Ort oder Gebäude. Abgefragt wird nur die Richtung Start → Ziel.",
    routeSearchPlaceholder: "Adresse oder Ort",
    routeSearchNeedsKey: "Für die Suche braucht es den Schlüssel.",
    routeNoPlace: "Noch nicht gewählt.",
    routeAlternatives: "Alternativen",
    routeAltNone: "Keine",
    routeAltHint: "Bis zu zwei Wege neben TomToms Vorschlag; die Abfrage kostet gleich viel.",
    routeMapTest: "Karte und Test",
    routeNorthUp: "Norden oben",
    routeNorthUpHint: "Aus: Start links, Ziel rechts. An: Norden oben wie auf einer Landkarte; führt der Weg nach Norden oder Süden, wird die Karte schmal.",
    routePreviewTitle: "Vorschau",
    routeTestHint: "Fragt die Strecke einmal ab, ohne zu speichern, und zeigt sie wie auf dem Display.",
    routeTest: "Route testen",
    routeTestNote: "Länge {km} km · ohne Verkehr {free} min · Abfrage {time}",
    routeWindow: "Zeitfenster",
    routeAlways: "Immer abfragen (rund um die Uhr)",
    routeDays: "Tage",
    routeDaysMonFri: "Montag bis Freitag",
    routeDaysMonSat: "Montag bis Samstag",
    routeDaysDaily: "Jeden Tag",
    routeDaysWeekend: "Samstag und Sonntag",
    routeDaysOwn: "Eigene Tage …",
    routeDayFrom: "Von",
    routeDayTo: "Bis",
    routeTimeFrom: "Von (Uhrzeit)",
    routeTimeTo: "Bis (Uhrzeit)",
    routeWindowBad: "Die Startzeit muss vor der Endzeit liegen.",
    routeRequests: "Abfrage alle {n} min im Fenster, ≈ {count} Abfragen pro Monat (frei: 20.000). Außerhalb zeigt die Spalte die Fahrzeit ohne Verkehr.",
    routeRequestsAlways: "Abfrage alle 3 min, ≈ {count} Abfragen pro Monat (frei: 20.000).",
    routePlacesMissing: "Start und Ziel fehlen",
    routeAltTitle: "ALTERNATIVEN", jamText: "Stau: {n}min", arrivalText: "an {t}",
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
    tooManyLines: "Höchstens 16 Linien je Abschnitt (Linien mit beiden Richtungen zählen einmal).",
    noLinesInSection: "Abschnitt „{name}“ hat noch keine Linie.",
    stationMissing: "Bitte eine Haltestelle wählen.",
    secondStationMissing: "Bitte die zweite Haltestelle wählen.",
    coordinatesBad: "Breite −90 bis 90, Länge −180 bis 180, beide angeben oder beide leer lassen.",
    urlBad: "Die Adresse muss mit https:// oder webcal:// beginnen.",
    days: "Tagen", hours: "Std.", minutesShort: "Min.",
    pathFile: "Datei", pathMvg: "Abfahrten", pathWeather: "Wetter", pathCalendar: "Kalender",
    pathLayout: "Layout", pathDisplay: "Anzeige", pathLanguage: "Sprache", pathTimeZone: "Zeitzone", pathNtp: "Zeitserver",
    pathCalendarUrl: "Kalender-Adresse", pathRoute: "Fahrzeit", pathTomtomKey: "TomTom-Schlüssel",
    system: "System",  // the page itself is English (TEXTS.en, see "System" below)
  },
  en: {
    loading: "Loading …",
    loginHint: "Enter the code that the display shows right now.",
    login: "Log in",
    loginQr: "With the QR code on the display you can skip this step. After 5 wrong codes the page closes.",
    loginWrong: "The code is not correct.",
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
    noStation: "no stop", noPlace: "no place", versionInstalled: "Version {v} installed",
    nErrors: "{n} errors", oneError: "1 error", setupMark: "Set up", changedMark: "changed",
    tapHint: "Tap a slot and choose its widget below.",
    slotPos: "Slot {n} ({pos})", posLeft: "left column", posMid: "middle column", posRight: "right column",
    openSettings: "Open the settings of “{name}”",
    yourDisplay: "Your display", calendarAddress: "Calendar address", fromFile: "From a file",
    restartTitle: "Restart the display", restartHint: "The settings stay. The page then reloads by itself.",
    resetHint: "Restores the default settings and deletes the calendar address and the TomTom key. The Wi-Fi stays.",
    transportModes: "Modes of transport at this station",
    transportHint: "A button clears and hides all lines of that mode; pressed again, they are all selected again. Single lines can then be changed in the lists.",
    transportHintDir: "A button hides all lines of that mode; pressed again, the previous assignment applies again.",
    sectionDefault1: "Centre", sectionDefault2: "Outbound",
    station: "Station",
    stationNone: "No station chosen yet.",
    choose: "Choose",
    change: "Change",
    search: "Search",
    searchPlaceholder: "Name of the station",
    searching: "Searching …",
    noHits: "Nothing found.",
    searchFailed: "The search did not work. Is the display connected to the internet?",
    displayName: "Display name",
    displayNamePlaceholder: "as named by MVG",
    globalId: "Global ID",
    globalIdHint: "For stations the search does not find: the MVG global ID, e.g. de:09162:10.",
    globalIdApply: "Apply",
    globalIdBad: "Format: two lower-case letters, then parts separated by colons, e.g. de:09162:10.",
    globalIdChecking: "Checking the station …",
    globalIdUnknown: "The MVG has no station with this ID (or the display is not connected to the internet).",
    globalIdSet: "Set global ID",
    noLinesChosen: "No line chosen yet.",
    firstSectionTitle: "Title: the display name above.",
    layout: "Layout",
    modeList: "One list",
    modeDir: "Two directions",
    modeTwo: "Two stations",
    section: "Section",
    linesAndDirections: "Lines and directions",
    dirHint: "Choose for each direction in which section it appears. The destinations are examples from the departures of the next hours.",
    listHint: "Tick the directions to show. With all ticked, lines added later appear too.",
    twoHint: "Each section shows one station. With all ticked, lines added later appear too.",
    secondStation: "Second station",
    sectionName: "Heading",
    hidden: "hide",
    direction: "Direction",
    noDestinations: "no departures in the next 12 hours",
    inactiveLines: "No departures in the next 12 hours",
    loadLines: "Load lines",
    loadingLines: "Loading the lines (takes a few seconds) …",
    linesFailed: "The lines could not be loaded.",
    retry: "Retry",
    typeS: "S-Bahn", typeU: "U-Bahn", typeT: "Tram", typeB: "Bus", typeR: "Regional bus", typeZ: "Regional train",
    timeFormat: "Departure time as",
    mvgIncidents: "Disruption messages under the station",
    incidentsOff: "Off",
    incidentsOne: "1 line",
    incidentsTwo: "2 lines",
    bandMvg: "Mention cancellations in the band sentence",
    bandCalendar: "Mention the next event in the band sentence",
    bandRoute: "Mention traffic jams in the band sentence",
    bandRouteHint: "From a 5-minute delay or a closure on TomTom's route, only in the time window.",
    bandWeather: "Mention the weather in the band sentence",
    bandWeatherHint: "The weather picture on the right of the band stays. If the weather is in no column and this box is off, it is not fetched and the band shows a placeholder there.",
    clock: "Clock time",
    minutes: "Minutes",
    mvgUnofficial: "Unofficial MVG interface; it may change at any time.",
    weather: "Weather",
    place: "Place",
    placeNone: "No place chosen yet.",
    placePlaceholder: "Name of the place",
    latitude: "Latitude",
    longitude: "Longitude",
    calendar: "Calendar",
    calendarSet: "address set",
    calendarUnset: "no address",
    calendarRemoving: "removed when saving",
    calendarReplacing: "replaced when saving",
    calendarHint: "Private iCal address, e.g. from Google Calendar (“Secret address in iCal format”). It is never shown and cannot be read back, only replaced or removed.",
    calendarNew: "New address",
    calendarRemove: "Remove address",
    calendarTest: "Test address",
    testOk: "The address works: {n} events in the next {days} days.",
    testOne: "The address works: 1 event in the next {days} days.",
    testNone: "The address works; there are no events in the next {days} days.",
    test_address: "The calendar rejects the address. Copy the secret address in iCal format again.",
    test_not_ical: "There is no calendar at this address. Is it the “secret address in iCal format”?",
    test_network: "The calendar could not be reached. Try again in a moment.",
    test_timeout: "The request took too long (over 30 s).",
    test_no_time: "The display does not know the time yet. Try again in a minute.",
    test_no_address: "No address is set.",
    testNoAnswer: "No answer from the display.",
    stConnected: "Connected to “{ssid}”", stNoWifi: "Not connected", stSignal: "Signal {q}", stVersion: "Version {v}",
    stUp: "running for {d}", upMin: "{n} min", upH: "{n} h", upD1: "1 day", upD: "{n} days",
    agoNow: "just now", agoMin: "{n} min ago", agoH: "{n} h ago", agoD1: "1 day ago", agoD: "{n} days ago",
    stNotSetUp: "not set up", stNoData: "no data", stWaiting: "waiting", stFailing: "fetch failing",
    stStale: "outdated, {ago}",
    calShow: "Display",
    calDays: "Period",
    calDaysOne: "Today",
    calDaysTwo: "Today and tomorrow",
    calDaysThree: "Next 3 days",
    calDaysWeek: "Next 7 days",
    calAllDay: "Show all-day and multi-day events",
    calPast: "Show past events of today until midnight",
    calLocation: "Show the place below the title (today and the next day)",
    calMore: "Show “+ 2 more events” if not all events fit",
    calWrap: "Long titles in two lines",
    calSpaceHint: "Places and second lines are only added where there is room; the next day may give way for them.",
    calFilter: "Filter",
    calExclude: "Hide events with these words in the title",
    calExcludeHint: "Separated by commas, e.g. “Birthday, Bins”. Upper and lower case do not matter, part of the title is enough.",
    calExcludeTooMany: "At most {n} words.",
    calFetch: "Updates",
    calRefresh: "Fetch the calendar every",
    calRefreshHint: "Changes in the calendar appear with the next fetch. Every fetch loads the whole calendar file and holds the display for a few seconds.",
    display: "Display",
    arrangement: "Arrangement",
    nWidgets: "Band + {n}",
    exMorning: "Good morning.", exDay: "Good afternoon.", exEvening: "Good evening.",
    exRouteLong: "A 9-minute delay on the A99.", exRoute: "9\u00a0min delay on the A99.", exRouteShort: "+9\u00a0min delay.",
    exMvgLong: "The S2 at\u00a007:54 to Dachau is cancelled, the next one leaves at\u00a008:14.", exMvg: "The S2 at\u00a007:54 to Dachau is cancelled.", exMvgShort: "S2 at\u00a007:54 cancelled.",
    exWeatherLong: "Sun and clouds, up to 12°. Still 8° in the evening.", exWeather: "Sun and clouds, up to 12°.", exWeatherShort: "Sun and clouds.",
    exCalendarLong: "Today at 18:30: cinema with Lena, then dinner at 21:00.", exCalendarShort: "18:30 cinema with Lena.",
    exMorningAlone: "Good morning, have a nice {day}.", exDayAlone: "Good afternoon, enjoy the rest of your {day}.",
    exEveningAlone: "Good evening, have a nice {day} evening.",
    swapWith: "{name} (swaps with slot {n})",
    assignmentHint: "Every widget is there once. If you choose one that is in another slot already, the two swap.",
    wideHint: "The wide slot is where a widget needs it ({names}).",
    widgetMvg: "Departures",
    widgetWeather: "Weather",
    widgetCalendar: "Calendar",
    widgetRoute: "Drive time",
    routeKeyTitle: "TomTom key",
    routeKeyNew: "New key",
    routeKeySet: "key set",
    routeKeyUnset: "no key",
    routeKeyRemoving: "deleted when saving",
    routeKeyReplacing: "replaced when saving",
    routeKeyHint: "Everybody needs an own free key from TomTom. It is never shown and cannot be read back, only replaced or deleted.",
    routeKeyHow: "How to get a key",
    routeKeyStep1: "Create a free MyTomTom account (no credit card):",
    routeKeyStep2: "Under “Keys” → “API & SDK Keys”, click “Create Key” and enter a name (the ready-made “My First API key” works too, but allows everything).",
    routeKeyStep3: "Under “Products”, tick only “Routing API” and “Search API”, then “Create key” – so a lost key can do little harm.",
    routeKeyStep4: "Click the key in the “Key” column (copies it), paste it here and press “Test key”.",
    routeKeyFree: "Free per account and month: 20,000 routes and 2,500 searches; without credit TomTom blocks above that, it costs nothing. With the key, TomTom's terms apply to you.",
    routeKeyTest: "Test key",
    routeKeyRemove: "Delete key",
    routeKeyBad: "The key must not contain spaces.",
    routeKeyOk: "The key works for routes and search.",
    routeKeyBoth: "TomTom rejects the key. Is it copied completely?",
    routeKeyNoRouting: "Search works, routes do not: allow the “Routing API” for the key.",
    routeKeyNoSearch: "Routes work, search does not: allow the “Search API” for the key.",
    routeErr_no_key: "No key is set yet.",
    routeErr_key: "TomTom rejects the key. Test it above.",
    routeErr_quota: "The TomTom allowance is used up for this month.",
    routeErr_network: "TomTom could not be reached. Try again in a moment.",
    routeErr_places: "TomTom found no route. Are start and goal on a road?",
    routeErr_no_places: "Choose start and goal first.",
    routeWay: "Route",
    routeFrom: "Start",
    routeTo: "Goal",
    routeTitle: "Name on the display",
    routeTitleDefault: "Work",
    routeTitleHint: "Shown on the display next to the car, e.g. “Work” or “Office”.",
    routePlaceHint: "The search is TomTom's: address, place or building. Only the direction start → goal is requested.",
    routeSearchPlaceholder: "Address or place",
    routeSearchNeedsKey: "The search needs the key.",
    routeNoPlace: "Not chosen yet.",
    routeAlternatives: "Alternatives",
    routeAltNone: "None",
    routeAltHint: "Up to two ways besides TomTom's suggestion; the request costs the same.",
    routeMapTest: "Map and test",
    routeNorthUp: "North up",
    routeNorthUpHint: "Off: start on the left, goal on the right. On: north at the top like on a paper map; if the way leads north or south, the map gets narrow.",
    routePreviewTitle: "Preview",
    routeTestHint: "Requests the route once, without saving, and shows it like on the display.",
    routeTest: "Test route",
    routeTestNote: "Length {km} km · no traffic {free} min · requested {time}",
    routeWindow: "Time window",
    routeAlways: "Always update (around the clock)",
    routeDays: "Days",
    routeDaysMonFri: "Monday to Friday",
    routeDaysMonSat: "Monday to Saturday",
    routeDaysDaily: "Every day",
    routeDaysWeekend: "Saturday and Sunday",
    routeDaysOwn: "Own days …",
    routeDayFrom: "From",
    routeDayTo: "To",
    routeTimeFrom: "From (time)",
    routeTimeTo: "To (time)",
    routeWindowBad: "The start time must be before the end time.",
    routeRequests: "Updated every {n} min in the window, ≈ {count} requests a month (free: 20,000). Outside, the column shows the drive time without traffic.",
    routeRequestsAlways: "Updated every 3 min, ≈ {count} requests a month (free: 20,000).",
    routePlacesMissing: "Start and goal missing",
    routeAltTitle: "ALTERNATIVES", jamText: "Jam: {n}min", arrivalText: "arr. {t}",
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
    tooManyLines: "At most 16 lines per section (lines with both directions count once).",
    noLinesInSection: "Section “{name}” has no line yet.",
    stationMissing: "Please choose a station.",
    secondStationMissing: "Please choose the second station.",
    coordinatesBad: "Latitude −90 to 90, longitude −180 to 180; give both or leave both empty.",
    urlBad: "The address must start with https:// or webcal://.",
    days: "days", hours: "h", minutesShort: "min",
    pathFile: "File", pathMvg: "Departures", pathWeather: "Weather", pathCalendar: "Calendar",
    pathLayout: "Layout", pathDisplay: "Display", pathLanguage: "Language", pathTimeZone: "Time zone", pathNtp: "Time server",
    pathCalendarUrl: "Calendar address", pathRoute: "Drive time", pathTomtomKey: "TomTom key",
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
    sysLastOk: "last {time} ({s} s)", sysFailing: "failing since {time}: {problem} ({n}×)", sysLastFailure: "last failure {time}: {problem}",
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
const CAL_REFRESH_CHOICES = [5, 10, 15, 30, 60, 120, 180, 360];
const CAL_DAYS = [1, 2, 3, 7], CAL_MAX_WORDS = 10, CAL_MAX_WORD = 32;
const TYPE_ORDER = "SUTBRZ";
const MAX_LINES = 16;

// --- Small helpers ----------------------------------------------------------

const $ = (id) => document.getElementById(id);
let lang = "de";
const t = (key, vars) => {
  let s = (TEXTS[lang] && TEXTS[lang][key]) || TEXTS.de[key] || key;
  if (vars) for (const k of Object.keys(vars)) s = s.replace("{" + k + "}", vars[k]);
  return s;
};
const bytes = (s) => new TextEncoder().encode(s).length;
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
// plain square without meaning.
const ICONS = {
  train: '<rect x="5" y="3" width="14" height="14" rx="3"/><path d="M5 11h14M9 14.5h.01M15 14.5h.01M8 17l-2 4M16 17l2 4"/>',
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
let calendarChange;    // undefined: unchanged, null: remove
let closesAt = 0;      // ms (local clock)
let dirty = false;
let saving = false;
const mvg = {          // the departures form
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

function touched() {
  if (S) closesAt = Date.now() + S.timeout_s * 1000;
  showOpenUntil();
}
function showOpenUntil() {
  $("openUntil").textContent = closesAt ? t("openUntil") + " " + hhmm(new Date(closesAt)) : "";
}
function setDirty(on) {
  dirty = on;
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
  if (code) {
    history.replaceState(null, "", location.pathname + location.hash);
    try { await api("api/login", { method: "POST", json: { code } }); } catch (e) { /* login form */ }
  }
  await loadState();
}

async function loadState() {
  let r;
  try {
    r = await fetch("api/state", { credentials: "same-origin" });
  } catch (e) {
    show("closed");
    $("closed").querySelector(".hint").textContent = t("connectionLost");
    return;
  }
  const body = await r.json().catch(() => ({}));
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
  config = S.config && typeof S.config === "object" ? S.config : {};
  // The card "Zustand" first: the display answers one request after the
  // other, and the forms ask for slow things (the lines of a station).
  loadStatus();
  fillForm();
  show("main");
  setDirty(false);
  baseline = areaState();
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

$("closeButton").addEventListener("click", async () => {
  try { await api("api/close", { method: "POST", passive: true }); } catch (e) { /* closed anyway */ }
  S = null;
  show("closed");
});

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
// widgets that tell they have something for the band (default: on).
function fillBand() {
  document.querySelectorAll("[data-band]").forEach((row) => {
    const id = row.dataset.band, info = widgetInfo(id);
    row.hidden = !(info && info.band);
    const box = row.querySelector("input");
    if (box) box.checked = sec(id).band !== false;
  });
  updateBandHint();
}
// The note on the weather switch is only for when it is off.
function updateBandHint() {
  const hint = document.querySelector('p[data-band="weather"]'), info = widgetInfo("weather");
  if (hint) hint.hidden = !(info && info.band) || $("bandWeather").checked;
}
$("bandWeather").addEventListener("change", updateBandHint);
function collectBand(c) {
  document.querySelectorAll("[data-band] input").forEach((box) => {
    const id = box.closest("[data-band]").dataset.band, info = widgetInfo(id);
    if (!info || !info.band) return;  // nothing to switch: the entry stays as it is
    const section = c.widgets[id] = c.widgets[id] || {};
    if (box.checked) delete section.band; else section.band = false;
  });
}

function fillForm() {
  fillBand();
  fillMvg();
  fillWeather();
  fillCalendar();
  fillRoute();
  fillDisplay();
  fillWifi();
  fillDevice();
  $("issues").hidden = true;
}

// Line entries "S3:H:S" -> pick map.
function parseLines(list, value) {
  const pick = {};
  for (const entry of list || []) {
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

function fillMvg() {
  const c = sec("mvg");
  const sections = Array.isArray(c.sections) && c.sections.length === 2 ? c.sections : null;
  mvg.station = c.station ? { id: c.station, name: c.name || c.station, place: "" } : null;
  mvg.station2 = null;
  mvg.pick = {};
  mvg.pick2 = {};
  mvg.names = ["", ""];
  let displayName = c.name || "";
  if (sections && sections.some((s) => s.station)) {
    mvg.mode = "two";
    const s1 = sections[0], s2 = sections[1];
    if (s1.station) mvg.station = { id: s1.station, name: s1.name || s1.station, place: "" };
    if (s2.station) mvg.station2 = { id: s2.station, name: s2.name || s2.station, place: "" };
    mvg.pick = parseLines(s1.lines, true);
    mvg.pick2 = parseLines(s2.lines, true);
    mvg.names = [s1.name || "", s2.name || ""];
    // The title of the first station is the display name (formerly a field
    // of its own: an older setting is kept).
    if (s1.name) displayName = s1.name;
  } else if (sections) {
    mvg.mode = "dir";
    mvg.names = [sections[0].name || "", sections[1].name || ""];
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
    if (c.direction === "H" || c.direction === "R") {
      // Old setting "only direction H/R" without lines: shown in the table
      // once the lines are loaded.
      mvg.directionOnly = c.direction;
    }
  }
  // No saved line list = all lines (list and two stations).
  if (mvg.mode === "two") {
    resetStationState(0, !Object.keys(mvg.pick).length);
    resetStationState(1, !Object.keys(mvg.pick2).length);
  } else {
    resetStationState(0, mvg.mode === "list" && !Object.keys(mvg.pick).length);
    resetStationState(1, false);
  }
  $("mvgName").value = displayName;
  $("mvgName").placeholder = t("displayNamePlaceholder");
  segSet($("mvgMode"), mvg.mode);
  segSet($("mvgTime"), c.time_format === "minutes" ? "minutes" : "clock");
  // Up to 0.4 a switch: false = off, true = up to two lines.
  const incidents = c.incidents === false ? 0 : c.incidents === true ? 2 : c.incidents;
  segSet($("mvgIncidents"), [0, 1, 2].includes(incidents) ? String(incidents) : "1");
  showMvgStation();
  renderMvgBody();
}

// The station of the widget: chosen card or search.
function showMvgStation() {
  renderStation($("mvgStation"), () => mvg.station, (s) => {
    mvg.station = s;
    mvg.pick = {};
    resetStationState(0, true);
    // The display name follows the station; it stays editable.
    $("mvgName").value = s.name;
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
  const input = el("input", { type: "text", placeholder: t("searchPlaceholder"), "aria-label": t("station") });
  const idInput = el("input", { type: "text", autocapitalize: "off", autocomplete: "off", spellcheck: "false",
    placeholder: "de:09162:10", "aria-label": t("globalId") });
  const idStatus = el("p", { hidden: true });
  const idForm = el("div", { class: "globalid", hidden: true },
    el("label", {}, t("globalId")),
    el("div", { class: "row" }, idInput,
      el("button", { type: "button", style: "flex:0 0 auto", onclick: () => applyId() }, t("globalIdApply"))),
    el("p", { class: "hint" }, t("globalIdHint")),
    idStatus);
  const idLink = el("button", { type: "button", class: "quiet small",
    onclick: () => { idForm.hidden = false; idLink.hidden = true; idInput.focus(); } }, t("globalIdSet"));
  const searchButton = el("button", { type: "button", style: "flex:0 0 auto", onclick: () => run() }, t("search"));
  const form = el("div", { hidden: !!current },
    el("div", { class: "row" }, input, searchButton),
    results, idLink, idForm);
  input.addEventListener("keydown", (e) => { if (e.key === "Enter") { e.preventDefault(); run(); } });
  idInput.addEventListener("keydown", (e) => { if (e.key === "Enter") { e.preventDefault(); applyId(); } });
  async function run() {
    const q = input.value.trim();
    if (q.length < 2) return;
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
    if (!STATION_ID.test(id) || id.length > 32) { say("err", t("globalIdBad")); return; }
    say("hint", el("span", { class: "spin" }), t("globalIdChecking"));
    try {
      const found = await api("api/mvg/station?id=" + encodeURIComponent(id));
      choose({ id: found.id, name: found.name, place: "" });
    } catch (e) {
      if (e.status !== 401) say("err", t("globalIdUnknown"));
    }
  }
  if (current) {
    box.append(el("div", { class: "chosen" },
      el("div", {}, el("b", {}, current.name), el("small", {}, [current.place, current.id].filter(Boolean).join(" · "))),
      el("button", { type: "button", class: "quiet", onclick: () => { form.hidden = !form.hidden; if (!form.hidden) input.focus(); } }, t("change"))));
  } else {
    box.append(el("div", { class: "empty" }, t("stationNone")));
  }
  box.append(form);
  if (!current) form.hidden = false;
}

function typesText(types) {
  return (types || "").split("").map((c) => t("type" + c)).join(", ");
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
    el("span", { class: "label" }, t("transportModes")),
    el("div", { class: "chips" }, modes.map((type) => el("button", {
      type: "button", class: "chip", "aria-pressed": String(!st.off.has(type)), onclick: () => toggle(type),
    }, t("type" + type)))),
    el("p", { class: "hint" }, t(mvg.mode === "dir" ? "transportHintDir" : "transportHint")));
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
    return el("p", { class: "hint" }, el("span", { class: "spin" }), t("loadingLines"));
  }
  if (cat.state === "failed") {
    return el("p", { class: "err" }, t("linesFailed"), " ",
      el("button", { type: "button", class: "quiet", onclick: () => { delete mvg.catalogs[id]; loadCatalog(id, rerender); rerender(); } }, t("retry")));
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
      el("div", { class: "dest" }, dest || el("i", {}, t("noDestinations")), el("small", {}, t("direction") + " " + dir)),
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
      details = el("details", { open: true }, el("summary", { class: "grp" }, t("type" + group)));
      box.append(details);
    }
    for (const dir of dirsOf(line, pick)) details.append(row(line, dir));
  }
  if (inactive.length) {
    // Open when only some of these lines are chosen (so the choice is seen).
    const ticked = inactive.filter((l) => pick[l.key]).length;
    const rest = el("details", { open: (ticked && ticked < inactive.length) || undefined }, el("summary", { class: "grp" }, t("inactiveLines") + " (" + inactive.length + ")"));
    for (const line of inactive) for (const dir of ["H", "R"]) rest.append(row(line, dir));
    box.append(rest);
  }
  return box;
}

function renderMvgBody() {
  const body = $("mvgModeBody");
  body.replaceChildren();
  const rerender = () => renderMvgBody();
  const id = mvg.station && mvg.station.id;
  if (mvg.mode === "list") {
    body.append(el("h3", {}, t("linesAndDirections")), el("p", { class: "hint" }, t("listHint")));
    if (!id) return;
    body.append(stationLines(0, id, mvg.pick, (line, dir) => checkbox(mvg.pick, line, dir), rerender));
    body.append(el("p", { class: "err", id: "mvgLinesError", hidden: true }));
  } else if (mvg.mode === "dir") {
    body.append(el("div", { class: "pair" },
      [0, 1].map((i) => el("div", {},
        el("label", { for: "secName" + i }, t("section") + " " + (i + 1)),
        el("input", { id: "secName" + i, type: "text", maxlength: 24, value: mvg.names[i],
          placeholder: t(i === 0 ? "sectionDefault1" : "sectionDefault2"),
          oninput: (e) => { mvg.names[i] = e.target.value; setDirty(true); } })))));
    body.append(el("h3", {}, t("linesAndDirections")), el("p", { class: "hint" }, t("dirHint")));
    if (!id) return;
    body.append(stationLines(0, id, mvg.pick, (line, dir) => sectionSelect(line, dir), rerender));
    body.append(el("p", { class: "err", id: "mvgLinesError", hidden: true }));
  } else {
    body.append(el("p", { class: "hint" }, t("twoHint")));
    [0, 1].forEach((i) => {
      const station = i === 0 ? mvg.station : mvg.station2;
      const pick = i === 0 ? mvg.pick : mvg.pick2;
      body.append(el("h3", {}, t("section") + " " + (i + 1)));
      if (i === 0) {
        body.append(el("p", { class: "hint" }, t("station") + ": " + (station ? station.name : "–") +
          ". " + t("firstSectionTitle")));
      }
      if (i === 1) {
        const box = el("div");
        body.append(el("span", { class: "label" }, t("secondStation")), box);
        renderStation(box, () => mvg.station2, (s) => {
          mvg.station2 = s;
          mvg.pick2 = {};
          resetStationState(1, true);
          renderMvgBody();
        });
        body.append(el("label", { for: "secName1" }, t("sectionName")),
          el("input", { id: "secName1", type: "text", maxlength: 24, value: mvg.names[1], placeholder: station ? station.name : "",
            oninput: (e) => { mvg.names[1] = e.target.value; setDirty(true); } }));
      }
      if (station) body.append(stationLines(i, station.id, pick, (line, dir) => checkbox(pick, line, dir), rerender));
    });
    body.append(el("p", { class: "err", id: "mvgLinesError", hidden: true }));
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
  const name = (i) => mvg.names[i] || t("section") + " " + (i + 1);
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
  el("option", { value: -1, selected: value === -1 }, t("hidden")));
}

$("mvgMode").addEventListener("click", (e) => {
  const b = e.target.closest("button");
  if (!b || b.dataset.v === mvg.mode) return;
  // The lines start empty in another layout (the meaning differs).
  mvg.mode = b.dataset.v;
  mvg.pick = {};
  mvg.pick2 = {};
  mvg.names = ["", ""];
  resetStationState(0, mvg.mode !== "dir");
  resetStationState(1, true);
  segSet($("mvgMode"), mvg.mode);
  renderMvgBody();
  setDirty(true);
});
for (const id of ["mvgTime", "mvgIncidents"]) {
  $(id).addEventListener("click", (e) => {
    const b = e.target.closest("button");
    if (!b) return;
    segSet($(id), b.dataset.v);
    setDirty(true);
  });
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

// --- Weather -----------------------------------------------------------------------

let place = null;  // {name, region, lat, lon}
function fillWeather() {
  const c = sec("weather");
  place = typeof c.latitude === "number" && typeof c.longitude === "number"
    ? { name: c.name || "", region: "", lat: c.latitude, lon: c.longitude } : null;
  $("weatherName").value = c.name || "";
  $("weatherLat").value = place ? String(place.lat) : "";
  $("weatherLon").value = place ? String(place.lon) : "";
  renderPlace();
}
function fmtCoord(v) { return Number(v).toLocaleString(lang === "en" ? "en-GB" : "de-DE", { maximumFractionDigits: 4 }); }
function renderPlace() {
  const box = $("weatherPlace");
  box.replaceChildren();
  const results = el("div");
  const input = el("input", { type: "text", placeholder: t("placePlaceholder"), "aria-label": t("place") });
  const searchButton = el("button", { type: "button", style: "flex:0 0 auto", onclick: () => run() }, t("search"));
  const form = el("div", { hidden: !!place },
    el("div", { class: "row" }, input, searchButton),
    results);
  input.addEventListener("keydown", (e) => { if (e.key === "Enter") { e.preventDefault(); run(); } });
  async function run() {
    const q = input.value.trim();
    if (q.length < 2) return;
    results.replaceChildren(el("p", { class: "hint" }, el("span", { class: "spin" }), t("searching")));
    busy(searchButton, true);
    try {
      const hits = await api("api/weather/places?q=" + encodeURIComponent(q) + "&lang=" + lang);
      if (!hits.length) { results.replaceChildren(el("p", { class: "hint" }, t("noHits"))); return; }
      results.replaceChildren(el("div", { class: "hits" }, hits.map((h) =>
        el("button", { type: "button", onclick: () => {
          place = h;
          $("weatherName").value = h.name;
          $("weatherLat").value = String(h.lat);
          $("weatherLon").value = String(h.lon);
          setDirty(true);
          renderPlace();
        } }, el("b", {}, h.name), " ", el("small", {}, [h.region, h.country].filter(Boolean).join(", "))))));
    } catch (e) {
      if (e.status !== 401) results.replaceChildren(el("p", { class: "err" }, t("searchFailed")));
    } finally {
      busy(searchButton, false);
    }
  }
  if (place) {
    box.append(el("div", { class: "chosen" },
      el("div", {}, el("b", {}, place.name || $("weatherName").value || "–"),
        el("small", {}, [place.region, fmtCoord(place.lat) + " / " + fmtCoord(place.lon)].filter(Boolean).join(" · "))),
      el("button", { type: "button", class: "quiet", onclick: () => { form.hidden = !form.hidden; if (!form.hidden) input.focus(); } }, t("change"))));
  } else {
    box.append(el("div", { class: "empty" }, t("placeNone")));
  }
  box.append(form);
}
for (const id of ["weatherLat", "weatherLon"]) {
  $(id).addEventListener("change", () => {
    const lat = parseNumber($("weatherLat").value), lon = parseNumber($("weatherLon").value);
    place = lat !== null && lon !== null ? { name: $("weatherName").value, region: "", lat, lon } : null;
    renderPlace();
  });
}
function parseNumber(text) {
  const s = String(text).trim().replace(",", ".");
  if (!s) return null;
  const v = Number(s);
  return Number.isFinite(v) ? v : NaN;
}

// --- Calendar ---------------------------------------------------------------------

function minutesText(m) {
  return m % 60 === 0 && m >= 60 ? m / 60 + " h" : m + " min";
}
function fillCalendar() {
  calendarChange = undefined;
  $("calendarUrl").value = "";
  calendarTestResult("");
  showCalendarState();
  const c = sec("calendar");
  const days = CAL_DAYS.includes(c.days) ? c.days : 7;
  const dayNames = { 1: "calDaysOne", 2: "calDaysTwo", 3: "calDaysThree", 7: "calDaysWeek" };
  $("calDays").replaceChildren(...CAL_DAYS.map((n) =>
    el("option", { value: n, selected: n === days }, t(dayNames[n]))));
  $("calAllDay").checked = c.all_day !== false;
  $("calPast").checked = c.past !== false;
  $("calLocation").checked = c.location === true;
  $("calMore").checked = c.more === true;
  $("calWrap").checked = c.wrap !== false;
  $("calExclude").value = Array.isArray(c.exclude) ? c.exclude.filter((w) => typeof w === "string").join(", ") : "";
  const refresh = Number.isInteger(c.refresh_minutes) ? c.refresh_minutes : 15;
  const choices = CAL_REFRESH_CHOICES.includes(refresh) ? CAL_REFRESH_CHOICES : [...CAL_REFRESH_CHOICES, refresh].sort((a, b) => a - b);
  $("calRefresh").replaceChildren(...choices.map((m) =>
    el("option", { value: m, selected: m === refresh }, minutesText(m))));
}
function showCalendarState() {
  const p = $("calendarState");
  let key = S.secrets.calendar_url ? "calendarSet" : "calendarUnset";
  if (calendarChange === null) key = "calendarRemoving";
  else if (calendarChange) key = "calendarReplacing";
  p.textContent = t(key);
  p.className = "pill" + (key === "calendarSet" ? "" : " off");
  $("calendarRemove").hidden = !S.secrets.calendar_url || calendarChange === null;
  $("calendarTest").hidden = !hasAddress();
}
// "Adresse testen": the display requests the address typed in (without
// saving it), else the saved one. The address is never sent back.
function calendarTestResult(text, ok) {
  const out = $("calendarTestResult");
  out.textContent = text || "";
  out.className = ok ? "okmsg" : "err";
  out.hidden = !text;
}
$("calendarTest").addEventListener("click", async () => {
  const b = $("calendarTest");
  if (b.classList.contains("busy")) return;
  const url = calendarChange || "";
  if (url && !/^(https|webcal):\/\//i.test(url)) return calendarTestResult(t("urlBad"));
  busy(b, true);
  calendarTestResult("");
  const stop = new AbortController();
  const timer = setTimeout(() => stop.abort(), 45000);  // the display stops after 30 s
  try {
    const r = await api("api/calendar/test", { method: "POST", json: url ? { url } : {}, signal: stop.signal });
    if (r && r.ok) {
      calendarTestResult(t(r.events === 0 ? "testNone" : r.events === 1 ? "testOne" : "testOk", { n: r.events, days: r.days }), true);
    } else {
      const key = r && r.error === "invalid" ? "urlBad" : "test_" + (r && r.error);
      calendarTestResult(t(TEXTS.de[key] ? key : "test_network"));
    }
  } catch (e) {
    if (!(e instanceof HttpError && e.status === 401)) calendarTestResult(t("testNoAnswer"));
  } finally {
    clearTimeout(timer);
    busy(b, false);
  }
});
$("calendarUrl").addEventListener("input", (e) => {
  const v = e.target.value.trim();
  calendarChange = v ? v : undefined;
  calendarTestResult("");
  showCalendarState();
  setDirty(true);
});
$("calendarRemove").addEventListener("click", () => {
  calendarChange = null;
  $("calendarUrl").value = "";
  calendarTestResult("");
  showCalendarState();
  setDirty(true);
});

// --- TomTom drive time (R3) -------------------------------------------------------
// Key (a secret like the calendar address), start and goal over TomTom's
// search (through the display, which adds the key), alternatives, time
// window and "Route testen". The key never comes back from the display.

let routeKeyChange;  // undefined: unchanged, null: delete, text: new key
const routePlace = { from: null, to: null };  // {name, region, lat, lon}
const DAY_KEYS = ["mon", "tue", "wed", "thu", "fri", "sat", "sun"];
const DAY_PRESETS = [["mon-fri", "routeDaysMonFri"], ["mon-sat", "routeDaysMonSat"],
  ["daily", "routeDaysDaily"], ["sat-sun", "routeDaysWeekend"], ["own", "routeDaysOwn"]];
const DEFAULT_WINDOW = { days: "mon-fri", from: "06:00", to: "09:30" };
const PLACE_IDS = { from: ["routeFromPlace", "routeFromLat", "routeFromLon"],
  to: ["routeToPlace", "routeToLat", "routeToLon"] };

const hasRouteKey = () => (routeKeyChange === null ? false : !!routeKeyChange || !!S.secrets.tomtom_key);
// Coordinates of a place from the fields (also the "Advanced" ones).
function routeCoords(which) {
  const [, latId, lonId] = PLACE_IDS[which];
  const lat = parseNumber($(latId).value), lon = parseNumber($(lonId).value);
  const ok = lat !== null && lon !== null && !Number.isNaN(lat) && !Number.isNaN(lon) &&
    lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180;
  return ok ? { lat, lon } : null;
}

function fillRoute() {
  const c = sec("route");
  routeKeyChange = undefined;
  $("routeKey").value = "";
  routeMessage("routeKeyResult", "");
  routeMessage("routeTestResult", "");
  $("routePreview").hidden = true;
  showRouteKeyState();
  for (const which of ["from", "to"]) {
    const p = c[which] || {};
    const [, latId, lonId] = PLACE_IDS[which];
    const set = typeof p.latitude === "number" && typeof p.longitude === "number";
    routePlace[which] = set ? { name: p.name || "", region: "", lat: p.latitude, lon: p.longitude } : null;
    $(latId).value = set ? String(p.latitude) : "";
    $(lonId).value = set ? String(p.longitude) : "";
    renderRoutePlace(which);
  }
  $("routeTitle").value = typeof c.title === "string" && c.title.trim() ? c.title : t("routeTitleDefault");
  segSet($("routeAlt"), String([0, 1, 2].includes(c.alternatives) ? c.alternatives : 2));
  $("routeNorthUp").checked = c.north_up === true;
  const w = c.window === "always" ? null : Object.assign({}, DEFAULT_WINDOW, typeof c.window === "object" ? c.window : {});
  $("routeAlways").checked = !w;
  const win = w || DEFAULT_WINDOW;
  const preset = DAY_PRESETS.some(([v]) => v === win.days) ? win.days : "own";
  $("routeDays").replaceChildren(...DAY_PRESETS.map(([v, key]) => el("option", { value: v, selected: v === preset }, t(key))));
  const [a, b] = String(win.days).split("-");
  const dayOptions = (sel) => DAY_KEYS.map((d, i) => el("option", { value: d, selected: d === sel },
    new Date(2026, 10, 30 + i).toLocaleDateString(lang === "en" ? "en-GB" : "de-DE", { weekday: "long" })));
  const own = preset === "own" ? [a, b || a] : ["mon", "fri"];
  $("routeDayFrom").replaceChildren(...dayOptions(DAY_KEYS.includes(own[0]) ? own[0] : "mon"));
  $("routeDayTo").replaceChildren(...dayOptions(DAY_KEYS.includes(own[1]) ? own[1] : "fri"));
  $("routeTimeFrom").value = win.from;
  $("routeTimeTo").value = win.to === "24:00" ? "00:00" : win.to;
  showRouteWindow();
}

function showRouteKeyState() {
  const p = $("routeKeyState");
  let key = S.secrets.tomtom_key ? "routeKeySet" : "routeKeyUnset";
  if (routeKeyChange === null) key = "routeKeyRemoving";
  else if (routeKeyChange) key = "routeKeyReplacing";
  p.textContent = t(key);
  p.className = "pill" + (key === "routeKeySet" ? "" : " off");
  $("routeKeyRemove").hidden = !S.secrets.tomtom_key || routeKeyChange === null;
  $("routeKeyTest").hidden = !hasRouteKey();
  // Without a key the guide is open.
  if (!hasRouteKey() && !$("routeKeyHelp").dataset.seen) { $("routeKeyHelp").open = true; $("routeKeyHelp").dataset.seen = "1"; }
}
function routeMessage(id, text, ok) {
  const out = $(id);
  out.textContent = text || "";
  out.className = ok ? "okmsg" : "err";
  out.hidden = !text;
}
// Members every request to the display gets: the key typed in (else the
// display takes the saved one) and the language.
function routeRequest(extra) {
  const r = Object.assign({ lang }, extra);
  if (routeKeyChange) r.key = routeKeyChange;
  return r;
}
async function routePost(path, body, button, timeoutMs) {
  const stop = new AbortController();
  const timer = setTimeout(() => stop.abort(), timeoutMs || 45000);
  busy(button, true);
  try {
    return await api(path, { method: "POST", json: body, signal: stop.signal });
  } finally {
    clearTimeout(timer);
    busy(button, false);
  }
}
const routeError = (e) => t(TEXTS.de["routeErr_" + e] ? "routeErr_" + e : "routeErr_network");

$("routeKey").addEventListener("input", (e) => {
  const v = e.target.value.trim();
  routeKeyChange = v ? v : undefined;
  routeMessage("routeKeyResult", "");
  showRouteKeyState();
  for (const which of ["from", "to"]) renderRoutePlace(which);
  setDirty(true);
});
$("routeKeyRemove").addEventListener("click", () => {
  routeKeyChange = null;
  $("routeKey").value = "";
  routeMessage("routeKeyResult", "");
  showRouteKeyState();
  for (const which of ["from", "to"]) renderRoutePlace(which);
  setDirty(true);
});
$("routeKeyTest").addEventListener("click", async () => {
  const b = $("routeKeyTest");
  if (b.classList.contains("busy")) return;
  if (routeKeyChange && /\s/.test(routeKeyChange)) return routeMessage("routeKeyResult", t("routeKeyBad"));
  routeMessage("routeKeyResult", "");
  try {
    const r = await routePost("api/route/keytest", routeRequest({}), b);
    if (r.ok) return routeMessage("routeKeyResult", t("routeKeyOk"), true);
    if (r.error) return routeMessage("routeKeyResult", routeError(r.error));
    const parts = [r.routing, r.search];
    let key = "routeErr_network";
    if (parts.includes("quota")) key = "routeErr_quota";
    else if (r.routing === "key" && r.search === "key") key = "routeKeyBoth";
    else if (r.routing === "key") key = "routeKeyNoRouting";
    else if (r.search === "key") key = "routeKeyNoSearch";
    routeMessage("routeKeyResult", t(key));
  } catch (e) {
    if (!(e instanceof HttpError && e.status === 401)) routeMessage("routeKeyResult", t("testNoAnswer"));
  }
});

// Start or goal: chosen card or search (like the place of the weather).
function renderRoutePlace(which, keepClosed) {
  const [boxId, latId, lonId] = PLACE_IDS[which];
  const box = $(boxId);
  const place = routePlace[which];
  // The search stays open while the key changes; a chosen hit closes it.
  const wasOpen = !keepClosed && box.querySelector(".routeSearch") && !box.querySelector(".routeSearch").hidden && place;
  box.replaceChildren();
  const results = el("div");
  const input = el("input", { type: "text", placeholder: t("routeSearchPlaceholder"), "aria-label": t(which === "from" ? "routeFrom" : "routeTo") });
  const searchButton = el("button", { type: "button", style: "flex:0 0 auto", onclick: () => run() }, t("search"));
  const keyless = !hasRouteKey();
  const form = el("div", { class: "routeSearch", hidden: !!place && !wasOpen },
    keyless ? el("p", { class: "hint" }, t("routeSearchNeedsKey"))
      : el("div", { class: "row" }, input, searchButton),
    results);
  input.addEventListener("keydown", (e) => { if (e.key === "Enter") { e.preventDefault(); run(); } });
  async function run() {
    const q = input.value.trim();
    if (q.length < 2 || searchButton.classList.contains("busy")) return;
    results.replaceChildren(el("p", { class: "hint" }, el("span", { class: "spin" }), t("searching")));
    const other = routeCoords(which === "from" ? "to" : "from");
    const body = routeRequest({ q });
    if (other) { body.near_lat = String(other.lat); body.near_lon = String(other.lon); }
    try {
      const hits = await routePost("api/route/places", body, searchButton, 30000);
      if (!Array.isArray(hits)) { results.replaceChildren(el("p", { class: "err" }, routeError(hits.error))); return; }
      if (!hits.length) { results.replaceChildren(el("p", { class: "hint" }, t("noHits"))); return; }
      results.replaceChildren(el("div", { class: "hits" }, hits.map((h) =>
        el("button", { type: "button", onclick: () => {
          routePlace[which] = h;
          $(latId).value = String(h.lat);
          $(lonId).value = String(h.lon);
          $("routePreview").hidden = true;
          setDirty(true);
          renderRoutePlace(which, true);
        } }, el("b", {}, h.name), " ", el("small", {}, h.region)))));
    } catch (e) {
      if (e.status !== 401) results.replaceChildren(el("p", { class: "err" }, t("searchFailed")));
    }
  }
  if (place) {
    box.append(el("div", { class: "chosen" },
      el("div", {}, el("b", {}, place.name || "–"),
        el("small", {}, [place.region, fmtCoord(place.lat) + " / " + fmtCoord(place.lon)].filter(Boolean).join(" · "))),
      el("button", { type: "button", class: "quiet", onclick: () => { form.hidden = !form.hidden; if (!form.hidden) input.focus(); } }, t("change"))));
  } else {
    box.append(el("div", { class: "empty" }, t("routeNoPlace")));
  }
  box.append(form);
}
for (const which of ["from", "to"]) {
  const [, latId, lonId] = PLACE_IDS[which];
  for (const id of [latId, lonId]) {
    $(id).addEventListener("change", () => {
      const c = routeCoords(which);
      routePlace[which] = c ? { name: "", region: "", lat: c.lat, lon: c.lon } : null;
      renderRoutePlace(which);
    });
  }
}
$("routeAlt").addEventListener("click", (e) => {
  const b = e.target.closest("button");
  if (!b) return;
  segSet($("routeAlt"), b.dataset.v);
  setDirty(true);
});

// Time window: "always", or days and hours. Days are a range like the
// configuration knows them ("mon-fri", also "sat-sun"); "bis 00:00" is
// midnight (24:00).
function routeWindow() {
  if ($("routeAlways").checked) return "always";
  let days = $("routeDays").value;
  if (days === "own") {
    const a = $("routeDayFrom").value, b = $("routeDayTo").value;
    days = a === b ? a : a + "-" + b;
  }
  const to = $("routeTimeTo").value === "00:00" ? "24:00" : $("routeTimeTo").value;
  return { days, from: $("routeTimeFrom").value, to };
}
const clockMin = (s) => { const m = /^(\d\d):(\d\d)$/.exec(s || ""); return m ? Number(m[1]) * 60 + Number(m[2]) : -1; };
function windowDays(days) {
  if (days === "daily") return 7;
  const [a, b] = days.split("-").map((d) => DAY_KEYS.indexOf(d));
  return b === undefined ? 1 : ((b - a + 7) % 7) + 1;
}
// Requests a month: like the display, every 2 minutes in the window, every
// 3 if it is always or longer than 20 hours a day (widgets/route/config.cpp).
function routeRequests(w) {
  const perMonth = 365.25 / 12;
  if (w === "always") return perMonth * 1440 / 3;
  const minutes = clockMin(w.to) - clockMin(w.from);
  if (minutes <= 0) return null;
  const every = minutes > 20 * 60 ? 3 : 2;
  return { every, count: windowDays(w.days) * perMonth / 7 * minutes / every };
}
function showRouteWindow() {
  const always = $("routeAlways").checked;
  $("routeWindowBox").hidden = always;
  $("routeDaysOwn").hidden = $("routeDays").value !== "own";
  const w = routeWindow();
  const r = routeRequests(w);
  const round = (n) => Math.max(100, Math.round(n / 100) * 100).toLocaleString(lang === "en" ? "en-GB" : "de-DE");
  $("routeWindowError").hidden = true;
  if (always) $("routeRequests").textContent = t("routeRequestsAlways", { count: round(r) });
  else if (!r) $("routeRequests").textContent = "";
  else $("routeRequests").textContent = t("routeRequests", { n: r.every, count: round(r.count) });
}
for (const id of ["routeAlways", "routeDays", "routeDayFrom", "routeDayTo", "routeTimeFrom", "routeTimeTo"]) {
  $(id).addEventListener("change", showRouteWindow);
  $(id).addEventListener("input", showRouteWindow);
}

// "Route testen": one request with the places of the form; the display
// sends the routes back without keeping them (TomTom terms, clause 11.4).
$("routeTest").addEventListener("click", async () => {
  const b = $("routeTest");
  if (b.classList.contains("busy")) return;
  const from = routeCoords("from"), to = routeCoords("to");
  routeMessage("routeTestResult", "");
  $("routePreview").hidden = true;
  if (!from || !to) return routeMessage("routeTestResult", routeError("no_places"));
  if (!hasRouteKey()) return routeMessage("routeTestResult", routeError("no_key"));
  try {
    const r = await routePost("api/route/test", routeRequest({
      from_lat: String(from.lat), from_lon: String(from.lon), to_lat: String(to.lat), to_lon: String(to.lon),
      alternatives: segValue($("routeAlt")) || "2" }), b);
    if (!r.ok) return routeMessage("routeTestResult", routeError(r.error));
    renderRoutePreview(r.routes, new Date());
  } catch (e) {
    if (!(e instanceof HttpError && e.status === 401)) routeMessage("routeTestResult", t("testNoAnswer"));
  }
});

// The preview: the column of the display in black and white (step L), with
// the map turned like on the display (start left, goal right, or north up).
const SVGNS = "http://www.w3.org/2000/svg";
function svg(tag, attrs) {
  const e = document.createElementNS(SVGNS, tag);
  for (const [k, v] of Object.entries(attrs || {})) e.setAttribute(k, v);
  return e;
}
const mins = (s) => Math.round(s / 60);
function routeMap(routes, w, h) {
  const main = routes[0].shape;
  const end = main[main.length - 1];
  const a = $("routeNorthUp").checked ? 0 : -Math.atan2(end[1], end[0]);
  const turn = (p) => [p[0] * Math.cos(a) - p[1] * Math.sin(a), -(p[0] * Math.sin(a) + p[1] * Math.cos(a))];
  const all = routes.flatMap((r) => r.shape.map(turn));
  const xs = all.map((p) => p[0]), ys = all.map((p) => p[1]);
  const pad = 10, minX = Math.min(...xs), minY = Math.min(...ys);
  const spanX = Math.max(1, Math.max(...xs) - minX), spanY = Math.max(1, Math.max(...ys) - minY);
  const k = Math.min((w - 2 * pad) / spanX, (h - 2 * pad) / spanY);
  const ox = (w - spanX * k) / 2, oy = (h - spanY * k) / 2;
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
  const s = svg("svg", { viewBox: "0 0 " + w + " " + h, width: w, height: h, class: "map" });
  alts.forEach((pts) => s.append(svg("polyline", { points: line(pts), class: "alt" })));
  s.append(svg("polyline", { points: line(mainPts), class: "main" }));
  for (const [f, tEnd, full] of routes[0].jams) {
    const pts = part(mainPts, f, tEnd);
    if (pts.length < 2) continue;
    s.append(svg("polyline", { points: line(pts), class: full ? "jam" : "jam hollow-o" }));
    if (!full) s.append(svg("polyline", { points: line(pts), class: "jam hollow-i" }));
  }
  // Marks of the alternatives where they are farthest from the main route.
  alts.forEach((pts, i) => {
    let best = pts[0], far = -1;
    for (const p of pts) {
      const d = Math.min(...mainPts.map((q) => Math.hypot(p[0] - q[0], p[1] - q[1])));
      if (d > far) { far = d; best = p; }
    }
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
// The last test answer, drawn again when "north up" changes.
let routePreviewData = null;
$("routeNorthUp").addEventListener("change", () => {
  if (routePreviewData && !$("routePreview").hidden) renderRoutePreview(...routePreviewData);
});
function renderRoutePreview(routes, at) {
  routePreviewData = [routes, at];
  const box = $("routePreview");
  const main = routes[0];
  const jam = (r) => (mins(r.delay_s) > 0 ? t("jamText", { n: Math.min(99, mins(r.delay_s)) }) : "");
  const arrival = hhmm(new Date(at.getTime() + main.travel_s * 1000));
  const left = el("div", { class: "lead" },
    el("b", {}, main.name || "–"),
    el("span", { class: "big" }, mins(main.travel_s) + " min"),
    jam(main) ? el("span", { class: "badge" }, jam(main)) : "",
    el("span", {}, t("arrivalText", { t: arrival })));
  const rows = routes.slice(1).map((r, i) => el("div", { class: "altrow" },
    el("i", {}, String(i + 1)), el("span", {}, r.name || "–"), el("span", {}, mins(r.travel_s) + " min"),
    el("span", {}, jam(r) ? "(" + jam(r) + ")" : "")));
  const screen = el("div", { class: "eink", "aria-label": t("routePreviewTitle") },
    el("div", { class: "etitle" }, el("span", {}, ($("routeTitle").value.trim() || t("routeTitleDefault")).toLocaleUpperCase(lang === "en" ? "en" : "de")), el("small", {}, "© TomTom")),
    el("div", { class: "top" }, left, el("div", { class: "mapbox" }, routeMap(routes, 210, rows.length ? 120 : 170))),
    rows.length ? el("div", { class: "alts" }, el("div", { class: "ahead" }, t("routeAltTitle")), rows) : "");
  box.replaceChildren(screen, el("p", { class: "hint" }, t("routeTestNote", {
    km: (main.length_m / 1000).toLocaleString(lang === "en" ? "en-GB" : "de-DE", { maximumFractionDigits: 1 }),
    free: mins(main.no_traffic_s), time: hhmm(at) })));
  box.hidden = false;
}

// --- Display -----------------------------------------------------------------------

// Widgets of the columns from left to right; their number is the layout
// (two: band + 2, three: band + 3).
let slotIds = [];

function fillDisplay() {
  const layout = config.layout || {};
  const slots = Array.isArray(layout.slots) ? layout.slots.filter((id) => typeof id === "string") : [];
  slotIds = S.layouts.some((l) => l.steps.length === slots.length) ? slots : ["mvg", "calendar", "weather"];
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
// Steps of the columns for these widgets. In band + 3 the wide column is the
// first one whose widget needs it, otherwise the first column - the same
// rule as on the display.
function stepsFor(ids) {
  const layout = S.layouts.find((l) => l.steps.length === ids.length) || S.layouts[0];
  const steps = layout.steps.slice();
  if (!layout.wide) return steps;
  steps.splice(steps.indexOf(layout.wide), 1);
  const need = STEPS.indexOf(layout.wide);
  const at = ids.findIndex((id) => widgetInfo(id) && STEPS.indexOf(widgetInfo(id).min) >= need);
  steps.splice(Math.max(at, 0), 0, layout.wide);
  return steps;
}
function allFit(ids) {
  const steps = stepsFor(ids);
  return ids.every((id, i) => !widgetInfo(id) || STEPS.indexOf(widgetInfo(id).min) <= STEPS.indexOf(steps[i]));
}
// The columns after choosing a widget for column i: a widget that is in
// another column already swaps places with the one it replaces.
function withWidget(i, id) {
  const ids = slotIds.slice();
  const j = ids.indexOf(id);
  if (j >= 0 && j !== i) ids[j] = ids[i];
  ids[i] = id;
  return ids;
}
// Columns of a sketch; their widths include the margins and half the gaps,
// like the areas of the display.
function sketchColumns(steps, content) {
  const m = S.screen.margin, g = S.screen.gap / 2;
  return el("div", { class: "cols" }, steps.map((step, i) => {
    const w = (i ? g : m) + S.steps[step] + (i < steps.length - 1 ? g : m);
    return el("div", { class: "col", style: "flex:" + w + " 0 0" }, content ? content(step, i) : null);
  }));
}
let slotChosen = 0;  // place chosen in the sketch
function slotLabel(i) {
  const n = slotIds.length;
  const pos = i === 0 ? "posLeft" : i === n - 1 ? "posRight" : "posMid";
  return t("slotPos", { n: i + 1, pos: t(pos) });
}
// Band of the sketch: an example in the language of the display, like the
// band of the display (date and time of this device, the sentence, the
// weather picture). The sentence follows the switches "... im Satz des
// Bands nennen"; without the weather in the sentence and in no column the
// display shows a placeholder instead of the weather picture. Like the
// display (2026-11-24) one widget alone tells more, with two the event gets
// shorter (weather, cancellation and jam keep their usual form), with three
// all are short; in the order of the display: cancellation, jam (R4),
// weather, event.
// With nothing to say the greeting names the weekday (fixed examples, not
// measured).
function bandSketch() {
  const l = $("language").value === "en" ? "en" : "de", x = (key) => TEXTS[l][key];
  const loc = l === "en" ? "en-GB" : "de-DE", now = new Date(), h = now.getHours();
  const date = now.toLocaleDateString(loc, { weekday: "long" }) + ", " + now.getDate() + (l === "en" ? " " : ". ") +
    now.toLocaleDateString(loc, { month: "long" }) + " · " + hhmm(now);
  const has = (id) => slotIds.includes(id), on = (id) => !!widgetInfo(id) && widgetInfo(id).band && $("band" + id.charAt(0).toUpperCase() + id.slice(1)).checked;
  const greeting = h < 11 ? "exMorning" : h < 18 ? "exDay" : "exEvening";
  const parts = [];
  if (on("mvg") && has("mvg")) parts.push("exMvg");
  if (on("route") && has("route")) parts.push("exRoute");
  if (on("weather")) parts.push("exWeather");
  if (on("calendar") && has("calendar")) parts.push("exCalendar");
  const form = (p) => parts.length === 1 ? p + "Long" : parts.length > 2 || p === "exCalendar" ? p + "Short" : p;
  const sentence = parts.length
    ? [x(greeting), ...parts.map((p) => x(form(p)))]
    : [x(greeting + "Alone").replace("{day}", now.toLocaleDateString(loc, { weekday: "long" }))];
  const none = !on("weather") && !has("weather");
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
  const steps = stepsFor(slotIds);
  slotChosen = Math.min(slotChosen, slotIds.length - 1);
  // The sketch: a tap on a place chooses it; its widget is chosen below.
  $("sketch").replaceChildren(bandSketch(), sketchColumns(steps, (step, i) =>
    el("button", { type: "button", class: "slot", "aria-pressed": String(i === slotChosen),
      "aria-label": slotLabel(i) + ": " + widgetName(slotIds[i]), onclick: () => { slotChosen = i; renderLayout(); } },
    icon(PAGE_ICONS[slotIds[i]]), el("b", {}, widgetName(slotIds[i])), el("small", {}, S.steps[step] + " px"))));
  // One select per place (slot0, slot1 ...); only the chosen one is shown.
  $("slotPick").replaceChildren(...slotIds.map((current, i) => {
    const options = S.widgets.filter((w) => allFit(withWidget(i, w.id))).map((w) => {
      const j = slotIds.indexOf(w.id);
      const name = j >= 0 && j !== i ? t("swapWith", { name: widgetName(w.id), n: j + 1 }) : widgetName(w.id);
      return el("option", { value: w.id, selected: w.id === current }, name);
    });
    // From a file written by hand: an unknown widget or one that does not fit.
    if (!options.some((o) => o.selected)) options.push(el("option", { value: current, selected: true }, widgetName(current)));
    const select = el("select", { id: "slot" + i, onchange: () => {
      slotIds = withWidget(i, select.value);
      layoutChanged();
      $("slot" + i).focus();
    } }, options);
    return el("div", { hidden: i !== slotChosen }, el("label", { for: "slot" + i }, slotLabel(i)), select);
  }));
  const chosen = slotIds[slotChosen];
  $("slotLink").replaceChildren(pageEl(chosen)
    ? el("a", { href: "#/" + chosen }, t("openSettings", { name: widgetName(chosen) }), icon("right")) : "");
  const layout = S.layouts.find((l) => l.steps.length === slotIds.length);
  const needWide = layout && layout.wide ? S.widgets.filter((w) => w.min === layout.wide).map((w) => widgetName(w.id)) : [];
  $("assignmentHint").textContent = t("assignmentHint") + (needWide.length ? " " + t("wideHint", { names: needWide.join(", ") }) : "");
}
// Another layout: fewer columns keep the first widgets, more columns get the
// first widgets that are not shown yet.
function chooseLayout(n) {
  if (n === slotIds.length) return;
  const ids = slotIds.slice(0, n);
  while (ids.length < n) {
    const free = S.widgets.filter((w) => !ids.includes(w.id));
    const next = free.find((w) => allFit([...ids, w.id])) || free[0] || S.widgets[0];
    ids.push(next.id);
  }
  slotIds = ids;
  layoutChanged();
}
$("language").addEventListener("change", renderLayout);
function layoutChanged() {
  renderLayout();
  setDirty(true);
}
function widgetName(id) {
  const key = "widget" + id.charAt(0).toUpperCase() + id.slice(1);
  return TEXTS[lang][key] ? t(key) : id;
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
    el("dt", {}, t("signal")), el("dd", {}, b, " " + word + " (" + w.rssi + " dBm)"),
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
      } }, n.ssid + (n.secure ? "" : " (offen)"), b);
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
    if (!parsed || typeof parsed !== "object" || Array.isArray(parsed)) throw new Error("not an object");
    config = parsed;
    fillForm();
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

function setOrDelete(obj, key, value) {
  if (value === "" || value === undefined || value === null) delete obj[key];
  else obj[key] = value;
}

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

  // Departures
  const m = c.widgets.mvg = c.widgets.mvg || {};
  delete m.lines;
  delete m.sections;
  delete m.direction;
  setOrDelete(m, "name", check("mvgName", 64));
  m.time_format = segValue($("mvgTime")) || "clock";
  const incidents = Number(segValue($("mvgIncidents")) || "1");
  if (incidents === 1) delete m.incidents; else m.incidents = incidents;
  const usesMvg = slotIds.includes("mvg");
  const lineError = (msg) => errors.push(["mvgLinesError", msg]);
  if (mvg.mode === "list") {
    setOrDelete(m, "station", mvg.station ? mvg.station.id : "");
    if (mvg.station && !allTicked(0, mvg.station.id, mvg.pick)) {
      const lines = linesOf(mvg.pick, true);
      if (lines.length > MAX_LINES) lineError(t("tooManyLines"));
      if (!lines.length) lineError(t("noLinesChosen"));
      m.lines = lines;
    }
    if (!mvg.station && usesMvg) errors.push(["mvgStation", t("stationMissing")]);
  } else if (mvg.mode === "dir") {
    setOrDelete(m, "station", mvg.station ? mvg.station.id : "");
    if (!mvg.station && usesMvg) errors.push(["mvgStation", t("stationMissing")]);
    m.sections = [0, 1].map((i) => {
      const name = (mvg.names[i] || $("secName" + i).placeholder).trim();
      if (bytes(name) > 24) errors.push(["secName" + i, t("tooLong", { n: 24 })]);
      const lines = linesOf(mvg.pick, i);
      if (lines.length > MAX_LINES) lineError(t("tooManyLines"));
      if (!lines.length && mvg.station) lineError(t("noLinesInSection", { name }));
      return { name, lines };
    });
  } else {
    if (!mvg.station && usesMvg) errors.push(["mvgStation", t("stationMissing")]);
    if (!mvg.station2 && usesMvg) lineError(t("secondStationMissing"));
    const stations = [mvg.station, mvg.station2];
    // The widget's station is the first one.
    setOrDelete(m, "station", mvg.station ? mvg.station.id : "");
    m.sections = [0, 1].map((i) => {
      const st = stations[i];
      // The first station's title is the display name above.
      const own = i === 0 ? $("mvgName").value : mvg.names[i];
      const name = (own || (st ? st.name : "")).trim() || t("section") + " " + (i + 1);
      if (bytes(name) > 24) errors.push([i === 0 ? "mvgName" : "secName" + i, t("tooLong", { n: 24 })]);
      const pick = i === 0 ? mvg.pick : mvg.pick2;
      const s = { name };
      if (st) s.station = st.id;
      if (st && !allTicked(i, st.id, pick)) {
        const lines = linesOf(pick, true);
        if (lines.length > MAX_LINES) lineError(t("tooManyLines"));
        if (!lines.length) lineError(t("noLinesInSection", { name }));
        s.lines = lines;
      }
      return s;
    });
  }

  // Weather
  const w = c.widgets.weather = c.widgets.weather || {};
  const lat = parseNumber($("weatherLat").value), lon = parseNumber($("weatherLon").value);
  const bad = (lat === null) !== (lon === null) || Number.isNaN(lat) || Number.isNaN(lon) ||
    (lat !== null && (lat < -90 || lat > 90 || lon < -180 || lon > 180));
  if (bad) errors.push(["weatherCoordError", t("coordinatesBad")]);
  if (lat !== null && !bad) { w.latitude = lat; w.longitude = lon; } else if (!bad) { delete w.latitude; delete w.longitude; }
  setOrDelete(w, "name", check("weatherName", 32));

  // Calendar address
  if (calendarChange && !/^(https|webcal):\/\//i.test(calendarChange)) errors.push(["calendarError", t("urlBad")]);
  // Calendar: only what differs from the defaults is stored.
  const k = c.widgets.calendar = c.widgets.calendar || {};
  const days = Number($("calDays").value);
  if (days === 7) delete k.days; else k.days = days;
  const flag = (key, id, def) => { if ($(id).checked === def) delete k[key]; else k[key] = !def; };
  flag("all_day", "calAllDay", true);
  flag("past", "calPast", true);
  flag("location", "calLocation", false);
  flag("more", "calMore", false);
  flag("wrap", "calWrap", true);
  const words = $("calExclude").value.split(",").map((w) => w.trim()).filter((w) => w);
  if (words.length > CAL_MAX_WORDS) errors.push(["calExcludeError", t("calExcludeTooMany", { n: CAL_MAX_WORDS })]);
  if (words.some((w) => bytes(w) > CAL_MAX_WORD)) errors.push(["calExcludeError", t("tooLong", { n: CAL_MAX_WORD })]);
  if (words.length) k.exclude = words; else delete k.exclude;
  const every = Number($("calRefresh").value);
  if (every === 15) delete k.refresh_minutes; else k.refresh_minutes = every;
  if (!Object.keys(k).length) delete c.widgets.calendar;

  // TomTom drive time: only what differs from the defaults is stored.
  if (routeKeyChange && /\s/.test(routeKeyChange)) errors.push(["routeKey", t("routeKeyBad")]);
  const r = c.widgets.route = c.widgets.route || {};
  for (const which of ["from", "to"]) {
    const [, latId, lonId] = PLACE_IDS[which];
    const rawLat = parseNumber($(latId).value), rawLon = parseNumber($(lonId).value);
    const pos = routeCoords(which);
    if (!pos && (rawLat !== null || rawLon !== null)) {
      errors.push(["routeCoordError", t("coordinatesBad")]);
      continue;
    }
    if (!pos) { delete r[which]; continue; }
    const p = {};
    const hit = routePlace[which] && routePlace[which].name;
    if (hit) p.name = hit.slice(0, 32);
    p.latitude = pos.lat;
    p.longitude = pos.lon;
    r[which] = p;
  }
  const title = check("routeTitle", 32);
  if (!title || title === t("routeTitleDefault")) delete r.title; else r.title = title;
  const alt = Number(segValue($("routeAlt")) || "2");
  if (alt === 2) delete r.alternatives; else r.alternatives = alt;
  if ($("routeNorthUp").checked) r.north_up = true; else delete r.north_up;
  const win = routeWindow();
  if (win !== "always" && !(clockMin(win.from) >= 0 && clockMin(win.to) > clockMin(win.from))) {
    errors.push(["routeWindowError", t("routeWindowBad")]);
  }
  if (JSON.stringify(win) === JSON.stringify(DEFAULT_WINDOW)) delete r.window; else r.window = win;
  if (!Object.keys(r).length) delete c.widgets.route;

  // Display
  c.layout = c.layout || {};
  c.layout.slots = slotIds.slice();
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
const te = (key, vars) => {
  let s = TEXTS.en[key] || key;
  if (vars) for (const k of Object.keys(vars)) s = s.replace("{" + k + "}", vars[k]);
  return s;
};
const SOURCE_NAMES = { mvg: "pathMvg", weather: "pathWeather", calendar: "pathCalendar", route: "pathRoute" };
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
    ...kv(te("sysRestart"), d.restart_reason + (d.restart_unplanned ? " – " + te("sysUnplanned") : "") + " · " + te("sysStart", { n: d.boot || 1 }),
      d.restart_unplanned ? "error" : ""),
    // A warning only without a connection; a weak signal is said in words.
    ...kv(te("sysWifi"), d.wifi_connected ? te("sysConnected", { rssi: d.rssi, q: quality(d.rssi) }) : te("sysNotConnected"),
      d.wifi_connected ? "" : "warn"),
    ...kv(te("sysDrops"), te("sysDropsText", { n: (r.wifi || {}).drops || 0, day: (r.wifi || {}).drops_24h || 0 })),
    ...kv(te("sysClock"), te(d.time_valid ? "sysClockSet" : "sysClockNotSet"), d.time_valid ? "" : "warn"),
    ...kv(te("sysMemory"), te("sysMemoryText", { free: Math.round(d.heap_free / 1024), min: Math.round(d.heap_min_free / 1024), block: Math.round(d.heap_largest / 1024) })),
    ...kv(te("sysPsram"), te("sysPsramText", { free: num(d.psram_free / 1048576, 1), size: num(d.psram_size / 1048576, 1) })),
    ...kv(te("sysCounts"), r.log.warnings + (r.log.warnings === 1 ? " warning, " : " warnings, ") + r.log.errors + (r.log.errors === 1 ? " error" : " errors"), r.log.errors ? "error" : r.log.warnings ? "warn" : ""));
  $("sysSources").replaceChildren(...(r.sources || []).flatMap((s) => {
    const parts = [te(STATE_KEYS[s.state] || s.state)];
    if (s.last_success) parts.push(te("sysLastOk", { time: sysTime(s.last_success), s: num(s.duration_ms / 1000, 1) }));
    if (s.failures_in_row) parts.push(te("sysFailing", { time: sysTime(s.last_failure), problem: s.problem, n: s.failures_in_row }));
    else if (s.failures) parts.push(te("sysLastFailure", { time: sysTime(s.last_failure), problem: s.problem }));
    const bad = s.state === "stale" || s.state === "no data" || s.failures_in_row > 0;
    // Second line, like on the display: the fails (a fail is a series of
    // failed attempts until the source works again) and the attempts.
    const counts = te("sysFails", { n: s.fails || 0, day: s.fails_24h || 0 }) + " · " +
      te("sysTotals", { ok: s.successes, failed: s.failures });
    return kv(SOURCE_NAMES[s.name] ? te(SOURCE_NAMES[s.name]) : s.name, [parts.join(" · "), el("br"), counts], bad ? "warn" : "");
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
    renderSystem(await api("api/system", { passive: true }));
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
const pageEl = (name) => document.querySelector('main .page[data-page="' + name + '"]');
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
// in their order, then one the band shows anyway (the weather) and one with
// an entry to correct.
const HOME = [["g_display", ["layout"]], ["g_widgets", null],
  ["g_device", ["wifi", "firmware", "backup", "time", "restart"]], ["g_diag", ["system"]]];
const PAGE_ICONS = { layout: "layout", mvg: "train", weather: "cloud", calendar: "cal", route: "car", wifi: "wifi",
  firmware: "dl", backup: "file", time: "clock", restart: "power", system: "pulse" };
function homeWidgets() {
  const shown = [];
  for (const id of slotIds) if (!shown.includes(id)) shown.push(id);
  for (const w of S.widgets) if ((w.band_alone || pageErrors[w.id]) && !shown.includes(w.id)) shown.push(w.id);
  return shown;
}
// Second line of a row, from the forms as they are now (not as saved).
const short = (s, n = 26) => (s.length > n ? s.slice(0, n - 1).trimEnd() + "…" : s);
const hasAddress = () => (calendarChange === null ? false : !!calendarChange || !!S.secrets.calendar_url);
function summary(name) {
  const tzName = () => {
    const known = TIME_ZONES.find(([v]) => v === $("timeZone").value);
    return known ? known[1][lang].replace(/ \(.*/, "") : short($("timeZoneCustom").value.trim() || "–", 20);
  };
  const lines = {
    layout: () => [t("nWidgets", { n: slotIds.length }), slotIds.map((id) => short(widgetName(id), 18)).join(", "),
      $("language").selectedOptions[0].textContent],
    mvg: () => ["MVG", short($("mvgName").value.trim() || (mvg.station ? mvg.station.name : "") || t("noStation")),
      t({ list: "modeList", dir: "modeDir", two: "modeTwo" }[mvg.mode])],
    weather: () => ["Open-Meteo", parseNumber($("weatherLat").value) === null ? t("noPlace")
      : short($("weatherName").value.trim() || (place && place.name) || fmtCoord(parseNumber($("weatherLat").value)) + " / " + fmtCoord(parseNumber($("weatherLon").value)))],
    calendar: () => ["Google", t(hasAddress() ? "calendarSet" : "calendarUnset")],
    route: () => {
      const name = (which) => {
        return routeCoords(which) ? (routePlace[which] && routePlace[which].name) || "?" : "?";
      };
      if (!hasRouteKey()) return ["TomTom", t("routeKeyUnset")];
      if (!routeCoords("from") || !routeCoords("to")) return ["TomTom", t("routePlacesMissing")];
      return ["TomTom", short($("routeTitle").value.trim() || t("routeTitleDefault"), 18), short(name("from"), 14) + " → " + short(name("to"), 14)];
    },
    wifi: () => [short((S.wifi || {}).ssid || "–"), (S.wifi || {}).ip || "–"],
    firmware: () => [t("versionInstalled", { v: (S.device || {}).firmware || "–" })],
    time: () => [tzName(), short($("ntpServer").value.trim() || "pool.ntp.org")],
  };
  if (lines[name]) return lines[name]().join(" · ");
  return t(pageEl(name) ? "s_" + name : "s_none");
}
// Widgets that cannot show anything yet.
const NEEDS_SETUP = {
  mvg: () => !mvg.station || (mvg.mode === "two" && !mvg.station2),
  weather: () => parseNumber($("weatherLat").value) === null,
  calendar: () => !hasAddress(),
  route: () => !hasRouteKey() || !routeCoords("from") || !routeCoords("to"),
};
// Parts of the configuration per row, to tell which ones differ from the
// state as loaded ("geändert"). The baseline is taken from the forms
// themselves (as long as nothing was changed), so defaults the forms add do
// not count as a change.
const AREAS = {
  layout: (c) => [c.layout, c.language, c.display],
  mvg: (c) => c.widgets.mvg, weather: (c) => c.widgets.weather,
  calendar: (c) => [c.widgets.calendar, calendarChange !== undefined],
  route: (c) => [c.widgets.route, routeKeyChange !== undefined],
  time: (c) => [c.time_zone, c.ntp_server],
};
let baseline = null;
function areaState() {
  const c = buildConfig().config, out = {};
  for (const [name, part] of Object.entries(AREAS)) out[name] = JSON.stringify(part(c));
  for (const w of S.widgets) if (!AREAS[w.id]) out[w.id] = JSON.stringify(c.widgets[w.id]);
  return out;
}
function homeRow(name, title, now) {
  const n = pageErrors[name] || 0;
  const own = !!pageEl(name);
  let mark = null;
  if (n) mark = el("span", { class: "mark" }, n === 1 ? t("oneError") : t("nErrors", { n }));
  else if (NEEDS_SETUP[name] && NEEDS_SETUP[name]()) mark = el("span", { class: "mark setup" }, t("setupMark"));
  else if (baseline && name in now && now[name] !== baseline[name]) mark = el("span", { class: "mark changed" }, t("changedMark"));
  return el("a", { class: "item", href: own ? "#/" + name : null, "aria-disabled": own ? null : "true",
    "aria-current": shownPage() === name ? "page" : null },
  icon(PAGE_ICONS[name]),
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
let status = null, statusLoading = false;
async function loadStatus() {
  if (statusLoading) return;
  statusLoading = true;
  try {
    status = await api("api/system", { passive: true });
  } catch (e) { /* the card keeps what it has */ }
  statusLoading = false;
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
  if (path.startsWith("secrets.calendar_url")) return "calendar";
  if (path.startsWith("secrets.tomtom_key")) return "route";
  if (/^(time_zone|ntp_server)/.test(path)) return "time";
  return "layout";
}

function showFieldErrors(errors) {
  document.querySelectorAll(".bad").forEach((e) => e.classList.remove("bad"));
  for (const id of ["mvgLinesError", "weatherCoordError", "calendarError", "calExcludeError", "routeCoordError", "routeWindowError"]) {
    if ($(id)) $(id).hidden = true;
  }
  document.querySelectorAll(".fielderr").forEach((e) => e.remove());
  for (const [id, msg] of errors) {
    const target = $(id);
    if (!target) continue;
    if (target.classList.contains("err")) {
      target.textContent = msg;
      target.hidden = false;
    } else {
      if (target.tagName === "INPUT" || target.tagName === "SELECT") target.classList.add("bad");
      target.after(el("p", { class: "err fielderr" }, msg));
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
  const map = [
    ["secrets.calendar_url", "pathCalendarUrl"], ["secrets.tomtom_key", "pathTomtomKey"], ["widgets.route", "pathRoute"], ["widgets.mvg", "pathMvg"], ["widgets.weather", "pathWeather"],
    ["widgets.calendar", "pathCalendar"], ["layout", "pathLayout"], ["display", "pathDisplay"],
    ["language", "pathLanguage"], ["time_zone", "pathTimeZone"], ["ntp_server", "pathNtp"],
  ];
  for (const [prefix, key] of map) if (path === prefix || path.startsWith(prefix + ".")) return t(key);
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
  if (calendarChange !== undefined || routeKeyChange !== undefined) request.secrets = {};
  if (calendarChange !== undefined) request.secrets.calendar_url = calendarChange;
  if (routeKeyChange !== undefined) request.secrets.tomtom_key = routeKeyChange;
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
