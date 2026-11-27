// (c) Electronic Arts. All Rights Reserved.

/// \file
/// csiscore (Csis 2.11.00): the Csis runtime. Subscribes the interface files of the AEMS sound
/// projects (System::Subscribe), resolves handles to their functions, classes and global variables
/// by InterfaceId, and passes calls, class instances and variable values to the subscribed clients,
/// all under one recursive Csis lock.
/// csiscore.lib shipped without debug info, so this file was rebuilt from the binary (csis.obj): the
/// file name is its __FILE__, the definition order and the names of parameters, locals and the
/// static gUniqueKeyId come from the Skate 2 PDB (same csiscore 2.11.00). Each abort sits on the line
/// the binary passes; the rest of the original layout (the other platforms' code) is not known.

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xtl.h>
#include "csisi.h"
#include "../extern/csisdef.h"

/// Key written into the descriptors of an unsubscribed system: no handle key matches it, so the
/// handles that pointed there report RESULT_ERR_HANDLEEXPIRED.
enum { kExpiredInterfaceKey = -1 };

/// Interface file versions System::Subscribe accepts.
enum { kMinInterfaceVersion = 0, kMaxInterfaceVersion = 0 };

namespace Csis {

void (*gAbortMessage)(const char *message) = DefaultAbortMessage;
unsigned long gMutexOwner = 0xFFFFFFFF;     // thread id of the lock owner, -1 when unlocked
volatile int gMutexLocks;                   // recursion count of the Csis lock
void *gMutexHandle;
bool gIsAllocSet;
bool gIsInited;
EA::Allocator::ICoreAllocator *gpCoreAllocator;
static short gUniqueKeyId;                  // last key given to a descriptor
CListDStack gSystems;                       // the subscribed interface files (SystemDesc::linkNode)

} // namespace Csis

/**
  \brief Reports a fatal Csis error through gAbortMessage, then aborts.
  \param file    Source file of the error.
  \param line    Source line of the error.
  \param format  printf-style message (may be NULL), followed by its arguments.
*/
// 0x831248D0
void Csis::AbortMessage(const char *file, int line, char *format, ...)
{
    char messageBuf[128];
    char abortBuf[384];
    va_list val;

    if (format)
    {
        va_start(val, format);
        vsprintf(messageBuf, format, val);
    }
    else
    {
        messageBuf[0] = 0;
    }

    sprintf(abortBuf, "\n*** CSIS LIBRARY ABORTED *** %s\nFILE %s LINE %d\n", messageBuf, file, line);
    gAbortMessage(abortBuf);
    abort();
}

/**
  \brief The default abort-message hook: prints the message.
*/
// 0x83124980
void Csis::DefaultAbortMessage(const char *message)
{
    printf("%s", message);
}

