// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The frame store of the data tracking system (DataSystem): the recorded frames, their headers and the data buffers holding their data.

#ifndef DATAMAN_DATATRACKING_DATATRACKER_H
#define DATAMAN_DATATRACKING_DATATRACKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "databuffermanager.h"
#include "frameheader.h"
#include "xcore/impl/memory.h"
#include "eathread/eathread_mutex.h"
#include "rw/math/vpu/scalar.h"

namespace DataSystem {

class DataBuffer;
class SimpleDataBuffer;

/// Records gathered frames in a ring of frame headers (doubly linked by frame index, head = the
/// submission frame, tail = the oldest frame) whose data is stored in the data buffers of a
/// DataBufferManager; frames can be pinned so that newer ones do not overwrite them. Serializer and
/// Deserializer (pimpl) write the frames of a frame range out and read them back.
class DataTracker
{
public:
    /// The part of the tracker's state that is serialized with its frames.
    struct SerializedState
    {
        unsigned int mMaxFramesTracked;
        unsigned int mTotalPinnedDataSize;
        unsigned int mHeadFrameIndex;
        unsigned int mTailFrameIndex;
        unsigned int mLastValidFrameIndex;

        SerializedState()
        : mMaxFramesTracked(0),
          mTotalPinnedDataSize(0),
          mHeadFrameIndex(kInvalidFrameIndex),
          mTailFrameIndex(kInvalidFrameIndex),
          mLastValidFrameIndex(kInvalidFrameIndex)
        {
        }
    };

    typedef eastl::vector<FrameHeader,eastl::allocator> tFrameHeaderCollection;
    /// Writes the frame headers and frame data of a frame range in phases (header information, frame
    /// headers, data buffers), as much as fits in each output buffer.
    class Serializer_Implementation
    {
    public:
        struct FrameHeader_Header
        {
            int num_headers;
            int compressed_size;
        };

        struct DataBuffer_Header
        {
            int mDataSize;
            int mDataLocation;
            int mDataBufferID;
            int mFrameNumber;
            int compressed_size;

            DataBuffer_Header(FrameHeader *pFrameHeader);

            DataBuffer_Header();
        };

        enum SerializationPhase
        {
            SerializationPhase_HeaderInformation = 0,
            SerializationPhase_FrameHeaders = 1,
            SerializationPhase_DataBuffers = 2,
            SerializationPhase_Dormant = 3,
        };

    private:
        DataTracker::Serializer_Implementation::SerializationPhase mPhase;
        DataTracker &mDTracker;
        unsigned int mStartFrame;
        unsigned int mEndFrame;
        unsigned int mCurHeader;
        unsigned int mCurWriteFrame;
        unsigned int mEndWriteFrame;
        int mNumBuffersWritten;
        int mNumBuffersToWrite;

    public:
        Serializer_Implementation(DataTracker &dtracker, unsigned int startframenumber, unsigned int endframenumber);

        ~Serializer_Implementation();

        int Serialize(void *outbuffer, int outbuffersize);

        bool IsFinished() const;
    };

    /// The public face of Serializer_Implementation (pimpl).
    class Serializer
    {
        DataTracker::Serializer_Implementation *pImpl;

    public:
        Serializer(DataTracker &dtracker, unsigned int startframenumber, unsigned int endframenumber);

        ~Serializer();

        int Serialize(void *outbuffer, int outbuffersize);

        bool IsFinished() const;
    };

    /// Reads what Serializer_Implementation wrote back into the tracker, in the same phases.
    class Deserializer_Implementation
    {
        DataTracker &mDTracker;
        unsigned int mStartFrame;
        unsigned int mEndFrame;
        DataTracker::Serializer_Implementation::SerializationPhase mPhase;
        unsigned int mCurHeader;
        int mCurReadBuffer;
        int mNumReadBuffers;

    public:
        Deserializer_Implementation(DataTracker &dtracker, unsigned int startframenumber, unsigned int endframenumber);

        ~Deserializer_Implementation();

        int Deserialize(void *inbuffer, int inbuffersize);

        bool IsFinished() const;
    };

    /// The public face of Deserializer_Implementation (pimpl).
    class Deserializer
    {
        DataTracker::Deserializer_Implementation *pImpl;

    public:
        Deserializer(DataTracker &dtracker, unsigned int startframenumber, unsigned int endframenumber);

        ~Deserializer();

        int Deserialize(void *inbuffer, int inbuffersize);

        bool IsFinished() const;
    };

private:
    DataTracker::SerializedState mSerializeState;
    unsigned int mActualBufferSize;
    unsigned int mSizeofFrameHeaders;
    unsigned int mNumTimesFramesLooped;
    unsigned int mNumFramesSubmitted;
    unsigned int mTotalCompressedDataWritten;
    unsigned int mMaxFrameSize;
    unsigned int mTotalUncompressedDataSubmitted;
    unsigned int mLastPinnedFrameIndex;
    float mAverageFrameSize;
    float mDesiredPinRatio;
    int mDesiredRAMRemaining;
    unsigned int mDesiredBufferSize;
    DataBufferManager mDataBufferManager;
    eastl::vector<FrameHeader,eastl::allocator> mFrameHeaders;
    eastl::vector<unsigned int,eastl::allocator> mLastFrameIndexInDataBuffer;

public:
    DataTracker(int RAMremaining, int NumFrames, unsigned int desiredsize, unsigned int tempbufsize, float pinratio);

    ~DataTracker()
    {
        // The members free the frame index list, the frame headers and the data buffers.
    }

    void Ready();

    void ResetSystem();

    void Purge();

