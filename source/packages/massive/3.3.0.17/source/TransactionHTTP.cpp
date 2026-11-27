// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 HTTP transaction: puts the HTTP request line and headers in front of a request's data, and
/// collects, parses and strips the HTTP response headers and chunked encoding before the body reaches the request.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <stdio.h>
#include <string.h>

#include "TransactionHTTP.h"
#include "RequestObject.h"
#include "NetworkManager.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

enum
{
    kHTTPStatusOK = 200,
    kHTTPStatusClientError = 400,       // 4xx
    kHTTPStatusServerError = 500,       // 5xx
    kHTTPStatusEnd = 600,
    kHTTPDataBufferSize = 0x400,        // first size of the response header buffer
    kHostLength = 16,                   // dotted IPv4 address and terminator
    kHeadersLength = 512,
    kReasonLength = 256,
    kAddressFamilyInet = 2              // AF_INET
};

// User agent sent with every request: the product name and the library version.
#define MASSIVE_USER_AGENT "Adclient Massive Inc./"
#define MASSIVE_ADCLIENT_VERSION "3.3.0.17"

/**
  \brief Creates the transaction with no request and no header buffer.
*/
// 0x834B8E80
CTransactionHTTP::CTransactionHTTP()
    : CMassiveBaseObject("TransactionHTTP"),
      m_pHTTPData(NULL),
      m_pHTTPDataEnd(NULL),
      m_iHTTPDataLength(0),
      m_iHTTPDataSize(0),
      m_bHeadersComplete(0),
      m_bChunked(0),
      m_iChunkLength(0),
      m_iChunkBytesRead(0),
      m_iContentLength(0)
{
}

/**
  \brief Frees the header buffer.
*/
// 0x834B8F08
CTransactionHTTP::~CTransactionHTTP()
{
    if (m_pHTTPData != NULL)
    {
        InternalFree(m_pHTTPData);
    }
}

/**
  \brief Wraps the request's data in an HTTP request (once per request): method (GET for binary downloads, else
         POST), the request's URL, then the headers (host, content length, content type, user agent).
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_TRANSACTION_NULL_REQUEST without a request.
*/
// 0x834B8F88
__MAD_INTERNAL_ERROR CTransactionHTTP::ProcessRequest()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (m_pRequest == NULL)
    {
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Can not process null request.");
        return MAD_INTERNAL_TRANSACTION_NULL_REQUEST;
    }

    if (!m_pRequest->IsWrapped())
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Processing Request(Wrapping with HTTP Headers)...");
        CRequestObject *pRequest = m_pRequest;
        int iContentLength = pRequest->GetDataLength();
        char szHost[kHostLength] = {0};
        char szHeaders[kHeadersLength] = {0};
        unsigned int u32Address = CNetworkManager::GetServerAddressU32(pRequest->GetServerIndex());
        MassiveInet_ntop(kAddressFamilyInet, &u32Address, szHost, kHostLength);
        if (_snprintf(szHeaders, kHeadersLength,
                      " HTTP/1.1\r\nHost:%s\r\nContent-Length:%d\r\nContent-Type:application/massive\r\nUser-Agent:%s%s"
                      "\r\n\r\n",
                      szHost, iContentLength, MASSIVE_USER_AGENT, MASSIVE_ADCLIENT_VERSION) < 0)
        {
            CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "HTTP Header Buffer too small");
        }

        // Each part goes in front of the data, so they are prepended in reverse order.
        m_pRequest->PrependToRequestBuffer(szHeaders, strlen(szHeaders));
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "HTTP Request Headers:%s", szHeaders);
        char *szURL = m_pRequest->GetRequestURL();
        m_pRequest->PrependToRequestBuffer(szURL, strlen(szURL));
        CLog::Log(LOG_LEVEL_INFO, m_szModuleName, "HTTP Request URL:%s", szURL);
        if (m_pRequest->GetRequestType() == REQUEST_TYPE_DOWNLOAD_BINARY)
        {
            m_pRequest->PrependToRequestBuffer((void *)"GET ", 4);     // VC8: literal to void * implicitly
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "HTTP Method: GET");
        }
        else
        {
            m_pRequest->PrependToRequestBuffer((void *)"POST ", 5);
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "HTTP Method: POST");
        }
        m_pRequest->SetWrapped();
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Done Processing Request(Wrapping with HTTP Headers)");
    }
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Parses the captured response headers: the status line, then (status 200) Content-Length and
         Transfer-Encoding. Other statuses are logged with all their header lines.
  \return 1 for status 200, else 0.
