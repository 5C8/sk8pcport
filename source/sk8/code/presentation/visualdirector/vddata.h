// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The visual director's data: the records VDWriter stores in a replay (transforms, signups,
/// gates, bail, challenge, out-of-bounds and personal best info) and the replay header.

#ifndef PRESENTATION_VISUALDIRECTOR_VDDATA_H
#define PRESENTATION_VISUALDIRECTOR_VDDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/stdc/string.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace VisualDirector {

/// Kind of a challenge signup marker (VDWriter::_AddSignUp_Thrasher, _AddSignUp_SBM,
/// _AddSignUp_Tutorial).
enum eVD_Signup_Type
{
    kVD_Signup_Type_Trasher = 0,
    kVD_Signup_Type_SBM = 1,
    kVD_Signup_Type_Tutorial = 2,
};

/// The visual styles other than personal bests: index of each one's data location in
/// VD_ReplayHeader::mNonPBDataLocation.
enum eVisualStyleEffect
{
    kVS_Bail = 0,
    kVS_OutOfBounds = 1,
    kVS_RaceGates = 2,
    kVS_SpotGates = 3,
    kVS_ChallengeBoundaries = 4,
    kVS_FollowMeTargets = 5,
    kVS_SignUps = 6,
    kVS_Obstacles = 7,
    kVS_Challenge = 8,
    kVS_NumNonPersonalBestStyles = 9,
};

/// The personal best visual styles: index of each one's data location in
/// VD_ReplayHeader::mPBDataLocation and of its VD_PersonalBestInfo in VDWriter::mPBData.
enum eVisualStylePersonalBests
{
    kVS_First_PB = 0,
    kVS_PersonalBest_HighestSequenceScore = 0,
    kVS_PersonalBest_LongestSequenceInTime = 1,
    kVS_PersonalBest_HighestLineScore = 2,
    kVS_PersonalBest_LongestLine = 3,
    kVS_PersonalBest_LongestChase = 4,
    kVS_PersonalBest_LongestGrind = 5,
    kVS_PersonalBest_HighestLaunch = 6,
    kVS_PersonalBest_LongestAirTime = 7,
    kVS_PersonalBest_BiggestDrop = 8,
    kVS_PersonalBest_LongestManual = 9,
    kVS_PersonalBest_LongestPowerSlide = 10,
    kVS_Last_PB = 10,
    kVS_Num_PB = 11,
};

/// A transform compressed into one vector (obstacle markers; the base of a signup).
struct VDWriter_TransformInfo
{
    rw::math::vpu::Vector4 mTransform;

    // 0x82E85318
    VDWriter_TransformInfo(const rw::math::vpu::Vector4 &compressed)
    : mTransform(compressed)
    {
    }
};

/// A signup marker: its compressed transform and the kind of signup in a 2-bit field.
struct VDWriter_Signup : public VDWriter_TransformInfo
{
private:
    unsigned int mSignupType : 2;

public:
    // 0x82E85328
    VDWriter_Signup(eVD_Signup_Type signuptype, const rw::math::vpu::Vector4 &compressed)
    : VDWriter_TransformInfo(compressed)
    {
        SetSignupType(signuptype);
    }

    // 0x82E83E88
    eVD_Signup_Type GetSignupType() const
    {
        return static_cast<eVD_Signup_Type>(mSignupType);
    }

    // 0x82E83E98 (the assert reports line 238; it reads the field back through GetSignupType, a
    // signed compare)
#line 235
    void SetSignupType(eVD_Signup_Type signuptype)
    {
        mSignupType = signuptype;
        XCORE_ASSERT_MSG(GetSignupType() == signuptype, "SetSignupType: Bitfield isn't large enough (%d %d)!", GetSignupType(), signuptype);
    }
};

/// The skater's bail state for the bail visual style: time in the wipeout, normalized bail value,
/// head impact force and time, time in the recovery state and whether it is in it.
struct VD_BailInfo
{
    float mTimeInWipeout;
    float mNormalizedBailValue;
    float mHeadImpactForce;
    float mTimeInWipeoutRecoveryState;
    float mNormalizedHeadImpactTime;
    unsigned int mIsInRecoveryState : 1;
};

/// An oriented box: full transform and size (challenge boundaries, follow-me targets, gates).
struct VD_BoxInfo
{
    rw::math::vpu::Matrix44Affine mFullTransform;
    rw::math::vpu::Vector3 mSize;

    // 0x82E85290
    VD_BoxInfo(const rw::math::vpu::Matrix44Affine &mat, const rw::math::vpu::Vector3 &size)
    : mFullTransform(mat),
      mSize(size)
    {
    }

    // 0x82E852E0
    VD_BoxInfo()
    {
    }
};

/// Challenge progress for the challenge visual style.
struct VD_ChallengeInfo
{
    float mNormalizedChallengeValue;
};

/// A spot gate: its box and whether it is valid, the finish line and the next gate to pass.
struct VD_Gate : public VD_BoxInfo
{
private:
    unsigned int mIsValid : 1;
    unsigned int mIsFinishLine : 1;
    unsigned int mIsNextGate : 1;

public:
    // 0x82E85300
    VD_Gate()
    : mIsValid(0),
      mIsFinishLine(0),
      mIsNextGate(0)
    {
    }

    // 0x82E83E30
    void SetIsValid(bool isvalid)
    {
        mIsValid = isvalid;
    }

