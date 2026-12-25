#!/usr/bin/env python3
"""Texts of the interface and their translations.

  tools/i18n.py           what is missing or no longer used in assets/data/i18n.json
  tools/i18n.py --list    all Russian texts of the interface

The Russian text is the key, the value is [English, Ukrainian].
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DICT = ROOT / "assets/data/i18n.json"
CYR = re.compile("[А-Яа-яЁё]")
STRING = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
# Words the program reads, not writes: units, currencies, marks of a trade chat, names of ports.
READ_ONLY = {"src/core/Calculator.cpp", "src/core/TradeParser.cpp", "src/core/TextCleaner.cpp", "src/platform/AudioPulse.cpp"}


def texts():
    found = {}
    for path in sorted([*ROOT.glob("src/**/*.cpp"), *ROOT.glob("src/**/*.h"), *ROOT.glob("src/**/*.qml")]):
        name = path.relative_to(ROOT).as_posix()
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            if re.match(r"\s*(//|\*)", line) or "i18n: skip" in line:
                continue
            code = re.sub(r"(^|\s)//\s.*$", "", line)
            for m in STRING.finditer(code):
                text = m.group(1).replace('\\"', '"').replace("\\n", "\n").replace("\\\\", "\\")
                if not CYR.search(text):
                    continue
                called = re.search(r"(tr_|plural|Theme\.t|Theme\.n)\([^()]*(\([^()]*\)[^()]*)*$", code[:m.start()])
                if name in READ_ONLY and not called:
                    continue
                found.setdefault(text, f"{name}:{number}")
    return found


def main():
    found = texts()
    if "--list" in sys.argv:
        json.dump(found, sys.stdout, ensure_ascii=False, indent=0)
        return 0
    known = json.loads(DICT.read_text(encoding="utf-8"))
    missing = [t for t in found if t not in known]
    unused = [t for t in known if t not in found]
    holes = [t for t, pair in known.items()
             if len(pair) != 2 or any(set(re.findall(r"%\d", t)) != set(re.findall(r"%\d", x)) for x in pair)]
    for title, items in (("missing", missing), ("unused", unused), ("numbers differ", holes)):
        for t in items:
            print(f"{title}: {found.get(t, '')} {t!r}")
    print(f"{len(found)} texts, {len(known)} translated")
    return 1 if missing or holes else 0


if __name__ == "__main__":
    sys.exit(main())
