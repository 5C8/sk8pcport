// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::DeviceMan: the graphics manager base that holds the renderengine device.

#include "graphicsman.h"

namespace Sk8 {
namespace Render {

/**
  \brief Starts with no device.
*/
// 0x82EE9B78
DeviceMan::DeviceMan()
: device(NULL)
{
}

// 0x82EE9B88
DeviceMan::~DeviceMan()
{
}

/**
  \brief Does nothing (empty in the binary).
*/
// 0x82EE9B90
void DeviceMan::Init()
{
}

} // namespace Render
} // namespace Sk8
