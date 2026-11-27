"""Lane E data inventory: OffBoard clips / nodes, Skate 1 overlap, vault classes, audio files.

Read only on all game data. Writes data/extracted/inventory_data/*.tsv.
Usage: python tools/data_inventory_e.py [anim|vault|audio|all]
"""

import collections
import os
import re
import struct
import sys
import xml.etree.ElementTree as ET

REX = os.environ.get("OFFBOARD_REX", "..")
sys.path.insert(0, os.path.join(REX, "SkateToolkit"))
from skate_toolkit.formats import abin as A, big, vault  # noqa: E402
from skate_toolkit.pipeline import tricks as T  # noqa: E402

ROOT = os.environ.get("OFFBOARD_DECOMP", os.path.join(REX, "skate3-offboard-decomp"))  # read only
OUT = os.path.join(os.environ.get("OFFBOARD_OUT", os.path.join("E:" + os.sep, "Skate1PC_build", "offboard_data", "build")), "inventory_data")  # never write the decomp repo
SUB = os.path.join(ROOT, "data", "extracted", "sk83_offboard")
EXP = os.path.join(ROOT, "data", "extracted", "sk83_expanded")
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "data"))
import _paths  # noqa: E402
# Session 30: the Skate 3 game data is retail's (the player's copy; db.big = the unmodified retail db.big). The data
# build no longer imports this module (graph_camera_shots.py / build_highcam_data.py have their own vault access).
# The sk83_na_m inventory of lane E needs OFFBOARD_INV_GAME / OFFBOARD_INV_DB / OFFBOARD_SK83_IMAGE set explicitly.
GAME = os.environ.get("OFFBOARD_INV_GAME", _paths.RETAIL_GAME)
DB_BIG = os.environ.get("OFFBOARD_INV_DB", _paths.RETAIL_DB)
IMAGE = os.environ.get("OFFBOARD_SK83_IMAGE")     # sk83 image string addresses: optional (inventory columns only)
IMAGE_BASE = 0x82000000
SK1 = r"skate1\data"

KIND = {2: "clip", 3: "pose", 4: "hierarchy", 5: "physparams", 6: "BlendSpace", 7: "PhaseBlend",
        8: "SwitchNode", 11: "SelectionSpace"}
ANIM_KEYS = {"anim", "noBoardAnim", "Antic", "AnticBrd", "Selection", "SelectionBrd", "NbCycAnim",
             "NbIntoAnim", "BrCycAnim", "BrIntoAnim"}
NAME_RE = re.compile(r"^[A-Za-z0-9_]{3,40}$")


def tsv(path, header, rows):
    with open(os.path.join(OUT, path), "w", encoding="utf-8", newline="\n") as f:
        f.write("\t".join(header) + "\n")
        for r in rows:
            f.write("\t".join("" if v is None else str(v) for v in r) + "\n")


def fmt(x):
    if isinstance(x, float):
        return ("%.4f" % x).rstrip("0").rstrip(".") if x == x else "nan"
    return str(x)


# ------------------------------------------------------------------ abin access

class Src:
    def __init__(self, db):
        self.db = db


def fs30(d, o):
    return T._short_name(d, o)


def selection_space(db, r):
    """SelectionSpace (type 11), layout read from the records: data {u32 dims, u32 dims offset
    (0x10), u32 entries, u32 entries offset}; dim (0x28) {FastString30 attribute, u32 0, u32 flags,
    f32 weight, f32 min, f32 max}; entry (0x20 + 4*dims) {u32 size, FastString36 name, u32 coord
    offset (0x20), f32 coords[dims]}."""
    d, o = db.data, r.data_offset
    nd, doff, n, eoff = struct.unpack_from(">4I", d, o)
    dims = []
    for i in range(nd):
        p = o + doff + 0x28 * i
        flags, w, mn, mx = struct.unpack_from(">Ifff", d, p + 0x18)
        dims.append((fs30(d, p), flags, w, mn, mx))
    ents = []
    p = o + eoff
    for i in range(n):
        size = struct.unpack_from(">I", d, p)[0]
        nm = A.decode_name(d, p + 4)
        co = struct.unpack_from(">I", d, p + 0x1C)[0]
        coords = struct.unpack_from(">%df" % nd, d, p + co)
        ents.append((nm, coords))
        p += size
    return dims, ents


