// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AllocationRecorder: records allocation activity to a text file and plays it back, for offline
/// analysis of allocation patterns and for testing allocators.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout, names
/// of statics and locals are reconstructions); names follow the PPMalloc 1.23.04 reference.

#include "ppmalloc/EAAllocationRecorder.h"
#include "ppmalloc/internal/shared.h"
#include "ppmalloc/internal/mutex.inl"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <xtl.h> // OutputDebugStringA

namespace EA {
namespace Allocator {

char *AR_PtrToString(const void *pValue, char *pBuffer, int nBase, char **ppBufferEnd);
char *AR_SizeToString(unsigned int nValue, char *pBuffer, int nBase, char **ppBufferEnd);
void AR_Assert(bool bExpression, char *pMessage);

/// Sanity limits a playback applies to each record before acting on it.
enum
{
    kARMaxValidBadPointer = 0xFFFF,     ///< Recorded pointers up to this (other than NULL) are corrupt.
    kARMaxSize            = 0x40000000, ///< Sizes from here up are corrupt.
    kARMaxAlignment       = 0x10000,    ///< Alignments and alignment offsets above this are corrupt.
    kARMaxElementCount    = 0x100000    ///< Calloc element counts from here up are corrupt.
};

/// What the playback memory is filled with after each allocation.
enum { kARPlaybackFill = 0xEE };

// 0x8447357C
const char *kAR_DefaultStreamName = "Allocation Recording.txt";

} // namespace Allocator
} // namespace EA

#define AR_ASSERT AR_Assert

///////////////////////////////////////////////////////////////////////////////
// AllocationRecorder::HashTable
///////////////////////////////////////////////////////////////////////////////

/**
  \brief Deletes every entry.
  \param bDestroyTable  Also frees the bucket array.
*/
// 0x830C7FE8
void EA::Allocator::AllocationRecorder::HashTable::Clear(bool bDestroyTable)
{
    if (mppTable)
    {
        for (int i = 0; i < mnTableSize; i++)
        {
            HashPair *p = mppTable[i];

            while (p)
            {
                HashPair *const pNext = p->mpNext;
                p->~HashPair();
                delete p;
                p = pNext;
            }

            mppTable[i] = NULL;
        }

        if (bDestroyTable)
        {
            delete[] mppTable;
            mppTable = NULL;
            mnTableSize = 0;
        }

        mnElementCount = 0;
    }
}

/**
  \brief Forgets the table without freeing anything.
*/
// 0x830C8088
void EA::Allocator::AllocationRecorder::HashTable::Nuke()
{
    mppTable = NULL;
    mbReHashing = false;
    mnTableSize = 0;
    mnElementCount = 0;
}

/**
  \brief Adds an entry, growing the table first when it gets half full.
  \param pKey    The key (a recorded pointer).
  \param pValue  The value (the playback's pointer).
*/
// 0x830CDBC8
void EA::Allocator::AllocationRecorder::HashTable::Insert(const void *pKey, const void *pValue)
{
    ++mnElementCount;

    if ((mnElementCount * 4) >= (mnTableSize * 2)) // Keep the table at most half full.
    {
        int nTableSizeNew = (mnTableSize * 2) + 1; // Double it.

        if (nTableSizeNew < mnTableSizeMin)
            nTableSizeNew = mnTableSizeMin;

        ReHash(nTableSizeNew);
    }

    const int h = Hash(pKey);
    HashPair *const pHashPair = mppTable[h];
    HashPair *const pHashPairNew = new HashPair(pKey, pValue, pHashPair);
    mppTable[h] = pHashPairNew;
}

/**
  \brief Looks a key up.
  \param pKey     The key.
  \param ppValue  Receives the value when found.
  \return         true if the key is in the table.
*/
// 0x830C80A0
bool EA::Allocator::AllocationRecorder::HashTable::Find(const void *pKey, void **ppValue) const
{
    if (mppTable)
    {
        const int h = Hash(pKey);

        for (HashPair *p = mppTable[h]; p; p = p->mpNext)
        {
            if (p->mpKey == pKey)
            {
                *ppValue = (void *)p->mpValue;
                return true;
            }
        }
    }

    return false;
}

/**
  \brief Removes a key's entry.
  \param pKey  The key.
  \return      true if it was in the table.
*/
// 0x830C8118
bool EA::Allocator::AllocationRecorder::HashTable::Remove(const void *pKey)
{
    if (mppTable)
    {
        const int h = Hash(pKey);
        HashPair *p = mppTable[h];
        HashPair *pPrev = NULL;

        while (p)
        {
            HashPair *pNext = p->mpNext;

            if (p->mpKey == pKey)
            {
                if (pPrev)
                    pPrev->mpNext = p->mpNext;
                else
                    mppTable[h] = p->mpNext;

                p->~HashPair();
                delete p;
                mnElementCount--;
                return true;
            }

            pPrev = p;
            p = pNext;
        }
    }

    return false;
}

/**
  \brief Moves every entry into a new bucket array of the given size.
  \param nTableSizeNew  The new number of buckets.
*/
// 0x830C81F0
void EA::Allocator::AllocationRecorder::HashTable::ReHash(int nTableSizeNew)
{
    if (!mbReHashing) // Re-entrancy prevention
    {
        mbReHashing = true;

        const int nTableSizeOld = mnTableSize;
        HashPair **const ppTableOld = mppTable;
        HashPair **const ppTableNew = (HashPair **)new HashPair *[sizeof(HashPair *) * nTableSizeNew];
        memset(ppTableNew, 0, sizeof(HashPair *) * nTableSizeNew); // The allocation above could trigger hash table reads or writes.

        // Assigned after the new table allocation, to deal with re-entrancy during it.
        mnTableSize = nTableSizeNew;
        mppTable = ppTableNew;

        for (int i = 0; i < nTableSizeOld; i++)
        {
            HashPair *p = ppTableOld[i];

            while (p)
            {
                const int h = Hash(p->mpKey); // Hash uses the new table size.
                HashPair *const pNext = p->mpNext;
                p->mpNext = ppTableNew[h];
                ppTableNew[h] = p;
                p = pNext;
            }
        }

        if (ppTableOld)
            delete[] ppTableOld;

        mbReHashing = false;
    }
}

