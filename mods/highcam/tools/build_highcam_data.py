"""Builds the High Cam mod's data from a Skate 3 copy: Skate 3's high-camera shots as a Skate 1 Lua shot file.

Skate 3 (sk83_na_m) picks its camera set with the stategraph condition IsCameraTypeActive (0x830E58A0: shot set
type == the camera option, profile settings +180, festate_options.cpp 0x82755868 "Camera_High" / "Camera_Low"):
script/camera/Default_cameragraph.xml includes cameragraph_low.xml (type 0) or cameragraph_high.xml (type 1). The
two graphs have the same states; the high one chooses these shots instead (by state path, low -> high):

  OnBoard/Ground/Forwards  bl_chase -> bl_high_chase   (high has no Turning / Road / OllieAnticipation states:
                                                        they fall through to Forwards)
  OnBoard/Ground/Manual    bl_manual -> high_manual
  OnBoard/Air/*            bl_air -> bl_high_air        (LowOllie and the re-entry shots stay)
  OnBoard/Grinding/Default bl_grind (+ ledge left / right) -> high_grind_left / high_grind_right
  OffBoard/Default         offboard_ground -> high_offboard_ground  (off board: the OffBoard mod's data and hook)
  OffBoard/RunningOut      runout -> high_runout
  Skitching                bl_skitching -> bl_high_skitching (not converted: Skate 1 has no skitching)

This script converts those camera_shots rows (and the blend shots they reference) with the OffBoard mod's
converter (mods/offboard/tools/data/graph_camera_shots.py: the field mapping is shared, only the vault access lives
there) and writes data/script/camera/highcam_definitions.lua, data/script/camera/highcam_droppredictor.txt and
data/highcam.index. None of it is checked in (it is Skate 3's data): the player's overlay is built from their Skate 3
copy by `sk8convert --skate3 <Skate 3 copy>` (mods/highcam/convert: the C++ port of this script, byte-identical
output). This script stays the reference for that port and a dev tool.

Inputs (session 30): retail Skate 3 db.big only (_paths.RETAIL_DB, the player's copy): camera_shots rows and
camera_droppredictor "default", with the vault names of tools/highcam_names.txt (+ the schema summary report db.big
carries). Up to session 29 both came from sk83_na_m's db.big.

usage: python build_highcam_data.py --out DIR [--deploy <overlay mods dir>]
  --out DIR    write data/script/camera/highcam_definitions.lua, data/script/camera/highcam_droppredictor.txt and
               data/highcam.index under DIR
  --deploy D   instead copy those files from DIR into the overlay D/highcam/ (D = <install>/data/mods)
"""

import math
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MOD = os.path.dirname(HERE)
CONV = os.path.join(MOD, "..", "offboard", "tools", "data")
SHOTS = ["bl_high_chase", "bl_high_air", "high_manual", "high_grind_left", "high_grind_right", "high_grind"]
LUA = "data/script/camera/highcam_definitions.lua"
DROP = "data/script/camera/highcam_droppredictor.txt"
NAMES_TXT = os.path.join(HERE, "highcam_names.txt")

# ---- Skate 1 rig compensation (measured 2026-11-23 with the presented camera matrix of both games) -----------------
# Skate 3's high chase standing on board: camera 2.60 m behind / 1.80 m above the deck, pitch -14.1 deg = the shot's
# arm (3.0 m, 30 deg) from a pivot 0.3 m along the board's up axis, looking at the deck + ReferenceBoardOffset (1.0 m
# along the up axis) and then tilted by FramingPitch (3 deg up). Riding up a quarter pipe (eqp1) the camera stays 2.9 m
# back / 1.4 m up from the near-vertical deck: the pivot and the reference offset turn with the board.
# Skate 1 hangs the arm from the skateboard anchor (deck + 0.5 along the up vector) + the rig YOffset (0.5 along the
# skeleton root's up axis), lowers the elevation by the YOffset (Rig::CorrectElevation: e' = atan2(L sin e - Y, L cos e))
# and frames the deck itself. While a converted shot plays, the mod's hooks move Skate 1's pivot to Skate 3's (HC6:
# -0.7 m along the up vector on the skateboard anchor) and add the reference offset (HC7: +1.0 m along the up vector on
# the board / grind point), so each shot keeps Skate 3's arm, elevation and framing; only CorrectElevation is undone
# here (Elevation = e + asin(Y cos e / L), so that the corrected elevation is Skate 3's). Session 8 compensated the arm
# and FramingY instead, which holds on flat ground only (up a quarter pipe the camera dropped 0.7 m and pitched to +4 deg,
# hdm1).
S1_YOFFSET = 0.5    # Skate 1 rig_config YOffset (CorrectElevation)


