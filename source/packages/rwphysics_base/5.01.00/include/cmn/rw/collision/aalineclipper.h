// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AALineClipper: a fattened line prepared for clipping against many axis aligned boxes (used by
/// the KDTree line query).
///
/// RenderWare Physics 5.01; the bodies follow the later rwcollision_volumes aalineclipper.h, which
/// this version matches with vpu vectors for the members and without the far branch flags. The
/// #line directive gives the asserts the line numbers the binary passes.

#ifndef RW_COLLISION_AALINECLIPPER_H
#define RW_COLLISION_AALINECLIPPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aabbox.h"
#include "rw/core/debug/debug.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"

/// Relative tolerance by which a line is fattened and skewed for float precision.
#define rwcAALINECLIPPER_FEPS        1e-6f

namespace rw {
namespace collision {

/// A fattened infinite line cached for clipping to many axis aligned boxes: origin, delta and the
/// reciprocals of the delta components, and the padding (half dimensions of the box swept along
/// the line). Segments are given by start and end parameters. Lines nearly parallel to an axis are
/// skewed slightly (with the padding grown to cover the original line), so that m_delta and
/// m_recip never have a zero component.
class AALineClipper
{
public:
    rw::math::vpu::Vector3 m_origin;
    rw::math::vpu::Vector3 m_delta;
    rw::math::vpu::Vector3 m_recip;
    rw::math::vpu::Vector3 m_padding;

    /**
      \brief Initializes the line.
      \param start    Start position.
      \param end      End position.
      \param padding  Padding on each axis.
      \param bbox     Bounding box of the region in which clipping will take place.
    */
    // 0x8340D400
    void Init(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const rw::math::vpu::Vector3 &padding, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox)
    {
        // Lines very close to having a zero component on an axis are skewed slightly, with the
        // padding fattened so that the skewed fat line still contains the original line. Axis
        // aligned lines then need no special code paths (no division by zero), and the clip
        // parameters of the skewed line are more conservative, so no intersection is lost.
        rw::math::vpu::Vector3 extentTol, hdelta, absHDelta, signHDelta, extentTolPad, offset;

        extentTol = rw::math::vpu::Max(rw::math::vpu::Abs(bbox.m_min), rw::math::vpu::Abs(bbox.m_max));
        extentTol = rw::math::vpu::Max(extentTol, rw::math::vpu::Abs(start));
        extentTol *= rw::math::vpu::VecFloat(rwcAALINECLIPPER_FEPS);
        hdelta = (end - start) * rw::math::vpu::VecFloat(0.5f);
        absHDelta = rw::math::vpu::Abs(hdelta);
        signHDelta.Set(rw::math::fpu::SgnNonZero(static_cast<float>(hdelta.X())),
                       rw::math::fpu::SgnNonZero(static_cast<float>(hdelta.Y())),
                       rw::math::fpu::SgnNonZero(static_cast<float>(hdelta.Z())));
        extentTolPad = rw::math::vpu::Max(absHDelta, extentTol) - absHDelta;
        offset = rw::math::vpu::Mult(signHDelta, extentTolPad);

        m_origin = start - offset;
        m_delta = end + offset - m_origin;

#line 108
        rwASSERTM(rw::math::Abs(static_cast<float>(m_delta.X())) > rw::math::MIN_FLOAT, ("Trying to divide by 0."));
        rwASSERTM(rw::math::Abs(static_cast<float>(m_delta.Y())) > rw::math::MIN_FLOAT, ("Trying to divide by 0."));
        rwASSERTM(rw::math::Abs(static_cast<float>(m_delta.Z())) > rw::math::MIN_FLOAT, ("Trying to divide by 0."));

        m_recip = rw::math::vpu::_asmReciprocal(m_delta.GetVector());
        m_padding = padding + extentTolPad;
    }

    /**
      \brief Constructs the line from its start and end points.
      \param start  Start position.
      \param end    End position.
      \param bbox   Bounding box of the region in which clipping will take place.
    */
    // 0x83424AA0
    AALineClipper(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox)
    {
        // Allow an epsilon amount of padding for float precision.
        rw::math::vpu::Vector3 epsPadding = rw::math::vpu::Max(rw::math::vpu::Abs(start), rw::math::vpu::Abs(end)) * rw::math::vpu::VecFloat(rwcAALINECLIPPER_FEPS);
        Init(start, end, epsPadding, bbox);
    }

    /**
      \brief Constructs the line from its start and end points and a padding.
      \param start    Start position.
      \param end      End position.
      \param padding  Padding on each axis.
      \param bbox     Bounding box of the region in which clipping will take place.
    */
    // 0x8340D6A8
    AALineClipper(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const rw::math::vpu::Vector3 &padding, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox)
    {
        // Allow an epsilon amount of padding for float precision.
        rw::math::vpu::Vector3 epsPadding = rw::math::vpu::Max(rw::math::vpu::Abs(start), rw::math::vpu::Abs(end)) * rw::math::vpu::VecFloat(rwcAALINECLIPPER_FEPS);
        Init(start, end, padding + epsPadding, bbox);
    }

    /**
      \brief Clips the line to an axis aligned box.
      \param pa    Start parameter, before and after clipping.
      \param pb    End parameter, before and after clipping.
      \param bbox  The box.
      \return      TRUE if the line intersects the box.
    */
    // 0x82D1DC68
    unsigned int ClipToAABBox(float &pa, float &pb, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox)
    {
        // Line clip parameters of the box interval on each axis
        rw::math::vpu::Vector3 vpmin = rw::math::vpu::Mult(m_recip, bbox.m_min - m_padding - m_origin);
        rw::math::vpu::Vector3 vpmax = rw::math::vpu::Mult(m_recip, bbox.m_max + m_padding - m_origin);
        rw::math::vpu::Vector3 vp0 = rw::math::vpu::Min(vpmin, vpmax);
        rw::math::vpu::Vector3 vp1 = rw::math::vpu::Max(vpmin, vpmax);

        // Accumulate the clipping. If this makes pa > pb, the line does not intersect the box.
        float pmax = rw::math::vpu::Max(static_cast<float>(vp0.X()), static_cast<float>(vp0.Y()), static_cast<float>(vp0.Z()));
        float pmin = rw::math::vpu::Min(static_cast<float>(vp1.X()), static_cast<float>(vp1.Y()), static_cast<float>(vp1.Z()));

        pa = rw::math::vpu::Max(pa, pmax);
        pb = rw::math::vpu::Min(pb, pmin);

        return static_cast<unsigned int>(pa < pb);
    }
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_AALINECLIPPER_H
