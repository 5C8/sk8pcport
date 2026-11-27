"""Skate 3 OffBoard state-graph subtrees -> Skate 1 graph XML (lane F, deliverable 2).

python tools/data/graph_convert.py [--out data/out/graph]

Inputs (read only; session 30: no extracted copies, no source trees; full list + algorithm in README.md):
  Skate 1 miscload.big  data/state/{MotionGraph_OnBoard,ActionGraph_OnBoard}.xml + includes,
                        data/script/camera/Default_cameragraph.xml (+ includes), Default_definitions.lua
  retail Skate 3 miscload.big  the same graphs' XML sources (expanded here with the Skate 1 include rules;
                        equal to the shipped .stategraph) and the three .stategraph files (OffBoard
                        subtrees + entry points, ported from the decomp's extract_offboard_graphs.py)
  tables/graph_*        code-derived names (graph_tables.py); the anim build's clip_names.txt;
                        Skate 1 anim.big + retail OffBoard.abin / OnBoard.abin (anim names, verifier);
                        camera shots: graph_camera_shots.py
Outputs (data/out/graph/):
  data/state/MotionGraph_OnBoard.xml, data/state/ActionGraph_OnBoard.xml,
  data/script/camera/Default_cameragraph.xml     merged graphs, includes expanded, one file each (the
                                                 paths the game opens; drop-in replacements)
  data/script/camera/offboard_shots.lua          Shot{} definitions the merged camera graph names that
                                                 Skate 1 lacks (tools/data/graph_camera_shots.py)
  merge_log.tsv     every edit made to Skate 1's graphs (graph, action, path, element, detail)
  verify.tsv        every verifier finding of the merged graphs (graph_verify.py), with "baseline" =
                    the same finding exists in Skate 1's unmodified graphs
  names_to_add.tsv  condition / behaviour / hook / intent / attribute / param / enum values the merged
                    XML needs that Skate 1 code lacks
  report.md         summary

Dialect: Skate 1's StateParser is the same as sk83's (state / transition / expression / condition /
behaviour / hook / param / include with $PARAM$ text substitution, see graph_xml.py); the expansion
of the sk83 sources with the Skate 1 rules reproduces sk83's compiled .stategraph element for element,
so the sk83 subtrees are taken over unchanged. The outputs are written expanded (no includes):
Skate 1's own include templates are instantiated as its parser would, and the OffBoard entry points
that sk83 put inside templates (grab ToOffBoard states, Runout / Jumpout transitions) can be added per
instance. Policy attributes ("Priority") are not read by Skate 1 (priority order = child order).
"""

import argparse
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import graph_xml as G  # noqa: E402
import graph_verify as V  # noqa: E402
import graph_names as N  # noqa: E402
import graph_mod as M  # noqa: E402

import graph_source as GS  # noqa: E402

# Session 30: the graphs come straight from the archives (graph_source.py), no extracted copies:
S1 = GS.SK1_MISCLOAD                                      # Skate 1 miscload.big (Xbox; the PC copy is identical)
S3 = GS.RETAIL_MISCLOAD                                   # retail Skate 3 miscload.big

GRAPHS = {
    "motion": ("state/MotionGraph_OnBoard.xml", "data/state/MotionGraph_OnBoard.xml"),
    "action": ("state/ActionGraph_OnBoard.xml", "data/state/ActionGraph_OnBoard.xml"),
    "camera": ("script/camera/Default_cameragraph.xml", "data/script/camera/Default_cameragraph.xml"),
}
REF_GRAPH = {"MotionGraph_OnBoard": "motion", "ActionGraph_OnBoard": "action", "Default_cameragraph": "camera"}
# sk83 camera variant taken for Skate 1's single game camera (sk83 CameraLow = IsCameraTypeActive type 0,
# the default camera; CameraHigh is the optional high camera)
CAMERA_VARIANT = "CameraLow"
# A state Skate 1 lacks is copied from sk83 only when it is part of getting on / off the board (the
# entry refs also touch sk83-only features: dark slides, handplants, one-foot / no-foot grabs, finger
# flips, superman; those are skipped and logged)
OFFB_STATE = re.compile(r"(?i)offboard|hippyjump|landingonboard|dismount|mount|droppingin|runout|jumpout")
# Skate 3 ON-board behaviour is out of scope (DECISIONS: Skate 1 skating stays as it is): an entry ref that would
# add one to a state reachable while skating is skipped (logged "skip_sk83_onboard"):
#   - hippy jumps / hurdles (Motion.OnBoard.HippyJump, the Push -> HippyJump and Action OnBoard -> OBGround.HippyJump
#     transitions): a hippy jump is jumping off and back onto a rolling board, a Skate 3 skating move
#   - MonitorUnderflip (sk83 underflip scoring bits on the flip tricks)
#   - sk83's extra wipeout conditions on Skate 1's grab cycles (PhysicsWantsWipeOut / PhysicsWantsRunout; the
#     physics-triggered runouts are not ported either)
ONBOARD_SK83 = re.compile(r"(?i)hippyjump|hippyhurdl|MonitorUnderflip")


