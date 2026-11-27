// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 EnterZone request: tells the ad server the player entered a zone and reads back the zone's ad
/// objects, orders and assets.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef REQUESTENTERZONE_H
#define REQUESTENTERZONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestObject.h"
#include "MassiveList.h"

namespace MassiveAdClient3 {

class CMassiveAdObject;
class CMassiveAsset;
class CMassiveOrder;
class CMassiveZoneManager;

/// EnterZone request (144 bytes; request type REQUEST_TYPE_ENTER_ZONE, URL /adsrv/4/enterZone): sends the zone name,
/// the Massive player and session IDs and the bandwidth totals in a signed block. Parse reads the response's
/// inventory element blocks into ad objects (CMassiveAdObject), its order blocks into orders (CMassiveOrder) with
/// their assets (CMassiveAsset), and checks the IE and order counts the server announced; the zone manager then
/// copies the three lists out with GetMAOs, GetOrders and GetAssets.
class CRequestEnterZone : public CRequestObject
{
public:
    CRequestEnterZone();

    virtual ~CRequestEnterZone();

    // 0x834B5CF0
    virtual char *GetRequestURL()
    {
        return m_szRequestURL;
    }

    __MAD_INTERNAL_ERROR CreateRequest(CRequestBuilder *pBuilder, char *szZoneName, unsigned int uTotalSize,
                                       unsigned int uTotalTime, unsigned short uTotalItems);
    void GetAssets(CMassiveList *pAssetList);
    void GetOrders(CMassiveList *pOrderList);
    void GetMAOs(CMassiveList *pMAOList, CMassiveZoneManager *pZoneManager);

private:
    virtual int Parse();

    int WriteEnterZoneRequest(char *szZoneName, unsigned int uTotalSize, unsigned int uTotalTime,
                              unsigned short uTotalItems);
    CMassiveAdObject *ReadIEBlock();
    CMassiveAsset *ReadAssetBlock();
    CMassiveOrder *ReadOrderBlock();

    CMassiveList m_MAOList;             // 0x50: CMassiveAdObject read from the IE blocks
    unsigned short m_uIECount;          // 0x60: IE count field of the response
    CMassiveList m_AssetList;           // 0x64: CMassiveAsset read from the order blocks
    unsigned short m_uAssetCount;       // 0x74: cleared by the constructor, never used
    CMassiveList m_OrderList;           // 0x78: CMassiveOrder read from the order blocks
    unsigned short m_uOrderCount;       // 0x88: order count field of the response (not initialized)

    static char *m_szRequestURL;
};

} // namespace MassiveAdClient3

#endif // REQUESTENTERZONE_H