namespace Csis {

/// The system (interface file) a gSystems link belongs to.
static inline CsisDef::SystemDesc *SystemFromNode(CListDNode *pNode)
{
    return (CsisDef::SystemDesc *)((char *)pNode - offsetof(CsisDef::SystemDesc, linkNode));
}























































































































































































































































































/**
  \brief Resolves a handle: finds the descriptor of the interface pInterfaceId names in the
         subscribed systems and points the handle at it.
  \param pHandle              The handle to set.
  \param pInterfaceId         Name and CRCs of the interface.
  \param pInterfaceDesc       Only gives the descriptor type (callers pass NULL); used as the
                              descriptor table of each system.
  \param interfaceTypeOffset  Offset in SystemDesc of that type's descriptor table pointer.
  \param numInterfacesOffset  Offset in SystemDesc of that type's descriptor count.
  \return                     RESULT_OK, or RESULT_ERR_NOTFOUND (also when only the name matches;
                              then a message is printed, or Csis aborts, per gUnmatchedInterface).
*/
// 0x83125338: SetHandle<FunctionHandle, const InterfaceId, CsisDef::FunctionDesc>
// 0x831255B0: SetHandle<ClassHandle, const InterfaceId, CsisDef::FunctionDesc>
// 0x83125828: SetHandle<GlobalVariableHandle, const InterfaceId, CsisDef::GlobalVariableDesc>
template <class HandleType, class IdType, class DescType>
inline Result SetHandle(HandleType *pHandle, IdType *pInterfaceId, DescType *pInterfaceDesc,
                        unsigned int interfaceTypeOffset, unsigned int numInterfacesOffset)
{
    // First only the systems whose CRC matches the InterfaceId's, then all systems.
    CListDNode *pFirstSystem = gSystems.GetHead();
    bool searchAllSystems = false;
    for (;;)
    {
        for (CListDNode *pNode = pFirstSystem; pNode; pNode = pNode->GetNext())
        {
            CsisDef::SystemDesc *pSystem = SystemFromNode(pNode);
            pInterfaceDesc = *(DescType **)((char *)pSystem + interfaceTypeOffset);
            int numInterfaces = *(unsigned short *)((char *)pSystem + numInterfacesOffset);

            if (pSystem->crc == pInterfaceId->systemCrc || searchAllSystems)
            {
                for (int i = 0; i < numInterfaces; i++)
                {
                    if (pInterfaceDesc[i].u.crcAndKey.crc == pInterfaceId->interfaceCrc &&
                        strcmp(pInterfaceId->pString, pInterfaceDesc[i].pStringId) == 0)
                    {
                        pHandle->mpPrivate = &pInterfaceDesc[i];
                        pHandle->mKey = pInterfaceDesc[i].u.key;
                        return RESULT_OK;
                    }
                }
            }
        }

        if (searchAllSystems)
            break;
        searchAllSystems = true;
    }

    // Not found. An interface of that name with another CRC means the game code and the sound
    // data were built from different interface definitions.
    for (CListDNode *pNode = pFirstSystem; pNode; pNode = pNode->GetNext())
    {
        CsisDef::SystemDesc *pSystem = SystemFromNode(pNode);
        int numInterfaces = *(unsigned short *)((char *)pSystem + numInterfacesOffset);
        pInterfaceDesc = *(DescType **)((char *)pSystem + interfaceTypeOffset);

        for (int i = 0; i < numInterfaces; i++)
        {
            if (strcmp(pInterfaceId->pString, pInterfaceDesc[i].pStringId) == 0)
            {
                char buf[256];
                sprintf(buf, "[Csis::*Handle::Set] Interface \"%s\" is incompatible (CSIS CRC: %i client CRC: %i).",
                        pInterfaceId->pString, pInterfaceDesc[i].u.crcAndKey.crc, pInterfaceId->interfaceCrc);

                if (gUnmatchedInterface == UNMATCHEDINTERFACE_ABORT)
                    AbortMessage(__FILE__, __LINE__, "%s", buf);
                else
                    printf("%s\n", buf);
                return RESULT_ERR_NOTFOUND;
            }
        }
    }

    return RESULT_ERR_NOTFOUND;
}

/**
  \brief Checks that a handle is set and its descriptor still belongs to a subscribed system;
         a handle whose system went away is reset.
  \param pHandle         The handle.
  \param pInterfaceDesc  Only gives the descriptor type (callers pass NULL).
  \return                RESULT_OK, the handle's stored error, RESULT_ERR_UNINITIALIZED or
                         RESULT_ERR_HANDLEEXPIRED.
*/
// 0x83125560: ValidHandle<FunctionHandle, CsisDef::FunctionDesc>
// 0x831257D8: ValidHandle<ClassHandle, CsisDef::FunctionDesc>
// 0x83125A40: ValidHandle<GlobalVariableHandle, CsisDef::GlobalVariableDesc>
template <class HandleType, class DescType>
Result ValidHandle(HandleType *pHandle, DescType * /*pInterfaceDesc*/)
{
    Result result = (Result)pHandle->mKey;
    if (result < 0)
        return result;
    DescType *pDesc = (DescType *)pHandle->mpPrivate;
    if (!pDesc)
        return RESULT_ERR_UNINITIALIZED;

    if (result != pDesc->u.key)
    {
        pHandle->mKey = RESULT_ERR_HANDLEEXPIRED;
        pHandle->mpPrivate = 0;
        return RESULT_ERR_HANDLEEXPIRED;
    }
    return RESULT_OK;
}

} // namespace Csis

/** \brief An unset handle: its key holds RESULT_ERR_HANDLEEXPIRED until Set succeeds. */
// 0x83124990
Csis::FunctionHandle::FunctionHandle()
{
    mKey = RESULT_ERR_HANDLEEXPIRED;
}

/**
  \brief Locks Csis, resolves the handle (SetFast), unlocks.
  \param pInterfaceId  Name and CRCs of the function.
*/
// 0x83126EF8
Csis::Result Csis::FunctionHandle::Set(const InterfaceId *pInterfaceId)
{
    System::Lock();
    Result result = SetFast(pInterfaceId);
    System::Unlock();
    return result;
}



















/**
  \brief Resolves the handle to the function pInterfaceId names; Csis must be locked.
*/
// 0x83125B18
Csis::Result Csis::FunctionHandle::SetFast(const InterfaceId *pInterfaceId)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::FunctionHandle::SetFast - CALLED IN UNLOCKED STATE.");

    return SetHandle(this, pInterfaceId, (CsisDef::FunctionDesc *)0, offsetof(CsisDef::SystemDesc, pFunctionDesc),
                     offsetof(CsisDef::SystemDesc, numFunctions));
}

/** \brief Checks the handle (ValidHandle). */
// 0x83125BC0
Csis::Result Csis::FunctionHandle::Valid()
{
    return ValidHandle(this, (CsisDef::FunctionDesc *)0);
}

/** \brief Allocates a handle from the Csis allocator. */
// 0x83125C10
void *Csis::FunctionHandle::operator new(unsigned int size)
{
    return System::AllocFast(size);
}

/** \brief Frees a handle to the Csis allocator. */
// 0x83125C40
void Csis::FunctionHandle::operator delete(void *ptr)
{
    System::FreeFast(ptr);
}

/** \brief An unset handle: its key holds RESULT_ERR_HANDLEEXPIRED until Set succeeds. */
// 0x831249A0
Csis::ClassHandle::ClassHandle()
{
    mKey = RESULT_ERR_HANDLEEXPIRED;
}

/**
  \brief Locks Csis, resolves the handle (SetFast), unlocks.
  \param pInterfaceId  Name and CRCs of the class.
*/
// 0x83126F70
Csis::Result Csis::ClassHandle::Set(const InterfaceId *pInterfaceId)
{
    System::Lock();
    Result result = SetFast(pInterfaceId);
    System::Unlock();
    return result;
}






