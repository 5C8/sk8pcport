// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhaseBlend, the animation tree node that blends two children kept at the same phase.

#ifndef ANIM_ANIMTREE_PHASEBLEND_H
#define ANIM_ANIMTREE_PHASEBLEND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "anim/shared/animformats.h"
#include "EASTL/fixed_vector.h"
#include "scaffold/core/math/math.h"
#include "xcore/impl/assert.h"

#include <float.h>

namespace Anim {
namespace AnimTree {

class AnimProperty;
class Attribute;
class Attributes;
class BlendPoseBuffer;
struct tAnimationEvalParams;

} // namespace AnimTree

struct PhaseBlendData;
class cAnimDebugDumper;

namespace AnimTree {

/// Blends two child animations of different lengths by an attribute-driven coefficient, keeping
/// them at the same phase (fraction of their length) so cycles such as pushes stay in step.
class PhaseBlend : public Animation
{
public:
    /// A child animation and the attribute value it sits at.
    struct ValuePointer
    {
        float _Value;
        Animation *_Animation;

        // 0x8283D950
        ValuePointer(float Value, Animation *animation)
        : _Value(Value),
          _Animation(animation)
        {
        }

        bool operator<(float) const;

        // 0x8283D960
        bool operator<(const PhaseBlend::ValuePointer &rhs) const
        {
            return _Value < rhs._Value;
        }
    };

    typedef eastl::fixed_vector<PhaseBlend::ValuePointer,5,1,eastl::allocator> PhaseChildren;
private:
    const Anim::PhaseBlendData *mBlendHeader;
    Util::FastString<30> mAttributeName;
    float mBlendCoef;
    float mLastAttVal;
    float mTime;
    float mLength;
    float mCurrBlendCullThresh;
    Animation *mChild1;
    Animation *mChild2;
    unsigned int mLastAttIsNorm : 1;
    eastl::fixed_vector<PhaseBlend::ValuePointer,5,1,eastl::allocator> mChildren;

public:
    // 0x828515E8
    PhaseBlend()
    : mBlendHeader(NULL),
      mBlendCoef(0.0f),
      mLastAttVal(FLT_MAX),
      mTime(0.0f),
      mLength(0.0f),
      mCurrBlendCullThresh(0.0f),
      mChild1(NULL),
      mChild2(NULL)
    {
        mLastAttIsNorm = true;
    }

    // 0x82851AC8
    virtual ~PhaseBlend()
    {
    }

    /**
      \brief Sets the blend's data: the attribute that drives the blend coefficient.
    */
    // 0x82851BF0
    void Init(const Anim::PhaseBlendData *blendHeader)
    {
        mBlendHeader = blendHeader;
        mAttributeName = blendHeader->mBlendAttributeName;
        mBlendCoef = 0.0f;
    }

    /**
      \brief Adds a child animation; the first two are the ones blended.
    */
    // 0x8285A2E8 (#line: the assert reports line 131, as in the binary)
    void AddChild(Animation *child)
    {
#line 131
        XCORE_ASSERT_MSG(mChildren.size() < 5, "Too many children to a phaseblend node");
        mChildren.push_back(ValuePointer(0.0f, child));

        // The first two children are the ones blended.
        if (mChildren.size() == 1)
        {
            mChild1 = child;
        }
        else if (mChildren.size() == 2)
        {
            mChild2 = child;
        }
    }

    virtual void AddTime(float dt, AnimProperty *AnimProp);

    virtual void Eval(const tAnimationEvalParams &params, bool doEval);

    virtual void EvalBlendPose(BlendPoseBuffer &buffer);

    // 0x828516C0 (#line: the assert reports line 157, as in the binary)
    virtual float GetLength() const
    {
#line 157
        XCORE_ASSERT_MSG(mChild1 != NULL && mChild2 != NULL, "PhaseBlend::GetLength - No children selected");
        return mLength;
    }

    // 0x82851750 (#line: the assert reports line 164, as in the binary)
    virtual float GetTime() const
    {
#line 164
        XCORE_ASSERT_MSG(mChild1 != NULL && mChild2 != NULL, "PhaseBlend::GetTime - No children selected");
        return mTime;
    }

    /**
      \brief Moves both children to the same phase (fraction of their length) as time is of the
             blend's length.
    */
    // 0x828517E0 (#line: the asserts report lines 171 and 172, as in the binary)
    virtual void SetTime(float time)
    {
#line 171
        XCORE_ASSERT(time >= 0.0f);
        XCORE_ASSERT_MSG(GetLength() != 0.0f, "PhaseBlend::SetTime - Division by 0. Most likely this blend has not been set");

        float phase = time / GetLength();
        mChild1->SetTime(mChild1->GetLength() * phase);
        mChild2->SetTime(mChild2->GetLength() * phase);
        mTime = time;
    }

    /**
      \brief Sets the speed of every child; the blend's length follows the children's and the
             current phase is kept.
    */
    // 0x82851940 (#line: the assert reports line 184, as in the binary)
    virtual void SetSpeed(float speed)
    {
#line 184
        XCORE_ASSERT(speed > 0.0f);

        float length = GetLength();
        // The current phase; a blend without length is at its start.
        float phase = GetTime() / Math::Fsel(-length, 1.0f, length);

        for (PhaseChildren::iterator child = mChildren.begin(), childEnd = mChildren.end(); child != childEnd; ++child)
        {
            child->_Animation->SetSpeed(speed);
        }

        // The blend lasts as long as its children weighted by the blend coefficient.
        mLength = mChild1->GetLength() * (1.0f - mBlendCoef) + mChild2->GetLength() * mBlendCoef;
        SetTime(GetLength() * phase);
    }

    virtual void GetAttributes(Attributes &attributes, unsigned char f) const;

    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char a3) const;

    virtual bool SetAttributes(const SettableAtts &atts);

    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const;
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_PHASEBLEND_H