class Abin:
    def __init__(self, label, data):
        self.label = label
        self.db = A.Database(data)
        self.g = T.Graph(Src(self.db))
        self.by_upper = {}
        for r in self.db.records:
            self.by_upper[r.name.upper()] = r      # later record of a name wins (loader map)

    def rec(self, name):
        return self.by_upper.get(name.upper())

    def children(self, name):
        r = self.rec(name)
        if r is None:
            return None, []
        if r.type == 11:
            dims, ents = selection_space(self.db, r)
            return ",".join("%s[%s..%s f%d]" % (a, fmt(mn), fmt(mx), fl) for a, fl, w, mn, mx in dims), \
                [(nm, "/".join(fmt(c) for c in cs)) for nm, cs in ents]
        if r.type in (6, 7, 8):
            _, attr, ch = self.g.children(r.name)
            return attr, [(c, "" if v is None else fmt(v)) for c, v in ch]
        return None, []

    def leaves(self, name, seen=None):
        seen = set() if seen is None else seen
        r = self.rec(name)
        if r is None:
            return ["?" + name]
        if r.type in (2, 3):
            return [r.name]
        if name.upper() in seen:
            return []
        seen.add(name.upper())
        out = []
        for c, _ in self.children(name)[1]:
            for x in self.leaves(c, seen):
                if x not in out:
                    out.append(x)
        return out

    def clip(self, name):
        r = self.rec(name)
        if r is None or r.type != 2:
            return None
        i = self.db.clip_index(r.name)
        return None if i is None else self.db.clips[i]

    def clip_attrs(self, name):
        c = self.clip(name)
        if c is None:
            return {}
        return self.g.clip_attributes(c.name)


def attrs_text(at):
    out = []
    for k in sorted(at):
        vals = at[k]
        if all(b == -1.0 and e == -1.0 for b, e, _ in vals):
            out.append("%s=%s" % (k, "|".join(fmt(v) for _, _, v in vals)))
        else:
            out.append("%s=%s" % (k, "|".join("%s@%s-%s" % (fmt(v), fmt(b), fmt(e)) for b, e, v in vals)))
    return "; ".join(out)


def load_sk83_abins():
    a = big.open_big(os.path.join(GAME, "big", "miscload.big"))
    out = collections.OrderedDict()
    for n in ("OffBoard", "OnBoard"):
        out[n + ".abin"] = Abin(n + ".abin", a.read("data/anim/%s.abin" % n))
    for e in a.entries:
        nm = e.name
        if nm.lower().startswith("data/anim/") and nm.lower().endswith(".abin") and "/faces/" not in nm.lower() \
                and "/gesture/" not in nm.lower() and os.path.basename(nm) not in out:
            try:
                out[os.path.basename(nm)] = Abin(os.path.basename(nm), a.read(nm))
            except Exception:  # noqa: BLE001  (databases without a skeleton)
                pass
    return out


def load_sk81_abins():
    a = big.open_big(os.path.join(SK1, "big", "anim.big"))
    out = collections.OrderedDict()
    for nm in a.names():
        try:
            out[os.path.basename(nm)] = Abin(os.path.basename(nm), a.read(nm))
        except Exception:  # noqa: BLE001
            pass
    return out


# ------------------------------------------------------------------ references

def image_strings():
    d = open(IMAGE, "rb").read() if IMAGE else b""
    out = collections.defaultdict(list)
    for m in re.finditer(rb"(?<=\0)[A-Za-z0-9_]{3,40}(?=\0)", d):
        out[m.group().decode().upper()].append(IMAGE_BASE + m.start())
    return out


