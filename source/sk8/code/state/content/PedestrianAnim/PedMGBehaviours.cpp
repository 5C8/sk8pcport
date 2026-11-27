// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The pedestrian motion graph behaviours, conditions and transition hooks: remapped animations, mirroring,
/// clip blocks and transition infos, intent and locomotion completion, branch windows and the animation viewer.

#include "anim/animtree/animation.h"
#include "anim/animtree/animproperty.h"
#include "anim/shared/animformats.h"
#include "debug/debugoverlay.h"
#include "entity/imotiongraph.h"
#include "interfaces/ianimatable.h"
#include "interfaces/ianiminfo.h"
#include "interfaces/ianimoperation.h"
#include "interfaces/ianimremap.h"
#include "interfaces/ipedestrian.h"
#include "livingworld/datatypes.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/livingworldmanager.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"
#include "sk8extern/anim/animclipblock.h"
#include "sk8extern/anim/animtransitioninfo.h"
#include "state/content/behaviourhelpers.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/StateState.h"
#include "state/statetransitionhook.h"
#include <string.h>
namespace Sk8 {
namespace Behaviours {
/// Assert when a remapped animation is missing (else only print and show it on the debug overlay).
static cVarBoolRef kAssertOnMissingAnim("Animation_Debug", "kAssertOnMissingAnim", "Assert On Missing Anim", false, NULL);

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

// The classes live only in this file; their members are defined in the class bodies (the linker map flags
// them inline). The behaviours run on a pedestrian's motion graph: they reach the pedestrian (asserted) or
// its animation interfaces through the context's entity.

/// Plays the animation "anim" through the entity's animation remap (play, sequence or blend, "transType"),
/// at "playBackSpeed", from "frameOffset" (or the number tag "frameOffsetTag"); a pending transition
/// override of the motion graph replaces the transition. While it runs, the cycle may swap to a new
/// remapped animation by chance ("cycleSwappingPercentage"). A missing animation plays HIP_TEST_01.
class PlayRemappedAnimation : public StateGraph::Behaviour
{
public:
    enum eRemappedAnimationTransitionType
    {
        eRemappedAnimationTransitionType_Play = 0,
        eRemappedAnimationTransitionType_Sequence = 1,
        eRemappedAnimationTransitionType_Blend = 2,
    };

private:
    PlayRemappedAnimation::eRemappedAnimationTransitionType TransitionType;
    char StateAnimationName[37];
    char FrameOffsetTag[37];
    float FrameOffset;
    char CycleSwappingPercentageTag[37];
    float CycleSwappingPercentage;
    float PlaybackSpeed;
    float BlendLength;

public:
    // 0x8306CF70
    PlayRemappedAnimation(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr),
          TransitionType(eRemappedAnimationTransitionType_Blend),
          FrameOffset(0.0f),
          CycleSwappingPercentage(0.0f),
          PlaybackSpeed(1.0f),
          BlendLength(0.0f)
    {
        if (attr.HasAttribute("transType"))
        {
            const Util::FastString<36> transType(attr.GetString("transType"));
            if (transType == Util::FastString<36>("play"))
            {
                TransitionType = eRemappedAnimationTransitionType_Play;
            }
            else if (transType == Util::FastString<36>("sequence"))
            {
                TransitionType = eRemappedAnimationTransitionType_Sequence;
            }
            else if (transType == Util::FastString<36>("blend"))
            {
                TransitionType = eRemappedAnimationTransitionType_Blend;
            }
            else
            {
#line 72
                XCORE_ASSERT_MSG(false, "Invalid Pedestrian Transition Type");
            }
        }

#line 76
        XCORE_ASSERT(attr.HasAttribute( "anim" ));
        rw::core::stdc::StringCopy(StateAnimationName, attr.GetString("anim"));
        PlaybackSpeed = attr.GetFloat("playBackSpeed", 1.0f);

        if (attr.HasAttribute("frameOffset"))
            FrameOffset = attr.GetFloat("frameOffset");
        FrameOffsetTag[0] = 0;
        if (attr.HasAttribute("frameOffsetTag"))
            strcpy(FrameOffsetTag, attr.GetString("frameOffsetTag"));

        if (attr.HasAttribute("cycleSwappingPercentage"))
            CycleSwappingPercentage = attr.GetFloat("cycleSwappingPercentage");
        CycleSwappingPercentageTag[0] = 0;
        if (attr.HasAttribute("cycleSwappingPercentageTag"))
            strcpy(CycleSwappingPercentageTag, attr.GetString("cycleSwappingPercentageTag"));

        if (TransitionType == eRemappedAnimationTransitionType_Blend)
            BlendLength = attr.GetFloat("blendTime", 0.1f);
    }

