// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::GlobalAttributeCollection: creates and releases the game-wide default attribute instances.

#include "globalattributecollection.h"
#if defined(SK8_PC)
#include <stdio.h>
#include <stdlib.h>
#include "attribsys/runtime/common/attribprivate.h"
#endif

#include "generated/attribsys/classes/ai_skater.h"
#include "generated/attribsys/classes/anim_carving.h"
#include "generated/attribsys/classes/anim_motion.h"
#include "generated/attribsys/classes/animation.h"
#include "generated/attribsys/classes/aud_an_speechtuning.h"
#include "generated/attribsys/classes/aud_clothing.h"
#include "generated/attribsys/classes/aud_cm_speechtuning.h"
#include "generated/attribsys/classes/aud_collisions.h"
#include "generated/attribsys/classes/aud_contacts.h"
#include "generated/attribsys/classes/aud_fehud.h"
#include "generated/attribsys/classes/aud_grunts.h"
#include "generated/attribsys/classes/aud_lw_speechtuning.h"
#include "generated/attribsys/classes/aud_mc_speechtuning.h"
#include "generated/attribsys/classes/aud_music.h"
#include "generated/attribsys/classes/aud_pedestrian.h"
#include "generated/attribsys/classes/aud_rails.h"
#include "generated/attribsys/classes/aud_skateboard.h"
#include "generated/attribsys/classes/aud_speech.h"
#include "generated/attribsys/classes/aud_treatments.h"
#include "generated/attribsys/classes/aud_wheelslide.h"
#include "generated/attribsys/classes/aud_wp_ambience_test.h"
#include "generated/attribsys/classes/livingworld_entity_animation_debuginfo.h"
#include "generated/attribsys/classes/physics.h"
#include "generated/attribsys/classes/physics_ai.h"
#include "generated/attribsys/classes/physics_airstates.h"
#include "generated/attribsys/classes/physics_animation.h"
#include "generated/attribsys/classes/physics_brakes.h"
#include "generated/attribsys/classes/physics_camera.h"
#include "generated/attribsys/classes/physics_collision.h"
#include "generated/attribsys/classes/physics_feet.h"
#include "generated/attribsys/classes/physics_feetik.h"
#include "generated/attribsys/classes/physics_friction.h"
#include "generated/attribsys/classes/physics_grinds.h"
#include "generated/attribsys/classes/physics_grinds_air.h"
#include "generated/attribsys/classes/physics_heading.h"
#include "generated/attribsys/classes/physics_jump.h"
#include "generated/attribsys/classes/physics_manual.h"
#include "generated/attribsys/classes/physics_pumping.h"
#include "generated/attribsys/classes/physics_push.h"
#include "generated/attribsys/classes/physics_reckoning.h"
#include "generated/attribsys/classes/physics_skeleton.h"
#include "generated/attribsys/classes/physics_slide.h"
#include "generated/attribsys/classes/physics_speed_conservation.h"
#include "generated/attribsys/classes/physics_steering.h"
#include "generated/attribsys/classes/physics_trajectory.h"
#include "generated/attribsys/classes/physics_wipeout.h"
#include "generated/attribsys/classes/physics_world.h"
#include "generated/attribsys/classes/physicsdeck.h"
#include "generated/attribsys/classes/physicstrucks.h"
#include "generated/attribsys/classes/physicstrucks_drives.h"
#include "generated/attribsys/classes/physicswheels.h"
#include "generated/attribsys/classes/recognizer.h"
#include "generated/attribsys/classes/rumble.h"
#include "generated/attribsys/classes/scoring2_general.h"
#include "generated/attribsys/classes/scoring_general.h"
#include "generated/attribsys/classes/six_axis.h"

