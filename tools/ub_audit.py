"""Summarise the UB-audit build's diagnostics (docs/ub_audit.md).

    python tools/ub_audit.py out/ubcheck_build.log [--flag=-Wunsequenced] [--pkg sk8] [--list]

Reads a ninja log of the out/build/ubcheck configuration (SK8_WARNING_FLAGS = the audit set),
de-duplicates warnings by (file, line, column, flag) - headers repeat per translation unit - and
prints counts per flag and package, or with --list every distinct site with its message.
"""
import argparse
import collections
import re
import sys

LINE = re.compile(r"^(?P<file>[A-Za-z]:\\[^:]+|/[^:]+):(?P<line>\d+):(?P<col>\d+): warning: (?P<msg>.*) \[(?P<flag>-W[^\],]+)[^\]]*\]$")


def package(path):
    p = path.replace("\\", "/")
    m = re.search(r"/source/packages/([^/]+)/", p)
    if m:
        return m.group(1)
    m = re.search(r"/source/sk8/code/([^/]+)/", p)
    if m:
        return "sk8/" + m.group(1)
    m = re.search(r"/source/sk8/([^/]+)/", p)
    if m:
        return "sk8/" + m.group(1)
    m = re.search(r"/port/([^/]+)/", p)
    if m:
        return "port/" + m.group(1)
    if "/LLVM/" in p or "Microsoft Visual Studio" in p or "Windows Kits" in p:
        return "(system)"
    return "(other)"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("--flag")
    ap.add_argument("--pkg")
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args()
    sites = {}
    with open(a.log, encoding="utf-8", errors="replace") as f:
        for raw in f:
            m = LINE.match(raw.rstrip("\n"))
            if not m:
                continue
            key = (m["file"].lower(), int(m["line"]), int(m["col"]), m["flag"])
            sites.setdefault(key, (m["file"], m["msg"]))
    rows = []
    for (fl, ln, col, flag), (orig, msg) in sites.items():
        pkg = package(orig)
        if a.flag and flag != a.flag:
            continue
        if a.pkg and not pkg.startswith(a.pkg):
            continue
        rows.append((flag, pkg, orig, ln, col, msg))
    if a.list:
        for flag, pkg, orig, ln, col, msg in sorted(rows):
            short = re.sub(r"(?i)^.*?[\\/]Skate1PC[\\/]", "", orig)
            print(f"{flag}\t{pkg}\t{short}:{ln}:{col}\t{msg}")
        return
    per_flag = collections.Counter(r[0] for r in rows)
    per_pkg = collections.defaultdict(collections.Counter)
    for r in rows:
        per_pkg[r[0]][r[1]] += 1
    for flag, n in per_flag.most_common():
        pk = ", ".join(f"{p} {c}" for p, c in per_pkg[flag].most_common())
        print(f"{flag}\t{n}\t{pk}")


if __name__ == "__main__":
    sys.exit(main())
