"""Skate 3 camera_shots vault rows -> Skate 1 Lua shot definitions (lane F).

Skate 1 reads its shots from camera\\<set>_definitions.lua (GameCameraController.cpp:132; the Default
set = data/script/camera/Default_definitions.lua) through script/camera/system/fileFormat06112700.lua
Shot{...}; FindShot compares names case-insensitively (ShotDatabase.cpp:185). Skate 3 keeps them in
the vault class camera_shots. write_shots() converts the named sk83 rows (and the blend shots they
reference) and writes:
  offboard_shots.lua        Group("OffBoard") with the converted shots
  Default_definitions.lua   Skate 1's file + that group appended before the end (drop-in replacement)

Field mapping (calibrated on the shots both games have, e.g. wipeout: sk83 PositionHeading 180 /
PositionElevation 35 deg vs Skate 1 Heading -2.87 / Elevation 0.42 rad -> sk83 angles are degrees,
Skate 1 radians; smoothing factors are 0..1 in both):
  ShotType TransitionTime BlendValue BlendType BlendPoint1..3 FollowSubjectInAir MirrorForStance
  SnapToReferencePoint UsePreviousShot WorldHeading(deg->rad)      same meaning
  PositionDistance->ArmLength  FramingLensLength->LensLength  PositionHeading->Heading (rad)
  PositionElevation->Elevation (rad)  FramingRoll->FixedDutch (rad)  FramingYaw->FramingX (rad)
  FramingPitch->FramingY (rad)  SmoothingDirection->DirectionSmoothing  SmoothingElevation->
  ElevationSmoothing  SmoothingYaw->PanSmoothing  SmoothingPitch->TiltSmoothing
  SmoothingBlendValue->BlendSmoothing  ReferenceWeight{Head,Hips,Grind,Board,Trajectory,Anchor}->
  {..}Weight  ReferenceWeightCOM + ReferenceWeightDampedCOM -> COMWeight  FXBlurShot->ShotBlur
  FXBlurTransition->TransitionBlur  FXSubjectOpacity->Opacity  OptionCollisionType->Collision
  OptionAnchor->Anchor, OptionCompassNorth->CompassNorth (Skate 1 knows 0..2; sk83's CompassNorth 6 (leash) and
  Anchor 5 (damped COM) are kept for the mod's camera hooks, other sk83-only modes are written as 0 and reported)
  no Skate 1 equivalent (reported): ReferenceWeightFeet, ReferenceBoardOffset, OptionUseFreeCamStick,
  OptionUseDropPredictor, TransitionTimeUnits, d70c95edc16a7dfc (unnamed)
"""

import math
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _paths  # noqa: E402
sys.path.insert(0, os.path.join(_paths.REX, "SkateToolkit"))
from skate_toolkit.formats import vault, big  # noqa: E402

# Skate 1's own shot file: the member of Skate 1's miscload.big (_paths.SK1_DATA); a path here overrides it.
S1_DEFS = None
S1_DEFS_MEMBER = "data/script/camera/Default_definitions.lua"
ORDER = ["ShotType", "TransitionTime", "ArmLength", "LensLength", "DirectionSmoothing", "ElevationSmoothing",
         "PanSmoothing", "TiltSmoothing", "HeadWeight", "HipsWeight", "GrindWeight", "COMWeight", "BoardWeight",
         "TrajectoryWeight", "AnchorWeight", "Heading", "Elevation", "FixedDutch", "FramingX", "FramingY",
         "FollowSubjectInAir", "MirrorForStance", "SnapToReferencePoint", "UsePreviousShot", "ShotBlur",
         "TransitionBlur", "Opacity", "Collision", "Subjects", "Anchor", "CompassNorth", "BlendShot1", "BlendShot2",
         "BlendShot3", "BlendPoint1", "BlendPoint2", "BlendPoint3", "BlendPoint4", "BlendPoint5", "BlendValue",
         "BlendType", "BlendSmoothing", "WorldHeading"]


# Session 30: every camera_shots row comes from retail Skate 3's db.big (_paths.RETAIL_DB, the player's copy). Up to
# session 29 the rows were sk83_na_m's except drop_in / runout / offboard_low_air / hippyjump_high (RETAIL_ROWS).


def attrib_names():
    """The names the build needs (tables/attrib_names_used.txt: shot row names, camera_shots field names)."""
    import vault_retail
    n = vault.Names()
    n.add_many(vault_retail.table_names())
    return n


def class_names_from_report(txt):
    return sorted(set(re.findall(r"^/([^/\n]+)\.class/", txt, re.M)))