*/
// 0x834B9190
int CTransactionHTTP::ParseHeaders()
{
    if (!m_bHeadersComplete || m_pHTTPData == NULL)
    {
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Can't parse headers if they haven't been fully captured");
        return 0;
    }

    char *szLine = strtok(m_pHTTPData, "\r\n");
    if (szLine == NULL)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Can not read response header");
        return 0;
    }

    int iStatus = 0;
    char szReason[kReasonLength] = {0};
    sscanf(szLine, "%*s %d %256[ a-zA-Z0-9]", &iStatus, szReason);
    if (iStatus == kHTTPStatusOK)
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "HTTP %d %s", iStatus, szReason);
        m_bResponseReceived = 1;
        while ((szLine = strtok(NULL, "\r\n")) != NULL)
        {
            CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "HTTP HEADER %s", szLine);
            if (strstr(szLine, "Content-Length:") != NULL)
            {
                sscanf(szLine, "%*s %d", &m_iContentLength);
            }
            if (strstr(szLine, "Transfer-Encoding: chunked") != NULL)
            {
                m_bChunked = 1;
                CLog::Log(LOG_LEVEL_INFO, m_szModuleName, "Response is chunked.", szLine);
            }
        }
        return 1;
    }

    if (iStatus >= kHTTPStatusClientError && iStatus < kHTTPStatusServerError)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Client Error HTTP %d %s", iStatus, szReason);
        m_bResponseReceived = 1;
        while ((szLine = strtok(NULL, "\r\n")) != NULL)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, szLine);
        }
    }
    else if (iStatus >= kHTTPStatusServerError && iStatus < kHTTPStatusEnd)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Server Error HTTP %d %s", iStatus, szReason);
        m_bResponseReceived = 1;
        while ((szLine = strtok(NULL, "\r\n")) != NULL)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, szLine);
        }
    }
    else
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Unknown HTTP Status %d %s", iStatus, szReason);
        m_bResponseReceived = 1;
    }
    return 0;
}

/**
  \brief Clears the response state and the header buffer for the next response.
*/
// 0x834B93F8
void CTransactionHTTP::Reset()
{
    m_bHeadersComplete = 0;
    m_bResponseReceived = 0;
    memset(m_pHTTPData, 0, m_iHTTPDataSize);
    m_iHTTPDataLength = 0;
    m_bChunked = 0;
    m_iChunkLength = 0;
    m_iChunkBytesRead = 0;
    m_pHTTPDataEnd = m_pHTTPData;
    m_iContentLength = 0;
}

/**
  \brief Forwards chunked body data to the request: each chunk is a hex length line, the data and a CRLF; the
         zero-length chunk completes the request.
  \param pData    Received bytes.
  \param iLength  Number of bytes.
  \return 1 if the request was completed (the transaction is then reset and detached), else 0.
*/
// 0x834B9460
int CTransactionHTTP::ForwardChunkedToRequest(char *pData, int iLength)
{
    int iPosition = 0;
    while (iPosition < iLength)
    {
        if (m_iChunkLength != 0 && m_iChunkBytesRead != m_iChunkLength)
        {
            // Inside a chunk: forward what this buffer holds of it.
            int iBytes = m_iChunkLength - m_iChunkBytesRead;
            if (iBytes > iLength - iPosition)
            {
                iBytes = iLength - iPosition;
            }
            m_pRequest->AppendToRequestBuffer(pData + iPosition, iBytes);
            iPosition += iBytes;
            m_iChunkBytesRead += iBytes;
            if (m_iChunkBytesRead == m_iChunkLength)
            {
                // Skip the CRLF after the chunk data.
                iPosition += 2;
                if (iPosition > iLength)
                {
                    CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Buffer overrun while processing chunked data");
                    return 0;
                }
            }
        }
        else
        {
            // At a chunk length line.
            if (sscanf(pData + iPosition, "%x\r\n", &m_iChunkLength) == -1)
            {
                CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Could not get chunk length.");
                return 0;
            }
            while (pData[iPosition] != '\n' && iPosition < iLength)
            {
                iPosition++;
            }
            iPosition++;
            if (iPosition > iLength)
            {
                CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Buffer overrun while processing chunked data");
                return 0;
            }

            m_iChunkBytesRead = 0;
            m_iContentLength += m_iChunkLength;
            if (m_iChunkLength == 0)
            {
                m_pRequest->Complete();
                Reset();
                m_pRequest = NULL;
                return 1;
            }
        }
    }
    return 0;
}

