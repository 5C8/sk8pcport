// (c) Electronic Arts. All Rights Reserved.

/// \file
/// OS globals: process-wide singletons that an EXE and its DLLs share, looked up by a 32-bit ID.

// This is a copy of the EAOSGlobal mechanism found in the UTF Foundation package.

///////////////////////////////////////////////////////////////////////////////
// OS globals are process-wide globals (singletons, actually) and are shared
// between an EXE and DLLs, though you can use them on platforms that don't
// support DLLs. The Windows OS does not directly support this concept of
// global object sharing, as the only way to accomplish this under Windows
// is to sequester the global object in its own DLL of which the EXE and all
// DLLs explicitly reference. OS Globals allow you to have the global object
// anywhere (including the EXE) and does so without requiring explicit linking.
// The OS global system works at the operating system level and has
// auto-discovery logic so that no pointers or init calls need to be made
// between modules for them to link their OS global systems together.
// The OS global system consists of EAOSGlobal and EAGlobal. The latter
// provides simpler functionality but has less overhead.
//
// A primary use of OS globals is in the creation of application singletons
// such as the main heap, messaging servers, asset managers, etc.
//
// Note that the implementation behind OS globals (eaosglobal.cpp) may seem
// a bit convoluted; this is because it needs to be thread-safe, cross-module,
// and independent of application-level memory allocators. For objects for
// which order of initialization is clearer and you don't need to reference
// singletons across DLLs, EASingleton is probably a better choice, as it is
// simpler and has lower overhead. Indeed, another way of looking at OS globals
// is to view them as process-wide singletons.
///////////////////////////////////////////////////////////////////////////////


#ifndef RW_CORE_SHAREDGLOBAL_DETAIL_EAOSGLOBAL_H
#define RW_CORE_SHAREDGLOBAL_DETAIL_EAOSGLOBAL_H

#if defined _MSC_VER
    #pragma once
#endif

// The node's reference count is used as an EA::Thread::AtomicInt (OSGlobalRefCount).
#include "eathread/eathread_atomic.h"

namespace rw {
namespace shared_globals {
namespace internal {

/// OSGlobalNode
///
/// A node of the process-wide list of OS globals. All OS globals must derive from this
/// object or act as if they do.
///
/// Note that above we say 'or act as if they do'. You can make a smart pointer container
/// that overrides operator ->, operator *, etc. while referring to an actual object that
/// is somewhere else.
///
/// The OS global manager links the nodes into a circular doubly linked list around an
/// anchor node; mOSGlobalID is the ID GetOSGlobal looks a node up by, and the reference
/// count is only accessed atomically, through OSGlobalRefCount.
class OSGlobalNode
{
public:
    /**
      \brief Constructs a node that is not linked into the OS global list yet.

      The ID and the reference count are set by GetOSGlobal when it registers the node.
    */
    // 0x833BC810
    OSGlobalNode()
        : mpNext(NULL),
          mpPrev(NULL)
    {
    }

    OSGlobalNode *mpNext;
    OSGlobalNode *mpPrev;
    unsigned int mOSGlobalID;

    EA::Thread::AtomicInt<unsigned int> &OSGlobalRefCount();

private:
    // The following makes the assumption that an atomic int can be stored
    // in the same space as a uint32 and has no special alignment needs!
    unsigned int mOSGlobalRefCount;
};

/// Defines a factory function for a given OSGlobalNode.
typedef OSGlobalNode *(*OSGlobalFactoryPtr)();

namespace {

// The manager of the OS global list (the type and the instance are defined in eaosglobal.cpp).
struct OSGlobalManager;

OSGlobalManager *CreateOSGlobalManager();

bool InitOSGlobalSystem();

void ShutdownOSGlobalSystem();

}

/**
  \brief Browses for an OS global with the given ID and either returns the existing object or
         creates and registers one with pFactory. Each successful call must be matched with a
         call to ReleaseOSGlobal. Can safely be called from multiple threads.
  \param id        The OS global's ID.
  \param pFactory  Creates the global's node when it does not exist yet.
  \return          The global's node, or NULL if it could not be created.
*/
OSGlobalNode *GetOSGlobal(unsigned int id, OSGlobalFactoryPtr pFactory);

/**
  \brief Releases a reference to an OS global obtained from GetOSGlobal. Can safely be called
         from multiple threads.
  \param p  The global's node.
  \return   false if the OS global is still in use, true if the last reference was just
            released (the caller is then responsible for destroying the OS global).
*/
bool ReleaseOSGlobal(OSGlobalNode *p);

} // namespace internal
} // namespace shared_globals
} // namespace rw

#endif // RW_CORE_SHAREDGLOBAL_DETAIL_EAOSGLOBAL_H