///////////////////////////////////////////////////////////////////////////////
// AllocationRecorder
///////////////////////////////////////////////////////////////////////////////

/**
  \brief Constructs the recorder; with a mode and a stream name it also calls Init.
  \param mode                   kModeRecord or kModePlayback, or kModeNone to initialize later.
  \param pStreamName            Path of the recording.
  \param playbackAllocatorType  Allocator a playback uses.
*/
// 0x830E3908
EA::Allocator::AllocationRecorder::AllocationRecorder(Mode mode, const char *pStreamName,
                                                      PlaybackAllocatorType playbackAllocatorType)
  : mMode(kModeNone),
    mPlaybackAllocatorType(kPlaybackAllocatorTypeGeneralDebug),
    mpStreamName(NULL),
    mpStreamHandle(NULL),
    mpStreamData(NULL),
    mnStreamDataSize(0),
    mpStreamPosition(NULL),
    mpStreamEnd(NULL),
    mnCurrentEventCount(0),
    mnTotalEventCount(0),
    mnEventTime(0),
    mpHookFunction(NULL),
    mpHookFunctionContext(NULL),
    mpRecordedAllocator(NULL),
    mpPlaybackAllocator(NULL),
    mpMutex(NULL),
    mHashTable()
{
    if (mode && pStreamName)
        Init(mode, pStreamName, playbackAllocatorType);
}

/**
  \brief Shuts the recorder down.
*/
// 0x830E3BD8
EA::Allocator::AllocationRecorder::~AllocationRecorder()
{
    Shutdown();
}

/**
  \brief Opens the recording: for recording, creates the file; for playback, reads the whole file
         into memory, counts its events and makes the playback allocator.
  \param mode                   kModeRecord or kModePlayback.
  \param pStreamName            Path of the recording (NULL for kAR_DefaultStreamName).
  \param playbackAllocatorType  Allocator a playback uses.
  \return                       true on success; false if the recorder was already initialized or
                                the file could not be opened or read.
*/
// 0x830E1AF0
bool EA::Allocator::AllocationRecorder::Init(Mode mode, const char *pStreamName,
                                             PlaybackAllocatorType playbackAllocatorType)
{
    bool bReturnValue = false;

    mPlaybackAllocatorType = playbackAllocatorType;

    if (!mpMutex)
        mpMutex = PPMMutexCreate(mpMutexData);

    if (mMode == kModeNone)
    {
        mMode = mode;

        if (!pStreamName)
            pStreamName = kAR_DefaultStreamName;

        delete[] mpStreamName;
        mpStreamName = new char[strlen(pStreamName) + 1];
        strcpy(mpStreamName, pStreamName);

        if (mMode == kModeRecord)
            mpStreamHandle = fopen(mpStreamName, "wb");
        else
            mpStreamHandle = fopen(mpStreamName, "rb");

        if (mpStreamHandle)
        {
            bReturnValue = true;

            if (mMode == kModePlayback)
            {
                bReturnValue = false;

                if (!mpPlaybackAllocator && (mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneral))
                    mpPlaybackAllocator = new GeneralAllocator(NULL, 0, true, false, NULL, NULL);
                else if (!mpPlaybackAllocator && (mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneralDebug))
                    mpPlaybackAllocator = new GeneralAllocatorDebug(NULL, 0, true, false, NULL, NULL);

                // Playback reads the whole file into memory.
                if (fseek((FILE *)mpStreamHandle, 0, SEEK_END) == 0)
                {
                    const long nFileSize = ftell((FILE *)mpStreamHandle);

                    if (nFileSize >= 0)
                    {
                        delete[] mpStreamData;
                        mnStreamDataSize = (unsigned int)nFileSize;
                        mpStreamData = new char[(unsigned int)nFileSize];

                        if (mpStreamData)
                        {
                            fseek((FILE *)mpStreamHandle, 0, SEEK_SET);
                            fread(mpStreamData, 1, (unsigned int)nFileSize, (FILE *)mpStreamHandle);
                            mpStreamPosition = mpStreamData;
                            mpStreamEnd = mpStreamData + mnStreamDataSize;
                            fclose((FILE *)mpStreamHandle);
                            mpStreamHandle = NULL;

                            for (const char *pCurrent = mpStreamData, *pEnd = pCurrent + nFileSize; pCurrent < pEnd; ++pCurrent)
                            {
                                if (*pCurrent == '\n')
                                    mnTotalEventCount++;
                            }

                            bReturnValue = true;
                        }
                    }
                }
            }
        }
    }

    return bReturnValue;
}

