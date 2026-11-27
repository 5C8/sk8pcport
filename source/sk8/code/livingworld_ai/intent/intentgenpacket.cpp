// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Intent generation packets and their stages: construction, copying and comparison.

#include "intentgenpacket.h"

namespace Sk8 {
namespace LivingWorld {

const float cIntentGenPacketStage::kDefaultMaxRotation = 4.25f;

/**
  \brief Makes an empty stage: no intents, rotation to the (zero) target direction on.
*/
// 0x82BBD700
cIntentGenPacketStage::cIntentGenPacketStage()
    : AnimIntentCount(0)
    , RotateToTarget(true)
    , UseLocoIntents(false)
    , TargetDirection(rw::math::vpu::GetVector3_Zero())
    , MaxRotateAngleDegrees(kDefaultMaxRotation)
    , GroundNormalBlendCoeff(0.0f)
    , MinLinearVelocity(0.0f)
{
}

/**
  \brief Copies a stage. The ground normal blend coefficient is not copied but reset to 0.
  \param rhs  The stage to copy.
*/
// 0x82BBD878
cIntentGenPacketStage::cIntentGenPacketStage(const cIntentGenPacketStage &rhs)
    : AnimIntentCount(rhs.AnimIntentCount)
    , RotateToTarget(rhs.RotateToTarget)
    , UseLocoIntents(rhs.UseLocoIntents)
    , TargetDirection(rhs.TargetDirection)
    , MaxRotateAngleDegrees(rhs.MaxRotateAngleDegrees)
    , GroundNormalBlendCoeff(0.0f)
    , MinLinearVelocity(rhs.MinLinearVelocity)
{
    for (unsigned int intentIndex = 0; intentIndex < rhs.AnimIntentCount; ++intentIndex)
        AnimIntents[intentIndex] = rhs.AnimIntents[intentIndex];
}

/**
  \brief Makes a stage that plays one intent.
  \param intentName  Name of the intent.
*/
// 0x82BBDA78
cIntentGenPacketStage::cIntentGenPacketStage(const char *intentName)
    : AnimIntentCount(1)
    , RotateToTarget(true)
    , UseLocoIntents(false)
    , TargetDirection(rw::math::vpu::GetVector3_Zero())
    , MaxRotateAngleDegrees(kDefaultMaxRotation)
    , GroundNormalBlendCoeff(0.0f)
    , MinLinearVelocity(0.0f)
{
    AnimIntents[0] = intentName;
}

/**
  \brief Makes a stage that plays one intent.
  \param intentName  Name of the intent.
*/
// 0x82BBE4F0
cIntentGenPacketStage::cIntentGenPacketStage(const Util::FastString<30> &intentName)
    : AnimIntentCount(1)
    , RotateToTarget(true)
    , UseLocoIntents(false)
    , TargetDirection(rw::math::vpu::GetVector3_Zero())
    , MaxRotateAngleDegrees(kDefaultMaxRotation)
    , GroundNormalBlendCoeff(0.0f)
    , MinLinearVelocity(0.0f)
{
    AnimIntents[0] = intentName;
}

// 0x82B7CC88
cIntentGenPacketStage::~cIntentGenPacketStage()
{
}

/**
  \brief Copies a stage's intents and settings; the ground normal blend coefficient is kept.
  \param rhs  The stage to copy.
*/
// 0x82BBE6D0
void cIntentGenPacketStage::operator=(const cIntentGenPacketStage &rhs)
{
    AnimIntentCount = rhs.AnimIntentCount;
    RotateToTarget = rhs.RotateToTarget;
    UseLocoIntents = rhs.UseLocoIntents;
    MaxRotateAngleDegrees = rhs.MaxRotateAngleDegrees;
    TargetDirection = rhs.TargetDirection;
    MinLinearVelocity = rhs.MinLinearVelocity;

    for (unsigned int intentIndex = 0; intentIndex < rhs.AnimIntentCount; ++intentIndex)
        AnimIntents[intentIndex] = rhs.AnimIntents[intentIndex];
}

/**
  \brief Compares the intents and the settings of two stages. The target direction and the ground
         normal blend coefficient are not compared.
  \param rhs  The stage to compare with.
  \return     Whether the stages are equal.
*/
// 0x82BBE790
bool cIntentGenPacketStage::operator==(const cIntentGenPacketStage &rhs) const
{
    if (AnimIntentCount != rhs.AnimIntentCount)
        return false;

    // Every intent is visited; the comparisons stop once one differs.
    bool intentsEqual = true;
    for (unsigned int intentIndex = 0; intentIndex < rhs.AnimIntentCount; ++intentIndex)
        intentsEqual = intentsEqual && AnimIntents[intentIndex] == rhs.AnimIntents[intentIndex];

    return intentsEqual
        && RotateToTarget == rhs.RotateToTarget
        && UseLocoIntents == rhs.UseLocoIntents
        && MaxRotateAngleDegrees == rhs.MaxRotateAngleDegrees
        && MinLinearVelocity == rhs.MinLinearVelocity;
}

// 0x82BBE920
bool cIntentGenPacketStage::operator!=(const cIntentGenPacketStage &rhs) const
{
    return !(*this == rhs);
}

/**
  \brief Compares two packets stage by stage.
  \param rhs  The packet to compare with.
  \return     Whether both have the same number of stages and every stage is equal.
*/
// 0x82BBE958
bool cIntentGenPacket::operator==(const cIntentGenPacket &rhs) const
{
    if (PacketStageCount != rhs.PacketStageCount)
        return false;

    for (unsigned int stageIndex = 0; stageIndex < PacketStageCount; ++stageIndex)
    {
        if (!(PacketStages[stageIndex] == rhs.PacketStages[stageIndex]))
            return false;
    }

    return true;
}

// 0x82BBE9E8
bool cIntentGenPacket::operator!=(const cIntentGenPacket &rhs) const
{
    return !(*this == rhs);
}

/**
  \brief Whether the packet has left the queue: completed, or cleared by a higher priority packet
         or by a call.
*/
// 0x82B7CCA0
bool cIntentGenPacket::IsPacketComplete() const
{
    switch (PacketState)
    {
    case ePacketState_CompleteNormal:
    case ePacketState_ClearedByHighPriority:
    case ePacketState_ClearedByCall:
        return true;
    default:
        return false;
    }
}

} // namespace LivingWorld
} // namespace Sk8
