// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 time: local and server-adjusted clock readings.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "MassiveTime.h"
#include "MassiveSystem.h"
#include "MassivePlatform.h"

namespace MassiveAdClient3 {

/**
 \brief Reads the local clock.
 \return  CMassiveSystem::GetSystemTime (the tick count).
*/
// 0x834B0E00
unsigned __int64 CMassiveTime::GetTimeLocal()
{
    return CMassiveSystem::Instance()->GetSystemTime();
}

/**
 \brief Reads the server clock: the local clock moved by the offset between the last server time and the local time
        it was received at.
 \return  The estimated server time.
*/
// 0x834B0E28
unsigned __int64 CMassiveTime::GetTime()
{
    return GetTimeLocal() + (m_uTimeServer - m_uTimeClient);
}

} // namespace MassiveAdClient3
