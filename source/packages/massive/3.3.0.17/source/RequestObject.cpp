// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 request object: the request/response buffer (allocate, grow, append, prepend, remove), the
/// big-endian field readers and writers, the block framing and HMAC signing of requests, and the request's status.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <string.h>

#include "RequestObject.h"
#include "RequestManager.h"
#include "NetworkManager.h"
#include "massiveclientcore.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

// Request status groups (bits of __MASSIVE_ENUM_REQUEST_STATUS) and the request protocol's framing constants. Network
// byte order is the Xbox 360's own, so 16- and 32-bit fields are copied as they are; only floats and 64-bit values go
// through htonf/htonll and ntohf/ntohll.
enum
{
    kServerIndexMask = 0xF,             // low bits of the request type: the server the request goes to
    kStatusPendingMask = 0xF0,          // REQUEST_STATUS_ACTIVE, REQUEST_STATUS_SUSPENDED
    kStatusCompleteMask = 0xF000,       // REQUEST_STATUS_COMPLETE, REQUEST_STATUS_ERROR
    kStatusCanceledMask = 0xF00000,     // set by Cancel: no more builder callbacks
    kDefaultResponseSize = 50,          // response buffer size until CreateRequest sets it
    kBufferGrowth = 64,                 // ReAllocateDataBuffer allocates this much more than asked
    kBytesPerDumpLine = 20,
    kProtocolVersion = 4,               // first byte of every request and response
    kFirstBlockID = 200,                // IDs from here on start a block (ID, 32-bit length, fields); below are fields
    kFieldSignature = 0x1E,             // HMAC-SHA1 signature: a 16-bit length (20) and the 20 bytes
    kFieldTimestamp = 0x3B,             // client time in milliseconds, 64-bit
    kSignatureLength = 20,
    kSignatureFieldSize = 2 + kSignatureLength
};

char CRequestObject::m_arbyVerificationToken[33];
char *CRequestObject::m_szThirdPartyID;
char *CRequestObject::m_szThirdPartyService;
unsigned int CRequestObject::m_u32MassiveSessionID;
unsigned int CRequestObject::m_u32MassivePlayerID;
char CRequestObject::m_arbyPublicKey[144];

/**
  \brief Creates a request of a type, with no buffer yet.
  \param eType   Request type (its low four bits are the server index).
  \param szName  Module name for the log.
*/
// 0x834AD3F0
CRequestObject::CRequestObject(__MASSIVE_ENUM_REQUEST_TYPE eType, char *szName)
    : CMassiveBaseObject(szName)
{
    m_eRequestType = eType;
    m_eStatus = REQUEST_STATUS_NEW;
    m_pData = NULL;
    m_iReadWritePos = 0;
    m_iDataLength = 0;
    m_iBufferSize = 0;
    m_pRequestBuilder = NULL;
    m_pSignature = NULL;
    m_uDownloadTime = 0;
    m_bWrapped = 0;
    m_bOwnsData = 1;
    m_iResponseSize = kDefaultResponseSize;
}

/**
  \brief Frees the buffer (unless TakeDataOwnership handed it on) and the response signature.
*/
// 0x834AD478
CRequestObject::~CRequestObject()
{
    if (m_pData != NULL && m_bOwnsData)
    {
        InternalFree(m_pData);
        m_pData = NULL;
    }

    if (m_pSignature != NULL)
    {
        InternalFree(m_pSignature);
        m_pSignature = NULL;
    }
}

/**
  \brief Tells whether the request has an allocated buffer.
  \return 1 if the buffer exists and has a positive size, else 0.
*/
// 0x834AD4F0
int CRequestObject::HasValidDataBuffer()
{
    return m_pData != NULL && m_iBufferSize > 0;
}

/**
  \brief Tells whether iBytes more bytes can be read; logs an overflow if not.
  \param iBytes  Bytes the caller wants to read at the read position.
  \return 1 if they are in the data, else 0.
*/
// 0x834AD518
int CRequestObject::CanRead(int iBytes)
{
    if (!HasValidDataBuffer())
    {
        return 0;
    }

    int iBytesLeft = m_iDataLength - m_iReadWritePos;
    if (iBytesLeft < iBytes)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                  "Buffer overflow caught.  Want to read %d bytes, but only %d bytes are left in buffer.", iBytes,
                  iBytesLeft);
        return 0;
    }

    return 1;
}

