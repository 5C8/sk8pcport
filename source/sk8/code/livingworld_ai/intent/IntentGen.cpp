// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::IntentGen: turns a pedestrian's navigation and its queued intent packets into the
/// motion graph intents of each frame.
// The asserts keep the binary's __LINE__ values through #line directives.

#include "intentgen.h"

#include "debug/debugoverlay.h"
#include "interfaces/inavigation.h"
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "livingworld_ai/Navigation/inavmodifier.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"

#include <xboxmath.h>

namespace
{
    typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;
}

static cVarBoolRef kIntentDebug("Animation_Debug", "kIntentDebug", "Debug IntentsGen", false, NULL);
static cVarBoolRef kShowBestNavDirection("AI_Pathogen_NavRig", "kShowBestNavDirection", "2. Show Best NavDirection", false, NULL);
static cVarFloatRef kBesNavDirectionDistanceRazor("AI_Pathogen_NavRig", "kBesNavDirectionDistanceRazor", "Tuner: Best NavDirection Distance Razor", 2.7f, 0.0, 82.0, NULL);
static cVarBoolRef kShowRotateToTargetFlag("Animation_Debug", "kShowRotateToTargetFlag", "Show Rotate To Target", false, NULL);
static cVarFloatRef kNavRigUsageVelocityThreshold("AI_Pathogen_NavRig", "kNavRigUsageVelocityThreshold", "Don't do nav rig adjustments below this speed", 1.4f, 0.0, 10.0, NULL);
static cVarBoolRef kIndicateActiveNavModifiers("AI_Navigation_Modifier", "kIndicateActiveNavModifiers", "Indicate Active Nav Modifier", false, NULL);
static cVarBoolRef kNavRigBestRay_DoSmoothing("AI_Pathogen", "kNavRigBestRay_DoSmoothing", "Do Best NavRay Smoothing", true, NULL);

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

/// The speed mapping in use while a suggested packet plays (no locomotion intents).
const tLocomotionSpeedIntentMapping IntentGen::kFromIntentPacketSpeedMapping = { 0.0f, "FromPacket", { "", "", "", "", "" } };

/**
  \brief Makes a generator whose base locomotion packet plays "Idle".
*/
// 0x82BD8E60
IntentGen::IntentGen()
    : PreviousFrameSpeedMapping(&IntentGen::kFromIntentPacketSpeedMapping)
    , BaseLocomotion(true)
    , PlayingNonLocoAnim(false)
    , mbSmoothingInitialized(false)
{
    cIntentGenPacketStage idleStage("Idle");
    BaseLocomotion.AddPacketStage(idleStage);
}

// 0x82BD8EF8
IntentGen::~IntentGen()
{
    ClearAllIntents(false);
}

