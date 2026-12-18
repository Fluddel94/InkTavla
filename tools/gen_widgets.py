"""Generates the list of widgets from the widget.json files.

Every widget folder lib/widgets/src/widgets/<id>/ has a widget.json that
describes the widget. This script reads them and writes

    lib/widgets/src/widgets/generated_widgets.h    (Services, names, secrets)
    lib/widgets/src/widgets/generated_widgets.cpp  (widgetTypes(),
                                                    deviceServices(),
                                                    settingsRoutes())
    lib/widgets/src/widgets/generated_testing.h    (the widgets' testing.h,
                                                    for the tests only)
    web/widgets.js     (the widgets' pages of the settings page, their
                        texts and their settings.js)

The files are in the repository; the tool tests (test_gen_widgets.py, also
in CI) fail if they do not match the widget.json files. It also runs as a PlatformIO
pre-build script (extra_scripts in platformio.ini) and on its own:

    python tools/gen_widgets.py          write the files
    python tools/gen_widgets.py --check  only compare

widget.json (all keys except the optional ones are required):

    id           ID in the configuration ("layout.slots", "widgets.<id>"),
                 equal to the folder name and the C++ namespace
                 widgets::<id>
    order        number, the order of the list (settings page, band when two
                 parts have the same rank, secrets); unique
    name         {"de": ..., "en": ...}: name on the display (title of a
                 column without settings, system page), at most 30 characters
    min_step     "S", "M" or "L": smallest column the view is made for
    band         whether it adds something to the band
    band_alone   optional, default false: the band shows it even if it is in
                 no column (the weather, for its picture)
    band_default optional, default true: whether the switch
                 widgets.<id>.band is on while the configuration does not
                 set it (the calendar: false); only with band
    api          optional, default false: it has an API object
                 (<id>::Source, on the device <id>::deviceSource() in
                 <id>/api.h, a field in widgets::Services)
    settings_routes  optional, default false: it answers requests of the
                 settings page (<id>::addSettingsRoutes() in <id>/setup.h)
    secret       optional: {"name": NVS key (at most 15 characters),
                 "label": for error messages, "config_keys": keys removed
                 from configuration files (at most 4), "noun" and "help":
                 for tools/inktavla_config.py, "spaces" (optional): the value
                 may contain spaces and is not trimmed}
    settings     optional: the widget's page of the settings page (below)

"settings" (texts are {"de": ..., "en": ...}; foot and help steps may hold
HTML links):
    icon         symbol of the page (web/app.js ICONS)
    provider     first part of the line on the overview ("Open-Meteo")
    band         {"label", "hint" (optional), "hint_off" (optional: the hint
                 only while the switch is off)}: the switch
                 widgets.<id>.band; needed if and only if "band" is true
    groups       [{"title", "fields": [...]}]: a heading and a card each
    foot         optional, below the cards
    sketch       {"rank", "alone", "pair", "many"}: example of the band
                 sentence on the page "Layout", in the order of the rank,
                 the form by the number of parts; needed with "band"
    texts        optional, {name: text}: texts of settings.js, as
                 t("<id>.<name>")
Fields ("key": the member of widgets.<id>; a value equal to "default" is
not stored unless "keep" is true; "hint" is optional everywhere):
    text         key, label, max (bytes), default (optional, a text)
    switch       key, label, default
    choice       key, label, default, choices (values, [value, label] or
                 [value, label, small]); "style": "seg" for buttons,
                 "unit": "minutes" for plain numbers, "sep": a line above
    list         key, label, max_items, max_length, too_many: words
                 separated by commas, stored as a list; "mode" (optional):
                 a choice field drawn as a list box in the same row before
                 the words (its label is only for screen readers)
    secret       the widget's secret: label, states {set, unset, removing,
                 replacing}, check {pattern, message}, remove, test,
                 placeholder/help (optional); the title of its group names it
                 in messages; "test" labels a button for settings.js test()
    place        place with search: key (optional, else latitude/longitude
                 of the section itself), label (optional), name_key
                 (optional: text field the name of a hit goes into, else
                 stored as key.name), search (GET path, else settings.js
                 search()), placeholder, empty, sep
    advanced     fields: folded away under "Erweitert": {"type": "coords",
                 "place": key, "label"} (latitude/longitude of a place) and
                 text, hint or part fields
    hint         text
    part         name: drawn by settings.js part(name)
"required": true on a secret or place: the overview marks the widget
"Einrichten" while it is missing.
A file settings.js in the folder adds what the fields cannot do: its body
ends with "return {...}" (init, part, fill, collect, summary, needsSetup,
search, locked, test, changed, all optional) and runs before web/app.js, so
it may only use app.js inside these functions.

Folders whose name starts with "_" are not widgets: _template is the one to
copy for a new widget (docs/widgets/adding-a-widget.md).

What every widget folder provides (namespace widgets::<id>):
    widget.h  createSource(JsonObjectConst section, Source* api (if api),
                           core::ConfigIssues&) and
              createView(const DataSource&, ui::SizeStep)

Uses the Python standard library only.
"""

