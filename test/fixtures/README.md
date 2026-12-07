# Test fixtures

## `mvg/`

Data from the unofficial MVG API (`https://www.mvg.de/api/bgw-pt/v3/`).

| File | Content |
|---|---|
| `pasing_deps.json` | Departures at München-Pasing, captured 2026-10-03, reduced to line, transport type, line ID, destination and SEV flag |
| `pasing_lines.json` | Lines serving München-Pasing (`/lines/<globalId>`) |
| `hk_deps.json` | Departures at Holzkirchen, captured 2026-10-03, reduced as above |
| `hk_lines.json` | Lines serving Holzkirchen |
| `parse_deps.json` | Hand-written full departure records for edge cases: rail replacement services (SEV) and coupled regional trains |
| `rules_messages.json` | Hand-written: message types (INFO, INCIDENT), missing `realtime`/`infos` fields, `product` instead of `transportType`, unknown transport type |
| `rules_incidents.json` | Hand-written: S2 and S3 departures of a made-up station with three different INCIDENT texts spread over the trips (also on a cancelled trip), to check that the disruption text only uses the departures that are drawn |
| `rules_early_termination.json` | Hand-written: early termination (still stopping here / cancelled here / message without stop name) and a cancelled trip replaced by the real one |
| `rules_split_trains.json` | Hand-written: split trains (S1 short form, coupled regional trains), duplicates, delays of combined trips and all cases that must not be combined |
| `rules_replacement_duplicate.json` | Hand-written (made-up station): one delayed train listed twice under different planned times next to a genuinely cancelled trip, plus the near-misses that must stay separate (other platform, destination, cancelled, no real time, other direction, bus) |
| `rules_sorting.json` | Hand-written: order by planned time plus delay |
| `*_20261019.json` | Real responses captured 2026-10-19 around 22:30 local time (limit 100, all transport types) at Holzkirchen, Gmund, Schaftlach, Donnersbergerbrücke, Feldmoching and Pasing, reduced to the fields the firmware reads. RB 57 towards München Hbf only ran to Schaftlach at the time. Covers early termination (stopping here / cancelled here), a coupled train with one part cancelled, S1 split trains, coupled regional trains and replacement buses |
| `holzkirchen_full_20261019.json` | The same Holzkirchen response, unmodified with all fields (checks the stream filter) |

The hand-written files follow the structure of real responses. Their
behaviour (message texts such as "Fährt nur bis …", cancellation flags of
early-terminating trips) is modelled on observations of the API; the
captures from 2026-10-19 confirm the early-termination cases. All
`rules_*.json` times are on 2026-10-19 from 05:00 UTC.

## `calendar/`

Hand-written iCalendar files (RFC 5545) with invented events, no real
calendar data. All times are around Tuesday, 2026-10-20 (the time of the
overall UI design, 07:42 CEST).

| File | Content |
|---|---|
| `week.ics` | Structured like an export of Google Calendar: a VTIMEZONE for Europe/Berlin, a weekly series with a long folded description and an alarm, single events in local time and UTC, an all-day series every four weeks, a series with UNTIL and EXDATE, a cancelled event, a yearly all-day event since 1950, an ended series and an old single event |
| `busy.ics` | More events than fit into the column, long titles and multi-day events (all-day and timed) |

More cases (recurrence rules, moved and cancelled occurrences, other time
zones, folding inside UTF-8 characters) are written directly into
`test/test_calendar`.

## `weather/`

Responses of the Open-Meteo forecast API for München with the fields the
firmware requests.

| File | Content |
|---|---|
| `muenchen_20261020.json` | Response of 2026-10-20 18:30 (hourly and daily values, no 15 minute values): rain the next afternoon |
| `muenchen_20261022.json` | Response of 2026-10-22 07:30 with temperatures every 15 minutes from 24 hours back (here 20) to ahead, without the amount of precipitation; the days 2026-10-26 and 27 (hours and daily values) were added from the historical forecast API of Open-Meteo for the five days of step L |
| `muenchen_20261025.json` | Response of 2026-10-25 11:45 as the firmware requests it now (with `precipitation`): steady rain from 4 to 18 h (100 %, 0.1–1.1 mm per hour); the day the clocks went back |

## `settings/`

Responses for the setup help of the settings page (`test/test_settings`),
fetched 2026-10-25. The two station searches keep only some of the points
of interest the API returns (they are left out by the firmware anyway).

| File | Content |
|---|---|
| `mvg_locations_pasing_20261025.json` | MVG station search "pasing": seven stations, two points of interest |
| `mvg_locations_holzkirchen_20261025.json` | MVG station search "holzkirchen": stations in several places |
| `mvg_lines_pasing_20261025.json` | MVG lines of München-Pasing (`lines/de:09162:10`), complete |
| `openmeteo_geocoding_holzkirchen_20261025.json` | Open-Meteo place search "Holzkirchen" (language de), without the numeric region IDs |

## `ui/`

Reference images drawn with the real UI and widget code from the fixtures:
`mvg_columns.png` shows departures from real MVG responses
(`test/test_ui_preview`). `briefing_symbols.png` and
`briefing_parts.png` are sheets with the symbols, fonts and building blocks
of the "Briefing" layout; `briefing_*_columns.png`, `briefing_bands.png` and
`briefing_weather_extremes.png` show its columns, bands and the weather
chart with extreme values and a real day of steady rain, `briefing_departure_incidents.png` disruption
messages and two stations, `briefing_band_topics.png` sentences on
departures, events and tomorrow's temperature (`test/test_briefing`),
`sim_*.png` the whole screen in the simulation (`test/test_app_simulation`). Their image data is
compared byte by byte (metadata chunks that tools may add are ignored).
How to update them after an intended change of the appearance and strip
their metadata before committing:
[CONTRIBUTING.md](../../CONTRIBUTING.md#unit-tests).



## `route/` (not in the repository)

Recorded answers of the TomTom Routing API stay local: TomTom's terms (11.4)
do not allow storing or passing on results, so the folder is in
`.gitignore`. The English README picture with drive time and weather
(`ui/sim_route_weather_en.png`, framed by `tools/frame_screen.py`) was drawn
once, locally, from such an answer; no test draws or checks it.