/**
  \brief Hands the buffer to the caller, who frees it from then on.
  \return The buffer, or NULL (logged) if it was already taken.
*/
// 0x834AD588
char *CRequestObject::TakeDataOwnership()
{
    if (m_bOwnsData)
    {
        m_bOwnsData = 0;
        return m_pData;
    }

    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Someone has already taken ownership of this buffer.");
    return NULL;
}

/**
  \brief Logs the data bytes in hex, 20 to a line.
*/
// 0x834AD5E0
void CRequestObject::DumpRawBytes()
{
    if (!HasValidDataBuffer())
    {
        return;
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Dumping Request Buffer raw bytes(%d):", m_iDataLength);
    for (int i = 0; i < m_iDataLength; i++)
    {
        if (i % kBytesPerDumpLine == 0 && i != 0)
        {
            CLog::LogDump(LOG_LEVEL_DEBUG, m_szModuleName, "\n");
        }
        CLog::LogDump(LOG_LEVEL_DEBUG, m_szModuleName, "%.2x ", (unsigned char)m_pData[i]);
    }
    CLog::LogDump(LOG_LEVEL_DEBUG, m_szModuleName, "\n");
}

/**
  \brief Logs a byte array in hex, 20 to a line.
  \param pArray   Bytes to log (nothing is logged for NULL).
  \param uLength  Number of bytes.
*/
// 0x834AD6B0
void CRequestObject::DumpByteArray(signed char *pArray, unsigned short uLength)
{
    if (pArray != NULL && uLength != 0)
    {
        for (int i = 0; i < uLength; i++)
        {
            if (i % kBytesPerDumpLine == 0 && i != 0)
            {
                CLog::LogDump(LOG_LEVEL_DEBUG, m_szModuleName, "\n");
            }
            CLog::LogDump(LOG_LEVEL_DEBUG, m_szModuleName, "%.2x ", (unsigned char)pArray[i]);
        }
        CLog::LogDump(LOG_LEVEL_DEBUG, m_szModuleName, "\n");
    }
}

/**
  \brief Logs an array of 32-bit values in decimal, 20 to a line.
  \param pArray   Values to log (nothing is logged for NULL).
  \param uLength  Number of values.
*/
// 0x834AD758
void CRequestObject::DumpU32Array(unsigned int *pArray, unsigned short uLength)
{
    if (pArray != NULL && uLength != 0)
    {
        for (int i = 0; i < uLength; i++)
        {
            if (i % kBytesPerDumpLine == 0 && i != 0)
            {
                CLog::LogDump(LOG_LEVEL_DEBUG, m_szModuleName, "\n");
            }
            CLog::LogDump(LOG_LEVEL_DEBUG, m_szModuleName, "%d ", pArray[i]);
        }
        CLog::LogDump(LOG_LEVEL_DEBUG, m_szModuleName, "\n");
    }
}

/**
  \brief Keeps a copy of the title's third-party ID, sent with OpenSession (an earlier copy is not freed).
  \param szThirdPartyID  ID; NULL or empty leaves the stored one.
*/
// 0x834AD800
void CRequestObject::SetThirdPartyID(char *szThirdPartyID)
{
    if (szThirdPartyID == NULL)
    {
        return;
    }

    unsigned int uLength = strlen(szThirdPartyID);
    if (uLength != 0)
    {
        m_szThirdPartyID = (char *)InternalMalloc(uLength + 1);
        if (m_szThirdPartyID != NULL)
        {
            strncpy(m_szThirdPartyID, szThirdPartyID, uLength + 1);
        }
    }
}

/**
  \brief Frees the third-party ID.
*/
// 0x834AD878
void CRequestObject::ClearThirdPartyID()
{
    if (m_szThirdPartyID != NULL)
    {
        InternalFree(m_szThirdPartyID);
        m_szThirdPartyID = NULL;
    }
}

/**
  \brief Keeps a copy of the title's third-party service name, sent with OpenSession (an earlier copy is not freed).
  \param szThirdPartyService  Service name; NULL or empty leaves the stored one.
*/
// 0x834AD8C8
void CRequestObject::SetThirdPartyService(char *szThirdPartyService)
{
    if (szThirdPartyService == NULL)
    {
        return;
    }

    unsigned int uLength = strlen(szThirdPartyService);
    if (uLength != 0)
    {
        m_szThirdPartyService = (char *)InternalMalloc(uLength + 1);
        if (m_szThirdPartyService != NULL)
        {
            strncpy(m_szThirdPartyService, szThirdPartyService, uLength + 1);
        }
    }
}

/**
  \brief Frees the third-party service name.
*/
// 0x834AD940
void CRequestObject::ClearThirdPartyService()
{
    if (m_szThirdPartyService != NULL)
    {
        InternalFree(m_szThirdPartyService);
        m_szThirdPartyService = NULL;
    }
}

/**
  \brief Copies the server's public key (144 bytes).
  \param pPublicKey  Key bytes.
  \return 1 if copied, 0 for NULL.
*/
// 0x834AD990
int CRequestObject::SetPublicKey(unsigned char *pPublicKey)
{
    if (pPublicKey == NULL)
    {
        return 0;
    }

    memcpy(m_arbyPublicKey, pPublicKey, sizeof(m_arbyPublicKey));
    return 1;
}

/**
  \brief Index of the server the request goes to (CNetworkManager's address and port tables).
*/
// 0x834AD9D0
unsigned int CRequestObject::GetServerIndex()
{
    return m_eRequestType & kServerIndexMask;
}

/**
  \brief Nonzero while the request waits in the request manager (active or suspended).
*/
// 0x834AD9E0
int CRequestObject::IsPending()
{
    return m_eStatus & kStatusPendingMask;
}

/**
  \brief Tells whether the request is active (submitted and not suspended).
*/
// 0x834AD9F0
int CRequestObject::IsActive()
{
    return m_eStatus == REQUEST_STATUS_ACTIVE;
}

/**
  \brief Nonzero once the request completed or failed.
*/
// 0x834ADA08
int CRequestObject::IsComplete()
{
    return m_eStatus & kStatusCompleteMask;
}

/**
  \brief Checks the signature read from the response (ReadRemoveSignature) against the HMAC-SHA1 of the remaining
         data, keyed with the verification token.
  \return 1 if they match, else 0 (also when the HMAC could not be allocated).
*/
// 0x834ADA18
int CRequestObject::VerifyHMACSignature()
{
    const void *pExpectedSignature =
        CalculateSHA1HMac((unsigned char *)m_pData, m_iDataLength, (unsigned char *)m_arbyVerificationToken,
                          strlen(m_arbyVerificationToken));
    if (pExpectedSignature == NULL)
    {
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Could not allocate space to calculate actual signature.");
        return 0;
    }

    int bVerified;
    if (memcmp(m_pSignature, pExpectedSignature, kSignatureLength) != 0)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Message failed signature verification");
        bVerified = 0;
    }
    else
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Message passed signature verification");
        bVerified = 1;
    }

    InternalFree((void *)pExpectedSignature);
    return bVerified;
}

