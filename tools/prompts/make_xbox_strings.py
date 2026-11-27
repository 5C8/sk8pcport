#!/usr/bin/env python3
"""Add the Xbox side of the button prompt texts to port/sk8pc/res/prompts_ps_strings.txt (sk8/code/fe/pc_prompts.h):
the prompts follow the pad on data imported from either console (docs/DECISIONS.md 2026-11-21).

    python tools/prompts/make_xbox_strings.py --xbox <Xbox 360 game>/data --ps3 <PS3 USRDIR>/data
        [--toolkit <SkateToolkit dir>] [--file port/sk8pc/res/prompts_ps_strings.txt]

The file holds PlayStation rows ("<language|*> TAB <category> TAB <hash> TAB <text>", made by make_ps_strings.py from
the PS3 demo NPEB90031) and, after this script, Xbox rows ("xbox:<language|*> ..."). pc_prompts.cpp installs the
PlayStation rows while a PlayStation pad is in use and the Xbox rows otherwise, so:

  * on Xbox data the Xbox rows equal the data's own texts (no visible change) and the PlayStation rows rename the
    buttons, as before;
  * on PS3 data (the US retail disc's English table already names PS3 buttons and services) the Xbox rows bring back
    the Xbox wording for an Xbox / other pad.

Rows (every one checked against both tables):
  1. the Xbox text of every PlayStation row of the file (same language / label);
  2. the English labels where the US retail PS3 table words a button, the pad or the console service differently from
     the Xbox table (82 labels differ; the content-only ones in EXCLUDE are left to the data): the Xbox text as an
     Xbox row and, unless the file has a PlayStation row for the label already, the retail PS3 text as a PlayStation
     row.
The section is rewritten on every run (from the "# --- xbox" marker on). Reads only; the data stays where it is.
"""
import argparse
import os
import sys

# English labels that differ between the Xbox and the US retail PS3 tables in content only (demo, advertising, typos,
# PS3-only features, texts empty on one side), not in button / pad / console / service / storage wording: left to the
# data (both directions). Every other differing label follows the pad.
EXCLUDE = {
    ("Global", 0xCC38064D),   # demo time-out text
    ("Global", 0x4D7C851E),   # dynamic advertising notice (empty on PS3)
    ("Global", 0x99F353F5),   # in-game advertising notice (empty on PS3)
    ("Global", 0xA42E39B0),   # tutorial sentence reworded
    ("Global", 0xC9EF3390),   # capitalisation
    ("Global", 0x58A324D4),   # "N/A" / "Port {0:d}" (PS3 feature)
    ("Global", 0x29BB84E6),   # "N/A" / "PS3 Messaging Interface"
    ("Global", 0xEAD4864C),   # PS3-only text
    ("Global", 0xB398A3C0),   # PS3 placeholder text
    ("Global", 0x4ECDE901),   # PS3-only disc read error
    ("Global", 0x6D47F201),   # empty on PS3
    ("InGame", 0xF237F808),   # typo fix
}


def load(toolkit, big_path):
    sys.path.insert(0, toolkit)
    from skate_toolkit.formats.big import open_big
    from skate_toolkit.formats import language as L
    a = open_big(big_path)
    data = {e.name: a.read(e) for e in a.entries}
    hist = None
    for n, d in data.items():
        if "HISTOGRAM" in n:
            hist = L.parse_histogram(d)
    out = {}
    for n, d in data.items():
        if "HISTOGRAM" in n:
            continue
        name, items = L.parse_category(d, hist)
        for h, t in items:
            out[(str(name), h)] = t
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--xbox", required=True)
    ap.add_argument("--ps3", required=True, help="the US retail PS3 data directory (big\\english.big)")
    ap.add_argument("--toolkit", default=os.path.join(os.path.dirname(__file__), "..", "..", "..", "SkateToolkit"))
    ap.add_argument("--file", default=os.path.join(os.path.dirname(__file__), "..", "..", "port", "sk8pc", "res",
                                                   "prompts_ps_strings.txt"))
    args = ap.parse_args()
    toolkit = os.path.abspath(args.toolkit)
    langs = ["english", "french", "german", "italian", "spanish"]
    xbox = {l: load(toolkit, os.path.join(args.xbox, "big", l + ".big")) for l in langs}
    ps3 = load(toolkit, os.path.join(args.ps3, "big", "english.big"))

    text = open(args.file, encoding="utf-8").read()
    head = text.split("# --- xbox")[0].rstrip("\n").split("\n")
    ps_rows = []
    for line in head:
        if not line or line.startswith("#"):
            continue
        lang, cat, h, t = line.split("\t", 3)
        ps_rows.append((lang, cat, int(h, 16), t))
    have = {(cat, h) for _, cat, h, _ in ps_rows}

    xb_rows, added_ps = [], []
    for lang, cat, h, t in ps_rows:
        src = xbox["english" if lang == "*" else lang]
        if (cat, h) not in src:
            sys.exit("%s %08X: not in the Xbox %s table" % (cat, h, lang))
        if lang == "*" and len({xbox[l][(cat, h)] for l in langs}) != 1:
            sys.exit("%s %08X differs between the Xbox languages" % (cat, h))
        xb_rows.append(("xbox:" + lang, cat, h, src[(cat, h)]))
    differ = sorted(k for k in xbox["english"] if k in ps3 and xbox["english"][k] != ps3[k])
    if len(differ) != 82:
        print("note: %d labels differ (82 expected for the US retail disc)" % len(differ))
    for key in differ:
        if key in EXCLUDE or key in have:
            continue
        x, p = xbox["english"][key], ps3[key]
        if not x or not p:
            sys.exit("%s %08X: empty text on one side; add it to EXCLUDE" % key)
        xb_rows.append(("xbox:english", key[0], key[1], x))
        added_ps.append(("english", key[0], key[1], p))
    for lang, cat, h, t in xb_rows + added_ps:
        if "\t" in t or "\n" in t or any(ord(c) > 0xFFFF for c in t):
            sys.exit("%s %08X: tab, line break or character outside UCS-2" % (cat, h))

    out = head + ["# --- xbox: written by tools/prompts/make_xbox_strings.py from the Xbox 360 and the US retail PS3",
                  "# (BLUS30059) string tables. PlayStation rows for labels the demo-made rows above lack, then the Xbox rows",
                  "# (language prefixed \"xbox:\"): installed while a non-PlayStation pad is in use."]
    out += ["%s\t%s\t0x%08X\t%s" % r for r in added_ps]
    out += ["%s\t%s\t0x%08X\t%s" % r for r in xb_rows]
    with open(args.file, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out) + "\n")
    print("%d PlayStation rows kept, %d added from the retail PS3 table, %d Xbox rows -> %s" %
          (len(ps_rows), len(added_ps), len(xb_rows), os.path.abspath(args.file)))


if __name__ == "__main__":
    main()
