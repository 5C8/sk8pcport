// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The data provider (DataSystem::DataProvider): collects one client's submitted data each frame, compresses it on a
/// job, and hands recorded data back for restoring; plus the fixed allocator of its compression codec.

#include "coreallocator/icoreallocator.h"
#include "dataman/dataprovider.h"
#include "dataman/datatracking/databuffer.h"
#include "dataman/datatracking/staticdatatracker.h"
#include "dataman/datatracking/subframe.h"
#include "dataman/iprovideable.h"
#include "dataman/irestoreable.h"
#include "job_manager/job.h"
#include "job_manager/job_scheduler.h"
#include "ppmalloc/eastackallocator.h"
#include "rw/core/codec/icodec.h"
#include "rw/core/codec/refpack.h"
#include "scaffold/core/confman/consolevar.h"
#include "xcore/impl/print.h"

// Data of at most this many bytes is never compressed (and gets no compression buffers).
enum { kMinCompressedDataSize = 32 };

// Larger frame data is compressed at once in GatherData instead of on the compression job.
enum { kMaxCompressionJobDataSize = 0x100000 };

namespace DataSystem {

/// Allocator the data provider creates for its compression codec: one 76800 byte buffer
/// ("FixedBuffersForCompression", Fixed_Size_Required) taken from the core allocator up front and
/// handed out by a stack allocator. It is never expected to grow (_StackAllocationFunction asserts).
class DataSystemFixedAllocatorForCompressionCodec : public EA::Allocator::ICoreAllocator
{
public:
    static const int DoAllocatorBoundsChecking;
    static const int Fixed_Size_Required;
private:
    EA::Allocator::StackAllocator mStackAllocator;

public:
    DataSystemFixedAllocatorForCompressionCodec();

    // Source order (the PDB lists overloads in vtable order, last declared first).
    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags);

    virtual void *Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset);

    virtual void Free(void *block, unsigned int size);

    static void *_StackAllocationFunction(unsigned int nSize, unsigned int *pSizeResult, void *pContext);

    static void _StackAllocationFreeFunction(void *pData, void *pContext);
};

#line 30
const int DataSystemFixedAllocatorForCompressionCodec::DoAllocatorBoundsChecking = 1;
const int DataSystemFixedAllocatorForCompressionCodec::Fixed_Size_Required = 76800;

/**
  \brief Takes the codec's whole buffer from the data system's core allocator and hands it to the stack allocator.
*/
// 0x83924018
DataSystemFixedAllocatorForCompressionCodec::DataSystemFixedAllocatorForCompressionCodec()
{
    mStackAllocator.Init(DataSys_Alloc(Fixed_Size_Required, "FixedBuffersForCompression", kMemoryAllocation_Perm), Fixed_Size_Required, _StackAllocationFunction, _StackAllocationFreeFunction, NULL);
}

/**
  \brief Allocates from the fixed buffer; requests larger than the buffer are cut to its size.
  \param size   The size wanted.
  \param name   Unused.
  \param flags  Unused.
  \return       The block.
*/
// 0x83924168
void *DataSystemFixedAllocatorForCompressionCodec::Alloc(unsigned int size, const char *name, unsigned int flags)
{
    if (size >= Fixed_Size_Required)
        size = Fixed_Size_Required;
    return mStackAllocator.Malloc(size, DoAllocatorBoundsChecking != 0);
}

/**
  \brief Allocates from the fixed buffer, as the 3-argument Alloc (the alignment is not honored).
  \param size         The size wanted.
  \param name         Unused.
  \param flags        Unused.
  \param align        Unused.
  \param alignOffset  Unused.
  \return             The block.
*/
// 0x83924188
void *DataSystemFixedAllocatorForCompressionCodec::Alloc(unsigned int size, const char *name, unsigned int flags, unsigned int align, unsigned int alignOffset)
{
    if (size >= Fixed_Size_Required)
        size = Fixed_Size_Required;
    return mStackAllocator.Malloc(size, DoAllocatorBoundsChecking != 0);
}

/**
  \brief Frees a block and everything allocated after it.
  \param block  The block.
  \param size   Unused.
*/
// 0x839240F8
void DataSystemFixedAllocatorForCompressionCodec::Free(void *block, unsigned int size)
{
    mStackAllocator.FreeObjects(block);
}

/**
  \brief The stack allocator's core allocation function: the fixed buffer must never need another block.
  \param nSize        The size of the block wanted.
  \param pSizeResult  Unused.
  \param pContext     Unused.
  \return             NULL.
*/
// 0x8391F330
inline void *DataSystemFixedAllocatorForCompressionCodec::_StackAllocationFunction(unsigned int nSize, unsigned int *pSizeResult, void *pContext)
{
    xcore::ConsolePrintFunction("This stack allocator is NEVER expected to grow again! (size = %d)\n", nSize);
#line 63
    XCORE_ASSERT_MSG(xFAIL, "This stack allocator is NEVER expected to grow again! (size = %d)\n", nSize);
    return NULL;
}

