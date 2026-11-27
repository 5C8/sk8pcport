// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 ad object subscriber: the game's handle of one ad placement (attach to the zone's ad object,
/// media verification and default media download, impressions and interactions).
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).
///
/// The object also holds a 4-byte branch to _localtime64 at 0x834A48E8 (the CRT's static inline localtime from
/// <time.h>, emitted by the compiler; no source of its own).

#include <stdio.h>
#include <string.h>

#include "massiveadobjectsubscriber.h"
#include "MassiveAdObject.h"
#include "MassiveAsset.h"
#include "MassiveZoneManager.h"
#include "massiveclientcore.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

// The subscriber is not a CMassiveBaseObject: it logs under this module name.
#define SUBSCRIBER_MODULE_NAME "CMassiveAdObjectSubscriber"

enum
{
    kMinNameLength = 2,         // shorter names are rejected
    kMaxInteractionType = 0x80, // interaction types CMassiveAdObject::InteractionAdd accepts: 1 to 128
    kMD5HashLength = 32,        // hex digits of an MD5 hash
    kMaxFileNameLength = 256
};

/**
 \brief Creates a subscriber for the ad placement szName and attaches it to the current zone's ad object of that
        name, or, while the zone has none yet, to the zone's pre-subscriber list.
 \param szName  Inventory element name (copied).
*/
// 0x834A4920
CMassiveAdObjectSubscriber::CMassiveAdObjectSubscriber(const char *szName)
    : m_pName(0),
      m_pMassiveAdObject(0),
      m_LastError(MAD_INTERNAL_SUCCESS),
      m_bMediaDownloaded(0),
      m_eViewState(VIEW_STATE_INVALID)
{
    CLog::CSVAddSubscriber(szName);

    if (!CMassiveClientCore::Instance())
    {
        SetLastError(MAD_INTERNAL_CORE_NOT_INITIALIZED);
    }
    else if (!szName || strlen(szName) < kMinNameLength)
    {
        SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME);
    }
    else
    {
        unsigned int uLength = strlen(szName) + 1;
        m_pName = (char *)InternalMalloc(uLength);
        if (m_pName)
        {
            strncpy(m_pName, szName, uLength);
            memset(&m_CurrentImpression, 0, sizeof(m_CurrentImpression));

            CMassiveZoneManager *pZoneManager = CMassiveClientCore::Instance()->GetCurrentZone();
            if (!pZoneManager)
            {
                SetLastError(MAD_INTERNAL_CORE_NO_CURRENT_ZONE);
                return;
            }

            CMassiveAdObject *pMAO = pZoneManager->MAOFind(szName);
            if (pMAO)
            {
                pMAO->SubscriberAdd(this);
            }
            else
            {
                CMassiveClientCore::Instance()->GetCurrentZone()->PreSubscriberAdd(this);
            }

            CLog::Log(LOG_LEVEL_DEBUG, SUBSCRIBER_MODULE_NAME, "*ADDED MAO SUB: %s", szName);
        }
        else
        {
            SetLastError(MAD_INTERNAL_MEMORY_ERROR);
            CLog::Log(LOG_LEVEL_ERROR, SUBSCRIBER_MODULE_NAME, "ALLOCATION Failed for Subscriber name.", szName);
        }
    }
}

/**
 \brief Detaches the subscriber from its ad object (or from the current zone's pre-subscribers) and frees the name.
*/
// 0x834A4A70
CMassiveAdObjectSubscriber::~CMassiveAdObjectSubscriber()
{
    CLog::Log(LOG_LEVEL_DEBUG, SUBSCRIBER_MODULE_NAME, "*REMOVED MAO SUB: %s", GetName());

    if (m_pMassiveAdObject)
    {
        CLog::Log(LOG_LEVEL_DEBUG, SUBSCRIBER_MODULE_NAME, "Removing From MAO");
        m_pMassiveAdObject->SubscriberRemove(this);
    }
    else if (CMassiveClientCore::Instance() && CMassiveClientCore::Instance()->GetCurrentZone())
    {
        CLog::Log(LOG_LEVEL_DEBUG, SUBSCRIBER_MODULE_NAME, "Removing From ZoneManager (presub)");
        CMassiveClientCore::Instance()->GetCurrentZone()->PreSubscriberRemove(this);
    }

    if (m_pName)
    {
        InternalFree(m_pName);
        m_pName = 0;
    }
}

/**
 \brief Called when the ad object starts downloading new media for the placement (the game overrides it).
 \param uCrexID  Creative ID of the media.
 \return         Nonzero to accept the download.
*/
// 0x834A4B60
int CMassiveAdObjectSubscriber::MediaDownload(const unsigned int uCrexID)
{
    return 1;
}