import glob
import json
import os
import re
import sys

WIDGETS_DIR = os.path.join("lib", "widgets", "src", "widgets")
KEYS = {"id", "order", "name", "min_step", "band", "band_alone", "band_default", "api", "settings_routes",
        "secret", "settings"}
SETTINGS_KEYS = {"icon", "provider", "band", "groups", "foot", "sketch", "texts"}
FIELDS = {  # type: (required keys, optional keys)
    "text": ({"key", "label", "max"}, {"default", "hint"}),
    "switch": ({"key", "label", "default"}, {"hint"}),
    "choice": ({"key", "label", "default", "choices"}, {"style", "unit", "sep", "keep", "hint"}),
    "list": ({"key", "label", "max_items", "max_length", "too_many"}, {"hint", "mode"}),
    "secret": ({"label", "states", "check", "remove"},
               {"test", "placeholder", "help", "hint", "required"}),
    "place": ({"placeholder", "empty"}, {"key", "label", "name_key", "search", "sep", "required"}),
    "advanced": ({"fields"}, set()),
    "coords": (set(), {"place", "label"}),
    "hint": ({"text"}, set()),
    "part": ({"name"}, set()),
}
INNER = {"coords", "text", "hint", "part"}  # the fields allowed under "advanced"
WEB_FILE = os.path.join("web", "widgets.js")
TESTING_FILE = os.path.join(WIDGETS_DIR, "generated_testing.h")
SECRET_KEYS = {"name", "label", "config_keys", "noun", "help"}
HEADER = "// Generated by tools/gen_widgets.py from the widget.json files - do not edit.\n"


def fail(path, message):
    raise SystemExit("gen_widgets.py: %s: %s" % (path, message))


# Namespaces next to widgets::<id> that an id would hide.
RESERVED = {"core", "hal", "ui", "fonts", "std"}


def text(value):
    """A line of text for a C++ string (written with cpp())."""
    return isinstance(value, str) and value != "" and value.isprintable()


def cpp(value):
    """A C++ string literal (same escapes as JSON for printable text)."""
    return json.dumps(value, ensure_ascii=False)