def compensate(name, o, row):
    """Skate 1 values that reproduce Skate 3's arm of one converted leaf shot (in place)."""
    if o["ShotType"] != 0:
        return None
    notes = []
    if o["Anchor"] == 0:
        L, e = o["ArmLength"], o["Elevation"]
        o["Elevation"] = e + math.asin(S1_YOFFSET * math.cos(e) / L)
        notes.append("elevation %.1f -> %.1f deg (undoes CorrectElevation)" % (math.degrees(e), math.degrees(o["Elevation"])))
    if float(row.get("ReferenceBoardOffset", 0) or 0) and (o["BoardWeight"] > 0 or o["GrindWeight"] > 0):
        notes.append("ReferenceBoardOffset %.1f applied by the hook (HC7)" % float(row["ReferenceBoardOffset"]))
    return notes


def load_db(C):
    """Retail db.big as graph_camera_shots.load_db reads it, with High Cam's own name table (tools/highcam_names.txt)."""
    names = C.vault.Names()
    for line in open(NAMES_TXT, encoding="utf-8"):
        line = line.strip()
        if line and not line.startswith("#"):
            names.add(line)
    rep = C.big.open_big(C._paths.RETAIL_DB).read("data/db/skaterschema_summaryreport.txt").decode("latin-1")
    for c in C.class_names_from_report(rep):
        names.add(c)
    for line in re.findall(r"^/[^\n]+\.xml", rep, re.M):
        for part in line.strip("/").replace(".class", "").replace(".xml", "").split("/"):
            names.add(part)
    return C.vault.load_skate3(C._paths.RETAIL_DB, names)


def build(root):
    sys.path.insert(0, CONV)
    import graph_camera_shots as C  # noqa: E402
    db = load_db(C)
    rows = C.class_rows("camera_shots", db)
    todo = list(SHOTS)
    done = []
    reps = {}
    while todo:
        n = todo.pop(0)
        if n.lower() in (x.lower() for x in done):
            continue
        d = rows.get(n.lower())
        if d is None:
            raise SystemExit("no retail camera_shots row: %s" % n)
        o, lossy = C.convert(n, d)
        for note in compensate(n, o, d) or []:
            lossy.append("rig compensation: " + note)
        done.append(n)
        reps[n] = (o, lossy)
        for k in (1, 2, 3):
            if o["BlendShot%d" % k]:
                todo.append(o["BlendShot%d" % k])
    # Blended parents (ShotType 1) carry their own arm / elevation / framing (2.0 m, 0, 0), which Skate 1 uses when a
    # shot clones the current one (UsePreviousShot: LowOllie, the re-entry shots): after a standing ollie the camera then
    # blended from those to the leaves, dipping to -30 deg pitch for a second (hom1; Skate 3 ho83 stays -11.5..-15).
    # Each parent gets its leaves' (compensated) values: the leaf nearest blend point 0, or the mean of a symmetric pair.
    # The heading too (session 31c): Skate 1 does not blend Heading (ShotInstance::UpdateBlended), so a shot that clones a
    # blended parent (LowOllie after an ollie, the landing blend back from it) took the parent's own 0 deg: the camera
    # was asked to swing to the front through the air and back after the landing (spin1 / spin2: requested heading 180 deg
    # off for the whole air). Skate 3 slerps heading / elevation through its blend trees.
    def rep(n, depth=0):
        o = rep_cache.get(n)
        if o is not None:
            return o
        oo = conv[n]
        if oo["ShotType"] != 1 or depth > 4:
            r = {k: oo[k] for k in KEYS}
            r["Heading"] = oo["Heading"]
        else:
            kids = [(oo["BlendShot%d" % k], oo["BlendPoint%d" % k]) for k in (1, 2, 3) if oo["BlendShot%d" % k]]
            best = min(abs(pt) for _, pt in kids)
            near = [rep(c, depth + 1) for c, pt in kids if abs(abs(pt) - best) < 1e-6]
            r = {k: sum(x[k] for x in near) / len(near) for k in KEYS}
            hs = 0.0
            hc = 0.0
            for x in near:
                hs += math.sin(x["Heading"])
                hc += math.cos(x["Heading"])
            r["Heading"] = math.atan2(hs, hc)   # the mean direction
        rep_cache[n] = r
        return r
    KEYS = ("ArmLength", "Elevation", "FramingX", "FramingY")
    conv = {n: rep_[0] for n, rep_ in reps.items()}
    rep_cache = {}
    for n in done:
        o = conv[n]
        if o["ShotType"] == 1:
            r = rep(n)
            for k in KEYS:
                o[k] = r[k]
            o["Heading"] = r["Heading"]
            reps[n][1].append("parent values from its leaves: arm %.2f elev %.1f framingY %.1f deg" % (
                r["ArmLength"], math.degrees(r["Elevation"]), math.degrees(r["FramingY"])))
    lines = ["-- High Cam: Skate 3's high-camera shots, converted from its camera_shots vault rows",
             "-- (mods/highcam/tools/build_highcam_data.py). Angles degrees -> radians. Lossy fields:"]
    for n in done:
        for l_ in reps[n][1]:
            lines.append("--   %s: %s" % (n, l_))
    lines += ['', 'dofile("script/camera/system/functions.lua")', '', 'Version( 06112700 )', '']
    lines.append('Group( "HighCam" )')
    lines += [C.lua_line(n, reps[n][0]) for n in done]
    lines.append("EndGroup()")
    out = os.path.join(root, LUA.replace("/", os.sep))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, "w", encoding="latin-1", newline="\r\n").write("\n".join(lines) + "\n")
    write_drop_data(rows, done, reps, C.class_rows("camera_droppredictor", db), root)
    # the overlay index (sk8mods::RegisterOverlay): one lower-case game path per line
    open(os.path.join(root, "data", "highcam.index"), "w", newline="\n").write(LUA.lower() + "\n" + DROP.lower() + "\n")
    for n in done:
        o = reps[n][0]
        print("%-22s arm %.2f elev %.1f deg lens %.1f  lossy: %s" % (n, o["ArmLength"], o["Elevation"] * 57.29578,
                                                                    o["LensLength"], "; ".join(reps[n][1]) or "-"))