/**
  \brief Reads a byte at the read position.
  \return The byte, or 0 if the data ends.
*/
// 0x834ADAF0
unsigned char CRequestObject::ReadU8()
{
    if (!CanRead(1))
    {
        return 0;
    }

    return m_pData[m_iReadWritePos++];
}

/**
  \brief Reads a 16-bit value at the read position.
  \return The value, or 0 if the data ends.
*/
// 0x834ADB40
unsigned short CRequestObject::ReadU16()
{
    if (!CanRead(sizeof(unsigned short)))
    {
        return 0;
    }

    unsigned short uValue = 0;
    memcpy(&uValue, m_pData + m_iReadWritePos, sizeof(uValue));
    m_iReadWritePos += sizeof(uValue);
    return uValue;
}

/**
  \brief Reads a 32-bit value at the read position.
  \return The value, or 0 if the data ends.
*/
// 0x834ADBA8
unsigned int CRequestObject::ReadU32()
{
    if (!CanRead(sizeof(unsigned int)))
    {
        return 0;
    }

    unsigned int uValue = 0;
    memcpy(&uValue, m_pData + m_iReadWritePos, sizeof(uValue));
    m_iReadWritePos += sizeof(uValue);
    return uValue;
}

/**
  \brief Reads a 64-bit value at the read position.
  \return The value, or 0 if the data ends.
*/
// 0x834ADC10
unsigned __int64 CRequestObject::ReadU64()
{
    if (!CanRead(sizeof(unsigned __int64)))
    {
        return 0;
    }

    unsigned __int64 uValue = 0;
    memcpy(&uValue, m_pData + m_iReadWritePos, sizeof(uValue));
    m_iReadWritePos += sizeof(uValue);
    return ntohll(uValue);
}