/**
  \brief Resolves the handle to the class pInterfaceId names; Csis must be locked.
*/
// 0x83125C68
Csis::Result Csis::ClassHandle::SetFast(const InterfaceId *pInterfaceId)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::ClassHandle::SetFast - CALLED IN UNLOCKED STATE.");

    return SetHandle(this, pInterfaceId, (CsisDef::FunctionDesc *)0, offsetof(CsisDef::SystemDesc, pClassDesc),
                     offsetof(CsisDef::SystemDesc, numClasses));
}

/** \brief Checks the handle (ValidHandle). */
// 0x83125D10
Csis::Result Csis::ClassHandle::Valid()
{
    return ValidHandle(this, (CsisDef::FunctionDesc *)0);
}

/** \brief Allocates a handle from the Csis allocator. */
// 0x83125D60
void *Csis::ClassHandle::operator new(unsigned int size)
{
    return System::AllocFast(size);
}

/** \brief Frees a handle to the Csis allocator. */
// 0x83125D90
void Csis::ClassHandle::operator delete(void *ptr)
{
    System::FreeFast(ptr);
}

/** \brief An unset handle: its key holds RESULT_ERR_HANDLEEXPIRED until Set succeeds. */
// 0x831249B0
Csis::GlobalVariableHandle::GlobalVariableHandle()
{
    mKey = RESULT_ERR_HANDLEEXPIRED;
}

/**
  \brief Locks Csis, resolves the handle (SetFast), unlocks.
  \param pInterfaceId  Name and CRCs of the global variable.
*/
// 0x83126FE8
Csis::Result Csis::GlobalVariableHandle::Set(const InterfaceId *pInterfaceId)
{
    System::Lock();
    Result result = SetFast(pInterfaceId);
    System::Unlock();
    return result;
}






/**
  \brief Resolves the handle to the global variable pInterfaceId names; Csis must be locked.
*/
// 0x83125DB8
Csis::Result Csis::GlobalVariableHandle::SetFast(const InterfaceId *pInterfaceId)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::GlobalVariableHandle::SetFast - CALLED IN UNLOCKED STATE.");

    return SetHandle(this, pInterfaceId, (CsisDef::GlobalVariableDesc *)0,
                     offsetof(CsisDef::SystemDesc, pGlobalVariableDesc),
                     offsetof(CsisDef::SystemDesc, numGlobalVariables));
}

/** \brief Checks the handle (ValidHandle). */
// 0x83125E60
Csis::Result Csis::GlobalVariableHandle::Valid()
{
    return ValidHandle(this, (CsisDef::GlobalVariableDesc *)0);
}

/** \brief Allocates a handle from the Csis allocator. */
// 0x83125EB0
void *Csis::GlobalVariableHandle::operator new(unsigned int size)
{
    return System::AllocFast(size);
}

/** \brief Frees a handle to the Csis allocator. */
// 0x83125EE0
void Csis::GlobalVariableHandle::operator delete(void *ptr)
{
    System::FreeFast(ptr);
}

/**
  \brief Passes new member data to the instance's member-data subscribers.
  \param pParameters  The member data.
*/
// 0x831249C0
void Csis::ClassData::SendParameters(Parameter *pParameters)
{
    for (CListDNode *pNode = mUpdateClients.GetHead(); pNode; pNode = pNode->GetNext())
    {
        FunctionClient *pClient = (FunctionClient *)pNode;
        pClient->pClientFunc(pParameters, pClient->pClientData);
    }
}

/**
  \brief Gives the next descriptor key: 1 to 32767, wrapping back to 1.
*/
// 0x83124A20
namespace Csis { inline short GenerateUniqueKeyId(); }
inline short Csis::GenerateUniqueKeyId()
{
    if (++gUniqueKeyId < 0)
        gUniqueKeyId = 1;
    return gUniqueKeyId;
}

/**
  \brief Sets the abort-message hook.
  \param abortMessage  The hook; NULL restores DefaultAbortMessage.
*/
// 0x83124A48
Csis::Result Csis::System::SetAbortMessage(void (*abortMessage)(const char *message))
{
    if (abortMessage)
        gAbortMessage = abortMessage;
    else
        gAbortMessage = DefaultAbortMessage;
    return RESULT_OK;
}

/**
  \brief Sets the allocator Csis uses; only before Init.
  \return  RESULT_OK, or RESULT_ERR_ILLEGALOP once Csis is initialized.
*/
// 0x83124A78
Csis::Result Csis::System::SetAllocator(EA::Allocator::ICoreAllocator *pAllocator)
{
    if (!gIsInited)
    {
        gpCoreAllocator = pAllocator;
        gIsAllocSet = true;
        return RESULT_OK;
    }
    return RESULT_ERR_ILLEGALOP;
}




















































/**
  \brief Locks Csis and allocates memory from the Csis allocator.
  \param size  Bytes to allocate.
*/
// 0x83125F08
void *Csis::System::Alloc(int size)
{
    if (!gIsAllocSet)
        AbortMessage(__FILE__, __LINE__, "System::Alloc - Allocator not set.");

    Lock();
    void *pMem = AllocFast(size);
    Unlock();
    return pMem;
}

/**
  \brief Locks Csis and allocates memory from the Csis allocator.
  \param size  Bytes to allocate.
*/
// 0x83125FC0
void *Csis::System::Alloc(unsigned int size)
{
    if (!gIsAllocSet)
        AbortMessage(__FILE__, __LINE__, "System::Alloc - Allocator not set.");

    Lock();
    void *pMem = AllocFast(size);
    Unlock();
    return pMem;
}


