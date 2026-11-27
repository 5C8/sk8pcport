// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::TransitionPresentation: the screen fade transitions of the presentation.

#ifndef PRESENTATION_TRANSITION_TRANSITIONPRESENTATION_H
#define PRESENTATION_TRANSITION_TRANSITIONPRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"

namespace Sk8 {

/// Screen fade transitions of the presentation. StartTransition sets the type and direction and the fade colour (black for
/// a black fade, white for a white fade and the paint drip, one second long). Update counts the time down, writes the
/// screen fade colour with its alpha ramping in or out to the game post-FE post effects, and when the time is up sets the
/// final alpha, ends the transition and sends a cMsgPresentationTransitionComplete message with the type and direction.
class TransitionPresentation
{
    bool mIsInTransition;
    float mVisualTransitionDuration;
    float mVisualTransitionTime;
    eVisualTransitionType mVisualTransitionType;
    eVisualTransitionDirection mVisualTransitionDirection;
    float mVisualFadeColorR;
    float mVisualFadeColorG;
    float mVisualFadeColorB;

public:
    TransitionPresentation();

    virtual ~TransitionPresentation();

    void StartTransition(eVisualTransitionType visualTransitionType, eVisualTransitionDirection visualTransitionDirection);

    void Update(float dT);
};

} // namespace Sk8

#endif // PRESENTATION_TRANSITION_TRANSITIONPRESENTATION_H