/**
  \brief Reads a float at the read position.
  \return The value, or 0 if the data ends.
*/
// 0x834ADC80
float CRequestObject::ReadFloat()
{
    if (!CanRead(sizeof(float)))
    {
        return 0.0f;
    }

    float fValue = 0.0f;
    memcpy(&fValue, m_pData + m_iReadWritePos, sizeof(fValue));
    m_iReadWritePos += sizeof(fValue);
    return ntohf(fValue);
}

/**
  \brief Reads an array of 32-bit values: a 16-bit count, then the values.
  \param ppArray  Receives the array (allocated with InternalMalloc; NULL for a count of 0).
  \param pLength  Receives the count; nothing is read if it is NULL.
*/
// 0x834ADD00
void CRequestObject::ReadU32Array(unsigned int **ppArray, unsigned short *pLength)
{
    if (pLength == NULL)
    {
        return;
    }

    *pLength = ReadU16();
    if (*pLength == 0)
    {
        *ppArray = NULL;
        return;
    }

    // The library checks for count bytes, not count values.
    if (!CanRead(*pLength))
    {
        return;
    }

    *ppArray = (unsigned int *)InternalMalloc(*pLength * sizeof(unsigned int));
    if (*ppArray == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for ReadU32Array");
        return;
    }

    for (unsigned short i = 0; i < *pLength; i++)
    {
        unsigned int uValue = ReadU32();
        (*ppArray)[i] = uValue;
    }
}

/**
  \brief Reads a byte array: a 16-bit length, then the bytes.
  \param ppArray  Receives the bytes (allocated with InternalMalloc; NULL for a length of 0).
  \param pLength  Receives the length; nothing is read if it is NULL.
*/
// 0x834ADDC8
void CRequestObject::ReadByteArray(signed char **ppArray, unsigned short *pLength)
{
    if (pLength == NULL)
    {
        return;
    }

    *pLength = ReadU16();
    if (*pLength == 0)
    {
        *ppArray = NULL;
        return;
    }

    if (!CanRead(*pLength))
    {
        return;
    }

    *ppArray = (signed char *)InternalMalloc(*pLength);
    if (*ppArray == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for ReadByteArray");
        return;
    }

    memcpy(*ppArray, m_pData + m_iReadWritePos, *pLength);
    m_iReadWritePos += *pLength;
}

/**
  \brief Skips a block the parser does not know (its ID was just read): blocks carry their length, fields do not.
  \param uFieldID  The ID read.
  \return 1 if a block was skipped, 0 for an unknown field.
*/
// 0x834ADE78
int CRequestObject::SkipField(unsigned char uFieldID)
{
    if (uFieldID < kFirstBlockID)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Unrecognized Field ID(%d).  Can not skip.", uFieldID);
        return 0;
    }

    unsigned int uBlockLength = ReadU32();
    m_iReadWritePos += uBlockLength;
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Skipped Unrecognized block(%d) of length(%d)", uFieldID,
              uBlockLength);
    return 1;
}

/**
  \brief Clears the buffer and rewinds it.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MEMORY_ERROR if there is no buffer.
*/
// 0x834ADF58
__MAD_INTERNAL_ERROR CRequestObject::ResetDataBuffer()
{
    if (!HasValidDataBuffer())
    {
        return SetLastError(MAD_INTERNAL_MEMORY_ERROR, "ResetDataBuffer called on invalid buffer.");
    }

    memset(m_pData, 0, m_iBufferSize);
    m_iReadWritePos = 0;
    m_iDataLength = 0;
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Allocates an empty buffer.
  \param iSize  Bytes to allocate.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MEMORY_ERROR for a bad size, an existing buffer or a failed
          allocation.
*/
// 0x834ADFC8
__MAD_INTERNAL_ERROR CRequestObject::AllocateDataBuffer(int iSize)
{
    if (iSize <= 0)
    {
        return SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Can't allocate buffer of 0 or negative size.");
    }

    if (HasValidDataBuffer())
    {
        return SetLastError(MAD_INTERNAL_MEMORY_ERROR,
                            "Buffer already exists.  Can't allocate new, use ReAllocateDataBuffer.");
    }

    m_pData = (char *)InternalMalloc(iSize);
    m_iReadWritePos = 0;
    m_iDataLength = 0;
    if (m_pData != NULL)
    {
        m_iBufferSize = iSize;
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Allocated buffer of %d bytes", iSize);
        return MAD_INTERNAL_SUCCESS;
    }

    m_pData = NULL;
    m_iBufferSize = 0;
    return SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Could not allocate raw request buffer");
}

/**
  \brief Grows the buffer to iSize plus 64 bytes, keeping its data (allocates it if there is none).
  \param iSize  Bytes needed.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MEMORY_ERROR for a bad size or a failed allocation (the old buffer
          is kept).
*/
// 0x834AE0A0
__MAD_INTERNAL_ERROR CRequestObject::ReAllocateDataBuffer(int iSize)
{
    if (iSize <= 0)
    {
        return SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Can't reallocate buffer where new size is 0 or negative size.");
    }

    if (!HasValidDataBuffer())
    {
        return AllocateDataBuffer(iSize);
    }

    int iNewSize = iSize + kBufferGrowth;
    char *pNewData = (char *)InternalMalloc(iNewSize);
    if (pNewData != NULL)
    {
        memcpy(pNewData, m_pData, m_iDataLength);
        InternalFree(m_pData);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "ReAllocated buffer from %d to %d bytes", m_iBufferSize, iNewSize);
        m_pData = pNewData;
        m_iBufferSize = iNewSize;
        return MAD_INTERNAL_SUCCESS;
    }

    return SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Could not reallocate buffer, leaving old buffer untouched.");
}

