// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::PlayHistoryCmdTranslator: the "FEPlayHistory" Apt command translator.

#ifndef FE_GLOBALCMDTRANS_PLAYHISTORYCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_PLAYHISTORYCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions for the sidekick's play history list (the play history manager): whether it is ready and shown,
/// its entries, and marking it shown.
class PlayHistoryCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetIsReady;
    static AptNativeFunction *psMethod_GetIsShown;
    static AptNativeFunction *psMethod_GetNumEntries;
    static AptNativeFunction *psMethod_GetEntry;
    static AptNativeFunction *psMethod_SetShown;

    PlayHistoryCmdTranslator()
    : AptBaseCmdTranslator("FEPlayHistory")
    {
    }

    virtual ~PlayHistoryCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetIsReady(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetIsShown(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumEntries(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetEntry(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetShown(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_PLAYHISTORYCMDTRANSLATOR_H
