// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's AllocationRecorder: records allocation activity to a text file (one line per
/// malloc/realloc/calloc/free) and plays such a recording back through a chosen allocator.
///
/// The library shipped without debug info, so this file was rebuilt from the binary (layout, names
/// of statics and locals are reconstructions); names follow the PPMalloc 1.23.04 reference and the
/// Skate 2 PDB (PPMalloc 1.13.01), member layout is this version's (1.11.03), read from the code.

#ifndef PPMALLOC_EAALLOCATIONRECORDER_H
#define PPMALLOC_EAALLOCATIONRECORDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

#include "ppmalloc/EAGeneralAllocator.h"
#include "ppmalloc/EAGeneralAllocatorDebug.h"

namespace EA {
namespace Allocator {

/// The file a recorder records to or plays back from when Init gets no name.
extern const char *kAR_DefaultStreamName;

/// Records allocations as lines of text ("m <ptr> <size> [<flags>]", "a"/"o" for aligned
/// allocations, "c" calloc, "r" realloc, "f" free) to a file, either by explicit Record* calls or
/// by hooking a GeneralAllocator (RecordAllocator), and plays a recording back event by event.
class AllocationRecorder
{
public:
    /// What the recorder is doing.
    enum Mode
    {
        kModeNone,       ///< Not initialized; the Record functions still work with a caller buffer.
        kModeRecord,     ///< Recording.
        kModePlayback    ///< Playing back.
    };

    /// The allocator a playback allocates with.
    enum PlaybackAllocatorType
    {
        kPlaybackAllocatorTypeNULL,         ///< No allocations; Malloc returns an ever growing dummy value.
        kPlaybackAllocatorTypeMalloc,       ///< C malloc, calloc, realloc and free.
        kPlaybackAllocatorTypeNew,          ///< C++ new[] and delete[].
        kPlaybackAllocatorTypeGeneral,      ///< A GeneralAllocator.
        kPlaybackAllocatorTypeGeneralDebug, ///< A GeneralAllocatorDebug.
        kPlaybackAllocatorTypeCustom        ///< The playback hook function (SetPlaybackHook).
    };

    /// The operation a playback hook is asked to do.
    enum HookType
    {
        kHookTypeMalloc,        // Designated by 'm'
        kHookTypeMallocAligned, // Designated by 'a' or 'o'
        kHookTypeCalloc,        // Designated by 'c'
        kHookTypeRealloc,       // Designated by 'r'
        kHookTypeFree           // Designated by 'f'
    };

    /// What a playback hook gets: the operation, its inputs, and where it puts the result.
    struct HookInfo
    {
        HookType mHookType;                  ///< One of enum HookType.
        unsigned int mnSizeInputTotal;       ///< For Malloc, Calloc, Realloc, MallocAligned.
        const void *mpDataInput;             ///< For Realloc, Free.
        unsigned int mnCountInput;           ///< For Calloc.
        unsigned int mnSizeInput;            ///< For Malloc, Realloc.
        unsigned int mnAlignmentInput;       ///< For MallocAligned.
        unsigned int mnAlignmentOffsetInput; ///< For MallocAligned.
        int mnAllocationFlags;               ///< For all allocation functions.
        void *mpDataOutput;                  ///< For Malloc, Calloc, Realloc, MallocAligned.
    };

    typedef void (*HookFunctionType)(HookInfo *pHookInfo, void *pContext);

    AllocationRecorder(Mode mode = kModeNone, const char *pStreamName = NULL,
                       PlaybackAllocatorType playbackAllocatorType = kPlaybackAllocatorTypeGeneralDebug);
    ~AllocationRecorder();

    bool Init(Mode mode, const char *pStreamName = NULL,
              PlaybackAllocatorType playbackAllocatorType = kPlaybackAllocatorTypeGeneralDebug);
    bool Shutdown();