/**
  \brief Stops recording or playback: unhooks the recorded allocator, deletes the playback
         allocator, reports every allocation the playback never freed (as "f" records on the
         debug output) and frees the stream.
  \return  true.
*/
// 0x830E3AB8
bool EA::Allocator::AllocationRecorder::Shutdown()
{
    if (mpRecordedAllocator)
    {
        RecordAllocator(mpRecordedAllocator, false);
        mpRecordedAllocator = NULL;
    }

    if (mpPlaybackAllocator)
    {
        delete mpPlaybackAllocator;
        mpPlaybackAllocator = NULL;
    }

    if (mpMutex)
    {
        PPMMutexDestroy(mpMutex);
        mpMutex = NULL;
    }

    for (int i = 0; i < mHashTable.mnTableSize; i++)
    {
        for (HashTable::HashPair *p = mHashTable.mppTable[i]; p; p = p->mpNext)
        {
            char buffer[32];

            if (sizeof(void *) == 4)
                sprintf(buffer, "f %08x\n", (unsigned)p->mpKey);
            else
                sprintf(buffer, "f %16x\n", (unsigned)p->mpKey);

            OutputDebugStringA(buffer);
        }
    }

    delete[] mpStreamName;
    mpStreamName = NULL;

    delete[] mpStreamData;
    mpStreamData = NULL;
    mpStreamPosition = NULL;
    mpStreamEnd = NULL;
    mnCurrentEventCount = 0;
    mnTotalEventCount = 0;
    mnEventTime = 0;
    mMode = kModeNone;
    mHashTable.Clear(true);

    if (mpStreamHandle)
    {
        fclose((FILE *)mpStreamHandle);
        mpStreamHandle = NULL;
    }

    return true;
}

/**
  \brief The number of events recorded or played back so far.
*/
// 0x830C82F8
unsigned int EA::Allocator::AllocationRecorder::GetCurrentEventCount() const
{
    return mnCurrentEventCount;
}

/**
  \brief The number of events of the recording (playback) or recorded so far (recording).
*/
// 0x830C8300
unsigned int EA::Allocator::AllocationRecorder::GetTotalEventCount() const
{
    if (mMode == kModePlayback)
        return mnTotalEventCount;

    return mnCurrentEventCount;
}

/**
  \brief Records an allocation ("m", or "a"/"o" for an aligned one); initializes the recorder for
         recording to the default file first if it is not initialized.
  \param pResult           The allocated memory.
  \param nSize             Its size.
  \param nAlignment        Its alignment, or 0 for a plain malloc.
  \param nAlignmentOffset  The alignment offset, or 0.
  \param nAllocationFlags  The allocation flags.
  \param pBuffer           If not NULL, receives the record text (recorded even without a file).
*/
// 0x830E1D80
void EA::Allocator::AllocationRecorder::RecordMalloc(const void *pResult, unsigned int nSize, unsigned int nAlignment,
                                                     unsigned int nAlignmentOffset, int nAllocationFlags, char *pBuffer)
{
    if (mMode == kModeNone)
        Init(kModeRecord);

    if (((mMode == kModeRecord) && mpStreamHandle) || pBuffer)
    {
        char buffer[128] = { 0 };
        char *pCurrent = buffer;
        const unsigned __int64 nCurrentTime = GetPPMallocDebugTimeUs();

        if (nAlignment == 0)
        {
            *pCurrent++ = 'm';
            *pCurrent++ = ' ';
            AR_PtrToString(pResult, pCurrent, 16, &pCurrent);
            *pCurrent++ = ' ';
            AR_SizeToString(nSize, pCurrent, 10, &pCurrent);
        }
        else
        {
            if (nAlignmentOffset == 0)
            {
                *pCurrent++ = 'a';
                *pCurrent++ = ' ';
                AR_PtrToString(pResult, pCurrent, 16, &pCurrent);
                *pCurrent++ = ' ';
                AR_SizeToString(nSize, pCurrent, 10, &pCurrent);
                *pCurrent++ = ' ';
                AR_SizeToString(nAlignment, pCurrent, 10, &pCurrent);
            }
            else
            {
                *pCurrent++ = 'o';
                *pCurrent++ = ' ';
                AR_PtrToString(pResult, pCurrent, 16, &pCurrent);
                *pCurrent++ = ' ';
                AR_SizeToString(nSize, pCurrent, 10, &pCurrent);
                *pCurrent++ = ' ';
                AR_SizeToString(nAlignment, pCurrent, 10, &pCurrent);
                *pCurrent++ = ' ';
                AR_SizeToString(nAlignmentOffset, pCurrent, 10, &pCurrent);
            }
        }

        if (nAllocationFlags)
        {
            *pCurrent++ = ' ';
            AR_SizeToString((unsigned int)nAllocationFlags, pCurrent, 16, &pCurrent);
        }

        *pCurrent++ = '\n';

        if (pBuffer)
            strcpy(pBuffer, buffer);

        if (mpStreamHandle)
        {
            PPMMutexLock(mpMutex);
            fwrite(buffer, 1, (unsigned int)(pCurrent - buffer), (FILE *)mpStreamHandle);
            PPMMutexUnlock(mpMutex);
        }

        mnCurrentEventCount++;
        mnEventTime = nCurrentTime;
    }
}

