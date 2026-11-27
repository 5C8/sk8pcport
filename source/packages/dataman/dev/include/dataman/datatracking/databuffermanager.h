// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data buffers the data tracking system (DataSystem) stores tracked frames in.

#ifndef DATAMAN_DATATRACKING_DATABUFFERMANAGER_H
#define DATAMAN_DATATRACKING_DATABUFFERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/functional.h"
#include "EASTL/vector.h"
#include "dataman/datatracking/databuffer.h"

namespace DataSystem {

class SimpleDataBuffer;
struct tDataBufferInfo;

/// Owns the data buffers (SimpleDataBuffer) of a DataTracker, addressed by buffer id: frame data is
/// written to and read from a buffer id and a byte location in it.
class DataBufferManager
{
    typedef eastl::vector<SimpleDataBuffer *,eastl::allocator> tDataBufferContainer;
    eastl::vector<SimpleDataBuffer *,eastl::allocator> mBuffers;

public:
    DataBufferManager();

    ~DataBufferManager();

    static void *operator new(unsigned int, void *);

    int WriteDataToBuffer(const int buffer, const int location, const void *pdata, const int size);

    void RetrieveMemory(void *dest, const int bufferID, const int location, const int size) const;

    void GetDataBufferInfo(const int bufferID, tDataBufferInfo &outBufferInfo) const;

    const int GetNumBuffers() const;

    int GetBufferSize(const int buffer) const;

    void Add(int size);

    const char *GetBufferData(const int bufferID, const int index) const
    {
        return mBuffers[bufferID]->GetData(index);
    }
};

} // namespace DataSystem

#endif // DATAMAN_DATATRACKING_DATABUFFERMANAGER_H