    void RecordMalloc(const void *pResult, unsigned int nSize, unsigned int nAlignment = 0,
                      unsigned int nAlignmentOffset = 0, int nAllocationFlags = 0, char *pBuffer = NULL);
    void RecordRealloc(const void *pResult, const void *pData, unsigned int nSize, int nAllocationFlags = 0,
                       char *pBuffer = NULL);
    void RecordCalloc(const void *pResult, unsigned int nElementCount, unsigned int nElementSize,
                      int nAllocationFlags = 0, char *pBuffer = NULL);
    void RecordFree(const void *pData, char *pBuffer = NULL);

    void RecordAllocator(GeneralAllocator *pAllocator, bool bEnable);
    GeneralAllocator *GetPlaybackAllocator();

    void SetPlaybackHook(HookFunctionType pHookFunction, void *pContext);
    void Playback(unsigned int nStepCount = (unsigned int)~0);
    bool PlaybackStep();

    unsigned int GetCurrentEventCount() const;
    unsigned int GetTotalEventCount() const;

protected:
    static void HookFunction(const GeneralAllocator::HookInfo *pHookInfo, void *pContext);

    Mode mMode;                                   ///< One of enum Mode.
    PlaybackAllocatorType mPlaybackAllocatorType; ///< Playback allocator to use.
    char *mpStreamName;                           ///< Path of the recording file (new[] copy).
    void *mpStreamHandle;                         ///< The open recording file (FILE *), or NULL.
    char *mpStreamData;                           ///< The whole recording, read in for playback.
    unsigned int mnStreamDataSize;                ///< Its length in chars.
    char *mpStreamPosition;                       ///< The next char to play back.
    char *mpStreamEnd;                            ///< The end of the stream data.
    unsigned int mnCurrentEventCount;             ///< Count of processed events.
    unsigned int mnTotalEventCount;               ///< Count of all events (lines) of a playback.
    unsigned __int64 mnEventTime;                 ///< Time of the last event, in microseconds.
    HookFunctionType mpHookFunction;              ///< Playback hook for kPlaybackAllocatorTypeCustom.
    void *mpHookFunctionContext;                  ///< Context passed to it.
    GeneralAllocator *mpRecordedAllocator;        ///< Allocator hooked by RecordAllocator.
    GeneralAllocator *mpPlaybackAllocator;        ///< Allocator used for playback.
    void *mpMutex;                                ///< Mutex made in mpMutexData by Init, or NULL.
    unsigned int mpMutexData[8];                  ///< Memory the mutex is made in.

    /// Maps recorded pointers to the playback's own allocations (chained buckets of HashPairs).
    class HashTable
    {
    public:
        // 0x830C7E28
        HashTable() : mppTable(NULL), mbReHashing(false), mnTableSize(0), mnTableSizeMin(4096), mnElementCount(0) { }

        // 0x830CDBB8
        ~HashTable() { Clear(true); }

        void Insert(const void *pKey, const void *pValue);
        bool Find(const void *pKey, void **ppValue) const;
        bool Remove(const void *pKey);
        void Clear(bool bDestroyTable);
        void Nuke();

    protected:
        friend class AllocationRecorder;

        void ReHash(int nNewTableSize);

        // 0x830C7E48
        int Hash(const void *pKey) const { return ((int)pKey / 8) % mnTableSize; }

        /// One key/value entry of a bucket's list.
        struct HashPair
        {
            // 0x830C7E78
            HashPair(const void *pKey = NULL, const void *pValue = NULL, HashPair *pNext = NULL)
                : mpKey(pKey), mpValue(pValue), mpNext(pNext) { }

            const void *mpKey;
            const void *mpValue;
            HashPair *mpNext;
        };

        HashPair **mppTable;
        bool mbReHashing;
        int mnTableSize;
        int mnTableSizeMin;
        int mnElementCount;
    };

    HashTable mHashTable;
};

} // namespace Allocator
} // namespace EA

#endif // PPMALLOC_EAALLOCATIONRECORDER_H