/**
  \brief Records a reallocation ("r").
  \param pResult           The new memory.
  \param pData             The old memory.
  \param nSize             The new size.
  \param nAllocationFlags  The allocation flags.
  \param pBuffer           If not NULL, receives the record text.
*/
// 0x830E1FE0
void EA::Allocator::AllocationRecorder::RecordRealloc(const void *pResult, const void *pData, unsigned int nSize,
                                                      int nAllocationFlags, char *pBuffer)
{
    if (mMode == kModeNone)
        Init(kModeRecord);

    if (((mMode == kModeRecord) && mpStreamHandle) || pBuffer)
    {
        char buffer[128] = { 0 };
        char *pCurrent = buffer;
        const unsigned __int64 nCurrentTime = GetPPMallocDebugTimeUs();

        *pCurrent++ = 'r';
        *pCurrent++ = ' ';
        AR_PtrToString(pResult, pCurrent, 16, &pCurrent);
        *pCurrent++ = ' ';
        AR_PtrToString(pData, pCurrent, 16, &pCurrent);
        *pCurrent++ = ' ';
        AR_SizeToString(nSize, pCurrent, 10, &pCurrent);

        if (nAllocationFlags)
        {
            *pCurrent++ = ' ';
            AR_SizeToString((unsigned int)nAllocationFlags, pCurrent, 16, &pCurrent);
        }

        *pCurrent++ = '\n';

        if (pBuffer)
            strcpy(pBuffer, buffer);

        if (mpStreamHandle)
        {
            PPMMutexLock(mpMutex);
            fwrite(buffer, 1, (unsigned int)(pCurrent - buffer), (FILE *)mpStreamHandle);
            PPMMutexUnlock(mpMutex);
        }

        mnCurrentEventCount++;
        mnEventTime = nCurrentTime;
    }
}

/**
  \brief Records a calloc ("c").
  \param pResult           The allocated memory.
  \param nElementCount     The element count.
  \param nElementSize      The element size.
  \param nAllocationFlags  The allocation flags.
  \param pBuffer           If not NULL, receives the record text.
*/
// 0x830E21B0
void EA::Allocator::AllocationRecorder::RecordCalloc(const void *pResult, unsigned int nElementCount,
                                                     unsigned int nElementSize, int nAllocationFlags, char *pBuffer)
{
    if (mMode == kModeNone)
        Init(kModeRecord);

    if (((mMode == kModeRecord) && mpStreamHandle) || pBuffer)
    {
        char buffer[128] = { 0 };
        char *pCurrent = buffer;
        const unsigned __int64 nCurrentTime = GetPPMallocDebugTimeUs();

        *pCurrent++ = 'c';
        *pCurrent++ = ' ';
        AR_PtrToString(pResult, pCurrent, 16, &pCurrent);
        *pCurrent++ = ' ';
        AR_SizeToString(nElementCount, pCurrent, 10, &pCurrent);
        *pCurrent++ = ' ';
        AR_SizeToString(nElementSize, pCurrent, 10, &pCurrent);

        if (nAllocationFlags)
        {
            *pCurrent++ = ' ';
            AR_SizeToString((unsigned int)nAllocationFlags, pCurrent, 16, &pCurrent);
        }

        *pCurrent++ = '\n';

        if (pBuffer)
            strcpy(pBuffer, buffer);

        if (mpStreamHandle)
        {
            PPMMutexLock(mpMutex);
            fwrite(buffer, 1, (unsigned int)(pCurrent - buffer), (FILE *)mpStreamHandle);
            PPMMutexUnlock(mpMutex);
        }

        mnCurrentEventCount++;
        mnEventTime = nCurrentTime;
    }
}

/**
  \brief Records a free ("f").
  \param pData    The freed memory.
  \param pBuffer  If not NULL, receives the record text.
*/
// 0x830E2380
void EA::Allocator::AllocationRecorder::RecordFree(const void *pData, char *pBuffer)
{
    if (mMode == kModeNone)
        Init(kModeRecord);

    if (((mMode == kModeRecord) && mpStreamHandle) || pBuffer)
    {
        char buffer[128] = { 0 };
        char *pCurrent = buffer;
        const unsigned __int64 nCurrentTime = GetPPMallocDebugTimeUs();

        *pCurrent++ = 'f';
        *pCurrent++ = ' ';
        AR_PtrToString(pData, pCurrent, 16, &pCurrent);
        *pCurrent++ = '\n';

        if (pBuffer)
            strcpy(pBuffer, buffer);

        if (mpStreamHandle)
        {
            PPMMutexLock(mpMutex);
            fwrite(buffer, 1, (unsigned int)(pCurrent - buffer), (FILE *)mpStreamHandle);
            PPMMutexUnlock(mpMutex);
        }

        mnCurrentEventCount++;
        mnEventTime = nCurrentTime;
    }
}

/**
  \brief Starts or stops recording a GeneralAllocator's activity through its hook function.
  \param pAllocator  The allocator.
  \param bEnable     true to hook it (if no allocator is hooked yet), false to unhook it.
*/
// 0x830E39A8
void EA::Allocator::AllocationRecorder::RecordAllocator(GeneralAllocator *pAllocator, bool bEnable)
{
    if (pAllocator)
    {
        if (bEnable)
        {
            if (!mpRecordedAllocator)
            {
                mpRecordedAllocator = pAllocator;
                mpRecordedAllocator->SetHookFunction(HookFunction, static_cast<AllocationRecorder *>(this));
            }
        }
        else
        {
            if (pAllocator == mpRecordedAllocator)
            {
                mpRecordedAllocator->SetHookFunction(NULL, NULL);
                mpRecordedAllocator = NULL;
            }
        }
    }
}

