// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::MediaScrollerCmdTranslator: the "mediascrollertrans" Apt command translator (media thumbnail scroller).

#ifndef FE_GLOBALCMDTRANS_MEDIASCROLLERCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_MEDIASCROLLERCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls to page through media thumbnails: count, view position and unloading.
class MediaScrollerCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetNumThumbnails;
    static AptNativeFunction *psMethod_UnloadThumbnails;
    static AptNativeFunction *psMethod_MoveView;
    static AptNativeFunction *psMethod_GetViewStartIndex;

    MediaScrollerCmdTranslator()
    : AptBaseCmdTranslator("mediascrollertrans")
    {
    }

    virtual ~MediaScrollerCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetNumThumbnails(AptValue *pThis, int nParams);

    static AptValue *sMethod_UnloadThumbnails(AptValue *pThis, int nParams);

    static AptValue *sMethod_MoveView(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetViewStartIndex(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_MEDIASCROLLERCMDTRANSLATOR_H
