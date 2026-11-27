// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldAnimViewerTestingEntity: the stand-in entity the living world animation viewer animates.

#ifndef LIVINGWORLD_ANIMVIEWER_LIVINGWORLDANIMVIEWERTESTENTITY_H
#define LIVINGWORLD_ANIMVIEWER_LIVINGWORLDANIMVIEWERTESTENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "entity/Entity.h"
#include "generated/attribsys/classes/livingworld_entity_animation.h"
#include "interfaces/ianiminfo.h"
#include "interfaces/ianimremap.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"

namespace Sk8 {
namespace LivingWorld {

/// The animation viewer's test entity: an entity at the origin with the identity transform whose animation
/// info (IAnimInfo, IAnimRemap) comes from a livingworld_entity_animation collection the viewer can change.
class cLivingWorldAnimViewerTestingEntity : public Sk8::Entity, public Anim::IAnimInfo, public Anim::IAnimRemap
{
public:
    Attrib::Gen::livingworld_entity_animation EntityAnimInfo;

    cLivingWorldAnimViewerTestingEntity(const Attrib::RefSpec &animInfo);

    virtual ~cLivingWorldAnimViewerTestingEntity();

    void ChangeAnimInfo(const Attrib::RefSpec &animInfo);

    virtual void RemapAnim(const char *originalAnimName, Util::FastString<36> &remappedAnim);

    // 0x82AD7CF0
    virtual void SetAnimFrameOffset(float frameOffset)
    {
    }

    virtual Attrib::Attribute GetAnimInfoAttribute(unsigned __int64 key) const;

    // 0x82AD7CF8
    virtual void Reload()
    {
    }

    // 0x82AD7D00
    virtual rw::math::vpu::Vector3 GetPosition() const
    {
        return rw::math::vpu::GetVector3_Zero();
    }

    // 0x82AD7D10
    virtual rw::math::vpu::Matrix44Affine GetTransform() const
    {
        return rw::math::vpu::GetMatrix44Affine_Identity();
    }

    // 0x82AD7D70
    virtual void SetPosition(const rw::math::vpu::Vector3 &pos)
    {
    }

    // 0x82AD7D78
    virtual void SetTransform(const rw::math::vpu::Matrix44Affine &transform)
    {
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_ANIMVIEWER_LIVINGWORLDANIMVIEWERTESTENTITY_H
