// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ErrorManager: reports asserts, Juice system errors and crashes (with call stacks) to the Juice
/// server, and converts call stack addresses into map file addresses.
///
/// Call stack addresses go to the server relative to the executable's preferred load address
/// (GetMapfileOffset: preferred load address minus the address the module was loaded at), so the
/// server can look them up in the build's map file.

#include "error/juiceerrormanager.h"
#include "juicecore/juicecom.h"
#include "juicecore/juicecore.h"
#include "juicecore/juiceextension.h"
#include "threading/juicethreadmanager.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

#include <string.h>
#include <xbdm.h>

namespace Juice {

ErrorManager *(*ErrorManager::Activate)() = ErrorManager::InstanceFunction;

/// Asserts reported per session until the server sends its own limit (ERROR_INIT).
enum { kDefaultMaxAsserts = 50 };

/// Call stack depth captured by GetCallStack.
enum { kMaxCallStackDepth = 32 };

/**
  \brief Starts with no crash dumps and the default assert limit, and registers the manager in
         JuiceMgrAccess.
*/
// 0x83719BB8
ErrorManager::ErrorManager()
{
    mInitialized = false;
    mCrashDump = false;
    mSentOutOfAssertsMessage = false;
    mMaxAsserts = kDefaultMaxAsserts;
    mCurrentNumAsserts = 0;
    JuiceMgrAccess::pJuiceErrorMgr = this;
}

/**
  \brief Takes the communicator and asks the server for the error settings (answered by ERROR_INIT).
  \param communicator  The Juice communicator.
*/
// 0x83719C40
void ErrorManager::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    mCom->NewMsg(ERROR_REQUEST_INIT);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Returns the error manager, constructing it on first use.
*/
// 0x83719C98
ErrorManager *ErrorManager::InstanceFunction()
{
    static ErrorManager errorManagerInstance;
    return &errorManagerInstance;
}

/**
  \brief Prints an error in Juice itself and reports it to the server with the current frame,
         once the communicator is set.
  \param message  The error text.
*/
// 0x83719D08
void ErrorManager::LogJuiceSystemError(const char *message)
{
    DebugSystem::WinPrint("JUICE SYSTEM ERROR : %s\n", message);

    if (mCom != NULL)
    {
        mCom->NewMsg(ERROR_JUICE_SYSTEM);
        mCom->PutInt(JuiceHook::Instance()->GetFrame());
        mCom->PutString(message);
        mCom->EndMsg();
    }
    else
    {
        DebugSystem::WinPrint("Juice System Error occoured but the error system is not yet initialized\n%s", message);
    }
}

/**
  \brief Reports a failed assert with the current frame, up to mMaxAsserts per session; the first
         assert over the limit is reported as a Juice system error instead.
  \param lineNumber    Source line of the assert.
  \param functionName  Function of the assert.
  \param fileName      Source file of the assert.
  \param condition     The asserted expression.
  \param message       The assert's message.
*/
// 0x83719DB8
void ErrorManager::AssertLog(int lineNumber, const char *functionName, const char *fileName, const char *condition, const char *message)
{
    if (mCurrentNumAsserts < mMaxAsserts)
    {
        mCom->NewMsg(ERROR_ASSERT);
        mCom->PutInt(JuiceHook::Instance()->GetFrame());
        mCom->PutInt(lineNumber);
        mCom->PutString(functionName);
        mCom->PutString(fileName);
        mCom->PutString(condition);
        mCom->PutString(message);
        mCom->EndMsg();
        ++mCurrentNumAsserts;
    }

    if (mCurrentNumAsserts >= mMaxAsserts && !mSentOutOfAssertsMessage)
    {
        mSentOutOfAssertsMessage = true;
        LogJuiceSystemError("Maximum number of Juice asserts exceeded, assert logging has been disabled for this session.");
    }
}

/**
  \brief Prints a crash's call stack and sends it to the server (at once) with the current frame.
  \param errorType    The kind of crash (exception name).
  \param count        Number of entries in stackValues.
  \param stackValues  The call stack (map file addresses).
*/
// 0x83719EF0
void ErrorManager::ErrorLog(const char *errorType, unsigned int count, unsigned int *stackValues)
{
    DebugSystem::WinPrint("JUICE CALL STACK\n");
    mCom->NewMsg(ERROR_CRASH);
    mCom->PutInt(JuiceHook::Instance()->GetFrame());
    mCom->PutInt(count);

    for (unsigned int i = 0; i < count; ++i)
    {
        DebugSystem::WinPrint("%x\n", stackValues[i]);
        mCom->PutInt(stackValues[i]);
    }

    DebugSystem::WinPrint("Exception type = %s\n", errorType);
    mCom->PutString(errorType);
    mCom->EndMsg();
    mCom->Send();
    DebugSystem::WinPrint("END LOG\n");
}

/**
  \brief Reports a crash: tells the server a crash is coming, flushes everything Juice holds, sends
         every registered thread's call stack and the crash's own, lets the game react, writes a
         crash dump when the server asked for one and reboots when running automated.
  \param errorType    The kind of crash (exception name).
  \param count        Number of entries in stackValues.
  \param stackValues  The crashing call stack (map file addresses).
*/
// 0x8371A018
void ErrorManager::HandleCrash(const char *errorType, unsigned int count, unsigned int *stackValues)
{
    SendPreCrashMsg();
    JuiceHook::Instance()->FlushAll();

    if (JuiceMgrAccess::pJuiceThreadMgr != NULL)
        JuiceMgrAccess::pJuiceThreadMgr->SendCallStacks();

    ErrorLog(errorType, count, stackValues);
    IExtension::ActiveExtension()->CrashEvent();
    SendPostCrashMsg();
    CrashDump();
    JuiceHook::Instance()->RebootWhenAutomating();
    IExtension::ActiveExtension()->CrashComplete();
}

/**
  \brief Sends a function's map file address and name, for the server to check against the map file.
  \param funcAddress   The function's address in memory.
  \param functionName  The function's name.
*/
// 0x8371A120
void ErrorManager::VerifyFunction(int funcAddress, const char *functionName)
{
    mCom->NewMsg(ERROR_VERIFY_FUNCTION);
    mCom->PutInt(funcAddress + GetMapfileOffset());
    mCom->PutString(functionName);
    mCom->EndMsg();
}

/**
  \brief Returns the map file offset of the game's executable (named and placed by the active
         extension).
*/
// 0x8371A190
unsigned int ErrorManager::GetMapfileOffset()
{
    return GetMapfileOffset(IExtension::ActiveExtension()->GetXboxExeName(), IExtension::ActiveExtension()->PreferedLoadAddress());
}

/**
  \brief Returns the offset that turns a loaded address of a module into its map file address,
         finding the module among the loaded ones on the first call (later calls return that
         result; 0 if the module was not found).
  \param moduleName            The module's file name.
  \param preferedLoadAddress   The module's preferred load address (its map file base).
  \return                      preferedLoadAddress minus the module's load address.
*/
// 0x8371A200
unsigned int ErrorManager::GetMapfileOffset(const char *moduleName, unsigned int preferedLoadAddress)
{
    static unsigned int mapOffset = 0;
    static bool moduleFound = false;
    static bool offsetCalculated = false;

    if (!offsetCalculated)
    {
        offsetCalculated = true;

        PDM_WALK_MODULES pWalkMod = NULL;
        DMN_MODLOAD module;

        DebugSystem::WinPrint("Attempting to locate user moduel: %s\nPotential moduels include:\n", moduleName);

        while (DmWalkLoadedModules(&pWalkMod, &module) == XBDM_NOERR)
        {
            DebugSystem::WinPrint("%s\n", module.Name);

            if (stricmp(module.Name, moduleName) == 0)
            {
                moduleFound = true;
                mapOffset = preferedLoadAddress - (unsigned int)module.BaseAddress;
            }
        }

        DmCloseLoadedModules(pWalkMod);

        if (!moduleFound)
            DebugSystem::WinPrint("Module specified to calculate offsets was not found.  The callstacks will not work properly.");
        else
            DebugSystem::WinPrint("Mapfile offset calculated to be %d\n\n", mapOffset);
    }

    return mapOffset;
}

/**
  \brief CleanStack with the game executable's map file offset.
*/
// 0x8371A318
unsigned int ErrorManager::CleanStack(unsigned int count, unsigned int lowCrop, unsigned int *pArrayIn, unsigned int *pArrayOut)
{
    return CleanStack(count, lowCrop, pArrayIn, pArrayOut, GetMapfileOffset());
}

/**
  \brief Copies a captured call stack without its empty entries and its first lowCrop entries,
         offsetting each address.
  \param count          Number of entries in pArrayIn.
  \param lowCrop        Number of leading entries to drop (the capturing functions' own frames).
  \param pArrayIn       The captured addresses (0 for no frame).
  \param pArrayOut      Receives the kept addresses.
  \param addressOffset  Added to each kept address (the map file offset).
  \return               Number of addresses written to pArrayOut.
*/
// 0x8371A360
unsigned int ErrorManager::CleanStack(unsigned int count, unsigned int lowCrop, unsigned int *pArrayIn, unsigned int *pArrayOut, unsigned int addressOffset)
{
    static unsigned int outIndex;
    static unsigned int inIndex;

    outIndex = 0;

    for (inIndex = 0; inIndex < count; ++inIndex)
    {
        if (pArrayIn[inIndex] != 0 && inIndex >= lowCrop)
            pArrayOut[outIndex++] = pArrayIn[inIndex] + addressOffset;
    }

    return outIndex;
}

/**
  \brief Writes a crash dump (and does not return) when the server asked for crash dumps.
*/
// 0x8371A470
void ErrorManager::CrashDump()
{
    if (mCrashDump)
        DmCrashDump(FALSE);
}

/**
  \brief Tells the server (at once) that crash reports follow.
*/
// 0x8371A4A8
void ErrorManager::SendPreCrashMsg()
{
    mCom->NewMsg(ERROR_PRE_CRASH);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Tells the server (at once) that the crash reports are complete.
*/
// 0x8371A4F0
void ErrorManager::SendPostCrashMsg()
{
    mCom->NewMsg(ERROR_POST_CRASH);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Handles the server's error settings (ERROR_INIT: assert limit and whether to write crash
         dumps); anything else is an invalid command.
*/
// 0x8371A538
void ErrorManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case ERROR_INIT:
            mMaxAsserts = mCom->GetInt();
            mCrashDump = static_cast<bool>(mCom->GetInt());
            mInitialized = true;
            break;

        default:
            // 322 is the line of this call in the original source (passed as __LINE__ there).
            DebugSystem::WarningOnMsg(322, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Error Manager.");
            break;
    }
}

/**
  \brief Nothing to shut down.
*/
// 0x8371A5E8
void ErrorManager::Disable()
{
}

/**
  \brief Nothing to do per update.
*/
// 0x8371A5F0
void ErrorManager::Update()
{
}

/**
  \brief Captures the current call stack as map file addresses, without this function's own frame.
  \param pAddressArray        Receives the addresses.
  \param nAddressArrayLength  Capacity of pAddressArray (at most kMaxCallStackDepth are captured).
  \param addressOffset        Added to each address (the map file offset).
  \return                     Number of addresses written (0 if the capture failed).
*/
// 0x8371A5F8
unsigned int ErrorManager::GetCallStack(unsigned int *pAddressArray, unsigned int nAddressArrayLength, unsigned int addressOffset)
{
    unsigned int depth = kMaxCallStackDepth;

    if (depth > nAddressArrayLength)
        depth = nAddressArrayLength;

    if (pAddressArray == NULL)
        return 0;

    unsigned int levels = 0;

    // One frame more for this function's own, which CleanStack crops (lowCrop 1).
    if (depth < kMaxCallStackDepth)
        ++depth;

    void *rawStackValues[kMaxCallStackDepth] = { NULL };

    if (DmCaptureStackBackTrace(depth, rawStackValues) == XBDM_NOERR)
        levels = CleanStack(kMaxCallStackDepth, 1, (unsigned int *)rawStackValues, pAddressArray, addressOffset);

    return levels;
}

} // namespace Juice
