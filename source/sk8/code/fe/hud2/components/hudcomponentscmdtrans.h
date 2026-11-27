// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::HUD::HUDComponentsCmdTranslator: the "HUDComponents" Apt command translator (HUD component data).

#ifndef FE_HUD2_COMPONENTS_HUDCOMPONENTSCMDTRANS_H
#define FE_HUD2_COMPONENTS_HUDCOMPONENTSCMDTRANS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace HUD {

/// Native functions the Flash HUD component screens call for their data (test time, timer text and colour,
/// objective failure).
class HUDComponentsCmdTranslator : public Sk8::FE::AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_Test_GetTime;
    static AptNativeFunction *psMethod_Timer_GetData;
    static AptNativeFunction *psMethod_Objective_GetData;

    HUDComponentsCmdTranslator()
    : Sk8::FE::AptBaseCmdTranslator("HUDComponents")
    {
    }

    virtual ~HUDComponentsCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_Test_GetTime(AptValue *pThis, int nParams);

    static AptValue *sMethod_Timer_GetData(AptValue *pThis, int nParams);

    static AptValue *sMethod_Objective_GetData(AptValue *pThis, int nParams);
};

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_COMPONENTS_HUDCOMPONENTSCMDTRANS_H
