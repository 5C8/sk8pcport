// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 DownloadBinary request: request creation and the size and MD5 checks of the downloaded media.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <string.h>

#include "RequestDownloadBinary.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

enum
{
    kMD5HashLength = 32,            // hex digits of an MD5 hash
    kDownloadRequestSize = 0x100    // request buffer size (the response buffer is the media size)
};

/**
  \brief Creates a download request without a URL.
*/
// 0x834BA028
CRequestDownloadBinary::CRequestDownloadBinary()
    : CRequestObject(REQUEST_TYPE_DOWNLOAD_BINARY, "RequestDownloadBinary"),
      m_szRequestURL(0)
{
}

/**
  \brief Frees the URL copy.
*/
// 0x834BA080
CRequestDownloadBinary::~CRequestDownloadBinary()
{
    if (m_szRequestURL)
    {
        InternalFree(m_szRequestURL);
        m_szRequestURL = 0;
    }
}

/**
  \brief Stores a copy of the media URL (a previous copy is not freed).
  \param szURL  The URL.
*/
// 0x834BA0E0
void CRequestDownloadBinary::SetRequestURL(char *szURL)
{
    unsigned int uLength = strlen(szURL) + 1;
    m_szRequestURL = (char *)InternalMalloc(uLength);
    if (!m_szRequestURL)
    {
        SetLastError(MAD_INTERNAL_MEMORY_ERROR, "Could not allocate buffer to store request URL");
    }
    else
    {
        strncpy(m_szRequestURL, szURL, uLength);
    }
}

/**
  \brief Sets up the download of one media file and marks the request ready for Submit.
  \param pBuilder  The builder that receives the response (the CMassiveAsset).
  \param szURL     Media URL (copied).
  \param pMD5Hash  Expected MD5 hash of the media, 32 hex digits (copied).
  \param uSize     Expected media size in bytes; also the response buffer size.
  \return          MAD_INTERNAL_GENERROR for a missing parameter, MAD_INTERNAL_MEMORY_ERROR if the hash copy cannot
                   be allocated, else MAD_INTERNAL_SUCCESS (failed URL and buffer allocations are not checked).
*/
// 0x834BA150
__MAD_INTERNAL_ERROR CRequestDownloadBinary::CreateRequest(CRequestBuilder *pBuilder, char *szURL,
                                                           signed char *pMD5Hash, unsigned int uSize)
{
    if (!pBuilder || !szURL || !pMD5Hash)
    {
        return MAD_INTERNAL_GENERROR;
    }

    SetRequestURL(szURL);

    // The base class's signature buffer holds the expected hash (a download response is not signed).
    m_pSignature = (signed char *)InternalMalloc(kMD5HashLength);
    if (!m_pSignature)
    {
        return MAD_INTERNAL_MEMORY_ERROR;
    }

    memcpy(m_pSignature, pMD5Hash, kMD5HashLength);
    m_iResponseSize = uSize;
    CRequestObject::CreateRequest(pBuilder, kDownloadRequestSize, uSize);
    SetStatus(REQUEST_STATUS_CREATED);
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Created request for %s", szURL);
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Checks the downloaded media: its size must be the expected one and its MD5 hash the asset's.
  \return 1 if both match, else 0.
*/
// 0x834BA218
int CRequestDownloadBinary::Parse()
{
    int iDataLength = m_iDataLength;
    int iResponseSize = m_iResponseSize;
    if (iResponseSize != iDataLength)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Expected size(%d) does not match actual size(%d)", iResponseSize,
                  iDataLength);
        return 0;
    }

    if (memcmp(m_pSignature, CalculateMD5Hash(m_pData, iDataLength), kMD5HashLength) != 0)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Expected md5 does not match actual md5");
        return 0;
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Response successfully read and parsed.");
    return 1;
}

} // namespace MassiveAdClient3
