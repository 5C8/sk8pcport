"""Name tables the graph verifier checks against (lane F).

Session 30: nothing here reads a source tree or the decomp's data/extracted copies. The code-derived names come
from the checked-in tables (graph_tables.py, tables/*), the game data from the player's archives (graph_source.py).

skate1_factories()   ({kind: {lower name: name}}, {(kind, lower): src}): every RegisterNewClass<T>("Name") of the
                     Skate1PC source, kind by the factory singleton (tConditionFactorySingleton -> condition,
                     tBehaviourFactorySingleton -> behaviour, tTransitionHookFactorySingleton -> hook).
                     The factory map is xmap<const char*, ..., string_no_case_less>: case-insensitive.
sk83_factories()     the same from the decomp's census/sk83_state_factory.tsv (factory getter address -> kind).
lane_e_to_add()      {kind: {lower: (name, decompiled_by_lane_e)}}: the names the retail OffBoard subtrees use that
                     Skate 1 does not register (lane E's inventory in_skate1_factory=no, computed from retail
                     miscload.big), and whether a string of that name exists in the decomp's src/ (lane E drafts).
skate1_strings()     every "..." literal of the Skate1PC game source (intent / attribute names are
                     FastString literals, e.g. skaterintentnames.cpp, skaterphysattnames.cpp).
repo_strings()       the same over the decomp repo's src/ (lane B-E decompiled drafts).
anim_names()         record names of the converted SkaterOffBoardDB (the anim build's clip_names.txt when
                     present, else retail OffBoard.abin) + retail OnBoard.abin and Skate 1's animationDB.abin
                     records; clip attribute names of both.
"""

import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _paths  # noqa: E402
import graph_tables as T  # noqa: E402
import graph_source as GS  # noqa: E402
REX = _paths.REX
CLIP_NAMES = _paths.CLIP_NAMES          # env OFFBOARD_CLIP_NAMES, else <OFFBOARD_OUT>/anim/clip_names.txt
SK1_DATA = _paths.SK1_DATA
KIND_BY_SINGLETON = T.KIND_BY_SINGLETON

_cache = {}
skate1_factories = T.skate1_factories
sk83_factories = T.sk83_factories
skate1_strings = T.skate1_strings
repo_strings = T.repo_strings
lane_e_to_add = GS.lane_e_to_add


def _abin_names(data):
    sys.path.insert(0, os.path.join(REX, "SkateToolkit"))
    from skate_toolkit.formats import abin as A
    db = A.Database(data)
    names = {r.name.upper(): r.type for r in db.records}
    attrs = set()
    d = db.data
    for cl in db.clips:
        a = cl.rec.data_offset + cl.attributes
        for _ in range(cl.bitfield & 0xFF):
            sz = struct.unpack_from(">I", d, a)[0]
            w = struct.unpack_from(">5I", d, a + 12)
            try:
                attrs.add("".join(A.decode6(x) for x in w if x).upper())
            except ValueError:
                pass
            a += sz
    return names, attrs


def anim_names():
    """-> dict(offboard=set, offboard_src=str, skate1=set, attrs_offboard=set, attrs_skate1=set)."""
    if "anim" in _cache:
        return _cache["anim"]
    sys.path.insert(0, os.path.join(REX, "SkateToolkit"))
    from skate_toolkit.formats import big
    res = {}
    a = big.open_big(os.path.join(_paths.SRC_GAME, "big", "miscload.big"))
    ob_names, ob_attrs = _abin_names(a.read("data/anim/OffBoard.abin"))
    on_names, _ = _abin_names(a.read("data/anim/OnBoard.abin"))
    if os.path.exists(CLIP_NAMES):
        res["offboard"] = {l.strip().upper() for l in open(CLIP_NAMES, encoding="utf-8") if l.strip()}
        res["offboard_src"] = "data/out/anim/clip_names.txt"
    else:
        res["offboard"] = set(ob_names)
        res["offboard_src"] = "sk83 OffBoard.abin record names (clip_names.txt not written yet)"
    res["sk83_onboard"] = set(on_names)
    res["offboard_kinds"] = ob_names
    b = big.open_big(os.path.join(SK1_DATA, "big", "anim.big"))
    s1, s1a = _abin_names(b.read("data/anim/animationDB.abin"))
    res["skate1"] = set(s1)
    res["attrs_offboard"] = ob_attrs
    res["attrs_skate1"] = s1a
    _cache["anim"] = res
    return res


def skate1_camera_shots():
    """Shot names of Skate 1's Default_definitions.lua (Shot{ name = "..." }), lower case."""
    t = GS.skate1_text("data/script/camera/Default_definitions.lua")
    return {m.group(1).lower() for m in re.finditer(r'Shot\{\s*name\s*=\s*"([^"]+)"', t)}
