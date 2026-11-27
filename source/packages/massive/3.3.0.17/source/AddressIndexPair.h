// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 address/index pair: one server address of a locate-service response with its index.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef ADDRESSINDEXPAIR_H
#define ADDRESSINDEXPAIR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// Server address with its index (28 bytes), one entry of CRequestLocateService::GetResponseAddressIndexPairs; the
/// address is a copy owned by the pair. Counterpart of CPortIndexPair (index at the same offset). Allocated through
/// CMassiveBaseObject's operator new/delete (it declares none of its own).
class CAddressIndexPair : public CMassiveBaseObject
{
public:
    CAddressIndexPair(char *szAddress, unsigned char uIndex);

    virtual ~CAddressIndexPair();

    unsigned char m_uIndex;
    char *m_szAddress;
};

} // namespace MassiveAdClient3

#endif // ADDRESSINDEXPAIR_H
