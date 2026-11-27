// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 OpenSession request: opens a session on the ad server and returns the Massive player and
/// session IDs.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member and
/// enumerator names and the file name are reconstructions).

#ifndef REQUESTOPENSESSION_H
#define REQUESTOPENSESSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestObject.h"

namespace MassiveAdClient3 {

/// Kind of session CMassiveClientCore opens: multiplayer when the system has a multiplayer GUID, which the request
/// then sends (WriteOpenSessionRequest logs "No Multiplayer GUID supplied for Multiplayer Session." without one).
enum _MASSIVE_ENUM_SESSION_TYPE
{
    SESSION_TYPE_SINGLEPLAYER = 1,
    SESSION_TYPE_MULTIPLAYER = 2,
};

/// OpenSession request (88 bytes, request type REQUEST_TYPE_OPEN_SESSION, URL /adsrv/4/openSession): writes the SKU,
/// session type, third-party ID/service, multiplayer GUID, verification token, hashed hardware ID and client version;
/// Parse reads the player and session IDs from the response.
class CRequestOpenSession : public CRequestObject
{
public:
    CRequestOpenSession();

    // 0x834B2F68
    virtual ~CRequestOpenSession()
    {
    }

    // 0x834B2F78
    virtual char *GetRequestURL()
    {
        return m_szRequestURL;
    }

    __MAD_INTERNAL_ERROR CreateRequest(CRequestBuilder *pBuilder, char *szSkuName, char *szSkuVersion,
                                       _MASSIVE_ENUM_SESSION_TYPE eSessionType, char *szMultiplayerGuid,
                                       int bSendHardwareID);

    // 0x834A52F0
    unsigned int GetResponseMassivePlayerID()
    {
        return m_u32ResponsePlayerID;
    }

    // 0x834A52F8
    unsigned int GetResponseMassiveSessionID()
    {
        return m_u32ResponseSessionID;
    }

private:
    virtual int Parse();

    void WriteOpenSessionRequest(char *szSkuName, char *szSkuVersion, _MASSIVE_ENUM_SESSION_TYPE eSessionType,
                                 int bSendHardwareID, char *szMultiplayerGuid);

    unsigned int m_u32ResponsePlayerID;     // 0x50
    unsigned int m_u32ResponseSessionID;    // 0x54

    static char *m_szRequestURL;
};

} // namespace MassiveAdClient3

#endif // REQUESTOPENSESSION_H
