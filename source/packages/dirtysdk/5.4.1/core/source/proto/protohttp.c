// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoHttp: HTTP 1.1 client over ProtoSSL (plain or secure): formats HEAD/GET/POST/PUT
/// requests, keeps connections alive between requests to the same server, parses the response header,
/// follows redirections and delivers the body (plain or chunked) through a receive buffer.

#include "dirtydefs.h"
#include "dirtylib.h"
#include "dirtymem.h"
#include "protohttp.h"
#include "protossl.h"
#include "platform/platform.h"

#include <stdlib.h>
#include <string.h>

/*** Defines **********************************************************************************/

#define PROTOHTTP_MEMID         ('phtp')        //!< memory id of the module state and buffer
#define PROTOHTTP_TIMEOUT       (30*1000)       //!< default ProtoHttp timeout
#define PROTOHTTP_MAXREDIRECT   (3)             //!< default maximum allowed redirections
#define PROTOHTTP_HDRCACHESIZE  (1024)          //!< size of the received/sent header caches
#define PROTOHTTP_MINBUFSIZE    (4096)          //!< smallest receive buffer

/*** Type Definitions *************************************************************************/

/// ProtoHttp module state (3432 bytes; protohttp.h declares it opaque): the ProtoSSL connection, header
/// callback, current server, transfer state and header values, the receive buffer and its offsets,
/// redirection and timeout bookkeeping, the received/sent header caches, the user append header and
/// the host name, plus option flags.
struct ProtoHttpRefT
{
    ProtoSSLRefT *pSsl;
    void (*pCustomHeaderCb)(ProtoHttpRefT *, char *, unsigned int, const char *, unsigned int, void *);
    void *pCallbackRef;
    int iMemGroup;
    int iPort;
    int iSecure;
    enum
    {
        ST_IDLE = 0,
        ST_CONN = 1,
        ST_SEND = 2,
        ST_RESP = 3,
        ST_HEAD = 4,
        ST_BODY = 5,
        ST_DONE = 6,
        ST_FAIL = 7
    } eState;
    int iHdrCode;
    int iHdrDate;
    int iHeadSize;
    int iBodySize;
    int iRecvSize;
    char *pInpBuf;
    int iInpMax;
    int iInpOff;
    int iInpLen;
    int iInpCnt;
    int iChkLen;
    int iNumRedirect;
    int iMaxRedirect;
    char *pLocation;
    unsigned int uTimeout;
    unsigned int uTimer;
    int iKeepAlive;
    char strHdr[1024];
    char strRequestHdr[1024];
    char strAppendHdr[1024];
    char strHost[256];
    unsigned char bTimeout;
    unsigned char bChunked;
    unsigned char bHeadOnly;
    unsigned char bCloseHdr;
    unsigned char iVerbose;
    unsigned char bVerifyHdr;
    unsigned char bHttp1_0;
    unsigned char bCompactRecv;
};

// C gives the enumerators of the state enum above file scope; C++ scopes them inside ProtoHttpRefT.
#ifdef __cplusplus
#define ST_IDLE ProtoHttpRefT::ST_IDLE
#define ST_CONN ProtoHttpRefT::ST_CONN
#define ST_SEND ProtoHttpRefT::ST_SEND
#define ST_RESP ProtoHttpRefT::ST_RESP
#define ST_HEAD ProtoHttpRefT::ST_HEAD
#define ST_BODY ProtoHttpRefT::ST_BODY
#define ST_DONE ProtoHttpRefT::ST_DONE
#define ST_FAIL ProtoHttpRefT::ST_FAIL
#endif

/*** Private Functions ************************************************************************/

/**
  \brief Parse a URL into its kind ("http", "https"), host and port.
  \param pUrl       URL to parse.
  \param pKind      Receives the URL kind (empty if there is none).
  \param iKindSize  Size of pKind.
  \param pHost      Receives the host name.
  \param iHostSize  Size of pHost.
  \param pPort      Receives the port (zero if the URL has none).
  \return           Pointer to the rest of the URL (path and arguments).
*/
// 0x8320BE40
static const char *_ProtoHttpParseUrl(const char *pUrl, char *pKind, int iKindSize, char *pHost, int iHostSize, int *pPort)
{
    const char *s;
    int i;
    int iPort;

    // skip any leading white-space
    while ((*pUrl != 0) && (*pUrl <= ' '))
    {
        pUrl++;
    }

    // see if there is a protocol reference
    *pKind = '\0';
    for (s = pUrl; (*s >= 'a') && (*s <= 'z'); s++)
    {
    }
    if ((*s == ':') && ((s-pUrl) < iKindSize))
    {
        // copy over the protocol kind
        for (i = 0; pUrl[i] != ':'; i++)
        {
            pKind[i] = pUrl[i];
        }
        pUrl += i+1;
        pKind[i] = '\0';
    }

    // skip past any white space
    while ((*pUrl != 0) && (*pUrl <= ' '))
    {
        pUrl++;
    }

    // skip optional //
    if ((pUrl[0] == '/') && (pUrl[1] == '/'))
    {
        pUrl += 2;
    }

    // extract the server name
    for (i = 0; i < (iHostSize-1); i++)
    {
        // make sure the data is valid
        if ((*pUrl <= ' ') || (*pUrl == '/') || (*pUrl == '?') || (*pUrl == ':'))
        {
            break;
        }
        pHost[i] = *pUrl++;
    }
    pHost[i] = '\0';

    // extract the port if included
    iPort = 0;
    if (*pUrl == ':')
    {
        for (pUrl++, iPort = 0; (*pUrl >= '0') && (*pUrl <= '9'); pUrl++)
        {
            iPort = (iPort * 10) + (*pUrl & 15);
        }
    }
    *pPort = iPort;

    // skip past white space to arguments
    while ((*pUrl != 0) && (*pUrl <= ' '))
    {
        pUrl++;
    }

    // return pointer to arguments
    return(pUrl);
}