/**
  \brief The hook RecordAllocator installs: records each completed allocation and free.
  \param pHookInfo  The allocator's description of the call.
  \param pContext   The AllocationRecorder.
*/
// 0x830E24E0
void EA::Allocator::AllocationRecorder::HookFunction(const GeneralAllocator::HookInfo *pHookInfo, void *pContext)
{
    AllocationRecorder *const pAllocationRecorder = reinterpret_cast<AllocationRecorder *>(pContext);

    if (pAllocationRecorder)
    {
        if (!pHookInfo->mbEntry) // If we are being called at the end of the function (so we can see the result)...
        {
            if (pHookInfo->mHookType == GeneralAllocator::kHookTypeMalloc)
            {
                switch (pHookInfo->mHookSubType)
                {
                    default:
                    case GeneralAllocator::kHookSubTypeMalloc:
                        pAllocationRecorder->RecordMalloc(pHookInfo->mpDataOutput, pHookInfo->mnSizeInputTotal, 0, 0,
                                                          pHookInfo->mnAllocationFlags);
                        break;

                    case GeneralAllocator::kHookSubTypeMallocAligned:
                        pAllocationRecorder->RecordMalloc(pHookInfo->mpDataOutput, pHookInfo->mnSizeInputTotal,
                                                          pHookInfo->mnAlignmentInput, pHookInfo->mnSizeOutput,
                                                          pHookInfo->mnAllocationFlags);
                        break;

                    case GeneralAllocator::kHookSubTypeCalloc:
                        pAllocationRecorder->RecordCalloc(pHookInfo->mpDataOutput, pHookInfo->mnCountInput,
                                                          pHookInfo->mnSizeInput, pHookInfo->mnAllocationFlags);
                        break;

                    case GeneralAllocator::kHookSubTypeRealloc:
                        pAllocationRecorder->RecordRealloc(pHookInfo->mpDataOutput, pHookInfo->mpDataInput,
                                                           pHookInfo->mnSizeInputTotal, pHookInfo->mnAllocationFlags);
                        break;

                    case GeneralAllocator::kHookSubTypeMallocMultiple1:
                    case GeneralAllocator::kHookSubTypeMallocMultiple2:
                    case GeneralAllocator::kHookSubTypeNone:
                        break;
                }
            }
            else if (pHookInfo->mHookType == GeneralAllocator::kHookTypeFree)
                pAllocationRecorder->RecordFree(pHookInfo->mpDataInput);
        }
    }
}

/**
  \brief The playback allocator, made (a GeneralAllocatorDebug) on first use.
*/
// 0x830E2D28
EA::Allocator::GeneralAllocator *EA::Allocator::AllocationRecorder::GetPlaybackAllocator()
{
    if (!mpPlaybackAllocator)
        mpPlaybackAllocator = new GeneralAllocatorDebug(NULL, 0, true, false, NULL, NULL);

    return mpPlaybackAllocator;
}

/**
  \brief Sets the hook a kPlaybackAllocatorTypeCustom playback allocates through.
  \param pHookFunction          The hook.
  \param pHookFunctionContext   Context passed to it.
*/
// 0x830C8320
void EA::Allocator::AllocationRecorder::SetPlaybackHook(HookFunctionType pHookFunction, void *pHookFunctionContext)
{
    mpHookFunction = pHookFunction;
    mpHookFunctionContext = pHookFunctionContext;
}

/**
  \brief Plays back up to nStepCount events, stopping early at the end of the recording.
  \param nStepCount  The number of events.
*/
// 0x830E3A58
void EA::Allocator::AllocationRecorder::Playback(unsigned int nStepCount)
{
    while ((nStepCount > 0) && PlaybackStep())
        --nStepCount;
}

