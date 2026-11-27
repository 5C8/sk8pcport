// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::PhotoMissionCmdTranslator: Apt command translator of the photo mission HUD.

#ifndef FE_MISSIONCMDTRANS_PHOTOMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_PHOTOMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "PhotoMission" object: title, current score, score to beat, failure text.
class PhotoMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetCurrentScore;
    static AptNativeFunction *psMethod_GetScoreToBeat;
    static AptNativeFunction *psMethod_GetFailedText;

    PhotoMissionCmdTranslator()
    : AptBaseCmdTranslator("PhotoMission")
    {
    }

    virtual ~PhotoMissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentScore(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetScoreToBeat(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFailedText(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_PHOTOMISSIONCMDTRANSLATOR_H
