// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DataSystem::DataProvider: one registered source of replay data and its submission and restore buffers.

#ifndef DATAMAN_DATAPROVIDER_H
#define DATAMAN_DATAPROVIDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"  // XCORE_ASSERT_MSG, xLENGTHOF

namespace EA { namespace Allocator { class ICoreAllocator; } }
namespace EA { namespace Jobs { class Job; class JobScheduler; } }
namespace rw { namespace core { namespace codec { class ICodec; class IBufCodec; } } }

namespace DataSystem {

class IProvideable;
class IRestoreable;
class DataBuffer;
class StaticDataTracker;
class DataProviderManager;
class Subframe;

/// One source of replay data, known to the DataProviderManager by its ID. While recording, its
/// IProvideable submits each frame's values (SubmitValue, SubmitArray, SubmitData) into the
/// submission buffer, which the manager gathers (compressed by a job when allowed); on playback the
/// two restore buffers receive the frames around the playback time and the IRestoreable gets them.
class DataProvider
{
    // The manager drives the gather and restore passes (the private GatherData, PostGather, PrepareRestore, DoRestore).
    friend class DataProviderManager;

public:
    enum eDataProviderSubmissionState
    {
        kDataProviderSubmissionState_NotAllowedToSubmit = 0,
        kDataProviderSubmissionState_AllowedToSubmit = 1,
    };

private:
    unsigned int mID;
    DataProvider::eDataProviderSubmissionState mSubmissionState;
    IRestoreable *mIRestoreable;
    IProvideable *mIProvideable;
    DataBuffer *mSubmissionBuffer;
    DataBuffer *mRestoreBuffers[2];
    DataBuffer *mStaticSubmissionBuffer;
    EA::Allocator::ICoreAllocator *mAllocatorForCompressionCodec;
    EA::Jobs::Job *mCompressionJob;
    DataBuffer *mCompressionBuffer;
    rw::core::codec::ICodec *mCompressionCodec;
    rw::core::codec::IBufCodec *mDecompressionCodec;
    // The main thread writes the first two (GatherData / PostGather), the render thread the restore
    // counter (PrepareRestore / DoRestore), at the same time. In one word (the binary's +0x34, bits
    // 31 / 30 / 29..28) each write is a read-modify-write of the whole word, so a restore could write
    // back mIsCompressionJobRunning = 0 just after GatherData set it: PostGather then skipped the
    // wait and re-initialised the codec, and the still queued ReplayCompress job ran on it (write to
    // address 1 in RefpackDeflate::Compress). The console had the same race but restored at most
    // once a frame; the PC render loop restores hundreds of times a second. PC: the counter gets a
    // word of its own.
    unsigned int mIsCompressionJobRunning : 1;
    unsigned int mFrameWasCompressed : 1;
#if defined(SK8_PC)
    unsigned int : 0;
#endif
    unsigned int mIsReadyToRestore : 2;

public:
    DataProvider(unsigned int ID, IRestoreable *irestoreable, IProvideable *iprovideable, unsigned int required_buffer_size);

    ~DataProvider();

    unsigned int GetID() const { return mID; }

    IRestoreable *GetRestoreable();

    IProvideable *GetProvideable() { return mIProvideable; }

    void BeginSubmissions();

    /// Submits one value of the current frame: its bytes, aligned as its type.
    // 0x82A1B6D0: SubmitValue<Sk8::Debug::eDebugShapeType>
    template <typename T>
    void SubmitValue(const T &value)
    {
        SubmitData(&value, sizeof(T), __alignof(T));
    }

    /// Submits count values of the current frame, starting at array, aligned as their type.
    // 0x82DF3EA8: SubmitArray<Sk8::CACPresentation::CACData>
    template <typename T>
    void SubmitArray(const T *array, unsigned int count)
    {
        SubmitData(array, sizeof(T) * count, __alignof(T));
    }

    void SubmitData(const void *data, int datasize, unsigned int alignment);

    void SubmitStaticData(const void *data, int datasize, unsigned int alignment);

    void EndSubmissions();

private:
    bool GetWasFrameCompressed() const { return mFrameWasCompressed != 0; }
    void SetWasFrameCompressed(bool iscompressed) { mFrameWasCompressed = iscompressed; }

    bool IsCompressionJobRunning() const { return mIsCompressionJobRunning; }
    void SetIsCompressionJobRunning(bool isrunning) { mIsCompressionJobRunning = isrunning; }

    void ResetReadyToRestore() { mIsReadyToRestore = 0; }
    // Playback can restore once both restore buffers hold their frame (PrepareRestore counts them).
    bool IsReadyToRestore() const { return mIsReadyToRestore == xLENGTHOF(mRestoreBuffers); }

    // Counts one more prepared restore buffer.
    void IncrementIsReadyToRestore()
    {
        // The 2-bit counter cannot reach 4, so this never fires. The assert is on the binary's
        // line (108, __LINE__).
#line 108
        XCORE_ASSERT_MSG(mIsReadyToRestore < 4, "Too many increments (%d)\n", mIsReadyToRestore);
        ++mIsReadyToRestore;
    }

    int GatherData(EA::Jobs::JobScheduler &jobscheduler, bool AllowCompression);

    void PostGather(EA::Jobs::JobScheduler &jobscheduler, DataBuffer *gatherbuffer, StaticDataTracker *staticdatatracker, int &TotalCompressedSize, int &TotalUncompressedSize);

    int PrepareRestore(const Subframe *pSubframe, const char *Source, int frame);

    void DoRestore(StaticDataTracker *staticdatatracker, unsigned int FrameNumber, float Percentage, float DataRate, bool IsRewinding);
};

} // namespace DataSystem

#endif // DATAMAN_DATAPROVIDER_H
