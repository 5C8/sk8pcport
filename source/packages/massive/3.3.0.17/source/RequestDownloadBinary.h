// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 DownloadBinary request: downloads an asset's media file from its URL.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef REQUESTDOWNLOADBINARY_H
#define REQUESTDOWNLOADBINARY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestObject.h"

namespace MassiveAdClient3 {

/// Media download request (88 bytes; request type REQUEST_TYPE_DOWNLOAD_BINARY): its URL is the asset's own (a copy
/// per request). CreateRequest keeps the expected MD5 hash in the base's m_pSignature and the expected size in
/// m_iResponseSize; Parse checks the downloaded data against both. CMassiveAsset::RequestDownloadBinary creates it.
class CRequestDownloadBinary : public CRequestObject
{
public:
    CRequestDownloadBinary();

    virtual ~CRequestDownloadBinary();

    // 0x834BA078
    virtual char *GetRequestURL()
    {
        return m_szRequestURL;
    }

    void SetRequestURL(char *szURL);

    __MAD_INTERNAL_ERROR CreateRequest(CRequestBuilder *pBuilder, char *szURL, signed char *pMD5Hash,
                                       unsigned int uSize);

private:
    virtual int Parse();

    char *m_szRequestURL;   // 0x50: InternalMalloc copy
};

} // namespace MassiveAdClient3

#endif // REQUESTDOWNLOADBINARY_H