/**
  \brief Close the connection to the server, if open.
  \param pState   Module state.
  \param pReason  Reason, for the debug output.
*/
// 0x8320C180
static void _ProtoHttpClose(ProtoHttpRefT *pState, const char *pReason)
{
    // nothing to do if not connected
    if (ProtoSSLStat(pState->pSsl, 'stat', NULL, 0) < 0)
    {
        return;
    }

    NetPrintfCode("protohttp: closing connection: %s\n", pReason);
    ProtoSSLDisconnect(pState->pSsl);
    pState->bCloseHdr = FALSE;
}

/**
  \brief Reset the transfer state before a request.
  \param pState  Module state.
*/
// 0x8320C1F8
static void _ProtoHttpReset(ProtoHttpRefT *pState)
{
    memset(pState->strHdr, 0, sizeof(pState->strHdr));
    memset(pState->strRequestHdr, 0, sizeof(pState->strRequestHdr));
    pState->eState = ST_IDLE;
    pState->iHdrCode = -1;
    pState->iHdrDate = 0;
    pState->iBodySize = 0;
    pState->iHeadSize = 0;
    pState->iRecvSize = 0;
    pState->iInpOff = 0;
    pState->iChkLen = 0;
    pState->iNumRedirect = 0;
    pState->pLocation = NULL;
    pState->bTimeout = FALSE;
    pState->bChunked = FALSE;
    pState->bHeadOnly = FALSE;
}

/**
  \brief Format a request header into the buffer: request line, host, content length, "Connection: Close"
         without keep-alive, then the default user agent and accept fields, which the append header
         replaces if one is set; the custom header callback may add more.
  \param pState    Module state.
  \param pUrl      URL path and arguments.
  \param pHost     Server name.
  \param iPort     Server port.
  \param pRequest  Request name ("GET", ...).
  \param pData     Request data (for the custom header callback).
  \param uDataLen  Request data size (content length).
  \return          Zero.
*/
// 0x8320C2E0
static int _ProtoHttpFormatRequest(ProtoHttpRefT *pState, const char *pUrl, const char *pHost, int iPort, const char *pRequest, const char *pData, unsigned int uDataLen)
{
    int iQueryPos;

    // format request header
    ds_snzprintf(pState->pInpBuf, pState->iInpMax, "%s %s HTTP/1.1\r\nHost: %s:%d\r\nContent-Length: %d\r\n%sUser-Agent: Custom/1.1\r\nAccept: */*\r\n",
        pRequest, pUrl, pHost, iPort, uDataLen, (pState->iKeepAlive == 0) ? "Connection: Close\r\n" : "");

    // replace the default user agent and accept fields with the append header, if set
    if (pState->strAppendHdr[0] != '\0')
    {
        char *pAppend;
        if ((pAppend = ds_stristr(pState->pInpBuf, "User-Agent")) != NULL)
        {
            *pAppend = '\0';
            ds_strnzcat(pState->pInpBuf, pState->strAppendHdr, pState->iInpMax);
        }
    }

    // call custom header format callback, if specified
    if (pState->pCustomHeaderCb != NULL)
    {
        pState->pCustomHeaderCb(pState, pState->pInpBuf, pState->iInpMax, pData, uDataLen, pState->pCallbackRef);
    }

    // append header terminator
    iQueryPos = ds_strnzcat(pState->pInpBuf, "\r\n", pState->iInpMax);

    // save a copy of the header
    ds_strnzcpy(pState->strRequestHdr, pState->pInpBuf, sizeof(pState->strRequestHdr));
    if (pState->iVerbose > 0)
    {
        NetPrintfCode("protohttp: sending request:\n");
        NetPrintWrapCode(pState->pInpBuf, 80);
    }

    // header is the buffer content to send
    pState->iInpLen = iQueryPos;
    return(0);
}

/**
  \brief Start a request: parse the URL, open a new connection unless the current one can be kept
         (same server, port and security, connected and idle or done), format the header with as much of
         the data as fits, and start sending.
  \param pState        Module state.
  \param pUrl          URL.
  \param pData         Request data (NULL for none; a string if iDataSize is zero or less).
  \param iDataSize     Request data size.
  \param eRequestType  Request type.
  \return              Number of data bytes included in the request, or -2 if formatting failed.
*/
// 0x8320BB08
static int _ProtoHttpRequest(ProtoHttpRefT *pState, const char *pUrl, const char *pData, int iDataSize, ProtoHttpRequestTypeE eRequestType)
{
    char strHost[256];
    char strKind[8];
    int iSecure;
    int iPort = 0;
    int eState = pState->eState;
    static const char _strRequestNames[PROTOHTTP_NUMREQUESTTYPES][6] = { "HEAD", "GET", "POST", "PUT" };

    // reset various state
    _ProtoHttpReset(pState);

    // parse the url for kind, host, and port
    pUrl = _ProtoHttpParseUrl(pUrl, strKind, sizeof(strKind), strHost, sizeof(strHost), &iPort);
    iSecure = (ds_stricmp(strKind, "https") == 0);

    // if port is unspecified, set it here to a standard port
    if (iPort == 0)
    {
        iPort = iSecure ? 443 : 80;
    }

    // need a new connection if not connected, the server changed or the previous transfer did not finish
    if ((ProtoSSLStat(pState->pSsl, 'stat', NULL, 0) < 0) || (iSecure != pState->iSecure) || (ds_stricmp(strHost, pState->strHost) != 0) ||
        (iPort != pState->iPort) || ((eState != ST_IDLE) && (eState != ST_DONE)))
    {
        _ProtoHttpClose(pState, "new connection");
        // save new server/port/security state
        ds_strnzcpy(pState->strHost, strHost, sizeof(pState->strHost));
        pState->iPort = iPort;
        pState->iSecure = iSecure;
        // reset keep-alive
        pState->iKeepAlive = 0;
    }

    // a string as data: get its length
    if ((pData != NULL) && (iDataSize <= 0))
    {
        iDataSize = strlen(pData);
    }

    // format the request header
    if (_ProtoHttpFormatRequest(pState, pUrl, strHost, iPort, _strRequestNames[eRequestType], pData, iDataSize) < 0)
    {
        return(-2);
    }

    // append data to header?
    if ((pData != NULL) && (iDataSize != 0))
    {
        // see how much data will fit into the buffer
        if (iDataSize > pState->iInpMax-pState->iInpLen)
        {
            iDataSize = pState->iInpMax-pState->iInpLen;
        }
        // copy data into buffer
        memcpy(pState->pInpBuf+pState->iInpLen, pData, iDataSize);
        pState->iInpLen += iDataSize;
    }

    // set headonly status
    pState->bHeadOnly = (eRequestType == PROTOHTTP_REQUESTTYPE_HEAD);

    // set connection timeout
    pState->uTimer = NetTick() + pState->uTimeout;

    // reuse the connection, or connect to the server
    if (pState->iKeepAlive == 0)
    {
        ProtoSSLConnect(pState->pSsl, iSecure, strHost, 0, pState->iPort);
        pState->eState = ST_CONN;
    }
    else
    {
        pState->eState = ST_SEND;
    }
    pState->iKeepAlive += 1;

    // start the transfer
    ProtoHttpUpdate(pState);
    return(iDataSize);
}

