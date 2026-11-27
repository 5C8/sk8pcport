#!/usr/bin/env python3
"""prep_shader.py: turn a D3D9 / Xbox 360 style HLSL shader into HLSL that dxc compiles to DXIL and SPIR-V.

Design: docs/design_render_pc.md section 5.2 - 5.5.

What it does to a source (after resolving #include / #if itself and stripping comments):
  * global float uniforms -> `cbuffer RE_C : register(b0)` with `packoffset(cN)` taken from the CTAB of the
    shipped Xbox object (register map). Uniforms the CTAB does not list go to `cbuffer RE_Unmapped : register(b2)`;
    the build fails validation if compiled code reads that buffer.
  * `sampler x;` -> `Texture2D x_t : register(tN); SamplerState x_s : register(sN);` (N from the CTAB; kind from
    the CTAB type). Samplers the CTAB does not list are bound in register space 1 (validation error if used).
  * tex2D / tex2Dlod / tex2Dbias / tex2Dproj / texCUBE / tex3D ... -> methods on the pair.
  * functions taking a `sampler` parameter get two parameters (texture, sampler state); call sites are rewritten.
  * `asm { tfetch2D ... }` and `asm { getCompTexLOD2D ... }` blocks -> HLSL statements.
  * the entry point is renamed and wrapped:
      VS: inputs arrive as raw `uint4` per element and are decoded with re_decode(raw, fetchCode[i]) (universal
          fetch, design 2.3 / 5.5); outputs go to the canonical interpolant block RE_INTERP; clip xy gets the
          ndc scale / offset.
      PS: inputs come from RE_INTERP; the result goes through the alpha test.
    Every VS writes and every PS reads the same RE_INTERP layout, so any VS links with any PS (the D3D9 rule
    "link by semantic") on both D3D12 and Vulkan.
  * rewrite rules from port/shaders/patches/rewrite_rules.json are applied to the preprocessed text
    (the sources under source/ are never edited).

Library use: prep(path, stage, ctab_constants) -> PrepResult.   CLI: prep_shader.py <source> [-o out.hlsl]
"""
import fnmatch
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
PATCH_RULES = os.path.join(ROOT, "port", "shaders", "patches", "rewrite_rules.json")
PRELUDE = os.path.join(ROOT, "port", "shaders", "include", "re_prelude.hlsl")

USAGE = {"POSITION": 0, "BLENDWEIGHT": 1, "BLENDINDICES": 2, "NORMAL": 3, "PSIZE": 4, "TEXCOORD": 5, "TANGENT": 6,
         "BINORMAL": 7, "TESSFACTOR": 8, "POSITIONT": 9, "COLOR": 10, "FOG": 11, "DEPTH": 12, "SAMPLE": 13}

# canonical interpolants: field name, semantic, Vulkan location
INTERP = [("t%d" % i, "TEXCOORD%d" % i, i) for i in range(9)] + [("c0", "COLOR0", 9), ("c1", "COLOR1", 10)]
INTERP_BY_SEM = {(5, i): "t%d" % i for i in range(9)}
INTERP_BY_SEM[(10, 0)] = "c0"
INTERP_BY_SEM[(10, 1)] = "c1"

SAMPLER_TYPES = {"sampler": None, "sampler2D": "2D", "sampler3D": "3D", "samplerCUBE": "CUBE", "sampler1D": "2D"}
TEX_TYPE = {"2D": "Texture2D<float4>", "3D": "Texture3D<float4>", "CUBE": "TextureCube<float4>"}
KIND_ID = {"2D": 0, "3D": 1, "CUBE": 2}
MODIFIERS = {"static", "const", "uniform", "extern", "shared", "volatile", "row_major", "column_major", "inline"}
VEC_WIDTH = {"float": 1, "half": 1, "double": 1, "int": 1, "uint": 1, "bool": 1}
for _b in ("float", "half", "int", "uint", "bool", "double"):
    for _n in (1, 2, 3, 4):
        VEC_WIDTH["%s%d" % (_b, _n)] = _n


class PrepError(Exception):
    pass


class PrepResult:
    def __init__(self):
        self.hlsl = ""
        self.stage = ""
        self.constants = []     # dicts: name, set (0 bool,1 int,2 float,3 sampler), index, count, kind
        self.inputs = []        # dicts: usage, index, components, name
        self.float_reg_count = 0
        self.sampler_mask = 0
        self.notes = []
        self.sampler_arg_functions = []   # functions that take sampler parameters (open question 4)
        self.unmapped = []      # uniforms / samplers in the source that the CTAB does not list
        self.ctab_missing = []  # CTAB names with no declaration in the source
        self.has_alpha_test = False
        self.writes_depth = False
        self.includes = []


# ------------------------------------------------------------------------------------------------ preprocessing

def strip_comments(text):
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c == '"':
            j = text.find('"', i + 1)
            j = n if j < 0 else j + 1
            out.append(text[i:j])
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            seg = text[i:(n if j < 0 else j + 2)]
            out.append("\n" * seg.count("\n") or " ")
            i = n if j < 0 else j + 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