/**
  \brief Copies bytes to the write position (growing the buffer if needed) and moves the position to the end.
  \param pData    Bytes to add.
  \param iLength  Number of bytes.
  \return iLength, or -1 for an invalid buffer, bad data or a failed reallocation.
*/
// 0x834AE178
int CRequestObject::AppendToRequestBuffer(void *pData, int iLength)
{
    if (!HasValidDataBuffer())
    {
        SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Can't append to an invalid buffer.");
        return -1;
    }

    if (pData == NULL || iLength <= 0)
    {
        SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Data being passed to append is null or zero/negative length");
        return -1;
    }

    if (m_iDataLength + iLength > m_iBufferSize && ReAllocateDataBuffer(m_iDataLength + iLength) != MAD_INTERNAL_SUCCESS)
    {
        return -1;
    }

    memcpy(m_pData + m_iReadWritePos, pData, iLength);
    m_iDataLength += iLength;
    m_iReadWritePos = m_iDataLength;
    return iLength;
}

/**
  \brief Moves the data up and copies bytes in front of it (growing the buffer if needed); the position moves to the
         end.
  \param pData    Bytes to add.
  \param iLength  Number of bytes.
  \return iLength, -1 for an invalid buffer or bad data, or MAD_INTERNAL_MEMORY_ERROR for a failed reallocation.
*/
// 0x834AE238
int CRequestObject::PrependToRequestBuffer(void *pData, int iLength)
{
    if (!HasValidDataBuffer())
    {
        SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Can't prepend to an invalid buffer.");
        return -1;
    }

    if (pData == NULL || iLength <= 0)
    {
        SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Data being passed to prepend is null or zero/negative length");
        return -1;
    }

    if (m_iDataLength + iLength > m_iBufferSize && ReAllocateDataBuffer(m_iDataLength + iLength) != MAD_INTERNAL_SUCCESS)
    {
        return MAD_INTERNAL_MEMORY_ERROR;
    }

    for (int i = m_iDataLength - 1; i >= 0; i--)
    {
        m_pData[i + iLength] = m_pData[i];
    }

    memcpy(m_pData, pData, iLength);
    m_iDataLength += iLength;
    m_iReadWritePos = m_iDataLength;
    return iLength;
}

/**
  \brief Removes bytes from the data, moving the rest down; a read position past them moves back.
  \param iPosition  Offset of the first byte to remove.
  \param iLength    Number of bytes.
  \return iLength, or -1 for an invalid buffer, a range past the data or a length of 0.
*/
// 0x834AE318
int CRequestObject::RemoveFromRequestBuffer(int iPosition, int iLength)
{
    if (!HasValidDataBuffer())
    {
        SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Can't remove data from an invalid buffer.");
        return -1;
    }

    if (iPosition + iLength > m_iDataLength)
    {
        SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Length of data to remove will overrun buffer. Not removing.");
        return -1;
    }

    if (iLength == 0)
    {
        SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Length of data to remove is zero.");
        return -1;
    }

    for (int i = iPosition; i + iLength < m_iDataLength; i++)
    {
        m_pData[i] = m_pData[i + iLength];
    }

    m_iDataLength -= iLength;
    if (m_iReadWritePos > iPosition)
    {
        m_iReadWritePos -= iLength;
    }
    return iLength;
}

