// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 LocateService request: asks the locate server for the zone, media and impression servers and the
/// session settings.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <string.h>

#include "RequestLocateService.h"
#include "AddressIndexPair.h"
#include "PortIndexPair.h"
#include "MassiveListNode.h"
#include "MassivePlatform.h"
#include "MassiveSystem.h"
#include "Log.h"

namespace MassiveAdClient3 {

// Block and field IDs of the locate service messages. A field is its one-byte ID followed by the value in network
// byte order; this request appends its fields, so each ID is written before its value.
enum
{
    kLocateServiceRequestBlockID = 0xC9,
    kLocateServiceResponseBlockID = 0xCA,
    kFieldAutoReportingTime = 0x0D,
    kFieldHashedHardwareID = 0x1D,
    kFieldImpressionServer = 0x22,
    kFieldMediaServer = 0x2D,
    kFieldServerConfigurableOptions = 0x3A,
    kFieldServerTime = 0x3B,
    kFieldSkuName = 0x3D,
    kFieldSkuVersion = 0x3E,
    kFieldZoneServer = 0x48,
    kFieldZoneServerPort = 0x49,
    kFieldMediaServerPort = 0x4A,
    kFieldImpressionServerPort = 0x4B,
    kFieldHeartbeatPeriod = 0x54,
    kRequiredResponseFields = 1,        // the server time
    kLocateServiceBufferSize = 0x100    // request and response buffer size
};

// Server indices of the address and port pairs (the low four bits of __MASSIVE_ENUM_REQUEST_TYPE).
enum
{
    kServerIndexZone = 3,
    kServerIndexMedia = 4,
    kServerIndexImpression = 5
};

char *CRequestLocateService::m_szRequestURL = "/adsrv/4/locateService";

/**
  \brief Creates an empty locate service request.
*/
// 0x834B13D8
CRequestLocateService::CRequestLocateService()
    : CRequestObject(REQUEST_TYPE_LOCATE_SERVICE, "RequestLocateService")
{
    m_u64ServerTime = 0;
    m_u16ServerConfigurableOptions = 0;
    m_u8AutoReportingTime = 0;
    m_bAutoReportingTimeSent = 0;
    m_u8HeartbeatPeriod = 0;
    m_bHeartbeatPeriodSent = 0;
}

/**
  \brief Writes the request: the SKU name and version and the MD5 of the hardware address; then the block header,
         without timestamp or signature (FinishBaseBlock).
  \param szSkuName     Game SKU name.
  \param szSkuVersion  Game SKU version.
*/
// 0x834B1510
void CRequestLocateService::WriteLocateServiceRequest(char *szSkuName, char *szSkuVersion)
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Request...");

