#!/usr/bin/env python3
"""Read-only, whole-catalogue translation audit for ECU MEMS Manager.

Run from a complete checkout. Does not build, start the application, or change
files. A clean static audit is not a visual or linguistic certification.
"""
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LANGS = ("fr", "en", "de", "es", "it", "pt", "nl", "ja")
errors = []
warnings = []
catalogues = {}
extra = {}
count = 0

def check(ok, msg):
    if not ok:
        errors.append(msg)

def read_source(file):
    # Older C++ sources contain Windows-1252 comments. Keep their contents
    # available for scanning rather than skipping the entire source file.
    raw = file.read_bytes()
    try:
        return raw.decode("utf-8-sig")
    except UnicodeDecodeError:
        warnings.append(f"{file.relative_to(ROOT)}: legacy Windows-1252 source encoding")
        return raw.decode("cp1252", errors="backslashreplace")

def placeholders(text):
    return sorted(re.findall(r"%(?:L?\d+|n)", text))

def no_duplicates(pairs):
    out = {}
    for key, value in pairs:
        if key in out:
            raise ValueError(f"duplicate JSON key {key}")
        out[key] = value
    return out

for lang in LANGS:
    directory = ROOT / "translations" / lang
    merged = {}
    fragments = [directory / f"{lang}.json"] + sorted(directory.glob(f"{lang}_*.json"))
    for file in fragments:
        count += 1
        try:
            data = json.loads(file.read_text(encoding="utf-8"), object_pairs_hook=no_duplicates)
            for raw, value in data.items():
                key = int(raw)
                check(isinstance(value, str) and bool(value.strip()), f"{file.name}: empty/non-text {raw}")
                if isinstance(value, str):
                    merged[key] = value
        except (OSError, ValueError, AttributeError) as exc:
            errors.append(f"{file}: {exc}")
    catalogues[lang] = merged
    for name in ("mems2j_additional_labels.json", "mems2j_additional_texts.json"):
        count += 1
        try:
            data = json.loads((directory / name).read_text(encoding="utf-8"), object_pairs_hook=no_duplicates)
            for key, value in data.items():
                check(isinstance(value, str) and bool(value.strip()), f"{lang}/{name}: empty/non-text {key}")
            extra[lang, name] = data
        except (OSError, ValueError, AttributeError) as exc:
            errors.append(f"{lang}/{name}: {exc}")
            extra[lang, name] = {}

fr = catalogues["fr"]
for lang in LANGS:
    d = catalogues[lang]
    for key in sorted(fr.keys() - d.keys()):
        errors.append(f"{lang}: missing effective key {key}")
    for key in sorted(d.keys() - fr.keys()):
        errors.append(f"{lang}: extra effective key {key}")
    for key in fr.keys() & d.keys():
        check(placeholders(fr[key]) == placeholders(d[key]), f"{lang}: placeholders differ {key}")
        if lang not in ("fr", "en") and re.search(r"[A-Za-z]{3}\s+[A-Za-z]{3}", d[key]) and d[key] == catalogues["en"].get(key):
            warnings.append(f"{lang}: review text identical to English {key}: {d[key][:80]}")
    for name in ("mems2j_additional_labels.json", "mems2j_additional_texts.json"):
        source, target = extra["fr", name], extra[lang, name]
        check(source.keys() == target.keys(), f"{lang}/{name}: different keys")
        for key in source.keys() & target.keys():
            if isinstance(source[key], str) and isinstance(target[key], str):
                check(placeholders(source[key]) == placeholders(target[key]), f"{lang}/{name}: placeholder mismatch {key}")

# Only literal IDs can be established statically; computed IDs remain subject
# to the existing targeted selftests and real UI checks. Ignore commented code.
# Start from production CMake sources, then follow project-local includes.
# The diagnostic test tabs are production UI, not excluded test files.
cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
source_block = re.search(r"set\(SOURCES\s+([\s\S]*?)\)\s*add_executable", cmake)
check(source_block is not None, "CMake production source list not found")
pending = [ROOT / name for name in re.findall(r"[^\s()]+\.(?:cpp|h|inc)", source_block.group(1) if source_block else "")]
pending.append(ROOT / "uninstaller.cpp")
sources = []
seen = set()
while pending:
    file = pending.pop().resolve()
    if file in seen or not file.is_file() or ROOT not in file.parents:
        continue
    seen.add(file)
    sources.append(file)
    for name in re.findall(r'^\s*#\s*include\s*"([^"]+)"', read_source(file), re.M):
        for candidate in (file.parent / name, ROOT / name):
            if candidate.is_file() and candidate.suffix in (".cpp", ".h", ".inc"):
                pending.append(candidate)
                break
literal_ids = set()
comment_or_literal = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
for file in sources:
    text = read_source(file)
    stripped = comment_or_literal.sub(lambda m: m.group(0) if m.group(0).startswith(('"', "'")) else " ", text)
    literal_ids.update(int(x) for x in re.findall(r"I18n::text\s*\(\s*(\d+)\s*\)", stripped))
    literal_ids.update(int(x) for x in re.findall(r'"@(\d+)"', stripped))
for el in ET.parse(ROOT / "mainwindow.ui").iter("string"):
    value = (el.text or "").strip()
    if re.fullmatch(r"@\d+", value):
        literal_ids.add(int(value[1:]))
for lang, data in catalogues.items():
    for key in sorted(literal_ids - data.keys()):
        errors.append(f"{lang}: missing source/UI literal key {key}")

# New translation blocks have fixed IDs and must remain present in all languages.
for lang, data in catalogues.items():
    for start, length in ((299810000,23),(299810100,48),(299810200,35),(299810300,33)):
        for key in range(start, start + length):
            check(key in data, f"{lang}: missing completion key {key}")
for lang in LANGS:
    file = ROOT / ("help.html.in" if lang == "fr" else f"help_{lang}.html.in")
    text = file.read_text(encoding="utf-8")
    check(re.findall(r'<h2 id="chapter-(\d+)"',text) == [str(i) for i in range(1,25)], f"{lang}: missing guide chapter")
    check(len(re.findall(r"<img\b",text)) == 13, f"{lang}: missing guide image")
    check(f'lang="{lang}"' in text, f"{lang}: wrong guide locale")
for file in ("mems2jrowhelp.h", "mems2jerrorhelp.h", "mainwindow.cpp", "mems2jfaultpresentation.h"):
    content = (ROOT / file).read_text(encoding="utf-8")
    check('lang=="nl"?6:lang=="ja"?7' in content, f"{file}: eight-language selector missing")
for warning in warnings:
    print("I18N_REVIEW:", warning)
for error in errors:
    print("I18N_ERROR:", error, file=sys.stderr)
print(f"Catalogues read: {count}; effective keys FR: {len(fr)}; literal source keys: {len(literal_ids)}; errors: {len(errors)}; review candidates: {len(warnings)}")
sys.exit(bool(errors))
