// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_TrafficWoosh: the whoosh of a traffic car passing the local skater: when the car
/// comes within the whoosh distance, a fast, medium or slow whoosh splice (by the relative speed, with
/// a random variant and an optional delay) is played; the traffic state manager limits how many play.

#include "sfxobj_trafficwoosh.hpp"

#include <new>

#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/SFXCTL/sfxctl_3dtrafficcarpos.hpp"
#include "audio/SFXCTL/sfxctl_trafficcarphysics.hpp"
#include "audio/StateManager/statemgr_trafficcar.hpp"
#include "audio/States/state_trafficcar.hpp"
#include "presentation/presentation.h"
#include "rw/math/random.h"
#include "rw/math/vpu.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;

enum
{
    // Controllers of a traffic whoosh (GetController index = SFX id).
    kTrafficWooshPhysicsSFXID = 0,      ///< SFXCTL_TrafficCarPhysics
    kTrafficWooshCarPosSFXID = 1,       ///< SFXCTL_3DTrafficCarPos
    kTrafficWooshNoController = -1,

    // Mixer outputs of the traffic whoosh preset.
    kTrafficWooshMixOutAzimuth = 0,
    kTrafficWooshMixOutVolume = 1,
    kTrafficWooshMixOutPitch = 2
};

/// The default collection of aud_whooshby.
#define SFXOBJ_TRAFFICWOOSH_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

SndBase::TypeInfo SFXObj_TrafficWoosh::s_TypeInfo = { 262192, "SFXObj_TrafficWoosh", &SndBase::s_TypeInfo, SFXObj_TrafficWoosh::CreateObject };

// 0x8291E118
SndBase::TypeInfo *SFXObj_TrafficWoosh::GetTypeInfo() const
{
    return &SFXObj_TrafficWoosh::s_TypeInfo;
}

// 0x8291E128
const char *SFXObj_TrafficWoosh::GetTypeName() const
{
    return SFXObj_TrafficWoosh::s_TypeInfo.typeName;
}

/**
  \brief Creates a traffic whoosh sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x8293F158
SndBase *SFXObj_TrafficWoosh::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_TrafficWoosh *woosh = new (kMemCategory_Audio, "SFXObj_TrafficWoosh", EA::Allocator::MEM_PERM) SFXObj_TrafficWoosh;
        if (woosh != NULL)
            return woosh;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_TrafficWoosh), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_TrafficWoosh;
    }

    return NULL;
}

/**
  \brief Clears the whoosh and selects the default whoosh attributes.
*/
// 0x82927CC0
SFXObj_TrafficWoosh::SFXObj_TrafficWoosh()
    : mpVehicleState(NULL),
      mpTrafficCarPhysicsCtrl(NULL),
      mpSFXCTLTrafficCarPos(NULL)
{
    mWooshBy.Init();
    mWhooshAttrib.Change(SFXOBJ_TRAFFICWOOSH_COLLECTION_DEFAULT);
    mPlayedWhoosh = false;
}

// 0x82927D98
SFXObj_TrafficWoosh::~SFXObj_TrafficWoosh()
{
    Destroy();
}

/**
  \brief Stops and frees the whoosh splice.
*/
// 0x8291E140
void SFXObj_TrafficWoosh::Destroy()
{
    mWooshBy.SafeDestroy();
}

/**
  \brief The SFX id of controller Index: the car physics and the car position.
*/
// 0x8291E1B0
int SFXObj_TrafficWoosh::GetController(int Index)
{
    switch (Index)
    {
        case 0:
            return kTrafficWooshPhysicsSFXID;
        case 1:
            return kTrafficWooshCarPosSFXID;
        default:
            return kTrafficWooshNoController;
    }
}

/**
  \brief Keeps the controller if it is the car physics or the car position controller.
*/
// 0x8291E1E0
void SFXObj_TrafficWoosh::AttachController(SFXCTL *psfxctl)
{
    // Binary bug, kept: no break after the physics case, so the physics controller is also stored as
    // the car position (until the car position controller attaches and overwrites it).
    switch (psfxctl->GetSFX_ID())
    {
        case kTrafficWooshPhysicsSFXID:
            mpTrafficCarPhysicsCtrl = (SFXCTL_TrafficCarPhysics *)psfxctl;
        case kTrafficWooshCarPosSFXID:
            mpSFXCTLTrafficCarPos = (SFXCTL_3DTrafficCarPos *)psfxctl;
            break;
    }
}

// 0x8291E218
void SFXObj_TrafficWoosh::InitSFX()
{
    SndBase::InitSFX();
}

/**
  \brief The whoosh for a relative speed: fast, medium or slow from the Whoosh_Speed_Car thresholds,
         eWhooshBy_NumWhooshes when too slow for any.
*/
// 0x8291E248
SFXObj_TrafficWoosh::eWhooshBy SFXObj_TrafficWoosh::GetWhooshIndex(float value)
{
    eWhooshBy whoosh = eWhooshBy_NumWhooshes;
    if (value >= mWhooshAttrib.Whoosh_Speed_Car(eWhooshBy_Fast))
        whoosh = eWhooshBy_Fast;
    else if (value >= mWhooshAttrib.Whoosh_Speed_Car(eWhooshBy_Medium))
        whoosh = eWhooshBy_Medium;
    else if (value >= mWhooshAttrib.Whoosh_Speed_Car(eWhooshBy_Slow))
        whoosh = eWhooshBy_Slow;
    return whoosh;
}

/**
  \brief Looks for whooshes once the state is attached to a car.
  \param t  Time since the last update.
*/
// 0x829563B8
void SFXObj_TrafficWoosh::UpdateParams(float t)
{
    if (m_pStateBase->IsAttached())
        CheckForWhooshes(t);
}

