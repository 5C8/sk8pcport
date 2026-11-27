#!/usr/bin/env python3
"""Step 1: parse every shipped Xbox shader object and write the CTAB manifest.

Outputs (port/shaders/ctab):
  ctab_constants.tsv   one row per (variant, object, constant)
  ctab_inputs.tsv      one row per (variant, vertex shader, input declaration)
  ctab_objects.tsv     one row per object (sizes, hashes, counts, source match)
  ctab.json            everything, the register map the prep tool reads
  ctab_report.md       findings for design open question 1
"""
import collections
import hashlib
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
import xenos_shader as xs  # noqa: E402

XBOX_O = os.path.join(ROOT, "port", "shaders", "out", "xbox_o", "data", "render", "shaders")
SRC = os.path.join(ROOT, "source", "sk8", "code", "render", "shaders", "Source", "xbox2")
OUT = os.path.join(ROOT, "port", "shaders", "ctab")
VARIANTS = ["debug", "final"]


def natural_regs(c):
    if c.regset != 2:
        return c.count
    per = 1
    if c.cls == 3:      # matrix columns: one register per column
        per = c.cols
    elif c.cls == 2:    # matrix rows
        per = c.rows
    return per * max(1, c.elements)


def main():
    os.makedirs(OUT, exist_ok=True)
    sources = {f.lower(): f for f in os.listdir(SRC) if f.lower().endswith((".psh", ".vsh"))}
    objs = {}
    for v in VARIANTS:
        d = os.path.join(XBOX_O, v)
        for fn in sorted(os.listdir(d)):
            data = open(os.path.join(d, fn), "rb").read()
            s = xs.XenosShader(data)
            objs[(v, fn)] = (s, data)

    doc = {"variants": VARIANTS, "objects": {}}
    rows_c, rows_i, rows_o = [], [], []
    cls_count = collections.Counter()
    regset_count = collections.Counter()
    trunc, overlaps = [], []
    for (v, fn), (s, data) in sorted(objs.items()):
        stem = fn[:-2]  # drop ".o"
        src = sources.get(stem.lower())
        sha = hashlib.sha1(data).hexdigest()
        ent = {"stage": "vs" if s.is_vertex else "ps", "size": len(data), "sha1": sha, "source": src,
               "target": s.ctab_target, "creator": s.ctab_creator, "updb": s.updb_path,
               "ucode_dwords": len(s.ucode) // 4, "constants": [], "vs_inputs": [], "ps_inputs": [],
               "vs_outputs": [], "output_mask": s.output_mask}
        used = {}
        for c in s.constants:
            d = c.as_dict()
            d["natural"] = natural_regs(c)
            ent["constants"].append(d)
            rows_c.append([v, fn, c.name, d["set"], c.index, c.count, d["class"], d["type"], c.rows, c.cols,
                           c.elements, d["natural"]])
            regset_count[d["set"]] += 1
            if c.regset == 2:
                if c.cls in (2, 3):
                    cls_count[d["class"]] += 1
                if c.count < d["natural"]:
                    trunc.append((v, fn, c.name, c.index, c.count, d["natural"]))
                for r in range(c.index, c.index + c.count):
                    used[r] = c.name
        for c in s.constants:
            if c.regset == 2:
                for r in range(c.index + c.count, c.index + natural_regs(c)):
                    if r in used:
                        overlaps.append((v, fn, c.name, c.index, c.count, natural_regs(c), used[r], r))
                        break
        for u, ui, fi in s.vs_inputs:
            ent["vs_inputs"].append({"usage": u, "usage_name": xs.USAGE_NAMES.get(u, str(u)), "index": ui, "fetch": fi})
            rows_i.append([v, fn, xs.USAGE_NAMES.get(u, str(u)), u, ui, fi])
        for u, ui, reg, mask in s.ps_inputs:
            ent["ps_inputs"].append({"usage": u, "index": ui, "reg": reg, "mask": mask})
        for u, ui, reg, mask in s.vs_outputs:
            ent["vs_outputs"].append({"usage": u, "index": ui, "reg": reg, "mask": mask})
        doc["objects"]["%s/%s" % (v, fn)] = ent
        rows_o.append([v, fn, ent["stage"], len(data), sha, src or "", len(s.constants), len(s.vs_inputs),
                       ent["ucode_dwords"], s.ctab_target, s.updb_path])

    def tsv(name, header, rows):
        with open(os.path.join(OUT, name), "w", newline="\n") as f:
            f.write("\t".join(header) + "\n")
            for r in rows:
                f.write("\t".join(str(x) for x in r) + "\n")

    tsv("ctab_constants.tsv", ["variant", "object", "name", "set", "index", "count", "class", "type", "rows", "cols",
                               "elements", "natural_regs"], rows_c)
    tsv("ctab_inputs.tsv", ["variant", "object", "usage", "usage_id", "usage_index", "fetch_instr"], rows_i)
    tsv("ctab_objects.tsv", ["variant", "object", "stage", "size", "sha1", "source", "constants", "vs_inputs",
                             "ucode_dwords", "target", "updb"], rows_o)
    with open(os.path.join(OUT, "ctab.json"), "w", newline="\n") as f:
        json.dump(doc, f, indent=1, sort_keys=True)

    # ---- report ----
    names = {v: sorted(fn for (vv, fn) in objs if vv == v) for v in VARIANTS}
    obj_stems = {fn[:-2].lower() for fn in names["debug"]} | {fn[:-2].lower() for fn in names["final"]}
    src_without_obj = sorted(sources[s] for s in sources if s not in obj_stems)
    obj_without_src = sorted(s for s in obj_stems if s not in sources)
    same_bytes = same_ctab = same_ucode = 0
    diff_ctab = []
    for fn in names["debug"]:
        if ("final", fn) not in objs:
            continue
        sd, dd = objs[("debug", fn)]
        sf, df = objs[("final", fn)]
        if dd == df:
            same_bytes += 1
        if sd.ucode == sf.ucode:
            same_ucode += 1
        cd = [(c.name, c.regset, c.index, c.count) for c in sd.constants]
        cf = [(c.name, c.regset, c.index, c.count) for c in sf.constants]
        if cd == cf:
            same_ctab += 1
        else:
            only_d = sorted(set(cd) - set(cf))
            only_f = sorted(set(cf) - set(cd))
            diff_ctab.append((fn, only_d, only_f))
    has_dbg0 = {v: sum(1 for (vv, fn), (s, _) in objs.items() if vv == v and any(c.name == "shader_debug0" for c in s.constants)) for v in VARIANTS}
    has_updb = {v: sum(1 for (vv, fn), (s, _) in objs.items() if vv == v and s.updb_path) for v in VARIANTS}
    creators = collections.Counter(s.ctab_creator for (s, _) in objs.values())
    targets = collections.Counter(s.ctab_target for (s, _) in objs.values())

    L = []
    L.append("# Shipped Xbox shader objects: CTAB manifest report\n")
    L.append("Generated by `port/shaders/tools/ctab_manifest.py` from `skate1/data/big/render.big`.\n")
    L.append("## Counts\n")
    L.append("- objects: %d (%s)" % (len(objs), ", ".join("%s: %d" % (v, len(names[v])) for v in VARIANTS)))
    L.append("- archive paths: `data/render/shaders/<variant>/<source file name>.o` (the source file name with `.o` appended, case preserved)")
    L.append("- sources (.psh + .vsh): %d" % len(sources))
    L.append("- sources without an object: %s" % (", ".join(src_without_obj) or "none"))
    L.append("- objects without a source: %s" % (", ".join(obj_without_src) or "none"))
    L.append("- compiler: %s; targets: %s" % (dict(creators), dict(targets)))
    L.append("")
    L.append("## The two variants\n")
    ndiff = collections.Counter()
    for fn in names["debug"]:
        wa = objs[("debug", fn)][0].ucode_words()
        wb = objs[("final", fn)][0].ucode_words()
        ndiff[(len(wa) == len(wb), sum(x != y for x, y in zip(wa, wb)))] += 1
    L.append("- `debug` and `final` are the same shader built twice: with and without debugger information. **Neither is built with `SHADERDEBUG`.** Evidence: `shader_debug0` (declared only under `#ifdef SHADERDEBUG`, `common_defines.h:14`, pinned to c19) is in the CTAB of %d debug objects and %d final objects; every pair has the same microcode length and declarations; {(same length, differing dwords): pairs} = %s (the differing dwords are debugger tags, not instructions); debug objects carry a `.updb` debugger hint path (`.../shaders/debug/object/xbox2/<name>.updb`): %d debug, %d final." % (has_dbg0["debug"], has_dbg0["final"], dict(ndiff), has_updb["debug"], has_updb["final"]))
    L.append("- So there is one permutation per source: defines = none on the command line. The PC build compiles each source once and writes the same container under both `debug/` and `final/`.")
    L.append("- `SHADOWMAP` and `SHADOWMAPNEW` are not permutations: `common_defines.h:3-4` defines both unconditionally.")
    L.append("- debug/final pairs: %d byte-identical, %d with identical microcode, %d with identical CTAB (name, set, register, count); %d pairs differ in CTAB." % (same_bytes, same_ucode, same_ctab, len(diff_ctab)))
    L.append("- the game requests `data\\render/shaders/debug/<name>.vsh.o|.psh.o` (`sk8/code/render/materials/materialeffects.cpp:100,116`).")
    L.append("")
    L.append("## Register sets and matrix packing\n")
    L.append("- constants by register set: %s" % dict(regset_count))
    L.append("- matrix constants by D3DXPARAMETER_CLASS: %s" % dict(cls_count))
    L.append("  (`matrix_columns` = one register per matrix column = HLSL default `column_major`; this is also dxc's default cbuffer packing, so no `row_major` annotation is needed)")
    L.append("- constants whose CTAB register count is smaller than the declared type (compiler dropped unused trailing registers): %d" % len(trunc))
    L.append("- of those, cases where the dropped registers are used by another constant of the same shader (the declaration must be shortened on PC): %d" % len(overlaps))
    for o in overlaps[:60]:
        L.append("  - %s/%s: `%s` c%d count %d (type needs %d) overlaps `%s` at c%d" % o)
    L.append("")
    L.append("## CTAB differences between debug and final\n")
    for fn, od, of in diff_ctab:
        L.append("- %s: debug only %s; final only %s" % (fn, ["%s@%s%d+%d" % (n, "bifs"[rs], i, c) for n, rs, i, c in od],
                                                           ["%s@%s%d+%d" % (n, "bifs"[rs], i, c) for n, rs, i, c in of]))
    L.append("")
    with open(os.path.join(OUT, "ctab_report.md"), "w", newline="\n") as f:
        f.write("\n".join(L) + "\n")
    print("\n".join(L))


if __name__ == "__main__":
    main()
