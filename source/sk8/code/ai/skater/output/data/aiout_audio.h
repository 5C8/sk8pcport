// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::AIOut_Audio: AI output about what an AI skater saw and did that the audio code reacts to.

#ifndef AI_SKATER_OUTPUT_DATA_AIOUT_AUDIO_H
#define AI_SKATER_OUTPUT_DATA_AIOUT_AUDIO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/output/data/physout_audio.h"
#include "physics/output/data/physout_scoring2.h"
namespace Sk8 {
namespace AI {

/// AI output for the audio (28 bytes): the actors the AI skater saw wipe out, respawn and do a big trick (indices, -1 for
/// none), the big trick scores, and flags for avoiding by braking or turning, celebrating, and wipeout, respawn and big
/// trick seen or completed; every value has an IsValid bit (SetValidation sets all twelve). Get/Set accessors for every
/// member; the constructor sets the IsValid bits and Reset clears them, both set the indices to -1, the scores to 0 and
/// clear the flags (SetResetValues does so without touching the IsValid bits).
struct AIOut_Audio
{
private:
    unsigned int mWipeoutSeenActorIndex_IsValid : 1;
    unsigned int mRespawnSeenActorIndex_IsValid : 1;
    unsigned int mBigTrickSeenActorIndex_IsValid : 1;
    unsigned int mBigTrickSeenScore_IsValid : 1;
    unsigned int mBigTrickScore_IsValid : 1;
    unsigned int mIsAvoidingByBraking_IsValid : 1;
    unsigned int mIsAvoidingByTurning_IsValid : 1;
    unsigned int mIsCelebrating_IsValid : 1;
    unsigned int mWipeoutSeen_IsValid : 1;
    unsigned int mRespawnSeen_IsValid : 1;
    unsigned int mBigTrickSeen_IsValid : 1;
    unsigned int mBigTrickCompleted_IsValid : 1;
    int mWipeoutSeenActorIndex;
    int mRespawnSeenActorIndex;
    int mBigTrickSeenActorIndex;
    int mBigTrickSeenScore;
    int mBigTrickScore;
    unsigned int mIsAvoidingByBraking : 1;
    unsigned int mIsAvoidingByTurning : 1;
    unsigned int mIsCelebrating : 1;
    unsigned int mWipeoutSeen : 1;
    unsigned int mRespawnSeen : 1;
    unsigned int mBigTrickSeen : 1;
    unsigned int mBigTrickCompleted : 1;

public:
    const int &GetWipeoutSeenActorIndex() const;

    const int &GetRespawnSeenActorIndex() const;

    const int &GetBigTrickSeenActorIndex() const;

    const int &GetBigTrickSeenScore() const;

    const int &GetBigTrickScore() const;

    const bool GetIsAvoidingByBraking() const;

    const bool GetIsAvoidingByTurning() const;

    const bool GetIsCelebrating() const;

    const bool GetWipeoutSeen() const;

    const bool GetRespawnSeen() const;

    const bool GetBigTrickSeen() const;

    const bool GetBigTrickCompleted() const;

    void SetWipeoutSeenActorIndex(const int &val);

    void SetRespawnSeenActorIndex(const int &val);

    void SetBigTrickSeenActorIndex(const int &val);

    void SetBigTrickSeenScore(const int &val);

    void SetBigTrickScore(const int &val);

    void SetIsAvoidingByBraking(const bool &val);

    void SetIsAvoidingByTurning(const bool &val);

    void SetIsCelebrating(const bool &val);

    void SetWipeoutSeen(const bool &val);

    void SetRespawnSeen(const bool &val);

    void SetBigTrickSeen(const bool &val);

    void SetBigTrickCompleted(const bool &val);

    AIOut_Audio();

    void Reset();

private:
    void SetValidation(bool val);

    void SetResetValues();
};

} // namespace AI
} // namespace Sk8

// Member lists of the macro template ai/skater/output/data/implementation.h (it writes the
// accessors, constructor, Reset, SetValidation and SetResetValues from them). Addresses:
//   Get: WipeoutSeenActorIndex 0x82E486E0, RespawnSeenActorIndex 0x82E486F0,
//        BigTrickSeenActorIndex 0x82E48700, BigTrickSeen 0x827EE2E8, BigTrickCompleted 0x827EE2F8,
//        IsAvoidingByBraking 0x82E48710, IsAvoidingByTurning 0x82E48720, IsCelebrating 0x82E48730,
//        WipeoutSeen 0x82E48740, RespawnSeen 0x82E48750 (BigTrickSeenScore, BigTrickScore: not in the binary)
//   Set: WipeoutSeenActorIndex 0x827EE308, RespawnSeenActorIndex 0x827EE328,
//        BigTrickSeenActorIndex 0x827EE348, BigTrickSeenScore 0x827EE368, BigTrickScore 0x827EE388,
//        IsAvoidingByBraking 0x827EE3A8, IsAvoidingByTurning 0x827EE3D0, WipeoutSeen 0x827EE3F8,
//        RespawnSeen 0x827EE420, BigTrickSeen 0x827EE448, BigTrickCompleted 0x827EE470
//        (IsCelebrating: not in the binary)
//   AIOut_Audio() 0x827FEE90, Reset 0x827FEED8, SetValidation 0x827EE498, SetResetValues 0x827EE538
#define AIOUT_CLASS AIOut_Audio
#define AIOUT_VALUES(X) \
    X(int, WipeoutSeenActorIndex, -1) \
    X(int, RespawnSeenActorIndex, -1) \
    X(int, BigTrickSeenActorIndex, -1) \
    X(int, BigTrickSeenScore, 0) \
    X(int, BigTrickScore, 0)
#define AIOUT_BOOLS(X) \
    X(bool, IsAvoidingByBraking, false) \
    X(bool, IsAvoidingByTurning, false) \
    X(bool, IsCelebrating, false) \
    X(bool, WipeoutSeen, false) \
    X(bool, RespawnSeen, false) \
    X(bool, BigTrickSeen, false) \
    X(bool, BigTrickCompleted, false)
#include "ai/skater/output/data/implementation.h"

#endif // AI_SKATER_OUTPUT_DATA_AIOUT_AUDIO_H