/**
  \brief Sets the status. Receiving starts the download timer and grows the buffer to the response size (an error
         status if that fails); an error clears the time; completion turns it into the download time and logs it.
  \param eStatus  New status.
*/
// 0x834AE3E8
void CRequestObject::SetStatus(__MASSIVE_ENUM_REQUEST_STATUS eStatus)
{
    m_eStatus = eStatus;
    if (eStatus == REQUEST_STATUS_RECEIVING)
    {
        m_uDownloadTime = CMassiveClientCore::Instance()->GetTime();
        if (m_iResponseSize > m_iBufferSize && ReAllocateDataBuffer(m_iResponseSize) != MAD_INTERNAL_SUCCESS)
        {
            m_eStatus = REQUEST_STATUS_ERROR;
            SetLastError(MAD_INTERNAL_MEMORY_ERROR,
                         "ALLOCATION Failed, could not reallocate Request buffer, setting to error status.");
        }
    }

    if (m_eStatus == REQUEST_STATUS_ERROR)
    {
        m_uDownloadTime = 0;
    }
    else if (m_eStatus == REQUEST_STATUS_COMPLETE)
    {
        unsigned __int64 uNow = CMassiveClientCore::Instance()->GetTime();
        m_uDownloadTime = uNow - m_uDownloadTime;
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Download time: %ld ms", m_uDownloadTime);
    }
}

/**
  \brief Hands a created request to the request manager; it takes its builder's status (active or suspended).
  \return MAD_INTERNAL_SUCCESS, MAD_INTERNAL_REQ_INVALID_STATUS if the request is not just created, or
          MAD_INTERNAL_REQ_GENERAL_ERROR if the request manager is missing or refuses it (the request is then in error).
*/
// 0x834AE4B0
__MAD_INTERNAL_ERROR CRequestObject::Submit()
{
    if (m_eStatus != REQUEST_STATUS_CREATED)
    {
        return SetLastError(MAD_INTERNAL_REQ_INVALID_STATUS,
                            "Could not be submitted to RequestManager. Bad request status(%d).", m_eStatus);
    }

    SetStatus(m_pRequestBuilder->GetStatus());
    if (CRequestManager::Instance() == NULL ||
        CRequestManager::Instance()->SubmitRequest(this) != MAD_INTERNAL_SUCCESS)
    {
        SetStatus(REQUEST_STATUS_ERROR);
        return SetLastError(MAD_INTERNAL_REQ_GENERAL_ERROR, "Could not be submitted to RequestManager.");
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Submitted to RequestManager.");
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Request Raw Data Size: %d bytes", m_iDataLength);
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Puts the request in error and tells its builder, unless the request was canceled.
  \param eError  What went wrong.
*/
// 0x834AE578
void CRequestObject::Error(_MASSIVE_ENUM_REQUEST_ERROR_TYPE eError)
{
    SetStatus(REQUEST_STATUS_ERROR);
    if (!(m_eStatus & kStatusCanceledMask))
    {
        m_pRequestBuilder->HandleError(this, eError);
    }
}

/**
  \brief Cancels the request: takes it out of the request manager's queue or, if it is not queued but is the network
         manager's current request, out of the network manager.
*/
// 0x834AE5E0
void CRequestObject::Cancel()
{
    SetStatus(REQUEST_STATUS_CANCELED);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Canceled");
    if (CRequestManager::Instance() != NULL &&
        CRequestManager::Instance()->RemoveRequest(this) == MAD_INTERNAL_REQ_MAN_CANT_FIND_REQUEST &&
        CNetworkManager::Instance() != NULL && this == CNetworkManager::Instance()->GetCurrentRequest())
    {
        CNetworkManager::Instance()->RemoveCurrentRequest();
    }
}

/**
  \brief Suspends the request (the request manager skips it).
*/
// 0x834AE668
void CRequestObject::Suspend()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Suspended");
    SetStatus(REQUEST_STATUS_SUSPENDED);
}

/**
  \brief Makes a suspended request active again.
*/
// 0x834AE6B0
void CRequestObject::Resume()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Resumed");
    SetStatus(REQUEST_STATUS_ACTIVE);
}

/**
  \brief Writes a byte.
  \param uValue    Value.
  \param bPrepend  Nonzero to put it in front of the data, else at the write position.
*/
// 0x834AE6F8
void CRequestObject::WriteU8(unsigned char uValue, int bPrepend)
{
    if (bPrepend)
    {
        PrependToRequestBuffer(&uValue, sizeof(uValue));
    }
    else
    {
        AppendToRequestBuffer(&uValue, sizeof(uValue));
    }
}

