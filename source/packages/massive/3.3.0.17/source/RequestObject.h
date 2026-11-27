// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 request object: base of the server requests, with the raw request/response buffer and its
/// big-endian field readers and writers.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member and
/// enumerator names and the file name are reconstructions).

#ifndef REQUESTOBJECT_H
#define REQUESTOBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"
#include "RequestBuilder.h"

namespace MassiveAdClient3 {

/// Kind of a request, passed by each request class's constructor. The low four bits are the index of the server the
/// request goes to (CRequestObject::GetServerIndex): 1 the locate server, 3 the session/zone server, 4 the download
/// server, 5 the reporting server. Names are reconstructed from the classes that use them.
enum __MASSIVE_ENUM_REQUEST_TYPE
{
    REQUEST_TYPE_LOCATE_SERVICE = 0x11,       // CRequestLocateService
    REQUEST_TYPE_OPEN_SESSION = 0x23,         // CRequestOpenSession
    REQUEST_TYPE_ENTER_ZONE = 0x33,           // CRequestEnterZone
    REQUEST_TYPE_EXIT_ZONE = 0x43,            // CRequestExitZone
    REQUEST_TYPE_DOWNLOAD_BINARY = 0x54,      // CRequestDownloadBinary
    REQUEST_TYPE_IMPRESSION_UPDATE = 0x65,    // CRequestImpressionUpdate
    REQUEST_TYPE_CLOSE_SESSION = 0x73,        // CRequestCloseSession
    REQUEST_TYPE_HEARTBEAT = 0x85,            // CRequestHeartbeat
};

/// Base of every server request (80 bytes). A request builder creates it (CreateRequest allocates the buffer and adds
/// it to the builder's collection), writes its fields into the buffer, submits it to the request manager; the network
/// manager sends the buffer and receives the response into it, then Complete runs the subclass's Parse and hands the
/// request to the builder's HandleResponse (or HandleError). Fields are written in network byte order; a nonzero bPrepend
/// puts a field in front of the buffer, which FinishBaseBlock uses to add block headers.
class CRequestObject : public CMassiveBaseObject
{
public:
    CRequestObject(__MASSIVE_ENUM_REQUEST_TYPE eType, char *szName);

    virtual ~CRequestObject();

private:
    virtual int Parse() = 0;

public:
    virtual char *GetRequestURL() = 0;

    // 0x834AD3C8
    char *GetData()
    {
        return m_pData;
    }

    // 0x834AD3D0
    int GetDataLength()
    {
        return m_iDataLength;
    }

    // 0x834AD3D8
    __MASSIVE_ENUM_REQUEST_STATUS GetStatus()
    {
        return m_eStatus;
    }

    int HasValidDataBuffer();
    int CanRead(int iBytes);
    char *TakeDataOwnership();
    void DumpRawBytes();
    void DumpByteArray(signed char *pArray, unsigned short uLength);
    void DumpU32Array(unsigned int *pArray, unsigned short uLength);

    static void SetThirdPartyID(char *szThirdPartyID);
    static void ClearThirdPartyID();
    static void SetThirdPartyService(char *szThirdPartyService);
    static void ClearThirdPartyService();
    static int SetPublicKey(unsigned char *pPublicKey);

    // 0x834A5278
    static void SetMassivePlayerID(unsigned int uPlayerID)
    {
        m_u32MassivePlayerID = uPlayerID;
    }

    // 0x834A5288
    static unsigned int GetMassivePlayerID()
    {
        return m_u32MassivePlayerID;
    }

    // 0x834AEE58
    static void ClearMassivePlayerID()
    {
        m_u32MassivePlayerID = 0;
    }

    // 0x834A52A8
    static void SetMassiveSessionID(unsigned int uSessionID)
    {
        m_u32MassiveSessionID = uSessionID;
    }

    // 0x834A5298
    static unsigned int GetMassiveSessionID()
    {
        return m_u32MassiveSessionID;
    }

    // 0x834AEE48
    static void ClearMassiveSessionID()
    {
        m_u32MassiveSessionID = 0;
    }