def graph_refs():
    """[(value, source, key)] from the OffBoard subtree XMLs + outside_refs.tsv."""
    refs = []
    for fn in sorted(os.listdir(SUB)):
        if not fn.endswith(".xml"):
            continue
        root = ET.parse(os.path.join(SUB, fn)).getroot()
        for el in root.iter():
            for k, v in el.attrib.items():
                if NAME_RE.match(v):
                    tag = el.attrib.get("name", el.tag) if el.tag == "behaviour" else el.tag
                    refs.append((v, fn, "%s.%s" % (tag, k)))
    with open(os.path.join(SUB, "outside_refs.tsv"), encoding="utf-8") as f:
        next(f)
        for line in f:
            p = line.rstrip("\n").split("\t")
            if len(p) < 4:
                continue
            beh = re.search(r"name=(\w+)", p[3])
            for k, v in re.findall(r"(\w+)=([A-Za-z0-9_]+)", p[3]):
                if NAME_RE.match(v):
                    refs.append((v, "outside_refs:" + p[1], "%s.%s" % (beh.group(1) if beh and p[2] == "behaviour" else p[2], k)))
    return refs


def expanded_values():
    vals = collections.defaultdict(set)
    for fn in os.listdir(EXP):
        if fn.endswith(".xml"):
            txt = open(os.path.join(EXP, fn), encoding="utf-8", errors="replace").read()
            for v in re.findall(r'="([A-Za-z0-9_]{3,40})"', txt):
                vals[v.upper()].add(fn)
    return vals


# ------------------------------------------------------------------ part 1 + 2: animation

