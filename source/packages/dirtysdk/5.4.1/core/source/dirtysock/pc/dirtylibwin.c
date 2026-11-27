// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock library routines for Windows and Xenon: the idle thread that runs NetIdleCall, the
/// millisecond tick counter, debug output (with a hook) and the NetCritT critical sections.

#include "dirtydefs.h"
#include "dirtylib.h"
#include "platform/platform.h"

#include <stdarg.h>
#include <stdio.h>
#include <winnt.h>
#include <xtl.h>

/*** Type Definitions *************************************************************************/

/// Private view of a NetCritT (40 bytes): the owning thread, its nesting count, the try-lock flag
/// and the system critical section.
typedef struct NetCritPrivT
{
    unsigned int thread;            //!< id of the owning thread (0 when not owned)
    unsigned int access;            //!< number of enters by the owning thread
    unsigned int locked;            //!< nonzero while owned (taken with an interlocked exchange)
    RTL_CRITICAL_SECTION csect;     //!< system critical section
} NetCritPrivT;

/*** Variables ********************************************************************************/

//! idle critical section (held while the idle functions run)
static NetCritT _NetLib_IdleCrit;

//! the idle critical section, for dirtylib.c
NetCritT *_NetLib_pIdleCrit = &_NetLib_IdleCrit;

//! idle thread state: -1 = not started, 1 = running, 0 = exited
static volatile int g_idlelife = -1;

//! use the high resolution (performance counter) timer for NetTick when it is available
unsigned int _NetLib_bUseHighResTimer = TRUE;

//! global critical section (the one used when NetCrit* functions get NULL)
static NetCritT _NetLib_GlobalCrit;

//! performance counter frequency, in counts per millisecond once NetLibCreate has set it up
static LARGE_INTEGER _NetLib_lFreq;

//! idle thread handle; set to NULL to make the idle thread exit
static void *g_idlethread;

//! selected timer function
static unsigned int (*_NetLib_pTimerFunc)(void);

//! debug output hook and its parameter
static void *_NetLib_pDebugParm;
static int (*_NetLib_pDebugHook)(void *pParm, const char *pText);

/*** Private Functions ************************************************************************/

/**
  \brief Idle thread: calls the idle functions every 50 ms until g_idlethread is cleared.
  \param _null  Unused.
*/
// 0x8320AAE0
static void _NetLibThread(unsigned int _null)
{
    // show we are alive
    g_idlelife = 1;

    // run until told to stop
    while (g_idlethread != NULL)
    {
        // call idle functions
        NetIdleCall();

        // wait for next tick
        Sleep(50);
    }

    // show we are dead
    g_idlelife = 0;
}

/**
  \brief Millisecond tick counter from the performance counter.
  \return  Millisecond tick count.
*/
// 0x8320AB48
static unsigned int _NetLibGetTickCount(void)
{
    LARGE_INTEGER lCount;

    QueryPerformanceCounter(&lCount);

    // _NetLib_lFreq was divided by 1000 in NetLibCreate (counts per millisecond)
    return((unsigned int)(lCount.QuadPart/_NetLib_lFreq.QuadPart));
}

/**
  \brief Millisecond tick counter from GetTickCount (when there is no high resolution timer).
  \return  Millisecond tick count.
*/
// 0x8320ABD8
static unsigned int NetLibGetTickCount2(void)
{
    return(GetTickCount());
}

/*** Public Functions *************************************************************************/

/**
  \brief Initialize the network library: the idle list and thread, the critical sections and the
         tick counter.
  \param iThreadPrio  Priority of the idle thread.
*/
// 0x8320A968
void NetLibCreate(int iThreadPrio)
{
    unsigned long pid;

    // reset the idle list
    NetIdleReset();
    g_idlelife = -1;

    // create the critical sections
    NetCritInit(NULL, "lib-global");
    NetCritInit(&_NetLib_IdleCrit, "lib-idle");

    // start the idle thread (the handle is set first, so a thread starting before CreateThread
    // returns does not see NULL and exit at once)
    g_idlethread = (void *)1;
    g_idlethread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)_NetLibThread, NULL, 0, &pid);
    if (g_idlethread != NULL)
    {
        SetThreadPriority(g_idlethread, iThreadPrio);
        CloseHandle(g_idlethread);
    }

    // use the high resolution timer if wanted and available
    if ((_NetLib_bUseHighResTimer != 0) && (QueryPerformanceFrequency(&_NetLib_lFreq) != 0))
    {
        _NetLib_pTimerFunc = _NetLibGetTickCount;
        _NetLib_lFreq.QuadPart /= 1000;
    }
    else
    {
        _NetLib_pTimerFunc = NetLibGetTickCount2;
    }

    // make sure the private critical section state fits in a NetCritT
    if (sizeof(NetCritPrivT) > sizeof(NetCritT))
    {
        NetPrintfCode("Warning: NetCritT is too small!\n");
    }
}

/**
  \brief Shut down the network library: stops the idle thread and kills the critical sections.
*/
// 0x8320AC00
void NetLibDestroy(void)
{
    // signal the idle thread to exit
    g_idlethread = NULL;

    // wait for thread to terminate
    while (g_idlelife > 0)
    {
        Sleep(1);
    }

    // kill the critical sections
    NetCritKill(NULL);
    NetCritKill(&_NetLib_IdleCrit);
}

