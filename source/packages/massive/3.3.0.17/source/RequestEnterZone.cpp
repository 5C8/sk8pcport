// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 EnterZone request: writes the enter zone block and reads the zone's inventory elements (ad
/// objects), orders and assets from the server's signed reply.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "RequestEnterZone.h"
#include "MassiveAdObject.h"
#include "MassiveAdObjectDynamic.h"
#include "MassiveAsset.h"
#include "MassiveOrder.h"
#include "MassiveListNode.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

// Block and field IDs of the enter zone messages. A field is its one-byte ID followed by the value in network byte
// order; blocks nest (the response block holds IE and order blocks, an order block holds asset blocks). The IE and
// asset blocks share the threshold and media type field IDs.
enum
{
    kEnterZoneRequestBlockID = 0xCD,
    kEnterZoneResponseBlockID = 0xCE,
    kIEBlockID = 0xDD,
    kAssetBlockID = 0xDE,
    kOrderBlockID = 0xE3,

    kFieldAssetCount = 0x01,            // order block
    kFieldAssetExpiration = 0x02,
    kFieldOrderFrequencyCap = 0x03,
    kFieldAssetHash = 0x04,
    kFieldAssetID = 0x05,
    kFieldAssetRotationDuration = 0x06,
    kFieldAssetSize = 0x07,
    kFieldAngleThreshold = 0x08,
    kFieldDistanceThreshold = 0x09,
    kFieldSizeThreshold = 0x0A,
    kFieldMediaType = 0x0B,             // IE media type, asset type
    kFieldAssetURL = 0x0C,
    kFieldBandwidthTotalSize = 0x10,
    kFieldBandwidthTotalTime = 0x11,
    kFieldBandwidthTotalItems = 0x12,
    kFieldOrderID = 0x13,
    kFieldCrexID = 0x15,
    kFieldSignature = 0x1E,             // HMAC-SHA1 signature: a 16-bit length (20) and the 20 bytes
    kFieldIEAdjustment = 0x23,          // read and logged only
    kFieldIEAssetArray = 0x24,
    kFieldIECount = 0x25,
    kFieldIEID = 0x26,
    kFieldIEName = 0x27,
    kFieldIERotationType = 0x28,
    kFieldMassivePlayerID = 0x2A,
    kFieldMassiveSessionID = 0x2B,
    kFieldIEPrimaryMatchListSize = 0x2E,
    kFieldZoneName = 0x47,
    kFieldOrderCount = 0x55,

    kSignatureLength = 20,
    kSignatureFieldSize = 2 + kSignatureLength,

    kRequiredResponseFields = 3,        // signature, IE count, order count
    kRequiredIEFields = 6,              // media type, asset array, ID, name, rotation type, primary match list size
    kRequiredAssetFields = 8,           // ID, Crex ID, URL, type, size, expiration, hash, rotation duration
    kRequiredOrderFields = 2,           // order ID, asset count

    kDefaultSizeThreshold = 100,
    kEnterZoneRequestSize = 0x100,
    kEnterZoneResponseSize = 0x400
};

// Default angle threshold of the IE and asset blocks when the block does not send one: cos(50 degrees).
#define DEFAULT_ANGLE_THRESHOLD 0.64278f

char *CRequestEnterZone::m_szRequestURL = "/adsrv/4/enterZone";

/**
  \brief Creates an empty enter zone request.
*/
// 0x834B5C68
CRequestEnterZone::CRequestEnterZone()
    : CRequestObject(REQUEST_TYPE_ENTER_ZONE, "RequestEnterZone"),
      m_uIECount(0),
      m_uAssetCount(0)
{
}

/**
  \brief Destroys the request; the ad objects, orders and assets it read belong to the zone manager by then (the
         lists only drop their nodes).
*/
// 0x834B5D00
CRequestEnterZone::~CRequestEnterZone()
{
}

