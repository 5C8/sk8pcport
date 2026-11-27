// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 zone manager: one ad zone's ad objects, assets and orders, its enter/exit zone requests and its
/// impression reports.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).
///
/// The zone state (CMassiveBaseObject::m_eState) is a __MAD_STATE whose names come from the game's PDB; the zone
/// manager uses the values in its own way: STATE_INITIALIZING (1) sends the enter zone request, STATE_MEDIA_REQUEST
/// (15) waits for its response, STATE_READY (2) ticks the ad objects, STATE_MEDIA_DOWNLOAD_COMPLETE (17, set by
/// CMassiveClientCore::ExitZone) sends the exit zone request, STATE_MEDIA_DOWNLOAD (16) waits for its response and
/// STATE_SHUTDOWN (4) removes the zone; STATE_ERROR (0) stops it.

#include <string.h>

#include "MassiveZoneManager.h"
#include "MassiveAdObject.h"
#include "MassiveAsset.h"
#include "MassiveOrder.h"
#include "MassiveListNode.h"
#include "massiveclientcore.h"
#include "MassivePlatform.h"
#include "Log.h"
#include "RequestEnterZone.h"
#include "RequestExitZone.h"
#include "RequestImpressionUpdate.h"

namespace MassiveAdClient3 {

/**
  \brief Creates the zone manager of a zone and copies its name; an invalid name or a failed copy puts the zone in
         STATE_ERROR.
  \param szName  Name of the zone.
*/
// 0x834A88A0
CMassiveZoneManager::CMassiveZoneManager(const char *szName)
    : CRequestBuilder("CMassiveZoneManager"),
      m_szName(NULL),
      m_pImpUpdateRequest(NULL)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (!IsValidString(szName))
    {
        SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME);
        SetState(STATE_ERROR);
        return;
    }

    unsigned int nameSize = strlen(szName) + 1;
    m_szName = (char *)InternalMalloc(nameSize);
    if (m_szName == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for m_pName");
        SetLastError(MAD_INTERNAL_MEMORY_ERROR);
        SetState(STATE_ERROR);
        return;
    }

    strncpy(m_szName, szName, nameSize);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "*ADDED ZONE: %s", szName);
}

/**
  \brief Deletes the zone's ad objects, assets and orders and empties the pre-subscriber list (the subscribers belong
         to the game).
  \return Always 1.
*/
// 0x834A89E0
int CMassiveZoneManager::DeleteElements()
{
    for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
    {
        delete (CMassiveAdObject *)m_MAOList.GetCurrData();
    }
    m_MAOList.RemoveAll();

    for (m_AssetList.GoToStart(); m_AssetList.GetCurr() != NULL; m_AssetList.GoToNext())
    {
        delete (CMassiveAsset *)m_AssetList.GetCurrData();
    }
    m_AssetList.RemoveAll();

    for (m_OrderList.GoToStart(); m_OrderList.GetCurr() != NULL; m_OrderList.GoToNext())
    {
        delete (CMassiveOrder *)m_OrderList.GetCurrData();
    }
    m_OrderList.RemoveAll();

    m_PreSubscriberList.RemoveAll();
    return 1;
}

/**
  \brief Keeps a subscriber added before the zone's ad objects exist; PreSubscriberAssignToMAO hands it to its ad
         object once the enter zone response has created it.
  \param pSubscriber  The subscriber.
  \return             MAD_INTERNAL_SUCCESS, MAD_INTERNAL_MAOSUB_INVALID_NAME without a subscriber.
*/
// 0x834A8B00
__MAD_INTERNAL_ERROR CMassiveZoneManager::PreSubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (pSubscriber == NULL)
    {
        return SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME);
    }

    m_PreSubscriberList.Append(new CMassiveListNode(pSubscriber));
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Removes a subscriber from the pre-subscriber list.
  \param pSubscriber  The subscriber.
  \return             MAD_INTERNAL_SUCCESS, MAD_INTERNAL_MAOSUB_INVALID_NAME without a subscriber or if it is not
                      listed.
