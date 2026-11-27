// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Intent generation packets: the stages of animation intents a pedestrian's intent generator plays in turn.

#ifndef LIVINGWORLD_AI_INTENT_INTENTGENPACKET_H
#define LIVINGWORLD_AI_INTENT_INTENTGENPACKET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "rw/math/vpu/vector3.h"
#include "scaffold/util/FastString.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace LivingWorld {

/// One stage of an intent packet: up to four animation intent names for the pedestrian's motion graph
/// (the first is the major one), whether to rotate towards a target direction and by how much at most,
/// whether to use the locomotion intents, the ground normal blend and the minimum linear velocity.
class cIntentGenPacketStage
{
public:
    static const float kDefaultMaxRotation;
private:
    Util::FastString<30> AnimIntents[4];
    unsigned int AnimIntentCount;
    bool RotateToTarget;
    bool UseLocoIntents;
    rw::math::vpu::Vector3 TargetDirection;
    float MaxRotateAngleDegrees;
    float GroundNormalBlendCoeff;
    float MinLinearVelocity;

public:
    cIntentGenPacketStage(const Util::FastString<30> &intentName);

    cIntentGenPacketStage(const char *intentName);

    cIntentGenPacketStage(const cIntentGenPacketStage &rhs);

    cIntentGenPacketStage();

    virtual ~cIntentGenPacketStage();

    void operator=(const cIntentGenPacketStage &rhs);

    bool operator==(const cIntentGenPacketStage &rhs) const;

    bool operator!=(const cIntentGenPacketStage &rhs) const;

    // 0x82BBB938
    void SetAnimIntent(const Util::FastString<30> &intentName)
    {
        AnimIntentCount = 1;
        AnimIntents[0] = intentName;
    }

    // 0x82BC10F8
    void SetAnimIntent(const char *intentName)
    {
        SetAnimIntent(Util::FastString<30>(intentName));
    }

    // 0x82BBB998
    // (#line: the assert reports the binary's line 38.)
#line 36
    void AddAnimIntent(const Util::FastString<30> &intentName)
    {
        XCORE_ASSERT(this->AnimIntentCount < tPedMotionGraphInput::kMaxMotionGraphIntents);
        AnimIntents[AnimIntentCount++] = intentName;
    }

    // 0x82BC19B0
    void AddAnimIntent(const char *intentName)
    {
        AddAnimIntent(Util::FastString<30>(intentName));
    }

    // 0x82B744E0
    void ClearAnimIntents()
    {
        AnimIntentCount = 0;
    }

    // 0x82B86A90
    const Util::FastString<30> &GetMajorAnimIntent() const
    {
        return GetAnimIntent(0);
    }

    // 0x82B20AC8 (#line: the assert reports the binary's line 44.)
#line 44
    const Util::FastString<30> &GetAnimIntent(unsigned int index) const { XCORE_ASSERT(index < this->AnimIntentCount); return AnimIntents[index]; }

    // 0x82B20B58
    unsigned int GetAnimIntentCount() const
    {
        return AnimIntentCount;
    }

    // 0x82AC8248
    void SetRotateToTarget(bool rotate)
    {
        RotateToTarget = rotate;
    }

    // 0x82B20B68
    bool GetRotateToTarget() const
    {
        return RotateToTarget;
    }

    // 0x82B736C0
    void SetUseLocoIntents(bool useIntents)
    {
        UseLocoIntents = useIntents;
    }

    // 0x82B736D0
    bool GetUseLocoIntents() const
    {
        return UseLocoIntents;
    }

    // 0x82B86B00
    void SetTargetDirection(const rw::math::vpu::Vector3 &direction)
    {
        TargetDirection = direction;
    }

    // 0x82B20B78
    const rw::math::vpu::Vector3 &GetTargetDirection() const
    {
        return TargetDirection;
    }

    // 0x82B736E0
    void SetMaxRotateAngle(float angle)
    {
        MaxRotateAngleDegrees = angle;
    }

    // 0x82B20B88
    float GetMaxRotateAngle() const
    {
        return MaxRotateAngleDegrees;
    }

    // 0x82B736F0
    void SetMinLinearVelocity(float velocity)
    {
        MinLinearVelocity = velocity;
    }

    // 0x82B20B98
    float GetMinLinearVelocity() const
    {
        return MinLinearVelocity;
    }

    void SetGroundNormalBlendCoefficient(float);

    float GetGroundNormalBlendCoefficient();
};

/// A packet of up to kIntentPacketMaxStages stages that the intent generator plays in order (the active
/// stage), with its place in the generator's queue; managed packets are owned by the generator.
class cIntentGenPacket
{
public:
    /// Where the packet is in the intent generator's queue, and how it left it.
    enum ePacketState
    {
        ePacketState_NotAdded = 0,
        ePacketState_InQueue = 1,
        ePacketState_Active = 2,
        ePacketState_CompleteNormal = 3,
        ePacketState_ClearedByHighPriority = 4,
        ePacketState_ClearedByCall = 5,
    };

