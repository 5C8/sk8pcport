// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::RAIN::Pin: a road network pin wrapping its pegasus data.
#include "pin.h"

#include "xcore/impl/assert.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/**
  \brief Wraps a pegasus pin (not valid until set so).
  \param pPegasusPin  The pin (pins are only made from pegasus data).
*/
// 0x82B5A530
Pin::Pin(pegasus::tRAINPin *pPegasusPin)
    : mpPegasusPin(pPegasusPin),
      mValid(false)
{
#line 19
    XCORE_ASSERT_MSG(pPegasusPin != NULL, "Error: Non-pegasus pin generation is not allowed");
}

// 0x82B5C868
Pin::~Pin()
{
    Deinit();
}

// 0x82B5A5C8
void Pin::Init()
{
}

/// Marks the pin invalid.
// 0x82B5A5D0
void Pin::Deinit()
{
    mValid = false;
}

// 0x82B5A5E0
void Pin::Update(float dT)
{
}

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8
