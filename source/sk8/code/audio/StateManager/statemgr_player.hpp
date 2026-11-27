// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The player audio state manager: player skater audio states and choosing which skater speaks.

#ifndef AUDIO_STATEMANAGER_STATEMGR_PLAYER_HPP
#define AUDIO_STATEMANAGER_STATEMGR_PLAYER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statemgr_base.hpp"
#include "presentation/PresentationObjects.h"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
struct VoiceInfo;

/// State manager of the skaters' audio states (CSTATE_Player): attaches skaters, picks the voice
/// and character for speech events and the wheel type of non-player skaters.
class CSTATEMGR_Player : public CSTATEMGR_Base
{
protected:
    static CSTATEMGR_Base::StateInfo s_StateInfo;
private:
    int mPreviousLocal;
    int mIdCount;

public:
    virtual CSTATEMGR_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateManName() const;

    static CSTATEMGR_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATEMGR_Player::s_StateInfo;
    }

    static CSTATEMGR_Base *CreateStateMan(unsigned int allocator);

    CSTATEMGR_Player();

    virtual ~CSTATEMGR_Player();

    virtual void EnterGamePlay();

    virtual void UpdateParams(float t);

    virtual CSTATE_Base *GetFreeState(void *ObjectPtr);

    eWheelType GetNPCWheelType();

    VoiceInfo *GetPlayerVoiceInfoFromState(SPCHType_SK8_EventID eventid, SPCHSK8Type_Main_Cast_Context char_type, SPCHSK8Type_Char_ID_Context char_id_context, int &playerIndex);

    eSk8Characters FindCharacterToSpeak(SPCHSK8Type_Main_Cast_Context &char_type, SPCHSK8Type_Char_ID_Context &char_id_context);

    int GetIDCount();

private:
    bool IsAttached(Sk8::AudioPresentation::SkaterData *skaterData);
};

/// Speech identity of one skater: id, character and its main-cast and character-id speech contexts.
struct SkaterAudioStateData
{
    int skaterID;
    eSk8Characters characterType;
    SPCHSK8Type_Main_Cast_Context main_Cast_Context;
    SPCHSK8Type_Char_ID_Context char_ID_Context;

    void Init()
    {
        skaterID = 0;
        characterType = eSk8Character_Unknown;
        main_Cast_Context = kSPCHSK8_Invalid_Main_Cast_Context;
        char_ID_Context = kSPCHSK8_Invalid_Char_ID_Context;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_PLAYER_HPP