/**
  \brief Forwards plain body data to the request; the request completes once it holds Content-Length bytes.
  \param pData    Received bytes.
  \param iLength  Number of bytes.
  \return 1 if the request was completed (the transaction is then reset and detached), else 0.
*/
// 0x834B95B0
int CTransactionHTTP::ForwardUnChunkedToRequest(char *pData, int iLength)
{
    m_pRequest->AppendToRequestBuffer(pData, iLength);
    if (m_pRequest->GetDataLength() == m_iContentLength)
    {
        m_pRequest->Complete();
        Reset();
        m_pRequest = NULL;
        return 1;
    }
    return 0;
}

/**
  \brief Allocates the empty header buffer.
  \param iSize  Bytes to allocate.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MEMORY_ERROR.
*/
// 0x834B9618
__MAD_INTERNAL_ERROR CTransactionHTTP::AllocateHTTPDataBuffer(int iSize)
{
    m_pHTTPData = (char *)InternalMalloc(iSize);
    m_pHTTPDataEnd = m_pHTTPData;
    if (m_pHTTPData != NULL)
    {
        m_iHTTPDataSize = iSize;
        m_iHTTPDataLength = 0;
        return MAD_INTERNAL_SUCCESS;
    }

    m_iHTTPDataLength = 0;
    m_iHTTPDataSize = 0;
    CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "ALLOCATION Failed, could not allocate HTTP buffer.");
    return MAD_INTERNAL_MEMORY_ERROR;
}

/**
  \brief Terminates the captured headers (the terminator replaces their last byte, the final line feed).
*/
// 0x834B96A8
void CTransactionHTTP::TerminateHTTPData()
{
    if (m_iHTTPDataLength > 0)
    {
        m_pHTTPData[m_iHTTPDataLength - 1] = '\0';
    }
}

/**
  \brief Attaches the next request (allocating the header buffer the first time) and resets the response state.
  \param pRequest  The request; attaching the current one again changes nothing.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_TRANSACTION_NULL_REQUEST for NULL (the transaction is detached).
*/
// 0x834B9720
__MAD_INTERNAL_ERROR CTransactionHTTP::SetRequest(CRequestObject *pRequest)
{
    if (pRequest == NULL)
    {
        m_pRequest = NULL;
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Can not set null request");
        return MAD_INTERNAL_TRANSACTION_NULL_REQUEST;
    }

    if (pRequest != m_pRequest)
    {
        if (m_pHTTPData == NULL || m_iHTTPDataSize == 0)
        {
            AllocateHTTPDataBuffer(kHTTPDataBufferSize);
        }
        m_pRequest = pRequest;
        Reset();
    }
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Forwards body data to the request, chunked or plain.
  \param pData    Received bytes.
  \param iLength  Number of bytes.
  \return 1 if the request was completed, else 0.
*/
// 0x834B97C0
int CTransactionHTTP::ForwardToRequest(char *pData, int iLength)
{
    if (m_bChunked)
    {
        return ForwardChunkedToRequest(pData, iLength);
    }
    return ForwardUnChunkedToRequest(pData, iLength);
}

/**
  \brief Grows the header buffer, keeping its data (allocates it if there is none).
  \param iSize  New size.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MEMORY_ERROR (the old buffer is kept).
*/
// 0x834B97D8
__MAD_INTERNAL_ERROR CTransactionHTTP::ReallocateHTTPDataBuffer(int iSize)
{
    if (m_pHTTPData == NULL || m_iHTTPDataSize == 0)
    {
        return AllocateHTTPDataBuffer(iSize);
    }

    char *pNewData = (char *)InternalMalloc(iSize);
    if (pNewData != NULL)
    {
        memcpy(pNewData, m_pHTTPData, m_iHTTPDataLength);
        InternalFree(m_pHTTPData);
        m_pHTTPData = pNewData;
        m_iHTTPDataSize = iSize;
        m_pHTTPDataEnd = pNewData + m_iHTTPDataLength;
        return MAD_INTERNAL_SUCCESS;
    }

    CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "ALLOCATION Failed, could not reallocate HTTP buffer.");
    return MAD_INTERNAL_MEMORY_ERROR;
}

