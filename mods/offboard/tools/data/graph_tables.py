"""Code-derived name tables of the graph build (session 30): the build reads tables/, never source trees.

python mods/offboard/tools/data/graph_tables.py --check    rescan the sources, compare with tables/ (exit 1 on a diff)
python mods/offboard/tools/data/graph_tables.py --write    rescan the sources, rewrite tables/

The tables hold names only, scanned from program source code: Skate1PC's source/ (sk8/, packages/sk8generated/),
the decomp repo's src/ (our decompiled drafts) and its census/sk83_state_factory.tsv (factory registrations found in
the Skate 3 executable's code). No game data file (graph, vault, anim, audio, script) is read to make them, so they
hold no EA data and can ship with the mod; a player's machine needs no sources.

| table | scan (dev machine only) | used by |
|---|---|---|
| graph_skate1_factories.tsv     | every X::Instance().RegisterNewClass<T>("Name") in source/sk8, kind by the singleton | verify, graph_mod check, lane E to-add list |
| graph_skate1_class_keys.tsv    | per registered class: attr keys (GetString/GetFloat/.../HasAttribute("key")) read in its class body | verify (param) |
| graph_skate1_file_keys.tsv     | the same keys read anywhere in the class's source file | verify (param, "read elsewhere") |
| graph_skate1_core_keys.txt     | keys read by source/sk8/code/state/*.cpp (state-graph core) | verify (param) |
| graph_skate1_state_ref_classes.tsv | classes resolving an attribute with ->Find(m*Name.c_str()) | verify (target) |
| graph_skate1_enum_literals.tsv | per class: GetString key compared with StringCompare/strcmp literals, + XCORE_ASSERT(0) after | verify (param) |
| graph_skate1_strings.txt       | every "[A-Za-z0-9_]{2,60}" literal of source/sk8 + packages/sk8generated, lower case | verify (intent / attribute) |
| graph_decomp_repo_strings.txt  | the same over the decomp's src/ | verify, lane E to-add list |
| graph_sk83_factories.tsv       | census/sk83_state_factory.tsv (factory getter -> kind, registered name) | verify (factory) |

Scan rules are the ones graph_names / graph_params / graph_verify used before session 30 (moved here unchanged), so
the build's outputs are byte-identical to the scanning build's.
"""

import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _paths  # noqa: E402

TABLES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "tables")

KIND_BY_SINGLETON = {"tConditionFactorySingleton": "condition", "tBehaviourFactorySingleton": "behaviour",
                     "tTransitionHookFactorySingleton": "hook"}
KIND_BY_GETTER = {"8282E6A0": "condition", "8282E608": "behaviour"}

_cache = {}


# ------------------------------------------------------------------ table reading (the build)

def _lines(fn):
    """Data lines of a table: '#' comment lines and the column header (first non-comment line of a .tsv) skipped."""
    p = os.path.join(TABLES, fn)
    with open(p, encoding="utf-8", newline="") as f:
        lines = [l for l in f.read().replace("\r\n", "\n").split("\n") if l and not l.startswith("#")]
    return lines[1:] if fn.endswith(".tsv") else lines


def _rows(fn):
    return [l.split("\t") for l in _lines(fn)]


def skate1_factories():
    """-> ({kind: {lower name: name}}, {(kind, lower name): src}); last registration of a name wins (scan order)."""
    if "s1f" not in _cache:
        out = collections.defaultdict(dict)
        where = {}
        for kind, name, src in _rows("graph_skate1_factories.tsv"):
            out[kind][name.lower()] = name
            where[(kind, name.lower())] = src
        _cache["s1f"] = (dict(out), where)
    return _cache["s1f"]


def skate1_registered_names():
    """Every name Skate 1 registers with a state-graph factory (case as written): the decomp's
    sk81_registered_names.txt, which extract_offboard_graphs.py's in_skate1_factory column used."""
    return {r[1] for r in _rows("graph_skate1_factories.tsv")}


def sk83_factories():
    if "s83f" not in _cache:
        out = collections.defaultdict(dict)
        for kind, low, name in _rows("graph_sk83_factories.tsv"):
            out[kind][low] = name
        _cache["s83f"] = dict(out)
    return _cache["s83f"]


def skate1_strings():
    if "s1s" not in _cache:
        _cache["s1s"] = set(_lines("graph_skate1_strings.txt"))
    return _cache["s1s"]