/**
  \brief Print formatted debug output (OutputDebugStringA), first offering it to the debug hook.
  \param pFormat  Format string, followed by its arguments (a plain "%s" prints its argument as is).
  \return         Zero.
*/
// 0x8320AC60
int NetPrintfCode(const char *pFormat, ...)
{
    va_list pFmtArgs;
    char strText[4096];
    const char *pText = strText;
    int iOutput = 1;

    // format the text (a plain "%s" needs no formatting)
    va_start(pFmtArgs, pFormat);
    if ((pFormat[0] == '%') && (pFormat[1] == 's') && (pFormat[2] == 0))
    {
        pText = va_arg(pFmtArgs, const char *);
    }
    else
    {
        vsprintf(strText, pFormat, pFmtArgs);
    }
    va_end(pFmtArgs);

    // pass to the debug hook, if any; it returns zero to suppress the output
    if (_NetLib_pDebugHook != NULL)
    {
        iOutput = _NetLib_pDebugHook(_NetLib_pDebugParm, pText);
    }

    // print the text
    if (iOutput != 0)
    {
        OutputDebugStringA(pText);
    }
    return(0);
}

/**
  \brief Set the debug output hook, called with each NetPrintfCode text.
  \param pPrintfDebugHook  Hook (returns zero to suppress the output), or NULL.
  \param pParm             Parameter passed to the hook.
*/
// 0x8320ADC0
void NetPrintfHook(int (*pPrintfDebugHook)(void *, const char *), void *pParm)
{
    _NetLib_pDebugHook = pPrintfDebugHook;
    _NetLib_pDebugParm = pParm;
}

/**
  \brief Return an increasing tick count in milliseconds.
  \return  Millisecond tick count.
*/
// 0x8320AE08
unsigned int NetTick(void)
{
    return(_NetLib_pTimerFunc());
}

/**
  \brief Initialize a critical section.
  \param pCrit      Critical section, or NULL for the global one.
  \param pCritName  Name of the critical section (unused).
*/
// 0x8320AE40
void NetCritInit(NetCritT *pCrit, const char *pCritName)
{
    NetCritPrivT *pPriv = (NetCritPrivT *)(pCrit ? pCrit : &_NetLib_GlobalCrit);

    pPriv->thread = 0;
    pPriv->access = 0;
    pPriv->locked = 0;
    InitializeCriticalSection(&pPriv->csect);
}

/**
  \brief Kill a critical section (only clears its lock flag; the system critical section stays).
  \param pCrit  Critical section, or NULL for the global one.
*/
// 0x8320AED0
void NetCritKill(NetCritT *pCrit)
{
    NetCritPrivT *pPriv = (NetCritPrivT *)(pCrit ? pCrit : &_NetLib_GlobalCrit);

    pPriv->locked = 0;
}

/**
  \brief Try to enter a critical section without waiting (it can be entered again by the thread
         that owns it).
  \param pCrit  Critical section, or NULL for the global one.
  \return       1 if this thread now owns it, 0 if another thread does.
*/
// 0x8320AF38
int NetCritTry(NetCritT *pCrit)
{
    NetCritPrivT *pPriv = (NetCritPrivT *)(pCrit ? pCrit : &_NetLib_GlobalCrit);

    // already ours: count the nested enter
    if (pPriv->thread == GetCurrentThreadId())
    {
        pPriv->access += 1;
        return(1);
    }

    // try to take the lock
    if (InterlockedExchange((volatile long *)&pPriv->locked, 1) != 0)
    {
        return(0);
    }

    // got it: enter the system critical section and record the owner
    EnterCriticalSection(&pPriv->csect);
    pPriv->thread = GetCurrentThreadId();
    pPriv->access += 1;
    return(1);
}

/**
  \brief Enter a critical section, waiting until it is available.
  \param pCrit  Critical section, or NULL for the global one.
*/
// 0x8320B040
void NetCritEnter(NetCritT *pCrit)
{
    NetCritPrivT *pPriv = (NetCritPrivT *)(pCrit ? pCrit : &_NetLib_GlobalCrit);

    while (NetCritTry(pCrit) == 0)
    {
        // wait for the owner to leave the system critical section, then take the lock
        EnterCriticalSection(&pPriv->csect);
        if (InterlockedExchange((volatile long *)&pPriv->locked, 1) == 0)
        {
            pPriv->thread = GetCurrentThreadId();
            pPriv->access += 1;
            break;
        }

        // someone else got the lock first: let go and retry
        LeaveCriticalSection(&pPriv->csect);
        Sleep(1);
    }
}

/**
  \brief Leave a critical section (once for every enter; the last leave releases it).
  \param pCrit  Critical section, or NULL for the global one.
*/
// 0x8320B130
void NetCritLeave(NetCritT *pCrit)
{
    NetCritPrivT *pPriv = (NetCritPrivT *)(pCrit ? pCrit : &_NetLib_GlobalCrit);

    if (pPriv->access > 1)
    {
        // nested leave
        pPriv->access -= 1;
    }
    else
    {
        // last leave: release ownership and the system critical section
        pPriv->thread = 0;
        pPriv->access = 0;
        pPriv->locked = 0;
        LeaveCriticalSection(&pPriv->csect);
    }
}
