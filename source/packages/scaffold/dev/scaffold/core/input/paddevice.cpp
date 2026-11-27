// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cPadDevice: the members shared by every pad device.

#include "paddevice.h"

/**
  \brief Sets every actuator (rumble motor) of the pad to 0.
*/
// 0x83738F88
void cPadDevice::ResetActuators()
{
    for (int i = 0; i < NumActuators(); ++i)
        SetActuator(i, 0.0f);
}
