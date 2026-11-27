// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The header of one tracked frame in the data tracking system (DataSystem): where the frame's data
/// is stored, its neighbours in the frame and data buffer lists, its pins and its frame number.

#ifndef DATAMAN_DATATRACKING_FRAMEHEADER_H
#define DATAMAN_DATATRACKING_FRAMEHEADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"
#include "dataman/datatracking/util/datatracking_util.h"

namespace DataSystem {

// The frame index of no frame: the end of a frame list (16-bit frame indices).
static const unsigned int kInvalidFrameIndex = 0xffffu;

/// The 20-byte header of a tracked frame (bit-fields): the size, data buffer and location of its
/// data, the previous/next frame in time and in its data buffer (frame indices), the pin signature
/// (one bit per pinmask that keeps the frame from being overwritten), its frame number, the number
/// of subframes (data providers' data) in it and whether it holds a live frame.
class FrameHeader
{
public:
    static const unsigned int kNumBitsInDBID = 10;
    static const unsigned int kNumBitsInPinSignature = 4;
    static const unsigned int kNumBitsInDataLocation = 18;
    static const int kSentinelSize = 8;
private:
    unsigned int mDataStoredSize : 18;
    unsigned int mDataBufferID : 10;
    unsigned int mPinSignature : 4;
    unsigned int mDataLocation : 18;
    unsigned int mNextFrameIndex : 16;
    unsigned int mPrevFrameIndex : 16;
    unsigned int mNextFrameInDB : 16;
    unsigned int mPrevFrameInDB : 16;
    unsigned int mFrameNumber : 25;
    unsigned int mNumSubframes : 6;
    unsigned int mIsAlive : 1;

public:
    FrameHeader()
    {
        Init();
    }

    /**
      \brief Resets the header to an empty frame: dead, unpinned, no data, frame number 0, at the start of
             data buffer 0 and in no frame list.
    */
    void Init()
    {
        SetAlive(0);
        ForceUnpin();
        SetNumberOfSubframes(0);
        SetStoredSize(0);
        mDataLocation = 0;
        SetFrameNumber(0);
        SetDBID(0);
        SetNextIndex(kInvalidFrameIndex);
        SetPrevIndex(kInvalidFrameIndex);
        SetNextIndexInDB(kInvalidFrameIndex);
        SetPrevIndexInDB(kInvalidFrameIndex);
    }

    /**
      \brief Whether the frame's data overlaps the buffer region [location, extent).
      \param location  The start of the region.
      \param extent    The end of the region (exclusive); greater than location.
      \return          true if the data starts inside the region or ends after its start.
    */
    bool IsInRegion(unsigned int location, unsigned int extent) const
    {
        bool overlaps = false;
#line 70
        XCORE_ASSERT(location < extent);

        const unsigned int start = mDataLocation;
        const unsigned int end = start + mDataStoredSize;

        // Data starting after the region's start overlaps it if it starts before the region's end;
        // otherwise it overlaps if it ends after the region's start.
        if (start > location)
        {
            if (start < extent)
                overlaps = true;
        }
        else if (end >= extent)
        {
            overlaps = true;
        }
        else if (end > location)
        {
            overlaps = true;
        }

        return overlaps;
    }

    void SetNumberOfSubframes(unsigned int numsubframes)
    {
        mNumSubframes = numsubframes;
#line 107
        XCORE_ASSERT_MSG(mNumSubframes == numsubframes, "The bitfield isn't large enough to store this data!");
    }

    void AddSubframe(unsigned int);

    unsigned int GetNumSubframes() const
    {
        return mNumSubframes;
    }

    /**
      \brief Marks the frame live (1) or dead (0); a dead frame loses its pins.
    */
    void SetAlive(unsigned int alive)
    {
#line 139
        XCORE_ASSERT((alive == 0) || (alive == 1));
        mIsAlive = alive;

        if (!mIsAlive)
            ForceUnpin();
    }

    void SetStoredSize(unsigned int storedsize)
    {
        mDataStoredSize = storedsize;
#line 156
        XCORE_ASSERT_MSG(mDataStoredSize == storedsize, "The bitfield isn't large enough to store this data!");
    }

    unsigned int GetStoredSize() const
    {
        return mDataStoredSize;
    }

    void IncreaseSize(const unsigned int);

    bool IsAlive() const
    {
        return mIsAlive;
    }

