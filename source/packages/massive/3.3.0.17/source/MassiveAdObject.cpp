// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 ad object: asset list and rotation, media download state machine, subscribers, impression and
/// interaction records, and the impression tests of the texture, audio, video and model kinds.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <math.h>
#include <string.h>

#include "MassiveAdObject.h"
#include "MassiveAsset.h"
#include "MassiveOrder.h"
#include "MassiveRecord.h"
#include "MassiveZoneManager.h"
#include "massiveclientcore.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

enum
{
    // CMassiveClientCore::IsFlagSetInternal bits (the server configuration options; see MassiveClientCore.cpp).
    kFlagServerNoMediaDownload = 0x0002,
    kFlagTickTooLate = 0x0400,

    kDefaultAssetID = 0,                // the zone's default asset ("Crex 0"), reported while no asset is shown
    kMaxInteractionType = 0x80,         // interaction types InteractionAdd accepts: 1 to 128
    kMaxRecordSamples = 40000           // a record whose sample counts pass this is replaced by a new one
};

// Reference diagonal of the screen ratio: 1280 / diagonal scales impression sizes to a 1280-pixel diagonal.
static const float kReferenceScreenDiagonal = 1280.0f;

// Valid ranges of _MAD_Impression::fAngle per __MAD_REPORT_ANGLE unit.
static const float kMaxAngleRadians = 6.28318f;
static const float kMaxAngleDegrees = 360.0f;
static const float kDegreesToRadians = 0.017453292f;

// An impression at a dot product up to this counts (a little over 1 for rounding).
static const float kMaxImpressionDotProduct = 1.001f;

// Falloff values within this of 0 count as 0 (audio impressions).
static const float kFalloffEpsilon = 1e-6f;

// The subscriber at the subscriber list's cursor. The binary calls GetCurrData for every use.
#define CURRENT_SUBSCRIBER() ((CMassiveAdObjectSubscriber *)m_SubscriberList.GetCurrData())

float CMassiveAdObject::m_fScreenRatio = 0.0f;
unsigned short CMassiveAdObject::m_sScreenWidth = 0;

/**
 \brief Creates an ad object without assets or subscribers.
 \param szName         Inventory element name (copied).
 \param uInvElementID  Inventory element ID.
 \param eRotationType  How the element rotates through its assets.
 \param pZoneManager   Owning zone (NULL: the current zone).
*/
// 0x834A9DF0
CMassiveAdObject::CMassiveAdObject(const char *szName, unsigned int uInvElementID, __MAO_ROTATION_TYPE eRotationType,
                                   CMassiveZoneManager *pZoneManager)
    : CMassiveBaseObject("CMassiveAdObject"),
      m_pName(0),
      m_pZoneManager(pZoneManager),
      m_pCurrentAsset(0),
      m_pDownloadAsset(0),
      m_pMaster(0),
      m_eRotationType(eRotationType),
      m_eViewState(VIEW_STATE_INVALID),
      m_pCurrentRecord(0),
      m_bSuspended(false),
      m_bMediaDownloaded(false),
      m_uInvElementID(uInvElementID),
      m_usActiveAssetCount(0)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (!IsValidString(szName))
    {
        SetLastError(MAD_INTERNAL_MAO_INVALID_NAME);
    }
    else
    {
        unsigned int uLength = strlen(szName) + 1;
        m_pName = (char *)InternalMalloc(uLength);
        if (m_pName)
        {
            strncpy(m_pName, szName, uLength);
            if (!pZoneManager)
            {
                m_pZoneManager = CMassiveClientCore::Instance()->GetCurrentZone();
            }

            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "*ADDED MAO: %s", szName);
        }
        else
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed in Asset() for m_pName");
            SetState(STATE_ERROR);
        }
    }
}

/**
 \brief Destroys the ad object: frees the name and the asset IDs and detaches the subscribers.
*/
// 0x834A9F58
CMassiveAdObject::~CMassiveAdObject()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "*REMOVED MAO: %s", m_pName);

    if (m_pName)
    {
        InternalFree(m_pName);
        m_pName = 0;
    }

    m_AssetIDList.GoToStart();
    while (m_AssetIDList.GetCurr())
    {
        InternalFree(m_AssetIDList.GetCurrData());
        m_AssetIDList.GoToNext();
    }
    m_AssetIDList.RemoveAll();

    m_SubscriberList.GoToStart();
    while (m_SubscriberList.GetCurr())
    {
        CURRENT_SUBSCRIBER()->MAODestroyed();
        m_SubscriberList.GoToNext();
    }
    m_SubscriberList.RemoveAll();
}

/**
 \brief Hands an ad object the subscribers the current zone collected for its name before it existed.
 \param pMAO  The ad object (this, or a dynamic ad object's slave).
*/
// 0x834AA060
void CMassiveAdObject::BaseFindPreSubscribers(CMassiveAdObject *pMAO)
{
    if (CMassiveClientCore::Instance()->GetCurrentZone())
    {
        CMassiveZoneManager *pZoneManager = CMassiveClientCore::Instance()->GetCurrentZone();
        pZoneManager->PreSubscriberAssignToMAO(pMAO, m_pName);
    }
}

/**
 \brief Frees the current asset's media buffer, unless other ad objects still reference it.
*/
// 0x834AA0B8
void CMassiveAdObject::ClearMediaBuffer()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_pCurrentAsset)
    {
        m_pCurrentAsset->ClearMediaBuffer(0);
    }
}

/**
 \brief Media type of the current asset.
 \return The __MAD_MEDIATYPE, 0 without a current asset.
*/
// 0x834AA110
unsigned int CMassiveAdObject::GetAssetType()
{
    unsigned int uAssetType = 0;
    if (m_pCurrentAsset)
    {
        uAssetType = m_pCurrentAsset->GetAssetType();
    }

    return uAssetType;
}

/**
 \brief Removes an asset from the element's rotation and drops the element's reference to it.
 \param uAssetID  The asset.
 \return          1 if the asset was listed, else 0.
*/
// 0x834AA128
int CMassiveAdObject::AssetIDRemove(unsigned int uAssetID)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!uAssetID)
    {
        SetLastError(MAD_INTERNAL_ASSET_INVALID_ID);
        return 0;
    }

    m_AssetIDList.GoToStart();
    while (m_AssetIDList.GetCurr())
    {
        if (*(unsigned int *)m_AssetIDList.GetCurrData() == uAssetID)
        {
            InternalFree(m_AssetIDList.GetCurrData());
            m_AssetIDList.Remove(m_AssetIDList.GetCurr(), 1);

            CMassiveAsset *pAsset = m_pZoneManager->AssetFind(uAssetID);
            if (pAsset)
            {
                pAsset->ReferenceRemove();
            }
            return 1;
        }

        m_AssetIDList.GoToNext();
    }

    return 0;
}

