// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The path-following influence: the settings (speed, branching, tricks, path filter, skater
/// profile) that a script or challenge gives an AI skater following an AI path.

#ifndef AI_SKATER_PATHFOLLOWING_INFLUENCE_H
#define AI_SKATER_PATHFOLLOWING_INFLUENCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/missions/be_mission_constants.h"
#include "score/trickpattern.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace AI {

class SkaterProfile;

} // namespace AI

namespace AIPath {

class IFilter;

} // namespace AIPath

namespace AI {
namespace PathFollowing {

/// How an AI skater picks a branch where its path splits.
enum BranchMode
{
    eBranchMode_DoNotBranch = 0,
    eBranchMode_BranchRandom = 1,
    eBranchMode_AmbitionLevel = 2,
    eBranchMode_Max = 3,
};

/// Whether an AI skater replaces the tricks recorded on its path.
enum TrickSwapMode
{
    eTrickSwapMode_DoNotSwap = 0,
    eTrickSwapMode_RandomSwap = 1,
    eTrickSwapMode_FollowTrickPattern = 2,
    eTrickSwapMode_Max = 3,
};

/// How an AI skater follows its path (68 bytes): speed adjustment (-1 to 1), ambition level (0 to 1),
/// branch and trick swap modes, the trick pattern to follow, the patterns it must not do (up to
/// BE::kMaxTracked, owned by the caller), a path filter and a skater profile.
class Influence
{
    Sk8::Score::TrickPattern mTrickPattern;
    const Sk8::Score::TrickPattern *mInvalidTrickPatterns;
    int mNumInvalidTrickPatterns;
    const Sk8::AIPath::IFilter *mFilter;
    const Sk8::AI::SkaterProfile *mSkaterProfile;
    float mSkaterSpeedAdjustment;
    float mAmbitionLevel;
    TrickSwapMode mTrickSwapMode;
    BranchMode mBranchMode;

public:
    Influence();
    ~Influence();

    float GetSpeedAdjustment() const;
    BranchMode GetBranchMode() const;
    TrickSwapMode GetTrickSwapMode() const;
    float GetAmbitionLevel() const;
    const Sk8::AIPath::IFilter *GetFilter() const;
    const Sk8::Score::TrickPattern &GetTrickPattern() const;
    const Sk8::AI::SkaterProfile *GetSkaterProfile() const;
    const Sk8::Score::TrickPattern &GetInvalidTrickPattern(int index) const;
    const int GetNumInvalidTrickPatterns() const;

    void SetSpeedAdjustment(float speed);
    void SetBranchMode(BranchMode mode);
    void SetTrickSwapMode(TrickSwapMode mode);
    void SetAmbitionLevel(float ambition);
    void SetFilter(const Sk8::AIPath::IFilter *filter);
    void SetTrickPattern(const Sk8::Score::TrickPattern &pattern);
    void SetSkaterProfile(const Sk8::AI::SkaterProfile *profile);
    void SetInvalidTrickPatterns(const Sk8::Score::TrickPattern *patterns, int numPatterns);

    static const char *BranchModeToString(BranchMode branchMode);
    static const char *TrickSwapModeToString(TrickSwapMode trickSwapMode);
};

inline float Influence::GetSpeedAdjustment() const   // 0x827EDC10
{
    return mSkaterSpeedAdjustment;
}

inline BranchMode Influence::GetBranchMode() const   // 0x827EDC20
{
    return mBranchMode;
}

inline TrickSwapMode Influence::GetTrickSwapMode() const   // 0x827EDC30
{
    return mTrickSwapMode;
}

inline float Influence::GetAmbitionLevel() const   // not in the binary
{
    return mAmbitionLevel;
}

inline const Sk8::AIPath::IFilter *Influence::GetFilter() const   // 0x827EDC40
{
    return mFilter;
}

inline const Sk8::Score::TrickPattern &Influence::GetTrickPattern() const   // 0x827EDC50
{
    return mTrickPattern;
}

inline const Sk8::AI::SkaterProfile *Influence::GetSkaterProfile() const   // 0x827EDC58
{
    return mSkaterProfile;
}

// 0x827EDC68
inline void Influence::SetSpeedAdjustment(float speed)
{
    XCORE_ASSERT_MSG(speed >= -1.0f && speed <= 1.0f, "Speed adjustment must be between -1.0 and 1.0");
    mSkaterSpeedAdjustment = speed;
}

inline void Influence::SetBranchMode(BranchMode mode)   // 0x827EDD10
{
    mBranchMode = mode;
}

inline void Influence::SetTrickSwapMode(TrickSwapMode mode)   // 0x827EDD20
{
    // Only a change is stored. The original body was longer (the PDB puts this function on lines
    // 142-151, and the next one on 155): whatever else it did on a change compiled to nothing in
    // this build (the binary's code is only the compare and the store), so it is not written here
    // as a guess.
    if (mode != mTrickSwapMode)
    {
        mTrickSwapMode = mode;
    }
}

// 0x827EDD40
inline void Influence::SetAmbitionLevel(float ambition)
{
    XCORE_ASSERT_MSG(ambition >= 0.0f && ambition <= 1.0f, "Ambition level must be between 0 and 1");
    mAmbitionLevel = ambition;
}

inline void Influence::SetFilter(const Sk8::AIPath::IFilter *filter)   // 0x827EDDE8
{
    mFilter = filter;
}

inline void Influence::SetSkaterProfile(const Sk8::AI::SkaterProfile *profile)   // 0x827EDDF8
{
    mSkaterProfile = profile;
}

inline void Influence::SetTrickPattern(const Sk8::Score::TrickPattern &pattern)   // 0x827EDE08
{
    mTrickPattern = pattern;
}

inline const Sk8::Score::TrickPattern &Influence::GetInvalidTrickPattern(int index) const   // 0x827EDE38
{
    XCORE_ASSERT(index < mNumInvalidTrickPatterns);
    return mInvalidTrickPatterns[index];
}

inline const int Influence::GetNumInvalidTrickPatterns() const   // 0x827EDEC8
{
    return mNumInvalidTrickPatterns;
}

inline void Influence::SetInvalidTrickPatterns(const Sk8::Score::TrickPattern *patterns, int numPatterns)   // 0x827EDED8
{
    XCORE_ASSERT(numPatterns <= BE::kMaxTracked);
    mNumInvalidTrickPatterns = numPatterns;
    mInvalidTrickPatterns = patterns;
}

} // namespace PathFollowing
} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_PATHFOLLOWING_INFLUENCE_H
