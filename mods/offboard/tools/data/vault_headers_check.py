"""Syntax-check the mod's generated vault headers with Skate1PC's own compile flags (clang, i686), taken from a
compile_commands.json (utility_lib.cpp's command): every mods/offboard/generated/attribsys/classes/*.h (with the
layout offset static_asserts) in one TU, together with Skate 1's own physics_feetik.h (the sk83 class of that name
is in physics_feetik_sk83.h: both must coexist). Nothing is written into the tree; the TU goes to the scratch dir.

python vault_headers_check.py [SCRATCH_DIR] [--cc compile_commands.json] [--headers <mods/offboard dir>]
"""
import argparse, glob, json, os, shlex, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import _paths  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument("scratch", nargs="?", default=os.path.join(_paths.OUT, "headers_check"))
ap.add_argument("--cc", default=os.environ.get("OFFBOARD_COMPILE_COMMANDS", r"out\build\compile_commands.json"))
ap.add_argument("--headers", default=os.path.join(_paths.S1PC, "mods", "offboard"))
o = ap.parse_args()
os.makedirs(o.scratch, exist_ok=True)
cc = json.load(open(o.cc))
e = next(x for x in cc if x["file"].replace(chr(92), "/").lower().endswith("sk8/code/util/utility_lib.cpp"))
args = e["arguments"] if "arguments" in e else [a.strip('"') for a in shlex.split(e["command"], posix=False)]
keep, skip = [], False
for a in args:
    if skip:
        skip = False
        continue
    if a in ("-o", "-c", "-MF", "-MT", "-MD", "/Fo", "--"):
        if a in ("-o", "-MF", "-MT"):
            skip = True
        continue
    if a.endswith(".cpp") or a.startswith("/Fo") or a.startswith("-Fo"):
        continue
    keep.append(a)
cls = os.path.join(o.headers, "generated", "attribsys", "classes")
hs = sorted(glob.glob(os.path.join(cls, "*.h")))
tu = ['#include "util/PointGraph.h"', '#include "generated/attribsys/classes/physics_feetik.h"   // Skate 1 (physics_feetiK)']
for h in hs:
    tu.append('#include "generated/attribsys/classes/%s"' % os.path.basename(h))
tu.append("static const unsigned kSizes[] = {")
for h in hs:
    n = os.path.splitext(os.path.basename(h))[0]
    if n == "offboard_vault_types":
        continue
    c = "physics_feetik" if n == "physics_feetik_sk83" else n
    tu.append("    sizeof(Attrib::Gen::%s)," % c)
tu += ["    sizeof(Attrib::Gen::physics_feetiK),", "};", "unsigned OffBoardHeadersCheck() { return kSizes[0]; }"]
src = os.path.join(o.scratch, "check_offboard_headers.cpp")
open(src, "w").write("\n".join(tu) + "\n")
cmd = [keep[0], "-I" + o.headers] + keep[1:] + ["-fsyntax-only", src]
r = subprocess.run(cmd, cwd=e["directory"], capture_output=True, text=True)
print("%d headers: %s" % (len(hs), "OK" if r.returncode == 0 else "FAILED"))
print(r.stdout[-3000:])
print(r.stderr[-6000:])
sys.exit(r.returncode)
