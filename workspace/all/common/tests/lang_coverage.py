#!/usr/bin/env python3
"""Translation coverage guard for MyMinUI lang files.

Checks, for skeleton/SYSTEM/res/lang-pt.txt and lang-it.txt:
  1. every _("...") / TR("...") literal in the wrapped sources has a key in both files
  2. every key in both files appears verbatim in the sources (orphan/typo guard)
  3. both files have the identical key set
  4. no duplicate keys within a file
  5. printf placeholders (%i/%s/...) match between key and value (a mismatch is UB at sprintf)
Sources are read raw; adjacent C string concatenation across lines is joined, so
multi-line descs match their escaped form. Exit 1 on any failure.
"""
import re, sys, pathlib

HERE = pathlib.Path(__file__).resolve().parent
REPO = HERE.parents[3]  # workspace/all/common/tests -> repo root
SOURCES = [
    "workspace/all/minui/minui.c",
    "workspace/all/minarch/minarch.c",
    "workspace/all/common/api.c",
    "workspace/all/common/defines.h",
    "workspace/all/clock/clock.c",
    "workspace/all/clear_recent/clear_recent.c",
    "workspace/all/minput/minput.c",
]
SOURCES += sorted(str(p.relative_to(REPO)) for p in (REPO/"workspace/all/Commander/src").glob("*.cpp"))
SOURCES += sorted(str(p.relative_to(REPO)) for p in (REPO/"workspace/all/Commander/src").glob("*.h"))
LANG_FILES = ["skeleton/SYSTEM/res/lang-pt.txt", "skeleton/SYSTEM/res/lang-it.txt"]

def read(p): return (REPO/p).read_text(encoding="utf-8")

joined = "\n".join(read(pathlib.Path(s)) for s in SOURCES)
# join adjacent C string literals split across lines: "foo" \n "bar" -> foobar
joined = re.sub(r'"\s*\n\s*"', "", joined)

wrapped = set()
for m in re.finditer(r'(?:\b_|\bTR)\("((?:[^"\\]|\\.)*)"\)', joined):
    wrapped.add(m.group(1))

def parse(path):
    keys, dups, pairs = [], set(), {}
    for raw in read(pathlib.Path(path)).splitlines():
        line = raw.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        key, val = line.split("=", 1)
        key = key.strip()
        val = val.strip()
        if key in keys:
            dups.add(key)
        keys.append(key)
        pairs[key] = val
    return keys, dups, pairs

def placeholders(s):
    # %-specs of a printf template, as a sorted multiset; %% is a literal, not a spec
    return sorted(re.findall(r'%([diuxXs])', s))

fail = 0
keysets = {}
for lf in LANG_FILES:
    keys, dups, pairs = parse(lf)
    keysets[lf] = set(keys)
    if dups:
        print(f"FAIL {lf}: duplicate keys: {sorted(dups)}")
        fail = 1
    for k, v in pairs.items():
        if placeholders(k) != placeholders(v):
            print(f"FAIL {lf}: placeholder mismatch {placeholders(k)} vs {placeholders(v)}: {k!r}")
            fail = 1
    missing = sorted(w for w in wrapped if w not in keysets[lf])
    if missing:
        print(f"FAIL {lf}: wrapped literals without key:")
        for m in missing: print(f"    {m!r}")
        fail = 1
    orphans = sorted(k for k in keysets[lf] if k not in joined)
    if orphans:
        print(f"FAIL {lf}: keys not found in any source (typo or stale):")
        for o in orphans: print(f"    {o!r}")
        fail = 1

a, b = LANG_FILES
if keysets[a] != keysets[b]:
    print("FAIL key sets differ:")
    for k in sorted(keysets[a]-keysets[b]): print(f"    only in {a}: {k!r}")
    for k in sorted(keysets[b]-keysets[a]): print(f"    only in {b}: {k!r}")
    fail = 1

print(f"checked {len(wrapped)} wrapped literals, {len(keysets[a])} keys per file")
print("FAILED" if fail else "PASSED")
sys.exit(fail)
