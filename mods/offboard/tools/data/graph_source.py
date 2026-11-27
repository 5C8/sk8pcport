"""The graph build's game-data inputs, read straight from the player's archives (session 30).

Allowed inputs (nothing else may change the output bytes):
  retail Skate 3  <RETAIL_GAME>/big/miscload.big  members data/state/** and data/script/camera/** (XML sources
                  and the compiled .stategraph files)
  Skate 1         <SK1_DATA>/big/miscload.big     members data/state/**, data/script/camera/** (graph XML,
                  Default_definitions.lua); the PC copy (<converted PC data>\\big\\miscload.big) holds the same
                  113 members byte for byte (checked session 30)
The decomp repo's data/extracted copies are not read any more. What lane E's tools/extract_offboard_graphs.py
--retail derived from the .stategraph files (the OffBoard subtrees, outside_refs.tsv, the inventory's
in_skate1_factory column) is computed here, by a port of that script and of tools/stategraph_dump.py.
"""

import os
import re
import struct
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _paths  # noqa: E402
import graph_xml as G  # noqa: E402
import graph_tables as T  # noqa: E402

RETAIL_MISCLOAD = os.path.join(_paths.SRC_GAME, "big", "miscload.big")
SK1_MISCLOAD = _paths.SK1_MISCLOAD      # env OFFBOARD_SK1_MISCLOAD (e.g. the PC copy) else <SK1_DATA>/big/miscload.big
GRAPH_PREFIXES = ("data/state/", "data/script/camera/")

_arcs = {}


def _big():
    sys.path.insert(0, os.path.join(_paths.REX, "SkateToolkit"))
    from skate_toolkit.formats import big
    return big


def members(path):
    """{lower member path: callable -> bytes} of the graph members of an archive."""
    if path not in _arcs:
        a = _big().open_big(path)
        m = {}
        for n in a.names():
            if n.lower().startswith(GRAPH_PREFIXES):
                m[n.lower()] = (lambda a=a, n=n: a.read(n))
        _arcs[path] = m
    return _arcs[path]


def read_member(path, member):
    return members(path)[member.lower()]()


def load_graph(arc, rel, stats=None, missing_ok=False):
    """Graph `rel` ("state/MotionGraph_OnBoard.xml") of archive `arc`, includes expanded (graph_xml rules)."""
    return G.load_graph(None, stats=stats, missing_ok=missing_ok, source=G.MemberSource(members(arc), "data/" + rel))


# ------------------------------------------------------------------ .stategraph (port of the decomp's stategraph_dump.py)

def read_stategraph(b):
    """Compiled sk8statecore .stategraph -> Elem tree. node = {tag\\0, u32 nattr, [key\\0 value\\0 u32 number u8
    isNumber] * nattr, u32 nchild, child * nchild}, big endian, latin-1 text. Attributes as a dict (a repeated key
    keeps its first position and its last value), as stategraph_dump's ElementTree did."""
    p = [0]

    def cstr():
        e = b.index(b"\0", p[0])
        v = b[p[0]:e].decode("latin-1")
        p[0] = e + 1
        return v

    def u32():
        v = struct.unpack_from(">I", b, p[0])[0]
        p[0] += 4
        return v

    def node():
        tag = cstr()
        attrs = {}
        for _ in range(u32()):
            k, v = cstr(), cstr()
            p[0] += 5
            attrs[k] = v
        el = G.Elem(tag, list(attrs.items()))
        for _ in range(u32()):
            el.append(node())
        return el
    r = node()
    assert p[0] == len(b), (p[0], len(b))
    return r


# ------------------------------------------------------------------ port of the decomp's extract_offboard_graphs.py

STATEGRAPHS = {"MotionGraph_OnBoard": "data/state/MotionGraph_OnBoard.stategraph",
               "ActionGraph_OnBoard": "data/state/ActionGraph_OnBoard.stategraph",
               "Default_cameragraph": "data/script/camera/Default_cameragraph.stategraph"}
SUBTREES = [
    ("motion_mount", "MotionGraph_OnBoard", "Motion.Mount"),
    ("motion_dismount", "MotionGraph_OnBoard", "Motion.Dismount"),
    ("motion_offboard", "MotionGraph_OnBoard", "Motion.OffBoard"),
    ("action_offboard", "ActionGraph_OnBoard", "Action.OffBoard"),
    ("action_trans_to_offboard", "ActionGraph_OnBoard", "Action.OnBoardGeneral.TransToOffBoard"),
    ("action_transitioning_to_offboard", "ActionGraph_OnBoard", "Action.OnBoardGeneral.TransitioningToOffBoard"),
    ("action_teleport_offboard", "ActionGraph_OnBoard", "Action.OnBoardGeneral.TeleportOffBoard"),
    ("action_trans_to_onboard", "ActionGraph_OnBoard", "Action.OnBoardGeneral.TransToOnBoard"),
    ("action_transitioning_to_onboard", "ActionGraph_OnBoard", "Action.OnBoardGeneral.TransitioningToOnBoard"),
    ("camera_low_offboard", "Default_cameragraph", "Camera.CameraLow.OffBoard"),
    ("camera_high_offboard", "Default_cameragraph", "Camera.CameraHigh.OffBoard"),
]
KEY = re.compile(r"offboard|^OB_|dismount|mount|locostate|IsHoldingSkateboard|hippy|LandingOnDeck|"
                 r"Toggle|^BR_|^NB_|^JBR|^JNB|GroundSlope|Locomotion|Walk|Run", re.I)


