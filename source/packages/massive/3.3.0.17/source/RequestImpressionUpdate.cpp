// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 ImpressionUpdate request: the report blocks the assets append and the server's signed reply.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "RequestImpressionUpdate.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

// Block and field IDs of the impression update messages. A field is its one-byte ID followed by the value in
// network byte order. The player and session IDs are prepended (value first, then the ID in front of it); the
// report blocks and the counts are appended.
enum
{
    kImpressionUpdateRequestBlockID = 0xD3,
    kImpressionUpdateResponseBlockID = 0xD4,
    kReportBlockID = 0xDF,              // one texture, video, audio or model report
    kInteractionBlockID = 0xE0,         // one interaction report

    kFieldCrexID = 0x15,
    kFieldSignature = 0x1E,             // HMAC-SHA1 signature: a 16-bit length (20) and the 20 bytes
    kFieldInteractionType = 0x1F,
    kFieldInteractionCount = 0x20,
    kFieldReportCount = 0x21,
    kFieldInvElementID = 0x26,
    kFieldInteractionBlockCount = 0x29,
    kFieldMassivePlayerID = 0x2A,
    kFieldMassiveSessionID = 0x2B,
    kFieldReportAngle = 0x30,
    kFieldReportFalloff = 0x31,
    kFieldReportDuration = 0x32,
    kFieldReportTimeFirst = 0x33,
    kFieldReportTimeLast = 0x34,
    kFieldReportSize = 0x35,
    kFieldReportType = 0x36,
    kFieldTransitionCount = 0x46,

    // Bytes of each block after its length field (the sum of its fields' IDs and values).
    kTextureBlockLength = 0x2E,
    kVideoBlockLength = 0x2E,
    kAudioBlockLength = 0x2B,
    kModelBlockLength = 0x29,
    kInteractionBlockLength = 0x18,
    kLoggedBlockLength = 0x23,          // what every "Writing Block Length" log line prints, whatever is written

    kSignatureLength = 20,
    kSignatureFieldSize = 2 + kSignatureLength,
    kRequiredResponseFields = 1,        // the signature
    kImpressionUpdateBufferSize = 0x200 // request and response buffer size
};

char *CRequestImpressionUpdate::m_szRequestURL = "/impsrv/4/activity";

/**
  \brief Creates an impression update without reports.
*/
// 0x834B3AA8
CRequestImpressionUpdate::CRequestImpressionUpdate()
    : CRequestObject(REQUEST_TYPE_IMPRESSION_UPDATE, "RequestImpressionUpdate"),
      m_usReportCount(0),
      m_usInteractionCount(0)
{
}

/**
  \brief Destroys the request.
*/
// 0x834B3B10
CRequestImpressionUpdate::~CRequestImpressionUpdate()
{
}

