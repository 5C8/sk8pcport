// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Player: the audio state of one skater; it detaches itself from a remote skater
/// that leaves the camera microphone's range.

#include "state_player.hpp"

#include "audio/microphone.hpp"
#include "audio/music/musictasks.h"
#include "coreallocator/icoreallocator.h"
#include "presentation/presentation.h"
#include "rw/math/vpu.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

/// Distance from the camera microphone beyond which a remote skater's audio state detaches.
static const float MaxSkaterDistance = 30.0f;
namespace Sk8 {
namespace Audio {

typedef SingletonHolder<MicrophoneMan, DynamicMemorySingletonTypeTraits<MicrophoneMan> > MicrophoneManSingleton;

#line 12
CSTATE_Base::StateInfo CSTATE_Player::s_StateInfo = { 65536, "CSTATE_Player", &CSTATE_Base::s_StateInfo, CSTATE_Player::CreateState };

// 0x829593F0
#line 11
CSTATE_Base::StateInfo *CSTATE_Player::GetStateInfo() const
{
    return &CSTATE_Player::s_StateInfo;
}

// 0x82959400
#line 11
const char *CSTATE_Player::GetStateName() const
{
    return CSTATE_Player::s_StateInfo.stateName;
}

/**
  \brief Creates a skater audio state.
  \param allocator  Not used: the state comes from the audio memory category.
  \return           The new state, or NULL when out of memory.
*/
// 0x8295EF38
#line 11
CSTATE_Base *CSTATE_Player::CreateState(unsigned int allocator)
{
    return new (kMemCategory_Audio, CSTATE_Player::s_StateInfo.stateName, EA::Allocator::MEM_PERM) CSTATE_Player;
}

// 0x8295BF20
#line 16
CSTATE_Player::CSTATE_Player()
{
    mStateData.Init();
}

// 0x8295BF98
#line 21
CSTATE_Player::~CSTATE_Player()
{
}

/**
  \brief Detaches the state when its skater no longer exists, or is a remote skater out of range;
         then updates the base state.
  \param t  Frame time step.
*/
// 0x829605D8
#line 24
void CSTATE_Player::UpdateParams(float t)
{
    const int skaterID = mStateData.skaterID;
    if (skaterID != -1)
    {
        const AudioPresentation &audio = Presentation::Get()->GetAudioPresentation();
        if (skaterID >= (int)audio.GetSkaterCount())
        {
            Detach();
        }
        else
        {
            AudioPresentation::SkaterData skaterData(audio.GetSkater(skaterID));
            if (!skaterData.local && !IsInRange(skaterData.skaterPos))
                Detach();
        }
    }

    CSTATE_Base::UpdateParams(t);
}

/**
  \brief Attaches the state to a skater: copies its SkaterAudioStateData and resets the wheel type.
  \param pAttachment  The skater's SkaterAudioStateData (copied, not kept).
*/
// 0x82959418
#line 47
void CSTATE_Player::Attach(void *pAttachment)
{
    mStateData = *static_cast<SkaterAudioStateData *>(pAttachment);
    mWheelType = eWheelType_Hard;
    CSTATE_Base::Attach(pAttachment);
}

/**
  \brief Detaches the state and forgets its skater.
  \return  What CSTATE_Base::Detach returns.
*/
// 0x82959458
#line 54
bool CSTATE_Player::Detach()
{
    if (!CSTATE_Base::Detach())
        return false;

    mStateData.skaterID = -1;
    return true;
}

// 0x829594D0
#line 65
bool CSTATE_Player::UseMixerValues() const
{
    return true;
}

/**
  \brief Whether the state's skater is the local one.
  \return  False also when the state has no skater.
*/
// 0x8295BFB0
#line 79
bool CSTATE_Player::IsLocalSkater() const
{
    const int skaterID = mStateData.skaterID;
    if (skaterID != -1)
    {
        const AudioPresentation &audio = Presentation::Get()->GetAudioPresentation();
        if (skaterID < (int)audio.GetSkaterCount())
        {
            AudioPresentation::SkaterData skaterData(audio.GetSkater(skaterID));
            if (skaterData.local)
                return true;
        }
    }
    return false;
}

/**
  \brief Whether a position is within MaxSkaterDistance of the camera microphone.
  \param skaterPos  The position.
*/
// 0x8295F090
#line 98
bool CSTATE_Player::IsInRange(rw::math::vpu::Vector3 skaterPos)
{
    const rw::math::vpu::Vector3 micPos = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get3dCurPosition();
    const float distance = rw::math::vpu::Magnitude(skaterPos - micPos);
    if (distance < MaxSkaterDistance)
        return true;
    return false;
}

} // namespace Audio
} // namespace Sk8
