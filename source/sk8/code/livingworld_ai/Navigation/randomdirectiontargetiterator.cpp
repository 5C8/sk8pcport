// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RandomDirectionTargetIterator: navigation target iterator that wanders in random directions.

#include "randomdirectiontargetiterator.h"

#include "livingworld/livingworldmanager.h"

namespace Sk8 {
namespace LivingWorld {

using rw::math::vpu::Vector3;

// 0x82B8F648
RandomDirectionTargetIterator::RandomDirectionTargetIterator()
{
}

// 0x82B7C7B0
RandomDirectionTargetIterator::~RandomDirectionTargetIterator()
{
}

/**
  \return  The current target.
*/
// 0x82B7C7C8
Vector3 RandomDirectionTargetIterator::GetTarget() const
{
    return mTarget;
}

/**
  \brief Picks a new target: one of the four axis or four diagonal directions in the ground plane, at random,
         40 units from the current position.
  \param currentPosition  Position of the navigating entity.
  \param deltaTime        Time step (unused).
*/
// 0x82B7C7E0
void RandomDirectionTargetIterator::IncrementTarget(const Vector3 &currentPosition, float deltaTime)
{
    Vector3 direction(0.0f, 0.0f, 0.0f);

    switch ((unsigned int)(Manager::LWRand() * 8.0f))
    {
        case 0: direction = Vector3( 1.0f, 0.0f,  0.0f); break;
        case 1: direction = Vector3(-1.0f, 0.0f,  0.0f); break;
        case 2: direction = Vector3( 0.0f, 0.0f,  1.0f); break;
        case 3: direction = Vector3( 0.0f, 0.0f, -1.0f); break;
        case 4: direction = Vector3(-1.0f, 0.0f, -1.0f); break;
        case 5: direction = Vector3( 1.0f, 0.0f, -1.0f); break;
        case 6: direction = Vector3(-1.0f, 0.0f,  1.0f); break;
        case 7: direction = Vector3( 1.0f, 0.0f,  1.0f); break;
    }

    mTarget = currentPosition + direction * 40.0f;
}

/**
  \return  Always true: a random target never blocks.
*/
// 0x82B7CA70
bool RandomDirectionTargetIterator::CanProceedToTarget() const
{
    return true;
}

} // namespace LivingWorld
} // namespace Sk8