/**
  \brief Advances the active packet as the animation graph reports its stages complete, then fills
         the motion graph inputs from the active stage of the front queued packet, or of the base
         locomotion packet when the queue is empty.
  \param orientation  The pedestrian's transform.
  \param animData     The pedestrian's animation data (graph inputs and outputs).
  \param navEntity    The pedestrian.
*/
// 0x82BDDC08
void IntentGen::Update(const rw::math::vpu::Matrix44Affine &orientation, Sk8::cPedAnimData &animData, Sk8::IPedestrian &navEntity)
{
    Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
    tPedAIGraphInput &aiInput = animData.GetAIGraphInput();
    cIntentGenPacket *activePacket;

    animData.GetMotionGraphInput().IntentsValid = true;

    if (PlayingNonLocoAnim)
    {
        if (kIntentDebug)
        {
            debugOverlay.DrawText3D(orientation.GetW() + Vector3(0.0f, 0.5f, 0.0f), 50.0f, xcore::tRGBA::kBlue, "%d Intent: NONLoco", IntentPacketQueue.size());

            if (aiInput.MajorIntentComplete)
                debugOverlay.DrawText3D(orientation.GetW() + Vector3(0.0f, 0.6f, 0.0f), 50.0f, xcore::tRGBA::kBlue, "%d MajorIntentIsComplete", IntentPacketQueue.size());

            if (animData.IsIntentStageComplete())
                debugOverlay.DrawText3D(orientation.GetW() + Vector3(0.0f, 0.6f, 0.0f), 50.0f, xcore::tRGBA::kBlue, "%d IntentStageComplete", IntentPacketQueue.size());
        }

        // A finished turn stage is dropped again.
        if (aiInput.DecrementTurnPacket)
        {
            cIntentGenPacket *frontPacket = IntentPacketQueue.front();
            if (frontPacket->GetActiveStageNumber() > 0)
            {
                frontPacket->DecrementStageNumber();
                frontPacket->RemovePacketStage();
            }
            aiInput.DecrementTurnPacket = false;
        }

        if (aiInput.IntentStageComplete == tPedAIGraphInput::eIntentStageComplete_Increment)
        {
            IntentPacketQueue.front()->IncrementStageNumber();
            aiInput.IntentStageComplete = tPedAIGraphInput::eIntentStageNotComplete;
        }

        if (aiInput.IntentStageComplete == tPedAIGraphInput::eIntentStageComplete_Decrement)
        {
            IntentPacketQueue.front()->DecrementStageNumber();
            aiInput.IntentStageComplete = tPedAIGraphInput::eIntentStageNotComplete;
        }

        // The front packet's major intent is done: the next queued packet becomes active.
        if (aiInput.MajorIntentComplete)
        {
            IntentPacketQueue.front()->SetPacketState(cIntentGenPacket::ePacketState_CompleteNormal);
            RemoveFrontPacket();
            aiInput.MajorIntentComplete = false;

            if (IntentPacketQueue.empty())
                PlayingNonLocoAnim = false;
            else
                IntentPacketQueue.front()->SetPacketState(cIntentGenPacket::ePacketState_Active);
        }
    }

    if (!PlayingNonLocoAnim)
    {
        if (kIntentDebug)
            debugOverlay.DrawText3D(orientation.GetW() + Vector3(0.0f, 0.5f, 0.0f), 50.0f, xcore::tRGBA::kGreen, "Intent: Loco");

        if (aiInput.DecrementTurnPacket)
        {
            if (BaseLocomotion.GetActiveStageNumber() > 0)
            {
                BaseLocomotion.DecrementStageNumber();
                BaseLocomotion.RemovePacketStage();
            }
            aiInput.DecrementTurnPacket = false;
        }

        UpdateBaseLocomotion(orientation, animData, navEntity);
        activePacket = &BaseLocomotion;
    }
    else
    {
        activePacket = IntentPacketQueue.front();
#line 140
        XCORE_ASSERT(activePacket != 0);
        activePacket->SetPacketState(cIntentGenPacket::ePacketState_Active);
        UpdatePacket(*activePacket, orientation, navEntity, animData);
    }

#line 147
    XCORE_ASSERT(activePacket != 0);
    animData.SetMotionGraphFromIntentPacket(activePacket->GetActivePacketStage());
}

/**
  \brief Queues a packet of one stage that plays one intent (the generator owns the packet).
  \param intentName  Name of the intent.
  \param animData    The pedestrian's animation data.
*/
// 0x82BDFA40
#line 152
void IntentGen::SuggestNextIntent(Util::FastString<30> intentName, Sk8::cPedAnimData &animData)
{
    cIntentGenPacket *packet = new cIntentGenPacket(true);
    cIntentGenPacketStage packetStage(intentName);
    packet->AddPacketStage(packetStage);
    SuggestNextIntent(packet, animData);
}

