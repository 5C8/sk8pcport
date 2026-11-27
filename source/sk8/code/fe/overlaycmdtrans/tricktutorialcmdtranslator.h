// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::TrickTutorialCmdTranslator: Apt command translator of the trick tutorial overlay.

#ifndef FE_OVERLAYCMDTRANS_TRICKTUTORIALCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_TRICKTUTORIALCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FETrickTutorial" object: trick lists, difficulty locks, trick demonstrations.
class TrickTutorialCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GotoPrevious;
    static AptNativeFunction *psMethod_GetTricks;
    static AptNativeFunction *psMethod_PerformAllTricks;
    static AptNativeFunction *psMethod_GetSubscreenIndex;
    static AptNativeFunction *psMethod_SendNewTrickName;
    static AptNativeFunction *psMethod_SetVisibleTricksOffset;
    static AptNativeFunction *psMethod_IsInputEnabled;
    static AptNativeFunction *psMethod_IsDifficultyLocked;

    TrickTutorialCmdTranslator()
    : AptBaseCmdTranslator("FETrickTutorial")
    {
    }

    virtual ~TrickTutorialCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GotoPrevious(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTricks(AptValue *pThis, int nParams);

    static AptValue *sMethod_PerformAllTricks(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSubscreenIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_SendNewTrickName(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetVisibleTricksOffset(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsInputEnabled(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsDifficultyLocked(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_TRICKTUTORIALCMDTRANSLATOR_H