    // 0x8306F398
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    /**
      \brief Plays the remapped animation with the behaviour's transition, or the motion graph's pending
             transition override (which is cleared), and passes the transition and the cycle swapping
             percentage on to the animation operation interface.
      \param context  The pedestrian's state graph context.
    */
    // 0x8306F438
    virtual void Begin(StateGraph::Context &context) const
    {
        Anim::IAnimatable *animatable;
        if (!context.GetEntity()->QueryInterface(&animatable))
            return;
        IMotionGraph *motionGraph;
        if (!context.GetEntity()->QueryInterface(&motionGraph))
            return;

        Util::FastString<36> remappedAnimName(StateAnimationName);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim(StateAnimationName, remappedAnimName);

        const float frameOffset = BehaviourHelpers::ResolveAnimNumberTagOverride(context, FrameOffset, FrameOffsetTag);

        // A transition override set on the motion graph (OverideNextAnimTransitionHook) wins once.
        float blendLength = BlendLength;
        eRemappedAnimationTransitionType transitionType = TransitionType;
        const Anim::TransitionParams &transitionOverride = motionGraph->GetNextAnimTransOveride();
        if (transitionOverride.mTransType == Anim::TRANS_TYPE_PLAY)
        {
            transitionType = eRemappedAnimationTransitionType_Play;
        }
        else if (transitionOverride.mTransType == Anim::TRANS_TYPE_BLEND)
        {
            blendLength = transitionOverride.mBlendLength;
            transitionType = eRemappedAnimationTransitionType_Blend;
        }
        else if (transitionOverride.mTransType == Anim::TRANS_TYPE_SEQUENCE)
        {
            transitionType = eRemappedAnimationTransitionType_Sequence;
        }
        motionGraph->ClearNextAnimTransOveride();

        bool played;
        if (transitionType == eRemappedAnimationTransitionType_Sequence)
            played = animatable->SequenceAnim(remappedAnimName, PlaybackSpeed, frameOffset, Anim::OVER);
        else if (transitionType == eRemappedAnimationTransitionType_Blend)
            played = animatable->TransitionBlendAnim(remappedAnimName, blendLength, PlaybackSpeed, frameOffset, false, Anim::OVER);
        else
            played = animatable->PlayAnim(remappedAnimName, PlaybackSpeed, frameOffset);

        if (played)
        {
            const float cycleSwappingPercentage = BehaviourHelpers::ResolveAnimNumberTagOverride(context, CycleSwappingPercentage, CycleSwappingPercentageTag);
            Anim::IAnimOperation *animOperation;
            if (context.GetEntity()->QueryInterface(&animOperation))
            {
                if (transitionType == eRemappedAnimationTransitionType_Sequence)
                    animOperation->SequenceAnim(remappedAnimName);
                else if (transitionType == eRemappedAnimationTransitionType_Blend)
                    animOperation->TransitionBlendAnim(remappedAnimName);
                else
                    animOperation->PlayAnim(remappedAnimName);
                animOperation->SetCycleSwappingPercentage(cycleSwappingPercentage);
            }
            return;
        }

#line 224
        XCORE_ASSERT_MSG(!kAssertOnMissingAnim, "Couldn't find Remapped animation: %s\n", StateAnimationName);
#line 226
        XCORE_PRINT("LivingWorld", "Couldn't find Remapped animation: %s\n", StateAnimationName);

        // Show the missing animation on screen, then fall back to the default animation.
        char remappedString[37];
        remappedAnimName.ToUpperString(remappedString);
        TheDebugOverlay::Get().DrawText2DPersistent(200, 300, xcore::tRGBA::kRed, true, 60,
                                                    "Missing Living World animation %s : %s", StateAnimationName, remappedString);
#line 237
        XCORE_ASSERT_MSG(animatable->PlayAnim(Util::FastString<36>("HIP_TEST_01"), 1.0f, 0.0f), "Couldn't find Default Remapped Animation\n");
    }

