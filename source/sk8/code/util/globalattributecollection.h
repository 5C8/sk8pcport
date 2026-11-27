// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::GlobalAttributeCollection: the game-wide table of default attribute (Attrib::Gen) collections
/// loaded once at startup, one pointer per audio, physics, animation, scoring and input class.

#ifndef UTIL_GLOBALATTRIBUTECOLLECTION_H
#define UTIL_GLOBALATTRIBUTECOLLECTION_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Attrib {
namespace Gen {

class ai_skater;
class anim_carving;
class anim_motion;
class animation;
class aud_an_speechtuning;
class aud_clothing;
class aud_cm_speechtuning;
class aud_collisions;
class aud_contacts;
class aud_fehud;
class aud_grunts;
class aud_lw_speechtuning;
class aud_mc_speechtuning;
class aud_music;
class aud_pedestrian;
class aud_rails;
class aud_skateboard;
class aud_speech;
class aud_treatments;
class aud_wheelslide;
class aud_wp_ambience_test;
class livingworld_entity_animation_debuginfo;
class physics;
class physics_ai;
class physics_airstates;
class physics_animation;
class physics_brakes;
class physics_camera;
class physics_collision;
class physics_feet;
class physics_feetiK;
class physics_friction;
class physics_grinds;
class physics_grinds_air;
class physics_heading;
class physics_jump;
class physics_manual;
class physics_pumping;
class physics_push;
class physics_reckoning;
class physics_skeleton;
class physics_slide;
class physics_speed_conservation;
class physics_steering;
class physics_trajectory;
class physics_wipeout;
class physics_world;
class physicsdeck;
class physicstrucks;
class physicstrucks_drives;
class physicswheels;
class recognizer;
class rumble;
class scoring2_general;
class scoring_general;
class six_axis;

} // namespace Gen
} // namespace Attrib
template <typename T> class DynamicMemorySingletonTypeTraits;
namespace Sk8 {

/// The game-wide table of default attribute instances (Attrib::Gen audio, physics, animation,
/// scoring, controller recognizer and rumble classes): the constructor loads one per member from
/// its collection and the destructor releases them.
class GlobalAttributeCollection
{
public:
    Attrib::Gen::ai_skater *ai_skater_default;
    Attrib::Gen::aud_skateboard *aud_skateboard_default;
    Attrib::Gen::aud_wheelslide *aud_wheelslide_default;
    Attrib::Gen::aud_contacts *aud_contacts_default;
    Attrib::Gen::aud_music *aud_music_default;
    Attrib::Gen::aud_fehud *aud_fehud_default;
    Attrib::Gen::aud_collisions *aud_collisions_default;
    Attrib::Gen::aud_clothing *aud_clothing_default;
    Attrib::Gen::aud_pedestrian *aud_pedestrian_default;
    Attrib::Gen::aud_grunts *aud_grunts_default;
    Attrib::Gen::aud_wp_ambience_test *aud_wp_ambience_test_default;
    Attrib::Gen::aud_treatments *aud_treatments_default;
    Attrib::Gen::aud_cm_speechtuning *aud_cm_speechtuning_default;
    Attrib::Gen::aud_mc_speechtuning *aud_mc_speechtuning_default;
    Attrib::Gen::aud_lw_speechtuning *aud_lw_speechtuning_default;
    Attrib::Gen::aud_an_speechtuning *aud_an_speechtuning_default;
    Attrib::Gen::aud_rails *aud_rails_default;
    Attrib::Gen::aud_speech *aud_speech_default;
    Attrib::Gen::livingworld_entity_animation_debuginfo *livingworld_entity_animation_debuginfo_default;
    Attrib::Gen::physicsdeck *physicsdeck_default;
    Attrib::Gen::physics_world *physics_world_default;
    Attrib::Gen::physicswheels *physicswheels_default;
    Attrib::Gen::physicstrucks_drives *physicstrucks_drives_default;
    Attrib::Gen::physics_grinds *physics_grinds_default;
    Attrib::Gen::physics_grinds_air *physics_grinds_air_default;
    Attrib::Gen::physics_brakes *physics_brakes_default;
    Attrib::Gen::physics_push *physics_push_default;
    Attrib::Gen::physics_steering *physics_steering_default;
    Attrib::Gen::physics_friction *physics_friction_default;
    Attrib::Gen::physics_feet *physics_feet_default;
    Attrib::Gen::physics_feetiK *physics_feetiK_postphysicsik;
    Attrib::Gen::physics_speed_conservation *physics_speed_conservation_default;
    Attrib::Gen::physics_manual *physics_manual_default;
    Attrib::Gen::physics_animation *physics_animation_default;
    Attrib::Gen::physics_jump *physics_jump_default;
    Attrib::Gen::animation *animation_default;
    Attrib::Gen::animation *animation_twistbones;
    Attrib::Gen::physicstrucks *physicstrucks_default;
    Attrib::Gen::physics *physics_default;
    Attrib::Gen::physics_reckoning *physics_reckoning_default;
    Attrib::Gen::physics_trajectory *physics_trajectory_default;
    Attrib::Gen::physics_skeleton *physics_skeleton_default;
    Attrib::Gen::physics_slide *physics_slide_default;
    Attrib::Gen::physics_pumping *physics_pumping_default;
    Attrib::Gen::physics_heading *physics_heading_default;
    Attrib::Gen::physics_camera *physics_camera_default;
    Attrib::Gen::physics_airstates *physics_airstates_default;
    Attrib::Gen::physics_wipeout *physics_wipeout_default;
    Attrib::Gen::physics_collision *physics_collision_default;
    Attrib::Gen::physics_ai *physics_ai_default;
    Attrib::Gen::physics_ai *physics_ai_unstreamed;
    Attrib::Gen::scoring_general *scoring_general_default;
    Attrib::Gen::scoring2_general *scoring2_general_default;
    Attrib::Gen::anim_carving *anim_carving_default;
    Attrib::Gen::recognizer *recognizer_left_stick;
    Attrib::Gen::recognizer *recognizer_right_stick;
    Attrib::Gen::anim_motion *anim_motion_jumping;
    Attrib::Gen::anim_motion *anim_motion_body_flip;
    Attrib::Gen::anim_motion *anim_motion_crouching;
    Attrib::Gen::anim_motion *anim_motion_body_spin;
    Attrib::Gen::anim_motion *anim_motion_anim_pump;
    Attrib::Gen::anim_motion *anim_motion_grind_twist;
    Attrib::Gen::anim_motion *anim_motion_pushing;
    Attrib::Gen::anim_motion *anim_motion_late_flip;
    Attrib::Gen::anim_motion *anim_motion_kickturn;
    Attrib::Gen::anim_motion *anim_motion_body_tilt;
    Attrib::Gen::anim_motion *anim_motion_power_slide;
    Attrib::Gen::anim_motion *anim_motion_inair_disttocog;
    Attrib::Gen::anim_motion *anim_motion_grind_height;
    Attrib::Gen::anim_motion *anim_motion_bumps;
    Attrib::Gen::anim_motion *anim_motion_auto_pump;
    Attrib::Gen::anim_motion *anim_motion_manual;
    Attrib::Gen::six_axis *six_axis_default;
    Attrib::Gen::rumble *rumble_default;
    friend class ::DynamicMemorySingletonTypeTraits<GlobalAttributeCollection>;    // TheGlobalAttributeCollection::Instance constructs it
private:
    GlobalAttributeCollection();

    ~GlobalAttributeCollection();
};

} // namespace Sk8

#endif // UTIL_GLOBALATTRIBUTECOLLECTION_H
