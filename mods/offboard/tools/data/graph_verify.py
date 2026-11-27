"""Verifies a (merged) state graph the way Skate 1 will read it (lane F).

python tools/data/graph_verify.py GRAPH.xml [--kind motion|action|camera] [--action ACTION.xml]

Checks (each finding has a category; the converter writes them to data/out/graph/verify_*.tsv):
  structure    element parents as StateParser asserts them (transition/behaviour in a state, expression
               in a state / transition / expression, condition in an expression, hook in a transition),
               unknown elements, op in {and, or, not, none}, mask in {precond, always, postcond,
               sustain}, priority in {med, high, urgent}, active / interruptable values, depth / attribute
               limits (rwxml)
  target       every transition target and interruptable target resolves (State::Find), an
               interruptable target is an ancestor (State::Process asserts both)
  factory      every condition / behaviour / hook name: Skate 1 registers it (case-insensitive), or
               lane E's to-add list has it (and whether lane E has a draft), or only sk83 has it
  param        attribute keys the Skate 1 class does not read (case-sensitive; best effort from the
               class source), and values of string-compared keys outside the class's literals (e.g.
               PhysFilteredState state="offboard" asserts in Skate 1)
  anim         every animation name (PlayAnimation anim/switchAnim/noBoardAnim/..., Shove Selection,
               OffboardBodyTweakBlend, IsPlayingAnim, HasAnimAttribute attribute=<node>) resolves in
               the converted SkaterOffBoardDB or Skate 1's animationDB
  name         FastString limits of intent / attribute / anim names ([0-9A-Za-z_], <= 36 / 30 chars)
  intent       motion-graph intents (HasIntent / AttachIntent / IntentCompare ... intent=) are produced
               by an action-graph CreateMGIntent* behaviour or named in Skate 1 / lane source; action
               graph intents (HasAGIntent, CreateMGIntentFromAGIntent AGIntent=) are named in source
  attribute    attributes read (HasAttribute / HasAnimAttribute / AttributeCompare ... attribute=) are
               created in the graph (CreateAttribute attName, AttachIntent attr), are clip attributes, or
               are named in source
  shot         CameraChooseShot / IsPreviousShot shot names exist in Skate 1's Default_definitions.lua
               or in the converter's new shot file
"""

import argparse
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import graph_xml as G  # noqa: E402
import graph_names as N  # noqa: E402
import graph_params as P  # noqa: E402
import graph_tables as T  # noqa: E402

ANIM_KEYS = {"anim", "switchAnim", "noBoardAnim", "mirrorAnim", "Antic", "AnticBrd", "Selection", "SelectionBrd",
             "NbCycAnim", "NbIntoAnim", "BrCycAnim", "BrIntoAnim", "animName", "animation", "Anim"}
ANIM_KEY_RE = re.compile(r"(?i)anim")
INTENT_KEYS_MG = {("condition", "hasintent"): "intent", ("behaviour", "attachintent"): "intent",
                  ("condition", "intentcompare"): "intent", ("condition", "hasintentvalue"): "intent"}
MG_PRODUCERS = ("MGIntent",)
AG_KEYS = {("condition", "hasagintent"): "intent", ("behaviour", "createmgintentfromagintent"): "AGIntent",
           ("behaviour", "createmgtimeintentfromagintent"): "AGIntent", ("condition", "agintentinangle"): "intent",
           ("condition", "agintenthasmagnitude"): "intent"}
ATTR_READ_KEYS = {"attribute", "attr", "attName"}
OPS = {None, "and", "or", "not"}
MASKS = {None, "precond", "always", "postcond", "sustain"}
PRIOS = {None, "med", "high", "urgent"}
PARENT_OK = {"state": {None, "state"}, "transition": {"state"}, "behaviour": {"state"}, "hook": {"transition"},
             "expression": {"state", "transition", "expression"}, "condition": {"expression"},
             "param": None}
CORE_KEYS = {"name", "mask", "enabled"}
# OffBoard mod: OB_ subclasses of Skate 1 classes (graph_mod.py), {lower name: (tag, name)}
MOD_NAMES = {}


def _enum_literals():
    """(kind, lower name) -> {key: set(literals)} for keys a class compares with string literals."""
    # session 30: the checked-in table (graph_tables.py, tables/skate1_enum_literals.tsv; same scan as before)
    return T.enum_literals()


def fs_ok(name, n):
    return bool(re.fullmatch(r"[0-9A-Za-z_]{1,%d}" % n, name or ""))