def check(path, widget):
    unknown = set(widget) - KEYS
    if unknown:
        fail(path, "unknown keys " + ", ".join(sorted(unknown)))
    for key in ("id", "order", "name", "min_step", "band"):
        if key not in widget:
            fail(path, "missing " + key)
    folder = os.path.basename(os.path.dirname(path))
    if widget["id"] != folder or not re.fullmatch(r"[a-z][a-z0-9_]{0,23}", folder):
        fail(path, "id must be the folder name (lower case letters, digits, _)")
    if folder in RESERVED:
        fail(path, "id must not be " + ", ".join(sorted(RESERVED)))
    if not isinstance(widget["order"], int) or isinstance(widget["order"], bool):
        fail(path, "order must be a number")
    name = widget["name"]
    if not isinstance(name, dict) or set(name) != {"de", "en"} or not all(
            text(v) and len(v) <= 30 for v in name.values()):
        fail(path, 'name must be {"de": "...", "en": "..."}, at most 30 characters')
    if widget["min_step"] not in ("S", "M", "L"):
        fail(path, "min_step must be S, M or L")
    for key in ("band", "band_alone", "band_default", "api", "settings_routes"):
        if not isinstance(widget.get(key, False), bool):
            fail(path, key + " must be true or false")
    if widget.get("band_alone") and not widget["band"]:
        fail(path, "band_alone needs band")
    if "band_default" in widget and not widget["band"]:
        fail(path, "band_default needs band")
    if "settings" in widget:
        check_settings(path, widget)
    secret = widget.get("secret")
    if secret is not None:
        if not isinstance(secret, dict) or set(secret) - {"spaces"} != SECRET_KEYS:
            fail(path, "secret needs " + ", ".join(sorted(SECRET_KEYS)) + " and may have spaces")
        if not isinstance(secret.get("spaces", False), bool):
            fail(path, "secret spaces must be true or false")
        if not text(secret["name"]) or not re.fullmatch(r"[a-z][a-z0-9_]{0,14}", secret["name"]):
            fail(path, "secret name: lower case, at most 15 characters")
        keys = secret["config_keys"]
        if not isinstance(keys, list) or not 1 <= len(keys) <= 4 or not all(
                text(k) and re.fullmatch(r"[a-z_]{1,15}", k) for k in keys):
            fail(path, "secret config_keys: 1 to 4 keys of at most 15 characters")
        if not all(text(v) and len(v) <= 30 for v in [secret["label"], secret["noun"]]):
            fail(path, "secret label and noun must be text of at most 30 characters")
        if not isinstance(secret["help"], list) or not all(isinstance(s, str) for s in secret["help"]):
            fail(path, "secret help must be a list of lines")


def is_text(value):
    return isinstance(value, dict) and set(value) == {"de", "en"} and all(
        isinstance(v, str) and v for v in value.values())


def is_name(value):
    return isinstance(value, str) and re.fullmatch(r"[a-z][a-z0-9_]{0,23}", value) is not None


def is_string(value):
    return isinstance(value, str) and value != ""


def is_flag(value):
    return isinstance(value, bool)


def is_count(value):
    return type(value) is int and value > 0


def is_text_or_string(value):
    return is_text(value) or is_string(value)


def is_check(value):
    if not isinstance(value, dict) or set(value) != {"pattern", "message"} or not is_text(value["message"]):
        return False
    try:
        re.compile(value["pattern"])
    except (re.error, TypeError):
        return False
    return True


def is_states(value):
    return isinstance(value, dict) and set(value) == {"set", "unset", "removing", "replacing"} and all(
        map(is_text, value.values()))


def is_help(value):
    return (isinstance(value, dict) and set(value) == {"title", "steps", "note"} and is_text(value["title"])
            and isinstance(value["steps"], list) and all(map(is_text, value["steps"])) and is_text(value["note"]))


def is_choices(value):
    """value, [value, label] or [value, label, small]; all values alike."""
    if not isinstance(value, list) or not value:
        return False
    rows = [c if isinstance(c, list) else [c] for c in value]
    return all(1 <= len(r) <= 3 and all(map(is_text_or_string, r[1:])) for r in rows) and (
        all(type(r[0]) is int for r in rows) or all(is_string(r[0]) for r in rows))


# What the value of a field key has to be ("default" and "fields" depend on
# the type of the field, see check_fields()).
VALUES = {
    "key": is_name, "name": is_name, "place": is_name, "name_key": is_name,
    "label": is_text, "title": is_text, "text": is_text, "hint": is_text, "remove": is_text, "test": is_text,
    "too_many": is_text, "empty": is_text, "placeholder": is_text_or_string,
    "max": is_count, "max_items": is_count, "max_length": is_count,
    "sep": is_flag, "keep": is_flag, "required": is_flag,
    "style": lambda v: v == "seg", "unit": lambda v: v == "minutes",
    "search": lambda v: is_string(v) and v.startswith("api/"),
    "choices": is_choices, "check": is_check, "states": is_states, "help": is_help,
}


