// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock memory routines: the memory group stack used to tag allocations, and debug output of
/// allocations and frees (DirtyMemAlloc and DirtyMemFree themselves are implemented by the
/// application).

#include "dirtymem.h"
#include "platform/platform.h"

/*** Defines **********************************************************************************/

#define DIRTYMEM_MAXGROUPS  (16)    //!< depth of the memory group stack

/*** Variables ********************************************************************************/

//! memory group stack; the bottom entry is the default group
static int _DirtyMem_iGroupStack[DIRTYMEM_MAXGROUPS] = { 'dflt' };

//! index of the current memory group in the stack
static int _DirtyMem_iGroup;

/*** Public Functions *************************************************************************/

/**
  \brief Make a group the current memory group for allocations (pushes it on the group stack).
  \param iGroup  Memory group id.
*/
// 0x8320E348
void DirtyMemGroupEnter(int iGroup)
{
    /* this version checks against the full stack size, so a push while the current index is 15
       writes entry 16, one past the end of the stack (the newer DirtySDK checks
       DIRTYMEM_MAXGROUPS - 1) */
    if (_DirtyMem_iGroup >= DIRTYMEM_MAXGROUPS)
    {
        NetPrintfCode("dirtymem: group stack overflow\n");
        return;
    }
    _DirtyMem_iGroup += 1;
    _DirtyMem_iGroupStack[_DirtyMem_iGroup] = iGroup;
}

/**
  \brief Restore the previous memory group for allocations (pops the group stack).
*/
// 0x8320E3C8
void DirtyMemGroupLeave(void)
{
    if (_DirtyMem_iGroup <= 0)
    {
        NetPrintfCode("dirtymem: group stack underflow\n");
        return;
    }
    _DirtyMem_iGroup -= 1;
}

/**
  \brief Return the current memory group.
  \return  Id of the current memory group.
*/
// 0x8320E428
int DirtyMemGroupQuery(void)
{
    return(_DirtyMem_iGroupStack[_DirtyMem_iGroup]);
}

/**
  \brief Print an allocation to debug output: address, memory module and group (as four-character
         codes) and size.
  \param pMem        Address of the allocated memory.
  \param iSize       Size of the allocation.
  \param iMemModule  Memory module (four-character code).
  \param iMemGroup   Memory group (four-character code).
*/
// 0x8320E468
void DirtyMemDebugAlloc(void *pMem, int iSize, int iMemModule, int iMemGroup)
{
    NetPrintfCode("dirtymem: [a] 0x%08x mod=%c%c%c%c grp=%c%c%c%c size=%d\n", pMem,
        (iMemModule>>24)&0xff, (iMemModule>>16)&0xff, (iMemModule>>8)&0xff, iMemModule&0xff,
        (iMemGroup>>24)&0xff, (iMemGroup>>16)&0xff, (iMemGroup>>8)&0xff, iMemGroup&0xff,
        iSize);
}

/**
  \brief Print a free to debug output: address, memory module and group (as four-character codes)
         and size (in hex when it is not positive).
  \param pMem        Address of the memory being freed.
  \param iSize       Size of the allocation, if available.
  \param iMemModule  Memory module (four-character code).
  \param iMemGroup   Memory group (four-character code).
*/
// 0x8320E510
void DirtyMemDebugFree(void *pMem, int iSize, int iMemModule, int iMemGroup)
{
    NetPrintfCode("dirtymem: [f] 0x%08x mod=%c%c%c%c grp=%c%c%c%c", pMem,
        (iMemModule>>24)&0xff, (iMemModule>>16)&0xff, (iMemModule>>8)&0xff, iMemModule&0xff,
        (iMemGroup>>24)&0xff, (iMemGroup>>16)&0xff, (iMemGroup>>8)&0xff, iMemGroup&0xff);
    if (iSize > 0)
    {
        NetPrintfCode(" size=%d\n", iSize);
    }
    else
    {
        NetPrintfCode(" size=0x%08x\n", iSize);
    }
}
