#!/usr/bin/env python3
"""build_shaders.py: build every shipped shader permutation for the PC renderer.

For each material shader (source/sk8/code/render/shaders/Source/xbox2/*.vsh|*.psh) and each post-FX program
(port/shaders/postfx/src/*.vsh|*.psh, re-authored from microcode):
  1. prep_shader.prep()  -> dxc-compilable HLSL, registers pinned from the original Xbox CTAB
  2. dxc -> DXIL (D3D12) and SPIR-V (Vulkan)
  3. validate both against the CTAB (constant offsets, sampler slots, no read outside the CTAB)
  4. write the RWSH container (port/renderengine_pc/include/re_pc_shader_blob.h)

Outputs (port/shaders/out, git-ignored except manifest.json):
  gen/<name>.hlsl                               generated HLSL
  obj/<name>.dxil|.dxil.txt|.spv|.log           compiler outputs
  data/render/shaders/debug|final/<name>.o      RWSH, the asset names the game requests
  postfx/<symbol>.rwsh, postfx/<file>.h         RWSH + C array under the Xbox symbol name
  manifest.json                                 one record per shader
  docs/shader_build_status.md                   summary table

Usage: build_shaders.py [-j N] [--force] [--only PATTERN] [--check]
"""
import argparse
import concurrent.futures
import fnmatch
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
import prep_shader  # noqa: E402
import xenos_shader  # noqa: E402
import xenos_disasm  # noqa: E402

SHADERS = os.path.join(ROOT, "port", "shaders")
OUT = os.path.join(SHADERS, "out")
SRC = os.path.join(ROOT, "source", "sk8", "code", "render", "shaders", "Source", "xbox2")
PFX_SRC = os.path.join(SHADERS, "postfx", "src")
PFX_XBOX = os.path.join(ROOT, "source", "sk8", "code", "render", "rpostfx", "shaders", "xbox360")
INCLUDE = os.path.join(SHADERS, "include")
CTAB_JSON = os.path.join(SHADERS, "ctab", "ctab.json")
STATUS_MD = os.path.join(ROOT, "docs", "shader_build_status.md")
DXC_CANDIDATES = [os.environ.get("RE_DXC", ""),
                  os.path.normpath(os.path.join(ROOT, "..", "_ext", "dxc", "bin", "x64", "dxc.exe"))]
TOOL_VERSION = 11
VARIANTS = ["debug", "final"]

# RePcShaderFlags
F_DXIL, F_SPIRV, F_FETCH, F_ALPHA, F_DEPTH, F_UCODE, F_NOAT = 1, 2, 4, 8, 16, 32, 64
# The no-alpha-test variant block (RE_PC_SHADER_NO_ALPHA_TEST_VARIANT, re_pc_shader_blob.h): "NOAT", then the DXIL and
# SPIR-V offset / size of the pixel shader built with RE_NO_ALPHA_TEST; header field 0x64 holds its offset.
NOAT_MAGIC = 0x5441414E


def find_dxc():
    for c in DXC_CANDIDATES:
        if c and os.path.exists(c):
            return c
    raise SystemExit("dxc.exe not found (set RE_DXC)")


# ------------------------------------------------------------------------------------------------- reflection

def reflect_dxil(listing):
    """Parse dxc's -Fc listing: cbuffer member offsets, resource bindings, static cbuffer reads."""
    r = {"cbuffers": {}, "bindings": {}, "reads": {}, "dynamic": set()}
    cur = None
    for line in listing.split("\n"):
        if not line.startswith(";"):
            continue
        m = re.match(r";\s*cbuffer\s+(\w+)", line)
        if m:
            cur = r["cbuffers"].setdefault(m.group(1), {})
            continue
        m = re.match(r";\s+[\w<>, ]+?\s+(\w+)(?:\[[\d\]\[]*)?;\s*; Offset:\s*(\d+)", line)
        if m and cur is not None:
            cur.setdefault(m.group(1), int(m.group(2)))
            continue
        m = re.match(r";\s*(\w+)\s+(cbuffer|sampler|texture|UAV)\s+\S+\s+\S+\s+(\w+)\s+(\S+)\s+\d+\s*$", line)
        if m:
            r["bindings"][m.group(1)] = (m.group(2), m.group(3), m.group(4))
    # handles: %N = createHandle(57, class, rangeId, index, ...)
    handles = {}
    for m in re.finditer(r"(%[\w.]+) = call %dx\.types\.Handle @dx\.op\.createHandle\(i32 57, i8 (\d+), i32 (\d+),", listing):
        handles[m.group(1)] = (int(m.group(2)), int(m.group(3)))
    cb_by_id = {}
    for name, (typ, rid, bind) in r["bindings"].items():
        if typ == "cbuffer":
            cb_by_id[int(rid[2:])] = name
    for m in re.finditer(r"@dx\.op\.cbufferLoadLegacy\.\w+\(i32 59, %dx\.types\.Handle (%[\w.]+), i32 (%?[\w.]+)\)", listing):
        h = handles.get(m.group(1))
        if not h:
            continue
        cb = cb_by_id.get(h[1], "?")
        if m.group(2).startswith("%"):
            r["dynamic"].add(cb)
        else:
            r["reads"].setdefault(cb, set()).add(int(m.group(2)))
    return r


