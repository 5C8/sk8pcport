#!/usr/bin/env python3
"""Extract the shipped Xbox 360 shader objects (.vsh.o / .psh.o) from the game data.

Usage: extract_xbox_shaders.py [--data skate1/data] [--out port/shaders/out/xbox_o]

The game data is only read. Output keeps the archive path (shaders/<name>.vsh.o).
The extracted objects are retail data and stay out of git (port/shaders/out is ignored).
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
TOOLKIT = os.path.normpath(os.path.join(ROOT, "..", "SkateToolkit"))


def norm(name):
    return name.replace("\\", "/").lstrip("/")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", default="skate1/data")
    ap.add_argument("--out", default=os.path.join(ROOT, "port", "shaders", "out", "xbox_o"))
    ap.add_argument("--toolkit", default=TOOLKIT)
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args()

    sys.path.insert(0, args.toolkit)
    from skate_toolkit.formats import big

    total = 0
    for dirpath, _dirs, files in os.walk(args.data):
        for fn in sorted(files):
            if not fn.lower().endswith(".big"):
                continue
            path = os.path.join(dirpath, fn)
            try:
                arc = big.open_big(path)
            except Exception as e:  # not an archive we know
                print("skip %s: %s" % (path, e))
                continue
            hits = [e for e in arc.entries if e.name and norm(e.name).lower().endswith((".vsh.o", ".psh.o"))]
            if hits:
                print("%s: %s, %d entries, %d shader objects" % (path, arc.type, len(arc.entries), len(hits)))
            for e in hits:
                rel = norm(e.name)
                total += 1
                if args.list:
                    print("  %s %d" % (rel, e.size))
                    continue
                dst = os.path.join(args.out, rel)
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                with open(dst, "wb") as f:
                    f.write(arc.read(e))
            arc.close()
    print("total shader objects: %d" % total)


if __name__ == "__main__":
    main()