    WriteU8(kFieldSkuName, 0);
    WriteString(szSkuName, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing SKU Name: %s", szSkuName);

    WriteU8(kFieldSkuVersion, 0);
    WriteString(szSkuVersion, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing SKU Version: %s", szSkuVersion);

    char *szHardwareAddress = NULL;
    CMassiveSystem *pSystem = CMassiveSystem::Instance();
    pSystem->GetHardwareAddress(&szHardwareAddress);

    unsigned int uLength;
    if (szHardwareAddress != NULL && (uLength = strlen(szHardwareAddress)) != 0)
    {
        char *szHashedHardwareID = CalculateMD5Hash(szHardwareAddress, uLength);
        WriteU8(kFieldHashedHardwareID, 0);
        WriteString(szHashedHardwareID, 0);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Hashed Hardware ID: %s", szHashedHardwareID);
        InternalFree(szHardwareAddress);
    }
    else
    {
        // An empty address is not freed.
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Could not get Hardware ID from system.");
    }

    FinishBaseBlock(kLocateServiceRequestBlockID, 0, 0);
}

/**
  \brief Reads the locate service response: the protocol version, then the response block with the zone, media and
         impression server addresses and ports (each added to the pair lists with its server index), the server time
         (the only required field), the server-configurable options, the auto reporting time and the heartbeat
         period. The response is not signed.
  \return 1 if the response was read, else 0 (also for a wrong block ID: no error block is parsed, and for a failed
          allocation).
*/
// 0x834B1668
int CRequestLocateService::Parse()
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
    if (uBlockID != kLocateServiceResponseBlockID)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Block ID of %d is not correct. Assuming its an error block.",
                  uBlockID);
        return 0;
    }

    unsigned int uBlockLength = ReadU32();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block Length: %d", uBlockLength);

    int iBlockStart = m_iReadWritePos;
    while ((unsigned int)(m_iReadWritePos - iBlockStart) < uBlockLength)
    {
        unsigned char uFieldID = ReadFieldID();
        switch (uFieldID)
        {
            case kFieldZoneServer:
            {
                char *szAddress = ReadString();
                if (szAddress == NULL)
                {
                    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                              "ALLOCATION Failed, could not allocate memory for Zone Server String");
                    return 0;
                }
                CAddressIndexPair *pPair = new CAddressIndexPair(szAddress, kServerIndexZone);
                if (pPair == NULL)
                {
                    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                              "ALLOCATION Failed, could not allocate memory for CAddressIndexPair for Zone Server");
                    return 0;
                }
                m_AddressIndexPairs.Append(new CMassiveListNode(pPair));
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Zone Server:%s", pPair->m_szAddress);
                InternalFree(szAddress);
                break;
            }

            case kFieldMediaServer:
            {
                char *szAddress = ReadString();
                if (szAddress == NULL)
                {
                    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                              "ALLOCATION Failed, could not allocate memory for Media Server String");
                    return 0;
                }
                CAddressIndexPair *pPair = new CAddressIndexPair(szAddress, kServerIndexMedia);
                if (pPair == NULL)
                {
                    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                              "ALLOCATION Failed, could not allocate memory for CAddressIndexPair for Media Server");
                    return 0;
                }
                m_AddressIndexPairs.Append(new CMassiveListNode(pPair));
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Media Server:%s", pPair->m_szAddress);
                InternalFree(szAddress);
                break;
            }

            case kFieldImpressionServer:
            {
                char *szAddress = ReadString();
                if (szAddress == NULL)
                {
                    // The binary logs the zone server's message here.
                    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                              "ALLOCATION Failed, could not allocate memory for Zone Server String");
                    return 0;
                }
                CAddressIndexPair *pPair = new CAddressIndexPair(szAddress, kServerIndexImpression);
                if (pPair == NULL)
                {
                    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                              "ALLOCATION Failed, could not allocate memory for CAddressIndexPair for Impression Server");
                    return 0;
                }
                m_AddressIndexPairs.Append(new CMassiveListNode(pPair));
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Impression Server:%s", pPair->m_szAddress);
                InternalFree(szAddress);
                break;
            }

            case kFieldServerTime:
                m_u64ServerTime = ReadU64();
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Server Time:%lu", m_u64ServerTime);
                uFieldCount++;
                break;

            case kFieldServerConfigurableOptions:
                m_u16ServerConfigurableOptions = ReadU16();
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Server Configurable Options:%u",
                          m_u16ServerConfigurableOptions);
                break;

            case kFieldAutoReportingTime:
                m_u8AutoReportingTime = ReadU8();
                m_bAutoReportingTimeSent = 1;
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Auto Reporting Time:%u", m_u8AutoReportingTime);
                break;

            case kFieldHeartbeatPeriod:
                m_u8HeartbeatPeriod = ReadU8();
                m_bHeartbeatPeriodSent = 1;
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Heartbeat Period:%u", m_u8HeartbeatPeriod);
                break;

            case kFieldZoneServerPort:
            {
                CPortIndexPair *pPair = new CPortIndexPair(ReadU16(), kServerIndexZone);
                if (pPair == NULL)
                {
                    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                              "ALLOCATION Failed, could not allocate memory for CPortIndexPair for Zone Port");
                    return 0;
                }
                m_PortIndexPairs.Append(new CMassiveListNode(pPair));
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Zone Server Port:%u", pPair->m_uPort);
                break;
            }

            case kFieldMediaServerPort:
            {
                CPortIndexPair *pPair = new CPortIndexPair(ReadU16(), kServerIndexMedia);
                if (pPair == NULL)
                {
                    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                              "ALLOCATION Failed, could not allocate memory for CPortIndexPair for Media Port");
                    return 0;
                }
                m_PortIndexPairs.Append(new CMassiveListNode(pPair));
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Media Server Port:%u", pPair->m_uPort);
                break;
            }

            case kFieldImpressionServerPort:
            {
                CPortIndexPair *pPair = new CPortIndexPair(ReadU16(), kServerIndexImpression);
                if (pPair == NULL)
                {
                    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                              "ALLOCATION Failed, could not allocate memory for CPortIndexPair for Impression Port");
                    return 0;
                }
                m_PortIndexPairs.Append(new CMassiveListNode(pPair));
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Impression Server Port:%u", pPair->m_uPort);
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

    if (uFieldCount == kRequiredResponseFields)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Response contains all of the required fields.");
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Response successfully read and parsed.");
        return 1;
    }

    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Response does not contain all of the required fields.");
    return 0;
}

