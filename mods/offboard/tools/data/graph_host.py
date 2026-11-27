"""Host check of the merged graphs with Skate 1's own XML parser (lane F).

python tools/data/graph_host.py [--work DIR]

Copies Skate1PC's rwxml parser (packages/rwxml/1.01.00: source/rwparser.cpp, include/rw/core/xml/*.h)
unchanged into DIR (default: the session scratch folder laneF_graph/host, else %TEMP%), compiles it with
tools/data/host/stategraph_host.cpp (StateParser.cpp's include / $param$ logic) using clang++, runs it on
Skate 1's original graphs and on the merged graphs in data/out/graph, and compares its element dump
with graph_xml.py's model of the same files (element for element, attribute values byte for byte).
Writes data/out/graph/host_check.txt. Skate1PC is never edited.
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import graph_xml as G  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
import _paths  # noqa: E402
ROOT = _paths.DECOMP
RWXML = os.path.join(_paths.S1SRC, "packages", "rwxml", "1.01.00")
CLANG = r"C:\Program Files\LLVM\bin\clang++.exe"
STUB_ASSERT = """#pragma once
#include <cstdio>
#include <cstdlib>
#define EA_ASSERT(x) do { if (!(x)) { fprintf(stderr, "EA_ASSERT failed: %s (%s:%d)\\n", #x, __FILE__, __LINE__); exit(3); } } while (0)
"""
STUB_STRING = """#pragma once
#include <cstring>
namespace rw { namespace core { namespace stdc {
inline void MemClear(void *p, size_t n) { memset(p, 0, n); }
inline int StringLength(const char *s) { return (int)strlen(s); }
inline int StringnCompare(const char *a, const char *b, size_t n) { return strncmp(a, b, n); }
}}}
"""


def build(work):
    inc = os.path.join(work, "inc")
    for d in ("rw/core/xml", "rw/core/stdc", "eaassert"):
        os.makedirs(os.path.join(inc, d), exist_ok=True)
    for f in ("parser.h", "xml.h", "writer.h"):
        shutil.copy(os.path.join(RWXML, "include", "rw", "core", "xml", f), os.path.join(inc, "rw", "core", "xml", f))
    shutil.copy(os.path.join(RWXML, "source", "rwparser.cpp"), os.path.join(work, "rwparser.cpp"))
    open(os.path.join(inc, "eaassert", "eaassert.h"), "w").write(STUB_ASSERT)
    open(os.path.join(inc, "rw", "core", "stdc", "string.h"), "w").write(STUB_STRING)
    exe = os.path.join(work, "stategraph_host.exe")
    r = subprocess.run([CLANG, "-std=c++17", "-O1", "-w", "-I" + inc, os.path.join(work, "rwparser.cpp"),
                        os.path.join(HERE, "host", "stategraph_host.cpp"), "-o", exe], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit("build failed:\n" + r.stderr)
    return exe


def model_dump(path):
    st = {}
    root = G.load_graph(path, stats=st)
    out = []

    def walk(e, d):
        out.append("\t".join([str(d), e.tag] + ["%s=%s" % a for a in e.attrs]))
        for c in e.children:
            walk(c, d + 1)
    walk(root, 0)
    return out, st


def run(exe, path, work):
    dump = os.path.join(work, "dump.tsv")
    r = subprocess.run([exe, path, dump], capture_output=True, text=True)
    lines = open(dump, encoding="latin-1").read().splitlines() if os.path.exists(dump) else []
    return r.returncode, r.stderr, lines


def main():
    ap = argparse.ArgumentParser()
    default = os.path.join(os.environ.get("SCRATCH", tempfile.gettempdir()), "laneF_graph_host")
    ap.add_argument("--work", default=default)
    a = ap.parse_args()
    os.makedirs(a.work, exist_ok=True)
    exe = build(a.work)
    ex = os.path.join(ROOT, "data", "extracted", "sk81_raw")
    out = _paths.out("graph", "data")
    files = [("skate1 original", os.path.join(ex, "state", "MotionGraph_OnBoard.xml")),
             ("skate1 original", os.path.join(ex, "state", "ActionGraph_OnBoard.xml")),
             ("skate1 original", os.path.join(ex, "script", "camera", "Default_cameragraph.xml")),
             ("merged", os.path.join(out, "state", "MotionGraph_OnBoard.xml")),
             ("merged", os.path.join(out, "state", "ActionGraph_OnBoard.xml")),
             ("merged", os.path.join(out, "script", "camera", "Default_cameragraph.xml"))]
    rep = ["host check: Skate 1 rwxml (copied unchanged) + StateParser include logic vs graph_xml.py", ""]
    ok_all = True
    for label, p in files:
        rc, err, host = run(exe, p, a.work)
        model, st = model_dump(p)
        same = host == model
        ok_all &= same and rc == 0
        notes = [l for l in err.splitlines() if not l.startswith("parsed\t") or "no-EndDocument" in l]
        top = [l for l in err.splitlines() if l.endswith(os.path.basename(p).replace("\\", "/")) or os.path.basename(p) in l][-1:]
        rep.append("%-16s %-28s exit %d, %d elements host / %d model, identical: %s" % (
            label, p, rc, len(host), len(model), same))
        for n in notes:
            if "PARSE-FALSE" in n or "no-EndDocument" in n or "Unknown" in n or "ERROR" in n:
                rep.append("    " + n)
        if not same:
            for i, (x, y) in enumerate(zip(host, model)):
                if x != y:
                    rep.append("    first difference at element %d:\n      host  %s\n      model %s" % (i, x, y))
                    break
    rep.append("")
    rep.append("RESULT: %s" % ("all identical" if ok_all else "DIFFERENCES"))
    txt = "\n".join(rep) + "\n"
    open(_paths.out("graph", "host_check.txt"), "w", encoding="utf-8").write(txt)
    print(txt)


if __name__ == "__main__":
    main()
