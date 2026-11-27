// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI follow-path behavior.

#ifndef AI_SKATER_BEHAVIORS_FOLLOWPATHBEHAVIOR_H
#define AI_SKATER_BEHAVIORS_FOLLOWPATHBEHAVIOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/aipaths/aipathfilter.h"
#include "ai/skater/behavior.h"
#include "ai/skater/pathfollowing/influence.h"
#include "physics/output/data/physout_animation.h"
namespace Sk8 {
namespace AI {

class AIController;

} // namespace AI

namespace AIPath {

class AIPathID;

} // namespace AIPath

namespace Score {

class TrickPattern;

} // namespace Score

namespace AI {

/// The AI behavior that makes a skater follow an AI path (branching, trick pattern and filter settings).
class FollowPathBehavior : public Behavior
{
    Sk8::AIPath::SingleFilter mSingleFilter;
    static AIProcessID mAIProcessID;

public:
    // 0x82819DE0
    virtual const char *GetName()
    {
        return "FollowPath";
    }

    void SetPathID(const Sk8::AIPath::AIPathID &id);

    void SetFilter(const Sk8::AIPath::IFilter *filter);

    void SetBranchMode(PathFollowing::BranchMode branchMode);

    void SetTrickSwapMode(PathFollowing::TrickSwapMode trickSwapMode);

    void SetTrickPattern(const Sk8::Score::TrickPattern &pattern);

    void SetInvalidTrickPatterns(const Sk8::Score::TrickPattern *patterns, int numPatterns);

    void SetAmbitionLevel(float level);

protected:
    virtual void OnBegin();

    virtual void OnEnd();

private:
    // Created only by AIController::SetBehavior<FollowPathBehavior> (the constructor is private in the binary,
    // ??0...@AAA@); the friend declaration is not in the PDB.
    friend class AIController;
    FollowPathBehavior(AIController *controller);

public:
    // 0x82819DF0
    virtual AIProcessID GetID() const
    {
        return mAIProcessID;
    }

    // 0x827F5418
    static AIProcessID GetIDStatic()
    {
        return mAIProcessID;
    }
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_BEHAVIORS_FOLLOWPATHBEHAVIOR_H
