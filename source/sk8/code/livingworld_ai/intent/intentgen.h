// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::IntentGen, which turns navigation and queued intent packets into a pedestrian's animation intents.

#ifndef LIVINGWORLD_AI_INTENT_INTENTGEN_H
#define LIVINGWORLD_AI_INTENT_INTENTGEN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "intentgenpacket.h"
#include "EASTL/fixed_list.h"
#include "EASTL/queue.h"
#include "livingworld/datatypes.h"
#include "livingworld/util/geotests.h"
namespace Sk8 {

struct IPedestrian;
class cPedAnimData;
struct tPedAIGraphInput;

namespace LivingWorld {

/// Intent generator of a pedestrian: keeps the base locomotion packet and a queue of suggested
/// intent packets, and each update turns the active packet stage and the navigation target into
/// the animation graph inputs (speed, turns, rotation to target).
class IntentGen
{
public:
    enum eTurnBit
    {
        eTurnBits_NoTurn = 0,
        eTurnBits_L180 = 1,
        eTurnBits_L135 = 2,
        eTurnBits_L90 = 4,
        eTurnBits_L45 = 8,
        eTurnBits_R180 = 16,
        eTurnBits_R135 = 32,
        eTurnBits_R90 = 64,
        eTurnBits_R45 = 128,
        eTurnBits_TurnAround = 51,
        eTurnBits_All = 255,
    };

    enum eSuggestType
    {
        eSuggestType_AddNormal = 0,
        eSuggestType_AddResetQueue = 1,
        eSuggestType_DontAdd = 2,
    };

    enum
    {
        eMaxIntentQueueSize = 32,
    };

    typedef eastl::queue<cIntentGenPacket *,eastl::fixed_list<cIntentGenPacket *,32,0,eastl::allocator> > tIntentPacketQueue;
private:
    static const tLocomotionSpeedIntentMapping kFromIntentPacketSpeedMapping;
    static const float kDefaultMaxRotation;
    const tLocomotionSpeedIntentMapping *PreviousFrameSpeedMapping;
    cIntentGenPacket BaseLocomotion;
    bool PlayingNonLocoAnim;
    eastl::queue<cIntentGenPacket *,eastl::fixed_list<cIntentGenPacket *,32,0,eastl::allocator> > IntentPacketQueue;
    rw::math::vpu::Vector3 CurrentFrameNavTarget;
    rw::math::vpu::Vector3 NavRigSmoothing[20];
    bool mbSmoothingInitialized;

public:
    IntentGen();

    virtual ~IntentGen();

    void SuggestNextIntent(Util::FastString<30> intentName, Sk8::cPedAnimData &animData);

    void SuggestNextIntent(cIntentGenPacket *packet, Sk8::cPedAnimData &animData);

    // 0x82B73970
    void SetBaseMinLinearVelocity(float minVelocity)
    {
        BaseLocomotion.GetActivePacketStage().SetMinLinearVelocity(minVelocity);
    }

    void ClearAllIntents(bool bClearedForHighPriority);

    void Update(const rw::math::vpu::Matrix44Affine &orientation, Sk8::cPedAnimData &animData, Sk8::IPedestrian &navEntity);

    const cIntentGenPacketStage &GetActiveGenPacket() const;

    const rw::math::vpu::Vector3 &GetCurrentFrameNavTarget();

    void LockBaseLocomotion();

private:
    void LockPacketStage(cIntentGenPacketStage &packetStage);

    void UpdateBaseLocomotion(const rw::math::vpu::Matrix44Affine &orientation, Sk8::cPedAnimData &animData, Sk8::IPedestrian &navEntity);

    void UpdatePacket(cIntentGenPacket &packet, const rw::math::vpu::Matrix44Affine &orientation, Sk8::IPedestrian &navEntity, Sk8::cPedAnimData &animData);

    rw::math::vpu::Vector3 GetNavTargetDirection(const rw::math::vpu::Matrix44Affine &orientation, Sk8::IPedestrian &navEntity, float &maxRotateAngle);

    float GetNavSpeed(const Sk8::IPedestrian &navEntity);

    bool SetCharacterRotateToTarget(const rw::math::vpu::Matrix44Affine &orientation, Sk8::IPedestrian &navEntity, float &bearingToTarget, cIntentGenPacketStage &packetStage);

    bool DetermineOverrideTurningIntents(float bearingToTarget, unsigned int turnMask, Sk8::tPedAIGraphInput &aiInput, cIntentGenPacketStage &packetStage);

    IntentGen::eSuggestType EvaluateSuggestType(const cIntentGenPacket &packet);

    void RemoveFrontPacket();
};

/**
  \brief Gives a packet back: a packet that is queued or active is only marked managed (the
         generator deletes it when done with it); any other packet is deleted now.
  \param pPacket  The packet to release.
*/
// 0x82B75FF0
static void ReleasePacketToGenerator(cIntentGenPacket *pPacket)
{
    const cIntentGenPacket::ePacketState packetState = pPacket->GetPacketState();

    if (packetState == cIntentGenPacket::ePacketState_Active || packetState == cIntentGenPacket::ePacketState_InQueue)
        pPacket->SetManagedPacket(true);
    else
        delete pPacket;
}

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_INTENT_INTENTGEN_H
