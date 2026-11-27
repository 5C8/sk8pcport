// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The static data tracker (DataSystem::StaticDataTracker): each data provider's rarely changing data, stored once
/// per version with the frame range the version is valid for.

#include "dataman/datatracking/databuffer.h"
#include "dataman/datatracking/datatracker.h"
#include "dataman/datatracking/staticdatatracker.h"
#include "xcore/impl/print.h"

namespace DataSystem {

enum
{
    /// The valid-to frame number of a version that is still current (all 25 bits set).
    kFrameNumberNotSet = 0x1FFFFFF
};

const int StaticDataTracker::Implementation::StaticDataHeader::kNumBitsInAlignment = 7;
const int StaticDataTracker::Implementation::PerProviderStaticDataInfo::MAX_STATIC_DATA_HEADERS_PER_PROVIDER = 32;

/**
  \brief Creates the tracker's state with no providers yet.
  \param datatracker   The frame tracker whose frame numbers the versions refer to.
  \param NumProviders  Unused.
*/
// 0x8392BA68
StaticDataTracker::Implementation::Implementation(const DataTracker &datatracker, int NumProviders)
: mDataTracker(datatracker),
  mMutex(NULL, true)
{
}

/**
  \brief Stores a new version of a provider's static data (see PerProviderStaticDataInfo::WriteStaticData).
*/
// 0x8392AE38
void StaticDataTracker::Implementation::WriteStaticData(unsigned int providerID, const void *data, const int size, unsigned int alignment)
{
    mMutex.Lock();
    PerProviderStaticDataInfo &providerdata = mPerProviderStaticData[providerID];
    providerdata.WriteStaticData(mDataTracker, data, size, alignment);
    mMutex.Unlock();
}

/**
  \brief Looks up the version of a provider's static data valid for a frame.
  \param providerID   The data provider.
  \param framenumber  The frame number.
  \return             The data (none when no version is that old).
*/
// 0x8392AEA0
IRestoreable::RestoreData::StaticFrameRestoreData StaticDataTracker::Implementation::GetStaticData(unsigned int providerID, unsigned int framenumber)
{
    IRestoreable::RestoreData::StaticFrameRestoreData staticdata;

    mMutex.Lock();
    staticdata = mPerProviderStaticData[providerID].GetStaticData(framenumber);
    mMutex.Unlock();

    return staticdata;
}

/**
  \brief An empty header: no data, valid from and to no frame.
*/
// 0x8391F6C8
StaticDataTracker::Implementation::StaticDataHeader::StaticDataHeader()
: mDataSize(0),
  mAlignmentRequired(0),
  mDataLocation(0),
  mFrameNumberValidFrom(kFrameNumberNotSet),
  mFrameNumberValidTo(kFrameNumberNotSet)
{
}

/**
  \brief The header of a new version, valid from a frame on (no end yet).
  \param framenumber   The first frame the version is valid for.
  \param datasize      The size of the data.
  \param datalocation  Where it is in the provider's data buffer.
  \param alignment     The alignment it needs.
*/
// 0x8391F700
StaticDataTracker::Implementation::StaticDataHeader::StaticDataHeader(unsigned int framenumber, unsigned int datasize, unsigned int datalocation, unsigned int alignment)
: mDataSize(datasize), mAlignmentRequired(alignment), mDataLocation(datalocation), mFrameNumberValidFrom(framenumber), mFrameNumberValidTo(kFrameNumberNotSet)
{
#line 89
    XCORE_ASSERT_MSG(mDataSize == datasize, "The bitfield isn't large enough to store this data!");
    XCORE_ASSERT_MSG(mDataLocation == datalocation, "The bitfield isn't large enough to store this data!");
    XCORE_ASSERT_MSG(mFrameNumberValidFrom == framenumber, "The bitfield isn't large enough to store this data!");
}

/**
  \brief The header of a version valid for a frame range.
  \param framenumberfrom  The first frame the version is valid for.
  \param framenumberto    The last one (kFrameNumberNotSet: still current).
  \param datasize         The size of the data.
  \param datalocation     Where it is in the provider's data buffer.
  \param alignment        The alignment it needs.
*/
// 0x8391F7E8
StaticDataTracker::Implementation::StaticDataHeader::StaticDataHeader(unsigned int framenumberfrom, unsigned int framenumberto, unsigned int datasize, unsigned int datalocation, unsigned int alignment)
: mDataSize(datasize), mAlignmentRequired(alignment), mDataLocation(datalocation), mFrameNumberValidFrom(framenumberfrom), mFrameNumberValidTo(framenumberto)
{
#line 101
    XCORE_ASSERT_MSG(mDataSize == datasize, "The bitfield isn't large enough to store this data!");
    XCORE_ASSERT_MSG(mDataLocation == datalocation, "The bitfield isn't large enough to store this data!");
    XCORE_ASSERT_MSG(mFrameNumberValidFrom == framenumberfrom, "The bitfield isn't large enough to store this data!");
    XCORE_ASSERT_MSG(mFrameNumberValidTo == framenumberto, "The bitfield isn't large enough to store this data!");
}

// 0x8391F8F8
unsigned int StaticDataTracker::Implementation::StaticDataHeader::GetDataSize() const
{
    return mDataSize;
}

// 0x8391F908
unsigned int StaticDataTracker::Implementation::StaticDataHeader::GetAlignmentRequired() const
{
    return mAlignmentRequired;
}

// 0x8391F918
unsigned int StaticDataTracker::Implementation::StaticDataHeader::GetDataLocation() const
{
    return mDataLocation;
}

// 0x8391F928
unsigned int StaticDataTracker::Implementation::StaticDataHeader::GetFrameNumberValidFrom() const
{
    return mFrameNumberValidFrom;
}

// 0x8391F938
unsigned int StaticDataTracker::Implementation::StaticDataHeader::GetFrameNumberValidTo() const
{
    return mFrameNumberValidTo;
}

/**
  \brief Ends the version's validity at a frame.
*/
// 0x8391F948
void StaticDataTracker::Implementation::StaticDataHeader::SetFrameNumberValidTo(unsigned int framenumber)
{
    mFrameNumberValidTo = framenumber;
#line 130
    XCORE_ASSERT_MSG(mFrameNumberValidTo == framenumber, "The bitfield isn't large enough to store this data!");
}

// 0x83929F30
StaticDataTracker::Implementation::PerProviderStaticDataInfo::PerProviderStaticDataInfo()
: mDataBuffer(NULL),
  mWriteLocation(0),
  mLastDataRestored(NULL)
{
}

// 0x83929168
StaticDataTracker::Implementation::PerProviderStaticDataInfo::~PerProviderStaticDataInfo()
{
    Purge();
}

// 0x8391F9A8
bool StaticDataTracker::Implementation::PerProviderStaticDataInfo::IsInited() const
{
    return mDataBuffer != NULL;
}

/**
  \brief Creates the provider's data buffer and room for its headers.
  \param databuffersize  The size of the data buffer.
*/
// 0x83929FA8
void StaticDataTracker::Implementation::PerProviderStaticDataInfo::Init(unsigned int databuffersize)
{
    Purge();
    mDataBuffer = new DataBuffer(databuffersize);
    mWriteLocation = 0;
    mStaticDataHeaders.reserve(MAX_STATIC_DATA_HEADERS_PER_PROVIDER);
}

/**
  \brief Frees the data buffer and forgets every version.
*/
// 0x83928B90
void StaticDataTracker::Implementation::PerProviderStaticDataInfo::Purge()
{
    if (mDataBuffer != NULL)
    {
        delete mDataBuffer;
        mDataBuffer = NULL;
    }

    mStaticDataHeaders.erase(mStaticDataHeaders.begin(), mStaticDataHeaders.end());
    mWriteLocation = 0;
}

/**
  \brief Finds the newest version valid from the frame or before.
  \param framenumber  The frame number.
  \return             The version's data, flagged when it differs from the data returned last time (none when
                      every version is newer).
*/
// 0x83926E78
IRestoreable::RestoreData::StaticFrameRestoreData StaticDataTracker::Implementation::PerProviderStaticDataInfo::GetStaticData(unsigned int framenumber)
{
    IRestoreable::RestoreData::StaticFrameRestoreData staticdata;

    for (StaticDataHeaderContainer_t::reverse_iterator it = mStaticDataHeaders.rbegin(); it != mStaticDataHeaders.rend(); ++it)
    {
        if (it->GetFrameNumberValidFrom() <= framenumber)
        {
            staticdata.datasize = it->GetDataSize();
            staticdata.pdata = mDataBuffer->GetData() + it->GetDataLocation();
            staticdata.IsDataDifferent = staticdata.pdata != mLastDataRestored;
            mLastDataRestored = staticdata.pdata;
            break;
        }
    }

    return staticdata;
}

/**
  \brief Stores a new version of the provider's static data, valid from the newest frame on, and ends the previous
         version at the frame before. When the buffer is full, the versions still needed (valid up to the oldest
         tracked frame or later) are first copied into a new buffer big enough for the new data too.
  \param datatracker  The frame tracker (frame numbers).
  \param data         The data.
  \param size         Its size in bytes.
  \param alignment    The alignment it needs in the buffer.
*/
// 0x8392A040
void StaticDataTracker::Implementation::PerProviderStaticDataInfo::WriteStaticData(const DataTracker &datatracker, const void *data, const int size, unsigned int alignment)
{
    if (!IsInited())
        Init(size);

    // The previous version ends with the frame before the newest one.
    if (!mStaticDataHeaders.empty())
    {
        const unsigned int lastframenumber = datatracker.GetFrameNumber(datatracker.ShuffleBack(datatracker.GetLastIndexWritten()));
        mStaticDataHeaders.back().SetFrameNumberValidTo(lastframenumber);
    }

    int writelocation = mWriteLocation + mDataBuffer->GetAlignmentOffset(alignment, 0);

    if (writelocation >= mDataBuffer->GetBufferSize())
    {
        // Out of room: copy the versions still in use into a new buffer.
        DataBuffer *newbuffer = new DataBuffer(writelocation + size);
        StaticDataHeaderContainer_t newheaders;
        newheaders.reserve(MAX_STATIC_DATA_HEADERS_PER_PROVIDER);

        const unsigned int oldestframenumber = datatracker.GetFrameNumber(datatracker.GetTail());
        writelocation = 0;

        for (StaticDataHeaderContainer_t::iterator it = mStaticDataHeaders.begin(); it != mStaticDataHeaders.end(); ++it)
        {
            bool inuse = false;
            const unsigned int validto = it->GetFrameNumberValidTo();
            if (validto == kFrameNumberNotSet || validto >= oldestframenumber)
                inuse = true;

            if (inuse)
            {
                const int newlocation = writelocation + newbuffer->GetAlignmentOffset(it->GetAlignmentRequired(), 0);
                StaticDataHeader newheader(it->GetFrameNumberValidFrom(), validto, it->GetDataSize(), newlocation, it->GetAlignmentRequired());
#line 319
                XCORE_ASSERT_MSG(!newheaders.full(), "This means that the static data headers are full, you've submitted too much too often. See Jon Lawlor\n");
                newheaders.push_back(newheader);
                writelocation = newlocation + newbuffer->WriteData(newlocation, mDataBuffer->GetData(it->GetDataLocation()), it->GetDataSize());
            }
        }

        mStaticDataHeaders = newheaders;
        delete mDataBuffer;
        mDataBuffer = newbuffer;
    }

    mWriteLocation = writelocation;

    // The header takes the location before the alignment padding is added.
    const StaticDataHeader header(datatracker.GetLastFrameNumberInBuffer(), size, mWriteLocation, alignment);
    mWriteLocation += mDataBuffer->GetAlignmentOffset(alignment, 0);
    mWriteLocation += mDataBuffer->WriteData(mWriteLocation, data, size);

#line 349
    XCORE_ASSERT_MSG(!mStaticDataHeaders.full(), "This means that the static data headers are full, you've submitted too much too often. See Jon Lawlor\n");
    mStaticDataHeaders.push_back(header);

    // Check the headers: frame numbers increase, and only the last version is still current.
    if (mStaticDataHeaders.size() > 1)
    {
        StaticDataHeaderContainer_t::iterator previous = mStaticDataHeaders.begin();
        StaticDataHeaderContainer_t::iterator it = previous;

        for (++it; it != mStaticDataHeaders.end(); ++it)
        {
#line 366
            XCORE_ASSERT_MSG(previous->GetFrameNumberValidFrom() < it->GetFrameNumberValidFrom(), "Static Data Header Assumption invalidated : Frame Numbers must increase in the buffer\n");

            if (it + 1 != mStaticDataHeaders.end())
            {
#line 371
                XCORE_ASSERT_MSG(it->GetFrameNumberValidTo() != kFrameNumberNotSet, "Static Data Header Assumption invalidated : Valid TO Frame number MUST be set when this ISN'T the last frame in the buffer\n");
            }
            else
            {
#line 376
                XCORE_ASSERT_MSG(it->GetFrameNumberValidTo() == kFrameNumberNotSet, "Static Data Header Assumption invalidated : Valid TO Frame number MUST NOT be set when this IS the last frame in the buffer\n");
            }

            previous = it;
        }
    }
}

// 0x8392BAF8
StaticDataTracker::StaticDataTracker(const DataTracker &datatracker, int NumProviders)
{
    mpImpl = new StaticDataTracker::Implementation(datatracker, NumProviders);
}

/**
  \brief Frees the tracker's state (the pointer is left as it is).
*/
// 0x8392BD88
void StaticDataTracker::Purge()
{
    delete mpImpl;
}

// 0x8392AF40
void StaticDataTracker::WriteStaticData(unsigned int providerID, const void *data, const int size, unsigned int alignment)
{
    mpImpl->WriteStaticData(providerID, data, size, alignment);
}

// 0x8392AFA8
IRestoreable::RestoreData::StaticFrameRestoreData StaticDataTracker::GetStaticData(unsigned int providerID, unsigned int framenumber)
{
    return mpImpl->GetStaticData(providerID, framenumber);
}

// 0x83922C98
StaticDataTracker::Serializer::Serializer(StaticDataTracker &sdtracker, unsigned int startframenumber, unsigned int endframenumber)
{
    pImpl = new StaticDataTracker::Serializer_Implementation(sdtracker, startframenumber, endframenumber);
}

// 0x839255B8
StaticDataTracker::Serializer::~Serializer()
{
    delete pImpl;
}

// 0x83922D40
int StaticDataTracker::Serializer::Serialize(void *outbuffer, int outbuffersize)
{
    return pImpl->Serialize(outbuffer, outbuffersize);
}

// 0x83922D48
bool StaticDataTracker::Serializer::IsFinished() const
{
    return pImpl->IsFinished();
}

// 0x8391F9E8
StaticDataTracker::Serializer_Implementation::Serializer_Implementation(StaticDataTracker &sdtracker, unsigned int startframenumber, unsigned int endframenumber)
: mSDTracker(sdtracker),
  mStartFrame(startframenumber),
  mEndFrame(endframenumber),
  mPhase(SerializationPhase_Dormant)
{
}

// 0x8391FA00
StaticDataTracker::Serializer_Implementation::~Serializer_Implementation()
{
}

// 0x8391FA08
bool StaticDataTracker::Serializer_Implementation::IsFinished() const
{
    return true;
}

/**
  \brief Writes the static data of the frame range (not implemented in this version: writes nothing).
  \return  The number of bytes written (0).
*/
// 0x8391FA10
int StaticDataTracker::Serializer_Implementation::Serialize(void *outbuffer, int outbuffersize)
{
    int written = 0;

#line 514
    XCORE_PRINT("DataSys", "*\tDataSystem::StaticDataTracker::Serialization Phase %d outsize(%d)\n", mPhase, outbuffersize);

    while (mPhase != SerializationPhase_Dormant && outbuffersize > 0)
    {
#line 517
        XCORE_PRINT("DataSys", "*\tPhase %d remaining(%d)\n", mPhase, outbuffersize);
    }

#line 526
    XCORE_PRINT("DataSys", "*\tDataSystem::StaticDataTracker::Serialization Phase %d Wrote %d\n", mPhase, written);
    return written;
}

} // namespace DataSystem
