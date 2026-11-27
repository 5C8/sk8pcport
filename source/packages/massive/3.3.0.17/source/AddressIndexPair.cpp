// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 address/index pair: construction (copies the address) and destruction.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <string.h>

#include "AddressIndexPair.h"
#include "MassivePlatform.h"

namespace MassiveAdClient3 {

/**
 \brief Creates the pair with a copy of the address.
 \param szAddress  The address (NULL or empty: no copy, m_szAddress stays NULL).
 \param uIndex     Its index.
*/
// 0x834B2C40
CAddressIndexPair::CAddressIndexPair(char *szAddress, unsigned char uIndex)
    : CMassiveBaseObject("CAddressIndexPair")
    , m_uIndex(uIndex)
    , m_szAddress(NULL)
{
    if (szAddress)
    {
        unsigned int uLength = strlen(szAddress);
        if (uLength)
        {
            m_szAddress = (char *)InternalMalloc(uLength + 1);
            if (m_szAddress)
            {
                strncpy(m_szAddress, szAddress, uLength + 1);
            }
        }
    }
}

/**
 \brief Frees the address copy.
*/
// 0x834B2CD0
CAddressIndexPair::~CAddressIndexPair()
{
    if (m_szAddress)
    {
        InternalFree(m_szAddress);
    }
    m_uIndex = 0;
}

} // namespace MassiveAdClient3
