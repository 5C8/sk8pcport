// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::BigFile: .big archives mounted through one shared rw::core::BigHandler.
///
/// The asserts sit on the lines the binary passes as __LINE__ (#line).

#include "coreallocator/icoreallocator.h"
#include "rw/core/filesys/manager.h"
#include "rw/core/bigfile/handler.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/bigfile.h"

#include <new>  // placement new

namespace xcore {

rw::core::BigHandler *BigFile::msHandler;
rw::core::filesys::Device *BigFile::msDevice;
EA::Allocator::ICoreAllocator *BigFile::msAllocator;

/**
  \brief Mounts a .big archive (Create must have been called).
  \param filename       Path of the archive.
  \param bUseBigHeader  Passed on to Mount.
*/
// 0x83918AA0
BigFile::BigFile(const char *filename, bool bUseBigHeader)
{
#line 18
    XCORE_ASSERT(filename);
    mHandle = NULL;
    Mount(filename, bUseBigHeader);
}

/**
  \brief Unmounts the archive.
*/
// 0x83918B00
BigFile::~BigFile()
{
    UnMount();
}

/**
  \brief Adds the archive to the shared handler; asserts when it cannot be opened.
  \param filename       Path of the archive.
  \param bUseBigHeader  The flags for rw::core::BigHandler::AddArchiveFromFile.
*/
// 0x83914608
void BigFile::Mount(const char *filename, bool bUseBigHeader)
{
#line 31
    XCORE_ASSERT(filename);
    XCORE_ASSERT(mHandle == NULL);
    mHandle = msHandler->AddArchiveFromFile(filename, bUseBigHeader);
#line 41
    XCORE_ASSERT_MSG(mHandle != NULL, "Failed to Mount Bigfile %s\n", filename);
}

/**
  \brief Removes the archive from the shared handler, if it is mounted.
*/
// 0x839146C0
void BigFile::UnMount()
{
#line 46
    XCORE_ASSERT(msHandler);
    if (mHandle != NULL)
    {
        msHandler->RemoveArchive(mHandle);
        mHandle = NULL;
    }
}

/**
  \brief Creates the shared rw::core::BigHandler and registers it with the file system manager,
         as a virtual device and as a search location (at the end of the search path).
  \param coreallocator  Allocator for the handler and its archives.
*/
// 0x83914738
void BigFile::Create(EA::Allocator::ICoreAllocator *coreallocator)
{
#line 57
    XCORE_ASSERT(msHandler == NULL);
    XCORE_ASSERT(msAllocator == NULL);
    XCORE_ASSERT(coreallocator != NULL);
    msAllocator = coreallocator;
    msHandler = new (coreallocator->Alloc(sizeof(rw::core::BigHandler), "rw::core::BigHandler", EA::Allocator::MEM_PERM))
        rw::core::BigHandler(coreallocator);

    rw::core::filesys::Manager *manager = rw::core::filesys::Manager::GetInstance();
    msDevice = manager->RegisterDevice(msHandler, rw::core::filesys::Manager::DEVICEFLAG_TYPE_VIRTUAL);
#line 66
    XCORE_ASSERT(msDevice);
    manager->AddSearchLocation(msHandler->GetName(), rw::core::filesys::Manager::SEARCHPATH_ADD_TO_TAIL);
}

/**
  \brief Undoes Create: removes the search location, unregisters the device and deletes the
         shared handler.
*/
// 0x83914850
void BigFile::Destroy()
{
#line 77
    XCORE_ASSERT(msHandler != NULL);
    rw::core::filesys::Manager *manager = rw::core::filesys::Manager::GetInstance();
    manager->RemoveSearchLocation(msHandler->GetName());
    manager->UnregisterDevice(msDevice);

    delete msHandler;
    msHandler = NULL;
    msDevice = NULL;
    msAllocator = NULL;
}

} // namespace xcore
