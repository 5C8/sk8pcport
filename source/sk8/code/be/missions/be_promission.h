// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::ProMissionBackEnd: back end (objectives and pro state for the HUD) of the pro missions.

#ifndef BE_MISSIONS_BE_PROMISSION_H
#define BE_MISSIONS_BE_PROMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Back end of the pro missions (608 bytes): three objective flags, the current pro (a 64-bit id), the boundary state and
/// the session marker override. GrabDataFromDatabase, Restart and Reset (re)initialize it; the Set... functions update
/// the objectives while the mission runs.
class ProMissionBackEnd : public BaseMissionBackEnd
{
protected:
    bool boolProObjectives[3];
    unsigned __int64 mCurrentPro;
    int mCurrentBoundaryState;
    bool mSessionMarkerOverride;

public:
    ProMissionBackEnd();

    virtual ~ProMissionBackEnd();

    void Reset();

    virtual void Restart();

    void ResetObjectiveValues();

    void SetObjectiveValue(int intIndex, bool boolValue);

    bool GetObjectiveValue(int intIndex);

    void SetTrickObjectives(bool boolValue);

    void SetObjectiveValueWithNumbers(int intIndex, int intValue, int intGoalValue);

    unsigned __int64 GetCurrentPro();

    void SetCurrentPro(unsigned __int64 newKey);

    int GetBoundaryState();

    void SetBoundaryState(int intNewState);

    bool IsSessionMarkerOverrideSet();

    void SetSessionMarkerOverride(bool boolValue);

protected:
    virtual void GrabDataFromDatabase();
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_PROMISSION_H