    /**
      \brief Once the current cycle has ended, swaps to a newly remapped animation with the probability
             of the animation operation's cycle swapping percentage (clamped to [0, 1]).
      \param context  The pedestrian's state graph context.
    */
    // 0x83070EF8
    virtual void Update(StateGraph::Context &context) const
    {
        Anim::IAnimOperation *animOperation;
        if (!context.GetEntity()->QueryInterface(&animOperation))
            return;
        Anim::IAnimatable *animatable;
        if (!context.GetEntity()->QueryInterface(&animatable))
            return;

        const float cycleSwappingPercentage = rw::math::fpu::Clamp(animOperation->GetCycleSwappingPercentage(), 0.0f, 1.0f);
        if (cycleSwappingPercentage <= 0.0f)
            return;
        if (animatable->Transitioning())
            return;
        if (!animatable->GetAnimProp()->mHasExpiredOrLooped)
            return;
        if (!Math::BernoulliRandom(rw::math::vpu::VecFloat(cycleSwappingPercentage)))
            return;

        Util::FastString<36> remappedAnimName(StateAnimationName);
        Anim::IAnimRemap *animRemap;
        if (context.GetEntity()->QueryInterface(&animRemap))
            animRemap->RemapAnim(StateAnimationName, remappedAnimName);

        if (animatable->PlayAnim(remappedAnimName, PlaybackSpeed, 0.0f))
        {
            Anim::IAnimOperation *newAnimOperation;
            if (context.GetEntity()->QueryInterface(&newAnimOperation))
                newAnimOperation->PlayAnim(remappedAnimName);
            return;
        }

#line 278
        XCORE_ASSERT_MSG(!kAssertOnMissingAnim, "Couldn't find Remapped animation: %s\n", StateAnimationName);
#line 280
        XCORE_PRINT("LivingWorld", "Couldn't find Remapped animation: %s\n", StateAnimationName);
#line 282
        XCORE_ASSERT_MSG(animatable->PlayAnim(Util::FastString<36>("HIP_TEST_01"), 1.0f, 0.0f), "Couldn't find Default Remapped Animation\n");
    }
};

/// Mirrors the pedestrian's animation with probability "mirrorPercentage" when its state begins; unmirrors
/// it when the state ends.
class MirrorBlock : public StateGraph::Behaviour
{
    float MirrorPercentage;

public:
    // 0x83072580
    MirrorBlock(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), MirrorPercentage(0.0f)
    {
        MirrorPercentage = attr.GetFloat("mirrorPercentage", MirrorPercentage);
    }

    // 0x83072628
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x83072638
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 322
        XCORE_ASSERT(pedestrian != 0);
        const bool mirror = LivingWorld::Manager::LWRand() <= MirrorPercentage;
        pedestrian->GetAnimData().PedestrianAnim.SetMirrored(mirror);
    }

    // 0x83072760
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 331
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->GetAnimData().PedestrianAnim.SetMirrored(false);
    }
};

/// Registers the clip block (Anim::tAnimClipBlock) of the pedestrian's animation attribute "BlockName" with
/// its motion graph input when its state begins: a random element of an array attribute, the default
/// block when the pedestrian's animation data has no such attribute.
class RegisterClipBlock : public StateGraph::Behaviour
{
    unsigned __int64 BlockFieldKey;

public:
    // 0x830728E8
    RegisterClipBlock(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
#line 348
        XCORE_ASSERT(attr.HasAttribute( "BlockName" ));
        BlockFieldKey = Attrib::StringToKey(attr.GetString("BlockName"));
    }