/**
  \brief Locks Csis and frees memory to the Csis allocator.
  \param pMem  Memory from Alloc.
*/
// 0x83126078
void Csis::System::Free(void *pMem)
{
    if (!gIsAllocSet)
        AbortMessage(__FILE__, __LINE__, "System::Free - Allocator not set.");

    Lock();
    FreeFast(pMem);
    Unlock();
}

/** \brief Allocates permanent memory from the Csis allocator (no lock). */
// 0x83124AB0
void *Csis::System::AllocFast(unsigned int size)
{
    return gpCoreAllocator->Alloc(size, "CsisAlloc", EA::Allocator::MEM_PERM);
}

/** \brief Frees memory to the Csis allocator (no lock). */
// 0x83124AE0
void Csis::System::FreeFast(void *pMem)
{
    gpCoreAllocator->Free(pMem, 0);
}












/**
  \brief Initializes Csis: creates the Csis lock and empties the system list. SetAllocator must
         come first.
*/
// 0x83124B08
Csis::Result Csis::System::Init()
{
    if (!gpCoreAllocator)
        AbortMessage(__FILE__, __LINE__, "System::Init - A MEMORY ALLOCATOR MUST FIRST BE PROVIDED WITH Csis::System::SetAllocator().");

    gMutexHandle = CreateMutex(NULL, FALSE, NULL);
    gSystems.Reset();
    gIsInited = true;
    return RESULT_OK;
}

/**
  \brief Shuts Csis down: destroys the Csis lock; SetAllocator and Init may be called again.
*/
// 0x83124B80
Csis::Result Csis::System::Restore()
{
    CloseHandle(gMutexHandle);
    gIsAllocSet = false;
    gIsInited = false;
    return RESULT_OK;
}

/**
  \brief Takes the Csis lock (recursive: each Lock needs an Unlock).
*/
// 0x83124BC0
Csis::Result Csis::System::Lock()
{
    WaitForSingleObject(gMutexHandle, INFINITE);
    gMutexLocks++;
    gMutexOwner = GetCurrentThreadId();
    return RESULT_OK;
}




























































































































































































































































































/**
  \brief Releases the Csis lock once.
*/
// 0x83124C10
Csis::Result Csis::System::Unlock()
{
    gMutexLocks--;
    if (gMutexLocks == 0)
        gMutexOwner = 0xFFFFFFFF;
    ReleaseMutex(gMutexHandle);

    if (gMutexLocks < 0)
        AbortMessage(__FILE__, __LINE__, "System::Unlock - UNLOCK CALLED MORE THAN LOCK.");

    return RESULT_OK;
}

/**
  \brief Whether the calling thread holds the Csis lock (the *Fast functions require it).
*/
// 0x83124C90
bool Csis::System::IsLocked()
{
    if (GetCurrentThreadId() == gMutexOwner)
        return gMutexLocks > 0;
    return false;
}



















































































/**
  \brief Subscribes an interface file: checks its header, resolves it in place (descriptor tables,
         name pointers, a new key per descriptor) and adds it to the system list.
  \param pinterface  The interface file image (CsisDef::SystemDesc), pointer-aligned and unused.
*/
// 0x83124CF0
Csis::Result Csis::System::Subscribe(void *pinterface)
{
    CsisDef::SystemDesc *pSystemDesc = (CsisDef::SystemDesc *)pinterface;

    if (!pinterface)
        AbortMessage(__FILE__, __LINE__, "Csis::System::Subscribe - Interface file pointer was NULL.\n", pinterface);




    if ((unsigned int)pinterface & (sizeof(void *) - 1))
        AbortMessage(__FILE__, __LINE__, "Csis::System::Subscribe - Interface file at %p must be aligned to the size of a pointer (%i).\n",
                     pinterface, sizeof(void *));





    if (pSystemDesc->id[0] != 'M' || pSystemDesc->id[1] != 'O' || pSystemDesc->id[2] != 'I' || pSystemDesc->id[3] != 'R')
        AbortMessage(__FILE__, __LINE__, "Csis::System::Subscribe - INVALID INTERFACE DEFINITION FILE.");





    if (pSystemDesc->ver < kMinInterfaceVersion || pSystemDesc->ver > kMaxInterfaceVersion)
        AbortMessage(__FILE__, __LINE__, "Csis::System::Subscribe - INTERFACE DEFINITION VERSION %i NOT SUPPORTED (EXPECTING %i TO %i).",
                     pSystemDesc->ver, kMinInterfaceVersion, kMaxInterfaceVersion);














    // Interface files are exported per platform.
    if (pSystemDesc->platform != CsisDef::PLATFORM_XENON)
    {
        const char *platformName[CsisDef::PLATFORM_MAX + 1] =
        {
            "PC",
            "MAC",
            "PS2",
            "XBOX",
            "GAMECUBE",
            "XENON",
            "PSP",
            "PS3",
            "UNKNOWN"
        };

        int platform = pSystemDesc->platform;
        if (platform > CsisDef::PLATFORM_MAX)
            platform = CsisDef::PLATFORM_MAX;
        AbortMessage(__FILE__, __LINE__, "Csis::System::Subscribe - SYSTEM DEFINITION IS FOR INCORRECT PLATFORM (%s).", platformName[platform]);
    }



    // The file is resolved in place, so an image can be subscribed once only. (The message names
    // Unsubscribe; as in the binary.)
    if (pSystemDesc->resolved)
        AbortMessage(__FILE__, __LINE__, "Csis::System::Unsubscribe - SYSTEM DEFINITION FILE PREVIOUSLY USED. CAN ONLY BE USED FROM A FRESH IMAGE.");
    pSystemDesc->resolved = 1;

    // The descriptor tables follow the header: functions, classes, global variables.
    pSystemDesc->pFunctionDesc = (CsisDef::FunctionDesc *)(pSystemDesc + 1);
    pSystemDesc->pClassDesc = pSystemDesc->pFunctionDesc + pSystemDesc->numFunctions;
    pSystemDesc->pGlobalVariableDesc = (CsisDef::GlobalVariableDesc *)(pSystemDesc->pClassDesc + pSystemDesc->numClasses);

    // Names are stored as offsets from the start of the file.
    for (int i = 0; i < pSystemDesc->numFunctions; i++)
    {
        pSystemDesc->pFunctionDesc[i].pStringId += (int)pinterface;
        pSystemDesc->pFunctionDesc[i].u.crcAndKey.key = GenerateUniqueKeyId();
    }
    for (int i = 0; i < pSystemDesc->numClasses; i++)
    {
        pSystemDesc->pClassDesc[i].pStringId += (int)pinterface;
        pSystemDesc->pClassDesc[i].u.crcAndKey.key = GenerateUniqueKeyId();
    }
    for (int i = 0; i < pSystemDesc->numGlobalVariables; i++)
    {
        pSystemDesc->pGlobalVariableDesc[i].pStringId += (int)pinterface;
        pSystemDesc->pGlobalVariableDesc[i].u.crcAndKey.key = GenerateUniqueKeyId();
    }

    gSystems.Push(&pSystemDesc->linkNode);
    return RESULT_OK;
}

