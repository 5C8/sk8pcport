// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::UnlockCmdTranslator: Apt command translator of the unlock (coverage moment) overlay.

#ifndef FE_OVERLAYCMDTRANS_UNLOCKCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_UNLOCKCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FEUnlock" object: coverage moment and path, hero/anti-hero percentages, input lock.
class UnlockCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_PopState;
    static AptNativeFunction *psMethod_GetCoveragePath;
    static AptNativeFunction *psMethod_GetCoverageMomentIndex;
    static AptNativeFunction *psMethod_LockInput;
    static AptNativeFunction *psMethod_GetOldHeroPercentage;
    static AptNativeFunction *psMethod_GetOldAntiHeroPercentage;

    UnlockCmdTranslator()
    : AptBaseCmdTranslator("FEUnlock")
    {
    }

    virtual ~UnlockCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_PopState(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCoveragePath(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCoverageMomentIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_LockInput(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOldHeroPercentage(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetOldAntiHeroPercentage(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_UNLOCKCMDTRANSLATOR_H
