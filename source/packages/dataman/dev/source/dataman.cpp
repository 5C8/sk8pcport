// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data manager (DataSystem::DataMan) and the serialization of its recorded frames (DataSystem::Serialization).

#include "dataman/dataman.h"
#include "dataman/dataprovider.h"
#include "dataman/dataprovidermanager.h"
#include "dataman/datatracking/databuffer.h"
#include "dataman/datatracking/datatracker.h"
#include "dataman/datatracking/staticdatatracker.h"
#include "dataman/datatracking/subframe.h"
#include "dataman/iprovideable.h"
#include "job_manager/job_scheduler.h"
#include "rw/core/stdc/string.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "xcore/impl/print.h"

// Version of the serialized stream: the first 4 bytes Serialize writes, the only version Deserialize accepts.
static const int kDataSystemVersionNumber = 1;

namespace DataSystem {

/**
  \brief Creates the data tracker (the frame store), the static data tracker, the provider manager and the
         buffer the providers submit into; compression and submissions start enabled.
  \param jobscheduler          The job scheduler the providers' compression jobs run on.
  \param memCpyJobEntryPoint   Entry point of the memory copy job.
  \param NumProviders          The number of data providers to reserve room for.
  \param RAMremaining          The memory the data tracker should leave free.
  \param NumFrames             The number of frames to track.
  \param desiredsize           The desired size of the frame store.
  \param tempbufsize           The size of the submission buffer.
  \param pinratio              The share of the frame store that pinned frames may use.
*/
// 0x8392BBD8
DataMan::DataMan(EA::Jobs::JobScheduler &jobscheduler, const EA::Jobs::EntryPoint &memCpyJobEntryPoint, int NumProviders, int RAMremaining, unsigned int NumFrames, unsigned int desiredsize, unsigned int tempbufsize, float pinratio)
: mJobScheduler(jobscheduler),
  mMemCpyJobEntryPoint(memCpyJobEntryPoint),
  mMutex(NULL, true),
  mLockedForSerialization(0)
{
    mDataTracker = new DataTracker(RAMremaining, NumFrames, desiredsize, tempbufsize, pinratio);
    mStaticDataTracker = new StaticDataTracker(*mDataTracker, NumProviders);
    mDataProviderManager = new DataProviderManager(jobscheduler, NumProviders);
    mSubmissionBuffer = new DataBuffer(tempbufsize);
    mLastFrameSize = 0;
    mCompressionEnabledState = kCompressionEnabledState_CompressionEnabled;
    mSubmissionsAllowedState = kSubmissionsAllowedState_AllowSubmissions;
}

/**
  \brief Readies the data tracker for recording.
*/
// 0x8392A728
void DataMan::Ready()
{
    mDataTracker->Ready();
}

/**
  \brief Deletes the data tracker, the static data tracker, the provider manager and the submission buffer.
*/
// 0x8392BEE8
void DataMan::Purge()
{
    delete mDataTracker;
    delete mStaticDataTracker;
    delete mDataProviderManager;
    delete mSubmissionBuffer;
    mDataTracker = NULL;
    mStaticDataTracker = NULL;
    mDataProviderManager = NULL;
    mSubmissionBuffer = NULL;
}

/**
  \brief Drops every recorded frame (under the lock).
*/
// 0x8392A730
void DataMan::Reset()
{
    EA::Thread::AutoMutex lock(mMutex);
    mDataTracker->ResetSystem();
}

// 0x8391F248
void DataMan::IgnoreSubmissions()
{
    mSubmissionsAllowedState = kSubmissionsAllowedState_IgnoreSubmissions;
}

// 0x8391F258
void DataMan::AllowSubmissions()
{
    mSubmissionsAllowedState = kSubmissionsAllowedState_AllowSubmissions;
}

// 0x8391F268
void DataMan::EnableCompression()
{
    mCompressionEnabledState = kCompressionEnabledState_CompressionEnabled;
}

// 0x8391F278
void DataMan::DisableCompression()
{
    mCompressionEnabledState = kCompressionEnabledState_CompressionDisabled;
}

/**
  \brief Whether a recorded frame can be restored: no deserialization is running and a frame was recorded.
  \return  True when RestoreData may be called.
*/
// 0x839213C8
bool DataMan::IsRestoreAllowed() const
{
    return mLockedForSerialization.GetValue() == 0 && mDataTracker->GetHead() != mDataTracker->GetTail();
}

/**
  \brief Blocks restoring while a Deserializer reads data in (counted: deserializers may nest).
*/
// 0x8391F288
void DataMan::LockWhileDeserializing()
{
    mLockedForSerialization.Increment();
}

/**
  \brief Releases one LockWhileDeserializing.
*/
// 0x8391F2B0
void DataMan::UnlockFromDeserializing()
{
    mLockedForSerialization.Decrement();
}

/**
  \brief Creates a data provider (see DataProviderManager::RequestProvider).
  \param id                    The provider's id.
  \param irestoreable          The object the provider restores data to.
  \param iprovideable          The object the provider gathers data from.
  \param required_buffer_size  The size of the provider's buffers.
  \return                      The new provider.
*/
// 0x83929908
DataProvider *DataMan::RequestProvider(unsigned int id, IRestoreable *irestoreable, IProvideable *iprovideable, unsigned int required_buffer_size)
{
    return mDataProviderManager->RequestProvider(id, irestoreable, iprovideable, required_buffer_size);
}

/**
  \brief Deletes a data provider made by RequestProvider.
  \param pdataprovider  The provider.
*/
// 0x83929058
void DataMan::DeleteProvider(DataProvider *pdataprovider)
{
    mDataProviderManager->DeleteProvider(pdataprovider);
}

/**
  \brief Has every provider gather its data into the submission buffer and, while submissions are allowed,
         stores it as a new frame; the next submission frame gets the next frame number.
*/
// 0x8392B658
void DataMan::GatherAllData()
{
#line 179
    PROFILE_FUNCTION();
    FrameHeader *pFrameHeader = mDataTracker->GetSubmissionFrame();
    const unsigned int frameNumber = pFrameHeader->GetFrameNumber();
    DataProviderManager::GatherAllDataInfo info = mDataProviderManager->GatherAllData(mSubmissionBuffer, mStaticDataTracker, mCompressionEnabledState == kCompressionEnabledState_CompressionEnabled);

    switch (mSubmissionsAllowedState)
    {
        case kSubmissionsAllowedState_IgnoreSubmissions:
            // The gathered data is dropped.
            mSubmissionBuffer->Init();
            break;

        case kSubmissionsAllowedState_AllowSubmissions:
            mLastFrameSize = mSubmissionBuffer->GetStreamedDataSize();
            pFrameHeader->SetNumberOfSubframes(info.NumSubFrames);
            pFrameHeader->SetStoredSize(mLastFrameSize);
            mDataTracker->AddFrame(pFrameHeader, mSubmissionBuffer, info.UncompressedSize, mMutex);
            mSubmissionBuffer->Init();
            mDataTracker->GetSubmissionFrame()->SetFrameNumber(frameNumber + 1);
            break;
    }
}

/**
  \brief Restores the recorded frame closest to a frame number: the sub frames of that frame and of the frame
         before it are handed to their providers' restore buffers, then every provider restores.
  \param FrameNumber  The frame number to restore.
  \param Percentage   Passed to the providers' restore.
  \param DataRate     Passed to the providers' restore.
  \param IsRewinding  Whether playback is going backwards.
*/
// 0x8392B798
void DataMan::RestoreData(unsigned int FrameNumber, float Percentage, float DataRate, bool IsRewinding)
{
    FrameHeader *pFrameHeaders[2];
    const char *RestoredBuffers[2];

    // Find the two frames and their data under the lock; the data itself is not moved by recording.
    mMutex.Lock();
    const unsigned int frameIndex = mDataTracker->GetClosestIndexToFrameNumber(FrameNumber, false);
    pFrameHeaders[0] = mDataTracker->GetFrameHeader(frameIndex);
    pFrameHeaders[1] = mDataTracker->GetFrameHeader(mDataTracker->ShuffleBack(frameIndex));
    RestoredBuffers[0] = mDataTracker->GetFrameData(pFrameHeaders[0]);
    RestoredBuffers[1] = mDataTracker->GetFrameData(pFrameHeaders[1]);
    mMutex.Unlock();

    for (int frame = 0; frame < 2; ++frame)
    {
        // A frame's data is its sub frames, each a Subframe header followed by the provider's data.
        const char *source = RestoredBuffers[frame];
        const unsigned int numSubframes = pFrameHeaders[frame]->GetNumSubframes();
        for (unsigned int subframe = 0; subframe < numSubframes; ++subframe)
        {
            const Subframe *pSubframe = reinterpret_cast<const Subframe *>(source);
            source += sizeof(Subframe);
            source += mDataProviderManager->PrepareRestore(pSubframe->GetProviderID(), pSubframe, source, frame);
        }
    }

    mDataProviderManager->RestoreAll(mStaticDataTracker, FrameNumber, Percentage, DataRate, IsRewinding);
}

/**
  \brief The frame number of the recorded frame before a frame.
  \param FrameNumber  The frame number.
  \return             The previous frame number.
*/
// 0x83925F80
unsigned int DataMan::GetPreviousFrameNumber(unsigned int FrameNumber) const
{
    return SkipBackward(FrameNumber, 1);
}

/**
  \brief The frame number of the recorded frame after a frame.
  \param FrameNumber  The frame number.
  \return             The next frame number.
*/
// 0x83925F88
unsigned int DataMan::GetNextFrameNumber(unsigned int FrameNumber) const
{
    return SkipForward(FrameNumber, 1);
}

/**
  \brief Steps forward through the recorded frames, stopping before the submission frame.
  \param StartingFrameNumber  The frame number to start from.
  \param NumFrames            The number of frames to step.
  \return                     The frame number reached.
*/
// 0x83923D10
unsigned int DataMan::SkipForward(unsigned int StartingFrameNumber, unsigned int NumFrames) const
{
    EA::Thread::AutoMutex lock(mMutex);
    unsigned int frameIndex = mDataTracker->GetClosestIndexToFrameNumber(StartingFrameNumber, false);
    for (unsigned int i = NumFrames; i != 0; --i)
    {
        const unsigned int nextIndex = mDataTracker->ShuffleForward(frameIndex);
        // The head is the frame being submitted, not a recorded one.
        if (nextIndex != mDataTracker->GetHead())
            frameIndex = nextIndex;
    }
    return mDataTracker->GetFrameNumber(frameIndex);
}

/**
  \brief Steps backward through the recorded frames, stopping at the oldest.
  \param StartingFrameNumber  The frame number to start from.
  \param NumFrames            The number of frames to step.
  \return                     The frame number reached.
*/
// 0x83923E60
unsigned int DataMan::SkipBackward(unsigned int StartingFrameNumber, unsigned int NumFrames) const
{
    EA::Thread::AutoMutex lock(mMutex);
    unsigned int frameIndex = mDataTracker->GetClosestIndexToFrameNumber(StartingFrameNumber, false);
    for (unsigned int i = NumFrames; i != 0; --i)
        frameIndex = mDataTracker->ShuffleBack(frameIndex);
    return mDataTracker->GetFrameNumber(frameIndex);
}

/**
  \brief The frame number of the newest recorded frame.
  \return  The frame number, 0 when nothing was recorded.
*/
// 0x83923FA0
unsigned int DataMan::GetLastFrameNumberWritten() const
{
    EA::Thread::AutoMutex lock(mMutex);
    return mDataTracker->GetLastFrameNumberInBuffer();
}

/**
  \brief The frame number of the oldest recorded frame.
  \return  The frame number.
*/
// 0x83921420
unsigned int DataMan::GetOldestFrameNumberWritten() const
{
    EA::Thread::AutoMutex lock(mMutex);
    return mDataTracker->GetFrameNumber(mDataTracker->GetTail());
}

/**
  \brief Drops all recorded frames except the newest ones (under the lock).
  \param numframesfromlasttokeep  The number of newest frames to keep.
*/
// 0x83925F90
void DataMan::EraseAllButLastNFrames(int numframesfromlasttokeep)
{
    EA::Thread::AutoMutex lock(mMutex);
    mDataTracker->EraseAllButLastNFrames(numframesfromlasttokeep);
}

namespace Serialization {

class Deserializer_Implementation;

/// Implementation of Serializer (24 bytes). Each Serialize call continues in the current phase and returns the bytes it
/// wrote: the version number, the header (start and end frame), the data tracker frames, the static data, then the
/// end (the data tracker serializer is freed) and dormant.
class Serializer_Implementation
{
public:
    /// Header of the stream after the version number: the first and last frame serialized (8 bytes).
    struct SerializationHeader
    {
        unsigned int StartFrameNumber;
        unsigned int EndFrameNumber;
    };