/**
  \brief Parse the received header once the blank line that ends it is in the buffer: check the
         result type, get the result code, content length, modification date, chunked encoding,
         redirect location and close request, and cache the header.
  \param pState  Module state.
  \return        Zero when parsed, -1 if the header is incomplete, -2 if it is not an HTTP header.
*/
// 0x8320D808
static int _ProtoHttpParseHeader(ProtoHttpRefT *pState)
{
    char *s = pState->pInpBuf;
    char *t = pState->pInpBuf+pState->iInpLen-3;

    // scan for blank line marking body start
    while ((s != t) && ((s[0] != '\r') || (s[1] != '\n') || (s[2] != '\r') || (s[3] != '\n')))
    {
        s++;
    }
    if (s == t)
    {
        // header is incomplete
        return(-1);
    }

    // save the head size
    pState->iHeadSize = s+4-pState->pInpBuf;
    // terminate header for easy parsing
    s[2] = s[3] = 0;

    // make sure the header is valid
    if (pState->bVerifyHdr && strncmp(pState->pInpBuf, "HTTP", 4))
    {
        // header is invalid
        NetPrintfCode("protohttp: invalid result type\n");
        pState->eState = ST_FAIL;
        return(-2);
    }

    // detect if it is a 1.0 response
    pState->bHttp1_0 = !strncmp(pState->pInpBuf, "HTTP/1.0", 8);
    if (pState->iVerbose > 0)
    {
        NetPrintfCode("protohttp: received response header:\n");
        NetPrintWrapCode(pState->pInpBuf, 80);
    }

    // parse header code: skip the version, then read the number
    s = pState->pInpBuf;
    while ((*s != 0) && (*s > ' '))
    {
        s++;
    }
    while ((*s != 0) && (*s <= ' '))
    {
        s++;
    }
    for (pState->iHdrCode = 0; (*s >= '0') && (*s <= '9'); s++)
    {
        pState->iHdrCode = (pState->iHdrCode * 10) + (*s & 15);
    }

    // parse content-length field
    pState->iBodySize = -1;
    if ((s = ds_stristr(pState->pInpBuf, "\nContent-Length:")) != NULL)
    {
        for (s += 1; (*s >= ' ') && ((*s < '0') || (*s > '9')); s++)
        {
        }
        pState->iBodySize = 0;
        while ((*s >= '0') && (*s <= '9'))
        {
            pState->iBodySize = (pState->iBodySize * 10) + (*s++ & 15);
        }
    }

    // parse last-modified header (date after the 15-character field name)
    pState->iHdrDate = 0;
    if ((s = ds_stristr(pState->pInpBuf, "\nLast-Modified:")) != NULL)
    {
        pState->iHdrDate = ds_strtotime(s+15);
    }

    // parse transfer-encoding header
    if ((s = ds_stristr(pState->pInpBuf, "\nTransfer-Encoding: chunked")) != NULL)
    {
        pState->bChunked = TRUE;
    }

    // remember the redirect location
    pState->pLocation = ds_stristr(pState->pInpBuf, "\nLocation:");

    // parse connection header
    pState->bCloseHdr = (ds_stristr(pState->pInpBuf, "\nConnection: close") != NULL);

    // copy header to header cache
    ds_strnzcpy(pState->strHdr, pState->pInpBuf, sizeof(pState->strHdr));

    // remove header from input buffer
    pState->iInpOff = pState->iHeadSize;
    pState->iInpCnt = pState->iInpLen - pState->iHeadSize;
    return(0);
}

/**
  \brief Follow a redirection: copy the Location URL to the end of the buffer and request it with a
         new connection (fails if there is no location or there were too many redirections).
  \param pState  Module state.
*/
// 0x8320DCA0
static void _ProtoHttpRedirect(ProtoHttpRefT *pState)
{
    char *pStr = pState->pLocation;
    const char *pUrl;
    int iUrl;

    // make sure there is a location header
    if (pStr == NULL)
    {
        NetPrintfCode("protohttp: no location included in redirect header\n");
        pState->eState = ST_FAIL;
        return;
    }

    // increment redirect count, and bail if too many
    if (++pState->iNumRedirect > pState->iMaxRedirect)
    {
        NetPrintfCode("protohttp: maximum number of redirections (%d) exceeded\n", pState->iMaxRedirect);
        pState->eState = ST_FAIL;
        return;
    }

    // skip the field name, then the white space
    while ((*pStr != 0) && (*pStr != ' '))
    {
        pStr++;
    }
    while ((*pStr != 0) && (*pStr <= ' '))
    {
        pStr++;
    }

    // measure the url (with its terminator) and copy it to the end of the input buffer
    for (iUrl = 0; pStr[iUrl] > ' '; iUrl++)
    {
    }
    iUrl += 1;
    pUrl = &pState->pInpBuf[pState->iInpMax - iUrl];
    for (; iUrl > 0; iUrl--)
    {
        pState->pInpBuf[pState->iInpMax - iUrl] = *pStr++;
    }
    pState->pInpBuf[pState->iInpMax - 1] = '\0';

    // request the new location on a new connection
    pState->iKeepAlive = 0;
    ProtoHttpGet(pState, pUrl, pState->bHeadOnly);
}

