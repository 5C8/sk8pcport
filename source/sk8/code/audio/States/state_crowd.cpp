// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Crowd: the audio state of a challenge crowd and the crowd tuning it reads from
/// the challenge's attributes.

#include "state_crowd.hpp"

#include "audio/SFXObj/sfxobj_crowd.hpp"
#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

#line 10
CSTATE_Base::StateInfo CSTATE_Crowd::s_StateInfo = { 458752, "CSTATE_Crowd", &CSTATE_Base::s_StateInfo, CSTATE_Crowd::CreateState };

// 0x829596B8
#line 9
CSTATE_Base::StateInfo *CSTATE_Crowd::GetStateInfo() const
{
    return &CSTATE_Crowd::s_StateInfo;
}

// 0x829596C8
#line 9
const char *CSTATE_Crowd::GetStateName() const
{
    return CSTATE_Crowd::s_StateInfo.stateName;
}

/**
  \brief Creates a crowd audio state.
  \param allocator  Not used: the state comes from the audio memory category.
  \return           The new state, or NULL when out of memory.
*/
// 0x8295F540
#line 9
CSTATE_Base *CSTATE_Crowd::CreateState(unsigned int allocator)
{
    return new (kMemCategory_Audio, CSTATE_Crowd::s_StateInfo.stateName, EA::Allocator::MEM_PERM) CSTATE_Crowd;
}

// 0x8295C258
#line 15
CSTATE_Crowd::CSTATE_Crowd()
    : mCrowdType(eArenaCrowd),
      mCrowdSize(0),
      mCrowdKey(0)
{
}

// 0x8295C320
#line 19
CSTATE_Crowd::~CSTATE_Crowd()
{
}

// 0x829596E0
#line 23
void CSTATE_Crowd::UpdateParams(float t)
{
    CSTATE_Base::UpdateParams(t);
}

// 0x829596E8
#line 28
void CSTATE_Crowd::Attach(void *pAttachment)
{
    CSTATE_Base::Attach(pAttachment);
}

// 0x829596F0
#line 33
bool CSTATE_Crowd::Detach()
{
    return CSTATE_Base::Detach();
}

/**
  \brief The crowd sound object: the state's first (only) SFX object.
*/
// 0x829596F8
#line 38
SFXObj_Crowd *CSTATE_Crowd::GetCrowdSFXObj()
{
    return static_cast<SFXObj_Crowd *>(m_pHeadSFXObj);
}

/**
  \brief Binds the challenge attributes to the challenge the crowd watches.
  \param challengeKey  Collection key of the challenge (class challenges).
*/
// 0x8295C388
#line 47
void CSTATE_Crowd::SetChallengeKey(unsigned __int64 challengeKey)
{
    mChallengeAttrib.Change(challengeKey);
}

/**
  \brief Reads the crowd tuning key from the challenge attributes and caches it.
  \return  Collection key of the challenge's CrowdTuning reference, or 0 when it has none.
*/
// 0x82959708
#line 53
unsigned __int64 CSTATE_Crowd::GetCrowdTuningKey()
{
    Attrib::RefSpec crowdRefSpec;
    mCrowdKey = 0;

    if (mChallengeAttrib.CrowdTuning(crowdRefSpec))
        mCrowdKey = crowdRefSpec.GetCollectionKey();

    return mCrowdKey;
}

} // namespace Audio
} // namespace Sk8
