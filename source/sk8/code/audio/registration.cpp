// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Registration of the audio SFX objects, SFX controllers, states and state managers with the state
/// manager base (their type and state infos), at audio start-up.

#include "registration.hpp"

#include "audio/SFXCTL/sfxctl_3dtrafficcarpos.hpp"
#include "audio/SFXCTL/sfxctl_collision.hpp"
#include "audio/SFXCTL/sfxctl_crowd.hpp"
#include "audio/SFXCTL/sfxctl_emitter.hpp"
#include "audio/SFXCTL/sfxctl_musicpos.hpp"
#include "audio/SFXCTL/sfxctl_pedestrianphysics.hpp"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/SFXCTL/sfxctl_trafficcarphysics.hpp"
#include "audio/SFXObj/sfxobj_ambience.hpp"
#include "audio/SFXObj/sfxobj_announcer.hpp"
#include "audio/SFXObj/sfxobj_cameraman.hpp"
#include "audio/SFXObj/sfxobj_clothing.hpp"
#include "audio/SFXObj/sfxobj_collision.hpp"
#include "audio/SFXObj/sfxobj_contacts.hpp"
#include "audio/SFXObj/sfxobj_cracks.hpp"
#include "audio/SFXObj/sfxobj_crowd.hpp"
#include "audio/SFXObj/sfxobj_emitter.hpp"
#include "audio/SFXObj/sfxobj_master.hpp"
#include "audio/SFXObj/SFXObj_Music.hpp"
#include "audio/SFXObj/sfxobj_nis.hpp"
#include "audio/SFXObj/sfxobj_pause.hpp"
#include "audio/SFXObj/sfxobj_pedestrianfootsteps.hpp"
#include "audio/SFXObj/sfxobj_pedestrianspeech.hpp"
#include "audio/SFXObj/sfxobj_playerspeech.hpp"
#include "audio/SFXObj/sfxobj_plugintest.hpp"
#include "audio/SFXObj/sfxobj_rail.hpp"
#include "audio/SFXObj/sfxobj_reverb.hpp"
#include "audio/SFXObj/sfxobj_skateboard.hpp"
#include "audio/SFXObj/sfxobj_speech.hpp"
#include "audio/SFXObj/sfxobj_trafficengine.hpp"
#include "audio/SFXObj/sfxobj_traffichorn.hpp"
#include "audio/SFXObj/sfxobj_trafficskids.hpp"
#include "audio/SFXObj/sfxobj_trafficwoosh.hpp"
#include "audio/SFXObj/sfxobj_treatments.hpp"
#include "audio/SFXObj/sfxobj_tricks.hpp"
#include "audio/SFXObj/sfxobj_wheels.hpp"
#include "audio/StateManager/statemgr_collision.hpp"
#include "audio/StateManager/statemgr_crowd.hpp"
#include "audio/StateManager/statemgr_emitters.hpp"
#include "audio/StateManager/statemgr_environment.hpp"
#include "audio/StateManager/statemgr_main.hpp"
#include "audio/StateManager/statemgr_trafficcar.hpp"
#include "audio/States/state_collision.hpp"
#include "audio/States/state_crowd.hpp"
#include "audio/States/state_emitter.hpp"
#include "audio/States/state_environment.hpp"
#include "audio/States/state_main.hpp"
#include "audio/States/state_pedestrian.hpp"
#include "audio/States/state_player.hpp"
#include "audio/States/state_trafficcar.hpp"

namespace Sk8 {
namespace Audio {

/**
  \brief Registers the type info of every SFX object and SFX controller class.
*/
// 0x828C1650
void RegisterSFX()
{
    CSTATEMGR_Base::RegisterSFX(SFXObj_SkateBoard::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Contacts::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Wheels::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Rail::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Cracks::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Tricks::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Clothing::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_PlugInTest::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Announcer::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_CameraMan::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Music::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Collision::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Ambience::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Master::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_TrafficEngine::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_TrafficSkids::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_TrafficHorn::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_TrafficWoosh::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_PedestrianSFX::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_PedestrianSpeech::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_PlayerSpeech::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Emitter::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Treatments::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Reverb::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Crowd::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_NIS::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Pause::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFX(SFXObj_Speech::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_PlayerPhysics::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_TrafficCarPhysics::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_PedestrianPhysics::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_3DPlayerPos::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_3DBoardPos::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_3DColPos::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_MusicPos::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_3DTrafficCarPos::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_3DTrafficEngPos::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_3DTrafficExhPos::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_3DPedestrianPos::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_3DEmitterPos::GetStaticTypeInfo());
    CSTATEMGR_Base::RegisterSFXCTL(SFXCTL_3DCrowdPos::GetStaticTypeInfo());
}

/**
  \brief Registers the state info of every audio state class.
*/
// 0x828C18E0
void RegisterStates()
{
    CSTATEMGR_Base::RegisterSTATE(CSTATE_Collision::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATE(CSTATE_Environment::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATE(CSTATE_Main::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATE(CSTATE_Player::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATE(CSTATE_TrafficCar::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATE(CSTATE_Pedestrian::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATE(CSTATE_Emitter::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATE(CSTATE_Crowd::GetStaticStateInfo());
}

/**
  \brief Registers the state info of every audio state manager class.
*/
// 0x828C1980
void RegisterStateManagers()
{
    CSTATEMGR_Base::RegisterSTATEMANAGERS(CSTATEMGR_Collision::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATEMANAGERS(CSTATEMGR_Environment::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATEMANAGERS(CSTATEMGR_Main::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATEMANAGERS(CSTATEMGR_Player::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATEMANAGERS(CSTATEMGR_TrafficCar::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATEMANAGERS(CSTATEMGR_Pedestrian::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATEMANAGERS(CSTATEMGR_Emitter::GetStaticStateInfo());
    CSTATEMGR_Base::RegisterSTATEMANAGERS(CSTATEMGR_Crowd::GetStaticStateInfo());
}

} // namespace Audio
} // namespace Sk8