// Keys of the attribute collections the instances are read from (Attrib::StringToKey of the
// collection name, as the binary has them precomputed).
#define COLLECTION_KEY_DEFAULT         0xD7EDBD362D7D2152ull // "default"
#define COLLECTION_KEY_POSTPHYSICSIK   0x3D6F0C434383DCA1ull // "postphysicsik"
#define COLLECTION_KEY_TWISTBONES      0x2DB7709645A19CE8ull // "twistbones"
#define COLLECTION_KEY_UNSTREAMED      0x72542C92133363E5ull // "unstreamed"
#define COLLECTION_KEY_LEFT_STICK      0x0CAF1482A6101FA3ull // "left_stick"
#define COLLECTION_KEY_RIGHT_STICK     0xEDFAD6A73A279045ull // "right_stick"
#define COLLECTION_KEY_JUMPING         0xAC260B44FA3CA0A4ull // "jumping"
#define COLLECTION_KEY_BODY_FLIP       0x3FC308E69AEA6385ull // "body_flip"
#define COLLECTION_KEY_CROUCHING       0x2D5BA8BE3CCBA8FBull // "crouching"
#define COLLECTION_KEY_BODY_SPIN       0xDCBADE97CA665643ull // "body_spin"
#define COLLECTION_KEY_ANIM_PUMP       0xD40D1DC0353679D7ull // "anim_pump"
#define COLLECTION_KEY_GRIND_TWIST     0x861925F635314ABDull // "grind_twist"
#define COLLECTION_KEY_PUSHING         0x9DC4354DBE428A7Full // "pushing"
#define COLLECTION_KEY_LATE_FLIP       0x36F56D5929A81B66ull // "late_flip"
#define COLLECTION_KEY_KICKTURN        0xA168897919752875ull // "kickturn"
#define COLLECTION_KEY_BODY_TILT       0xDDCDC2A88E43A628ull // "body_tilt"
#define COLLECTION_KEY_POWER_SLIDE     0xD124E6721B8EFC67ull // "power_slide"
#define COLLECTION_KEY_INAIR_DISTTOCOG 0x995BB00613B8645Aull // "inair_disttocog"
#define COLLECTION_KEY_GRIND_HEIGHT    0x3CCE4D5548190472ull // "grind_height"
#define COLLECTION_KEY_BUMPS           0x7823ADA8E7C896AAull // "bumps"
#define COLLECTION_KEY_AUTO_PUMP       0x5E223C914F2F5DB3ull // "auto_pump"
#define COLLECTION_KEY_MANUAL          0x5B834C31011879CDull // "manual"