    // 0x83072A10
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x83072A20
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 360
        XCORE_ASSERT(pedestrian != 0);
        cPedAnimData &animData = pedestrian->GetPedAnimData();
        const Attrib::Attribute attribute = animData.GetEntityAnimationData().Get(BlockFieldKey);
        if (attribute.IsValid())
        {
            const Attrib::Definition *definition = animData.GetEntityAnimationClass()->GetDefinition(BlockFieldKey);
#line 370
            XCORE_ASSERT(definition != 0);
            unsigned int index = 0;
            if (definition->IsArray())
            {
                const unsigned int length = attribute.GetLength();
                index = length > 1 ? TheSimulation::Instance().GetRandomValue() % length : 0;
            }
            animData.GetMotionGraphInput().RegisteredClipBlock = &attribute.Get<Anim::tAnimClipBlock>(index);
        }
        else
        {
            animData.GetMotionGraphInput().RegisteredClipBlock = &Anim::tAnimClipBlock::kDefaultClipBlock;
        }
    }
};

/// Registers the transition info (Anim::tAnimTransitionInfo) of the pedestrian's animation attribute
/// "InfoName" with its motion graph input while its state runs (as RegisterClipBlock does for clip
/// blocks); the registration is removed when the state ends.
class RegisterTransitionInfo : public StateGraph::Behaviour
{
    unsigned __int64 BlockFieldKey;

public:
    // 0x83072CB0
    RegisterTransitionInfo(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
#line 401
        XCORE_ASSERT(attr.HasAttribute( "InfoName" ));
        BlockFieldKey = Attrib::StringToKey(attr.GetString("InfoName"));
    }

    // 0x83072DD8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x83072EB0
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 413
        XCORE_ASSERT(pedestrian != 0);
        cPedAnimData &animData = pedestrian->GetPedAnimData();
        const Attrib::Attribute attribute = animData.GetEntityAnimationData().Get(BlockFieldKey);
        if (attribute.IsValid())
        {
            const Attrib::Definition *definition = animData.GetEntityAnimationClass()->GetDefinition(BlockFieldKey);
#line 423
            XCORE_ASSERT(definition != 0);
            unsigned int index = 0;
            if (definition->IsArray())
            {
                const unsigned int length = attribute.GetLength();
                index = length > 1 ? TheSimulation::Instance().GetRandomValue() % length : 0;
            }
            animData.GetMotionGraphInput().RegisteredTransitionInfo = &attribute.Get<Anim::tAnimTransitionInfo>(index);
        }
        else
        {
            animData.GetMotionGraphInput().RegisteredTransitionInfo = &Anim::tAnimTransitionInfo::kDefaultInfoBlock;
        }
    }

    // 0x83072DE8
    virtual void End(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 445
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->GetPedAnimData().GetMotionGraphInput().RegisteredTransitionInfo = NULL;
    }
};

/// Tells the pedestrian's AI graph that its major intent is complete.
class MajorIntentComplete : public StateGraph::Behaviour
{
public:
    // 0x83073140
    MajorIntentComplete(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83073190
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x830731A0
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 472
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->GetPedAnimData().GetAIGraphInput().MajorIntentComplete = true;
    }
};

/// Tells the pedestrian's AI graph that the current intent stage is complete: the next stage, or with
/// "decrement" the previous one.
class IntentStageComplete : public StateGraph::Behaviour
{
    bool mDecrement;

public:
    // 0x830732F8
    IntentStageComplete(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mDecrement(attr.GetBool("decrement", false))
    {
    }

    // 0x83073388
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x83073398
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 499
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->GetPedAnimData().GetAIGraphInput().IntentStageComplete =
            mDecrement ? tPedAIGraphInput::eIntentStageComplete_Decrement : tPedAIGraphInput::eIntentStageComplete_Increment;
    }
};