/**
  \brief Writes a 16-bit value.
  \param uValue    Value.
  \param bPrepend  Nonzero to put it in front of the data, else at the write position.
*/
// 0x834AE738
void CRequestObject::WriteU16(unsigned short uValue, int bPrepend)
{
    if (bPrepend)
    {
        PrependToRequestBuffer(&uValue, sizeof(uValue));
    }
    else
    {
        AppendToRequestBuffer(&uValue, sizeof(uValue));
    }
}

/**
  \brief Writes a 32-bit value.
  \param uValue    Value.
  \param bPrepend  Nonzero to put it in front of the data, else at the write position.
*/
// 0x834AE778
void CRequestObject::WriteU32(unsigned int uValue, int bPrepend)
{
    if (bPrepend)
    {
        PrependToRequestBuffer(&uValue, sizeof(uValue));
    }
    else
    {
        AppendToRequestBuffer(&uValue, sizeof(uValue));
    }
}

/**
  \brief Writes a 64-bit value in network byte order.
  \param uValue    Value.
  \param bPrepend  Nonzero to put it in front of the data, else at the write position.
*/
// 0x834AE7B8
void CRequestObject::WriteU64(unsigned __int64 uValue, int bPrepend)
{
    uValue = htonll(uValue);
    if (bPrepend)
    {
        PrependToRequestBuffer(&uValue, sizeof(uValue));
    }
    else
    {
        AppendToRequestBuffer(&uValue, sizeof(uValue));
    }
}

/**
  \brief Writes a float in network byte order.
  \param fValue    Value.
  \param bPrepend  Nonzero to put it in front of the data, else at the write position.
*/
// 0x834AE820
void CRequestObject::WriteFloat(float fValue, int bPrepend)
{
    fValue = htonf(fValue);
    if (bPrepend)
    {
        PrependToRequestBuffer(&fValue, sizeof(fValue));
    }
    else
    {
        AppendToRequestBuffer(&fValue, sizeof(fValue));
    }
}

/**
  \brief Writes a byte array: a 16-bit length, then the bytes.
  \param pArray    Bytes.
  \param uLength   Number of bytes.
  \param bPrepend  Nonzero to put it in front of the data (the bytes first, so the length ends up before them), else
                   at the write position.
*/
// 0x834AE880
void CRequestObject::WriteByteArray(signed char *pArray, unsigned short uLength, int bPrepend)
{
    if (bPrepend)
    {
        PrependToRequestBuffer(pArray, uLength);
        WriteU16(uLength, 1);
    }
    else
    {
        WriteU16(uLength, 0);
        AppendToRequestBuffer(pArray, uLength);
    }
}

/**
  \brief Reads the protocol version byte at the read position and removes it from the data.
  \return 1 if it is the supported version (4), else 0.
*/
// 0x834AE8E8
int CRequestObject::ReadRemoveVerifyProtocolVersion()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Removing protocol version from response raw bytes");
    int iPosition = m_iReadWritePos;
    unsigned char uVersion = ReadU8();
    RemoveFromRequestBuffer(iPosition, sizeof(uVersion));
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Protocol Version: %d", uVersion);

    if (uVersion == kProtocolVersion)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Protocol Version %d is supported", kProtocolVersion);
        return 1;
    }

    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Protocol Version %d is not supported", uVersion);
    return 0;
}

/**
  \brief Reads the signature field's value (its ID was just read) into m_pSignature and removes the value from the
         data, so VerifyHMACSignature can hash the rest.
*/
// 0x834AE990
void CRequestObject::ReadRemoveSignature()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Removing Signature from response raw bytes");
    int iPosition = m_iReadWritePos;
    unsigned short uLength = 0;
    ReadByteArray(&m_pSignature, &uLength);
    if (m_pSignature == NULL || uLength != kSignatureLength)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
                  "Byte array length(%d) for HMAC signature is not the correct length", uLength);
    }
    RemoveFromRequestBuffer(iPosition, uLength + sizeof(uLength));
}

/**
  \brief Reads a string: a 16-bit length, then the characters (no terminator).
  \return The string, terminated, allocated with InternalMalloc (the caller frees it), or NULL if the data ends or
          the allocation fails.
*/
// 0x834AEA28
char *CRequestObject::ReadString()
{
    unsigned short uLength = ReadU16();
    if (!CanRead(uLength))
    {
        return NULL;
    }

    char *szString = (char *)InternalMalloc(uLength + 1);
    if (szString == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for ReadString");
        return NULL;
    }

    memcpy(szString, m_pData + m_iReadWritePos, uLength);
    memcpy(szString + uLength, "\0", 1);
    m_iReadWritePos += uLength;
    return szString;
}

