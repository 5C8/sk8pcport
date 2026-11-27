// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 CloseSession request: writes the close session block and checks the server's signed reply.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "RequestCloseSession.h"
#include "Log.h"

namespace MassiveAdClient3 {

// Block and field IDs of the close session messages. A field is its one-byte ID followed by the value in network
// byte order; the request's fields are prepended, so each ID is written after its value.
enum
{
    kCloseSessionRequestBlockID = 0xD1,
    kCloseSessionResponseBlockID = 0xD2,
    kFieldSignature = 0x1E,             // HMAC-SHA1 signature: a 16-bit length (20) and the 20 bytes
    kFieldMassivePlayerID = 0x2A,
    kFieldMassiveSessionID = 0x2B,
    kSignatureLength = 20,
    kSignatureFieldSize = 2 + kSignatureLength,
    kRequiredResponseFields = 1,        // the signature
    kCloseSessionBufferSize = 0x100     // request and response buffer size
};

char *CRequestCloseSession::m_szRequestURL = "/adsrv/4/closeSession";

/**
  \brief Creates an empty close session request.
*/
// 0x834B0F70
CRequestCloseSession::CRequestCloseSession()
    : CRequestObject(REQUEST_TYPE_CLOSE_SESSION, "RequestCloseSession")
{
}

/**
  \brief Reads the close session response: the protocol version, then the response block, whose only required field
         is the HMAC signature; the signature must verify.
  \return 1 if the response was read and verified, else 0.
*/
// 0x834B1030
int CRequestCloseSession::Parse()
{
    unsigned char uFieldCount = 0;

    ResetReadWritePos();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Close Session Response...");
    if (!ReadRemoveVerifyProtocolVersion())
    {
        return 0;
    }

    unsigned char uBlockID = ReadFieldID();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block ID: %d", uBlockID);
    if (uBlockID != kCloseSessionResponseBlockID)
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
  \brief Writes the request: the Massive session and player IDs, then the block header with the timestamp and the
         signature (FinishBaseBlock).
*/
// 0x834B11D0
void CRequestCloseSession::WriteCloseSessionRequest()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Request...");

    WriteU32(m_u32MassiveSessionID, 1);
    WriteU8(kFieldMassiveSessionID, 1);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Massive Session ID: %d", m_u32MassiveSessionID);

    WriteU32(m_u32MassivePlayerID, 1);
    WriteU8(kFieldMassivePlayerID, 1);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Massive Player ID: %d", m_u32MassivePlayerID);

    FinishBaseBlock(kCloseSessionRequestBlockID, 1, 1);
}

/**
  \brief Allocates the request buffer, writes the request and marks it ready for Submit.
  \param pBuilder  The builder that receives the response (CMassiveClientCore).
  \return          MAD_INTERNAL_REQ_INVALID_PARAMETER without a builder, else MAD_INTERNAL_SUCCESS (a failed buffer
                   allocation is not checked).
*/
// 0x834B12A0
__MAD_INTERNAL_ERROR CRequestCloseSession::CreateRequest(CRequestBuilder *pBuilder)
{
    if (pBuilder == NULL)
    {
        return MAD_INTERNAL_REQ_INVALID_PARAMETER;
    }

    CRequestObject::CreateRequest(pBuilder, kCloseSessionBufferSize, kCloseSessionBufferSize);
    WriteCloseSessionRequest();
    SetStatus(REQUEST_STATUS_CREATED);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Created Request SessionID=%d PlayerID=%d", m_u32MassiveSessionID,
              m_u32MassivePlayerID);
    return MAD_INTERNAL_SUCCESS;
}

} // namespace MassiveAdClient3
