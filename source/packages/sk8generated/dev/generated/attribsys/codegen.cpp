// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Generated attribute system code of the game: the default data area, the schema version, the
/// (empty) table of classes built into the executable and the type handlers of the attribute value
/// types that hold collection references, found by type ID through TypeDesc::Lookup.

#include "codegen.h"
#include "audio/voicereflections.h"
#include "sk8extern/challenge/globalspawncharacterinfo.h"
#include "sk8extern/challenge/spectatorspawninfo.h"
#include "attribsys/runtime/attribsys.h"
#include "challenge/challengestatus.h"
#include "audio/materialinfo.h"
#include "livingworld/livingworldreflecttypes.h"
#include "EASTL/list.h"
#include "rw/core/resource/resourcetarget.h"
#include "xcore/containers/xcontainer_common.h"
#include "be/be_unlockables.h"
#include "presentation/visualdirector/vddata.h"
#include "render/jpeg.h"
#include "render/lighting/lightman.h"
#include "render/renderreflecttypes.h"
#include "rw/math/vpu/matrix44.h"
#include "xcore/containers/xhash_map.h"

// What DefaultDataArea returns for every size: zeros, read in place of a missing attribute value.
static unsigned char gDefaultDataArea[2048];

namespace Attrib {

/**
  \brief The zero-filled data read in place of a missing attribute value.
  \param bytes  The size of the value (every value of up to 2048 bytes fits).
  \return       The default data area.
*/
// 0x827A5020
const void *DefaultDataArea(unsigned int bytes)
{
    return gDefaultDataArea;
}

/**
  \brief The version of the attribute schema this code was generated for.
  \return  The schema version key.
*/
// 0x827A5030
unsigned __int64 SchemaVersion()
{
    return 0xBE9CADCC47F6DCA1ull;
}

/**
  \brief The classes whose data is built into the executable: none in this game.
  \param count  Receives the number of entries (0).
  \return       The table (NULL).
*/
// 0x827A5120
const ClassStaticDesc *ClassStaticDesc::GetTable(unsigned int &count)
{
    count = 0;
    return NULL;
}

/**
  \brief The data of class classKey built into the executable: there is none in this game.
  \param classKey  The class key.
  \return          NULL.
*/
// 0x827A5140
const ClassStaticDesc *ClassStaticDesc::GetStatic(unsigned __int64 classKey)
{
    return NULL;
}

// The type handlers: Retain hands the value back, Clone copies it onto the heap, Clean and Release
// release the collections its RefSpec members hold.

// 0x827A65B8
void *Attrib_RefSpec_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A65C8
void *Attrib_RefSpec_TypeHandler::Clone(void *obj)
{
    return new RefSpec(*static_cast<const RefSpec *>(obj));
}

// 0x827A6650
void Attrib_RefSpec_TypeHandler::Clean(void *obj)
{
    static_cast<RefSpec *>(obj)->Clean();
}

// 0x827A6660
void Attrib_RefSpec_TypeHandler::Release(void *obj)
{
    static_cast<RefSpec *>(obj)->Clean();
}

// 0x827A5210
void *Sk8_Audio_ANSpeechRefSpec_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A5F60
void *Sk8_Audio_ANSpeechRefSpec_TypeHandler::Clone(void *obj)
{
    return new Sk8::Audio::ANSpeechRefSpec(*static_cast<const Sk8::Audio::ANSpeechRefSpec *>(obj));
}

// 0x827A5220
void Sk8_Audio_ANSpeechRefSpec_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::Audio::ANSpeechRefSpec *>(obj)->TuningParameters.Clean();
}

// 0x827A5230
void Sk8_Audio_ANSpeechRefSpec_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::Audio::ANSpeechRefSpec *>(obj)->TuningParameters.Clean();
}

// 0x827A5318
void *Sk8_Audio_CMSpeechRefSpec_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A5FE0
void *Sk8_Audio_CMSpeechRefSpec_TypeHandler::Clone(void *obj)
{
    return new Sk8::Audio::CMSpeechRefSpec(*static_cast<const Sk8::Audio::CMSpeechRefSpec *>(obj));
}

// 0x827A5328
void Sk8_Audio_CMSpeechRefSpec_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::Audio::CMSpeechRefSpec *>(obj)->TuningParameters.Clean();
}