/**
  \brief Allocates the request buffer and writes the Massive player and session IDs. The request stays
         REQUEST_STATUS_NEW: Finish makes it ready for Submit once the reports are added.
  \param pBuilder  The builder that receives the response (the zone manager).
  \return          MAD_INTERNAL_REQ_INVALID_PARAMETER without a builder, else MAD_INTERNAL_SUCCESS (a failed buffer
                   allocation is not checked).
*/
// 0x834B3B20
__MAD_INTERNAL_ERROR CRequestImpressionUpdate::CreateRequest(CRequestBuilder *pBuilder)
{
    if (!pBuilder)
    {
        return MAD_INTERNAL_REQ_INVALID_PARAMETER;
    }

    CRequestObject::CreateRequest(pBuilder, kImpressionUpdateBufferSize, kImpressionUpdateBufferSize);

    WriteU32(m_u32MassivePlayerID, 1);
    WriteU8(kFieldMassivePlayerID, 1);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Massive Player ID: %d", m_u32MassivePlayerID);

    WriteU32(m_u32MassiveSessionID, 1);
    WriteU8(kFieldMassiveSessionID, 1);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Massive Session ID: %d", m_u32MassiveSessionID);

    SetStatus(REQUEST_STATUS_NEW);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Created Request successfully.");
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Appends the report block of a texture ad's record.
  \param eType           View or impression statistics.
  \param uInvElementID   Inventory element ID.
  \param uCrexID         Creative ID.
  \param uDuration       Time in the state since the last report.
  \param uTimeFirst      Client time of the first sample.
  \param uTimeLast       Client time of the last sample.
  \param usSize          Average impression size.
  \param fAngle          Average impression angle.
  \param usTransitions   Times the element entered the state.
  \return                MAD_INTERNAL_SUCCESS.
*/
// 0x834B3C10
__MAD_INTERNAL_ERROR CRequestImpressionUpdate::AddTextureReport(_MASSIVE_ENUM_REPORT_TYPE eType,
                                                                 unsigned int uInvElementID, unsigned int uCrexID,
                                                                 unsigned int uDuration, unsigned __int64 uTimeFirst,
                                                                 unsigned __int64 uTimeLast, unsigned short usSize,
                                                                 float fAngle, unsigned short usTransitions)
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Adding new texture impression block...");

    WriteU8(kReportBlockID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block ID: %d", kReportBlockID);
    WriteU32(kTextureBlockLength, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block Length: %d", kLoggedBlockLength);

    WriteU8(kFieldReportType, 0);
    WriteU8((unsigned char)eType, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Type: %d", eType);

    WriteU8(kFieldInvElementID, 0);
    WriteU32(uInvElementID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Inventory Element ID: %d", uInvElementID);

    WriteU8(kFieldCrexID, 0);
    WriteU32(uCrexID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Crex ID: %d", uCrexID);

    WriteU8(kFieldReportDuration, 0);
    WriteU32(uDuration, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Duration: %d", uDuration);

    WriteU8(kFieldReportTimeFirst, 0);
    WriteU64(uTimeFirst, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report First Time: %I64d", uTimeFirst);

    WriteU8(kFieldReportTimeLast, 0);
    WriteU64(uTimeLast, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Last Time: %I64d", uTimeLast);

    WriteU8(kFieldReportSize, 0);
    WriteU16(usSize, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Size: %d", usSize);

    WriteU8(kFieldReportAngle, 0);
    WriteFloat(fAngle, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Angle: %f", fAngle);

    WriteU8(kFieldTransitionCount, 0);
    WriteU16(usTransitions, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Transition Count: %d", usTransitions);

    m_usReportCount++;
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Appends the report block of a video ad's record (the texture block's fields).
  \param eType           View or impression statistics.
  \param uInvElementID   Inventory element ID.
  \param uCrexID         Creative ID.
  \param uDuration       Time in the state since the last report.
  \param uTimeFirst      Client time of the first sample.
  \param uTimeLast       Client time of the last sample.
  \param usSize          Average impression size.
  \param fAngle          Average impression angle.
  \param usTransitions   Times the element entered the state.
  \return                MAD_INTERNAL_SUCCESS.
*/
// 0x834B3EC8
__MAD_INTERNAL_ERROR CRequestImpressionUpdate::AddVideoReport(_MASSIVE_ENUM_REPORT_TYPE eType,
                                                               unsigned int uInvElementID, unsigned int uCrexID,
                                                               unsigned int uDuration, unsigned __int64 uTimeFirst,
                                                               unsigned __int64 uTimeLast, unsigned short usSize,
                                                               float fAngle, unsigned short usTransitions)
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Adding new video impression block...");

    WriteU8(kReportBlockID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block ID: %d", kReportBlockID);
    WriteU32(kVideoBlockLength, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block Length: %d", kLoggedBlockLength);

    WriteU8(kFieldReportType, 0);
    WriteU8((unsigned char)eType, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Type: %d", eType);

    WriteU8(kFieldInvElementID, 0);
    WriteU32(uInvElementID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Inventory Element ID: %d", uInvElementID);

    WriteU8(kFieldCrexID, 0);
    WriteU32(uCrexID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Crex ID: %d", uCrexID);

    WriteU8(kFieldReportDuration, 0);
    WriteU32(uDuration, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Duration: %d", uDuration);

    WriteU8(kFieldReportTimeFirst, 0);
    WriteU64(uTimeFirst, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report First Time: %d", uTimeFirst);

    WriteU8(kFieldReportTimeLast, 0);
    WriteU64(uTimeLast, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Last Time: %d", uTimeLast);

    WriteU8(kFieldReportSize, 0);
    WriteU16(usSize, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Size: %d", usSize);

    WriteU8(kFieldReportAngle, 0);
    WriteFloat(fAngle, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Angle: %f", fAngle);

    WriteU8(kFieldTransitionCount, 0);
    WriteU16(usTransitions, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Transition Count: %d", usTransitions);

    m_usReportCount++;
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Appends the report block of an audio ad's record (falloff in place of size and angle).
  \param eType           View or impression statistics.
  \param uInvElementID   Inventory element ID.
  \param uCrexID         Creative ID.
  \param uDuration       Time in the state since the last report.
  \param uTimeFirst      Client time of the first sample.
  \param uTimeLast       Client time of the last sample.
  \param fFalloff        Average falloff.
  \param usTransitions   Times the element entered the state.
  \return                MAD_INTERNAL_SUCCESS.
*/
// 0x834B4180
__MAD_INTERNAL_ERROR CRequestImpressionUpdate::AddAudioReport(_MASSIVE_ENUM_REPORT_TYPE eType,
                                                               unsigned int uInvElementID, unsigned int uCrexID,
                                                               unsigned int uDuration, unsigned __int64 uTimeFirst,
                                                               unsigned __int64 uTimeLast, float fFalloff,
                                                               unsigned short usTransitions)
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Adding new audio impression block...");

    WriteU8(kReportBlockID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block ID: %d", kReportBlockID);
    WriteU32(kAudioBlockLength, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block Length: %d", kLoggedBlockLength);

    WriteU8(kFieldReportType, 0);
    WriteU8((unsigned char)eType, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Type: %d", eType);

    WriteU8(kFieldInvElementID, 0);
    WriteU32(uInvElementID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Inventory Element ID: %d", uInvElementID);

    WriteU8(kFieldCrexID, 0);
    WriteU32(uCrexID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Crex ID: %d", uCrexID);

    WriteU8(kFieldReportDuration, 0);
    WriteU32(uDuration, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Duration: %d", uDuration);

    WriteU8(kFieldReportTimeFirst, 0);
    WriteU64(uTimeFirst, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report First Time: %d", uTimeFirst);

    WriteU8(kFieldReportTimeLast, 0);
    WriteU64(uTimeLast, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Last Time: %d", uTimeLast);

    WriteU8(kFieldReportFalloff, 0);
    WriteFloat(fFalloff, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Falloff: %f", fFalloff);

    WriteU8(kFieldTransitionCount, 0);
    WriteU16(usTransitions, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Transition Count: %d", usTransitions);

    m_usReportCount++;
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Appends the report block of a model ad's record (size, no angle).
  \param eType           View or impression statistics.
  \param uInvElementID   Inventory element ID.
  \param uCrexID         Creative ID.
  \param uDuration       Time in the state since the last report.
  \param uTimeFirst      Client time of the first sample.
  \param uTimeLast       Client time of the last sample.
  \param usSize          Average impression size.
  \param usTransitions   Times the element entered the state.
  \return                MAD_INTERNAL_SUCCESS.
*/
// 0x834B4400
__MAD_INTERNAL_ERROR CRequestImpressionUpdate::AddModelReport(_MASSIVE_ENUM_REPORT_TYPE eType,
                                                               unsigned int uInvElementID, unsigned int uCrexID,
                                                               unsigned int uDuration, unsigned __int64 uTimeFirst,
                                                               unsigned __int64 uTimeLast, unsigned short usSize,
                                                               unsigned short usTransitions)
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Adding new model impression block...");

    WriteU8(kReportBlockID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block ID: %d", kReportBlockID);
    WriteU32(kModelBlockLength, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block Length: %d", kLoggedBlockLength);

    WriteU8(kFieldReportType, 0);
    WriteU8((unsigned char)eType, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Type: %d", eType);

    WriteU8(kFieldInvElementID, 0);
    WriteU32(uInvElementID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Inventory Element ID: %d", uInvElementID);

    WriteU8(kFieldCrexID, 0);
    WriteU32(uCrexID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Crex ID: %d", uCrexID);

    WriteU8(kFieldReportDuration, 0);
    WriteU32(uDuration, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Duration: %d", uDuration);

    WriteU8(kFieldReportTimeFirst, 0);
    WriteU64(uTimeFirst, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report First Time: %d", uTimeFirst);

    WriteU8(kFieldReportTimeLast, 0);
    WriteU64(uTimeLast, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Last Time: %d", uTimeLast);

    WriteU8(kFieldReportSize, 0);
    WriteU16(usSize, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Report Size: %d", usSize);

    WriteU8(kFieldTransitionCount, 0);
    WriteU16(usTransitions, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Transition Count: %d", usTransitions);

    m_usReportCount++;
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Appends the report block of one interaction type with an element.
  \param eInteraction   Interaction type.
  \param uInvElementID  Inventory element ID.
  \param uCrexID        Creative ID.
  \param uTimeFirst     Client time of the first interaction.
  \param usCount        Number of interactions.
  \return               MAD_INTERNAL_SUCCESS.
*/
// 0x834B4670
__MAD_INTERNAL_ERROR CRequestImpressionUpdate::AddInteractionReport(__MASSIVE_INTERACTION eInteraction,
                                                                     unsigned int uInvElementID, unsigned int uCrexID,
                                                                     unsigned __int64 uTimeFirst,
                                                                     unsigned short usCount)
{
    WriteU8(kInteractionBlockID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block ID: %d", kInteractionBlockID);
    WriteU32(kInteractionBlockLength, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block Length: %d", kLoggedBlockLength);

    WriteU8(kFieldInvElementID, 0);
    WriteU32(uInvElementID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Inventory Element ID: %d", uInvElementID);

    WriteU8(kFieldCrexID, 0);
    WriteU32(uCrexID, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Crex ID: %d", uCrexID);

    WriteU8(kFieldReportTimeFirst, 0);
    WriteU64(uTimeFirst, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Interaction Report First Time: %d", uTimeFirst);

    WriteU8(kFieldInteractionType, 0);
    WriteU8((unsigned char)eInteraction, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Interaction Type: %d", eInteraction);

    WriteU8(kFieldInteractionCount, 0);
    WriteU16(usCount, 0);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Interaction Count: %d", usCount);

    m_usInteractionCount++;
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Appends the report and interaction block counts, puts the signed block header with the timestamp in
         front (FinishBaseBlock) and marks the request ready for Submit.
  \return MAD_INTERNAL_SUCCESS.
*/
// 0x834B4810
__MAD_INTERNAL_ERROR CRequestImpressionUpdate::Finish()
{
    WriteU8(kFieldReportCount, 0);
    WriteU16(m_usReportCount, 0);
    WriteU8(kFieldInteractionBlockCount, 0);
    WriteU16(m_usInteractionCount, 0);

    FinishBaseBlock(kImpressionUpdateRequestBlockID, 1, 1);
    SetStatus(REQUEST_STATUS_CREATED);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Impression Update Request is now complete.");
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Reads the impression update response: the protocol version, then the response block, whose only required
         field is the HMAC signature; the signature must verify.
  \return 1 if the response was read and verified, else 0.
*/
// 0x834B48B0
int CRequestImpressionUpdate::Parse()
{
    unsigned char uFieldCount = 0;

    ResetReadWritePos();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Reading Impression Update Response...");
    if (!ReadRemoveVerifyProtocolVersion())
    {
        return 0;
    }

    unsigned char uBlockID = ReadFieldID();
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Block ID: %d", uBlockID);
    if (uBlockID != kImpressionUpdateResponseBlockID)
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

} // namespace MassiveAdClient3