/**
 \brief Checks downloaded media against the MD5 hash of its asset.
 \param uAssetID  Asset ID of the media.
 \param uLength   Media size in bytes.
 \param pData     Media data.
 \return          Nonzero if the hash matches; otherwise the last error is MAD_INTERNAL_MAOSUB_DATA_HASH_FAILED.
*/
// 0x834A4B68
int CMassiveAdObjectSubscriber::VerifyData(const unsigned int uAssetID, const unsigned int uLength, const char *pData)
{
    if (!uAssetID || !pData || uLength < 1)
    {
        SetLastError(MAD_INTERNAL_MAOSUB_DATA_HASH_FAILED);
        CLog::Log(LOG_LEVEL_ERROR, SUBSCRIBER_MODULE_NAME,
                  "%s - Data Verification Failed, Invalid data length: asset: %d value: %d %s", GetName(), uAssetID,
                  uLength, pData);
        return 0;
    }

    // The expected hash is looked up only while the ad object shows no asset yet; with a current asset there is
    // no hash to compare and the verification fails.
    signed char *pExpectedHash = 0;
    if (!m_pMassiveAdObject->m_pCurrentAsset)
    {
        CMassiveAsset *pAsset = m_pMassiveAdObject->m_pZoneManager->AssetFind(uAssetID);
        if (pAsset)
        {
            pExpectedHash = pAsset->GetMD5Hash();
        }
        else
        {
            SetLastError(MAD_INTERNAL_MAOSUB_DATA_HASH_FAILED);
            CLog::Log(LOG_LEVEL_ERROR, SUBSCRIBER_MODULE_NAME, "%s - Data Verification Failed, Invalid Asset: %s %d",
                      GetName(), uAssetID);
            return 0;
        }
    }

    char *szHash = CalculateMD5Hash(pData, uLength);
    if (pExpectedHash && memcmp(szHash, pExpectedHash, kMD5HashLength) == 0)
    {
        CLog::Log(LOG_LEVEL_DEBUG, SUBSCRIBER_MODULE_NAME, "%s - Data Verification Successful", GetName());
        return 1;
    }

    SetLastError(MAD_INTERNAL_MAOSUB_DATA_HASH_FAILED);
    CLog::Log(LOG_LEVEL_ERROR, SUBSCRIBER_MODULE_NAME, "%s - Data Verification Failed, Invalid Hash", GetName());
    return 0;
}

/**
 \brief Lets the ad object free its media buffer (MAD_MANUAL_MEDIABUFFER_FLUSH configurations).
*/
// 0x834A4CA0
void CMassiveAdObjectSubscriber::ClearMediaBuffer()
{
    if (m_pMassiveAdObject)
    {
        m_pMassiveAdObject->ClearMediaBuffer();
    }
}

/**
 \brief Suspends the ad object (no media state changes, no impressions).
 \return Nonzero if the subscriber has an ad object.
*/
// 0x834A4CB8
int CMassiveAdObjectSubscriber::Suspend()
{
    if (m_pMassiveAdObject)
    {
        m_pMassiveAdObject->Suspend();
        return 1;
    }

    return 0;
}

/**
 \brief Resumes a suspended ad object.
 \return Nonzero if the subscriber has an ad object.
*/
// 0x834A4D00
int CMassiveAdObjectSubscriber::Resume()
{
    if (m_pMassiveAdObject)
    {
        m_pMassiveAdObject->Resume();
        return 1;
    }

    return 0;
}

/**
 \brief Stores the placement's visibility in this frame; the ad object collects it on its next tick.
 \param pImpression  The impression (NULL: ignored).
*/
// 0x834A4D48
void CMassiveAdObjectSubscriber::SetImpression(_MAD_Impression *pImpression)
{
    if (pImpression)
    {
        memset(&m_CurrentImpression, 0, sizeof(m_CurrentImpression));
        memcpy(&m_CurrentImpression, pImpression, sizeof(m_CurrentImpression));
    }
}

/**
 \brief Returns a copy of the last impression the game set.
 \param bReset  Nonzero clears the stored impression after copying it.
 \return        The copy (valid until the next call).
*/
// 0x834A4DA8
_MAD_Impression *CMassiveAdObjectSubscriber::GetImpression(int bReset)
{
    memcpy(&m_CopyImpression, &m_CurrentImpression, sizeof(m_CopyImpression));
    if (bReset)
    {
        memset(&m_CurrentImpression, 0, sizeof(m_CurrentImpression));
    }

    return &m_CopyImpression;
}