// Every member of GlobalAttributeCollection, in declaration order: X(Attrib::Gen class, member,
// collection key). The constructor and destructor each expand the whole list on one line, as the
// binary's line table shows (all of the constructor's code on one line, likewise the destructor's).
#define GLOBAL_ATTRIBUTE_COLLECTION_MEMBERS(X) \
    X(ai_skater,                              ai_skater_default,                              COLLECTION_KEY_DEFAULT) \
    X(aud_skateboard,                         aud_skateboard_default,                         COLLECTION_KEY_DEFAULT) \
    X(aud_wheelslide,                         aud_wheelslide_default,                         COLLECTION_KEY_DEFAULT) \
    X(aud_contacts,                           aud_contacts_default,                           COLLECTION_KEY_DEFAULT) \
    X(aud_music,                              aud_music_default,                              COLLECTION_KEY_DEFAULT) \
    X(aud_fehud,                              aud_fehud_default,                              COLLECTION_KEY_DEFAULT) \
    X(aud_collisions,                         aud_collisions_default,                         COLLECTION_KEY_DEFAULT) \
    X(aud_clothing,                           aud_clothing_default,                           COLLECTION_KEY_DEFAULT) \
    X(aud_pedestrian,                         aud_pedestrian_default,                         COLLECTION_KEY_DEFAULT) \
    X(aud_grunts,                             aud_grunts_default,                             COLLECTION_KEY_DEFAULT) \
    X(aud_wp_ambience_test,                   aud_wp_ambience_test_default,                   COLLECTION_KEY_DEFAULT) \
    X(aud_treatments,                         aud_treatments_default,                         COLLECTION_KEY_DEFAULT) \
    X(aud_cm_speechtuning,                    aud_cm_speechtuning_default,                    COLLECTION_KEY_DEFAULT) \
    X(aud_mc_speechtuning,                    aud_mc_speechtuning_default,                    COLLECTION_KEY_DEFAULT) \
    X(aud_lw_speechtuning,                    aud_lw_speechtuning_default,                    COLLECTION_KEY_DEFAULT) \
    X(aud_an_speechtuning,                    aud_an_speechtuning_default,                    COLLECTION_KEY_DEFAULT) \
    X(aud_rails,                              aud_rails_default,                              COLLECTION_KEY_DEFAULT) \
    X(aud_speech,                             aud_speech_default,                             COLLECTION_KEY_DEFAULT) \
    X(livingworld_entity_animation_debuginfo, livingworld_entity_animation_debuginfo_default, COLLECTION_KEY_DEFAULT) \
    X(physicsdeck,                            physicsdeck_default,                            COLLECTION_KEY_DEFAULT) \
    X(physics_world,                          physics_world_default,                          COLLECTION_KEY_DEFAULT) \
    X(physicswheels,                          physicswheels_default,                          COLLECTION_KEY_DEFAULT) \
    X(physicstrucks_drives,                   physicstrucks_drives_default,                   COLLECTION_KEY_DEFAULT) \
    X(physics_grinds,                         physics_grinds_default,                         COLLECTION_KEY_DEFAULT) \
    X(physics_grinds_air,                     physics_grinds_air_default,                     COLLECTION_KEY_DEFAULT) \
    X(physics_brakes,                         physics_brakes_default,                         COLLECTION_KEY_DEFAULT) \
    X(physics_push,                           physics_push_default,                           COLLECTION_KEY_DEFAULT) \
    X(physics_steering,                       physics_steering_default,                       COLLECTION_KEY_DEFAULT) \
    X(physics_friction,                       physics_friction_default,                       COLLECTION_KEY_DEFAULT) \
    X(physics_feet,                           physics_feet_default,                           COLLECTION_KEY_DEFAULT) \
    X(physics_feetiK,                         physics_feetiK_postphysicsik,                   COLLECTION_KEY_POSTPHYSICSIK) \
    X(physics_speed_conservation,             physics_speed_conservation_default,             COLLECTION_KEY_DEFAULT) \
    X(physics_manual,                         physics_manual_default,                         COLLECTION_KEY_DEFAULT) \
    X(physics_animation,                      physics_animation_default,                      COLLECTION_KEY_DEFAULT) \
    X(physics_jump,                           physics_jump_default,                           COLLECTION_KEY_DEFAULT) \
    X(animation,                              animation_default,                              COLLECTION_KEY_DEFAULT) \
    X(animation,                              animation_twistbones,                           COLLECTION_KEY_TWISTBONES) \
    X(physicstrucks,                          physicstrucks_default,                          COLLECTION_KEY_DEFAULT) \
    X(physics,                                physics_default,                                COLLECTION_KEY_DEFAULT) \
    X(physics_reckoning,                      physics_reckoning_default,                      COLLECTION_KEY_DEFAULT) \
    X(physics_trajectory,                     physics_trajectory_default,                     COLLECTION_KEY_DEFAULT) \
    X(physics_skeleton,                       physics_skeleton_default,                       COLLECTION_KEY_DEFAULT) \
    X(physics_slide,                          physics_slide_default,                          COLLECTION_KEY_DEFAULT) \
    X(physics_pumping,                        physics_pumping_default,                        COLLECTION_KEY_DEFAULT) \
    X(physics_heading,                        physics_heading_default,                        COLLECTION_KEY_DEFAULT) \
    X(physics_camera,                         physics_camera_default,                         COLLECTION_KEY_DEFAULT) \
    X(physics_airstates,                      physics_airstates_default,                      COLLECTION_KEY_DEFAULT) \
    X(physics_wipeout,                        physics_wipeout_default,                        COLLECTION_KEY_DEFAULT) \
    X(physics_collision,                      physics_collision_default,                      COLLECTION_KEY_DEFAULT) \
    X(physics_ai,                             physics_ai_default,                             COLLECTION_KEY_DEFAULT) \
    X(physics_ai,                             physics_ai_unstreamed,                          COLLECTION_KEY_UNSTREAMED) \
    X(scoring_general,                        scoring_general_default,                        COLLECTION_KEY_DEFAULT) \
    X(scoring2_general,                       scoring2_general_default,                       COLLECTION_KEY_DEFAULT) \
    X(anim_carving,                           anim_carving_default,                           COLLECTION_KEY_DEFAULT) \
    X(recognizer,                             recognizer_left_stick,                          COLLECTION_KEY_LEFT_STICK) \
    X(recognizer,                             recognizer_right_stick,                         COLLECTION_KEY_RIGHT_STICK) \
    X(anim_motion,                            anim_motion_jumping,                            COLLECTION_KEY_JUMPING) \
    X(anim_motion,                            anim_motion_body_flip,                          COLLECTION_KEY_BODY_FLIP) \
    X(anim_motion,                            anim_motion_crouching,                          COLLECTION_KEY_CROUCHING) \
    X(anim_motion,                            anim_motion_body_spin,                          COLLECTION_KEY_BODY_SPIN) \
    X(anim_motion,                            anim_motion_anim_pump,                          COLLECTION_KEY_ANIM_PUMP) \
    X(anim_motion,                            anim_motion_grind_twist,                        COLLECTION_KEY_GRIND_TWIST) \
    X(anim_motion,                            anim_motion_pushing,                            COLLECTION_KEY_PUSHING) \
    X(anim_motion,                            anim_motion_late_flip,                          COLLECTION_KEY_LATE_FLIP) \
    X(anim_motion,                            anim_motion_kickturn,                           COLLECTION_KEY_KICKTURN) \
    X(anim_motion,                            anim_motion_body_tilt,                          COLLECTION_KEY_BODY_TILT) \
    X(anim_motion,                            anim_motion_power_slide,                        COLLECTION_KEY_POWER_SLIDE) \
    X(anim_motion,                            anim_motion_inair_disttocog,                    COLLECTION_KEY_INAIR_DISTTOCOG) \
    X(anim_motion,                            anim_motion_grind_height,                       COLLECTION_KEY_GRIND_HEIGHT) \
    X(anim_motion,                            anim_motion_bumps,                              COLLECTION_KEY_BUMPS) \
    X(anim_motion,                            anim_motion_auto_pump,                          COLLECTION_KEY_AUTO_PUMP) \
    X(anim_motion,                            anim_motion_manual,                             COLLECTION_KEY_MANUAL) \
    X(six_axis,                               six_axis_default,                               COLLECTION_KEY_DEFAULT) \
    X(rumble,                                 rumble_default,                                 COLLECTION_KEY_DEFAULT)

