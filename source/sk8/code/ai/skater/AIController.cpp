// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AIController: runs an AI skater's behavior and move stack, and its debug displays.

#include "aicontroller.h"

#include "behavior.h"
#include "move.h"
#include "skaterprofile.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/output/data/aiout_audio.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/intents.h"
#include "interfaces/iskateranim.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_scoring.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/physicsisland.h"
#include "physics/physicsworld.h"
#include "score/score2/types/publictypes.h"
#include "sim/sim.h"

#include <string.h>

namespace Sk8 {
namespace AI {

static cVarBoolRef kShowDebug("AI_Skater", "kShowDebug", "Show Debug", false, NULL);
static cVarBoolRef kShowAiSkaterIntents("AI_Skater", "kShowAiSkaterIntents", "Show Intents", false, NULL);

/**
  \brief Creates the controller of an AI skater with its path controller and skater profile.
  \param actor              The AI skater.
  \param clientType         What the AI skater is used for.
  \param skaterProfileName  The skater profile to load; NULL loads "default".
*/
// 0x82830128
AIController::AIController(Sk8::Actor *actor, AIClientType clientType, const char *skaterProfileName)
: mRecipeId(Schema::eMarqueeRecipe_None)
, mAIOut()
#line 19
{
    const char *resolvedProfileName = (skaterProfileName != NULL) ? skaterProfileName : "default";

    mActor = actor;
    mBehavior = NULL;
    mClientType = clientType;
    mLocalWorldLoaded = false;
    mPathController = new (kMemCategory_AI, "PathController", EA::Allocator::MEM_PERM) PathController;
    mSkaterProfile = new (kMemCategory_AI, "SkaterProfile", EA::Allocator::MEM_PERM) SkaterProfile(resolvedProfileName);

    XCORE_ASSERT(strlen( resolvedProfileName ) < 64);
    strcpy(mSkaterProfileName, resolvedProfileName);
}

/**
  \brief Destroys the path controller, the skater profile, the moves on the stack and the behavior.
*/
// 0x82820B00
AIController::~AIController()
{
    delete mPathController;
    delete mSkaterProfile;

    for (MoveStack::iterator it = mMoveStack.begin(); it != mMoveStack.end(); ++it)
    {
        delete *it;
    }

    delete mBehavior;
}

/**
  \brief Clears last frame's AI output before the update.
*/
// 0x828150C0
void AIController::PreUpdate()
{
    mAIOut.Reset();
}

/**
  \brief Updates the AI skater: whether its surroundings are loaded, the behavior, then the current move; with
         AI_Skater kShowDebug, prints the profile, behavior and move names above the skater's hips.
  \param dT  The frame time in seconds.
*/
// 0x82820C18
void AIController::Update(const float dT)
{
    UpdateIsLocalWorldLoaded();
    UpdateBehavior(dT);
    UpdateMove(dT);

    if (kShowDebug)
    {
        Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();
        const rw::math::vpu::Vector3 pos = mActor->GetPhysOut()->GetSkeleton()->GetSkeletonHipsPos();
        const char *moveName = (GetCurrentMove() != NULL) ? GetCurrentMove()->GetName() : "NONE";
        const char *behaviorName = (mBehavior != NULL) ? mBehavior->GetName() : "NONE";

        debugOverlay.DrawText3D(pos, 100.0f, xcore::tRGBA::kOrange, "Profile : %s, B : %s, M : %s", mSkaterProfileName,
                                behaviorName, moveName);
    }
}

/**
  \brief Updates the behavior, if there is one.
  \param dT  The frame time in seconds.
*/
// 0x82805320
void AIController::UpdateBehavior(const float dT)
{
    if (mBehavior != NULL)
    {
        mBehavior->Update(dT);
    }
}

/**
  \brief Updates the move on top of the stack, beginning it first if it has not begun; a move whose update returns
         false is finished and popped.
  \param dT  The frame time in seconds.
*/
// 0x82815110
void AIController::UpdateMove(const float dT)
{
    if (mMoveStack.size() > 0)
    {
        if (!mMoveStack.back()->HasBegun())
        {
            mMoveStack.back()->Begin();
        }

        if (!mMoveStack.back()->Update(dT))
        {
            PopMove();
        }
    }
}

/**
  \brief Lets the current move write the action graph intents, once it has begun.
  \param actionGraphIntents  The skater's intents for this frame.
*/
// 0x82805348
void AIController::GenerateActionGraphIntents(Sk8::Intents *actionGraphIntents)
{
    if (mMoveStack.size() > 0)
    {
        if (mMoveStack.back()->HasBegun())
        {
            mMoveStack.back()->UpdateActionGraphIntent(actionGraphIntents, &mAIOut);
        }
    }
}

/**
  \brief Pushes a move on the stack, ending the move it covers (the new move begins on the next update).
  \param move  The move.
  \return      The move.
*/
// 0x82835790
Move *AIController::PushMove(Move *move)
{
    if (mMoveStack.size() > 0)
    {
        if (mMoveStack.back()->HasBegun())
        {
            mMoveStack.back()->End();
        }
    }

    mMoveStack.push_back(move);
    return move;
}

/**
  \brief Pops the move on top of the stack, ending it if it has begun. The move is not deleted.
*/
// 0x82805410
void AIController::PopMove()
#line 121
{
    XCORE_ASSERT(mMoveStack.size() > 0);

    Move *move = mMoveStack.back();
    if (move->HasBegun())
    {
        move->End();
    }

    mMoveStack.pop_back();
}

/**
  \brief Pops every move.
*/
// 0x82805500
void AIController::ClearMoveStack()
{
    while (mMoveStack.size() > 0)
    {
        PopMove();
    }
}

/**
  \brief Checks whether the world around the skater is loaded (a line 10000 units straight down hits the
         simulation island) and tells the path controller.
*/
// 0x82815238
void AIController::UpdateIsLocalWorldLoaded()
{
    const rw::math::vpu::Vector3 end = mActor->GetPosition() + rw::math::vpu::Vector3(0.0f, -10000.0f, 0.0f);
    const Sk8::Physics::Island &island = TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland();

    mLocalWorldLoaded = island.LineCollisionTestOctree(mActor->GetPosition(), end, 0.0f, true) != NULL;
    mPathController->SetLocalWorldIsLoaded(mLocalWorldLoaded);
}

/**
  \brief Replaces the behavior: the current one is ended and deleted, the new one begun.
  \param behavior  The new behavior (owned by the controller from now on), or NULL.
  \return          The new behavior.
*/
// 0x82805580
Behavior *AIController::SetBehavior(Behavior *behavior)
{
    if (mBehavior != NULL)
    {
        mBehavior->End();
        delete mBehavior;
    }

    mBehavior = behavior;
    if (behavior != NULL)
    {
        behavior->Begin();
    }

    return mBehavior;
}

/**
  \brief Ends and deletes the behavior.
*/
// 0x82805640
void AIController::ClearBehavior()
{
    if (mBehavior != NULL)
    {
        mBehavior->End();
        delete mBehavior;
    }

    mBehavior = NULL;
}

/**
  \brief Resets path following, as an external reset.
*/
// 0x82829F20
void AIController::ResetPathController()
{
    if (mPathController != NULL)
    {
        mPathController->ExternalReset();
    }
}

/**
  \brief Asks the path controller for a gesture (a positive one only when the skater profile lets the skater
         celebrate this time).
  \param gestureType  The gesture.
*/
// 0x82815400
void AIController::TriggerGesture(EGestureType gestureType)
{
    if (mPathController != NULL)
    {
        mPathController->TriggerGesture(gestureType, false);
    }
}

/**
  \brief With AI_Skater kShowAiSkaterIntents, prints the started and completed tricks and the action graph intents
         of the AI skater selected in the AI path debug menu, whether its push will be mirrored, and its opacity.
  \param actor               The AI skater.
  \param actionGraphIntents  Its intents for this frame.
*/
// 0x828302B0
void AIController::DebugDisplayIntents(const Sk8::Actor *actor, Sk8::Intents &actionGraphIntents)
{
    if (kShowAiSkaterIntents)
    {
        if (actor->GetPlayerID() == Sk8::AIPath::ThePathManager::Get().GetSelectedDebugPlayerID())
        {
            int textY = 10;
            Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();

            const Sk8::Physics::PhysOut_Scoring *scoring = actor->GetPhysOut()->GetScoring();
            const Sk8::Score::Output::TrickData *startedTrick = scoring->GetStartedTrickData();
            const Sk8::Score::Output::TrickData *completedTrick = scoring->GetCompletedTrickData();

            if (startedTrick != NULL)
            {
                debugOverlay.PrintTextLine(500, textY, "Trick Start '%s'", Sk8::Score::GetScorableIDString(startedTrick->GetTrickScorable()));
            }

            if (completedTrick != NULL)
            {
                debugOverlay.PrintTextLine(500, textY, "Trick End '%s'", Sk8::Score::GetScorableIDString(completedTrick->GetTrickScorable()));
            }

            debugOverlay.PrintTextLine(480, textY, "Intents:");

            const Sk8::Intents::const_iterator itEnd = actionGraphIntents.end();
            for (Sk8::Intents::const_iterator it = actionGraphIntents.begin(); it != itEnd; ++it)
            {
                const float intentValue = it->second;
                char intentName[37];
                it->first.ToUpperString(intentName);
                debugOverlay.PrintTextLine(500, textY, "'%s' = %f", intentName, intentValue);
            }

            const Sk8::Skater::ISkaterAnim *skaterAnim = UCOM::QueryInterface<Sk8::Skater::ISkaterAnim>(actor);
            if (skaterAnim != NULL)
            {
                // A push is mirrored when exactly one of mirrored and riding fakie holds.
                const bool isMirrored = skaterAnim->GetIsMirrored();
                const bool isRidingFakie = skaterAnim->GetIsRidingFakie();
                debugOverlay.PrintTextLine(500, textY, "willPushMirrored %d = (m %d f %d)", isMirrored != isRidingFakie,
                                           isMirrored, isRidingFakie);
            }

            debugOverlay.PrintTextLine(500, textY, "Opacity %f", actor->GetOpacity());
        }
    }
}

} // namespace AI
} // namespace Sk8
