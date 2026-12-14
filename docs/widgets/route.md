# Route

The travel time by car from a start to a goal with the traffic of now:
TomTom's suggested route with its name, travel time, jam and arrival, the
route on a small map with its jams and up to two alternatives; outside its
time window the fastest route on free roads. Widget ID
`route`; on the settings page it is called **Route** in both languages.
The column title on the display is the name of the goal, like the stop of
the departures or the place of the weather: **ARBEIT** / **WORK** unless
an own name is set. The data comes from TomTom. It needs a column of step
M or L.

Every user needs an **own TomTom API key** (free, no credit card). The key
is a secret: it is kept in the protected storage of the device, never in
the configuration file, a backup or the log.

## Setting it up

On the [settings page](../settings-page.md), page **Route**:

The page has four parts: **Schlüssel** / **Key**, **Strecke** / **Route**,
**Karte und Test** / **Map and test** and **Zeitfenster** / **Time
window** (above them the band switch, like on every widget page).

1. **Key.** Create a free account at
   [MyTomTom](https://my.tomtom.com/) (no credit card). On the left under
   **Keys** → **API & SDK Keys** ([my.tomtom.com/keys](https://my.tomtom.com/keys))
   click **Create Key**, enter a name and under **Products** tick only
   **Routing API** and **Search API** (restricting a key to the products it
   needs limits the damage if it ever leaks), then **Create key**. The
   ready-made "My First API key" works too, but it allows all products.
   Click the key in the **Key** column to copy it, paste it into the field
   and press **Schlüssel testen** / **Test key**: the display asks TomTom
   once for a short route and once for a place and says whether both work
   (or which product is not allowed yet). The page shows a short version of
   this guide while no key is set. The key is saved with the other
   settings; afterwards the page only says "Schlüssel gesetzt" / "key set"
   – it can be replaced or deleted, never read back.
2. **Route: start, goal and alternatives.** Search for an address, a place
   or a building (the search is TomTom's, through the display, and uses
   the key; the hits name the quarter and the town); the page shows the
   hit. **Name für die Anzeige** / **Name on the display** is the column
   title ("Arbeit" / "Work" unless changed, up to 32 bytes). Under **Erweitert**
   / **Advanced** the coordinates can be typed in by hand. Below:
   **Alternativen** / **Alternatives**, none, 1 or 2 besides TomTom's
   suggestion (one request either way).
3. **Map and test.** The switch **Norden oben** / **North up** (see the map
   below). Under **Vorschau** / **Preview**, **Route testen** / **Test
   route** requests the route once with the entries as they are (also
   before saving) and shows it like the column: name, travel time, jam,
   arrival, the map and the alternatives, with the length and the time
   without traffic below. The result is not kept.
4. **Time window:** "always", or the days (Monday to Friday, Monday to
   Saturday, every day, the weekend or an own range) and the hours. "Bis
   00:00" / "to 00:00" means midnight. Below, the page tells how often the
   display asks and about how many requests that makes in a month.
5. Put **Route** into a column (page **Layout und Darstellung**)
   and save.

Without the settings page: store the key over USB (the input is hidden)
with `python tools/inktavla_config.py tomtom-key --port COM5` (`--clear`
removes it) and send a configuration file with the settings below
(`python tools/inktavla_config.py put my-config.json --port COM5`).

## The column

```
 [car] ARBEIT                         © TomTom
 A99           ╭─ map ─────────────────────╮
 41 min        │ start ○━━━███━━━━━━━■ goal │
 [Stau: 6min]  │      ①···········②         │
 an 8:26       ╰────────────────────────────╯
 .............................................
 ALTERNATIVEN
 ① St2088            47 min   (Stau: 10min)
 ② B2R               54 min   (Stau: 12min)
```

- **Left:** the name of the route, the travel time (big) and below it the
  jam in a black badge ("Stau: 6min"). The travel time *contains* the jam;
  it is TomTom's estimate with the traffic of now. Without a jam the badge
  is left out. Then the arrival ("an 8:26") if you left now.
- **Map:** with **Norden oben** / **North up** (`north_up`, the default)
  north is at the top like on a paper map; a way that leads mostly north
  or south gives a narrow, smaller map. Switched off, the map is turned so
  that the start (ring) is on the left and the goal (square) on the right. The
  map begins 7 px right of the longest text on the left, so it grows when
  the texts are short. The lines are rounded on the screen (three passes
  of corner cutting; the ends stay where they are), so the simplified
  route has no hard corners. The suggested route is a thick
  line, jams with at least 2 minutes of delay are a thick bar on it: filled
  for a jam, outlined for slow traffic. Road works and other reports without
  a delay are not shown. The alternatives are dotted, with a numbered mark.
- **Alternatives:** the same numbers, the name, the travel time and the jam
  in brackets, in columns.
- The first route is always **TomTom's suggestion**, even if an
  alternative is a little faster (in a week of tests by at most 1.8 minutes;
  TomTom prefers it for other reasons, e.g. a shorter way). The
  alternatives follow by travel time; one that runs on the same roads as
  another (≥ 80 %) is left out.
- **Names** come from the route's own part (the part the other routes do
  not drive): its longest numbered road of at least 1 km, motorway before
  federal road before other numbers before a street name ("A99", "B2R",
  "Leopoldstraße"); otherwise the side of the straight line from start to
  goal ("Nord", "Süd", "Ost", "West"). Equal names get the side added. A
  route keeps its name from one update to the next while it stays the same.
- **Outside the time window** the column shows the fastest route on free
  roads, from a request without traffic, with its travel time ("ohne
  Verkehr") and, centred at the bottom of the column, when the next update
  comes ("Nächste Abfrage:" / "Mi 6:00"). If that request fails, the last
  route of the window stays, with its travel time on free roads.
- When the window opens, the column and the band do not show the traffic of
  an earlier day: until the first update the column shows the travel time
  with free roads.
- While the data is old, the age badge ("Stand 7:45") takes the place of
  "© TomTom" in the title, like in the other columns.

Messages instead of the column: "TomTom-Schlüssel fehlt" (no key stored)
and "Start und Ziel fehlen", each with "Auf der Einstellungsseite
einrichten (Taste 3)"; "TomTom-Schlüssel prüfen" (the key was rejected:
wrong, or Routing not allowed for it) and "Keine Route gefunden", each with
"Auf der Einstellungsseite prüfen (Taste 3)"; "TomTom-Kontingent
aufgebraucht".

## In the band

In its time window the band names a jam on TomTom's route from a delay of
5 minutes (all jams of the route together): "9 Minuten Stau auf der
A99." with the road of the largest jam, "9 Minuten Stau, vor allem auf der
A99." when the jams are on several roads, "9 Minuten Stau unterwegs."
without a road; shorter "9 min Stau auf der A99.", "A99: 9 min Stau."
(no shorter form without the road: on a full day the jam rather gives
way). A closure that TomTom reports on the route itself (usually
it drives around one) gives "Sperrung auf der A99.". English "A 9-minute
delay on the A99.", "A99: 9 min delay.", "Road closed on the A99.". The jam comes
after the weather and a cancelled departure and gives way before them (see
[the band](../screen.md#the-band)). There is no sentence about a faster
alternative: TomTom already suggests the fastest route with the traffic of
now. A detour that TomTom takes around a jam is seen on the map only.

## Settings

```json
"widgets": {
  "route": {
    "from": { "name": "Marienplatz", "latitude": 48.137, "longitude": 11.575 },
    "to":   { "name": "Ismaning", "latitude": 48.262, "longitude": 11.668 },
    "title": "Büro",
    "alternatives": 2,
    "window": { "days": "mon-fri", "from": "06:00", "to": "09:30" }
  }
}
```

| Setting | Type | Default | Description |
|---|---|---|---|
| `from`, `to` | object | none | Start and goal: `latitude` (−90 to 90), `longitude` (−180 to 180) in decimal degrees and an optional `name` (≤ 32 bytes, the search hit shown on the settings page). Both are needed. |
| `title` | text, ≤ 32 bytes | `"Arbeit"` / `"Work"` | Column title next to the car, the name of the goal. Empty or missing: "Arbeit" / "Work" in the display language. On the settings page: **Name für die Anzeige** / **Name on the display**; the default is not saved. |
| `alternatives` | 0 to 2 | `2` | How many alternatives besides TomTom's suggestion. |
| `north_up` | `true`, `false` | `true` | Map with north at the top; `false` turns it so that the start is on the left and the goal on the right. On the settings page: **Norden oben** / **North up**. Only `false` is saved. |
| `band` | `true`, `false` | `true` | Mention a jam in the sentence of the band (see [above](#in-the-band)). On the settings page: the switch at the top of the page *Route* ("Stau im Satz des Bands nennen"). Only `false` is saved. |
| `window` | object or `"always"` | Mon–Fri 06:00–09:30 | When the routes are updated: `days` (`"daily"`, a day like `"sat"` or a range like `"mon-fri"`, also `"sat-sun"`), `from` and `to` (`"HH:MM"`, `to` up to `"24:00"`, `from` before `to`). `"always"`: the whole week. |

The routes are updated **every 2 minutes** in the window, **every 3
minutes** if the window is always or longer than 20 hours a day, at a
second between 46 and 59 (chosen at random at each start), so the update
(up to about 10 s) never meets the departures (seconds 20–45). Right
after the window closes the route is requested once more **without
traffic** (`traffic=false`, no alternatives): the fastest way on free
roads. After a start, with button 1 and when the Wi-Fi comes back the
routes are fetched at once; outside the window also without traffic.

## Data source and limits

Data from the [TomTom Routing API](https://docs.tomtom.com/routing-api/)
(Calculate Route, version 1), © TomTom; the credit "© TomTom" is in the
title of the column. Product attributions of TomTom's map data:
[tomtom.com/legal/product-attributions](https://www.tomtom.com/legal/product-attributions/).

- Every user signs TomTom's terms with the own key
  ([terms and conditions](https://docs.tomtom.com/legal/terms-and-conditions));
  InkTavla promises nothing about them. The free tier is meant for
  evaluation; read the terms before using it every day.
- The free monthly allowance is per account (all keys share it): 20,000
  routes and 2,500 searches. One update is one request for all routes.
  Monday to Friday 6:00–9:30 every 2 minutes, with the request without
  traffic after each window, needs about 2,300 a month,
  always every 3 minutes at most 14,880. Without prepaid credit, requests
  above the allowance are blocked, not charged.
- Results are not stored: the device keeps the last routes in its memory
  only (TomTom terms, clause 11.4); the results of "Route testen" and of
  the search go to the settings page only.
- Setting up uses a few requests: "Schlüssel testen" one route and one
  search, every search one search, "Route testen" one route.
- The key is part of the request URL (the Routing API v1 knows no key
  header); the device never logs URLs. The settings page sends a key typed
  in only in the body of a request, never in an address, and the display
  never sends it back.
- Only driving by car, only one direction (start to goal).
