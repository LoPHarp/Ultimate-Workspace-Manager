#!/usr/bin/env python3
"""Example of an own code combiner.

Contract: the project folder is the first argument, file paths come on stdin one per line,
the finished text goes to stdout. Choose this file on the page
of the combiner and change it as you like.

This one wraps every file in a tag and leaves only the outline of the long ones: imports,
classes and signatures are usually enough for a question about the architecture.
"""
import os
import re
import sys
from pathlib import Path

LONG = 400  # lines
OUTLINE = re.compile(r"^\s*(#include|import |from |class |struct |enum |namespace |template|def |async def |export |function |interface |type |[\w:<>,&*\s]+\([^;]*\)\s*(const)?\s*(override)?\s*[{;]?$)")


def outline(lines):
    return [line for line in lines if OUTLINE.match(line)]


def main():
    root = sys.argv[1]
    total = 0
    for name in filter(None, map(str.strip, sys.stdin)):
        text = Path(name).read_text(encoding="utf-8", errors="replace")
        lines = text.splitlines()
        note = ""
        if len(lines) > LONG:
            note = f' outline="{len(lines)} lines"'
            lines = outline(lines)
        total += len(lines)
        print(f'<file path="{os.path.relpath(name, root)}"{note}>')
        print("\n".join(lines))
        print("</file>\n")
    print(f"{total} lines", file=sys.stderr)


if __name__ == "__main__":
    main()
