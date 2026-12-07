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

Check the terms of the service before using it, keep keys and private
addresses in a `secret`, never in the configuration, and store only invented
or shortened answers as test data.

## `testing.h`

In the namespace `widgets::<id>::testing`:

- `readSetting()` (with settings): reads the section and returns the value
  kept for a field. `test_widget_settings` compares it with the defaults and
  limits in `widget.json`.
- `class Replay : public Source` (with an API): answers with `*body` instead
  of the network.
- `std::string largeResponse(int64_t now_s)` (with an API): a valid answer
  that is far larger than usual, with long texts. It has to be read
  successfully.

## What every widget has to keep

`test_widget_contract` checks it for each widget, without further code:

- without configuration and with empty, broken, cut off or very large
  answers nothing crashes or hangs, and an empty answer counts as a failure;
- at every column width from `min_step` on, the view draws only inside its
  column.

Tests of the widget's own logic (parsing, layout) go into `test/test_<id>/`,
pictures of its states into `test_app_simulation`.

## Before it is done

- `pio test -e native` and `pio run -e xiao_esp32s3_plus` pass.
- A page `docs/widgets/<id>.md` for users and a line in the table of widgets
  in `README.md`.
- An entry in `CHANGELOG.md`.
- The CI summary shows how much flash each widget takes
  (`tools/widget_sizes.py`).