/**
  \brief Appends the response's server addresses (CAddressIndexPair, still owned by this request) to a list.
  \param pList  The list to fill (nothing is done for NULL).
*/
// 0x834B1C68
void CRequestLocateService::GetResponseAddressIndexPairs(CMassiveList *pList)
{
    if (pList == NULL)
    {
        return;
    }

    pList->GoToStart();
    m_AddressIndexPairs.GoToStart();
    while (m_AddressIndexPairs.GetCurr() != NULL)
    {
        pList->Append(new CMassiveListNode(m_AddressIndexPairs.GetCurrData()));
        m_AddressIndexPairs.GoToNext();
    }
}

/**
  \brief Appends the response's server ports (CPortIndexPair, still owned by this request) to a list.
  \param pList  The list to fill (nothing is done for NULL).
*/
// 0x834B1CF0
void CRequestLocateService::GetResponsePortIndexPairs(CMassiveList *pList)
{
    if (pList == NULL)
    {
        return;
    }

    pList->GoToStart();
    m_PortIndexPairs.GoToStart();
    while (m_PortIndexPairs.GetCurr() != NULL)
    {
        pList->Append(new CMassiveListNode(m_PortIndexPairs.GetCurrData()));
        m_PortIndexPairs.GoToNext();
    }
}

/**
  \brief Allocates the request buffer, writes the request and marks it ready for Submit.
  \param pBuilder      The builder that receives the response (CMassiveClientCore).
  \param szSkuName     Game SKU name.
  \param szSkuVersion  Game SKU version.
  \return              MAD_INTERNAL_REQ_INVALID_PARAMETER without a builder, SKU name or SKU version,
                       MAD_INTERNAL_REQ_GENERAL_ERROR if the buffer could not be allocated, else MAD_INTERNAL_SUCCESS.
*/
// 0x834B1D78
__MAD_INTERNAL_ERROR CRequestLocateService::CreateRequest(CRequestBuilder *pBuilder, char *szSkuName,
                                                          char *szSkuVersion)
{
    if (pBuilder == NULL || szSkuName == NULL || szSkuVersion == NULL)
    {
        return MAD_INTERNAL_REQ_INVALID_PARAMETER;
    }

    if (CRequestObject::CreateRequest(pBuilder, kLocateServiceBufferSize, kLocateServiceBufferSize) !=
        MAD_INTERNAL_SUCCESS)
    {
        return MAD_INTERNAL_REQ_GENERAL_ERROR;
    }

    WriteLocateServiceRequest(szSkuName, szSkuVersion);
    SetStatus(REQUEST_STATUS_CREATED);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Created request successfully.");
    return MAD_INTERNAL_SUCCESS;
}

} // namespace MassiveAdClient3
