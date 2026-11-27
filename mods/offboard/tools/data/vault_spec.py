"""Lane F: what of the Skate 3 vault the OffBoard port carries into Skate 1 (data/db/offboard.vlt).

Schema (classes, fields, layout offsets, rows) = sk83_na_m's (tables/vault_schema.tsv, the mod's generated headers);
values = retail Skate 3 db.big (session 30, vault_retail.py).

Chosen from the decomp's reads (src/**: class / field keys, the lane B/C/E sk8generated headers)
and lane E's inventory (data/extracted/inventory_data/vault_classes.tsv, relevance "core").

NEW_CLASSES   classes Skate 1 does not have: the whole sk83 class (every field, layout offsets
              and flags as in sk83) and the listed rows plus their ancestor rows (None = all rows).
ADD_FIELDS    classes Skate 1 has: sk83 fields it lacks, added as NON-layout fields (flags 0x4, no
              layout change, so no existing row changes size); the value is set as an entry on the
              Skate 1 "default" row (= what the sk83 "default" row resolves to; children inherit it).
NEW_ROWS      rows added to classes Skate 1 has (Skate 1 schema; see vault_offboard.py).
NOT_MERGED    sk83 rows whose class has a different design in Skate 1: exported as TSV only.
TYPE_RENAME   sk83 type name -> the Skate 1 type of the same data (same size, same fields).
"""

NEW_CLASSES = {
    # physics states / systems (lanes B, C, D)
    "physics_state_offboard": None,
    "physics_state_offboard_air": None,
    "physics_state_offboard_jump": None,
    "physics_state_offboard_pushing": None,
    "physics_biped": None,
    "physics_landingondeck": None,
    "physics_feetik": None,
    "physics_skeletonik": None,
    "physics_skatecontroller": None,
    "anim_moveobjects": None,
    # input (lane E: ActionGraphInputListener OB_* stick curves)
    "inputlistener": None,
    # camera (lane E): the OffBoard shots; Skate 1's camera does not read camera_shots, the mod's camera hooks read
    # OptionUseFreeCamStick of the shots the merged camera graph chooses off board (runout, drop_in included)
    "camera_shots": ["offboard", "offboard_air", "offboard_ground", "offboard_low_air",
                     "high_offboard", "high_offboard_ground", "hippyjump", "hippyhurdle", "runout", "drop_in",
                     "moving_object"],
    # audio (lane E: SFXObj_OffBoard / footstepcommon)
    "aud_general": ["footstep"],
    "aud_randomeqtuning": None,
    "aud_cluster": None,
    "aud_splicer": ["water"],
    "aud_material": None,
}

ADD_FIELDS = {
    "physics_airstates": ["MountRunLaunchY", "MountRunLaunchZ", "MountSprintLaunchY", "MountSprintLaunchZ"],
    "physics_jump": ["HippyJumpMinHeight", "HippyJumpMaxHeight"],
    "physics_wipeout": ["Wipeout_OB_VehicleScalar", "Wipeout_OB_VehicleContact", "Wipeout_OB_SkeletonMaxDisp",
                        "Wipeout_OB_SkeletonMaxContactArms", "Wipeout_OB_SkeletonMaxContact", "Wipeout_OB_MinSpeed",
                        "Wipeout_OB_MaxSquash", "Wipeout_OB_Air_SkelMaxDisp", "Wipeout_OB_Air_SkelMaxContact",
                        "Wipeout_OB_Air_MinSpeed", "MaxSpeedEnteringOffBoard", "MaxSpeedLandingOnBoard"],
    "physics_skeleton": ["SkateRootYOffset", "SkateRootDriveStr", "SkateRootCapsuleRadius", "SkateRootCapsuleLength"],
    "physics_animation": ["LandingOnDeckBLendVsTime"],
    "physics_feet": ["LandingOnDeckOffset", "LandingOnDeckEffectScalar"],
    "scoring2_states": ["OffboardMomentumCountdown", "OffboardLineCountdown", "HippyFlipBonusScale"],
    "anim_motion": ["offboard_air_foot_disttocog", "antic_length_to_hippy_height",
                    "offboard_preland_disttocom_vel_multiplier", "landingondeck_disttocog",
                    "SprintCheckRisePerFrame", "SprintCheckFallPerFrame"],
    # the cloth foley splices GetFootStepClothSplice reads (names unknown: keys)
    "aud_clothing": ["200ab82413e0ff3d", "616ce02aa10d596f", "65e8997f265a4191", "6fd273157742ac4b",
                     "76de6529a45ac896", "8aa9f40c9ceabca6", "9913d205d51e5f24", "a3a1bb4e3acd6927",
                     "f0f46ba2d527e511", "fcbafb90598f3b83"],
}