def _eval_if(expr, defines):
    e = re.sub(r"defined\s*\(\s*(\w+)\s*\)|defined\s+(\w+)",
               lambda m: "1" if (m.group(1) or m.group(2)) in defines else "0", expr)
    e = re.sub(r"\b([A-Za-z_]\w*)\b", lambda m: str(defines.get(m.group(1)) or 0) if not m.group(1).isdigit() else m.group(1), e)
    e = e.replace("&&", " and ").replace("||", " or ").replace("!", " not ").replace(" not =", "!=")
    try:
        return bool(eval(e, {"__builtins__": {}}, {}))
    except Exception:
        raise PrepError("cannot evaluate #if %s" % expr)


def preprocess(path, defines=None, includes=None, _depth=0):
    """Resolve #include and conditionals; keep value #defines as lines for dxc. Returns text."""
    if defines is None:
        defines = {}
    if includes is None:
        includes = []
    if _depth > 16:
        raise PrepError("include depth")
    with open(path, "r", encoding="latin-1") as f:
        text = strip_comments(f.read().replace("\r\n", "\n"))
    out = []
    stack = []  # (active_before, taken, active)
    active = True
    for line in text.split("\n"):
        m = re.match(r"\s*#\s*(\w+)\s*(.*)$", line)
        if not m:
            if active:
                out.append(line)
            continue
        d, rest = m.group(1), m.group(2).strip()
        if d in ("ifdef", "ifndef", "if"):
            if d == "ifdef":
                cond = rest.split()[0] in defines
            elif d == "ifndef":
                cond = rest.split()[0] not in defines
            else:
                cond = _eval_if(rest, defines) if active else False
            stack.append((active, cond))
            active = active and cond
        elif d == "elif":
            was, taken = stack[-1]
            cond = (not taken) and _eval_if(rest, defines)
            stack[-1] = (was, taken or cond)
            active = was and cond
        elif d == "else":
            was, taken = stack[-1]
            stack[-1] = (was, True)
            active = was and not taken
        elif d == "endif":
            was, _ = stack.pop()
            active = was
        elif not active:
            continue
        elif d == "include":
            name = rest.strip('"<> ')
            inc = os.path.join(os.path.dirname(path), name)
            if not os.path.exists(inc):
                raise PrepError("include not found: %s" % name)
            includes.append(os.path.normpath(inc))
            out.append(preprocess(inc, defines, includes, _depth + 1))
        elif d == "define":
            mm = re.match(r"(\w+)(\(.*?\))?\s*(.*)$", rest)
            name, args, val = mm.group(1), mm.group(2), mm.group(3).strip()
            defines[name] = val if (val and not args) else 1
            if val or args:
                out.append("#define %s%s %s" % (name, args or "", val))
        elif d == "undef":
            defines.pop(rest.split()[0], None)
            out.append("#undef %s" % rest.split()[0])
        elif d in ("pragma", "line", "error"):
            pass
        else:
            raise PrepError("unknown directive #%s" % d)
    return "\n".join(out)


# ---------------------------------------------------------------------------------------------- top-level split

def split_toplevel(text):
    """Split into items: ('pp', text) | ('struct', text) | ('func', header, body) | ('decl', text)."""
    items = []
    i, n = 0, len(text)
    while i < n:
        while i < n and text[i].isspace():
            i += 1
        if i >= n:
            break
        if text[i] == "#":
            j = text.find("\n", i)
            j = n if j < 0 else j
            items.append(("pp", text[i:j]))
            i = j
            continue
        if text[i] == ";":
            i += 1
            continue
        start = i
        depth = 0
        first_brace = -1
        angle = 0
        while i < n:
            c = text[i]
            if c in "({[":
                if c == "{" and depth == 0 and first_brace < 0:
                    first_brace = i
                depth += 1
            elif c in ")}]":
                depth -= 1
                if c == "}" and depth == 0:
                    head = text[start:first_brace]
                    hs = head.strip()
                    if "(" in head and not re.match(r"(struct|sampler\w*|texture)\b", hs) and "=" not in _strip_parens(head):
                        items.append(("func", head, text[first_brace:i + 1]))
                        i += 1
                        break
            elif c == ";" and depth == 0:
                seg = text[start:i + 1]
                items.append(("struct" if re.match(r"\s*struct\b", seg) else "decl", seg))
                i += 1
                break
            i += 1
        else:
            rest = text[start:].strip()
            if rest:
                raise PrepError("unterminated top-level item: %r" % rest[:80])
    return items


def _strip_parens(s):
    out, d = [], 0
    for c in s:
        if c == "(":
            d += 1
        elif c == ")":
            d -= 1
        elif d == 0:
            out.append(c)
    return "".join(out)


def split_args(s):
    args, d, cur = [], 0, []
    for c in s:
        if c in "([{":
            d += 1
        elif c in ")]}":
            d -= 1
        if c == "," and d == 0:
            args.append("".join(cur))
            cur = []
        else:
            cur.append(c)
    args.append("".join(cur))
    return args


def find_close(text, i):
    """text[i] is '('; return index of the matching ')'."""
    d = 0
    for j in range(i, len(text)):
        if text[j] == "(":
            d += 1
        elif text[j] == ")":
            d -= 1
            if d == 0:
                return j
    raise PrepError("unbalanced parentheses")


