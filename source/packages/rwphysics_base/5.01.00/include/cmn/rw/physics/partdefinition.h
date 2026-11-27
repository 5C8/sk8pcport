// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The part definition: the collision volume, inertia, material and body transform used to
/// initialize a part. The #line directive gives the assert the line number the binary passes.

#ifndef RW_PHYSICS_PARTDEFINITION_H
#define RW_PHYSICS_PARTDEFINITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "inertia.h"
#include "material.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw { namespace core { namespace arena { class ArenaIterator; struct SizeAndAlignment; } } }

/// Alignment of a part definition (it holds vectors).
#define RWPPARTDEFINITIONALIGNMENT 16

namespace rw {
namespace collision {

class Volume;

} // namespace collision

namespace physics {

/// A definition used to initialize parts: the collision volume (the shape of the part), the
/// inertia and material its rigid body gets, the optional inverse of the body transform relative to
/// the volume frame, and whether the body starts static. Assembly definitions hold arrays of them.
class PartDefinition
{
protected:
    rw::collision::Volume *m_volume;
    Inertia m_inertia;
    rw::math::vpu::Matrix44Affine m_inverseBodyLTM;
    Material m_material;
    unsigned int m_hasInverseBodyLTM;
    unsigned int m_isStaticBody;

public:
    PartDefinition(rw::collision::Volume *vol = NULL);

    /**
      \brief Gets the resource requirements of a part definition.
    */
    // 0x8342EEF8
    static rw::ResourceDescriptor GetResourceDescriptor()
    {
        return rw::ResourceDescriptor(sizeof(PartDefinition), RWPPARTDEFINITIONALIGNMENT);
    }

    static PartDefinition *Initialize(const rw::Resource &resource, rw::collision::Volume *volume);

    void Release();

    /**
      \brief Sets the collision volume of the part definition.
      \param vol  The volume; must not be NULL.
    */
    // 0x82A5FA80
    void SetVolume(rw::collision::Volume *vol)
    {
#line 121
        rwASSERT(vol);
        m_volume = vol;
    }

    // 0x82A5FB28
    const rw::collision::Volume *GetVolume() const
    {
        return m_volume;
    }

    // 0x82B54518
    rw::collision::Volume *GetVolume()
    {
        return m_volume;
    }

    // 0x83439BA0
    const rw::physics::Inertia &Inertia() const
    {
        return m_inertia;
    }

    // 0x82D07A60
    rw::physics::Inertia &Inertia()
    {
        return m_inertia;
    }

    // 0x83439BA8
    const rw::physics::Material &Material() const
    {
        return m_material;
    }

    // 0x82AC9900
    rw::physics::Material &Material()
    {
        return m_material;
    }

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    /**
      \brief Gets the inverse body transform.
      \return The transform, or NULL if the part definition has none.
    */
    // 0x83439BB0
    const rw::math::vpu::Matrix44Affine *GetInverseBodyLTM() const
    {
        return m_hasInverseBodyLTM ? &m_inverseBodyLTM : NULL;
    }

    /**
      \brief Sets or clears the inverse body transform.
      \param inverseBodyLTM  The transform to copy, or NULL for none.
    */
    // 0x82D70568
    void SetInverseBodyLTM(const rw::math::vpu::Matrix44Affine *inverseBodyLTM)
    {
        m_hasInverseBodyLTM = (inverseBodyLTM != NULL);
        if (m_hasInverseBodyLTM)
        {
            m_inverseBodyLTM = *inverseBodyLTM;
        }
    }

    // 0x83439BC8
    unsigned int IsStaticBody() const
    {
        return m_isStaticBody;
    }

    void SetStaticBody(unsigned int);
};

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_PARTDEFINITION_H
