// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skater motion graph transition hooks: grab slides, next animation transition overrides, the mongo
/// push anticipation channel and a debug hook.

#include "debug/debugoverlay.h"
#include "entity/imotiongraph.h"
#include "entity/iskatermotiongraph.h"
#include "interfaces/ianimatable.h"
#include "interfaces/ichannelanimatable.h"
#include "rw/core/stdc/string.h"
#include "scaffold/util/singletonholder.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/statetransition.h"
#include "state/statetransitionhook.h"
namespace Sk8 {
namespace Behaviours {
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
/// Debug transition hook: draws "Running MyHook" on the debug overlay.
class MyHook : public StateGraph::TransitionHook
{
public:
    // 0x8306BAA0
    MyHook(StateGraph::Transition *parent, IAttributeMap &attr)
        : StateGraph::TransitionHook(parent, attr)
    {
    }
    // 0x8306BB40
    virtual void OnTransition(StateGraph::Context &context) const
    {
        TheDebugOverlay::Get().DrawText2DOutlined(600, 500, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "Running MyHook");
    }
};

/// Transition hook into a grab slide: marks the slide on the side "right" gives (swapped when the slide
/// began riding fakie) as a grab slide.
class GrabSlide : public StateGraph::TransitionHook
{
    const bool mRight;

public:
    // 0x8306BC90
    GrabSlide(StateGraph::Transition *parent, IAttributeMap &attr)
        : StateGraph::TransitionHook(parent, attr), mRight(attr.GetBool("right", true))
    {
    }
    // 0x8306BD50
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
        if (context.GetEntity()->QueryInterface(&skaterMotionGraph))
        {
            Sk8::Skater::SlidingState &slidingState = skaterMotionGraph->GetSlidingStateWrite();
            bool right = mRight;
            if (slidingState.mFromFakie)
                right = !right;
            if (right)
                slidingState.mRightSlideState.mGrabSlide = 1;
            else
                slidingState.mLeftSlideState.mGrabSlide = 1;
        }
    }
};

/// Transition hook that overrides the transition into the motion graph's next animation: "transType"
/// (play, sequence, channelblend; default blend), "time", "blendWithCurrentFrame", "transitionUnder",
/// "useChannelFromWeights".
class OverideNextAnimTransitionHook : public StateGraph::TransitionHook
{
    Anim::TransitionParams mTransitionParams;

public:
    // 0x8306BEB8
    OverideNextAnimTransitionHook(StateGraph::Transition *parent, IAttributeMap &attr)
        : StateGraph::TransitionHook(parent, attr)
    {
        mTransitionParams.mTransType = Anim::TRANS_TYPE_BLEND;
        if (attr.HasAttribute("transType"))
        {
            const char *transType = attr.GetString("transType");
            if (rw::core::stdc::StringCompare(transType, "play") == 0)
                mTransitionParams.mTransType = Anim::TRANS_TYPE_PLAY;
            else if (rw::core::stdc::StringCompare(transType, "sequence") == 0)
                mTransitionParams.mTransType = Anim::TRANS_TYPE_SEQUENCE;
            else if (rw::core::stdc::StringCompare(transType, "channelblend") == 0)
                mTransitionParams.mTransType = Anim::TRANS_TYPE_CHANNELBLEND;
        }
        mTransitionParams.mBlendLength = attr.GetFloat("time", 0.2f);
        mTransitionParams.mBlendWithCurrentFrame = attr.GetBool("blendWithCurrentFrame", false);
        mTransitionParams.mTransPlacement = attr.GetBool("transitionUnder", false) ? Anim::UNDER : Anim::OVER;
        mTransitionParams.mUseChannelFromWeights = attr.GetBool("useChannelFromWeights", false);
    }
    // 0x8306C140
    virtual void OnTransition(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
            motionGraph->NextAnimTransOveride(mTransitionParams);
    }
};

/// Transition hook from a mongo push to its anticipation: starts the animation "anim" on the channel of
/// the same name.
class MongoPushToAntic : public StateGraph::TransitionHook
{
    const Util::FastString<36> mChannelName;

public:
    // 0x8306C240
    MongoPushToAntic(StateGraph::Transition *parent, IAttributeMap &attr)
        : StateGraph::TransitionHook(parent, attr), mChannelName(attr.GetString("anim"))
    {
#line 113
        XCORE_ASSERT(attr.HasAttribute("anim"));
    }
    // 0x8306CE08
    virtual void OnTransition(StateGraph::Context &context) const
    {
        Anim::IChannelAnimatable *channelAnimatable;
        if (context.GetEntity()->QueryInterface(&channelAnimatable))
        {
            Anim::tChannelParams channelParams;
            channelParams.blendInLength = 0.1f;
            channelParams.blendOutLength = 0.07f;
            channelAnimatable->NewChannel(mChannelName, mChannelName, channelParams);
        }
    }
};

/// The factory the transition hooks register with.
typedef StateGraph::Factory<StateGraph::TransitionHook, StateGraph::Transition> tTransitionHookFactory;
typedef SingletonHolder<tTransitionHookFactory, DynamicMemorySingletonTypeTraits<tTransitionHookFactory> > tTransitionHookFactorySingleton;

// Registration with the transition hook factory: 0x841F04D8 ... 0x841F05C8, dynamic initializers in this order.
static bool RegisteredMyHook = tTransitionHookFactorySingleton::Instance().RegisterNewClass<MyHook>("MyHook");
static bool RegisteredGrabSlide = tTransitionHookFactorySingleton::Instance().RegisterNewClass<GrabSlide>("GrabSlide");
static bool RegisteredOverideNextAnimTransitionHook = tTransitionHookFactorySingleton::Instance().RegisterNewClass<OverideNextAnimTransitionHook>("OverideNextAnimTransitionHook");
static bool RegisteredMongoPushToAntic = tTransitionHookFactorySingleton::Instance().RegisterNewClass<MongoPushToAntic>("MongoPushToAntic");

} // namespace Behaviours
} // namespace Sk8
