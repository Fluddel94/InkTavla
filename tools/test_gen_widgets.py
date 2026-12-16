"""Tests for gen_widgets.py: python -m unittest discover -s tools -p 'test_*.py'"""

import json
import os
import shutil
import tempfile
import unittest

import gen_widgets
import inktavla_config

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class GenWidgetsTest(unittest.TestCase):
    def test_generated_files_match_the_widget_json_files(self):
        gen_widgets.build(ROOT, only_check=True)  # raises SystemExit if not

    def test_order_and_secrets_of_the_repository(self):
        # Further widgets may stand anywhere in between; these keep their order.
        widgets = gen_widgets.load(ROOT)
        ids = [w["id"] for w in widgets]
        self.assertEqual(["mvg", "weather", "calendar", "route"],
                         [i for i in ids if i in ("mvg", "weather", "calendar", "route")])
        self.assertEqual(sorted(w["order"] for w in widgets), [w["order"] for w in widgets])
        # Devices keep these names in their NVS: never rename them.
        self.assertEqual("address", inktavla_config.SECRETS["calendar_url"][0])
        self.assertEqual("key", inktavla_config.SECRETS["tomtom_key"][0])

    def write(self, root, folder, widget):
        path = os.path.join(root, gen_widgets.WIDGETS_DIR, folder)
        os.makedirs(path, exist_ok=True)
        with open(os.path.join(path, "widget.json"), "w", encoding="utf-8") as f:
            json.dump(widget, f)

    def test_mistakes_are_reported(self):
        good = {"id": "demo", "order": 50, "name": {"de": "Probe", "en": "Demo"},
                "min_step": "S", "band": False}
        cases = [
            ("other", dict(good), "folder name"),
            ("demo", dict(good, colour="red"), "unknown keys"),
            ("demo", dict(good, min_step="XL"), "S, M or L"),
            ("demo", dict(good, band_alone=True), "needs band"),
            ("demo", dict(good, band_default=False), "needs band"),
            ("ui", dict(good, id="ui"), "must not be"),
            ("demo", dict(good, order=True), "order"),
            ("demo", dict(good, name={"de": "x" * 31, "en": "x"}), "30 characters"),
            ("demo", dict(good, secret={"name": "a_very_long_secret_name", "label": "x",
                                         "config_keys": ["x"], "noun": "x", "help": []}),
             "15 characters"),
        ]
        for folder, widget, message in cases:
            root = tempfile.mkdtemp()
            try:
                self.write(root, folder, widget)
                with self.assertRaises(SystemExit) as raised:
                    gen_widgets.load(root)
                self.assertIn(message, str(raised.exception))
            finally:
                shutil.rmtree(root)

    def test_the_template_is_not_a_widget_until_copied(self):
        self.assertNotIn("_template", [w["id"] for w in gen_widgets.load(ROOT)])
        # As in docs/widgets/adding-a-widget.md: copy, then replace "_template".
        with open(os.path.join(ROOT, gen_widgets.WIDGETS_DIR, "_template", "widget.json"),
                  encoding="utf-8") as f:
            widget = json.loads(f.read().replace("_template", "demo"))
        root = tempfile.mkdtemp()
        try:
            self.write(root, "demo", widget)
            self.assertEqual(["demo"], [w["id"] for w in gen_widgets.load(root)])
        finally:
            shutil.rmtree(root)

    def test_a_widget_without_api_and_secret(self):
        root = tempfile.mkdtemp()
        try:
            self.write(root, "qr", {"id": "qr", "order": 50, "min_step": "S",
                                    "name": {"de": "QR-Code", "en": "QR code"}, "band": False})
            gen_widgets.build(root)
            with open(os.path.join(root, gen_widgets.WIDGETS_DIR, "generated_widgets.cpp"),
                      encoding="utf-8") as f:
                cpp = f.read()
            self.assertIn("[](JsonObjectConst root, const Services&, core::ConfigIssues& issues)",
                          cpp)
            self.assertIn("return qr::createSource(section, issues);", cpp)
            self.assertNotIn("deviceSource", cpp)
        finally:
            shutil.rmtree(root)

    def test_a_widget_with_a_secret_and_no_api_is_set_up_for_the_contract_test(self):
        with open(os.path.join(ROOT, gen_widgets.WIDGETS_DIR, "calendar", "widget.json"),
                  encoding="utf-8") as f:
            widget = dict(json.load(f), id="note", api=False, settings_routes=False)
        root = tempfile.mkdtemp()
        try:
            self.write(root, "note", widget)
            gen_widgets.build(root)
            with open(os.path.join(root, gen_widgets.TESTING_FILE), encoding="utf-8") as f:
                self.assertIn('{"note", widgets::note::testing::readSetting, nullptr, '
                              'widgets::note::testing::setUpSource},', f.read())
        finally:
            shutil.rmtree(root)

    def test_mistakes_in_the_settings_are_reported(self):
        text = {"de": "Probe", "en": "Demo"}
        good = {"id": "demo", "order": 50, "name": text, "min_step": "S", "band": False,
                "settings": {"icon": "blank", "provider": "Demo", "groups": [
                    {"title": text, "fields": [{"type": "switch", "key": "on", "label": text, "default": True}]}]}}

        def fields(*f):
            return dict(good, settings=dict(good["settings"], groups=[{"title": text, "fields": list(f)}]))
        cases = [
            (fields({"type": "slider", "key": "x"}), "unknown field type"),
            (fields({"type": "switch", "key": "on", "label": text}), "needs default"),
            (fields({"type": "choice", "key": "n", "label": text, "default": 3, "choices": [1, 2]}),
             "not one of its choices"),
            (fields({"type": "switch", "key": "on", "label": {"de": "Probe"}, "default": True}), "de and en"),
            (fields({"type": "text", "key": "a", "label": text, "max": 9},
                    {"type": "text", "key": "a", "label": text, "max": 9}), "twice"),
            (dict(good, band=True), "band and sketch"),
            (fields({"type": "secret", "label": text, "test": text, "remove": text,
                     "states": dict.fromkeys(("set", "unset", "removing", "replacing"), text),
                     "check": {"pattern": "^x", "message": text}}), "one secret field"),
            (fields({"type": "list", "key": "words", "label": text, "max_items": 3, "max_length": 9,
                     "too_many": text, "mode": {"type": "switch", "key": "m", "label": text, "default": True}}),
             "mode of a list"),
            (fields({"type": "list", "key": "words", "label": text, "max_items": 3, "max_length": 9,
                     "too_many": text, "mode": {"type": "choice", "key": "words", "label": text, "default": 1,
                                                "choices": [1, 2]}}), "twice"),
        ]
        for widget, message in cases:
            root = tempfile.mkdtemp()
            try:
                self.write(root, "demo", widget)
                with self.assertRaises(SystemExit) as raised:
                    gen_widgets.load(root)
                self.assertIn(message, str(raised.exception))
            finally:
                shutil.rmtree(root)

    def test_wrong_values_in_the_settings_are_reported(self):
        text = {"de": "Probe", "en": "Demo"}
        choice = {"type": "choice", "key": "c", "label": text, "default": 1, "choices": [1, 2]}
        cases = [
            ({"type": "text", "key": "t", "label": text, "max": "32"}, "max of a text field"),
            ({"type": "text", "key": "t", "label": "Demo", "max": 32}, "label of a text field"),
            ({"type": "switch", "key": "s", "label": text, "default": "no"}, "default of s"),
            (dict(choice, default="1"), "default of c"),
            (dict(choice, choices=[1, "2"]), "choices of a choice field"),
            (dict(choice, style="buttons"), "style of a choice field"),
            ({"type": "place", "name_key": "nothing", "placeholder": text, "empty": text}, "no text field"),
        ]
        for field, message in cases:
            root = tempfile.mkdtemp()
            try:
                self.write(root, "demo", {"id": "demo", "order": 50, "name": text, "min_step": "S", "band": False,
                                          "settings": {"icon": "blank", "provider": "Demo",
                                                       "groups": [{"title": text, "fields": [field]}]}})
                with self.assertRaises(SystemExit) as raised:
                    gen_widgets.load(root)
                self.assertIn(message, str(raised.exception))
            finally:
                shutil.rmtree(root)

    def test_texts_cannot_be_numbers_and_names_are_escaped(self):
        text = {"de": "Probe", "en": "Demo"}
        widget = {"id": "demo", "order": 50, "min_step": "S", "band": False,
                  "name": {"de": 'Der "QR"', "en": "a\\b"}}
        root = tempfile.mkdtemp()
        try:
            self.write(root, "demo", dict(widget, settings={
                "icon": "blank", "provider": "Demo", "texts": {"0": text},
                "groups": [{"title": text, "fields": [{"type": "hint", "text": text}]}]}))
            with self.assertRaises(SystemExit) as raised:
                gen_widgets.load(root)
            self.assertIn("not a number", str(raised.exception))
            self.write(root, "demo", widget)
            header = gen_widgets.header(gen_widgets.load(root))
            self.assertIn('? "a\\\\b" : "Der \\"QR\\"";', header)
            self.write(root, "demo", dict(widget, name={"de": "two\nlines", "en": "x"}))
            with self.assertRaises(SystemExit):
                gen_widgets.load(root)
        finally:
            shutil.rmtree(root)

    def test_the_page_of_a_widget(self):
        root = tempfile.mkdtemp()
        try:
            text = {"de": "Probe", "en": "Demo"}
            self.write(root, "qr", {"id": "qr", "order": 50, "min_step": "S", "name": {"de": "QR-Code", "en": "QR code"},
                                    "band": False, "settings": {
                                        "icon": "blank", "provider": "QR", "texts": {"done": text},
                                        "groups": [{"title": text, "fields": [{"type": "part", "name": "code"}]}]}})
            with open(os.path.join(root, gen_widgets.WIDGETS_DIR, "qr", "settings.js"), "w") as f:
                f.write("return { part: () => [] };\n")
            gen_widgets.build(root)
            with open(os.path.join(root, gen_widgets.WEB_FILE), encoding="utf-8") as f:
                js = f.read()
            # The name, the texts of settings.js, then those of the fields.
            self.assertIn('"qr":{"name":"qr.0","icon":"blank","provider":"QR","groups":[{"title":"qr.1",', js)
            self.assertIn('"qr.0":"QR-Code","qr.done":"Probe","qr.1":"Probe"', js)
            self.assertIn("WIDGET_PAGES.qr.extra = (() => {\nreturn { part: () => [] };\n})();", js)
        finally:
            shutil.rmtree(root)

    def test_the_same_order_twice_is_reported(self):
        root = tempfile.mkdtemp()
        try:
            for folder in ("one", "two"):
                self.write(root, folder, {"id": folder, "order": 10, "min_step": "S",
                                          "name": {"de": folder, "en": folder}, "band": True})
            with self.assertRaises(SystemExit) as raised:
                gen_widgets.load(root)
            self.assertIn("same order", str(raised.exception))
        finally:
            shutil.rmtree(root)


if __name__ == "__main__":
    unittest.main()
