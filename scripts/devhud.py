#!/usr/bin/env python3
"""Extra answers for the Dev HUD.

Reads the selected text from stdin, prints a JSON list of cards:
[{"kind", "icon", "title", "body", "code", "link", "rows": [{"k", "v"}]}]
Replace this file with your own in the settings: any program that keeps this contract will do.
"""
import argparse
import builtins
import importlib
import inspect
import json
import keyword
import re
import shutil
import subprocess
import sys
import urllib.parse
import urllib.request

T = {
    "ru": {"py": "Справка Python", "man": "Команда системы", "tr": "Перевод", "kw": "Ключевое слово Python", "cpp": "Найдено на cppreference"},
    "en": {"py": "Python help", "man": "System command", "tr": "Translation", "kw": "Python keyword", "cpp": "Found on cppreference"},
    "uk": {"py": "Довідка Python", "man": "Команда системи", "tr": "Переклад", "kw": "Ключове слово Python", "cpp": "Знайдено на cppreference"},
}
# Only the standard library is imported: a name from the clipboard must not run foreign code.
SAFE = {"os", "sys", "re", "json", "math", "random", "itertools", "functools", "collections", "pathlib", "datetime", "time", "subprocess",
        "threading", "asyncio", "socket", "struct", "hashlib", "base64", "csv", "sqlite3", "logging", "argparse", "shutil", "string",
        "statistics", "decimal", "typing", "dataclasses", "contextlib", "enum", "queue", "heapq", "bisect", "copy", "glob", "tempfile"}


def card(kind, icon, title, body, **more):
    return {"kind": kind, "icon": icon, "title": title, "body": body, "code": more.get("code", ""), "link": more.get("link", ""), "rows": more.get("rows", [])}


def python_help(word, t):
    word = word.strip().rstrip("()")
    if not re.fullmatch(r"[A-Za-z_][\w.]*", word) or word in ("vector", "map", "list"):
        return None
    if keyword.iskeyword(word):
        return card("python", "brackets-curly", word, t["kw"])
    head, _, tail = word.partition(".")
    if hasattr(builtins, head):
        target = getattr(builtins, head)
    elif head in SAFE:
        target = importlib.import_module(head)
    else:
        return None
    for part in filter(None, tail.split(".")):
        target = getattr(target, part, None)
        if target is None:
            return None
    doc = (inspect.getdoc(target) or "").split("\n\n")[0].strip()
    try:
        signature = word + str(inspect.signature(target))
    except (TypeError, ValueError):
        signature = ""
    return card("python", "brackets-curly", word, doc[:400], code=signature, rows=[{"k": t["py"], "v": sys.version.split()[0]}]) if doc else None


def command_help(word, t):
    word = word.strip().split()[0] if word.strip() else ""
    if not re.fullmatch(r"[a-z][a-z0-9._-]{1,30}", word) or not shutil.which(word) or not shutil.which("whatis"):
        return None
    out = subprocess.run(["whatis", "-l", word], capture_output=True, text=True, timeout=3).stdout
    m = re.search(r"\(\d\w*\)\s+-\s+(.+)", out)
    return card("command", "terminal", word, m.group(1), rows=[{"k": t["man"], "v": shutil.which(word)}]) if m else None


def fetch(url):
    request = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
    with urllib.request.urlopen(request, timeout=8) as r:
        return r.read().decode("utf-8", "replace")


def translate(text, lang, t):
    words = re.findall(r"[A-Za-zА-Яа-яЁёІіЇїЄєҐґ']+", text)
    if not 1 <= len(words) <= 60 or re.search(r"[{};=<>_]|::|->", text):
        return None
    latin = sum(w.isascii() for w in words) * 2 > len(words)
    source, target = ("en", "ru" if lang == "en" else lang) if latin else (lang if lang != "en" else "ru", "en")
    data = json.loads(fetch("https://api.mymemory.translated.net/get?" + urllib.parse.urlencode({"q": text[:450], "langpair": f"{source}|{target}"})))
    result = data.get("responseData", {}).get("translatedText")
    return card("translate", "translate", t["tr"], result, rows=[{"k": f"{source} → {target}", "v": "MyMemory"}]) if result else None


def cppreference(text, t):
    m = re.search(r"std::[\w:]+", text)
    if not m:
        return None
    url = "https://en.cppreference.com/w/cpp/search?search=" + urllib.parse.quote(m.group())
    html = fetch(url)
    hit = re.search(r'<div class="mw-search-result-heading"><a href="([^"]+)" title="([^"]+)"', html)
    return card("reference", "book-open", hit.group(2), t["cpp"], link="https://en.cppreference.com" + hit.group(1)) if hit else None


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--lang", default="ru")
    parser.add_argument("--online", action="store_true")
    parser.add_argument("--offline", action="store_true")
    args = parser.parse_args()
    t = T.get(args.lang, T["ru"])
    text = sys.stdin.read().strip()
    jobs = [lambda: python_help(text, t), lambda: command_help(text, t)]
    if args.online:
        jobs += [lambda: cppreference(text, t), lambda: translate(text, args.lang, t)]
    cards = []
    for job in jobs:
        try:
            found = job()
        except Exception as error:  # one source must not break the rest
            print(error, file=sys.stderr)
            continue
        if found:
            cards.append(found)
    json.dump(cards, sys.stdout, ensure_ascii=False)


if __name__ == "__main__":
    main()
