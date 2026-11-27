// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_TrafficEngine: the engine and exhaust sound of a traffic car: a simulated engine
/// (RPM from the car speed and a gear table, shift and gas behaviour from the car's aud_traffic_engine
/// attributes) driving one Csis TRAFFIC_CAR sound, with the engine/exhaust balance and the pass-by
/// levels from the car's position and heading relative to the microphone.

#include "sfxobj_trafficengine.hpp"

#include <new>

#include "EASTL/algorithm.h"
#include "audio/aems_traffic.h"
#include "audio/microphone.hpp"
#include "audio/SFXCTL/sfxctl_3dtrafficcarpos.hpp"
#include "audio/SFXCTL/sfxctl_trafficcarphysics.hpp"
#include "audio/States/state_base.hpp"
#include "juice/juicehookmanager.h"
#include "rw/core/stdc/string.h"
#include "rw/math/random.h"
#include "rw/math/vpu.h"
#include "scaffold/core/memory/memcategories.h"

static cVarBoolRef kVehicleTestAEMSID("Audio_Debug_Vehicle", "kVehicleTestAEMSID", "Test AEMS ID", false, NULL);
static cVarIntRef kVehicleTestID("Audio_Debug_Vehicle", "kVehicleTestID", "Test ID", 0, 0, 10, NULL);

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<MicrophoneMan, DynamicMemorySingletonTypeTraits<MicrophoneMan> > MicrophoneManSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // Controllers of a traffic engine (GetController index = SFX id).
    kTrafficEnginePhysicsSFXID = 0,     ///< SFXCTL_TrafficCarPhysics
    kTrafficEngineCarPosSFXID = 1,      ///< SFXCTL_3DTrafficCarPos
    kTrafficEngineEngPosSFXID = 2,      ///< SFXCTL_3DTrafficEngPos
    kTrafficEngineExhPosSFXID = 3,      ///< SFXCTL_3DTrafficExhPos
    kTrafficEngineNoController = -1,

    // Mixer input and outputs of the traffic engine preset.
    kTrafficEngineMixInSpeed = 0,
    kTrafficEngineMixOutAzimuthEngine = 0,
    kTrafficEngineMixOutAzimuthExhaust = 1,
    kTrafficEngineMixOutAzimuthBy = 2,
    kTrafficEngineMixOutVolumeEngine = 3,
    kTrafficEngineMixOutVolumeExhaust = 4,
    kTrafficEngineMixOutVolumeBy = 5,       ///< pass-by level (both the fast and the slow pass-by)
    kTrafficEngineMixOutPitch = 6,
    kTrafficEngineMixOutLowPass = 7,
    kTrafficEngineMixOutHighPass = 8,
    kTrafficEngineMixOutWetVolume = 9,

    // Csis TRAFFIC_CAR parameters.
    kTrafficEnginePitchUnity = 0x1000,
    kTrafficEngineLowPassOpen = 25000,      ///< open low-pass filter (Hz)
    kTrafficEngineFullLevel = 0x7FFF,

    kTrafficEngineShiftFrames = 3           ///< updates the shift parameter stays set after a gear change
};

static cVarIntRef kAddDeltaTime("Audio_Traffic", "kAddDeltaTime", "AddDeltaTime[0-1]", 0, 0, 1, NULL);
static cVarIntRef kEngineAudio("Audio_Traffic", "kEngineAudio", "EngineAudio[0-1]", 1, 0, 1, NULL);

SndBase::TypeInfo SFXObj_TrafficEngine::s_TypeInfo = { 262144, "SFXObj_TrafficEngine", &SndBase::s_TypeInfo, SFXObj_TrafficEngine::CreateObject };

// 0x8291D308
SndBase::TypeInfo *SFXObj_TrafficEngine::GetTypeInfo() const
{
    return &SFXObj_TrafficEngine::s_TypeInfo;
}

// 0x8291D318
const char *SFXObj_TrafficEngine::GetTypeName() const
{
    return SFXObj_TrafficEngine::s_TypeInfo.typeName;
}

