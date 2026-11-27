#!/usr/bin/env python3
"""Build port/sk8pc/res/prompts_ps_strings.txt (compiled into sk8.exe): the PlayStation texts of the button prompts (sk8/code/fe/pc_prompts.h).

    python tools/prompts/make_ps_strings.py --xbox <Xbox 360 game>/data --ps3 <PS3 USRDIR>/data
        [--toolkit <SkateToolkit dir>] [--out port/sk8pc/res/prompts_ps_strings.txt]

The button art itself needs nothing: the front-end movies are identical on both consoles and carry the Xbox_ and
PS3_ symbols (their textures too: every Apt texture arena of the PS3 data decodes to the Xbox one's pixels). What
differs are the texts that name buttons. The PS3 data used (NPEB90031, the PSN demo) has the full English table
(15496 labels, as on Xbox) but no other language, so:

  * labels that are only a button name (LB, LT, RB, RT, LS, RS: the same in all five Xbox languages) take the PS3
    name in every language;
  * English sentences take the PS3 text where the PS3 one only renames buttons; where the demo also changed the
    sentence (demo-only features), the Xbox sentence gets the PS3 button names instead (REWRITE below).

Every row is checked against both tables: the Xbox text must still be what this script expects. The file is UTF-8
(the game packs texts that are not plain ASCII with the loaded language's histogram, e.g. the skate. logo U+00AB).
Reads only; the data stays where it is.
"""
import argparse
import os
import sys

# (category, label hash): every language (the label is just a button name)
ALL_LANGUAGES = [
    ("FrontEnd", 0xBE1A5743),   # LS -> L3
    ("FrontEnd", 0x8C75AB76),   # RS -> R3
    ("FrontEnd", 0x3E1176DA),   # LS -> L
    ("InGame", 0xBC4B5DA4),     # LB -> L1 (ID_COMMON_CONTROLLER_LB: button_item's bumper art)
    ("InGame", 0xBC4B5DB6),     # LT -> L2
    ("InGame", 0xBC4B5E6A),     # RB -> R1
    ("InGame", 0xBC4B5E7C),     # RT -> R2
    ("InGame", 0x0B50BDED),     # RS -> R
]

# English: the PS3 text as it is
ENGLISH_PS3 = [
    ("Global", 0x33EBBA47),     # CONNECT AN XBOX 360 CONTROLLER -> CONNECT A CONTROLLER
    ("Global", 0xE21A4FB2),     # Please insert Xbox 360 Controller {0:d} -> controller
    ("Global", 0xC9EF3392),     # Christ Air: hold <B> -> circle button
    ("Global", 0x65ECEA8F),     # Press START button to continue.
    ("Global", 0x84390D2D),     # film challenges: right bumper / Y -> R1 / triangle
    ("Global", 0xEAD4072F),     # session marker: left bumper + D-pad -> L1 + down / up button
    ("Global", 0x96A9FAF1),     # small push: A -> cross
    ("Global", 0x96BC1372),     # small push: X -> square
    ("Global", 0x96E04474),     # push feet: X / A -> square / cross
    ("Global", 0x9B8A95B6),     # grab: triggers -> R2 / L2
    ("Global", 0x9B9CAE37),
    ("Global", 0x9DDFBE57),     # Christ Air: b -> circle
    ("Global", 0x9DF1D6D8),
    ("InGame", 0xA5745131),     # right trigger -> R2
    ("InGame", 0x5FDE9378),     # triggers -> R2 / L2
    ("InGame", 0x5FDE9379),     # D-pad down / X -> down button / square
]

# English: the Xbox sentence with the PS3 names (the demo's sentence differs beyond the buttons)
REWRITE = {
    ("Global", 0x0DC0A8E5): [("the Y button", "the triangle button")],
    ("Global", 0xB8DF3990): [("the A button", "the cross button")] * 2,
    ("Global", 0x96F25CF5): [("the A button", "the cross button"), ("the X button", "the square button")],
    ("InGame", 0x5FDE937A): [("the Y button", "the triangle button")],
    ("InGame", 0xC7FA7E82): [("Press A to Toggle", "Press the cross button to toggle"),
                             ("Press B when", "Press the circle button when")],
}

LANGUAGES = ["english", "french", "german", "italian", "spanish"]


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
    ap.add_argument("--xbox", required=True, help="the Xbox 360 game's data directory (holds big\\)")
    ap.add_argument("--ps3", required=True, help="the PS3 game's data directory (holds big\\english.big)")
    ap.add_argument("--toolkit", default=os.path.join(os.path.dirname(__file__), "..", "..", "..", "SkateToolkit"))
    ap.add_argument("--out", default=os.path.join(os.path.dirname(__file__), "..", "..", "port", "sk8pc", "res",
                                                  "prompts_ps_strings.txt"))
    args = ap.parse_args()
    toolkit = os.path.abspath(args.toolkit)
    xbox = {lang: load(toolkit, os.path.join(args.xbox, "big", lang + ".big")) for lang in LANGUAGES}
    ps3 = load(toolkit, os.path.join(args.ps3, "big", "english.big"))

    rows = []
    for key in ALL_LANGUAGES:
        texts = {xbox[lang][key] for lang in LANGUAGES}
        if len(texts) != 1:
            sys.exit("%s %08X differs between the Xbox languages: %r" % (key[0], key[1], texts))
        rows.append(("*", key, ps3[key], xbox["english"][key]))
    for key in ENGLISH_PS3:
        rows.append(("english", key, ps3[key], xbox["english"][key]))
    for key, subs in REWRITE.items():
        t = xbox["english"][key]
        for old, new in subs:
            if old not in t:
                sys.exit("%s %08X: %r not in %r" % (key[0], key[1], old, t))
            t = t.replace(old, new, 1)
        rows.append(("english", key, t, xbox["english"][key]))

    lines = ["# PlayStation texts of the button prompts (sk8/code/fe/pc_prompts.h); made by tools/prompts/make_ps_strings.py",
             "# from the Xbox 360 and PS3 (NPEB90031) string tables. language TAB category TAB label hash TAB text"]
    for lang, (cat, h), text, was in rows:
        if text == was:
            sys.exit("%s %08X: same text on both: %r" % (cat, h, text))
        if "\t" in text or "\n" in text or any(ord(c) > 0xFFFF for c in text):
            sys.exit("%s %08X: tab, line break or character outside UCS-2: %r" % (cat, h, text))
        lines.append("%s\t%s\t0x%08X\t%s" % (lang, cat, h, text))
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("%d texts -> %s" % (len(rows), os.path.abspath(args.out)))


if __name__ == "__main__":
    main()
