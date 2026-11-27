// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Defines rw::core::filesys::NullFileDriverInst, the driver of the null device.

#include "private_rwnulldriver.h"

namespace rw {
namespace core {
namespace filesys {

// 0x841FAF48: dynamic initializer
/// The driver of the null device, the device of the paths that name no device: Manager::Init
/// registers it first, and a Handle opened on it searches the locations of the search path.
NullFileDriver NullFileDriverInst("null:");

} // namespace filesys
} // namespace core
} // namespace rw
