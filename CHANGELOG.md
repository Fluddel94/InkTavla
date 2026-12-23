# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [1.3.1] - 2026-12-23

A small version: events of several days take up less room in the calendar,
the weather symbols have a new cloud, the wind sentences are shorter, and
the start screen no longer jumps.

### Changed

- Shorter wind sentences that no longer say the same thing twice:
  "Sturmböen möglich." instead of "Stürmisch, Sturmböen möglich." and "Dazu
  kräftige Böen." instead of "Dazu windig mit kräftigen Böen." (English
  likewise).
- New cloud in all weather symbols: no longer symmetrical, with an even
  outline; sun and cloud stand a little further apart. The two drops above
  the umbrella for light rain are at different heights.
- Calendar: an event of several days (holiday, trade fair) is listed only
  once instead of on every day: today if it is already running, else on
  its first day, with its end below the title ("bis Fr", "bis 31.10.",
  "bis heute") or, in the lines of the week, on the right. This leaves room
  for the other events.

### Fixed

- Line breaks: two names with a slash ("Anna/Paul") are broken after the
  slash instead of inside a name ("An-na/Paul"), in event titles and
  disruption messages. Long words next to a slash are still hyphenated.
- Start screen: the version is on a line of its own below the status, so
  it no longer moves when the status changes from the Wi-Fi connection to
  loading the data.

## [1.3.0] - 2026-12-19

This version brings the departures of Deutsche Bahn for a station anywhere
in Germany, with a station search on the settings page, the parts of a
train in one row and disruption messages. In band + 3 the wide column can
now be any of the three; it is chosen on the settings page, whose layout
page is now called "Widgets und Layout". The system page shows every data
source with its last update and the next fetch.

### Added

- Band + 3: the wide column (280 px) can be any of the three columns. On
  the settings page the arrows below the sketch move a place with its
  width; a widget that needs only the narrow width (such as the DB
  departures) can stay on the wide place. Configuration: `layout.wide`
  (1 to 3); without it the wide column is still where a widget needs it.
