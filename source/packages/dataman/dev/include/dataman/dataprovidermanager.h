// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DataProviderManager: owns the data providers of the data tracking system.

#ifndef DATAMAN_DATAPROVIDERMANAGER_H
#define DATAMAN_DATAPROVIDERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"

namespace EA {
namespace Jobs {

class JobScheduler;

} // namespace Jobs
} // namespace EA

namespace DataSystem {

class DataBuffer;
class DataProvider;
class IProvideable;
class IRestoreable;
class StaticDataTracker;
class Subframe;

/// Owns the data providers (DataProvider, kept sorted by id) of the data tracking system: RequestProvider creates one for
/// an IRestoreable/IProvideable pair and DeleteProvider removes it. GatherAllData has every provider gather and then
/// post-process its data (the two profiled passes GatherData_All and PostGather_All) and returns the sub frame count and
/// the compressed and uncompressed sizes; PrepareRestore and RestoreAll restore the recorded data of a frame, moving
/// forwards or rewinding.
class DataProviderManager
{
public:
    /// Result of GatherAllData: the number of sub frames gathered and the compressed and uncompressed sizes.
    struct GatherAllDataInfo
    {
        int NumSubFrames;
        int CompressedSize;
        int UncompressedSize;
    };

    typedef eastl::vector<DataProvider *,eastl::allocator> DataProviderCollection_t;
private:
    EA::Jobs::JobScheduler &mJobScheduler;
    eastl::vector<DataProvider *,eastl::allocator> mDataProviders;

public:
    DataProviderManager(EA::Jobs::JobScheduler &jobscheduler, int NumProviders);

    ~DataProviderManager();

    DataProvider *RequestProvider(unsigned int providerID, IRestoreable *irestoreable, IProvideable *iprovideable, unsigned int required_buffer_size);

    void DeleteProvider(DataProvider *pdataprovider);

    DataProviderManager::GatherAllDataInfo GatherAllData(DataBuffer *submissionbuffer, StaticDataTracker *staticdatatracker, bool AllowCompression);

    int PrepareRestore(unsigned int providerID, const Subframe *pSubframe, const char *Source, int frame);

    void RestoreAll(StaticDataTracker *staticdatatracker, unsigned int FrameNumber, float Percentage, float DataRate, bool IsRewinding);

private:
    DataProvider *GetProvider(unsigned int providerID) const;
};

} // namespace DataSystem

#endif // DATAMAN_DATAPROVIDERMANAGER_H
