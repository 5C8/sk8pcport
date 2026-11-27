// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI follow-path move: steers an AI skater along a recorded AI path, with its trick pattern and
/// branch/trick-swap settings.

#ifndef AI_SKATER_MOVES_FOLLOWPATHMOVE_H
#define AI_SKATER_MOVES_FOLLOWPATHMOVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/skater/move.h"

namespace Sk8 {
namespace AI {

class AIController;
struct AIOut;

} // namespace AI

namespace AIPath {

class IFilter;

} // namespace AIPath

class Intents;

namespace AI {

/// AI move that follows one recorded AI path (pushed by AIController::PushMove<FollowPathMove>).
class FollowPathMove : public Move
{
    Sk8::AIPath::AIPathID mPathID;
    const Sk8::AIPath::IFilter *mFilter;
    Sk8::Score::TrickPattern mTrickPattern;
    PathFollowing::BranchMode mBranchMode;
    PathFollowing::TrickSwapMode mTrickSwapMode;
    float mSpeedAdjustment;
    float mAmbitionLevel;
    Sk8::Score::TrickPattern mInvalidTrickPatterns[3];
    int mNumInvalidTrickPatterns;
    static AIProcessID mAIProcessID;

public:
    // 0x827FABC8
    virtual const char *GetName()
    {
        return "FollowPath";
    }

    void SetFilter(const Sk8::AIPath::IFilter *filter);

    void SetSpeedAdjustment(const float speed);

    void SetBranchMode(PathFollowing::BranchMode mode);

    void SetTrickSwapMode(PathFollowing::TrickSwapMode mode);

    void SetTrickPattern(const Sk8::Score::TrickPattern &pattern);

    void SetAmbitionLevel(float level);

    void SetInvalidTrickPatterns(const Sk8::Score::TrickPattern *patterns, int numPatterns);

protected:
    virtual void OnBegin();

    virtual void OnEnd();

    virtual bool OnUpdate(const float dT);

    virtual void OnUpdateActionGraphIntent(Sk8::Intents *intents, AIOut *aiOut);

private:
    // Created only by AIController::PushMove<FollowPathMove> (the constructor is private in the binary,
    // ??0...@AAA@); the friend declaration is not in the PDB.
    friend class AIController;
    FollowPathMove(AIController *controller);

    void UpdatePathController();

public:
    // 0x827FABD8
    virtual AIProcessID GetID() const
    {
        return mAIProcessID;
    }

    // 0x827FAA30
    static AIProcessID GetIDStatic()
    {
        return mAIProcessID;
    }
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_MOVES_FOLLOWPATHMOVE_H
