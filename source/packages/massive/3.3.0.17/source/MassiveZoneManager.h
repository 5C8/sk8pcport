// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 zone manager: one ad zone (a game level or area) with its ad objects, assets and orders.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member and
/// enumerator names and the file name are reconstructions).

#ifndef MASSIVEZONEMANAGER_H
#define MASSIVEZONEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestBuilder.h"
#include "MassiveList.h"

namespace MassiveAdClient3 {

class CMassiveAdObject;
class CMassiveAdObjectSubscriber;
class CMassiveAsset;
class CRequestImpressionUpdate;

/// Which ad objects CMassiveZoneManager::MAOClean removes from the zone (no caller in the binary uses it). Names are
/// reconstructed from the tests.
enum MAO_CLEAN_TYPE
{
    MAO_CLEAN_TYPE_FLAGGED = 0,     // objects that have subscribers (IsReferenced() == 0)
    MAO_CLEAN_TYPE_NO_ASSETS = 1,   // objects with GetAssetCount() == 0
    MAO_CLEAN_TYPE_ALL = 2,
};

/// One zone (112 bytes): the subscribers added before the zone was entered, the ad objects (CMassiveAdObject) and
/// assets (CMassiveAsset) the EnterZone response lists, its orders, and the pending impression update request. As a
/// request builder it receives the EnterZone, ExitZone and ImpressionUpdate responses; CMassiveClientCore keeps one per
/// entered zone.
class CMassiveZoneManager : public CRequestBuilder
{
public:
    CMassiveZoneManager(const char *szName);

    virtual ~CMassiveZoneManager();

    virtual void HandleResponse(CRequestObject *pRequest);

    virtual void HandleError(CRequestObject *pRequest, _MASSIVE_ENUM_REQUEST_ERROR_TYPE eError);

    // 0x834A5270
    const char *GetName()
    {
        return m_szName;
    }

    // 0x834B4AB0
    CRequestImpressionUpdate *GetImpUpdateRequest()
    {
        return m_pImpUpdateRequest;
    }

    // Not in the binary (always inlined): the dynamic ad objects' Initialize walks the pre-subscribers through this.
    CMassiveList *GetPreSubscriberList()
    {
        return &m_PreSubscriberList;
    }

    int DeleteElements();
    __MAD_INTERNAL_ERROR PreSubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber);
    __MAD_INTERNAL_ERROR PreSubscriberRemove(CMassiveAdObjectSubscriber *pSubscriber);
    CMassiveAdObject *MAOFind(const char *szName);
    CMassiveAdObject *MAOAdd(CMassiveAdObject *pMAO);
    __MAD_INTERNAL_ERROR MAORemove(const char *szName);
    CMassiveAsset *AssetFind(unsigned int uAssetID);
    CMassiveAsset *AssetAdd(CMassiveAsset *pAsset);
    int AssetRemove(CMassiveAsset *pAsset);
    int SetAssetExpired(unsigned int uAssetID);
    __MAD_INTERNAL_ERROR CreateImpUpdateRequest();
    __MAD_INTERNAL_ERROR ReportImpressions();
    int Suspend();
    int Resume();
    int Tick();
    __MAD_INTERNAL_ERROR PreSubscriberAssignToMAO(CMassiveAdObject *pMAO, const char *szName);
    int SetAssetExpiredByOrderID(unsigned int uOrderID);

private:
    __MAD_INTERNAL_ERROR MAOClean(MAO_CLEAN_TYPE eCleanType);

    CMassiveList m_PreSubscriberList;               // 0x28: CMassiveAdObjectSubscriber, not owned
    char *m_szName;                                 // 0x38
    CMassiveList m_MAOList;                         // 0x3C: CMassiveAdObject
    CMassiveList m_AssetList;                       // 0x4C: CMassiveAsset
    CMassiveList m_OrderList;                       // 0x5C: CMassiveOrder
    CRequestImpressionUpdate *m_pImpUpdateRequest;  // 0x6C
};

} // namespace MassiveAdClient3

#endif // MASSIVEZONEMANAGER_H
