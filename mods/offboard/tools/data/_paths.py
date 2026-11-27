"""Where the OffBoard data tools read and write (Skate1PC copy of the decomp repo's tools/data).

Read-only inputs:
  DECOMP   the skate3-offboard-decomp repo (data/extracted, census, src): env OFFBOARD_DECOMP
  S1PC     this Skate1PC tree (source/ for the Skate 1 class / factory scans): derived from this file
  REX      REXGLUE folder (SkateToolkit import, sk83 game data, sk83 image): env OFFBOARD_REX
Outputs:
  OUT      out\\offboard_data\\build (anim/, graph/, vault/, audio/): env OFFBOARD_OUT
"""

import os

HERE = os.path.dirname(os.path.abspath(__file__))
# mods/offboard/tools/data -> Skate1PC root
S1PC = os.path.normpath(os.path.join(HERE, "..", "..", "..", ".."))
S1SRC = os.path.join(S1PC, "source")
REX = os.environ.get("OFFBOARD_REX", os.environ.get("OFFBOARD_REX", ".."))
DECOMP = os.environ.get("OFFBOARD_DECOMP", os.path.join(REX, "skate3-offboard-decomp"))
OUT = os.environ.get("OFFBOARD_OUT", r"out\offboard_data\build")
SK83_GAME = os.path.join(REX, r"sk83_na_m\out\build\win-amd64-relwithdebinfo\game\data")
# Retail Skate 3 (May 2010 TU) db.big, the one SkateToolkit did not modify (the release folder's db.big is toolkit-edited):
# the source of vault_spec.RETAIL_VALUES and graph_camera_shots.RETAIL_ROWS.
RETAIL_DB = os.environ.get("OFFBOARD_RETAIL_DB", os.path.join(
    REX, r"skate3recomp\out\build\win-amd64-release\game\data\big\db.big.toolkit_original"))
# Retail Skate 3 game data (miscload.big: the graphs and OffBoard.abin; unmodified, May 31 dates).
RETAIL_GAME = os.path.join(REX, "skate3recomp", "out", "build", "win-amd64-release", "game", "data")
# Source of the graphs and the anim DB (session 24, phase C): "retail" (default) or "sk83" (the sk83_na_m data the mod
# used up to session 23): env OFFBOARD_SRC. Graph extracts live in DECOMP data/extracted/<SRC>_raw / <SRC>_offboard.
SRC = os.environ.get("OFFBOARD_SRC", "retail")
assert SRC in ("retail", "sk83"), SRC
SRC_GAME = RETAIL_GAME if SRC == "retail" else SK83_GAME
SK1_DATA = os.environ.get("OFFBOARD_SK1_DATA", r"skate1\data")
SK1_PC = os.environ.get("OFFBOARD_SK1_PC", r"pcdata")


def out(*p):
    return os.path.join(OUT, *p)


def decomp(*p):
    return os.path.join(DECOMP, *p)


# Graph build (session 30): the anim build's clip_names.txt (an output of our own build; graph_names.anim_names) and the
# Skate 1 miscload.big the graph build reads (Xbox data for the Python reference; the PC copy holds the same members).
CLIP_NAMES = os.environ.get("OFFBOARD_CLIP_NAMES") or out("anim", "clip_names.txt")
SK1_MISCLOAD = os.environ.get("OFFBOARD_SK1_MISCLOAD") or os.path.join(SK1_DATA, "big", "miscload.big")
