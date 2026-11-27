// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Manager class implementation: the debug system's singleton, which owns the system channel,
/// keeps the list of channels and handles failed asserts.

#include "rw/core/debug/manager.h"

#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/debug/host.h"
#include "rw/core/debug/channel.h"
#include "rw/core/debug/device.h"
#include "rw/core/debug/consoledevice.h"
#include "rw/core/debug/formatter.h"
#include "rw/core/debug/asserthandler.h"
#include "rw/core/resource/resourceallocator.h"

#include "rw/core/string.h"

namespace rw {
namespace core {
namespace debug {

/// allocator used to allocate elements of the debug system.
rw::IResourceAllocator *Manager::sAllocator = NULL;

// How the debug system fits together
//
// Messages: the rwMESSAGE, rwCMESSAGE and rwCHMESSAGE macros (debug.h) call the hooks set
// with SetDebugMessageFunction and SetDebugMessageChannelFunction. CreateInstance points them
// at DebugManagerMessageCallback and DebugManagerChannelCallback below, which print the
// message on a Channel: the one named (Manager::GetChannel), the one given, or the system
// channel. A Channel sends what it prints to each of its enabled Devices, which format it
// (with the Manager's IFormatter) and output it; the system channel's device is a
// ConsoleDevice. The system channel (SYSTEMCHANNEL) is created by Init; messages without a
// channel go to it, and so do the debug system's own messages (Channel::AddDevice).
//
// Asserts: the rwASSERT macros call the hook set with SetDebugPrintAssertFunction,
// DebugManagerPrintAssertCallback, which goes to Manager::AssertFailed. That asks the
// IAssertHandler (by default the Manager's own AssertHandler) whether to abort, and flushes
// every channel; before the Manager exists (or while it is being destroyed) AssertFailed
// prints the assert with the host functions instead.
//
// Channels register with the Manager when they are constructed and unregister when they are
// destroyed; the Manager keeps up to MAXCHANNELS of them, and a list of names of channels to
// disable (DisableChannel), which applies to channels registered later too.
//
// Print options (PrintOpts) say what a device adds to each message: date, time, file, line,
// channel name, newline. New channels take the Manager's default options (SetDefaultPrintOpts);
// Channel::SetPrintOpts changes a channel's own.
//
// Aborting: Abort prints a message on the system channel and halts (HaltSystem flushes every
// channel and breaks into the debugger); without a Manager it uses the host functions.
//
// A channel created with Device::FLAG_THREADSAFE has a critical section of its own; the message
// hooks hold it (EnterCritical, LeaveCritical) so that a message and its newline stay together.
//
// All of the debug system's objects (the Manager, channels, devices, formatters and assert
// handlers) are allocated with the allocator given to CreateInstance.
//
// This is RenderWare's debug build (EA_DEBUG), which the game uses. In a release build the
// Manager only keeps the allocator and a formatter (CreateInstance stores the allocator and
// creates a Formatter, DestroyInstance deletes the formatter): there is no Manager instance,
// no channel list and no assert handling.
//
// The Manager's data (the channel list and the list of disabled channel names) is shared by
// every thread that prints: sMutex guards it. The default print options (sPrintOpts) are
// changed under it too.

/// singleton instance.
Manager *Manager::sInstance = NULL;

/// mutex for the debug Manager
rw::core::debug::detail::DebugCriticalSection Manager::sMutex;

/// default print options of new channels.
PrintOpts Manager::sPrintOpts;

/// name of the system channel.
const char *const SYSTEMCHANNEL = "system";


/// format string for asserts.
const char *const ASSERTFORMAT = "%s(%d): Assert %s in function %s:";

// The three hooks below are global functions in this version (static in later RenderWare).

/// Message hook: prints on the channel named channelname, or on the system channel.
// 0x833D0010
void DebugManagerMessageCallback(const char *channelname, const char *file, unsigned int line, const char *format, va_list args)
{
    Channel *channel = NULL;
    // Ensure we can access the debug manager
    rw::core::debug::Manager *manager = rw::core::debug::Manager::GetInstance();
    if (manager == NULL)
    {
        return;
    }

    // ensure the user provided a valid output channel
    if (channelname == NULL)
    {
        channel = manager->GetSystemChannel();
    }
    else
    {
        channel = manager->GetChannel(channelname);
    }

    // Once we have the channel output the information
    if (channel != NULL)
    {
        channel->EnterCritical();
        channel->SetInfo(file, line);
        channel->Vprint(format, args);
        channel->Print("\n");
        channel->LeaveCritical();
    }
}

/// Channel message hook: prints on the given channel, or on the system channel if it is NULL.
// 0x833D00C8
void DebugManagerChannelCallback(Channel *channel, const char *file, unsigned int line, const char *format, va_list args)
{
    // allow users to print on the system channel by passing
    // in null for the channel object
    if (channel == NULL)
    {
        rw::core::debug::Manager *manager = rw::core::debug::Manager::GetInstance();
        if (manager == NULL)
        {
            return;
        }
        channel = manager->GetSystemChannel();
    }
    if (channel != NULL)
    {
        channel->EnterCritical();
        channel->SetInfo(file, line);
        channel->Vprint(format, args);
        channel->Print("\n");
        channel->LeaveCritical();
    }
}

/// Assert hook: Manager::AssertFailed.
// 0x833CA418
bool DebugManagerPrintAssertCallback(const char *condition, const char *file,
                                     const char *function, unsigned int line,
                                     const char *format, va_list argList,
                                     unsigned int flags)
{
    return rw::core::debug::Manager::AssertFailed(condition, file, function, line, format, argList, flags);
}


///////////////////////////////////////////////////////////////////////////
//
// singleton functions
//

/**
  \brief Create the debug Manager singleton instance.
  \param allocator the allocator that the debug system will use for internal allocations.
  \return the instance created.
*/
// 0x833D11A8
Manager *Manager::CreateInstance(rw::IResourceAllocator *allocator)
{
    // The mutex guards the channel lists; it exists before the instance does (an assert
    // that fails once there is an instance takes it).
    sMutex.Create();

    rwASSERTM(sInstance == 0, ("instance already exists."));

    sAllocator = allocator;
    sInstance = new Manager();
    sInstance->Init();

    // Hook up the debug manager to the RW debugging hooks
    SetDebugMessageFunction(DebugManagerMessageCallback);
    SetDebugMessageChannelFunction(DebugManagerChannelCallback);
    SetDebugPrintAssertFunction(DebugManagerPrintAssertCallback);
    return sInstance;
}

/**
  \brief Return the debug Manager singleton instance.
  \return the singleton instance.
*/
// 0x833C1470
Manager *Manager::GetInstance()
{
    // The game's build is native (no RWCROSS): the instance must have been created.

#if defined(RWCROSS)

    // permit lazy initialization in cross builds, to avoid having each DLL
    // need to initialize the debug manager explicitly.  Still not reference-
    // counted, so the caller will still need to call DestroyInstance before
    // program termination if they want to completely release all resources
    // before exiting.
    if (sInstance == NULL)
        CreateInstance(&rw::GetDefaultAllocator());

#else

    // in native, where DLLs should not be a concern, simply assert that the
    // caller has created the debug manager instance as part of the global
    // initialization sequence.
    rwASSERTM(sInstance != 0,
        ("instance does not exist, call Manager::CreateInstance() first."));
#endif

    return sInstance;
}

/**
  \brief Destroy the debug Manager singleton instance.

  Call this function to shut down the debug Manager.
*/
// 0x833D12B0
void Manager::DestroyInstance()
{
    // Only a created instance can be destroyed.
    rwASSERTM(sInstance != 0,
        ("instance does not exist, call Manager::CreateInstance() first."));

    // Manager has its own delete operator
    delete sInstance;
    sInstance = NULL;
    sAllocator = NULL;

    sMutex.Destroy();
}

///////////////////////////////////////////////////////////////////////////
//
// static functions
//


/**
  \brief Allocator accessor.
  \return the allocator used by the debug Manager.
*/
// 0x833BB5C0
rw::IResourceAllocator *Manager::GetAllocator()
{
    return sAllocator;
}


/**
  \brief Assert handler.

  This function gets called when an assert fails. It is usually called by the
  rwASSERTM macro but can be called directly when necessary. It does not
  need the actual debug Manager singleton instance. This means asserts can be
  triggered any time, even from static constructors that get called before
  main() is executed.

  \param condition the condition that triggered the assert.
  \param file the source file where the assert was triggered.
  \param function the function where the assert was triggered.
  \param line the line number where the assert was triggered.
  \param format a user supplied message that provides more information about the assert, in \c printf() format.
  \param args a va_list containing optional parameters for the format.
  \param flags 0 or a combination of the AssertFlags bit-flags.
  \return true: system must abort, false: assert was ignored.
*/
// 0x833C1518
bool Manager::AssertFailed(const char *condition, const char *file,
                           const char *function, unsigned int line,
                           const char *format, va_list args, unsigned int flags)
{
    if (sInstance != NULL &&                    // Check if the debug manager not created yet
        sInstance->mAssertHandler != NULL &&    // and the assert handler not set.
        sInstance->mSystemChannel != NULL &&    // In rare cases, asserts that occur during
        sInstance->mSystemDevice != NULL)       // destruction of the system, these may be null.
    {
        const bool shouldAbort = sInstance->mAssertHandler->AssertFailed(
            condition, file, function, line, format, args, flags);

        sMutex.Enter();

        for (unsigned int i = 0; i < MAXCHANNELS; i++)
        {
            if (sInstance->mChannels[i] != NULL)
                sInstance->mChannels[i]->Flush();
        }

        sMutex.Leave();

        return shouldAbort;
    }

    // no instance or no assert handler, use HAL debugging functions
    static const size_t BUFSIZE = 2048;
    char msgBuf[BUFSIZE];

    msgBuf[BUFSIZE - 1] = '\0';
    RwSnprintf(msgBuf, BUFSIZE - 1, ASSERTFORMAT, file, line, condition, function);
    host::PrintDebugString(msgBuf);
    if (format != NULL)
    {
        rwSafeVsnprintf(msgBuf, BUFSIZE - 1, format, args);   // RenderWare's RwVsnprintf
        host::PrintDebugString(msgBuf);
    }

    return (flags & ASSERTFLAG_FATAL) != 0;
}


/**
  \brief Sets the assert handler
  \param assertHandler Pointer to a custom IAssertHandler interface
  \note the Manager only deletes the assert handler it created itself (Init).
*/
// 0x833BB5D0
void Manager::SetAssertHandler(IAssertHandler *assertHandler)
{
    // Delete the Manager's own handler; the caller keeps ownership of assertHandler.
    if (mAssertHandlerOwner)
    {
        delete mAssertHandler;
        mAssertHandler = NULL;
        mAssertHandlerOwner = false;
    }
    mAssertHandler = assertHandler;
}


/**
  \brief System Abort function.

  This function can always be called to abort the system after printing
  a message to the debug system channel. If the debug Manager singleton
  has not been created yet, it will use the Hal to print and abort.

  \param message the message to print before aborting.
  \sa HaltSystem
*/
// 0x833D0170
void Manager::Abort(const char *message)
{
    // If the actual singleton instance exists, use the system
    // channel. Else use the low-level Hal functions that
    // are always available.
    if (sInstance != NULL)
    {
        sInstance->GetSystemChannel()->Print(message);
        sInstance->HaltSystem();
    }
    else
    {
        host::PrintDebugString(message);
        host::BreakToDebugger();
    }
}

///////////////////////////////////////////////////////////////////////////
//
// new / delete operators
//

/**
  \brief debug Manager new operator.
  Allocates the instance from the allocator given to CreateInstance.

  \param size size of block to allocate (must be sizeof(Manager)).
  \return the block.
*/
// 0x833CA420
void *Manager::operator new(unsigned int size)
{
    // Only the Manager itself is allocated with this operator (not a derived class).
    rwASSERTM(sizeof(Manager) == size,
        ("new called with incorrect size"));
    return sAllocator->Allocate(
        ResourceDescriptor(size, 4),     // magic number 4 is used instead of sizeof(uint32_t) to avoid 64bit safety warnings
        RW_RESOURCE_ALLOCATION_DESC("rw::core::debug::Manager")).GetMemoryResource();
}

/**
  \brief debug Manager delete operator; \p p is the block to delete.
*/
// 0x833C1668
void Manager::operator delete(void *p)
{
    sAllocator->Free(p);
}

///////////////////////////////////////////////////////////////////////////
//
// constructor / destructor
//


/**
  \brief debug Manager constructor.
  Clears the channel list and the list of disabled channel names.
*/
// 0x833BB640
Manager::Manager() :
    mDisabledChannelCount(0),
    mSystemDevice(NULL),
    mSystemChannel(NULL),
    mAssertHandler(NULL),
    mAssertHandlerOwner(false),
    mSystemFormatter(NULL)
{
    for (unsigned int i = 0; i < MAXCHANNELS; ++i)
    {
        mChannels[i] = NULL;
        mDisabledChannelList[i][0] = '\0';
    }
}


/**
  \brief debug manager destructor.
  Deletes the system channel, device and formatter, and the assert handler it created.
*/
// 0x833D01D8
Manager::~Manager()
{
    delete mSystemChannel;
    mSystemChannel = NULL;
    delete mSystemDevice;
    mSystemDevice = NULL;
    delete mSystemFormatter;
    mSystemFormatter = NULL;
    if (mAssertHandlerOwner)
    {
        delete mAssertHandler;
        mAssertHandlerOwner = false;
    }
    mAssertHandler = NULL;
}

///////////////////////////////////////////////////////////////
//
// accessors
//


/**
  \brief Set the default print options.
  \param opts a PrintOpts structure containing the options to set.
  New channels take these options (Channel constructor).
  \sa PrintOpts.
*/
// 0x833C16C8
void Manager::SetDefaultPrintOpts(const PrintOpts &opts)
{
    sMutex.Enter();

    sPrintOpts = opts;

    sMutex.Leave();
}

/**
  \brief Get the default Print options.
  \return a PrintOpts structure containing the default print options.
  \note unlike SetDefaultPrintOpts, it does not take the mutex.
  \sa PrintOpts.
*/
// 0x833BB688
PrintOpts Manager::GetDefaultPrintOpts()
{
    return sPrintOpts;
}

///////////////////////////////////////////////////////////////
//
// other public functions
//


/**
  \brief Halt the system.

  This function flushes all the channels and halts the system. This is the
  default function to call when the system has to be aborted. If the debug Manager
  singleton instance has not been created yet, the Abort function can be
  called.
  \sa Abort.
*/
// 0x833C1750
void Manager::HaltSystem() const
{
    sMutex.Enter();

    for (unsigned int i = 0; i < MAXCHANNELS; i++)
    {
        if (mChannels[i] != NULL)
            mChannels[i]->Flush();
    }

    host::BreakToDebugger();

    sMutex.Leave();
}

/**
  \brief Register a new channel with the debug Manager.

  If the channel has already been registered, it will not be registered again.
  A channel whose name is in the list of disabled channels (DisableChannel) is disabled.

  \param channel the Channel to register.
  \return true: channel successfully registered, false: registration failed.
  \note this function gets called automatically by the default Channel constructor.
*/
// 0x833C17C0
bool Manager::RegisterChannel(Channel *channel)
{
    sMutex.Enter();

    // first see if the channel has already been registered
    unsigned int i;
    for (i = 0; i < MAXCHANNELS; ++i)
    {
        if (mChannels[i] == channel)
        {
            sMutex.Leave();
            return false;
        }
    }

    // look for the first free slot and assign it
    for (i = 0; i < MAXCHANNELS; ++i)
    {
        if (mChannels[i] == 0)
        {
            mChannels[i] = channel;

            // now see if this channel is in the list of channels
            // to be disabled.
            for (unsigned int j = 0; j < mDisabledChannelCount; ++j)
            {
                if (strcmp(mDisabledChannelList[j], channel->GetName()) == 0)
                {
                    channel->Disable();
                    break;
                }
            }

            sMutex.Leave();
            return true;
        }
    }

    sMutex.Leave();

    // Out of channels: report it as a fatal "User Abort" assert. Unlike the rwASSERT
    // macros, this ignores AssertFailed's result: there is no break into the debugger
    // here (the assert handler may break itself).

    rw::core::debug::Manager::AssertFailed("User Abort", __FILE__, RW_CURRENT_FUNCTION, __LINE__, "out of channels.", NULL, rw::core::debug::ASSERTFLAG_FATAL);

    return false;
}

/**
  \brief Delete a channel from the debug Manager

  This effectively un-registers a channel from the debug Manager.

  \param channel channel to delete.
  \return true: the channel has been successfully deleted, false: deletion failed.
  \note this function get called automatically by the default Channel destructor.
*/
// 0x833C1928
bool Manager::DeleteChannel(const Channel *channel)
{
    bool ret = false;
    sMutex.Enter();

    for (unsigned int i = 0; i < MAXCHANNELS; ++i)
    {
        if (mChannels[i] == channel)
        {
            mChannels[i] = NULL;
            ret = true;
            break;
        }
    }

    sMutex.Leave();

    // A channel that was never registered is reported as a fatal "User Abort" assert
    // (as in RegisterChannel, the result is ignored).
    if (!ret)
    {
        rw::core::debug::Manager::AssertFailed("User Abort",
            __FILE__, RW_CURRENT_FUNCTION, __LINE__,
            "channel not found.", NULL,
            rw::core::debug::ASSERTFLAG_FATAL);
    }

    return ret;
}

/**
  \brief Disable a channel by name.

  This function will disable a channel given it's name. If the channel
  does not exist, the name will be stored in a list and when channels are
  registered, it will check the list of names of channels that have been
  disabled. If it exists in the list, the channel will be disabled. The idea
  behind this mechanism is that during init time a config file containing names
  of channels to be disabled will be read. The user can now specify which channels
  to disable to reduce debug output clutter.

  \param name name of the channel to disable.
*/
// 0x833CA548
void Manager::DisableChannel(const char *name)
{
    sMutex.Enter();

    // (A critical section: the same thread may enter it again, as GetChannel does.)
    // see if this is an existing channel
    Channel *channel = GetChannel(name);
    if (channel != NULL)
        channel->Disable();
    else
    {
        // not found, add to the list of channels to disable
        // when they are added
        rwASSERTM(mDisabledChannelCount < MAXCHANNELS,
            ("too many channels."));

        bool found = false;
        for (unsigned int i = 0; (i < mDisabledChannelCount) && (!found); ++i)
        {
            if (strcmp(name, mDisabledChannelList[i]) == 0)
                found = true;
        }

        if (!found)
            strncpy(mDisabledChannelList[mDisabledChannelCount++], name, MAXNAMELEN);
    }

    sMutex.Leave();
}

/**
  \brief Get a channel based on the channel name.
  \param name name of the channel to find.
  \return the channel who's name matches the given name or NULL if not found.
*/
// 0x833C19E8
Channel *Manager::GetChannel(const char *name) const
{
    sMutex.Enter();

    for (unsigned int i = 0; i < MAXCHANNELS; ++i)
    {
        if ((mChannels[i] != NULL) && (strcmp(mChannels[i]->GetName(), name) == 0))
        {
            sMutex.Leave();
            return mChannels[i];
        }
    }

    sMutex.Leave();

    return NULL;
}

///////////////////////////////////////////////////////////////////////////
//
// private functions
//

/**
  \brief Initialise the debug Manager.

  These are initialisation functions that need to be called \e after the
  constructor has been called and the instance has been created.
*/
// 0x833D1078
void Manager::Init()
{
    mAssertHandler = new AssertHandler;
    mAssertHandlerOwner = true;
    mSystemFormatter = new Formatter;
    mSystemDevice = new ConsoleDevice(0, Device::FLAG_THREADSAFE);
    mSystemChannel = new Channel(SYSTEMCHANNEL, mSystemDevice);
}

// The interfaces' allocation operators: their implementations come from the debug allocator.
// 0x833CA6B0
void *IAssertHandler::operator new(unsigned int size)
{
    return Manager::GetAllocator()->Allocate(
        ResourceDescriptor(size, 4),     // magic number 4 is used instead of sizeof(uint32_t) to avoid 64bit safety warnings
        RW_RESOURCE_ALLOCATION_DESC("rw::core::debug::IAssertHandler")).GetMemoryResource();
}

// 0x833C1AB0
void IAssertHandler::operator delete(void *p)
{
    Manager::GetAllocator()->Free(p);
}

// The formatter's operators are in RenderWare's release build too (its Manager keeps a
// formatter); the assert handler's above are debug only.

// 0x833CA718
void *IFormatter::operator new(unsigned int size)
{
    return Manager::GetAllocator()->Allocate(
        ResourceDescriptor(size, 4),     // magic number 4 is used instead of sizeof(uint32_t) to avoid 64bit safety warnings
        RW_RESOURCE_ALLOCATION_DESC("rw::core::debug::IFormatter")).GetMemoryResource();
}

// 0x833C1B10
void IFormatter::operator delete(void *p)
{
    Manager::GetAllocator()->Free(p);
}


}   // namespace debug
}   // namespace core
}   // namespace rw