def parse_semantic(sem):
    m = re.match(r"([A-Za-z_]+?)(\d*)$", sem.strip())
    name = m.group(1).upper()
    return name, int(m.group(2) or 0)


# ------------------------------------------------------------------------------------------------------ parsing

class Struct:
    def __init__(self, name):
        self.name = name
        self.fields = []  # (type, name, semantic or None)


def parse_struct(text):
    m = re.match(r"\s*struct\s+(\w+)\s*\{(.*)\}\s*(\w*)\s*;\s*$", text, re.S)
    if not m:
        raise PrepError("cannot parse struct: %r" % text[:60])
    st = Struct(m.group(1))
    for decl in m.group(2).split(";"):
        decl = decl.strip()
        if not decl:
            continue
        mm = re.match(r"((?:(?:linear|centroid|nointerpolation|noperspective|sample|const)\s+)*)(\w+)\s+(.*)$", decl, re.S)
        typ = mm.group(2)
        for d in split_args(mm.group(3)):
            dm = re.match(r"\s*(\w+)\s*(\[[^\]]*\])?\s*(?::\s*(\w+))?\s*$", d)
            if not dm:
                raise PrepError("cannot parse struct field %r in %s" % (d, st.name))
            st.fields.append((typ + (dm.group(2) or ""), dm.group(1), dm.group(3)))
    return st


def emit_struct(st):
    return "struct %s\n{\n%s};\n" % (st.name, "".join("    %s %s;\n" % (_decl(t, n)) for t, n, _s in st.fields))


def _decl(t, n):
    m = re.match(r"(\w+)(\[.*\])$", t)
    return (m.group(1), n + m.group(2)) if m else (t, n)


class Global:
    def __init__(self):
        self.mods = []
        self.type = ""
        self.name = ""
        self.dims = ""
        self.register = None
        self.init = None


def parse_decl(text):
    """Global declaration -> list of Global, or None when the item is dropped (texture objects)."""
    t = text.strip().rstrip(";").strip()
    if re.match(r"texture\w*\s", t):
        return None
    t = re.sub(r"<[^<>;]*>", " ", t)          # effect annotations
    toks = t.split(None, 1)
    mods = []
    while toks and toks[0] in MODIFIERS:
        mods.append(toks[0])
        toks = toks[1].split(None, 1)
    if len(toks) < 2:
        raise PrepError("cannot parse declaration %r" % text[:80])
    typ, rest = toks
    out = []
    for d in split_args(rest):
        init = None
        # initializer at depth 0
        depth, k = 0, -1
        for idx, c in enumerate(d):
            if c in "([{":
                depth += 1
            elif c in ")]}":
                depth -= 1
            elif c == "=" and depth == 0:
                k = idx
                break
        if k >= 0:
            init = d[k + 1:].strip()
            d = d[:k]
        m = re.match(r"\s*(\w+)\s*((?:\[[^\]]*\]\s*)*)(?::\s*(register\s*\(\s*\w+\s*\)|\w+))?\s*$", d, re.S)
        if not m:
            raise PrepError("cannot parse declarator %r" % d[:80])
        g = Global()
        g.mods, g.type, g.name, g.dims, g.init = list(mods), typ, m.group(1), (m.group(2) or "").strip(), init
        if m.group(3) and m.group(3).startswith("register"):
            g.register = re.search(r"\(\s*(\w+)\s*\)", m.group(3)).group(1)
        if init is not None and re.match(r"sampler_state\b", init):
            g.init = None
        out.append(g)
    return out


class Func:
    def __init__(self, header, body):
        m = re.match(r"\s*(?P<ret>[\w\s]+?)\s+(?P<name>\w+)\s*\(", header, re.S)
        if not m:
            raise PrepError("cannot parse function header %r" % header[:80])
        self.ret = " ".join(m.group("ret").split())
        self.name = m.group("name")
        op = m.end() - 1
        cl = find_close(header, op)
        self.params_text = header[op + 1:cl]
        tail = header[cl + 1:].strip()
        self.ret_sem = tail.lstrip(":").strip() if tail.startswith(":") else None
        self.body = body
        self.params = []   # dict: mods, type, name, sem, default
        if self.params_text.strip() and self.params_text.strip() != "void":
            for p in split_args(self.params_text):
                pm = re.match(r"\s*((?:(?:in|out|inout|uniform|const)\s+)*)(\w+)\s+(\w+)\s*((?:\[[^\]]*\])*)\s*(?::\s*(\w+))?\s*(?:=\s*(.*))?$", p, re.S)
                if not pm:
                    raise PrepError("cannot parse parameter %r of %s" % (p, self.name))
                self.params.append({"mods": pm.group(1).strip(), "type": pm.group(2), "name": pm.group(3),
                                    "dims": pm.group(4) or "", "sem": pm.group(5), "default": pm.group(6)})

    def header(self, name=None):
        ps = []
        for p in self.params:
            if p["type"] in SAMPLER_TYPES:
                kind = p.get("kind") or "2D"
                ps.append("%s %s_t, SamplerState %s_s" % (TEX_TYPE[kind], p["name"], p["name"]))
            else:
                s = ("%s %s %s%s" % (p["mods"], p["type"], p["name"], p["dims"])).strip()
                if p["default"]:
                    s += " = " + p["default"]
                ps.append(s)
        return "%s %s(%s)" % (self.ret, name or self.name, ", ".join(ps))


