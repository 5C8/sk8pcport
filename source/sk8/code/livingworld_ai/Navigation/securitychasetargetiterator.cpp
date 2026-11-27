// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::SecurityChaseTargetIterator: placeholder target iterator of a security guard's chase
/// (no target of its own: GetTarget returns the origin and IncrementTarget does nothing).

#include "securitychasetargetiterator.h"

namespace Sk8 {
namespace LivingWorld {

// 0x82B8F4E8
SecurityChaseTargetIterator::SecurityChaseTargetIterator()
{
}

// 0x82B7C6D0
SecurityChaseTargetIterator::~SecurityChaseTargetIterator()
{
}

/**
  \return  The origin: this iterator has no target.
*/
// 0x82B7C6E8
rw::math::vpu::Vector3 SecurityChaseTargetIterator::GetTarget() const
{
    return rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

// 0x82B7C728
void SecurityChaseTargetIterator::IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime)
{
}

/**
  \return  Always true.
*/
// 0x82B7C730
bool SecurityChaseTargetIterator::CanProceedToTarget() const
{
    return true;
}

} // namespace LivingWorld
} // namespace Sk8