/**
  \brief The stack allocator's core free function: gives the fixed buffer back to the data system's core allocator.
  \param pData     The buffer.
  \param pContext  Unused.
*/
// 0x83921590
void DataSystemFixedAllocatorForCompressionCodec::_StackAllocationFreeFunction(void *pData, void *pContext)
{
    DataSys_Free(pData);
}

/**
  \brief Creates the provider's buffers: the submission buffer, and two restore buffers (the restored frame and the
         one before it). Data larger than kMinCompressedDataSize also gets a compression buffer 20% larger than the
         data (room for incompressible data), the codec allocator, the compression job and the refpack codecs; the
         restore buffers then have room for that plus 16 bytes.
  \param ID                    The provider's id (stored in each Subframe it writes).
  \param irestoreable          The object the provider restores data to.
  \param iprovideable          The object the provider gathers data from.
  \param required_buffer_size  The most data the provider submits per frame.
*/
// 0x83924208
DataProvider::DataProvider(unsigned int ID, IRestoreable *irestoreable, IProvideable *iprovideable, unsigned int required_buffer_size)
: mID(ID),
  mSubmissionState(kDataProviderSubmissionState_NotAllowedToSubmit),
  mIRestoreable(irestoreable),
  mIProvideable(iprovideable),
  mSubmissionBuffer(NULL),
  mStaticSubmissionBuffer(NULL),
  mAllocatorForCompressionCodec(NULL)
{
    SetIsCompressionJobRunning(false);
    ResetReadyToRestore();
    mCompressionJob = NULL;
    mCompressionBuffer = NULL;
    mCompressionCodec = NULL;
    mDecompressionCodec = NULL;

    mSubmissionBuffer = new DataBuffer(required_buffer_size);

    float restoreBufferSize = static_cast<float>(required_buffer_size);
    if (static_cast<int>(required_buffer_size) > kMinCompressedDataSize)
    {
        const float compressionBufferSize = restoreBufferSize * 1.2f;
        restoreBufferSize = compressionBufferSize + 16.0f;
        mCompressionBuffer = new DataBuffer(static_cast<unsigned int>(compressionBufferSize));
        mAllocatorForCompressionCodec = new DataSystemFixedAllocatorForCompressionCodec();

        mCompressionJob = new EA::Jobs::Job(NULL);
        mCompressionJob->SetAffinity(EA::Jobs::JOB_AFFINITY_0);
        mCompressionJob->SetPriority(EA::Jobs::JOB_PRIORITY_HIGH);
        mCompressionJob->SetName("ReplayCompress");

        mCompressionCodec = new rw::core::codec::RefpackDeflate(mAllocatorForCompressionCodec, rw::core::codec::ICodec::DEFLATE_BEST_SPEED);
        mDecompressionCodec = new rw::core::codec::RefpackBuf();
    }

    for (int i = 0; i < xLENGTHOF(mRestoreBuffers); ++i)
        mRestoreBuffers[i] = new DataBuffer(static_cast<unsigned int>(restoreBufferSize));

    mStaticSubmissionBuffer = NULL;
}

/**
  \brief Deletes the buffers, the compression job, the codecs and the codec allocator.
*/
// 0x839244D8
DataProvider::~DataProvider()
{
    delete mSubmissionBuffer;
    for (int i = 0; i < xLENGTHOF(mRestoreBuffers); ++i)
        delete mRestoreBuffers[i];

    if (mCompressionBuffer != NULL)
    {
        delete mCompressionBuffer;
        mCompressionBuffer = NULL;
    }

    if (mCompressionJob != NULL)
    {
        delete mCompressionJob;
        mCompressionJob = NULL;
    }

    if (mCompressionCodec != NULL)
    {
        delete mCompressionCodec;
        mCompressionCodec = NULL;
    }

    if (mDecompressionCodec != NULL)
    {
        delete mDecompressionCodec;
        mDecompressionCodec = NULL;
    }

    if (mAllocatorForCompressionCodec != NULL)
    {
        delete mAllocatorForCompressionCodec;
        mAllocatorForCompressionCodec = NULL;
    }

    if (mStaticSubmissionBuffer != NULL)
    {
        delete mStaticSubmissionBuffer;
        mStaticSubmissionBuffer = NULL;
    }
}

/**
  \brief Opens the provider for SubmitData calls.
*/
// 0x8391F388
void DataProvider::BeginSubmissions()
{
    mSubmissionState = kDataProviderSubmissionState_AllowedToSubmit;
}