# ---- Skate 3's drop predictor (Sk8::Camera::DropPredictor, ported by src/droppredictor.cpp) ---------------------
# Its parameters are the camera_droppredictor vault row "default" (GameCameraParameters +128..+684, filled by
# CameraAttribManager from +1024), and the shots that switch it on have camera_shots.OptionUseDropPredictor. Both go
# into data/script/camera/highcam_droppredictor.txt, which the mod reads at boot (droppredictor.cpp LoadDropData): the
# mod keeps Skate 3's values without reading Skate 3's vault at run time. Format ('\n' lines, '#' lines are comments):
#   <parameter> <value>          the ten DROP_SCALARS
#   <curve>.x <x0> ... <x7>      the three DROP_CURVES (Sk8::PointGraphData8: up to 8 points, missing ones are 0)
#   <curve>.y <y0> ... <y7>
#   shot <name>                  a converted shot that uses the predictor (one line each)
# Numbers are "%.9g" of the values (the scalars are float32 vault values, the curve points the 4-decimal text of the
# vault reader, as the generated header had them), so strtof gives the game the same floats as before.
DROP_SCALARS = ("MaxElevationOffset", "MinTestDistance", "TotalTestTime", "MaxLookAheadDistance", "MinDropDistance",
                "MaxDropDistance", "TrackerSpeedClamp", "TrackerAccelerationClamp", "TrackerSmoothing", "MinActorVelocity")
DROP_CURVES = ("ElevationDropCurve", "SmoothingTimeCurve", "ReturningSmoothingTimeCurve")


def write_drop_data(rows, shots, reps, drop_rows, root):
    """drop_rows: graph_camera_shots.class_rows("camera_droppredictor") of retail db.big."""
    p = drop_rows["default"]

    def num(x):
        return "%.9g" % x

    # a blend shot (bl_high_chase and its sides) plays its leaves' values: it uses the predictor when they all do
    def uses(n, depth=0):
        o = reps[n][0]
        kids = [o["BlendShot%d" % k] for k in (1, 2, 3) if o.get("BlendShot%d" % k)]
        if o["ShotType"] == 1 and kids and depth < 4:
            return all(uses(c, depth + 1) for c in kids)
        return str(rows.get(n.lower(), {}).get("OptionUseDropPredictor")) == "True"
    use = [n for n in shots if uses(n)]

    L = ["# highcam_droppredictor.txt -- High Cam's drop predictor, built from a Skate 3 copy (sk8convert --skate3:",
         "# mods/highcam/convert; mods/highcam/tools/build_highcam_data.py): Skate 3's camera_droppredictor vault row",
         "# \"default\" and the converted shots whose camera_shots row has OptionUseDropPredictor.",
         "# Read by mods/highcam/src/droppredictor.cpp (LoadDropData)."]
    for k in DROP_SCALARS:
        L.append("%s %s" % (k, num(float(p[k]))))
    for k in DROP_CURVES:
        m = re.match(r"x=\[([^\]]*)\] y=\[([^\]]*)\]", p[k])
        L.append("%s.x %s" % (k, " ".join(num(float(x)) for x in m.group(1).split(","))))
        L.append("%s.y %s" % (k, " ".join(num(float(y)) for y in m.group(2).split(","))))
    L += ["shot %s" % n for n in use]
    out = os.path.join(root, DROP.replace("/", os.sep))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, "w", newline="\n").write("\n".join(L) + "\n")
    print("drop predictor: %d shots use it (%s)" % (len(use), ", ".join(use)))


def deploy(mods_dir, root):
    dst = os.path.join(mods_dir, "highcam")
    for rel in (LUA, DROP, "data/highcam.index"):
        src = os.path.join(root, rel.replace("/", os.sep))
        # the overlay folder holds <name>.index and the files under their game paths
        target = os.path.join(dst, "highcam.index") if rel.endswith(".index") else os.path.join(dst, rel.replace("/", os.sep))
        os.makedirs(os.path.dirname(target), exist_ok=True)
        shutil.copyfile(src, target)
        print("deployed", target)


if __name__ == "__main__":
    if "--out" not in sys.argv:
        raise SystemExit(__doc__)
    out_dir = sys.argv[sys.argv.index("--out") + 1]
    if "--deploy" in sys.argv:
        deploy(sys.argv[sys.argv.index("--deploy") + 1], out_dir)
    else:
        build(out_dir)
