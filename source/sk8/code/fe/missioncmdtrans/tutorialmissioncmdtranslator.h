// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::TutorialMissionCmdTranslator: Apt command translator of the tutorial mission HUD.

#ifndef FE_MISSIONCMDTRANS_TUTORIALMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_TUTORIALMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "Tutorial" object: 101 texts, controller sequence/gesture strings, progress, results.
class TutorialMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetControllerSequenceString;
    static AptNativeFunction *psMethod_ControllerSequenceComplete;
    static AptNativeFunction *psMethod_GetControllerGestureString;
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetFailedDescription;
    static AptNativeFunction *psMethod_GetSuccessDescription;
    static AptNativeFunction *psMethod_GetCurrentTime;
    static AptNativeFunction *psMethod_GetPercentageComplete;
    static AptNativeFunction *psMethod_Get101Header;
    static AptNativeFunction *psMethod_Get101Desc;
private:
    static char mTextBuffer[256];

public:
    TutorialMissionCmdTranslator()
    : AptBaseCmdTranslator("Tutorial")
    {
    }

    virtual ~TutorialMissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetControllerSequenceString(AptValue *pThis, int nParams);

    static AptValue *sMethod_ControllerSequenceComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetControllerGestureString(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFailedDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSuccessDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPercentageComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_Get101Header(AptValue *pThis, int nParams);

    static AptValue *sMethod_Get101Desc(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_TUTORIALMISSIONCMDTRANSLATOR_H
