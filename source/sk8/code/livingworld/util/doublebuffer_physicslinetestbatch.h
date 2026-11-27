// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::DoubleBuffer_PhysicsLineTestBatch: two physics line test batches, one filled while the other's
/// results are read.

#ifndef LIVINGWORLD_UTIL_DOUBLEBUFFER_PHYSICSLINETESTBATCH_H
#define LIVINGWORLD_UTIL_DOUBLEBUFFER_PHYSICSLINETESTBATCH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/datatypes.h"
#include "physics/linetestbatch.h"

namespace Sk8 {
namespace LivingWorld {

/// A double-buffered physics line test batch: the living world queues its line tests (with the navigation rig and
/// ray each belongs to) in the send batch while the physics results of the receive batch are read, then swaps them.
class DoubleBuffer_PhysicsLineTestBatch
{
public:
    enum
    {
        eMaxLineTestBatchSize = 224,
    };

    /// One buffer: the physics batch, the living world entry of each of its tests and the number of tests queued.
    struct tBatch
    {
        Sk8::Physics::LineTestBatch batch;
        tLineTestBatchEntry livingworldlinetesthookup[224];
        unsigned int numTests;

        // 0x82AD6C80
        tBatch()
            : numTests(0)
        {
        }
    };

private:
    DoubleBuffer_PhysicsLineTestBatch::tBatch mBatchA;
    DoubleBuffer_PhysicsLineTestBatch::tBatch mBatchB;
    DoubleBuffer_PhysicsLineTestBatch::tBatch *mpCurrentSend_Batch;
    DoubleBuffer_PhysicsLineTestBatch::tBatch *mpCurrentReceive_Batch;

public:
    DoubleBuffer_PhysicsLineTestBatch();

    virtual ~DoubleBuffer_PhysicsLineTestBatch();

    void SwapDoubleBuffers();

    void Init();

    void DeInit();

    // 0x82AC9C00
    Sk8::Physics::LineTestBatch &GetCurrentSendBatch()
    {
        return mpCurrentSend_Batch->batch;
    }

    // 0x82AC9C18
    Sk8::Physics::LineTestBatch &GetCurrentReceiveBatch()
    {
        return mpCurrentReceive_Batch->batch;
    }

    // 0x82AC9C30
    unsigned int &GetNumSendBatchTests()
    {
        return mpCurrentSend_Batch->numTests;
    }

    // 0x82AC9C50
    unsigned int &GetNumReceiveBatchTests()
    {
        return mpCurrentReceive_Batch->numTests;
    }

    // 0x82AC9C70
    tLineTestBatchEntry *GetCurrentSendLineTestHookup()
    {
        return mpCurrentSend_Batch->livingworldlinetesthookup;
    }

    // 0x82AC9C90
    tLineTestBatchEntry *GetCurrentReceiveLineTestHookup()
    {
        return mpCurrentReceive_Batch->livingworldlinetesthookup;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_UTIL_DOUBLEBUFFER_PHYSICSLINETESTBATCH_H
