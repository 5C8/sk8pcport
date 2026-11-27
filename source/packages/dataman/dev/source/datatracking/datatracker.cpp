// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data tracker (DataSystem::DataTracker): the ring of tracked frames, their pinning, and the serializer and
/// deserializer that write a frame range out and read it back.

#include "dataman/datatracking/databuffer.h"
#include "dataman/datatracking/datatracker.h"
#include "eathread/eathread.h"
#include "rw/core/stdc/string.h"
#include "xcore/impl/print.h"

static const unsigned int kDataSystem_MaxUncompressedSizeForSPUCompression = 0x100000u;

namespace DataSystem {

enum
{
    kMaxBufferAllocation = 100 * 1024 * 1024,   ///< Largest data buffer Ready allocates in one piece.
    kBufferSizeStep = 5 * 1024                  ///< What Ready takes off a buffer size that is too big.
};

/**
  \brief Creates a tracker for up to NumFrames frames (no buffers yet: Ready allocates them).
  \param RAMremaining  Memory to leave free while the data buffers are allocated (held during Ready).
  \param NumFrames     The number of frames to track (at most 0x10000, rounded down so the frame headers fill
                       whole 64-byte blocks).
  \param desiredsize   The total size of the data buffers to allocate.
  \param tempbufsize   Unused.
  \param pinratio      The largest part of the buffers pinned frames may use (0 to 1).
*/
// 0x8392AA68
DataTracker::DataTracker(int RAMremaining, int NumFrames, unsigned int desiredsize, unsigned int tempbufsize, float pinratio)
{
#line 41
    XCORE_ASSERT((pinratio>=0.0f) && (pinratio <= 1.0f));
    mDesiredPinRatio = pinratio;
    mDesiredRAMRemaining = RAMremaining;
    mDesiredBufferSize = desiredsize;

    mSerializeState.mMaxFramesTracked = NumFrames < _GetMaxFrames() ? NumFrames : _GetMaxFrames();
    mSizeofFrameHeaders = sizeof(FrameHeader) * mSerializeState.mMaxFramesTracked;

    // Track fewer frames until the headers are a whole number of 64-byte blocks.
    while ((mSizeofFrameHeaders & 0x3F) != 0)
    {
        --mSerializeState.mMaxFramesTracked;
        mSizeofFrameHeaders = sizeof(FrameHeader) * mSerializeState.mMaxFramesTracked;
    }

    mFrameHeaders.reserve(mSerializeState.mMaxFramesTracked);
    mLastFrameIndexInDataBuffer.reserve(_GetMaxBuffers());
    ResetSystem();
}

// 0x8391F540
void DataTracker::Purge()
{
}

/**
  \brief Allocates the data buffers (once): buffers of at most FrameHeader::GetMaxBufferSize() bytes until the
         desired size or the buffer limit is reached, while holding mDesiredRAMRemaining bytes so that much stays
         free; then prints the allocation.
*/
// 0x839299B8
void DataTracker::Ready()
{
    if (mDataBufferManager.GetNumBuffers() == 0)
    {
        void *holdram = NULL;
        mActualBufferSize = 0;
#line 85
        XCORE_ASSERT(mDesiredBufferSize > 0);

        if (mDesiredRAMRemaining > 0)
        {
            holdram = DataSys_Alloc(mDesiredRAMRemaining, "DataSysHoldRAM", kMemoryAllocation_Temp);
#line 102
            XCORE_ASSERT(holdram != 0);

#line 115
            XCORE_ASSERT(holdram != 0);
        }

        int buffersize = mDesiredBufferSize;
        bool done = false;
        if (buffersize > FrameHeader::GetMaxBufferSize())
            buffersize = FrameHeader::GetMaxBufferSize();

        int numbuffers = 0;
        do
        {
            if (buffersize <= kMaxBufferAllocation)
            {
                mDataBufferManager.Add(buffersize);
                ++numbuffers;
                mActualBufferSize += buffersize;

                if (numbuffers == _GetMaxBuffers())
                    done = true;
            }
            else
            {
                // Too big for one allocation: try smaller buffers (never true for buffers of at most
                // FrameHeader::GetMaxBufferSize() bytes).
                buffersize -= kBufferSizeStep;
                if (buffersize < kBufferSizeStep)
                    done = true;
            }

            if (mActualBufferSize >= mDesiredBufferSize)
                done = true;
        }
        while (!done);

#line 157
        XCORE_PRINT("DataSys", "*******************************\n");
        XCORE_PRINT("DataSys", "* Data System System Allocated\n");
        XCORE_PRINT("DataSys", "*\n");
        XCORE_PRINT("DataSys", "* %d Max Frames tracked\n", mFrameHeaders.capacity());
        XCORE_PRINT("DataSys", "* %0.2f Avg bytes/Frame for optimal usage\n", (float)mActualBufferSize / (float)mFrameHeaders.capacity());
        XCORE_PRINT("DataSys", "* %d Data Buffers Allocated\n", mDataBufferManager.GetNumBuffers());
        XCORE_PRINT("DataSys", "* %d Bytes allocated to Data Buffers\n", mActualBufferSize);

#line 165
        XCORE_ASSERT(numbuffers == mDataBufferManager.GetNumBuffers());

        for (int i = 0; i < numbuffers; ++i)
        {
#line 171
            XCORE_PRINT("DataSys", "*\tBuffer (%d) Size = %d\n", i, mDataBufferManager.GetBufferSize(i));
        }

#line 175
        XCORE_PRINT("DataSys", "*\n");
        XCORE_PRINT("DataSys", "* Enjoy!\n");
        XCORE_PRINT("DataSys", "*******************************\n");

        if (holdram != NULL)
            DataSys_Free(holdram);
    }
}

/**
  \brief Whether a frame number lies between the oldest and the newest tracked frame.
*/
// 0x83921A40
bool DataTracker::FrameNumberIsInBuffers(unsigned int framenumber) const
{
    if (GetHead() != GetTail())
    {
        const unsigned int firstframenumber = GetFrameNumber(GetTail());
        const unsigned int lastframenumber = GetFrameNumber(GetLastIndexWritten());
        if (framenumber >= firstframenumber && framenumber <= lastframenumber)
            return true;
    }
    return false;
}

/**
  \brief Copies a frame's stored data out of its data buffer.
  \param dest          Where to copy to.
  \param pframeheader  The frame.
  \return              The number of bytes copied (the frame's stored size).
*/
// 0x83921A98
int DataTracker::RetrieveFrameData(void *dest, const FrameHeader *pframeheader) const
{
    mDataBufferManager.RetrieveMemory(dest, pframeheader->GetDBID(), pframeheader->GetLocation(), pframeheader->GetStoredSize());
    return pframeheader->GetStoredSize();
}

// 0x83924960
int DataTracker::_WriteDataToBuffer(const int bufferID, const int location, const void *pdata, const int size)
{
    return mDataBufferManager.WriteDataToBuffer(bufferID, location, pdata, size);
}

/**
  \brief Stores a gathered frame (the submission frame) and updates the statistics.
  \param pframedata        The frame's header (the submission frame).
  \param padddata          The frame's data.
  \param UncompressedSize  The size of the data before compression.
  \param mutex             Held while the frame lists and buffers change.
*/
// 0x839290E0
void DataTracker::AddFrame(FrameHeader *pframedata, DataBuffer *padddata, int UncompressedSize, EA::Thread::Mutex &mutex)
{
    _AddFrame(pframedata, padddata, mutex);

    mTotalUncompressedDataSubmitted += UncompressedSize;
    mTotalCompressedDataWritten += pframedata->GetStoredSize();
    ++mNumFramesSubmitted;

    if (UncompressedSize > mMaxFrameSize)
        mMaxFrameSize = UncompressedSize;

    mAverageFrameSize = (float)(mTotalUncompressedDataSubmitted / mNumFramesSubmitted);
}

/**
  \brief Pins the frames of a frame number range (plus room for extendframes average frames) for one pinmask,
         unless that would take the pinned part of the buffers to the desired pin ratio or beyond.
  \param pinmask           The pin (a single bit).
  \param startframenumber  The first frame number.
  \param endframenumber    The last frame number.
  \param extendframes      The number of average-sized frames still to come that the pin must leave room for.
  \return                  true if the frames were pinned.
*/
// 0x839264B8
bool DataTracker::PinFrames(unsigned int pinmask, unsigned int startframenumber, unsigned int endframenumber, unsigned int extendframes)
{
    bool pinned = false;
    const unsigned int buffersize = mActualBufferSize;

    if (buffersize != 0)
    {
#line 276
        XCORE_ASSERT(BitCount(pinmask) == 1);

#line 279
        XCORE_ASSERT(startframenumber < endframenumber);

        const unsigned int extendsize = GetEstimatePinSize(extendframes);
        const unsigned int pinsize = GetRangeSize(startframenumber, endframenumber) + extendsize;

        if (pinsize != 0)
        {
            const float currently_pinnedratio = (float)(mSerializeState.mTotalPinnedDataSize + pinsize) / (float)buffersize;
#line 290
            XCORE_ASSERT((currently_pinnedratio >=0.0f) && (currently_pinnedratio <= 1.0f));

            if (currently_pinnedratio < mDesiredPinRatio)
            {
                const unsigned int startindex = GetClosestIndexToFrameNumber(startframenumber, false);
                const unsigned int endindex = GetClosestIndexToFrameNumber(endframenumber, false);
                mLastPinnedFrameIndex = startindex;

#line 299
                XCORE_PRINT("DataSys", "Pre-Pin total size = %d\n", mSerializeState.mTotalPinnedDataSize);

                PinFrame(pinmask, mLastPinnedFrameIndex);
                while (mLastPinnedFrameIndex != endindex)
                {
                    mLastPinnedFrameIndex = ShuffleForward(mLastPinnedFrameIndex);
                    PinFrame(pinmask, mLastPinnedFrameIndex);
                }

#line 312
                XCORE_PRINT("DataSys", "Post-Pin total size = %d\n", mSerializeState.mTotalPinnedDataSize);
                pinned = true;
            }
        }
    }

    return pinned;
}

/**
  \brief Removes one pin from every frame. Frames left without pins that are older than the tail are dropped:
         unlinked from the frame and buffer lists and marked dead.
  \param pinmask  The pin (a single bit).
*/
// 0x83924968
void DataTracker::UnpinFrames(unsigned int pinmask)
{
#line 328
    XCORE_ASSERT(BitCount(pinmask) == 1);

    const unsigned int tailframenumber = GetFrameHeader(mSerializeState.mTailFrameIndex)->GetFrameNumber();
#line 335
    XCORE_PRINT("DataSys", "Pre Un-Pin total size = %d\n", mSerializeState.mTotalPinnedDataSize);

    for (unsigned int i = 0; i < mSerializeState.mMaxFramesTracked; ++i)
    {
        FrameHeader *pframe = GetFrameHeader(i);
        if (pframe->IsPinned(pinmask))
        {
#line 347
            XCORE_ASSERT(pframe->IsAlive() == 1);
            pframe->Unpin(pinmask);

            if (!pframe->IsPinned())
            {
#line 359
                XCORE_ASSERT((mSerializeState.mTotalPinnedDataSize >= pframe->GetStoredSize()));
                mSerializeState.mTotalPinnedDataSize -= pframe->GetStoredSize();

                // Only the pin kept a frame older than the tail: drop it.
                if (pframe->GetFrameNumber() < tailframenumber)
                {
                    const unsigned int previndex = pframe->GetPrevIndex();
                    const unsigned int nextindex = pframe->GetNextIndex();

                    if (previndex != kInvalidFrameIndex)
                    {
                        GetFrameHeader(previndex)->SetNextIndex(nextindex);
                        pframe->SetPrevIndex(kInvalidFrameIndex);
                    }

                    if (nextindex != kInvalidFrameIndex)
                        GetFrameHeader(nextindex)->SetPrevIndex(previndex);

                    pframe->SetNextIndex(kInvalidFrameIndex);
                    pframe->SetAlive(0);
                    _RemoveFromBufferLists(i);
                }
            }
        }
    }

#line 399
    XCORE_PRINT("DataSys", "Post Un-Pin total size = %d\n", mSerializeState.mTotalPinnedDataSize);
}

/**
  \brief The stored size of the unpinned frames from one frame number up to (not including) another.
*/
// 0x83924C38
unsigned int DataTracker::GetRangeSize(unsigned int startframenumber, unsigned int endframenumber) const
{
    unsigned int index = GetClosestIndexToFrameNumber(startframenumber, false);
    const unsigned int endindex = GetClosestIndexToFrameNumber(endframenumber, false);
    unsigned int rangesize = 0;

    while (index != endindex)
    {
        const FrameHeader *pframe = GetFrameHeader(index);
        if (!pframe->IsPinned())
            rangesize += pframe->GetStoredSize();
        index = ShuffleForward(index);
    }

    return rangesize;
}

/**
  \brief The number of frames from the tail to the head (counting the head).
*/
// 0x83921B18
int DataTracker::GetNumFramesTracked() const
{
    const unsigned int head = GetHead();
    unsigned int index = GetTail();
    int numframes = 0;
    bool done = false;

    do
    {
        ++numframes;
        index = ShuffleForward(index);
        if (index == head)
            done = true;
    }
    while (!done);

    return numframes;
}

/**
  \brief Empties the tracker: no frames, every frame header reset, no data in any buffer, statistics cleared.
*/
// 0x83929D90
void DataTracker::ResetSystem()
{
    mLastPinnedFrameIndex = kInvalidFrameIndex;
    mSerializeState.mHeadFrameIndex = 0;
    mSerializeState.mTailFrameIndex = 0;
    mSerializeState.mLastValidFrameIndex = kInvalidFrameIndex;
    mNumTimesFramesLooped = 0;

    mLastFrameIndexInDataBuffer.clear();
    for (int i = 0; i < _GetMaxBuffers(); ++i)
        mLastFrameIndexInDataBuffer.push_back(kInvalidFrameIndex);

    mFrameHeaders.clear();
    for (unsigned int i = 0, numframes = mFrameHeaders.capacity(); i < numframes; ++i)
        mFrameHeaders.push_back(FrameHeader());

    mNumFramesSubmitted = 0;
    mMaxFrameSize = 0;
    mTotalUncompressedDataSubmitted = 0;
    mTotalCompressedDataWritten = 0;
    mSerializeState.mTotalPinnedDataSize = 0;
    mAverageFrameSize = 0.0f;
#line 500
    XCORE_ASSERT(GetEstimatePinSize(10) == 0);
}

/**
  \brief Finds the tracked frame closest to a frame number, searching from whichever end is nearer.
  \param framenumber  The frame number.
  \param allowhead    Whether the head (submission frame) may be returned for a frame number past the newest
                      frame; otherwise the newest frame is.
  \return             The frame index: the tail for an empty tracker or a frame number before the oldest frame,
                      otherwise the first frame at or after the frame number (searching forward from the tail)
                      or the last one at or before it (searching back from the head).
*/
// 0x83921BF8
unsigned int DataTracker::GetClosestIndexToFrameNumber(unsigned int framenumber, bool allowhead) const
{
    if (GetHead() == GetTail())
        return GetTail();

    unsigned int lookindex = GetLastIndexWritten();
    const unsigned int lastframenumber = GetFrameNumber(lookindex);

    if (framenumber > lastframenumber)
    {
        if (allowhead == true)
            return GetHead();
        return lookindex;
    }

    const FrameHeader *pframe = GetFrameHeader(GetTail());
    const unsigned int firstframenumber = pframe->GetFrameNumber();
    if (framenumber < firstframenumber)
        return GetTail();

    if (framenumber - firstframenumber < lastframenumber - framenumber)
    {
        // Nearer the tail: search forward.
        unsigned int previndex = GetTail();
        lookindex = previndex;

        while (pframe->GetFrameNumber() < framenumber && lookindex != GetHead())
        {
            previndex = lookindex;
            lookindex = ShuffleForward(lookindex);
            if (lookindex != GetHead())
                pframe = GetFrameHeader(lookindex);
        }

#line 576
        XCORE_ASSERT(lookindex != GetHead());
        if (lookindex == GetHead() && !allowhead)
            return previndex;
    }
    else
    {
        // Nearer the head: search back from the newest frame.
        lookindex = ShuffleBack(GetHead());
        pframe = GetFrameHeader(lookindex);

        while (pframe->GetFrameNumber() > framenumber && lookindex != GetTail())
        {
            lookindex = ShuffleBack(lookindex);
            if (lookindex != GetTail())
                pframe = GetFrameHeader(lookindex);
        }
    }

    return lookindex;
}

// 0x83927708
void DataTracker::SetHeadToFrameNumber(unsigned int framenumber)
{
    SetHeadToFrameIndex(GetClosestIndexToFrameNumber(framenumber, true));
}

/**
  \brief Moves the head back to a frame, resetting the frames it passes (rewinds the recording).
  \param frameindex  The new head.
*/
// 0x839266E8
void DataTracker::SetHeadToFrameIndex(unsigned int frameindex)
{
    unsigned int head = GetHead();

    while (head != frameindex)
    {
        FrameHeader *pframe = GetFrameHeader(head);
        head = ShuffleBack(head);
        pframe->Init();
        _SetHead(head, true);
    }

    _SetHead(head, true);

    if (GetHead() != GetTail())
        _SetLastValidFrameIndex(ShuffleBack(head));
}

// 0x83926848
void DataTracker::SetTailToFrameNumber(unsigned int framenumber)
{
    SetTailToFrameIndex(GetClosestIndexToFrameNumber(framenumber, true));
}

/**
  \brief Moves the tail forward to a frame, dropping the (unpinned) frames before it.
  \param frameindex  The new tail.
*/
// 0x83924D98
void DataTracker::SetTailToFrameIndex(unsigned int frameindex)
{
    unsigned int tail = GetTail();

    while (tail != frameindex)
    {
        FrameHeader *pframeheader = GetFrameHeader(tail);
        const unsigned int next = ShuffleForward(tail);
#line 668
        XCORE_ASSERT(!pframeheader->IsPinned());
        pframeheader->SetAlive(0);
        _RemoveFromBufferLists(tail);
        _RemoveFromIndexLists(tail);
        tail = next;
    }

    _SetTail(frameindex);
}

/**
  \brief Drops every frame but the newest numframesfromlasttokeep ones.
*/
// 0x83924F38
void DataTracker::EraseAllButLastNFrames(int numframesfromlasttokeep)
{
    unsigned int index = GetLastIndexWritten();
    if (index != kInvalidFrameIndex)
    {
        for (int i = 1; i < numframesfromlasttokeep; ++i)
            index = ShuffleBack(index);

        SetTailToFrameIndex(index);
    }
}

/**
  \brief Finds room for the submission frame's data and stores it: at the head's location (aligned as the data
         needs), in the next buffer when it does not fit, or after a pinned frame that is in the way.
  \param pAddFrame  The submission frame (the head).
  \param pAddData   Its data.
  \param mutex      Held while the frame is stored and its data written.
  \return           true.
*/
// 0x83928920
bool DataTracker::_AddFrame(FrameHeader *pAddFrame, DataBuffer *pAddData, EA::Thread::Mutex &mutex)
{
    FrameHeader *pframe = GetFrameHeader(GetHead());
#line 730
    XCORE_ASSERT(pframe == pAddFrame);

    bool added = false;
    do
    {
        const unsigned int alignment = pAddData->GetRequiredAlignment();
        unsigned int location = pframe->GetLocation();
        if (alignment != 0 && location % alignment != 0)
            location += alignment - location % alignment;

        if (mDataBufferManager.GetBufferSize(pframe->GetDBID()) - location >= pAddFrame->GetStoredSize())
        {
            unsigned int good_location;
            if (_ExistsPinnedRegion(location, pAddFrame->GetStoredSize(), pframe->GetDBID(), pframe, &good_location) == true)
            {
                // A pinned frame is in the way: try again after it.
                pframe->SetLocation(good_location, mDataBufferManager.GetNumBuffers());
                added = _AddFrame(pAddFrame, pAddData, mutex);
            }
            else
            {
                pAddFrame->SetLocation(location, mDataBufferManager.GetNumBuffers());
                mutex.Lock();
                _StoreFrame(pAddFrame);
                _WriteDataToBuffer(pAddFrame->GetDBID(), pAddFrame->GetLocation(), pAddData->GetData(), pAddFrame->GetStoredSize());
                mutex.Unlock();
                added = true;
            }
        }
        else
        {
            // No room left in this buffer: start the next one.
            pframe->IncDBID(mDataBufferManager.GetNumBuffers());
        }
    }
    while (!added);

    return added;
}

/**
  \brief Whether pinned frames occupy the buffer region [location, location + size) of a data buffer.
  \param location      The start of the region.
  \param size          Its size (0: never).
  \param dbID          The data buffer.
  \param pframe        The frame that wants the region (in that buffer).
  \param goodlocation  If not NULL, receives the end of the last pinned frame in the way, where the region
                       could start instead (the search goes on from there); if NULL the first one ends it.
*/
// 0x83921DB8
bool DataTracker::_ExistsPinnedRegion(unsigned int location, unsigned int size, unsigned int dbID, const FrameHeader *pframe, unsigned int *goodlocation)
{
#line 806
    XCORE_ASSERT(pframe->GetDBID() == dbID);

    bool exists = false;
    if (size != 0)
    {
        bool done = false;
        unsigned int checklocation = location;
        unsigned int checkextent = location + size;

        // Newest to oldest frame in the buffer.
        for (unsigned int index = mLastFrameIndexInDataBuffer[dbID]; index != kInvalidFrameIndex && !done; )
        {
            const FrameHeader *pcheckframedata = GetFrameHeader(index);
#line 823
            XCORE_ASSERT(pcheckframedata->IsAlive() == 1);

            if (pcheckframedata->IsPinned() == true)
            {
                if (pcheckframedata->IsInRegion(checklocation, checkextent) == true)
                {
                    // Try again right after the pinned frame.
                    exists = true;
                    checklocation = pcheckframedata->GetLocation() + pcheckframedata->GetStoredSize();
                    checkextent = checklocation + size;

                    if (goodlocation != NULL)
                        *goodlocation = checklocation;
                    else
                        done = true;
                }
                else if (exists == true)
                {
                    done = true;
                }
            }

            index = pcheckframedata->GetPrevIndexInDB();
        }
    }

    return exists;
}

/**
  \brief Links the submission frame into the frame and buffer lists: drops the frames its data overwrites,
         advances the head and makes the frame the newest one of its data buffer.
  \param pframedata  The submission frame.
*/
// 0x83927748
void DataTracker::_StoreFrame(FrameHeader *pframedata)
{
    const unsigned int currentheadindex = GetHead();
    FrameHeader *pheadframe = GetFrameHeader(currentheadindex);
#line 875
    XCORE_ASSERT(pheadframe->IsPinned() == false);
    pheadframe->SetAlive(1);

    const unsigned int lastindexwritten = GetLastIndexWritten();
    _BlowoffFrames(pframedata, currentheadindex, pheadframe->GetDBID());
    _AdjustHead();

    const unsigned int newheadindex = GetHead();
#line 891
    XCORE_ASSERT(currentheadindex != newheadindex);

#line 894
    XCORE_ASSERT(GetFrameHeader(newheadindex)->GetNextIndex() == kInvalidFrameIndex);

    pheadframe->SetPrevIndex(lastindexwritten);
    pheadframe->SetNextIndex(newheadindex);

    const unsigned int dbID = pheadframe->GetDBID();
    const unsigned int prevInDB = mLastFrameIndexInDataBuffer[dbID];
    pheadframe->SetPrevIndexInDB(prevInDB);
    pheadframe->SetNextIndexInDB(kInvalidFrameIndex);
    if (prevInDB != kInvalidFrameIndex)
        GetFrameHeader(prevInDB)->SetNextIndexInDB(currentheadindex);
    mLastFrameIndexInDataBuffer[dbID] = currentheadindex;

#line 913
    XCORE_ASSERT(GetFrameHeader(newheadindex)->GetPrevIndex() == GetLastIndexWritten());
}

/**
  \brief Drops the frames whose data the new frame's data overwrites: finds the newest frame in the buffer that
         overlaps it and moves the tail past that frame.
  \param pframedata  The new frame.
  \param addindex    Its frame index (unused).
  \param dbID        Its data buffer.
*/
// 0x83925018
void DataTracker::_BlowoffFrames(const FrameHeader *pframedata, unsigned int addindex, unsigned int dbID)
{
    const unsigned int size = pframedata->GetStoredSize();
    if (size != 0)
    {
        const unsigned int location = pframedata->GetLocation();
        const unsigned int extent = location + size;
        bool found = false;

        unsigned int index = mLastFrameIndexInDataBuffer[dbID];
        while (index != kInvalidFrameIndex && !found)
        {
            const FrameHeader *pcheckframe = GetFrameHeader(index);
#line 942
            XCORE_ASSERT(pcheckframe->IsAlive() == 1);

            if (pcheckframe->IsInRegion(location, extent))
                found = true;
            else
                index = pcheckframe->GetPrevIndexInDB();
        }

        if (found)
        {
            const unsigned int newtail = ShuffleForward(index);
            unsigned int tail = GetTail();

            while (tail != newtail)
            {
                FrameHeader *pframeheader = GetFrameHeader(tail);
                const unsigned int next = ShuffleForward(tail);
#line 971
                XCORE_ASSERT(!pframeheader->IsPinned());
                pframeheader->SetAlive(0);
                _RemoveFromBufferLists(tail);
                _RemoveFromIndexLists(tail);
                tail = next;
            }

            _SetTail(newtail);
        }
    }
}

/**
  \brief Advances the head to the next unpinned frame (wrapping, pushing the tail along when it is reached) and
         places it right after the old head's data. Pinned frames it skips are cut out of the frame list where
         they do not share the old frames' pins.
*/
// 0x83926888
void DataTracker::_AdjustHead()
{
    const FrameHeader *pheadframe = GetFrameHeader(GetHead());
    bool movetail = false;
    unsigned int newhead = GetHead();
    const unsigned int dbID = pheadframe->GetDBID();
    unsigned int tail = GetTail();
    bool firstpinned = true;
    bool found = false;
    const unsigned int nextlocation = pheadframe->GetLocation() + pheadframe->GetStoredSize();

    do
    {
        const unsigned int previndex = newhead;
        if (++newhead >= mSerializeState.mMaxFramesTracked)
        {
            newhead = 0;
            ++mNumTimesFramesLooped;
        }

        if (newhead == tail)
        {
            movetail = true;
            tail = (tail + 1) % mSerializeState.mMaxFramesTracked;
        }

        FrameHeader *pnewhead = GetFrameHeader(newhead);
        if (!pnewhead->IsPinned())
        {
            found = true;

            // Cut the link from the pinned frame before it.
            if (!firstpinned)
            {
                FrameHeader *pprevframe = GetFrameHeader(previndex);
                if (pprevframe->GetNextIndex() == newhead)
                    pprevframe->SetNextIndex(kInvalidFrameIndex);
            }
        }
        else if (firstpinned)
        {
            firstpinned = false;

            const unsigned int prev = pnewhead->GetPrevIndex();
            if (prev != kInvalidFrameIndex)
            {
                FrameHeader *pprevframe = GetFrameHeader(prev);
#line 1062
                XCORE_ASSERT(pprevframe->GetNextIndex() == newhead);

                if (!pprevframe->IsPinned(pnewhead->GetPinSignature()))
                {
                    pnewhead->SetPrevIndex(kInvalidFrameIndex);
                    pprevframe->SetNextIndex(kInvalidFrameIndex);
                }
            }
        }
    }
    while (!found);

    _SetHead(newhead, false);

    if (movetail)
        _FixupTail(tail);

    FrameHeader *pnewheadframe = GetFrameHeader(GetHead());
    pnewheadframe->SetDBID(dbID);
    pnewheadframe->SetLocation(nextlocation, mDataBufferManager.GetNumBuffers());
}

/**
  \brief Makes a frame the head (the empty submission frame).
  \param head       The frame index.
  \param reversing  true when the head moves back (SetHeadToFrameIndex): the newest frame becomes the one before
                    the current newest; false when it moves forward: the old head becomes the newest frame.
*/
// 0x83925328
void DataTracker::_SetHead(unsigned int head, bool reversing)
{
    if (!reversing)
    {
        _SetLastValidFrameIndex(GetHead());
    }
    else if (GetLastIndexWritten() != kInvalidFrameIndex)
    {
        _SetLastValidFrameIndex(GetFrameHeader(GetLastIndexWritten())->GetPrevIndex());
    }

    mSerializeState.mHeadFrameIndex = head;

    FrameHeader *headframe = GetFrameHeader(head);
    headframe->SetAlive(0);
    headframe->SetNumberOfSubframes(0);
    headframe->SetStoredSize(0);
    _RemoveFromBufferLists(head);

    if (!reversing)
    {
#line 1137
        XCORE_ASSERT(headframe->IsPinned() == false);
    }

    if (!reversing)
    {
        // Once the ring has wrapped, the frame before the reused one still points at it.
        if (mNumTimesFramesLooped > 0 && headframe->GetPrevIndex() != kInvalidFrameIndex)
            GetFrameHeader(headframe->GetPrevIndex())->SetNextIndex(kInvalidFrameIndex);

        headframe->SetPrevIndex(GetLastIndexWritten());
        headframe->SetNextIndex(kInvalidFrameIndex);
    }
    else
    {
        headframe->SetNextIndex(kInvalidFrameIndex);
    }
}

/**
  \brief Makes a frame the tail (the oldest frame), unlinking it from the frame before it unless that frame is
         pinned by the same pins.
*/
// 0x83921F78
void DataTracker::_SetTail(unsigned int tail)
{
#line 1163
    XCORE_ASSERT(tail < mSerializeState.mMaxFramesTracked);
    mSerializeState.mTailFrameIndex = tail;

    FrameHeader *tailframe = GetFrameHeader(tail);
    const unsigned int prev = tailframe->GetPrevIndex();
    if (prev != kInvalidFrameIndex)
    {
        FrameHeader *pprevframe = GetFrameHeader(prev);
        if (!pprevframe->IsPinned())
        {
            pprevframe->SetNextIndex(kInvalidFrameIndex);
            tailframe->SetPrevIndexInDB(kInvalidFrameIndex);
            tailframe->SetPrevIndex(kInvalidFrameIndex);
        }
        else if (pprevframe->GetPinSignature() != tailframe->GetPinSignature())
        {
            pprevframe->SetNextIndex(kInvalidFrameIndex);
            tailframe->SetPrevIndex(kInvalidFrameIndex);
        }
    }

    if (GetHead() != GetTail() && tailframe->GetNextIndex() != kInvalidFrameIndex)
    {
#line 1210
        XCORE_ASSERT(tailframe->IsAlive() == 1);
    }
}

/**
  \brief Moves the tail to the first live frame from minimumtail on that is newer than the current tail.
*/
// 0x839220A0
void DataTracker::_FixupTail(unsigned int minimumtail)
{
    const unsigned int tailframenumber = GetFrameHeader(GetTail())->GetFrameNumber();
    FrameHeader *pframe = GetFrameHeader(minimumtail);
    bool found = false;

    do
    {
        if (pframe->IsAlive() == 1 && pframe->GetFrameNumber() > tailframenumber)
        {
            found = true;
        }
        else
        {
            if (++minimumtail >= mSerializeState.mMaxFramesTracked)
                minimumtail = 0;
            pframe = GetFrameHeader(minimumtail);
        }
    }
    while (!found);

    _SetTail(minimumtail);
}

/**
  \brief Unlinks a frame from its data buffer's frame list.
*/
// 0x839221F8
void DataTracker::_RemoveFromBufferLists(unsigned int frame)
{
    FrameHeader *pframe = GetFrameHeader(frame);
    const unsigned int next = pframe->GetNextIndexInDB();
    const unsigned int prev = pframe->GetPrevIndexInDB();

    if (next != kInvalidFrameIndex)
        GetFrameHeader(next)->SetPrevIndexInDB(prev);
    if (prev != kInvalidFrameIndex)
        GetFrameHeader(prev)->SetNextIndexInDB(next);

    const unsigned int dbid = pframe->GetDBID();
#line 1280
    XCORE_ASSERT(dbid < FrameHeader::GetMaxBuffers());
    if (mLastFrameIndexInDataBuffer[dbid] == frame)
        mLastFrameIndexInDataBuffer[dbid] = prev;

    pframe->SetNextIndexInDB(kInvalidFrameIndex);
    pframe->SetPrevIndexInDB(kInvalidFrameIndex);
}

/**
  \brief Unlinks a frame from the frame list.
*/
// 0x83922358
void DataTracker::_RemoveFromIndexLists(unsigned int frame)
{
    FrameHeader *pframe = GetFrameHeader(frame);
    const unsigned int next = pframe->GetNextIndex();
    const unsigned int prev = pframe->GetPrevIndex();

    if (next != kInvalidFrameIndex)
    {
        FrameHeader *pnextframe = GetFrameHeader(next);
#line 1313
        XCORE_ASSERT(pnextframe->GetPrevIndex() == frame);
        pnextframe->SetPrevIndex(prev);
    }

    if (prev != kInvalidFrameIndex)
    {
        FrameHeader *pprevframe = GetFrameHeader(prev);
#line 1325
        XCORE_ASSERT(pprevframe->GetNextIndex() == frame);
        pprevframe->SetNextIndex(next);
    }

    pframe->SetNextIndex(kInvalidFrameIndex);
    pframe->SetPrevIndex(kInvalidFrameIndex);
}

/**
  \brief An empty data buffer header (all -1): the end marker of the data buffer phase.
*/
// 0x8391F548
DataTracker::Serializer_Implementation::DataBuffer_Header::DataBuffer_Header()
: mDataSize(-1),
  mDataLocation(-1),
  mDataBufferID(-1),
  mFrameNumber(-1),
  compressed_size(-1)
{
}

/**
  \brief The header of a frame's data: where it is stored and its frame number (the compressed size follows).
*/
// 0x8391F568
DataTracker::Serializer_Implementation::DataBuffer_Header::DataBuffer_Header(FrameHeader *pFrameHeader)
: mDataSize(pFrameHeader->GetStoredSize()),
  mDataLocation(pFrameHeader->GetLocation()),
  mDataBufferID(pFrameHeader->GetDBID()),
  mFrameNumber(pFrameHeader->GetFrameNumber()),
  compressed_size(-1)
{
}

// 0x83925500
DataTracker::Serializer::Serializer(DataTracker &dtracker, unsigned int startframenumber, unsigned int endframenumber)
{
    pImpl = new DataTracker::Serializer_Implementation(dtracker, startframenumber, endframenumber);
}

// 0x83925568
DataTracker::Serializer::~Serializer()
{
    delete pImpl;
}

// 0x83925580
int DataTracker::Serializer::Serialize(void *outbuffer, int outbuffersize)
{
    return pImpl->Serialize(outbuffer, outbuffersize);
}

// 0x839224D0
bool DataTracker::Serializer::IsFinished() const
{
    return pImpl->IsFinished();
}

/**
  \brief Prepares writing the frames of a frame number range: counts the data buffers to write (the range's
         frames, end frame included). A range that does not go forward leaves the serializer dormant.
*/
// 0x83922540
DataTracker::Serializer_Implementation::Serializer_Implementation(DataTracker &dtracker, unsigned int startframenumber, unsigned int endframenumber)
: mPhase(SerializationPhase_HeaderInformation),
  mDTracker(dtracker),
  mStartFrame(startframenumber),
  mEndFrame(endframenumber),
  mCurHeader(0),
  mCurWriteFrame(0),
  mEndWriteFrame(0),
  mNumBuffersWritten(0),
  mNumBuffersToWrite(0)
{
    if (startframenumber >= endframenumber)
    {
#line 1433
        XCORE_ASSERT_MSG(false, "Serializer_Implementation Assertion! Start Frame Number MUST be less than End Frame Number ... you can see the bind I'm in (Start = %d End = %d)\n", startframenumber, endframenumber);
        mPhase = SerializationPhase_Dormant;
    }
    else
    {
        mCurWriteFrame = mDTracker.GetClosestIndexToFrameNumber(mStartFrame, false);
        mEndWriteFrame = mDTracker.GetClosestIndexToFrameNumber(mEndFrame, false);
        mEndWriteFrame = mDTracker.ShuffleForward(mEndWriteFrame);

        ++mNumBuffersToWrite;
        for (unsigned int frame = mCurWriteFrame; frame != mEndWriteFrame; frame = mDTracker.ShuffleForward(frame))
            ++mNumBuffersToWrite;
    }
}

// 0x8391F5A8
DataTracker::Serializer_Implementation::~Serializer_Implementation()
{
}

// 0x8391F5B0
bool DataTracker::Serializer_Implementation::IsFinished() const
{
    switch (mPhase)
    {
        case SerializationPhase_HeaderInformation:
            return true;

        case SerializationPhase_FrameHeaders:
            return mDTracker.GetMaxNumberOfFramesTracked() - mCurHeader == 0;

        case SerializationPhase_DataBuffers:
            if (mNumBuffersWritten < mNumBuffersToWrite)
                return false;
            break;

        case SerializationPhase_Dormant:
            return true;
    }

    return true;
}

/**
  \brief Writes the next part of the serialization into a buffer: the tracker state, then chunks of frame headers,
         then the range's frames' data, each chunk with a header; a phase that runs out of room writes an end
         marker (a header of -1) and stops.
  \param outbuffer      Where to write.
  \param outbuffersize  The room there in bytes.
  \return               The number of bytes written.
*/
// 0x839226C8
int DataTracker::Serializer_Implementation::Serialize(void *outbuffer, int outbuffersize)
{
    char *out = static_cast<char *>(outbuffer);
    int remaining = outbuffersize;
    int written = 0;
    bool keepgoing = true;

#line 1503
    XCORE_PRINT("DataSys", "*\tDataTracker::Serialization Phase %d outsize(%d)\n", mPhase, outbuffersize);

    while (mPhase != SerializationPhase_Dormant && keepgoing)
    {
#line 1506
        XCORE_PRINT("DataSys", "*\tPhase %d remaining(%d)\n", mPhase, remaining);

        switch (mPhase)
        {
            case SerializationPhase_HeaderInformation:
            {
                if (outbuffersize - written >= (int)sizeof(SerializedState))
                {
                    // The tracker state of the range: its frames from the start (tail) to the end (head).
                    SerializedState outstate;
                    outstate.mMaxFramesTracked = mDTracker.mSerializeState.mMaxFramesTracked;
                    outstate.mTotalPinnedDataSize = mDTracker.mSerializeState.mTotalPinnedDataSize;
                    outstate.mHeadFrameIndex = mEndWriteFrame;
                    outstate.mTailFrameIndex = mCurWriteFrame;
                    outstate.mLastValidFrameIndex = mDTracker.ShuffleBack(mEndWriteFrame);
                    rw::core::stdc::MemCopy(out, &outstate, sizeof(outstate));

                    written += sizeof(outstate);
                    remaining -= sizeof(outstate);
                    mPhase = SerializationPhase_FrameHeaders;
                    out += sizeof(outstate);
                }
                else
                {
#line 1534
                    XCORE_ASSERT_MSG(false, "DataMan::Serialization! Not enough space to serialize out state! (need %d, got %d)", sizeof(SerializedState), outbuffersize);
                    written = 0;
                    mPhase = SerializationPhase_Dormant;
                }
                break;
            }

            case SerializationPhase_FrameHeaders:
            {
                const int headersize = sizeof(FrameHeader_Header);
                if (remaining >= headersize)
                {
                    // Room is kept for the end marker.
                    const int available = remaining - headersize;
                    bool wroteheaders = false;

                    if (available > headersize)
                    {
                        const int headersleft = mDTracker.GetMaxNumberOfFramesTracked() - mCurHeader;
                        const int maxsize = (int)((float)available * 0.8f);
                        int numheaders = maxsize / sizeof(FrameHeader);
                        if (numheaders > headersleft)
                            numheaders = headersleft;

                        if (numheaders > 0)
                        {
                            FrameHeader_Header frameheader_header;
                            frameheader_header.num_headers = numheaders;
                            rw::core::stdc::MemCopy(out, &frameheader_header, sizeof(frameheader_header));
                            FrameHeader_Header *pheader = reinterpret_cast<FrameHeader_Header *>(out);
                            out += headersize;
                            written += headersize;

                            const int size = sizeof(FrameHeader) * numheaders;
                            rw::core::stdc::MemCopy(out, mDTracker.GetFrameHeader(mCurHeader), size);
                            mCurHeader += numheaders;
                            pheader->compressed_size = size;
#line 1588
                            XCORE_PRINT("DataSys", "* Wrote %d headers into %d bytes\n", numheaders, size);

                            written += size;
                            remaining = available - size;
                            out += size;
                            wroteheaders = true;

                            if (IsFinished())
                                mPhase = SerializationPhase_DataBuffers;
                        }
                    }

                    if (!wroteheaders)
                    {
                        // Out of room: the end marker.
                        FrameHeader_Header frameheader_header;
                        frameheader_header.num_headers = -1;
                        rw::core::stdc::MemCopy(out, &frameheader_header, sizeof(frameheader_header));
                        remaining -= headersize;
                        written += headersize;
                        out += headersize;

#line 1617
                        XCORE_ASSERT_MSG(remaining > 0, "We must have written more than the buffer allowed! This is BAD (%d)\n", remaining);
                        keepgoing = false;
                    }
                }
                else
                {
                    xcore::ConsolePrintFunction("DataMan::SerializationPhase_FrameHeaders - Not enough buffer size to start with ... couldn't write the tombstone.  Bad (%d)\n", remaining);
                    keepgoing = false;
                }
                break;
            }

            case SerializationPhase_DataBuffers:
            {
                const int headersize = sizeof(DataBuffer_Header);
                if (remaining >= headersize)
                {
                    // Room is kept for the end marker.
                    const int available = remaining - headersize;
                    bool wrotebuffer = false;

                    if (available > headersize)
                    {
                        FrameHeader *pFrameHeader = mDTracker.GetFrameHeader(mCurWriteFrame);
                        const int maxsize = (int)((float)available * 0.8f);
                        const int framesize = pFrameHeader->GetStoredSize();

                        if (framesize <= maxsize)
                        {
                            DataBuffer_Header databuffer_header(pFrameHeader);
                            rw::core::stdc::MemCopy(out, &databuffer_header, sizeof(databuffer_header));
                            DataBuffer_Header *pheader = reinterpret_cast<DataBuffer_Header *>(out);
                            out += headersize;
                            written += headersize;

                            const int compressedsize = mDTracker.RetrieveFrameData(out, pFrameHeader);
                            pheader->compressed_size = compressedsize;
#line 1671
                            XCORE_PRINT("DataSys", "* Wrote buffer for frame %d from %d bytes into %d bytes\n", mCurWriteFrame, pFrameHeader->GetStoredSize(), compressedsize);

                            written += compressedsize;
                            remaining = available - compressedsize;
                            out += compressedsize;
                            wrotebuffer = true;
                            ++mNumBuffersWritten;
                            mCurWriteFrame = mDTracker.ShuffleForward(mCurWriteFrame);

                            if (IsFinished())
                                mPhase = SerializationPhase_Dormant;
                        }
                    }

                    if (!wrotebuffer)
                    {
                        // Out of room: the end marker.
                        DataBuffer_Header databuffer_header;
                        rw::core::stdc::MemCopy(out, &databuffer_header, sizeof(databuffer_header));
                        remaining -= headersize;
                        written += headersize;
                        out += headersize;
#line 1703
                        XCORE_ASSERT_MSG(remaining >= 0, "We must have written more than the buffer allowed! This is BAD\n");
                        keepgoing = false;
                    }
                }
                else
                {
                    xcore::ConsolePrintFunction("DataMan::SerializationPhase_DataBuffers - Not enough buffer size to start with ... couldn't write the tombstone.  Bad (%d)\n", remaining);
                    keepgoing = false;
                }
                break;
            }

            default:
                break;
        }
    }

#line 1722
    XCORE_PRINT("DataSys", "*\tDataTracker::Serialization Phase %d Wrote %d\n", mPhase, written);
    return written;
}

// 0x83922BD0
DataTracker::Deserializer::Deserializer(DataTracker &dtracker, unsigned int startframenumber, unsigned int endframenumber)
{
    pImpl = new DataTracker::Deserializer_Implementation(dtracker, startframenumber, endframenumber);
}

// 0x83925588
DataTracker::Deserializer::~Deserializer()
{
    delete pImpl;
}

// 0x83927A08
int DataTracker::Deserializer::Deserialize(void *inbuffer, int inbuffersize)
{
    return pImpl->Deserialize(inbuffer, inbuffersize);
}

// 0x83922C90
bool DataTracker::Deserializer::IsFinished() const
{
    return pImpl->IsFinished();
}

// 0x8391F620
DataTracker::Deserializer_Implementation::Deserializer_Implementation(DataTracker &dtracker, unsigned int startframenumber, unsigned int endframenumber)
: mDTracker(dtracker),
  mStartFrame(startframenumber),
  mEndFrame(endframenumber),
  mPhase(DataTracker::Serializer_Implementation::SerializationPhase_HeaderInformation),
  mCurHeader(0),
  mCurReadBuffer(0),
  mNumReadBuffers(endframenumber - startframenumber + 1)
{
}

// 0x8391F650
DataTracker::Deserializer_Implementation::~Deserializer_Implementation()
{
}

// 0x8391F658
bool DataTracker::Deserializer_Implementation::IsFinished() const
{
    switch (mPhase)
    {
        case DataTracker::Serializer_Implementation::SerializationPhase_HeaderInformation:
            return true;

        case DataTracker::Serializer_Implementation::SerializationPhase_FrameHeaders:
            return mDTracker.GetMaxNumberOfFramesTracked() - mCurHeader == 0;

        case DataTracker::Serializer_Implementation::SerializationPhase_DataBuffers:
            return mCurReadBuffer == mNumReadBuffers;

        case DataTracker::Serializer_Implementation::SerializationPhase_Dormant:
            return true;
    }

    return true;
}

/**
  \brief Reads the next part of what Serializer_Implementation::Serialize wrote back into the tracker; after the
         last data buffer the head and tail are set again to relink the restored frames.
  \param inbuffer      The serialized data.
  \param inbuffersize  Its size in bytes.
  \return              The number of bytes read.
*/
// 0x83926BC0
int DataTracker::Deserializer_Implementation::Deserialize(void *inbuffer, int inbuffersize)
{
    const char *in = static_cast<const char *>(inbuffer);
    int remaining = inbuffersize;
    int read = 0;
    bool keepgoing = true;

#line 1826
    XCORE_PRINT("DataSys", "*\tDataTracker::Deserialization Phase %d insize(%d)\n", mPhase, inbuffersize);

    while (mPhase != DataTracker::Serializer_Implementation::SerializationPhase_Dormant && keepgoing)
    {
        switch (mPhase)
        {
            case DataTracker::Serializer_Implementation::SerializationPhase_HeaderInformation:
            {
                rw::core::stdc::MemCopy(&mDTracker.mSerializeState, in, sizeof(SerializedState));
                read += sizeof(SerializedState);
                remaining -= sizeof(SerializedState);
                mPhase = DataTracker::Serializer_Implementation::SerializationPhase_FrameHeaders;
                in += sizeof(SerializedState);
                break;
            }

            case DataTracker::Serializer_Implementation::SerializationPhase_FrameHeaders:
            {
                DataTracker::Serializer_Implementation::FrameHeader_Header frameheader_header;
                rw::core::stdc::MemCopy(&frameheader_header, in, sizeof(frameheader_header));
                read += sizeof(frameheader_header);
                remaining -= sizeof(frameheader_header);
                in += sizeof(frameheader_header);

                if (frameheader_header.num_headers != -1)
                {
#line 1860
                    XCORE_PRINT("DataSys", "*\tFound %d Headers data\n", frameheader_header.num_headers);
                    rw::core::stdc::MemCopy(mDTracker.GetFrameHeader(mCurHeader), in, sizeof(FrameHeader) * frameheader_header.num_headers);
                    mCurHeader += frameheader_header.num_headers;
                    const int headerssize = frameheader_header.compressed_size;
#line 1868
                    XCORE_PRINT("DataSys", "* Read %d headers from %d bytes\n", frameheader_header.num_headers, headerssize);
                    read += headerssize;
                    remaining -= headerssize;
                    in += headerssize;

                    if (IsFinished())
                        mPhase = DataTracker::Serializer_Implementation::SerializationPhase_DataBuffers;
                }
                else
                {
                    // The end marker.
                    keepgoing = false;
                }
                break;
            }

            case DataTracker::Serializer_Implementation::SerializationPhase_DataBuffers:
            {
                if (remaining >= (int)sizeof(DataTracker::Serializer_Implementation::DataBuffer_Header))
                {
                    DataTracker::Serializer_Implementation::DataBuffer_Header databuffer_header;
                    rw::core::stdc::MemCopy(&databuffer_header, in, sizeof(databuffer_header));
                    read += sizeof(databuffer_header);
                    remaining -= sizeof(databuffer_header);
                    in += sizeof(databuffer_header);

                    if (databuffer_header.compressed_size != -1)
                    {
#line 1910
                        XCORE_PRINT("DataSys", "* Found data buffer (%d) %d compressed bytes\n", mCurReadBuffer, databuffer_header.compressed_size);
                        const int datasize = databuffer_header.compressed_size;
                        mDTracker._WriteDataToBuffer(databuffer_header.mDataBufferID, databuffer_header.mDataLocation, in, datasize);
                        read += datasize;
                        remaining -= datasize;
                        in += datasize;
                        ++mCurReadBuffer;

                        if (IsFinished())
                        {
                            mDTracker.SetTailToFrameIndex(mDTracker.GetTail());
                            mDTracker.SetHeadToFrameIndex(mDTracker.GetHead());
                            mPhase = DataTracker::Serializer_Implementation::SerializationPhase_Dormant;
                        }
                    }
                    else
                    {
                        // The end marker.
                        keepgoing = false;
                    }
                }
                else
                {
                    keepgoing = false;
                }
                break;
            }

            default:
                break;
        }
    }

    return read;
}

} // namespace DataSystem
