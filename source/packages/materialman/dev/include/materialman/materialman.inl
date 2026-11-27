// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Inline members of the material system scopes (included at the end of materialman.h).

#ifndef MATERIALMAN_MATERIALMAN_INL
#define MATERIALMAN_MATERIALMAN_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "materialman.h"

/**
  \brief Brings a change counter up to this scope's.
  \param ChangeID  The counter to update.
  \return          1 when it was older (and has been updated), else 0.
*/
// 0x8392DE20
inline int cMaterialSystemScope::SyncChangeID(unsigned int &ChangeID)
{
    if (ChangeID < mChangeID)
    {
        ChangeID = mChangeID;
        return 1;
    }

    return 0;
}

/// Rebinds the effect parameter handles when the effect scope changed since the last sync.
// 0x8392DE48
inline void cMaterialScope::Sync()
{
    if (GetEffectScope()->SyncChangeID(mChangeID))
        RefixEffectParamHandlesToScope();
}

#endif // MATERIALMAN_MATERIALMAN_INL
