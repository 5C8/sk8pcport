// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::PedestrianChaseTargetIterator: the target iterator of a chasing pedestrian, which
/// gives no target of its own.

#include "pedestrianchasetargetiterator.h"

namespace Sk8 {
namespace LivingWorld {

// 0x82B8F598
PedestrianChaseTargetIterator::PedestrianChaseTargetIterator()
{
}

// 0x82B7C740
PedestrianChaseTargetIterator::~PedestrianChaseTargetIterator()
{
}

/**
  \brief Always the origin.
*/
// 0x82B7C758
rw::math::vpu::Vector3 PedestrianChaseTargetIterator::GetTarget() const
{
    return rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
}

// 0x82B7C798
void PedestrianChaseTargetIterator::IncrementTarget(const rw::math::vpu::Vector3 &currentPosition, float deltaTime)
{
}

// 0x82B7C7A0
bool PedestrianChaseTargetIterator::CanProceedToTarget() const
{
    return true;
}

} // namespace LivingWorld
} // namespace Sk8