/**
  \brief Creates a traffic engine sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82927A00
SndBase *SFXObj_TrafficEngine::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_TrafficEngine *engine = new (kMemCategory_Audio, "SFXObj_TrafficEngine", EA::Allocator::MEM_PERM) SFXObj_TrafficEngine;
        if (engine != NULL)
            return engine;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_TrafficEngine), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_TrafficEngine;
    }

    return NULL;
}

/**
  \brief Sets the engine simulation's defaults (the attributes replace them once a car is attached).
*/
// 0x8291D330
SFXObj_TrafficEngine::SFXObj_TrafficEngine()
{
    mpTrafficCarEngExh = NULL;
    mCarID = 0;
    mCurrentRPM = 0.0f;
    mCurrentSpeed = 0.0f;
    mRpmModulate = 0.0f;
    mRpmDirection = 1.0f;
    mGas = 1.0f;
    mDeltaTime = 0.0f;
    mMinRPM = 0.0f;
    mMaxRPM = 0.0f;
    mDeltaTimeScaler = 1.0f;
    mGasOffScaler = 0.125f;
    mGasSpeedScaler = 0.1259f;
    mModulationAmplitude = 100.0f;
    mModulationPeriod = 10.0f;
    mRpmDownshiftScaler = 1.0f;
    mRpmUpshiftScaler = 0.5f;
    mRpmDropsPerSecond = 2000.0f;
    mSpeedDeltaPerGear = 3.0f;
    mNumGears = 5;
    mUseGasFilterScaler = 0;
    mUseGasPitchScaler = 0;
    mUseGasVolScaler = 0;
    mVolumeOn = true;
    mEngExhBias = 0;
    mDownShift = 0;
    mUpShift = 0;
}

// 0x8293CCE0
SFXObj_TrafficEngine::~SFXObj_TrafficEngine()
{
    Destroy();
}

/**
  \brief Stops and frees the engine sound.
*/
// 0x82927AE8
void SFXObj_TrafficEngine::Destroy()
{
    if (mpTrafficCarEngExh != NULL)
    {
        delete mpTrafficCarEngExh;
        mpTrafficCarEngExh = NULL;
    }
}

/**
  \brief The SFX id of controller Index: the car physics and the car, engine and exhaust positions.
*/
// 0x8291D4F8
int SFXObj_TrafficEngine::GetController(int Index)
{
    switch (Index)
    {
        case 0:
            return kTrafficEnginePhysicsSFXID;
        case 1:
            return kTrafficEngineCarPosSFXID;
        case 2:
            return kTrafficEngineEngPosSFXID;
        case 3:
            return kTrafficEngineExhPosSFXID;
        default:
            return kTrafficEngineNoController;
    }
}

/**
  \brief Keeps the controller if it is the car physics or one of the 3D position controllers.
*/
// 0x8291D568
void SFXObj_TrafficEngine::AttachController(SFXCTL *psfxctl)
{
    // Binary bug, kept: the cases have no breaks, so a controller is also stored in every slot after
    // its own (until the later controllers attach and overwrite them).
    switch (psfxctl->GetSFX_ID())
    {
        case kTrafficEnginePhysicsSFXID:
            mpTrafficCarPhysicsCtrl = (SFXCTL_TrafficCarPhysics *)psfxctl;
        case kTrafficEngineCarPosSFXID:
            mpSFXCTLTrafficCarPos = (SFXCTL_3DTrafficCarPos *)psfxctl;
        case kTrafficEngineEngPosSFXID:
            mpSFXCTLTrafficEngPos = (SFXCTL_3DTrafficEngPos *)psfxctl;
        case kTrafficEngineExhPosSFXID:
            mpSFXCTLTrafficExhPos = (SFXCTL_3DTrafficExhPos *)psfxctl;
            break;
    }
}

// 0x8291D5D0
void SFXObj_TrafficEngine::InitSFX()
{
    SndBase::InitSFX();
}

