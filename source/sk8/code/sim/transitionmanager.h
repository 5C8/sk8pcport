// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::TransitionManager: screen transitions between the game, the front end and the load screens.

#ifndef SIM_TRANSITIONMANAGER_H
#define SIM_TRANSITIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"
#include "eventsys/runtime/hermes.h"

class cMsgPresentationTransitionComplete;

namespace Sk8 {

/// Manager of the screen transitions (16 bytes): BeginTransition starts a transition of an eTransitionType (enter
/// game, leave game, teleport, load screen, NIS load screen) and sends the flow state messages; EndTransition counts
/// RequiredReleaseCount down and then runs the visual transition out (RunTransition broadcasts
/// cMsgPresentationTransitionStart with a visual type and direction); LoadScreenComplete ends a load screen
/// transition, and the presentation's cMsgPresentationTransitionComplete is received to finish the others.
/// BeginTransition and EndTransition below are the console commands that call them. Update does nothing.
class TransitionManager
{
    Hermes::SmartHandle mHandlePresentationTransitionComplete;
    bool mIsInTransition;
    bool mIsLoadingTransitionFinished;
    eTransitionType mTransitionType;
    unsigned int RequiredReleaseCount;

public:
    TransitionManager();

    ~TransitionManager();

    void Init();

    void Purge();

    void Reset();

    void Update();

    bool IsInTransition();

    bool IsLoadingTransitionFinished();

#if defined(SK8_PC)
    /// PC: releases a load screen transition that nothing will release any more (a challenge abandoned after a
    /// script error); the flow's TransitionManagerLoadingState then moves on.
    void PcReleaseLoadScreen()
    {
        if (mIsInTransition && (mTransitionType == TRANSITION_TYPE_LOADSCREEN || mTransitionType == TRANSITION_TYPE_NISLOADSCREEN))
        {
            RequiredReleaseCount = 1;
            EndTransition();
        }
    }
#endif

    eTransitionType GetTransitionType();

    void BeginTransition(eTransitionType transitionType, eTransitionEndParam endParam);

    void EndTransition();

    void LoadScreenComplete();

private:
    void RunTransition(eVisualTransitionType visualTransitionType, eVisualTransitionDirection visualTransitionDirection);

    void ReceivePresentationTransitionCompleteMsg(const cMsgPresentationTransitionComplete &msg);
};

} // namespace Sk8

void BeginTransition(void *formal);

void EndTransition(void *formal);

#endif // SIM_TRANSITIONMANAGER_H