/// Tells the pedestrian that its locomotion turn is complete.
class LocomotionTurnComplete : public StateGraph::Behaviour
{
public:
    // 0x83073510
    LocomotionTurnComplete(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83073560
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x83073570
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 534
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->CompleteLocomotionTurn();
    }
};

/// Tells the pedestrian that a locomotion transition starts.
class LocomotionTransitionStart : public StateGraph::Behaviour
{
public:
    // 0x830736C0
    LocomotionTransitionStart(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83073710
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x83073720
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 558
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->StartLocomotionTransition();
    }
};

/// Tells the pedestrian that its locomotion transition is complete.
class LocomotionTransitionComplete : public StateGraph::Behaviour
{
public:
    // 0x83073870
    LocomotionTransitionComplete(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x830738C0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x830738D0
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *pedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 582
        XCORE_ASSERT(pedestrian != 0);
        pedestrian->CompleteLocomotionTransition();
    }
};

/// How long after a branch point (seconds) an animation may still branch.
static cVarFloatRef kBranchWindow("Animation", "kBranchWindow", "Branch Frame Window", 0.05f, 0.01f, 0.1f, NULL);

/// Condition: the base animation is in the branch window of the tAnimBranchInfo "BranchAnimInfo" of the
/// current animation: kBranchWindow after its branch point, or for a start/end branch near the start or
/// the end (or once the animation has expired or looped). Never during a transition.
class InBranchWindow : public StateGraph::Condition
{
    char BranchAnimName[37];

public:
    // 0x83073A20
    InBranchWindow(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
        strcpy(BranchAnimName, attr.GetString("BranchAnimInfo"));
    }

    // 0x83073C08
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        bool inWindow = false;
        const Anim::IAnimInfo *animInfo;
        if (context.GetEntity()->QueryInterface(&animInfo))
        {
            const Anim::IAnimatable *animatable;
            if (context.GetEntity()->QueryInterface(&animatable))
            {
                const Anim::tAnimBranchInfo &branchInfo = animInfo->GetAnimInfo<Anim::tAnimBranchInfo>(BranchAnimName);
                if (!animatable->Transitioning())
                {
                    const float time = animatable->GetBaseAnim()->GetTime();
                    switch (branchInfo.Type)
                    {
                    case Anim::eBranchType_StartEnd:
                    {
                        // Near the start, near the end, or once the animation has expired or looped.
                        const Anim::AnimTree::AnimProperty *animProperty = animatable->GetAnimProp();
                        if (time <= kBranchWindow || animProperty->mTimeToExpireOrLoop <= kBranchWindow || animProperty->mHasExpiredOrLooped)
                            inWindow = true;
                        break;
                    }
                    case Anim::eBracnhType_BranchPoint:
                        if (time >= branchInfo.BranchTime && time <= kBranchWindow + branchInfo.BranchTime)
                            inWindow = true;
                        break;
                    }
                }
            }
        }
        return inWindow;
    }
};

/// Condition: the base animation is in the window of the tAnimTransitionInfo "TransitionInfo" of the
/// current animation: from its BranchWindow time to kBranchWindow after it. Never during a transition.
class InTransitionInfoWindow : public StateGraph::Condition
{
    char TransitionInfoName[37];

public:
    // 0x83073E50
    InTransitionInfoWindow(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
        strcpy(TransitionInfoName, attr.GetString("TransitionInfo"));
    }

    // 0x83073FD8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        bool inWindow = false;
        const Anim::IAnimInfo *animInfo;
        if (context.GetEntity()->QueryInterface(&animInfo))
        {
            const Anim::IAnimatable *animatable;
            if (context.GetEntity()->QueryInterface(&animatable))
            {
                const Anim::tAnimTransitionInfo &transitionInfo = animInfo->GetAnimInfo<Anim::tAnimTransitionInfo>(TransitionInfoName);
                if (!animatable->Transitioning())
                {
                    const float time = animatable->GetBaseAnim()->GetTime();
                    if (time >= transitionInfo.BranchWindow && time <= kBranchWindow + transitionInfo.BranchWindow)
                        inWindow = true;
                }
            }
        }
        return inWindow;
    }
};

