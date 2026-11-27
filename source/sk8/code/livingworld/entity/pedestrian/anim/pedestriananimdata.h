// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pedestrian animation data: motion graph and AI graph inputs, channel animations, entity animation attributes.

#ifndef LIVINGWORLD_ENTITY_PEDESTRIAN_ANIM_PEDESTRIANANIMDATA_H
#define LIVINGWORLD_ENTITY_PEDESTRIAN_ANIM_PEDESTRIANANIMDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/classes/livingworld_entity_animation.h"
#include "interfaces/ichannelanimatable.h"

namespace Anim {

struct HierarchyData;
struct tAnimClipBlock;
struct tAnimTransitionInfo;

} // namespace Anim

namespace Sk8 {
namespace LivingWorld {

class cIntentGenPacketStage;

} // namespace LivingWorld

/// What the pedestrian's animation reports back to its AI graph: turn and transition completion, the major
/// intent and the intent stage status.
struct tPedAIGraphInput
{
    enum eIntentStageStatus
    {
        eIntentStageNotComplete = 0,
        eIntentStageComplete_Increment = 1,
        eIntentStageComplete_Decrement = 2,
    };

    bool LocomotionTurnComplete;
    bool DecrementTurnPacket;
    bool LocomotionTransitionComplete;
    bool MajorIntentComplete;
    tPedAIGraphInput::eIntentStageStatus IntentStageComplete;

    // 0x82B20598
    tPedAIGraphInput()
    : LocomotionTurnComplete(true),
      DecrementTurnPacket(false),
      LocomotionTransitionComplete(true),
      MajorIntentComplete(false),
      IntentStageComplete(eIntentStageNotComplete)
    {
    }
};

/// A pedestrian's channel animation (cPedAnimData::ChannelInfo, or SequenceInfo for the queued one): status,
/// animation name, transition time and channel parameters.
struct tPedChannelInfo
{
    enum ePedChannelStatus
    {
        ePedChannelStatus_NotStarted = 0,
        ePedChannelStatus_NotStartedSquence = 1,
        ePedChannelStatus_WaitingToTransition = 2,
        ePedChannelStatus_WaitingToSequence = 3,
        ePedChannelStatus_Playing = 4,
        ePedChannelStatus_BlendOut = 5,
        ePedChannelStatus_WaitingForBlendOut = 6,
        ePedChannelStatus_Finished = 7,
    };

    static Util::FastString<36> kAnimChannelName;
    tPedChannelInfo::ePedChannelStatus Status;
    Util::FastString<36> ChannelAnim;
    float transitionTime;
    Anim::tChannelParams params;

    // ChannelAnim and params are default-constructed (empty name; tChannelParams defaults).
    // 0x82B400A0
    tPedChannelInfo()
    : Status(ePedChannelStatus_Finished),
      transitionTime(0.0f)
    {
    }
};

/// Input of a pedestrian's motion graph: up to kMaxMotionGraphIntents intent names, time offsets, the cycle
/// swapping percentage and the registered clip block and transition info.
struct tPedMotionGraphInput
{
    enum
    {
        kMaxMotionGraphIntents = 4,
    };

    Util::FastString<30> IntentSet[4];
    unsigned int IntentCount;
    bool IntentsValid;
    float MotionGraphdTOffset;
    float AnimFrameOffset;
    float CycleSwappingPercentage;
    const Anim::tAnimClipBlock *RegisteredClipBlock;
    const Anim::tAnimTransitionInfo *RegisteredTransitionInfo;

    // The four IntentSet names are default-constructed (empty).
    // 0x82B3D1B8
    tPedMotionGraphInput()
    : IntentCount(0),
      IntentsValid(false),
      MotionGraphdTOffset(0.0f),
      AnimFrameOffset(0.0f),
      CycleSwappingPercentage(0.0f),
      RegisteredClipBlock(NULL),
      RegisteredTransitionInfo(NULL)
    {
    }
};

/// A pedestrian's animation state: motion graph and AI graph inputs, the channel and sequence animations,
/// and its living world entity animation attributes (with an optional override collection).
class cPedAnimData
{
    tPedMotionGraphInput MotionGraphInput;
    tPedAIGraphInput AIGraphInput;
    tPedChannelInfo ChannelInfo;
    tPedChannelInfo SequenceInfo;
    Attrib::Gen::livingworld_entity_animation EntityAnimationData;
    Attrib::Class *AttribClass;
    bool UseOverrideAnimData;
    Attrib::Gen::livingworld_entity_animation OverrideAnimationData;
    Util::FastString<36> DebugAnimationName;

public:
    cPedAnimData(const Attrib::RefSpec &animRef);

