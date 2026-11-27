// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::Delete.

#include "rw/core/filesys/loadsave.h"

#include "private_rwdevice.h"
#include "rw/core/filesys/device.h" // DeviceDriver

namespace rw {
namespace core {
namespace filesys {

// 0x833DBCF8
/**
  \brief Deletes an existing file. If the file does not exist or is open, this function fails.

  Delete does not use the search path: if the file path is not fully-qualified, only the current
  working directory (Manager::SetCWD) is checked.

  \param filePath  Path of the file to delete.
  \return          True if the file was deleted.
*/
bool Delete(const char *filePath)
{
    char fullPath[FILESYS_MAX_PATH];
    Device *device = Device::GetInstance(filePath, fullPath);
    return device->GetDriver()->Delete(fullPath);
}

} // namespace filesys
} // namespace core
} // namespace rw
