// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AnimOutPhysInAtts, the animation attributes the skater's animation output passes to physics.

#ifndef ENTITY_ANIMOUTPHYSINATTS_H
#define ENTITY_ANIMOUTPHYSINATTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "rw/math/vpu/matrix44affine.h"
#include "anim/animtree/attribute.h"
#include "EASTL/internal/fixed_pool.h"
#include "xcore/containers/xcontainer_common.h"

namespace Sk8 {
namespace Skater {

/// Up to 30 animation attributes handed from the skater's animation output to physics: the animation
/// tree's attributes and the motion graph's attributes (MgAttributes) appended together.
class AnimOutPhysInAtts : public xcore::xfixed_vector<Anim::AnimTree::Attribute,30,2,1,0>
{
public:
    /**
      \brief Appends copies of the attributes of src.
      \param src  The animation tree attributes.
    */
    // 0x82A5B688
    void AddAttrs(const Anim::AnimTree::Attributes &src)
    {
        const Anim::AnimTree::Attributes::const_iterator itEnd = src.end();

        for (Anim::AnimTree::Attributes::const_iterator it = src.begin(); it != itEnd; ++it)
        {
            push_back(*it);
        }
    }

    /**
      \brief Appends the motion graph attributes of src as float attributes (name and value).
      \param src  The motion graph attributes.
    */
    // 0x82A5B760
    void AddAttrs(const MgAttributes &src)
    {
        const MgAttributes::const_iterator itEnd = src.end();

        for (MgAttributes::const_iterator it = src.begin(); it != itEnd; ++it)
        {
            push_back(Anim::AnimTree::Attribute(it->mName, it->mVal));
        }
    }
};

} // namespace Skater
} // namespace Sk8

#endif // ENTITY_ANIMOUTPHYSINATTS_H
