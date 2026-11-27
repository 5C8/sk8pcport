// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 order: construction and destruction.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "MassiveOrder.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

/**
 \brief Creates an order with empty time sums.
 \param uID            Order ID.
 \param uFrequencyCap  Impression time after which the order's assets expire (0: no cap).
*/
// 0x834BC100
CMassiveOrder::CMassiveOrder(unsigned int uID, unsigned int uFrequencyCap)
    : CMassiveBaseObject("CMassiveOrder")
{
    m_uID = uID;
    m_uFrequencyCap = uFrequencyCap;
    m_uSumCurrent = 0;
    m_uSumSession = 0;
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "*ADDED ORDER: %d", uID);
}

/**
 \brief Destroys the order.
*/
// 0x834BC168
CMassiveOrder::~CMassiveOrder()
{
}

} // namespace MassiveAdClient3
