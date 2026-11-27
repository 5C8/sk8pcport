// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::LogBookCmdTranslator: Apt command translator of the logbook overlay.

#ifndef FE_OVERLAYCMDTRANS_LOGBOOKCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_LOGBOOKCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FELogBook" object: chapters and their items, coverage progress and photos.
class LogBookCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetChapterCount;
    static AptNativeFunction *psMethod_GetChapterItemCount;
    static AptNativeFunction *psMethod_GetCurrentChapter;
    static AptNativeFunction *psMethod_SetCurrentChapter;
    static AptNativeFunction *psMethod_GetCurrentItemIndex;
    static AptNativeFunction *psMethod_SetCurrentItemIndex;
    static AptNativeFunction *psMethod_GetChapterItemByIndex;
    static AptNativeFunction *psMethod_GetCoverageProgress;
    static AptNativeFunction *psMethod_LoadCoveragePhoto;
    static AptNativeFunction *psMethod_SetAllowInput;

    LogBookCmdTranslator()
    : AptBaseCmdTranslator("FELogBook")
    {
    }

    virtual ~LogBookCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetChapterCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetChapterItemCount(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentChapter(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetCurrentChapter(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCurrentItemIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetCurrentItemIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetChapterItemByIndex(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetCoverageProgress(AptValue *pThis, int nParams);

    static AptValue *sMethod_LoadCoveragePhoto(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetAllowInput(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_LOGBOOKCMDTRANSLATOR_H
