# Adding a widget

A widget is a folder in `lib/widgets/src/widgets/`. The list of widgets, the
settings page and the tests are made from these folders, so no file outside
the new one has to be edited by hand (documentation aside). All widgets are
part of the firmware; only the configured ones are active.

## Start from the template

1. Copy `lib/widgets/src/widgets/_template/` to a folder named like your
   widget's ID: lower case letters, digits and `_`, best at most 8 characters
   (the system log has that much room). The ID is also the key in the
   configuration (`widgets.<id>`) and must never change after a release.
2. In all files of the copy replace `_template` with the ID.
3. In `widget.json` set `name` and `order` (the other widgets use 10, 20,
   30, …; the template's 1000 is a placeholder).
4. Build or test as usual. PlatformIO runs `tools/gen_widgets.py`, which
   rewrites `generated_widgets.*`, `generated_testing.h` and
   `web/widgets.js`; commit them with the widget.

The template shows a text from the configuration. It is compiled and tested
like a widget, but it is not in the list, so it does not take part in the
firmware.

## The files

| File | What it holds |
|---|---|
| `widget.json` | ID, name, smallest column width, band, API, secret, the page on the settings page. All keys are explained at the top of `tools/gen_widgets.py`. |
| `widget.h`, `widget.cpp` | The data source (`DataSource`), the view (`View`, see `widgets/widget.h`), `createSource()` and `createView()`. Larger widgets split off the configuration (`config.*`), the data model and the view. |
| `texts.h`, `texts.cpp` | Texts on the display, German and English. |
| `testing.h` | What the tests need, see below. Not part of the firmware. |
| `settings.js` | Optional: parts of the settings page that the fields cannot do. |
| `mock.json` | Optional: example data for `tools/mock_device.py`; its `config` is also used by the contract test. |

A symbol of the settings page other than the existing ones goes into `ICONS`
in `web/app.js` (without it a placeholder is shown).

## A widget with data from the network

Set `"api": true` and add:

- a class `Source` in `widget.h`: what the widget asks for. The data source
  only knows this class, so tests can answer without a network.
- `api.h`, `api.cpp`: the implementation on the device over HTTPS and
  `deviceSource()` (see `weather/api.*`). `createSource()` then also gets
  `Source* api` and returns `nullptr` without it.
- `"settings_routes": true` with `setup.*` if the settings page needs help
  from the device (e.g. a place search).

A `secret` has no test button unless its field has `test`; with
`"spaces": true` its value may contain spaces.

Check the terms of the service before using it, keep keys and private
addresses in a `secret`, never in the configuration, and store only invented
or shortened answers as test data.

### When it fetches

`schedule()` of the data source says how often and in which second of the
minute (`offset_s`, moved by a random `0..spread_s` per start). Second 1
redraws the minute; the widgets keep their own seconds:

| Seconds | Widgets |
|---|---|
| 2–15 | calendar, weather |
| 20–45 | departures (MVG, DB) |
| 46–59 | route |

- Rare or large fetches (every few minutes or less often) take 2–15.
- Fetches every minute take a free range, not the one of the departures or
  the route.
- Always with `spread_s`, so that not all devices ask a service in the same
  second (fair use).

After a failure the core waits `retry_s`, doubling with every further
failure up to the regular interval; after HTTP 429 (too many requests) it
pauses 30 minutes. The widget does nothing for this if it fetches over
`core/http.h` like the others. Overlapping seconds are no error: fetches run
one after the other (the shortest interval first), the later one only waits.

### While it fetches

A fetch can take seconds. Meanwhile the device draws the next minute and
answers KEY2/KEY3 in checkpoints (`core/fetch_checkpoint.h`): the HTTPS
reader runs one every 512 bytes. Two rules follow:

- **Change the visible data only at the end of `fetch()`.** Build the new
  data in local variables and take it over at the end
  (`forecast_ = std::move(forecast);`). A checkpoint draws the view in the
  middle of the fetch, and it has to show the old, complete data.
- **Long work calls `core::fetchCheckpoint()`** now and then, e.g. once per
  series when the calendar expands its repeating events. Calculations of a
  few milliseconds need none.

## `testing.h`

In the namespace `widgets::<id>::testing`:

- `readSetting()` (with settings): reads the section and returns the value
  kept for a field. `test_widget_settings` compares it with the defaults and
  limits in `widget.json`.
- `class Replay : public Source` (with an API): answers with `*body` instead
  of the network and then calls `core::fetchCheckpoint()`, like the HTTPS
  reader at the last block.
- `std::string largeResponse(int64_t now_s)` (with an API): a valid answer
  that is far larger than usual, with long texts. It has to be read
  successfully.
- `std::unique_ptr<DataSource> setUpSource()` (with a `secret` and no API):
  a data source set up with an invented secret, so that the contract test
  also draws the content and not only the message that the secret is
  missing.

## What every widget has to keep

`test_widget_contract` checks it for each widget, without further code:

- without configuration and with empty, broken, cut off or very large
  answers nothing crashes or hangs; an empty, broken, HTML or cut off
  answer counts as a failure and keeps the old data;
- a checkpoint in the middle of `fetch()` draws exactly what was shown
  before (visible data changes only at the end);
- at every column width from `min_step` on, the view draws only inside its
  column;
- its content is drawn at least once, not only the message that something
  is missing: with the `config` of `mock.json`, a replayed answer or
  `setUpSource()`.

Tests of the widget's own logic (parsing, layout) go into `test/test_<id>/`,
pictures of its states into `test_app_simulation`.

## Before it is done

- `pio test -e native` and `pio run -e xiao_esp32s3_plus` pass.
- A page `docs/widgets/<id>.md` for users and a line in the table of widgets
  in `README.md`.
- An entry in `CHANGELOG.md`.
- The CI summary shows how much flash each widget takes
  (`tools/widget_sizes.py`).
