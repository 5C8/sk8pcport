// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 flag set: a 16-bit mask with set, clear, reset and test.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef FLAG_H
#define FLAG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// Set of 16 flags (24 bytes): CMassiveClientCore keeps one for the server configuration and the client's internal
/// state, and one for the __MAD_CONFIG flags the game passes to Initialize (which CNetworkManager reads too).
class CFlag : public CMassiveBaseObject
{
public:
    // 0x834A5160
    CFlag() : CMassiveBaseObject("CFlag")
    {
    }

    // 0x834A51A8
    virtual ~CFlag()
    {
    }

    // 0x834A51B8
    void SetFlag(unsigned short uFlag)
    {
        m_uFlags |= uFlag;
    }

    // 0x834A51D0
    void ClearFlag(unsigned short uFlag)
    {
        m_uFlags &= ~uFlag;
    }

    // 0x834A51E8
    void ResetFlags()
    {
        m_uFlags = 0;
    }

    // 0x834A51F8
    int IsFlag(unsigned short uFlag)
    {
        return (m_uFlags & uFlag) != 0;
    }

private:
    unsigned short m_uFlags;
};

} // namespace MassiveAdClient3

#endif // FLAG_H