    // 0x834A52B8
    __MASSIVE_ENUM_REQUEST_TYPE GetRequestType()
    {
        return m_eRequestType;
    }

    unsigned int GetServerIndex();
    int IsPending();
    int IsActive();
    int IsComplete();

    // 0x834B4AA8
    unsigned __int64 GetDownloadTime()
    {
        return m_uDownloadTime;
    }

    // 0x834B8E68
    int IsWrapped()
    {
        return m_bWrapped;
    }

    // 0x834B8E70
    void SetWrapped()
    {
        m_bWrapped = 1;
    }

    // 0x834B0F60
    void ResetReadWritePos()
    {
        m_iReadWritePos = 0;
    }

    __MAD_INTERNAL_ERROR ResetDataBuffer();
    __MAD_INTERNAL_ERROR AllocateDataBuffer(int iSize);
    __MAD_INTERNAL_ERROR ReAllocateDataBuffer(int iSize);
    int AppendToRequestBuffer(void *pData, int iLength);
    int PrependToRequestBuffer(void *pData, int iLength);
    int RemoveFromRequestBuffer(int iPosition, int iLength);
    void SetStatus(__MASSIVE_ENUM_REQUEST_STATUS eStatus);
    __MAD_INTERNAL_ERROR Submit();
    void Error(_MASSIVE_ENUM_REQUEST_ERROR_TYPE eError);
    void Cancel();
    void Suspend();
    void Resume();
    __MAD_INTERNAL_ERROR CreateRequest(CRequestBuilder *pBuilder, int iRequestSize, int iResponseSize);
    void Complete();

protected:
    int VerifyHMACSignature();
    unsigned char ReadU8();
    unsigned short ReadU16();
    unsigned int ReadU32();
    unsigned __int64 ReadU64();
    float ReadFloat();
    void ReadU32Array(unsigned int **ppArray, unsigned short *pLength);
    void ReadByteArray(signed char **ppArray, unsigned short *pLength);
    int SkipField(unsigned char uFieldID);

    // 0x834B0F50
    unsigned char ReadFieldID()
    {
        return ReadU8();
    }

    // 0x834B0F58
    int ParseErrorBlock()
    {
        return 0;
    }

    void WriteU8(unsigned char uValue, int bPrepend);
    void WriteU16(unsigned short uValue, int bPrepend);
    void WriteU32(unsigned int uValue, int bPrepend);
    void WriteU64(unsigned __int64 uValue, int bPrepend);
    void WriteFloat(float fValue, int bPrepend);
    void WriteByteArray(signed char *pArray, unsigned short uLength, int bPrepend);
    int ReadRemoveVerifyProtocolVersion();
    void ReadRemoveSignature();
    char *ReadString();
    void FinishBaseBlock(unsigned char uBlockID, int bWriteTimestamp, int bSign);
    void WriteString(char *szString, int bPrepend);

    __MASSIVE_ENUM_REQUEST_TYPE m_eRequestType;    // 0x14
    __MASSIVE_ENUM_REQUEST_STATUS m_eStatus;       // 0x18
    char *m_pData;                                 // 0x1C: request, later response bytes
    int m_iReadWritePos;                           // 0x20
    int m_iDataLength;                             // 0x24: bytes used
    int m_iBufferSize;                             // 0x28: bytes allocated
    CRequestBuilder *m_pRequestBuilder;            // 0x2C
    signed char *m_pSignature;                     // 0x30: HMAC signature read from the response
    unsigned __int64 m_uDownloadTime;              // 0x38: start time, then milliseconds once complete
    int m_bWrapped;                                // 0x40
    int m_bOwnsData;                               // 0x44: cleared by TakeDataOwnership
    int m_iResponseSize;                           // 0x48: buffer size reserved for the response

    static char m_arbyVerificationToken[33];       // random token sent with OpenSession, HMAC key
    static char *m_szThirdPartyID;
    static char *m_szThirdPartyService;
    static unsigned int m_u32MassiveSessionID;
    static unsigned int m_u32MassivePlayerID;
    static char m_arbyPublicKey[144];
};

} // namespace MassiveAdClient3

#endif // REQUESTOBJECT_H
