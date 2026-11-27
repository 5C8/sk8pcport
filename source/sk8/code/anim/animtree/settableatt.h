// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SettableAtt, a named float attribute value that game code sets on an Animatable's animation tree.

#ifndef ANIM_ANIMTREE_SETTABLEATT_H
#define ANIM_ANIMTREE_SETTABLEATT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribute.h"
#include "rw/math/fpu/scalar.h"
#include "xcore/containers/xfixed_vector.h"

namespace Anim {
namespace AnimTree {

/// A float attribute set from game code (Animatable::AddSettableAtt), with whether the value is normalized;
/// HasSimilarValue tells whether setting a new value would change it.
struct SettableAtt
{
    Attribute mAttr;
    unsigned int mIsNorm : 1;
    static const float kSimilarThresh;

    // 0x82851288
    SettableAtt(const Util::FastString<30> &name, float val, bool isNorm)
    : mAttr(name, val),
      mIsNorm(isNorm)
    {
    }

    SettableAtt(const Attribute &, bool);

    SettableAtt();

    /**
      \brief Whether val (with the same normalization) is within kSimilarThresh of the attribute's value.
    */
    // 0x828440A8
    bool HasSimilarValue(float val, bool isNorm) const
    {
        return mIsNorm == isNorm && rw::math::fpu::Abs(mAttr.AsReal() - val) < kSimilarThresh;
    }
};

} // namespace AnimTree
} // namespace Anim

namespace Anim {
namespace AnimTree {

/// The attributes set on an animation tree node (up to 30, e.g. PhaseBlend::SetAttributes).
class SettableAtts : public xcore::xfixed_vector<SettableAtt,30,2,1,0>
{
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_SETTABLEATT_H
