"""Run the rollout-2 diagnostic against real markup and translated resources.

This supplies presentation state without opening networked game windows. Fixed
event, shop notice and MU Helper layouts must pass geometry checks; remaining shop
title defects are reported.
"""

import argparse
import copy
import csv
import json
import os
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET


LOCALES = ("en", "de", "es", "pl", "ru")
THEMES = ("legacy", "modern")
WINDOWS = ("blood_castle_enter", "devil_square_enter", "my_shop",
           "purchase_shop", "mu_helper_config")


def resources(path):
    return {entry.attrib["name"]: entry.findtext("value", "")
            for entry in ET.parse(path).getroot().findall("data")}


def symbol_keys(header):
    return dict(re.findall(r"extern const wchar_t\* (\w+);\s*// ([^\r\n]*)", header))


def source_bindings(source):
    bindings = dict(re.findall(r'c\.Bind\("([\w_]+)", &model\.(\w+)\)', source))
    assignments = dict(re.findall(
        r'model\.(\w+) = [\w:]+\(I18N::Game::(\w+)\)', source))
    result = {name: assignments[member] for name, member in bindings.items()
              if member in assignments}
    for name, symbol in re.findall(
            r'syncWide\([^,]+, "([\w_]+)", I18N::Game::(\w+)\)', source):
        result[name] = symbol
    members = dict(re.findall(
        r'labels.RegisterMember\("([\w_]+)", &MuHelperConfigLabels::(\w+)\)', source))
    values = dict(re.findall(r'l\.(\w+) = Narrow\(I18N::Game::(\w+)\)', source))
    result.update({"labels." + name: values[member] for name, member in members.items()
                   if member in values})
    return result


def translation(symbol, keys, localized):
    key = keys[symbol]
    if key not in localized:
        raise ValueError(f"Missing translation: {key}")
    value = localized[key]
    if not value.strip():
        raise ValueError(f"Empty translation: {key}")
    return value


def advanced_helper_state(repo, keys, localized):
    fixture = json.loads((repo / "tools/rml_preview_models/mu_helper_advanced.json").read_text(encoding="utf-8"))
    state = {key: value for key, value in fixture["states"]["profiles"]["mu_helper_config"].items()
             if key.startswith("adv_") and not key.startswith("adv_label_")}
    source = (repo / "src/source/UI/MuHelper/HelperAdvancedControls.cpp").read_text(encoding="utf-8")
    labels = re.findall(r'\{"(\w+)", I18N::Game::(\w+)\}', source)
    state.update({"adv_label_" + name: translation(symbol, keys, localized)
                  for name, symbol in labels})
    return state


def event_state(window, source, keys, localized):
    title = "MessengerOfArchangel" if window == "blood_castle_enter" else "DevilSquare"
    lines = re.search(r'const std::vector<std::wstring> lines = \{(.*?)\};', source, re.S)
    symbols = re.findall(r'I18N::Game::(\w+)', lines[1]) if lines else ["YourWillToHelpTheArchangel"]
    description = [translation(symbol, keys, localized) for symbol in symbols]
    blood = window == "blood_castle_enter"
    pattern = "CastleDLevelDD" if blood else "TheDSquareDDLevel"
    master = "CastleNoDMasterLevel" if blood else "SquareNoDMasterLevel"
    levels = re.findall(r'm_i\w+LimitLevel\[(\d+)\]\[(\d+)\] = (\d+)', source)
    limits = {(int(index), int(bound)): int(value) for index, bound, value in levels}
    count = 8 if blood else 7
    buttons = [translation(pattern, keys, localized) % (i + 1, limits[i, 0], limits[i, 1])
               for i in range(count - 1)]
    buttons.append(translation(master, keys, localized) % count)
    return {"title_text": translation(title, keys, localized)}, description, buttons


def expand_repeat(root, attribute, texts):
    for parent in root.iter():
        for element in list(parent):
            if element.attrib.get("data-for", "") != attribute:
                continue
            index = list(parent).index(element)
            parent.remove(element)
            for offset, text in enumerate(texts):
                clone = copy.deepcopy(element)
                clone.attrib.pop("data-for")
                target = clone if attribute == "line : lines" else clone.find("span")
                target.text = text
                target.set("data-audit-source", text)
                if attribute == "b, i : buttons" and offset == 1:
                    clone.set("class", clone.attrib.get("class", "") + " enabled")
                parent.insert(index + offset, clone)
            return
    raise ValueError(f"Missing repeated template: {attribute}")


def project_attributes(element, state):
    for name, value in list(element.attrib.items()):
        if name == "data-class-hidden":
            match = re.fullmatch(r"(adv_page|adv_open_dropdown) != (\d+|'[\w_]+')", value)
            if match:
                expected = int(match[2]) if match[2].isdigit() else match[2][1:-1]
                value = str(state[match[1]] != expected).lower()
            if value == "!adv_more":
                value = str(not state["adv_more"]).lower()
            element.set("data-audit-hidden", value)
        elif name == "data-class-helper-expanded":
            element.set("data-audit-expanded", value)
        elif name == "data-class-summoner":
            element.set("data-audit-summoner", "true")
        elif name == "data-style---text-px":
            element.set("data-audit-native-root", "true")
        elif name == "data-style-font-size":
            role = "bold" if "bold_text_px" in value else "normal"
            element.set("data-audit-font", role)
        if name.startswith("data-") and not name.startswith("data-audit-"):
            element.attrib.pop(name)


def interpolate(text, state):
    def replace(match):
        key = match[1]
        if key not in state:
            raise ValueError(f"Unpopulated text: {key}")
        return str(state[key])
    result = re.sub(r'\{\{([\w.]+)\}\}', replace, text)
    if "{{" in result or "}}" in result:
        raise ValueError(f"Unrecognised template: {text}")
    return result