# ---------------------------------------------------------------------------------------------- body rewriting

TEX_INTRINSICS = ("tex2Dlod", "tex2Dbias", "tex2Dproj", "tex2Dgrad", "tex2D", "texCUBElod", "texCUBEbias",
                  "texCUBE", "tex3Dlod", "tex3D", "tex1D")
_TEX_RE = re.compile(r"\b(%s)\s*\(" % "|".join(TEX_INTRINSICS))


def rewrite_tex(body, stage, where):
    matches = list(_TEX_RE.finditer(body))
    for m in reversed(matches):
        op = m.end() - 1
        cl = find_close(body, op)
        args = [a.strip() for a in split_args(body[op + 1:cl])]
        s = args[0]
        while s.startswith("(") and s.endswith(")"):
            s = s[1:-1].strip()
        if not re.match(r"[A-Za-z_]\w*$", s):
            raise PrepError("%s: first argument of %s is not a sampler name: %r" % (where, m.group(1), args[0]))
        fn = m.group(1)
        t, ss = s + "_t", s + "_s"
        a = args[1:]
        if fn in ("tex2D", "tex1D"):
            if len(a) == 1:
                r = "RE_SAMPLE(%s, %s, (%s).xy)" % (t, ss, a[0])
            elif len(a) == 3:
                r = "%s.SampleGrad(%s, (%s).xy, (%s).xy, (%s).xy)" % (t, ss, a[0], a[1], a[2])
            else:
                raise PrepError("%s: %s with %d arguments" % (where, fn, len(args)))
        elif fn == "tex2Dgrad":
            r = "%s.SampleGrad(%s, (%s).xy, (%s).xy, (%s).xy)" % (t, ss, a[0], a[1], a[2])
        elif fn in ("texCUBE", "tex3D"):
            if len(a) == 1:
                r = "RE_SAMPLE(%s, %s, (%s).xyz)" % (t, ss, a[0])
            else:
                r = "%s.SampleGrad(%s, (%s).xyz, (%s).xyz, (%s).xyz)" % (t, ss, a[0], a[1], a[2])
        elif fn == "tex2Dlod":
            r = "re_tex2Dlod(%s, %s, %s)" % (t, ss, a[0])
        elif fn == "tex2Dbias":
            r = "re_tex2Dbias(%s, %s, %s)" % (t, ss, a[0])
        elif fn == "tex2Dproj":
            r = "re_tex2Dproj(%s, %s, %s)" % (t, ss, a[0])
        elif fn in ("texCUBElod", "tex3Dlod"):
            r = "re_tex3lod(%s, %s, %s)" % (t, ss, a[0])
        elif fn == "texCUBEbias":
            r = "re_tex3bias(%s, %s, %s)" % (t, ss, a[0])
        else:
            raise PrepError("unhandled intrinsic " + fn)
        body = body[:m.start()] + r + body[cl + 1:]
    return body


_ASM_RE = re.compile(r"\basm\s*\{(.*?)\}\s*;?", re.S)


def rewrite_asm(body, where, notes):
    def one(m):
        out = []
        for line in m.group(1).split("\n"):
            line = line.strip().rstrip(";").strip()
            if not line:
                continue
            op, _, rest = line.partition(" ")
            ops = [x.strip() for x in split_args(rest)]
            pos = [x for x in ops if "=" not in x]
            opts = {}
            for x in ops:
                if "=" in x:
                    k, v = x.split("=", 1)
                    opts[k.strip().lower()] = v.strip()
            if op == "tfetch2D":
                dst, uv, s = pos[0], pos[1], pos[2]
                ox, oy = opts.pop("offsetx", None), opts.pop("offsety", None)
                opts.pop("fetchvalidonly", None)   # only suppresses fetches in killed pixels
                if opts:
                    raise PrepError("%s: unhandled tfetch2D options %s" % (where, sorted(opts)))
                if ox is None and oy is None:
                    out.append("%s = RE_SAMPLE(%s_t, %s_s, (%s).xy);" % (dst, s, s, uv))
                else:
                    out.append("%s = re_tfetch2D_ofs(%s_t, %s_s, (%s).xy, float2(%s, %s));" % (dst, s, s, uv, ox or "0", oy or "0"))
                notes.append("asm tfetch2D -> Sample" + (" with texel offset" if ox or oy else ""))
            elif op == "getCompTexLOD2D":
                dst, uv, s = pos[0], pos[1], pos[2]
                out.append("%s = RE_TEXLOD(%s_t, %s_s, (%s).xy);" % (dst, s, s, uv))
                notes.append("asm getCompTexLOD2D -> CalculateLevelOfDetailUnclamped (options %s ignored)" % sorted(opts))
            else:
                raise PrepError("%s: unhandled asm instruction %r" % (where, line))
        return "{ " + " ".join(out) + " }"
    return _ASM_RE.sub(one, body)