    /**
      \brief Sets where the frame's data starts in its data buffer, rounded up to 4 bytes; a location past
             the end of the buffer moves the frame to the start of the next data buffer.
      \param location  The byte offset in the current data buffer.
      \param numDBs    The number of data buffers (the buffer after the last one is the first).
    */
    void SetLocation(unsigned int location, const unsigned int numDBs)
    {
        if (location % 4 != 0)
            location += 4 - location % 4;

        if (location >= GetMaxBufferSize())
        {
            location = 0;
            IncDBID(numDBs);
        }

        mDataLocation = location;
    }

    unsigned int GetLocation() const
    {
        return mDataLocation;
    }

    static unsigned int GetMaxBufferSize()
    {
        return 1 << kNumBitsInDataLocation;
    }

    static unsigned int GetMaxFrames()
    {
        return 0x10000;
    }

    static unsigned int GetMaxBuffers()
    {
        return 1 << kNumBitsInDBID;
    }

    static unsigned int GetMaxPins();

    /**
      \brief Pins the frame for one pinmask (a single bit) so it is not overwritten.
    */
    void Pin(const unsigned int pinmask)
    {
#line 260
        XCORE_ASSERT((mPinSignature & pinmask) != 1);
        XCORE_ASSERT(pinmask < static_pow2<kNumBitsInPinSignature>::value);
        XCORE_ASSERT(BitCount(pinmask) == 1);

        mPinSignature |= pinmask;
    }

    /**
      \brief Removes the pins of pinmask (which must be set) from the frame; 0 does nothing.
    */
    void Unpin(const unsigned int pinmask)
    {
        if (pinmask != 0)
        {
#line 278
            XCORE_ASSERT(IsPinned(pinmask) == true);
            mPinSignature ^= pinmask;
        }
    }

    const unsigned int GetPinSignature() const
    {
        return mPinSignature;
    }

    void ForceUnpin()
    {
        mPinSignature = 0;
    }

    const unsigned int GetFrameNumber() const
    {
        return mFrameNumber;
    }

    const bool IsPinned() const
    {
        return mPinSignature != 0;
    }

    const bool IsPinned(const unsigned int pinmask) const
    {
        return (mPinSignature & pinmask) != 0;
    }

    void SetDBID(const unsigned int dbID)
    {
#line 344
        XCORE_ASSERT(dbID < FrameHeader::GetMaxBuffers());
        mDataBufferID = dbID;
    }

    /**
      \brief Moves the frame to the start of the next data buffer, or of the first one after loopat buffers.
    */
    void IncDBID(const unsigned int loopat)
    {
        if (mDataBufferID + 1 >= loopat)
            mDataBufferID = 0;
        else
            SetDBID(mDataBufferID + 1);
        mDataLocation = 0;
    }

    void SetPrevIndex(const unsigned int prev)
    {
#line 377
        XCORE_ASSERT(prev <= kInvalidFrameIndex);
        mPrevFrameIndex = prev;
    }

    void SetPrevIndexInDB(const unsigned int prev)
    {
#line 388
        XCORE_ASSERT(prev <= kInvalidFrameIndex);
        mPrevFrameInDB = prev;
    }

    void SetNextIndexInDB(const unsigned int next)
    {
#line 399
        XCORE_ASSERT(next <= kInvalidFrameIndex);
        mNextFrameInDB = next;
    }

    const unsigned int GetPrevIndex() const
    {
        return mPrevFrameIndex;
    }

    void SetNextIndex(const unsigned int next)
    {
#line 418
        XCORE_ASSERT(next <= kInvalidFrameIndex);
        mNextFrameIndex = next;
    }

    const unsigned int GetNextIndex() const
    {
        return mNextFrameIndex;
    }

    const unsigned int GetDBID() const
    {
        return mDataBufferID;
    }

    const unsigned int GetNextIndexInDB() const
    {
        return mNextFrameInDB;
    }

    const unsigned int GetPrevIndexInDB() const
    {
        return mPrevFrameInDB;
    }

    void SetFrameNumber(unsigned int framenum)
    {
        mFrameNumber = framenum;
#line 463
        XCORE_ASSERT_MSG(mFrameNumber == framenum, "The bitfield isn't large enough to store this data!");
    }

    void SetSentinel();

    void CheckSentinel() const;

    void CheckIntegrity() const;
};

} // namespace DataSystem

#endif // DATAMAN_DATATRACKING_FRAMEHEADER_H
