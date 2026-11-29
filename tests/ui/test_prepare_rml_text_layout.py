"""Source-only regression checks for the native text-layout fixture's projection."""

from pathlib import Path
import contextlib
import csv
import io
import re
import tempfile
import unittest
import xml.etree.ElementTree as ET

import prepare_rml_text_layout as layout


ROOT = Path(__file__).resolve().parents[2]


class TextProjectionTest(unittest.TestCase):
    def test_native_failure_report_names_offending_text_and_is_bounded(self):
        fields = ("theme", "window", "locale", "tab", "os_scale", "element", "reason", "neighbor", "text")
        sample = dict(zip(fields, ("modern", "mu_helper_config", "en", "2", "1.5",
                                  "#helper_open_advanced", "text-overlap", "#extension_none", "Advanced helper")))
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            with (path / "text-lines.csv").open("w", encoding="utf-8", newline="") as target:
                writer = csv.DictWriter(target, fieldnames=fields)
                writer.writeheader()
                writer.writerows([sample | {"theme": "legacy"}, sample | {"reason": ""}, sample, sample])
            output = io.StringIO()
            with contextlib.redirect_stdout(output):
                layout.report_layout_failures(path, limit=1)
            self.assertEqual(output.getvalue().count("Layout failure:"), 1)
            self.assertIn("#helper_open_advanced: text-overlap near #extension_none", output.getvalue())
            self.assertIn("Advanced helper", output.getvalue())

    def test_mixed_text_and_tail_keep_literals(self):
        root = ET.fromstring('<div>{{label}} ▾<span>{{number}}</span> / {{label}}</div>')
        layout.project_markup(root, {"label": "Profiles", "number": 3})
        self.assertEqual(root.text, "Profiles ▾")
        self.assertEqual(root[0].text, "3")
        self.assertEqual(root[0].tail, " / Profiles")

    def test_missing_or_unsupported_binding_is_an_error(self):
        for text in ("{{missing}}", "{{value + 1}}"):
            with self.subTest(text=text), self.assertRaises(ValueError):
                layout.interpolate(text, {"value": 1})

    def test_dropdown_choices_expand_with_local_scope(self):
        root = ET.fromstring('<div><button data-for="choice : adv_choices_page">{{choice.text}}</button></div>')
        layout.project_markup(root, {"adv_choices_page": [{"text": "Profiles"}, {"text": "Loot rules"}]})
        self.assertEqual([node.text for node in root], ["Profiles", "Loot rules"])
        self.assertTrue(all("data-for" not in node.attrib for node in root))

    def test_advanced_visibility_and_input_use_fixture_state(self):
        root = ET.fromstring('''<div data-class-hidden="adv_page != 0">
          <input data-value="adv_name"/>
          <div data-class-hidden="adv_open_dropdown != 'adv_page'"/>
        </div>''')
        layout.project_markup(root, {"adv_page": 0, "adv_open_dropdown": "", "adv_name": "Farming"})
        self.assertEqual(root.attrib["data-audit-hidden"], "false")
        self.assertEqual(root[0].attrib["value"], "Farming")
        self.assertEqual(root[1].attrib["data-audit-hidden"], "true")

    def test_advanced_labels_come_from_localized_resources(self):
        source = (ROOT / "src/source/UI/MuHelper/HelperAdvancedControls.cpp").read_text(encoding="utf-8")
        symbols = re.findall(r'\{"\w+", I18N::Game::(\w+)\}', source)
        keys = {symbol: symbol for symbol in symbols}
        english = layout.resources(ROOT / "src/Localization/Game.en.resx")
        for locale in layout.LOCALES:
            localized = english | layout.resources(ROOT / f"src/Localization/Game.{locale}.resx")
            with self.subTest(locale=locale):
                state = layout.advanced_helper_state(ROOT, keys, localized)
                self.assertEqual(state["adv_label_title"], localized["HelperAdvanced"])
                self.assertEqual(state["adv_display_adv_page"], localized["HelperProfiles"])
                self.assertEqual(len(state["adv_choices_adv_page"]), 4)


if __name__ == "__main__":
    unittest.main()