def rewrite_calls(body, sampler_funcs, where):
    """sampler_funcs: {name: [param indices that are samplers]}"""
    if not sampler_funcs:
        return body
    rx = re.compile(r"\b(%s)\s*\(" % "|".join(re.escape(k) for k in sampler_funcs))
    for m in reversed(list(rx.finditer(body))):
        op = m.end() - 1
        cl = find_close(body, op)
        args = split_args(body[op + 1:cl])
        for k in sampler_funcs[m.group(1)]:
            if k >= len(args):
                raise PrepError("%s: call of %s with too few arguments" % (where, m.group(1)))
            s = args[k].strip()
            if not re.match(r"[A-Za-z_]\w*$", s):
                raise PrepError("%s: sampler argument of %s is not a name: %r" % (where, m.group(1), s))
            args[k] = " %s_t, %s_s" % (s, s)
        body = body[:op + 1] + ",".join(args) + body[cl:]
    return body


# ------------------------------------------------------------------------------------------------- rewrite rules

def load_rules():
    if not os.path.exists(PATCH_RULES):
        return []
    with open(PATCH_RULES, "r", encoding="utf-8") as f:
        return json.load(f)["rules"]


def apply_rules(text, filename, includes, notes):
    names = [os.path.basename(filename).lower()] + [os.path.basename(i).lower() for i in includes]
    for r in load_rules():
        pats = r["files"] if isinstance(r["files"], list) else [r["files"]]
        if not any(fnmatch.fnmatch(n, p.lower()) for n in names for p in pats):
            continue
        if r.get("regex"):
            new, cnt = re.subn(r["find"], r["replace"], text, flags=re.S)
        else:
            cnt = text.count(r["find"])
            new = text.replace(r["find"], r["replace"])
        if cnt:
            notes.append("rule '%s' applied %d time(s)" % (r.get("id", r["find"][:30]), cnt))
            text = new
        elif r.get("required", False) and any(fnmatch.fnmatch(names[0], p.lower()) for p in pats):
            raise PrepError("rewrite rule %s did not match" % r.get("id"))
    return text


# --------------------------------------------------------------------------------------------------------- prep

def natural_regs(g):
    """Registers a float uniform occupies with HLSL cbuffer packing (column_major default)."""
    m = re.match(r"(?:float|half|double|int|uint|bool)(\d)?(?:x(\d))?$", g.type)
    if not m:
        return None
    rows, cols = m.group(1), m.group(2)
    per = int(cols) if cols else 1          # matrix: one register per column
    if cols and "row_major" in g.mods:
        per = int(rows)
    n = 1
    for d in re.findall(r"\[([^\]]*)\]", g.dims):
        try:
            n *= int(eval(d, {"__builtins__": {}}, {}))
        except Exception:
            return None
    return per * n


