// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SessionMarkerCmdTranslator: Apt command translator of the session marker overlay.

#ifndef FE_OVERLAYCMDTRANS_SESSIONMARKERCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_SESSIONMARKERCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FESessionMarker" object: set, query and remove the session marker.
class SessionMarkerCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GotoPrevious;
    static AptNativeFunction *psMethod_IsActiveSessionMarker;
    static AptNativeFunction *psMethod_SetSessionMarker;
    static AptNativeFunction *psMethod_RemoveSessionMarker;

    SessionMarkerCmdTranslator()
    : AptBaseCmdTranslator("FESessionMarker")
    {
    }

    virtual ~SessionMarkerCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GotoPrevious(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsActiveSessionMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_SetSessionMarker(AptValue *pThis, int nParams);

    static AptValue *sMethod_RemoveSessionMarker(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_SESSIONMARKERCMDTRANSLATOR_H