/**
  \brief Collects response bytes in the header buffer until the blank line that ends the headers; then parses them
         and forwards the bytes after it to the request. Bad headers fail the request.
  \param pData    Received bytes.
  \param iLength  Number of bytes.
  \return 1 if the request was completed or failed (or the bytes could not be stored), else 0.
*/
// 0x834B9890
int CTransactionHTTP::ForwardToHTTPData(char *pData, int iLength)
{
    int bResult = 0;
    if (pData == NULL || iLength < 0)
    {
        return 1;
    }

    if (m_iHTTPDataLength + iLength > m_iHTTPDataSize &&
        ReallocateHTTPDataBuffer(m_iHTTPDataLength + iLength) != MAD_INTERNAL_SUCCESS)
    {
        return 1;
    }

    if (m_pHTTPDataEnd == NULL)
    {
        return 1;
    }

    memcpy(m_pHTTPDataEnd, pData, iLength);
    m_pHTTPDataEnd += iLength;
    m_iHTTPDataLength += iLength;

    // Look for the CR LF CR LF that ends the headers; the search starts over with every call.
    unsigned int uMatched = 0;
    for (int i = 0; i < m_iHTTPDataLength; i++)
    {
        if (uMatched == 0 && m_pHTTPData[i] == '\r')
        {
            uMatched = 1;
        }
        else if (uMatched == 1 && m_pHTTPData[i] == '\n')
        {
            uMatched = 2;
        }
        else if (uMatched == 2 && m_pHTTPData[i] == '\r')
        {
            uMatched = 3;
        }
        else if (uMatched == 3 && m_pHTTPData[i] == '\n')
        {
            int iHeaderLength = i + 1;
            int iBodyLength = m_iHTTPDataLength - iHeaderLength;
            m_iHTTPDataLength = iHeaderLength;
            m_bHeadersComplete = 1;
            TerminateHTTPData();
            if (!ParseHeaders())
            {
                m_pRequest->Error(REQUEST_ERROR_HTTP);
                Reset();
                m_pRequest = NULL;
                return 1;
            }
            bResult = ForwardToRequest(m_pHTTPData + iHeaderLength, iBodyLength);
            break;
        }
        else
        {
            uMatched = 0;
        }
    }
    return bResult;
}

/**
  \brief Takes the bytes received for the current request: headers until they are complete, then the body. No bytes
         means the server closed the connection, which ends the response: the request completes if it holds
         Content-Length bytes, else it fails.
  \param pData    Received bytes.
  \param iLength  Number of bytes.
  \return 1 if the current request is finished (completed, failed or missing), else 0.
*/
// 0x834B9A38
int CTransactionHTTP::ProcessResponse(char *pData, int iLength)
{
    if (m_pRequest == NULL)
    {
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Can not process response for null request object.");
        Reset();
        return 1;
    }

    if (m_pRequest->GetStatus() != REQUEST_STATUS_RECEIVING)
    {
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName,
                  "Trying to process response, but request is not in the proper state.");
        Reset();
        return 1;
    }

    if (iLength == 0 || pData == NULL)
    {
        m_bResponseReceived = 1;
        if (m_pRequest->GetDataLength() == m_iContentLength)
        {
            m_pRequest->Complete();
        }
        else
        {
            CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName,
                      "Expected Content Length(%d) does not match Actual Content Length(%d)", m_iContentLength,
                      m_pRequest->GetDataLength());
            m_pRequest->Error(REQUEST_ERROR_HTTP);
        }
        Reset();
        m_pRequest = NULL;
        return 1;
    }

    if (!m_bHeadersComplete)
    {
        return ForwardToHTTPData(pData, iLength);
    }
    return ForwardToRequest(pData, iLength);
}

} // namespace MassiveAdClient3
