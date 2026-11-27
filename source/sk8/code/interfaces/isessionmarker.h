// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::ISessionMarker: the interface of the skater's session marker.

#ifndef INTERFACES_ISESSIONMARKER_H
#define INTERFACES_ISESSIONMARKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "entity/iskatermotiongraph.h"

namespace rw {
namespace math {
namespace vpu {

class Matrix44Affine;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {

/// The session marker interface (SessionMarker): a skater position and foot forward the player sets and later
/// returns to.
class ISessionMarker
{
public:
    // 0x830983C8
    virtual ~ISessionMarker()
    {
    }

    virtual void Update() = 0;

    virtual bool IsSetAllowed() const = 0;

    virtual bool IsUseAllowed() const = 0;

    virtual bool IsSessionMarkerValid() const = 0;

    virtual bool SetSessionMarker(const rw::math::vpu::Matrix44Affine &, Skater::FootForward, bool) = 0;

    virtual bool GetSessionMarker(rw::math::vpu::Matrix44Affine &, Skater::FootForward *) const = 0;

    virtual void ClearSessionMarker() = 0;
};

} // namespace Sk8

#endif // INTERFACES_ISESSIONMARKER_H