// 0x827A5338
void Sk8_Audio_CMSpeechRefSpec_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::Audio::CMSpeechRefSpec *>(obj)->TuningParameters.Clean();
}

// 0x827A5420
void *Sk8_Audio_LWSpeechRefSpec_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A6060
void *Sk8_Audio_LWSpeechRefSpec_TypeHandler::Clone(void *obj)
{
    return new Sk8::Audio::LWSpeechRefSpec(*static_cast<const Sk8::Audio::LWSpeechRefSpec *>(obj));
}

// 0x827A5430
void Sk8_Audio_LWSpeechRefSpec_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::Audio::LWSpeechRefSpec *>(obj)->TuningParameters.Clean();
}

// 0x827A5440
void Sk8_Audio_LWSpeechRefSpec_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::Audio::LWSpeechRefSpec *>(obj)->TuningParameters.Clean();
}

// 0x827A5528
void *Sk8_Audio_MCSpeechRefSpec_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A60E0
void *Sk8_Audio_MCSpeechRefSpec_TypeHandler::Clone(void *obj)
{
    return new Sk8::Audio::MCSpeechRefSpec(*static_cast<const Sk8::Audio::MCSpeechRefSpec *>(obj));
}

// 0x827A5538
void Sk8_Audio_MCSpeechRefSpec_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::Audio::MCSpeechRefSpec *>(obj)->TuningParameters.Clean();
}

// 0x827A5548
void Sk8_Audio_MCSpeechRefSpec_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::Audio::MCSpeechRefSpec *>(obj)->TuningParameters.Clean();
}

// 0x827A5630
void *Sk8_Audio_tMaterialInfo_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A6160
void *Sk8_Audio_tMaterialInfo_TypeHandler::Clone(void *obj)
{
    return new Sk8::Audio::tMaterialInfo(*static_cast<const Sk8::Audio::tMaterialInfo *>(obj));
}

// 0x827A5640
void Sk8_Audio_tMaterialInfo_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::Audio::tMaterialInfo *>(obj)->VolumeMapping.Clean();
}

// 0x827A5650
void Sk8_Audio_tMaterialInfo_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::Audio::tMaterialInfo *>(obj)->VolumeMapping.Clean();
}

// 0x827A5798
void *Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A61D0
void *Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler::Clone(void *obj)
{
    return new Sk8::Challenge::tGlobalSpawnCharacterInfo(
        *static_cast<const Sk8::Challenge::tGlobalSpawnCharacterInfo *>(obj));
}

// 0x827A57A8
void Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::Challenge::tGlobalSpawnCharacterInfo *>(obj)->LivingWorldEntity.Clean();
}

// 0x827A57B8
void Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::Challenge::tGlobalSpawnCharacterInfo *>(obj)->LivingWorldEntity.Clean();
}

// 0x827A58C0
void *Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A6260
void *Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler::Clone(void *obj)
{
    return new Sk8::Challenge::tSpawnLivingWorldOnWaypointInfo(
        *static_cast<const Sk8::Challenge::tSpawnLivingWorldOnWaypointInfo *>(obj));
}

// 0x827A58D0
void Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::Challenge::tSpawnLivingWorldOnWaypointInfo *>(obj)->LivingWorldEntity.Clean();
}

// 0x827A58E0
void Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::Challenge::tSpawnLivingWorldOnWaypointInfo *>(obj)->LivingWorldEntity.Clean();
}

// 0x827A5A00
void *Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A62D0
void *Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler::Clone(void *obj)
{
    return new Sk8::Challenge::tSpectatorSpawnInfo(*static_cast<const Sk8::Challenge::tSpectatorSpawnInfo *>(obj));
}

// 0x827A5A10
void Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::Challenge::tSpectatorSpawnInfo *>(obj)->LivingWorldCategoryGroup.Clean();
}

// 0x827A5A20
void Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::Challenge::tSpectatorSpawnInfo *>(obj)->LivingWorldCategoryGroup.Clean();
}

