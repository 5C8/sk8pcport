// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The cascaded shadow map's tent filter (blur tap offsets and weights) and its orthographic projection helper.

#ifndef RENDER_SHADOWMAP_CSM_H
#define RENDER_SHADOWMAP_CSM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "render/renderhelper.h"
#include "rw/math/vpu/matrix44.h"

#include <math.h>

namespace Sk8 {
namespace Render {

/// A tent (triangle) filter over numTaps taps centred on the middle tap: the offset of each tap from the centre
/// and its weight, normalized so that the weights sum to 1.
class FilterFunction
{
    unsigned int m_numTaps;
    float m_invWeightSum;

public:
    // 0x82F054B0
    FilterFunction(unsigned int numTaps)
    : m_numTaps(numTaps),
      m_invWeightSum(1.0f)
    {
        float weightSum = 0.0f;
        for (unsigned int tapIndex = 0; tapIndex < m_numTaps; ++tapIndex)
        {
            weightSum += CalculateWeight(tapIndex);
        }
        m_invWeightSum = 1.0f / weightSum;
    }

    /// The offset of a tap from the centre tap, in taps.
    // 0x82EE1B70
    float CalculateOffset(unsigned int tapIndex)
    {
        return (float)tapIndex - (float)(m_numTaps - 1) * 0.5f;
    }

    /// The normalized weight of a tap: falls off linearly with the distance from the centre.
    // 0x82EF3038
    float CalculateWeight(unsigned int tapIndex)
    {
        const float centre = (float)(m_numTaps - 1) * 0.5f;
        return ((float)m_numTaps - centre - fabsf((float)tapIndex - centre)) * m_invWeightSum;
    }
};

void GetOrthoMatrix(rw::math::vpu::Matrix44 &orthoMat, float left, float right, float top, float bottom, float nearplane, float farplane);

} // namespace Render
} // namespace Sk8

#endif // RENDER_SHADOWMAP_CSM_H
