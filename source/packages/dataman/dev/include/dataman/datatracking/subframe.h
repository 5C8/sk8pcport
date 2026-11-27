// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The header of one data provider's data in a gathered frame of the data tracking system (DataSystem).

#ifndef DATAMAN_DATATRACKING_SUBFRAME_H
#define DATAMAN_DATATRACKING_SUBFRAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

namespace DataSystem {

/// The 4-byte header of one data provider's data in a gathered frame: its size, the provider id,
/// the padding before it and whether it is compressed (bit-fields; the setters assert the value fits).
class Subframe
{
    typedef unsigned int ProviderID_t;
public:
    static const unsigned int kSentinelSize;
private:
    unsigned int mSize : 19;
    unsigned int mProviderID : 5;
    unsigned int mAlignmentOffset : 7;
    unsigned int mIsCompressed : 1;

public:
    static void CheckSentinel(const char *framedata, int numsubframes);

    void CheckSentinel() const;

    void SetSize(unsigned int size)
    {
        mSize = size;
#line 43
        XCORE_ASSERT_MSG(mSize == size, "The bitfield isn't large enough to store this data!");
    }

    int GetSize() const
    {
        return mSize;
    }

    int GetAlignmentOffset() const;

    void SetProviderID(unsigned int providerID)
    {
        mProviderID = providerID;
#line 70
        XCORE_ASSERT_MSG(mProviderID == providerID, "The bitfield isn't large enough to store this data!");
    }

    void SetAlignmentOffset(unsigned int alignmentoffset)
    {
        mAlignmentOffset = alignmentoffset;
#line 81
        XCORE_ASSERT_MSG(mAlignmentOffset == alignmentoffset, "The bitfield isn't large enough to store this data!");
    }

    void SetIsCompressed(bool iscompressed)
    {
        mIsCompressed = iscompressed;
    }

    bool IsCompressed() const
    {
        return mIsCompressed;
    }

    unsigned int GetProviderID() const
    {
        return mProviderID;
    }

    void Init(unsigned int ProviderID, int size, unsigned int alignmentoffset, bool IsCompressed)
    {
        SetSize(size);
        SetProviderID(ProviderID);
        SetAlignmentOffset(alignmentoffset);
        SetIsCompressed(IsCompressed);
    }

    void SetSentinel();
};

} // namespace DataSystem

#endif // DATAMAN_DATATRACKING_SUBFRAME_H