/**
  \brief Once the state is attached to a car, reads the car's engine attributes, picks the engine
         sample bank (with random variants) and starts the engine sound.
  \param t  Time since the last update (unused).
*/
// 0x8293CD88
void SFXObj_TrafficEngine::UpdateParams(float t)
{
    if (!m_pStateBase->IsAttached() || mpTrafficCarEngExh != NULL)
        return;

    mEngineAttrib.Change(mpTrafficCarPhysicsCtrl->GetVehicleEngineAttribKey());
    mCarID = mEngineAttrib.AEMS_Bank_ID();

    if (kVehicleTestAEMSID)
    {
        mCarID = kVehicleTestID;
    }
    else if (mCarID == eC01_family01)
    {
        // Variety: two thirds of the family01 cars play family02 or family03, half of the sports01
        // cars sports02.
        int roll = rw::math::Random() % 100;
        if (roll < 33)
            mCarID = eC07_family02;
        else if (roll < 66)
            mCarID = eC08_family03;
    }
    else if (mCarID == eC03_sports01)
    {
        int roll = rw::math::Random() % 100;
        if (roll < 50)
            mCarID = eC06_sports02;
    }

    mpTrafficCarEngExh = new Csis::TRAFFIC_CAR(0, 0, 0, 0, 0, 0, 0, 0, kTrafficEnginePitchUnity, kTrafficEngineLowPassOpen, 0,
                                               kTrafficEngineFullLevel, 0, 0, 0, mCarID, 0, 0, 0);
    char name[128];
    rw::core::stdc::Snprintf(name, sizeof(name), "Traffic Engine. CarID = %d", mCarID);
    JuiceHookManagerSingleton::Get().SfxLogging(name);

    if (mpTrafficCarEngExh != NULL)
    {
        mCurrentSpeed = mpTrafficCarPhysicsCtrl->GetVehicleSpeed();
        mDeltaTime = 0.0f;
        mRpmModulate = 0.0f;
        mRpmDirection = 1.0f;
        mCurrentRPM = 0.0f;
        mGas = 1.0f;
    }
}

