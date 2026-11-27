// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 ExitZone request: writes the exit zone block and checks the server's signed reply.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "RequestExitZone.h"
#include "Log.h"

namespace MassiveAdClient3 {

// Block and field IDs of the exit zone messages. A field is its one-byte ID followed by the value in network
// byte order; this request appends its fields, so each ID is written before its value.
enum
{
    kExitZoneRequestBlockID = 0xCF,
    kExitZoneResponseBlockID = 0xD0,
    kFieldBandwidthTotalSize = 0x10,
    kFieldBandwidthTotalTime = 0x11,
    kFieldBandwidthTotalItems = 0x12,
    kFieldSignature = 0x1E,             // HMAC-SHA1 signature: a 16-bit length (20) and the 20 bytes
    kFieldMassivePlayerID = 0x2A,
    kFieldMassiveSessionID = 0x2B,
    kFieldZoneName = 0x47,
    kSignatureLength = 20,
    kSignatureFieldSize = 2 + kSignatureLength,
    kRequiredResponseFields = 1,        // the signature
    kExitZoneBufferSize = 0x100         // request and response buffer size
};

char *CRequestExitZone::m_szRequestURL = "/adsrv/4/exitZone";

/**
  \brief Creates an empty exit zone request.
*/
// 0x834B72C8
CRequestExitZone::CRequestExitZone()
    : CRequestObject(REQUEST_TYPE_EXIT_ZONE, "RequestExitZone")
{
}

/**
  \brief Writes the request: the zone name, the Massive player and session IDs and, when all three are non-zero, the
         zone's bandwidth totals; then the block header with the timestamp and the signature (FinishBaseBlock).
  \param szZoneName   Name of the zone being left.
  \param uTotalSize   Bytes downloaded in the zone.
  \param uTotalTime   Time the downloads took.
  \param uTotalItems  Number of downloads.
  \return             Always 1.
*/
// 0x834B7388
int CRequestExitZone::WriteExitZoneRequest(char *szZoneName, unsigned int uTotalSize, unsigned int uTotalTime,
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

    FinishBaseBlock(kExitZoneRequestBlockID, 1, 1);
    return 1;
}

/**
  \brief Reads the exit zone response: the protocol version, then the response block, whose only required field
         is the HMAC signature; the signature must verify.
  \return 1 if the response was read and verified, else 0.
*/
// 0x834B7550
int CRequestExitZone::Parse()
{
    unsigned char uFieldCount = 0;

    ResetReadWritePos();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading ExitZone Response...");
    if (!ReadRemoveVerifyProtocolVersion())
    {
        return 0;
    }

    unsigned char uBlockID = ReadFieldID();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block ID: %d", uBlockID);
    if (uBlockID != kExitZoneResponseBlockID)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Block ID of %d is not correct. Assuming its an error block.",
                  uBlockID);
        return ParseErrorBlock();
    }

    unsigned int uBlockLength = ReadU32();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block Length: %d", uBlockLength);

    int iBlockStart = m_iReadWritePos;
    while ((unsigned int)(m_iReadWritePos - iBlockStart) < uBlockLength)
    {
        unsigned char uFieldID = ReadFieldID();
        if (uFieldID != kFieldSignature)
        {
            if (!SkipField(uFieldID))
            {
                return 0;
            }
        }
        else
        {
            // ReadRemoveSignature takes the field out of the buffer, so the block shrinks by its size.
            ReadRemoveSignature();
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading HMAC Signature:");
            DumpByteArray(m_pSignature, kSignatureLength);
            uBlockLength -= kSignatureFieldSize;
            uFieldCount++;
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
  \brief Allocates the request buffer, writes the request and marks it ready for Submit.
  \param pBuilder     The builder that receives the response (the zone's CMassiveZoneManager).
  \param szZoneName   Name of the zone being left.
  \param uTotalSize   Bytes downloaded in the zone.
  \param uTotalTime   Time the downloads took.
  \param uTotalItems  Number of downloads.
  \return             MAD_INTERNAL_REQ_INVALID_PARAMETER without a builder or zone name, else MAD_INTERNAL_SUCCESS (a
                      failed buffer allocation is not checked).
*/
// 0x834B76F0
__MAD_INTERNAL_ERROR CRequestExitZone::CreateRequest(CRequestBuilder *pBuilder, char *szZoneName,
                                                     unsigned int uTotalSize, unsigned int uTotalTime,
                                                     unsigned short uTotalItems)
{
    if (pBuilder == NULL || szZoneName == NULL)
    {
        return MAD_INTERNAL_REQ_INVALID_PARAMETER;
    }

    CRequestObject::CreateRequest(pBuilder, kExitZoneBufferSize, kExitZoneBufferSize);
    WriteExitZoneRequest(szZoneName, uTotalSize, uTotalTime, uTotalItems);
    SetStatus(REQUEST_STATUS_CREATED);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Created Request Zone=%s", szZoneName);
    return MAD_INTERNAL_SUCCESS;
}

} // namespace MassiveAdClient3