def is_sk83_onboard(path, tag, attrs):
    if ONBOARD_SK83.search(path) or ONBOARD_SK83.search(attrs):
        return True
    if tag == "condition" and path.startswith("Motion.OnBoard.") and re.search(r"PhysicsWantsRunout|PhysicsWantsWipeOut", attrs):
        return True
    return False


class Log:
    def __init__(self):
        self.rows = []

    def __call__(self, graph, action, path, elem, detail=""):
        self.rows.append((graph, action, path, elem, detail))


def short(e):
    return "<%s %s>" % (e.tag, " ".join("%s=%s" % a for a in e.attrs))


def child_index_after(parent, s83_parent, s83_child, tag="state"):
    """Index in parent where a copy of s83_child goes: after the last sibling (same tag) that precedes it
    in sk83 and exists in parent (matched by name for states, by key otherwise); else before the first
    child of that tag; else at the end."""
    sib = [c for c in s83_parent.children if c.tag == tag]
    before = sib[:sib.index(s83_child)] if s83_child in sib else []
    best = None
    for b in before:
        for i, c in enumerate(parent.children):
            if c.tag != tag:
                continue
            if (tag == "state" and c.name == b.name) or (tag != "state" and c.key() == b.key()):
                best = i
    if best is not None:
        return best + 1
    firsts = [i for i, c in enumerate(parent.children) if c.tag == tag]
    if firsts:
        return firsts[0]
    # tags before states: behaviours / transitions / expression go before the first state
    if tag != "state":
        st = [i for i, c in enumerate(parent.children) if c.tag == "state"]
        if st:
            return st[0]
    return len(parent.children)


def own_elements(state):
    """Elements that belong to a state itself (not to child states)."""
    out = []

    def walk(e):
        for c in e.children:
            if c.tag == "state":
                continue
            out.append(c)
            walk(c)
    walk(state)
    return out


def parse_attrs(s):
    return [(m.group(1), m.group(2)) for m in re.finditer(r"(\w+)=(.*?)(?= \w+=|$)", s)]


def container_of(el):
    """(kind, key) of the node an expression-element belongs to: ("state", None) or ("transition", target)."""
    e = el.parent
    while e is not None and e.tag == "expression":
        e = e.parent
    if e is None:
        return None, None
    if e.tag == "state":
        return "state", None
    if e.tag == "transition":
        return "transition", e.get("target")
    return e.tag, None


def find_container(state, kind, key):
    if kind == "state":
        return state
    for c in state.children:
        if c.tag == "transition" and c.get("target") == key:
            return c
    return None


def root_expression(node):
    for c in node.children:
        if c.tag == "expression":
            return c
    return None


