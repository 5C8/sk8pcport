// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 memory manager: an optional first-fit allocator over a buffer the game hands to the library.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVEMEMORYMANAGER_H
#define MASSIVEMEMORYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdio.h>

namespace MassiveAdClient3 {

class CMassiveCriticalSection;

/// Header in front of every block of the managed buffer (8 bytes, 8-byte aligned sizes that include the header). A
/// free block is linked into the manager's free list; an allocated one has pNext NULL and its data right after the
/// header.
struct _MassiveMemoryHeader
{
    int iSize;
    _MassiveMemoryHeader *pNext;
};

/// The library's allocator when the game passes a buffer to the initialization (16 bytes, placed at the start of that
/// buffer by placement new): Initialize points the InternalMalloc/InternalFree hooks at Allocate and Free, Shutdown
/// restores malloc and free. Blocks come from a first-fit free list in address order; freed blocks are merged with
/// their neighbours. A critical section guards the list once it exists; each allocation and free can be logged to a
/// CSV file.
class CMassiveMemoryManager
{
public:
    // 0x834B2210
    static void *operator new(unsigned int uSize, void *pPlacement)
    {
        return pPlacement;
    }

    ~CMassiveMemoryManager();

    CMassiveMemoryManager(signed char *pBuffer, int iBufferSize);

    int GetNumFreeSpaceBytes();
    int GetNumFreeSpaceBlocks();
    int GetBufferSize();
    float GetFragFactor();
    int GetAlignedSize(int iSize);

    static int Shutdown();
    static void *Allocate(unsigned int uSize);
    static void Free(void *pMemory);
    static int Initialize(signed char *pBuffer, int iBufferSize);

private:
    _MassiveMemoryHeader *FindFirstFree(int iSize);
    int RemoveFreeSpace(_MassiveMemoryHeader *pBlock);
    int ConsolidateFreeSpace(_MassiveMemoryHeader *pPrevious, _MassiveMemoryHeader *pBlock);
    static void LockMemoryManager(char *szCaller);
    static void UnlockMemoryManager(char *szCaller);
    void InitializeMemoryLogging();
    void ShutdownMemoryLogging();
    void LogAllocation(_MassiveMemoryHeader *pBlock);
    void LogFree(_MassiveMemoryHeader *pBlock);
    int AddFreeSpace(_MassiveMemoryHeader *pBlock);

    _MassiveMemoryHeader *m_pFreeList;  // 0x0: free blocks in address order
    int m_iFreeSpaceBytes;              // 0x4
    int m_iBufferSize;                  // 0x8: the whole buffer, this object included
    FILE *m_pLogFile;                   // 0xC: memory usage CSV, or NULL

    static CMassiveMemoryManager *m_pInstance;
    static CMassiveCriticalSection *m_pcsMemoryManager;
    static int m_bInitializing;         // set while the lock is created or destroyed: no locking
};

} // namespace MassiveAdClient3

#endif // MASSIVEMEMORYMANAGER_H
