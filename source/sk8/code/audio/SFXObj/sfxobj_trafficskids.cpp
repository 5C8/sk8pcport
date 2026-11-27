// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_TrafficSkids: the tyre skid and squeak sound of a traffic car: one Csis
/// TRAFFIC_SKID sound fed with the car's skid state, speed and acceleration and the mixer's levels,
/// azimuth, pitch and filters.

#include "sfxobj_trafficskids.hpp"

#include <new>

#include "audio/aems_traffic.h"
#include "audio/audioassetmanager.h"
#include "audio/SFXCTL/sfxctl_3dtrafficcarpos.hpp"
#include "audio/SFXCTL/sfxctl_trafficcarphysics.hpp"
#include "audio/States/state_base.hpp"
#include "juice/juicehookmanager.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Controllers of the traffic skids (GetController index = SFX id).
    kTrafficSkidsPhysicsSFXID = 0,      ///< SFXCTL_TrafficCarPhysics
    kTrafficSkidsCarPosSFXID = 1,       ///< SFXCTL_3DTrafficCarPos
    kTrafficSkidsNoController = -1,

    // Mixer outputs of the traffic skids preset.
    kTrafficSkidsMixOutAzimuth = 0,
    kTrafficSkidsMixOutSkidVolume = 1,
    kTrafficSkidsMixOutSqueakVolume = 2,
    kTrafficSkidsMixOutPitch = 3,
    kTrafficSkidsMixOutLowPass = 4,
    kTrafficSkidsMixOutHighPass = 5,
    kTrafficSkidsMixOutWetVolume = 6,

    // Csis TRAFFIC_SKID parameters.
    kTrafficSkidsPitchUnity = 0x1000,
    kTrafficSkidsLowPassOpen = 25000,   ///< open low-pass filter (Hz)
    kTrafficSkidsFullLevel = 0x7FFF
};

static cVarIntRef kSkidAudio("Audio_Traffic", "kSkidAudio", "SkidAudio [0-1]", 1, 0, 1, NULL);

SndBase::TypeInfo SFXObj_TrafficSkids::s_TypeInfo = { 262160, "SFXObj_TrafficSkids", &SndBase::s_TypeInfo, SFXObj_TrafficSkids::CreateObject };

// 0x8291DA88
SndBase::TypeInfo *SFXObj_TrafficSkids::GetTypeInfo() const
{
    return &SFXObj_TrafficSkids::s_TypeInfo;
}

// 0x8291DA98
const char *SFXObj_TrafficSkids::GetTypeName() const
{
    return SFXObj_TrafficSkids::s_TypeInfo.typeName;
}

/**
  \brief Creates a traffic skids sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82951AE8
SndBase *SFXObj_TrafficSkids::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_TrafficSkids *skids = new (kMemCategory_Audio, "SFXObj_TrafficSkids", EA::Allocator::MEM_PERM) SFXObj_TrafficSkids;
        if (skids != NULL)
            return skids;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_TrafficSkids), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_TrafficSkids;
    }

    return NULL;
}

/**
  \brief Loads the skid bank.
*/
// 0x8293EBB8
SFXObj_TrafficSkids::SFXObj_TrafficSkids()
    : mpTrafficSkid(NULL)
{
    AudioAssetManagerSingleton::Get().SyncLoad("Traffic_Skid.abk", eBankID_TrafficSkids, eTrafficCar_Skids, eAssetType_AEMSBank, 0);
}

/**
  \brief Stops the sound and unloads the skid bank.
*/
// 0x8293EC78
SFXObj_TrafficSkids::~SFXObj_TrafficSkids()
{
    Destroy();
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_TrafficSkids, eTrafficCar_Skids);
}

/**
  \brief Stops and frees the skid sound.
*/
// 0x82927BE8
void SFXObj_TrafficSkids::Destroy()
{
    if (mpTrafficSkid != NULL)
    {
        delete mpTrafficSkid;
        mpTrafficSkid = NULL;
    }
}

/**
  \brief The SFX id of controller Index: the car physics and the car position.
*/
// 0x8291DB28
int SFXObj_TrafficSkids::GetController(int Index)
{
    switch (Index)
    {
        case 0:
            return kTrafficSkidsPhysicsSFXID;
        case 1:
            return kTrafficSkidsCarPosSFXID;
        default:
            return kTrafficSkidsNoController;
    }
}

