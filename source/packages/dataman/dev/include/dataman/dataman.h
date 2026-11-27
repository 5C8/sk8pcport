// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data tracking system (DataSystem) front end: the data manager that records the state of its data providers frame by frame and restores it (replay, rewind).

#ifndef DATAMAN_DATAMAN_H
#define DATAMAN_DATAMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_atomic.h"
#include "eathread/eathread_mutex.h"

namespace EA {
namespace Jobs {

class EntryPoint;
class JobScheduler;

} // namespace Jobs
} // namespace EA

namespace DataSystem {

class DataBuffer;
class DataProvider;
class DataProviderManager;
class DataTracker;
class IProvideable;
class IRestoreable;
class StaticDataTracker;

namespace Serialization {

class Deserializer_Implementation;
class Serializer_Implementation;

} // namespace Serialization

/// The data manager: hands out data providers, gathers their data into a frame every update
/// (compressed or not) and restores a recorded frame to them; the replay and the memory card
/// replay serialize its frames.
class DataMan
{
    // The serializers read the trackers, and the deserializer locks restoring while it runs.
    friend class Serialization::Serializer_Implementation;
    friend class Serialization::Deserializer_Implementation;

public:
    enum eSubmissionsAllowedState
    {
        kSubmissionsAllowedState_IgnoreSubmissions = 0,
        kSubmissionsAllowedState_AllowSubmissions = 1,
    };

    enum eCompressionEnabledState
    {
        kCompressionEnabledState_CompressionDisabled = 0,
        kCompressionEnabledState_CompressionEnabled = 1,
    };

private:
    EA::Jobs::JobScheduler &mJobScheduler;
    const EA::Jobs::EntryPoint &mMemCpyJobEntryPoint;
    DataTracker *mDataTracker;
    DataProviderManager *mDataProviderManager;
    StaticDataTracker *mStaticDataTracker;
    DataBuffer *mSubmissionBuffer;
    int mLastFrameSize;
    DataMan::eCompressionEnabledState mCompressionEnabledState;
    volatile DataMan::eSubmissionsAllowedState mSubmissionsAllowedState;
    mutable EA::Thread::Mutex mMutex;  // locked by the const frame queries too
    EA::Thread::AtomicInt<int> mLockedForSerialization;

public:
    DataMan(EA::Jobs::JobScheduler &jobscheduler, const EA::Jobs::EntryPoint &memCpyJobEntryPoint, int NumProviders, int RAMremaining, unsigned int NumFrames, unsigned int desiredsize, unsigned int tempbufsize, float pinratio);

    ~DataMan()
    {
        Purge();
    }

    void Ready();

    void Purge();

    void Reset();

    DataProvider *RequestProvider(unsigned int id, IRestoreable *irestoreable, IProvideable *iprovideable, unsigned int required_buffer_size);

    void DeleteProvider(DataProvider *pdataprovider);

    void GatherAllData();

    void RestoreData(unsigned int FrameNumber, float Percentage, float DataRate, bool IsRewinding);

    void IgnoreSubmissions();

    void AllowSubmissions();

    void EnableCompression();

    void DisableCompression();

    unsigned int GetPreviousFrameNumber(unsigned int FrameNumber) const;

    unsigned int GetNextFrameNumber(unsigned int FrameNumber) const;

    unsigned int SkipForward(unsigned int StartingFrameNumber, unsigned int NumFrames) const;

    unsigned int SkipBackward(unsigned int StartingFrameNumber, unsigned int NumFrames) const;

    unsigned int GetLastFrameNumberWritten() const;

    unsigned int GetOldestFrameNumberWritten() const;

    int GetLastFrameSize() const
    {
        return mLastFrameSize;
    }

    bool IsRestoreAllowed() const;

    void EraseAllButLastNFrames(int numframesfromlasttokeep);

private:
    void LockWhileDeserializing();

    void UnlockFromDeserializing();
};

namespace Serialization {

/// Writes the frames of a DataMan between a start and an end frame number into buffers, in as many Serialize calls as
/// the data needs (4 bytes: a pointer to its Serializer_Implementation).
class Serializer
{
    Serializer_Implementation *pImpl;

public:
    Serializer(DataSystem::DataMan &dman, unsigned int startframenumber, unsigned int endframenumber);

    ~Serializer();

    int Serialize(void *outbuffer, int outbuffersize);
};

/// Reads a stream written by Serializer back into a DataMan, in as many Deserialize calls as the data needs (4 bytes: a
/// pointer to its Deserializer_Implementation).
class Deserializer
{
    Deserializer_Implementation *pImpl;

public:
    Deserializer(DataSystem::DataMan &dman);

    ~Deserializer();

    int Deserialize(void *inbuffer, int inbuffersize);
};

} // namespace Serialization
} // namespace DataSystem

#endif // DATAMAN_DATAMAN_H
