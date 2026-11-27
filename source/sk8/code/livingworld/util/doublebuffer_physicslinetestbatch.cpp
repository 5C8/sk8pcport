// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::DoubleBuffer_PhysicsLineTestBatch: two physics line test batches, one filled while the other's
/// results are read.
#include "doublebuffer_physicslinetestbatch.h"

#include "physics/physicsworld.h"
#include "sim/sim.h"

namespace Sk8 {
namespace LivingWorld {

/// Starts sending in batch B and receiving from batch A.
// 0x82AD84E0
DoubleBuffer_PhysicsLineTestBatch::DoubleBuffer_PhysicsLineTestBatch()
    : mpCurrentSend_Batch(&mBatchB)
    , mpCurrentReceive_Batch(&mBatchA)
#line 8
{
}

// 0x82ACBBB8
DoubleBuffer_PhysicsLineTestBatch::~DoubleBuffer_PhysicsLineTestBatch()
#line 13
{
}

/// Swaps the send and receive batches.
// 0x82ACBC58
void DoubleBuffer_PhysicsLineTestBatch::SwapDoubleBuffers()
#line 18
{
    tBatch *pSendBatch = mpCurrentSend_Batch;
    mpCurrentSend_Batch = mpCurrentReceive_Batch;
    mpCurrentReceive_Batch = pSendBatch;
}

/// Registers both batches with the physics world and empties batch A.
// 0x82AE7A40
void DoubleBuffer_PhysicsLineTestBatch::Init()
#line 25
{
    TheSimulation::Get().GetPhysicsWorld().RegisterLineTestBatch(mBatchA.batch);
    TheSimulation::Get().GetPhysicsWorld().RegisterLineTestBatch(mBatchB.batch);
    mBatchA.numTests = 0;
}

/// Unregisters both batches from the physics world.
// 0x82AE7B70
void DoubleBuffer_PhysicsLineTestBatch::DeInit()
#line 34
{
    TheSimulation::Get().GetPhysicsWorld().UnregisterLineTestBatch(mBatchA.batch);
    TheSimulation::Get().GetPhysicsWorld().UnregisterLineTestBatch(mBatchB.batch);
}

} // namespace LivingWorld
} // namespace Sk8