/**
  \brief Queues a packet, after clearing the queue when the packet asks for that (see
         EvaluateSuggestType); a packet that is not added is marked so.
  \param packet    The packet; it must have at least one stage.
  \param animData  The pedestrian's animation data.
*/
// 0x82BDE160
void IntentGen::SuggestNextIntent(cIntentGenPacket *packet, Sk8::cPedAnimData &animData)
{
    const eSuggestType suggestType = EvaluateSuggestType(*packet);
#line 165
    XCORE_ASSERT_MSG(packet->GetPacketStageCount() > 0, "IntentGen SuggestNextIntent -- Trying to suggest packet with no stages");

    switch (suggestType)
    {
    case eSuggestType_AddResetQueue:
        {
            ClearAllIntents(true);

            // The cleared packets' turns and transitions no longer hold up the graph.
            tPedAIGraphInput &aiInput = animData.GetAIGraphInput();
            aiInput.LocomotionTurnComplete = true;
            aiInput.LocomotionTransitionComplete = true;
        }
        // fall through: the packet is added to the emptied queue
    case eSuggestType_AddNormal:
#line 188
        XCORE_ASSERT(( this->IntentPacketQueue.size() + 1 ) < eMaxIntentQueueSize);
        packet->SetPacketState(cIntentGenPacket::ePacketState_InQueue);
        IntentPacketQueue.push(packet);
        packet->SetInQueue(true);
        PlayingNonLocoAnim = true;
        break;

    case eSuggestType_DontAdd:
        packet->SetPacketState(cIntentGenPacket::ePacketState_NotAdded);
        break;
    }
}

/**
  \brief Decides how a suggested packet is queued: not at all when it repeats the last queued packet,
         the queue is full, a collision intent is playing or the packet has no intents; after clearing
         the queue for a collision or avoid intent or when the queue is empty; otherwise at the back.
  \param packet  The suggested packet.
  \return        How to queue it.
*/
// 0x82BD49F0
#line 201
IntentGen::eSuggestType IntentGen::EvaluateSuggestType(const cIntentGenPacket &packet)
{
    const unsigned int queueSize = IntentPacketQueue.size();
    if (queueSize != 0 && packet == *IntentPacketQueue.back())
        return eSuggestType_DontAdd;
    if (queueSize + 1 >= eMaxIntentQueueSize)
        return eSuggestType_DontAdd;

    static const Util::FastString<30> kCollisionMajorIntent("Collision");
    static const Util::FastString<30> kAvoidMajorIntent("Avoid");

    // Nothing interrupts a collision reaction.
    const cIntentGenPacketStage &activeStage = GetActiveGenPacket();
    if (activeStage.GetAnimIntentCount() > 0 && activeStage.GetMajorAnimIntent() == kCollisionMajorIntent)
        return eSuggestType_DontAdd;

    const cIntentGenPacketStage &suggestedStage = packet.GetActivePacketStage();
    if (suggestedStage.GetAnimIntentCount() == 0)
        return eSuggestType_DontAdd;

    const Util::FastString<30> &suggestedIntent = suggestedStage.GetMajorAnimIntent();
    if (suggestedIntent == kCollisionMajorIntent)
        return eSuggestType_AddResetQueue;

    if (suggestedIntent == kAvoidMajorIntent)
        return eSuggestType_AddResetQueue;

    return IntentPacketQueue.size() == 0 ? eSuggestType_AddResetQueue : eSuggestType_AddNormal;
}

/**
  \brief Empties the queue (each packet leaves it cleared by a call or by a higher priority packet)
         and sets the base locomotion back to one "Idle" stage.
  \param bClearedForHighPriority  Whether a higher priority packet clears the queue.
*/
// 0x82BD5CC8
#line 266
void IntentGen::ClearAllIntents(bool bClearedForHighPriority)
{
    while (!IntentPacketQueue.empty())
    {
        IntentPacketQueue.front()->SetPacketState(bClearedForHighPriority ? cIntentGenPacket::ePacketState_ClearedByHighPriority
                                                                          : cIntentGenPacket::ePacketState_ClearedByCall);
        RemoveFrontPacket();
    }

    PlayingNonLocoAnim = false;
    BaseLocomotion.Reset();
    cIntentGenPacketStage idleStage("Idle");
    BaseLocomotion.AddPacketStage(idleStage);
}