/**
  \brief Process chunked encoding: parse a new chunk's size line, and return how much of the current
         chunk can be passed on.
  \param pState   Module state.
  \param iBufMax  Most data the caller takes.
  \return         Number of bytes available.
*/
// 0x8320C7B0
static int _ProtoHttpChunkProcess(ProtoHttpRefT *pState, int iBufMax)
{
    int iChkSize;
    int iLen;

    // if no new data, bail
    if (pState->iInpLen == pState->iInpOff)
    {
        return(0);
    }

    // see if we are starting a new chunk
    if (pState->iChkLen == 0)
    {
        char *s = pState->pInpBuf+pState->iInpOff;
        char *s2;
        char *t = pState->pInpBuf+pState->iInpLen-1;

        // make sure we have a complete chunk header
        for (s2 = s; (s2 < t) && ((s2[0] != '\r') || (s2[1] != '\n')); s2++)
        {
        }
        if (s2 == t)
        {
            return(0);
        }

        // get the chunk length
        if ((pState->iChkLen = strtol(s, NULL, 16)) == 0)
        {
            // terminating chunk: discard the rest
            pState->iInpOff = pState->iInpLen;
            return(0);
        }

        // remove header from input
        pState->iInpOff += s2-s+2;
    }

    // calculate length
    if ((iLen = pState->iInpLen - pState->iInpOff) > iBufMax)
    {
        iLen = iBufMax;
    }

    // have we got all the data?
    if (iLen >= pState->iChkLen)
    {
        if (iLen >= pState->iChkLen+2)
        {
            // got chunk and trailer, so consume it
            iChkSize = pState->iChkLen;
            pState->iChkLen = 0;
        }
        else if (pState->iInpLen == pState->iInpMax)
        {
            // the trailing crlf does not fit: pass on half the data and compact the buffer
            iChkSize = iLen/2;
            pState->iChkLen -= iChkSize;
            // tell ProtoHttpRecv() to compact recv buffer next time around
            pState->bCompactRecv = TRUE;
        }
        else
        {
            // wait for the trailing crlf
            iChkSize = 0;
        }
    }
    else
    {
        iChkSize = iLen;
        pState->iChkLen -= iChkSize;
    }
    return(iChkSize);
}

/**
  \brief Try to send some data; sending restarts the timeout.
  \param pState   Module state.
  \param pStrBuf  Data to send.
  \param iSize    Size of the data.
  \return         Bytes sent, or negative on error (the transfer fails).
*/
// 0x8320CC48
static int _ProtoHttpSend(ProtoHttpRefT *pState, const char *pStrBuf, int iSize)
{
    int iResult;

    // try and send some data
    if ((iResult = ProtoSSLSend(pState->pSsl, pStrBuf, iSize)) > 0)
    {
        // sent data, so update timeout
        pState->uTimer = NetTick() + pState->uTimeout;
    }
    else if (iResult < 0)
    {
        NetPrintfCode("protohttp: error %d sending %d bytes\n", iResult, iSize);
        pState->eState = ST_FAIL;
    }
    return(iResult);
}

/**
  \brief Try to receive some data; receiving restarts the timeout.
  \param pState   Module state.
  \param pStrBuf  Receive buffer.
  \param iSize    Size of the buffer.
  \return         Bytes received, or the ProtoSSLRecv result.
*/
// 0x8320DEB0
static int _ProtoHttpRecv(ProtoHttpRefT *pState, char *pStrBuf, int iSize)
{
    int iResult;

    // try and receive some data
    if ((iResult = ProtoSSLRecv(pState->pSsl, pStrBuf, iSize)) > 0)
    {
        if (pState->iVerbose > 3)
        {
            NetPrintMemCode(pStrBuf, iResult, "http-recv");
        }
        // received data, so update timeout
        pState->uTimer = NetTick() + pState->uTimeout;
    }
    return(iResult);
}

/*** Public Functions *************************************************************************/

/**
  \brief Allocate a ProtoHttp module (in the current memory group) with its ProtoSSL connection.
  \param iBufSize  Size of the receive buffer (at least 4096).
  \return          Module state, or NULL if an allocation failed.
*/
// 0x8320B880
ProtoHttpRefT *ProtoHttpCreate(int iBufSize)
{
    ProtoHttpRefT *pState;
    int iMemGroup;

    // query current mem group data
    iMemGroup = DirtyMemGroupQuery();

    // clamp the buffer size
    if (iBufSize < PROTOHTTP_MINBUFSIZE)
    {
        iBufSize = PROTOHTTP_MINBUFSIZE;
    }

    // allocate the resources
    if ((pState = (ProtoHttpRefT *)DirtyMemAlloc(sizeof(*pState), PROTOHTTP_MEMID, iMemGroup)) == NULL)
    {
        NetPrintfCode("protohttp: unable to allocate module state\n");
        return(NULL);
    }
    memset(pState, 0, sizeof(*pState));

    // allocate ssl state
    if ((pState->pSsl = ProtoSSLCreate()) == NULL)
    {
        NetPrintfCode("protohttp: unable to allocate ssl module\n");
        ProtoHttpDestroy(pState);
        return(NULL);
    }

    // allocate the receive buffer
    if ((pState->pInpBuf = (char *)DirtyMemAlloc(iBufSize, PROTOHTTP_MEMID, iMemGroup)) == NULL)
    {
        NetPrintfCode("protohttp: unable to allocate protohttp buffer\n");
        ProtoHttpDestroy(pState);
        return(NULL);
    }

    // init state
    pState->iMemGroup = iMemGroup;
    pState->eState = ST_IDLE;
    pState->iInpMax = iBufSize;
    pState->uTimeout = PROTOHTTP_TIMEOUT;
    pState->bVerifyHdr = TRUE;
    pState->iVerbose = 1;
    pState->iMaxRedirect = PROTOHTTP_MAXREDIRECT;
    return(pState);
}