/**
 \brief Adds an asset to the end of the element's rotation.
 \param uAssetID  The asset.
 \return          1 on success, 0 for asset ID 0 or when the allocation fails.
*/
// 0x834AA220
int CMassiveAdObject::AssetIDAdd(unsigned int uAssetID)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!uAssetID)
    {
        SetLastError(MAD_INTERNAL_ASSET_INVALID_ID);
        return 0;
    }

    unsigned int *pAssetID = (unsigned int *)InternalMalloc(sizeof(unsigned int));
    if (!pAssetID)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed in AssetIDAdd");
        return 0;
    }

    *pAssetID = uAssetID;
    m_AssetIDList.Append(new CMassiveListNode(pAssetID));
    return 1;
}

/**
 \brief Picks the asset to download next: the one after the downloading (or else the current) asset among the
        first m_usActiveAssetCount listed, wrapping to the first.
 \return The asset ID, 0 if the element has no assets.
*/
// 0x834AA2E8
unsigned int CMassiveAdObject::GetNextAssetID()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_AssetIDList.IsEmpty())
    {
        SetLastError(MAD_INTERNAL_MAO_INVALID_ASSET, "No Assets for MAO: %s", m_pName);
        SetState(STATE_ERROR);
        return 0;
    }

    unsigned short usCount = 1;
    unsigned int uNextAssetID = 0;
    CMassiveAsset *pAsset = m_pDownloadAsset ? m_pDownloadAsset : m_pCurrentAsset;
    unsigned int uCurrentAssetID = pAsset ? pAsset->GetID() : 0;

    m_AssetIDList.GoToStart();
    if (m_pCurrentAsset || m_pDownloadAsset)
    {
        while (m_AssetIDList.GetCurr())
        {
            if (usCount++ >= m_usActiveAssetCount)
            {
                break;
            }

            if (*(unsigned int *)m_AssetIDList.GetCurrData() == uCurrentAssetID)
            {
                if (m_AssetIDList.GetCurr()->GetNext())
                {
                    m_AssetIDList.GoToNext();
                }
                else
                {
                    m_AssetIDList.GoToStart();
                }

                uNextAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
                break;
            }

            m_AssetIDList.GoToNext();
        }

        // The current asset is not among the active ones: start over with the first.
        if (!uNextAssetID && !m_AssetIDList.IsEmpty())
        {
            m_AssetIDList.GoToStart();
            uNextAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
        }
    }
    else if (!m_AssetIDList.IsEmpty())
    {
        uNextAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "MAO: %s -> Next AssetID: %d", m_pName, uNextAssetID);
    return uNextAssetID;
}

/**
 \brief STATE_INITIALIZING: finds the default asset's record and starts the media request once the element has a
        subscriber (or media is downloaded immediately).
 \return MAD_INTERNAL_SUCCESS.
*/
// 0x834AA468
__MAD_INTERNAL_ERROR CMassiveAdObject::StateInit()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!m_pCurrentRecord && m_pZoneManager)
    {
        CMassiveAsset *pDefaultAsset = m_pZoneManager->AssetFind(kDefaultAssetID);
        if (pDefaultAsset)
        {
            m_pCurrentRecord = pDefaultAsset->RecordFind(m_uInvElementID);
        }
    }

    if ((CMassiveClientCore::Instance()->IsFlagSet(MAD_DOWNLOAD_MEDIA_IMMEDIATE) || m_SubscriberList.GetSize() > 0)
        && !m_pCurrentAsset && !m_pDownloadAsset)
    {
        SetState(MASSIVE_STATE_MEDIA_REQUEST);
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief MASSIVE_STATE_MEDIA_DOWNLOAD: waits for the downloading asset; on a failed download a static element stops,
        others rotate to the next asset.
 \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAO_INVALID_ASSET without a downloading asset.
*/
// 0x834AA528
__MAD_INTERNAL_ERROR CMassiveAdObject::StateDownload()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_pDownloadAsset)
    {
        switch (m_pDownloadAsset->GetState())
        {
        case MASSIVE_STATE_MEDIA_DOWNLOAD:
            break;

        case MASSIVE_STATE_MEDIA_DOWNLOAD_COMPLETE:
            SetState(MASSIVE_STATE_MEDIA_DOWNLOAD_COMPLETE);
            break;

        case MASSIVE_STATE_MEDIA_ERROR:
            if (m_eRotationType == MAO_ROTATION_TYPE_STATIC)
            {
                SetLastError(MAD_INTERNAL_MAO_FAILED_ASSET_DOWNLOAD);
                m_pDownloadAsset = 0;
                SetState(MASSIVE_STATE_MEDIA_ERROR);
            }
            else
            {
                SetLastError(MAD_INTERNAL_MAO_FAILED_ASSET_DOWNLOAD);
                SetState(MASSIVE_STATE_ROTATE_ASSET);
            }
            break;

        default:
            // The binary logs the asset's media size here, not its state.
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Generic StateDownload Error. State: %d",
                      m_pDownloadAsset->GetSize());
            break;
        }

        return MAD_INTERNAL_SUCCESS;
    }

    SetState(STATE_INITIALIZING);
    return SetLastError(MAD_INTERNAL_MAO_INVALID_ASSET, "Invalid Download Asset");
}

/**
 \brief MASSIVE_STATE_MEDIA_CLEAR_BUFFER: frees the media buffer once the subscribers have their copy.
 \return MAD_INTERNAL_SUCCESS.
*/
// 0x834AA618
__MAD_INTERNAL_ERROR CMassiveAdObject::StateClearBuffer()
{
    ClearMediaBuffer();
    SetState(STATE_READY);
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Points m_pCurrentRecord at this element's record of the current asset, or of the default asset.
 \param bDefaultAsset  Nonzero to use the default asset even when there is a current one.
 \return               1 if a record was set, 0 if there is no asset to take it from.
*/
// 0x834AA650
int CMassiveAdObject::SetCurrentRecord(int bDefaultAsset)
{
    CMassiveAsset *pAsset = m_pCurrentAsset;
    if (!pAsset || bDefaultAsset || !m_SubscriberList.GetSize())
    {
        pAsset = m_pZoneManager->AssetFind(kDefaultAssetID);
    }

    if (pAsset)
    {
        m_pCurrentRecord = pAsset->RecordFind(m_uInvElementID);
        return 1;
    }

    return 0;
}

/**
 \brief STATE_READY: the media is shown; nothing to do.
 \return MAD_INTERNAL_SUCCESS.
*/
// 0x834AA6C8
__MAD_INTERNAL_ERROR CMassiveAdObject::StateReady()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief MASSIVE_STATE_ROTATE_ASSET: requests the next asset's media if there is another asset to rotate to.
 \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAO_FAILED_ROTATE (back to STATE_READY).
*/
// 0x834AA708
__MAD_INTERNAL_ERROR CMassiveAdObject::StateRotate()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    __MAD_STATE eNextState;
    __MAD_INTERNAL_ERROR eResult;
    if (m_eRotationType != MAO_ROTATION_TYPE_STATIC && m_AssetIDList.GetSize() >= 2)
    {
        eNextState = MASSIVE_STATE_MEDIA_REQUEST;
        eResult = MAD_INTERNAL_SUCCESS;
    }
    else
    {
        // A single asset that is not the shown one can still be rotated to.
        m_AssetIDList.GoToStart();
        if (m_AssetIDList.GetCurr() && m_pCurrentAsset
            && m_pCurrentAsset->GetID() != *(unsigned int *)m_AssetIDList.GetCurrData())
        {
            eNextState = MASSIVE_STATE_MEDIA_REQUEST;
            eResult = MAD_INTERNAL_SUCCESS;
        }
        else
        {
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Rotate failed for MAO: %s Type: %d Assets: %d", m_pName,
                      m_eRotationType, m_AssetIDList.GetSize());
            eNextState = STATE_READY;
            eResult = MAD_INTERNAL_MAO_FAILED_ROTATE;
        }
    }

    SetState(eNextState);
    return eResult;
}