/**
  \brief Takes the front packet off the queue; a managed packet is deleted.
*/
// 0x82BBD668
#line 286
void IntentGen::RemoveFrontPacket()
{
    cIntentGenPacket *frontPacket = IntentPacketQueue.front();
    IntentPacketQueue.pop();
    frontPacket->SetInQueue(false);

    if (frontPacket->IsManagedPacket())
        delete frontPacket;
}

// 0x82B8F7C0
#line 300
void IntentGen::LockBaseLocomotion()
{
    LockPacketStage(BaseLocomotion.GetActivePacketStage());
}

/**
  \brief Stops a stage from moving: no minimum velocity and no rotation to the target.
*/
// 0x82B7CC68
#line 305
void IntentGen::LockPacketStage(cIntentGenPacketStage &packetStage)
{
    packetStage.SetMinLinearVelocity(0.0f);
    packetStage.SetRotateToTarget(false);
}

/**
  \brief Updates a suggested packet: a locomotion stage of one intent gets a turn stage added when
         the pedestrian has to turn to its target; the active stage then gets the navigation
         target direction and its maximum rotation.
*/
// 0x82BD8F98
#line 314
void IntentGen::UpdatePacket(cIntentGenPacket &packet, const rw::math::vpu::Matrix44Affine &orientation, Sk8::IPedestrian &navEntity, Sk8::cPedAnimData &animData)
{
    float maxRotateAngleDegrees = cIntentGenPacketStage::kDefaultMaxRotation;
    tPedAIGraphInput &aiInput = animData.GetAIGraphInput();
    const Vector3 navDirection = GetNavTargetDirection(orientation, navEntity, maxRotateAngleDegrees);
    cIntentGenPacketStage packetStage(packet.GetActivePacketStage());

    if (aiInput.LocomotionTurnComplete && packetStage.GetUseLocoIntents() && packetStage.GetAnimIntentCount() == 1)
    {
        float bearingToTarget = 0.0f;

        // Active navigation modifiers can forbid turns.
        unsigned int turnMask = navEntity.GetTurnMask();
        for (unsigned int modifierIndex = 0; modifierIndex < navEntity.GetNumNavModifiers(); ++modifierIndex)
        {
            if (navEntity.GetNavModifier(modifierIndex).IsActive())
                turnMask &= navEntity.GetNavModifier(modifierIndex).GetTurnMask();
        }

        if (SetCharacterRotateToTarget(orientation, navEntity, bearingToTarget, packetStage)
            && DetermineOverrideTurningIntents(bearingToTarget, turnMask, aiInput, packetStage))
        {
            packet.AddPacketStage(packetStage);
            packet.IncrementStageNumber();
        }
    }

    packet.GetActivePacketStage().SetTargetDirection(navDirection);
    packet.GetActivePacketStage().SetMaxRotateAngle(maxRotateAngleDegrees);
}