def repo_strings():
    if "repo" not in _cache:
        _cache["repo"] = set(_lines("graph_decomp_repo_strings.txt"))
    return _cache["repo"]


def skate1_class_keys():
    """{(kind, lower name): {"class": set(keys), "file": set(keys), "src": file}}"""
    if "keys" not in _cache:
        fk = collections.defaultdict(set)
        for src, key in _rows("graph_skate1_file_keys.tsv"):
            fk[src].add(key)
        out = {}
        for kind, name, src, key in _rows("graph_skate1_class_keys.tsv"):
            d = out.setdefault((kind, name), {"class": set(), "file": fk.get(src, set()), "src": src})
            if key:
                d["class"].add(key)
        _cache["keys"] = out
    return _cache["keys"]


def core_keys():
    return set(_lines("graph_skate1_core_keys.txt"))


def state_ref_classes():
    return {(k, n): key for k, n, key in _rows("graph_skate1_state_ref_classes.tsv")}


def enum_literals():
    """(kind, lower name) -> {key: (set(literals), asserts)}"""
    if "enum" not in _cache:
        out = collections.defaultdict(dict)
        for kind, name, key, asserts, val in _rows("graph_skate1_enum_literals.tsv"):
            vals, _ = out[(kind, name)].get(key, (set(), False))
            vals.add(val)
            out[(kind, name)][key] = (vals, asserts == "1")
        _cache["enum"] = out
    return _cache["enum"]


# ------------------------------------------------------------------ source scans (dev machine: --write / --check)

S1SRC = _paths.S1SRC
DECOMP = _paths.DECOMP

_reg_kind = re.compile(r"(\w+)\s*::\s*Instance\s*\(\s*\)\s*\.\s*RegisterNewClass\s*<[^>]*>\s*\(\s*\"([^\"]+)\"", re.S)
_reg = re.compile(r"(\w+)\s*::\s*Instance\s*\(\s*\)\s*\.\s*RegisterNewClass\s*<\s*([\w:]+)\s*>\s*\(\s*\"([^\"]+)\"", re.S)
_key = re.compile(r"\b(?:Get(?:String|Float|Bool|Int|Vector\w*|Uint\w*|Unsigned\w*)|HasAttribute)\s*\(\s*\"([^\"]+)\"")
_cls = re.compile(r"^(?:class|struct)\s+(\w+)\b[^;{]*\{", re.M)
_lit = re.compile(r'"([A-Za-z0-9_]{2,60})"')


def _src_files(root, exts=(".cpp", ".h", ".inl")):
    for dp, ds, fs in os.walk(root):
        ds.sort()
        for f in sorted(fs):
            if f.lower().endswith(exts):
                yield os.path.join(dp, f)


def _rel(p):
    return os.path.relpath(p, S1SRC).replace("/", "\\")


def _text(p):
    with open(p, encoding="latin-1") as f:
        return f.read()


def scan_skate1_factories():
    rows = []
    for p in _src_files(os.path.join(S1SRC, "sk8")):
        t = _text(p)
        if "RegisterNewClass" not in t:
            continue
        for m in _reg_kind.finditer(t):
            kind = KIND_BY_SINGLETON.get(m.group(1)) or "unknown:" + m.group(1)
            rows.append((kind, m.group(2), _rel(p)))
    return rows


def scan_sk83_factories():
    out = collections.defaultdict(dict)
    p = os.path.join(DECOMP, "census", "sk83_state_factory.tsv")
    for line in open(p, encoding="utf-8").read().splitlines()[1:]:
        f = line.split("\t")
        kind = KIND_BY_GETTER.get(f[1].upper(), "other")
        out[kind][f[2].lower()] = f[2]
    return sorted((k, low, n) for k, d in out.items() for low, n in d.items())


def scan_strings(roots):
    s = set()
    for r in roots:
        for p in _src_files(r):
            s.update(m.group(1).lower() for m in _lit.finditer(_text(p)))
    return sorted(s)


