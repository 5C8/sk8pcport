// mods/offboard/convert/vault_spec.h - what of the Skate 3 vault the OffBoard mod carries (port of
// mods/offboard/tools/data/vault_spec.py: keep the two in step; the order of every list is the Python's and matters
// for the output bytes).
#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace offboard_conv {
namespace vault_spec {

// NEW_CLASSES: Skate 3 classes Skate 1 lacks; rows = the listed ones (+ ancestors), empty = every schema row.
struct NewClass {
    const char* name;
    std::vector<const char*> rows;
};
inline const std::vector<NewClass>& new_classes() {
    static const std::vector<NewClass> v = {
        {"physics_state_offboard", {}},
        {"physics_state_offboard_air", {}},
        {"physics_state_offboard_jump", {}},
        {"physics_state_offboard_pushing", {}},
        {"physics_biped", {}},
        {"physics_landingondeck", {}},
        {"physics_feetik", {}},
        {"physics_skeletonik", {}},
        {"physics_skatecontroller", {}},
        {"anim_moveobjects", {}},
        {"inputlistener", {}},
        {"camera_shots", {"offboard", "offboard_air", "offboard_ground", "offboard_low_air", "high_offboard",
                          "high_offboard_ground", "hippyjump", "hippyhurdle", "runout", "drop_in", "moving_object"}},
        {"aud_general", {"footstep"}},
        {"aud_randomeqtuning", {}},
        {"aud_cluster", {}},
        {"aud_splicer", {"water"}},
        {"aud_material", {}},
    };
    return v;
}

// ADD_FIELDS: Skate 3 fields of classes Skate 1 has (keyed entries of the offboard_ext_<class> classes).
struct AddFields {
    const char* cls;
    std::vector<const char*> fields;
};
inline const std::vector<AddFields>& add_fields() {
    static const std::vector<AddFields> v = {
        {"physics_airstates", {"MountRunLaunchY", "MountRunLaunchZ", "MountSprintLaunchY", "MountSprintLaunchZ"}},
        {"physics_jump", {"HippyJumpMinHeight", "HippyJumpMaxHeight"}},
        {"physics_wipeout", {"Wipeout_OB_VehicleScalar", "Wipeout_OB_VehicleContact", "Wipeout_OB_SkeletonMaxDisp",
                             "Wipeout_OB_SkeletonMaxContactArms", "Wipeout_OB_SkeletonMaxContact", "Wipeout_OB_MinSpeed",
                             "Wipeout_OB_MaxSquash", "Wipeout_OB_Air_SkelMaxDisp", "Wipeout_OB_Air_SkelMaxContact",
                             "Wipeout_OB_Air_MinSpeed", "MaxSpeedEnteringOffBoard", "MaxSpeedLandingOnBoard"}},
        {"physics_skeleton", {"SkateRootYOffset", "SkateRootDriveStr", "SkateRootCapsuleRadius", "SkateRootCapsuleLength"}},
        {"physics_animation", {"LandingOnDeckBLendVsTime"}},
        {"physics_feet", {"LandingOnDeckOffset", "LandingOnDeckEffectScalar"}},
        {"scoring2_states", {"OffboardMomentumCountdown", "OffboardLineCountdown", "HippyFlipBonusScale"}},
        {"anim_motion", {"offboard_air_foot_disttocog", "antic_length_to_hippy_height",
                         "offboard_preland_disttocom_vel_multiplier", "landingondeck_disttocog", "SprintCheckRisePerFrame",
                         "SprintCheckFallPerFrame"}},
        {"aud_clothing", {"200ab82413e0ff3d", "616ce02aa10d596f", "65e8997f265a4191", "6fd273157742ac4b",
                          "76de6529a45ac896", "8aa9f40c9ceabca6", "9913d205d51e5f24", "a3a1bb4e3acd6927",
                          "f0f46ba2d527e511", "fcbafb90598f3b83"}},
    };
    return v;
}

// REFSPEC_ARRAY_FILTER: (class, array field) -> (class of the referenced rows, element offset of the row key).
struct RefSpecFilter {
    const char* cls;
    const char* field;
    const char* ref_class;
    uint32_t key_offset;
};
inline const std::vector<RefSpecFilter>& refspec_array_filter() {
    static const std::vector<RefSpecFilter> v = {
        {"aud_general", "Grass_Splice_Tuning", "aud_cluster", 0x10},
        {"aud_general", "Metal_Splice_Tuning", "aud_cluster", 0x10},
    };
    return v;
}

// NEW_ROWS: rows added to classes Skate 1 has (the separate vault carries them as ext rows).
inline const std::vector<std::pair<const char*, std::vector<const char*>>>& new_rows() {
    static const std::vector<std::pair<const char*, std::vector<const char*>>> v = {
        {"anim_motion", {"locomotion", "hippy_flip"}},
    };
    return v;
}
inline std::vector<const char*> new_rows_of(const std::string& c) {
    for (const auto& r : new_rows())
        if (c == r.first) return r.second;
    return {};
}

// TYPE_RENAME: Skate 3 type name -> the name the mod's vault uses.
inline std::string tname(const std::string& t) {
    if (t == "Math::Vector3") return "rw::math::Vector3";
    if (t == "Sk8::AudioSurfaceMap") return "Sk8::AudioSurfaceMap_sk83";
    return t;
}

constexpr uint8_t kStripFlags = 0x20;       // STRIP_FLAGS: definition flag bit Skate 1 lacks
constexpr uint8_t kStripNodeFlags = 0x8;    // STRIP_NODE_FLAGS: entry node flag bit Skate 1 lacks

inline bool is_new_class(const std::string& c) {
    for (const NewClass& n : new_classes())
        if (c == n.name) return true;
    return false;
}

} // namespace vault_spec
} // namespace offboard_conv