def verify(root, kind, action_root=None, extra_shots=(), new_anim_names=None):
    """-> list of findings (category, severity, where, what, detail); severity error / port / info:
    error = the game would assert or break with the data as is; port = needs the port's code (lane E
    to-add list or other code); info = noted."""
    out = []
    add = lambda cat, sev, el, what, det="": out.append((cat, sev, G.state_path(el) if el is not None else "", what, det))
    fac, _ = N.skate1_factories()
    s83 = N.sk83_factories()
    to_add = N.lane_e_to_add()
    keys = P.skate1_class_keys()
    core = P.core_keys() | CORE_KEYS
    enums = _enum_literals()
    s1s = N.skate1_strings()
    rs = N.repo_strings()
    an = N.anim_names()
    anim_ok = an["offboard"] | an["skate1"] | set(new_anim_names or ())
    clip_attrs = {a.lower() for a in an["attrs_offboard"] | an["attrs_skate1"]}
    shots = N.skate1_camera_shots() | {s.lower() for s in extra_shots}

    # structure + limits
    if G.max_depth(root) + 1 > G.MAX_ELEMENTS:
        add("structure", "error", root, "depth %d > rwxml limit" % G.max_depth(root))
    for el in root.iter():
        ptag = el.parent.tag if el.parent is not None else None
        ok = PARENT_OK.get(el.tag, "unknown")
        if ok == "unknown":
            add("structure", "error", el, "unknown element <%s>" % el.tag)
        elif ok is not None and ptag not in ok:
            add("structure", "error", el, "<%s> under <%s>" % (el.tag, ptag))
        if len(el.attrs) > G.MAX_ATTRIBUTES:
            add("structure", "error", el, "too many attributes")
        if el.tag == "expression" and el.get("op") not in OPS:
            add("structure", "error", el, "op=%s" % el.get("op"))
        if el.tag == "condition" and el.get("mask") not in MASKS:
            add("structure", "error", el, "mask=%s" % el.get("mask"))
        if el.tag == "transition":
            if el.get("priority") not in PRIOS:
                add("structure", "error", el, "priority=%s" % el.get("priority"))
            if el.get("target") is None:
                add("structure", "error", el, "transition without target")
        if el.tag == "state" and el.get("active") not in (None, "true", "false", "1", "0"):
            add("structure", "error", el, "active=%s" % el.get("active"))
        if el.tag in ("expression",) and el.parent is not None and el.parent.tag in ("state", "transition"):
            if sum(1 for c in el.parent.children if c.tag == "expression") > 1:
                add("structure", "error", el, "two root expressions in one node")

    # targets
    for el in root.iter():
        if el.tag == "transition" and el.get("target"):
            st = G.owner_state(el)
            if G.find(st, el.get("target")) is None:
                add("target", "error", el, "unresolved transition target", el.get("target"))
        if el.tag == "state":
            it = el.get("interruptable", "true")
            if it not in ("true", "false"):
                t = G.find(el, it)
                if t is None or not G.is_descendant(t, el):
                    add("target", "error", el, "unresolved interruptable target", it)

    # state names that conditions resolve with State::Find in Process (assert when unresolved)
    srefs = P.state_ref_classes()
    for el in root.iter("condition"):
        k = srefs.get(("condition", (el.name or "").lower()))
        if k and el.get(k):
            st = G.owner_state(el)
            if G.find(st, el.get(k)) is None:
                add("target", "error", el, "unresolved %s %s=" % (el.name, k), el.get(k))

    # factories + params + names
    created_attrs = set()
    for el in root.iter():
        if el.tag == "behaviour" and (el.name or "").lower() == "createattribute" and el.get("attName"):
            created_attrs.add(el.get("attName").lower())
        if el.tag == "behaviour" and (el.name or "").lower() == "attachintent" and el.get("attr"):
            created_attrs.add(el.get("attr").lower())
    mg_produced = set()
    if action_root is not None:
        for el in action_root.iter("behaviour"):
            for k, v in el.attrs:
                if k in MG_PRODUCERS:
                    mg_produced.add(v.lower())
    seen = collections.Counter()
    for el in root.iter():
        if el.tag not in ("condition", "behaviour", "hook"):
            continue
        nm = el.name
        lk = (nm or "").lower()
        kk = (el.tag, lk)
        seen[kk] += 1
        if lk in fac.get(el.tag, {}):
            status = "skate1"
        elif MOD_NAMES.get(lk, ("",))[0] == el.tag:
            status = "mod_subclass"
        elif lk in to_add.get(el.tag, {}):
            status = "lane_e_draft" if to_add[el.tag][lk][1] else "lane_e_listed_no_draft"
        elif lk in s83.get(el.tag, {}):
            status = "sk83_only" + ("_draft_in_repo" if lk in rs else "")
        else:
            status = "unknown"
        if seen[kk] == 1:
            sev = "ok" if status == "skate1" else ("port" if status.startswith(("lane_e", "sk83", "mod_")) else "error")
            out.append(("factory", sev, el.tag, nm, status))
        # params
        if status == "skate1" and kk in keys:
            ck = keys[kk]["class"]
            for k, v in el.attrs:
                if k in core or k in ck:
                    continue
                if el.tag == "behaviour" and lk == "camerachooseshot" and re.fullmatch(r"shot\d+", k):
                    continue
                if k in keys[kk]["file"]:
                    det = "read elsewhere in %s (check)" % keys[kk]["src"]
                    sev = "info"
                else:
                    det = "not read by Skate 1 %s (%s)" % (nm, keys[kk]["src"])
                    sev = "port"
                out.append(("param", sev, G.state_path(el), "%s %s=%s" % (nm, k, v), det))
            for k, (vals, asserts) in enums.get(kk, {}).items():
                v = el.get(k)
                if v is not None and v not in vals:
                    out.append(("param", "error" if asserts else "info", G.state_path(el), "%s %s=%s" % (nm, k, v),
                                "Skate 1 knows %s = %s only; %s" % (k, sorted(vals), "else XCORE_ASSERT(0)" if asserts
                                                                     else "other values take the default")))
        # animations
        for k, v in el.attrs:
            if k in ANIM_KEYS or (ANIM_KEY_RE.search(k) and k not in ("animTime",)):
                if v and v.upper() not in anim_ok and not v.startswith("$"):
                    if re.fullmatch(r"[A-Za-z0-9_]+", v) and v.upper() == v or k in ANIM_KEYS:
                        det = "not in OffBoard DB / animationDB"
                        if v.upper() in an["sk83_onboard"]:
                            det += "; in sk83 OnBoard.abin (add it to SkaterOffBoardDB)"
                        out.append(("anim", "error", G.state_path(el), "%s %s=%s" % (nm, k, v), det))
                if v and not fs_ok(v, 36) and k in ANIM_KEYS:
                    out.append(("name", "error", G.state_path(el), "%s %s=%s" % (nm, k, v), "not a FastString<36>"))
        if lk in ("isplayinganim",) and el.get("anim") and el.get("anim").upper() not in anim_ok:
            out.append(("anim", "error", G.state_path(el), "%s anim=%s" % (nm, el.get("anim")), "unresolved"))
        # intents
        if kk in INTENT_KEYS_MG and el.get(INTENT_KEYS_MG[kk]):
            iv = el.get(INTENT_KEYS_MG[kk])
            if not fs_ok(iv, 36):
                out.append(("name", "error", G.state_path(el), "intent %s" % iv, "not a FastString<36>"))
            if kind == "motion":
                src = "action graph" if iv.lower() in mg_produced else ("skate1 source" if iv.lower() in s1s else (
                    "lane source" if iv.lower() in rs else None))
                out.append(("intent", "ok" if src else "error", G.state_path(el), "MG intent %s" % iv, src or "nobody produces it"))
        if kk in AG_KEYS and el.get(AG_KEYS[kk]):
            iv = el.get(AG_KEYS[kk])
            src = "skate1 source" if iv.lower() in s1s else ("lane source" if iv.lower() in rs else None)
            out.append(("intent", "ok" if src == "skate1 source" else "port", G.state_path(el),
                        "AG intent %s" % iv, src or "new action-graph intent: the input listener must post it "
                        "(lane E ActionGraphInputListener::Fill)"))
        # attributes read
        if el.tag == "condition" and lk in ("hasattribute", "hasanimattribute", "attributecompare", "animattributecompare",
                                            "hasattributevalue"):
            av = el.get("attribute") or el.get("attr") or el.get("attName")
            if av:
                if av.upper() in anim_ok:
                    src = "anim node name"
                elif av.lower() in created_attrs:
                    src = "graph CreateAttribute/AttachIntent"
                elif av.lower() in clip_attrs:
                    src = "clip attribute"
                elif av.lower() in s1s:
                    src = "skate1 source"
                elif av.lower() in rs:
                    src = "lane source"
                else:
                    src = None
                out.append(("attribute", "ok" if src else "error", G.state_path(el), "%s %s" % (nm, av), src or "nobody sets it"))
        # shots
        if lk in ("camerachooseshot", "ispreviousshot"):
            for k, v in el.attrs:
                if re.fullmatch(r"shot\d+", k) and v.lower() not in shots:
                    out.append(("shot", "error", G.state_path(el), "%s %s=%s" % (nm, k, v), "no Skate 1 shot of that name"))
    return out


def summarize(findings):
    c = collections.Counter((f[0], f[1]) for f in findings)
    return c


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("graph")
    ap.add_argument("--kind", default="motion")
    ap.add_argument("--action")
    a = ap.parse_args()
    st = {}
    root = G.load_graph(a.graph, stats=st)
    act = G.load_graph(a.action) if a.action else None
    f = verify(root, a.kind, act)
    for k, v in sorted(summarize(f).items()):
        print("%-10s %-6s %d" % (k[0], k[1], v))
    for x in f:
        if x[1] in ("error", "port"):
            print("\t".join(str(y) for y in x))
    print("parse errors:", st.get("errors"))


if __name__ == "__main__":
    main()
