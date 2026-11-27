// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 asset: creation from the EnterZone data, media download and buffer, records and impression
/// reports.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <math.h>
#include <string.h>

#include "MassiveAsset.h"
#include "MassiveRecord.h"
#include "MassiveZoneManager.h"
#include "RequestDownloadBinary.h"
#include "RequestImpressionUpdate.h"
#include "massiveclientcore.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

enum
{
    kMD5HashLength = 32     // hex digits of an MD5 hash
};

/**
 \brief Creates an asset. Except for the zone's default asset (creative ID 0) the IDs, size, dates, URL and hash
        are checked (each failure is recorded as the last error); the URL and hash are copied.
 \param uID                  Asset ID.
 \param uCrexID              Creative ID (0: the default asset, not checked).
 \param uAssetType           __MAD_MEDIATYPE of the media.
 \param uSize                Media size in bytes.
 \param uTimeRotateDuration  Impression time before an ad object may rotate to another asset.
 \param uExpiration          Expiration time.
 \param uReserved            Unused (0).
 \param usReserved           Unused (0).
 \param usThresholdSize      Minimum impression size.
 \param fThresholdAngle      Minimum impression angle.
 \param fThresholdFalloff    Distance threshold (audio).
 \param szURL                Media URL.
 \param pMD5Hash             MD5 hash of the media, 32 hex digits.
*/
// 0x834B4AB8
CMassiveAsset::CMassiveAsset(unsigned int uID, unsigned int uCrexID, unsigned int uAssetType, unsigned int uSize,
                             unsigned int uTimeRotateDuration, unsigned __int64 uExpiration, unsigned int uReserved,
                             unsigned short usReserved, unsigned short usThresholdSize, float fThresholdAngle,
                             float fThresholdFalloff, char *szURL, signed char *pMD5Hash)
    : CRequestBuilder("CMassiveAsset"),
      m_pOrder(0),
      m_uID(uID),
      m_uCrexID(uCrexID),
      m_uAssetType(uAssetType),
      m_uSize(uSize),
      m_uTimeRotateDuration(uTimeRotateDuration),
      m_uExpiration(uExpiration),
      m_uReserved(uReserved),
      m_usReserved(usReserved),
      m_usThresholdSize(usThresholdSize),
      m_fThresholdAngle(fThresholdAngle),
      m_fThresholdFalloff(fThresholdFalloff),
      m_uReferenceCount(0),
      m_szURL(0),
      m_pMD5Hash(0),
      m_pDataBuffer(0)
{
    if (uCrexID)
    {
        if (!uID)
        {
            SetLastError(MAD_INTERNAL_ASSET_INVALID_ID);
        }

        if (!uSize)
        {
            SetLastError(MAD_INTERNAL_ASSET_INVALID_SIZE);
        }

        if (!uTimeRotateDuration || !uExpiration)
        {
            SetLastError(MAD_INTERNAL_ASSET_INVALID_DATE);
        }

        if (!IsValidString(szURL))
        {
            SetLastError(MAD_INTERNAL_ASSET_INVALID_URL, "INVALID URL for Asset ID: %d", m_uID);
            m_szURL = 0;
        }
        else
        {
            unsigned int uLength = strlen(szURL) + 1;
            m_szURL = (char *)InternalMalloc(uLength);
            if (!m_szURL)
            {
                CLog::Log(LOG_LEVEL_ERROR, "CMassiveAsset", "ALLOCATION Failed for m_szURL");
                SetLastError(MAD_INTERNAL_MEMORY_ERROR);
                SetState(STATE_ERROR);
                return;
            }

            strncpy(m_szURL, szURL, uLength);
        }

        if (!pMD5Hash)
        {
            SetLastError(MAD_INTERNAL_ASSET_INVALID_HASH, "INVALID Hash for Asset ID: %d", m_uID);
            m_pMD5Hash = 0;
        }
        else
        {
            m_pMD5Hash = (signed char *)InternalMalloc(kMD5HashLength);
            if (!m_pMD5Hash)
            {
                CLog::Log(LOG_LEVEL_ERROR, "CMassiveAsset", "ALLOCATION Failed for m_pMD5");
                SetLastError(MAD_INTERNAL_MEMORY_ERROR);
                return;
            }

            memcpy(m_pMD5Hash, pMD5Hash, kMD5HashLength);
        }

        // The binary computes the cosine of the angle threshold and discards it (m_fThresholdAngle keeps the
        // value as passed).
        cos(fThresholdAngle);
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "*ADDED ASSET: %d", m_uID);
}

