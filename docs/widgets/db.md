# DB departures

Live train departures of one station in Germany: long-distance, regional
and S-Bahn trains with delays, platforms, cancellations and disruption
messages, from the OpenBoards API of Deutsche Bahn. Everybody needs an own
free access (client ID and API key, see [below](#setting-it-up)).
Widget ID `db`.

## Using the OpenBoards API

InkTavla is an independent open-source client that shows departures
locally on your display.

- To use this widget you need your own account in the
  [DB API Marketplace](https://developers.deutschebahn.com/db-api-marketplace/apis/)
  and a subscription to the free usage plan of OpenBoards.
- Every user creates an own client ID and API key and stores them locally
  on the own display.
- The requests go directly from the display to Deutsche Bahn. There is no
  proxy: InkTavla does not hand out or broker access, and neither access
  data nor answers are stored centrally.
- The use of the API is subject to the terms of use and license conditions
  of Deutsche Bahn, which apply to you with your access.
- InkTavla is independent of Deutsche Bahn; it is neither developed nor
  supported nor endorsed by Deutsche Bahn.

Data source: Deutsche Bahn AG / DB InfraGO AG – OpenBoards API.

## Setting it up

On the [settings page](../settings-page.md), page **DB Abfahrten** / **DB
departures** (above the cards the band switch, like on every widget page):

1. **Access to DB OpenBoards.** The card at the top holds the client ID and
   the API key; while no key is set, a short guide is open:
   1. Register in the
      [DB API Marketplace](https://developers.deutschebahn.com/db-api-marketplace/apis/start).
      This needs a DB customer account (as on bahn.de), which can be
      created on the way.
   2. **Neue Anwendung erstellen** (create a new application), enter a
      title (e.g. "InkTavla") and leave the redirect URL empty. The
      Marketplace shows the **Client Secret (API Key)** only this one
      time: copy it at once.
   3. On the page of
      [OpenBoards](https://developers.deutschebahn.com/db-api-marketplace/apis/product/open-boards),
      click **Abonnieren** (subscribe) at the usage plan **Free**, choose
      the application and confirm.
   4. Enter the **Client ID** of the application (under **Anwendungen** /
      applications in the Marketplace) and the API key, then press
      **Zugang testen** / **Test access**: the display asks OpenBoards once
      (Frankfurt (Main) Hbf, one train per kind) and says whether the
      access works. The key is saved with the other settings; afterwards
      the page only says "API-Key gesetzt" / "API key set" – it can be
      replaced or deleted, never read back.
2. **Station.** Type part of the name and pick the station from the hits
   ("Muenchen Hbf", "münchen hauptbahnhof" and "Pasing" all work). The
   search runs on the display, in a list of the passenger stations of DB
   InfraGO built into the firmware (see [Station list](#station-list)); it
   asks nobody on the internet. Stations it does not know (other railways
   such as the Tegernsee-Bahn, stations abroad) are set by their **EVA
   number** under **Erweitert** / **Advanced**: seven digits, e.g. 8000261
   for München Hbf, given e.g. in the info box of the station's Wikipedia
   article ("IBNR"). **Bahnhof prüfen** / **Check station** asks
   OpenBoards once and shows the name of the station. The column title is
   always the name from the answer of OpenBoards.
3. **Trains.** Switches for long-distance (ICE, IC, EC, …), regional (RE,
   RB, …) and S-Bahn trains, then the **filter** in one row: **alle
   außer** / **all except** hides the trains named in the field, **nur** /
   **only** shows only them (see [filter](#filter)).
4. **Display.** **Plan + Verspätung** / **Planned + delay** (`15:15 +9`) or
   **Tatsächliche Zeit** / **Actual time** (`15:24`), how many lines of
   disruption text, and whether long-distance and regional trains are shown
   in two sections.
5. Put **DB Abfahrten** into a column (page **Widgets und Layout**) and
   save.

Without the settings page: store the key over USB (the input is hidden)
with `python tools/inktavla_config.py db-api-key --port COM5` (`--clear`
removes it) and send a configuration file with the settings below
(`python tools/inktavla_config.py put my-config.json --port COM5`).

The widget fits every column, from step S (214 px), see
[the screen](../screen.md#layouts-and-columns).

## The column

The title is the station with a train symbol. Below it the disruption
messages of the trains shown (off, 1 or 2 lines, with "+n" for more): the
most important first, as DB ranks them, in DB's short form (the first
line of the long text only when there is no short one), and without the
line in front when the text names it. A message
of no train shown is left out, and so are the causes of delays
("Verspätung aus vorheriger Fahrt"): the delay is in the row. Messages
of the lowest rank DB gives are left out too: notes on equipment and
access ("Fahrzeug ohne WLAN"), but also long planned construction work. Then one list or, with **two sections**, long-distance trains and regional
trains (the S-Bahn belongs to the regional trains). Rows of 28 px:

- **Line symbol:** S-Bahn as a pill ("S8"), other trains in a frame
  ("RE76", "ICE 586"). Long-distance trains have no line; they show their
  kind and number. On step S long-distance trains show only their kind
  ("ICE"). A label wider than "FLX 1234" shows only its kind too; on step
  L the limit is wider, so that night trains and TGVs keep their numbers
  ("NJ 40420", "TGV 9577"). A line of digits only gets its kind ("FLX
  30", "S3"). All destinations start at the same place, after the widest
  symbol shown.
- **Destination:** without the part of a station ("München Hbf
  Gl.27-36" → "München Hbf"); a part in brackets goes first when the name
  does not fit.
- **One row per train:** DB lists the parts of a train under their own
  numbers, a train split on the way ("RB55", "RB56", "RB57") as well as
  through coaches ("IC 416" and "EN 40416"). They are one row with the
  shortest label and all destinations, shortened only as far as the
  width needs ("Przemy./Warsza."); the row has the messages of all parts. Parts
  count as one train when DB links them, or when they leave at the same
  planned minute from the same platform with the same line. A cancelled
  part keeps its own row.
- **Platform:** only on step L, before the time ("Gl. 12"); a changed
  platform is white on black.
- **Time:** planned time and delay (`15:15 +9`, at most `+99`) or the
  actual time (`15:24`). A cancelled train keeps its planned time struck
  through. On step L a warning sign before the platform marks a
  cancelled train and every train with a message, also when the text is
  off; steps S and M have no room for it.

A cancelled train among the next two, within the next hour, is named in
the sentence of the band ("Der RE9 um 15:15 nach Augsburg fällt aus, der
nächste fährt um 15:45."), see [the band](../screen.md#the-band).

### Filter

The words of the filter are separated by commas, at most 10. A word
matches a train if it is:

- its line, spaces and case left out: "S1" matches the S1, not the S11;
- the letters of its line or its kind: "ICE", "RB";
- its category, also with the number: "BRB", "ICE586";
- otherwise a part of its destination: "Augsburg".

With **all except** the matching trains are hidden, with **only** only
they are shown. An empty field shows all trains of the chosen kinds.

## Settings

The settings page writes these settings into the section `widgets.db` of
`config.json` ([configuration.md](../configuration.md)). The API key is a
secret of the display, never part of the file.

| Setting | Type | Default | Description |
|---|---|---|---|
| `station` | text | `""` | EVA number of the station, e.g. `"8000261"`. Empty: widget not set up. |
| `client_id` | text (≤ 64 bytes) | `""` | Client ID of your application in the DB API Marketplace. Empty: widget not set up. |
| `long_distance` | `true`, `false` | `true` | Long-distance trains (ICE, IC, EC, …). |
| `regional` | `true`, `false` | `true` | Regional trains (RE, RB, …). |
| `suburban` | `true`, `false` | `true` | S-Bahn. |
| `filter` | list | `[]` | Words of the [filter](#filter), at most 10 of at most 32 bytes. |
| `filter_mode` | `"hide"`, `"only"` | `"hide"` | `"hide"`: show all except the matching trains; `"only"`: only them. |
| `time_format` | `"delay"`, `"clock"` | `"delay"` | Planned time with delay (`15:15 +9`) or the actual time (`15:24`). |
| `incidents` | `0`, `1`, `2` | `1` | Most lines of the disruption text under the station. `0` hides the text only; the warning signs at the trains (step L) stay. |
| `split` | `true`, `false` | `false` | Two sections: long-distance, then regional trains with the S-Bahn. |
| `band` | `true`, `false` | `true` | Mention a cancelled train in the sentence of the band. Only `false` is saved. |

## Data source and limits

- The departures come from **OpenBoards** of Deutsche Bahn (see
  [above](#using-the-openboards-api)). It covers trains ("heavy rail") of
  all operators in Germany, not buses, trams or U-Bahn.
- The free usage plan allows 10 requests a second; the display asks once a
  minute, at a second between 20 and 45 chosen at random at every start.
  **Zugang testen** and **Bahnhof prüfen** cost one request each.
- One request asks for the next **eight hours**, at most 10 departures per
  kind of train (15 with the filter **only**). OpenBoards cuts each kind
  after these; the display then leaves out everything after the last
  departure of the first kind that was cut, so that no train is missing in
  between. At a big station the list may therefore end after a quarter of
  an hour, at a small one it reaches far into the evening.
- At most 12 long-distance and 12 other trains are kept, as many as fit
  the column are drawn.
- Before the display knows the time (just after a start) it does not ask;
  the column says it is loading.
- Errors in the column: "Zugang fehlt" (no client ID or key), "Zugang
  prüfen" (OpenBoards rejects the access: wrong ID or key, or OpenBoards
  not subscribed for the application), "Bahnhof prüfen" (unknown EVA
  number), "Zu viele Anfragen" (the plan's limit was reached; the display
  waits).
- The answers are only kept in the display's memory; the results of the
  tests on the settings page go to the page only.

## Station list

The station search uses a list of about 5 700 stations (EVA number,
category and name) built into the firmware, about 140 KB of flash. It
comes from **OpenStation**, the open data of DB InfraGO AG on its passenger
stations ([CC0](https://creativecommons.org/publicdomain/zero/1.0/)), and
holds only these stations: other railways and stations abroad are missing,
although OpenBoards knows their departures (set them by EVA number). The
date of the data is in `lib/widgets/src/widgets/db/station_list.cpp`.

Stations rarely change, so the list is renewed only now and then (about
every six months, see [releasing](../releasing.md)); a station set up
earlier keeps working with an older list, because the display stores its
EVA number and takes the name from OpenBoards. To renew it, download the
current NeTEx file of OpenStation (<https://bahnhof.de/daten/netex>, about
310 MB, no account needed) and run

```
python tools/gen_db_stations.py <file>.xml
```

The file name carries the date of the data; the tool writes
`station_list.cpp` (one line `EVA;category;name` per station, sorted by EVA
number).