def apply_entry_points(graph, s1root, s83root, refs, log, copied):
    """Adds the sk83 elements outside the OffBoard subtrees that refer to OffBoard (lane E's
    outside_refs.tsv) to the Skate 1 graph, where Skate 1 has the state they live in."""
    order = {"state": 0, "transition": 1, "behaviour": 2, "condition": 3}
    refs = sorted(refs, key=lambda r: (order.get(r[2], 9), r[1].count(".")))
    for _, path, tag, attrs in refs:
        if is_sk83_onboard(path, tag, attrs):
            log(graph, "skip_sk83_onboard", path, tag, attrs)
            continue
        s83st = G.by_path(s83root, path)
        if s83st is None:
            log(graph, "skip_no_sk83_state", path, tag, attrs)
            continue
        want = parse_attrs(attrs)
        cand = [e for e in own_elements(s83st) if e.tag == tag and all(e.get(k) == v for k, v in want)]
        if not cand:
            log(graph, "skip_sk83_element_not_found", path, tag, attrs)
            continue
        if any(G.is_descendant(c, s83st) for c in copied) or any(path == G.state_path(c) or path.startswith(G.state_path(c) + ".") for c in copied):
            log(graph, "covered_by_copied_state", path, tag, attrs)
            continue
        s1st = G.by_path(s1root, path)
        if s1st is None:
            # the deepest existing ancestor; copy the missing state only when it is the ref's own state
            parts = path.split(".")
            anc, k = s1root, 1
            while k < len(parts):
                nxt = G.by_path(s1root, ".".join(parts[:k + 1]))
                if nxt is None:
                    break
                anc, k = nxt, k + 1
            if k == len(parts) - 1 and OFFB_STATE.search(parts[-1]):
                src = G.by_path(s83root, path)
                cp = src.clone()
                anc.insert(child_index_after(anc, src.parent, src), cp)
                copied.append(cp)
                log(graph, "copy_state", path, "state", "whole sk83 state (%d states) into Skate 1 %s" % (
                    sum(1 for _ in cp.iter("state")), G.state_path(anc)))
            else:
                log(graph, "skip_no_skate1_state", path, tag,
                    "Skate 1 has no %s (sk83-only feature, not an on/off-board state); ref: %s" % (".".join(parts[:k + 1]), attrs))
            continue
        for el in cand[:1]:
            if tag in ("transition", "behaviour") and el.parent is s83st:
                if any(c.same(el) for c in s1st.children):
                    log(graph, "already_present", path, tag, attrs)
                    continue
                if tag == "transition":
                    _parent(s1root)
                    if G.find(s1st, el.get("target")) is None and not OFFB_STATE.search(el.get("target")):
                        log(graph, "skip_target_sk83_only", path, short(el), "target %s is an sk83-only state" % el.get("target"))
                        continue
                    old = find_container(s1st, "transition", el.get("target"))
                    if old is not None:
                        i = s1st.children.index(old)
                        s1st.children[i] = el.clone()
                        s1st.children[i].parent = s1st
                        log(graph, "replace_transition", path, short(el), "was " + G.to_text(old).replace("\n", " "))
                        continue
                cp = el.clone()
                s1st.insert(child_index_after(s1st, s83st, el, tag), cp)
                log(graph, "add_" + tag, path, short(el))
            elif tag == "condition" or el.parent.tag in ("expression", "transition"):
                kind, key = container_of(el)
                s83c = find_container(s83st, kind, key)
                s1c = find_container(s1st, kind, key)
                if s1c is None:
                    log(graph, "skip_container_missing", path, tag, "%s %s not in Skate 1; ref %s" % (kind, key, attrs))
                    continue
                e83, e1 = root_expression(s83c), root_expression(s1c)
                if e1 is not None and e83 is not None and e1.same(e83):
                    log(graph, "already_present", path, tag, attrs)
                    continue
                new = e83.clone()
                if e1 is not None:
                    i = s1c.children.index(e1)
                    s1c.children[i] = new
                    new.parent = s1c
                else:
                    s1c.insert(0, new)
                log(graph, "replace_expression", path + ("" if kind == "state" else " -> " + str(key)), short(el),
                    "old: " + (G.to_text(e1).replace("\n", " ") if e1 is not None else "(none)") +
                    " | new: " + G.to_text(new).replace("\n", " "))
            else:
                log(graph, "skip_unhandled", path, tag, attrs)


def read_refs():
    """lane E's outside_refs.tsv rows, computed from the retail .stategraph files (graph_source.outside_refs)."""
    return GS.outside_refs()


def drop_transitions(root, target, graph, log):
    n = 0
    for el in list(root.iter("transition")):
        if el.get("target") == target:
            el.parent.remove(el)
            n += 1
    if n:
        log(graph, "drop_transition", target, "transition", "%d transitions to the debug-only state %s (its condition "
            "IsInDebugAnimationsMode and the debuganimations.xml include are not shipped)" % (n, target))