/**
  \brief Writes the request: the zone name, the Massive player and session IDs and, when all three are non-zero, the
         client's bandwidth totals; then the block header with the timestamp and the signature (FinishBaseBlock).
  \param szZoneName   Name of the zone being entered.
  \param uTotalSize   Bytes downloaded.
  \param uTotalTime   Time the downloads took.
  \param uTotalItems  Number of downloads.
  \return             Always 1.
*/
// 0x834B5D58
int CRequestEnterZone::WriteEnterZoneRequest(char *szZoneName, unsigned int uTotalSize, unsigned int uTotalTime,
                                             unsigned short uTotalItems)
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Request...");

    WriteU8(kFieldZoneName, 0);
    WriteString(szZoneName, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Zone Name: %s", szZoneName);

    WriteU8(kFieldMassivePlayerID, 0);
    WriteU32(m_u32MassivePlayerID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Massive Player ID: %d", m_u32MassivePlayerID);

    WriteU8(kFieldMassiveSessionID, 0);
    WriteU32(m_u32MassiveSessionID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Massive Session ID: %d", m_u32MassiveSessionID);

    if (uTotalSize != 0 && uTotalTime != 0 && uTotalItems != 0)
    {
        WriteU8(kFieldBandwidthTotalSize, 0);
        WriteU32(uTotalSize, 0);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Bandwidth Total Size: %d", uTotalSize);

        WriteU8(kFieldBandwidthTotalTime, 0);
        WriteU32(uTotalTime, 0);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Bandwidth Total Time: %d", uTotalTime);

        WriteU8(kFieldBandwidthTotalItems, 0);
        WriteU16(uTotalItems, 0);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Bandwidth Total Items: %d", uTotalItems);
    }

    FinishBaseBlock(kEnterZoneRequestBlockID, 1, 1);
    return 1;
}

/**
  \brief Reads an inventory element block and creates its ad object: the media type picks the class (texture below
         MAD_MEDIA_VIDEO_START, then video, audio and model ranges), the rotation type MAO_ROTATION_TYPE_DYNAMIC its
         dynamic variant. The object gets the asset IDs and the primary match list size and is initialized.
  \return The ad object, NULL if a field could not be read, a required field is missing or creation failed.
*/
// 0x834B5F20
CMassiveAdObject *CRequestEnterZone::ReadIEBlock()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Inventory Element Block...");

    CMassiveAdObject *pMAO = NULL;
    char *szName = NULL;
    unsigned int uIEID = 0;
    unsigned short uRotationType = 0;
    unsigned short usThresholdSize = kDefaultSizeThreshold;
    unsigned char uPrimaryMatchListSize = 0;
    unsigned int *pAssetIDs = NULL;
    unsigned short uAssetIDCount = 0;
    unsigned int uMediaType = 0;
    float fThresholdAngle = DEFAULT_ANGLE_THRESHOLD;
    float fThresholdFalloff = 0.5f;
    unsigned char uFieldCount = 0;

    unsigned int uBlockLength = ReadU32();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block Length: %d", uBlockLength);

    int iBlockStart = m_iReadWritePos;
    while ((unsigned int)(m_iReadWritePos - iBlockStart) < uBlockLength)
    {
        unsigned char uFieldID = ReadFieldID();
        switch (uFieldID)
        {
        case kFieldIEAdjustment:
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Adjustment: %.2f", ReadFloat());
            break;

        case kFieldAngleThreshold:
            fThresholdAngle = ReadFloat();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Angle Threshold: %.2f", fThresholdAngle);
            break;

        case kFieldDistanceThreshold:
            fThresholdFalloff = ReadFloat();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Distance Threshold: %.2f", fThresholdFalloff);
            break;

        case kFieldSizeThreshold:
            usThresholdSize = ReadU16();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Size Threshold: %d", usThresholdSize);
            break;

        case kFieldIEAssetArray:
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Asset Array:");
            ReadU32Array(&pAssetIDs, &uAssetIDCount);
            // A non-empty array that could not be allocated does not count.
            if (pAssetIDs != NULL || uAssetIDCount == 0)
            {
                DumpU32Array(pAssetIDs, uAssetIDCount);
                uFieldCount++;
            }
            break;

        case kFieldIEName:
            szName = ReadString();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Name: %s", szName);
            uFieldCount++;
            break;

        case kFieldIEID:
            uIEID = ReadU32();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE ID: %d", uIEID);
            uFieldCount++;
            break;


        case kFieldMediaType:
            uMediaType = ReadU32();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Media Type: %d", uMediaType);
            uFieldCount++;
            break;

        case kFieldIERotationType:
            uRotationType = ReadU16();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Rotation Type: %d", uRotationType);
            uFieldCount++;
            break;

        case kFieldIEPrimaryMatchListSize:
            uPrimaryMatchListSize = ReadU8();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Primary Match List Size: %d", uPrimaryMatchListSize);
            uFieldCount++;
            break;

        default:
            if (!SkipField(uFieldID))
            {
                return NULL;
            }
            break;
        }
    }

    if (uFieldCount == kRequiredIEFields)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Block contains all of the required fields.");
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Done Reading Inventory Element Block...");

        // The ad objects get their zone manager later (GetMAOs). The dynamic texture and video constructors take
        // the thresholds from their own (still unset) members, as the binary does.
        if (uMediaType < MAD_MEDIA_VIDEO_START)
        {
            if (uRotationType == MAO_ROTATION_TYPE_DYNAMIC)
            {
                pMAO = new CMassiveAdObjectTextureDynamic(szName, uIEID, usThresholdSize, fThresholdAngle,
                                                          (__MAO_ROTATION_TYPE)uRotationType, NULL);
            }
            else
            {
                pMAO = new CMassiveAdObjectTexture(szName, uIEID, usThresholdSize, fThresholdAngle,
                                                   (__MAO_ROTATION_TYPE)uRotationType, NULL);
            }
        }
        else if (uMediaType > MAD_MEDIA_VIDEO_START && uMediaType < MAD_MEDIA_AUDIO_START)
        {
            if (uRotationType == MAO_ROTATION_TYPE_DYNAMIC)
            {
                pMAO = new CMassiveAdObjectVideoDynamic(szName, uIEID, usThresholdSize, fThresholdAngle,
                                                        fThresholdFalloff, (__MAO_ROTATION_TYPE)uRotationType, NULL);
            }
            else
            {
                pMAO = new CMassiveAdObjectVideo(szName, uIEID, usThresholdSize, fThresholdAngle, fThresholdFalloff,
                                                 (__MAO_ROTATION_TYPE)uRotationType, NULL);
            }
        }
        else if (uMediaType > MAD_MEDIA_AUDIO_START && uMediaType < MAD_MEDIA_3DOBJ_START)
        {
            if (uRotationType == MAO_ROTATION_TYPE_DYNAMIC)
            {
                pMAO = new CMassiveAdObjectAudioDynamic(szName, uIEID, fThresholdFalloff,
                                                        (__MAO_ROTATION_TYPE)uRotationType, NULL);
            }
            else
            {
                pMAO = new CMassiveAdObjectAudio(szName, uIEID, fThresholdFalloff, (__MAO_ROTATION_TYPE)uRotationType,
                                                 NULL);
            }
        }
        else if (uMediaType > MAD_MEDIA_3DOBJ_START)
        {
            if (uRotationType == MAO_ROTATION_TYPE_DYNAMIC)
            {
                pMAO = new CMassiveAdObjectModelDynamic(szName, uIEID, usThresholdSize,
                                                        (__MAO_ROTATION_TYPE)uRotationType, NULL);
            }
            else
            {
                pMAO = new CMassiveAdObjectModel(szName, uIEID, usThresholdSize, (__MAO_ROTATION_TYPE)uRotationType,
                                                 NULL);
            }
        }
        else
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "MAO media type not recognized.  Can not create MAO.");
        }

        if (pMAO != NULL)
        {
            for (unsigned short i = 0; i < uAssetIDCount; i++)
            {
                pMAO->AssetIDAdd(pAssetIDs[i]);
            }
            pMAO->SetActiveAssetCount(uPrimaryMatchListSize);
            pMAO->Initialize();
        }
        else
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "MAO creation failed.");
        }

        // The ad object copied the name and the asset IDs.
        if (pAssetIDs != NULL)
        {
            InternalFree(pAssetIDs);
        }
        if (szName != NULL)
        {
            InternalFree(szName);
        }

        return pMAO;
    }

    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "IE Block does not contain all of the required fields.");
    return NULL;
}

