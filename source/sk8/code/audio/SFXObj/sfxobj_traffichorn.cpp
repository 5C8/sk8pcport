// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_TrafficHorn: the horn and the car alarm of a traffic car: a Csis TRAFFIC_HORN
/// sound (random horn sample) played while the car's horn state is on, and a Csis car alarm sound
/// while the car's alarm goes off.

#include "sfxobj_traffichorn.hpp"

#include <new>

#include "audio/aems_traffic.h"
#include "audio/audioassetmanager.h"
#include "audio/microphone.hpp"
#include "audio/SFXCTL/sfxctl_trafficcarphysics.hpp"
#include "audio/sk8_emitters_project.h"
#include "audio/States/state_base.hpp"
#include "juice/juicehookmanager.h"
#include "livingworld/entity/vehicle/vehiclestateout.h"
#include "rw/core/stdc/string.h"
#include "rw/math/random.h"
#include "rw/math/vpu.h"
#include "scaffold/core/memory/memcategories.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioAssetManager, DynamicMemorySingletonTypeTraits<AudioAssetManager> > AudioAssetManagerSingleton;
typedef SingletonHolder<MicrophoneMan, DynamicMemorySingletonTypeTraits<MicrophoneMan> > MicrophoneManSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Controllers of a traffic horn (GetController index 0 and 1).
    kTrafficHornPhysicsSFXID = 0,       ///< SFXCTL_TrafficCarPhysics
    kTrafficHornEngPosSFXID = 2,        ///< SFXCTL_3DTrafficEngPos: the horn sounds from the engine
    kTrafficHornNoController = -1,

    // Mixer input and outputs of the traffic horn preset.
    kTrafficHornMixInHorn = 0,          ///< the horn sounds
    kTrafficHornMixOutAzimuth = 0,
    kTrafficHornMixOutDryVolume = 1,
    kTrafficHornMixOutPitch = 2,
    kTrafficHornMixOutLowPass = 3,
    kTrafficHornMixOutHighPass = 4,
    kTrafficHornMixOutAlarmAzimuth = 5,
    kTrafficHornMixOutAlarmDryVolume = 6,
    kTrafficHornMixOutAlarmPitch = 7,
    kTrafficHornMixOutWetVolume = 8,
    kTrafficHornMixOutAlarmLowPass = 9,
    kTrafficHornMixOutAlarmWetVolume = 10,

    // Csis sound parameters.
    kTrafficHornPitchUnity = 0x1000,
    kTrafficHornLowPassOpen = 25000,    ///< open low-pass filter (Hz)
    kTrafficHornFullLevel = 0x7FFF,
    kTrafficHornNumHorns = 9,           ///< horn samples to pick from
    kTrafficHornNumAlarms = 4           ///< car alarm samples to pick from
};

static cVarIntRef kHornAudio("Audio_Traffic", "kHornAudio", "HornAudio [0-1]", 1, 0, 1, NULL);

SndBase::TypeInfo SFXObj_TrafficHorn::s_TypeInfo = { 262176, "SFXObj_TrafficHorn", &SndBase::s_TypeInfo, SFXObj_TrafficHorn::CreateObject };

// 0x8291D618
SndBase::TypeInfo *SFXObj_TrafficHorn::GetTypeInfo() const
{
    return &SFXObj_TrafficHorn::s_TypeInfo;
}

// 0x8291D628
const char *SFXObj_TrafficHorn::GetTypeName() const
{
    return SFXObj_TrafficHorn::s_TypeInfo.typeName;
}

/**
  \brief Creates a traffic horn sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82951998
SndBase *SFXObj_TrafficHorn::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_TrafficHorn *horn = new (kMemCategory_Audio, "SFXObj_TrafficHorn", EA::Allocator::MEM_PERM) SFXObj_TrafficHorn;
        if (horn != NULL)
            return horn;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_TrafficHorn), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_TrafficHorn;
    }

    return NULL;
}

/**
  \brief Loads the horn and car alarm banks.
*/
// 0x8293E1D8
SFXObj_TrafficHorn::SFXObj_TrafficHorn()
    : mpTrafficHorn(NULL),
      mpCarAlarm(NULL),
      mpLastHornState(0)
{
    AudioAssetManagerSingleton::Get().SyncLoad("Traffic_Horn.abk", eBankID_TrafficHorn, eTrafficCar_Horn, eAssetType_AEMSBank, 0);
    AudioAssetManagerSingleton::Get().SyncLoad("car_alarms.abk", eBankID_TrafficHorn, eTrafficCar_Alarm, eAssetType_AEMSBank, 0);
}