/**
 \brief STATE_ERROR and MASSIVE_STATE_MEDIA_ERROR: the element stays idle.
*/
// 0x834AA7E8
void CMassiveAdObject::StateError()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
}

/**
 \brief Creative ID of the current asset.
 \return The ID, 0 without a current asset.
*/
// 0x834AA808
unsigned int CMassiveAdObject::GetCrexID()
{
    return m_pCurrentAsset ? m_pCurrentAsset->GetCrexID() : 0;
}

/**
 \brief Media URL of the current asset.
 \return The URL, NULL without a current asset.
*/
// 0x834AA828
const char *CMassiveAdObject::GetCrexFileName()
{
    return m_pCurrentAsset ? m_pCurrentAsset->GetURL() : 0;
}

/**
 \brief Tells whether the element is in a state where the frequency cap may expire its asset.
 \return 1 in STATE_READY and the download, download complete and clear buffer states, else 0.
*/
// 0x834AA848
int CMassiveAdObject::IsStateValidForFreqCapTest()
{
    if (IsState(STATE_READY) || IsState(MASSIVE_STATE_MEDIA_DOWNLOAD) || IsState(MASSIVE_STATE_MEDIA_DOWNLOAD_COMPLETE)
        || IsState(MASSIVE_STATE_MEDIA_CLEAR_BUFFER))
    {
        return 1;
    }

    return 0;
}

/**
 \brief Decides whether the element rotates to another asset: when the current asset's minimum impression time is
        reached, or when its order reaches the frequency cap (which expires the order's assets in the zone and in
        the master of a slave).
 \return 1 if the element moved to MASSIVE_STATE_ROTATE_ASSET, else 0.
*/
// 0x834AA878
int CMassiveAdObject::CheckRotation()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_eRotationType == MAO_ROTATION_TYPE_STATIC || !m_pCurrentAsset)
    {
        return 0;
    }

    // Nothing to rotate away from before the asset was an impression once.
    if (!m_pCurrentRecord || !m_pCurrentRecord->m_ImpressionRecord.m_usTransitions)
    {
        return 0;
    }

    int bRotate = 0;
    CMassiveOrder *pOrder = m_pCurrentAsset->GetOrder();
    if (IsState(STATE_READY) && m_AssetIDList.GetSize() > 1
        && pOrder->GetSumCurrent() > m_pCurrentAsset->GetTimeRotateDuration())
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Rotate: Minimum Time Reached for Mao: %s IE: %d Crex: %d", m_pName,
                  m_uInvElementID, m_pCurrentAsset->GetCrexID());
        bRotate = 1;
    }

    if (IsStateValidForFreqCapTest()
        && (m_AssetIDList.GetSize() > 1 || m_eRotationType == MAO_ROTATION_TYPE_DYNAMIC)
        && pOrder && pOrder->GetFrequencyCap() && pOrder->GetSumSession() > pOrder->GetFrequencyCap())
    {
        CLog::Log(LOG_LEVEL_IMPRESSION, m_szModuleName, "Rotate: Frequency Cap Reached for Crex: %d", GetCrexID());
        m_pZoneManager->SetAssetExpiredByOrderID(pOrder->GetID());
        if (m_pMaster && m_pMaster->SetAssetExpired(m_pCurrentAsset->GetID()))
        {
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Rotate: Frequency Cap Reached for Mao: %s IE: %d Crex: %d",
                      m_pName, m_uInvElementID, GetCrexID());
        }

        if (IsState(STATE_READY))
        {
            bRotate = 1;
        }
    }

    if (bRotate)
    {
        SetState(MASSIVE_STATE_ROTATE_ASSET);
    }

    return bRotate;
}

/**
 \brief Removes an expired asset from the rotation, unless it is the element's only or current asset.
 \param uAssetID  The asset.
 \return          1 if it was removed, else 0.
*/
// 0x834AAA50
int CMassiveAdObject::SetAssetExpired(unsigned int uAssetID)
{
    unsigned short usCount = 0;
    if (m_AssetIDList.GetSize() == 1)
    {
        CLog::Log(LOG_LEVEL_IMPRESSION, m_szModuleName, "%s - FAILED: Only Asset for MAO, NOT removing", m_pName);
        return 0;
    }

    m_AssetIDList.GoToStart();
    while (m_AssetIDList.GetCurr())
    {
        if (usCount++ >= m_usActiveAssetCount)
        {
            return 0;
        }

        if ((m_pCurrentAsset ? m_pCurrentAsset->GetID() : 0) == uAssetID)
        {
            CLog::Log(LOG_LEVEL_IMPRESSION, m_szModuleName, "Current Asset, Dont remove");
            return 0;
        }

        if (*(unsigned int *)m_AssetIDList.GetCurrData() == uAssetID)
        {
            AssetIDRemove(uAssetID);
            CLog::Log(LOG_LEVEL_IMPRESSION, m_szModuleName, "%s - Asset Expired: %d Inv ID: %d", m_pName, uAssetID,
                      m_uInvElementID);
            return 1;
        }

        m_AssetIDList.GoToNext();
    }

    return 0;
}

