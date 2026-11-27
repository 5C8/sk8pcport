// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 CloseSession request: closes the current session on the ad server.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef REQUESTCLOSESESSION_H
#define REQUESTCLOSESESSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestObject.h"

namespace MassiveAdClient3 {

/// CloseSession request (80 bytes, no members of its own; request type REQUEST_TYPE_CLOSE_SESSION, URL
/// /adsrv/4/closeSession): sends the Massive session and player IDs in a signed block; Parse checks the signed
/// response block.
class CRequestCloseSession : public CRequestObject
{
public:
    CRequestCloseSession();

    // 0x834B0FB8
    virtual ~CRequestCloseSession()
    {
    }

    // 0x834B0FC8
    virtual char *GetRequestURL()
    {
        return m_szRequestURL;
    }

    __MAD_INTERNAL_ERROR CreateRequest(CRequestBuilder *pBuilder);

private:
    virtual int Parse();

    void WriteCloseSessionRequest();

    static char *m_szRequestURL;
};

} // namespace MassiveAdClient3

#endif // REQUESTCLOSESESSION_H
