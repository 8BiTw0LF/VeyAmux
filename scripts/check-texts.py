#!/usr/bin/env python3
"""Fails when a text is missing in a language: qml/Strings.js (every key in all 8) and the C++ messages, L("English",
"Dansk") in src/PlayerBridge*.cpp, in i18n/messages.json. The Debug tab is only in English and Danish."""
import glob, json, os, re, sys

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
bad = []
src = open("qml/Strings.js", encoding="utf-8").read()
marks = [(m.group(1), m.start()) for m in re.finditer(r"^    (en|da|de|es|fr|sv|nb|ru): \{", src, re.M)]
keys = {l: set(re.findall(r'"([A-Za-z_]\w*)"\s*:\s*["\[]', src[p:marks[i + 1][1] if i + 1 < len(marks) else len(src)]))
        for i, (l, p) in enumerate(marks)}
if len(keys) != 8:
    sys.exit("Strings.js: found only " + ", ".join(keys))
for lang, have in keys.items():
    for k in sorted(keys["en"] - have):
        if not re.match(r"(dbg|debug|bench|sig|tabDebug)", k, re.I) and lang not in ("en",):
            bad.append(f"Strings.js {lang}: {k}")

table = json.load(open("i18n/messages.json", encoding="utf-8"))
lit = r'((?:"(?:[^"\\]|\\.)*"\s*)+)'
def text(s):
    joined = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', s))
    return re.sub(r'\\(["\\n])', lambda m: {'"': '"', "\\": "\\", "n": "\n"}[m.group(1)], joined)
for f in sorted(glob.glob("src/PlayerBridge*.cpp")):
    if f.endswith(("Debug.cpp", "SignalTest.cpp")):
        continue
    for m in re.finditer(r"\bL\(\s*" + lit + r",\s*" + lit + r"\)", open(f, encoding="utf-8").read()):
        en, da = text(m.group(1)), text(m.group(2))
        if en == da:   # numbers and names: the same everywhere
            continue
        for lang, t in table.items():
            if lang != "da" and en not in t:
                bad.append(f"{os.path.basename(f)} {lang}: {en!r}")
print("\n".join(bad) or "all texts are there in 8 languages")
sys.exit(1 if bad else 0)