/**
  \brief Updates the base locomotion once the graph has finished its turn and transition: the
         minimum velocity and the speed come from the navigation (or the first active navigation
         modifier that recommends a speed); the locomotion speed mapping for that speed gives the
         major intent, and a turn stage is added when the pedestrian has to turn to its target and
         the previous intent allows turns. A modifier that recommends stopping adds "ForceStop".
  \param orientation  The pedestrian's transform.
  \param animData     The pedestrian's animation data.
  \param navEntity    The pedestrian.
*/
// 0x82BD92A0
#line 355
void IntentGen::UpdateBaseLocomotion(const rw::math::vpu::Matrix44Affine &orientation, Sk8::cPedAnimData &animData, Sk8::IPedestrian &navEntity)
{
    tPedAIGraphInput &aiInput = animData.GetAIGraphInput();
    INavigation *navigation = navEntity.GetNavObject();
    cIntentGenPacketStage &baseLocomotionStage = BaseLocomotion.GetActivePacketStage();

    if (!aiInput.LocomotionTurnComplete || !aiInput.LocomotionTransitionComplete)
        return;

    unsigned int turnMask = navEntity.GetTurnMask();
    bool allowTurnOverrides = false;
    float navSpeed = GetNavSpeed(navEntity);
    SetBaseMinLinearVelocity(navigation->HasDebugTuningVelocityOverride() ? navigation->GetDebugTuningVelocityOverride() : 0.0f);

    // The first active modifier that recommends a speed overrides the navigation speed.
    bool forceStop = false;
    for (unsigned int modifierIndex = 0; modifierIndex < navEntity.GetNumNavModifiers(); ++modifierIndex)
    {
        if (!navEntity.GetNavModifier(modifierIndex).IsActive())
            continue;

        turnMask &= navEntity.GetNavModifier(modifierIndex).GetTurnMask();

        if (navEntity.GetNavModifier(modifierIndex).HasSpeedRecommendation())
        {
            if (kIndicateActiveNavModifiers)
            {
                DebugOverlayHolder::Get().DrawArrow(navEntity.GetPosition() + Vector3(0.0f, 2.0f, 0.0f),
                                                    navEntity.GetPosition() + Vector3(0.0f, 4.0f, 0.0f),
                                                    xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, 5);
            }

            navSpeed = navEntity.GetNavModifier(modifierIndex).GetSuggestedSpeed();
            SetBaseMinLinearVelocity(navSpeed);
            if (navSpeed == 0.0f)
                forceStop = true;
            break;
        }
    }

    // The mappings are in increasing speed: the first one fast enough gives the intents.
    const Attrib::Gen::livingworld_entity_animation &animAttributes = animData.GetEntityAnimationData();
    for (unsigned int stateIndex = 0; stateIndex < animAttributes.Num_LocomotionStates(); ++stateIndex)
    {
        const tLocomotionSpeedIntentMapping &speedMapping = animAttributes.LocomotionStates(stateIndex);
        if (navSpeed <= speedMapping.Velocity)
        {
            baseLocomotionStage.SetAnimIntent(speedMapping.MajorIntent);

            // Turns are allowed when the previous frame's intent is one of this mapping's turn intents.
            const Util::FastString<30> previousFrameMajorIntent(PreviousFrameSpeedMapping->MajorIntent);
            for (unsigned int turnIndex = 0; turnIndex < tLocomotionSpeedIntentMapping::kMaxAllowableTurnIntents; ++turnIndex)
            {
                static const Util::FastString<30> kInvalidName;

                const Util::FastString<30> testIntent(speedMapping.AllowableTurnIntentValues[turnIndex]);
                if (previousFrameMajorIntent == testIntent)
                {
                    allowTurnOverrides = true;
                    break;
                }
                if (testIntent == kInvalidName)
                    break;
            }

            PreviousFrameSpeedMapping = &speedMapping;
            break;
        }
    }

    if (baseLocomotionStage.GetAnimIntentCount() == 1 && BaseLocomotion.GetPacketStageCount() == 1)
    {
        float bearingToTarget = 0.0f;
        if (SetCharacterRotateToTarget(orientation, navEntity, bearingToTarget, baseLocomotionStage) && allowTurnOverrides)
        {
            cIntentGenPacketStage baseTurningStage(baseLocomotionStage);
            if (DetermineOverrideTurningIntents(bearingToTarget, turnMask, aiInput, baseTurningStage))
            {
                BaseLocomotion.AddPacketStage(baseTurningStage);
                BaseLocomotion.IncrementStageNumber();
            }
        }
    }

    if (forceStop)
        BaseLocomotion.GetActivePacketStage().AddAnimIntent("ForceStop");
}

