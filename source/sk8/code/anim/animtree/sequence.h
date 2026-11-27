// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sequence, the animation tree transition that plays one animation to its end and then the next.

#ifndef ANIM_ANIMTREE_SEQUENCE_H
#define ANIM_ANIMTREE_SEQUENCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "transition.h"
#include "animproperty.h"
#include "rw/math/vpu/scalar.h"
#include "xcore/impl/assert.h"

namespace Anim {
namespace AnimTree {

class AnimProperty;
class Animation;
class Attribute;
class Attributes;
class BlendPoseBuffer;
struct tAnimationEvalParams;

} // namespace AnimTree

class cAnimDebugDumper;

namespace AnimTree {

/// Transition that plays mFromAnim until it expires or loops, then mToAnim, starting the new animation
/// with the time left over from the old one (no blending).
class Sequence : public Transition
{
    bool mPlayingNewAnim;
    float mTransitionTime;

    Sequence(const Sequence &);

public:
    // 0x82843388
    Sequence()
    : mPlayingNewAnim(false),
      mTransitionTime(0.0f)
    {
    }

    // 0x8283D378
    virtual ~Sequence()
    {
    }

    // 0x8283D390
    void Init(Animation *toChild, Animation *fromChild)
    {
        mToAnim = toChild;
        mFromAnim = fromChild;
        mPlayingNewAnim = false;
        ResetTransitionTime();
    }

    // 0x82843428 (#line: the asserts report lines 83 and 92, as in the binary)
    virtual void AddTime(float dt, AnimProperty *AnimProp)
    {
#line 83
        XCORE_ASSERT_MSG(dt >= 0.0f, "Sequence::AddTime - dt is negative");
        if (!mPlayingNewAnim)
        {
            // The old animation plays until it expires; the time it overran by starts the new one.
            AnimProperty c2AnimProp;
            mFromAnim->AddTime(dt, &c2AnimProp);
            if (c2AnimProp.mHasExpiredOrLooped)
            {
                mPlayingNewAnim = true;
                XCORE_ASSERT(c2AnimProp.mHasExpiredOrLoopedByTime > 0.0f);
                mToAnim->AddTime(c2AnimProp.mHasExpiredOrLoopedByTime, AnimProp);
            }
            else
            {
                // The sequence expires when the new animation has played through after the old one.
                AnimProp->mHasExpiredOrLooped = false;
                AnimProp->mTimeToExpireOrLoop = mToAnim->GetLength() + c2AnimProp.mTimeToExpireOrLoop;
            }
        }
        else
        {
            mToAnim->AddTime(dt, AnimProp);
        }
    }

    // 0x828435A8
    virtual void Eval(const tAnimationEvalParams &params, bool doEval)
    {
        if (!mPlayingNewAnim)
            mFromAnim->Eval(params, doEval);
        else
            mToAnim->Eval(params, doEval);
    }

    // 0x828435F0
    virtual void EvalBlendPose(BlendPoseBuffer &buffer)
    {
        if (!mPlayingNewAnim)
            mFromAnim->EvalBlendPose(buffer);
        else
            mToAnim->EvalBlendPose(buffer);
    }

    // 0x828437F8
    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
    {
        dumper.DrawText(indentLevel, "Sequence To");
        mToAnim->DebugDump(indentLevel + 1, dumper);
        dumper.DrawText(indentLevel, "Sequence From");
        mFromAnim->DebugDump(indentLevel + 1, dumper);
    }

    // 0x82843638
    virtual bool TransitionComplete() const
    {
        return mPlayingNewAnim;
    }

    // 0x82843648
    virtual float GetTransitionLength() const
    {
        return mTransitionTime;
    }

    // 0x82843928
    // mTransitionTime minus the old animation's length and its current time, clamped to [0, mTransitionTime].
    virtual float GetTransitionTime() const
    {
        float transitionTime = mTransitionTime - mFromAnim->GetLength() - mFromAnim->GetTime();
        return rw::math::vpu::Clamp(transitionTime, 0.0f, mTransitionTime);
    }

    // 0x82843658
    virtual void GetAttributes(Attributes &attributes, unsigned char f) const
    {
        if (TransitionComplete())
            mToAnim->GetAttributes(attributes, f);
        else
            mFromAnim->GetAttributes(attributes, f);
    }

    // 0x828436D0
    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char f) const
    {
        if (TransitionComplete())
            return mToAnim->GetAttribute(attName, attribute, f);
        else
            return mFromAnim->GetAttribute(attName, attribute, f);
    }

    // 0x82843758
    // Before the switch both animations get the attributes; the result is the last one's.
    virtual bool SetAttributes(const SettableAtts &atts)
    {
        if (TransitionComplete())
            return mToAnim->SetAttributes(atts);
        mToAnim->SetAttributes(atts);
        return mFromAnim->SetAttributes(atts);
    }

private:
    // 0x828438B8
    // The binary makes both calls (mToAnim read before the first) and keeps neither result:
    // mTransitionTime is not updated.
    virtual void ResetTransitionTime()
    {
        const Animation *toAnim = mToAnim;
        mFromAnim->GetLength();
        toAnim->GetTime();
    }

    Sequence &operator=(const Sequence &);
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_SEQUENCE_H
