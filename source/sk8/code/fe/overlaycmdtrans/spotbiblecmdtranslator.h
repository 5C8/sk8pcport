// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::SpotBibleCmdTranslator: Apt command translator of the spot bible overlay.

#ifndef FE_OVERLAYCMDTRANS_SPOTBIBLECMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_SPOTBIBLECMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

namespace Sk8 {
namespace FE {

/// Native functions of the "FESpotBible" object (none are registered beyond the base class).
class SpotBibleCmdTranslator : public AptBaseCmdTranslator
{
public:
    SpotBibleCmdTranslator()
    : AptBaseCmdTranslator("FESpotBible")
    {
    }

    virtual ~SpotBibleCmdTranslator()
    {
    }

    virtual void Initialize();
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_SPOTBIBLECMDTRANSLATOR_H
