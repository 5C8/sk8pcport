"""OffBoard-as-a-mod renames for the merged graphs (graph_convert.py --mod; MOD_DESIGN 1.8 "Graph classes").

Skate 1 classes that sk83 extended with keys / values are not modified in Skate 1; the mod registers a
subclass under an OB_ name and the converter renames exactly the rows that need it. A row is renamed
when it uses a key that Skate 1's class does not read, or a value of a string-compared key that Skate 1's
class does not know (and that sk83's class reads). Verified against the Skate1PC parsers:

  PlayAnimation        Skate 1 MotionGraphBehaviours.cpp PlayAnimation ctor reads transType anim switchAnim
                       mirrorAnim playBackSpeed time blendWithCurrentFrame transitionUnder useChannelFromWeights
                       (+ <param from= intent / lastAnim / filteredIntent>). sk83 0x82E4B438 adds noBoardAnim,
                       applyPosture (default true), blendMatchPhase (only with blendWithCurrentFrame).
                       `trans` (26 rows) is read by neither game (dead key, blend is both defaults): not a trigger.
  PhysFilteredState    Skate 1 CommonConditions.cpp: state ground/air/grind/wipeout/teleport/invalid, else
                       XCORE_ASSERT(0). sk83 adds offboard (6) / offboardair (7).
  CameraChooseShot     Skate 1 CameraGraph.cpp: shot1..N, transitionOut. sk83 adds transitionIn.
  ControlAirLegExtension  Skate 1 MotionGraphBehaviours.cpp: driveDistToCom only (the data's driveDistToCog
                       is a Skate 1 baseline typo, read by neither). sk83 adds bone.

ACCEPTED lists keys new rows use on Skate 1 classes that Skate 1 does read (checked by hand), so the
completeness check below does not flag them. Any other key a new row uses on a Skate 1 class that no
Skate 1 row of that class uses fails the build: extend RULES or ACCEPTED after checking the parser.
"""

import collections

# (tag, Skate 1 class, new name, trigger keys, {key: trigger values})
RULES = [
    ("behaviour", "PlayAnimation", "OB_PlayAnimation", ("noBoardAnim", "applyPosture", "blendMatchPhase", "blendMatchFrame"), {}),
    ("condition", "PhysFilteredState", "OB_PhysFilteredState", (), {"state": ("offboard", "offboardair")}),
    ("behaviour", "CameraChooseShot", "OB_CameraChooseShot", ("transitionIn",), {}),
    ("behaviour", "ControlAirLegExtension", "OB_ControlAirLegExtension", ("bone",), {}),
    # retail: axis x / z are the effective skeleton root's axes (retail 0x82BA3FA8 dots the COM velocity with
    # PhysOut_Skeleton +432 / +464); Skate 1's ComVelCompare takes world x / z. Skate 1's own rows use axis="Y" only.
    ("condition", "ComVelCompare", "OB_ComVelCompare", (), {"axis": ("x", "z", "X", "Z")}),
]

# Retail keys on Skate 1 classes that Skate 1's parser already expresses another way: rewritten in place (no subclass).
#   HasIntent greaterThanAbs=v -> greater=v abs=true   retail ComparisonCondition ctor 0x82C126F0 op 7, EvalCompare
#                                                      0x82C12AB8: fabs then >; Skate 1 CompareCondition: abs + greater
#   OverideNextAnimTransitionHook blendMatchPhase=true -> blendWithCurrentFrame=true   (retail 0x82BBB910: mode 2;
#                                                      Skate 1's hook has the bool only, as OB_PlayAnimation maps
#                                                      every mode != NONE to it)
REWRITES = [
    ("condition", "HasIntent", "greaterThanAbs", lambda v: [("greater", v), ("abs", "true")]),
    ("hook", "OverideNextAnimTransitionHook", "blendMatchPhase",
     lambda v: [("blendWithCurrentFrame", v)] if v.lower() == "true" else []),
]

