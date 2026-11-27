// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock Voip private functions for Xbox: a microsecond timer and the memory group the Voip
/// modules allocate from.

#include <xtl.h>

#include "voippriv.h"

/*** Variables ********************************************************************************/

//! voip memgroup
static int _Voip_iMemGroup = 'dflt';

/*** Public Functions *************************************************************************/

/**
  \brief Get the current time in microseconds from the performance counter.
  \return  The performance counter converted to microseconds (low 32 bits).
*/
// 0x83A7B9B0
unsigned int VoipTimer(void)
{
    static LARGE_INTEGER TicksPerSecond;
    static double fTicksPerMicrosecond;
    LARGE_INTEGER Time;

    // query the counter frequency on the first call
    if (TicksPerSecond.QuadPart == 0)
    {
        QueryPerformanceFrequency(&TicksPerSecond);
        fTicksPerMicrosecond = (double)TicksPerSecond.QuadPart * 0.000001;
    }

    QueryPerformanceCounter(&Time);
    return((unsigned int)((double)Time.QuadPart / fTicksPerMicrosecond));
}

/**
  \brief Get the Voip memory group.
  \return  The memory group id.
*/
// 0x83A7BA98
int VoipMemGroupQuery(void)
{
    return(_Voip_iMemGroup);
}

/**
  \brief Set the Voip memory group.
  \param iMemGroup  The memory group id to set.
*/
// 0x83A7BAC8
void VoipMemGroupSet(int iMemGroup)
{
    _Voip_iMemGroup = iMemGroup;
}