*/
// 0x834A8BA0
__MAD_INTERNAL_ERROR CMassiveZoneManager::PreSubscriberRemove(CMassiveAdObjectSubscriber *pSubscriber)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (pSubscriber == NULL)
    {
        return SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME);
    }

    for (m_PreSubscriberList.GoToStart(); m_PreSubscriberList.GetCurr() != NULL; m_PreSubscriberList.GoToNext())
    {
        if (m_PreSubscriberList.GetCurrData() == pSubscriber)
        {
            m_PreSubscriberList.Remove(m_PreSubscriberList.GetCurr(), 1);
            return MAD_INTERNAL_SUCCESS;
        }
    }

    return MAD_INTERNAL_MAOSUB_INVALID_NAME;
}

/**
  \brief Finds an ad object of the zone by name.
  \param szName  Name of the ad object.
  \return        The ad object, NULL if the name is invalid or not found.
*/
// 0x834A8C48
CMassiveAdObject *CMassiveZoneManager::MAOFind(const char *szName)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (!IsValidString(szName))
    {
        SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME);
        return NULL;
    }

    for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
    {
        if (CompareStrings(szName, ((CMassiveAdObject *)m_MAOList.GetCurrData())->GetName()) == 0)
        {
            return (CMassiveAdObject *)m_MAOList.GetCurrData();
        }
    }

    return NULL;
}

/**
  \brief Adds an ad object to the zone unless one of the same name is listed.
  \param pMAO  The ad object.
  \return      pMAO, NULL if it is NULL or its name is already listed.
*/
// 0x834A8D00
CMassiveAdObject *CMassiveZoneManager::MAOAdd(CMassiveAdObject *pMAO)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (pMAO == NULL)
    {
        SetLastError(MAD_INTERNAL_MAO_INVALID_NAME);
        return NULL;
    }

    if (MAOFind(pMAO->GetName()) != NULL)
    {
        return NULL;
    }

    m_MAOList.Append(new CMassiveListNode(pMAO));
    return pMAO;
}

/**
  \brief Removes an ad object from the zone by name (the object is not deleted).
  \param szName  Name of the ad object.
  \return        MAD_INTERNAL_SUCCESS (also when not found), MAD_INTERNAL_ZONE_INVALID_NAME for an invalid name.
*/
// 0x834A8DB8
__MAD_INTERNAL_ERROR CMassiveZoneManager::MAORemove(const char *szName)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (!IsValidString(szName))
    {
        return SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME);
    }

    for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
    {
        if (CompareStrings(szName, ((CMassiveAdObject *)m_MAOList.GetCurrData())->GetName()) == 0)
        {
            m_MAOList.Remove(m_MAOList.GetCurr(), 1);
            return MAD_INTERNAL_SUCCESS;
        }
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Finds an asset of the zone by ID.
  \param uAssetID  ID of the asset.
  \return          The asset, NULL if not found.
*/
// 0x834A8E78
CMassiveAsset *CMassiveZoneManager::AssetFind(unsigned int uAssetID)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    for (m_AssetList.GoToStart(); m_AssetList.GetCurr() != NULL; m_AssetList.GoToNext())
    {
        if (((CMassiveAsset *)m_AssetList.GetCurrData())->GetID() == uAssetID)
        {
            return (CMassiveAsset *)m_AssetList.GetCurrData();
        }
    }

    return NULL;
}

/**
  \brief Adds an asset to the zone unless one with its ID is listed.
  \param pAsset  The asset.
  \return        NULL once added (or for a NULL asset); pAsset itself if its ID is already listed.
*/
// 0x834A8EF8
CMassiveAsset *CMassiveZoneManager::AssetAdd(CMassiveAsset *pAsset)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (pAsset == NULL)
    {
        SetLastError(MAD_INTERNAL_ASSET_INVALID_ID, "Asset: %d", 0);
    }
    else
    {
        if (AssetFind(pAsset->GetID()) != NULL)
        {
            // The message formats the ID with %s, as the binary does.
            SetLastError(MAD_INTERNAL_ASSET_EXISTS, "ID: %s", pAsset->GetID());
            return pAsset;
        }

        m_AssetList.Append(new CMassiveListNode(pAsset));
    }

    return NULL;
}