/// Transition hook into the base locomotion state timed by the tAnimTransitionInfo "TransitionInfo" of the
/// current animation: the next animation blends in over its TransitionBlendTime and starts at its
/// TargetOffsetTime.
class ToTransitionInfoBaseLocomotionState : public StateGraph::TransitionHook
{
    char TransitionInfoName[37];

public:
    // 0x83074190
    ToTransitionInfoBaseLocomotionState(StateGraph::Transition *parent, IAttributeMap &attr)
        : StateGraph::TransitionHook(parent, attr)
    {
        strcpy(TransitionInfoName, attr.GetString("TransitionInfo"));
    }

    // 0x830742B8
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Anim::IAnimInfo *animInfo;
        if (context.GetEntity()->QueryInterface(&animInfo))
        {
            IMotionGraph *motionGraph;
            if (context.GetEntity()->QueryInterface(&motionGraph))
            {
                const Anim::tAnimTransitionInfo &transitionInfo = animInfo->GetAnimInfo<Anim::tAnimTransitionInfo>(TransitionInfoName);
                const Anim::TransitionParams transitionParams(Anim::TRANS_TYPE_BLEND, transitionInfo.TransitionBlendTime);
                motionGraph->NextAnimTransOveride(transitionParams);
                animInfo->SetAnimFrameOffset(transitionInfo.TargetOffsetTime);
            }
        }
    }
};

/// Transition hook into the base locomotion state at frame offset "frameOffset" (or the number tag
/// "frameOffsetTag"); the entity must be a pedestrian.
class ToBaseLocomotionState : public StateGraph::TransitionHook
{
    char FrameOffsetTag[37];
    float FrameOffset;

public:
    // 0x83074448
    ToBaseLocomotionState(StateGraph::Transition *parent, IAttributeMap &attr)
        : StateGraph::TransitionHook(parent, attr)
    {
        if (attr.HasAttribute("frameOffset"))
            FrameOffset = attr.GetFloat("frameOffset");
        FrameOffsetTag[0] = 0;
        if (attr.HasAttribute("frameOffsetTag"))
            strcpy(FrameOffsetTag, attr.GetString("frameOffsetTag"));
    }

    // 0x830745B0
    virtual void OnTransition(StateGraph::Context &context) const
    {
        ILivingEntity *livingEntity = static_cast<ILivingEntity *>(context.GetEntity());
#line 746
        XCORE_ASSERT(livingEntity->GetID().Type == Sk8::LivingWorld::eBaseEntityType_PEDESTRIANTYPE);
        Pedestrian *pedestrian = static_cast<Pedestrian *>(livingEntity);
        pedestrian->GetPedAnimData().GetMotionGraphInput().AnimFrameOffset =
            BehaviourHelpers::ResolveAnimNumberTagOverride(context, FrameOffset, FrameOffsetTag);
    }
};

/// Animation viewer: restarts the viewer timer with "time" seconds when its state begins.
class ViewerWaitFor : public StateGraph::Behaviour
{
    float TimerCount;

public:
    // 0x830746C8
    ViewerWaitFor(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
#line 772
        XCORE_ASSERT(attr.HasAttribute( "time" ));
        TimerCount = attr.GetFloat("time", 1.0f);
    }

    // 0x83074790
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x830747A0
    virtual void Begin(StateGraph::Context &context) const
    {
        TheSimulation::Get().GetLivingWorldManager().GetLivingWorldAnimViewer().ResetViewerTimer(TimerCount);
    }
};

