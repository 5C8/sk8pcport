// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 Heartbeat request: tells the impression server the session is still alive.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef REQUESTHEARTBEAT_H
#define REQUESTHEARTBEAT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestObject.h"

namespace MassiveAdClient3 {

/// Heartbeat request (80 bytes, no members of its own; request type REQUEST_TYPE_HEARTBEAT, URL
/// /impsrv/4/heartbeat): sends the Massive session and player IDs in a signed block; Parse checks the signed
/// response block.
class CRequestHeartbeat : public CRequestObject
{
public:
    CRequestHeartbeat();

    // 0x834B8AC8
    virtual ~CRequestHeartbeat()
    {
    }

    // 0x834B8AD8
    virtual char *GetRequestURL()
    {
        return m_szRequestURL;
    }

    __MAD_INTERNAL_ERROR CreateRequest(CRequestBuilder *pBuilder);

private:
    virtual int Parse();

    void WriteHeartbeatRequest();

    static char *m_szRequestURL;
};

} // namespace MassiveAdClient3

#endif // REQUESTHEARTBEAT_H
