// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements the resize function. Resize sits on the lines the binary passes as __LINE__ (#line).

#include "private_rwhandle.h"
#include "private_rwdevice.h"
#include "rw/core/filesys/device.h" // DeviceDriver
#include "eaassert/eaassert.h"

namespace rw {
namespace core {
namespace filesys {

// 0x833D6A30
/**
  \brief Moves the end-of-file position of an open file to a new location: truncates or extends
         the file. If the file is extended, the contents between the old and the new end are
         not defined. The file must have been opened with AsyncOp::FOPEN_READWRITE.
  \param handle  Handle of the open file.
  \param size    New size of the file in bytes.
  \return        True if the file was resized.
*/
#line 33
bool Resize(Handle *handle, unsigned __int64 size)
{
    EA_ASSERT_MSG(handle != 0, "Invalid file handle");

    // The device's driver resizes the file; the handle's own driver then reports the new length.
    bool ret = handle->mDevice->GetDriver()->Resize(handle->mDevFileHandle, size);
    handle->mLength = handle->mDriver->GetSize(handle->mDevFileHandle);
    return ret;

}

} // namespace filesys
} // namespace core
} // namespace rw