/// Animation viewer: restarts the current sequence when its state begins.
class ViewerResetSequence : public StateGraph::Behaviour
{
public:
    // 0x830748D8
    ViewerResetSequence(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83074928
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x83074938
    virtual void Begin(StateGraph::Context &context) const
    {
        TheSimulation::Get().GetLivingWorldManager().GetLivingWorldAnimViewer().ResetCurrentSequence();
    }
};

/// Condition: the animation viewer's timer has expired.
class ViewerTimerExpire : public StateGraph::Condition
{
public:
    // 0x83074A88
    ViewerTimerExpire(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
        : StateGraph::Condition(parent, attr)
    {
    }

    // 0x83074AD8
    virtual bool ActivationFunc(const StateGraph::Context &context) const
    {
        return TheSimulation::Get().GetLivingWorldManager().GetLivingWorldAnimViewer().HasViewerTimerExpired();
    }
};

/// The factories the classes register with.
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;
typedef StateGraph::Factory<StateGraph::TransitionHook, StateGraph::Transition> tTransitionHookFactory;
typedef SingletonHolder<tTransitionHookFactory, DynamicMemorySingletonTypeTraits<tTransitionHookFactory> > tTransitionHookFactorySingleton;

// Registration with the factories: 0x841F06F0 ... 0x841F0BA0, dynamic initializers in this order.
#line 839
static bool RegisteredViewerWaitFor = tBehaviourFactorySingleton::Instance().RegisterNewClass<ViewerWaitFor>("ViewerWaitFor");
static bool RegisteredViewerResetSequence = tBehaviourFactorySingleton::Instance().RegisterNewClass<ViewerResetSequence>("ViewerResetSequence");
static bool RegisteredViewerTimerExpire = tConditionFactorySingleton::Instance().RegisterNewClass<ViewerTimerExpire>("ViewerTimerExpire");


static bool RegisteredPlayRemappedAnimation = tBehaviourFactorySingleton::Instance().RegisterNewClass<PlayRemappedAnimation>("PlayRemappedAnimation");
static bool RegisteredMirrorBlock = tBehaviourFactorySingleton::Instance().RegisterNewClass<MirrorBlock>("MirrorBlock");
static bool RegisteredRegisterClipBlock = tBehaviourFactorySingleton::Instance().RegisterNewClass<RegisterClipBlock>("RegisterClipBlock");
static bool RegisteredRegisterTransitionInfo = tBehaviourFactorySingleton::Instance().RegisterNewClass<RegisterTransitionInfo>("RegisterTransitionInfo");
static bool RegisteredMajorIntentComplete = tBehaviourFactorySingleton::Instance().RegisterNewClass<MajorIntentComplete>("MajorIntentComplete");
static bool RegisteredIntentStageComplete = tBehaviourFactorySingleton::Instance().RegisterNewClass<IntentStageComplete>("IntentStageComplete");
static bool RegisteredLocomotionTurnComplete = tBehaviourFactorySingleton::Instance().RegisterNewClass<LocomotionTurnComplete>("LocomotionTurnComplete");
static bool RegisteredLocomotionTransitionStart = tBehaviourFactorySingleton::Instance().RegisterNewClass<LocomotionTransitionStart>("LocomotionTransitionStart");
static bool RegisteredLocomotionTransitionComplete = tBehaviourFactorySingleton::Instance().RegisterNewClass<LocomotionTransitionComplete>("LocomotionTransitionComplete");
static bool RegisteredToBaseLocomotionState = tTransitionHookFactorySingleton::Instance().RegisterNewClass<ToBaseLocomotionState>("ToBaseLocomotionState");
static bool RegisteredToTransitionInfoBaseLocomotionState = tTransitionHookFactorySingleton::Instance().RegisterNewClass<ToTransitionInfoBaseLocomotionState>("ToTransitionInfoBaseLocomotionState");
static bool RegisteredInBranchWindow = tConditionFactorySingleton::Instance().RegisterNewClass<InBranchWindow>("InBranchWindow");
static bool RegisteredInTransitionInfoWindow = tConditionFactorySingleton::Instance().RegisterNewClass<InTransitionInfoWindow>("InTransitionInfoWindow");

} // namespace Behaviours
} // namespace Sk8