def check_fields(path, fields, keys, inner=False):
    if not isinstance(fields, list) or not fields:
        fail(path, "settings: fields must be a list")
    for f in fields:
        kind = f.get("type") if isinstance(f, dict) else None
        if not isinstance(kind, str) or kind not in FIELDS or (kind not in INNER if inner else kind == "coords"):
            fail(path, "settings: unknown field type %r here" % kind)
        need, may = FIELDS[kind]
        if not need <= set(f) - {"type"} or set(f) - {"type"} - need - may:
            fail(path, "settings: field %s needs %s, may have %s" % (
                kind, ", ".join(sorted(need)), ", ".join(sorted(may))))
        for name, value in f.items():
            if name in VALUES and not VALUES[name](value):
                fail(path, "settings: %s of a %s field has a wrong value: %r" % (name, kind, value))
        if "key" in f:
            if f["key"] in keys:
                fail(path, "settings: key %r twice" % f["key"])
            keys[f["key"]] = kind
        default_ok = {"switch": is_flag, "text": is_text,
                      "choice": lambda v: any(type(v) is type(c) and v == c for c in (
                          c[0] if isinstance(c, list) else c for c in f["choices"]))}.get(kind)
        if "default" in f and not default_ok(f["default"]):
            fail(path, "settings: default of %s %s" % (
                f["key"], "is not one of its choices" if kind == "choice" else "does not fit a %s field" % kind))
        if kind == "advanced":
            check_fields(path, f["fields"], keys, True)
        if kind == "list" and "mode" in f:
            if not isinstance(f["mode"], dict) or f["mode"].get("type") != "choice" or "style" in f["mode"]:
                fail(path, "settings: mode of a list must be a choice field without style")
            check_fields(path, [f["mode"]], keys)


def check_languages(path, value, where):
    """A dict with "de" or "en" has to have both."""
    if isinstance(value, dict) and {"de", "en"} & set(value) and not is_text(value):
        fail(path, "settings: %s needs a text in de and en" % where)
    if isinstance(value, dict):
        for k, v in value.items():
            check_languages(path, v, where + "." + k)
    elif isinstance(value, list):
        for v in value:
            check_languages(path, v, where)


def all_fields(groups):
    for group in groups:
        for f in group["fields"]:
            yield f
            yield from f.get("fields", [])
            if "mode" in f:
                yield f["mode"]


def check_settings(path, widget):
    s = widget["settings"]
    if not isinstance(s, dict) or set(s) - SETTINGS_KEYS or not {"icon", "provider", "groups"} <= set(s):
        fail(path, "settings needs icon, provider, groups and may have " + ", ".join(sorted(SETTINGS_KEYS)))
    check_languages(path, s, "settings")
    if ("band" in s) != widget["band"] or ("sketch" in s) != widget["band"]:
        fail(path, "settings: band and sketch belong to a widget with band (and only there)")
    if not is_string(s["icon"]) or not is_string(s["provider"]):
        fail(path, "settings: icon and provider must be text")
    if "foot" in s and not is_text_or_string(s["foot"]):
        fail(path, "settings: foot must be a text")
    if "band" in s:
        band = s["band"]
        if not (isinstance(band, dict) and {"label"} <= set(band) <= {"label", "hint", "hint_off"}
                and is_text(band["label"]) and is_text(band.get("hint", band["label"]))
                and is_flag(band.get("hint_off", False))):
            fail(path, "settings: band needs a label and may have hint and hint_off")
        sketch = s["sketch"]
        if not (isinstance(sketch, dict) and set(sketch) == {"rank", "alone", "pair", "many"}
                and type(sketch["rank"]) is int and all(is_text(sketch[k]) for k in ("alone", "pair", "many"))):
            fail(path, "settings: sketch needs a number rank and the texts alone, pair, many")
    if not isinstance(s["groups"], list):
        fail(path, "settings: groups must be a list")
    keys = {}  # key -> field type
    for group in s["groups"]:
        if not isinstance(group, dict) or set(group) != {"title", "fields"} or not is_text(group["title"]):
            fail(path, "settings: every group needs title and fields")
        check_fields(path, group["fields"], keys)
    fields = list(all_fields(s["groups"]))
    for f in fields:
        if "name_key" in f and keys.get(f["name_key"]) != "text":
            fail(path, "settings: name_key %r is no text field" % f["name_key"])
        if f["type"] == "coords" and "place" in f and keys.get(f["place"]) != "place":
            fail(path, "settings: coords for %r, which is no place field" % f["place"])
    if sum(f["type"] == "secret" for f in fields) != ("secret" in widget):
        fail(path, "settings: one secret field if and only if the widget has a secret")
    # A number as a name would overwrite the keys of the other texts (web()).
    for name, value in s.get("texts", {}).items():
        if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) or not is_text(value):
            fail(path, "settings: texts." + name + " must be a text with a name that is not a number")