def scan_class_keys():
    """-> (class rows (kind, lower name, src, key or ''), file rows (src, key))"""
    out = {}
    files = {}
    for p in _src_files(os.path.join(S1SRC, "sk8")):
        t = _text(p)
        if "RegisterNewClass" not in t:
            continue
        spans = [(m.start(), m.group(1)) for m in _cls.finditer(t)] + [(len(t), None)]
        body = collections.defaultdict(set)
        for (a, name), (b, _) in zip(spans, spans[1:]):
            if name:
                body[name] |= set(_key.findall(t[a:b]))
        # out-of-class member definitions Class::Func(...)
        for m in re.finditer(r"^\S[^\n;]*?\b(\w+)::\w+\s*\([^;]*?\)\s*(?:const)?\s*\n?\{", t, re.M):
            cname = m.group(1)
            depth, i = 0, m.end() - 1
            j = i
            while j < len(t):
                if t[j] == "{":
                    depth += 1
                elif t[j] == "}":
                    depth -= 1
                    if depth == 0:
                        break
                j += 1
            body[cname] |= set(_key.findall(t[i:j]))
        filekeys = set(_key.findall(t))
        for m in _reg.finditer(t):
            kind = KIND_BY_SINGLETON.get(m.group(1), "other")
            cls = m.group(2).split("::")[-1]
            out[(kind, m.group(3).lower())] = (body.get(cls, set()), _rel(p))
            files[_rel(p)] = filekeys
    crow = []
    for (kind, name), (keys, src) in sorted(out.items()):
        crow += [(kind, name, src, k) for k in sorted(keys)] or [(kind, name, src, "")]
    frow = [(src, k) for src, keys in sorted(files.items()) for k in sorted(keys)]
    return crow, frow


def scan_core_keys():
    d = os.path.join(S1SRC, "sk8", "code", "state")
    s = set()
    for f in os.listdir(d):
        if f.lower().endswith(".cpp"):
            s |= set(_key.findall(_text(os.path.join(d, f))))
    return sorted(s)


def scan_state_ref_classes():
    out = {}
    for p in _src_files(os.path.join(S1SRC, "sk8")):
        t = _text(p)
        if "RegisterNewClass" not in t or "Find(" not in t:
            continue
        spans = [(m.start(), m.group(1)) for m in _cls.finditer(t)] + [(len(t), None)]
        found = {}
        for (a, name), (b, _) in zip(spans, spans[1:]):
            body = t[a:b]
            if name and re.search(r"->Find\(\s*m\w*Name\.c_str\(\)", body):
                if "state" in _key.findall(body):
                    found[name] = "state"
        for m in _reg.finditer(t):
            cls = m.group(2).split("::")[-1]
            if cls in found:
                out[(KIND_BY_SINGLETON.get(m.group(1), "other"), m.group(3).lower())] = found[cls]
    return sorted((k, n, v) for (k, n), v in out.items())


def scan_enum_literals():
    out = {}
    rx_var = re.compile(r"(?:const\s+)?char\s*\*\s*(\w+)\s*=\s*attr\.GetString\(\s*\"(\w+)\"")
    for p in _src_files(os.path.join(S1SRC, "sk8")):
        t = _text(p)
        if "RegisterNewClass" not in t:
            continue
        cls_spans = [(m.start(), m.group(1)) for m in _cls.finditer(t)]
        cls_spans.append((len(t), None))
        lits = {}
        for (a, cn), (b, _) in zip(cls_spans, cls_spans[1:]):
            body = t[a:b]
            d = {}
            for m in rx_var.finditer(body):
                var, key = m.groups()
                cmp = list(re.finditer(r"(?:StringCompare|strcmp)\(\s*%s\s*,\s*\"([^\"]*)\"" % re.escape(var), body))
                vals = {c.group(1) for c in cmp}
                if vals:
                    tail = body[cmp[-1].end():cmp[-1].end() + 300]
                    d[key] = (vals, "XCORE_ASSERT(0)" in tail or "XCORE_ASSERT(false)" in tail)
            if d and cn:
                lits[cn] = d
        for m in _reg.finditer(t):
            kind = KIND_BY_SINGLETON.get(m.group(1), "other")
            cls = m.group(2).split("::")[-1]
            if cls in lits:
                out[(kind, m.group(3).lower())] = lits[cls]
    # classes sorted; a class's keys in source order (the verifier reports them in that order), values sorted
    return [(k, n, key, "1" if a else "0", v) for (k, n), d in sorted(out.items()) for key, (vals, a) in d.items()
            for v in sorted(vals)]