/**
  \brief Adds a turn or reverse intent to a stage when the target is far enough to one side and the
         turn mask allows that turn; the stage then stops rotating and moving and the graph waits
         for the turn to complete.
  \param bearingToTarget  Angle to the target in radians (positive to the right).
  \param turnMask         The allowed turns (eTurnBit).
  \param aiInput          The pedestrian's AI graph inputs.
  \param packetStage      The stage to add the intent to.
  \return                 Whether a turn intent was added.
*/
// 0x82BD5E00
#line 474
bool IntentGen::DetermineOverrideTurningIntents(float bearingToTarget, unsigned int turnMask, Sk8::tPedAIGraphInput &aiInput, cIntentGenPacketStage &packetStage)
{
    bool overrideTurn = false;
    const float bearingDegrees = bearingToTarget * rw::math::fpu::RADIANS_TO_DEGREES;

    if ((turnMask & eTurnBits_R180) == eTurnBits_R180 && bearingDegrees >= 160.0f)
    {
        overrideTurn = true;
        packetStage.AddAnimIntent("ReverseRight");
    }
    else if ((turnMask & eTurnBits_L180) == eTurnBits_L180 && bearingDegrees <= -160.0f)
    {
        overrideTurn = true;
        packetStage.AddAnimIntent("ReverseLeft");
    }
    else if ((turnMask & eTurnBits_R135) == eTurnBits_R135 && bearingDegrees >= 115.0f)
    {
        overrideTurn = true;
        packetStage.AddAnimIntent("TurnRight135");
    }
    else if ((turnMask & eTurnBits_L135) == eTurnBits_L135 && bearingDegrees <= -115.0f)
    {
        overrideTurn = true;
        packetStage.AddAnimIntent("TurnLeft135");
    }
    else if ((turnMask & eTurnBits_R90) == eTurnBits_R90 && bearingDegrees >= 70.0f)
    {
        overrideTurn = true;
        packetStage.AddAnimIntent("TurnRight90");
    }
    else if ((turnMask & eTurnBits_L90) == eTurnBits_L90 && bearingDegrees <= -70.0f)
    {
        overrideTurn = true;
        packetStage.AddAnimIntent("TurnLeft90");
    }

    // The turn animation does the rotating.
    if (overrideTurn)
    {
        packetStage.SetRotateToTarget(false);
        packetStage.SetMinLinearVelocity(0.0f);
        aiInput.LocomotionTurnComplete = false;
    }

    return overrideTurn;
}

