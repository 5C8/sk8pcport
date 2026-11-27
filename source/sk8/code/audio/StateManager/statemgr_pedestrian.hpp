// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The pedestrian audio state manager, and the per-pedestrian audio state and id pairs it keeps.

#ifndef AUDIO_STATEMANAGER_STATEMGR_PEDESTRIAN_HPP
#define AUDIO_STATEMANAGER_STATEMGR_PEDESTRIAN_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statemgr_base.hpp"
#include "audio/bufferutil.hpp"
#include "generated/attribsys/classes/aud_pedestrian.h"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
struct VoiceInfo;

/// The audio state of one pedestrian (48 bytes): its id, what it may play (sound effects, speech),
/// movement and foot contacts, speech character, shoe and cloth types, and speed and distance.
struct PedAudioState
{
    unsigned int pedestrianID;
    int numRandoms;
    bool playSfx;
    bool playSpeech;
    bool attatch;
    bool wasPlayerCollision;
    bool isStopped;
    bool isLeftFootTouching;
    bool isRightFootTouching;
    bool isJog;
    SPCHLWType_Char_ID_Context charSpchId;
    SPCHLWType_Pro_ID_ proID;
    SPCHLWType_CharType_Context type;
    ePedestrianShoeType shoetype;
    ePedestrianClothType clothtype;
    ePedestrianAudioState state;
    float speed;
    float distance;

    // 0x829580B0
    void PedAudioStateInit()
    {
        speed = 0.0f;
        pedestrianID = 0;
        distance = 0.0f;
        numRandoms = 0;
        playSfx = false;
        playSpeech = false;
        attatch = true;
        wasPlayerCollision = false;
        isStopped = false;
        isLeftFootTouching = false;
        isRightFootTouching = false;
        isJog = false;
        charSpchId = kSPCHLW_Invalid_Char_ID_Context;
        proID = kSPCHLW_Invalid_Pro_ID_;
        type = kSPCHLW_Invalid_CharType_Context;
        shoetype = eShoeType_MaleSoftOne;
        clothtype = ePedestrianClothType_Skin;
        state = ePedestrianAudioState_Max;
    }
};

/// A pedestrian id and the speech character id given to that pedestrian (8 bytes); pairs compare
/// equal by pedestrian id.
class PedIdPair
{
public:
    unsigned int pedestrianID;
    SPCHLWType_Char_ID_Context charSpchId;

    // 0x82958128
    PedIdPair()
    : pedestrianID(0),
      charSpchId(kSPCHLW_Invalid_Char_ID_Context)
    {
    }

    // 0x82958140
    PedIdPair(unsigned int id, SPCHLWType_Char_ID_Context cont)
    : pedestrianID(id),
      charSpchId(cont)
    {
    }

    // 0x829597B8
    bool operator==(const PedIdPair &other) const
    {
        return pedestrianID == other.pedestrianID;
    }

    bool operator==(PedIdPair &) const;

    // 0x82958150
    PedIdPair &operator=(const PedIdPair &rhs)
    {
        if (this != &rhs)
        {
            charSpchId = rhs.charSpchId;
            pedestrianID = rhs.pedestrianID;
        }
        return *this;
    }
};

/// At most this many pedestrian whooshes play at once.
enum { kMaxWhooshes = 2 };

/// State manager of the pedestrians' sounds: hands out pedestrian states, tracks which speech
/// character ids are in use, the pedestrians around the player and how many whooshes play.
class CSTATEMGR_Pedestrian : public CSTATEMGR_Base
{
protected:
    static CSTATEMGR_Base::StateInfo s_StateInfo;
private:
    Attrib::Gen::aud_pedestrian mPedestrianAttrib;
    int mNumPedestriansAround;
    bool mCharIDsInUse[17][8];
    LargeBuffer<PedIdPair> mBuffer;
    int mNumWhooshes;

public:
    virtual CSTATEMGR_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateManName() const;

    // 0x828BD820
    static CSTATEMGR_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATEMGR_Pedestrian::s_StateInfo;
    }

    static CSTATEMGR_Base *CreateStateMan(unsigned int allocator);

    CSTATEMGR_Pedestrian();

    virtual ~CSTATEMGR_Pedestrian();

    virtual void EnterGamePlay();

    virtual void UpdateParams(float t);

    virtual CSTATE_Base *GetFreeState(void *ObjectPtr);

    unsigned int GetAttatchedPedestrianID(SPCHLWType_CharType_Context chartype, SPCHLWType_Char_ID_Context charId, SPCHLWType_Distance &distance);

    VoiceInfo *GetPedestrianVoiceInfoFromState(SPCHType_LW_EventID eventId, unsigned int pedestrianId, SPCHLWType_CharType_Context chartype, SPCHLWType_Char_ID_Context charId, SPCHLWType_Pro_ID_ proid);

    // 0x8290D7F8
    bool CanPlayWhoosh()
    {
        return mNumWhooshes < kMaxWhooshes;
    }

    // 0x8290D820
    void WhooshPlayed()
    {
        ++mNumWhooshes;
    }

    // 0x8290D838
    void WhooshDestroyed()
    {
        --mNumWhooshes;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_PEDESTRIAN_HPP