/**
  \brief Set the custom header callback.
  \param pState           Module state.
  \param pCustomHeaderCb  Callback called with each request header being built (may be NULL).
  \param pCallbackRef     User reference passed to the callback.
*/
// 0x8320B9F8
void ProtoHttpCallback(ProtoHttpRefT *pState, ProtoHttpCustomHeaderCbT *pCustomHeaderCb, void *pCallbackRef)
{
    pState->pCustomHeaderCb = pCustomHeaderCb;
    pState->pCallbackRef = pCallbackRef;
}

/**
  \brief Destroy a ProtoHttp module, its ProtoSSL connection and buffer.
  \param pState  Module state.
*/
// 0x8320BA38
void ProtoHttpDestroy(ProtoHttpRefT *pState)
{
    if (pState->pSsl != NULL)
    {
        ProtoSSLDestroy(pState->pSsl);
    }
    if (pState->pInpBuf != NULL)
    {
        DirtyMemFree(pState->pInpBuf, PROTOHTTP_MEMID, pState->iMemGroup);
    }
    DirtyMemFree(pState, PROTOHTTP_MEMID, pState->iMemGroup);
}

/**
  \brief Start a GET (or HEAD) request.
  \param pState     Module state.
  \param pUrl       URL.
  \param bHeadOnly  TRUE for a HEAD request.
  \return           Zero, or -2 if the request could not be formatted.
*/
// 0x8320BAB8
int ProtoHttpGet(ProtoHttpRefT *pState, const char *pUrl, unsigned int bHeadOnly)
{
    return(_ProtoHttpRequest(pState, pUrl, NULL, 0, bHeadOnly ? PROTOHTTP_REQUESTTYPE_HEAD : PROTOHTTP_REQUESTTYPE_GET));
}

/**
  \brief Receive body data.
  \param pState   Module state.
  \param pBuffer  Buffer for the data (NULL to skip it).
  \param iBufMin  Least data to return (clamped to 1..buffer size).
  \param iBufMax  Most data to return.
  \return         Bytes received, zero if not enough data yet, or PROTOHTTP_RECVDONE, PROTOHTTP_RECVFAIL,
                  PROTOHTTP_RECVWAIT (no body yet), PROTOHTTP_RECVHEAD (HEAD request).
*/
// 0x8320C4B0
int ProtoHttpRecv(ProtoHttpRefT *pState, char *pBuffer, int iBufMin, int iBufMax)
{
    int iLen;

    // check the state
    if (pState->eState == ST_FAIL)
        return(PROTOHTTP_RECVFAIL);
    if ((pState->eState != ST_BODY) && (pState->eState != ST_DONE))
        return(PROTOHTTP_RECVWAIT);

    // if they only wanted head, thats all they get
    if (pState->bHeadOnly == TRUE)
        return(PROTOHTTP_RECVHEAD);

    // make sure range is valid
    if (iBufMax < 1)
        return(0);

    // clamp the range
    if (iBufMin < 1)
        iBufMin = 1;
    if (iBufMax < iBufMin)
        iBufMax = iBufMin;
    if (iBufMin > pState->iInpMax)
        iBufMin = pState->iInpMax;
    if (iBufMax > pState->iInpMax)
        iBufMax = pState->iInpMax;

    // see if we need to shift buffer
    if ((iBufMin > pState->iInpMax-pState->iInpOff) || (pState->bCompactRecv == TRUE))
    {
        // compact receive buffer
        memmove(pState->pInpBuf, pState->pInpBuf+pState->iInpOff, pState->iInpLen-pState->iInpOff);
        pState->iInpLen -= pState->iInpOff;
        pState->iInpOff = 0;
        pState->bCompactRecv = FALSE;
        // give chance to get more data
        ProtoHttpUpdate(pState);
    }

    // figure out how much data is available
    if (pState->bChunked == TRUE)
    {
        iLen = _ProtoHttpChunkProcess(pState, iBufMax);
    }
    else if ((iLen = (pState->iInpLen - pState->iInpOff)) > iBufMax)
    {
        iLen = iBufMax;
    }

    // check for end of data
    if ((iLen == 0) && (pState->eState == ST_DONE))
    {
        return(PROTOHTTP_RECVDONE);
    }

    // see if there is enough to return
    if ((iLen >= iBufMin) || (pState->iInpCnt == pState->iBodySize))
    {
        // return data to caller
        if (pBuffer != NULL)
        {
            memcpy(pBuffer, pState->pInpBuf+pState->iInpOff, iLen);
            if (pState->iVerbose > 3)
            {
                NetPrintMemCode(pBuffer, iLen, "http-read");
            }
        }
        pState->iInpOff += iLen;

        // if we're at the end of a chunk, skip trailing crlf
        if ((pState->bChunked == TRUE) && (pState->iChkLen == 0))
        {
            pState->iInpOff += 2;
        }

        // return bytes read
        return(iLen);
    }

    // nothing available
    return(0);
}