def rename_shadowing_states(graph, s1root, s83root, log):
    """sk83 renamed the grab states' own "Dismount" child to "DismountTrans" so that "Dismount.*" targets
    inside the grabs reach Motion.Dismount (State::Find stops at the first state of a name walking up and
    does not backtrack). Rule: a Skate 1 state N whose parent path exists in sk83 where sk83 has no child
    N but a child N + "Trans" is renamed, and every transition that resolved to it (or below it) before the
    rename gets its target rewritten."""
    _parent(s1root)
    resolved = {}
    for t in s1root.iter("transition"):
        st = G.owner_state(t)
        resolved[id(t)] = G.find(st, t.get("target") or "")
    renamed = []
    for st in list(s1root.iter("state")):
        par = st.parent
        if par is None or par.tag != "state":
            continue
        p83 = G.by_path(s83root, G.state_path(par))
        if p83 is None:
            continue
        names83 = {c.name for c in p83.states()}
        if st.name not in names83 and (st.name + "Trans") in names83 and st.name + "Trans" not in {c.name for c in par.states()}:
            renamed.append((st, st.name))
            log(graph, "rename_state", G.state_path(st), "state", "%s -> %sTrans (as sk83)" % (st.name, st.name))
            st.set("name", st.name + "Trans")
    if not renamed:
        return
    rset = {id(s_): old for s_, old in renamed}
    n = 0
    for t in s1root.iter("transition"):
        r = resolved.get(id(t))
        if r is None:
            continue
        # the renamed state on r's ancestor chain (r itself or above)
        e = r
        while e is not None and id(e) not in rset:
            e = e.parent
        if e is None:
            continue
        tgt = t.get("target")
        parts = tgt.split(".")
        old = rset[id(e)]
        if old in parts:
            parts[parts.index(old)] = old + "Trans"
            t.set("target", ".".join(parts))
            n += 1
    log(graph, "retarget", "", "transition", "%d transitions retargeted to the renamed states" % n)


def close_targets(graph, s1root, s83root, log, copied):
    """Copies sk83 states that transitions of the merged graph target but Skate 1 lacks, when their parent
    exists in Skate 1 and they are on/off-board states (OFFB_STATE); repeats until nothing changes."""
    for _ in range(10):
        _parent(s1root)
        changed = False
        for t in list(s1root.iter("transition")):
            st = G.owner_state(t)
            tgt = t.get("target") or ""
            if G.find(st, tgt) is not None:
                continue
            st83 = G.by_path(s83root, G.state_path(st))
            if st83 is None:
                continue
            r83 = G.find(st83, tgt)
            if r83 is None:
                continue
            # copy the first state on r83's path that Skate 1 lacks
            chain = []
            e = r83
            while e is not None and e.tag == "state":
                chain.append(e)
                e = e.parent
            for e in reversed(chain):
                if G.by_path(s1root, G.state_path(e)) is None:
                    par = G.by_path(s1root, G.state_path(e.parent))
                    if par is None or not OFFB_STATE.search(G.state_path(e)):
                        break
                    cp = e.clone()
                    par.insert(child_index_after(par, e.parent, e), cp)
                    copied.append(cp)
                    log(graph, "copy_target_state", G.state_path(e), "state", "target of %s in %s (%d states)" % (
                        tgt, G.state_path(st), sum(1 for _ in cp.iter("state"))))
                    changed = True
                    break
        if not changed:
            return


def close_mg_intents(action1, action83, motion1, log):
    """Motion-graph intents the merged motion graph reads (HasIntent / AttachIntent intent=) that no
    action-graph behaviour produces: copies the sk83 Action root / OnBoardGeneral behaviour that
    produces it (CreateMGIntentFromAGIntent / CreateConstMGIntent MGIntent=X) to the same place."""
    produced = {v.lower() for el in action1.iter("behaviour") for k, v in el.attrs if k == "MGIntent"}
    used = set()
    for el in motion1.iter():
        if el.tag in ("condition", "behaviour") and (el.name or "").lower() in ("hasintent", "attachintent") and el.get("intent"):
            used.add(el.get("intent"))
    for it in sorted(used):
        if it.lower() in produced:
            continue
        for holder in ("Action", "Action.OnBoardGeneral"):
            h83 = G.by_path(action83, holder)
            src = [c for c in h83.children if c.tag == "behaviour" and (c.get("MGIntent") or "").lower() == it.lower()]
            if src:
                h1 = G.by_path(action1, holder)
                cp = src[0].clone()
                h1.insert(child_index_after(h1, h83, src[0], "behaviour"), cp)
                produced.add(it.lower())
                log("action", "add_intent_producer", holder, short(cp), "motion graph reads MG intent %s" % it)
                break