ORIGIN = ("# Code-derived table of the OffBoard graph build (graph_tables.py --write); do not edit by hand.\n"
          "# Origin: %s\n"
          "# Program-code names only (no EA game data): the build reads this instead of scanning sources.\n")


def render():
    """-> {file name: text} of every table, from the scans."""
    t = {}

    def tsv(fn, origin, cols, rows):
        for r in rows:
            assert len(r) == len(cols) and not any(re.search(r"[\t\r\n]", c) for c in r) and not r[0].startswith("#"), r
        t[fn] = ORIGIN % origin + "\t".join(cols) + "\n" + "".join("\t".join(r) + "\n" for r in rows)

    def txt(fn, origin, rows):
        for r in rows:
            assert r and not re.search(r"[\t\r\n]", r) and not r.startswith("#"), r
        t[fn] = ORIGIN % origin + "".join(r + "\n" for r in rows)

    tsv("graph_skate1_factories.tsv", "Skate1PC source/sk8: X::Instance().RegisterNewClass<T>(\"Name\"), kind by the factory "
        "singleton, in scan order (sorted walk)", ("kind", "name", "src"), scan_skate1_factories())
    crow, frow = scan_class_keys()
    tsv("graph_skate1_class_keys.tsv", "Skate1PC source/sk8: attribute keys (attr.GetString/GetFloat/.../HasAttribute(\"key\")) "
        "read in the body of each registered class (key '' = none)", ("kind", "name", "src", "key"), crow)
    tsv("graph_skate1_file_keys.tsv", "Skate1PC source/sk8: attribute keys read anywhere in a file that registers classes",
        ("src", "key"), frow)
    txt("graph_skate1_core_keys.txt", "Skate1PC source/sk8/code/state/*.cpp: attribute keys the state-graph core reads",
        scan_core_keys())
    tsv("graph_skate1_state_ref_classes.tsv", "Skate1PC source/sk8: registered classes that resolve a key with "
        "->Find(m*Name.c_str())", ("kind", "name", "key"), scan_state_ref_classes())
    tsv("graph_skate1_enum_literals.tsv", "Skate1PC source/sk8: GetString keys compared with StringCompare/strcmp literals "
        "(asserts = XCORE_ASSERT(0) follows the last compare)", ("kind", "name", "key", "asserts", "value"),
        scan_enum_literals())
    txt("graph_skate1_strings.txt", "Skate1PC source/sk8 + source/packages/sk8generated: every \"[A-Za-z0-9_]{2,60}\" string "
        "literal, lower case", scan_strings([os.path.join(S1SRC, "sk8"), os.path.join(S1SRC, "packages", "sk8generated")]))
    txt("graph_decomp_repo_strings.txt", "skate3-offboard-decomp src/ (our decompiled drafts): every \"[A-Za-z0-9_]{2,60}\" "
        "string literal, lower case", scan_strings([os.path.join(DECOMP, "src")]))
    tsv("graph_sk83_factories.tsv", "skate3-offboard-decomp census/sk83_state_factory.tsv (state-graph factory "
        "registrations in the Skate 3 executable's code; getter 8282E6A0 = condition, 8282E608 = behaviour)",
        ("kind", "lower", "name"), scan_sk83_factories())
    return t


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "--check"
    if mode not in ("--check", "--write"):
        raise SystemExit(__doc__)
    want = render()
    bad = []
    for fn, text in sorted(want.items()):
        p = os.path.join(TABLES, fn)
        data = text.encode("utf-8")
        # a checkout may turn LF into CRLF (core.autocrlf): compare with LF line ends
        have = open(p, "rb").read().replace(b"\r\n", b"\n") if os.path.exists(p) else None
        if have == data:
            print("same     %s (%d lines)" % (fn, text.count("\n")))
            continue
        if mode == "--write":
            os.makedirs(TABLES, exist_ok=True)
            with open(p, "wb") as f:
                f.write(data)
            print("written  %s (%d lines)" % (fn, text.count("\n")))
        else:
            old = set((have or b"").decode("utf-8").split("\n"))
            new = set(text.split("\n"))
            print("DIFFERS  %s: +%d -%d lines, e.g. %s" % (fn, len(new - old), len(old - new),
                                                           sorted(new ^ old)[:5]))
            bad.append(fn)
    if bad:
        raise SystemExit("tables differ from the scans: %s (run --write after checking)" % ", ".join(bad))


if __name__ == "__main__":
    main()
