// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::TutorialMissionBackEnd: mission back end of the tutorials.

#ifndef BE_MISSIONS_BE_TUTORIALMISSION_H
#define BE_MISSIONS_BE_TUTORIALMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Mission back end of the tutorials: keeps the controller sequence and gesture being taught (their text
/// comes from the two tables below), gives the tutorial descriptions, and handles the pro tutorials
/// (Nollie objective with a unit conversion, Danny Way).
class TutorialMissionBackEnd : public BaseMissionBackEnd
{
protected:
    eSk8ControllerSequence mControllerSequence;
    eSk8ControllerGesture mControllerGesture;

public:
    TutorialMissionBackEnd();

    virtual ~TutorialMissionBackEnd();

    void Init();

    void Purge();

    void Reset();

    virtual void Restart();

    void SetControllerSequence(eSk8ControllerSequence controllersequence);

    void SetControllerGesture(eSk8ControllerGesture controllergesture);

    const char *GetControllerSequenceString();

    const char *GetControllerGestureString();

    virtual const char *GetDescription();

    const char *GetFailedDescription();

    const char *GetSuccessDescription();

    void SetProTutorialNollieObjective1(int idx, int distance);

    bool IsProTutorial();

    bool IsDannyWayProTutorial();

protected:
    virtual void GrabDataFromDatabase();
};

// Button sequence text (Xenon and PS3) per eSk8ControllerSequence, and gesture text per eSk8ControllerGesture.
extern sTutorialControllerInfo gTutorialControllerInfo[13];
extern sTutorialGestureInfo gTutorialControllerGestureInfo[56];

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_TUTORIALMISSION_H
