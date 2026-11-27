// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Emitter: the sound object of a world audio emitter. It plays the emitter's Csis
/// c_emitter sound at the emitter's position and stops the emitter state when its time runs out.

#include "sfxobj_emitter.hpp"

#include <new>

#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl_emitter.hpp"
#include "audio/sk8_emitters_project.h"
#include "audio/States/state_emitter.hpp"
#include "coreallocator/icoreallocator.h"
#include "juice/juicehookmanager.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;

enum
{
    // The emitter registers no main object: AudioSystem::SetSFXObject has no case for type 0.
    kEmitterSFXObjectType = 0,

    // Outputs of the emitter mixer preset. A random-volume emitter (eVolState_Random) takes its volume,
    // pitch and low pass from the first set, one with a set volume from the second.
    kEmitterMixOutAzimuth = 0,
    kEmitterMixOutRandomPitch = 1,
    kEmitterMixOutRandomVol = 2,
    kEmitterMixOutRandomLowPass = 3,
    kEmitterMixOutVol = 4,
    kEmitterMixOutPitch = 5,
    kEmitterMixOutLowPass = 6,

    // Start values of the c_emitter parameters.
    kEmitterStartDryLevel = 0x7FFF,
    kEmitterStartPitch = 4096,
    kEmitterStartLowPass = 25000
};

#line 21
SndBase::TypeInfo SFXObj_Emitter::s_TypeInfo = { 393216, "SFXObj_Emitter", &SndBase::s_TypeInfo, SFXObj_Emitter::CreateObject };

// 0x8291FA58
#line 21
SndBase::TypeInfo *SFXObj_Emitter::GetTypeInfo() const
{
    return &SFXObj_Emitter::s_TypeInfo;
}

// 0x8291FA68
#line 21
const char *SFXObj_Emitter::GetTypeName() const
{
    return SFXObj_Emitter::s_TypeInfo.typeName;
}

/**
  \brief Creates an emitter sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82928338
#line 21
SndBase *SFXObj_Emitter::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Emitter *object = new (kMemCategory_Audio, "SFXObj_Emitter", EA::Allocator::MEM_PERM) SFXObj_Emitter;
        if (object != NULL)
            return object;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Emitter), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Emitter;
    }

    return NULL;
}

// 0x8291FA80
#line 28
SFXObj_Emitter::SFXObj_Emitter() : mpEmitterState(NULL), mpEmitterInfo(NULL), mpSFXCTLPosition(NULL), mpEmitter(NULL), mCurrentTime(0.0f)
{
}

/**
  \brief Releases the emitter sound and clears the (unused) main object slot 0 of the audio system.
*/
// 0x82942980
#line 32
SFXObj_Emitter::~SFXObj_Emitter()
{
    Destroy();
    // Type 0 is no main object: AudioSystem ignores this call (binary behaviour, kept).
    AudioSystemSingleton::Get().SetSFXObject(NULL, eMM_MAIN, kEmitterSFXObjectType);
}

/**
  \brief Forgets the emitter info and releases the Csis emitter sound.
*/
// 0x82928420
#line 39
void SFXObj_Emitter::Destroy()
{
    mpEmitterInfo = NULL;
    if (mpEmitter != NULL)
    {
        delete mpEmitter;
        mpEmitter = NULL;
    }
}

// 0x8291FB70
#line 50
void SFXObj_Emitter::Detach()
{
    Destroy();
}

/**
  \brief The SFX id of controller Index: controller 0 is the 3D emitter position.
*/
// 0x8291FB88
#line 55
int SFXObj_Emitter::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the emitter position controller when it is controller 0.
*/
// 0x8291FB98
#line 65
void SFXObj_Emitter::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpSFXCTLPosition = static_cast<SFXCTL_3DEmitterPos *>(psfxctl);
}

// 0x8291FBB8
#line 79
void SFXObj_Emitter::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpEmitterState = static_cast<CSTATE_Emitter *>(m_pStateBase);
}

/**
  \brief Switches the mixer output on, points the position controller at the emitter's position and
         starts the emitter's c_emitter sound.
*/
// 0x82942A58
#line 86
void SFXObj_Emitter::InitSFX()
{
    SndBase::InitSFX();

    mpEmitterInfo = mpEmitterState->GetEmitterInfo();
    mpSFXCTLPosition->AssignPositionVector(&mpEmitterInfo->position);
    mpEmitter = new Csis::C_emitter(0, kEmitterStartDryLevel, 0, 0, kEmitterStartPitch, kEmitterStartLowPass, 0, 0, mpEmitterInfo->aemsID);
    mCurrentTime = 0.0f;

    char name[128];
    rw::core::stdc::Snprintf(name, sizeof(name), "New Emitter Started: %d", mpEmitterInfo->aemsID);
    JuiceHookManagerSingleton::Get().SfxLogging(name);
}

// 0x8291FC00
#line 106
void SFXObj_Emitter::UpdateParams(float t)
{
}

/**
  \brief Sends the mix outputs (volume scaled by the emitter's volume, pitch, low pass, azimuth unless
         the emitter sets its own) to the sound and detaches the emitter state once an expiring
         emitter has played for its timeout.
*/
// 0x8291FC08
#line 114
void SFXObj_Emitter::ProcessUpdate()
{
    if (!mpEmitterState->IsAttached())
        return;

    int volume;
    int pitch;
    int lowPass;

    if (mpEmitterInfo->volState == eVolState_Random)
    {
        volume = (int)(GetDMixOutput(kEmitterMixOutRandomVol, Nicotine::DMixIO::DMX_VOL) * mpEmitterInfo->vol);
        pitch = GetDMixOutput(kEmitterMixOutRandomPitch, Nicotine::DMixIO::DMX_PITCH);
        lowPass = GetDMixOutput(kEmitterMixOutRandomLowPass, Nicotine::DMixIO::DMX_FREQ);
    }
    else
    {
        volume = (int)(GetDMixOutput(kEmitterMixOutVol, Nicotine::DMixIO::DMX_VOL) * mpEmitterInfo->vol);
        pitch = GetDMixOutput(kEmitterMixOutPitch, Nicotine::DMixIO::DMX_PITCH);
        lowPass = GetDMixOutput(kEmitterMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
    }

    mpEmitter->SetCommon_parms_volume(volume);
    mpEmitter->SetCommon_parms_Pitch(pitch);
    mpEmitter->SetCommon_parms_LowPass(lowPass);

    if (mpEmitterInfo->azimState == eAzimState_External)
        mpEmitter->SetCommon_parms_azimuth(mpEmitterInfo->azimuth);
    else
        mpEmitter->SetCommon_parms_azimuth(GetDMixOutput(kEmitterMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM));

    mpEmitter->CommitMemberData();

    if (mpEmitterInfo->expire)
    {
        mCurrentTime += m_pStateBase->GetDeltaTime();
        if (mCurrentTime > mpEmitterInfo->timeout)
            mpEmitterState->Detach();
    }
}

} // namespace Audio
} // namespace Sk8
