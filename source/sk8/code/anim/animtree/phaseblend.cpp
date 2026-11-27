// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::AnimTree::PhaseBlend: time update, evaluation, attributes and debug dump of the blend
/// node that keeps its two children at the same phase.

#include "phaseblend.h"

#include "animationevalparams.h"
#include "animproperty.h"
#include "blendposebuffer.h"
#include "settableatt.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "EASTL/fixed_map.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "anim/animdebugdumper.h"
#include "animcmd/animcommandsystem.h"
#include "EASTL/bonus/sort_extra.h"
#include "scaffold/core/confman/consolevar.h"

#include <utility>

namespace Anim {
namespace AnimTree {

namespace {

enum
{
    /// Attribute status flags that accept an attribute whatever its status (Clip::GetAttributeStatus).
    kAllAttributeStatus = 31
};

} // namespace

/**
  \brief Advances both children by the same fraction of their lengths; the blend's time and the
         expiry times reported by the first child are scaled to the blend's length.
  \param dt        Elapsed time in seconds (not negative).
  \param AnimProp  Receives whether the first child expired or looped, and when.
*/
// 0x8283EFA8
void PhaseBlend::AddTime(float dt, AnimProperty *AnimProp)
{
#line 20
    XCORE_ASSERT_MSG(!(mChild1 == NULL || mChild2 == NULL), "PhaseBlend::AddTime - No children selected");
    XCORE_ASSERT_MSG(dt >= 0.0f, "PhaseBlend::AddTime - dt is negative");

    const float length1 = mChild1->GetLength();
    const float length2 = mChild2->GetLength();
    const float length = GetLength();
#line 28
    XCORE_ASSERT_MSG(length != 0.0f, "PhaseBlend::AddTime - Division by 0");

    const float phaseDt = dt / length;
    AnimProperty c2AnimProp;
    mChild1->AddTime(phaseDt * length1, AnimProp);
    mChild2->AddTime(phaseDt * length2, &c2AnimProp);

    const float invLength1 = 1.0f / length1;
    mTime = mChild1->GetTime() * invLength1 * length;
    AnimProp->mTimeToExpireOrLoop = AnimProp->mTimeToExpireOrLoop * invLength1 * length;
    AnimProp->mHasExpiredOrLoopedByTime = invLength1 * length * AnimProp->mHasExpiredOrLoopedByTime;
#line 41
    XCORE_ASSERT(!AnimProp->mHasExpiredOrLooped && AnimProp->mTimeToExpireOrLoop >= 0.0f || AnimProp->mHasExpiredOrLooped && AnimProp->mHasExpiredOrLoopedByTime >= 0.0f);
}

static cVarBoolRef kEnableStraightLineBlend("Animation", "kEnableStraightLineBlend", "Enable straight linear blend", false, NULL);

/**
  \brief Evaluates the children and blends them (a child whose weight is 0 is not evaluated). The
         blend coefficient is limited to [cull, 1 - cull], rescaled to [0, 1] and eased with a
         cubic curve, except that with kEnableStraightLineBlend children other than the first and
         last of the value range blend linearly.
  \param params  The evaluation parameters (BlendCullThresh is kept for the attributes).
  \param doEval  false skips the evaluation of both children.
*/
// 0x82846898
void PhaseBlend::Eval(const tAnimationEvalParams &params, bool doEval)
{
#line 47
    XCORE_ASSERT_MSG(!(mChild1 == NULL || mChild2 == NULL), "PhaseBlend::Eval - No children selected");

    const float cull = params.BlendCullThresh;
    mCurrBlendCullThresh = cull;
    const float t = (rw::math::fpu::Clamp(mBlendCoef, cull, 1.0f - cull) - cull) / (1.0f - cull * 2.0f);
    const float tSquared = t * t;

    float blendCoef;
    if (t <= 0.5f)
    {
        if (mChildren.begin()->_Animation == mChild1 || !kEnableStraightLineBlend)
            blendCoef = (4.0f - t * 4.0f) * tSquared;
        else
            blendCoef = mBlendCoef;
    }
    else if ((mChildren.end() - 1)->_Animation == mChild2 || !kEnableStraightLineBlend)
    {
        blendCoef = (8.0f - t * 4.0f) * tSquared - t * 4.0f + 1.0f;
    }
    else
    {
        blendCoef = mBlendCoef;
    }

    mChild1->Eval(params, doEval && blendCoef < 1.0f);
    mChild2->Eval(params, doEval && blendCoef > 0.0f);
    if (doEval && blendCoef > 0.0f && blendCoef < 1.0f)
        params.ACS->Blend(blendCoef);
}

static cVarFloatRef kBlendCullThreshPoses("Animation_BlendCullThresh", "kBlendCullThreshPoses", "BlendCullThresh Poses", 0.3f, 0.0, 0.5, NULL);

/**
  \brief Evaluates the children's blend poses and blends them, with the coefficient of Eval for
         the cull threshold kBlendCullThreshPoses (the second child's poses go to a temporary
         buffer, blended by the rescaled coefficient).
  \param buffer  The blend pose buffer.
*/
// 0x82866780
void PhaseBlend::EvalBlendPose(BlendPoseBuffer &buffer)
{
    const float cull = kBlendCullThreshPoses;
    const float t = (rw::math::fpu::Clamp(mBlendCoef, cull, 1.0f - cull) - cull) / (1.0f - cull * 2.0f);
    const float tSquared = t * t;

    float blendCoef;
    if (t <= 0.5f)
    {
        if (mChildren.begin()->_Animation == mChild1 || !kEnableStraightLineBlend)
            blendCoef = (4.0f - t * 4.0f) * tSquared;
        else
            blendCoef = mBlendCoef;
    }
    else if ((mChildren.end() - 1)->_Animation == mChild2 || !kEnableStraightLineBlend)
    {
        blendCoef = (8.0f - t * 4.0f) * tSquared - t * 4.0f + 1.0f;
    }
    else
    {
        blendCoef = mBlendCoef;
    }

    if (blendCoef < 1.0f)
    {
        mChild1->EvalBlendPose(buffer);
        if (mBlendCoef > 0.0f)
        {
            BlendPoseBuffer buffer2(buffer.GetAlternateBufferType());
            mChild2->EvalBlendPose(buffer2);
            buffer.Blend(buffer2, t);
        }
    }
    else
    {
        mChild2->EvalBlendPose(buffer);
    }
}

/**
  \brief Appends the attributes: those of the child that is not culled, or the blend of both
         children's (the second child's taken whatever their status).
  \param attributes  The list to append to.
  \param f           Status flags for the attributes (Clip::GetAttributes).
*/
// 0x82878C38
void PhaseBlend::GetAttributes(Attributes &attributes, unsigned char f) const
{
#line 128
    XCORE_ASSERT_MSG(!(mChild1 == NULL || mChild2 == NULL), "PhaseBlend::GetAttributes - No children selected");

    if (mBlendCoef < mCurrBlendCullThresh)
    {
        mChild1->GetAttributes(attributes, f);
    }
    else if (mBlendCoef > 1.0f - mCurrBlendCullThresh)
    {
        mChild2->GetAttributes(attributes, f);
    }
    else
    {
        Attributes child1Attributes;
        Attributes child2Attributes;
        mChild1->GetAttributes(child1Attributes, f);
        mChild2->GetAttributes(child2Attributes, kAllAttributeStatus);
        attributes.Blend(child1Attributes, child2Attributes, mBlendCoef);
    }
}

/**
  \brief Finds an attribute: that of the child that is not culled, or the blend of both children's.
  \param attName    The attribute name.
  \param attribute  Receives the attribute.
  \param a3         Status flags for the attribute (Clip::GetAttribute).
  \return           Whether it was found (in both children when blended).
*/
// 0x82852258
bool PhaseBlend::GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char a3) const
{
#line 151
    XCORE_ASSERT_MSG(!(mChild1 == NULL || mChild2 == NULL), "PhaseBlend::GetAttribute - No children selected");

    if (mBlendCoef < mCurrBlendCullThresh)
        return mChild1->GetAttribute(attName, attribute, a3);
    if (mBlendCoef > 1.0f - mCurrBlendCullThresh)
        return mChild2->GetAttribute(attName, attribute, a3);

    Attribute attr;
    bool found1 = mChild1->GetAttribute(attName, attribute, a3);
    bool found2 = mChild2->GetAttribute(attName, attr, kAllAttributeStatus);
    if (!found1 || !found2)
        return false;

    attribute.MultBy(1.0f - mBlendCoef);
    attribute.MultAdd(attr, mBlendCoef);
    return true;
}

/**
  \brief Passes the attributes to the children; when one of them changed or the blend attribute
         changed, re-reads each child's value of the blend attribute, re-sorts the children by it
         and picks the two around the blend attribute's value (keeping the phase).
  \param atts  The attributes set this frame.
  \return      Whether anything changed.
*/
// 0x82852460
bool PhaseBlend::SetAttributes(const SettableAtts &atts)
{
#line 179
    XCORE_ASSERT(mChildren.size() >= 2);

    bool childChanged = false;
    for (PhaseChildren::iterator child = mChildren.begin(), childEnd = mChildren.end(); child != childEnd; ++child)
        childChanged = child->_Animation->SetAttributes(atts) || childChanged;

    // The search tests an attribute's name before the end, so it reads the slot at end() too.
    bool attChanged = false;
    const SettableAtts::const_iterator attsEnd = atts.end();
    SettableAtts::const_iterator att;
    for (att = atts.begin(); att->mAttr.GetName() != mAttributeName && att != attsEnd; ++att)
    {
    }
    if (att != attsEnd && !att->HasSimilarValue(mLastAttVal, mLastAttIsNorm))
    {
        attChanged = true;
        mLastAttVal = att->mAttr.AsReal();
        mLastAttIsNorm = att->mIsNorm;
    }

    if (!childChanged && !attChanged)
        return false;

    for (PhaseChildren::iterator child = mChildren.begin(), childEnd = mChildren.end(); child != childEnd; ++child)
    {
        Attribute attribute;
        bool attFound = child->_Animation->GetAttribute(mAttributeName, attribute, 15);
#line 231
        XCORE_ASSERT(attFound);
        child->_Value = attribute.AsReal();
    }
    eastl::bubble_sort(mChildren.begin(), mChildren.end());

    // A normalized value is a fraction of the children's value range.
    float attVal = mLastAttVal;
    if (mLastAttIsNorm)
        attVal = ((mChildren.end() - 1)->_Value - mChildren.begin()->_Value) * mLastAttVal + mChildren.begin()->_Value;

    // The two children around the value: next and the one before it.
    PhaseChildren::iterator next = eastl::lower_bound(mChildren.begin(), mChildren.end(), ValuePointer(attVal, NULL));
    if (next == mChildren.end())
        next = mChildren.end() - 1;
    if (next == mChildren.begin())
        ++next;

    float range = next->_Value - next[-1]._Value;
    if (range == 0.0f)
        range = 1.0f;
    mBlendCoef = rw::math::fpu::Clamp((rw::math::fpu::Clamp(attVal, next[-1]._Value, next->_Value) - next[-1]._Value) / range, 0.0f, 1.0f);

    Animation *child1 = next[-1]._Animation;
    Animation *child2 = next->_Animation;
    const float oldLength = GetLength();
    // The phase of the current time (a blend without length has phase 0: its time must be 0).
    const float phase = GetTime() / (float)__fsel(-oldLength, 1.0f, oldLength);
#line 292
    XCORE_ASSERT(oldLength != 0.0f || GetTime() == 0.0f);
    mChild1 = child1;
    mChild2 = child2;
#line 296
    XCORE_ASSERT(mChild1 != mChild2);
    mLength = mChild1->GetLength() * (1.0f - mBlendCoef) + mChild2->GetLength() * mBlendCoef;
    SetTime(GetLength() * phase);
    return true;
}

/**
  \brief Writes the blend's name, coefficient and times, then its children (only the child that
         is not culled when the blend is culled).
  \param indentLevel  Indentation of the lines.
  \param dumper       The dumper (its dump level selects the output).
*/
// 0x8285EDB0
void PhaseBlend::DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
{
    char blendName[37];
    mBlendHeader->GetName().ToUpperString(blendName);

    const Anim::cAnimDebugDumper::eAnimDebugDumpLevel level = dumper.GetDumpLevel();
    switch (level)
    {
        case Anim::cAnimDebugDumper::eAnimDebugDumpLevel_Full:
        case Anim::cAnimDebugDumper::eAnimDebugDumpLevel_Full_Compact:
            if (mBlendCoef < mCurrBlendCullThresh)
            {
                dumper.DrawText(indentLevel, "Culled PhaseBlend: %s %.4f AppliedBC:%.4f ", blendName, mBlendCoef, mBlendCoef);
                mChild1->DebugDump(indentLevel, dumper);
            }
            else if (mBlendCoef > 1.0f - mCurrBlendCullThresh)
            {
                dumper.DrawText(indentLevel, "Culled PhaseBlend: %s %.4f AppliedBC:%.4f ", blendName, mBlendCoef, mBlendCoef);
                mChild2->DebugDump(indentLevel, dumper);
            }
            else
            {
                if (level == Anim::cAnimDebugDumper::eAnimDebugDumpLevel_Full)
                    dumper.DrawText(indentLevel, "PhaseBlend: %s BlendCoef:%.4f AppliedBC:%.4f Time:%.3f Length:%.3f", blendName, mBlendCoef, mBlendCoef, GetTime(), GetLength());
                else
                    dumper.DrawText(indentLevel, "PhaseBlend: %s %.4f %.2f %.2f", blendName, mBlendCoef, GetTime(), GetLength());
                mChild1->DebugDump(indentLevel + 1, dumper);
                mChild2->DebugDump(indentLevel + 1, dumper);
                ++dumper.GetSummary().phaseBlends;
                ++dumper.GetSummary().total;
            }
            break;

        default:
            dumper.DrawText(indentLevel, "PhaseBlend: %s", blendName);
            break;
    }
}

} // namespace AnimTree
} // namespace Anim
