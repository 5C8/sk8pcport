// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::DynCurve: a Hermite curve built at run time, with an arc-length table.

#ifndef LIVINGWORLD_RAIN_DYNCURVE_H
#define LIVINGWORLD_RAIN_DYNCURVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"
#include "rw/math/vpu/matrix44.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// Hermite curve built at run time (from point, to point and their tangents in mCurveMat), with a table of
/// arc lengths at evenly spaced parameters so points can be looked up by distance along the curve.
class DynCurve
{
    typedef eastl::vector<rw::math::vpu::VecFloat,eastl::allocator> ArcLengthVector;
    rw::math::vpu::Matrix44 mCurveMat;
    rw::math::vpu::VecFloat mLength;
    eastl::vector<rw::math::vpu::VecFloat,eastl::allocator> mParameterArcLengths;

public:
    DynCurve(const rw::math::vpu::Matrix44 &curveMat);

    DynCurve();

    virtual ~DynCurve();

    void Init(int numParametricPoints);

    void Deinit();

    void Update(float dT, unsigned int drawingRes);

    void SetParams(const rw::math::vpu::Vector3 &fromPoint, const rw::math::vpu::Vector3 &fromTangent, const rw::math::vpu::Vector3 &toPoint, const rw::math::vpu::Vector3 &toTangent);

    rw::math::vpu::VecFloat CalculateParamFromArcLength(const rw::math::vpu::VecFloat &arcLength) const;

    rw::math::vpu::Vector3 CalculatePointFromParam(const rw::math::vpu::VecFloat &t) const;

    rw::math::vpu::Vector3 CalculateTangentFromParam(const rw::math::vpu::VecFloat &t) const;

    rw::math::vpu::Vector3 CalculatePointFromArcLength(const rw::math::vpu::VecFloat &s) const;

    rw::math::vpu::Vector3 CalculateTangentFromArcLength(const rw::math::vpu::VecFloat &s) const;

    rw::math::vpu::VecFloat ParameterizeByArclength(int numParametricPoints);

    // 0x82B20E50
    const rw::math::vpu::VecFloat &GetLength() const
    {
        return mLength;
    }
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_DYNCURVE_H
