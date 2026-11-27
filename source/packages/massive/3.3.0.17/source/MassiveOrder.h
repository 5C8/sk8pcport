// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 order: the campaign an asset belongs to, with its frequency cap and impression time sums.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVEORDER_H
#define MASSIVEORDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// One order of the zone (36 bytes), as the EnterZone response lists it: its ID, the frequency cap and the impression
/// time the order's assets have collected (since the current asset was shown, and over the session). The ad object
/// rotates away from an asset whose order has reached its cap.
class CMassiveOrder : public CMassiveBaseObject
{
public:
    CMassiveOrder(unsigned int uID, unsigned int uFrequencyCap);

    virtual ~CMassiveOrder();

    // 0x834A8898
    unsigned int GetID()
    {
        return m_uID;
    }

    // 0x834A9DA8
    unsigned int GetFrequencyCap()
    {
        return m_uFrequencyCap;
    }

    // 0x834A9DB0
    unsigned int GetSumCurrent()
    {
        return m_uSumCurrent;
    }

    // 0x834A9DB8
    unsigned int GetSumSession()
    {
        return m_uSumSession;
    }

    /**
     \brief Adds impression time to both sums.
     \param uTime  Time in milliseconds.
    */
    // 0x834A9DC0
    void AddSum(unsigned int uTime)
    {
        m_uSumCurrent += uTime;
        m_uSumSession += uTime;
    }

    // 0x834A9DE0
    void ResetCurrentSum()
    {
        m_uSumCurrent = 0;
    }

private:
    unsigned int m_uID;             // 0x14
    unsigned int m_uFrequencyCap;   // 0x18: impression time after which the order's assets expire (0: no cap)
    unsigned int m_uSumCurrent;     // 0x1C: since the current asset was shown
    unsigned int m_uSumSession;     // 0x20
};

} // namespace MassiveAdClient3

#endif // MASSIVEORDER_H