/**
  \brief Plays back the next event of the recording: parses the next line, repeats the allocation
         or free with the playback allocator and maps the recorded pointer to the new one. Lines
         that are not events (bad records with no fields read) are reported and skipped.
  \return  true if an event was played back; false at the end of the recording, when a record is
           corrupt, or when the recorder is not playing back.
*/
// 0x830E2D98
bool EA::Allocator::AllocationRecorder::PlaybackStep()
{
    bool bReturnValue = false;

    if (mMode == kModeNone)
        Init(kModeRecord);

    if (mMode == kModePlayback)
    {
        bReturnValue = (mpStreamPosition < mpStreamEnd);

        if (bReturnValue)
        {
            void *pResult;
            unsigned nSize;
            unsigned nAlignment;
            unsigned nAlignmentOffset;
            int nAllocationFlags = 0; // Cleared because it may or may not be assigned during the line reading.
            void *pData;
            unsigned nElementCount;
            int nScanfResult = 0;     // Cleared because it controls the loop processing as well as the line reading.
            char errorBuffer[128];

            do
            {
                const char c = *mpStreamPosition++;
                char *pLineEnd;

                for (pLineEnd = mpStreamPosition; (pLineEnd < mpStreamEnd) && (*pLineEnd >= 32); pLineEnd++)
                    { } // Empty; do nothing

                while ((&pLineEnd[1] < mpStreamEnd) && (pLineEnd[1] < 32)) // While additional carriage returns and/or line feeds are found...
                    pLineEnd++;

                if (pLineEnd < mpStreamEnd)
                    *pLineEnd = 0; // Terminate the line in place for sscanf.

                switch (c)
                {
                    case 'm': // Malloc.
                    {
                        nScanfResult = sscanf(mpStreamPosition, " %p %u %d", &pResult, &nSize, &nAllocationFlags);

                        if ((nScanfResult >= 2) && (nScanfResult <= 3) &&
                            (!pResult || ((unsigned)pResult > kARMaxValidBadPointer)) && (nSize < kARMaxSize))
                        {
                            if ((mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneral) || (mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneralDebug))
                                pData = mpPlaybackAllocator->Malloc(nSize, nAllocationFlags);
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeMalloc)
                                pData = malloc(nSize);
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeNew)
                                pData = new char[nSize];
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeCustom)
                            {
                                pData = NULL;

                                if (mpHookFunction)
                                {
                                    HookInfo hookInfo;
                                    memset(&hookInfo, 0, sizeof(hookInfo));
                                    hookInfo.mHookType = kHookTypeMalloc;
                                    hookInfo.mnSizeInputTotal = nSize;
                                    hookInfo.mnSizeInput = nSize;
                                    hookInfo.mnAllocationFlags = nAllocationFlags;
                                    mpHookFunction(&hookInfo, mpHookFunctionContext);
                                    pData = hookInfo.mpDataOutput;
                                }
                            }
                            else // kPlaybackAllocatorTypeNULL
                                pData = (void *)(mnCurrentEventCount + 1);

                            if (pData)
                            {
                                if (mPlaybackAllocatorType != kPlaybackAllocatorTypeNULL)
                                    memset(pData, kARPlaybackFill, nSize);

                                mHashTable.Insert(pResult, pData);
                            }
                            else
                            {
                                sprintf(errorBuffer, "Failure of Malloc(%u) (event #%u).", (unsigned)nSize, (unsigned)mnCurrentEventCount);
                                AR_ASSERT(false, errorBuffer);
                            }
                        }
                        else
                        {
                            sprintf(errorBuffer, "Bad record (event #%u): %s.", (unsigned)mnCurrentEventCount, mpStreamPosition - 1);
                            AR_ASSERT(false, errorBuffer);
                        }

                        break;
                    }

                    case 'a': // MallocAligned without a specified alignment offset.
                    {
                        nScanfResult = sscanf(mpStreamPosition, " %p %u %u %d", &pResult, &nSize, &nAlignment, &nAllocationFlags);

                        if ((nScanfResult >= 3) && (nScanfResult <= 4) &&
                            (!pResult || ((unsigned)pResult > kARMaxValidBadPointer)) && (nSize < kARMaxSize) &&
                            (nAlignment <= kARMaxAlignment))
                        {
                            if ((mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneral) || (mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneralDebug))
                                pData = mpPlaybackAllocator->MallocAligned(nSize, nAlignment, 0, nAllocationFlags);
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeMalloc)
                                pData = malloc(nSize); // There is no aligned allocation in C or C++.
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeNew)
                                pData = new char[nSize];
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeCustom)
                            {
                                pData = NULL;

                                if (mpHookFunction)
                                {
                                    HookInfo hookInfo;
                                    memset(&hookInfo, 0, sizeof(hookInfo));
                                    hookInfo.mHookType = kHookTypeMallocAligned;
                                    hookInfo.mnSizeInputTotal = nSize;
                                    hookInfo.mnSizeInput = nSize;
                                    hookInfo.mnAlignmentInput = nAlignment;
                                    hookInfo.mnAllocationFlags = nAllocationFlags;
                                    mpHookFunction(&hookInfo, mpHookFunctionContext);
                                    pData = hookInfo.mpDataOutput;
                                }
                            }
                            else // kPlaybackAllocatorTypeNULL
                                pData = (void *)(mnCurrentEventCount + 1);

                            if (pData)
                            {
                                if (mPlaybackAllocatorType != kPlaybackAllocatorTypeNULL)
                                    memset(pData, kARPlaybackFill, nSize);

                                mHashTable.Insert(pResult, pData);
                            }
                            else
                            {
                                sprintf(errorBuffer, "Failure of MallocAligned(%u, %u) (event #%u).", (unsigned)nSize, (unsigned)nAlignment, (unsigned)mnCurrentEventCount);
                                AR_ASSERT(false, errorBuffer);
                            }
                        }
                        else
                        {
                            sprintf(errorBuffer, "Bad record (event #%u): %s.", (unsigned)mnCurrentEventCount, mpStreamPosition - 1);
                            AR_ASSERT(false, errorBuffer);
                        }

                        break;
                    }

                    case 'o': // MallocAligned with a specified alignment offset.
                    {
                        nScanfResult = sscanf(mpStreamPosition, " %p %u %u %u %d", &pResult, &nSize, &nAlignment, &nAlignmentOffset, &nAllocationFlags);

                        if ((nScanfResult >= 4) && (nScanfResult <= 5) && (nSize < kARMaxSize) &&
                            (!pResult || ((unsigned)pResult > kARMaxValidBadPointer)) &&
                            (nAlignment <= kARMaxAlignment) && (nAlignmentOffset <= kARMaxAlignment))
                        {
                            if ((mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneral) || (mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneralDebug))
                                pData = mpPlaybackAllocator->MallocAligned(nSize, nAlignment, nAlignmentOffset, nAllocationFlags);
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeMalloc)
                                pData = malloc(nSize); // There is no aligned allocation in C or C++.
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeNew)
                                pData = new char[nSize];
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeCustom)
                            {
                                pData = NULL;

                                if (mpHookFunction)
                                {
                                    HookInfo hookInfo;
                                    memset(&hookInfo, 0, sizeof(hookInfo));
                                    hookInfo.mHookType = kHookTypeMallocAligned;
                                    hookInfo.mnSizeInputTotal = nSize;
                                    hookInfo.mnSizeInput = nSize;
                                    hookInfo.mnAlignmentInput = nAlignment;
                                    hookInfo.mnAlignmentOffsetInput = nAlignmentOffset;
                                    hookInfo.mnAllocationFlags = nAllocationFlags;
                                    mpHookFunction(&hookInfo, mpHookFunctionContext);
                                    pData = hookInfo.mpDataOutput;
                                }
                            }
                            else // kPlaybackAllocatorTypeNULL
                                pData = (void *)(mnCurrentEventCount + 1);

                            if (pData)
                            {
                                if (mPlaybackAllocatorType != kPlaybackAllocatorTypeNULL)
                                    memset(pData, kARPlaybackFill, nSize);

                                mHashTable.Insert(pResult, pData);
                            }
                            else
                            {
                                sprintf(errorBuffer, "Failure of MallocAligned(%u, %u, %u) (event #%u).", (unsigned)nSize, (unsigned)nAlignment, (unsigned)nAlignmentOffset, (unsigned)mnCurrentEventCount);
                                AR_ASSERT(false, errorBuffer);
                            }
                        }
                        else
                        {
                            sprintf(errorBuffer, "Bad record (event #%u): %s.", (unsigned)mnCurrentEventCount, mpStreamPosition - 1);
                            AR_ASSERT(false, errorBuffer);
                        }

                        break;
                    }

                    case 'c': // Calloc.
                    {
                        nScanfResult = sscanf(mpStreamPosition, " %p %u %u %d", &pResult, &nElementCount, &nSize, &nAllocationFlags);

                        if ((nScanfResult >= 3) && (nScanfResult <= 4) &&
                            (!pResult || ((unsigned)pResult > kARMaxValidBadPointer)) &&
                            (nElementCount < kARMaxElementCount) && (nSize < kARMaxSize))
                        {
                            if ((mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneral) || (mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneralDebug))
                                pData = mpPlaybackAllocator->Calloc(nElementCount, nSize, nAllocationFlags);
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeMalloc)
                                pData = calloc(nElementCount, nSize);
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeNew)
                                pData = new char[nElementCount * nSize];
                            else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeCustom)
                            {
                                pData = NULL;

                                if (mpHookFunction)
                                {
                                    HookInfo hookInfo;
                                    memset(&hookInfo, 0, sizeof(hookInfo));
                                    hookInfo.mHookType = kHookTypeCalloc;
                                    hookInfo.mnSizeInputTotal = nElementCount * nSize;
                                    hookInfo.mnCountInput = nElementCount;
                                    hookInfo.mnSizeInput = nSize;
                                    hookInfo.mnAllocationFlags = nAllocationFlags;
                                    mpHookFunction(&hookInfo, mpHookFunctionContext);
                                    pData = hookInfo.mpDataOutput;
                                }
                            }
                            else // kPlaybackAllocatorTypeNULL
                                pData = (void *)(mnCurrentEventCount + 1);

                            if (pData)
                            {
                                if (mPlaybackAllocatorType != kPlaybackAllocatorTypeNULL)
                                    memset(pData, kARPlaybackFill, nElementCount * nSize);

                                mHashTable.Insert(pResult, pData);
                            }
                            else
                            {
                                sprintf(errorBuffer, "Failure of Calloc(%u) (event #%u).", (unsigned)nSize, (unsigned)mnCurrentEventCount);
                                AR_ASSERT(false, errorBuffer);
                            }
                        }
                        else
                        {
                            sprintf(errorBuffer, "Bad record (event #%u): %s", (unsigned)mnCurrentEventCount, mpStreamPosition - 1);
                            AR_ASSERT(false, errorBuffer);
                        }

                        break;
                    }

                    case 'r': // Realloc.
                    {
                        nScanfResult = sscanf(mpStreamPosition, " %p %p %u %d", &pResult, &pData, &nSize, &nAllocationFlags);

                        // A corrupt realloc record is skipped without a report.
                        if ((nScanfResult >= 3) && (nScanfResult <= 4) &&
                            (!pResult || ((unsigned)pResult > kARMaxValidBadPointer)) &&
                            (!pData || ((unsigned)pData > kARMaxValidBadPointer)) && (nSize < kARMaxSize))
                        {
                            void *pPtr = NULL;

                            if (!pData || mHashTable.Find(pData, &pPtr)) // Note that Realloc allows pData to be NULL.
                            {
                                if (pData)
                                    mHashTable.Remove(pData);
                                else
                                    pPtr = NULL;

                                if ((mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneral) || (mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneralDebug))
                                    pPtr = mpPlaybackAllocator->Realloc(pPtr, nSize, nAllocationFlags);
                                else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeMalloc)
                                    pPtr = realloc(pPtr, nSize); // We assume realloc won't fail and thus blindly assign the return value to pPtr.
                                else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeNew)
                                {
                                    const char *const pDataOld = (const char *)pPtr;
                                    pPtr = new char[nSize];
                                    delete[] pDataOld;
                                }
                                else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeCustom)
                                {
                                    if (mpHookFunction)
                                    {
                                        HookInfo hookInfo;
                                        memset(&hookInfo, 0, sizeof(hookInfo));
                                        hookInfo.mHookType = kHookTypeRealloc;
                                        hookInfo.mpDataInput = pPtr;
                                        hookInfo.mnSizeInputTotal = nSize;
                                        hookInfo.mnSizeInput = nSize;
                                        hookInfo.mnAllocationFlags = nAllocationFlags;
                                        mpHookFunction(&hookInfo, mpHookFunctionContext);
                                        pPtr = hookInfo.mpDataOutput;
                                    }
                                    else
                                        pPtr = NULL;
                                }
                                else // kPlaybackAllocatorTypeNULL
                                    pPtr = (void *)(mnCurrentEventCount + 1);

                                if (pPtr)
                                {
                                    if (mPlaybackAllocatorType != kPlaybackAllocatorTypeNULL)
                                        memset(pPtr, kARPlaybackFill, nSize);

                                    mHashTable.Insert(pResult, pPtr);
                                }
                                else
                                {
                                    sprintf(errorBuffer, "Failure of Realloc(0x%p, %u) (event #%u).", pPtr, (unsigned)nSize, (unsigned)mnCurrentEventCount);
                                    AR_ASSERT(false, errorBuffer);
                                }
                            }
                            else
                            {
                                sprintf(errorBuffer, "Bad record (event #%u): %s", (unsigned)mnCurrentEventCount, mpStreamPosition - 1);
                                AR_ASSERT(false, errorBuffer);
                            }
                        }

                        break;
                    }

                    case 'f': // Free.
                    {
                        nScanfResult = sscanf(mpStreamPosition, " %p", &pData);

                        if ((nScanfResult == 1) && (!pData || ((unsigned)pData > kARMaxValidBadPointer)))
                        {
                            if (pData)
                            {
                                void *pPtr = NULL;

                                if (mHashTable.Find(pData, &pPtr))
                                {
                                    mHashTable.Remove(pData);

                                    if ((mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneral) || (mPlaybackAllocatorType == kPlaybackAllocatorTypeGeneralDebug))
                                        mpPlaybackAllocator->Free(pPtr);
                                    else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeMalloc)
                                        free(pPtr);
                                    else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeNew)
                                        delete[] (const char *)pPtr;
                                    else if (mPlaybackAllocatorType == kPlaybackAllocatorTypeCustom)
                                    {
                                        if (mpHookFunction)
                                        {
                                            HookInfo hookInfo;
                                            memset(&hookInfo, 0, sizeof(hookInfo));
                                            hookInfo.mHookType = kHookTypeFree;
                                            hookInfo.mpDataInput = pPtr;
                                            mpHookFunction(&hookInfo, mpHookFunctionContext);
                                        }
                                    }
                                }
                                else
                                {
                                    sprintf(errorBuffer, "Pointer not found for Free: 0x%p (event #%u).", pPtr, (unsigned)mnCurrentEventCount);
                                    AR_ASSERT(false, errorBuffer);
                                }
                            }
                        }
                        else
                        {
                            sprintf(errorBuffer, "Bad record (event #%u): %s", (unsigned)mnCurrentEventCount, mpStreamPosition - 1);
                            AR_ASSERT(false, errorBuffer);
                        }

                        break;
                    }

                    default:
                    {
                        sprintf(errorBuffer, "Bad record (event #%u): %s", (unsigned)mnCurrentEventCount, mpStreamPosition - 1);
                        AR_ASSERT(false, errorBuffer);
                        break;
                    }
                } // switch

                if (nScanfResult > 0)
                {
                    mnCurrentEventCount++;
                    mnEventTime = GetPPMallocDebugTimeUs();
                }

                mpStreamPosition = pLineEnd + 1;
            } while ((nScanfResult == 0) && (mpStreamPosition < mpStreamEnd));

            bReturnValue = (nScanfResult > 0);
        }
    }

    return bReturnValue;
}