/**
 \brief Changes the view state and selects the statistics of the current record that collect it.
 \param eViewState  VIEW_STATE_VIEW, VIEW_STATE_IMPRESSION, or another state for none (off screen).
 \return            MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAO_NO_CURRENT_VIEW_RECORD without a record or for a
                    state without statistics.
*/
// 0x834AAB58
__MAD_INTERNAL_ERROR CMassiveAdObject::ChangeViewState(__MAD_VIEW_STATE eViewState)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!m_pCurrentRecord)
    {
        SetState(STATE_ERROR);
        return SetLastError(MAD_INTERNAL_MAO_NO_CURRENT_VIEW_RECORD, "No Impression Record for mao: %s", m_pName);
    }

    m_eViewState = eViewState;
    switch (eViewState)
    {
    case VIEW_STATE_VIEW:
        m_pCurrentRecord->m_pCurrentImpression = &m_pCurrentRecord->m_ViewRecord;
        break;

    case VIEW_STATE_IMPRESSION:
        m_pCurrentRecord->m_pCurrentImpression = &m_pCurrentRecord->m_ImpressionRecord;
        break;

    default:
        m_pCurrentRecord->m_pCurrentImpression = 0;
        return MAD_INTERNAL_MAO_NO_CURRENT_VIEW_RECORD;
    }

    ++m_pCurrentRecord->m_pCurrentImpression->m_usTransitions;
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Scale from the game's screen to the 1280-pixel reference diagonal, cached per screen width.
 \param usScreenWidth   Screen width in pixels.
 \param usScreenHeight  Screen height in pixels (the cache does not check it).
 \return                The ratio, 0 for an invalid screen size.
*/
// 0x834AAC28
float CMassiveAdObject::GetScreenRatio(unsigned short usScreenWidth, unsigned short usScreenHeight)
{
    if (usScreenWidth <= 1 || usScreenHeight <= 1)
    {
        SetLastError(MAD_INTERNAL_MAO_FAILED_IMPRESSION_SET, "Invalid ScreenSize width: %d  height %d", usScreenWidth,
                     usScreenHeight);
        return 0.0f;
    }

    if (usScreenWidth != m_sScreenWidth)
    {
        m_sScreenWidth = usScreenWidth;
        m_fScreenRatio = kReferenceScreenDiagonal
                         / sqrtf((float)(usScreenWidth * usScreenWidth + usScreenHeight * usScreenHeight));
    }

    return m_fScreenRatio;
}

/**
 \brief Finds a subscriber of this element.
 \param pSubscriber  The subscriber.
 \return             pSubscriber if it is attached, else NULL.
*/
// 0x834AACD0
CMassiveAdObjectSubscriber *CMassiveAdObject::SubscriberFind(CMassiveAdObjectSubscriber *pSubscriber)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!pSubscriber)
    {
        SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME);
        return 0;
    }

    m_SubscriberList.GoToStart();
    while (m_SubscriberList.GetCurr())
    {
        if (pSubscriber == m_SubscriberList.GetCurrData())
        {
            return CURRENT_SUBSCRIBER();
        }

        m_SubscriberList.GoToNext();
    }

    return 0;
}

/**
 \brief Attaches a subscriber; an element past initialization requests its media again so the new subscriber gets
        it.
 \param pSubscriber  The subscriber.
 \return             MAD_INTERNAL_SUCCESS, MAD_INTERNAL_MAOSUB_INVALID_NAME or MAD_INTERNAL_MAOSUB_EXISTS.
*/
// 0x834AAD68
__MAD_INTERNAL_ERROR CMassiveAdObject::SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!pSubscriber)
    {
        return SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME);
    }

    if (SubscriberFind(pSubscriber))
    {
        return SetLastError(MAD_INTERNAL_MAOSUB_EXISTS, "Name: %s", pSubscriber->GetName());
    }

    m_SubscriberList.Append(new CMassiveListNode(pSubscriber));
    pSubscriber->SetMassiveAdObject(this);
    if (!IsState(STATE_ERROR) && !IsState(STATE_INITIALIZING))
    {
        SetState(MASSIVE_STATE_MEDIA_REQUEST);
        CLog::Log(LOG_LEVEL_INFO, m_szModuleName,
                  "New Subscriber Added To MAO, Forcing a Media Download State Change");
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Detaches a subscriber; the last one leaving resets the element to STATE_INITIALIZING without assets.
 \param pSubscriber  The subscriber.
 \return             MAD_INTERNAL_SUCCESS (also when it was not attached), or MAD_INTERNAL_MAOSUB_INVALID_NAME.
*/
// 0x834AAE68
__MAD_INTERNAL_ERROR CMassiveAdObject::SubscriberRemove(CMassiveAdObjectSubscriber *pSubscriber)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!pSubscriber)
    {
        return SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME, "Subscriber %s", 0);
    }

    m_SubscriberList.GoToStart();
    while (m_SubscriberList.GetCurr())
    {
        if (pSubscriber == m_SubscriberList.GetCurrData())
        {
            if (m_pDownloadAsset)
            {
                m_pDownloadAsset->ReferenceRemove();
            }

            m_SubscriberList.Remove(m_SubscriberList.GetCurr(), 1);
            if (m_SubscriberList.IsEmpty())
            {
                m_pDownloadAsset = 0;
                m_pCurrentAsset = 0;
                m_pCurrentRecord = 0;
                m_eViewState = VIEW_STATE_INVALID;
                SetState(STATE_INITIALIZING);
            }
            return MAD_INTERNAL_SUCCESS;
        }

        m_SubscriberList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Counts an interaction with the element in the current record.
 \param eInteraction  The interaction type (1 to 128).
 \return              1 if it was counted, 0 for an invalid type, without a record or while suspended.
*/
// 0x834AAF68
int CMassiveAdObject::InteractionAdd(__MASSIVE_INTERACTION eInteraction)
{
    if (eInteraction < 1 || eInteraction > kMaxInteractionType || !m_pCurrentRecord)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Invalid Interaction Type: %d", eInteraction);
        return 0;
    }

    if (m_bSuspended)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "MAO is Suspended, cannot perform interaction");
        return 0;
    }

    m_pCurrentRecord->m_InteractionList.GoToStart();
    while (m_pCurrentRecord->m_InteractionList.GetCurr())
    {
        if (((CMassiveRecordInteraction *)m_pCurrentRecord->m_InteractionList.GetCurrData())->m_eInteraction
            == eInteraction)
        {
            ((CMassiveRecordInteraction *)m_pCurrentRecord->m_InteractionList.GetCurrData())->Increment();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Interaction %d Incremented to: %d for MAO: %s CrexID: %d",
                      eInteraction,
                      ((CMassiveRecordInteraction *)m_pCurrentRecord->m_InteractionList.GetCurrData())->m_usCount,
                      m_pName, GetCrexID());
            return 1;
        }

        m_pCurrentRecord->m_InteractionList.GoToNext();
    }

    CMassiveRecordInteraction *pInteraction =
        new CMassiveRecordInteraction(eInteraction, CMassiveClientCore::Instance()->GetTime());
    m_pCurrentRecord->m_InteractionList.Append(new CMassiveListNode(pInteraction));
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Interaction %d Added", eInteraction);
    return 1;
}

/**
 \brief Asks every subscriber whether it wants the asset's media downloaded.
 \param uAssetID  The asset.
 \return          1 if all subscribers want it, else 0 (all are asked).
*/
// 0x834AB120
int CMassiveAdObject::MediaDownload(unsigned int uAssetID)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    int bDownload = 1;
    m_SubscriberList.GoToStart();
    while (m_SubscriberList.GetCurr())
    {
        if (!CURRENT_SUBSCRIBER()->MediaDownload(uAssetID))
        {
            bDownload = 0;
        }

        m_SubscriberList.GoToNext();
    }

    return bDownload;
}