/**
  \brief Removes an asset from the zone (the asset is not deleted).
  \param pAsset  The asset.
  \return        1 if it was listed, 0 if not.
*/
// 0x834A8FD0
int CMassiveZoneManager::AssetRemove(CMassiveAsset *pAsset)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    for (m_AssetList.GoToStart(); m_AssetList.GetCurr() != NULL; m_AssetList.GoToNext())
    {
        if (m_AssetList.GetCurrData() == pAsset)
        {
            m_AssetList.Remove(m_AssetList.GetCurr(), 1);
            return 1;
        }
    }

    return 0;
}

/**
  \brief Tells every ad object of the zone that an asset has expired.
  \param uAssetID  ID of the asset.
  \return          Always 1.
*/
// 0x834A9058
int CMassiveZoneManager::SetAssetExpired(unsigned int uAssetID)
{
    for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
    {
        ((CMassiveAdObject *)m_MAOList.GetCurrData())->SetAssetExpired(uAssetID);
    }

    return 1;
}

/**
  \brief Removes ad objects from the zone (the objects are not deleted).
  \param eCleanType  Which objects: those with subscribers, those without assets, or all.
  \return            Always MAD_INTERNAL_SUCCESS.
*/
// 0x834A90B8
__MAD_INTERNAL_ERROR CMassiveZoneManager::MAOClean(MAO_CLEAN_TYPE eCleanType)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
    {
        switch (eCleanType)
        {
        case MAO_CLEAN_TYPE_FLAGGED:
            if (!((CMassiveAdObject *)m_MAOList.GetCurrData())->IsReferenced())
            {
                m_MAOList.Remove(m_MAOList.GetCurr(), 1);
            }
            break;

        case MAO_CLEAN_TYPE_NO_ASSETS:
            if (((CMassiveAdObject *)m_MAOList.GetCurrData())->GetAssetCount() == 0)
            {
                m_MAOList.Remove(m_MAOList.GetCurr(), 1);
            }
            break;

        case MAO_CLEAN_TYPE_ALL:
            m_MAOList.RemoveAll();
            return MAD_INTERNAL_SUCCESS;
        }
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Creates the impression update request the assets and ad objects write their impressions into, unless one
         is pending or the client is shutting down.
  \return MAD_INTERNAL_SUCCESS, MAD_INTERNAL_MEMORY_ERROR (zone in STATE_ERROR) or
          MAD_INTERNAL_ZONE_FAILED_IMPUPDATE_REQUEST_CREATION.
*/
// 0x834A9178
__MAD_INTERNAL_ERROR CMassiveZoneManager::CreateImpUpdateRequest()
{
    if (m_pImpUpdateRequest == NULL)
    {
        if (CMassiveClientCore::Instance()->IsState(STATE_SHUTDOWN))
        {
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName,
                      "Shutting Down Client, no Need to Allocate CRequestImpressionUpdate");
            return MAD_INTERNAL_ZONE_FAILED_IMPUPDATE_REQUEST_CREATION;
        }

        m_pImpUpdateRequest = new CRequestImpressionUpdate;
        if (m_pImpUpdateRequest == NULL)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for CRequestImpressionUpdate");
            SetState(STATE_ERROR);
            return SetLastError(MAD_INTERNAL_MEMORY_ERROR);
        }

        if (m_pImpUpdateRequest->CreateRequest(this) != MAD_INTERNAL_SUCCESS)
        {
            delete m_pImpUpdateRequest;
            m_pImpUpdateRequest = NULL;
            return SetLastError(MAD_INTERNAL_ZONE_FAILED_IMPUPDATE_REQUEST_CREATION);
        }
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Sends the zone's impressions: the assets and ad objects write them into the impression update request,
         which is finished and submitted; a new request is created for the next report.
  \return MAD_INTERNAL_SUCCESS, or CreateImpUpdateRequest's error when no request could be created.
*/
// 0x834A9280
__MAD_INTERNAL_ERROR CMassiveZoneManager::ReportImpressions()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (m_pImpUpdateRequest == NULL)
    {
        __MAD_INTERNAL_ERROR eError = CreateImpUpdateRequest();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return eError;
        }
    }

    for (m_AssetList.GoToStart(); m_AssetList.GetCurr() != NULL; m_AssetList.GoToNext())
    {
        ((CMassiveAsset *)m_AssetList.GetCurrData())->ReportImpressions();
    }

    for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
    {
        ((CMassiveAdObject *)m_MAOList.GetCurrData())->ReportImpressions();
    }

    m_pImpUpdateRequest->Finish();
    m_pImpUpdateRequest->Submit();

    // The request manager owns the submitted request now.
    m_pImpUpdateRequest = NULL;
    CreateImpUpdateRequest();
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Suspends the zone's pending requests, ad objects and assets.
  \return Always 1.