    void AddFrame(FrameHeader *pframedata, DataBuffer *padddata, int UncompressedSize, EA::Thread::Mutex &mutex);

    int RetrieveFrameData(void *dest, const FrameHeader *pframeheader) const;

    unsigned int GetClosestIndexToFrameNumber(unsigned int framenumber, bool allowhead) const;

    void SetHeadToFrameNumber(unsigned int framenumber);

    void SetHeadToFrameIndex(unsigned int frameindex);

    void SetTailToFrameNumber(unsigned int framenumber);

    void SetTailToFrameIndex(unsigned int frameindex);

    void EraseAllButLastNFrames(int numframesfromlasttokeep);

    bool PinFrames(unsigned int pinmask, unsigned int startframenumber, unsigned int endframenumber, unsigned int extendframes);

    void UnpinFrames(unsigned int pinmask);

    bool FrameNumberIsInBuffers(unsigned int framenumber) const;

    unsigned int GetRangeSize(unsigned int startframenumber, unsigned int endframenumber) const;

    int GetNumFramesTracked() const;

    // The data size of numframes frames of the average size (rounded down).
    unsigned int GetEstimatePinSize(unsigned int numframes) const
    {
        return rw::math::vpu::IntFloor(mAverageFrameSize) * numframes;
    }

    FrameHeader *GetSubmissionFrame()
    {
        return GetFrameHeader(mSerializeState.mHeadFrameIndex);
    }

    const FrameHeader *GetSubmissionFrame() const;

    unsigned int GetLastIndexWritten() const
    {
        return mSerializeState.mLastValidFrameIndex;
    }

    unsigned int GetLastFrameNumberInBuffer() const
    {
        if (mSerializeState.mHeadFrameIndex != mSerializeState.mTailFrameIndex)
            return GetFrameNumber(mSerializeState.mLastValidFrameIndex);
        return 0;
    }

    // Pins a frame for pinmask; the first pin adds its data to the pinned total.
    void PinFrame(unsigned int pinmask, unsigned int pinindex)
    {
        FrameHeader *frame = GetFrameHeader(pinindex);
        if (!frame->IsPinned())
            mSerializeState.mTotalPinnedDataSize += frame->GetStoredSize();
        frame->Pin(pinmask);
    }

    bool IsEmpty() const
    {
        return mSerializeState.mTailFrameIndex - mSerializeState.mHeadFrameIndex == 0;
    }

    unsigned int GetTotalPinnedDataSize() const
    {
        return mSerializeState.mTotalPinnedDataSize;
    }

    const FrameHeader *GetFrameHeader(unsigned int index) const
    {
#line 175
        XCORE_ASSERT(index < mSerializeState.mMaxFramesTracked);
        return &mFrameHeaders[index];
    }

    FrameHeader *GetFrameHeader(unsigned int index)
    {
#line 186
        XCORE_ASSERT(index < mSerializeState.mMaxFramesTracked);
        return &mFrameHeaders[index];
    }

    // The frame before index in time, or index itself when it is the first.
    unsigned int ShuffleBack(unsigned int index) const
    {
        const unsigned int previous = GetFrameHeader(index)->GetPrevIndex();
        if (previous == kInvalidFrameIndex)
            return index;
        return previous;
    }

    // The frame after index in time, or index itself when it is the last.
    unsigned int ShuffleForward(unsigned int index) const
    {
        const unsigned int next = GetFrameHeader(index)->GetNextIndex();
        if (next == kInvalidFrameIndex)
            return index;
        return next;
    }

    unsigned int GetBufferSize() const
    {
        return mActualBufferSize;
    }

    unsigned int GetMaxNumberOfFramesTracked() const
    {
        return mSerializeState.mMaxFramesTracked;
    }

    float GetDesiredPinRatio() const
    {
        return mDesiredPinRatio;
    }

    unsigned int GetHead() const
    {
        return mSerializeState.mHeadFrameIndex;
    }

    unsigned int GetTail() const
    {
        return mSerializeState.mTailFrameIndex;
    }

    unsigned int GetFrameNumber(const unsigned int index) const
    {
        return GetFrameHeader(index)->GetFrameNumber();
    }

    const char *GetFrameData(const FrameHeader *pframeheader) const
    {
        return mDataBufferManager.GetBufferData(pframeheader->GetDBID(), pframeheader->GetLocation());
    }

    void CheckIntegrity()
    {
    }

private:
    int _WriteDataToBuffer(const int bufferID, const int location, const void *pdata, const int size);

    bool _AddFrame(FrameHeader *pAddFrame, DataBuffer *pAddData, EA::Thread::Mutex &mutex);

    bool _ExistsPinnedRegion(unsigned int location, unsigned int size, unsigned int dbID, const FrameHeader *pframe, unsigned int *goodlocation);

    void _StoreFrame(FrameHeader *pframedata);

    void _BlowoffFrames(const FrameHeader *pframedata, unsigned int addindex, unsigned int dbID);

    void _AdjustHead();

    void _SetHead(unsigned int head, bool reversing);

    void _SetTail(unsigned int tail);

    void _FixupTail(unsigned int minimumtail);

    void _RemoveFromIndexLists(unsigned int frame);

    void _RemoveFromBufferLists(unsigned int frame);

    static int _GetMaxBuffers()
    {
        return 1024;
    }

    static int _GetMaxFrames()
    {
        return 0x10000;
    }

    void _SetLastValidFrameIndex(unsigned int index)
    {
        mSerializeState.mLastValidFrameIndex = index;
    }
};

} // namespace DataSystem

#endif // DATAMAN_DATATRACKING_DATATRACKER_H
