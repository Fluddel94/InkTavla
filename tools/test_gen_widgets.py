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
        widgets = gen_widgets.load(ROOT)
        self.assertEqual(["mvg", "weather", "calendar", "route"], [w["id"] for w in widgets])
        self.assertEqual(["calendar_url", "tomtom_key"], list(inktavla_config.SECRETS))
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