    /// The step Serialize is in.
    enum SerializationPhase
    {
        SerializationPhase_VersionNumber = 0,
        SerializationPhase_Header = 1,
        SerializationPhase_DataTracker = 2,
        SerializationPhase_StaticData = 3,
        SerializationPhase_End = 4,
        SerializationPhase_Dormant = 5,
    };

private:
    DataSystem::DataMan &mDMan;
    unsigned int mStartFrame;
    unsigned int mEndFrame;
    Serializer_Implementation::SerializationPhase mPhase;
    DataSystem::DataTracker::Serializer *pDataTrackerSerializer;
    DataSystem::StaticDataTracker::Serializer *pStaticDataTrackerSerializer;

public:
    Serializer_Implementation(DataSystem::DataMan &dman, unsigned int startframenumber, unsigned int endframenumber);

    ~Serializer_Implementation();

    int Serialize(void *outbuffer, int outbuffersize);
};

/// Implementation of Deserializer (24 bytes). Deserialize reads the version number (1 is the only version accepted, any
/// other version makes it dormant), the header, then resets the DataMan and feeds the data tracker deserializer.
class Deserializer_Implementation
{
public:
    /// The step Deserialize is in.
    enum DeserializationPhase
    {
        DeserializationPhase_VersionNumber = 0,
        DeserializationPhase_Header = 1,
        DeserializationPhase_DataTracker = 2,
        DeserializationPhase_End = 3,
        DeserializationPhase_Dormant = 4,
    };

private:
    DataSystem::DataMan &mDMan;
    int mReadVersion;
    Serializer_Implementation::SerializationHeader mSerHeader;
    Deserializer_Implementation::DeserializationPhase mPhase;
    DataSystem::DataTracker::Deserializer *pDataTrackerDeserializer;

public:
    Deserializer_Implementation(DataSystem::DataMan &dman);