/**
  \brief Reads an asset block and creates the asset.
  \return The asset, NULL if a field could not be read or a required field is missing.
*/
// 0x834B6598
CMassiveAsset *CRequestEnterZone::ReadAssetBlock()
{
    unsigned char uFieldCount = 0;
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Asset Block...");

    unsigned int uAssetID = 0;
    unsigned int uCrexID = 0;
    unsigned int uSize = 0;
    unsigned int uAssetType = 0;
    unsigned __int64 uExpiration = 0;
    unsigned int uTimeRotateDuration = 0;
    char *szURL = NULL;
    float fThresholdAngle = DEFAULT_ANGLE_THRESHOLD;
    float fThresholdFalloff = 1.0f;
    unsigned short usThresholdSize = kDefaultSizeThreshold;

    unsigned int uBlockLength = ReadU32();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block Length: %d", uBlockLength);

    signed char *pMD5Hash = NULL;
    unsigned short uHashLength = 0;

    int iBlockStart = m_iReadWritePos;
    while ((unsigned int)(m_iReadWritePos - iBlockStart) < uBlockLength)
    {
        unsigned char uFieldID = ReadFieldID();
        switch (uFieldID)
        {
        case kFieldAssetID:
            uAssetID = ReadU32();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset ID: %d", uAssetID);
            uFieldCount++;
            break;

        case kFieldCrexID:
            uCrexID = ReadU32();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Crex ID: %d", uCrexID);
            uFieldCount++;
            break;

        case kFieldAssetURL:
            szURL = ReadString();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset URL: %s", szURL);
            uFieldCount++;
            break;

        case kFieldMediaType:
            uAssetType = ReadU32();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Type: %d", uAssetType);
            uFieldCount++;
            break;

        case kFieldAssetSize:
            uSize = ReadU32();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Size: %d", uSize);
            uFieldCount++;
            break;

        case kFieldAssetExpiration:
            uExpiration = ReadU64();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Expiration: %I64d", uExpiration);
            uFieldCount++;
            break;

        case kFieldAssetHash:
            ReadByteArray(&pMD5Hash, &uHashLength);
            if (pMD5Hash != NULL)
            {
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Hash:");
                DumpByteArray(pMD5Hash, uHashLength);
                uFieldCount++;
            }
            break;

        case kFieldAssetRotationDuration:
            uTimeRotateDuration = ReadU32();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Rotation Duration: %d", uTimeRotateDuration);
            uFieldCount++;
            break;

        case kFieldAngleThreshold:
            fThresholdAngle = ReadFloat();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Angle Threshold: %f", fThresholdAngle);
            break;

        case kFieldDistanceThreshold:
            fThresholdFalloff = ReadFloat();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Distance Threshold: %f", fThresholdFalloff);
            break;

        case kFieldSizeThreshold:
            usThresholdSize = ReadU16();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Size Threshold: %d", usThresholdSize);
            break;

        default:
            if (!SkipField(uFieldID))
            {
                return NULL;
            }
            break;
        }
    }

    if (uFieldCount == kRequiredAssetFields)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Block contains all of the required fields.");

        CMassiveAsset *pAsset = new CMassiveAsset(uAssetID, uCrexID, uAssetType, uSize, uTimeRotateDuration,
                                                  uExpiration, 0, 0, usThresholdSize, fThresholdAngle,
                                                  fThresholdFalloff, szURL, pMD5Hash);

        // The asset copied the URL and the hash.
        if (szURL != NULL)
        {
            InternalFree(szURL);
        }
        if (pMD5Hash != NULL)
        {
            InternalFree(pMD5Hash);
        }

        return pAsset;
    }

    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Asset Block does not contain all of the required fields.");
    return NULL;
}