- Widget **DB departures** (`db`): live trains of one station in Germany
  (long-distance, regional, S-Bahn) from the OpenBoards API of Deutsche
  Bahn, with delays, platforms (step L), cancellations, disruption
  messages of the trains shown in DB's short form (on step L these trains
  with a warning sign), one row for the parts of a train with all their
  destinations and a cancelled train in the band sentence. Every user needs
  an own free access in the DB API Marketplace (client ID and API key); the
  settings page has a guide, **Zugang testen** / **Test access** and a
  **station search** by name (in a list of the DB InfraGO stations built
  into the firmware, from OpenStation, CC0; other stations by EVA number
  under "Advanced" with **Bahnhof prüfen** / **Check station**). Kinds of
  trains, a filter ("all except" / "only" lines, trains or destinations),
  the time as planned time with delay or actual time, and long-distance
  and regional trains in one list or two sections. Data source: Deutsche
  Bahn AG / DB InfraGO AG – OpenBoards API; see
  [the notes on the use](docs/widgets/db.md#using-the-openboards-api).
- Widget pages: list fields can have a mode as a list box in the same row
  (`"mode"` in `widget.json`), and the "Advanced" part can hold text, hint
  and part fields, not only coordinates.

### Changed

- The switch "Wetter im Satz des Bands nennen" (`widgets.weather.band`) now
  only takes the weather out of the band sentence: the weather picture and
  the temperature in the band stay whenever a place is set, also without a
  weather column. The weather keeps its row under "Aktive Widgets".
- Band sentence: the greeting alone no longer says "Abend" or "Tag" twice
  ("Einen schönen Montagabend.", "Noch einen schönen Montag.", "Have a nice
  Monday evening."). From 18:00 before sunset the weather sentence no longer
  talks about the afternoon or "am Abend" right after "Guten Abend" ("Sonnig
  bis zum Sonnenuntergang, später 18°."). "Es regnet bis in den Abend" is now
  "Der Regen hält an", so "Am Abend 9°." does not follow "Abend" again. The
  wind of tomorrow follows the sentence about tomorrow without a second
  "Morgen" ("Stürmisch, Sturmböen möglich."). In the afternoon the longest
  form says "Morgen ebenso, bis 8°." when tomorrow brings the same weather.
- Several destinations in one row ("Waldheim/Seedorf/Bergdorf"): shortened
  only as far as the width needs. The room left goes to the destinations
  in turn from the left instead of all being cut to the same length.
- Disruption text of the MVG and DB departures: only as many lines or
  trains as fit in a third of the line stand in front of the message
  ("S1, S2, S3 …: "), so that a message for many trains still shows its
  text.
- The departures widget of the MVG is called "MVG Abfahrten" / "MVG
  departures", and its time button "Uhrzeit" is now "Plan + Verspätung" /
  "Planned + delay"; the setting `time_format` is unchanged.
- Settings page: the page "Layout und Darstellung" / "Layout and display"
  is now called "Widgets und Layout" / "Widgets and layout", as the
  widgets shown are chosen there. Its places are listed with their number,
  width ("breit (M)", "schmal (S)") and a list box for the widget. Tapping
  a place in the sketch is gone, and so is the link to the settings of the
  chosen widget (the overview has them).
- The system page shows every data source in two lines: the whole name, and
  the last update with duration and size of the answer (or the failure
  while it lasts) and the time of the next fetch. The settings page shows
  the size and the next fetch too.

### Fixed

- Departures: when a train is cancelled, the band sentence names the next
  one with the time the column shows (planned time plus delay), not the
  planned time alone.

## [1.2.0] - 2026-12-14

The display stays responsive during updates: clock and buttons no longer wait
for a slow server. This version also fixes several calendar errors and makes
the settings page more robust.

### Added

- Releases carry `SHA256SUMS` and an attestation that GitHub Actions built
  `firmware.bin` and `firmware-full.bin` from the tagged commit; the web
  installer is only published with a firmware that passes this check.

### Changed

- The clock and the buttons KEY2 and KEY3 no longer wait for an update:
  while a source reads its answer, the device draws the new minute in
  between and opens the system page or the settings page at once; the
  update then goes on instead of being stopped and repeated. KEY1 waits
  until the running update is done, then fetches everything and refreshes
  the whole panel. A source shows its old data until its update is complete.
  The durations in the system log and on the system page leave out the
  time spent drawing in between.
- The route widget computes its routes in a fraction of a second instead
  of 5–8 s (the `rest` time in the system log).
- Settings page: *Close* asks first if there are unsaved changes.
- Settings page: saving removes `widgets.mvg.transport_types`, which the
  page does not show; the ticked lines say which departures are shown.

### Fixed

- A button press could be lost when the contacts bounced at the press.
- Calendar: cancelled dates of a series could show up again, when the list
  of excluded dates was very long, when a series of all-day events gave
  them with a time (Exchange) or for events of several days.
- Calendar: a series could lose its last day or its last occurrence while
  it was still running (all-day events, events of several days with an end
  date).
- Calendar: times given in the time zone `UTC` without a description of the
  zone were shown one or two hours off.
- Calendar: rules written in lower case were ignored.
- Calendar: broken entries no longer take other events with them, series
  that do not reach the coming days no longer count towards the limit of 400,
  and very large or broken files can no longer use up the memory.
- Route map: the number of an alternative could sit where two routes split or
  share their way; it now sits on a stretch of its own.
- Settings page: it no longer stays on *Loading* after an error of the
  display or with wrong values in a configuration written by hand.
- Settings page: place names are shortened to what the display accepts, and
  a long station name no longer blocks saving in the layout with two
  stations.
- Settings page: several smaller things, among them a note when the code of
  the QR link is no longer valid, and messages that screen readers announce.

## [1.1.0] - 2026-12-11

InkTavla 1.1.0 brings two new widgets: **Route**, the travel time by car
with the traffic of now on a small map (data from TomTom, with an own free
key), and **Wi-Fi QR code** for guests. The band now starts with the weather
and names trams and buses properly, the ice warning only comes near
freezing, and the next calendar event is only in the band if you switch it
on. Data sources that keep failing are asked less often, and the web
installer explains the way with the BOOT button and speaks German too.

### Added

- New widget **Route** (ID `route`, data from TomTom): the travel time
  by car from a start to a goal with the traffic of now, TomTom's suggested
  route with its name, jam and arrival on a small map, and up to two
  alternatives. Needs an own free TomTom key (never in the configuration
  file or a backup). It updates every 2 minutes in a time window (default
  Monday to Friday 6:00–9:30) or every 3 minutes all day, at a second
  between 46 and 59 so it never meets the departures. Outside the window
  the column shows the fastest route on free roads and when the next
  request comes ("Nächste Abfrage:" / "Mi 6:00"). Its page on the settings
  page has four parts: the key with a short guide and **Schlüssel
  testen**; the route (start and goal over TomTom's search, the name of
  the goal as the column title, `widgets.route.title`, default "Arbeit" /
  "Work", and the alternatives); map and test (**Norden oben**,
  `widgets.route.north_up`, on by default: north at the top instead of
  start left, goal right; and **Route testen** with a preview like the
  column); the time window with the requests it needs a month. Over USB,
  `tools/inktavla_config.py tomtom-key` stores the key; resetting the
  settings also deletes it. In its time window the band names a jam of
  5 minutes or more on TomTom's route ("9 Minuten Stau auf der A99.") or a
  closure on it; `widgets.route.band: false` (switch on its page) leaves it
  out. See `docs/widgets/route.md`.
- New widget **Wi-Fi QR code** (ID `wifi_qr`): a QR code that lets a phone
  join a network, e.g. the guest network, with its name and password as
  text (each can be switched off). Name and password are entered on the
  settings page; the password stays in the device's protected storage, may
  contain spaces and can also be set with
  `tools/inktavla_config.py wifi-qr-pass`. See `docs/widgets/wifi_qr.md`.
- The web installer has a button at the top right that switches between
  English and German; it starts in the language of the browser as before.
- The case is on MakerWorld, with print profiles for Bambu Lab printers;
  the README, `docs/case.md` and `case/README.md` link to it.

### Changed

- Band: the weather now opens the sentence, after a note about the display
  itself (no Wi-Fi, failed updates), then a cancellation, a jam and the
  event; when the sentence gets too long, the event gives way first, then
  the jam, then the cancellation, the weather last. The example sentence on
  the settings page follows.
- The band no longer names the next event of the calendar unless it is
  switched on: `widgets.calendar.band` is now `false` by default. **If you
  want the event in the band again**, switch on "Nächsten Termin im Satz
  des Bands nennen" / "Mention the next event in the band sentence" at the
  top of the page *Kalender* on the settings page (stored as
  `widgets.calendar.band: true`). A `config.json` that already has
  `"band": false` or `true` there keeps its meaning.
- A column whose updates fail from the start while the Wi-Fi works says
  **Abruf fehlgeschlagen** / **Update failed** with "Neuer Versuch läuft
  automatisch" / "Retrying automatically" instead of "Keine Daten" / "No
  data", which looked as if the widget were not set up.
- System page (KEY2): the data sources are a compact list, one line each
  with state, last update and fails ("fails · 24h"), and a second line only
  while a source is failing, so four sources fit. The duration of the last
  update and failures that are over are no longer shown there; they are on
  the page "System" of the settings page. The state card of the settings
  page shows four sources two by two.
- Settings page, page "Layout and display": the sketch shows below the name
  of each widget the service its data come from (MVG, Open-Meteo, TomTom,
  iCal), and the list to pick a widget names it after the name, e.g.
  "Abfahrten · MVG", so the departures are not taken for any city. The
  calendar now gives "iCal" instead of "Google" as its service (also on the
  overview), since any private iCal address works.
- On the overview of the settings page the group of widgets is called
  **Aktive Widgets** / **Active widgets**.
- A data source that keeps failing is asked less and less often: the retry
  time doubles with every failed attempt (departures 10, 20, 40 seconds,
  then every minute; calendar and weather from one minute up to their
  regular interval), and a service that answers "too many requests" (HTTP
  429) is not asked for 30 minutes. KEY1 retries at once.
- Calendar and weather are updated at a second between 2 and 15 (random
  per start) instead of second 0, so a large calendar no longer holds the
  clock back, and departures that arrive late are shown at once. A request
  for departures or weather stops after 20 seconds in all (before: 30
  seconds for the answer alone).
- The system log shows hourly the longest time of each part of an update
  (name lookup, connection, reading, rest) and of the refreshes of the
  panel. When a service answers with an error (e.g. HTTP 429 or 509), the
  line of the failed update also shows its `Retry-After` value or "no
  retry-after".
- Web installer: if no port is offered, a section of its own explains the
  way with the BOOT button step by step, above all that the board needs a
  RESET after the installation before the Wi-Fi can be set up ("Connect to
  Wi-Fi"). It also names all data the installer clears (Wi-Fi, calendar
  address, TomTom key, password of the Wi-Fi QR code). The same in
  `docs/troubleshooting.md` and `docs/updating.md`.

### Removed

- The grey note on the right of the heading of each page of the settings
  page ("Display", "MVG", "Device" …); it said little and looked like an
  advertisement.

### Fixed

- Band: the ice warning ("es kann glatt werden") only comes at 1 °C or
  below, now also for snow and sleet: snow used to warn at any temperature,
  and tomorrow's rain or sleet near freezing did not warn at all. The
  coldest wet hour counts (today from now to 23:00, tomorrow 06:00 to
  22:00).
- Band: a day with rain in the morning and snow in the evening was told as
  "Morgen früh Schnee"; now "Morgen früh Regen – Schirm einpacken. Ab
  19 Uhr Schnee – es kann glatt werden."
- Band and departures: trams and buses are named with their kind, e.g.
  "Die Tram 19 um 07:43 nach Pasing fällt aus." and "Der Bus 56 …, der
  nächste fährt um …" instead of "Die 19 …" (English "Tram 19 at …");
  likewise in front of a disruption message ("Tram 19: …"). S-Bahn, U-Bahn
  and regional trains keep their names ("S3", "RB6").
- The band no longer says "Guten Morgen" right after midnight: from 00:00
  to 03:59 it greets with "Ruhige Nacht." ("Have a good night."), without
  the weekday; "Guten Morgen" starts at 04:00.
- A long weather location name no longer pushes the credit "Open-Meteo" out
  of the column title; the name is shortened instead.
- Switching the layout from band + 2 to band + 3 on the settings page no
  longer puts a widget that needs the wide column (departures, route) into
  a narrow one, which the display refused to save. Of two such widgets the
  first stays.
- The overview of the settings page lists the weather without a column only
  while its band switch is on.
- Saving, resetting or restarting right after a firmware update (settings
  page or USB) no longer brings back the previous firmware.
- An answer that is cut off (the connection ends before the announced
  length) counts as a failed update instead of a success.
- If the name of the station cannot be fetched, it is asked again after 1,
  2, 4 … minutes (at most every hour) instead of with every update of the
  departures.
- Every Wi-Fi drop that is counted now has a line in the system log; a
  connection that the access point ended with "leaving" was left out.

## [1.0.0] - 2026-11-28

InkTavla 1.0.0 is the first stable version. It is a firmware for the Seeed
TRMNL 7.5" (OG) DIY Kit that shows the next departures of your station in
Bavaria, the weather and your calendar below a short sentence that sums them
up; it runs on the display itself and is set up in the browser. From this
version on a valid `config.json` stays valid with every 1.x firmware (see
"Compatibility" in `docs/configuration.md`). Compared with 0.5.0 there are no
new functions: the display recovers from hangs and slow servers by itself,
the calendar address can no longer end up in a backup, the documentation is
written for new users, and there is a 3D-printed case.

### Added

- The case: two 3D-printed stands for the kit, Slim (USB cable) and
  Slim+Battery (with room for the kit's battery), as STL files with their
  CadQuery source and checks in `case/`, under CC BY-NC-SA 4.0. Print
  settings and assembly in `docs/case.md`. The buttons are labelled R 3 2 1
  from behind, so the numbers match KEY1 to KEY3 of the board.
- The logo at the top of the README (light and dark mode), a photo of the
  display on its stand and the screen in German and in English side by side
  in a drawn frame.
- An issue template for bug reports.

### Changed

- Band: the warning of ice is part of the weather sentence ("Es schneit –
  es kann glatt werden.") and no longer a sentence of its own; after a
  dash it follows with a comma ("Schirm mit, es kann glatt werden.").
- Departures: disruption messages no longer end with a full stop.
- The documentation is reorganised for new users: a shorter README from
  installing to updating, one page per widget (setup, settings, data
  source, limits), pages for the settings page and the screen, more help in
  the troubleshooting guide, and the developer parts in `CONTRIBUTING.md`.
- The web installer links to the README and the troubleshooting guide.

### Fixed

- A watchdog restarts the display if its main loop hangs for 2 minutes, so
  an old picture with old departures never stays on the screen for good.
- A server that sends very slowly no longer holds the clock and the
  departures: the calendar is stopped after 90 seconds, departures and
  weather after 30 seconds (or 256 KB).
- Band: with outdated weather data it shows the placeholder (dotted cloud,
  "–°") instead of an empty space. In the afternoon a thunderstorm that ends
  is called a thunderstorm, not rain. If nothing fits, the greeting is left
  out first.
- Calendar: a large calendar could leave out events of today. Series that
  ended long ago no longer count against the limit of 400 events, and if
  more than 200 entries fall into the days shown, the latest days give way
  first. The system log notes when a limit is reached.
- Departures: a line with a very long name no longer shrinks the
  destinations of all departures; its symbol is at most twice as wide as
  usual and only its own row moves in.
- Departures 1 or 2 minutes early are sorted as shown (on time) and no
  longer disappear before their time.
- Departures: long disruption texts end with "…"; "Fährt nur bis Pasing."
  no longer shows the full stop in the destination. Hyphenation no longer
  adds a wrong linking "s" ("Signal-störung" instead of "Signals-törung",
  also "Unfall-stelle", "Weichen-störung").
- A calendar address in an imported or hand-written `config.json` (`url`,
  `ical`, `ical_url` or `address` under `widgets.calendar`) could be saved
  with **Trotzdem speichern** / **Save anyway** or over USB, and then
  appeared in the backup. It is now removed when the file is saved and when
  it is read, so it never leaves the protected storage.
- If the calendar address cannot be saved, the configuration file is no
  longer changed either.
- Settings page: a browser logged out by a login on another device said the
  page was closed; it now says that another device has logged in.
- Settings page: after an aborted firmware upload, the update button said an
  update was already running until the display restarted.
- The system log no longer gives a fetch the reason of a failed search on
  the settings page that happened at the same time.
- `inktavla_config.py get` asks again (up to three times) when a log line
  of the display damaged the transfer.

## [0.5.0] - 2026-11-24

The weather column has a new chart with weather symbols, and the band
sentence adapts its length to the space it has: it tells more when one
widget speaks and less when several do. Disruption texts are cut at the
letter, and how many lines they get is a setting. InkTavla is licensed under
GPL-3.0-or-later, and CI checks every image and 3D model of the repository
for personal metadata.

### Added

- License: GPL-3.0-or-later (`LICENSE`), with the license of the bundled fonts
  and libraries named in the README.

### Changed

- Band: the sentence adapts its length. Every part (notice, cancellation,
  weather, event) comes in a longer, the usual and a shorter form, and the
  band picks them so that the sentence fills at least half and at most
  about 85 % of its three lines: one widget alone tells more ("Heute wird
  es sonnig, bis 16°. Am Abend noch 9°.", "…, die nächste fährt um 08:14.",
  "…, danach um 14:00 Elternabend."), several get shorter ("S2 um 07:54
  fällt aus.", "09:30 Zahnarzt."), the event first, then the weather. The
  sentence is always in Fraunces 38 (no smaller size any more); only if even
  the shorter forms do not fit, the greeting and then the part of the lowest
  rank are left out. With nothing else to say the greeting names the
  weekday ("Guten Morgen und einen schönen Dienstag."). The example in the
  sketch of the settings page follows the same idea. No new settings.
- Weather column: new chart. It shows the whole day from 0 to 24 o'clock on
  all steps (step S up to now 5 to 23) without rain bars, hour numbers and
  bottom line, and reaches down to the days below. At 5, 10, 15 and 20
  o'clock (step L: 2, 6, 10, 14, 18 and 22) the temperature of the hour
  stands on the curve with a 30 px weather symbol above it (at night the
  moon; showers at night as rain of the same strength). The curve is thin
  up to now and thicker from now on, with a dot at now. It is spread over
  at least 15 degrees (up to now 8), so small differences look small: a
  winter day from -3 to +3° fills about 40 % of the chart height instead of
  70 %; a day with 15 degrees or more between low and high fills it as
  before. On step L the hours of tomorrow's parts ("6–10") are bold and a
  little larger. No new settings.
- Departures: the station in the title has a round stop sign (H) instead of
  the location pin.
- MVG departures: the disruption text has a setting with three steps
  instead of a switch: off, one line (new default) or two lines
  (`widgets.mvg.incidents`: `0`, `1`, `2`; settings page *Abfahrten*). One
  list now gets at most two lines as well (up to now three). An old
  `config.json` keeps working: `false` means off, `true` two lines.
- MVG departures: further disruption messages are counted as "+1", "+2"
  (no "weitere"/"more", in every language), which leaves more room for the
  text itself. A disruption text that has to be cut ends with "…" right
  after the last letter that fits ("Wegen einer Stellwerksst…") instead of
  after the last whole word, which often left much of the line empty. This
  applies to a single line, to the last of two lines and to the cut in front
  of "+1". Other texts (calendar, band) are cut as before.
- MVG departures are fetched once a minute at a second between 20 and 45,
  chosen at random at every start, instead of at second 1 on every display
  (fair use of the free API). They are drawn with the redraw at second 1,
  so the panel still refreshes once a minute; the redraw no longer waits
  for a fetch. The system log names the second at the start
  (`updates at second 33 of every 60 s`).
- Configuration: the settings `layout.template`, `layout.grid` and
  `widgets.mvg.note` (and `note` in sections), dropped in earlier versions
  and only tolerated since, are now unknown settings: reported and ignored
  like a typing error. Remove them from an old `config.json` (saving on the
  settings page does not remove them any more). New section
  "Compatibility" in `docs/configuration.md`: from 1.0.0 on a valid
  `config.json` stays valid.
- System log: a failed Wi-Fi connection attempt or a lost connection names
  the signal of that access point (`attempt failed, -41 dBm, reason 202
  (AUTH_FAIL)`), so it shows when a near access point refuses the display
  and a far one is taken. New section in `docs/troubleshooting.md`.
- Development: `tools/png_strip.py` without an argument checks and cleans
  the whole repository (all folders except `.git`, `.pio` and build folders)
  instead of only the reference images; `--check` (CI) fails for any PNG with
  metadata, for JPG, WebP, GIF and other image formats, and for an STL whose
  header contains file paths, user or computer names or e-mail addresses (a
  header that names the project, license and repository is allowed). Cleaning
  keeps the pixels and the transparency table of a PNG and replaces such an
  STL header by `InkTavla case - CC BY-NC-SA 4.0 - github.com/Fluddel94/InkTavla`.
  A cut-off PNG is no longer written back. New tests in
  `tools/test_png_strip.py`, run by CI.
- Development: platform pioarduino 55.03.313 (Arduino-ESP32 3.3.13, ESP-IDF
  5.5.6, toolchain GCC 14.4.0, esptool 5.6.0) instead of 55.03.312-1. On a
  new PC the VS Code extension installs PlatformIO Core 6.2.0.post1, which
  55.03.312-1 refused ("not compatible with PlatformIO Core
  v6.2.0-post.1"); 55.03.313 accepts every Core from 6.2.0 on.

### Fixed

- Settings page: the example sentence in the band of the sketch now follows
  the switch "Ausfälle im Satz des Bands nennen" too (a cancelled S-Bahn,
  when the departures are in a place): alone in its longer form, with the
  weather or the event in the usual form, with both all three short.

## [0.4.0] - 2026-11-22

The display can now show two or three widgets in columns of three fixed
widths, and every widget can be taken out of the band sentence. The band
names the next event again, the weather has more symbols and warns of
strong wind, and the wide columns show more. The settings page is rebuilt
as an overview with pages and tells the state of the display at a glance.

### Added

- Layout with two widgets: `layout.slots` with two entries shows two columns
  of 367 px below the band instead of three.
- With three widgets the wide column (280 px) is where the departures are,
  so they can be in the middle or on the right, too.
- Band switch per widget: `widgets.weather.band: false` takes the weather
  out of the sentence of the band (the picture stays), `widgets.mvg.band:
  false` the cancellations. Where the weather is neither in a column nor
  fetched for the band (switch off), or has no place set, the band shows a
  dotted cloud and "–°" instead of the picture and the temperature.
- The band sentence names the next event of the calendar again, as its
  last part: "Um 09:30 Zahnarzt.", "Heute: Geburtstag Oma.", from the
  evening the first event of tomorrow ("Morgen um 08:00 Zahnarzt."). Each
  case (today or tomorrow, with a time or all day) has three wordings,
  chosen by the date and the time of day; English puts the title first
  ("Kino mit Lena at 18:30."). It is the first part to give way when the
  sentence is too long. Switch: `widgets.calendar.band`.
- Wind in the band: the weather widget fetches the hourly gusts
  (`wind_gusts_10m`). From 50 km/h the sentence says "Dazu windig mit
  kräftigen Böen.", from 65 km/h "Stürmisch, Sturmböen möglich." with
  "Kapuze statt Schirm" instead of "Schirm mit", and the picture becomes a
  windsock (with driven rain instead of the umbrella, a snowflake with wind
  lines for snow); from 105 km/h "Achtung, orkanartige Böen.". No speeds
  are shown.
- Band picture by intensity: the umbrella with two, four or six drops, heavy
  snow with three flakes, a thunderstorm with hail grains.
- More weather symbols in the weather column: light and heavy snow (one or
  three stars; codes 71/73/77/85 and 75/86), showers by intensity (80/81/82:
  one to three strokes) and a thunderstorm with hail (96/99). Rain and snow
  mixed (sleet) is rain with a snow star.
- More content in the columns of 367 px (band + 2): the weather chart shows
  the whole day from 0 to 24 o'clock with labels every four hours; below
  it the next day in three parts (6–10, 11–15 and 16–20 o'clock, each with
  the symbol of its strongest wet hour and a temperature) and the two days
  after it; the calendar shows the end time of the events of today and the
  next day ("10:00–11:30"); the departures show the delay with its unit
  ("+3 min").
- Settings page, "Layout und Darstellung": the two layouts as small
  sketches, the chosen one true to scale; tapping a place in the sketch
  chooses it, below it are the widget for that place (choosing a widget
  that is on another place swaps the two) and a link to its settings. The
  band in the sketch shows an example (date and time of the phone, a
  sentence that follows the band switches, weather picture or
  placeholder).
- Settings page: switches for the band on the page of every widget
  ("Wetter im Satz des Bands nennen", "Ausfälle im Satz des Bands nennen",
  "Nächsten Termin im Satz des Bands nennen").
- Settings page: a card at the top of the overview tells the Wi-Fi, the
  signal, the version, the running time and the state of every source
  (dot and time of the last update); asked for first on loading and on
  every change of page, without extending the time limit.
- Settings page: **Adresse testen** on the page *Kalender* has the display
  request the address typed in (or the saved one) and say how many events
  lie in the next 7 days or why it fails (new route `POST
  /api/calendar/test`; the address is never sent back or logged; the
  display stops after 30 s).
- `tools/mock_device.py` serves the settings page with made-up data to try
  it in a browser without the display.

### Changed

- The columns only come in three widths, the size steps S (214 px), M
  (280 px) and L (367 px). Every widget names the smallest step it is made
  for (departures M, calendar and weather S) and fits every wider column;
  the message of a widget that does not fit names the widths.
- The wordings of the weather sentence now change from day to day (with
  three wordings the same one was chosen every day).
- Calendar column: the lines of the rest of the week show the time on the
  right instead of in front; the titles start at the same position as the
  titles of today and the next day.
- The weather is fetched for six days instead of four (about 5.8 instead of
  4.2 KB).
- New logo on the start screen: a band across the top and two columns
  below it, the lower left one black (instead of the 2 × 2 grid).
- Settings page rebuilt as an overview with pages instead of tabs: the
  overview lists "Layout und Darstellung", the widgets that are on a place
  (and the weather, which the band shows, and every widget with an error),
  the device pages (Wi-Fi, firmware, backup, time, restart and reset) and
  "System"; every row opens its own page (address `#/mvg`, `#/wifi` …, so
  the back button and reloading work). The second line of every row tells
  the current entries, and a row has at most one mark: "n Fehler", then
  "Einrichten" (departures without a station, weather without a place,
  calendar without an address), then "geändert" (differs from the
  settings as loaded). Problems the display
  reports when saving link to the page of the setting.
- Settings page look: switches instead of tick boxes (the line lists keep
  their boxes), larger fields and buttons (at least 44 px to tap) with more
  contrast, time zone and time server on a page of their own instead of
  under "Erweitert", the save bar on every page, light and dark with the
  new logo, also as the icon of the browser tab. From 860 px two columns:
  the overview on the left, the open page on the right. Settings,
  `config.json` and the device interface are unchanged.

### Removed

- `layout.grid` (three columns of the same width, for trying out). A file
  that still has it is reported and shown with the standard widths; the
  settings page removes it when saving.

## [0.3.0] - 2026-11-08

The display now keeps a system log that shows what it does and why
something fails, on the display (KEY2) and on the settings page. Buttons
answer at once, the settings page is quicker and easier to use, and the
calendar shows emoji.

### Added

- System log: the display notes the start with the reason of the last
  restart, Wi-Fi, clock, failed and recovered updates of every data source
  with the reason, slow updates, the settings page, firmware updates and
  buttons, and once an hour a summary of the updates, the memory and the
  Wi-Fi signal. KEY2 shows the state of the device and the newest lines on
  the display; the new tab "System" of the settings page shows the state,
  the whole log with a filter and a download as a text file;
  `tools/inktavla_config.py log` reads it over USB. Always in English, so it
  can be shared to get help, and with fixed texts and numbers only (no
  addresses, Wi-Fi names or calendar titles). Warnings and errors survive a
  restart or a crash; nothing is written to flash. See `docs/system-log.md`.
- Counters on the system page, in the tab "System" and in the log: how often
  the Wi-Fi connection was lost ("drops") and how often every data source
  stopped working ("fails"; a series of failed attempts counts once), since
  the start and in the last 24 hours (these survive a restart).
- Calendar: emoji in event titles and locations are shown as 30 small
  pictures in the size of the text (hearts, faces, thumbs up, party, cake,
  gift, star, check mark, warning, fire, calendar, clock, phone, briefcase,
  house, medical, tooth, shopping cart, airplane, car, train, dining,
  coffee, soccer ball, Christmas tree and more); colours and skin tones make
  no difference.

### Changed

- Settings page: the tab "Gerät" holds what is set up and done on the
  device: Wi-Fi (moved from "Allgemein", with "WLAN wechseln"), backup,
  firmware update with the installed version, time zone, restart and reset.
  Uptime and memory are only in the tab "System", which shows the state.
- Settings page: the tabs look like index cards (the selected one white with
  a coloured strip on top) and wrap into a second row instead of scrolling
  sideways, so all tabs are visible on narrow windows and phones. Buttons
  show that they were pressed, and buttons that ask the display ("Refresh",
  search, "Netze suchen", "Nach Updates suchen") show a spinner until the
  answer is there.
- Web installer: also works with Firefox 151 or later on a computer (Firefox
  first asks to add a site permission add-on for the page). Uploading
  `firmware.bin` on the settings page works in every browser.

### Fixed

- Buttons are answered at once even while data is being updated: a press
  stops a running download (it is repeated right after), and the page asked
  for is drawn before the next update. Before, a press could wait for a
  whole update (several seconds for a large calendar, up to the timeout when
  a service did not answer) plus the refresh of the panel.
- Settings page: it no longer hangs for about 5 seconds now and then while
  loading (the device waited for an empty connection the browser opens in
  advance).
- Calendar: emoji and other characters the fonts do not contain no longer
  appear as several "?" ("Datenight???"). Emoji without a picture, skin
  tones, flags and the invisible characters that belong to emoji are left
  out, and the spaces around them are merged.

## [0.2.0] - 2026-11-05

The display can now be installed without building it yourself (web
installer) and updated over Wi-Fi from the settings page. The calendar
column gets its own settings.

### Added

- Update button on the settings page (Gerät / Device): "Nach Updates suchen"
  asks GitHub for the newest release, only when pressed, and offers a newer
  version with a link to its release notes; "Installieren" downloads its
  `firmware.bin` over HTTPS and installs it like an uploaded file (check,
  second app slot, going back if it does not run). A development build is
  never replaced by an older release. See `docs/updating.md`.
- Every device build also writes `firmware-full.bin`, the whole flash image
  from offset 0 (bootloader, partition table, OTA data, app); CI keeps it
  next to `firmware.bin`. Releases carry both files.
- Web installer (`installer/`, `tools/build_installer.py`) with ESP Web
  Tools 10.4.0: flashes the display from Chrome or Edge over USB and sets up
  Wi-Fi with Improv. It is published on GitHub Pages for every release
  (`.github/workflows/pages.yml`) and can be tried locally on `localhost`.
- Settings for the calendar column, on the settings page (Kalender /
  Calendar) and in `config.json` under `widgets.calendar`: period (today,
  today and tomorrow, the next 3 or 7 days), all-day events, past events of
  today, the place of an event below its title, a hint "+ 2 weitere Termine"
  when not all events of today or of the next day fit, titles in one line
  only, words that hide events, and the update interval (5 to 360 minutes).
  Without them the column looks as before. See `docs/configuration.md`.

### Changed

- The firmware check for uploads and downloads also requires the app
  description at the start of the image, so the whole flash image
  `firmware-full.bin` (which starts with the bootloader) is refused instead
  of being written into the app slot.
- Calendar titles that are too long now fill their last line and end with
  "…" where it is full, also in the middle of a word, instead of leaving out
  the whole next word.
- Calendar column: the lines of the rest of the week show the time in front,
  like today and tomorrow (weekday only on the first line of each day, then
  time and title); "MORGEN" shows only the weekday on the right ("Mi"),
  without the date.
- Hyphenation keeps "schr", "spr" and "str" together at the start of a
  syllable ("Be-spre-chung" instead of "Besp-re-chung"); it is used for
  calendar titles and disruption texts.

## [0.1.0] - 2026-11-02

First version. It runs on the reference hardware, the Seeed TRMNL 7.5" (OG)
DIY Kit (XIAO ESP32-S3 Plus, EE04 board, 7.5" UC8179 panel, 800 x 480).

### Added

#### Device and setup

- Start screen after power-on and every restart: logo, firmware version and
  "Verbinde mit WLAN …" or "Daten werden geladen …"; it switches to the
  briefing once every data source has a first result (at the latest 20 s
  after the start).
- Wi-Fi setup over the USB cable with Improv Serial. Credentials are saved
  in NVS only after they connected. Reconnection with pauses, Wi-Fi off and
  on after repeated failures, strongest access point. Without a saved
  network, after a failed setup attempt, or if the saved network is not
  reached for 10 minutes after the start, the whole screen explains the
  Wi-Fi setup.
- Time by NTP with a configurable POSIX time zone and time server.
- Buttons: KEY1 fetches everything and does a full refresh; KEY3 opens and
  closes the settings page.
- Panel driver for the UC8179 without an extra library: partial refresh of
  the changed areas only, full refresh every `display.full_refresh_minutes`
  (default 360).
- Fault tolerance: disturbances of up to 60 s are bridged silently; then
  every column keeps its last data with an age badge ("Stand 14:32") or
  shows "Keine Verbindung" / "Keine Daten". A failing widget only affects
  its own column.
- HTTPS with certificate check against the certificate bundle of the ESP32
  core; JSON and iCal are read from the stream.
- Configuration file `/config.json` in LittleFS with defaults, validation
  and issue reports (see `docs/configuration.md`). Secrets such as the
  calendar address live only in NVS and are never read back.
- USB commands `INKTAVLA CONFIG PUT/GET`, `INFO` and `SECRET SET/CLEAR`
  with the PC tool `tools/inktavla_config.py`.
- 16 MB partition table with two OTA app slots, LittleFS and a core dump.
- `docs/troubleshooting.md`.

#### Settings page

- Settings page in the browser of a device in the same network, opened
  with KEY3, and once by itself after the start while there are no settings.
  One-time code and QR code on the display, session cookie, closes 30
  minutes after the last action or after five wrong codes.
- Tabs General, Departures - MVG, Weather - Open-Meteo, Calendar - Google
  and Device: station search or global ID, means of transport and lines per
  direction or station, weather place search, calendar address (only shown
  as "set"; replace or remove), layout, language, full refresh, time zone
  and time server; download and load `config.json`, reset, restart.
- Saving checks with the same rules as over USB, lists the problems and
  restarts the device.
- Change Wi-Fi: the new network is tested and saved only if it works.
- Firmware update: upload of `firmware.bin`, checked while receiving and
  written to the other OTA slot; the new firmware confirms itself once it
  runs properly, otherwise the bootloader goes back to the previous one.
- German and English, like the display.

#### Briefing layout

- Band at the top: date and time, a sentence in Fraunces and a weather
  picture with the temperature of now. The sentence follows the time of
  day (the whole day, then the afternoon and evening, from the evening on
  tomorrow) and reports a missing connection, failing updates and cancelled
  departures among the next ones. While the settings page is open, the band
  shows its address, the one-time code and a QR code instead.
- Three columns below: departures (280 px), calendar and weather (214 px
  each), with dotted lines between them (`layout.dividers`). `layout.slots`
  orders the columns; `layout.grid` = `"equal"` gives three equal columns.
- Columns without their settings name what is missing; a widget on a slot
  it is not made for shows "Passt hier nicht".
- German and English texts.

#### Departures (MVG)

- Departures from the unofficial MVG API, fetched every minute at second 1,
  for one list, two directions of one station (freely named sections) or
  two stations; lines chosen per means of transport and direction.
- Processing from the MVG departure display: messages, duplicates, early
  termination, split trains incl. coupled regional trains, rail replacement
  services, delay of combined trips; sorted by expected departure; a
  delayed trip listed twice is shown once.
- MVV line symbols for S-Bahn, U-Bahn, tram and night tram; frames for
  buses, regional trains and rail replacement services. Time as clock or
  minutes (`time_format`), delays, cancellations struck through with a
  warning sign.
- Disruption text under the station title (`widgets.mvg.incidents`): the
  first message of the departures shown, "+2 weitere" for the others,
  German hyphenation.

#### Weather (Open-Meteo)

- Forecast from Open-Meteo for a place by coordinates, every 30 minutes.
- Chart from 5 to 23 o'clock: smoothed temperature curve and bars with the
  amount of precipitation per hour (square-root scale).
- The next three days with symbols (rain by intensity, showers, freezing
  rain, snow, thunderstorm, fog) and high/low; credit "Open-Meteo".

#### Calendar (iCal)

- Agenda of one calendar from its private iCal address (Google Calendar,
  Outlook, Nextcloud, iCloud), every 15 minutes: today, the next day with
  events and the rest of the week; countdown to the next event, running
  events marked "läuft", all-day badges, week number, "+3 weitere".
- Own streaming iCalendar reader (RFC 5545, up to 8 MB): recurrence rules,
  excluded, moved and cancelled occurrences, all-day and multi-day events,
  time zones from VTIMEZONE.
- Long titles wrap once with hyphenation.
- A wrong address (HTTP 401/403/404/410, or no iCal file) is shown as
  "Kalender-Adresse prüfen"; network errors as "Kalender nicht erreichbar".

#### Development

- PlatformIO project (pioarduino 55.03.312-1, Arduino-ESP32 3.3.12, board
  `seeed_xiao_esp32_s3_plus`) with pinned dependencies.
- Host tests (`pio test -e native`) with API responses as fixtures,
  reference images of the screen and a simulation of the whole main loop.
- Tools: font generator (`tools/fontgen`), symbol generator
  (`tools/icongen`), `tools/embed_web.py` (packs the settings page into the
  firmware), `tools/png_strip.py`.
- Third-party components: ArduinoJson 7.4.3 (MIT), QR Code generator 1.8.0
  by Project Nayuki (MIT), pyserial 3.5 (BSD-3-Clause), fonts Roboto
  Condensed and Fraunces (SIL OFL 1.1), panel register values as in
  Seeed_GFX (FreeBSD license). Weather data by Open-Meteo (CC BY 4.0).