def run_anim():
    sk83 = load_sk83_abins()
    off, on = sk83["OffBoard.abin"], sk83["OnBoard.abin"]
    imgs = image_strings()
    refs = graph_refs()
    expv = expanded_values()

    # names: graph values that resolve in a skater abin or sit in an anim-valued key; then the
    # image strings that name OffBoard.abin records (code defaults: OffboardBodyTweakBlend,
    # MovingObject MVOBJ_<direction><n>, Shove)
    srcs = collections.OrderedDict()
    for v, src, key in refs:
        k = key.split(".")[-1]
        hit = any(ab.rec(v) is not None for ab in (off, on))
        # anim-valued keys, plus any other non-name key whose value names a record (e.g.
        # HasAnimAttribute attribute=<node name>); state names / state refs are not clip refs
        if k in ANIM_KEYS or (hit and k not in ("name", "state", "target")):
            srcs.setdefault(v.upper(), collections.Counter())["%s:%s" % (src, key)] += 1
    for u, addrs in imgs.items():
        r = off.rec(u)
        if r is not None and u not in srcs and r.type not in (4, 5):
            # code / generated-graph string naming an OffBoard.abin record (OffboardBodyTweakBlend
            # defaults, MovingObject MVOBJ_<direction><n>, HippyJump states outside the subtrees)
            srcs.setdefault(u, collections.Counter())["image:" + ",".join("%08X" % x for x in addrs)] += 1
    # direct graph names
    names = list(srcs)

    def where(u):
        return [lab for lab, ab in sk83.items() if ab.rec(u) is not None]

    def clip_cols(ab, nm):
        c = ab.clip(nm)
        if c is None:
            r = ab.rec(nm)
            if r is not None and r.type == 3:
                return ["VBR" if A.codec_tag(r.codec) == "VBR" else A.codec_tag(r.codec), 1, "", "", "", "", ""]
            return [""] * 7
        at = ab.clip_attrs(nm)
        ln = max(c.num_frames - 1, 1) / (c.fps or 30.0)
        return [c.codec, c.num_frames, fmt(c.fps), fmt(ln), fmt(c.base_speed),
                "/".join(fmt(x) for x in c.traj_t), attrs_text(at)]

    hdr = ["name", "abin", "also_in", "kind", "codec", "frames", "fps", "length_s", "base_speed",
           "traj_delta_xyz", "node_attribute", "children(name=value)", "leaf_clips", "leaf_frames_total",
           "clip_attributes", "image_string_addr", "graph_refs"]
    rows = []
    for u in names:
        w = where(u)
        ab = sk83[w[0]] if w else None
        r = ab.rec(u) if ab else None
        if r is None:
            rows.append([u, "MISSING", "", "", "", "", "", "", "", "", "", "", "", "", "",
                         ",".join("%08X" % x for x in imgs.get(u, [])),
                         "; ".join("%s x%d" % kv for kv in srcs[u].items())])
            continue
        kind = KIND.get(r.type, str(r.type))
        attr, ch = ab.children(r.name)
        lv = ab.leaves(r.name) if r.type not in (2, 3) else []
        lf = sum((ab.clip(x).num_frames if ab.clip(x) else 0) for x in lv)
        cc = clip_cols(ab, r.name) if r.type in (2, 3) else [""] * 7
        rows.append([r.name, w[0], ",".join(w[1:]), kind] + cc[:6] +
                    [attr or "", "; ".join("%s=%s" % c for c in ch), ",".join(lv), lf or "", cc[6],
                     ",".join("%08X" % x for x in imgs.get(u, [])),
                     "; ".join("%s x%d" % kv for kv in srcs[u].items())])
    rows.sort(key=lambda r: r[0])
    tsv("clips.tsv", hdr, rows)

    # every clip a referenced name ends up playing (leaves) + node set: for the reach column
    graph_names = [u for u in names if any(not k.startswith("image:") for k in srcs[u])]
    image_only = [u for u in names if u not in set(graph_names)]

    def reach_from(starts):
        reach = collections.defaultdict(set)
        for u in starts:
            if off.rec(u) is None:
                continue
            reach[u].add("direct")
            stack, seen = [u], set()
            while stack:
                n = stack.pop()
                if n in seen:
                    continue
                seen.add(n)
                for c, _ in off.children(n)[1]:
                    reach[c.upper()].add("under " + u)
                    stack.append(c.upper())
        return reach
    reach = reach_from(graph_names)          # OffBoard record -> graph names it is played under
    reach_code = reach_from(image_only)      # ... under a node only code / image strings name

    # parents of every OffBoard record (any node lists it as a child)
    parents = collections.defaultdict(list)
    for r in off.db.records:
        if r.type in (6, 7, 8, 11):
            for c, _ in off.children(r.name)[1]:
                parents[c.upper()].append(r.name)

    hdr = ["name", "kind", "codec", "frames", "fps", "length_s", "children(name=value)", "parent_nodes",
           "graph_use", "in_expanded_graphs", "image_string_addr", "in_OnBoard.abin", "records_with_name", "status"]
    rows = []
    stat = collections.Counter()
    dups = collections.Counter(r.name.upper() for r in off.db.records)
    for r in off.by_upper.values():
        if r.type in (4, 5):
            continue
        u = r.name.upper()
        kind = KIND.get(r.type, str(r.type))
        cc = clip_cols(off, r.name) if r.type in (2, 3) else [A.codec_tag(r.codec)] + [""] * 6
        attr, ch = off.children(r.name)
        use = sorted(reach.get(u, []))
        usetxt = ("direct" if "direct" in use else "") or (use[0] + (" (+%d)" % (len(use) - 1) if len(use) > 1 else "") if use else "")
        ex = sorted(expv.get(u, []))
        im = imgs.get(u, [])
        if use:
            st = "used_by_offboard_graph"
        elif ex:
            st = "used_by_other_graph"
        elif im:
            st = "named_in_code"
        elif reach_code.get(u):
            st = "under_code_named_node"
            usetxt = sorted(reach_code[u])[0]
        elif parents.get(u):
            st = "child_of_unused_node"
        else:
            st = "unreferenced"
        stat[(kind, st)] += 1
        rows.append([r.name, kind] + cc[:4] + ["; ".join("%s=%s" % c for c in ch), ",".join(parents.get(u, [])),
                     usetxt, ",".join(ex), ",".join("%08X" % x for x in im), "yes" if on.rec(r.name) else "", dups[u], st])
    rows.sort(key=lambda r: (r[-1], r[0]))
    tsv("offboard_abin_contents.tsv", hdr, rows)
    print("offboard_abin_contents:", dict(stat))

    # clip attribute keys of OffBoard.abin (the names graph conditions / code read with
    # GetAttribute / HasAnimAttribute), with how many clips carry each and an example
    keys = collections.defaultdict(list)
    for c in off.db.clips:
        for k, v in off.clip_attrs(c.name).items():
            keys[k].append((c.name, v))
    kr = []
    for k, lst in sorted(keys.items(), key=lambda x: (-len(x[1]), x[0])):
        ranged = any(not (b == -1.0 and e == -1.0) for _, v in lst for b, e, _ in v)
        vals = sorted({x for _, v in lst for _, _, x in v})
        kr.append([k, len(lst), "ranged(begin..end)" if ranged else "whole-clip", fmt(vals[0]), fmt(vals[-1]),
                   lst[0][0], "yes" if k in imgs else ""])
    tsv("clip_attribute_keys.tsv", ["attribute", "clips", "scope", "min_value", "max_value", "example_clip",
                                    "string_in_image"], kr)

    # rig compare (sim skeleton) + codecs
    sk81 = load_sk81_abins()
    s1 = sk81["animationDB.abin"].db
    s3 = off.db
    rr = []
    for i in range(max(s1.num_bones, s3.num_bones)):
        n3 = s3.bone_names()[i] if i < s3.num_bones else ""
        n1 = s1.bone_names()[i] if i < s1.num_bones else ""
        rr.append([i, n3, s3.parents[i] if i < s3.num_bones else "", n1, s1.parents[i] if i < s1.num_bones else "",
                   "same" if (n3 == n1 and i < s1.num_bones and i < s3.num_bones and s3.parents[i] == s1.parents[i]) else "DIFF"])
    tsv("rig_sim_compare.tsv", ["bone", "sk83_OffBoard_name", "sk83_parent", "sk81_animationDB_name", "sk81_parent", "match"], rr)
    cod = []
    for lab, ab in list(sk83.items()) + [("sk81:" + k, v) for k, v in sk81.items()]:
        c = collections.Counter((KIND.get(r.type, str(r.type)), "0x%X" % r.codec, A.codec_tag(r.codec)) for r in ab.db.records)
        for (k, raw, tag), n in sorted(c.items()):
            cod.append([lab, ab.db.num_bones, len(ab.db.parts), k, raw, tag, n])
    tsv("abin_codecs.tsv", ["abin", "bones", "parts", "record_kind", "codec_word", "codec_tag", "count"], cod)

    # part 2: Skate 1
    s1rows = []
    allnames = set(u.upper() for u in names)
    for r in off.db.records:
        if r.type not in (4, 5):
            allnames.add(r.name.upper())
    for x in list(allnames):
        for ab in (off, on):
            for lv in ab.leaves(x) if ab.rec(x) else []:
                allnames.add(lv.upper())
    for u in sorted(allnames):
        w3 = where(u)
        hits = []
        for lab, ab in sk81.items():
            r = ab.rec(u)
            if r is not None:
                c = ab.clip(u)
                hits.append("%s:%s%s" % (lab, KIND.get(r.type, r.type), ":%df" % c.num_frames if c else ""))
        s1rows.append([u, ",".join(w3), "yes" if u in srcs else ("leaf/node" if any(u in (lv.upper() for lv in off.leaves(n)) for n in srcs if off.rec(n)) else "no"),
                       "; ".join(hits), "yes" if hits else "no"])
    # related Skate 1 clips by keyword
    kw = re.compile(r"WALK|RUN|STAND|SPRINT|MOUNT|DISMOUNT|HIPPY|JUMPOUT|STEP|IDLE|LOCO|PUSH|SHOVE|CARRY|OFFB|NB_|BR_")
    rel = []
    for lab, ab in sk81.items():
        for r in ab.db.records:
            if r.type in (4, 5):
                continue
            if kw.search(r.name) and r.name.upper() not in allnames:
                c = ab.clip(r.name)
                rel.append([r.name, "", "sk81-only (keyword)", "%s:%s%s" % (lab, KIND.get(r.type, r.type), ":%df" % c.num_frames if c else ""), "related"])
    tsv("clips_in_skate1.tsv", ["name", "sk83_abin", "offboard_graph_reference", "skate1_hits(abin:kind:frames)", "in_skate1"],
        s1rows + sorted(rel))
    print("skate1 exact hits:", sum(1 for r in s1rows if r[-1] == "yes"), "of", len(s1rows), "related:", len(rel))