def stategraphs():
    """{graph name: root Elem} of the retail compiled graphs (Motion, Action, Camera order)."""
    if "sg" not in _arcs:
        _arcs["sg"] = {g: read_stategraph(read_member(RETAIL_MISCLOAD, m)) for g, m in STATEGRAPHS.items()}
    return _arcs["sg"]


def find_subtree(root, dotted):
    """extract_offboard_graphs.find: each path part is the FIRST descendant state (document order, any depth) of
    that name below the previous one."""
    parts = dotted.split(".")
    assert root.get("name") == parts[0]
    el = root
    for p in parts[1:]:
        nxt = None
        for c in el.iter("state"):
            if c is not el and c.get("name") == p:
                nxt = c
                break
        assert nxt is not None, dotted
        el = nxt
    return el


def _sg_path(el):
    out = []
    while el is not None:
        if el.tag == "state":
            out.append(el.get("name", "?"))
        el = el.parent
    return ".".join(reversed(out))


def outside_refs():
    """outside_refs.tsv rows [graph, state path, tag, attributes]: elements outside the OffBoard subtrees (not state /
    expression) with an attribute value (other than true / false) matching KEY, or a transition whose target's first
    part is OffBoard / Mount / Dismount. attributes = "k=v" joined by spaces. Built as the TSV text the decomp wrote
    and split back the way graph_convert read it (splitlines, tab split, rows with >= 4 fields)."""
    roots = stategraphs()
    sub = set()
    for _, g, path in SUBTREES:
        sub.update(id(e) for e in find_subtree(roots[g], path).iter())
    lines = ["graph\tstate path\ttag\tattributes"]
    for g, r in roots.items():
        for e in r.iter():
            if id(e) in sub or e.tag in ("state", "expression"):
                continue
            hit = any(KEY.search(v) for _, v in e.attrs if v not in ("true", "false"))
            if e.tag == "transition":
                hit = hit or (e.get("target") or "").split(".")[0] in ("OffBoard", "Mount", "Dismount")
            if hit:
                txt = " ".join("%s=%s" % kv for kv in e.attrs)
                lines.append("%s\t%s\t%s\t%s" % (g, _sg_path(e), e.tag, txt))
    rows = [l.split("\t") for l in "\n".join(lines).splitlines()[1:]]
    return [r for r in rows if len(r) >= 4]


def check_subtrees(xml_roots):
    """lane E's six subtree files had to equal the XML-expanded graph's states: now the compiled .stategraph subtree
    must equal graph_xml's expansion of the XML sources (same check, no extracted copies)."""
    sg = stategraphs()
    for g, path, sgname in (("motion", "Motion.OffBoard", "MotionGraph_OnBoard"), ("motion", "Motion.Mount", "MotionGraph_OnBoard"),
                            ("motion", "Motion.Dismount", "MotionGraph_OnBoard"), ("action", "Action.OffBoard", "ActionGraph_OnBoard"),
                            ("camera", "Camera.CameraLow.OffBoard", "Default_cameragraph"),
                            ("camera", "Camera.CameraHigh.OffBoard", "Default_cameragraph")):
        a = find_subtree(sg[sgname], path)
        b = G.by_path(xml_roots[g], path)
        if b is None or not a.same(b):
            raise SystemExit("retail .stategraph subtree %s differs from the expanded XML sources" % path)


def lane_e_to_add():
    """{kind: {lower: (name, name.lower() in decomp_repo_strings)}} for the condition / behaviour / hook names the
    OffBoard subtrees use that Skate 1 does not register (case-sensitive compare with the registered names, the
    inventory's in_skate1_factory = NO). Iteration as the inventory TSVs were written and read: graphs sorted,
    names sorted, last wins."""
    roots = stategraphs()
    total = defaultdict(Counter)
    for _, g, path in SUBTREES:
        for e in find_subtree(roots[g], path).iter():
            n = e.get("name")
            if e.tag in ("condition", "behaviour", "hook") and n:
                total[(e.tag, g)][n] += 1
    s1 = T.skate1_registered_names()
    rs = T.repo_strings()
    out = {}
    for kind in ("condition", "behaviour", "hook"):
        d = {}
        for (k, g), c in sorted(total.items()):
            if k != kind:
                continue
            for n in sorted(c):
                if n not in s1:
                    d[n.lower()] = (n, n.lower() in rs)
        out[kind] = d
    return out


def skate1_text(member):
    """A Skate 1 miscload.big text member as Python's text-mode open() read the extracted copy (latin-1,
    universal newlines)."""
    return read_member(SK1_MISCLOAD, member).decode("latin-1").replace("\r\n", "\n").replace("\r", "\n")