/**
  \brief Runs the engine simulation for this frame and sends the sound parameters: RPM from the speed
         within the current gear (with a slow wobble), limited RPM changes that count as shifts, a gas
         level that drops while shifting up, the engine/exhaust balance by the car's heading to the
         microphone, and the mixer's levels, azimuths and filters.
*/
// 0x8293D0E8
void SFXObj_TrafficEngine::ProcessUpdate()
{
    if (mpTrafficCarEngExh == NULL)
        return;

    mMinRPM = mEngineAttrib.Min_RPM();
    mMaxRPM = mEngineAttrib.Max_RPM();
    mDeltaTimeScaler = mEngineAttrib.DeltaTimeScaler();
    mGasOffScaler = mEngineAttrib.GasOffScaler();
    mGasSpeedScaler = mEngineAttrib.GasSpeedScaler();
    mModulationAmplitude = mEngineAttrib.ModulationAmplitude();
    mModulationPeriod = mEngineAttrib.ModulationPeriod();
    mRpmDownshiftScaler = mEngineAttrib.RpmDownshiftScaler();
    mRpmUpshiftScaler = mEngineAttrib.RpmUpshiftScaler();
    mRpmDropsPerSecond = mEngineAttrib.RpmDropsPerSecond();
    mSpeedDeltaPerGear = mEngineAttrib.SpeedDeltaPerGear();
    mNumGears = mEngineAttrib.NumGears();
    mUseGasFilterScaler = mEngineAttrib.UseGasFilterScaler();
    mUseGasPitchScaler = mEngineAttrib.UseGasPitchScaler();
    mUseGasVolScaler = mEngineAttrib.UseGasVolScaler();
    mVolumeOn = mEngineAttrib.VolumeOn();
    mEngExhBias = mEngineAttrib.EngExhBias();

    mCurrentSpeed = mpTrafficCarPhysicsCtrl->GetVehicleSpeed();
    float gasTarget = 1.0f;
    SetDMIX_Input(kTrafficEngineMixInSpeed, (int)(eastl::min_alt(1.0f, eastl::max_alt(0.0f, mCurrentSpeed * 0.05f)) * 32767.0f));

    float deltaTime = m_pStateBase->GetDeltaTime();
    if (kAddDeltaTime != 0)
        deltaTime += mDeltaTime;
    mDeltaTime = deltaTime;
    mDeltaTime = mDeltaTime * mDeltaTimeScaler;

    // Slow RPM wobble between -mModulationAmplitude and +mModulationAmplitude.
    mRpmModulate += mDeltaTime * mRpmDirection * mModulationPeriod;
    if (mRpmModulate > mModulationAmplitude)
        mRpmDirection = -1.0f;
    else if (mRpmModulate < -mModulationAmplitude)
        mRpmDirection = 1.0f;

    // Top speed of the gear the car is in: the first gear whose top speed is above the car speed.
    float gearTopSpeed = 0.0f;
    for (int gear = 1; gear <= mNumGears; ++gear)
    {
        gearTopSpeed = (float)gear * mSpeedDeltaPerGear;
        if (mCurrentSpeed < gearTopSpeed)
            break;
    }

    float maxRpmChange = mRpmDropsPerSecond * mDeltaTime;
    float targetRPM = mMaxRPM * mCurrentSpeed / gearTopSpeed + mRpmModulate;
    if (targetRPM <= mMinRPM)
        targetRPM = mMinRPM;
    else if (targetRPM >= mMaxRPM)
        targetRPM = mMaxRPM;

    // A larger RPM change than the engine allows in one frame is a gear change: an RPM drop is an
    // upshift (gas off meanwhile), a rise a downshift.
    float rpmChange = targetRPM - mCurrentRPM;
    if (rpmChange <= -maxRpmChange)
    {
        gasTarget = mGasOffScaler;
        targetRPM = mCurrentRPM - mRpmUpshiftScaler * maxRpmChange;
        mUpShift = kTrafficEngineShiftFrames;
    }
    else if (rpmChange >= maxRpmChange)
    {
        targetRPM = mRpmDownshiftScaler * maxRpmChange + mCurrentRPM;
        mDownShift = kTrafficEngineShiftFrames;
    }

    mCurrentRPM = targetRPM;
    if (mCurrentRPM <= mMinRPM)
        mCurrentRPM = mMinRPM;
    else if (mCurrentRPM >= mMaxRPM)
        mCurrentRPM = mMaxRPM;

    // Gas follows its target by at most mGasSpeedScaler per second.
    float gasStep = mDeltaTime * mGasSpeedScaler;
    float gasChange = gasTarget - mGas;
    if (gasChange <= -gasStep)
        mGas = mGas - gasStep;
    else if (gasChange >= gasStep)
        mGas = mGas + gasStep;
    else
        mGas = gasTarget;

    int engineVolume;
    int exhaustVolume;
    int byVolume;
    if (mUseGasVolScaler != 0)
    {
        engineVolume = (int)((float)GetDMixOutput(kTrafficEngineMixOutVolumeEngine, Nicotine::DMixIO::DMX_VOL) * mGas);
        exhaustVolume = (int)((float)GetDMixOutput(kTrafficEngineMixOutVolumeExhaust, Nicotine::DMixIO::DMX_VOL) * mGas);
        byVolume = (int)((float)GetDMixOutput(kTrafficEngineMixOutVolumeBy, Nicotine::DMixIO::DMX_VOL) * mGas);
    }
    else
    {
        engineVolume = GetDMixOutput(kTrafficEngineMixOutVolumeEngine, Nicotine::DMixIO::DMX_VOL);
        exhaustVolume = GetDMixOutput(kTrafficEngineMixOutVolumeExhaust, Nicotine::DMixIO::DMX_VOL);
        byVolume = GetDMixOutput(kTrafficEngineMixOutVolumeBy, Nicotine::DMixIO::DMX_VOL);
    }

    mpTrafficCarEngExh->SetRPM((int)mCurrentRPM);

    // Engine/exhaust balance: mEngExhBias (-32767..32767) times the cosine between the car's heading
    // and the direction from the camera microphone to the car shifts level from one to the other.
    const rw::math::vpu::Vector3 carPos = mpTrafficCarPhysicsCtrl->GetVehiclePosVector();
    const rw::math::vpu::Vector3 carForward = mpTrafficCarPhysicsCtrl->GetVehicleFwdVector();
    MicrophoneMan &microphones = MicrophoneManSingleton::Get();
    const float facing = rw::math::vpu::Dot(rw::math::vpu::Normalize(carPos - microphones.GetMicrophone(eMIC_CAMERA).Get3dCurPosition()),
                                            rw::math::vpu::Normalize(carForward));
    const float exhaustBias = (float)mEngExhBias * facing;
    const float engineBias = exhaustBias * -1.0f;
    exhaustVolume = exhaustVolume - (int)((float)exhaustVolume * exhaustBias * (-1.0f / 32767.0f));

    // Speed of the car relative to the player microphone, for the pass-by.
    const float relativeSpeed = rw::math::vpu::Magnitude(microphones.GetMicrophone(eMIC_PLAYER).Get3dVelocity() - mpTrafficCarPhysicsCtrl->GetVehicleVelVector()) * 2000.0f;

    if (kEngineAudio != 0 && mVolumeOn)
    {
        mpTrafficCarEngExh->SetVolume_ENG(engineVolume - (int)((float)engineVolume * engineBias * (-1.0f / 32767.0f)));
        mpTrafficCarEngExh->SetVolume_EXH(exhaustVolume);
        mpTrafficCarEngExh->SetVol_By_Fast(byVolume);
        mpTrafficCarEngExh->SetVol_By_Slow(byVolume);
    }
    else
    {
        mpTrafficCarEngExh->SetVolume_ENG(0);
        mpTrafficCarEngExh->SetVolume_EXH(0);
        mpTrafficCarEngExh->SetVol_By_Fast(0);
        mpTrafficCarEngExh->SetVol_By_Slow(0);
    }

    mpTrafficCarEngExh->SetFX_WET(GetDMixOutput(kTrafficEngineMixOutWetVolume, Nicotine::DMixIO::DMX_VOL));
    mpTrafficCarEngExh->SetAzimuth_ENG(GetDMixOutput(kTrafficEngineMixOutAzimuthEngine, Nicotine::DMixIO::DMX_AZIM));
    mpTrafficCarEngExh->SetAzimuth_EXH(GetDMixOutput(kTrafficEngineMixOutAzimuthExhaust, Nicotine::DMixIO::DMX_AZIM));
    mpTrafficCarEngExh->SetAzimuth_By(GetDMixOutput(kTrafficEngineMixOutAzimuthBy, Nicotine::DMixIO::DMX_AZIM));

    float pitch;
    if (mUseGasPitchScaler != 0)
        pitch = (float)GetDMixOutput(kTrafficEngineMixOutPitch, Nicotine::DMixIO::DMX_PITCH) * mGas;
    else
        pitch = (float)GetDMixOutput(kTrafficEngineMixOutPitch, Nicotine::DMixIO::DMX_PITCH);

    float lowPass;
    if (mUseGasFilterScaler != 0)
        lowPass = (float)GetDMixOutput(kTrafficEngineMixOutLowPass, Nicotine::DMixIO::DMX_FREQ) * mGas;
    else
        lowPass = (float)GetDMixOutput(kTrafficEngineMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);

    mpTrafficCarEngExh->SetPitch_Offset((int)pitch);
    mpTrafficCarEngExh->SetLoPAss((int)lowPass);
    mpTrafficCarEngExh->SetHiPass(GetDMixOutput(kTrafficEngineMixOutHighPass, Nicotine::DMixIO::DMX_FREQ));
    mpTrafficCarEngExh->SetAccel_Decel((int)(mpTrafficCarPhysicsCtrl->GetVehicleAcceleration() * 3000.0f));

    // The shift parameter stays set for kTrafficEngineShiftFrames updates after a gear change.
    if (mUpShift > 0)
    {
        mpTrafficCarEngExh->SetShift(1);
        --mUpShift;
    }
    else if (mDownShift > 0)
    {
        mpTrafficCarEngExh->SetShift(-1);
        --mDownShift;
    }
    else
    {
        mpTrafficCarEngExh->SetShift(0);
    }

    mpTrafficCarEngExh->SetCar_Speed((int)(mCurrentSpeed * 2000.0f));
    mpTrafficCarEngExh->SetRel_Speed((int)relativeSpeed);
    mpTrafficCarEngExh->CommitMemberData();
}

// 0x8291D600
void SFXObj_TrafficEngine::Detach()
{
    Destroy();
}

} // namespace Audio
} // namespace Sk8