/**
  \brief Appends the assets the response listed to a list (the list is not emptied first).
  \param pAssetList  The list (the zone manager's).
*/
// 0x834B6958
void CRequestEnterZone::GetAssets(CMassiveList *pAssetList)
{
    if (pAssetList == NULL)
    {
        return;
    }

    pAssetList->GoToStart();
    for (m_AssetList.GoToStart(); m_AssetList.GetCurr() != NULL; m_AssetList.GoToNext())
    {
        pAssetList->Append(new CMassiveListNode(m_AssetList.GetCurrData()));
    }
}

/**
  \brief Appends the orders the response listed to a list.
  \param pOrderList  The list (the zone manager's).
*/
// 0x834B69E0
void CRequestEnterZone::GetOrders(CMassiveList *pOrderList)
{
    if (pOrderList == NULL)
    {
        return;
    }

    pOrderList->GoToStart();
    for (m_OrderList.GoToStart(); m_OrderList.GetCurr() != NULL; m_OrderList.GoToNext())
    {
        pOrderList->Append(new CMassiveListNode(m_OrderList.GetCurrData()));
    }
}

/**
  \brief Appends the ad objects the response listed to a list and gives each its zone manager.
  \param pMAOList      The list (the zone manager's).
  \param pZoneManager  The zone manager.
*/
// 0x834B6A68
void CRequestEnterZone::GetMAOs(CMassiveList *pMAOList, CMassiveZoneManager *pZoneManager)
{
    if (pMAOList == NULL)
    {
        return;
    }

    pMAOList->GoToStart();
    for (m_MAOList.GoToStart(); m_MAOList.GetCurr() != NULL; m_MAOList.GoToNext())
    {
        pMAOList->Append(new CMassiveListNode(m_MAOList.GetCurrData()));
        // Append leaves the destination's cursor on the new node.
        ((CMassiveAdObject *)pMAOList->GetCurrData())->SetZoneManager(pZoneManager);
    }
}