/**
 \brief Hands the downloaded media to every subscriber.
 \param pData        The media.
 \param uDataLength  Its size in bytes.
 \param uMediaType   Its __MAD_MEDIATYPE.
 \param uAssetID     The asset.
 \return             1 if all subscribers accepted it, else 0 (all are called).
*/
// 0x834AB1B0
int CMassiveAdObject::MediaDownloadComplete(const char *pData, unsigned int uDataLength, unsigned int uMediaType,
                                            unsigned int uAssetID)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    int bAccepted = 1;
    m_SubscriberList.GoToStart();
    while (m_SubscriberList.GetCurr())
    {
        if (!CURRENT_SUBSCRIBER()->MediaDownloadComplete(pData, uDataLength, uMediaType, uAssetID))
        {
            bAccepted = 0;
        }

        m_SubscriberList.GoToNext();
    }

    return bAccepted;
}

/**
 \brief Converts an impression size given in pixels to the linear size: the diagonal of a square of that area.
 \param uPixelCount  Covered pixels.
 \return             The linear size.
*/
// 0x834AB258
unsigned int CMassiveAdObject::CalculatePixel(unsigned int uPixelCount)
{
    float fDiagonal = sqrtf((float)uPixelCount) * 1.4142135623730951;
    return (unsigned int)fDiagonal;
}

/**
 \brief Texture impression test: validates and normalizes the subscriber's impression (size in linear units scaled
        to the reference screen, angle as a dot product) and keeps the biggest size * angle.
 \param pNode            The subscriber's node of m_SubscriberList.
 \param pBestImpression  Best impression so far; replaced by a better one.
 \return                 1 if this impression is better and passes the size and angle thresholds, else 0.
*/
// 0x834AB290
int CMassiveAdObjectTexture::GetBestImpression(CMassiveListNode *pNode, _MAD_Impression *pBestImpression)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    unsigned short usThresholdSize = m_pCurrentAsset ? m_pCurrentAsset->GetThresholdSize() : m_usThresholdSize;
    float fThresholdAngle = m_pCurrentAsset ? m_pCurrentAsset->GetThresholdAngle() : m_fThresholdAngle;

    CMassiveAdObjectSubscriber *pSubscriber = (CMassiveAdObjectSubscriber *)pNode->GetData();
    if (!pSubscriber)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Invalid Subscriber: %d", pSubscriber);
        return 0;
    }

    _MAD_Impression *pImpression = pSubscriber->GetImpression(1);
    if (!pImpression)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Invalid Subscriber Impression Data: %d", pSubscriber);
        return 0;
    }

    pSubscriber->SetViewState(VIEW_STATE_OFFSCREEN);
    if (pImpression->uSize > (unsigned int)(pImpression->siScreenWidth * pImpression->siScreenHeight))
    {
        SetLastError(MAD_INTERNAL_MAO_FAILED_IMPRESSION_SET, "Invalid Impression Data: Size: (%d) Screen Size: (%d x %d)",
                     pImpression->uSize, pImpression->siScreenHeight, pImpression->siScreenWidth);
        return 0;
    }

    if (pImpression->reportSize == SIZE_PIXELS)
    {
        pImpression->uSize = CalculatePixel(pImpression->uSize);
    }

    // Bring the angle to a dot product.
    switch (pImpression->reportAngle)
    {
    case ANGLE_DOTPRODUCT:
        if (pImpression->fAngle < -1.0f || pImpression->fAngle > 1.0f)
        {
            SetLastError(MAD_INTERNAL_MAO_FAILED_IMPRESSION_SET, "Invalid Angle Data: Dot Product: %3.2f",
                         pImpression->fAngle);
            return 0;
        }
        break;

    case ANGLE_RADIANS:
        if (pImpression->fAngle < 0.0f || pImpression->fAngle > kMaxAngleRadians)
        {
            SetLastError(MAD_INTERNAL_MAO_FAILED_IMPRESSION_SET, "Invalid Angle Data: Radian: %3.4f",
                         pImpression->fAngle);
            return 0;
        }
        pImpression->fAngle = cos(pImpression->fAngle);
        break;

    case ANGLE_DEGREES:
        if (pImpression->fAngle < 0.0f || pImpression->fAngle > kMaxAngleDegrees)
        {
            // The binary passes the float to %d.
            SetLastError(MAD_INTERNAL_MAO_FAILED_IMPRESSION_SET, "Invalid Angle Data: Degrees: %d",
                         pImpression->fAngle);
            return 0;
        }
        pImpression->fAngle = pImpression->fAngle * kDegreesToRadians;
        pImpression->fAngle = cos(pImpression->fAngle);
        break;
    }

    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "TYPE: %d : %d  SIZE: %d  ANGLE: %f ", pImpression->reportSize,
              pImpression->reportAngle, pImpression->uSize, pImpression->fAngle);
    if (!pImpression->bInView)
    {
        return 0;
    }

    int bImpression = 0;
    pSubscriber->SetViewState(VIEW_STATE_VIEW);
    pImpression->uSize = (unsigned int)(pImpression->uSize
                                        * GetScreenRatio(pImpression->siScreenWidth, pImpression->siScreenHeight));
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "Valid Impression State for MAO: %s %d", m_pName, GetCrexID());
    if (pImpression->fAngle >= fThresholdAngle && pImpression->uSize >= usThresholdSize
        && pImpression->fAngle < kMaxImpressionDotProduct)
    {
        pSubscriber->SetViewState(VIEW_STATE_IMPRESSION);
        bImpression = 1;
    }

    if (pImpression->uSize * pImpression->fAngle < pBestImpression->uSize * pBestImpression->fAngle)
    {
        return 0;
    }

    memcpy(pBestImpression, pImpression, sizeof(_MAD_Impression));
    return bImpression;
}

/**
 \brief Audio impression test: keeps the played impression with the smallest falloff.
 \param pNode            The subscriber's node of m_SubscriberList.
 \param pBestImpression  Best impression so far; replaced by a better one.
 \return                 1 if this impression is better and within the falloff threshold, else 0.
*/
// 0x834AB600
int CMassiveAdObjectAudio::GetBestImpression(CMassiveListNode *pNode, _MAD_Impression *pBestImpression)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    // An empty best impression (falloff 0) loses against every played one.
    if (pBestImpression->fFalloff < kFalloffEpsilon)
    {
        pBestImpression->fFalloff = 1.0f;
    }

    CMassiveAdObjectSubscriber *pSubscriber = (CMassiveAdObjectSubscriber *)pNode->GetData();
    _MAD_Impression *pImpression = pSubscriber->GetImpression(1);
    float fThresholdFalloff = m_pCurrentAsset ? m_pCurrentAsset->GetThresholdFalloff() : m_fThresholdFalloff;
    pSubscriber->SetViewState(VIEW_STATE_OFFSCREEN);
    if (pImpression->bPlayed && pImpression->fFalloff <= pBestImpression->fFalloff
        && pImpression->fFalloff > -kFalloffEpsilon)
    {
        pSubscriber->SetViewState(VIEW_STATE_VIEW);
        memcpy(pBestImpression, pImpression, sizeof(_MAD_Impression));
        if (pImpression->fFalloff <= fThresholdFalloff)
        {
            pSubscriber->SetViewState(VIEW_STATE_IMPRESSION);
            return 1;
        }
    }

    return 0;
}