def merge(log):
    s1, s3, stats = {}, {}, {}
    for g, (rel, _) in GRAPHS.items():
        st1, st3 = {}, {}
        s1[g] = GS.load_graph(S1, rel, stats=st1)
        s3[g] = GS.load_graph(S3, rel, stats=st3, missing_ok=True)
        stats[g] = (st1, st3)
        for er in st1.get("errors", []):
            log(g, "skate1_parse_error_fixed", rel, "", er + " (rwxml stops there; the expanded output is well formed)")
    base = {g: s1[g].clone() for g in s1}
    for g in base:
        _parent(base[g])

    # the compiled .stategraph subtrees (lane E's extracts) must be the expanded XML graph's own (sanity)
    GS.check_subtrees(s3)

    refs = collections.defaultdict(list)
    for r in read_refs():
        refs[REF_GRAPH[r[0]]].append(r)

    # ---------------- motion: Mount, Dismount, OffBoard first under Motion (sk83 order)
    m1, m3 = s1["motion"], s3["motion"]
    first_state = next(i for i, c in enumerate(m1.children) if c.tag == "state")
    copied = {"motion": [], "action": [], "camera": []}
    for k, nm in enumerate(("Mount", "Dismount", "OffBoard")):
        cp = G.by_path(m3, "Motion." + nm).clone()
        m1.insert(first_state + k, cp)
        copied["motion"].append(cp)
        log("motion", "add_subtree", "Motion." + nm, "state", "%d states (sk83 subtree, unchanged)" % sum(1 for _ in cp.iter("state")))
    drop_transitions(m1, "DebugAnimations", "motion", log)

    # ---------------- action: OnBoardGeneral wrap + OffBoard
    a1, a3 = s1["action"], s3["action"]
    obg3 = G.by_path(a3, "Action.OnBoardGeneral")
    obg = G.Elem("state", list(obg3.attrs))
    for c in obg3.children:
        if c.tag != "state":
            obg.append(c.clone())
    s1_states = {c.name: c for c in a1.children if c.tag == "state"}
    pos = None
    for c in obg3.children:
        if c.tag != "state":
            continue
        if c.name in s1_states and c.name in ("ForceBrake", "NoInputBrake", "OnBoard"):
            el = s1_states[c.name]
            if pos is None:
                pos = a1.children.index(el)
            a1.remove(el)
            obg.append(el)
            log("action", "wrap_state", "Action." + c.name, "state", "moved under Action.OnBoardGeneral")
        else:
            cp = c.clone()
            obg.append(cp)
            copied["action"].append(cp)
            log("action", "add_state", "Action.OnBoardGeneral." + c.name, "state", "sk83 state (%d states)" % sum(1 for _ in cp.iter("state")))
    a1.insert(pos, obg)
    log("action", "add_wrapper", "Action.OnBoardGeneral", "state", "with its sk83 own elements: " +
        "; ".join(short(c) for c in obg3.children if c.tag != "state"))
    ob3 = G.by_path(a3, "Action.OffBoard").clone()
    a1.insert(a1.children.index(obg) + 1, ob3)
    copied["action"].append(ob3)
    log("action", "add_subtree", "Action.OffBoard", "state", "%d states" % sum(1 for _ in ob3.iter("state")))
    _parent(a1)

    # ---------------- camera: OffBoard before OnBoard (sk83 order: WipeOut, OffBoard, ..., OnBoard)
    c1, c3 = s1["camera"], s3["camera"]
    cam = G.by_path(c3, "Camera.%s.OffBoard" % CAMERA_VARIANT).clone()
    first_state = next(i for i, c in enumerate(c1.children) if c.tag == "state")
    c1.insert(first_state, cam)
    copied["camera"].append(cam)
    log("camera", "add_subtree", "Camera.OffBoard", "state", "sk83 Camera.%s.OffBoard (%d states)" % (
        CAMERA_VARIANT, sum(1 for _ in cam.iter("state"))))

    # ---------------- entry points
    for g in ("action", "motion"):
        apply_entry_points(g, s1[g], s3[g], refs[g], log, copied[g])
    for g in s1:
        rename_shadowing_states(g, s1[g], s3[g], log)
        close_targets(g, s1[g], s3[g], log, copied[g])
        _parent(s1[g])
    close_mg_intents(s1["action"], s3["action"], s1["motion"], log)
    _parent(s1["action"])
    return s1, s3, base, stats


