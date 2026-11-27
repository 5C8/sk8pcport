"""Builds the OffBoard mod's data overlay (PC format) from Skate 3 + Skate 1 data, end to end.

python mods/offboard/tools/build_overlay.py [--out out\\offboard_data] [--skip-anim] [--skip-graph]
                                            [--skip-audio] [--rebuild-converter] [--conv DIR] [--write-headers]

Steps (outputs under OUT\\build, the overlay under OUT\\overlay\\mods\\offboard):
  1. anim   tools/data/anim_convert.py               -> build/anim/SkaterOffBoardDB.abin + SkaterOffBoard<Side>Hand.abin
                                                        (Xbox, big-endian)
  2. graph  tools/data/graph_convert.py --mod        -> build/graph/data/... (merged XML with the OB_ renames, Lua),
                                                        ob_renames.tsv, ob_class_keys.tsv, factory_names_to_add.tsv
  3. vault  tools/data/vault_offboard.py build+verify -> build/vault/merged (reference only, never shipped)
            tools/data/vault_separate.py all          -> build/vault/offboard.vlt/.bin + verify against merged,
                                                        headers into OUT\\generated\\attribsys/classes, compared
                                                        with mods/offboard/generated (--write-headers updates it)
  4. audio  tools/data/audio_offboard.py all          -> build/audio/pc/offboard.big (converted by the patched sk8convert)
  5. sk8convert: a COPY of port/converter (+ renderengine_pc) in CONV\\src with tools/converter_patches/*.patch,
     built in CONV\\build (Skate1PC's own converter / first-run import is not touched)
  6. fmt-convert the .abin and the vault pair to PC; check that Skate 1's skater.vlt/.bin still convert
     byte-identically to the shipped PC tree (<converted PC data>\\db) with the patched converter
  7. overlay: data/... files at their game paths + offboard.index (one lower-case game path per line)
  8. tools/data/vault_headers_check.py (clang i686, Skate1PC flags) on OUT\\generated
Everything is written under --out (and --conv when the converter is built); the tree only with --write-headers.

The graph XML / Lua are text; the PC data tree carries Skate 1's originals unchanged (byte-identical to the Xbox
miscload.big members), so the merged files ship as written.
"""

import argparse
import hashlib
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "data")
S1PC = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
PATCHES = os.path.join(HERE, "converter_patches")
PATCH_ORDER = ["sk8convert_fmt_abin_selectionspace.patch", "sk8convert_fmt_vault.patch",
               "sk8convert_fmt_vault_typetable.patch"]
LLVM = "C:/Program Files/LLVM/bin"      # forward slashes: CMake reads -D paths as CMake strings

# game path (as the overlay index lists it) <- build output
FILES = [
    ("data/anim/SkaterOffBoardDB.abin", "pc:anim/SkaterOffBoardDB.abin"),
    ("data/anim/SkaterOffBoardLeftHand.abin", "pc:anim/SkaterOffBoardLeftHand.abin"),
    ("data/anim/SkaterOffBoardRightHand.abin", "pc:anim/SkaterOffBoardRightHand.abin"),
    ("data/db/offboard.vlt", "pc:vault/offboard.vlt"),
    ("data/db/offboard.bin", "pc:vault/offboard.bin"),
    ("data/state/MotionGraph_OnBoard.xml", "graph/data/state/MotionGraph_OnBoard.xml"),
    ("data/state/ActionGraph_OnBoard.xml", "graph/data/state/ActionGraph_OnBoard.xml"),
    ("data/script/camera/Default_cameragraph.xml", "graph/data/script/camera/Default_cameragraph.xml"),
    ("data/script/camera/Default_definitions.lua", "graph/data/script/camera/Default_definitions.lua"),
    ("data/audio/offboard.big", "audio/pc/offboard.big"),
]


def run(cmd, env=None, cwd=None):
    print(">", " ".join('"%s"' % c if " " in c else c for c in cmd), flush=True)
    r = subprocess.run(cmd, env=env, cwd=cwd)
    if r.returncode:
        raise SystemExit("failed (%d): %s" % (r.returncode, cmd[1] if len(cmd) > 1 else cmd[0]))


def py(script, *args, env=None):
    run([sys.executable, os.path.join(DATA, script)] + list(args), env=env)


def build_converter(conv, rebuild):
    exe = os.path.join(conv, "build", "sk8convert.exe")
    if os.path.exists(exe) and not rebuild:
        return exe
    src = os.path.join(conv, "src")
    if os.path.exists(src):
        shutil.rmtree(src)
    for d in ("converter", "renderengine_pc"):
        shutil.copytree(os.path.join(S1PC, "port", d), os.path.join(src, "port", d),
                        ignore=shutil.ignore_patterns("build*", "out"))
    for p in PATCH_ORDER:
        run(["patch", "-p1", "-i", os.path.join(PATCHES, p)], cwd=src)
    b = os.path.join(conv, "build")
    if os.path.exists(b):
        shutil.rmtree(b)
    run(["cmake", "-S", os.path.join(src, "port", "converter"), "-B", b, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
         "-DCMAKE_CXX_COMPILER=" + LLVM + "/clang++.exe", "-DCMAKE_RC_COMPILER=" + LLVM + "/llvm-rc.exe",
         "-DCMAKE_LINKER=" + LLVM + "/lld-link.exe"])
    run(["ninja", "-C", b, "sk8convert"])
    return exe