/**
  \brief The direction the pedestrian should head in (horizontal): the navigation's seek direction,
         or the direction to the target of the first active navigation modifier that recommends a
         valid one; then, unless the target mode is explicit without seeking, the best ray of the
         nav rig when the seek direction is blocked, smoothed over the last frames.
  \param orientation     The pedestrian's transform.
  \param navEntity       The pedestrian.
  \param maxRotateAngle  Receives the maximum rotation (kDefaultMaxRotation, or the modifier's).
  \return                The direction.
*/
// 0x82BB9A68
#line 532
rw::math::vpu::Vector3 IntentGen::GetNavTargetDirection(const rw::math::vpu::Matrix44Affine &orientation, Sk8::IPedestrian &navEntity, float &maxRotateAngle)
{
    enum
    {
        kNumSmoothingSamples = 20,
        kNumSmoothingSamplesLoFI = 5,
        kNumSmoothingSamplesNoFI = 3,
    };

    if (!mbSmoothingInitialized)
    {
        for (unsigned int sampleIndex = 0; sampleIndex < kNumSmoothingSamples; ++sampleIndex)
            NavRigSmoothing[sampleIndex] = orientation.GetZ();
        mbSmoothingInitialized = true;
    }

    INavigation *navigation = navEntity.GetNavObject();
    Vector3 navDirection = navigation->GetSeekDirection();
    const bool explicitNoSeek = navigation->GetTargetMode() == eNavTargetMode_ExplicitNoSeekNoAstar;
    maxRotateAngle = cIntentGenPacketStage::kDefaultMaxRotation;
    const Vector3 position = orientation.GetW();

    for (unsigned int modifierIndex = 0; modifierIndex < navEntity.GetNumNavModifiers(); ++modifierIndex)
    {
        if (!navEntity.GetNavModifier(modifierIndex).IsActive() || !navEntity.GetNavModifier(modifierIndex).HasTargetRecommendation())
            continue;

        if (kIndicateActiveNavModifiers)
        {
            DebugOverlayHolder::Get().DrawArrow(navEntity.GetPosition() + Vector3(0.0f, 2.0f, 0.0f),
                                                navEntity.GetPosition() + Vector3(0.0f, 4.0f, 0.0f),
                                                xcore::tRGBA::kOrange, xcore::tRGBA::kBlack, 5);
        }

        // A target that is not a number, or within 0.1 of the pedestrian, is ignored.
        if (rw::math::vpu::IsValid(navEntity.GetNavModifier(modifierIndex).GetSuggestedTarget().X())
            && rw::math::vpu::IsValid(navEntity.GetNavModifier(modifierIndex).GetSuggestedTarget().Z())
            && static_cast<float>(MagnitudeSquared(navEntity.GetNavModifier(modifierIndex).GetSuggestedTarget() - position) - 0.1f * 0.1f) > 0.0f)
        {
            navDirection = Normalize(navEntity.GetNavModifier(modifierIndex).GetSuggestedTarget() - position);
            maxRotateAngle = navEntity.GetNavModifier(modifierIndex).GetMaxRotationAngleDegrees();
            break;
        }
    }

    navDirection.SetY(0.0f);

    if (!explicitNoSeek && navEntity.IsNavRigOverrideEnabled())
    {
        Pedestrian &pedestrian = static_cast<Pedestrian &>(navEntity);
        const Pathogen::NavRig *navRig = navEntity.GetNavRig();
        unsigned int rayId = 0;
        const float maxTurn = navEntity.GetMaxTurnRadius();
        bool bMaxTurnExceeded = false;

        // The rays are tested as far as the pedestrian moves in one second.
        bool seekDirectionClear = navRig->GetBestNavRay(rayId, navDirection, Magnitude(pedestrian.GetVelocity()) * 1.0f, maxTurn, bMaxTurnExceeded);

        // Too slow for the rig to matter: keep the seek direction.
        if (!bMaxTurnExceeded)
        {
            const float velocityThreshold = kNavRigUsageVelocityThreshold;
            if (static_cast<float>(MagnitudeSquared(pedestrian.GetVelocity()) - velocityThreshold * velocityThreshold) <= 0.0f)
                seekDirectionClear = true;
        }

        if (bMaxTurnExceeded)
            navEntity.OnOverThresholdTurnRequired();

        if (kShowBestNavDirection)
        {
            Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            debugOverlay.DrawArrow(Vector3(0.0f, 1.0f, 0.0f) + navEntity.GetPosition(),
                                   Vector3(0.0f, 1.0f, 0.0f) + navEntity.GetPosition() + navRig->GetRay(rayId) * 1.3f,
                                   xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 15);

            if (seekDirectionClear)
            {
                debugOverlay.DrawArrow(Vector3(0.0f, 1.2f, 0.0f) + navEntity.GetPosition(),
                                       Vector3(0.0f, 1.2f, 0.0f) + navEntity.GetPosition() + navDirection,
                                       xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 15);
            }
            else
            {
                debugOverlay.DrawArrow(Vector3(0.0f, 1.2f, 0.0f) + navEntity.GetPosition(),
                                       Vector3(0.0f, 1.2f, 0.0f) + navEntity.GetPosition() + navDirection,
                                       xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, 15);
            }
        }

        Vector3 bestDirection = navDirection;
        if (!seekDirectionClear)
            bestDirection = navRig->GetRay(rayId);

        // History of the chosen directions, newest first.
        for (unsigned int sampleIndex = kNumSmoothingSamples - 1; sampleIndex > 0; --sampleIndex)
            NavRigSmoothing[sampleIndex] = NavRigSmoothing[sampleIndex - 1];
        NavRigSmoothing[0] = bestDirection;

        // Lower simulation levels average fewer frames.
        unsigned int numSamples = kNumSmoothingSamples;
        switch (pedestrian.GetLOSimType())
        {
        case eLOSimType_NoFI:
            numSamples = kNumSmoothingSamplesNoFI;
            break;
        case eLOSimType_LoFI:
            numSamples = kNumSmoothingSamplesLoFI;
            break;
        default:
            break;
        }

        const VecFloat sampleWeight(1.0f / numSamples);

        // The sum starts from the newest direction, which is also NavRigSmoothing[0].
        Vector3 directionSum = bestDirection;
        for (unsigned int sampleIndex = 0; sampleIndex < numSamples; ++sampleIndex)
            directionSum += NavRigSmoothing[sampleIndex];

        if (kNavRigBestRay_DoSmoothing && pedestrian.IsSmoothingEnabled())
            navDirection = directionSum * sampleWeight;
        else
            navDirection = bestDirection;
    }

    if (kShowRotateToTargetFlag && GetActiveGenPacket().GetRotateToTarget())
    {
        DebugOverlayHolder::Get().DrawCircle(navEntity.GetPosition() + Vector3(0.0f, 1.0f, 0.0f), 1.0f, 6,
                                             xcore::tRGBA::kOrange, xcore::tRGBA::kGray, 15);
    }

    return navDirection;
}