    // 0x82DF0F80
    bool IsValid() const
    {
        return mIsValid;
    }

    // 0x82E83E48
    void SetIsFinishLine(bool isfinishline)
    {
        mIsFinishLine = isfinishline;
    }

    // 0x82E83E68
    void SetIsNextGate(bool isnextgate)
    {
        mIsNextGate = isnextgate;
    }

    // 0x82DF0F90
    bool IsFinishLine() const
    {
        return mIsFinishLine != 0;
    }

    // 0x82DF0FA0
    bool IsNextGate() const
    {
        return mIsNextGate != 0;
    }
};

/// How far out of bounds the skater is, for the out-of-bounds visual style.
struct VD_OutOfBoundsInfo
{
    float mNormalizedAmountOutOfBoundsValue;
};

/// State of one personal best visual style: when the best was recorded and broken (-1 for not
/// yet), progress towards breaking it and whether it was recorded.
struct VD_PersonalBestInfo
{
    float mTimeInPBRecorded;
    float mTimeInPBBroken;
    float mNormalizedUntilBroken;
    unsigned int mRecorded : 1;

    // 0x82E853C8
    VD_PersonalBestInfo()
    : mTimeInPBRecorded(-1.0f),
      mTimeInPBBroken(-1.0f),
      mNormalizedUntilBroken(0.0f),
      mRecorded(0)
    {
    }

    // 0x82E83F18
    void Reset()
    {
        mTimeInPBRecorded = -1.0f;
        mTimeInPBBroken = -1.0f;
        mNormalizedUntilBroken = 0.0f;
        mRecorded = 0;
    }
};

/// A race gate: a spot gate that also carries a 7-bit gate value.
struct VD_RaceGate : public VD_BoxInfo
{
private:
    unsigned int mIsValid : 1;
    unsigned int mIsFinishLine : 1;
    unsigned int mIsNextGate : 1;
    unsigned int mGateValue : 7;

public:
    // 0x82E852E8
    VD_RaceGate()
    : mIsValid(0),
      mIsFinishLine(0),
      mIsNextGate(0),
      mGateValue(0)
    {
    }

    // 0x82E83D50 (the assert reports line 117; it reads the field back through GetGateValue, a
    // signed compare)
#line 114
    void SetGateValue(int value)
    {
        mGateValue = value;
        XCORE_ASSERT_MSG(GetGateValue() == value, "Gate Value bit field isn't large enough to store (%d)", value);
    }

    // 0x82E83DC8
    int GetGateValue() const
    {
        return mGateValue;
    }

    // 0x82E83DD8
    void SetIsValid(bool isvalid)
    {
        mIsValid = isvalid;
    }

    // 0x82DF0F50
    bool IsValid() const
    {
        return mIsValid;
    }

    // 0x82E83DF0
    void SetIsFinishLine(bool isfinishline)
    {
        mIsFinishLine = isfinishline;
    }

    // 0x82E83E10
    void SetIsNextGate(bool isnextgate)
    {
        mIsNextGate = isnextgate;
    }

    // 0x82DF0F60
    bool IsFinishLine() const
    {
        return mIsFinishLine != 0;
    }

    // 0x82DF0F70
    bool IsNextGate() const
    {
        return mIsNextGate != 0;
    }
};

/// The fun meter value stored in the replay header.
struct tVD_FunMeter
{
    float _value;
};

/// The high speed value stored in the replay header.
struct tVD_HighSpeed
{
    float _value;
};

/// Header of the visual director data in a replay: sim tick, the location of each visual style's
/// data (-1: none), the counts of the variable-length records, high speed and fun meter.
struct VD_ReplayHeader
{
    unsigned int mSimTick;
    short mNonPBDataLocation[9];
    short mPBDataLocation[11];
    char mNumChallengeBoundaries;
    char mNumFollowMeTargets;
    char mNumSignups;
    char mNumObstacles;
    tVD_HighSpeed mHighSpeed;
    tVD_FunMeter mFunMeter;

    // 0x82E83F50
    VD_ReplayHeader()
    {
        rw::core::stdc::MemClear(this, sizeof(VD_ReplayHeader));
        for (int i = 0; i < kVS_NumNonPersonalBestStyles; ++i)
            mNonPBDataLocation[i] = -1;
        for (int i = 0; i < kVS_Num_PB; ++i)
            mPBDataLocation[i] = -1;
    }
};

} // namespace VisualDirector
} // namespace Sk8

namespace Sk8 {
namespace VisualDirector {

/// The race gates of the current challenge (up to kVD_MaxRaceGates): filled by
/// VDWriter::_PrepareChallengeVisualIndicators, read back into VDReaderData::sRaceGates, drawn by
/// VDPresentationState.
struct VD_RaceGatesInfo
{
    enum
    {
        kVD_MaxRaceGates = 4,
    };

    VD_RaceGate mRaceGates[4];
};

/// The spot gates of the current challenge (up to kVD_MaxSpotGates): filled by
/// VDWriter::_PrepareChallengeVisualIndicators, read back into VDReaderData::sSpotGates, drawn by
/// VDPresentationState.
struct VD_SpotGatesInfo
{
    enum
    {
        kVD_MaxSpotGates = 4,
    };

    VD_Gate mSpotGates[4];
};

} // namespace VisualDirector
} // namespace Sk8

#endif // PRESENTATION_VISUALDIRECTOR_VDDATA_H
