// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PIDFilter: the constructor and Reset for float and rw::math::vpu::Vector3 values.

#include "physicspidfilter.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Starts a float filter at initVal with no integral or derivative history.
  \param data     The controller's gains.
  \param initVal  The starting value (also the last target).
*/
// 0x82D0BBD0
template <>
PIDFilter<float>::PIDFilter(const PhysicsControllerData &data, const float &initVal)
    : mControlData(data)
    , mVal(initVal)
    , mLastTarget(initVal)
    , mIntegral(0.0f)
    , mDerivative(0.0f)
    , mDerivativeInput(0.0f)
{
}

/**
  \brief Starts a vector filter at initVal with no integral or derivative history.
  \param data     The controller's gains.
  \param initVal  The starting value (also the last target).
*/
// 0x82D0BC30
template <>
PIDFilter<rw::math::vpu::Vector3>::PIDFilter(const PhysicsControllerData &data, const rw::math::vpu::Vector3 &initVal)
    : mControlData(data)
    , mVal(initVal)
    , mLastTarget(initVal)
    , mIntegral(rw::math::vpu::GetVector3_Zero())
    , mDerivative(rw::math::vpu::GetVector3_Zero())
    , mDerivativeInput(rw::math::vpu::GetVector3_Zero())
{
}

/**
  \brief Restarts a vector filter at initVal and clears its integral and derivative history.
  \param initVal  The new value. The last target is kept.
*/
// 0x82D0BCA0
template <>
void PIDFilter<rw::math::vpu::Vector3>::Reset(const rw::math::vpu::Vector3 &initVal)
{
    mVal = initVal;
    mIntegral = rw::math::vpu::GetVector3_Zero();
    mDerivative = rw::math::vpu::GetVector3_Zero();
    mDerivativeInput = rw::math::vpu::GetVector3_Zero();
}

/**
  \brief Restarts a float filter at initVal and clears its integral and last step.
  \param initVal  The new value. The last target and the filtered target derivative are kept
                  (unlike the vector version, which clears the latter too).
*/
// 0x82D0BCD8
template <>
void PIDFilter<float>::Reset(const float &initVal)
{
    mVal = initVal;
    mIntegral = 0.0f;
    mDerivative = 0.0f;
}

} // namespace Physics
} // namespace Sk8