def load(project_dir):
    """The widgets in their order (dicts from widget.json, checked)."""
    widgets = []
    for path in sorted(glob.glob(os.path.join(project_dir, WIDGETS_DIR, "*", "widget.json"))):
        if os.path.basename(os.path.dirname(path)).startswith("_"):
            continue
        with open(path, encoding="utf-8") as f:
            widget = json.load(f)
        check(path, widget)
        widgets.append(widget)
    widgets.sort(key=lambda w: w["order"])
    for a, b in zip(widgets, widgets[1:]):
        if a["order"] == b["order"]:
            fail(b["id"], "same order as " + a["id"])
    names = [w["secret"]["name"] for w in widgets if "secret" in w]
    if len(names) != len(set(names)):
        fail("widget.json", "two widgets have a secret with the same name")
    return widgets


def header(widgets):
    out = [HEADER, "#pragma once\n\n#include \"core/secrets.h\"\n#include \"ui/i18n.h\"\n"]
    api = [w for w in widgets if w.get("api")]
    for w in api:
        out.append("namespace widgets::%s {\nclass Source;\n}  // namespace widgets::%s\n"
                   % (w["id"], w["id"]))
    out.append("namespace widgets {\n\n"
               "// Where the data sources get their data from: the network APIs on the\n"
               "// device, saved responses in tests. A missing entry leaves the widget\n"
               "// without data (it shows \"Nicht eingerichtet\").\n"
               "struct Services {\n")
    for w in api:
        out.append("  %s::Source* %s = nullptr;\n" % (w["id"], w["id"]))
    out.append("};\n\n}  // namespace widgets\n")
    for w in widgets:
        out.append("\nnamespace widgets::%s {\n\n" % w["id"])
        out.append("inline const char* name(ui::Language language) {\n"
                   "  return language == ui::Language::kEnglish ? %s : %s;\n}\n"
                   % (cpp(w["name"]["en"]), cpp(w["name"]["de"])))
        secret = w.get("secret")
        if secret:
            keys = ", ".join(map(cpp, secret["config_keys"]))
            args = [cpp(w["id"]), cpp(secret["name"]), cpp(secret["label"]),
                    "{%s}" % keys] + (["true"] if secret.get("spaces") else [])
            spec = ", ".join(args) + "};"
            line = "inline constexpr core::SecretSpec kSecret = {"
            # Like clang-format: on one line if it fits into 100 columns, else
            # on the next line, else one argument per line after the brace.
            if len(line + spec) <= 100:
                text = line + spec
            elif len("    " + spec) <= 100:
                text = line + "\n    " + spec
            else:
                text = line + (",\n" + " " * len(line)).join(args) + "};"
            out.append("\n" + text + "\n")
        out.append("\n}  // namespace widgets::%s\n" % w["id"])
    return "".join(out)