/**
  \brief The recorder's assert: prints the message when the expression is false.
  \param bExpression  The asserted expression.
  \param pMessage     The message.
*/
// 0x830C8330
void EA::Allocator::AR_Assert(bool bExpression, char *pMessage)
{
    if (!bExpression)
        printf("%s\n", pMessage);
}

/**
  \brief Writes a pointer's value as digits in a base.
  \param pValue       The pointer.
  \param pBuffer      Receives the digits, 0-terminated.
  \param nBase        The base (2 to 16; otherwise pBuffer gets an empty string).
  \param ppBufferEnd  If not NULL, receives the address of the terminating 0.
  \return             pBuffer.
*/
// 0x830C8350
char *EA::Allocator::AR_PtrToString(const void *pValue, char *pBuffer, int nBase, char **ppBufferEnd)
{
    int i(0), j(0);
    char pBufferBackwards[96];
    unsigned int nValueUnsigned = (unsigned int)pValue;

    if ((nBase < 2) || (nBase > 16))
    {
        pBuffer[0] = 0;
        return pBuffer;
    }

    do
    {
        char c = (char)('0' + (nValueUnsigned % (unsigned)nBase));

        if (c > '9')
            c += (('a' - '9') - 1);

        pBufferBackwards[j++] = c;
        nValueUnsigned /= (unsigned)nBase;
    } while (nValueUnsigned > 0);

    --j; // Move back to the last valid character.

    while (j >= 0)
        pBuffer[i++] = pBufferBackwards[j--];

    pBuffer[i] = 0;

    if (ppBufferEnd)
        *ppBufferEnd = pBuffer + i;

    return pBuffer;
}

