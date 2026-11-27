// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The physics material: static and dynamic friction and restitution of a part, and how two
/// materials combine at a contact. The #line directives give the asserts the line numbers the
/// binary passes.

#ifndef RW_PHYSICS_MATERIAL_H
#define RW_PHYSICS_MATERIAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace physics {

/// The surface properties of a part: static friction (m_mus), dynamic friction (m_mud, at most the
/// static one) and restitution (m_res, 0 to 1).
class Material
{
    float m_mus;
    float m_mud;
    float m_res;

public:
    /**
      \brief Constructs a material.
      \param staticFric   Static friction coefficient, not negative.
      \param dynamicFric  Dynamic friction coefficient, not negative and at most staticFric.
      \param restitution  Restitution, from 0 to 1.
    */
    // 0x82D077B8
    Material(const float staticFric, const float dynamicFric, const float restitution)
    : m_mus(staticFric),
      m_mud(dynamicFric),
      m_res(restitution)
    {
#line 95
        rwASSERT(m_mus >= 0.0f);
        rwASSERT(m_mud >= 0.0f);
        rwASSERT(m_mus >= m_mud);
        rwASSERT(m_res >= 0.0f && m_res <= 1.0f);
    }

    /**
      \brief Constructs the default material (static friction 0.5, dynamic 0.3, restitution 0.4).
    */
    // 0x82D70530
    Material()
    : m_mus(0.5f),
      m_mud(0.3f),
      m_res(0.4f)
    {
    }

    static rw::ResourceDescriptor GetResourceDescriptor();

    // 0x83439AE8
    void EndianSwap()
    {
    }

    // 0x82D07990
    const float GetStaticFriction() const
    {
        return m_mus;
    }

    // 0x82D079A0
    const float GetDynamicFriction() const
    {
        return m_mud;
    }

    // 0x82D079B0
    const float GetRestitution() const
    {
        return m_res;
    }

    /**
      \brief Sets the friction coefficients.
      \param staticFric   Static friction coefficient, not negative.
      \param dynamicFric  Dynamic friction coefficient, not negative and at most staticFric.
    */
    // 0x82AC9688
    void SetFriction(const float staticFric, const float dynamicFric)
    {
#line 238
        rwASSERT(staticFric >= 0.0f);
        rwASSERT(dynamicFric >= 0.0f);
        rwASSERT(staticFric >= dynamicFric);
        m_mus = staticFric;
        m_mud = dynamicFric;
    }

    /**
      \brief Sets the restitution.
      \param restitution  Restitution, from 0 to 1.
    */
    // 0x82AC97F8
    void SetRestitution(const float restitution)
    {
#line 262
        rwASSERT(restitution >= 0.0f);
        rwASSERT(restitution <= 1.0f);
        m_res = restitution;
    }
};

/**
  \brief Combines the materials of two touching parts: the larger frictions and the smaller
         restitution.
  \param ma  The first material.
  \param mb  The second material.
  \return    The material of the contact.
*/
// 0x82D079C0
inline Material CombineMaterials(const Material &ma, const Material &mb)
{
    return Material(
        (ma.GetStaticFriction() > mb.GetStaticFriction()) ? ma.GetStaticFriction() : mb.GetStaticFriction(),
        (ma.GetDynamicFriction() > mb.GetDynamicFriction()) ? ma.GetDynamicFriction() : mb.GetDynamicFriction(),
        (ma.GetRestitution() < mb.GetRestitution()) ? ma.GetRestitution() : mb.GetRestitution());
}

} // namespace physics
} // namespace rw

#endif // RW_PHYSICS_MATERIAL_H