/**
  \brief Appends data to this frame's submission (between BeginSubmissions and EndSubmissions).
  \param data       The data.
  \param datasize   Its size in bytes.
  \param alignment  The alignment the data needs in the buffer (0: none).
*/
// 0x839215B8
void DataProvider::SubmitData(const void *data, int datasize, unsigned int alignment)
{
#line 225
    XCORE_ASSERT_MSG(mSubmissionState == kDataProviderSubmissionState_AllowedToSubmit, "Submission attempted when not allowed!");
    mSubmissionBuffer->AddData(data, datasize, alignment);
}

/**
  \brief Submits the provider's static data (written once to the static data tracker by PostGather, not per frame).
  \param data       The data.
  \param datasize   Its size in bytes (nothing is stored when it is not positive).
  \param alignment  The alignment the data needs.
*/
// 0x83924728
void DataProvider::SubmitStaticData(const void *data, int datasize, unsigned int alignment)
{
#line 236
    XCORE_ASSERT_MSG(mStaticSubmissionBuffer == NULL, "DataMan: For some reason, the static submission buffer is NOT NULL ... data not collected yet?\n");
    if (datasize > 0)
    {
        mStaticSubmissionBuffer = new DataBuffer(datasize);
        mStaticSubmissionBuffer->AddData(data, datasize, alignment);
    }
}

/**
  \brief Closes the provider for submissions; the data can then be gathered.
*/
// 0x8391F398
void DataProvider::EndSubmissions()
{
    mSubmissionState = kDataProviderSubmissionState_NotAllowedToSubmit;
}

} // namespace DataSystem

// Global, not in DataSystem: the binary's initializer and atexit destructor are ::kbDataManagerDoDataCompression's.
#line 255
static cVarBoolRef kbDataManagerDoDataCompression("DataManager", "kbDataManagerDoDataCompression", "Do Data Compression", true, NULL);