/**
  \brief Stops the sounds and unloads the banks.
*/
// 0x8293E2F0
SFXObj_TrafficHorn::~SFXObj_TrafficHorn()
{
    Destroy();
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_TrafficHorn, eTrafficCar_Horn);
    AudioAssetManagerSingleton::Get().UnLoad(eBankID_TrafficHorn, eTrafficCar_Alarm);
}

/**
  \brief Stops and frees the horn and the car alarm sound.
*/
// 0x82927B60
void SFXObj_TrafficHorn::Destroy()
{
    if (mpTrafficHorn != NULL)
    {
        delete mpTrafficHorn;
        mpTrafficHorn = NULL;
    }

    if (mpCarAlarm != NULL)
    {
        delete mpCarAlarm;
        mpCarAlarm = NULL;
    }
}

/**
  \brief The SFX id of controller Index: the car physics and the engine position.
*/
// 0x8291D730
int SFXObj_TrafficHorn::GetController(int Index)
{
    switch (Index)
    {
        case 0:
            return kTrafficHornPhysicsSFXID;
        case 1:
            return kTrafficHornEngPosSFXID;
        default:
            return kTrafficHornNoController;
    }
}

/**
  \brief Keeps the controller if it is the car physics or the engine position controller.
*/
// 0x8291D760
void SFXObj_TrafficHorn::AttachController(SFXCTL *psfxctl)
{
    // Binary bug, kept: no break after the physics case, so the physics controller is also stored as
    // the horn position (until the engine position controller attaches and overwrites it).
    switch (psfxctl->GetSFX_ID())
    {
        case kTrafficHornPhysicsSFXID:
            mpTrafficCarPhysicsCtrl = (SFXCTL_TrafficCarPhysics *)psfxctl;
        case kTrafficHornEngPosSFXID:
            mpSFXCTLHornPosition = (SFXCTL_3DTrafficEngPos *)psfxctl;
            break;
    }
}

// 0x8291D798
void SFXObj_TrafficHorn::InitSFX()
{
    SndBase::InitSFX();
}

/**
  \brief Once the state is attached to a car, starts the horn sound with a random horn sample, and
         starts (with a random alarm) or stops the car alarm sound by the car's horn state.
  \param t  Time since the last update (unused).
*/
// 0x8291D7C8
void SFXObj_TrafficHorn::UpdateParams(float t)
{
    if (!m_pStateBase->IsAttached())
        return;

    if (mpTrafficHorn == NULL)
    {
        int hornID = rw::math::Random() % kTrafficHornNumHorns;
        mpTrafficHorn = new Csis::TRAFFIC_HORN(0, hornID, 0, kTrafficHornPitchUnity, 0, 0, 0, 0, kTrafficHornLowPassOpen, 0, kTrafficHornFullLevel, 0);
    }

    if (mpTrafficCarPhysicsCtrl->GetVehicleHornState() == Sk8::tVehicleStateOut::HORNSTATE_ALARM)
    {
        if (mpCarAlarm == NULL)
        {
            int alarmID = rw::math::Random() % kTrafficHornNumAlarms;
            mpCarAlarm = new Csis::C_car_alarm(0, kTrafficHornFullLevel, kTrafficHornFullLevel, 0, kTrafficHornPitchUnity, kTrafficHornLowPassOpen, 0, 0, alarmID);
        }
    }
    else if (mpCarAlarm != NULL)
    {
        delete mpCarAlarm;
        mpCarAlarm = NULL;
    }
}