namespace Sk8 {

/**
  \brief Creates every default attribute instance (Attrib::Gen class operator new, then the
         (collection key, message port 0) constructor).
*/
// 0x830AE488
GlobalAttributeCollection::GlobalAttributeCollection()
{
#define NEW_GLOBAL_ATTRIBUTE(type, member, key) member = new Attrib::Gen::type(key, 0);
    GLOBAL_ATTRIBUTE_COLLECTION_MEMBERS(NEW_GLOBAL_ATTRIBUTE)
#undef NEW_GLOBAL_ATTRIBUTE
#if defined(SK8_PC)
    // PC debug aid (not in the binary): SK8_ATTRIB_DUMP=<file> records which collection each
    // instance found, and whether the deck accessors read that collection's layout (checked by
    // port/converter/tests/vault_runtime_check.py).
    const char *dumpPath = getenv("SK8_ATTRIB_DUMP");
    FILE *dump = dumpPath != NULL && *dumpPath != '\0' ? fopen(dumpPath, "a") : NULL;
    if (dump != NULL)
    {
#define DUMP_GLOBAL_ATTRIBUTE(type, member, key) \
        { \
            const Attrib::Collection *c = member->GetConstCollection(); \
            fprintf(dump, "G %s %s %016llX found=%d\n", #type, #member, (unsigned long long)(key), c != NULL); \
        }
        GLOBAL_ATTRIBUTE_COLLECTION_MEMBERS(DUMP_GLOBAL_ATTRIBUTE)
#undef DUMP_GLOBAL_ATTRIBUTE
        const Attrib::Collection *deck = physicsdeck_default->GetConstCollection();
        fprintf(dump, "GL physicsdeck_default accessor reads the collection layout: %d\n",
                deck != NULL && reinterpret_cast<const char *>(&physicsdeck_default->DeckMass()) ==
                                    static_cast<const char *>(deck->GetLayout()) + offsetof(Attrib::Gen::physicsdeck::_LayoutStruct, DeckMass));
        fprintf(dump, "GV physicsdeck_default DeckMass=%.9g DeckWidth=%.9g DeckThickness=%.9g DeckStaticFriction=%.9g DeckEndCapsules=%d\n",
                physicsdeck_default->DeckMass(), physicsdeck_default->DeckWidth(), physicsdeck_default->DeckThickness(),
                physicsdeck_default->DeckStaticFriction(), physicsdeck_default->DeckEndCapsules());
        fclose(dump);
    }
#endif
}

/**
  \brief Deletes every default attribute instance, in declaration order.
*/
// 0x830B9AB0
GlobalAttributeCollection::~GlobalAttributeCollection()
{
#define DELETE_GLOBAL_ATTRIBUTE(type, member, key) delete member;
    GLOBAL_ATTRIBUTE_COLLECTION_MEMBERS(DELETE_GLOBAL_ATTRIBUTE)
#undef DELETE_GLOBAL_ATTRIBUTE
}

} // namespace Sk8