// 0x827A5B38
void *Sk8_LivingWorld_tLWCensusEntry_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A6340
void *Sk8_LivingWorld_tLWCensusEntry_TypeHandler::Clone(void *obj)
{
    return new Sk8::LivingWorld::tLWCensusEntry(*static_cast<const Sk8::LivingWorld::tLWCensusEntry *>(obj));
}

// 0x827A5B48
void Sk8_LivingWorld_tLWCensusEntry_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::LivingWorld::tLWCensusEntry *>(obj)->Group.Clean();
}

// 0x827A5B58
void Sk8_LivingWorld_tLWCensusEntry_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::LivingWorld::tLWCensusEntry *>(obj)->Group.Clean();
}

// 0x827A5C48
void *Sk8_LivingWorld_tLWGroupEntry_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A63B8
void *Sk8_LivingWorld_tLWGroupEntry_TypeHandler::Clone(void *obj)
{
    return new Sk8::LivingWorld::tLWGroupEntry(*static_cast<const Sk8::LivingWorld::tLWGroupEntry *>(obj));
}

// 0x827A5C58
void Sk8_LivingWorld_tLWGroupEntry_TypeHandler::Clean(void *obj)
{
    static_cast<Sk8::LivingWorld::tLWGroupEntry *>(obj)->Category.Clean();
}

// 0x827A5C68
void Sk8_LivingWorld_tLWGroupEntry_TypeHandler::Release(void *obj)
{
    static_cast<Sk8::LivingWorld::tLWGroupEntry *>(obj)->Category.Clean();
}

// 0x827A5D58
void *Sk8_Render_tTechniqueData_TypeHandler::Retain(void *obj)
{
    return obj;
}

// 0x827A6430
void *Sk8_Render_tTechniqueData_TypeHandler::Clone(void *obj)
{
    return new Sk8::Render::tTechniqueData(*static_cast<const Sk8::Render::tTechniqueData *>(obj));
}

// 0x827A5D68
void Sk8_Render_tTechniqueData_TypeHandler::Clean(void *obj)
{
    Sk8::Render::tTechniqueData *techniqueData = static_cast<Sk8::Render::tTechniqueData *>(obj);
    techniqueData->technique.Clean();
    techniqueData->drawOrder.Clean();
}

// 0x827A5DB0
void Sk8_Render_tTechniqueData_TypeHandler::Release(void *obj)
{
    Sk8::Render::tTechniqueData *techniqueData = static_cast<Sk8::Render::tTechniqueData *>(obj);
    techniqueData->technique.Clean();
    techniqueData->drawOrder.Clean();
}

// The one instance of each type handler, in kTypeHandlers.
// 0x84120040 to 0x841200F0: their dynamic initializers (16 bytes apart, in this order)
static Attrib_RefSpec_TypeHandler Attrib_RefSpec_singleton;
static Sk8_Audio_ANSpeechRefSpec_TypeHandler Sk8_Audio_ANSpeechRefSpec_singleton;
static Sk8_Audio_CMSpeechRefSpec_TypeHandler Sk8_Audio_CMSpeechRefSpec_singleton;
static Sk8_Audio_LWSpeechRefSpec_TypeHandler Sk8_Audio_LWSpeechRefSpec_singleton;
static Sk8_Audio_MCSpeechRefSpec_TypeHandler Sk8_Audio_MCSpeechRefSpec_singleton;
static Sk8_Audio_tMaterialInfo_TypeHandler Sk8_Audio_tMaterialInfo_singleton;
static Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler Sk8_Challenge_tGlobalSpawnCharacterInfo_singleton;
static Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_singleton;
static Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler Sk8_Challenge_tSpectatorSpawnInfo_singleton;
static Sk8_LivingWorld_tLWCensusEntry_TypeHandler Sk8_LivingWorld_tLWCensusEntry_singleton;
static Sk8_LivingWorld_tLWGroupEntry_TypeHandler Sk8_LivingWorld_tLWGroupEntry_singleton;
static Sk8_Render_tTechniqueData_TypeHandler Sk8_Render_tTechniqueData_singleton;

} // namespace Attrib

// The type handlers by type ID (TypeDesc::NameToType of the type's name) for TypeDesc::Lookup: the
// IDs form an implicit binary search tree (node i has the children 2i+1, smaller, and 2i+2,
// larger); kTypeHandlers[i] is the handler of kTypeHandlerIds[i]. The last entry of each table
// is an unused terminator.
static unsigned int kTypeHandlerCount = 12;

