// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::NISCmdTranslator: Apt command translator of the NIS (non-interactive sequence) overlay.

#ifndef FE_OVERLAYCMDTRANS_NISCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_NISCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "NIS" object: pro skater info and the sponsor logos to load.
class NISCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetProInfo;
    static AptNativeFunction *psMethod_GetLogosToLoad;
    static AptNativeFunction *psMethod_LogosReady;

    NISCmdTranslator()
    : AptBaseCmdTranslator("NIS")
    {
    }

    virtual ~NISCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetProInfo(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetLogosToLoad(AptValue *pThis, int nParams);

    static AptValue *sMethod_LogosReady(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_NISCMDTRANSLATOR_H