# ------------------------------------------------------------------ part 3: vault

# class / field names: the brief's keywords (grab + foot only as field names: as row names they
# select the on-board grab / footplant tricks); "mount" not "mountain", "walk" not side/catwalk
VAULT_KW = re.compile(r"offboard|off_board|biped|locomot|hippy|(?<!side)(?<!cat)(?<!air)walk|dismount|mount(?!ain)|"
                      r"footstep|foot_step|landingondeck|feetik|moveobject|shove|cloth(?!ing|es)|retrieve", re.I)
FIELD_KW = re.compile(VAULT_KW.pattern + r"|grab|foot(?!age|y|plant|print)", re.I)
ROW_KW = re.compile(VAULT_KW.pattern + r"|^foot$|^hom_foot$|^foot_steps$", re.I)
# hand relevance for single-player OffBoard in Skate 1 (see README)
CORE = {"physics_state_offboard", "physics_state_offboard_air", "physics_state_offboard_jump",
        "physics_state_offboard_pushing", "physics_biped", "physics_landingondeck", "physics_feetik",
        "physics_skatecontroller", "anim_moveobjects", "anim_motion", "aud_clothing", "aud_general",
        "camera_shots", "physics_airstates", "physics_jump", "physics_wipeout", "scoring2_states",
        "physics_skeletonik", "physics_skeleton", "aud_speecheventtuning", "aud_interactive", "rumble",
        "aud_material", "aud_randomeqtuning", "aud_splicer", "physics_animation"}