/**
 \brief Drops one reference to the media and frees the buffer once no ad object uses it.
 \param bForce  Nonzero frees the buffer even while references remain.
*/
// 0x834B4D18
void CMassiveAsset::ClearMediaBuffer(int bForce)
{
    if (m_uReferenceCount)
    {
        m_uReferenceCount--;
    }
    else
    {
        m_uReferenceCount = 0;
    }

    if (!bForce && m_uReferenceCount)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName,
                  "Cannot clear MediaBuffer, Asset has References, ID: %d Crex: %d Count: %d", m_uID, m_uCrexID,
                  m_uReferenceCount);
    }
    else if (m_pDataBuffer)
    {
        InternalFree(m_pDataBuffer);
        m_pDataBuffer = 0;
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Cleared MediaBuffer, ID: %d Crex: %d", m_uID, m_uCrexID,
                  m_uReferenceCount);
    }
}

/**
 \brief Adds a reference to the media and starts its download unless it is downloading or downloaded already.
 \return MAD_INTERNAL_SUCCESS, the error of a missing size, URL or hash, MAD_INTERNAL_MEMORY_ERROR, or the Submit
         error (the last three leave the asset in STATE_ERROR).
*/
// 0x834B4DC8
__MAD_INTERNAL_ERROR CMassiveAsset::RequestDownloadBinary()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Request Download Binary ID: %d Crex: %d", m_uID, m_uCrexID);

    if (m_eState == MASSIVE_STATE_MEDIA_DOWNLOAD || m_pDataBuffer || m_uReferenceCount > 0)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset is already downloading: %s",
                  m_pDataBuffer ? "Buffer Exists" : (m_uReferenceCount ? "Reference Count" : "In Download State"));
        SetState(m_pDataBuffer ? MASSIVE_STATE_MEDIA_DOWNLOAD_COMPLETE : MASSIVE_STATE_MEDIA_DOWNLOAD);
        m_uReferenceCount++;
        return MAD_INTERNAL_SUCCESS;
    }

    if (!m_uSize)
    {
        return SetLastError(MAD_INTERNAL_ASSET_INVALID_SIZE);
    }

    if (!IsValidString(m_szURL))
    {
        return SetLastError(MAD_INTERNAL_ASSET_INVALID_URL);
    }

    if (!m_pMD5Hash)
    {
        return SetLastError(MAD_INTERNAL_ASSET_INVALID_HASH);
    }

    CRequestDownloadBinary *pRequest = new CRequestDownloadBinary();
    if (!pRequest)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for CRequestDownloadBinary.  Asset: %d",
                  m_uCrexID);
        SetState(STATE_ERROR);
        return MAD_INTERNAL_MEMORY_ERROR;
    }

    pRequest->CreateRequest(this, m_szURL, m_pMD5Hash, m_uSize);
    __MAD_INTERNAL_ERROR eError = pRequest->Submit();
    if (eError != MAD_INTERNAL_SUCCESS)
    {
        SetState(STATE_ERROR);
        return eError;
    }

    SetState(MASSIVE_STATE_MEDIA_DOWNLOAD);
    m_uReferenceCount++;
    return eError;
}

/**
 \brief Suspends the asset's requests.
 \return 1.
*/
// 0x834B4F88
int CMassiveAsset::Suspend()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    CRequestBuilder::Suspend();
    return 1;
}

/**
 \brief Resumes the asset's requests.
 \return 1.
*/
// 0x834B4FD8
int CMassiveAsset::Resume()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    CRequestBuilder::Resume();
    return 1;
}

/**
 \brief A request failed: a failed download puts the asset in the media error state and drops the reference the
        download took.
 \param pRequest  The request.
 \param eError    Why it failed.
*/
// 0x834B5028
void CMassiveAsset::HandleError(CRequestObject *pRequest, _MASSIVE_ENUM_REQUEST_ERROR_TYPE eError)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (pRequest->GetRequestType() == REQUEST_TYPE_DOWNLOAD_BINARY)
    {
        SetLastError(MAD_INTERNAL_ASSET_FAILED_DOWNLOAD, "Asset Failed To Download: %s", pRequest->GetRequestURL());
        SetState(MASSIVE_STATE_MEDIA_ERROR);
    }

    if (m_uReferenceCount)
    {
        m_uReferenceCount--;
    }
    else
    {
        m_uReferenceCount = 0;
    }
    RemoveFromRequestCollection(pRequest);
}