/**
  \brief Receive the whole body into a buffer (call until it returns non-zero).
  \param pState    Module state.
  \param pBuffer   Buffer for the body (NUL-terminated when complete).
  \param iBufSize  Size of pBuffer.
  \return          Body size when complete, zero while receiving, or a negative PROTOHTTP_RECV* error
                   (PROTOHTTP_RECVBUFF if the body does not fit).
*/
// 0x8320CA20
int ProtoHttpRecvAll(ProtoHttpRefT *pState, char *pBuffer, int iBufSize)
{
    int iRecvMax;
    int iRecvResult;

    // try to read as much data as possible (leave one byte for null termination)
    for (iRecvMax = iBufSize-1; (iRecvResult = ProtoHttpRecv(pState, pBuffer + pState->iRecvSize, 1, iRecvMax - pState->iRecvSize)) > 0; )
    {
        // add to amount received
        pState->iRecvSize += iRecvResult;
        // make sure we haven't filled our buffer
        if (pState->iRecvSize == iRecvMax)
        {
            iRecvResult = PROTOHTTP_RECVBUFF;
            break;
        }
    }

    // check response code
    if (iRecvResult == PROTOHTTP_RECVDONE)
    {
        // null-terminate response & return completion success
        pBuffer[pState->iRecvSize] = '\0';
        return(pState->iRecvSize);
    }
    else if ((iRecvResult < 0) && (iRecvResult != PROTOHTTP_RECVWAIT))
    {
        // an error occurred
        NetPrintfCode("protohttp: error %d receiving response\n", iRecvResult);
        return(iRecvResult);
    }
    else
    {
        // still receiving
        return(0);
    }
}

/**
  \brief Start a POST (or PUT) request.
  \param pState     Module state.
  \param pUrl       URL.
  \param pData      Data to send (a string if iDataSize is zero or less).
  \param iDataSize  Size of the data.
  \param bDoPut     TRUE for a PUT request.
  \return           Data bytes included in the request (send the rest with ProtoHttpSend), or -2.
*/
// 0x8320CB50
int ProtoHttpPost(ProtoHttpRefT *pState, const char *pUrl, const char *pData, int iDataSize, unsigned int bDoPut)
{
    return(_ProtoHttpRequest(pState, pUrl, pData, iDataSize, bDoPut ? PROTOHTTP_REQUESTTYPE_PUT : PROTOHTTP_REQUESTTYPE_POST));
}

/**
  \brief Send more request data (the part of the POST/PUT data that did not fit in the request).
  \param pState     Module state.
  \param pData      Data to send.
  \param iDataSize  Size of the data.
  \return           Bytes sent, zero while the request is still being sent, -1 when it is past sending.
*/
// 0x8320CBB0
int ProtoHttpSend(ProtoHttpRefT *pState, const char *pData, int iDataSize)
{
    // make sure we are in a sending state
    if (pState->eState < ST_RESP)
    {
        // not ready to send data yet
        return(0);
    }
    else if (pState->eState != ST_RESP)
    {
        // if we're past ST_RESP, an error occurred
        return(-1);
    }

    // clamp the range
    if (iDataSize > pState->iInpMax)
    {
        iDataSize = pState->iInpMax;
    }

    // send the data
    return(_ProtoHttpSend(pState, pData, iDataSize));
}

/**
  \brief Abort the current transfer: close the connection and reset.
  \param pState  Module state.
*/
// 0x8320CCF8
void ProtoHttpAbort(ProtoHttpRefT *pState)
{
    // terminate current connection, if any
    _ProtoHttpClose(pState, "abort");

    // reset state
    _ProtoHttpReset(pState);
}

/**
  \brief Set a module option: 'apnd' append header (pValue; replaces User-Agent/Accept), 'disc' close
         the connection, 'hver' header type verification, 'keep' keep-alive, 'rmax' maximum redirections,
         'spam' debug verbosity, 'time' timeout in ms.
  \param pState    Module state.
  \param iSelect   Option selector.
  \param iValue    Option value.
  \param iValue2   Unused.
  \param pValue    Option data ('apnd').
  \return          Zero, or -1 for an unknown selector (and for 'hver').
*/
// 0x8320CD30
int ProtoHttpControl(ProtoHttpRefT *pState, int iSelect, int iValue, int iValue2, void *pValue)
{
    if (iSelect == 'apnd')
    {
        ds_strnzcpy(pState->strAppendHdr, (const char *)pValue, sizeof(pState->strAppendHdr));
        return(0);
    }
    if (iSelect == 'disc')
    {
        _ProtoHttpClose(pState, "user request");
        return(0);
    }
    if (iSelect == 'hver')
    {
        NetPrintfCode("protohttp: header type verification %s\n", iValue ? "enabled" : "disabled");
        pState->bVerifyHdr = iValue;
    }
    if (iSelect == 'keep')
    {
        NetPrintfCode("protohttp: setting keep-alive to %d\n", iValue);
        pState->iKeepAlive = iValue;
        return(0);
    }
    if (iSelect == 'rmax')
    {
        pState->iMaxRedirect = iValue;
        return(0);
    }
    if (iSelect == 'spam')
    {
        pState->iVerbose = iValue;
        return(0);
    }
    if (iSelect == 'time')
    {
        NetPrintfCode("protohttp: setting timeout to %d ms\n", iValue);
        pState->uTimeout = iValue;
        return(0);
    }
    return(-1);
}

