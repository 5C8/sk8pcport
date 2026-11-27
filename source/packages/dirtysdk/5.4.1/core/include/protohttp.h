// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoHttp (C linkage): an HTTP 1.1 client (HEAD, GET, POST and PUT requests, plain or
/// secure through ProtoSSL), with the receive results, the request types and the response codes.

#ifndef PROTOHTTP_H
#define PROTOHTTP_H

#if defined _MSC_VER
    #pragma once
#endif

// defines for ProtoHttpRecv's return result
#define PROTOHTTP_RECVDONE  (-1)    //!< receive operation complete, and all data has been read
#define PROTOHTTP_RECVFAIL  (-2)    //!< receive operation failed
#define PROTOHTTP_RECVWAIT  (-3)    //!< waiting for body data
#define PROTOHTTP_RECVHEAD  (-4)    //!< in headonly mode and header has been received
#define PROTOHTTP_RECVBUFF  (-5)    //!< recvall did not have enough space in the provided buffer

/// HTTP request types.
typedef enum ProtoHttpRequestTypeE
{
    PROTOHTTP_REQUESTTYPE_HEAD = 0,
    PROTOHTTP_REQUESTTYPE_GET = 1,
    PROTOHTTP_REQUESTTYPE_POST = 2,
    PROTOHTTP_REQUESTTYPE_PUT = 3,
    PROTOHTTP_NUMREQUESTTYPES = 4
} ProtoHttpRequestTypeE;

/// HTTP response codes (RFC 2616 section 10), with a generic name for each response class.
typedef enum ProtoHttpResponseE
{
    // 1xx - informational response
    PROTOHTTP_RESPONSE_INFORMATIONAL = 100,
    PROTOHTTP_RESPONSE_CONTINUE = 100,
    PROTOHTTP_RESPONSE_SWITCHPROTO = 101,

    // 2xx - success response
    PROTOHTTP_RESPONSE_SUCCESSFUL = 200,
    PROTOHTTP_RESPONSE_OK = 200,
    PROTOHTTP_RESPONSE_CREATED = 201,
    PROTOHTTP_RESPONSE_ACCEPTED = 202,
    PROTOHTTP_RESPONSE_NONAUTH = 203,
    PROTOHTTP_RESPONSE_NOCONTENT = 204,
    PROTOHTTP_RESPONSE_RESETCONTENT = 205,
    PROTOHTTP_RESPONSE_PARTIALCONTENT = 206,

    // 3xx - redirection response
    PROTOHTTP_RESPONSE_REDIRECTION = 300,
    PROTOHTTP_RESPONSE_MULTIPLECHOICES = 300,
    PROTOHTTP_RESPONSE_MOVEDPERMANENTLY = 301,
    PROTOHTTP_RESPONSE_FOUND = 302,
    PROTOHTTP_RESPONSE_SEEOTHER = 303,
    PROTOHTTP_RESPONSE_NOTMODIFIED = 304,
    PROTOHTTP_RESPONSE_USEPROXY = 305,
    PROTOHTTP_RESPONSE_RESERVED = 306,
    PROTOHTTP_RESPONSE_TEMPREDIRECT = 307,

    // 4xx - client error response
    PROTOHTTP_RESPONSE_CLIENTERROR = 400,
    PROTOHTTP_RESPONSE_BADREQUEST = 400,
    PROTOHTTP_RESPONSE_UNAUTHORIZED = 401,
    PROTOHTTP_RESPONSE_PAYMENTREQUIRED = 402,
    PROTOHTTP_RESPONSE_FORBIDDEN = 403,
    PROTOHTTP_RESPONSE_NOTFOUND = 404,
    PROTOHTTP_RESPONSE_METHODNOTALLOWED = 405,
    PROTOHTTP_RESPONSE_NOTACCEPTABLE = 406,
    PROTOHTTP_RESPONSE_PROXYAUTHREQ = 407,
    PROTOHTTP_RESPONSE_REQUESTTIMEOUT = 408,
    PROTOHTTP_RESPONSE_CONFLICT = 409,
    PROTOHTTP_RESPONSE_GONE = 410,
    PROTOHTTP_RESPONSE_LENGTHREQUIRED = 411,
    PROTOHTTP_RESPONSE_PRECONFAILED = 412,
    PROTOHTTP_RESPONSE_REQENTITYTOOLARGE = 413,
    PROTOHTTP_RESPONSE_REQURITOOLONG = 414,
    PROTOHTTP_RESPONSE_UNSUPPORTEDMEDIA = 415,
    PROTOHTTP_RESPONSE_REQUESTRANGE = 416,
    PROTOHTTP_RESPONSE_EXPECTATIONFAILED = 417,

    // 5xx - server error response
    PROTOHTTP_RESPONSE_SERVERERROR = 500,
    PROTOHTTP_RESPONSE_INTERNALSERVERERROR = 500,
    PROTOHTTP_RESPONSE_NOTIMPLEMENTED = 501,
    PROTOHTTP_RESPONSE_BADGATEWAY = 502,
    PROTOHTTP_RESPONSE_SERVICEUNAVAILABLE = 503,
    PROTOHTTP_RESPONSE_GATEWAYTIMEOUT = 504,
    PROTOHTTP_RESPONSE_HTTPVERSUNSUPPORTED = 505
} ProtoHttpResponseE;

/// HTTP client state (opaque; defined in protohttp.c).
typedef struct ProtoHttpRefT ProtoHttpRefT;

/// Custom header callback: called with the request header being built (buffer and its size) and
/// the request data, so the application can add its own header lines.
typedef void (ProtoHttpCustomHeaderCbT)(ProtoHttpRefT *pState, char *pHeader, unsigned int uHeaderSize, const char *pData, unsigned int uDataLen, void *pUserRef);

#ifdef __cplusplus
extern "C" {
#endif

ProtoHttpRefT *ProtoHttpCreate(int iBufSize);

void ProtoHttpCallback(ProtoHttpRefT *pState, ProtoHttpCustomHeaderCbT *pCustomHeaderCb, void *pCallbackRef);

void ProtoHttpDestroy(ProtoHttpRefT *pState);

int ProtoHttpGet(ProtoHttpRefT *pState, const char *pUrl, unsigned int bHeadOnly);

int ProtoHttpRecv(ProtoHttpRefT *pState, char *pBuffer, int iBufMin, int iBufMax);

int ProtoHttpRecvAll(ProtoHttpRefT *pState, char *pBuffer, int iBufSize);

int ProtoHttpPost(ProtoHttpRefT *pState, const char *pUrl, const char *pData, int iDataSize, unsigned int bDoPut);

int ProtoHttpSend(ProtoHttpRefT *pState, const char *pData, int iDataSize);

void ProtoHttpAbort(ProtoHttpRefT *pState);

int ProtoHttpControl(ProtoHttpRefT *pState, int iSelect, int iValue, int iValue2, void *pValue);

int ProtoHttpStatus(ProtoHttpRefT *pState, int iSelect, void *pBuffer, int iBufSize);

void ProtoHttpUpdate(ProtoHttpRefT *pState);

int ProtoHttpUrlEncodeIntParm(char *pBuffer, int iLength, const char *pParm, int iValue);

int ProtoHttpUrlEncodeStrParm(char *pBuffer, int iLength, const char *pParm, const char *pData);

#ifdef __cplusplus
}
#endif

#endif // PROTOHTTP_H