    enum
    {
        kIntentPacketMaxStages = 3,
    };

private:
    cIntentGenPacketStage PacketStages[3];
    unsigned int PacketStageCount;
    unsigned int ActiveStage;
    bool InQueue;
    bool ManagedPacket;
    cIntentGenPacket::ePacketState PacketState;

public:
    // 0x82AD6200
    // (The PDB lists a default constructor closure: managed had a default argument, value unknown.)
    cIntentGenPacket(bool managed)
        : ManagedPacket(managed)
    {
        Reset();
    }

    // 0x82AD6290 (#line: the assert reports the binary's line 94.)
#line 92
    virtual ~cIntentGenPacket()
    {
        XCORE_ASSERT(this->IsInQueue() == false);
    }

    bool operator==(const cIntentGenPacket &rhs) const;

    bool operator!=(const cIntentGenPacket &rhs) const;

    // 0x82AC8258
    void Reset()
    {
        PacketStageCount = 0;
        ActiveStage = 0;
        InQueue = false;
        PacketState = ePacketState_NotAdded;
    }

    // The accessors with asserts keep the binary's lines (110-121) through #line.
#line 111
    cIntentGenPacketStage &GetActivePacketStage() { XCORE_ASSERT(this->ActiveStage < this->PacketStageCount); return PacketStages[ActiveStage]; }                 // 0x82B73788
#line 110
    const cIntentGenPacketStage &GetActivePacketStage() const { XCORE_ASSERT(this->ActiveStage < this->PacketStageCount); return PacketStages[ActiveStage]; }     // 0x82B73700

    // 0x82B73810
    int GetActiveStageNumber() const
    {
        return ActiveStage;
    }

#line 114
    void SetActiveStageNumber(unsigned int index) { XCORE_ASSERT(index < this->PacketStageCount); ActiveStage = index; }       // 0x82B744F0
    void IncrementStageNumber() { ++ActiveStage; XCORE_ASSERT(this->ActiveStage < this->PacketStageCount); }                 // 0x82B73820

    // 0x82B73888
    void DecrementStageNumber()
    {
        if (ActiveStage > 0)
            --ActiveStage;
    }

#line 121
    cIntentGenPacketStage &GetPacketStage(unsigned int index) { XCORE_ASSERT(index < this->PacketStageCount); return PacketStages[index]; }     // 0x82B74568

    const cIntentGenPacketStage &GetPacketStage(unsigned int) const;

    // 0x82BC22C0 (#line: the assert reports the binary's line 131.)
#line 129
    void SetPacketStage(const cIntentGenPacketStage &stage, unsigned int index)
    {
        XCORE_ASSERT(index < cIntentGenPacket::kIntentPacketMaxStages);
        if (index >= PacketStageCount)
            PacketStageCount = index + 1;
        PacketStages[index] = stage;
    }

    // 0x82BC22A0
    void SetPacketStage(const cIntentGenPacketStage &stage)
    {
        PacketStageCount = 1;
        PacketStages[0] = stage;
    }

    // 0x82AC8278 (#line: the assert reports the binary's line 142.)
#line 140
    int AddPacketStage(const cIntentGenPacketStage &stage)
    {
        XCORE_ASSERT(this->PacketStageCount < cIntentGenPacket::kIntentPacketMaxStages);
        PacketStages[PacketStageCount++] = stage;
        return PacketStageCount - 1;
    }

    // 0x82B738A8 (#line: the assert reports the binary's line 149.)
#line 147
    void RemovePacketStage()
    {
        XCORE_ASSERT(this->PacketStageCount > 0);
        --PacketStageCount;
    }

    // 0x82B73920
    int GetPacketStageCount() const
    {
        return PacketStageCount;
    }

    // 0x82B73930
    void SetManagedPacket(bool managed)
    {
        ManagedPacket = managed;
    }

    // 0x82B20BA8
    bool IsManagedPacket() const
    {
        return ManagedPacket;
    }

    // 0x82B73940
    void SetInQueue(bool inqueue)
    {
        InQueue = inqueue;
    }

    // 0x82AD6280
    bool IsInQueue() const
    {
        return InQueue;
    }

    // 0x82B73950
    void SetPacketState(cIntentGenPacket::ePacketState state)
    {
        PacketState = state;
    }

    // 0x82B20BB8
    cIntentGenPacket::ePacketState GetPacketState() const
    {
        return PacketState;
    }

    bool IsPacketComplete() const;
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_INTENT_INTENTGENPACKET_H
