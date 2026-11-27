// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 memory manager: an optional first-fit allocator over a buffer the game hands to the library.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "MassiveMemoryManager.h"
#include "MassiveCriticalSection.h"
#include "MassivePlatform.h"
#include "Log.h"

// Smallest buffer Initialize accepts (64 KB). A plain global with C++ linkage (?MEMORY_MANAGER_MINIMUM_BUFFER_SIZE@@3IA).
unsigned int MEMORY_MANAGER_MINIMUM_BUFFER_SIZE = 0x10000;

namespace MassiveAdClient3 {

enum
{
    kBlockAlignment = 8,    // block sizes (header included) are multiples of this
    kLogLineSize = 256      // one line of the memory usage CSV
};

CMassiveMemoryManager *CMassiveMemoryManager::m_pInstance = NULL;
CMassiveCriticalSection *CMassiveMemoryManager::m_pcsMemoryManager = NULL;
int CMassiveMemoryManager::m_bInitializing = 0;

/**
 \brief Does nothing: Shutdown clears the buffer the manager lives in.
*/
// 0x834B2218
CMassiveMemoryManager::~CMassiveMemoryManager()
{
}

/**
 \brief Finds the first free block large enough.
 \param iSize  Block size needed, header included.
 \return       The block, or NULL.
*/
// 0x834B2220
_MassiveMemoryHeader *CMassiveMemoryManager::FindFirstFree(int iSize)
{
    _MassiveMemoryHeader *pBlock = m_pFreeList;
    while (pBlock && pBlock->iSize < iSize)
    {
        pBlock = pBlock->pNext;
    }

    return pBlock;
}

/**
 \brief Unlinks a block from the free list and takes its size from the free byte count.
 \param pBlock  The free block.
 \return        1, or 0 if pBlock is NULL or not in the list.
*/
// 0x834B2248
int CMassiveMemoryManager::RemoveFreeSpace(_MassiveMemoryHeader *pBlock)
{
    if (!pBlock)
    {
        return 0;
    }

    m_iFreeSpaceBytes -= pBlock->iSize;

    _MassiveMemoryHeader *pPrevious = NULL;
    _MassiveMemoryHeader *pCurrent = m_pFreeList;
    while (pCurrent)
    {
        if (pCurrent == pBlock)
        {
            if (pPrevious)
            {
                pPrevious->pNext = pCurrent->pNext;
            }
            else
            {
                m_pFreeList = pCurrent->pNext;
            }

            return 1;
        }

        pPrevious = pCurrent;
        pCurrent = pCurrent->pNext;
    }

    CLog::Log(LOG_LEVEL_SEVERE, "CMassiveMemoryManager", "Could not find free space node(%.2x) to remove from list.",
              pBlock);
    return 0;
}

/**
 \brief Merges a free block with the free blocks right before and after it in memory, and clears the merged block.
 \param pPrevious  The block before pBlock in the free list, or NULL.
 \param pBlock     The block just added to the free list.
 \return           1, or 0 if pBlock is NULL.
*/
// 0x834B22E0
int CMassiveMemoryManager::ConsolidateFreeSpace(_MassiveMemoryHeader *pPrevious, _MassiveMemoryHeader *pBlock)
{
    if (!pBlock)
    {
        CLog::Log(LOG_LEVEL_SEVERE, "CMassiveMemoryManager",
                  "Target sent to Consolidate is NULL, No consolidation will occur.");
        return 0;
    }

    _MassiveMemoryHeader *pNextBlock = pBlock->pNext;
    _MassiveMemoryHeader *pMerged = pBlock;
    int iMergedSize = pBlock->iSize;
    _MassiveMemoryHeader *pMergedNext = pNextBlock;

    if (pPrevious && (_MassiveMemoryHeader *)((char *)pPrevious + pPrevious->iSize) == pBlock)
    {
        pMerged = pPrevious;
        iMergedSize += pPrevious->iSize;
    }

    if (pNextBlock && pNextBlock == (_MassiveMemoryHeader *)((char *)pMerged + iMergedSize))
    {
        pMergedNext = pNextBlock->pNext;
        iMergedSize = pNextBlock->iSize + iMergedSize;
    }

    memset(pMerged, 0, iMergedSize);
    pMerged->iSize = iMergedSize;
    pMerged->pNext = pMergedNext;
    return 1;
}

/**
 \brief Reads the free byte count.
 \return  Bytes in free blocks, headers included.
*/
// 0x834B2388
int CMassiveMemoryManager::GetNumFreeSpaceBytes()
{
    return m_iFreeSpaceBytes;
}

/**
 \brief Counts the free blocks.
 \return  Length of the free list.
*/
// 0x834B2390
int CMassiveMemoryManager::GetNumFreeSpaceBlocks()
{
    int iBlockCount = 0;
    for (_MassiveMemoryHeader *pBlock = m_pFreeList; pBlock; pBlock = pBlock->pNext)
    {
        iBlockCount++;
    }

    return iBlockCount;
}

/**
 \brief Reads the buffer size.
 \return  Size of the whole buffer, the manager included.
*/
// 0x834B23B0
int CMassiveMemoryManager::GetBufferSize()
{
    return m_iBufferSize;
}

/**
 \brief Measures fragmentation: the average free block size as a fraction of all free space (1 for one free block).
 \return  The factor, 0 without free blocks.
*/
// 0x834B23B8
float CMassiveMemoryManager::GetFragFactor()
{
    if (GetNumFreeSpaceBlocks() == 0)
    {
        return 0.0f;
    }

    return (float)(GetNumFreeSpaceBytes() / GetNumFreeSpaceBlocks()) / (float)GetNumFreeSpaceBytes();
}

/**
 \brief Rounds a size up to the block alignment.
 \param iSize  Size in bytes.
 \return       iSize rounded up to a multiple of kBlockAlignment.
*/
// 0x834B2450
int CMassiveMemoryManager::GetAlignedSize(int iSize)
{
    if (iSize % kBlockAlignment != 0)
    {
        iSize = (iSize / kBlockAlignment + 1) * kBlockAlignment;
    }

    return iSize;
}

/**
 \brief Enters the manager's lock, unless it is being created or destroyed or does not exist.
 \param szCaller  Name of the caller, for the critical section's diagnostics.
*/
// 0x834B2480
void CMassiveMemoryManager::LockMemoryManager(char *szCaller)
{
    if (!m_bInitializing && m_pcsMemoryManager)
    {
        m_pcsMemoryManager->Enter(szCaller);
    }
}

/**
 \brief Leaves the manager's lock, unless it is being created or destroyed or does not exist.
 \param szCaller  Name of the caller, for the critical section's diagnostics.
*/
// 0x834B24B0
void CMassiveMemoryManager::UnlockMemoryManager(char *szCaller)
{
    if (!m_bInitializing && m_pcsMemoryManager)
    {
        m_pcsMemoryManager->Exit(szCaller);
    }
}

/**
 \brief Opens the memory usage CSV (DEFAULT_MEMORY_LOG_NAME) and writes its column names.
*/
// 0x834B24E0
void CMassiveMemoryManager::InitializeMemoryLogging()
{
    m_pInstance->m_pLogFile = MassiveFileOpen(DEFAULT_MEMORY_LOG_NAME, "wb");
    if (m_pInstance->m_pLogFile)
    {
        MassiveFilePrintf(m_pInstance->m_pLogFile, "Address,Allocation,Deallocation,Space Used,Frag Factor\n");
    }
}

/**
 \brief Closes the memory usage CSV.
*/
// 0x834B2540
void CMassiveMemoryManager::ShutdownMemoryLogging()
{
    if (m_pInstance->m_pLogFile)
    {
        MassiveFileClose(m_pInstance->m_pLogFile);
    }
}

/**
 \brief Writes an allocation to the memory usage CSV.
 \param pBlock  The allocated block.
*/
// 0x834B2560
void CMassiveMemoryManager::LogAllocation(_MassiveMemoryHeader *pBlock)
{
    if (m_pInstance->m_pLogFile)
    {
        char szLine[kLogLineSize];
        _snprintf(szLine, kLogLineSize, "0x%x,%u,%u,%u,%.2f\n", pBlock, pBlock->iSize, 0,
                  m_pInstance->GetBufferSize() - m_pInstance->GetNumFreeSpaceBytes(), m_pInstance->GetFragFactor());
        MassiveFilePrintf(m_pInstance->m_pLogFile, szLine);
    }
}

/**
 \brief Writes a free to the memory usage CSV (before the block goes back to the free list).
 \param pBlock  The block being freed.
*/
// 0x834B25E0
void CMassiveMemoryManager::LogFree(_MassiveMemoryHeader *pBlock)
{
    if (m_pInstance->m_pLogFile)
    {
        char szLine[kLogLineSize];
        _snprintf(szLine, kLogLineSize, "0x%x,%u,%u,%u,%.2f\n", pBlock, 0, pBlock->iSize,
                  m_pInstance->GetBufferSize() - m_pInstance->GetNumFreeSpaceBytes() - pBlock->iSize,
                  m_pInstance->GetFragFactor());
        MassiveFilePrintf(m_pInstance->m_pLogFile, szLine);
    }
}

/**
 \brief Sets the manager up at the start of the buffer: the rest of the buffer becomes one cleared free block.
 \param pBuffer      The buffer (the manager itself is placed at its start).
 \param iBufferSize  Size of the buffer.
*/
// 0x834B2668
CMassiveMemoryManager::CMassiveMemoryManager(signed char *pBuffer, int iBufferSize)
{
    m_iBufferSize = iBufferSize;
    m_pFreeList = (_MassiveMemoryHeader *)(pBuffer + sizeof(CMassiveMemoryManager));
    m_iFreeSpaceBytes = iBufferSize - sizeof(CMassiveMemoryManager);
    m_pLogFile = NULL;
    memset(m_pFreeList, 0, m_iFreeSpaceBytes);
    m_pFreeList->iSize = m_iFreeSpaceBytes;
}

/**
 \brief Destroys the manager: closes the log, deletes the lock, clears the whole buffer and points the allocation
        hooks back at malloc and free.
 \return  1 if every block had been freed, 0 if some were still allocated or there was no manager.
*/
// 0x834B26C8
int CMassiveMemoryManager::Shutdown()
{
    if (!m_pInstance)
    {
        CLog::Log(LOG_LEVEL_ERROR, "CMassiveMemoryManager", "No instance of Memory Manager exists to shutdown.");
        return 0;
    }

    m_pInstance->ShutdownMemoryLogging();

    // No locking while the lock itself is destroyed.
    m_bInitializing = 1;
    if (m_pcsMemoryManager)
    {
        delete m_pcsMemoryManager;
        m_pcsMemoryManager = NULL;
    }
    m_bInitializing = 0;

    int bLeaked = m_pInstance->m_iFreeSpaceBytes < m_pInstance->m_iBufferSize - (int)sizeof(CMassiveMemoryManager);
    memset(m_pInstance, 0, m_pInstance->m_iBufferSize);
    m_pInstance = NULL;
    InternalFree = free;
    InternalMalloc = malloc;
    return !bLeaked;
}

/**
 \brief Adds a block to the free list (kept in address order) and its size to the free byte count, then merges it
        with its free neighbours.
 \param pBlock  The block, cleared, with its size set.
 \return        1.
*/
// 0x834B27C0
int CMassiveMemoryManager::AddFreeSpace(_MassiveMemoryHeader *pBlock)
{
    m_iFreeSpaceBytes += pBlock->iSize;

    _MassiveMemoryHeader *pPrevious = NULL;
    _MassiveMemoryHeader *pCurrent = m_pFreeList;
    if (!pCurrent)
    {
        m_pFreeList = pBlock;
        return 1;
    }

    while (pCurrent)
    {
        if (pBlock < pCurrent)
        {
            // Insert in front of the first block at a higher address.
            if (pCurrent == m_pFreeList)
            {
                m_pFreeList = pBlock;
            }

            if (pPrevious)
            {
                pPrevious->pNext = pBlock;
            }

            pBlock->pNext = pCurrent;
            break;
        }

        pPrevious = pCurrent;
        pCurrent = pCurrent->pNext;
        if (!pCurrent)
        {
            // Last in the list.
            pPrevious->pNext = pBlock;
            break;
        }
    }

    ConsolidateFreeSpace(pPrevious, pBlock);
    return 1;
}

/**
 \brief Allocates from the managed buffer (the InternalMalloc hook while the manager exists): the first free block
        large enough is split, unless the rest would be too small for a block header.
 \param uSize  Bytes needed.
 \return       The memory, or NULL.
*/
// 0x834B2858
void *CMassiveMemoryManager::Allocate(unsigned int uSize)
{
    if (!m_pInstance)
    {
        CLog::Log(LOG_LEVEL_SEVERE, "CMassiveMemoryManager",
                  "Memory Manager allocator being used yet not instance of MemoryManager exists.  Returning NULL.");
        return NULL;
    }

    LockMemoryManager("Allocate");

    // Block size: the header and the data, rounded up to the alignment.
    int iBlockSize = uSize + sizeof(_MassiveMemoryHeader);
    if (iBlockSize % kBlockAlignment != 0)
    {
        iBlockSize = (iBlockSize / kBlockAlignment + 1) * kBlockAlignment;
    }

    // First fit.
    _MassiveMemoryHeader *pBlock;
    for (pBlock = m_pInstance->m_pFreeList; pBlock; pBlock = pBlock->pNext)
    {
        if (pBlock->iSize >= iBlockSize)
        {
            break;
        }
    }

    if (!pBlock)
    {
        CLog::Log(LOG_LEVEL_SEVERE, "CMassiveMemoryManager", "Memory Manager could not find free space of size %d",
                  iBlockSize);
        UnlockMemoryManager("Allocate");
        return NULL;
    }

    m_pInstance->RemoveFreeSpace(pBlock);

    int iRemainder = pBlock->iSize - iBlockSize;
    if (iRemainder != 0)
    {
        if (iRemainder > 0 && iRemainder < sizeof(_MassiveMemoryHeader))
        {
            // Too small to be a block of its own: hand out the whole block.
            iBlockSize = pBlock->iSize;
        }
        else
        {
            _MassiveMemoryHeader *pRemainder = (_MassiveMemoryHeader *)((char *)pBlock + iBlockSize);
            memset(pRemainder, 0, iRemainder);
            pRemainder->iSize = iRemainder;
            m_pInstance->AddFreeSpace(pRemainder);
        }
    }

    pBlock->iSize = iBlockSize;
    pBlock->pNext = NULL;
    m_pInstance->LogAllocation(pBlock);

    void *pMemory = pBlock + 1;
    UnlockMemoryManager("Allocate");
    return pMemory;
}

/**
 \brief Frees memory from Allocate (the InternalFree hook while the manager exists): the block is cleared and goes
        back to the free list. Addresses outside the buffer are only logged.
 \param pMemory  The memory.
*/
// 0x834B29F8
void CMassiveMemoryManager::Free(void *pMemory)
{
    if (!m_pInstance)
    {
        CLog::Log(LOG_LEVEL_SEVERE, "CMassiveMemoryManager",
                  "Memory Manager allocator being used yet not instance of MemoryManager exists.  Returning NULL.");
        return;
    }

    LockMemoryManager("Free");

    // Signed address compares, as the binary makes them.
    int iAddress = (int)pMemory;
    int iBufferStart = (int)m_pInstance;
    int iBufferEnd = iBufferStart + m_pInstance->m_iBufferSize;
    if (iAddress < iBufferStart || iAddress > iBufferEnd)
    {
        CLog::Log(LOG_LEVEL_SEVERE, "CMassiveMemoryManager",
                  "Address 0x%.2x is not in range(%.2x to %.2x) being managed by the Memory Manager.  Memory will NOT "
                  "be freed.",
                  iAddress, iBufferStart, iBufferEnd);
    }
    else
    {
        _MassiveMemoryHeader *pBlock = (_MassiveMemoryHeader *)pMemory - 1;
        int iBlockSize = pBlock->iSize;
        memset(pBlock, 0, iBlockSize);
        pBlock->iSize = iBlockSize;
        m_pInstance->LogFree(pBlock);
        m_pInstance->AddFreeSpace(pBlock);
    }

    UnlockMemoryManager("Free");
}

/**
 \brief Creates the manager in a game buffer and points the InternalMalloc/InternalFree hooks at Allocate and Free.
 \param pBuffer      The buffer.
 \param iBufferSize  Its size, at least MEMORY_MANAGER_MINIMUM_BUFFER_SIZE.
 \return             1, or 0 if a manager already exists or the buffer is NULL or too small.
*/
// 0x834B2B00
int CMassiveMemoryManager::Initialize(signed char *pBuffer, int iBufferSize)
{
    if (m_pInstance)
    {
        CLog::Log(LOG_LEVEL_WARNING, "CMassiveMemoryManager",
                  "Memory Manager is already initialized, will continue using previous buffer.");
        return 0;
    }

    if (!pBuffer)
    {
        CLog::Log(LOG_LEVEL_ERROR, "CMassiveMemoryManager",
                  "NULL buffer passed to memory manager.  Global Allocators or previous custom allocators will be "
                  "used.");
        return 0;
    }

    if (iBufferSize < MEMORY_MANAGER_MINIMUM_BUFFER_SIZE)
    {
        CLog::Log(LOG_LEVEL_ERROR, "CMassiveMemoryManager",
                  "Buffer passed to memory manager is only %d bytes.  The minimum required is %u bytes.  Global "
                  "Allocators or previous custom allocators will be used.",
                  iBufferSize, MEMORY_MANAGER_MINIMUM_BUFFER_SIZE);
        return 0;
    }

    // No locking while the lock is created (its allocation already goes through Allocate).
    m_bInitializing = 1;
    InternalFree = Free;
    InternalMalloc = Allocate;
    m_pInstance = new (pBuffer) CMassiveMemoryManager(pBuffer, iBufferSize);
    m_pcsMemoryManager = new CMassiveCriticalSection("CMassiveMemoryManager::m_pInstance");
    m_pInstance->InitializeMemoryLogging();
    m_bInitializing = 0;

    CLog::Log(LOG_LEVEL_DEBUG, "CMassiveMemoryManager",
              "Successfully initialized Memory Manager starting at address %.2x with size %d", pBuffer, iBufferSize);
    return 1;
}

} // namespace MassiveAdClient3
