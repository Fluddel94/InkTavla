# TomTom Fahrzeit (drive time)

The travel time by car from a start to a goal with the traffic of now:
TomTom's suggested route with its name, travel time, jam and arrival, the
route on a small map with its jams and up to two alternatives. Widget ID
`route`; on the settings page it is called **TomTom Fahrzeit** / **TomTom
drive time**, the column title on the display is just **FAHRZEIT** /
**DRIVE TIME**. It needs a column of step M or L.

Every user needs an **own TomTom API key** (free, no credit card). The key
is a secret: it is kept in the protected storage of the device, never in
the configuration file, a backup or the log.

## Setting it up

The settings page does not have a page for it yet; until then:

1. Create an account at [developer.tomtom.com](https://developer.tomtom.com/)
   and a key in the dashboard. Allow **Routing API** and **Search API** for
   the key (restricting a key to the products it needs limits the damage if
   it ever leaks).
2. Store the key over USB (the input is hidden):
   ```sh
   python tools/inktavla_config.py tomtom-key --port COM5
   ```
   `--clear` removes it again.
3. Put `route` into `layout.slots` and set start and goal (see
   [Settings](#settings)), then send the file with
   `python tools/inktavla_config.py put my-config.json --port COM5`.

## The column

```
 [car] FAHRZEIT                       © TomTom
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
- **Map:** turned so that the start (ring) is on the left and the goal
  (square) on the right; north is not up. The suggested route is a thick
  line, jams with at least 2 minutes of delay are a thick bar on it: filled
  for a jam, outlined for slow traffic. Road works and other reports without
  a delay are not shown. The alternatives are dotted, with a numbered mark.
- **Alternatives:** the same numbers, the name, the travel time and the jam
  in brackets, in columns.
- The first route is always **TomTom's suggestion**, even if an
  alternative is a little faster (in the test week by at most 1.8 minutes;
  TomTom prefers it for other reasons, e.g. a shorter way). The
  alternatives follow by travel time; one that runs on the same roads as
  another (≥ 80 %) is left out.
- **Names** come from the route's own part (the part the other routes do
  not drive): its longest numbered road of at least 1 km, motorway before
  federal road before other numbers before a street name ("A99", "B2R",
  "Leopoldstraße"); otherwise the side of the straight line from start to
  goal ("Nord", "Süd", "Ost", "West"). Equal names get the side added. A
  route keeps its name from one update to the next while it stays the same.
- **Outside the time window** the column shows the travel time with free
  roads ("ohne Verkehr"), the route without jams and when the next update
  comes ("Nächste Abfrage Mi 6:00").
- While the data is old, the age badge ("Stand 7:45") takes the place of
  "© TomTom" in the title, like in the other columns.

Messages instead of the column: "TomTom-Schlüssel fehlt" (no key stored),
"Start und Ziel fehlen", "TomTom-Schlüssel prüfen" (the key was rejected:
wrong, or Routing not allowed for it), "Keine Route gefunden" and
"TomTom-Kontingent aufgebraucht".

## Settings

```json
"widgets": {
  "route": {
    "from": { "name": "Zuhause", "latitude": 48.137, "longitude": 11.575 },
    "to":   { "name": "Arbeit",  "latitude": 48.262, "longitude": 11.668 },
    "alternatives": 2,
    "window": { "days": "mon-fri", "from": "06:00", "to": "09:30" }
  }
}
```

| Setting | Type | Default | Description |
|---|---|---|---|
| `from`, `to` | object | none | Start and goal: `latitude` (−90 to 90), `longitude` (−180 to 180) in decimal degrees and an optional `name` (≤ 32 bytes, for the settings page). Both are needed. |
| `alternatives` | 0 to 2 | `2` | How many alternatives besides TomTom's suggestion. |
| `window` | object or `"always"` | Mon–Fri 06:00–09:30 | When the routes are updated: `days` (`"daily"`, a day like `"sat"` or a range like `"mon-fri"`, also `"sat-sun"`), `from` and `to` (`"HH:MM"`, `to` up to `"24:00"`, `from` before `to`). `"always"`: the whole week. |

The routes are updated **every 2 minutes** in the window, **every 3
minutes** if the window is always or longer than 20 hours a day. After a
start and with button 1 they are fetched at once, also outside the window.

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
  Monday to Friday 6:00–9:30 every 2 minutes needs about 2,400 a month,
  always every 3 minutes at most 14,880. Without prepaid credit, requests
  above the allowance are blocked, not charged.
- Results are not stored: the device keeps the last routes in its memory
  only (TomTom terms, clause 11.4).
- The key is part of the request URL (the Routing API v1 knows no key
  header); the device never logs URLs.
- Only driving by car, only one direction (start to goal).
