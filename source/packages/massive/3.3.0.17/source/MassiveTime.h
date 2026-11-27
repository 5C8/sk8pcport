// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 time: server time derived from the local clock and the offset the ad server reported.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVETIME_H
#define MASSIVETIME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// Clock of the ad client (40 bytes): the server time and the local time taken when it arrived, so that GetTime is
/// the local clock moved by their difference.
class CMassiveTime : public CMassiveBaseObject
{
public:
    // 0x834A50F8
    CMassiveTime() : CMassiveBaseObject("CMassiveTime")
    {
        m_uTimeServer = 0;
        m_uTimeClient = 0;
    }

    // 0x834A5148
    void SetTimeServer(unsigned __int64 uTime)
    {
        m_uTimeServer = uTime;
    }

    // 0x834A5150
    void SetTimeClient(unsigned __int64 uTime)
    {
        m_uTimeClient = uTime;
    }

    unsigned __int64 GetTimeLocal();

    unsigned __int64 GetTime();

private:
    unsigned __int64 m_uTimeServer;
    unsigned __int64 m_uTimeClient;
};

} // namespace MassiveAdClient3

#endif // MASSIVETIME_H