    // 0x82B205C0
    virtual ~cPedAnimData()
    {
    }

    void SetMotionGraphFromIntentPacket(const LivingWorld::cIntentGenPacketStage &packet);

    void ClearNonMajorIntents();

    void PlayChannelAnim(Util::FastString<36> animName, float blendInLength, float blendOutLength, bool cycle);

    void PlayChannelAnim(const char *, float, float, bool);

    void TransitionChannelAnim(Util::FastString<36> animName, float transitionTime, float blendInLength, float blendOutLength, bool cycle);

    void TransitionChannelAnim(const char *, float, float, float, bool);

    void SequenceChannelAnim(Util::FastString<36> animName, float blendInLength, float blendOutLength, bool cycle);

    void SequenceChannelAnim(const char *, float, float, bool);

    void StopChannels(float blendOutLength);

    /// A new channel animation can start once the current one has finished.
    // 0x82B20618
    bool CanPlayChannelAnim() const
    {
        return ChannelInfo.Status == tPedChannelInfo::ePedChannelStatus_Finished;
    }

    // The const and non-const accessor pairs are in source order (PDB lines 156/157, 166/167).
    // 0x82B73D98
    const tPedChannelInfo &GetChannelInfo() const
    {
        return ChannelInfo;
    }

    // 0x82B20638
    tPedChannelInfo &GetChannelInfo()
    {
        return ChannelInfo;
    }

    const tPedChannelInfo &GetSequenceInfo() const;

    // 0x82B20648
    tPedChannelInfo &GetSequenceInfo()
    {
        return SequenceInfo;
    }

    const tPedMotionGraphInput &GetMotionGraphInput() const;

    // 0x82B20658
    tPedMotionGraphInput &GetMotionGraphInput()
    {
        return MotionGraphInput;
    }

    // 0x82AC7288
    const tPedAIGraphInput &GetAIGraphInput() const
    {
        return AIGraphInput;
    }

    // 0x82B20668
    tPedAIGraphInput &GetAIGraphInput()
    {
        return AIGraphInput;
    }

    bool GetRegisteredInformation(unsigned __int64, Util::FastString<36> &originalAnimKey);

    bool GetRegisteredInformation(const char *originalAnimName, Util::FastString<36> &remappedAnim);

    /// The animation attributes in use: the override collection when one is set.
    // 0x82B20678
    const Attrib::Gen::livingworld_entity_animation &GetEntityAnimationData() const
    {
        if (UseOverrideAnimData)
            return OverrideAnimationData;
        return EntityAnimationData;
    }

    // 0x82B206A0
    const Attrib::Class *GetEntityAnimationClass() const
    {
        return AttribClass;
    }

    /// Switches to the livingworld_entity_animation collection key.
    // 0x82B86738
    void SetOverrideAnimationData(unsigned __int64 key)
    {
        UseOverrideAnimData = true;
        OverrideAnimationData.Change(key);
    }

    // 0x82B76FA8
    void ClearOverrideAnimationData()
    {
        UseOverrideAnimData = false;
    }

    // 0x82B73518
    bool IsIntentStageComplete()
    {
        return AIGraphInput.IntentStageComplete != tPedAIGraphInput::eIntentStageNotComplete;
    }

    // 0x82B40158
    void SetDebugAnimationName(const Util::FastString<36> &animName)
    {
        DebugAnimationName = animName;
    }

    // 0x82B206B0
    Util::FastString<36> &GetDebugAnimationName()
    {
        return DebugAnimationName;
    }
};

/// What a pedestrian's animation is built from: bind pose, skeleton hierarchy and motion graph pool.
struct tPedestrianAnimConstructInfo
{
    unsigned int BindPose;
    const Anim::HierarchyData *Hierarchy;
    unsigned int MotionGraphPool;

    // Constructors in source order (PDB lines 35/38).
    // 0x82AC7248
    tPedestrianAnimConstructInfo()
    : BindPose(0),
      Hierarchy(NULL),
      MotionGraphPool(0)
    {
    }

    // The copy leaves MotionGraphPool uninitialized: the binary copies only the first two members.
    // 0x82AC7268
    tPedestrianAnimConstructInfo(const tPedestrianAnimConstructInfo &info)
    : BindPose(info.BindPose),
      Hierarchy(info.Hierarchy)
    {
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_PEDESTRIAN_ANIM_PEDESTRIANANIMDATA_H