/**
  \brief Unsubscribes an interface file: expires every handle into it and removes it from the
         system list.
  \param pInterface  The interface file image given to Subscribe.
*/
// 0x83124FF0
Csis::Result Csis::System::Unsubscribe(void *pInterface)
{
    CsisDef::SystemDesc *pSystemDesc = (CsisDef::SystemDesc *)pInterface;

    for (int i = 0; i < pSystemDesc->numFunctions; i++)
        pSystemDesc->pFunctionDesc[i].u.key = kExpiredInterfaceKey;
    for (int i = 0; i < pSystemDesc->numClasses; i++)
        pSystemDesc->pClassDesc[i].u.key = kExpiredInterfaceKey;
    for (int i = 0; i < pSystemDesc->numGlobalVariables; i++)
        pSystemDesc->pGlobalVariableDesc[i].u.key = kExpiredInterfaceKey;

    gSystems.Remove(&pSystemDesc->linkNode);
    return RESULT_OK;
}

/**
  \brief Locks Csis, calls the function (CallFast), unlocks.
*/
// 0x83127060
Csis::Result Csis::Function::Call(FunctionHandle *pFunctionHandle, void *pParameters)
{
    System::Lock();
    Result result = CallFast(pFunctionHandle, pParameters);
    System::Unlock();
    return result;
}





























/**
  \brief Calls a function: passes the parameters to each of its subscribers; Csis must be locked.
  \param pFunctionHandle  The function.
  \param pParameters      Its parameters (Parameter array).
  \return                 RESULT_OK, RESULT_ERR_UNUSED when nothing subscribed, or a handle error.
*/
// 0x83126118
Csis::Result Csis::Function::CallFast(FunctionHandle *pFunctionHandle, void *pParameters)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Function::CallFast - CALLED IN UNLOCKED STATE.");

    Result result = ValidHandle(pFunctionHandle, (CsisDef::FunctionDesc *)0);
    if (result != RESULT_OK)
        return result;

    CsisDef::FunctionDesc *pFunctionDesc = (CsisDef::FunctionDesc *)pFunctionHandle->mpPrivate;
    CListDNode *pNode = pFunctionDesc->clients.GetHead();
    if (!pNode)
        return RESULT_ERR_UNUSED;

    for (; pNode; pNode = pNode->GetNext())
    {
        FunctionClient *pClient = (FunctionClient *)pNode;
        pClient->pClientFunc((Parameter *)pParameters, pClient->pClientData);
    }
    return RESULT_OK;
}

/**
  \brief Locks Csis, subscribes to the function (SubscribeFast), unlocks.
*/
// 0x831270D8
Csis::Result Csis::Function::Subscribe(FunctionHandle *pFunctionHandle, FunctionClient *pFunctionClient)
{
    System::Lock();
    Result result = SubscribeFast(pFunctionHandle, pFunctionClient);
    System::Unlock();
    return result;
}



















/**
  \brief Adds a subscriber to the function's calls; Csis must be locked.
*/
// 0x83126220
Csis::Result Csis::Function::SubscribeFast(FunctionHandle *pFunctionHandle, FunctionClient *pFunctionClient)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Function::SubscribeFast - CALLED IN UNLOCKED STATE.");

    Result result = ValidHandle(pFunctionHandle, (CsisDef::FunctionDesc *)0);
    if (result != RESULT_OK)
        return result;

    CsisDef::FunctionDesc *pFunctionDesc = (CsisDef::FunctionDesc *)pFunctionHandle->mpPrivate;
    pFunctionDesc->clients.Push((CListDNode *)pFunctionClient);
    return RESULT_OK;
}

