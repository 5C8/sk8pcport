// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 LocateService request: asks the locate server for the ad servers, the server time and the
/// server-configured options.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef REQUESTLOCATESERVICE_H
#define REQUESTLOCATESERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestObject.h"
#include "MassiveList.h"

namespace MassiveAdClient3 {

/// LocateService request (136 bytes, request type REQUEST_TYPE_LOCATE_SERVICE, URL /adsrv/4/locateService): sends the
/// SKU; Parse reads the zone, media and impression server addresses and ports (as CAddressIndexPair and
/// CPortIndexPair lists), the server time, the auto reporting time, the heartbeat period and the server-configurable
/// option flags, which CMassiveClientCore::HandleResponse applies.
class CRequestLocateService : public CRequestObject
{
public:
    CRequestLocateService();

    // 0x834B1460
    virtual ~CRequestLocateService()
    {
    }

    // 0x834B14B0
    virtual char *GetRequestURL()
    {
        return m_szRequestURL;
    }

    // 0x834A52C0
    unsigned __int64 GetResponseServerTime()
    {
        return m_u64ServerTime;
    }

    // 0x834A52C8
    unsigned char GetResponseAutoReportingTime()
    {
        return m_u8AutoReportingTime;
    }

    // 0x834A52D0
    int WasAutoReportingTimeSent()
    {
        return m_bAutoReportingTimeSent;
    }

    // 0x834A52D8
    unsigned char GetHeartbeatPeriod()
    {
        return m_u8HeartbeatPeriod;
    }

    // 0x834A52E0
    int WasHeartbeatPeriodSent()
    {
        return m_bHeartbeatPeriodSent;
    }

    // 0x834A52E8
    unsigned short GetResponseServerConfigurableOptions()
    {
        return m_u16ServerConfigurableOptions;
    }

    void GetResponseAddressIndexPairs(CMassiveList *pList);
    void GetResponsePortIndexPairs(CMassiveList *pList);
    __MAD_INTERNAL_ERROR CreateRequest(CRequestBuilder *pBuilder, char *szSkuName, char *szSkuVersion);

private:
    void WriteLocateServiceRequest(char *szSkuName, char *szSkuVersion);

    virtual int Parse();

    CMassiveList m_AddressIndexPairs;               // 0x50: CAddressIndexPair per server index
    CMassiveList m_PortIndexPairs;                  // 0x60: CPortIndexPair per server index
    unsigned __int64 m_u64ServerTime;               // 0x70
    unsigned short m_u16ServerConfigurableOptions;  // 0x78
    unsigned char m_u8AutoReportingTime;            // 0x7A
    int m_bAutoReportingTimeSent;                   // 0x7C
    unsigned char m_u8HeartbeatPeriod;              // 0x80
    int m_bHeartbeatPeriodSent;                     // 0x84

    static char *m_szRequestURL;
};

} // namespace MassiveAdClient3

#endif // REQUESTLOCATESERVICE_H