/**
  \brief Attaches the request to its builder and allocates the request buffer.
  \param pBuilder       Builder that receives the response.
  \param iRequestSize   Request buffer size.
  \param iResponseSize  Buffer size the response needs (the buffer grows to it when receiving starts).
  \return MAD_INTERNAL_SUCCESS, MAD_INTERNAL_REQ_INVALID_PARAMETER for no builder, or MAD_INTERNAL_MEMORY_ERROR.
*/
// 0x834AEAD8
__MAD_INTERNAL_ERROR CRequestObject::CreateRequest(CRequestBuilder *pBuilder, int iRequestSize, int iResponseSize)
{
    if (pBuilder == NULL)
    {
        return MAD_INTERNAL_REQ_INVALID_PARAMETER;
    }

    m_pRequestBuilder = pBuilder;
    m_iResponseSize = iResponseSize;
    pBuilder->AddToRequestCollection(this);
    if (AllocateDataBuffer(iRequestSize) != MAD_INTERNAL_SUCCESS)
    {
        return SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Could not allocate raw data buffer.");
    }
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Called when the response is in the buffer: completes the request and parses the response; the builder gets
         it through HandleResponse (unless the request was canceled), or an error if Parse fails.
*/
// 0x834AEB60
void CRequestObject::Complete()
{
    SetStatus(REQUEST_STATUS_COMPLETE);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Response Raw Data Size: %d bytes", m_iDataLength);
    if (!Parse())
    {
        Error(REQUEST_ERROR_PARSE);
    }
    else if (!(m_eStatus & kStatusCanceledMask))
    {
        m_pRequestBuilder->HandleResponse(this);
    }
}

/**
  \brief Frames the fields written so far as a block: appends the timestamp field and the signature field's ID,
         puts the block ID and length in front, appends the HMAC-SHA1 signature of everything so far (keyed with the
         verification token), then puts the protocol version in front of the whole request.
  \param uBlockID         Block ID.
  \param bWriteTimestamp  Nonzero to append the client time.
  \param bSign            Nonzero to sign the request.
*/
// 0x834AEBF8
void CRequestObject::FinishBaseBlock(unsigned char uBlockID, int bWriteTimestamp, int bSign)
{
    if (bWriteTimestamp)
    {
        WriteU8(kFieldTimestamp, 0);
        WriteU64(CMassiveClientCore::Instance()->GetTime(), 0);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Server Time(Timestamp): %I64d",
                  CMassiveClientCore::Instance()->GetTime());
    }

    if (bSign)
    {
        WriteU8(kFieldSignature, 0);
    }

    // The signature's length and bytes are appended after the header, but count in the block length.
    unsigned int uBlockLength = m_iDataLength;
    if (bSign)
    {
        uBlockLength += kSignatureFieldSize;
    }
    WriteU32(uBlockLength, 1);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block Length: %d", uBlockLength);
    WriteU8(uBlockID, 1);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Block ID: %d", uBlockID);

    if (bSign)
    {
        const void *pSignature =
            CalculateSHA1HMac((unsigned char *)m_pData, m_iDataLength, (unsigned char *)m_arbyVerificationToken,
                              strlen(m_arbyVerificationToken));
        WriteByteArray((signed char *)pSignature, kSignatureLength, 0);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Signature:");
        if (pSignature != NULL)
        {
            InternalFree((void *)pSignature);
        }
    }

    WriteU8(kProtocolVersion, 1);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Writing Protocol Version: %d", kProtocolVersion);
    DumpRawBytes();
}

/**
  \brief Writes a string: a 16-bit length, then the characters without the terminator.
  \param szString  String (NULL writes a length of 0).
  \param bPrepend  Nonzero to put it in front of the data, else at the write position.
*/
// 0x834AEDC0
void CRequestObject::WriteString(char *szString, int bPrepend)
{
    unsigned short uLength = 0;
    if (szString != NULL)
    {
        uLength = (unsigned short)strlen(szString);
    }

    // As WriteByteArray: prepended, the characters go in first so the length ends up before them.
    if (bPrepend)
    {
        PrependToRequestBuffer(szString, uLength);
        WriteU16(uLength, 1);
    }
    else
    {
        WriteU16(uLength, 0);
        AppendToRequestBuffer(szString, uLength);
    }
}

} // namespace MassiveAdClient3