def _parent(e, p=None):
    e.parent = p
    for c in e.children:
        _parent(c, e)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=N._paths.out("graph"))
    ap.add_argument("--mod", action="store_true", help="OffBoard as a mod: rename the rows that use keys / values "
                    "Skate 1's classes do not know to the OB_ subclasses (graph_mod.py), write ob_renames.tsv, "
                    "ob_class_keys.tsv, factory_names_to_add.tsv")
    a = ap.parse_args()
    log = Log()
    merged, s3, base, stats = merge(log)
    os.makedirs(a.out, exist_ok=True)
    ren = None
    if a.mod:
        ren = M.apply(merged, log)
        probs = M.check_complete(merged, base, N.skate1_factories()[0])
        if probs:
            raise SystemExit("graph_mod: rows on Skate 1 classes with unhandled keys:\n  " + "\n  ".join(probs))
        M.write_tables(a.out, ren)
        V.MOD_NAMES.update(M.mod_names())

    import graph_camera_shots as CS
    if getattr(CS, "S1_DEFS", None) and not os.path.exists(CS.S1_DEFS):
        # graph_camera_shots (HEAD) reads Skate 1's Default_definitions.lua from the decomp's extracted copy: give it
        # the Skate 1 miscload.big member instead (the same bytes), through a scratch file
        import tempfile
        defs = os.path.join(tempfile.mkdtemp(prefix="offboard_graph_"), "Default_definitions.lua")
        with open(defs, "wb") as f:
            f.write(GS.read_member(S1, "data/script/camera/Default_definitions.lua"))
        CS.S1_DEFS = defs
    need = set()
    for el in merged["camera"].iter("behaviour"):
        for k, v in el.attrs:
            if re.fullmatch(r"shot\d+", k):
                need.add(v)
    for el in merged["camera"].iter("condition"):
        for k, v in el.attrs:
            if re.fullmatch(r"shot\d+", k):
                need.add(v)
    # No High Cam coupling: the off-board camera is always sk83's low graph's (High Cam is the on-board high camera only;
    # sk83's cameragraph_high.xml off-board shots high_offboard_ground / high_runout are not converted).
    have = N.skate1_camera_shots()
    missing = sorted(s for s in need if s.lower() not in have)
    shot_rep = CS.write_shots(missing, os.path.join(a.out, "data", "script", "camera"))

    hdr = ["Skate 1 graph with the Skate 3 OffBoard subtrees merged in (lane F, tools/data/graph_convert.py).",
           "Includes expanded with Skate 1's StateParser rules; attribute values raw (the game does not decode entities)."]
    for g, (rel, outrel) in GRAPHS.items():
        G.write_graph(merged[g], os.path.join(a.out, outrel), hdr)
        # re-read the written file exactly as the game will (rwxml port), to prove it parses
        st = {}
        back = G.load_graph(os.path.join(a.out, outrel), stats=st)
        if not back.same(merged[g]) or st.get("errors"):
            raise SystemExit("re-read of %s differs / errors %s" % (outrel, st.get("errors")))

    # verify merged + baseline
    rows = []
    new_shots = [s for s in missing if shot_rep.get(s, {}).get("written")]
    for g in GRAPHS:
        act = merged["action"] if g == "motion" else None
        bact = base["action"] if g == "motion" else None
        f = V.verify(merged[g], g, act, extra_shots=new_shots)
        b = V.verify(base[g], g, bact)
        bkeys = {(x[0], x[3]) for x in b}
        f = [sk83_parity(x, s3) for x in f]
        for x in f:
            rows.append((g,) + x + ("baseline" if (x[0], x[3]) in bkeys else "new",))
    with open(os.path.join(a.out, "verify.tsv"), "w", encoding="utf-8", newline="\n") as fo:
        fo.write("graph\tcategory\tseverity\tpath\twhat\tdetail\torigin\n")
        for r in rows:
            fo.write("\t".join(str(x) for x in r) + "\n")
    with open(os.path.join(a.out, "merge_log.tsv"), "w", encoding="utf-8", newline="\n") as fo:
        fo.write("graph\taction\tpath\telement\tdetail\n")
        for r in log.rows:
            fo.write("\t".join(str(x).replace("\t", " ") for x in r) + "\n")
    write_names_to_add(rows, a.out)
    if a.mod:
        write_factory_names(rows, merged, a.out)
    write_anim_names(merged, base, a.out)
    write_report(a.out, merged, base, log, rows, stats, missing, shot_rep)
    print("written", a.out)