/**
 \brief Video impression test: keeps the in-view impression with the biggest size * angle.
 \param pNode            The subscriber's node of m_SubscriberList.
 \param pBestImpression  Best impression so far; replaced by a better one.
 \return                 1 if this impression is better and passes the angle and size thresholds, else 0.
*/
// 0x834AB700
int CMassiveAdObjectVideo::GetBestImpression(CMassiveListNode *pNode, _MAD_Impression *pBestImpression)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    unsigned short usThresholdSize = m_pCurrentAsset ? m_pCurrentAsset->GetThresholdSize() : m_usThresholdSize;
    float fThresholdAngle = m_pCurrentAsset ? m_pCurrentAsset->GetThresholdAngle() : m_fThresholdAngle;

    CMassiveAdObjectSubscriber *pSubscriber = (CMassiveAdObjectSubscriber *)pNode->GetData();
    _MAD_Impression *pImpression = pSubscriber->GetImpression(1);
    pSubscriber->SetViewState(VIEW_STATE_OFFSCREEN);
    if (pImpression && pImpression->bInView)
    {
        CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "Valid Impression State for MAO: %s %d", m_pName, GetCrexID());
        pSubscriber->SetViewState(VIEW_STATE_VIEW);
        if (pImpression->uSize * pImpression->fAngle >= pBestImpression->uSize * pBestImpression->fAngle)
        {
            memcpy(pBestImpression, pImpression, sizeof(_MAD_Impression));
            if (pImpression->fAngle >= fThresholdAngle && pImpression->uSize >= usThresholdSize)
            {
                pSubscriber->SetViewState(VIEW_STATE_IMPRESSION);
                return 1;
            }
        }
    }

    return 0;
}

/**
 \brief Model impression test: keeps the in-view impression with the biggest size.
 \param pNode            The subscriber's node of m_SubscriberList.
 \param pBestImpression  Best impression so far; replaced by a better one.
 \return                 1 if this impression is bigger and passes the size threshold, else 0.
*/
// 0x834AB858
int CMassiveAdObjectModel::GetBestImpression(CMassiveListNode *pNode, _MAD_Impression *pBestImpression)
{
    CMassiveAdObjectSubscriber *pSubscriber = (CMassiveAdObjectSubscriber *)pNode->GetData();
    _MAD_Impression *pImpression = pSubscriber->GetImpression(1);
    unsigned int uThresholdSize = m_pCurrentAsset ? m_pCurrentAsset->GetThresholdSize() : m_uThresholdSize;
    pSubscriber->SetViewState(VIEW_STATE_OFFSCREEN);
    if (pImpression && pImpression->bInView)
    {
        pSubscriber->SetViewState(VIEW_STATE_VIEW);
        if (pImpression->uSize > pBestImpression->uSize)
        {
            memcpy(pBestImpression, pImpression, sizeof(_MAD_Impression));
            if (pImpression->uSize >= uThresholdSize)
            {
                pSubscriber->SetViewState(VIEW_STATE_IMPRESSION);
                return 1;
            }
        }
    }

    return 0;
}

/**
 \brief Resumes impression counting; the time suspended does not count as duration.
*/
// 0x834AB908
void CMassiveAdObject::Resume()
{
    if (m_bSuspended)
    {
        m_AssetIDList.GoToStart();
        while (m_AssetIDList.GetCurr())
        {
            CMassiveAsset *pAsset = m_pZoneManager->AssetFind(*(unsigned int *)m_AssetIDList.GetCurrData());
            if (pAsset)
            {
                pAsset->m_RecordList.GoToStart();
                while (pAsset->m_RecordList.GetCurr())
                {
                    ((CMassiveRecord *)pAsset->m_RecordList.GetCurrData())->m_ImpressionRecord.m_uTimeTickLast = 0;
                    ((CMassiveRecord *)pAsset->m_RecordList.GetCurrData())->m_ViewRecord.m_uTimeTickLast = 0;
                    pAsset->m_RecordList.GoToNext();
                }
            }

            m_AssetIDList.GoToNext();
        }
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "MAO Resume: %s", m_pName);
    m_bSuspended = false;
}

/**
 \brief Called once the zone has created the element: takes over the zone's pre-subscribers for its name.
*/
// 0x834ABA78
void CMassiveAdObject::Initialize()
{
    BaseFindPreSubscribers(this);
}

