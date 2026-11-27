// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::Move.

#include "rw/core/filesys/loadsave.h"

#include "private_rwdevice.h"
#include "rw/core/filesys/device.h" // DeviceDriver

namespace rw {
namespace core {
namespace filesys {

// 0x833DB7E0
/**
  \brief Moves an existing file or a directory, including its children. If the file or directory
         is moved to the same location, it is renamed.

  The device of the current name does the move; the new name is only made fully-qualified.

  \param currentName  Path of an existing file or directory.
  \param newName      The new path. It must not exist yet, and must be on the same drive as the
                      existing file or directory.
  \return             True if the file was moved.
*/
bool Move(const char *currentName, const char *newName)
{
    char fullCurrName[FILESYS_MAX_PATH], fullNewName[FILESYS_MAX_PATH];

    Device *device = Device::GetInstance(currentName, fullCurrName);
    Device::GetInstance(newName, fullNewName);

    return device->GetDriver()->Move(fullCurrName, fullNewName);
}

} // namespace filesys
} // namespace core
} // namespace rw
