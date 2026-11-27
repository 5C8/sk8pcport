// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 port/index pair: one server port of a locate-service response with its index.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef PORTINDEXPAIR_H
#define PORTINDEXPAIR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// Server port with its index (24 bytes), one entry of CRequestLocateService::GetResponsePortIndexPairs, which
/// MassiveSetServerPorts hands to CNetworkManager. Counterpart of CAddressIndexPair (index at the same offset).
/// Allocated through CMassiveBaseObject's operator new/delete (it declares none of its own).
class CPortIndexPair : public CMassiveBaseObject
{
public:
    // 0x834B1328
    CPortIndexPair(unsigned short uPort, unsigned char uIndex)
        : CMassiveBaseObject("CPortIndexPair")
        , m_uIndex(uIndex)
        , m_uPort(uPort)
    {
    }

    // 0x834B1370
    virtual ~CPortIndexPair()
    {
    }

    unsigned char m_uIndex;     // 0x14
    unsigned short m_uPort;     // 0x16
};

} // namespace MassiveAdClient3

#endif // PORTINDEXPAIR_H