/**
 \brief MASSIVE_STATE_MEDIA_REQUEST: picks the next asset and starts its download (or, when the subscribers handle
        the media themselves, goes straight to the download complete state).
 \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAO_INVALID_ASSET (back to STATE_READY) without an asset.
*/
// 0x834ABA80
__MAD_INTERNAL_ERROR CMassiveAdObject::StateRequestMedia()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (CMassiveClientCore::Instance()->IsFlagSetInternal(kFlagServerNoMediaDownload))
    {
        SetCurrentRecord(1);
        SetState(STATE_READY);
        CLog::Log(LOG_LEVEL_INFO, m_szModuleName, "Server Configuration: Media Download Disabled");
        return MAD_INTERNAL_SUCCESS;
    }

    unsigned int uAssetID = GetNextAssetID();
    if (!uAssetID)
    {
        SetCurrentRecord(1);
        SetState(STATE_READY);
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "No Assets for Mao reporting on Default Crex 0: %s", m_pName);
        return SetLastError(MAD_INTERNAL_MAO_INVALID_ASSET);
    }

    // Until the first asset arrives the impressions go to the default asset's record.
    if (!m_pCurrentAsset && !m_pCurrentRecord)
    {
        SetCurrentRecord(1);
    }

    if (m_pZoneManager)
    {
        m_pDownloadAsset = m_pZoneManager->AssetFind(uAssetID);
    }

    if (!m_pDownloadAsset)
    {
        SetState(STATE_READY);
        return SetLastError(MAD_INTERNAL_MAO_INVALID_ASSET, "No Assets with ID: %d for Mao: %s", uAssetID, m_pName);
    }

    if (!MediaDownload(m_pDownloadAsset->GetID()))
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset will not download media %s, subscriber handling: %s",
                  m_pDownloadAsset->GetURL(), m_pName);
        SetState(MASSIVE_STATE_MEDIA_DOWNLOAD_COMPLETE);
    }
    else
    {
        m_pDownloadAsset->RequestDownloadBinary();
        SetState(MASSIVE_STATE_MEDIA_DOWNLOAD);
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief MASSIVE_STATE_MEDIA_DOWNLOAD_COMPLETE: makes the downloaded asset the current one and hands its media to
        the subscribers. Elements that swap off screen wait while a subscriber has them in view.
 \return MAD_INTERNAL_SUCCESS.
*/
// 0x834ABC28
__MAD_INTERNAL_ERROR CMassiveAdObject::StateDownloadComplete()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_bMediaDownloaded = true;
    m_SubscriberList.GoToStart();
    while (m_SubscriberList.GetCurr())
    {
        CURRENT_SUBSCRIBER()->SetMediaDownloaded(1);
        m_SubscriberList.GoToNext();
    }

    if (m_eRotationType == MAO_ROTATION_TYPE_SWAP_OFFSCREEN || m_eRotationType == MAO_ROTATION_TYPE_SWAP_OFFSCREEN_2)
    {
        m_SubscriberList.GoToStart();
        while (m_SubscriberList.GetCurr())
        {
            if (CURRENT_SUBSCRIBER()->GetImpression(0)->bInView)
            {
                return MAD_INTERNAL_SUCCESS;
            }

            m_SubscriberList.GoToNext();
        }
    }

    m_pCurrentAsset = m_pDownloadAsset;
    m_pDownloadAsset = 0;
    if (!m_pCurrentAsset || !m_pCurrentAsset->GetDataBuffer())
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Invalid Reporting Asset for MAO: %s", m_pName);
    }

    if (m_pCurrentAsset->GetOrder())
    {
        m_pCurrentAsset->GetOrder()->ResetCurrentSum();
    }

    if (!MediaDownloadComplete(m_pCurrentAsset->GetDataBuffer(), m_pCurrentAsset->GetSize(),
                               m_pCurrentAsset->GetAssetType(), m_pCurrentAsset->GetID()))
    {
        SetLastError(MAD_INTERNAL_MAO_FAILED_ASSET_DOWNLOAD);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName,
                  "Subscriber (%s) Failed MediaDownloadComplete(), defaulting to Crex 0 URL: %s", m_pName,
                  m_pCurrentAsset ? m_pCurrentAsset->GetURL() : "NULL");
        m_pCurrentAsset = 0;
        m_pDownloadAsset = 0;
        SetState(STATE_READY);
        return MAD_INTERNAL_SUCCESS;
    }

    SetCurrentRecord(0);
    ChangeViewState(VIEW_STATE_OFFSCREEN);

    // Unless the game flushes the media buffers itself, free the buffer on the next tick.
    if (CMassiveClientCore::Instance()->IsFlagSet(MAD_MANUAL_MEDIABUFFER_FLUSH))
    {
        SetState(STATE_READY);
    }
    else
    {
        SetState(MASSIVE_STATE_MEDIA_CLEAR_BUFFER);
    }
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Media Downloaded for MAO: %s Asset: %d", m_pName, GetCrexID());
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Ends the current view state for the impression report: the element counts as off screen.
 \return MAD_INTERNAL_SUCCESS.