    ~Deserializer_Implementation();

    int Deserialize(void *inbuffer, int inbuffersize);
};

#line 334

/**
  \brief Prepares to serialize a frame range of a data manager.
  \param dman              The data manager.
  \param startframenumber  The first frame to write.
  \param endframenumber    The last frame to write.
*/
// 0x839214A0
Serializer::Serializer(DataSystem::DataMan &dman, unsigned int startframenumber, unsigned int endframenumber)
{
    pImpl = new Serializer_Implementation(dman, startframenumber, endframenumber);
}

// 0x83929060
Serializer::~Serializer()
{
    delete pImpl;
}

/**
  \brief Writes the next part of the stream (see Serializer_Implementation::Serialize).
  \param outbuffer      The buffer to write to.
  \param outbuffersize  Its size.
  \return               The number of bytes written.
*/
// 0x83927610
int Serializer::Serialize(void *outbuffer, int outbuffersize)
{
    return pImpl->Serialize(outbuffer, outbuffersize);
}

// 0x8391F2D8
Serializer_Implementation::Serializer_Implementation(DataSystem::DataMan &dman, unsigned int startframenumber, unsigned int endframenumber)
: mDMan(dman),
  mStartFrame(startframenumber),
  mEndFrame(endframenumber),
  mPhase(SerializationPhase_VersionNumber),
  pDataTrackerSerializer(NULL),
  pStaticDataTrackerSerializer(NULL)
{
}

// 0x83927618
Serializer_Implementation::~Serializer_Implementation()
{
    delete pDataTrackerSerializer;
    delete pStaticDataTrackerSerializer;
}

/**
  \brief Writes the next part of the stream: the version number and the header fall through into the data
         tracker phase, which takes as many calls as the frames need; the static data is written in one call.
  \param outbuffer      The buffer to write to.
  \param outbuffersize  Its size.
  \return               The number of bytes written.
*/
// 0x83926098
int Serializer_Implementation::Serialize(void *outbuffer, int outbuffersize)
{
    char *pOut = static_cast<char *>(outbuffer);
    int bytesWritten = 0;

    switch (mPhase)
    {
        case SerializationPhase_VersionNumber:
            rw::core::stdc::MemCopy(pOut, &kDataSystemVersionNumber, sizeof(kDataSystemVersionNumber));
            bytesWritten += sizeof(kDataSystemVersionNumber);
            outbuffersize -= sizeof(kDataSystemVersionNumber);
            pOut += sizeof(kDataSystemVersionNumber);
            mPhase = SerializationPhase_Header;
            // fall through

        case SerializationPhase_Header:
        {
            SerializationHeader serheader;
            serheader.StartFrameNumber = mStartFrame;
            serheader.EndFrameNumber = mEndFrame;
#line 520
            XCORE_PRINT("DataSys", "*******************************\n");
            XCORE_PRINT("DataSys", "* Data System Serialization ready\n");
            XCORE_PRINT("DataSys", "*\tStart Frame = %d\n", serheader.StartFrameNumber);
            XCORE_PRINT("DataSys", "*\tEnd Frame = %d\n", serheader.EndFrameNumber);
            XCORE_PRINT("DataSys", "*******************************\n");
            rw::core::stdc::MemCopy(pOut, &serheader, sizeof(serheader));
            bytesWritten += sizeof(serheader);
            outbuffersize -= sizeof(serheader);
            pOut += sizeof(serheader);
            mPhase = SerializationPhase_DataTracker;
        }
            // fall through

        case SerializationPhase_DataTracker:
            if (pDataTrackerSerializer == NULL)
                pDataTrackerSerializer = new DataSystem::DataTracker::Serializer(*mDMan.mDataTracker, mStartFrame, mEndFrame);
            bytesWritten += pDataTrackerSerializer->Serialize(pOut, outbuffersize);
            if (pDataTrackerSerializer->IsFinished())
                mPhase = SerializationPhase_StaticData;
            break;

        case SerializationPhase_StaticData:
            if (pStaticDataTrackerSerializer == NULL)
                pStaticDataTrackerSerializer = new DataSystem::StaticDataTracker::Serializer(*mDMan.mStaticDataTracker, mStartFrame, mEndFrame);
            bytesWritten += pStaticDataTrackerSerializer->Serialize(pOut, outbuffersize);
            mPhase = SerializationPhase_End;
            break;

        case SerializationPhase_End:
            delete pDataTrackerSerializer;
            mPhase = SerializationPhase_Dormant;
            pDataTrackerSerializer = NULL;
            break;

        default:
            break;
    }

    return bytesWritten;
}

/**
  \brief Prepares to read a stream back into a data manager; restoring is blocked until it is deleted.
  \param dman  The data manager.
*/
// 0x83921510
Deserializer::Deserializer(DataSystem::DataMan &dman)
{
    pImpl = new Deserializer_Implementation(dman);
}

// 0x839290A0
Deserializer::~Deserializer()
{
    delete pImpl;
}

/**
  \brief Reads the next part of the stream (see Deserializer_Implementation::Deserialize).
  \param inbuffer      The buffer to read from.
  \param inbuffersize  Its size.
  \return              The number of bytes read.
*/
// 0x8392AD08
int Deserializer::Deserialize(void *inbuffer, int inbuffersize)
{
    return pImpl->Deserialize(inbuffer, inbuffersize);
}

// 0x8391F2F8
Deserializer_Implementation::Deserializer_Implementation(DataSystem::DataMan &dman)
: mDMan(dman),
  mPhase(DeserializationPhase_VersionNumber),
  pDataTrackerDeserializer(NULL)
{
    mDMan.LockWhileDeserializing();
}

// 0x83927690
Deserializer_Implementation::~Deserializer_Implementation()
{
    delete pDataTrackerDeserializer;
    mDMan.UnlockFromDeserializing();
}

/**
  \brief Reads the next part of the stream: the version number (any version but kDataSystemVersionNumber
         makes the deserializer dormant after the header), the header (the data manager is then reset), then
         the data tracker frames, in as many calls as they need.
  \param inbuffer      The buffer to read from.
  \param inbuffersize  Its size.
  \return              The number of bytes read.
*/
// 0x8392A788
int Deserializer_Implementation::Deserialize(void *inbuffer, int inbuffersize)
{
#line 662
    XCORE_ASSERT_MSG(!mDMan.IsRestoreAllowed(), "The Data Manager should NOT be allowed to restore at this time!!!");
    const char *pIn = static_cast<const char *>(inbuffer);
    int bytesRead = 0;

    switch (mPhase)
    {
        case DeserializationPhase_VersionNumber:
            rw::core::stdc::MemCopy(&mReadVersion, pIn, sizeof(mReadVersion));
            bytesRead += sizeof(mReadVersion);
            inbuffersize -= sizeof(mReadVersion);
            pIn += sizeof(mReadVersion);
            if (mReadVersion == kDataSystemVersionNumber)
            {
                mPhase = DeserializationPhase_Header;
            }
            else
            {
#line 688
                XCORE_SPAM("DataSystem can not Deserialize from this data ... invalid version? Looking for %d, found %d!!!\n", kDataSystemVersionNumber, mReadVersion);
                mPhase = DeserializationPhase_Dormant;
            }
            // fall through

        case DeserializationPhase_Header:
            rw::core::stdc::MemCopy(&mSerHeader, pIn, sizeof(mSerHeader));
            bytesRead += sizeof(mSerHeader);
            inbuffersize -= sizeof(mSerHeader);
            pIn += sizeof(mSerHeader);
#line 705
            XCORE_PRINT("DataSys", "*******************************\n");
            XCORE_PRINT("DataSys", "* Data System Deserialization ready to read from Output Version %d\n", mReadVersion);
            XCORE_PRINT("DataSys", "*\tStart Frame = %d\n", mSerHeader.StartFrameNumber);
            XCORE_PRINT("DataSys", "*\tEnd Frame = %d\n", mSerHeader.EndFrameNumber);
            XCORE_PRINT("DataSys", "*******************************\n");
            mDMan.Reset();
            mPhase = DeserializationPhase_DataTracker;
            // fall through

        case DeserializationPhase_DataTracker:
            if (pDataTrackerDeserializer == NULL)
                pDataTrackerDeserializer = new DataSystem::DataTracker::Deserializer(*mDMan.mDataTracker, mSerHeader.StartFrameNumber, mSerHeader.EndFrameNumber);
            bytesRead += pDataTrackerDeserializer->Deserialize(const_cast<char *>(pIn), inbuffersize);
            if (pDataTrackerDeserializer->IsFinished())
                mPhase = DeserializationPhase_End;
            break;

        case DeserializationPhase_End:
            if (pDataTrackerDeserializer != NULL)
            {
                delete pDataTrackerDeserializer;
                pDataTrackerDeserializer = NULL;
            }
            mPhase = DeserializationPhase_Dormant;
            break;

        default:
            break;
    }

    return bytesRead;
}

} // namespace Serialization
} // namespace DataSystem