/**
 \brief Records a player interaction with the placement.
 \param eInteraction  Interaction type (1 to 128).
 \return              The ad object's InteractionAdd result; 0 for an invalid type or no ad object.
*/
// 0x834A4DF8
int CMassiveAdObjectSubscriber::SetInteraction(__MASSIVE_INTERACTION eInteraction)
{
    if (eInteraction >= 1 && eInteraction <= kMaxInteractionType && m_pMassiveAdObject)
    {
        return m_pMassiveAdObject->InteractionAdd(eInteraction);
    }

    CLog::Log(LOG_LEVEL_ERROR, SUBSCRIBER_MODULE_NAME, "Invalid Interaction Type: %d MAO: %d", eInteraction,
              m_pMassiveAdObject);
    return 0;
}

/**
 \brief Called every client tick (the game overrides it).
*/
// 0x834A4E60
void CMassiveAdObjectSubscriber::Tick()
{
}

/**
 \brief Returns the inventory element ID of the placement.
 \return The ID, 0 without an ad object.
*/
// 0x834A4E68
unsigned int CMassiveAdObjectSubscriber::GetInvElementID()
{
    if (m_pMassiveAdObject)
    {
        return m_pMassiveAdObject->GetInvElementID();
    }

    return 0;
}

/**
 \brief Returns the creative ID of the media the placement shows.
 \return The ID, 0 without an ad object.
*/
// 0x834A4E88
unsigned int CMassiveAdObjectSubscriber::GetCrexID()
{
    if (m_pMassiveAdObject)
    {
        return m_pMassiveAdObject->GetCrexID();
    }

    return 0;
}

/**
 \brief Returns the media type of the creative the placement shows.
 \return The type, MAD_MEDIA_INVALID without an ad object.
*/
// 0x834A4EA0
__MAD_MEDIATYPE CMassiveAdObjectSubscriber::GetCrexAssetType()
{
    if (m_pMassiveAdObject)
    {
        return (__MAD_MEDIATYPE)m_pMassiveAdObject->GetAssetType();
    }

    return MAD_MEDIA_INVALID;
}

/**
 \brief Returns the file name of the creative the placement shows.
 \return The name, NULL without an ad object.
*/
// 0x834A4EB8
const char *CMassiveAdObjectSubscriber::GetCrexFileName()
{
    if (m_pMassiveAdObject)
    {
        return m_pMassiveAdObject->GetCrexFileName();
    }

    return 0;
}

/**
 \brief Default handler of downloaded media (the game overrides it): writes the data to
        DEFAULT_SAVE_PATH "<crex>_<name><extension>", the extension chosen by media type.
 \param pData       Media data (NULL: nothing is written).
 \param uLength     Media size in bytes.
 \param uMediaType  __MAD_MEDIATYPE of the media.
 \param uCrexID     Creative ID.
 \return            1.
*/
// 0x834A4ED0
int CMassiveAdObjectSubscriber::MediaDownloadComplete(const char *pData, const unsigned int uLength,
                                                      const unsigned int uMediaType, const unsigned int uCrexID)
{
    if (pData)
    {
        const char *szExtension = 0;
        switch (uMediaType)
        {
        case MAD_MEDIA_INVALID:
            break;
        case MAD_MEDIA_IMAGE_JPG:
            szExtension = ".jpg";
            break;
        case MAD_MEDIA_IMAGE_GIF:
            szExtension = ".gif";
            break;
        case MAD_MEDIA_IMAGE_PNG:
            szExtension = ".png";
            break;
        case MAD_MEDIA_IMAGE_BMP_24:
        case MAD_MEDIA_IMAGE_BMP_8:
        case MAD_MEDIA_IMAGE_BMP_16:
        case MAD_MEDIA_IMAGE_BMP_32:
            szExtension = ".bmp";
            break;
        case MAD_MEDIA_IMAGE_TGA:
            szExtension = ".tga";
            break;
        // Two cases with the same body: the binary's compare tree tests 6 and 7 one by one.
        case MAD_MEDIA_IMAGE_DXT1:
            szExtension = ".dds";
            break;
        case MAD_MEDIA_IMAGE_DXT5:
            szExtension = ".dds";
            break;
        case MAD_MEDIA_AUDIO_WAV:
            szExtension = ".wav";
            break;
        case MAD_MEDIA_MODEL_3DS:
            szExtension = ".3ds";
            break;
        default:
            szExtension = ".bin";
            break;
        }

        char szFileName[kMaxFileNameLength];
        _snprintf(szFileName, kMaxFileNameLength, "%s%d_%s%s", DEFAULT_SAVE_PATH, uCrexID, GetName(), szExtension);

        FILE *pFile = MassiveFileOpen(szFileName, "wb");
        if (pFile)
        {
            MassiveFileWrite(pData, 1, uLength, pFile);
            MassiveFileFlush(pFile);
            MassiveFileClose(pFile);
        }
    }

    return 1;
}

} // namespace MassiveAdClient3