def prep(path, stage, ctab=None, defines=None, entry="main"):
    """ctab: list of dicts {name,set('float'|'sampler'|...),index,count,type,...} or None (no Xbox object)."""
    res = PrepResult()
    res.stage = stage
    includes = []
    text = preprocess(path, dict(defines or {}), includes)
    res.includes = includes
    text = apply_rules(text, path, includes, res.notes)
    text = re.sub(r"<\s*string\b[^<>]*>", " ", text)          # effect annotations: < string TextureType = "2D"; >
    items = split_toplevel(text)

    structs, funcs, globals_, order = {}, [], {}, []
    written_statics = []
    for it in items:
        if it[0] == "pp":
            order.append(("raw", it[1]))
        elif it[0] == "struct":
            st = parse_struct(it[1])
            if st.name in structs:
                continue
            structs[st.name] = st
            order.append(("struct", st))
        elif it[0] == "func":
            fn = Func(it[1], it[2])
            funcs.append(fn)
            order.append(("func", fn))
        else:
            gl = parse_decl(it[1])
            if gl is None:
                continue
            for g in gl:
                if g.name in globals_:
                    continue        # redeclared in a second header
                globals_[g.name] = g
                if "static" in g.mods or ("const" in g.mods and g.init is not None):
                    order.append(("static", g))

    ctab_by_name = {c["name"]: c for c in (ctab or [])}
    res.ctab_missing = [n for n in ctab_by_name if n not in globals_]

    # ---- sampler parameters of functions (open question 4)
    sampler_funcs = {}
    for fn in funcs:
        idx = [i for i, p in enumerate(fn.params) if p["type"] in SAMPLER_TYPES]
        if idx:
            sampler_funcs[fn.name] = idx
            for i in idx:
                p = fn.params[i]
                kind = SAMPLER_TYPES[p["type"]]
                if kind is None:
                    if re.search(r"\btexCUBE\w*\s*\(\s*%s\b" % p["name"], fn.body):
                        kind = "CUBE"
                    elif re.search(r"\btex3D\w*\s*\(\s*%s\b" % p["name"], fn.body):
                        kind = "3D"
                    else:
                        kind = "2D"
                p["kind"] = kind
    res.sampler_arg_functions = sorted(sampler_funcs)

    # ---- classify globals
    alltext = "\n".join(f.body for f in funcs)
    # D3D9 HLSL lets a function assign to a global uniform (it then behaves as a static). dxc does not.
    for name, g in globals_.items():
        if "static" in g.mods or g.type in SAMPLER_TYPES:
            continue
        wr = re.compile(r"(?<![\w.])%s\s*(?:\.\w+\s*)?(?:\[[^\]]*\]\s*)?(?:=(?!=)|\+=|-=|\*=|/=)" % re.escape(name))
        local = re.compile(r"\b(?:float|half|int|bool|uint)\w*\s+(?:\w+\s*,\s*)*%s\b" % re.escape(name))
        writers = [f.name for f in funcs if wr.search(f.body) and not any(p["name"] == name for p in f.params)
                   and not local.search(f.body)]
        if not writers:
            continue
        if name in ctab_by_name:
            raise PrepError("uniform %s is written by %s and is in the CTAB: needs an alias" % (name, writers))
        g.mods.append("static")
        written_statics.append(g)
        res.notes.append("uniform written by shader code made static: %s" % name)
    cb, unmapped_cb, tex_decls = [], [], []
    sampler_kinds = {}
    extra_space = 0
    hi = 0
    for name, g in globals_.items():
        if "static" in g.mods or ("const" in g.mods and g.init is not None):
            continue
        c = ctab_by_name.get(name)
        if g.type in SAMPLER_TYPES:
            kind = SAMPLER_TYPES[g.type]
            # How the code samples it decides the kind: an untyped `sampler` read with tex3D has CTAB type
            # sampler2D (uberPostFX_PS: tint_texture is fetched with tfetch3D).
            if re.search(r"\btexCUBE\w*\s*\(\s*%s\b" % name, alltext):
                kind = "CUBE"
            elif re.search(r"\btex3D\w*\s*\(\s*%s\b" % name, alltext):
                kind = "3D"
            elif kind is None and c is not None:
                kind = {"sampler2D": "2D", "sampler3D": "3D", "samplerCUBE": "CUBE", "sampler1D": "2D"}.get(c.get("type"))
            if kind is None:
                kind = "2D"
            sampler_kinds[name] = kind
            if c is not None and c["set"] == "sampler":
                tex_decls.append((name, kind, c["index"], 0))
            elif ctab is None and g.register and g.register[0] == "s":
                tex_decls.append((name, kind, int(g.register[1:]), 0))
                res.constants.append({"name": name, "set": 3, "index": int(g.register[1:]), "count": 1, "kind": KIND_ID[kind]})
            else:
                tex_decls.append((name, kind, extra_space, 1))
                extra_space += 1
                res.unmapped.append(name)
            continue
        nat = natural_regs(g)
        if c is not None and c["set"] == "float":
            if nat is None:
                raise PrepError("uniform %s: type %s%s not understood" % (name, g.type, g.dims))
            cb.append((g, c["index"], c["count"], nat))
            hi = max(hi, c["index"] + c["count"])
        elif ctab is None and nat is not None and g.type.startswith(("float", "half")):
            cb.append((g, None, nat, nat))
        else:
            if c is not None:
                raise PrepError("uniform %s is in register set %s: not supported by the float cbuffer" % (name, c["set"]))
            unmapped_cb.append(g)
            res.unmapped.append(name)

    if ctab is None:
        # fallback (no Xbox object): pinned registers from the source, the rest first-fit above the highest pinned
        used = set()
        for g, idx, cnt, nat in cb:
            if g.register and g.register[0] == "c":
                used.update(range(int(g.register[1:]), int(g.register[1:]) + nat))
        nxt = max(used) + 1 if used else 0
        new = []
        for g, idx, cnt, nat in cb:
            if g.register and g.register[0] == "c":
                idx = int(g.register[1:])
            else:
                idx = nxt
                nxt += nat
            new.append((g, idx, nat, nat))
            res.constants.append({"name": g.name, "set": 2, "index": idx, "count": nat, "kind": 0})
            hi = max(hi, idx + nat)
        cb = new
        if hi > 256:
            raise PrepError("float registers exceed 256")
    else:
        for c in ctab:
            kind = 0
            if c["set"] == "sampler":
                kind = KIND_ID[sampler_kinds.get(c["name"]) or {"sampler3D": "3D", "samplerCUBE": "CUBE"}.get(c.get("type"), "2D")]
            res.constants.append({"name": c["name"], "set": ["bool", "int", "float", "sampler"].index(c["set"]),
                                  "index": c["index"], "count": c["count"], "kind": kind})
        # a declaration longer than its CTAB range must not run into another constant's registers
        occupied = {}
        for g, idx, cnt, nat in cb:
            for r in range(idx, idx + cnt):
                occupied[r] = g.name
        for g, idx, cnt, nat in cb:
            for r in range(idx + cnt, idx + nat):
                if r in occupied:
                    raise PrepError("uniform %s (c%d, CTAB count %d, type needs %d) would overlap %s at c%d"
                                    % (g.name, idx, cnt, nat, occupied[r], r))
                if r >= 256:
                    raise PrepError("uniform %s runs past c255" % g.name)
    res.float_reg_count = max([c["index"] + c["count"] for c in res.constants if c["set"] == 2] or [0])
    for c in res.constants:
        if c["set"] == 3:
            res.sampler_mask |= 1 << c["index"]

    # ---- entry point
    mains = [f for f in funcs if f.name == entry]
    if len(mains) != 1:
        raise PrepError("expected exactly one %s(), found %d" % (entry, len(mains)))
    main = mains[0]

    # ---- emit
    o = []
    o.append("// Generated by port/shaders/tools/prep_shader.py from %s. Do not edit." % os.path.basename(path))
    o.append("#define RE_STAGE_%s 1" % stage.upper())
    o.append('#include "re_prelude.hlsl"')
    o.append("")
    o.append("RE_BIND_C cbuffer RE_C : register(b0)")
    o.append("{")
    for g, idx, cnt, nat in sorted(cb, key=lambda x: x[1]):
        mods = " ".join(m for m in g.mods if m in ("row_major", "column_major"))
        o.append("    %s%s %s%s : packoffset(c%d);%s" % (mods + " " if mods else "", g.type, g.name, g.dims, idx,
                                                         "   // CTAB count %d" % cnt if cnt != nat else ""))
    if not cb:
        o.append("    float4 re_c_unused : packoffset(c0);")
    o.append("};")
    if unmapped_cb:
        o.append("// Uniforms the Xbox CTAB does not list (the Xbox compiler found them unused). Reading them is a build error.")
        o.append("RE_BIND_UNMAPPED cbuffer RE_Unmapped : register(b2)")
        o.append("{")
        for g in unmapped_cb:
            o.append("    %s %s%s;" % (g.type, g.name, g.dims))
        o.append("};")
    for g in written_statics:
        o.append("static %s %s%s;" % (g.type, g.name, g.dims))
    for name, kind, reg, space in tex_decls:
        if space == 0:
            o.append("RE_BIND_TEX(%d) %s %s_t : register(t%d); RE_BIND_SAMP(%d) SamplerState %s_s : register(s%d);"
                     % (reg, TEX_TYPE[kind], name, reg, reg, name, reg))
        else:
            o.append("RE_BIND_UTEX(%d) %s %s_t : register(t%d, space1); RE_BIND_USAMP(%d) SamplerState %s_s : register(s%d, space1);   // not in the CTAB"
                     % (reg, TEX_TYPE[kind], name, reg, reg, name, reg))
    o.append("")

    for kind, it in order:
        if kind == "raw":
            o.append(it)
        elif kind == "struct":
            o.append(emit_struct(it))
        elif kind == "static":
            g = it
            o.append("%s %s %s%s%s;" % (" ".join(g.mods), g.type, g.name, g.dims, " = " + g.init if g.init is not None else ""))
        else:
            fn = it
            where = "%s:%s()" % (os.path.basename(path), fn.name)
            body = rewrite_asm(fn.body, where, res.notes)
            body = rewrite_tex(body, stage, where)
            body = rewrite_calls(body, sampler_funcs, where)
            o.append(fn.header("re_main_orig" if fn is main else None))
            o.append(body)
            o.append("")

    o.extend(emit_wrapper(main, structs, stage, res))
    res.hlsl = "\n".join(o) + "\n"
    res.notes = sorted(set(res.notes))
    return res