/**
 \brief A request completed: a download hands its data to the asset (media buffer) and its size and time to the
        benchmark.
 \param pRequest  The request.
*/
// 0x834B50E0
void CMassiveAsset::HandleResponse(CRequestObject *pRequest)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    if (pRequest->GetRequestType() == REQUEST_TYPE_DOWNLOAD_BINARY)
    {
        unsigned int uDataLength = pRequest->GetDataLength();
        if (!uDataLength)
        {
            SetState(MASSIVE_STATE_MEDIA_ERROR);
            SetLastError(MAD_INTERNAL_ASSET_INVALID_DATALENGTH, "Invalid Size: %d", uDataLength);
        }
        else
        {
            m_pDataBuffer = pRequest->TakeDataOwnership();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "ASSET SUCCESS: %s", pRequest->GetRequestURL());
            SetState(MASSIVE_STATE_MEDIA_DOWNLOAD_COMPLETE);
            CMassiveClientCore::Instance()->AddBenchmarkData(uDataLength, (unsigned int)pRequest->GetDownloadTime());
        }
    }

    RemoveFromRequestCollection(pRequest);
}

/**
 \brief Adds a record for an inventory element.
 \param uInvElementID  Inventory element ID.
 \return               The record (owned by the asset).
*/
// 0x834B51B8
CMassiveRecord *CMassiveAsset::RecordCreate(unsigned int uInvElementID)
{
    CMassiveRecord *pRecord = new CMassiveRecord(this, m_uCrexID, uInvElementID);
    m_RecordList.Append(new CMassiveListNode(pRecord));
    return pRecord;
}

/**
 \brief Finds the record of an inventory element (restarting its current durations) or adds one.
 \param uInvElementID  Inventory element ID.
 \return               The record.
*/
// 0x834B5248
CMassiveRecord *CMassiveAsset::RecordFind(unsigned int uInvElementID)
{
    CMassiveRecord *pRecord;

    m_RecordList.GoToStart();
    while (m_RecordList.GetCurr())
    {
        if (((CMassiveRecord *)m_RecordList.GetCurrData())->m_uInvElementID == uInvElementID)
        {
            pRecord = (CMassiveRecord *)m_RecordList.GetCurrData();
            pRecord->m_ViewRecord.m_uDurationCurrent = 0;
            pRecord->m_ImpressionRecord.m_uDurationCurrent = 0;
            // A jump to the shared return (the binary's single exit), not a return from inside the loop.
            goto found;
        }

        m_RecordList.GoToNext();
    }

    pRecord = new CMassiveRecord(this, m_uCrexID, uInvElementID);
    m_RecordList.Append(new CMassiveListNode(pRecord));
found:
    return pRecord;
}

/**
 \brief Adds the report block of one record's statistics to the current zone's impression update, by media kind
        (texture, video, audio, model); a record without samples is skipped.
 \param uInvElementID  Inventory element ID.
 \param bView          Nonzero for the view statistics, 0 for the impression statistics.
 \param pRecord        The statistics.
*/
// 0x834B5310
void CMassiveAsset::SendReport(unsigned int uInvElementID, int bView, CMassiveRecordImpression *pRecord)
{
    CMassiveZoneManager *pZoneManager = CMassiveClientCore::Instance()->GetCurrentZone();
    CRequestImpressionUpdate *pRequest;
    if (!pRecord || !pZoneManager || !(pRequest = pZoneManager->GetImpUpdateRequest()))
    {
        SetLastError(MAD_INTERNAL_ASSET_FAILED_IMPRESSION_SET);
        return;
    }

    if (m_uAssetType < MAD_MEDIA_VIDEO_START)
    {
        if (pRecord->m_uSizeSum)
        {
            pRequest->AddTextureReport(bView ? REPORT_TYPE_VIEW : REPORT_TYPE_IMPRESSION, uInvElementID, m_uCrexID,
                                       pRecord->m_uDurationTotal, pRecord->m_uTimeFirst, pRecord->m_uTimeLast,
                                       (unsigned short)(pRecord->m_uSizeSum / pRecord->m_usSizeSamples),
                                       pRecord->m_fAngleSum / (float)pRecord->m_usAngleSamples,
                                       pRecord->m_usTransitions);
        }
    }
    else if (m_uAssetType < MAD_MEDIA_AUDIO_START)
    {
        if (pRecord->m_uSizeSum)
        {
            pRequest->AddVideoReport(bView ? REPORT_TYPE_VIEW : REPORT_TYPE_IMPRESSION, uInvElementID, m_uCrexID,
                                     pRecord->m_uDurationTotal, pRecord->m_uTimeFirst, pRecord->m_uTimeLast,
                                     (unsigned short)(pRecord->m_uSizeSum / pRecord->m_usSizeSamples),
                                     pRecord->m_fAngleSum / (float)pRecord->m_usAngleSamples,
                                     pRecord->m_usTransitions);
        }
    }
    else if (m_uAssetType < MAD_MEDIA_3DOBJ_START)
    {
        if (pRecord->m_usFalloffSamples)
        {
            pRequest->AddAudioReport(bView ? REPORT_TYPE_VIEW : REPORT_TYPE_IMPRESSION, uInvElementID, m_uCrexID,
                                     pRecord->m_uDurationTotal, pRecord->m_uTimeFirst, pRecord->m_uTimeLast,
                                     pRecord->m_fFalloffSum / (float)pRecord->m_usFalloffSamples,
                                     pRecord->m_usTransitions);
        }
    }
    else if (m_uAssetType < MAD_MEDIA_OTHER_START)
    {
        if (pRecord->m_uSizeSum)
        {
            pRequest->AddModelReport(bView ? REPORT_TYPE_VIEW : REPORT_TYPE_IMPRESSION, uInvElementID, m_uCrexID,
                                     pRecord->m_uDurationTotal, pRecord->m_uTimeFirst, pRecord->m_uTimeLast,
                                     (unsigned short)(pRecord->m_uSizeSum / pRecord->m_usSizeSamples),
                                     pRecord->m_usTransitions);
        }
    }
}