/**
  \brief Allocates the request buffer, writes the request and marks it ready for Submit.
  \param pBuilder     The builder that receives the response (the zone's CMassiveZoneManager).
  \param szZoneName   Name of the zone being entered.
  \param uTotalSize   Bytes downloaded.
  \param uTotalTime   Time the downloads took.
  \param uTotalItems  Number of downloads.
  \return             MAD_INTERNAL_REQ_INVALID_PARAMETER without a builder or zone name, else MAD_INTERNAL_SUCCESS (a
                      failed buffer allocation is not checked).
*/
// 0x834B6C98
__MAD_INTERNAL_ERROR CRequestEnterZone::CreateRequest(CRequestBuilder *pBuilder, char *szZoneName,
                                                      unsigned int uTotalSize, unsigned int uTotalTime,
                                                      unsigned short uTotalItems)
{
    if (pBuilder == NULL || szZoneName == NULL)
    {
        return MAD_INTERNAL_REQ_INVALID_PARAMETER;
    }

    CRequestObject::CreateRequest(pBuilder, kEnterZoneRequestSize, kEnterZoneResponseSize);
    WriteEnterZoneRequest(szZoneName, uTotalSize, uTotalTime, uTotalItems);
    SetStatus(REQUEST_STATUS_CREATED);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Created Request successfully.");
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Reads an order block: the order's fields and its asset blocks. The assets go into the request's asset list
         and are attached to the order.
  \return The order, NULL if a block could not be read, a required field is missing or the asset count does not
          match the asset blocks.
*/
// 0x834B6D20
CMassiveOrder *CRequestEnterZone::ReadOrderBlock()
{
    unsigned char uFieldCount = 0;
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Order Block...");

    unsigned int uOrderID = 0;
    unsigned int uFrequencyCap = 0;
    unsigned short uAssetCount = 0;
    CMassiveList orderAssets;           // this order's assets, to attach them once the order exists

    unsigned int uBlockLength = ReadU32();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block Length: %d", uBlockLength);

    unsigned short uAssetsRead = 0;
    int iBlockStart = m_iReadWritePos;
    while ((unsigned int)(m_iReadWritePos - iBlockStart) < uBlockLength)
    {
        unsigned char uFieldID = ReadFieldID();
        switch (uFieldID)
        {
        case kAssetBlockID:
        {
            CMassiveAsset *pAsset = ReadAssetBlock();
            if (pAsset == NULL || pAsset->IsState(STATE_ERROR))
            {
                return NULL;
            }
            m_AssetList.Append(new CMassiveListNode(pAsset));
            orderAssets.Append(new CMassiveListNode(pAsset));
            uAssetsRead++;
            break;
        }

        case kFieldOrderID:
            uOrderID = ReadU32();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Order ID: %d", uOrderID);
            uFieldCount++;
            break;

        case kFieldOrderFrequencyCap:
            uFrequencyCap = ReadU32();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Order Frequency Cap: %d", uFrequencyCap);
            break;

        case kFieldAssetCount:
            uAssetCount = ReadU16();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Asset Count: %d", uAssetCount);
            uFieldCount++;
            break;

        default:
            if (!SkipField(uFieldID))
            {
                return NULL;
            }
            break;
        }
    }

    if (uFieldCount != kRequiredOrderFields || uAssetCount != uAssetsRead)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Order Block does not contain all of the required fields.");
        return NULL;
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Order Block contains all of the required fields.");

    CMassiveOrder *pOrder = new CMassiveOrder(uOrderID, uFrequencyCap);
    if (pOrder == NULL)
    {
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Allocation failed for Order");
        return NULL;
    }

    for (orderAssets.GoToStart(); orderAssets.GetCurr() != NULL; orderAssets.GoToNext())
    {
        CMassiveAsset *pAsset = (CMassiveAsset *)orderAssets.GetCurrData();
        if (pAsset != NULL)
        {
            pAsset->SetOrder(pOrder);
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Attached Asset(%d) to Order(%d)", pAsset->GetID(),
                      pOrder->GetID());
        }
    }

    return pOrder;
}