# extra keys the OB_ subclass must read, with sk83's meaning (for ob_class_keys.tsv)
OB_KEYS = {
    "OB_PlayAnimation": [
        ("noBoardAnim", "string (FastString<36>)", "anim played instead of anim when the skater has no board "
         "(sk83 kHasNoBoardAnim; default = anim)", "sk83 PlayAnimation ctor 0x82E4B438 / Begin 0x82E55FA0"),
        ("applyPosture", "bool, default TRUE", "false = do not apply the posture layer to this anim (all 31 uses "
         "are false; Skate 1 behaves as true)", "0x82E4B438"),
        ("blendMatchPhase", "bool, default false", "with blendWithCurrentFrame: Andale BLEND_MODE_MATCH_PHASE "
         "(0 uses in the merged graph; handle for completeness)", "0x82E4B438"),
        ("blendMatchFrame", "bool, default false", "retail: blend mode 3 (match frame) when neither "
         "blendWithCurrentFrame nor blendMatchPhase (BR_STEP_INTO_MOUNT)", "retail PlayAnimation ctor 0x82BB4B38"),
        ("(base keys)", "", "transType anim switchAnim mirrorAnim playBackSpeed time blendWithCurrentFrame "
         "transitionUnder useChannelFromWeights + <param>: as Skate 1 (derive from PlayAnimation)", ""),
    ],
    "OB_PhysFilteredState": [
        ("state=offboard", "enum value", "filtered state OFFBOARD (sk83 6): true while in a mod ground state", "H16"),
        ("state=offboardair", "enum value", "filtered state OFFBOARD_AIR (sk83 7)", "H16"),
        ("(base values)", "", "ground air grind wipeout teleport invalid: as Skate 1", ""),
    ],
    "OB_ComVelCompare": [
        ("axis=x / axis=z", "enum value", "COM velocity along the effective skeleton root's x / z axis (retail); "
         "Skate 1 compares the world x / z component", "retail ComVelCompare 0x82BA3FA8"),
        ("(base keys)", "", "equal .. lessEqual, abs, axis y / none: as Skate 1", ""),
    ],
    "OB_CameraChooseShot": [
        ("transitionIn", "float, default -1", "blend-in time of the chosen shot (meaning inferred from the name and Skate 1's "
         "transitionOut; sk83 class not decompiled); Skate 1 has only transitionOut", "sk83 CameraChooseShot (not decompiled)"),
        ("(base keys)", "", "shot1..N, transitionOut: as Skate 1", ""),
    ],
    "OB_ControlAirLegExtension": [
        ("bone", "string (bone name, e.g. RightToeBase)", "the bone the leg extension drives (inferred; sk83 class not "
         "decompiled); all 4 uses: bone=RightToeBase", "sk83 ControlAirLegExtension (not decompiled)"),
        ("(base keys)", "", "driveDistToCom (the data writes driveDistToCog, ignored by both games)", ""),
    ],
}

# keys that new (sk83) rows use on Skate 1 classes, verified to be read by Skate 1's class
ACCEPTED = {
    ("behaviour", "playanimation"): {"trans"},                       # read by neither game
    ("condition", "comvelcompare"): {"abs", "greaterEqual"},         # CompareCondition (StateComparisonCondition.cpp:181)
    ("condition", "hasintent"): {"greaterEqual", "lessEqual", "abs"},  # CompareCondition (abs: greaterThanAbs rewrite)
    ("condition", "intimewindow"): {"StartTime", "WindowFrameLength"},
    ("condition", "timetoland"): {"greater", "less"},
    ("condition", "hasanimattribute"): {"attribute"},
}


def match(el):
    """-> (rule, trigger text) or (None, None)."""
    for tag, cls, new, keys, vals in RULES:
        if el.tag != tag or (el.name or "").lower() != cls.lower():
            continue
        trig = [k for k in keys if el.get(k) is not None]
        trig += ["%s=%s" % (k, el.get(k)) for k, vs in vals.items() if el.get(k) in vs]
        if trig:
            return (tag, cls, new), ",".join(trig)
    return None, None


# Retail rows whose attribute has no reader in the mod: dropped (session 24). Skate 1 keeps the frame's motion graph
# attributes in an xfixed_vector<MgAttribute, 10> without overflow (entity/iskatermotiongraph.h): retail's
# Mount.Ground.IntoMount.StepIntoMount path made 11 and crashed in SkaterMotionGraph::AddMgAttribute.
#   CreateAttribute IsStumbling / IsGroundMount / DangerZone: retail sets PPI flag bits (anim pass 0x82BDA0D0) whose
#     readers are not identified; the mod's attribute pass has no case for them.
#   AttachIntent OB_BipedWorldX / Z: the mod puts the world stick into the PPI directly (glue/physics_hooks.cpp,
#     input/input_offboard.cpp), as the retail attribute pass would from these attributes in every ground state.
DROPS = [
    ("behaviour", "CreateAttribute", "attName", ("IsStumbling", "IsGroundMount", "DangerZone")),
    ("behaviour", "AttachIntent", "intent", ("OB_BipedWorldX", "OB_BipedWorldZ")),
]
MAX_MG_ATTRIBUTES = 10


def drop(merged, log):
    c = collections.Counter()
    for g, root in merged.items():
        for el in list(root.iter()):
            for tag, cls, key, vals in DROPS:
                if el.tag == tag and (el.name or "").lower() == cls.lower() and el.get(key) in vals:
                    el.parent.remove(el)
                    c[(g, cls, el.get(key))] += 1
    for (g, cls, v), n in sorted(c.items()):
        log(g, "mod_drop", "", "behaviour", "%s %s: %d rows (DROPS: no reader in the mod)" % (cls, v, n))


