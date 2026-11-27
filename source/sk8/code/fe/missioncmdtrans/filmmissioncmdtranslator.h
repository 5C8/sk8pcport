// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::FilmMissionCmdTranslator: Apt command translator of the film mission HUD.

#ifndef FE_MISSIONCMDTRANS_FILMMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_FILMMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FilmMission" object: film selection, progress, point requirement, tutorial texts.
class FilmMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetCurrentTime;
    static AptNativeFunction *psMethod_GetTotalTime;
    static AptNativeFunction *psMethod_GetPercentageComplete;
    static AptNativeFunction *psMethod_GetFailedText;
    static AptNativeFunction *psMethod_GetSelectedFilmIndex;
    static AptNativeFunction *psMethod_GetTotalNumberFilmMissions;
    static AptNativeFunction *psMethod_GetPointRequirement;
    static AptNativeFunction *psMethod_GetTutorialTitle;
    static AptNativeFunction *psMethod_GetTutorialDescription;
    static AptNativeFunction *psMethod_GetTutorialOption1;
    static AptNativeFunction *psMethod_GetTutorialOption2;
    static AptNativeFunction *psMethod_GetTutorialHint;
    static AptNativeFunction *psMethod_GetTutorialOk;

    FilmMissionCmdTranslator()
    : AptBaseCmdTranslator("FilmMission")
    {
    }

    virtual ~FilmMissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetCurrentTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTotalTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPercentageComplete(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetFailedText(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetSelectedFilmIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTotalNumberFilmMissions(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetPointRequirement(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTutorialTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTutorialDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTutorialOption1(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTutorialOption2(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTutorialHint(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetTutorialOk(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_FILMMISSIONCMDTRANSLATOR_H
