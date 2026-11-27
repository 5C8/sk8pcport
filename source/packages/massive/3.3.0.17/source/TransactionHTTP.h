// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 HTTP transaction: wraps a request in an HTTP POST/GET and unwraps the HTTP response (headers,
/// plain or chunked body) into the request's buffer.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions; the class-name rule names the file).

#ifndef TRANSACTIONHTTP_H
#define TRANSACTIONHTTP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "Transaction.h"
#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// HTTP transport (68 bytes: CTransaction at 0, CMassiveBaseObject at 0x0C, then the header buffer and the body
/// state). The network manager owns one: SetRequest attaches the next request, ProcessRequest puts the HTTP request
/// line and headers in front of its data, ProcessResponse collects the response headers in the HTTP buffer, parses
/// them, and forwards the body (de-chunked if needed) to the request, completing it when the body is in.
class CTransactionHTTP : public CTransaction, public CMassiveBaseObject
{
public:
    CTransactionHTTP();

    virtual ~CTransactionHTTP();

    virtual __MAD_INTERNAL_ERROR ProcessRequest();
    virtual __MAD_INTERNAL_ERROR SetRequest(CRequestObject *pRequest);
    virtual int ProcessResponse(char *pData, int iLength);

private:
    int ParseHeaders();
    void Reset();
    int ForwardChunkedToRequest(char *pData, int iLength);
    int ForwardUnChunkedToRequest(char *pData, int iLength);
    __MAD_INTERNAL_ERROR AllocateHTTPDataBuffer(int iSize);
    void TerminateHTTPData();
    int ForwardToRequest(char *pData, int iLength);
    __MAD_INTERNAL_ERROR ReallocateHTTPDataBuffer(int iSize);
    int ForwardToHTTPData(char *pData, int iLength);

    char *m_pHTTPData;          // 0x20: response headers as received
    char *m_pHTTPDataEnd;       // 0x24: where the next received bytes go
    int m_iHTTPDataLength;      // 0x28
    int m_iHTTPDataSize;        // 0x2C: bytes allocated
    int m_bHeadersComplete;     // 0x30: the blank line after the headers was seen
    int m_bChunked;             // 0x34: Transfer-Encoding: chunked
    int m_iChunkLength;         // 0x38: length of the current chunk
    int m_iChunkBytesRead;      // 0x3C: bytes of the current chunk forwarded so far
    int m_iContentLength;       // 0x40: Content-Length, or the sum of the chunk lengths
};

} // namespace MassiveAdClient3

#endif // TRANSACTIONHTTP_H