*/
// 0x834A9378
int CMassiveZoneManager::Suspend()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    CRequestBuilder::Suspend();

    for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
    {
        ((CMassiveAdObject *)m_MAOList.GetCurrData())->Suspend();
    }

    for (m_AssetList.GoToStart(); m_AssetList.GetCurr() != NULL; m_AssetList.GoToNext())
    {
        ((CMassiveAsset *)m_AssetList.GetCurrData())->Suspend();
    }

    return 1;
}

/**
  \brief Resumes the zone's pending requests, ad objects and assets.
  \return Always 1.
*/
// 0x834A9440
int CMassiveZoneManager::Resume()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    CRequestBuilder::Resume();

    for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
    {
        ((CMassiveAdObject *)m_MAOList.GetCurrData())->Resume();
    }

    for (m_AssetList.GoToStart(); m_AssetList.GetCurr() != NULL; m_AssetList.GoToNext())
    {
        ((CMassiveAsset *)m_AssetList.GetCurrData())->Resume();
    }

    return 1;
}

/**
  \brief Runs the zone's state machine (see the file comment): sends the enter or exit zone request, or ticks the ad
         objects of an entered zone. Does nothing without a session.
  \return 1, 0 without a session, in STATE_ERROR or when a request failed (the zone is then in STATE_ERROR).
*/
// 0x834A9508
int CMassiveZoneManager::Tick()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (CRequestObject::GetMassiveSessionID() == 0 || IsState(STATE_ERROR))
    {
        return 0;
    }

    ClearLastError();

    switch (GetState())
    {
    case STATE_INITIALIZING:
    {
        CRequestEnterZone *pEnterZone = new CRequestEnterZone;
        if (pEnterZone == NULL)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for CRequestEnterZone");
            SetLastError(MAD_INTERNAL_MEMORY_ERROR);
            SetState(STATE_ERROR);
            return 0;
        }

        CMassiveClientCore *pCore = CMassiveClientCore::Instance();
        if (pCore == NULL)
        {
            SetLastError(MAD_INTERNAL_CORE_NOT_INITIALIZED);
            return 0;
        }

        // The request carries the download statistics of the client.
        __MAD_INTERNAL_ERROR eError = pEnterZone->CreateRequest(this, m_szName, pCore->m_Benchmark.m_uTotalSize,
                                                                pCore->m_Benchmark.m_uTotalTime,
                                                                (unsigned short)pCore->m_Benchmark.m_uCount);
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Failed to Create Request for Enter Zone: %d", eError);
            SetState(STATE_ERROR);
            return 0;
        }

        eError = pEnterZone->Submit();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            SetLastError(eError, "Failed to Submit Request for Enter Zone: %d", eError);
            SetState(STATE_ERROR);
            return 0;
        }

        SetState(STATE_MEDIA_REQUEST);
        pCore->SetState(STATE_MEDIA_REQUEST);
        return 1;
    }

    case STATE_READY:
        for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
        {
            ((CMassiveAdObject *)m_MAOList.GetCurrData())->Tick();
        }
        break;

    case STATE_MEDIA_DOWNLOAD_COMPLETE:
    {
        CRequestExitZone *pExitZone = new CRequestExitZone;
        if (pExitZone == NULL)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for CRequestExitZone");
            SetLastError(MAD_INTERNAL_MEMORY_ERROR);
            SetState(STATE_ERROR);
            return 0;
        }

        CMassiveClientCore *pCore = CMassiveClientCore::Instance();
        if (pExitZone->CreateRequest(this, m_szName, pCore->m_Benchmark.m_uTotalSize, pCore->m_Benchmark.m_uTotalTime,
                                     (unsigned short)pCore->m_Benchmark.m_uCount) != MAD_INTERNAL_SUCCESS)
        {
            SetLastError(MAD_INTERNAL_ZONE_FAILED_EXITZONE, "Failed to Create Request to Exit Zone");
            SetState(STATE_ERROR);
            return 0;
        }

        // The zone's objects go now; the response only removes the zone.
        DeleteElements();

        if (pExitZone->Submit() != MAD_INTERNAL_SUCCESS)
        {
            SetLastError(MAD_INTERNAL_ZONE_FAILED_EXITZONE, "Failed to Submit Request to Exit Zone");
            SetState(STATE_ERROR);
            return 0;
        }

        SetState(STATE_MEDIA_DOWNLOAD);
        break;
    }
    }

    return 1;
}