/**
  \brief Return module status: 'sque' ProtoSSL 'sque' status, 'host' server name, 'rtxt' request
         header, 'done' transfer done (1/0, -1 failed), 'data' bytes in the buffer once the body
         arrives, 'code' result code, 'time' timeout occurred; once the header has arrived also 'body'
         body size, 'date' last-modified date, 'head' header size, 'htxt' header text.
  \param pState    Module state.
  \param iSelect   Status selector.
  \param pBuffer   Output buffer ('host', 'rtxt', 'htxt').
  \param iBufSize  Size of pBuffer.
  \return          Selector value, -1 failed or unknown selector, -2 header not received yet.
*/
// 0x8320CEF8
int ProtoHttpStatus(ProtoHttpRefT *pState, int iSelect, void *pBuffer, int iBufSize)
{
    // pass-through to the ssl module
    if (iSelect == 'sque')
    {
        if (pState->pSsl != NULL)
        {
            return(ProtoSSLStat(pState->pSsl, 'sque', NULL, 0));
        }
        return(-1);
    }

    // return current host
    if (iSelect == 'host')
    {
        ds_strnzcpy((char *)pBuffer, pState->strHost, iBufSize);
        return(0);
    }

    // return most recent http request header text
    if (iSelect == 'rtxt')
    {
        ds_strnzcpy((char *)pBuffer, pState->strRequestHdr, iBufSize);
        return(0);
    }

    // done check: negative=failed, zero=pending, positive=done
    if (iSelect == 'done')
    {
        if (pState->eState == ST_FAIL)
            return(-1);
        if (pState->eState == ST_DONE)
            return(1);
        return(0);
    }

    // data check: negative=failed, zero=pending, positive=data ready
    if (iSelect == 'data')
    {
        if (pState->eState == ST_FAIL)
            return(-1);
        if ((pState->eState == ST_BODY) || (pState->eState == ST_DONE))
            return(pState->iInpLen);
        return(0);
    }

    // return response code
    if (iSelect == 'code')
        return(pState->iHdrCode);

    // return timeout indicator
    if (iSelect == 'time')
        return(pState->bTimeout);

    // check the state
    if (pState->eState == ST_FAIL)
        return(-1);
    if ((pState->eState != ST_BODY) && (pState->eState != ST_DONE))
        return(-2);

    // parse the tokens
    if (iSelect == 'head')
    {
        return(pState->iHeadSize);
    }
    if (iSelect == 'body')
    {
        return(pState->iBodySize);
    }
    if (iSelect == 'date')
    {
        return(pState->iHdrDate);
    }
    if (iSelect == 'htxt')
    {
        ds_strnzcpy((char *)pBuffer, pState->strHdr, iBufSize);
        return(0);
    }

    // invalid token
    return(-1);
}

/**
  \brief Give time to the module: timeout check, connection, sending the request, receiving the
         header (then redirection) and buffering the body; closes the connection on failure or when
         the server asked for it.
  \param pState  Module state.
*/
// 0x8320D1A0
void ProtoHttpUpdate(ProtoHttpRefT *pState)
{
    int iResult;
    char strData[256];

    // give time to comm module
    ProtoSSLUpdate(pState->pSsl);

    // check for timeout
    if ((pState->eState != ST_IDLE) && (pState->eState != ST_DONE) && (pState->eState != ST_FAIL) && ((int)(NetTick()-pState->uTimer) >= 0))
    {
        NetPrintfCode("protohttp: server timeout (state=%d)\n", pState->eState);
        pState->eState = ST_FAIL;
        pState->bTimeout = TRUE;
    }

    // see if connection is complete
    if (pState->eState == ST_CONN)
    {
        iResult = ProtoSSLStat(pState->pSsl, 'stat', NULL, 0);
        if (iResult > 0)
        {
            pState->uTimer = NetTick() + pState->uTimeout;
            pState->eState = ST_SEND;
        }
        if (iResult < 0)
        {
            NetPrintfCode("protohttp: ST_CONN got ST_FAIL (err=%d)\n", iResult);
            pState->eState = ST_FAIL;
        }
    }

    // send buffered header+data to webserver
    if (pState->eState == ST_SEND)
    {
        if ((iResult = _ProtoHttpSend(pState, pState->pInpBuf+pState->iInpOff, pState->iInpLen)) > 0)
        {
            pState->iInpOff += iResult;
            pState->iInpLen -= iResult;
            if (pState->iInpLen == 0)
            {
                pState->eState = ST_RESP;
                pState->iInpOff = 0;
            }
        }
    }

    // wait for initial response
    if (pState->eState == ST_RESP)
    {
        // try for the first byte of the response
        iResult = _ProtoHttpRecv(pState, strData, 1);
        if (iResult > 0)
        {
            pState->pInpBuf[0] = strData[0];
            pState->iInpLen = 1;
            pState->eState = ST_HEAD;
        }
        if (iResult < 0)
        {
            if (pState->iKeepAlive > 1)
            {
                // the server may have closed the kept connection: reconnect and send the request again
                NetPrintfCode("protohttp: recv failure on reused connection; reconnecting\n");
                _ProtoHttpClose(pState, "retry");
                ProtoSSLConnect(pState->pSsl, pState->iSecure, pState->strHost, 0, pState->iPort);
                pState->eState = ST_CONN;
            }
            else
            {
                NetPrintfCode("protohttp: ST_HEAD byte0 got ST_FAIL (err=%d)\n", iResult);
                pState->iInpLen = 0;
                pState->eState = ST_FAIL;
            }
        }
    }

    // try to receive header data
    if (pState->eState == ST_HEAD)
    {
        // append data to buffer
        if ((iResult = _ProtoHttpRecv(pState, pState->pInpBuf+pState->iInpLen, pState->iInpMax - pState->iInpLen)) > 0)
        {
            pState->iInpLen += iResult;
        }
        // deal with network error
        if (iResult < 0)
        {
            NetPrintfCode("protohttp: ST_HEAD append got ST_FAIL (err=%d, len=%d)\n", iResult, pState->iInpLen);
            pState->eState = ST_FAIL;
        }
    }

    // see if header is complete
    if ((pState->eState == ST_HEAD) && (pState->iInpLen > 4))
    {
        // try parsing header
        if (_ProtoHttpParseHeader(pState) < 0)
        {
            // not there yet
            return;
        }

        // an HTTP/1.0 response that has data but says zero length really has unknown length
        if ((pState->bHttp1_0 == TRUE) && (pState->iBodySize == 0) && (pState->iInpCnt > 0))
        {
            pState->iBodySize = -1;
        }

        // header-only, whole body already in the buffer, or more to come
        if (pState->bHeadOnly == TRUE)
        {
            pState->eState = ST_DONE;
        }
        else if ((pState->iBodySize >= 0) && (pState->iInpCnt >= pState->iBodySize))
        {
            pState->eState = ST_DONE;
        }
        else
        {
            pState->eState = ST_BODY;
        }

        // handle redirection responses
        if ((pState->iHdrCode/100)*100 == PROTOHTTP_RESPONSE_REDIRECTION)
        {
            _ProtoHttpRedirect(pState);
        }
    }

    // parse incoming body data
    while (pState->eState == ST_BODY)
    {
        // reset pointers if needed
        if ((pState->iInpLen > 0) && (pState->iInpOff == pState->iInpLen))
        {
            pState->iInpOff = pState->iInpLen = 0;
        }

        // try to receive some data, if there is room
        if ((iResult = pState->iInpMax - pState->iInpLen) <= 0)
        {
            iResult = 0;
        }
        else
        {
            iResult = _ProtoHttpRecv(pState, pState->pInpBuf+pState->iInpLen, iResult);
        }

        // check for no data
        if (iResult == 0)
        {
            break;
        }

        // the server closed the connection: done if the body size was unknown or complete
        if ((iResult == PROTOHTTP_RECVDONE) && ((pState->iBodySize == -1) || (pState->iBodySize == pState->iInpCnt)))
        {
            pState->iBodySize = pState->iInpCnt;
            pState->bCloseHdr = TRUE;
            pState->eState = ST_DONE;
            break;
        }

        // check for error
        if (iResult < 0)
        {
            NetPrintfCode("protohttp: ST_FAIL (err=%d)\n", iResult);
            pState->eState = ST_FAIL;
            break;
        }

        // add to buffer
        pState->iInpLen += iResult;
        pState->iInpCnt += iResult;

        // check for end of body
        if ((pState->iBodySize >= 0) && (pState->iInpCnt >= pState->iBodySize))
        {
            pState->eState = ST_DONE;
            break;
        }
    }

    // force disconnect in case of error
    if (pState->eState == ST_FAIL)
    {
        _ProtoHttpClose(pState, "error");
    }

    // handle completion
    if ((pState->eState == ST_DONE) && (pState->bCloseHdr))
    {
        _ProtoHttpClose(pState, "server request");
    }
}

