#!/usr/bin/env python3
"""Keep C++ and build-rule sources ASCII-only.

UnrealBuildTool compiles with /utf-8, so non-ASCII text would work, but escapes
(backslash-u followed by four hex digits) survive every editor, tool and code page
unchanged. Run with --fix to rewrite non-ASCII characters as such escapes (inside
string literals and comments alike).

Exit codes: 0 clean (or fixed), 1 non-ASCII found.
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATTERNS = ("*.h", "*.cpp", "*.cs")
BACKSLASH = chr(92)


def escape(text: str) -> str:
    out = []
    for ch in text:
        code = ord(ch)
        if code < 128:
            out.append(ch)
        elif code <= 0xFFFF:
            out.append(BACKSLASH + "u%04X" % code)
        else:
            out.append(BACKSLASH + "U%08X" % code)
    return "".join(out)


def main(argv: list[str]) -> int:
    fix = "--fix" in argv
    source = ROOT / "Physica" / "Source"
    offenders = []
    for pattern in PATTERNS:
        for path in sorted(source.rglob(pattern)):
            text = path.read_text(encoding="utf-8")
            if any(ord(ch) > 127 for ch in text):
                offenders.append(path)
                if fix:
                    path.write_text(escape(text), encoding="utf-8")
    for path in offenders:
        print(("fixed " if fix else "non-ASCII: ") + path.relative_to(ROOT).as_posix())
    if offenders and not fix:
        print("Run with --fix to convert them to escapes.")
        return 1
    print("C++ sources are ASCII.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