/**
  \brief Reads the enter zone response: the protocol version, then the response block with the IE and order counts,
         the IE and order blocks and the HMAC signature; the counts must match the blocks read and the signature
         must verify.
  \return 1 if the response was read and verified, else 0.
*/
// 0x834B6FE8
int CRequestEnterZone::Parse()
{
    unsigned char uFieldCount = 0;

    ResetReadWritePos();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Response...");
    if (!ReadRemoveVerifyProtocolVersion())
    {
        return 0;
    }

    unsigned char uBlockID = ReadFieldID();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block ID: %d", uBlockID);
    if (uBlockID != kEnterZoneResponseBlockID)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Block ID of %d is not correct. Assuming its an error block.",
                  uBlockID);
        return ParseErrorBlock();
    }

    unsigned int uBlockLength = ReadU32();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block Length: %d", uBlockLength);

    int iBlockStart = m_iReadWritePos;
    unsigned short uIEsRead = 0;
    unsigned short uOrdersRead = 0;
    while ((unsigned int)(m_iReadWritePos - iBlockStart) < uBlockLength)
    {
        unsigned char uFieldID = ReadFieldID();
        switch (uFieldID)
        {
        case kFieldSignature:
            // ReadRemoveSignature takes the field out of the buffer, so the block shrinks by its size.
            ReadRemoveSignature();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading HMAC Signature:");
            DumpByteArray(m_pSignature, kSignatureLength);
            uBlockLength -= kSignatureFieldSize;
            uFieldCount++;
            break;

        case kFieldIECount:
            m_uIECount = ReadU16();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "IE Count: %d", m_uIECount);
            uFieldCount++;
            break;

        case kFieldOrderCount:
            m_uOrderCount = ReadU16();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Order Count: %d", m_uOrderCount);
            uFieldCount++;
            break;

        case kIEBlockID:
        {
            CMassiveAdObject *pMAO = ReadIEBlock();
            if (pMAO == NULL || pMAO->IsState(STATE_ERROR))
            {
                return 0;
            }
            m_MAOList.Append(new CMassiveListNode(pMAO));
            uIEsRead++;
            break;
        }

        case kOrderBlockID:
        {
            CMassiveOrder *pOrder = ReadOrderBlock();
            if (pOrder == NULL || pOrder->IsState(STATE_ERROR))
            {
                return 0;
            }
            m_OrderList.Append(new CMassiveListNode(pOrder));
            uOrdersRead++;
            break;
        }

        default:
            if (!SkipField(uFieldID))
            {
                return 0;
            }
            break;
        }
    }

    if (uFieldCount == kRequiredResponseFields && m_uIECount == uIEsRead && m_uOrderCount == uOrdersRead)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Response contains all of the required fields.");
        if (VerifyHMACSignature())
        {
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Response successfully read and parsed.");
            return 1;
        }
    }
    else
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Response does not contain all of the required fields.");
    }
    return 0;
}

} // namespace MassiveAdClient3
