// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 OpenSession request: writes the open session block and reads the player and session IDs (and the
/// zone names) from the server's signed reply.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <string.h>

#include "RequestOpenSession.h"
#include "massiveclientcore.h"
#include "MassivePlatform.h"
#include "MassiveSystem.h"
#include "Log.h"

namespace MassiveAdClient3 {

// Block and field IDs of the open session messages. A field is its one-byte ID followed by the value in network byte
// order; this request appends its fields, so each ID is written before its value.
enum
{
    kOpenSessionRequestBlockID = 0xCB,
    kOpenSessionResponseBlockID = 0xCC,
    kFieldClientVersion = 0x16,
    kFieldMultiplayerGuid = 0x1C,
    kFieldHashedHardwareID = 0x1D,
    kFieldSignature = 0x1E,             // HMAC-SHA1 signature: a 16-bit length (20) and the 20 bytes
    kFieldMassivePlayerID = 0x2A,
    kFieldMassiveSessionID = 0x2B,
    kFieldSessionType = 0x3C,
    kFieldSkuName = 0x3D,
    kFieldSkuVersion = 0x3E,
    kFieldThirdPartyID = 0x41,
    kFieldThirdPartyService = 0x42,
    kFieldVerificationToken = 0x44,
    kFieldZoneName = 0x47,
    kSignatureLength = 20,
    kSignatureFieldSize = 2 + kSignatureLength,
    kRequiredResponseFields = 3,        // the signature, the session ID and the player ID
    kOpenSessionBufferSize = 0x200      // request and response buffer size
};

// Version of this library, sent to the server.
#define MASSIVE_ADCLIENT_VERSION "3.3.0.17"

char *CRequestOpenSession::m_szRequestURL = "/adsrv/4/openSession";

/**
  \brief Creates an empty open session request.
*/
// 0x834B2F10
CRequestOpenSession::CRequestOpenSession()
    : CRequestObject(REQUEST_TYPE_OPEN_SESSION, "RequestOpenSession")
{
    m_u32ResponsePlayerID = 0;
    m_u32ResponseSessionID = 0;
}

/**
  \brief Reads the open session response: the protocol version, then the response block with the Massive session and
         player IDs, the HMAC signature (all three required) and any number of zone names, which go to the client
         core's zone name list; the signature must verify.
  \return 1 if the response was read and verified, else 0 (also for a wrong block ID: no error block is parsed).
*/
// 0x834B2FE0
int CRequestOpenSession::Parse()
{
    unsigned char uFieldCount = 0;

    ResetReadWritePos();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Open Session Response...");
    if (!ReadRemoveVerifyProtocolVersion())
    {
        return 0;
    }

    unsigned char uBlockID = ReadFieldID();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block ID: %d", uBlockID);
    if (uBlockID != kOpenSessionResponseBlockID)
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
            case kFieldZoneName:
            {
                char *szZoneName = ReadString();
                if (szZoneName != NULL)
                {
                    CMassiveClientCore::Instance()->ZoneNameAdd(szZoneName);
                    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Zone Name: %s", szZoneName);
                    InternalFree(szZoneName);
                }
                break;
            }

            case kFieldMassiveSessionID:
                m_u32ResponseSessionID = ReadU32();
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Massive Session ID: %d", m_u32ResponseSessionID);
                uFieldCount++;
                break;

            case kFieldSignature:
                // ReadRemoveSignature takes the field out of the buffer, so the block shrinks by its size.
                ReadRemoveSignature();
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading HMAC Signature:");
                DumpByteArray(m_pSignature, kSignatureLength);
                uBlockLength -= kSignatureFieldSize;
                uFieldCount++;
                break;

            case kFieldMassivePlayerID:
                m_u32ResponsePlayerID = ReadU32();
                CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Massive Player ID: %d", m_u32ResponsePlayerID);
                uFieldCount++;
                break;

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

/**
  \brief Writes the request: a new random verification token (kept as the HMAC key), then the SKU name and version,
         the session type, the third-party ID and service when set, the multiplayer GUID for a multiplayer session,
         the token, the MD5 of the hardware address when asked for, and the library version; then the block header
         with the timestamp and the signature (FinishBaseBlock).
  \param szSkuName          Game SKU name.
  \param szSkuVersion       Game SKU version.
  \param eSessionType       Single or multiplayer session.
  \param bSendHardwareID    Non-zero to send the hashed hardware address.
  \param szMultiplayerGuid  GUID of the multiplayer session, or NULL.
*/
// 0x834B3228
void CRequestOpenSession::WriteOpenSessionRequest(char *szSkuName, char *szSkuVersion,
                                                  _MASSIVE_ENUM_SESSION_TYPE eSessionType, int bSendHardwareID,
                                                  char *szMultiplayerGuid)
{
    MassivePRNG(m_arbyVerificationToken);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Request...");

    WriteU8(kFieldSkuName, 0);
    WriteString(szSkuName, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing SKU Name: %s", szSkuName);

    WriteU8(kFieldSkuVersion, 0);
    WriteString(szSkuVersion, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing SKU Version: %s", szSkuVersion);

    WriteU8(kFieldSessionType, 0);
    WriteU8((unsigned char)eSessionType, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Session Type: %d", eSessionType);

    if (m_szThirdPartyID != NULL)
    {
        WriteU8(kFieldThirdPartyID, 0);
        WriteString(m_szThirdPartyID, 0);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing UnHashed Third Party ID: %s", m_szThirdPartyID);
    }
    else
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "No Third Party ID Set");
    }

    if (m_szThirdPartyService != NULL)
    {
        WriteU8(kFieldThirdPartyService, 0);
        WriteString(m_szThirdPartyService, 0);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Third Party Service Name: %s", m_szThirdPartyService);
    }
    else
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "No Third Party Service Set");
    }

    if (eSessionType == SESSION_TYPE_MULTIPLAYER)
    {
        if (szMultiplayerGuid != NULL)
        {
            WriteU8(kFieldMultiplayerGuid, 0);
            WriteString(szMultiplayerGuid, 0);
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Multiplayer GUID: %s", szMultiplayerGuid);
        }
        else
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "No Multiplayer GUID supplied for Multiplayer Session.");
        }
    }

    WriteU8(kFieldVerificationToken, 0);
    WriteString(m_arbyVerificationToken, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Token: <Not showing for security reasons>");

    if (bSendHardwareID)
    {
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
    }

    WriteU8(kFieldClientVersion, 0);
    WriteString(MASSIVE_ADCLIENT_VERSION, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing AdClient Version: %s", MASSIVE_ADCLIENT_VERSION);

    FinishBaseBlock(kOpenSessionRequestBlockID, 1, 1);
}

/**
  \brief Allocates the request buffer, writes the request and marks it ready for Submit.
  \param pBuilder           The builder that receives the response (CMassiveClientCore).
  \param szSkuName          Game SKU name.
  \param szSkuVersion       Game SKU version.
  \param eSessionType       Single or multiplayer session.
  \param szMultiplayerGuid  GUID of the multiplayer session, or NULL.
  \param bSendHardwareID    Non-zero to send the hashed hardware address.
  \return                   MAD_INTERNAL_REQ_INVALID_PARAMETER without a builder, SKU name or SKU version, else
                            MAD_INTERNAL_SUCCESS (a failed buffer allocation is not checked).
*/
// 0x834B3570
__MAD_INTERNAL_ERROR CRequestOpenSession::CreateRequest(CRequestBuilder *pBuilder, char *szSkuName,
                                                        char *szSkuVersion, _MASSIVE_ENUM_SESSION_TYPE eSessionType,
                                                        char *szMultiplayerGuid, int bSendHardwareID)
{
    if (pBuilder == NULL || szSkuName == NULL || szSkuVersion == NULL)
    {
        return MAD_INTERNAL_REQ_INVALID_PARAMETER;
    }

    CRequestObject::CreateRequest(pBuilder, kOpenSessionBufferSize, kOpenSessionBufferSize);
    WriteOpenSessionRequest(szSkuName, szSkuVersion, eSessionType, bSendHardwareID, szMultiplayerGuid);
    SetStatus(REQUEST_STATUS_CREATED);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Created Request successfully.");
    return MAD_INTERNAL_SUCCESS;
}

} // namespace MassiveAdClient3