def _narrow(expr, typ):
    w = VEC_WIDTH.get(typ)
    if w is None:
        raise PrepError("entry signature type %s not supported" % typ)
    base = re.match(r"[a-z]+", typ).group(0)
    e = expr + ("", ".x", ".xy", ".xyz", "")[w if w < 4 else 4]
    if w == 1:
        e = expr + ".x"
    if base in ("int", "uint", "bool"):
        e = "(%s)(%s)" % (typ, e)
    return e


def _widen(expr, typ):
    w = VEC_WIDTH.get(typ)
    if w is None:
        raise PrepError("entry signature type %s not supported" % typ)
    return ("", "float4(%s, 0, 0, 1)", "float4(%s, 0, 1)", "float4(%s, 1)", "(float4)(%s)")[w] % expr


def emit_wrapper(main, structs, stage, res):
    o = []
    # flatten the entry parameters: (access expression, type, semantic)
    fields = []
    for p in main.params:
        if p["type"] in structs:
            for t, n, s in structs[p["type"]].fields:
                if s is None:
                    raise PrepError("entry struct %s field %s has no semantic" % (p["type"], n))
                fields.append(("%s.%s" % (p["name"], n), t, s))
        else:
            if not p["sem"]:
                raise PrepError("entry parameter %s has no semantic" % p["name"])
            fields.append((p["name"], p["type"], p["sem"]))
    decls = "".join("    %s %s%s;\n" % (p["type"], p["name"], p["dims"]) for p in main.params)
    call = "re_main_orig(%s)" % ", ".join(p["name"] for p in main.params)

    if stage == "vs":
        o.append("struct RE_VS_RAW\n{")
        for i, (acc, t, s) in enumerate(fields):
            usage, idx = parse_semantic(s)
            if usage not in USAGE:
                raise PrepError("vertex input semantic %s not supported" % s)
            res.inputs.append({"usage": USAGE[usage], "index": idx, "components": VEC_WIDTH.get(t, 4), "name": acc})
            o.append("    RE_LOC(%d) uint4 a%d : RE_ATTR%d;   // %s" % (i, i, i, s))
        if not fields:
            o.append("    RE_LOC(0) uint4 a0 : RE_ATTR0;")
        if len(fields) > 16:
            raise PrepError("more than 16 vertex inputs")
        o.append("};")
        o.append("RE_INTERP main(RE_VS_RAW raw)\n{")
        o.append(decls.rstrip("\n"))
        for i, (acc, t, s) in enumerate(fields):
            o.append("    %s = %s;" % (acc, _narrow("re_decode(raw.a%d, RE_FETCH(%d))" % (i, i), t)))
        o.append("    RE_INTERP r = (RE_INTERP)0;")
        outs = []
        if main.ret in structs:
            o.append("    %s o = %s;" % (main.ret, call))
            for t, n, s in structs[main.ret].fields:
                outs.append(("o." + n, t, s))
        else:
            if not main.ret_sem:
                raise PrepError("vertex entry returns %s without a semantic" % main.ret)
            o.append("    %s o = %s;" % (main.ret, call))
            outs.append(("o", main.ret, main.ret_sem))
        have_pos = False
        for acc, t, s in outs:
            usage, idx = parse_semantic(s)
            if usage == "POSITION" and idx == 0:
                o.append("    r.pos = %s;" % _widen(acc, t))
                have_pos = True
            elif (USAGE.get(usage), idx) in INTERP_BY_SEM:
                o.append("    r.%s = %s;" % (INTERP_BY_SEM[(USAGE[usage], idx)], _widen(acc, t)))
            elif usage in ("FOG", "PSIZE"):
                res.notes.append("vertex output %s dropped" % s)
            else:
                raise PrepError("vertex output semantic %s not supported" % s)
        if not have_pos:
            raise PrepError("vertex entry does not output POSITION")
        o.append("    r.pos.xy = r.pos.xy * re_ndcScale.xy + re_ndcOffset.xy * r.pos.w;")
        o.append("    return r;\n}")
    else:
        if main.ret in structs or VEC_WIDTH.get(main.ret) is None:
            raise PrepError("pixel entry return type %s not supported (only a single COLOR)" % main.ret)
        usage, idx = parse_semantic(main.ret_sem or "COLOR")
        if usage != "COLOR" or idx != 0:
            raise PrepError("pixel entry return semantic %s not supported" % main.ret_sem)
        # The colour and the alpha test's coverage mask (re_alpha_coverage: one test per sample with MSAA on, the
        # whole-pixel test without; docs/video_settings.md "MSAA").
        # RE_NO_ALPHA_TEST: the variant for draws with the alpha test off (build_shaders.py builds both): no coverage
        # output and no discard, so the GPU can test depth before the shader (early Z) instead of after it.
        o.append("struct RE_PS_OUT\n{\n    float4 c : SV_Target0;\n#ifndef RE_NO_ALPHA_TEST\n    uint mask : SV_Coverage;\n#endif\n};")
        o.append("RE_PS_OUT main(RE_INTERP raw)\n{")
        o.append(decls.rstrip("\n"))
        for acc, t, s in fields:
            usage, idx = parse_semantic(s)
            if usage in ("POSITION", "VPOS"):
                o.append("    %s = %s;   // %s: window position on PC" % (acc, _narrow("raw.pos", t), s))
                res.notes.append("pixel input %s mapped to SV_Position" % s)
            elif (USAGE.get(usage), idx) in INTERP_BY_SEM:
                o.append("    %s = %s;" % (acc, _narrow("raw." + INTERP_BY_SEM[(USAGE[usage], idx)], t)))
            else:
                raise PrepError("pixel input semantic %s not supported" % s)
        o.append("    float4 c = %s;" % _widen(call, main.ret))
        o.append("    RE_PS_OUT r;")
        o.append("#ifndef RE_NO_ALPHA_TEST\n    r.mask = re_alpha_coverage(c.a);\n#endif")
        o.append("    r.c = c;")
        o.append("    return r;\n}")
        res.has_alpha_test = True
    return o


