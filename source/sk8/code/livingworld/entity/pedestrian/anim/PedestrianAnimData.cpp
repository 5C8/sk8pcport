// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cPedAnimData: a pedestrian's animation state (motion graph intents, channel and sequence animations,
/// registered clip remapping).
#include "pedestriananimdata.h"

#include "anim/shared/animsupport.h"
#include "livingworld_ai/intent/intentgenpacket.h"

namespace Sk8 {

/// Name of the channel pedestrian channel animations play on.
// 0x84168D20 (dynamic initializer)
Util::FastString<36> tPedChannelInfo::kAnimChannelName("PedChannel");

/**
  \brief Constructs the animation state: no channel animations, the animation attributes from animRef and the
         motion graph on the single intent "Idle".
  \param animRef  The livingworld_entity_animation collection.
*/
// 0x82B433B8
cPedAnimData::cPedAnimData(const Attrib::RefSpec &animRef)
    : EntityAnimationData(animRef, 0),
      UseOverrideAnimData(false),
      OverrideAnimationData(animRef, 0)
{
    AttribClass = Attrib::Database::Get().GetClass(Attrib::Gen::livingworld_entity_animation::ClassKey());
    MotionGraphInput.IntentCount = 1;
    MotionGraphInput.IntentSet[0] = Util::FastString<30>("Idle");
}

/**
  \brief Copies the animation intents of an intent packet stage into the motion graph input.
  \param packet  The intent packet stage.
*/
// 0x82B3DB88
void cPedAnimData::SetMotionGraphFromIntentPacket(const LivingWorld::cIntentGenPacketStage &packet)
{
    MotionGraphInput.IntentCount = packet.GetAnimIntentCount();
    for (unsigned int intentIndex = 0; intentIndex < MotionGraphInput.IntentCount; ++intentIndex)
    {
        MotionGraphInput.IntentSet[intentIndex] = packet.GetAnimIntent(intentIndex);
    }
}

/// Keeps only the major (first) intent of the motion graph input.
// 0x82B24108
void cPedAnimData::ClearNonMajorIntents()
{
    MotionGraphInput.IntentCount = 1;
}

/**
  \brief Starts a channel animation now if no channel animation is running, else transitions to it.
  \param animName        The animation.
  \param blendInLength   Blend-in time (blends in to the first frame when positive).
  \param blendOutLength  Blend-out time (blends out from the last frame when positive).
  \param cycle           Whether the animation loops.
*/
// 0x82B4D190
void cPedAnimData::PlayChannelAnim(Util::FastString<36> animName, float blendInLength, float blendOutLength, bool cycle)
{
    if (ChannelInfo.Status == tPedChannelInfo::ePedChannelStatus_Finished)
    {
#line 49
        XCORE_ASSERT(animName != Anim::Name( "" ));
        ChannelInfo.ChannelAnim = animName;
        ChannelInfo.params.SetDefaults();
        ChannelInfo.params.blendInLength = blendInLength;
        ChannelInfo.params.blendInToFirstFrame = blendInLength > 0.0f;
        ChannelInfo.params.blendOutLength = blendOutLength;
        ChannelInfo.params.blendOutFromLastFrame = blendOutLength > 0.0f;
        ChannelInfo.params.cycle = cycle;
        ChannelInfo.Status = tPedChannelInfo::ePedChannelStatus_NotStarted;
    }
    else
    {
        // Binary bug, kept: blendOutLength is passed as the blend-in length too (blendInLength is unused here).
        TransitionChannelAnim(animName, 0.2f, blendOutLength, blendOutLength, cycle);
    }
}

/**
  \brief Sets the channel animation to transition to: it starts at once when no channel animation is running,
         else waits for the transition.
  \param animName        The animation.
  \param transitionTime  Transition time.
  \param blendInLength   Blend-in time (blends in to the first frame when positive).
  \param blendOutLength  Blend-out time (blends out from the last frame when positive).
  \param cycle           Whether the animation loops.
*/
// 0x82B4AD48
void cPedAnimData::TransitionChannelAnim(Util::FastString<36> animName, float transitionTime, float blendInLength, float blendOutLength, bool cycle)
{
#line 71
    XCORE_ASSERT(animName != Anim::Name( "" ));
    ChannelInfo.ChannelAnim = animName;
    ChannelInfo.transitionTime = transitionTime;
    ChannelInfo.params.SetDefaults();
    ChannelInfo.params.blendInLength = blendInLength;
    ChannelInfo.params.blendInToFirstFrame = blendInLength > 0.0f;
    ChannelInfo.params.blendOutLength = blendOutLength;
    ChannelInfo.params.blendOutFromLastFrame = blendOutLength > 0.0f;
    ChannelInfo.params.cycle = cycle;
    if (ChannelInfo.Status == tPedChannelInfo::ePedChannelStatus_Finished)
    {
        ChannelInfo.Status = tPedChannelInfo::ePedChannelStatus_NotStarted;
    }
    else
    {
        ChannelInfo.Status = tPedChannelInfo::ePedChannelStatus_WaitingToTransition;
    }
}

/**
  \brief Plays a channel animation after the current one: at once when no channel animation is running, else
         queued in SequenceInfo.
  \param animName        The animation.
  \param blendInLength   Blend-in time.
  \param blendOutLength  Blend-out time.
  \param cycle           Whether the animation loops.
*/
// 0x82B4AF78
void cPedAnimData::SequenceChannelAnim(Util::FastString<36> animName, float blendInLength, float blendOutLength, bool cycle)
{
#line 95
    XCORE_ASSERT(animName != Anim::Name( "" ));
    if (ChannelInfo.Status == tPedChannelInfo::ePedChannelStatus_Finished)
    {
        ChannelInfo.Status = tPedChannelInfo::ePedChannelStatus_NotStarted;
        ChannelInfo.ChannelAnim = animName;
        ChannelInfo.params.SetDefaults();
        ChannelInfo.params.blendInLength = blendInLength;
        ChannelInfo.params.blendOutLength = blendOutLength;
        ChannelInfo.params.cycle = cycle;
    }
    else
    {
        SequenceInfo.ChannelAnim = animName;
        SequenceInfo.params.SetDefaults();
        SequenceInfo.params.blendInLength = blendInLength;
        SequenceInfo.params.blendOutLength = blendOutLength;
        SequenceInfo.params.cycle = cycle;
        // A channel animation that has not started yet is followed by the sequenced one at once.
        if (ChannelInfo.Status == tPedChannelInfo::ePedChannelStatus_NotStarted)
        {
            ChannelInfo.Status = tPedChannelInfo::ePedChannelStatus_NotStartedSquence;
        }
        else
        {
            ChannelInfo.Status = tPedChannelInfo::ePedChannelStatus_WaitingToSequence;
        }
    }
}

/**
  \brief Blends out the running channel animation.
  \param blendOutLength  Blend-out time.
*/
// 0x82B24118
void cPedAnimData::StopChannels(float blendOutLength)
{
    if (ChannelInfo.Status != tPedChannelInfo::ePedChannelStatus_Finished)
    {
        ChannelInfo.params.blendOutLength = blendOutLength;
        ChannelInfo.Status = tPedChannelInfo::ePedChannelStatus_BlendOut;
    }
}

/**
  \brief The registered clip an animation name stands for (see the unsigned __int64 overload).
  \param originalAnimName  The animation name.
  \param remappedAnim      Receives the registered clip.
  \return                  Whether the name is a registered clip title with a registered clip.
*/
// 0x82B4B218
bool cPedAnimData::GetRegisteredInformation(const char *originalAnimName, Util::FastString<36> &remappedAnim)
{
    return GetRegisteredInformation(Attrib::StringToKey(originalAnimName), remappedAnim);
}

/**
  \brief The registered clip an animation key stands for: the RegisteredClipBlock_Into/_Cycle/_Out titles name
         the clips of the motion graph input's registered clip block, RegisteredTransitionInfo_Clip the clip of
         its registered transition info.
  \param originalAnimKey  The animation key.
  \param remappedAnim     Receives the registered clip.
  \return                 Whether the key is a registered clip title with a registered clip.
*/
// 0x82B43DA8
bool cPedAnimData::GetRegisteredInformation(unsigned __int64 originalAnimKey, Util::FastString<36> &remappedAnim)
{
    static const unsigned __int64 kRegisteredClipBlockIntoTitle = Attrib::StringToKey("RegisteredClipBlock_Into");
    static const unsigned __int64 kRegisteredClipBlockCycleTitle = Attrib::StringToKey("RegisteredClipBlock_Cycle");
    static const unsigned __int64 kRegisteredClipBlockOutTitle = Attrib::StringToKey("RegisteredClipBlock_Out");
    static const unsigned __int64 kRegisteredTransitionInfoClipTitle = Attrib::StringToKey("RegisteredTransitionInfo_Clip");

    const Anim::tAnimClipBlock *clipBlock = MotionGraphInput.RegisteredClipBlock;
    if (clipBlock != NULL)
    {
        if (originalAnimKey == kRegisteredClipBlockIntoTitle)
        {
            remappedAnim = clipBlock->IntoClip;
            return true;
        }
        if (originalAnimKey == kRegisteredClipBlockCycleTitle)
        {
            remappedAnim = clipBlock->CycleClip;
            return true;
        }
        if (originalAnimKey == kRegisteredClipBlockOutTitle)
        {
            remappedAnim = clipBlock->OutClip;
            return true;
        }
    }

    const Anim::tAnimTransitionInfo *transitionInfo = MotionGraphInput.RegisteredTransitionInfo;
    if (transitionInfo != NULL && originalAnimKey == kRegisteredTransitionInfoClipTitle)
    {
        remappedAnim = transitionInfo->Clip;
        return true;
    }

    return false;
}

} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (livingworldentity_lib.cpp).
namespace Anim {

// Both blocks are static data in the binary: the optimizing compiler runs the inline default
// constructors at compile time, so they get no dynamic initializer.

/// The default clip block: "HIP_TEST_01" as the into, cycle and out clip (.data 0x84461C60).
const tAnimClipBlock tAnimClipBlock::kDefaultClipBlock;

/// The default transition: clip "HIP_TEST_01", branch window 0, transition blend time 0.1, target
/// offset time 0 (.data 0x84461C6C).
const tAnimTransitionInfo tAnimTransitionInfo::kDefaultInfoBlock;

} // namespace Anim
