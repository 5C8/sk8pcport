// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::FollowMeMissionCmdTranslator: Apt command translator of the follow-me mission HUD.

#ifndef FE_MISSIONCMDTRANS_FOLLOWMEMISSIONCMDTRANSLATOR_H
#define FE_MISSIONCMDTRANS_FOLLOWMEMISSIONCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions of the "FollowMeMission" object: title, description, distance to the leader and its limit.
class FollowMeMissionCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_GetTitle;
    static AptNativeFunction *psMethod_GetDescription;
    static AptNativeFunction *psMethod_GetDistance;
    static AptNativeFunction *psMethod_GetMaxDistance;

    FollowMeMissionCmdTranslator()
    : AptBaseCmdTranslator("FollowMeMission")
    {
    }

    virtual ~FollowMeMissionCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_GetTitle(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDescription(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetDistance(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetMaxDistance(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_MISSIONCMDTRANS_FOLLOWMEMISSIONCMDTRANSLATOR_H
