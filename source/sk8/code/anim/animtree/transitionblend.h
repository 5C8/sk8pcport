// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TransitionBlend, the animation tree transition that cross-fades from one animation to another over a set time.

#ifndef ANIM_ANIMTREE_TRANSITIONBLEND_H
#define ANIM_ANIMTREE_TRANSITIONBLEND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "blendposebuffer.h"
#include "transition.h"
#include "animproperty.h"
#include "animationevalparams.h"
#include "animcmd/animcommandsystem.h"
#include "rw/math/vpu/scalar.h"
#include "scaffold/core/math/interpolators.h"
#include "xcore/impl/assert.h"

namespace Anim {
namespace AnimTree {

class AnimProperty;
class Animation;
struct tAnimationEvalParams;

} // namespace AnimTree

class cAnimDebugDumper;

namespace AnimTree {

/// Transition that plays both animations and blends from mFromAnim to mToAnim over mTransitionLength seconds
/// (smoothstep-shaped unless the transition is very short); as a channel blend it blends per channel through
/// the animation command system's ChannelBlend instead.
class TransitionBlend : public Transition
{
    float mTransitionLength;
    float mTime;
    unsigned int mUseChannelBlend : 1;
    unsigned int mUseFromWeights : 1;
    unsigned int mBlendFromCurrentFrame : 1;

    TransitionBlend(const TransitionBlend &);

public:
    // 0x828439C8
    TransitionBlend()
    : mTransitionLength(0.0f),
      mTime(0.0f),
      mUseChannelBlend(false),
      mUseFromWeights(false),
      mBlendFromCurrentFrame(false)
    {
    }

    // 0x8283D3B8
    virtual ~TransitionBlend()
    {
    }

    /**
      \brief Starts a blend from fromChild to toChild.
      \param toChild                The animation to blend to.
      \param fromChild              The animation to blend from.
      \param time                   The length of the blend in seconds (must be positive).
      \param blendFromCurrentFrame  Hold fromChild on its current frame instead of letting it play on.
    */
    // 0x8283D3D0 (#line: the assert reports line 83, as in the binary)
    void Init(Animation *toChild, Animation *fromChild, float time, bool blendFromCurrentFrame)
    {
        mToAnim = toChild;
        mFromAnim = fromChild;
#line 83
        XCORE_ASSERT_MSG(time > 0.0f, "Transition Blend -- Transition Time <= 0.0 (%f)", time);
        mTransitionLength = time;
        ResetTransitionTime();
        mBlendFromCurrentFrame = blendFromCurrentFrame;
        mUseChannelBlend = false;
        mUseFromWeights = false;
    }

    // 0x82843A88 (#line: the assert reports line 96, as in the binary)
    virtual void AddTime(float dt, AnimProperty *AnimProp)
    {
#line 96
        XCORE_ASSERT_MSG(dt >= 0.0f, "TransitionBlend::AddTime - dt is negative");
        if (!mBlendFromCurrentFrame)
        {
            // The old animation keeps playing; whether it expires does not matter to the blend.
            AnimProperty c2AnimProp;
            mFromAnim->AddTime(dt, &c2AnimProp);
        }
        mToAnim->AddTime(dt, AnimProp);
        mTime += dt;
    }

    // 0x8284AE70 (#line: the assert reports line 121, as in the binary)
    virtual void Eval(const tAnimationEvalParams &params, bool doEval)
    {
        float blend = GetBlend();
        mFromAnim->Eval(params, doEval);
        mToAnim->Eval(params, doEval);

#line 121
        XCORE_ASSERT(mTransitionLength > 0.f);

        // Both children pushed their poses; blend them on the command system.
        if (doEval)
        {
            if (mUseChannelBlend)
                params.ACS->ChannelBlend(blend, mUseFromWeights);
            else
                params.ACS->Blend(blend);
        }
    }

    // 0x82863B10 (#line: the assert reports line 136, as in the binary)
    virtual void EvalBlendPose(BlendPoseBuffer &buffer)
    {
#line 136
        XCORE_ASSERT(mTransitionLength > 0.f);
        float blend = GetBlend();

        if (blend < 1.0f)
        {
            mFromAnim->EvalBlendPose(buffer);
            if (blend > 0.0f)
            {
                // The target's pose goes into the other buffer pool, then is blended into buffer.
                BlendPoseBuffer buffer2(buffer.GetAlternateBufferType());
                mToAnim->EvalBlendPose(buffer2);
                buffer.Blend(buffer2, blend);
            }
        }
        else
        {
            mToAnim->EvalBlendPose(buffer);
        }
    }

    // 0x82843B88
    virtual bool TransitionComplete() const
    {
        return mTime > mTransitionLength;
    }

    // 0x82843BB0
    virtual float GetTransitionLength() const
    {
        return mTransitionLength;
    }

    // 0x82843BC0
    virtual float GetTransitionTime() const
    {
        return mTime;
    }

    /**
      \brief Selects the command system's channel blend for this transition.
      \param useChannelBlend  Blend per channel (AnimCommandSystem::ChannelBlend) instead of the whole pose.
      \param useFromWeights   Take the channel weights from the first operand (the old animation).
    */
    // 0x8283D490
    void SetUseChannelBlend(bool useChannelBlend, bool useFromWeights)
    {
        mUseChannelBlend = useChannelBlend;
        mUseFromWeights = useFromWeights;
    }

    // 0x82843CB8
    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
    {
        float blend = GetBlend();

        if (mUseChannelBlend)
            dumper.DrawText(indentLevel, "ChannelTransitionBlend To: %f", blend);
        else
            dumper.DrawText(indentLevel, "TransitionBlend To: %f", blend);
        mToAnim->DebugDump(indentLevel + 1, dumper);

        if (mUseChannelBlend)
            dumper.DrawText(indentLevel, "ChannelTransitionBlend From: %f", 1.0f - blend);
        else
            dumper.DrawText(indentLevel, "TransitionBlend From: %f", 1.0f - blend);
        mFromAnim->DebugDump(indentLevel + 1, dumper);

        ++dumper.GetSummary().transitionBlends;
        ++dumper.GetSummary().total;
    }

private:
    // 0x82843A00
    virtual void ResetTransitionTime()
    {
        mTime = 0.0f;
    }

    /**
      \brief The weight of mToAnim: the elapsed fraction of the transition, eased with a smoothstep
             unless the transition is shorter than 0.05 seconds.
    */
    // 0x82843C28
    float GetBlend() const
    {
        float blend = rw::math::vpu::Clamp(mTime / mTransitionLength, 0.0f, 1.0f);
        if (mTransitionLength < 0.05f)
            return blend;
        return Math::Smooth(blend);
    }

    TransitionBlend &operator=(const TransitionBlend &);
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_TRANSITIONBLEND_H