/**
  \brief Locks Csis, unsubscribes from the function (UnsubscribeFast), unlocks.
*/
// 0x83127150
Csis::Result Csis::Function::Unsubscribe(FunctionHandle *pFunctionHandle, FunctionClient *pFunctionClient)
{
    System::Lock();
    Result result = UnsubscribeFast(pFunctionHandle, pFunctionClient);
    System::Unlock();
    return result;
}












/**
  \brief Removes a subscriber from the function's calls; Csis must be locked.
*/
// 0x83126318
Csis::Result Csis::Function::UnsubscribeFast(FunctionHandle *pFunctionHandle, FunctionClient *pFunctionClient)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Function::UnsubscribeFast - CALLED IN UNLOCKED STATE.");

    Result result = ValidHandle(pFunctionHandle, (CsisDef::FunctionDesc *)0);
    if (result != RESULT_OK)
        return result;

    CsisDef::FunctionDesc *pFunctionDesc = (CsisDef::FunctionDesc *)pFunctionHandle->mpPrivate;
    pFunctionDesc->clients.Remove((CListDNode *)pFunctionClient);
    return RESULT_OK;
}

/** \brief Never called: Class objects are ClassData records Csis allocates. */
// 0x831250E0
Csis::Class::Class()
{
}

/** \brief Never called: Class objects are ClassData records Csis allocates. */
// 0x831250E8
Csis::Class::~Class()
{
}

/**
  \brief Locks Csis, creates the instance (CreateInstanceFast), unlocks.
*/
// 0x831271C8
Csis::Result Csis::Class::CreateInstance(ClassHandle *pClassHandle, void *pMemberData, Class **ppClass)
{
    System::Lock();
    Result result = CreateInstanceFast(pClassHandle, pMemberData, ppClass);
    System::Unlock();
    return result;
}











/**
  \brief Creates an instance of a class: tells the constructor subscribers, then passes the member
         data to the (new, empty) member-data subscribers; Csis must be locked.
  \param pClassHandle  The class.
  \param pMemberData   The instance's member data (Parameter array).
  \param ppClass       Gets the instance (NULL on failure).
  \return              RESULT_OK, RESULT_ERR_MEM, or a handle error.
*/
// 0x83126428
Csis::Result Csis::Class::CreateInstanceFast(ClassHandle *pClassHandle, void *pMemberData, Class **ppClass)
{
    *ppClass = 0;

    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Class::CreateInstanceFast - CALLED IN UNLOCKED STATE.");

    Result result = ValidHandle(pClassHandle, (CsisDef::FunctionDesc *)0);
    if (result != RESULT_OK)
        return result;

    ClassData *pClass = (ClassData *)System::AllocFast(sizeof(ClassData));
    if (!pClass)
        return RESULT_ERR_MEM;

    pClass->mReleaseCount = 0;
    pClass->mUpdateClients.Reset();
    pClass->mDestroyClients.Reset();
    pClass->mRefCount = 1;
    pClass->mpClassDesc = (CsisDef::FunctionDesc *)pClassHandle->mpPrivate;

    for (CListDNode *pNode = pClass->mpClassDesc->clients.GetHead(); pNode; pNode = pNode->GetNext())
    {
        ClassConstructorClient *pClient = (ClassConstructorClient *)pNode;
        pClient->pClientFunc((Class *)pClass, (Parameter *)pMemberData, pClient->pClientData);
    }
    pClass->SendParameters((Parameter *)pMemberData);

    *ppClass = (Class *)pClass;
    return RESULT_OK;
}

/**
  \brief Locks Csis, releases the instance (ReleaseFast), unlocks.
*/
// 0x83127230
Csis::Result Csis::Class::Release()
{
    System::Lock();
    Result result = ReleaseFast();
    System::Unlock();
    return result;
}























/**
  \brief Releases the instance (once only): tells the destructor subscribers and drops the
         creation reference; Csis must be locked.
*/
// 0x83126590
Csis::Result Csis::Class::ReleaseFast()
{
    ClassData *pClass = (ClassData *)this;

    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Class::ReleaseFast - CALLED IN UNLOCKED STATE.");







    if (pClass->mReleaseCount != 0)
        AbortMessage(__FILE__, __LINE__, "Csis::Class::Release - Release() MAY ONLY BE CALLED ONCE.");
    pClass->mReleaseCount++;

    // A subscriber may unsubscribe itself: take the next link first.
    CListDNode *pNode = pClass->mDestroyClients.GetHead();
    while (pNode)
    {
        CListDNode *pNext = pNode->GetNext();
        ClassDestructorClient *pClient = (ClassDestructorClient *)pNode;
        pClient->pClientFunc(this, pClient->pClientData);
        pNode = pNext;
    }

    pClass->DecRefInline();
    return RESULT_OK;
}

/**
  \brief Gets the instance's reference count.
*/
// 0x831250F0
Csis::Result Csis::Class::GetRefCount(int *pRefCount)
{
    *pRefCount = ((ClassData *)this)->mRefCount;
    return RESULT_OK;
}

/** \brief Adds a reference to the instance. */
// 0x83125100
Csis::Result Csis::Class::AddRef()
{
    ((ClassData *)this)->AddRefInline();
    return RESULT_OK;
}

/** \brief Drops a reference to the instance; the last one frees it. */
// 0x83126680
Csis::Result Csis::Class::DecRef()
{
    ((ClassData *)this)->DecRefInline();
    return RESULT_OK;
}

