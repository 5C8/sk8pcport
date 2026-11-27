// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::TransitMapCmdTranslator: Apt command translator of the transit (train station) map.

#ifndef FE_OVERLAYCMDTRANS_TRANSITMAPCMDTRANSLATOR_H
#define FE_OVERLAYCMDTRANS_TRANSITMAPCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FETransitMap" object: stations, their names, districts and descriptions.
class TransitMapCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetCurrentStation;
    static AptNativeFunction *psMethod_GetNumStations;
    static AptNativeFunction *psMethod_GetStationName;
    static AptNativeFunction *psMethod_GetStationDescription;
    static AptNativeFunction *psMethod_GetStationDistrict;

    TransitMapCmdTranslator()
    : AptBaseCmdTranslator("FETransitMap")
    {
    }

    virtual ~TransitMapCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetCurrentStation(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumStations(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStationName(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStationDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetStationDistrict(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_OVERLAYCMDTRANS_TRANSITMAPCMDTRANSLATOR_H
