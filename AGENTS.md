# AGENTS.md

Notes for AI coding assistants working on InkTavla, the firmware of a 7.5"
e-ink display (ESP32-S3, PlatformIO, Arduino). People read
[CONTRIBUTING.md](CONTRIBUTING.md); this file only adds what an assistant
needs on top and points there instead of repeating it.

## Read first

- [CONTRIBUTING.md](CONTRIBUTING.md): [principles](CONTRIBUTING.md#principles),
  architecture, building, tests, tools. Follow the principles.
- [docs/widgets/adding-a-widget.md](docs/widgets/adding-a-widget.md): a new
  widget lives in its own folder; nothing outside it is edited by hand except
  documentation.
- [docs/configuration.md](docs/configuration.md#compatibility): what must
  stay compatible in `config.json`.

## Commands

```sh
pio test -e native                        # unit tests on the PC
pio run -e xiao_esp32s3_plus              # firmware build
INKTAVLA_UPDATE_PREVIEWS=1 pio test -e native   # rewrite reference images
python tools/gen_widgets.py --check       # generated widget files up to date
python -m unittest discover -s tools -p 'test_*.py'   # tests of the tools
git ls-files -z '*.c' '*.cpp' '*.h' '*.hpp' | xargs -0 clang-format --dry-run -Werror
python tools/png_strip.py --check         # images without metadata
python tools/check_ai_notes.py            # no AI notes, no session links
```

clang-format and the other tools come from `tools/requirements.txt` (pinned
versions; another clang-format version formats differently).

## Done means

- All commands above pass; CI runs the same and also `pio test -e native_asan`.
- Reference images in `test/fixtures/ui/` change only for an intended change
  of the appearance; look at every changed image before committing it.
- A change users notice has its documentation (`README.md`, `docs/`) and an
  entry under `[Unreleased]` in `CHANGELOG.md`, written from the user's view.
- No behaviour changes that were not asked for.

## Never

- Edit generated files by hand: `generated_widgets.*`, `generated_testing.h`
  and `web/widgets.js` come from `tools/gen_widgets.py` (commit them);
  `src/generated/` is made by the build and not committed.
- Rename or remove NVS namespaces or keys (`wifi`, `secrets`) or change
  `partitions.csv`: devices in use would lose their settings.
- Rename, remove or change the meaning of a setting in `config.json`, or a
  widget ID; add new settings instead
  ([Compatibility](docs/configuration.md#compatibility)).
- Unpin, bump or add a dependency on the side; check the license of a new
  one (the project is GPL-3.0-or-later).
- Commit images with metadata, or images other than PNG.
- Put secrets, keys, private addresses or personal data in code, tests or
  fixtures; test data is invented or shortened.
- Use plain HTTP or skip certificate checks for services on the internet.
- Reformat third-party code in `lib/qrcodegen/`.
- Add AI notes: no co-author lines, no "generated with" footers, never a
  link to a chat session (see [Contributing](README.md#contributing) in the
  README).

## Commits

[Conventional Commits](https://www.conventionalcommits.org/) in English,
`type(scope): description`, scopes as in
[Conventions](CONTRIBUTING.md#conventions); one topic per commit. Leave
`lib/core/src/core/version.h` alone: versions are set when releasing
([docs/releasing.md](docs/releasing.md)).