static unsigned __int64 kTypeHandlerIds[13] = {
    0xA374B1D53C2FDA39ull,  // Sk8::Audio::MCSpeechRefSpec
    0x3C6B30C2A4A92910ull,  // Sk8::Challenge::tSpawnLivingWorldOnWaypointInfo
    0xE7CBD803A20A8276ull,  // Sk8::Audio::tMaterialInfo
    0x26F1C0B1AAC2F053ull,  // Sk8::LivingWorld::tLWCensusEntry
    0x97C5113DE9BD1AD6ull,  // Attrib::RefSpec
    0xB78A0FCB85092E88ull,  // Sk8::Challenge::tSpectatorSpawnInfo
    0xE80BBAD3BFA4A172ull,  // Sk8::LivingWorld::tLWGroupEntry
    0x265EDD74749DAA5Bull,  // Sk8::Render::tTechniqueData
    0x2BE3257001CE658Bull,  // Sk8::Challenge::tGlobalSpawnCharacterInfo
    0x66C90E0BE5793764ull,  // Sk8::Audio::ANSpeechRefSpec
    0xA232971852D24FDDull,  // Sk8::Audio::LWSpeechRefSpec
    0xAA9CE57FC7BF013Eull,  // Sk8::Audio::CMSpeechRefSpec
    0
};

static Attrib::ITypeHandler *kTypeHandlers[13] = {
    &Attrib::Sk8_Audio_MCSpeechRefSpec_singleton,
    &Attrib::Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_singleton,
    &Attrib::Sk8_Audio_tMaterialInfo_singleton,
    &Attrib::Sk8_LivingWorld_tLWCensusEntry_singleton,
    &Attrib::Attrib_RefSpec_singleton,
    &Attrib::Sk8_Challenge_tSpectatorSpawnInfo_singleton,
    &Attrib::Sk8_LivingWorld_tLWGroupEntry_singleton,
    &Attrib::Sk8_Render_tTechniqueData_singleton,
    &Attrib::Sk8_Challenge_tGlobalSpawnCharacterInfo_singleton,
    &Attrib::Sk8_Audio_ANSpeechRefSpec_singleton,
    &Attrib::Sk8_Audio_LWSpeechRefSpec_singleton,
    &Attrib::Sk8_Audio_CMSpeechRefSpec_singleton,
    NULL
};

namespace Attrib {

/**
  \brief Finds the handler of an attribute value type.
  \param t  The type ID (NameToType of the type's name).
  \return   Its handler, or NULL for a type without one (plain data).
*/
// 0x827A5ED0
ITypeHandler *TypeDesc::Lookup(unsigned __int64 t)
{
    unsigned int node = 0;
    while (node < kTypeHandlerCount && kTypeHandlerIds[node] != t)
        node = 2 * node + (kTypeHandlerIds[node] < t ? 1 : 0) + 1;
    return node < kTypeHandlerCount ? kTypeHandlers[node] : NULL;
}

/**
  \brief The type ID of a type name.
  \param name  The type's name (e.g. "Attrib::RefSpec").
  \return      Its key (StringToKey).
*/
// 0x827A5F58
unsigned __int64 TypeDesc::NameToType(const char *name)
{
    return StringToKey(name);
}

} // namespace Attrib