def main_cli():
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("source")
    ap.add_argument("-o", "--out")
    ap.add_argument("--stage", choices=["vs", "ps"])
    ap.add_argument("--ctab", help="ctab.json (default port/shaders/ctab/ctab.json)",
                    default=os.path.join(ROOT, "port", "shaders", "ctab", "ctab.json"))
    ap.add_argument("--no-ctab", action="store_true")
    args = ap.parse_args()
    stage = args.stage or ("vs" if args.source.lower().endswith(".vsh") else "ps")
    ctab = None
    if not args.no_ctab and os.path.exists(args.ctab):
        doc = json.load(open(args.ctab))
        key = "debug/" + os.path.basename(args.source) + ".o"
        lower = {k.lower(): k for k in doc["objects"]}
        if key.lower() in lower:
            ctab = doc["objects"][lower[key.lower()]]["constants"]
    r = prep(args.source, stage, ctab)
    if args.out:
        with open(args.out, "w", newline="\n") as f:
            f.write(r.hlsl)
    else:
        sys.stdout.write(r.hlsl)
    sys.stderr.write("inputs: %s\nunmapped: %s\nctab names missing in source: %s\nsampler-arg functions: %s\nnotes: %s\n"
                     % (r.inputs, r.unmapped, r.ctab_missing, r.sampler_arg_functions, r.notes))


if __name__ == "__main__":
    main_cli()