/**
  \brief Locks Csis, sets the member data (SetMemberDataFast), unlocks.
*/
// 0x831266A8
Csis::Result Csis::Class::SetMemberData(void *pMemberData)
{
    System::Lock();
    Result result = SetMemberDataFast(pMemberData);
    System::Unlock();
    return result;
}











/**
  \brief Passes new member data to the instance's member-data subscribers; Csis must be locked.
*/
// 0x83125118
Csis::Result Csis::Class::SetMemberDataFast(void *pMemberData)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Class::SetMemberDataFast - CALLED IN UNLOCKED STATE.");

    ((ClassData *)this)->SendParameters((Parameter *)pMemberData);
    return RESULT_OK;
}

/**
  \brief Locks Csis, subscribes to the class's constructions (SubscribeConstructorFast), unlocks.
*/
// 0x83127298
Csis::Result Csis::Class::SubscribeConstructor(ClassHandle *pClassHandle, ClassConstructorClient *pClient)
{
    System::Lock();
    Result result = SubscribeConstructorFast(pClassHandle, pClient);
    System::Unlock();
    return result;
}







/**
  \brief Adds a subscriber to the construction of the class's instances; Csis must be locked.
*/
// 0x83126720
Csis::Result Csis::Class::SubscribeConstructorFast(ClassHandle *pClassHandle, ClassConstructorClient *pClient)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Class::SubscribeConstructorFast - CALLED IN UNLOCKED STATE.");

    Result result = ValidHandle(pClassHandle, (CsisDef::FunctionDesc *)0);
    if (result != RESULT_OK)
        return result;

    CsisDef::FunctionDesc *pClassDesc = (CsisDef::FunctionDesc *)pClassHandle->mpPrivate;
    pClassDesc->clients.Push((CListDNode *)pClient);
    return RESULT_OK;
}

/**
  \brief Locks Csis, unsubscribes from the class's constructions (UnsubscribeConstructorFast),
         unlocks.
*/
// 0x83127310
Csis::Result Csis::Class::UnsubscribeConstructor(ClassHandle *pClassHandle, ClassConstructorClient *pClient)
{
    System::Lock();
    Result result = UnsubscribeConstructorFast(pClassHandle, pClient);
    System::Unlock();
    return result;
}










/**
  \brief Removes a subscriber from the construction of the class's instances; Csis must be locked.
*/
// 0x83126818
Csis::Result Csis::Class::UnsubscribeConstructorFast(ClassHandle *pClassHandle, ClassConstructorClient *pClient)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Class::UnsubscribeConstructorFast - CALLED IN UNLOCKED STATE.");

    Result result = ValidHandle(pClassHandle, (CsisDef::FunctionDesc *)0);
    if (result != RESULT_OK)
        return result;

    CsisDef::FunctionDesc *pClassDesc = (CsisDef::FunctionDesc *)pClassHandle->mpPrivate;
    pClassDesc->clients.Remove((CListDNode *)pClient);
    return RESULT_OK;
}

/**
  \brief Locks Csis, subscribes to the instance's destruction (SubscribeDestructorFast), unlocks.
*/
// 0x83126928
Csis::Result Csis::Class::SubscribeDestructor(ClassDestructorClient *pClient)
{
    System::Lock();
    Result result = SubscribeDestructorFast(pClient);
    System::Unlock();
    return result;
}







/**
  \brief Adds a subscriber to the instance's destruction (it holds a reference); Csis must be
         locked.
*/
// 0x831251B8
Csis::Result Csis::Class::SubscribeDestructorFast(ClassDestructorClient *pClient)
{
    ClassData *pClass = (ClassData *)this;

    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Class::SubscribeDestructorFast - CALLED IN UNLOCKED STATE.");

    pClass->mDestroyClients.Push((CListDNode *)pClient);
    pClass->AddRefInline();
    return RESULT_OK;
}

/**
  \brief Locks Csis, unsubscribes from the instance's destruction (UnsubscribeDestructorFast),
         unlocks.
*/
// 0x83127388
Csis::Result Csis::Class::UnsubscribeDestructor(ClassDestructorClient *pClient)
{
    System::Lock();
    Result result = UnsubscribeDestructorFast(pClient);
    System::Unlock();
    return result;
}


/**
  \brief Removes a destruction subscriber and drops its reference; Csis must be locked.
*/
// 0x831269A0
Csis::Result Csis::Class::UnsubscribeDestructorFast(ClassDestructorClient *pClient)
{
    ClassData *pClass = (ClassData *)this;

    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Class::UnsubscribeDestructorFast - CALLED IN UNLOCKED STATE.");

    pClass->mDestroyClients.Remove((CListDNode *)pClient);
    pClass->DecRefInline();
    return RESULT_OK;
}

/**
  \brief Locks Csis, subscribes to the instance's member data (SubscribeMemberDataFast), unlocks.
*/
// 0x83126A78
Csis::Result Csis::Class::SubscribeMemberData(FunctionClient *pClient)
{
    System::Lock();
    Result result = SubscribeMemberDataFast(pClient);
    System::Unlock();
    return result;
}



/**
  \brief Adds a subscriber to the instance's member data (it holds a reference); Csis must be
         locked.
*/
// 0x83125278
Csis::Result Csis::Class::SubscribeMemberDataFast(FunctionClient *pClient)
{
    ClassData *pClass = (ClassData *)this;

    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Class::SubscribeMemberDataFast - CALLED IN UNLOCKED STATE.");

    pClass->mUpdateClients.Push((CListDNode *)pClient);
    pClass->AddRefInline();
    return RESULT_OK;
}