/**
 \brief Destroys the asset: frees the URL, the hash, the records and the media buffer.
*/
// 0x834B5520
CMassiveAsset::~CMassiveAsset()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "*REMOVED ASSET: %d", m_uID);

    if (m_szURL)
    {
        InternalFree(m_szURL);
        m_szURL = 0;
    }

    if (m_pMD5Hash)
    {
        InternalFree(m_pMD5Hash);
        m_pMD5Hash = 0;
    }

    m_RecordList.GoToStart();
    while (m_RecordList.GetCurr())
    {
        delete (CMassiveRecord *)m_RecordList.GetCurrData();
        m_RecordList.GoToNext();
    }
    m_RecordList.RemoveAll();

    ClearMediaBuffer(1);
}

/**
 \brief Adds the reports of every record (view and impression statistics with samples, and each interaction type)
        to the current zone's impression update and clears the records.
 \return MAD_INTERNAL_ASSET_FAILED_IMPRESSION_REPORT without a current zone, else MAD_INTERNAL_SUCCESS.
*/
// 0x834B5608
__MAD_INTERNAL_ERROR CMassiveAsset::ReportImpressions()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);

    CMassiveZoneManager *pZoneManager = CMassiveClientCore::Instance()->GetCurrentZone();
    if (!pZoneManager)
    {
        return SetLastError(MAD_INTERNAL_ASSET_FAILED_IMPRESSION_REPORT);
    }

    m_RecordList.GoToStart();
    while (m_RecordList.GetCurr())
    {
        CMassiveRecord *pRecord = (CMassiveRecord *)m_RecordList.GetCurrData();

        CMassiveRecordImpression *pView = &pRecord->m_ViewRecord;
        if (pView->m_usTransitions && pView->m_uDurationTotal > 0)
        {
            SendReport(pRecord->m_uInvElementID, 1, pView);
        }

        CMassiveRecordImpression *pImpression = &pRecord->m_ImpressionRecord;
        if (pImpression->m_usTransitions && pImpression->m_uDurationTotal > 0)
        {
            SendReport(pRecord->m_uInvElementID, 0, pImpression);
        }

        if (pRecord->m_InteractionList.GetSize() > 0)
        {
            pRecord->m_InteractionList.GoToStart();
            while (pRecord->m_InteractionList.GetCurr())
            {
                // The binary fetches the cursor's data once per argument (count, time, type, in that order).
                CMassiveRecordInteraction *pCount = (CMassiveRecordInteraction *)pRecord->m_InteractionList.GetCurrData();
                CMassiveRecordInteraction *pTime = (CMassiveRecordInteraction *)pRecord->m_InteractionList.GetCurrData();
                CMassiveRecordInteraction *pType = (CMassiveRecordInteraction *)pRecord->m_InteractionList.GetCurrData();
                pZoneManager->GetImpUpdateRequest()->AddInteractionReport(pType->m_eInteraction,
                                                                          pRecord->m_uInvElementID, pRecord->m_uCrexID,
                                                                          pTime->m_uTime, pCount->m_usCount);
                pRecord->m_InteractionList.GoToNext();
            }
        }

        pRecord->Reset();
        m_RecordList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

} // namespace MassiveAdClient3