/**
  \brief Handles a failed request of the zone: records the error (a failed enter zone puts the zone in STATE_ERROR)
         and drops the request.
  \param pRequest  The request.
  \param eError    Why it failed (not used).
*/
// 0x834A9760
void CMassiveZoneManager::HandleError(CRequestObject *pRequest, _MASSIVE_ENUM_REQUEST_ERROR_TYPE eError)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (pRequest->GetRequestType() == REQUEST_TYPE_ENTER_ZONE)
    {
        SetLastError(MAD_INTERNAL_ZONE_FAILED_ENTERZONE, "Enter Zone Failed: %s", m_szName);
        SetState(STATE_ERROR);
    }
    else if (pRequest->GetRequestType() == REQUEST_TYPE_EXIT_ZONE)
    {
        SetLastError(MAD_INTERNAL_ZONE_FAILED_EXITZONE, "Exit Zone Failed: %s", m_szName);
    }
    else if (pRequest->GetRequestType() == REQUEST_TYPE_IMPRESSION_UPDATE)
    {
        SetLastError(MAD_INTERNAL_MAO_FAILED_IMPRESSION_REPORT, "Impression Updated failed for Zone: %s", m_szName);
    }

    RemoveFromRequestCollection(pRequest);
}

/**
  \brief Handles a completed request of the zone. EnterZone: takes over the ad objects, orders and assets of the
         response (behind an empty first asset), creates the impression update request and makes the zone ready.
         ExitZone: the zone is removed from the client. The request is dropped.
  \param pRequest  The request.
*/
// 0x834A9828
void CMassiveZoneManager::HandleResponse(CRequestObject *pRequest)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (pRequest->GetRequestType() == REQUEST_TYPE_ENTER_ZONE)
    {
        CRequestEnterZone *pEnterZone = (CRequestEnterZone *)pRequest;
        pEnterZone->GetMAOs(&m_MAOList, this);
        pEnterZone->GetOrders(&m_OrderList);

        // An empty asset (ID 0) first, then the response's assets.
        CMassiveAsset *pEmptyAsset = new CMassiveAsset(0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0.0f, NULL, NULL);
        m_AssetList.Append(new CMassiveListNode(pEmptyAsset));
        pEnterZone->GetAssets(&m_AssetList);
        CreateImpUpdateRequest();
        SetState(STATE_READY);

        if (CMassiveClientCore::Instance()->IsState(STATE_EXITZONE) ||
            CMassiveClientCore::Instance()->IsState(STATE_MEDIA_REQUEST))
        {
            CMassiveClientCore::Instance()->SetState(STATE_EXITZONE_REQUEST);
        }
    }
    else if (pRequest->GetRequestType() == REQUEST_TYPE_EXIT_ZONE)
    {
        SetState(STATE_SHUTDOWN);
    }
    else if (pRequest->GetRequestType() == REQUEST_TYPE_IMPRESSION_UPDATE)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Impression Update received successfully");
    }

    RemoveFromRequestCollection(pRequest);

    if (IsState(STATE_SHUTDOWN))
    {
        // Deletes this zone manager.
        CMassiveClientCore::Instance()->ZoneManagerRemove(this);
    }
}