NOISE = {"world"}     # MountBigFile = mounting a .big file
PED = {"livingworld", "livingworld_entities", "livingworld_entities_locomotion", "livingworld_entity_animation",
       "livingworld_vehicle_characteristics", "ai_skater", "ai_skater_profiles"}


def attrib_names():
    p = os.path.join(REX, "SkateToolkit", "skate_toolkit", "data", "attrib_names.txt")
    n = vault.Names()
    n.add_many(open(p, encoding="utf-8").read().split("\n"))
    return n


def class_names_from_report(txt):
    return sorted(set(re.findall(r"^/([^/\n]+)\.class/", txt, re.M)))


def dump_class_rows(db, cname, only_rows=None):
    cid = vault.string_hash64(cname)
    if cid not in db.classes:
        return None, None
    fields = db.fields(cid)
    rows = []
    for kid in db.class_collections(cid):
        rn = db.names(kid)
        if only_rows and not only_rows(rn):
            continue
        h = db.collection_header(cid, kid)
        par = db.names(h["parent"]) if h["parent"] else ""
        for f in fields:
            try:
                src, val = vault.resolve_value(db, cid, kid, f)
            except Exception as ex:  # noqa: BLE001
                src, val = "error", repr(ex)
            if src is None:
                continue
            raw = ""
            if "GraphData" in f.type and isinstance(val, str) and re.fullmatch(r"[0-9a-f]+", val or "x"):
                raw = val
                val = graph_text(f.type, bytes.fromhex(val))
            if isinstance(val, float):
                val = repr(val)
            elif isinstance(val, list):
                val = ",".join(fmt(x) if isinstance(x, float) else str(x) for x in val)
            rows.append([rn, par, f.name, f.type, src, val, raw])
    return fields, rows


