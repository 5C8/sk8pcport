// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::CSTATE_Player: the audio state of a skater (who it is, its speech contexts and its
/// wheel type), attached to the skater by the audio state manager.

#ifndef AUDIO_STATES_STATE_PLAYER_HPP
#define AUDIO_STATES_STATE_PLAYER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/StateManager/statemgr_player.hpp"

namespace Sk8 {
namespace Audio {

/// The audio state of one skater: its SkaterAudioStateData (skater ID, character, main cast and
/// character ID speech contexts) and the wheel type its rolling sounds use.
class CSTATE_Player : public CSTATE_Base
{
protected:
    static CSTATE_Base::StateInfo s_StateInfo;
private:
    SkaterAudioStateData mStateData;
    eWheelType mWheelType;

public:
    virtual CSTATE_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateName() const;

    // 0x828C13C0
    static CSTATE_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATE_Player::s_StateInfo;
    }

    static CSTATE_Base *CreateState(unsigned int allocator);

    CSTATE_Player();

    virtual ~CSTATE_Player();

    virtual void UpdateParams(float t);

    virtual void Attach(void *pAttachment);

    virtual bool Detach();

    bool UseMixerValues() const;

    // 0x8290C7F8
    int GetSkaterId()
    {
        return mStateData.skaterID;
    }

    // 0x8290C808
    eSk8Characters GetSkaterCharacterType()
    {
        return mStateData.characterType;
    }

    // 0x8290C818
    SPCHSK8Type_Char_ID_Context GetSkaterCharIDContext()
    {
        return mStateData.char_ID_Context;
    }

    // 0x8290C828
    SPCHSK8Type_Main_Cast_Context GetSkaterMainCastContext()
    {
        return mStateData.main_Cast_Context;
    }

    static bool IsInRange(rw::math::vpu::Vector3 skaterPos);

    bool IsLocalSkater() const;

    // 0x8290C838
    void SetWheelType(eWheelType type)
    {
        mWheelType = type;
    }

    // 0x829578A8
    eWheelType GetWheelType()
    {
        return mWheelType;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATES_STATE_PLAYER_HPP