/**
  \brief The navigation's seek speed, when the nav rig reaches further than the distance razor or the
         target is explicit without seeking; otherwise 0.
*/
// 0x82B8F860
#line 699
float IntentGen::GetNavSpeed(const Sk8::IPedestrian &navEntity)
{
    const INavigation *navigation = navEntity.GetNavObject();
    const float distanceRazor = kBesNavDirectionDistanceRazor;

    if (navEntity.GetNavRig()->GetMaxRange() > distanceRazor || navigation->GetTargetMode() == eNavTargetMode_ExplicitNoSeekNoAstar)
        return navigation->GetSeekSpeed();

    return 0.0f;
}

/**
  \brief Points a stage at the navigation target direction and gives the bearing to it.
  \param orientation      The pedestrian's transform.
  \param navEntity        The pedestrian.
  \param bearingToTarget  Receives the angle from the pedestrian's heading to the target direction in
                          radians, positive to the right.
  \param packetStage      The stage to rotate.
  \return                 False when there is no direction to head in (the stage is unchanged).
*/
// 0x82BBA940
#line 714
bool IntentGen::SetCharacterRotateToTarget(const rw::math::vpu::Matrix44Affine &orientation, Sk8::IPedestrian &navEntity, float &bearingToTarget, cIntentGenPacketStage &packetStage)
{
    float maxRotateAngleDegrees = cIntentGenPacketStage::kDefaultMaxRotation;
    const Vector3 navDirection = GetNavTargetDirection(orientation, navEntity, maxRotateAngleDegrees);

    if (!IsZero(navDirection, VecFloat(rw::math::fpu::EPSILON)))
    {
        packetStage.SetTargetDirection(navDirection);
        packetStage.SetMaxRotateAngle(maxRotateAngleDegrees);
        packetStage.SetRotateToTarget(true);

        const Vector3 targetDirection = Normalize(navDirection);
        const Vector3 heading = Normalize(orientation.GetZ());
        const Vector3 turnAxis = Cross(heading, targetDirection);

        float bearing = ACos(Clamp(Dot(targetDirection, heading), VecFloat(-1.0f), VecFloat(1.0f)));
        if (turnAxis.Y() > 0.0f)
            bearing *= -1.0f;

        bearingToTarget = bearing;
        return true;
    }

    return false;
}

/**
  \brief The active stage: that of the front queued packet, or of the base locomotion.
*/
// 0x82BB2628
#line 756
const cIntentGenPacketStage &IntentGen::GetActiveGenPacket() const
{
    if (!PlayingNonLocoAnim)
        return BaseLocomotion.GetActivePacketStage();

    return IntentPacketQueue.front()->GetActivePacketStage();
}

} // namespace LivingWorld
} // namespace Sk8