/**
  \brief Deletes the zone's ad objects, assets and orders and its name. A pending impression update request is
         left to the request manager.
*/
// 0x834A99B8
CMassiveZoneManager::~CMassiveZoneManager()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "*REMOVED ZONE: %s", m_szName);

    DeleteElements();

    if (m_szName != NULL)
    {
        InternalFree(m_szName);
        m_szName = NULL;
    }

    m_pImpUpdateRequest = NULL;
}

/**
  \brief Hands an ad object the pre-subscribers that wait for it (by name) and removes them from the
         pre-subscriber list.
  \param pMAO    The ad object.
  \param szName  Its name.
  \return        MAD_INTERNAL_SUCCESS, MAD_INTERNAL_ZONE_INVALID_NAME or MAD_INTERNAL_MAO_INVALID_NAME.
*/
// 0x834A9A80
__MAD_INTERNAL_ERROR CMassiveZoneManager::PreSubscriberAssignToMAO(CMassiveAdObject *pMAO, const char *szName)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (!IsValidString(szName))
    {
        return SetLastError(MAD_INTERNAL_ZONE_INVALID_NAME);
    }

    if (pMAO == NULL)
    {
        return SetLastError(MAD_INTERNAL_MAO_INVALID_NAME, "MAO is not valid");
    }

    m_PreSubscriberList.GoToStart();
    while (m_PreSubscriberList.GetCurr() != NULL)
    {
        if (CompareStrings(szName, ((CMassiveAdObjectSubscriber *)m_PreSubscriberList.GetCurrData())->GetName()) == 0)
        {
            CMassiveAdObjectSubscriber *pSubscriber = (CMassiveAdObjectSubscriber *)m_PreSubscriberList.GetCurrData();
            pMAO->SubscriberAdd(pSubscriber);
            PreSubscriberRemove((CMassiveAdObjectSubscriber *)m_PreSubscriberList.GetCurrData());

            // Removing moved the cursor: start over.
            m_PreSubscriberList.GoToStart();
        }
        else
        {
            m_PreSubscriberList.GoToNext();
        }
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Expires, on every ad object of the zone, the assets of an expired order.
  \param uOrderID  ID of the order.
  \return          Always 1.
*/
// 0x834A9B80
int CMassiveZoneManager::SetAssetExpiredByOrderID(unsigned int uOrderID)
{
    for (m_AssetList.GoToStart(); m_AssetList.GetCurr() != NULL; m_AssetList.GoToNext())
    {
        CMassiveAsset *pAsset = (CMassiveAsset *)m_AssetList.GetCurrData();

        // The empty first asset (ID 0) has no order.
        if (pAsset != NULL && pAsset->GetID() != 0 && pAsset->GetOrder()->GetID() == uOrderID)
        {
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Order Expired: %d.  Expiring Asset: %d Crex: %d on All MAOs.",
                      uOrderID, pAsset->GetID(), pAsset->GetCrexID());
            SetAssetExpired(pAsset->GetID());
        }
    }

    return 1;
}

} // namespace MassiveAdClient3
