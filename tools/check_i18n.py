#!/usr/bin/env python3
"""Checks src/ui/i18n_table.c: every StrId has a row, and each translation uses
the same printf conversions (%s %d %g ...) in the same order as the English text.

    python3 tools/check_i18n.py
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADER = ROOT / "src/ui/i18n.h"
TABLE = ROOT / "src/ui/i18n_table.c"
LANGS = ["en", "ko", "ja", "zh-Hans", "zh-Hant"]
SPEC = re.compile(r"%[-+ #0]*\d*(?:\.\d+)?(?:hh|h|ll|l|z)?([diouxXeEfgGcsp%])")


def c_strings(src):
    """C string literals in order, with adjacent literals joined."""
    out, i = [], 0
    while i < len(src):
        if src[i] == '"':
            j, buf = i + 1, []
            while src[j] != '"':
                if src[j] == "\\":
                    buf.append(src[j:j + 2]); j += 2
                else:
                    buf.append(src[j]); j += 1
            out.append("".join(buf))
            i = j + 1
        else:
            i += 1
    return out


def main():
    ids = re.search(r"typedef enum \{(.*?)S_COUNT", HEADER.read_text(), re.S).group(1)
    ids = re.findall(r"\bS_[A-Z0-9_]+", re.sub(r"/\*.*?\*/", "", ids, flags=re.S))
    rows = {}
    for m in re.finditer(r"ROW\((S_[A-Z0-9_]+),(.*?)\),\s*(?=ROW|/\*|\};)", TABLE.read_text(), re.S):
        rows[m.group(1)] = c_strings(m.group(2))
    bad = 0
    for sid in ids:
        if sid not in rows:
            print(f"{sid}: no row"); bad += 1; continue
        texts = rows[sid]
        if len(texts) != len(LANGS):
            print(f"{sid}: {len(texts)} texts, want {len(LANGS)}"); bad += 1; continue
        want = SPEC.findall(texts[0])
        for lang, t in zip(LANGS[1:], texts[1:]):
            if SPEC.findall(t) != want:
                print(f"{sid} [{lang}]: format {SPEC.findall(t)} != {want}"); bad += 1
    for sid in rows:
        if sid not in ids:
            print(f"{sid}: row for unknown id"); bad += 1
    print(f"{len(ids)} strings, {len(LANGS)} languages, {bad} problems")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