/**
  \brief Plays a pending (delayed) whoosh when its delay has run out, or starts a whoosh when the car
         comes within the whoosh distance of the local skater (once per pass).
  \param t  Time since the last update.
*/
// 0x82951C38
void SFXObj_TrafficWoosh::CheckForWhooshes(float t)
{
    const AudioPresentation::SkaterData *localSkater = Sk8::Presentation::Get()->GetAudioPresentation().GetLocalSkater();
    if (localSkater == NULL)
        return;

    const float relativeSpeed = rw::math::vpu::Magnitude(localSkater->skaterVel - mpTrafficCarPhysicsCtrl->GetVehicleVelVector()).GetFloat();
    const float distance = rw::math::vpu::Magnitude(localSkater->skaterPos - mpTrafficCarPhysicsCtrl->GetVehiclePosVector()).GetFloat();

    if (mWooshBy.toBePlayed)
    {
        mWooshBy.delay -= t;
        if (mWooshBy.delay > 0.0f)
            return;

        // Play is called without a null check on the new splice (binary behaviour, kept; also below).
        mWooshBy.mpSplice = new (kMemCategory_Audio, "Whoosh Splice", EA::Allocator::MEM_TEMP) Splice(SPLICE_TYPE_WHOOSHES, mWooshBy.index, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
        mWooshBy.mpSplice->Play(0, 0, 0, 0.0f);
        WhooshPlayed();
        mWooshBy.toBePlayed = false;
        return;
    }

    if (mWooshBy.mpSplice != NULL || !CanPlayWhoosh())
        return;

    const float whooshDistance = mWhooshAttrib.Whoosh_Distance_Car();
    if (mPlayedWhoosh)
    {
        // Wait until the car has left the whoosh distance before whooshing again.
        mPlayedWhoosh = distance < whooshDistance;
        return;
    }

    if (distance > whooshDistance)
        return;

    const eWhooshBy whoosh = GetWhooshIndex(relativeSpeed);
    if (whoosh == eWhooshBy_NumWhooshes)
        return;

    mWooshBy.whoosh = whoosh;
    mWooshBy.delay = mWhooshAttrib.Whoosh_Delay_Car(whoosh);
    const unsigned int randomOffset = rw::math::Random() % mWhooshAttrib.Whoosh_Num_Randoms(whoosh);
    mWooshBy.index = mWhooshAttrib.Whoosh_Index(whoosh) + randomOffset;

    if (mWooshBy.delay <= 0.0f)
    {
        mWooshBy.mpSplice = new (kMemCategory_Audio, "Whoosh Splice", EA::Allocator::MEM_TEMP) Splice(SPLICE_TYPE_WHOOSHES, mWooshBy.index, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
        mWooshBy.mpSplice->Play(0, 0, 0, 0.0f);
        WhooshPlayed();
        mWooshBy.toBePlayed = false;
    }
    else
    {
        mWooshBy.toBePlayed = true;
    }
}

/**
  \brief Sends the mix (volume, pitch, azimuth) to the playing whoosh, or frees it once it has
         finished.
*/
// 0x82952098
void SFXObj_TrafficWoosh::UpdateWhooshes()
{
    if (mWooshBy.mpSplice == NULL)
        return;

    if (!mWooshBy.mpSplice->IsPlaying())
    {
        delete mWooshBy.mpSplice;
        mWooshBy.mpSplice = NULL;
        mWooshBy.whoosh = eWhooshBy_NumWhooshes;
        WhooshDestroyed();
        return;
    }

#line 181
    XCORE_ASSERT(mWooshBy.whoosh != eWhooshBy_NumWhooshes);
    const int volume = GetDMixOutput(kTrafficWooshMixOutVolume, Nicotine::DMixIO::DMX_VOL);
    const int pitch = GetPitchFromMixer(kTrafficWooshMixOutPitch);
    mWooshBy.mpSplice->Update(volume, pitch, GetAzimuthFromMixer(kTrafficWooshMixOutAzimuth), m_pStateBase->GetDeltaTime(), 0.0f);
}

// 0x82952200
void SFXObj_TrafficWoosh::ProcessUpdate()
{
    UpdateWhooshes();
}

// 0x8291E398
void SFXObj_TrafficWoosh::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpVehicleState = static_cast<CSTATE_TrafficCar *>(m_pStateBase);
}

// 0x8291E3E0
void SFXObj_TrafficWoosh::Detach()
{
    Destroy();
}

/**
  \brief Whether the traffic state manager allows another whoosh (fewer than two playing).
*/
// 0x8293F2A8
bool SFXObj_TrafficWoosh::CanPlayWhoosh()
{
    return static_cast<CSTATEMGR_TrafficCar *>(AudioSystemSingleton::Get().GetStateManager(eMM_TRAFFICCAR))->CanPlayWhoosh();
}

/**
  \brief Marks this car as whooshed and counts the whoosh with the state manager.
*/
// 0x8293F338
void SFXObj_TrafficWoosh::WhooshPlayed()
{
    mPlayedWhoosh = true;
    static_cast<CSTATEMGR_TrafficCar *>(AudioSystemSingleton::Get().GetStateManager(eMM_TRAFFICCAR))->WhooshPlayed();
}

/**
  \brief Tells the state manager that a whoosh has finished.
*/
// 0x8293F3C0
void SFXObj_TrafficWoosh::WhooshDestroyed()
{
    static_cast<CSTATEMGR_TrafficCar *>(AudioSystemSingleton::Get().GetStateManager(eMM_TRAFFICCAR))->WhooshDestroyed();
}

} // namespace Audio
} // namespace Sk8