def max_mg_attributes(root):
    """Largest number of CreateAttribute / AttachIntent rows on one state path (root .. leaf): the frame's worst case."""
    worst = [0, ""]

    def walk(st, n, path):
        n += sum(1 for c in st.children if c.tag == "behaviour" and (c.name or "") in ("CreateAttribute", "AttachIntent"))
        kids = [c for c in st.children if c.tag == "state"]
        if not kids and n > worst[0]:
            worst[0], worst[1] = n, path
        for k in kids:
            walk(k, n, path + "." + (k.name or ""))
    walk(root, 0, root.name or "")
    return worst


def rewrite(merged, log):
    """REWRITES in place (before apply). -> {(graph, tag, class, key): count}."""
    c = collections.Counter()
    for g, root in merged.items():
        for el in root.iter():
            for tag, cls, key, fn in REWRITES:
                if el.tag != tag or (el.name or "").lower() != cls.lower() or el.get(key) is None:
                    continue
                v = el.get(key)
                el.attrs = [(k, x) for k, x in el.attrs if k != key] + fn(v)
                c[(g, tag, cls, key)] += 1
    for (g, tag, cls, key), n in sorted(c.items()):
        log(g, "mod_rewrite", "", tag, "%s %s: %d rows (REWRITES)" % (cls, key, n))
    return c


def apply(merged, log):
    """Renames the rows in place. -> rows for ob_renames.tsv [(graph, tag, class, new, trigger, count)]."""
    rewrite(merged, log)
    drop(merged, log)
    # A static count over-states the frame's attributes (AttachIntent adds one only while its intent is present;
    # Skate 1's own graph has paths of 11): logged for reference. Session 24 compared every off-board leaf path with
    # sk83's graph (offboard_runs/s24/mgcount.py): after the DROPS retail is at most one row over sk83 (Landing.IntoRun:
    # TurnScale + AnimPhysBlendSec, minus ob_Turn, which OB_Steer no longer feeds).
    n, path = max_mg_attributes(merged["motion"])
    log("motion", "mg_attributes", path, "state", "largest static state path: %d CreateAttribute / AttachIntent rows "
        "(Skate 1 holds %d at run time)" % (n, MAX_MG_ATTRIBUTES))
    c = collections.Counter()
    for g, root in merged.items():
        for el in root.iter():
            if el.tag not in ("condition", "behaviour"):
                continue
            rule, trig = match(el)
            if rule is None:
                continue
            el.set("name", rule[2])
            c[(g, rule[0], rule[1], rule[2], trig)] += 1
    for (g, tag, cls, new, trig), n in sorted(c.items()):
        log(g, "mod_rename", "", tag, "%s -> %s (%s): %d rows" % (cls, new, trig, n))
    return [k + (n,) for k, n in sorted(c.items())]


def check_complete(merged, base, skate1_factories):
    """Every key a merged row uses on a Skate 1 class must be used by some Skate 1 row of that class, be in
    ACCEPTED, or the row must have been renamed. -> list of problems."""
    used = collections.defaultdict(set)
    for root in base.values():
        for el in root.iter():
            if el.tag in ("condition", "behaviour", "hook"):
                used[(el.tag, (el.name or "").lower())] |= {k for k, _ in el.attrs}
    probs = []
    for g, root in merged.items():
        for el in root.iter():
            if el.tag not in ("condition", "behaviour", "hook"):
                continue
            k = (el.tag, (el.name or "").lower())
            if k[1] not in skate1_factories.get(el.tag, {}):
                continue
            for a, _ in el.attrs:
                if a in ("name", "mask", "enabled"):        # StateBase / StateCondition core keys
                    continue
                if a not in used[k] and a not in ACCEPTED.get(k, ()):
                    probs.append("%s %s: key %s not used by any Skate 1 row and not in ACCEPTED" % (g, el.name, a))
            for tag, cls, new, keys, vals in RULES:
                if k == (tag, cls.lower()):
                    for kk, vs in vals.items():
                        if el.get(kk) in vs:
                            probs.append("%s %s %s=%s not renamed" % (g, el.name, kk, el.get(kk)))
    return sorted(set(probs))


def mod_names():
    return {r[2].lower(): (r[0], r[2]) for r in RULES}


def write_tables(out, ren):
    import os
    with open(os.path.join(out, "ob_renames.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("graph\telement\tskate1_class\tnew_name\ttrigger\tcount\n")
        for r in ren:
            f.write("\t".join(str(x) for x in r) + "\n")
    tot = collections.Counter()
    for r in ren:
        tot[r[3]] += r[5]
    with open(os.path.join(out, "ob_class_keys.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("ob_class\tbase_class\telement\trenamed_rows\tkey_or_value\ttype\tmeaning\tsource\n")
        for tag, cls, new, _, _ in RULES:
            for k, t, m, s in OB_KEYS[new]:
                f.write("\t".join((new, cls, tag, str(tot[new]), k, t, m, s)) + "\n")