def load_db(db_big=None):
    """Retail db.big as a SkateToolkit Database, names from the table + the schema summary report db.big carries."""
    db_big = db_big or _paths.RETAIL_DB
    names = attrib_names()
    a = big.open_big(db_big)
    rep = a.read("data/db/skaterschema_summaryreport.txt").decode("latin-1")
    for c in class_names_from_report(rep):
        names.add(c)
    for line in re.findall(r"^/[^\n]+\.xml", rep, re.M):
        for part in line.strip("/").replace(".class", "").replace(".xml", "").split("/"):
            names.add(part)
    return vault.load_skate3(db_big, names)


def _fmt(x):
    if isinstance(x, float):
        return ("%.4f" % x).rstrip("0").rstrip(".") if x == x else "nan"
    return str(x)


def graph_text(type_name, b):
    """Sk8::PointGraphDataN = {f32 x[N], f32 y[N]}; Sk8::PointNegGraphDataN = {f32 xmin, ymin, xmax, ymax, x[N], y[N]}."""
    v = struct.unpack(">%df" % (len(b) // 4), b[:len(b) // 4 * 4])
    h = ()
    if "Neg" in type_name:
        h, v = v[:4], v[4:]
    n = len(v) // 2
    out = "x=[%s] y=[%s]" % (",".join(_fmt(x) for x in v[:n]), ",".join(_fmt(y) for y in v[n:2 * n]))
    return ("range=[%s] " % ",".join(_fmt(x) for x in h) if h else "") + out


def dump_class_rows(db, cname):
    """[(row, parent, field, type, source, value, raw)] of every row of the class (values resolved as the game does)."""
    cid = vault.string_hash64(cname)
    if cid not in db.classes:
        return None, None
    fields = db.fields(cid)
    rows = []
    for kid in db.class_collections(cid):
        rn = db.names(kid)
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
                val = ",".join(_fmt(x) if isinstance(x, float) else str(x) for x in val)
            rows.append([rn, par, f.name, f.type, src, val, raw])
    return fields, rows


def class_rows(cname, db=None):
    """{lower row name: {field: value}} of one class of retail db.big."""
    _, rows = dump_class_rows(db or load_db(), cname)
    out = {}
    for r in rows:
        out.setdefault(r[0].lower(), {})[r[2]] = r[5]
    return out


def load_rows():
    return class_rows("camera_shots")


def skate1_definitions():
    if S1_DEFS:
        return open(S1_DEFS, encoding="latin-1").read()
    a = big.open_big(os.path.join(_paths.SK1_DATA, "big", "miscload.big"))
    return a.read(S1_DEFS_MEMBER).decode("latin-1")


# sk83 modes Skate 1's enums lack that the mod's camera hooks implement, so the shots keep them (Skate 1 itself would
# fall through its switches): CompassNorth 6 = the leash compass (H29 / H31), Anchor 5 = the damped COM (H30 / H28).
# OptionUseFreeCamStick is read by the mod from the shot's camera_shots row in offboard.vlt (vault_spec.py).
MOD_MODES = {("OptionCompassNorth", 6), ("OptionAnchor", 5)}


def _f(v):
    return float(v)


def _i(v):
    return int(str(v), 16) if re.fullmatch(r"[0-9a-fA-F]{8}", str(v)) else int(float(v))


def _b(v):
    return v is True or str(v).lower() in ("true", "1")


def _ref(v):
    p = str(v).split(",")
    return p[1] if len(p) >= 2 and p[1] not in ("0", "") else ""


def convert(name, d):
    lossy = []
    o = {}
    o["ShotType"] = _i(d["ShotType"])
    o["TransitionTime"] = _f(d["TransitionTime"])
    o["ArmLength"] = _f(d["PositionDistance"])
    o["LensLength"] = _f(d["FramingLensLength"])
    o["DirectionSmoothing"] = _f(d["SmoothingDirection"])
    o["ElevationSmoothing"] = _f(d["SmoothingElevation"])
    o["PanSmoothing"] = _f(d["SmoothingYaw"])
    o["TiltSmoothing"] = _f(d["SmoothingPitch"])
    for k in ("Head", "Hips", "Grind", "Board", "Trajectory", "Anchor"):
        o[k + "Weight"] = _f(d["ReferenceWeight" + k])
    o["COMWeight"] = _f(d["ReferenceWeightCOM"]) + _f(d["ReferenceWeightDampedCOM"])
    if _f(d["ReferenceWeightDampedCOM"]):
        lossy.append("DampedCOM weight %.2f -> COMWeight (no damping in Skate 1)" % _f(d["ReferenceWeightDampedCOM"]))
    o["Heading"] = math.radians(_f(d["PositionHeading"]))
    o["Elevation"] = math.radians(_f(d["PositionElevation"]))
    o["FixedDutch"] = math.radians(_f(d["FramingRoll"]))
    o["FramingX"] = math.radians(_f(d["FramingYaw"]))
    o["FramingY"] = math.radians(_f(d["FramingPitch"]))
    for k in ("FollowSubjectInAir", "MirrorForStance", "SnapToReferencePoint", "UsePreviousShot"):
        o[k] = _b(d["Option" + k])
    o["ShotBlur"] = _f(d["FXBlurShot"])
    o["TransitionBlur"] = _f(d["FXBlurTransition"])
    o["Opacity"] = _f(d["FXSubjectOpacity"])
    o["Collision"] = _i(d["OptionCollisionType"])
    o["Subjects"] = 0
    for src, dst in (("OptionAnchor", "Anchor"), ("OptionCompassNorth", "CompassNorth")):
        v = _i(d[src])
        if (src, v) in MOD_MODES:
            pass   # kept: the mod's camera hooks implement it (camera/camera_offboard.cpp)
        elif v > 2:
            lossy.append("%s %d is an sk83-only mode (Skate 1: 0..2) -> 0" % (src, v))
            v = 0
        o[dst] = v
    for k in (1, 2, 3):
        o["BlendShot%d" % k] = _ref(d.get("BlendShot%d" % k, ""))
        o["BlendPoint%d" % k] = _f(d.get("BlendPoint%d" % k, 0))
    o["BlendPoint4"] = o["BlendPoint5"] = 0.0
    o["BlendValue"] = _f(d["BlendValue"])
    o["BlendType"] = _i(d["BlendType"])
    o["BlendSmoothing"] = _f(d["SmoothingBlendValue"])
    o["WorldHeading"] = math.radians(_f(d["WorldHeading"]))
    if _b(d.get("OptionUseFreeCamStick")):
        lossy.append("OptionUseFreeCamStick (right stick moves the camera) has no Skate 1 equivalent")
    if _b(d.get("OptionUseDropPredictor")):
        lossy.append("OptionUseDropPredictor has no Skate 1 equivalent")
    if _f(d.get("ReferenceWeightFeet", 0)):
        lossy.append("ReferenceWeightFeet %.2f dropped" % _f(d["ReferenceWeightFeet"]))
    if _f(d.get("ReferenceBoardOffset", 0)):
        lossy.append("ReferenceBoardOffset dropped")
    return o, lossy


def lua_line(name, o):
    parts = ['name = "%s"' % name]
    for k in ORDER:
        v = o[k]
        if isinstance(v, bool):
            s = "true" if v else "false"
        elif isinstance(v, int):
            s = str(v)
        elif isinstance(v, str):
            if not v and k.startswith("BlendShot"):
                continue
            s = '"%s"' % v
        else:
            s = ("%.6f" % v) if k in ("Heading", "Elevation", "FixedDutch", "FramingX", "FramingY", "WorldHeading") else ("%.2f" % v)
        parts.append("%s = %s" % (k, s))
    return "    Shot{ " + ", ".join(parts) + ", }"


def write_shots(names, out_dir):
    """Converts the sk83 shots `names` (+ the blend shots they use). -> {name: {status, lossy, written}}."""
    rows = load_rows()
    rep = {}
    todo = list(names)
    done = []
    while todo:
        n = todo.pop(0)
        if n.lower() in (x.lower() for x in done):
            continue
        d = rows.get(n.lower())
        if d is None:
            rep[n] = {"status": "no retail camera_shots row", "written": False, "lossy": []}
            continue
        o, lossy = convert(n, d)
        done.append(n)
        for k in (1, 2, 3):
            if o["BlendShot%d" % k]:
                todo.append(o["BlendShot%d" % k])
        rep[n] = {"status": "converted" + (" (lossy)" if lossy else ""), "written": True, "lossy": lossy, "lua": lua_line(n, o)}
    os.makedirs(out_dir, exist_ok=True)
    lines = ["-- OffBoard shots converted from Skate 3's camera_shots vault rows (lane F,",
             "-- tools/data/graph_camera_shots.py). Angles degrees -> radians. Lossy fields:"]
    for n in done:
        for l_ in rep[n]["lossy"]:
            lines.append("--   %s: %s" % (n, l_))
    lines.append('Group( "OffBoard" )')
    lines += [rep[n]["lua"] for n in done]
    lines.append("EndGroup()")
    grp = "\n".join(lines) + "\n"
    open(os.path.join(out_dir, "offboard_shots.lua"), "w", encoding="latin-1", newline="\r\n").write(grp)
    base = skate1_definitions()
    # Skate 1's file ends with EndGroup() of its last top-level group; append ours at the end
    merged = base.rstrip() + "\n\n" + grp
    open(os.path.join(out_dir, "Default_definitions.lua"), "w", encoding="latin-1", newline="").write(
        merged.replace("\r\n", "\n").replace("\n", "\r\n"))
    return rep


if __name__ == "__main__":
    r = write_shots(sys.argv[1:-1], sys.argv[-1])
    for k, v in r.items():
        print(k, v["status"], v["lossy"])