def graph_text(type_name, b):
    """Sk8::PointGraphDataN = {f32 x[N], f32 y[N]}; Sk8::PointNegGraphDataN = {f32 xmin, ymin, xmax,
    ymax, x[N], y[N]} (layout read from the values: x ascending, sizes 16+8N*4 / 8N*4)."""
    v = struct.unpack(">%df" % (len(b) // 4), b[:len(b) // 4 * 4])
    h = ()
    if "Neg" in type_name:
        h, v = v[:4], v[4:]
    n = len(v) // 2
    out = "x=[%s] y=[%s]" % (",".join(fmt(x) for x in v[:n]), ",".join(fmt(y) for y in v[n:2 * n]))
    return ("range=[%s] " % ",".join(fmt(x) for x in h) if h else "") + out


def run_vault():
    names = attrib_names()
    a = big.open_big(DB_BIG)
    rep = a.read("data/db/skaterschema_summaryreport.txt").decode("latin-1")
    for c in class_names_from_report(rep):
        names.add(c)
    for line in re.findall(r"^/[^\n]+\.xml", rep, re.M):
        for part in line.strip("/").replace(".class", "").replace(".xml", "").split("/"):
            names.add(part)
    db = vault.load_skate3(DB_BIG, names)
    classes = class_names_from_report(rep)
    img = open(IMAGE, "rb").read() if IMAGE else b""

    def img_addrs(s):
        return ",".join("%08X" % (IMAGE_BASE + m.start()) for m in re.finditer(re.escape(s.encode()) + rb"\0", img)
                        if img[m.start() - 1:m.start()] == b"\0")[:200]

    summary = []
    os.makedirs(os.path.join(OUT, "vault"), exist_ok=True)
    # 1) classes whose name matches, 2) rows of other classes whose name matches, 3) fields whose name matches
    for c in classes:
        cid = vault.string_hash64(c)
        if cid not in db.classes:
            continue   # class listed in the report only (lives in another vault of db.big)
        fields = db.fields(cid)
        rowsn = [db.names(k) for k in db.class_collections(cid)]
        cls_hit = bool(VAULT_KW.search(c))
        row_hits = [r for r in rowsn if ROW_KW.search(r)]
        fld_hits = [f.name for f in fields if FIELD_KW.search(f.name)]
        if not (cls_hit or row_hits or fld_hits) or c in NOISE:
            continue
        if cls_hit:
            sel, why = None, "class name"
        elif row_hits:
            sel, why = (lambda rn, s=set(row_hits): rn in s), "row name"
        else:
            sel, why = (lambda rn: True), "field name"
        fl, rows = dump_class_rows(db, c, sel)
        rel = "core" if c in CORE else "pedestrian/ai" if c in PED else "related"
        summary.append([c, rel, why, len(fields), len(rowsn), len(rows),
                        ",".join(row_hits) if (row_hits and not cls_hit) else "(all %d)" % len(rowsn),
                        ",".join(fld_hits)])
        tsv(os.path.join("vault", "vault_%s.tsv" % c), ["row", "parent_row", "field", "type", "source", "value", "raw_hex(graphs)"], rows)
        tsv(os.path.join("vault", "schema_%s.tsv" % c), ["field", "type", "offset", "size", "max_count", "flags", "align", "key"],
            [[f.name, f.type, f.offset, f.size, f.max, "0x%X" % f.flags, f.align, "%016X" % f.key] for f in fl])
    tsv("vault_classes.tsv", ["class", "relevance", "matched_by", "fields", "rows", "values_dumped", "rows_dumped", "matching_fields"], summary)
    print("vault classes:", len(summary))

    # Skate 1 vault
    try:
        v1 = vault.Vault(open(os.path.join(SK1, "db", "skater.vlt"), "rb").read(), open(os.path.join(SK1, "db", "skater.bin"), "rb").read(), "skater")
        db1 = vault.Database([v1], attrib_names())
        s1 = []
        for c in classes + ["physics_state_offboard", "physics_biped"]:
            cid = vault.string_hash64(c)
            if cid in db1.classes and VAULT_KW.search(c):
                s1.append([c, "present", len(db1.fields(cid)), len(db1.class_collections(cid))])
        for c in [r[0] for r in summary]:
            cid = vault.string_hash64(c)
            s1.append([c, "present" if cid in db1.classes else "absent",
                       len(db1.fields(cid)) if cid in db1.classes else "", len(db1.class_collections(cid)) if cid in db1.classes else ""])
        seen, out = set(), []
        for r in s1:
            if r[0] not in seen:
                seen.add(r[0])
                out.append(r)
        # Skate 1 class names (resolved through the names list) matching the keywords
        for cid in db1.classes:
            n = db1.names(cid)
            if VAULT_KW.search(n) and n not in seen:
                out.append([n, "present (sk81 only)", len(db1.fields(cid)), len(db1.class_collections(cid))])
        tsv("vault_classes_skate1.tsv", ["class", "skate1", "fields", "rows"], out)
    except Exception as ex:  # noqa: BLE001
        print("skate1 vault:", ex)


# ------------------------------------------------------------------ part 4: audio

# token match (names split on _ / . - and camel case): footsteps, cloth, board rattle, offboard speech
AUD_TOKENS = ("foot", "footsteps", "footstep", "fstep", "step", "offboard", "bailoffboard", "cloth", "clothes", "rattle", "rattles", "board",
              "brd", "walk", "run", "runout", "land", "jump", "dismount", "mount", "shoe", "skateshoe", "scuff",
              "bodyslide", "hippy", "hippyjump", "grab", "push", "shove", "shovebrd", "shovesft", "shovesub",
              "foley", "squeaks", "scrapes", "drag", "skateboard", "stoprunning")


def aud_match(name):
    base = os.path.splitext(os.path.basename(name))[0]
    toks = [t.lower() for t in re.split(r"[_/.\-\s]+|(?<=[a-z])(?=[A-Z])", base) if t]
    hit = [t for t in toks if t in AUD_TOKENS]
    return ",".join(hit)


def scan_audio(root, game, rows):
    for dp, _, fns in os.walk(root):
        for fn in sorted(fns):
            p = os.path.join(dp, fn)
            rel = os.path.relpath(p, os.path.dirname(root)).replace("\\", "/")
            m = aud_match(fn)
            rows.append([game, rel, "", os.path.getsize(p), "file", m])
            if not fn.lower().endswith(".big"):
                continue
            try:
                a = big.open_big(p)
            except Exception as ex:  # noqa: BLE001
                rows[-1][5] = "open failed: %s" % ex
                continue
            rows[-1][4] = "file (%s, %d entries)" % (a.type, len(a.entries))
            speech_big = "speech" in fn.lower()
            for e in a.entries:
                m = aud_match(e.name)
                speech = re.match(r"(320|474)_", os.path.basename(e.name))
                if "livingworld" in fn.lower() and not re.search(r"offboard|foot|step", e.name, re.I):
                    continue      # pedestrian speech: only offboard / footstep lines
                if m or speech:
                    rows.append([game, rel, e.name, e.size, "speech" if (speech or speech_big) else "entry", m or "speech id"])


def run_audio():
    rows = []
    scan_audio(os.path.join(GAME, "audio"), "sk83", rows)
    scan_audio(os.path.join(SK1, "audio"), "sk81", rows)
    tsv("audio_files.tsv", ["game", "container", "entry", "size", "kind", "match"], rows)
    print("audio rows:", len(rows), collections.Counter((r[0], r[4].split(" ")[0]) for r in rows))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    what = sys.argv[1] if len(sys.argv) > 1 else "all"
    if what in ("anim", "all"):
        run_anim()
    if what in ("vault", "all"):
        run_vault()
    if what in ("audio", "all"):
        run_audio()