/**
  \brief Writes a size as digits in a base.
  \param nValue       The size.
  \param pBuffer      Receives the digits, 0-terminated.
  \param nBase        The base (2 to 16; otherwise pBuffer gets an empty string).
  \param ppBufferEnd  If not NULL, receives the address of the terminating 0.
  \return             pBuffer.
*/
// 0x830C8418
char *EA::Allocator::AR_SizeToString(unsigned int nValue, char *pBuffer, int nBase, char **ppBufferEnd)
{
    int i(0), j(0);
    char pBufferBackwards[96];
    unsigned int nValueUnsigned = (unsigned int)nValue;

    if ((nBase < 2) || (nBase > 16))
    {
        pBuffer[0] = 0;
        return pBuffer;
    }

    do
    {
        char c = (char)('0' + (nValueUnsigned % (unsigned int)nBase));

        if (c > '9')
            c += (('a' - '9') - 1);

        pBufferBackwards[j++] = c;
        nValueUnsigned /= (unsigned int)nBase;
    } while (nValueUnsigned > 0);

    --j; // Move back to the last valid character.

    while (j >= 0)
        pBuffer[i++] = pBufferBackwards[j--];

    pBuffer[i] = 0;

    if (ppBufferEnd)
        *ppBufferEnd = pBuffer + i;

    return pBuffer;
}