def reflect_spirv(blob):
    """Minimal SPIR-V reader: names, bindings, member offsets."""
    words = struct.unpack("<%dI" % (len(blob) // 4), blob)
    if words[0] != 0x07230203:
        raise ValueError("not SPIR-V")
    names, mnames, deco, moffs, var_type, ptr_to, structs = {}, {}, {}, {}, {}, {}, set()
    used_ids = {}

    def s(ws):
        b = struct.pack("<%dI" % len(ws), *ws)
        return b.split(b"\0")[0].decode("utf-8", "replace")

    i = 5
    while i < len(words):
        op, n = words[i] & 0xFFFF, words[i] >> 16
        a = words[i + 1:i + n]
        if op == 5:
            names[a[0]] = s(a[1:])
        elif op == 6:
            mnames[(a[0], a[1])] = s(a[2:])
        elif op == 71:
            deco.setdefault(a[0], {})[a[1]] = a[2] if len(a) > 2 else 1
        elif op == 72 and a[2] == 35:
            moffs[(a[0], a[1])] = a[3]
        elif op == 32:
            ptr_to[a[0]] = a[2]
        elif op == 30:
            structs.add(a[0])
        elif op == 59:
            var_type[a[1]] = (a[0], a[2])
        elif op in (61, 65, 66):     # OpLoad, OpAccessChain, OpInBoundsAccessChain: base id = a[2]
            used_ids[a[2]] = used_ids.get(a[2], 0) + 1
        i += n
    out = {"vars": {}, "cbuffers": {}}
    for vid, (ptype, storage) in var_type.items():
        name = names.get(vid, "")
        d = deco.get(vid, {})
        if 33 in d or 34 in d:
            out["vars"][name] = {"set": d.get(34, 0), "binding": d.get(33, 0), "used": vid in used_ids}
            st = ptr_to.get(ptype)
            if st in structs:
                mem = {}
                for (t, k), mn in mnames.items():
                    if t == st:
                        mem[mn] = moffs.get((t, k))
                out["cbuffers"][name] = mem
        elif 30 in d:
            out.setdefault("locations", {})[name] = (d[30], storage)
    return out


def validate(job, prep, dxil_listing, spirv_blob):
    """Returns (errors, stats). Errors make the shader 'failed validation'."""
    errs = []
    st = {"float_consts": 0, "float_ok_dxil": 0, "float_ok_spirv": 0, "samplers": 0, "samp_ok_dxil": 0,
          "samp_ok_spirv": 0, "samp_eliminated": 0, "reads_checked": 0, "float_unread": 0}
    fl = [c for c in prep.constants if c["set"] == 2]
    sm = [c for c in prep.constants if c["set"] == 3]
    st["float_consts"], st["samplers"] = len(fl), len(sm)
    ranges = set()
    for c in fl:
        ranges.update(range(c["index"], c["index"] + c["count"]))
    tset = 2 if prep.stage == "vs" else 1
    if job.xbox_vs_inputs is not None:
        have = {(i["usage"], i["index"]) for i in prep.inputs}
        st["vs_inputs_xbox"] = len(job.xbox_vs_inputs)
        st["vs_inputs_source"] = len(prep.inputs)
        for u, i in job.xbox_vs_inputs:
            if (u, i) in have:
                st["vs_inputs_matched"] = st.get("vs_inputs_matched", 0) + 1
            else:
                errs.append("vertex input usage %d index %d is fetched by the Xbox object but not declared by the source" % (u, i))

    if dxil_listing is not None:
        r = reflect_dxil(dxil_listing)
        cb = r["cbuffers"].get("RE_C")
        if "RE_Unmapped" in r["bindings"]:
            bad = sorted(r["reads"].get("RE_Unmapped", []))
            errs.append("DXIL reads RE_Unmapped (uniform not in the Xbox CTAB), byte rows %s" % bad)
        for name, (typ, rid, bind) in r["bindings"].items():
            if "space1" in bind:
                errs.append("DXIL uses %s, a sampler the Xbox CTAB does not list" % name)
        for c in fl:
            if cb is None:
                st["float_ok_dxil"] += 1     # RE_C fully eliminated: nothing can be misplaced
            elif cb.get(c["name"]) == 16 * c["index"]:
                st["float_ok_dxil"] += 1
            else:
                errs.append("DXIL: %s at byte %s, CTAB register c%d" % (c["name"], cb.get(c["name"]), c["index"]))
        reads = r["reads"].get("RE_C", set())
        st["reads_checked"] = len(reads)
        outside = sorted(x for x in reads if x not in ranges)
        if outside:
            errs.append("DXIL reads float registers outside the CTAB: %s" % ", ".join("c%d" % x for x in outside))
        if "RE_C" not in r["dynamic"]:
            st["float_unread"] = sum(1 for c in fl if not any(x in reads for x in range(c["index"], c["index"] + c["count"])))
        for c in sm:
            t = r["bindings"].get(c["name"] + "_t")
            s = r["bindings"].get(c["name"] + "_s")
            if t is None and s is None:
                st["samp_eliminated"] += 1
                st["samp_ok_dxil"] += 1
            elif t and t[2] == "t%d" % c["index"] and (s is None or s[2] == "s%d" % c["index"]):
                st["samp_ok_dxil"] += 1
            else:
                errs.append("DXIL: sampler %s bound %s / %s, CTAB s%d" % (c["name"], t, s, c["index"]))
        for name, (typ, rid, bind) in r["bindings"].items():
            if typ == "cbuffer" and name == "RE_C" and bind != "cb0":
                errs.append("DXIL: RE_C at %s" % bind)
            if typ == "cbuffer" and name == "RE_System" and bind != "cb1":
                errs.append("DXIL: RE_System at %s" % bind)

    if spirv_blob is not None:
        r = reflect_spirv(spirv_blob)
        for name, v in r["vars"].items():
            if v["set"] == 3 and v["used"]:
                errs.append("SPIR-V uses unmapped resource %s" % name)
        v = r["vars"].get("RE_C")
        if v and (v["set"], v["binding"]) != (0, 0 if prep.stage == "vs" else 1):
            errs.append("SPIR-V: RE_C at set %d binding %d" % (v["set"], v["binding"]))
        v = r["vars"].get("RE_System")
        if v and (v["set"], v["binding"]) != (0, 2):
            errs.append("SPIR-V: RE_System at set %d binding %d" % (v["set"], v["binding"]))
        cb = r["cbuffers"].get("RE_C")
        for c in fl:
            if cb is None or cb.get(c["name"]) == 16 * c["index"]:
                st["float_ok_spirv"] += 1
            else:
                errs.append("SPIR-V: %s at byte %s, CTAB register c%d" % (c["name"], cb.get(c["name"]), c["index"]))
        for c in sm:
            t = r["vars"].get(c["name"] + "_t")
            s = r["vars"].get(c["name"] + "_s")
            ok = True
            if t and (t["set"], t["binding"]) != (tset, c["index"]):
                ok = False
            if s and (s["set"], s["binding"]) != (tset, 32 + c["index"]):
                ok = False
            if ok:
                st["samp_ok_spirv"] += 1
            else:
                errs.append("SPIR-V: sampler %s at %s / %s, CTAB s%d" % (c["name"], t, s, c["index"]))
    return errs, st


# -------------------------------------------------------------------------------------------------- container

def build_rwsh(prep, dxil, spirv, flags, source_hash, xbox_hash, noat=None):
    names = bytearray()
    consts = bytearray()
    for c in prep.constants:
        off = len(names)
        names += c["name"].encode("latin-1") + b"\0"
        consts += struct.pack("<IBBBB", off, c["set"], c["index"] & 0xFF, min(c["count"], 255), c["kind"])
    inputs = bytearray()
    for i in prep.inputs:
        inputs += struct.pack("<BBBB", i["usage"], i["index"], i["components"], 0)
    while len(names) % 4:
        names += b"\0"
    hdr = 0x78
    c_off = hdr
    i_off = c_off + len(consts)
    s_off = i_off + len(inputs)
    d_off = (s_off + len(names) + 15) & ~15
    d_len = len(dxil or b"")
    v_off = (d_off + d_len + 15) & ~15
    v_len = len(spirv or b"")
    total = (v_off + v_len + 3) & ~3
    n_off = 0
    if noat is not None:
        flags |= F_NOAT
        n_off = (v_off + v_len + 15) & ~15
        nd_off = (n_off + 20 + 15) & ~15
        nv_off = (nd_off + len(noat[0]) + 15) & ~15
        total = (nv_off + len(noat[1]) + 3) & ~3
    bool_mask = [0] * 8
    int_mask = 0
    for c in prep.constants:
        if c["set"] == 0:
            for k in range(c["index"], c["index"] + c["count"]):
                bool_mask[k >> 5] |= 1 << (k & 31)
        elif c["set"] == 1:
            for k in range(c["index"], c["index"] + c["count"]):
                int_mask |= 1 << k
    h = struct.pack("<IHBBII", 0x48535752, 1, 0 if prep.stage == "vs" else 1, 0, flags, total)
    h += struct.pack("<6I", len(prep.constants), c_off, len(prep.inputs), i_off if prep.inputs else 0, s_off, len(names))
    h += struct.pack("<4I", d_off if dxil else 0, d_len, v_off if spirv else 0, v_len)
    h += struct.pack("<2I", prep.float_reg_count, prep.sampler_mask)
    h += struct.pack("<8I", *bool_mask)
    h += struct.pack("<2I", int_mask, n_off)
    h += struct.pack("<2Q", source_hash, xbox_hash)
    assert len(h) == hdr
    blob = bytearray(total)
    blob[0:hdr] = h
    blob[c_off:c_off + len(consts)] = consts
    blob[i_off:i_off + len(inputs)] = inputs
    blob[s_off:s_off + len(names)] = names
    if dxil:
        blob[d_off:d_off + d_len] = dxil
    if spirv:
        blob[v_off:v_off + v_len] = spirv
    if noat is not None:
        blob[n_off:n_off + 20] = struct.pack("<5I", NOAT_MAGIC, nd_off, len(noat[0]), nv_off, len(noat[1]))
        blob[nd_off:nd_off + len(noat[0])] = noat[0]
        blob[nv_off:nv_off + len(noat[1])] = noat[1]
    return bytes(blob)


def parse_rwsh(blob):
    (magic, ver, stage, _r, flags, total, nconst, c_off, nin, i_off, s_off, s_len, d_off, d_len, v_off, v_len,
     freg, smask) = struct.unpack_from("<IHBBII6I4I2I", blob, 0)
    if magic != 0x48535752 or total != len(blob):
        raise ValueError("bad RWSH")
    consts = []
    for k in range(nconst):
        off, rs, ri, rc, kind = struct.unpack_from("<IBBBB", blob, c_off + 8 * k)
        e = blob.index(b"\0", s_off + off)
        consts.append({"name": blob[s_off + off:e].decode("latin-1"), "set": rs, "index": ri, "count": rc, "kind": kind})
    inputs = [struct.unpack_from("<BBB", blob, i_off + 4 * k) for k in range(nin)]
    noat = None
    if flags & F_NOAT:
        (n_off,) = struct.unpack_from("<I", blob, 0x64)
        magic2, nd_off, nd_len, nv_off, nv_len = struct.unpack_from("<5I", blob, n_off)
        if magic2 != NOAT_MAGIC:
            raise ValueError("bad RWSH no-alpha-test block")
        noat = (blob[nd_off:nd_off + nd_len], blob[nv_off:nv_off + nv_len])
    return {"stage": stage, "flags": flags, "constants": consts, "inputs": inputs, "dxil": blob[d_off:d_off + d_len],
            "spirv": blob[v_off:v_off + v_len], "float_reg_count": freg, "sampler_mask": smask, "noat": noat}


def c_array(symbol, blob, comment):
    n = (len(blob) + 3) // 4
    words = struct.unpack("<%dI" % n, blob + b"\0" * (n * 4 - len(blob)))
    # #pragma once: render_lib.cpp compiles the post-FX users as one unit, several include the same header.
    lines = ["// %s" % comment, "// Generated by port/shaders/tools/build_shaders.py. RWSH container (re_pc_shader_blob.h).",
             "#pragma once", "const unsigned long %s[%d] =" % (symbol, n), "{"]
    for k in range(0, n, 8):
        lines.append("    " + ", ".join("0x%08X" % w for w in words[k:k + 8]) + ",")
    lines.append("};")
    return "\n".join(lines) + "\n"


# ------------------------------------------------------------------------------------------------------- jobs

class Job:
    def __init__(self):
        self.name = ""          # file name, e.g. decalnormal.psh
        self.group = ""         # material | postfx
        self.stage = ""
        self.source = ""
        self.ctab = None
        self.xbox_hash = 0
        self.outputs = []       # container paths
        self.symbol = None      # post-FX C symbol
        self.header = None      # post-FX header file name
        self.extra_flags = 0
        self.xbox_vs_inputs = None   # [(usage, usageIndex)] the shipped object fetches
        self.postfx = None


def make_jobs():
    jobs = []
    doc = json.load(open(CTAB_JSON)) if os.path.exists(CTAB_JSON) else {"objects": {}}
    objs = {k.lower(): v for k, v in doc["objects"].items()}
    for fn in sorted(os.listdir(SRC), key=str.lower):
        if not fn.lower().endswith((".psh", ".vsh")):
            continue
        j = Job()
        j.name, j.group = fn, "material"
        j.stage = "vs" if fn.lower().endswith(".vsh") else "ps"
        j.source = os.path.join(SRC, fn)
        o = objs.get(("debug/%s.o" % fn).lower())
        if o:
            j.ctab = o["constants"]
            j.xbox_hash = int(o["sha1"][:16], 16)
            if j.stage == "vs":
                j.xbox_vs_inputs = [(i["usage"], i["index"]) for i in o["vs_inputs"]]
        j.outputs = [os.path.join(OUT, "data", "render", "shaders", v, fn + ".o") for v in VARIANTS]
        jobs.append(j)
    if os.path.isdir(PFX_SRC):
        for fn in sorted(os.listdir(PFX_SRC)):
            if not fn.lower().endswith((".psh", ".vsh")):
                continue
            stem = fn[:-4]
            hdr = os.path.join(PFX_XBOX, stem + ".h")
            if not os.path.exists(hdr):
                print("post-FX source %s has no Xbox header %s" % (fn, hdr))
                continue
            sym, data = xenos_shader.from_c_array(open(hdr, "r", encoding="latin-1").read())
            xs = xenos_shader.XenosShader(data)
            j = Job()
            j.name, j.group = fn, "postfx"
            j.stage = "vs" if xs.is_vertex else "ps"
            j.source = os.path.join(PFX_SRC, fn)
            j.ctab = [c.as_dict() for c in xs.constants]
            j.xbox_hash = int(hashlib.sha1(data).hexdigest()[:16], 16)
            j.symbol, j.header = sym, stem + ".h"
            if xs.is_vertex:
                j.xbox_vs_inputs = [(u, i) for u, i, _f in xs.vs_inputs]
            j.outputs = [os.path.join(OUT, "postfx", stem + ".rwsh")]
            j.extra_flags = F_UCODE
            dis = xenos_disasm.Disasm(xs)
            dis.run()
            head = open(j.source, "r", encoding="latin-1").read(200)
            j.postfx = {"symbol": sym, "xbox_tfetch": dis.tfetch_count, "xbox_dwords": len(xs.ucode) // 4,
                        "method": "mechanical" if head.startswith("// MECHANICAL TRANSLATION") else "hand-written",
                        "raw_depth_samplers": sorted(c.name for c in xs.constants if c.regset == 3 and
                                                     re.search(r"depth|stencil|sourceSampler", c.name, re.I))}
            jobs.append(j)
    return jobs


def run(cmd):
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return p.returncode, p.stdout.decode("utf-8", "replace")


def first_error(log):
    for line in log.split("\n"):
        if "error" in line.lower():
            return re.sub(r"^.*?[\\/]gen[\\/]", "", line.strip())[:300]
    return (log.strip().split("\n") or [""])[0][:300]


def build_one(job, dxc, force):
    rec = {"name": job.name, "group": job.group, "stage": job.stage, "source": os.path.relpath(job.source, ROOT).replace("\\", "/"),
           "prep": "ok", "dxil": "skipped", "spirv": "skipped", "validation": "skipped", "error": "", "notes": [],
           "outputs": [os.path.relpath(p, ROOT).replace("\\", "/") for p in job.outputs], "cached": False}
    gen = os.path.join(OUT, "gen", job.name + ".hlsl")
    obj = os.path.join(OUT, "obj", job.name)
    try:
        prep = prep_shader.prep(job.source, job.stage, job.ctab)
    except prep_shader.PrepError as e:
        rec["prep"] = "failed"
        rec["error"] = "prep: %s" % e
        return rec
    except Exception as e:  # tool bug: report, do not stop the build
        rec["prep"] = "failed"
        rec["error"] = "prep (internal): %r" % e
        return rec
    rec["notes"] = prep.notes
    rec["unmapped"] = prep.unmapped
    rec["ctab_missing"] = prep.ctab_missing
    rec["sampler_arg_functions"] = prep.sampler_arg_functions
    rec["constants"] = len(prep.constants)
    rec["inputs"] = [(i["usage"], i["index"], i["components"]) for i in prep.inputs]
    rec["has_xbox_ctab"] = job.ctab is not None
    if job.postfx:
        rec["postfx"] = dict(job.postfx)
        body = prep.hlsl[prep.hlsl.index("RE_BIND_C"):]
        rec["postfx"]["pc_fetch"] = len(re.findall(r"RE_SAMPLE\(|re_tex\w+\(|re_tfetch2D_ofs\(|\.Sample\w*\(", body))
        if rec["postfx"]["pc_fetch"] != job.postfx["xbox_tfetch"]:
            rec["notes"] = rec["notes"] + ["texture fetch count differs from the microcode: %d vs %d" % (rec["postfx"]["pc_fetch"], job.postfx["xbox_tfetch"])]
    prelude = open(os.path.join(INCLUDE, "re_prelude.hlsl"), "rb").read()
    common = ["-E", "main", "-HV", "2018", "-O3", "-Wno-conversion", "-Wno-parentheses-equality", "-I", INCLUDE]
    # Material shaders (compiled from the game's HLSL): the Xbox compiler's sqrt / rsqrt / log / pow / normalize
    # (re_prelude.hlsl "Xbox math"; NaN-free like the console). The post-FX programs carry their own microcode guards.
    if not job.postfx:
        common = common[:-2] + ["-D", "RE_XBOX_MATH"] + common[-2:]
    # DXIL of the post-FX programs with IEEE strictness: dxc marks float math "fast" by default, which lets it fold
    # the Xenos 0 * inf = 0 guards the programs need (docs/postfx_verification.md). SPIR-V float math is not
    # fast-math unless decorated, and Vulkan 1.1 rejects the capability -Gis adds there.
    dxil_extra = ["-Gis"] if job.postfx else []
    profile = "%s_6_0" % job.stage
    key = hashlib.sha256(prep.hlsl.encode("utf-8") + prelude + repr((dxil_extra + common[:-1], profile, TOOL_VERSION, job.xbox_hash,
                                                                     prep.constants, prep.inputs)).encode()).hexdigest()
    rec["key"] = key
    source_hash = int(key[:16], 16)
    cache = obj + ".json"
    if not force and os.path.exists(cache):
        try:
            old = json.load(open(cache))
            if old.get("key") == key and all(os.path.exists(os.path.join(ROOT, p)) for p in old.get("outputs", [])) \
                    and old.get("outputs") == rec["outputs"]:
                old["cached"] = True
                return old
        except Exception:
            pass
    os.makedirs(os.path.dirname(gen), exist_ok=True)
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    with open(gen, "w", newline="\n") as f:
        f.write(prep.hlsl)

    dxil = spirv = listing = None
    log = []
    rc, out = run([dxc, "-T", profile] + dxil_extra + common + ["-Fo", obj + ".dxil", "-Fc", obj + ".dxil.txt", gen])
    log.append("==== DXIL ====\n" + out)
    if rc == 0 and os.path.exists(obj + ".dxil"):
        dxil = open(obj + ".dxil", "rb").read()
        listing = open(obj + ".dxil.txt", "r", encoding="utf-8", errors="replace").read()
        rec["dxil"] = "ok"
    else:
        rec["dxil"] = "failed"
        rec["error"] = "DXIL: " + first_error(out)
    rc, out = run([dxc, "-T", profile] + common + ["-spirv", "-fspv-target-env=vulkan1.1", "-D", "RE_SPIRV",
                                                    "-Fo", obj + ".spv", gen])
    log.append("==== SPIR-V ====\n" + out)
    if rc == 0 and os.path.exists(obj + ".spv"):
        spirv = open(obj + ".spv", "rb").read()
        rec["spirv"] = "ok"
    else:
        rec["spirv"] = "failed"
        if not rec["error"]:
            rec["error"] = "SPIR-V: " + first_error(out)
    # Material pixel shaders: the variant for draws with the alpha test off (no SV_Coverage, no discard: early Z).
    noat = None
    noat_listing = None
    if job.stage == "ps" and prep.has_alpha_test and not job.postfx and dxil and spirv:
        nd = ns = None
        rc, out = run([dxc, "-T", profile] + dxil_extra + common + ["-D", "RE_NO_ALPHA_TEST", "-Fo", obj + ".noat.dxil",
                                                                    "-Fc", obj + ".noat.dxil.txt", gen])
        log.append("==== DXIL (no alpha test) ====\n" + out)
        if rc == 0 and os.path.exists(obj + ".noat.dxil"):
            nd = open(obj + ".noat.dxil", "rb").read()
            noat_listing = open(obj + ".noat.dxil.txt", "r", encoding="utf-8", errors="replace").read()
        rc, out = run([dxc, "-T", profile] + common + ["-spirv", "-fspv-target-env=vulkan1.1", "-D", "RE_SPIRV", "-D",
                                                        "RE_NO_ALPHA_TEST", "-Fo", obj + ".noat.spv", gen])
        log.append("==== SPIR-V (no alpha test) ====\n" + out)
        if rc == 0 and os.path.exists(obj + ".noat.spv"):
            ns = open(obj + ".noat.spv", "rb").read()
        if nd and ns:
            noat = (nd, ns)
        else:
            rec["dxil"] = "failed"
            rec["error"] = "no-alpha-test variant: " + first_error(out)
    with open(obj + ".log", "w", newline="\n", encoding="utf-8") as f:
        f.write("\n".join(log))

    if dxil or spirv:
        try:
            errs, st = validate(job, prep, listing, spirv)
        except Exception as e:
            errs, st = ["validation (internal): %r" % e], {}
        if noat is not None:
            try:
                errs2, _st2 = validate(job, prep, noat_listing, noat[1])
            except Exception as e:
                errs2 = ["validation (internal): %r" % e]
            errs = errs + ["no-alpha-test variant: " + e for e in errs2]
        rec["validation"] = "ok" if not errs else "failed"
        rec["validation_errors"] = errs
        rec["stats"] = st
        if errs and not rec["error"]:
            rec["error"] = "validation: " + errs[0]
    if dxil and spirv and rec["validation"] == "ok":
        flags = F_DXIL | F_SPIRV | job.extra_flags
        if job.stage == "vs":
            flags |= F_FETCH
        if prep.has_alpha_test:
            flags |= F_ALPHA
        blob = build_rwsh(prep, dxil, spirv, flags, source_hash, job.xbox_hash, noat)
        back = parse_rwsh(blob)
        assert back["dxil"] == dxil and back["spirv"] == spirv and len(back["constants"]) == len(prep.constants)
        assert back["noat"] == noat
        for p in job.outputs:
            os.makedirs(os.path.dirname(p), exist_ok=True)
            with open(p, "wb") as f:
                f.write(blob)
        if job.symbol:
            with open(os.path.join(OUT, "postfx", job.header), "w", newline="\n") as f:
                f.write(c_array(job.symbol, blob, "%s: re-authored from the Xbox 360 microcode array (source %s)" % (job.symbol, job.name)))
        rec["container_size"] = len(blob)
        rec["container_sha1"] = hashlib.sha1(blob).hexdigest()
        rec["dxil_size"], rec["spirv_size"] = len(dxil), len(spirv)
        if noat is not None:
            rec["noat_dxil_size"], rec["noat_spirv_size"] = len(noat[0]), len(noat[1])
        rec["float_reg_count"], rec["sampler_mask"] = prep.float_reg_count, prep.sampler_mask
    else:
        rec["outputs_written"] = False
        for p in job.outputs:
            if os.path.exists(p):
                os.remove(p)
    with open(cache, "w", newline="\n") as f:
        json.dump(rec, f, indent=1, sort_keys=True)
    return rec


def check_containers(recs):
    """--check: re-read every container and verify it against the manifest and the binding plan (no dxc)."""
    bad = 0
    for r in recs:
        for p in r.get("outputs", []):
            full = os.path.join(ROOT, p)
            if r.get("container_sha1") is None:
                continue
            blob = open(full, "rb").read()
            if hashlib.sha1(blob).hexdigest() != r["container_sha1"]:
                print("hash mismatch: %s" % p)
                bad += 1
                continue
            c = parse_rwsh(blob)
            sp = reflect_spirv(c["spirv"])
            tset = 2 if c["stage"] == 0 else 1
            for k in c["constants"]:
                if k["set"] == 3:
                    for suffix, base in (("_t", 0), ("_s", 32)):
                        v = sp["vars"].get(k["name"] + suffix)
                        if v and (v["set"], v["binding"]) != (tset, base + k["index"]):
                            print("binding mismatch: %s %s" % (p, k["name"]))
                            bad += 1
                elif k["set"] == 2:
                    cb = sp["cbuffers"].get("RE_C")
                    if cb is not None and cb.get(k["name"]) != 16 * k["index"]:
                        print("offset mismatch: %s %s" % (p, k["name"]))
                        bad += 1
    print("check: %d problems" % bad)
    return bad


def write_status(recs, elapsed, dxc_version):
    def cnt(group, f):
        return sum(1 for r in recs if r["group"] == group and f(r))
    L = ["# Shader build status", "",
         "Generated by `port/shaders/tools/build_shaders.py` (%s). dxc: %s." % (time.strftime("%Y-%m-%d"), dxc_version), ""]
    L.append("| Group | Shaders | Prep OK | DXIL OK | SPIR-V OK | Validation OK | Containers written |")
    L.append("|---|---|---|---|---|---|---|")
    for g in ("material", "postfx"):
        n = cnt(g, lambda r: True)
        L.append("| %s | %d | %d | %d | %d | %d | %d |" % (
            g, n, cnt(g, lambda r: r["prep"] == "ok"), cnt(g, lambda r: r["dxil"] == "ok"),
            cnt(g, lambda r: r["spirv"] == "ok"), cnt(g, lambda r: r["validation"] == "ok"),
            cnt(g, lambda r: r.get("container_sha1") is not None)))
    L.append("")
    keys = ["float_consts", "float_ok_dxil", "float_ok_spirv", "samplers", "samp_ok_dxil", "samp_ok_spirv",
            "samp_eliminated", "reads_checked", "float_unread", "vs_inputs_xbox", "vs_inputs_source", "vs_inputs_matched"]
    tot = {k: sum(r.get("stats", {}).get(k, 0) for r in recs) for k in keys}
    L.append("## Validation totals (compiled shaders)\n")
    L.append("- float constants in the Xbox CTABs: %d; at the CTAB register in DXIL: %d; in SPIR-V: %d" % (tot["float_consts"], tot["float_ok_dxil"], tot["float_ok_spirv"]))
    L.append("- samplers in the Xbox CTABs: %d; at the CTAB slot in DXIL: %d (of which %d were eliminated by dxc and have no binding); in SPIR-V: %d" % (tot["samplers"], tot["samp_ok_dxil"], tot["samp_eliminated"], tot["samp_ok_spirv"]))
    L.append("- static float-register reads found in DXIL and checked to lie inside a CTAB range: %d" % tot["reads_checked"])
    L.append("- CTAB float constants that the dxc build never reads (kept in the table, harmless upload): %d" % tot["float_unread"])
    L.append("- vertex inputs fetched by the Xbox objects: %d; found in the source input struct with the same usage and index: %d (the PC input table has %d entries: it also keeps inputs the Xbox compiler dropped as unused)" % (tot["vs_inputs_xbox"], tot["vs_inputs_matched"], tot["vs_inputs_source"]))
    L.append("")
    L.append("Checks per shader: every CTAB float constant sits at byte `16 * register` of `RE_C` (DXIL listing and SPIR-V `Offset` decorations); every CTAB sampler `x` has `x_t` at `tN` and `x_s` at `sN` (Vulkan: set 1 PS / set 2 VS, bindings N and 32 + N); `RE_C` is b0 and `RE_System` b1 (Vulkan set 0 bindings 0 VS / 1 PS / 2); no compiled code reads a uniform or sampler the CTAB lacks; no static `cbufferLoadLegacy` index falls outside the CTAB ranges.")
    L.append("")
    failed = [r for r in recs if r.get("container_sha1") is None]
    L.append("## Failures (%d)\n" % len(failed))
    if failed:
        L.append("| Shader | Stage | Prep | DXIL | SPIR-V | Validation | First error |")
        L.append("|---|---|---|---|---|---|---|")
        for r in failed:
            L.append("| %s | %s | %s | %s | %s | %s | %s |" % (r["name"], r["stage"], r["prep"], r["dxil"], r["spirv"],
                                                             r["validation"], r["error"].replace("|", "\\|")))
    else:
        L.append("none")
    L.append("")
    pfx = [r for r in recs if r.get("postfx")]
    if pfx:
        verified = {}
        try:
            import postfx_verify
            for name in postfx_verify.REFS:
                worst, _ = postfx_verify.verify(name)
                verified[name] = worst
        except Exception as e:  # report, do not fail the build
            L.append("postfx_verify failed: %r\n" % e)
        gpu = {}
        for backend in ("d3d12", "vulkan"):
            path = os.path.join(SHADERS, "postfx", "gpu_verify_%s.tsv" % backend)
            if os.path.exists(path):
                for line in open(path):
                    if line.startswith("#") or not line.strip():
                        continue
                    nm, n, bad, worst = line.rstrip("\n").split("\t")
                    gpu.setdefault(nm, {})[backend] = "OK" if int(bad) <= 0.01 * int(n) else "MISMATCH (%s px)" % bad
        L.append("## Post-FX programs (re-authored from the Xbox microcode arrays)\n")
        L.append("`hand-written`: readable HLSL in `port/shaders/postfx/src`. `mechanical`: per-instruction translation by `tools/ucode_to_hlsl.py` (one statement group per microcode instruction), to be replaced by hand-written HLSL later. Numeric check = `tools/postfx_verify.py`: the hand-written formula against a microcode interpreter on 200 random inputs (max abs error). Nothing here has been compared with an Xbox capture yet.\n")
        L.append("| Program | Symbol | Stage | Method | Microcode dwords | tfetch Xbox / PC | Numeric check | GPU check D3D12 / Vulkan | Build | Samplers read as raw bytes on Xbox |")
        L.append("|---|---|---|---|---|---|---|---|---|---|")
        for r in pfx:
            q = r["postfx"]
            stem = r["name"][:-4]
            if stem in verified:
                chk = "OK (%.1g)" % verified[stem] if verified[stem] < 1e-4 else "MISMATCH (%.3g)" % verified[stem]
            elif q["method"] == "mechanical":
                chk = "not run (translation is per instruction)"
            elif q["method"] == "hand-written" and r["stage"] == "ps":
                chk = "GPU check only"
            else:
                chk = "none (3-line vertex shader)"
            g = gpu.get(stem, {})
            gchk = "%s / %s" % (g.get("d3d12", "not run"), g.get("vulkan", "not run")) if r["stage"] == "ps" else ""
            L.append("| %s | %s | %s | %s | %d | %d / %d | %s | %s | %s | %s |" % (
                r["name"], q["symbol"], r["stage"], q["method"], q["xbox_dwords"], q["xbox_tfetch"], q["pc_fetch"], chk, gchk,
                "ok" if r.get("container_sha1") else "FAILED", ", ".join(q["raw_depth_samplers"])))
        L.append("")
        L.append("Depth note: on Xbox several of these programs sample depth / stencil / shadow surfaces as 8-bit colour channels and rebuild the 24-bit value themselves (weights 255/2^8, 255/2^16, 255/2^24). The programs keep that arithmetic; the PC binds those textures in the Xbox byte layout (re_pc's DEPTHBYTES_PS copy of a depth / stencil surface: x = bits 8-15, y = bits 0-7, z = stencil, w = bits 16-23), which the GPU check uses.")
        L.append("")
    L.append("## All shaders\n")
    L.append("| Shader | Group | Stage | DXIL | SPIR-V | Validation | Consts | Inputs | Bytes | Notes |")
    L.append("|---|---|---|---|---|---|---|---|---|---|")
    for r in recs:
        L.append("| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s |" % (
            r["name"], r["group"], r["stage"], r["dxil"], r["spirv"], r["validation"], r.get("constants", ""),
            len(r.get("inputs", [])) or "", r.get("container_size", ""), "; ".join(r.get("notes", []))))
    L.append("")
    os.makedirs(os.path.dirname(STATUS_MD), exist_ok=True)
    with open(STATUS_MD, "w", newline="\n", encoding="utf-8") as f:
        f.write("\n".join(L))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-j", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--only", help="fnmatch pattern on the shader file name")
    ap.add_argument("--check", action="store_true", help="verify existing containers against manifest.json")
    args = ap.parse_args()
    man_path = os.path.join(OUT, "manifest.json")
    if args.check:
        sys.exit(1 if check_containers(json.load(open(man_path))["shaders"]) else 0)
    dxc = find_dxc()
    _, ver = run([dxc, "--version"])
    jobs = make_jobs()
    if args.only:
        jobs = [j for j in jobs if fnmatch.fnmatch(j.name.lower(), args.only.lower())]
    t0 = time.time()
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.j) as ex:
        recs = list(ex.map(lambda j: build_one(j, dxc, args.force), jobs))
    el = time.time() - t0
    ok = sum(1 for r in recs if r.get("container_sha1"))
    cached = sum(1 for r in recs if r.get("cached"))
    print("%d shaders: %d built OK (%d from cache), %d failed, %.1f s" % (len(recs), ok, cached, len(recs) - ok, el))
    for r in recs:
        if not r.get("container_sha1"):
            print("  FAIL %-36s %s" % (r["name"], r["error"][:200]))
    if not args.only:
        os.makedirs(OUT, exist_ok=True)
        with open(man_path, "w", newline="\n") as f:
            json.dump({"tool_version": TOOL_VERSION, "dxc": ver.strip(), "shaders": [
                {k: v for k, v in r.items() if k != "cached"} for r in recs]}, f, indent=1, sort_keys=True)
        write_status(recs, el, ver.strip())
    sys.exit(0 if ok == len(recs) else 1)


if __name__ == "__main__":
    main()