def sk83_parity(x, s3):
    """Downgrades a finding to info when sk83 has the same gap (dead references in the shipped data)."""
    cat, sev, path, what, det = x
    if sev != "error":
        return x
    an = N.anim_names()
    sk83_records = set(an["offboard_kinds"]) | an["sk83_onboard"]
    if cat == "anim":
        v = what.split("=", 1)[-1].upper()
        if v not in sk83_records:
            return (cat, "info", path, what, det + "; missing in sk83 too (dead reference in the shipped graph)")
    if cat == "attribute":
        v = what.split(" ", 1)[-1].upper()
        if v not in sk83_records and v not in an["attrs_offboard"]:
            return (cat, "info", path, what, det + "; not set in sk83 either (dead reference)")
    if cat == "intent" and what.startswith("MG intent"):
        v = what.split(" ")[-1].lower()
        prod = {val.lower() for el in s3["action"].iter("behaviour") for k, val in el.attrs if k == "MGIntent"}
        if v not in prod:
            return (cat, "info", path, what, det + "; sk83 does not produce it either (AttachIntent of an absent intent "
                    "attaches nothing)")
    return x


def write_anim_names(merged, base, out):
    """anim_names_needed.tsv: every animation / node name the merged graphs name that the unmodified Skate 1
    graphs do not, and where it resolves (for the anim DB converter: what SkaterOffBoardDB must hold)."""
    an = N.anim_names()

    def names(root):
        c = collections.Counter()
        for el in root.iter():
            for k, v in el.attrs:
                if el.tag in ("behaviour", "condition") and (k in V.ANIM_KEYS or V.ANIM_KEY_RE.search(k)) and v:
                    c[v.upper()] += 1
            if el.tag == "condition" and (el.name or "").lower() in ("hasanimattribute", "isplayinganim"):
                for k in ("attribute", "anim"):
                    v = el.get(k)
                    if v and v.upper() in set(an["offboard_kinds"]) | an["sk83_onboard"] | an["skate1"]:
                        c[v.upper()] += 1
        return c
    old = collections.Counter()
    for g in ("motion", "action"):
        old += names(base[g])
    new = collections.Counter()
    for g in ("motion", "action"):
        new += names(merged[g])
    kinds = {2: "clip", 3: "pose", 6: "BlendSpace", 7: "PhaseBlend", 8: "SwitchNode", 11: "SelectionSpace"}
    with open(os.path.join(out, "anim_names_needed.tsv"), "w", encoding="utf-8", newline="\n") as fo:
        fo.write("name\tuses\tresolves_in\tsk83_kind\n")
        for nm in sorted(new):
            if nm in old:
                continue
            if nm in an["offboard"]:
                where = "SkaterOffBoardDB (%s)" % ("clip_names.txt" if os.path.exists(N.CLIP_NAMES) else "sk83 OffBoard.abin, clip_names.txt not written yet")
            elif nm in an["skate1"]:
                where = "Skate 1 animationDB"
            elif nm in an["sk83_onboard"]:
                where = "sk83 OnBoard.abin only: add to SkaterOffBoardDB"
            else:
                where = "MISSING (also in sk83)"
            kind = kinds.get(an["offboard_kinds"].get(nm), "") if nm in an["offboard_kinds"] else ""
            fo.write("%s\t%d\t%s\t%s\n" % (nm, new[nm], where, kind))