/**
  \brief Locks Csis, unsubscribes from the instance's member data (UnsubscribeMemberDataFast),
         unlocks.
*/
// 0x83127400
Csis::Result Csis::Class::UnsubscribeMemberData(FunctionClient *pClient)
{
    System::Lock();
    Result result = UnsubscribeMemberDataFast(pClient);
    System::Unlock();
    return result;
}



/**
  \brief Removes a member-data subscriber and drops its reference; Csis must be locked.
*/
// 0x83126AF0
Csis::Result Csis::Class::UnsubscribeMemberDataFast(FunctionClient *pClient)
{
    ClassData *pClass = (ClassData *)this;

    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::Class::UnsubscribeMemberDataFast - CALLED IN UNLOCKED STATE.");

    pClass->mUpdateClients.Remove((CListDNode *)pClient);
    pClass->DecRefInline();
    return RESULT_OK;
}

/**
  \brief Locks Csis, sets the global variable (SetFast), unlocks.
*/
// 0x83127478
Csis::Result Csis::GlobalVariable::Set(GlobalVariableHandle *pHandle, void *pGlobalVariable)
{
    System::Lock();
    Result result = SetFast(pHandle, pGlobalVariable);
    System::Unlock();
    return result;
}






/**
  \brief Sets a global variable; a changed value goes to its subscribers. Csis must be locked.
  \param pHandle          The global variable.
  \param pGlobalVariable  The new value (one Parameter).
*/
// 0x83126BC8
Csis::Result Csis::GlobalVariable::SetFast(GlobalVariableHandle *pHandle, void *pGlobalVariable)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::GlobalVariable::SetFast - CALLED IN UNLOCKED STATE.");

    Result result = ValidHandle(pHandle, (CsisDef::GlobalVariableDesc *)0);
    if (result != RESULT_OK)
        return result;

    CsisDef::GlobalVariableDesc *pGlobalVariableDesc = (CsisDef::GlobalVariableDesc *)pHandle->mpPrivate;
    // Values are compared and stored as raw bits (an int or a float).
    unsigned int newValue = *(unsigned int *)pGlobalVariable;
    if (newValue != *(unsigned int *)&pGlobalVariableDesc->curVal)
    {
        *(unsigned int *)&pGlobalVariableDesc->curVal = newValue;
        for (CListDNode *pNode = pGlobalVariableDesc->clients.GetHead(); pNode; pNode = pNode->GetNext())
        {
            FunctionClient *pClient = (FunctionClient *)pNode;
            pClient->pClientFunc((Parameter *)&pGlobalVariableDesc->curVal, pClient->pClientData);
        }
    }
    return RESULT_OK;
}

/**
  \brief Locks Csis, subscribes to the global variable (SubscribeFast), unlocks.
*/
// 0x831274F0
Csis::Result Csis::GlobalVariable::Subscribe(GlobalVariableHandle *pHandle, FunctionClient *pClient)
{
    System::Lock();
    Result result = SubscribeFast(pHandle, pClient);
    System::Unlock();
    return result;
}























/**
  \brief Adds a subscriber to the global variable and passes it the current value; Csis must be
         locked.
*/
// 0x83126CE0
Csis::Result Csis::GlobalVariable::SubscribeFast(GlobalVariableHandle *pHandle, FunctionClient *pClient)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::GlobalVariable::SubscribeFast - CALLED IN UNLOCKED STATE.");

    Result result = ValidHandle(pHandle, (CsisDef::GlobalVariableDesc *)0);
    if (result != RESULT_OK)
        return result;

    CsisDef::GlobalVariableDesc *pGlobalVariableDesc = (CsisDef::GlobalVariableDesc *)pHandle->mpPrivate;
    pGlobalVariableDesc->clients.Push((CListDNode *)pClient);
    pClient->pClientFunc((Parameter *)&pGlobalVariableDesc->curVal, pClient->pClientData);
    return RESULT_OK;
}

/**
  \brief Locks Csis, unsubscribes from the global variable (UnsubscribeFast), unlocks.
*/
// 0x83127568
Csis::Result Csis::GlobalVariable::Unsubscribe(GlobalVariableHandle *pHandle, FunctionClient *pClient)
{
    System::Lock();
    Result result = UnsubscribeFast(pHandle, pClient);
    System::Unlock();
    return result;
}














/**
  \brief Removes a subscriber from the global variable; Csis must be locked.
*/
// 0x83126DE8
Csis::Result Csis::GlobalVariable::UnsubscribeFast(GlobalVariableHandle *pHandle, FunctionClient *pClient)
{
    if (!System::IsLocked())
        AbortMessage(__FILE__, __LINE__, "Csis::GlobalVariable::UnsubscribeFast - CALLED IN UNLOCKED STATE.");

    Result result = ValidHandle(pHandle, (CsisDef::GlobalVariableDesc *)0);
    if (result != RESULT_OK)
        return result;

    CsisDef::GlobalVariableDesc *pGlobalVariableDesc = (CsisDef::GlobalVariableDesc *)pHandle->mpPrivate;
    pGlobalVariableDesc->clients.Remove((CListDNode *)pClient);
    return RESULT_OK;
}