/**
  \brief Append a URL parameter with an integer value ("&name=" given as pParm) to a URL.
  \param pBuffer  URL buffer (NUL-terminated).
  \param iLength  Size of pBuffer.
  \param pParm    Parameter prefix.
  \param iValue   Value.
  \return         Zero.
*/
// 0x8320DF50
int ProtoHttpUrlEncodeIntParm(char *pBuffer, int iLength, const char *pParm, int iValue)
{
    char strValue[32];
    char *pData;

    // format the value
    ds_snzprintf(strValue, sizeof(strValue), "%d", iValue);
    pData = strValue;

    // locate the append point (saving room for the null terminator)
    for (iLength -= 1; (*pBuffer != 0) && (iLength > 0); iLength--)
    {
        pBuffer++;
    }

    // append the parameter
    for (; (*pParm != 0) && (iLength > 0); iLength--)
    {
        *pBuffer++ = *pParm++;
    }

    // append the value
    for (; (*pData != 0) && (iLength > 0); iLength--)
    {
        *pBuffer++ = *pData++;
    }

    // null-terminate string
    *pBuffer = '\0';
    return(0);
}

/**
  \brief Append a URL parameter with a string value to a URL, %-encoding the unsafe characters of the
         value (all but letters and digits).
  \param pBuffer  URL buffer (NUL-terminated).
  \param iLength  Size of pBuffer.
  \param pParm    Parameter prefix.
  \param pData    Value.
  \return         Zero.
*/
// 0x8320E0E0
int ProtoHttpUrlEncodeStrParm(char *pBuffer, int iLength, const char *pParm, const char *pData)
{
    // '0' marks the characters that are %-encoded (digits and hex letters carry their nibble value)
    // (a string literal of exactly 256 characters would leave no room for the terminator in C++)
    static char _strSafe[256] =
    {
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0x00 - 0x0f
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0x10 - 0x1f
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0x20 - 0x2f
        '@', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', '0', '0', '0', '0', '0', '0',  // 0x30 - 0x3f (allow digits)
        '0', 'J', 'K', 'L', 'M', 'N', 'O', '1', '1', '1', '1', '1', '1', '1', '1', '1',  // 0x40 - 0x4f (allow uppercase)
        '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '0', '0', '0', '0', '0',  // 0x50 - 0x5f
        '0', 'J', 'K', 'L', 'M', 'N', 'O', '1', '1', '1', '1', '1', '1', '1', '1', '1',  // 0x60 - 0x6f (allow lowercase)
        '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '1', '0', '0', '0', '0', '0',  // 0x70 - 0x7f
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0x80 - 0x8f
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0x90 - 0x9f
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0xa0 - 0xaf
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0xb0 - 0xbf
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0xc0 - 0xcf
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0xd0 - 0xdf
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',  // 0xe0 - 0xef
        '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0'   // 0xf0 - 0xff
    };
    static char _strHex[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };

    // locate the append point (saving room for the null terminator)
    for (iLength -= 1; (*pBuffer != 0) && (iLength > 0); iLength--)
    {
        pBuffer++;
    }

    // append the parameter
    for (; (*pParm != 0) && (iLength > 0); iLength--)
    {
        *pBuffer++ = *pParm++;
    }

    // encode the value while there is room for an escape sequence
    while ((*pData != 0) && (iLength > 2))
    {
        // escape unsafe characters
        if (_strSafe[*(unsigned char *)pData] == '0')
        {
            unsigned char ch = *pData++;
            *pBuffer++ = '%';
            *pBuffer++ = _strHex[ch>>4];
            *pBuffer++ = _strHex[ch&15];
            iLength -= 3;
        }
        else
        {
            *pBuffer++ = *pData++;
            iLength--;
        }
    }

    // then copy safe characters while there is room
    for (; (*pData != 0) && (iLength > 0) && (_strSafe[*(unsigned char *)pData] != '0'); iLength--)
    {
        *pBuffer++ = *pData++;
    }

    // null-terminate string
    *pBuffer = '\0';
    return(0);
}