namespace DataSystem {

/**
  \brief Starts gathering this frame's submission: the data is compressed into the compression buffer when allowed
         (on the compression job, or at once when it is larger than kMaxCompressionJobDataSize); PostGather collects it.
  \param jobscheduler      The scheduler the compression job is added to.
  \param AllowCompression  Whether the data manager allows compression.
  \return                  The number of sub frames the provider adds to the frame (1 when it submitted data, else 0).
*/
// 0x83921620
int DataProvider::GatherData(EA::Jobs::JobScheduler &jobscheduler, bool AllowCompression)
{
    int numSubframes = 0;
#line 268
    XCORE_ASSERT_MSG(mSubmissionState == kDataProviderSubmissionState_NotAllowedToSubmit, "GatherAttempted before EndSubmissions() called!");

    const int datasize = mSubmissionBuffer->GetStreamedDataSize();
    if (datasize > 0)
    {
        numSubframes = 1;
        if (AllowCompression && datasize > kMinCompressedDataSize && mCompressionBuffer != NULL && kbDataManagerDoDataCompression)
        {
            SetWasFrameCompressed(true);
            char *pCompressed = mCompressionBuffer->GetData();
            mCompressionCodec->SetInputBuffer(mSubmissionBuffer->GetData(), datasize);
            if (static_cast<unsigned int>(datasize) < kMaxCompressionJobDataSize)
            {
                unsigned int outputSize = mCompressionBuffer->GetBufferSize();
                if (outputSize >= kMaxCompressionJobDataSize)
                    outputSize = kMaxCompressionJobDataSize;
                mCompressionCodec->SetOutputBuffer(pCompressed, outputSize);
                mCompressionCodec->SetJob(mCompressionJob, rw::core::codec::ICodec::FINISH);
                SetIsCompressionJobRunning(true);
                jobscheduler.Add(*mCompressionJob);
            }
            else
            {
                SetIsCompressionJobRunning(false);
                mCompressionCodec->SetOutputBuffer(pCompressed, mCompressionBuffer->GetBufferSize());
                mCompressionCodec->Exec(rw::core::codec::ICodec::FINISH);
            }
        }
        else
        {
            SetWasFrameCompressed(false);
            SetIsCompressionJobRunning(false);
        }
    }
    else
    {
        SetWasFrameCompressed(false);
        SetIsCompressionJobRunning(false);
    }

    return numSubframes;
}

/**
  \brief Finishes gathering: waits for the compression job, appends a Subframe header and the (compressed or raw)
         data to the frame being gathered, and writes the static submission to the static data tracker.
  \param jobscheduler           Unused.
  \param gatherbuffer           The buffer the frame is gathered into.
  \param staticdatatracker      The static data tracker.
  \param TotalCompressedSize    Gets the size of the data stored added.
  \param TotalUncompressedSize  Gets the size of the data submitted added.
*/
// 0x8392B030
void DataProvider::PostGather(EA::Jobs::JobScheduler &jobscheduler, DataBuffer *gatherbuffer, StaticDataTracker *staticdatatracker, int &TotalCompressedSize, int &TotalUncompressedSize)
{
    const int uncompressedSize = mSubmissionBuffer->GetStreamedDataSize();
    int storedSize = 0;

    if (uncompressedSize > 0)
    {
        const char *pData;
        bool isCompressed;
        if (GetWasFrameCompressed())
        {
            if (IsCompressionJobRunning())
            {
                mCompressionJob->WaitOn(NULL, NULL, -1);
                SetIsCompressionJobRunning(false);
            }
            isCompressed = true;
            pData = mCompressionBuffer->GetData();
            storedSize = static_cast<int>(mCompressionCodec->GetTotalOut());
#line 350
            XCORE_ASSERT_MSG(storedSize < mRestoreBuffers[0]->GetBufferSize(), "Compressed size is too much! (%d %d)\n", storedSize, mRestoreBuffers[0]->GetBufferSize());
            XCORE_ASSERT_MSG(storedSize < mRestoreBuffers[1]->GetBufferSize(), "Compressed size is too much! (%d %d)\n", storedSize, mRestoreBuffers[1]->GetBufferSize());
            mCompressionCodec->Init(rw::core::codec::ICodec::DEFLATE_BEST_SPEED);
            mCompressionJob->Clear();
        }
        else
        {
            pData = mSubmissionBuffer->GetData();
            isCompressed = false;
            storedSize = uncompressedSize;
        }

        Subframe subframe;
        subframe.Init(mID, storedSize, 0, isCompressed);
        gatherbuffer->AddData(&subframe, sizeof(subframe), 0);
        gatherbuffer->AddData(pData, storedSize, 0);
        mSubmissionBuffer->Init();

        if (mStaticSubmissionBuffer != NULL)
        {
#line 375
            XCORE_ASSERT_MSG(mStaticSubmissionBuffer->GetStreamedDataSize() > 0, "DataMan: This is strange, a non-null static submission buffer, yet no data!");
            staticdatatracker->WriteStaticData(mID, mStaticSubmissionBuffer->GetData(), mStaticSubmissionBuffer->GetStreamedDataSize(), mStaticSubmissionBuffer->GetRequiredAlignment());
            mStaticSubmissionBuffer->Init();
            delete mStaticSubmissionBuffer;
            mStaticSubmissionBuffer = NULL;
        }
    }
    else
    {
#line 386
        XCORE_ASSERT_MSG(!IsCompressionJobRunning(), "If there was nothing to compress, why is the compression job running?");
    }

    TotalCompressedSize += storedSize;
    TotalUncompressedSize += uncompressedSize;
}

/**
  \brief Copies one recorded sub frame of this provider into a restore buffer (decompressing it if needed).
  \param pSubframe  The sub frame's header.
  \param Source     The sub frame's data (after the header).
  \param frame      Which restore buffer (0: the restored frame, 1: the frame before it).
  \return           The size of the sub frame's data, to step to the next sub frame.
*/
// 0x839217A0
int DataProvider::PrepareRestore(const Subframe *pSubframe, const char *Source, int frame)
{
    DataBuffer *pRestoreBuffer = mRestoreBuffers[frame];
    pRestoreBuffer->Init();

    const int size = pSubframe->GetSize();
    if (size > 0)
    {
        if (pSubframe->IsCompressed())
            pRestoreBuffer->SetStreamDataSize(mDecompressionCodec->Decompress(pRestoreBuffer->GetData(), Source));
        else
            pRestoreBuffer->AddData(Source, size, 0);
        IncrementIsReadyToRestore();
    }

    return size;
}

/**
  \brief Restores the client once both restore buffers were filled: hands it the two frames' data and the static
         data valid at the frame.
  \param staticdatatracker  The static data tracker.
  \param FrameNumber        The frame number restored.
  \param Percentage         Passed to IRestoreable::Restore.
  \param DataRate           The playback rate.
  \param IsRewinding        Whether playback is going backwards.
*/
// 0x8392B278
void DataProvider::DoRestore(StaticDataTracker *staticdatatracker, unsigned int FrameNumber, float Percentage, float DataRate, bool IsRewinding)
{
    if (IsReadyToRestore())
    {
        IRestoreable::RestoreData storeddata(DataRate, IsRewinding);
        for (int i = 0; i < xLENGTHOF(mRestoreBuffers); ++i)
            storeddata.mRestoreDataContainer.push_back(IRestoreable::RestoreData::FrameRestoreData(mRestoreBuffers[i]->GetData(), mRestoreBuffers[i]->GetStreamedDataSize()));
        storeddata.mRestoreStaticData = staticdatatracker->GetStaticData(mID, FrameNumber);
        mIRestoreable->Restore(storeddata, Percentage);
    }

    ResetReadyToRestore();
}

} // namespace DataSystem