def expand_choices(root, state):
    for parent in list(root.iter()):
        for element in list(parent):
            expression = element.attrib.get("data-for", "")
            match = re.fullmatch(r"choice : (adv_choices_\w+)", expression)
            if not match:
                continue
            index = list(parent).index(element)
            parent.remove(element)
            for offset, choice in enumerate(state[match[1]]):
                clone = copy.deepcopy(element)
                clone.attrib.pop("data-for")
                project_markup(clone, state | {"choice." + key: value for key, value in choice.items()})
                parent.insert(index + offset, clone)


def project_markup(root, state):
    leftovers = {"labels.seconds": "s", "shop_owner_text": "Shop owner",
                 "title": "Personal Store", "c.count": "", "it.name": "",
                 "hunt_range": "6", "pick_range": "6"}
    state = leftovers | state
    expand_choices(root, state)
    for parent in list(root.iter()):
        for element in list(parent):
            if element.attrib.get("data-for") != "rule : adv_rules":
                continue
            index = list(parent).index(element)
            parent.remove(element)
            for offset, rule in enumerate(state["adv_rules"]):
                clone = copy.deepcopy(element)
                clone.attrib.pop("data-for")
                project_markup(clone, state | {"rule." + key: value for key, value in rule.items()})
                parent.insert(index + offset, clone)
    for element in root.iter():
        for field in ("text", "tail"):
            text = getattr(element, field)
            if text and "{{" in text:
                setattr(element, field, interpolate(text, state))
        if "data-value" in element.attrib:
            key = element.attrib["data-value"]
            element.set("value", str(state.get(key, "10" if key != "item_name" else "")))
        project_attributes(element, state)


def prepare_document(repo, theme, window, keys, localized, helper_page=0, helper_more=False):
    assets = repo / "src/bin/Data/Interface/RmlUi"
    themed = assets / "themes" / theme
    path = themed / (window + ".rml")
    markup = (path if path.exists() else assets / (window + ".rml")).read_text(encoding="utf-8")
    root = ET.fromstring(re.sub(r'<!--.*?-->', '', markup, flags=re.S))
    sources = {"blood_castle_enter": "Events/BloodCastleEnter.cpp",
               "devil_square_enter": "Events/EnterDevilSquare.cpp",
               "my_shop": "Inventory/MyShopInventory.cpp",
               "purchase_shop": "Inventory/PurchaseShopInventory.cpp",
               "mu_helper_config": "MuHelper/MuHelperConfigWindow.cpp"}
    source = (repo / "src/source/UI" / sources[window]).read_text(encoding="utf-8")
    state = {name: translation(symbol, keys, localized)
             for name, symbol in source_bindings(source).items()}
    state.setdefault("title", translation("PersonalStore", keys, localized))
    if window == "mu_helper_config":
        state.update(advanced_helper_state(repo, keys, localized))
        state["adv_page"] = helper_page
        state["adv_more"] = helper_more
    if window.endswith("_enter"):
        state, description, buttons = event_state(window, source, keys, localized)
        expand_repeat(root, "line : lines", description)
        expand_repeat(root, "b, i : buttons", buttons)
    project_markup(root, state)
    for link in root.findall("./head/link"):
        path = themed / link.attrib["href"]
        link.set("href", (path if path.exists() else assets / link.attrib["href"]).as_posix())
    return ET.tostring(root, encoding="unicode")


def report_layout_failures(directory, limit=20):
    path = directory / "text-lines.csv"
    if not path.is_file():
        return
    printed = 0
    with path.open(encoding="utf-8", newline="") as source:
        for row in csv.DictReader(source):
            # Legacy helper defects are recorded by the baseline but are not its failure gate.
            if not row["reason"] or (row["theme"] == "legacy" and row["window"] == "mu_helper_config" and row["tab"] != "3"):
                continue
            print(f"Layout failure: {row['theme']}/{row['window']}/{row['locale']} "
                  f"tab={row['tab']} scale={row['os_scale']} {row['element']}: "
                  f"{row['reason']} near {row['neighbor']} text={row['text']!r}", flush=True)
            printed += 1
            if printed >= limit:
                break
    print(f"Full text-layout diagnostics: {path}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", type=Path, required=True)
    parser.add_argument("--generated", type=Path, required=True)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.repo = args.repo.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    keys = symbol_keys((args.generated / "I18N/Game.h").read_text(encoding="utf-8"))
    manifest = []
    english = resources(args.repo / "src/Localization/Game.en.resx")
    for locale in LOCALES:
        # ResxGen also falls back to English when a locale omits a resource key.
        localized = english | resources(args.repo / "src/Localization" / f"Game.{locale}.resx")
        for theme in THEMES:
            for window in WINDOWS:
                path = args.output / f"{theme}-{window}-{locale}.rml"
                path.write_text(prepare_document(args.repo, theme, window, keys, localized), encoding="utf-8")
                manifest.append("\t".join((theme, window, locale, str(path.resolve()))))
            for page in (0, 1, 2):
                path = args.output / f"{theme}-helper-editor-{page}-{locale}.rml"
                path.write_text(prepare_document(args.repo, theme, "mu_helper_config", keys, localized,
                                                helper_page=min(page, 1), helper_more=page == 2), encoding="utf-8")
    (args.output / "manifest.tsv").write_text("\n".join(manifest), encoding="utf-8")
    env = dict(os.environ, MU_RML_TEXT_LAYOUT_CASES=str(args.output.resolve()))
    result = subprocess.call([str(args.executable.resolve())], env=env)
    if result:
        report_layout_failures(args.output)
        report_layout_failures(args.output / "advanced")
    return result


if __name__ == "__main__":
    raise SystemExit(main())