/**
  \brief Sends the horn (or, while the alarm goes off, the car alarm) parameters: on/off state from
         the car's horn state, levels, azimuth, pitch and filters from the mixer, and the distance and
         speeds relative to the player microphone.
*/
// 0x8293E440
void SFXObj_TrafficHorn::ProcessUpdate()
{
    if (mpTrafficHorn == NULL)
        return;

    int hornState = mpTrafficCarPhysicsCtrl->GetVehicleHornState();

    if (hornState == Sk8::tVehicleStateOut::HORNSTATE_ALARM)
    {
        // The alarm replaces the horn.
        SetDMIX_Input(kTrafficHornMixInHorn, 0);
        mpTrafficHorn->SetHorn_On(0);
        mpTrafficHorn->CommitMemberData();

        mpCarAlarm->SetCommon_parms_volume(kTrafficHornFullLevel);
        mpCarAlarm->SetCommon_parms_DryLevel(GetDMixOutput(kTrafficHornMixOutAlarmDryVolume, Nicotine::DMixIO::DMX_VOL));
        mpCarAlarm->SetCommon_parms_WetLevel(GetDMixOutput(kTrafficHornMixOutAlarmWetVolume, Nicotine::DMixIO::DMX_VOL));
        mpCarAlarm->SetCommon_parms_azimuth(GetDMixOutput(kTrafficHornMixOutAlarmAzimuth, Nicotine::DMixIO::DMX_AZIM));
        mpCarAlarm->SetCommon_parms_Pitch(GetDMixOutput(kTrafficHornMixOutAlarmPitch, Nicotine::DMixIO::DMX_PITCH));
        // The binary reads the alarm's low pass as a pitch output (DMX_PITCH), kept.
        mpCarAlarm->SetCommon_parms_LowPass(GetDMixOutput(kTrafficHornMixOutAlarmLowPass, Nicotine::DMixIO::DMX_PITCH));
        mpCarAlarm->CommitMemberData();
        return;
    }

    if (hornState != Sk8::tVehicleStateOut::HORNSTATE_OFF)
    {
        if (hornState != mpLastHornState)
            mEngineAttrib.Change(mpTrafficCarPhysicsCtrl->GetVehicleEngineAttribKey());

        // No horn on cars without an engine bank.
        if (mEngineAttrib.AEMS_Bank_ID() == 0)
            hornState = Sk8::tVehicleStateOut::HORNSTATE_OFF;
    }

    mpLastHornState = hornState;

    if (hornState != Sk8::tVehicleStateOut::HORNSTATE_OFF)
        SetDMIX_Input(kTrafficHornMixInHorn, kDMixInputMax);
    else
        SetDMIX_Input(kTrafficHornMixInHorn, 0);

    int dryVolume = 0;
    if (kHornAudio != 0)
        dryVolume = GetDMixOutput(kTrafficHornMixOutDryVolume, Nicotine::DMixIO::DMX_VOL);

    mpTrafficHorn->SetVolume(kTrafficHornFullLevel);
    mpTrafficHorn->SetDryFX(dryVolume);
    mpTrafficHorn->SetWetFX(GetDMixOutput(kTrafficHornMixOutWetVolume, Nicotine::DMixIO::DMX_VOL));

    // Distance and relative speed from the player microphone.
    const rw::math::vpu::Vector3 carVelocity = mpTrafficCarPhysicsCtrl->GetVehicleVelVector();
    MicrophoneMan::Microphone &microphone = MicrophoneManSingleton::Get().GetMicrophone(eMIC_PLAYER);
    const float relativeSpeed = rw::math::vpu::Magnitude(microphone.Get3dVelocity() - carVelocity);
    const float distance = rw::math::vpu::Magnitude(mpTrafficCarPhysicsCtrl->GetVehiclePosVector() - microphone.Get3dCurPosition());

    mpTrafficHorn->SetHorn_On(hornState);
    mpTrafficHorn->SetDistance((int)(distance * 1000.0f));
    mpTrafficHorn->SetSpeed((int)(mpTrafficCarPhysicsCtrl->GetVehicleSpeed() * 2000.0f));
    mpTrafficHorn->SetRel_Speed((int)(relativeSpeed * 2000.0f));
    mpTrafficHorn->SetAzimuth(GetDMixOutput(kTrafficHornMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM));

    int pitch = GetDMixOutput(kTrafficHornMixOutPitch, Nicotine::DMixIO::DMX_PITCH);
    int lowPass = GetDMixOutput(kTrafficHornMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
    mpTrafficHorn->SetPitch(pitch);
    mpTrafficHorn->SetLo_Pass(lowPass);
    mpTrafficHorn->SetHi_Pass(GetDMixOutput(kTrafficHornMixOutHighPass, Nicotine::DMixIO::DMX_FREQ));
    mpTrafficHorn->CommitMemberData();

    if (hornState != Sk8::tVehicleStateOut::HORNSTATE_OFF)
    {
        char name[128];
        rw::core::stdc::Snprintf(name, sizeof(name), "Traffic Horn. HornState = %d", hornState);
        JuiceHookManagerSingleton::Get().SfxLogging(name);
    }
}

// 0x8291DA70
void SFXObj_TrafficHorn::Detach()
{
    Destroy();
}

} // namespace Audio
} // namespace Sk8