*/
// 0x834ABE58
__MAD_INTERNAL_ERROR CMassiveAdObject::ReportImpressions()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    ChangeViewState(VIEW_STATE_OFFSCREEN);
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Adds one tick's best impression to the statistics of the current view state and its duration to the
        record (and, for impressions, to the asset's order); replaces the record before its counters overflow.
 \param pImpression  The tick's best impression.
 \return             MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAO_NO_CURRENT_VIEW_RECORD without statistics to add to.
*/
// 0x834ABEB0
__MAD_INTERNAL_ERROR CMassiveAdObject::SaveImpressionRecord(_MAD_Impression *pImpression)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!pImpression)
    {
        return SetLastError(MAD_INTERNAL_MAO_NO_CURRENT_VIEW_RECORD);
    }

    if (!m_pCurrentRecord || !m_pCurrentRecord->m_pCurrentImpression)
    {
        return MAD_INTERNAL_MAO_NO_CURRENT_VIEW_RECORD;
    }

    unsigned __int64 uTickStart = CMassiveClientCore::Instance()->GetTimeTickStart();

    // After a late tick the statistics restart: the gap is not counted.
    if (CMassiveClientCore::Instance()->IsFlagSetInternal(kFlagTickTooLate))
    {
        m_pCurrentRecord->m_pCurrentImpression->m_uSizeSum = 0;
        m_pCurrentRecord->m_pCurrentImpression->m_fAngleSum = 0.0f;
        m_pCurrentRecord->m_pCurrentImpression->m_fFalloffSum = 0.0f;
        m_pCurrentRecord->m_pCurrentImpression->m_usAngleSamples = 0;
        m_pCurrentRecord->m_pCurrentImpression->m_usSizeSamples = 0;
        m_pCurrentRecord->m_pCurrentImpression->m_usFalloffSamples = 0;
        m_pCurrentRecord->m_pCurrentImpression->m_uDurationCurrent = 0;
        m_pCurrentRecord->m_pCurrentImpression->m_uTimeTickLast = 0;
        return MAD_INTERNAL_SUCCESS;
    }

    unsigned __int64 uDuration = 0;
    m_pCurrentRecord->m_pCurrentImpression->m_fAngleSum += pImpression->fAngle;
    m_pCurrentRecord->m_pCurrentImpression->m_uSizeSum += pImpression->uSize;
    m_pCurrentRecord->m_pCurrentImpression->m_fFalloffSum += pImpression->fFalloff;
    ++m_pCurrentRecord->m_pCurrentImpression->m_usAngleSamples;
    ++m_pCurrentRecord->m_pCurrentImpression->m_usSizeSamples;
    ++m_pCurrentRecord->m_pCurrentImpression->m_usFalloffSamples;
    if (!m_pCurrentRecord->m_pCurrentImpression->m_uTimeFirst)
    {
        m_pCurrentRecord->m_pCurrentImpression->m_uTimeFirst = uTickStart;
    }

    if (m_pCurrentRecord->m_pCurrentImpression->m_uTimeTickLast)
    {
        uDuration = uTickStart - m_pCurrentRecord->m_pCurrentImpression->m_uTimeTickLast;
    }

    m_pCurrentRecord->m_pCurrentImpression->m_uDurationCurrent += (unsigned int)uDuration;
    m_pCurrentRecord->m_pCurrentImpression->m_uDurationTotal += (unsigned int)uDuration;
    m_pCurrentRecord->m_pCurrentImpression->m_uDurationSession += (unsigned int)uDuration;
    if (m_pCurrentRecord->m_pCurrentImpression->m_eType == RECORD_TYPE_IMPRESSION
        && m_pCurrentRecord->m_pAsset->GetOrder())
    {
        m_pCurrentRecord->m_pAsset->GetOrder()->AddSum((unsigned int)uDuration);
    }

    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "Record Duration: %d", uDuration);
    m_pCurrentRecord->m_pCurrentImpression->m_uTimeTickLast = uTickStart;
    m_pCurrentRecord->m_pCurrentImpression->m_uTimeLast = uTickStart;

    CMassiveRecordImpression *pRecord = m_pCurrentRecord->m_pCurrentImpression;
    CLog::LogDump(LOG_LEVEL_IMPRESSION, m_szModuleName,
                  "%s %s ID: %d Crex: %d Ang: %1.2f Size: %d Fall: %1.2f Tran: %d Dur: [C: %d T: %d S: %d] - %I64d\n",
                  pRecord->m_eType == RECORD_TYPE_IMPRESSION ? "IMPR" : (pRecord->m_eType == RECORD_TYPE_VIEW ? "VIEW" : "?"),
                  m_pName, m_uInvElementID, GetCrexID(), pRecord->m_fAngleSum / pRecord->m_usAngleSamples,
                  pRecord->m_uSizeSum / pRecord->m_usSizeSamples, pRecord->m_fFalloffSum / pRecord->m_usFalloffSamples,
                  pRecord->m_usTransitions, pRecord->m_uDurationCurrent, pRecord->m_uDurationTotal,
                  pRecord->m_uDurationSession, uDuration);

    // Start a new record before the 16-bit sample counts overflow.
    if (m_pCurrentRecord->m_pCurrentImpression->m_usSizeSamples > kMaxRecordSamples
        || m_pCurrentRecord->m_pCurrentImpression->m_usAngleSamples > kMaxRecordSamples
        || m_pCurrentRecord->m_pCurrentImpression->m_usFalloffSamples > kMaxRecordSamples)
    {
        if (m_pCurrentAsset)
        {
            m_pCurrentAsset->RecordCreate(m_uInvElementID);
            ChangeViewState(m_eViewState);
        }
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Collects the tick's impressions: asks each subscriber (that has the media) for its impression, sets the view
        state from the best one and saves it.
 \param bForceOffscreen  Nonzero to count the element as off screen (suspend).
 \return                 What SaveImpressionRecord returns, MAD_INTERNAL_SUCCESS without subscribers.
*/
// 0x834AC278
__MAD_INTERNAL_ERROR CMassiveAdObject::UpdateImpressions(int bForceOffscreen)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_SubscriberList.IsEmpty())
    {
        return MAD_INTERNAL_SUCCESS;
    }

    // Statistics that missed the last tick restart their duration count.
    unsigned __int64 uTickLast = CMassiveClientCore::Instance()->GetTimeTickLast();
    if (m_pCurrentRecord)
    {
        CMassiveRecordImpression *pViewRecord = &m_pCurrentRecord->m_ViewRecord;
        if (pViewRecord && pViewRecord->m_uTimeTickLast > 0 && pViewRecord->m_uTimeTickLast != uTickLast)
        {
            pViewRecord->m_uTimeTickLast = 0;
        }

        CMassiveRecordImpression *pImpressionRecord = &m_pCurrentRecord->m_ImpressionRecord;
        if (pImpressionRecord && pImpressionRecord->m_uTimeTickLast > 0
            && pImpressionRecord->m_uTimeTickLast != uTickLast)
        {
            pImpressionRecord->m_uTimeTickLast = 0;
        }
    }

    _MAD_Impression bestImpression;
    memset(&bestImpression, 0, sizeof(bestImpression));
    int bImpression = 0;
    m_SubscriberList.GoToStart();
    while (m_SubscriberList.GetCurr())
    {
        if (!m_bMediaDownloaded || CURRENT_SUBSCRIBER()->HasMediaDownloaded())
        {
            if (GetBestImpression(m_SubscriberList.GetCurr(), &bestImpression))
            {
                bImpression = 1;
            }
        }

        m_SubscriberList.GoToNext();
    }

    __MAD_VIEW_STATE eViewState;
    if (bForceOffscreen || (!bestImpression.bInView && !bestImpression.bPlayed))
    {
        eViewState = VIEW_STATE_OFFSCREEN;
    }
    else
    {
        eViewState = bImpression ? VIEW_STATE_IMPRESSION : VIEW_STATE_VIEW;
    }

    if (eViewState != m_eViewState)
    {
        ChangeViewState(eViewState);
    }

    return SaveImpressionRecord(&bestImpression);
}

/**
 \brief Suspends the element: closes the current impression as off screen; Tick does nothing until Resume.
*/
// 0x834AC3F8
void CMassiveAdObject::Suspend()
{
    if (!m_bSuspended)
    {
        UpdateImpressions(1);
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "MAO Suspend: %s", m_pName);
    m_bSuspended = true;
}

/**
 \brief Runs one step of the media state machine, collects the impressions and checks the rotation, then ticks
        the subscribers and passes the element's error to those without one.
 \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAO_IS_PAUSED while suspended.
*/
// 0x834AC458
__MAD_INTERNAL_ERROR CMassiveAdObject::Tick()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_bSuspended)
    {
        return MAD_INTERNAL_MAO_IS_PAUSED;
    }

    ClearLastError();
    switch (m_eState)
    {
    case STATE_ERROR:
        StateError();
        break;

    case STATE_INITIALIZING:
        StateInit();
        break;

    case STATE_READY:
        StateReady();
        break;

    case MASSIVE_STATE_MEDIA_REQUEST:
        StateRequestMedia();
        break;

    case MASSIVE_STATE_MEDIA_DOWNLOAD:
        StateDownload();
        break;

    case MASSIVE_STATE_MEDIA_DOWNLOAD_COMPLETE:
        StateDownloadComplete();
        break;

    case MASSIVE_STATE_MEDIA_CLEAR_BUFFER:
        StateClearBuffer();
        break;

    case MASSIVE_STATE_MEDIA_ERROR:
        StateError();
        break;

    case MASSIVE_STATE_ROTATE_ASSET:
        StateRotate();
        break;
    }

    // Impressions count while the media is shown (ready, or past the media request).
    if (IsState(STATE_READY) || m_eState > MASSIVE_STATE_MEDIA_REQUEST)
    {
        UpdateImpressions(0);
        CheckRotation();
    }

    m_SubscriberList.GoToStart();
    while (m_SubscriberList.GetCurr())
    {
        CURRENT_SUBSCRIBER()->SetLastError(MAD_INTERNAL_SUCCESS);
        CURRENT_SUBSCRIBER()->Tick();
        if (CURRENT_SUBSCRIBER()->GetLastError() == MAD_INTERNAL_SUCCESS && GetLastError() != MAD_INTERNAL_SUCCESS)
        {
            CURRENT_SUBSCRIBER()->SetLastError(GetLastError());
        }

        m_SubscriberList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

} // namespace MassiveAdClient3