// codegen.obj was a bulk-build unit: the PDB names these 147 generated attribute class sources in its file list.
// None contributes code, data or strings to the binary, so their order and position are unknown (alphabetical
// here, the packages' default).
#include "classes/ai_character_groups.cpp"
#include "classes/ai_characters.cpp"
#include "classes/ai_skater.cpp"
#include "classes/ai_skater_profiles.cpp"
#include "classes/anim_carving.cpp"
#include "classes/anim_motion.cpp"
#include "classes/animation.cpp"
#include "classes/animation_drives.cpp"
#include "classes/aud_aems_rolling.cpp"
#include "classes/aud_an_speechevent.cpp"
#include "classes/aud_an_speechtuning.cpp"
#include "classes/aud_camera.cpp"
#include "classes/aud_clothing.cpp"
#include "classes/aud_cm_speechevent.cpp"
#include "classes/aud_cm_speechtuning.cpp"
#include "classes/aud_collisions.cpp"
#include "classes/aud_contacts.cpp"
#include "classes/aud_cracks.cpp"
#include "classes/aud_crowds.cpp"
#include "classes/aud_emitter.cpp"
#include "classes/aud_fehud.cpp"
#include "classes/aud_flange.cpp"
#include "classes/aud_grunts.cpp"
#include "classes/aud_lw_speechevent.cpp"
#include "classes/aud_lw_speechtuning.cpp"
#include "classes/aud_mapping.cpp"
#include "classes/aud_materials.cpp"
#include "classes/aud_mc_speechevent.cpp"
#include "classes/aud_mc_speechtuning.cpp"
#include "classes/aud_music.cpp"
#include "classes/aud_pedestrian.cpp"
#include "classes/aud_playlists.cpp"
#include "classes/aud_plugintest.cpp"
#include "classes/aud_rails.cpp"
#include "classes/aud_reverb.cpp"
#include "classes/aud_reverb_test.cpp"
#include "classes/aud_skateboard.cpp"
#include "classes/aud_speech.cpp"
#include "classes/aud_traffic_engine.cpp"
#include "classes/aud_treatments.cpp"
#include "classes/aud_tricks.cpp"
#include "classes/aud_volumemapping.cpp"
#include "classes/aud_wheels.cpp"
#include "classes/aud_wheelslide.cpp"
#include "classes/aud_whooshby.cpp"
#include "classes/aud_wp_ambience_test.cpp"
#include "classes/aud_wp_ambiences.cpp"
#include "classes/aud_wp_emitters.cpp"
#include "classes/ballspring.cpp"
#include "classes/cac_details.cpp"
#include "classes/cac_morph.cpp"
#include "classes/cac_position.cpp"
#include "classes/cac_snapshot.cpp"
#include "classes/camera.cpp"
#include "classes/camera_compass.cpp"
#include "classes/camera_grinddetector.cpp"
#include "classes/camera_lag_profile.cpp"
#include "classes/camera_positioner.cpp"
#include "classes/camera_shake.cpp"
#include "classes/camera_tether_behaviour.cpp"
#include "classes/camera_tracker.cpp"
#include "classes/challenge_messagehandlers.cpp"
#include "classes/challenge_states.cpp"
#include "classes/challenges.cpp"
#include "classes/colour_cube.cpp"
#include "classes/debugmanager.cpp"
#include "classes/drivetest.cpp"
#include "classes/effects.cpp"
#include "classes/fe.cpp"
#include "classes/light_probes.cpp"
#include "classes/livingworld.cpp"
#include "classes/livingworld_categorygroups.cpp"
#include "classes/livingworld_census.cpp"
#include "classes/livingworld_entities.cpp"
#include "classes/livingworld_entity_animation.cpp"
#include "classes/livingworld_entity_animation_debuginfo.cpp"
#include "classes/livingworld_entity_animation_postadjust.cpp"
#include "classes/livingworld_entity_headtracking.cpp"
#include "classes/livingworld_entitycategories.cpp"
#include "classes/livingworld_models.cpp"
#include "classes/livingworld_props.cpp"
#include "classes/livingworld_vehicle_characteristics.cpp"
#include "classes/livingworld_vehicle_drivers.cpp"
#include "classes/material_model.cpp"
#include "classes/medical_bill.cpp"
#include "classes/particleeffects.cpp"
#include "classes/pass.cpp"
#include "classes/physics.cpp"
#include "classes/physics_ai.cpp"
#include "classes/physics_airstates.cpp"
#include "classes/physics_animation.cpp"
#include "classes/physics_brakes.cpp"
#include "classes/physics_camera.cpp"
#include "classes/physics_collision.cpp"
#include "classes/physics_feet.cpp"
#include "classes/physics_feetik.cpp"
#include "classes/physics_friction.cpp"
#include "classes/physics_grinds.cpp"
#include "classes/physics_grinds_air.cpp"
#include "classes/physics_hat.cpp"
#include "classes/physics_heading.cpp"
#include "classes/physics_headtracking.cpp"
#include "classes/physics_jump.cpp"
#include "classes/physics_manual.cpp"
#include "classes/physics_pumping.cpp"
#include "classes/physics_push.cpp"
#include "classes/physics_reckoning.cpp"
#include "classes/physics_revert.cpp"
#include "classes/physics_rider.cpp"
#include "classes/physics_skeleton.cpp"
#include "classes/physics_skeleton_bones.cpp"
#include "classes/physics_skeleton_drives.cpp"
#include "classes/physics_skeleton_joints.cpp"
#include "classes/physics_slide.cpp"
#include "classes/physics_speed_conservation.cpp"
#include "classes/physics_speed_wobble.cpp"
#include "classes/physics_steering.cpp"
#include "classes/physics_surfaces.cpp"
#include "classes/physics_trajectory.cpp"
#include "classes/physics_wipeout.cpp"
#include "classes/physics_world.cpp"
#include "classes/physicsdeck.cpp"
#include "classes/physicstrucks.cpp"
#include "classes/physicstrucks_drives.cpp"
#include "classes/physicswheels.cpp"
#include "classes/postfx.cpp"
#include "classes/postfx_animation.cpp"
#include "classes/presentationmanager.cpp"
#include "classes/recognizer.cpp"
#include "classes/render_technique.cpp"
#include "classes/render_visualtreatments.cpp"
#include "classes/rendering.cpp"
#include "classes/rumble.cpp"
#include "classes/scoring2_general.cpp"
#include "classes/scoring2_states.cpp"
#include "classes/scoring_general.cpp"
#include "classes/scoring_trick.cpp"
#include "classes/six_axis.cpp"
#include "classes/skater_breadcrumbs.cpp"
#include "classes/slowmotion_controller.cpp"
#include "classes/sponsor.cpp"
#include "classes/state_controller.cpp"
#include "classes/visualtreatments_bail.cpp"
#include "classes/visualtreatments_challengeobjectives.cpp"
#include "classes/visualtreatments_funmeter.cpp"
#include "classes/visualtreatments_personalbests.cpp"
#include "classes/worldpainter_district.cpp"

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x827A5150: Attrib::Attrib_RefSpec_TypeHandler::~Attrib_RefSpec_TypeHandler (compiler-generated)
// 0x827A5158: Attrib::ITypeHandler::ITypeHandler (compiler-generated)
// 0x827A51D8: Attrib::Sk8_Audio_ANSpeechRefSpec_TypeHandler::Sk8_Audio_ANSpeechRefSpec_TypeHandler (compiler-generated)
// 0x827A5240: Sk8::Audio::ANSpeechRefSpec::ANSpeechRefSpec(const Sk8::Audio::ANSpeechRefSpec &) (compiler-generated)
// 0x827A5290: Attrib::Sk8_Audio_ANSpeechRefSpec_TypeHandler::~Sk8_Audio_ANSpeechRefSpec_TypeHandler (compiler-generated)
// 0x827A5300: Attrib::Sk8_Audio_CMSpeechRefSpec_TypeHandler::Sk8_Audio_CMSpeechRefSpec_TypeHandler (compiler-generated)
// 0x827A5348: Sk8::Audio::CMSpeechRefSpec::CMSpeechRefSpec(const Sk8::Audio::CMSpeechRefSpec &) (compiler-generated)
// 0x827A5398: Attrib::Sk8_Audio_CMSpeechRefSpec_TypeHandler::~Sk8_Audio_CMSpeechRefSpec_TypeHandler (compiler-generated)
// 0x827A5408: Attrib::Sk8_Audio_LWSpeechRefSpec_TypeHandler::Sk8_Audio_LWSpeechRefSpec_TypeHandler (compiler-generated)
// 0x827A5450: Sk8::Audio::LWSpeechRefSpec::LWSpeechRefSpec(const Sk8::Audio::LWSpeechRefSpec &) (compiler-generated)
// 0x827A54A0: Attrib::Sk8_Audio_LWSpeechRefSpec_TypeHandler::~Sk8_Audio_LWSpeechRefSpec_TypeHandler (compiler-generated)
// 0x827A5510: Attrib::Sk8_Audio_MCSpeechRefSpec_TypeHandler::Sk8_Audio_MCSpeechRefSpec_TypeHandler (compiler-generated)
// 0x827A5558: Sk8::Audio::MCSpeechRefSpec::MCSpeechRefSpec(const Sk8::Audio::MCSpeechRefSpec &) (compiler-generated)
// 0x827A55A8: Attrib::Sk8_Audio_MCSpeechRefSpec_TypeHandler::~Sk8_Audio_MCSpeechRefSpec_TypeHandler (compiler-generated)
// 0x827A5618: Attrib::Sk8_Audio_tMaterialInfo_TypeHandler::Sk8_Audio_tMaterialInfo_TypeHandler (compiler-generated)
// 0x827A5660: Sk8::Audio::tMaterialInfo::tMaterialInfo(const Sk8::Audio::tMaterialInfo &) (compiler-generated)
// 0x827A5710: Attrib::Sk8_Audio_tMaterialInfo_TypeHandler::~Sk8_Audio_tMaterialInfo_TypeHandler (compiler-generated)
// 0x827A5780: Attrib::Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler::Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler (compiler-generated)
// 0x827A57C8: Sk8::Challenge::tGlobalSpawnCharacterInfo::tGlobalSpawnCharacterInfo(const Sk8::Challenge::tGlobalSpawnCharacterInfo &) (compiler-generated)
// 0x827A5838: Attrib::Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler::~Sk8_Challenge_tGlobalSpawnCharacterInfo_TypeHandler (compiler-generated)
// 0x827A58A8: Attrib::Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler::Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler (compiler-generated)
// 0x827A58F0: Sk8::Challenge::tSpawnLivingWorldOnWaypointInfo::tSpawnLivingWorldOnWaypointInfo(const Sk8::Challenge::tSpawnLivingWorldOnWaypointInfo &) (compiler-generated)
// 0x827A5978: Attrib::Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler::~Sk8_Challenge_tSpawnLivingWorldOnWaypointInfo_TypeHandler (compiler-generated)
// 0x827A59E8: Attrib::Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler::Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler (compiler-generated)
// 0x827A5A30: Sk8::Challenge::tSpectatorSpawnInfo::tSpectatorSpawnInfo(const Sk8::Challenge::tSpectatorSpawnInfo &) (compiler-generated)
// 0x827A5AB0: Attrib::Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler::~Sk8_Challenge_tSpectatorSpawnInfo_TypeHandler (compiler-generated)
// 0x827A5B20: Attrib::Sk8_LivingWorld_tLWCensusEntry_TypeHandler::Sk8_LivingWorld_tLWCensusEntry_TypeHandler (compiler-generated)
// 0x827A5B68: Sk8::LivingWorld::tLWCensusEntry::tLWCensusEntry(const Sk8::LivingWorld::tLWCensusEntry &) (compiler-generated)
// 0x827A5BC0: Attrib::Sk8_LivingWorld_tLWCensusEntry_TypeHandler::~Sk8_LivingWorld_tLWCensusEntry_TypeHandler (compiler-generated)
// 0x827A5C30: Attrib::Sk8_LivingWorld_tLWGroupEntry_TypeHandler::Sk8_LivingWorld_tLWGroupEntry_TypeHandler (compiler-generated)
// 0x827A5C78: Sk8::LivingWorld::tLWGroupEntry::tLWGroupEntry(const Sk8::LivingWorld::tLWGroupEntry &) (compiler-generated)
// 0x827A5CD0: Attrib::Sk8_LivingWorld_tLWGroupEntry_TypeHandler::~Sk8_LivingWorld_tLWGroupEntry_TypeHandler (compiler-generated)
// 0x827A5D40: Attrib::Sk8_Render_tTechniqueData_TypeHandler::Sk8_Render_tTechniqueData_TypeHandler (compiler-generated)
// 0x827A5DF8: Sk8::Render::tTechniqueData::tTechniqueData(const Sk8::Render::tTechniqueData &) (compiler-generated)
// 0x827A5E60: Attrib::Sk8_Render_tTechniqueData_TypeHandler::~Sk8_Render_tTechniqueData_TypeHandler (compiler-generated)
// 0x827A64B8: Attrib::Attrib_RefSpec_TypeHandler::Attrib_RefSpec_TypeHandler (compiler-generated)
