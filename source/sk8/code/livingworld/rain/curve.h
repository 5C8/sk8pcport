// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::Curve, the living world wrapper of a RAIN road network spline (pegasus::tRAINCurve).

#ifndef LIVINGWORLD_RAIN_CURVE_H
#define LIVINGWORLD_RAIN_CURVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "pegasus/raindata.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// A RAIN road network spline (wrapping the pegasus tRAINCurve it was made from): points and tangents by curve
/// parameter or arc length, the arc length to parameter mapping and the curve's length.
class Curve
{
    pegasus::tRAINCurve *mpPegasusCurve;

public:
    Curve(pegasus::tRAINCurve *pPegasusCurve);

    virtual ~Curve();

    void Init();

    void Deinit();

    void Update(float dT, unsigned int drawingRes);

    rw::math::vpu::VecFloat CalculateParamFromArcLength(const rw::math::vpu::VecFloat &arcLength) const;

    rw::math::vpu::Vector3 CalculatePointFromParam(const rw::math::vpu::VecFloat &param) const;

    rw::math::vpu::Vector3 CalculateTangentFromParam(const rw::math::vpu::VecFloat &param) const;

    rw::math::vpu::Vector3 CalculatePointFromArcLength(const rw::math::vpu::VecFloat &arcLength) const;

    rw::math::vpu::Vector3 CalculateTangentFromArcLength(const rw::math::vpu::VecFloat &arcLength) const;

    // 0x82AC85C0
    float GetLength() const
    {
        return mpPegasusCurve->m_fLength;
    }
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_CURVE_H