def source(widgets):
    out = [HEADER, "#include \"widgets/registry.h\"\n\n"]
    for w in sorted(widgets, key=lambda w: w["id"]):
        out.append("#include \"widgets/%s/widget.h\"\n" % w["id"])
    device = []
    for w in widgets:
        if w.get("api"):
            device.append("widgets/%s/api.h" % w["id"])
        if w.get("settings_routes"):
            device.append("widgets/%s/setup.h" % w["id"])
    if device:
        out.append("\n#if defined(ARDUINO)\n")
        out += ["#include \"%s\"\n" % d for d in sorted(device)]
        out.append("#endif\n")
    out.append("\nnamespace widgets {\n\nconst std::vector<WidgetType>& widgetTypes() {\n"
               "  static const std::vector<WidgetType> types = {\n")
    for w in widgets:
        i = w["id"]
        api = ", services.%s" % i if w.get("api") else ""
        services = "const Services& services" if w.get("api") else "const Services&"
        out.append(
            "      {\"%s\", ui::SizeStep::k%s, %s, %s, %s,\n"
            "       [](JsonObjectConst root, %s, core::ConfigIssues& issues) {\n"
            "         const JsonObjectConst section = core::widgetSection(root, \"%s\");\n"
            "         return %s::createSource(section%s, issues);\n"
            "       },\n"
            "       %s::createView, %s, %s::name},\n"
            % (i, w["min_step"], str(w["band"]).lower(), str(w.get("band_alone", False)).lower(),
               str(w.get("band_default", True)).lower(), services, i, i, api, i, "&%s::kSecret" % i if "secret" in w else "nullptr", i))
    out.append("  };\n  return types;\n}\n")
    out.append("\n#if defined(ARDUINO)\nServices deviceServices() {\n  Services s;\n")
    for w in widgets:
        if w.get("api"):
            out.append("  s.%s = %s::deviceSource();\n" % (w["id"], w["id"]))
    out.append("  return s;\n}\n\nstd::vector<core::SettingsRoute> settingsRoutes() {\n"
               "  std::vector<core::SettingsRoute> routes;\n")
    for w in widgets:
        if w.get("settings_routes"):
            out.append("  %s::addSettingsRoutes(routes);\n" % w["id"])
    out.append("  return routes;\n}\n#endif\n\n}  // namespace widgets\n")
    return "".join(out)


def testing(widgets):
    """What the tests need of every widget, from its testing.h: readSetting()
    if it has settings, Replay and largeResponse() if it has an API,
    setUpSource() if it has a secret and no API."""
    own = [w for w in widgets if w.get("api") or "settings" in w]
    out = [HEADER, "#pragma once\n\n#include <memory>\n#include <string>\n#include <vector>\n\n"]
    includes = ["widgets/registry.h"] + ["widgets/%s/testing.h" % w["id"] for w in own]
    out += ["#include \"%s\"\n" % name for name in sorted(includes)]
    out.append(
        "\nnamespace widgets::testing {\n\n"
        "struct Kit {\n"
        "  const char* id;\n"
        "  // nullptr without settings.\n"
        "  bool (*read_setting)(JsonObjectConst, const std::string&, JsonVariant, core::ConfigIssues&);\n"
        "  // nullptr without an API.\n"
        "  std::string (*large_response)(int64_t);\n"
        "  // Only with a secret and no API: a source set up with an invented secret.\n"
        "  std::unique_ptr<DataSource> (*set_up_source)();\n"
        "};\n\n"
        "inline const std::vector<Kit>& kits() {\n"
        "  static const std::vector<Kit> list = {\n")
    for w in widgets:
        i = w["id"]
        read = "widgets::%s::testing::readSetting" % i if "settings" in w else "nullptr"
        large = "widgets::%s::testing::largeResponse" % i if w.get("api") else "nullptr"
        set_up = ("widgets::%s::testing::setUpSource" % i
                  if "secret" in w and not w.get("api") else "nullptr")
        # Like clang-format: as many entries per line as fit into 100 columns.
        lines = ["      {"]
        parts = ['"%s"' % i, read, large, set_up]
        for n, part in enumerate(parts):
            part += "}," if n == len(parts) - 1 else ","
            if n > 0 and len(lines[-1]) + 1 + len(part) > 100:
                lines.append("       ")
            elif n > 0:
                lines[-1] += " "
            lines[-1] += part
        out.append("\n".join(lines) + "\n")
    api = [w["id"] for w in widgets if w.get("api")]
    out.append("  };\n  return list;\n}\n\n"
               "// Services that answer with body instead of the network.\n"
               "struct Replays {\n")
    out += ["  widgets::%s::testing::Replay %s_replay;\n" % (i, i) for i in api]
    out.append("\n  Services services(const std::string& body) {\n    Services s;\n")
    for i in api:
        out.append("    %s_replay.body = &body;\n    s.%s = &%s_replay;\n" % (i, i, i))
    out.append("    return s;\n  }\n};\n\n}  // namespace widgets::testing\n")
    return "".join(out)


