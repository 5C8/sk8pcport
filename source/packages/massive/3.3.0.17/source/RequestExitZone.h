// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 ExitZone request: tells the ad server the player left a zone, with the download bandwidth
/// measured while in it.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef REQUESTEXITZONE_H
#define REQUESTEXITZONE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestObject.h"

namespace MassiveAdClient3 {

/// ExitZone request (80 bytes, no members of its own; request type REQUEST_TYPE_EXIT_ZONE, URL /adsrv/4/exitZone):
/// sends the zone name, the Massive player and session IDs and the zone's bandwidth totals (CMassiveBenchmark) in a
/// signed block; Parse checks the signed response block.
class CRequestExitZone : public CRequestObject
{
public:
    CRequestExitZone();

    // 0x834B7310
    virtual ~CRequestExitZone()
    {
    }

    // 0x834B7320
    virtual char *GetRequestURL()
    {
        return m_szRequestURL;
    }

    __MAD_INTERNAL_ERROR CreateRequest(CRequestBuilder *pBuilder, char *szZoneName, unsigned int uTotalSize,
                                       unsigned int uTotalTime, unsigned short uTotalItems);

private:
    virtual int Parse();

    int WriteExitZoneRequest(char *szZoneName, unsigned int uTotalSize, unsigned int uTotalTime,
                             unsigned short uTotalItems);

    static char *m_szRequestURL;
};

} // namespace MassiveAdClient3

#endif // REQUESTEXITZONE_H