def write_factory_names(rows, merged, out):
    """factory_names_to_add.tsv: every condition / behaviour / hook name of the merged graphs that Skate 1 does
    not register (the mod registers them in OnBoot), with the graphs that use it and its row count."""
    uses = collections.defaultdict(collections.Counter)
    for g, root in merged.items():
        for el in root.iter():
            if el.tag in ("condition", "behaviour", "hook"):
                uses[(el.tag, (el.name or "").lower())][g] += 1
    seen = {}
    for g, cat, sev, path, what, det, origin in rows:
        if cat == "factory" and sev in ("port", "error"):
            seen[(path, what.lower())] = (path, what, det)
    with open(os.path.join(out, "factory_names_to_add.tsv"), "w", encoding="utf-8", newline="\n") as fo:
        fo.write("kind\tname\tstatus\tgraphs\trows\n")
        for k in sorted(seen, key=lambda k: (seen[k][2] == "mod_subclass", k)):
            kind, name, det = seen[k]
            u = uses[k]
            fo.write("%s\t%s\t%s\t%s\t%d\n" % (kind, name, det, ",".join("%s:%d" % x for x in sorted(u.items())),
                                                sum(u.values())))


def write_names_to_add(rows, out):
    seen = collections.OrderedDict()
    for g, cat, sev, path, what, det, origin in rows:
        if origin != "new" or sev not in ("port", "error"):
            continue
        if cat == "factory":
            key = (cat, path, what)       # path = element kind here
        elif cat == "param":
            key = (cat, re.sub(r"=.*", "", what), det if "compares" not in det else re.sub(r"=", " = ", what))
        else:
            key = (cat, what, "")
        if key not in seen:
            seen[key] = [g, cat, sev, what, det, 0]
        seen[key][5] += 1
    with open(os.path.join(out, "names_to_add.tsv"), "w", encoding="utf-8", newline="\n") as fo:
        fo.write("graph\tcategory\tseverity\tname\tdetail\tuses\n")
        for v in seen.values():
            fo.write("\t".join(str(x) for x in v) + "\n")


def write_report(out, merged, base, log, rows, stats, missing_shots, shot_rep):
    c = collections.Counter((r[0], r[1], r[2], r[6]) for r in rows)
    act = collections.Counter((r[0], r[1]) for r in log.rows)
    L = ["# Lane F: state graph XML for Skate 1", "",
         "Generated by `python tools/data/graph_convert.py`; do not edit by hand.", "",
         "## Files", "",
         "| file | states (Skate 1 -> merged) | bytes |", "|---|---|---|"]
    for g, (rel, outrel) in GRAPHS.items():
        p = os.path.join(out, outrel)
        L.append("| `%s` | %d -> %d | %d |" % (outrel, sum(1 for _ in base[g].iter("state")),
                                              sum(1 for _ in merged[g].iter("state")), os.path.getsize(p)))
    L += ["", "## Edits (merge_log.tsv)", "", "| graph | action | count |", "|---|---|---|"]
    for (g, a_), n in sorted(act.items()):
        L.append("| %s | %s | %d |" % (g, a_, n))
    L += ["", "## Verification (verify.tsv)", "",
          "severity: error = the game would assert / misbehave with this data as is; port = needs code the port adds "
          "(lane E to-add list or sk83-only class); ok = resolved. origin: baseline = the same finding exists in "
          "Skate 1's unmodified graphs.", "",
          "| graph | category | severity | origin | count |", "|---|---|---|---|---|"]
    for k, n in sorted(c.items()):
        L.append("| %s | %s | %s | %s | %d |" % (k + (n,)))
    an = N.anim_names()
    L += ["", "Animation names resolved against: %s (+ Skate 1 animationDB.abin); see anim_names_needed.tsv." % an["offboard_src"]]
    L += ["", "## Camera shots", "",
          "Skate 1 defines shots in Lua (script/camera/Default_definitions.lua, Shot{...}); Skate 3 in the vault "
          "class camera_shots. Shots the merged camera graph names that Skate 1 lacks: %s." % ", ".join(missing_shots),
          "Converted into `data/script/camera/offboard_shots.lua` (see that file's header): %s." % ", ".join(
              "%s=%s" % (k, v.get("status")) for k, v in shot_rep.items())]
    open(os.path.join(out, "report.md"), "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")


if __name__ == "__main__":
    main()