def check_headers(hdr, write):
    """The vault headers just generated (hdr/attribsys/classes) == mods/offboard/generated/attribsys/classes."""
    gen = os.path.join(hdr, "attribsys", "classes")
    tree = os.path.join(HERE, "..", "generated", "attribsys", "classes")
    a, b = sorted(os.listdir(gen)), sorted(os.listdir(tree))
    diff = [n for n in sorted(set(a) | set(b)) if n not in a or n not in b or
            open(os.path.join(gen, n), "rb").read() != open(os.path.join(tree, n), "rb").read()]
    print("  vault headers vs mods/offboard/generated: %s" % ("identical (%d files)" % len(a) if not diff else
                                                            "DIFFER: " + ", ".join(diff)))
    if diff:
        if not write:
            raise SystemExit("generated vault headers differ from mods/offboard/generated (rerun with --write-headers "
                             "to update the tree, then rebuild the mod)")
        for n in diff:
            if n in a:
                shutil.copyfile(os.path.join(gen, n), os.path.join(tree, n))
        print("  copied %d headers into mods/offboard/generated" % len(diff))


def sha1(p):
    return hashlib.sha1(open(p, "rb").read()).hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.environ.get("OFFBOARD_DATA", r"out\offboard_data"))
    ap.add_argument("--conv", default=os.environ.get("OFFBOARD_CONV", r"out\offboard_conv"))
    ap.add_argument("--skate1-pc", default=os.environ.get("OFFBOARD_SK1_PC", r"pcdata"))
    ap.add_argument("--skip-anim", action="store_true")
    ap.add_argument("--skip-graph", action="store_true")
    ap.add_argument("--skip-audio", action="store_true")
    ap.add_argument("--rebuild-converter", action="store_true")
    ap.add_argument("--write-headers", action="store_true",
                    help="copy the generated vault headers into mods/offboard/generated when they differ")
    o = ap.parse_args()
    build = os.path.join(o.out, "build")
    pc = os.path.join(build, "pc")
    env = dict(os.environ, OFFBOARD_OUT=build, PYTHONDONTWRITEBYTECODE="1")

    exe = build_converter(o.conv, o.rebuild_converter)
    env["OFFBOARD_SK8CONVERT_ENDIAN"] = exe
    env["LANEF_AUDIO_SCRATCH"] = os.path.join(o.out, "scratch_audio")

    if not o.skip_anim:
        py("anim_convert.py", env=env)
    if not o.skip_graph:
        py("graph_convert.py", "--mod", env=env)
    py("vault_offboard.py", "build", "--out", os.path.join(build, "vault", "merged"), env=env)
    py("vault_offboard.py", "verify", "--out", os.path.join(build, "vault", "merged"), env=env)
    # headers into OUT\generated (this script writes only under --out); they must equal the checked-in ones
    hdr = os.path.join(o.out, "generated")
    py("vault_separate.py", "all", "--out", os.path.join(build, "vault"), "--merged", os.path.join(build, "vault", "merged"),
       "--headers", hdr, env=env)
    check_headers(hdr, o.write_headers)
    if not o.skip_audio:
        py("audio_offboard.py", "all", env=env)

    # PC conversion (fmt-convert runs the format's verifier too)
    os.makedirs(os.path.join(pc, "anim"), exist_ok=True)
    os.makedirs(os.path.join(pc, "vault"), exist_ok=True)
    for n in ("SkaterOffBoardDB.abin", "SkaterOffBoardLeftHand.abin", "SkaterOffBoardRightHand.abin"):
        abin = os.path.join(build, "anim", n)
        if os.path.exists(abin) or not o.skip_anim:
            run([exe, "fmt-convert", abin, os.path.join(pc, "anim", n)])
    for n in ("offboard.vlt", "offboard.bin"):
        run([exe, "fmt-convert", os.path.join(build, "vault", n), os.path.join(pc, "vault", n)])
    # the patched converter leaves Skate 1's vault as Skate1PC's converter makes it
    chk = os.path.join(pc, "skater_check")
    os.makedirs(chk, exist_ok=True)
    sk1 = os.environ.get("OFFBOARD_SK1_DATA", r"skate1\data")
    for n in ("skater.vlt", "skater.bin"):
        run([exe, "fmt-convert", os.path.join(sk1, "db", n), os.path.join(chk, n)])
        ref = os.path.join(o.skate1_pc, "db", n)
        same = sha1(os.path.join(chk, n)) == sha1(ref)
        print("  Skate 1 %s with the patched converter == %s: %s" % (n, ref, same))
        if not same:
            raise SystemExit("patched converter changes Skate 1's %s" % n)

    # overlay
    root = os.path.join(o.out, "overlay", "mods", "offboard")
    if os.path.exists(root):
        shutil.rmtree(root)
    lines = []
    files = []
    skipped = {"anim": o.skip_anim, "graph": o.skip_graph, "audio": o.skip_audio}
    for game, src in FILES:
        s = os.path.join(pc, src[3:]) if src.startswith("pc:") else os.path.join(build, src)
        step = "anim" if "/anim/" in game else "audio" if "/audio/" in game else "graph" if game.endswith((".xml", ".lua")) else ""
        if skipped.get(step) and not os.path.exists(s):
            print("  %s: --skip-%s and no earlier output in %s: not in this overlay" % (game, step, build))
            continue
        files.append((game, src))
        d = os.path.join(root, *game.split("/"))
        os.makedirs(os.path.dirname(d), exist_ok=True)
        shutil.copyfile(s, d)
        lines.append(game.lower())
    with open(os.path.join(root, "offboard.index"), "w", encoding="ascii", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    with open(os.path.join(o.out, "overlay", "manifest.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("game_path\tbytes\tsha1\n")
        for game, _ in files:
            p = os.path.join(root, *game.split("/"))
            f.write("%s\t%d\t%s\n" % (game, os.path.getsize(p), sha1(p)))
    print("overlay:", root)

    py("vault_headers_check.py", os.path.join(o.out, "headers_check"), "--headers", o.out, env=env)
    print("DONE")


if __name__ == "__main__":
    main()