/**
  \brief Keeps the controller if it is the car physics or the car position controller.
*/
// 0x8291DB58
void SFXObj_TrafficSkids::AttachController(SFXCTL *psfxctl)
{
    // Binary bug, kept: no break after the physics case, so the physics controller is also stored as
    // the car position (until the car position controller attaches and overwrites it).
    switch (psfxctl->GetSFX_ID())
    {
        case kTrafficSkidsPhysicsSFXID:
            mpTrafficCarPhysicsCtrl = (SFXCTL_TrafficCarPhysics *)psfxctl;
        case kTrafficSkidsCarPosSFXID:
            mpSFXCTLTrafficCarPos = (SFXCTL_3DTrafficCarPos *)psfxctl;
            break;
    }
}

// 0x8291DB90
void SFXObj_TrafficSkids::InitSFX()
{
    SndBase::InitSFX();
}

/**
  \brief Starts the skid sound once the state is attached to a car.
  \param t  Time since the last update (unused).
*/
// 0x8291DBC0
void SFXObj_TrafficSkids::UpdateParams(float t)
{
    if (m_pStateBase->IsAttached() && mpTrafficSkid == NULL)
        mpTrafficSkid = new Csis::TRAFFIC_SKID(0, 0, 0, 0, kTrafficSkidsPitchUnity, 0, 0, 0, 0, 0, 0, kTrafficSkidsLowPassOpen, kTrafficSkidsFullLevel, 0);
}

/**
  \brief Sends the skid sound's parameters: the car's skid state, speed and acceleration, and the
         mixer's skid and squeak levels (when kSkidAudio is on), azimuth, pitch and filters.
*/
// 0x8293ED60
void SFXObj_TrafficSkids::ProcessUpdate()
{
    if (mpTrafficSkid == NULL)
        return;

    int skidVolume = 0;
    int squeakVolume = 0;
    int isSkidding = mpTrafficCarPhysicsCtrl->GetVehicleIsSkidding();

    if (kSkidAudio != 0)
    {
        skidVolume = GetDMixOutput(kTrafficSkidsMixOutSkidVolume, Nicotine::DMixIO::DMX_VOL);
        squeakVolume = GetDMixOutput(kTrafficSkidsMixOutSqueakVolume, Nicotine::DMixIO::DMX_VOL);
    }

    mpTrafficSkid->SetVol_Skid(skidVolume);
    mpTrafficSkid->SetFilter_Effects_Wet_FX(GetDMixOutput(kTrafficSkidsMixOutWetVolume, Nicotine::DMixIO::DMX_VOL));
    mpTrafficSkid->SetAzimuth(GetDMixOutput(kTrafficSkidsMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM));
    mpTrafficSkid->SetBrake(isSkidding);
    mpTrafficSkid->SetSPEED((int)(mpTrafficCarPhysicsCtrl->GetVehicleSpeed() * 2000.0f));

    float acceleration = mpTrafficCarPhysicsCtrl->GetVehicleAcceleration() * 3000.0f;
    int pitch = GetDMixOutput(kTrafficSkidsMixOutPitch, Nicotine::DMixIO::DMX_PITCH);
    int lowPass = GetDMixOutput(kTrafficSkidsMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
    mpTrafficSkid->SetPitch(pitch);
    mpTrafficSkid->SetHiPass(GetDMixOutput(kTrafficSkidsMixOutHighPass, Nicotine::DMixIO::DMX_FREQ));
    mpTrafficSkid->SetFilter_Effects_LoPass(lowPass);
    mpTrafficSkid->SetVol_Squeak(squeakVolume);
    mpTrafficSkid->SetAccel_Decel((int)acceleration);
    mpTrafficSkid->CommitMemberData();

    // The binary compares the skid flag as a float.
    if (isSkidding > 0.0f)
    {
        char name[128];
        rw::core::stdc::Snprintf(name, sizeof(name), "Traffic Skid. isSkidding = %d", isSkidding);
        JuiceHookManagerSingleton::Get().SfxLogging(name);
    }
}

// 0x8291DCE8
void SFXObj_TrafficSkids::Detach()
{
    Destroy();
}

} // namespace Audio
} // namespace Sk8