def web(widgets, project_dir):
    """web/widgets.js: WIDGET_PAGES (id -> page) and WIDGET_TEXTS. Texts
    become keys "<id>.<n>" (the same text once per widget), the texts of
    settings.js "<id>.<name>"."""
    texts = {"de": {}, "en": {}}
    pages = {}
    for w in widgets:
        i = w["id"]
        own = {}

        def key(text):
            pair = (text["de"], text["en"])
            if pair not in own:
                own[pair] = "%s.%d" % (i, len(own))
                texts["de"][own[pair]], texts["en"][own[pair]] = pair
            return own[pair]

        def walk(value):
            if is_text(value):
                return key(value)
            if isinstance(value, dict):
                return {k: walk(v) for k, v in value.items()}
            if isinstance(value, list):
                return [walk(v) for v in value]
            return value
        page = {"name": key(w["name"])}
        s = dict(w.get("settings", {}))
        for name, text in s.pop("texts", {}).items():
            texts["de"][i + "." + name], texts["en"][i + "." + name] = text["de"], text["en"]
        page.update(walk(s))
        if "secret" in w:
            page["secret"] = w["secret"]["name"]
            if w["secret"].get("spaces"):
                page["spaces"] = True
        pages[i] = page
    dump = lambda v: json.dumps(v, ensure_ascii=False, separators=(",", ":"))
    out = [HEADER, "const WIDGET_PAGES = %s;\n" % dump(pages),
           "const WIDGET_TEXTS = %s;\n" % dump(texts)]
    for w in widgets:
        path = os.path.join(project_dir, WIDGETS_DIR, w["id"], "settings.js")
        if os.path.exists(path):
            with open(path, encoding="utf-8") as f:
                body = f.read()
            out.append("\n// %s\nWIDGET_PAGES.%s.extra = (() => {\n%s})();\n"
                       % (path[len(project_dir) + 1:].replace(os.sep, "/"), w["id"], body))
    return "".join(out)


def build(project_dir, only_check=False):
    widgets = load(project_dir)
    files = {os.path.join(WIDGETS_DIR, "generated_widgets.h"): header(widgets),
             os.path.join(WIDGETS_DIR, "generated_widgets.cpp"): source(widgets),
             TESTING_FILE: testing(widgets),
             WEB_FILE: web(widgets, project_dir)}
    stale = []
    for name, text in files.items():
        path = os.path.join(project_dir, name)
        old = None
        if os.path.exists(path):
            with open(path, encoding="utf-8") as f:
                old = f.read()
        if old == text:
            continue
        stale.append(os.path.basename(name))
        if not only_check:
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w", encoding="utf-8", newline="\n") as f:
                f.write(text)
    if only_check and stale:
        raise SystemExit("gen_widgets.py: out of date, run python tools/gen_widgets.py: "
                         + ", ".join(stale))
    print("gen_widgets.py: %d widgets%s" % (len(widgets), ", wrote " + ", ".join(stale)
                                           if stale and not only_check else ""))


try:
    Import("env")  # noqa: F821 (PlatformIO / SCons)
    under_platformio = True
except NameError:
    under_platformio = False
if under_platformio:
    build(env.subst("$PROJECT_DIR"))  # noqa: F821
elif __name__ == "__main__":
    build(os.path.dirname(os.path.dirname(os.path.abspath(sys.argv[0]))), "--check" in sys.argv[1:])