# Session 30: every value comes from retail Skate 3's db.big (vault_retail.py; the schema of the classes above is
# tables/vault_schema.tsv). Up to session 29 the source was sk83_na_m's db.big with retail values patched over
# (RETAIL_VALUES: physics_state_offboard GrabBoxSize / GrabBoxSizeGrabbing / TurnAngleVsInput, physics_wipeout
# Wipeout_OB_Air_*; RETAIL_AUDIO_CLASSES: aud_general, aud_clothing, aud_splicer, aud_material, aud_cluster,
# aud_randomeqtuning); both lists are gone.

# Array fields whose elements reference a row through an Attrib::RefSpec (collection key at the given element
# offset): vault_retail.py keeps only the elements whose row is one the mod carries (vault_schema.tsv rows of that
# class). Retail's aud_general footstep Grass_Splice_Tuning (6) / Metal_Splice_Tuning (8) end with elements for its
# new jump splices, tuned by aud_cluster rows {grass,metal}_*_jump the mod does not carry (retail-only rows, no code
# in the mod plays those splices): they are left out, 4 / 6 elements stay (session 25 kept sk83's counts instead).
REFSPEC_ARRAY_FILTER = {
    ("aud_general", "Grass_Splice_Tuning"): ("aud_cluster", 0x10),
    ("aud_general", "Metal_Splice_Tuning"): ("aud_cluster", 0x10),
}

NEW_ROWS = {
    "anim_motion": ["locomotion", "hippy_flip"],
}

NOT_MERGED = {
    # sk83 rumble is a different class design (20 per-row fields: enabled, graphs, scalar/offset
    # tRumbleInfo) from Skate 1's (69 per-surface tRumbleInfo fields): nothing to merge into.
    "rumble": ["foot_steps"],
}

TYPE_RENAME = {
    "Math::Vector3": "rw::math::Vector3",     # Skate 1 physics_skeleton holds the same fields as rw::math::Vector3 (16 B)
    # sk83's surface map is 72 bytes, Skate 1's Sk8::AudioSurfaceMap 40: a distinct type name keeps
    # both (only aud_general.sfx_map uses it; the "footstep" row has no sfx_map value)
    "Sk8::AudioSurfaceMap": "Sk8::AudioSurfaceMap_sk83",
}

# Definition flag bits Skate 1's AttribSys 1.1 does not define (attribsys.h Definition::Flags stops at
# kIsStatic 0x10). sk83 sets 0x20 on every field whose type holds an Attrib::RefSpec (171 RefSpec fields,
# the ClassRefSpec_* types, the splice tuning arrays); Skate 1 marks RefSpec fields without it.
STRIP_FLAGS = 0x20

# lane B/C header names that were "named by use" -> the real sk83 field at that layout offset
# (resolved by vault_offboard.py names; kept here for the report)
NAMED_BY_USE = {
    ("physics_skeleton", 0x90): ("OffBoardRootHeight", "SkateRootYOffset"),
    ("physics_skeleton", 0x94): ("mUnknown_94", "SkateRootDriveStr"),
    ("physics_skeleton", 0x98): ("OffBoardStepHeightA", "SkateRootCapsuleRadius"),
    ("physics_skeleton", 0x9C): ("OffBoardStepHeightB", "SkateRootCapsuleLength"),
    ("physics_wipeout", 0x60): ("Wipeout_OffBoardVehicleScalar", "Wipeout_OB_VehicleScalar"),
    ("physics_wipeout", 0x64): ("Wipeout_OffBoardVehicleContact", "Wipeout_OB_VehicleContact"),
    ("physics_wipeout", 0x68): ("Wipeout_OffBoardSkeletonMaxDisp", "Wipeout_OB_SkeletonMaxDisp"),
    ("physics_wipeout", 0x6C): ("Wipeout_OffBoardSkeletonMaxContactArms", "Wipeout_OB_SkeletonMaxContactArms"),
    ("physics_wipeout", 0x70): ("Wipeout_OffBoardSkeletonMaxContact", "Wipeout_OB_SkeletonMaxContact"),
    ("physics_wipeout", 0x74): ("Wipeout_OffBoardMinSpeed", "Wipeout_OB_MinSpeed"),
    ("physics_wipeout", 0x78): ("Wipeout_OffBoardMaxSquash", "Wipeout_OB_MaxSquash"),
    ("physics_wipeout", 0x7C): ("Wipeout_OffBoardAirSkeletonMaxDisp", "Wipeout_OB_Air_SkelMaxDisp"),
    ("physics_wipeout", 0x80): ("Wipeout_OffBoardAirSkeletonMaxContact", "Wipeout_OB_Air_SkelMaxContact"),
    ("physics_wipeout", 0x84): ("Wipeout_OffBoardAirMinSpeed", "Wipeout_OB_Air_MinSpeed"),
}

# Collection entry node flag bits Skate 1 does not define (attribhashmap.h Node: kRelease 1, kArray 2,
# kInherited 4, kLaidOut 0x10, kStatic 0x20, kByValue 0x40). sk83 sets 0x8 on 1930 entries (alone or
# with kArray); Skate 1's vault never does.
STRIP_NODE_FLAGS = 0x8
