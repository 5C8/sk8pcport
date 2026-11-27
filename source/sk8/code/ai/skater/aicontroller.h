// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI skater controller: runs an AI skater's behavior and move stack and produces its intents.

#ifndef AI_SKATER_AICONTROLLER_H
#define AI_SKATER_AICONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/containers/xvector.h"
#include "EASTL/map.h"
#include "physics/iphysical.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/volume.h"
#include "rw/collision/featureintersection.h"
#include "rw/math/vpu/matrix44affine.h"
#include "score/trickpattern.h"
#include "util/collector.h"
#include "xcore/containers/xless.h"
#include "assman/assetid.h"
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "scaffold/util/StringPool.h"
#include "pegasus/raindata.h"
#include "xcore/containers/xhash_map.h"
#include "xcore/containers/xstring.h"
#include "recipes/hat_types.h"
#include "recipes/recipedefs.h"
#line 14
#include "ai/perception.h"
#include "ai/skater/aiclienttype.h"
#include "ai/skater/output/data/aiout.h"
#include "EASTL/fixed_vector.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "ai/skater/aigesturetype.h"
namespace Sk8 {
namespace AI {

class Behavior;
class Move;
class PathController;
class SkaterProfile;

} // namespace AI

class Actor;
class Intents;

} // namespace Sk8

namespace xcore {

class MemCategoryID;

} // namespace xcore

namespace Sk8 {
namespace AI {

/// Controls one AI skater (actor): the current Behavior decides what to do, a small stack of Moves
/// carries it out (path following, stopping); each update writes the AI output (AIOut) and the
/// action graph intents the skater runs on.
class AIController
{
    // AISkaterManager writes the AI output through the private GetWriteableAIOut (friend reconstructed).
    friend class AISkaterManager;
    // Behavior::DoPushMove/DoPopMove/DoClearMoveStack/DoGetCurrentMove call the private move stack members
    // (friend reconstructed).
    friend class Behavior;

    typedef eastl::fixed_vector<Move *,5,0,eastl::allocator> MoveStack;
    // Initialized in-class: the symbol is COMDAT data (0x82033044, among EASTL class constants).
    static const unsigned int mMoveStackSize = 5;
    char mSkaterProfileName[64];
    Schema::eMarqueeRecipe mRecipeId;
    Sk8::Actor *mActor;
    PathController *mPathController;
    SkaterProfile *mSkaterProfile;
    AIOut mAIOut;
    eastl::fixed_vector<Move *,5,0,eastl::allocator> mMoveStack;
    Behavior *mBehavior;
    AIClientType mClientType;
    bool mLocalWorldLoaded;

public:
    AIController(Sk8::Actor *actor, AIClientType clientType, const char *skaterProfileName);

    ~AIController();

    // 0x827EE1B8
    const PathController *GetPathController() const
    {
        return mPathController;
    }

    // 0x827EE1A8
    PathController *GetPathController()
    {
        return mPathController;
    }

    template <class T>
    Behavior *SetBehavior();

private:
    Behavior *SetBehavior(Behavior *behavior);

public:
    // 0x827EE1D8
    const Behavior *GetBehavior() const
    {
        return mBehavior;
    }

    // 0x827EE1C8
    Behavior *GetBehavior()
    {
        return mBehavior;
    }

    void ClearBehavior();

    void ResetPathController();

    const Sk8::Actor *GetActor() const;

    // 0x827EE1E8
    Sk8::Actor *GetActor()
    {
        return mActor;
    }

    // 0x827EE1F8
    const SkaterProfile *GetSkaterProfile() const
    {
        return mSkaterProfile;
    }

    // 0x827EE208
    const char *GetSkaterProfileName() const
    {
        return mSkaterProfileName;
    }

    // 0x827EE210
    Schema::eMarqueeRecipe GetRecipeId() const
    {
        return mRecipeId;
    }

    // 0x827EE220
    void SetRecipeId(Schema::eMarqueeRecipe recipeId)
    {
        mRecipeId = recipeId;
    }

    void PreUpdate();

    void Update(const float dT);

    void GenerateActionGraphIntents(Sk8::Intents *actionGraphIntents);

    // 0x827EE230
    AIClientType GetClientType() const
    {
        return mClientType;
    }

    // 0x827EE240
    bool GetLocalWorldIsLoaded() const
    {
        return mLocalWorldLoaded;
    }

    // 0x82A3B358
    const AIOut *GetAIOut() const
    {
        return &mAIOut;
    }

    void TriggerGesture(EGestureType gestureType);

    static void DebugDisplayIntents(const Sk8::Actor *actor, Sk8::Intents &actionGraphIntents);

private:
    template <class T>
    Move *PushMove();

    Move *PushMove(Move *move);

    void PopMove();

    // 0x827FEB78
    Move *GetCurrentMove()
    {
        // size(), not empty(): the binary tests the element count (subtract and shift).
        if (mMoveStack.size() == 0)
            return NULL;
        return mMoveStack.back();
    }

    // 0x827FEAE0
    const Move *GetCurrentMove() const
    {
        if (mMoveStack.size() == 0)
            return NULL;
        return mMoveStack.back();
    }

    void ClearMoveStack();

    void UpdateBehavior(const float dT);

    void UpdateMove(const float dT);

    void UpdateIsLocalWorldLoaded();

    // 0x827EE250
    AIOut *GetWriteableAIOut()
    {
        return &mAIOut;
    }
};

/**
  \brief Creates a move of type T for this controller and pushes it on the move stack.
  \return The pushed move (what PushMove(Move *) returns).
*/
// 0x828358F0: Sk8::AI::AIController::PushMove<Sk8::AI::FollowPathMove>
// 0x828359B0: Sk8::AI::AIController::PushMove<Sk8::AI::StopMove>
// (#line: the original header has this body on lines 98-102; its assert reports line 100.)
template <class T>
Move *AIController::PushMove()
#line 98
{
    Move *allocatedMove = new (kMemCategory_AI, "Move", EA::Allocator::MEM_PERM) T(this);
    XCORE_ASSERT(allocatedMove);
    return PushMove(allocatedMove);
}

/**
  \brief Creates a behavior of type T for this controller and makes it the current behavior.
  \return What SetBehavior(Behavior *) returns.
*/
// 0x82809FC0: Sk8::AI::AIController::SetBehavior<Sk8::AI::WanderBehavior>
// 0x8281A9E0: Sk8::AI::AIController::SetBehavior<Sk8::AI::FollowPathBehavior>
// 0x8281ABB0: Sk8::AI::AIController::SetBehavior<Sk8::AI::RaceBehavior>
// 0x829B5358: Sk8::AI::AIController::SetBehavior<Sk8::AI::CustomBehavior>
// (#line: body on lines 107-111 as in the original header; the assert reports line 109.)
template <class T>
Behavior *AIController::SetBehavior()
#line 107
{
    Behavior *allocatedBehavior = new (kMemCategory_AI, "Behavior", EA::Allocator::MEM_PERM) T(this);
    XCORE_ASSERT(allocatedBehavior);
    return SetBehavior(allocatedBehavior);
}

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_AICONTROLLER_H
