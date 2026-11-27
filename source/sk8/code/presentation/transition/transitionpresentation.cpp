// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::TransitionPresentation: the screen fade transitions (fade colour, timing, completion message).

#include "transitionpresentation.h"

#include "generated/eventsys/messages/cmsgpresentationtransitioncomplete.h"
#include "presentation/presentation.h"

namespace Sk8 {

// 0x82DF2E08
TransitionPresentation::TransitionPresentation()
    : mIsInTransition(false),
      mVisualTransitionDuration(0.0f),
      mVisualTransitionTime(0.0f),
      mVisualTransitionType(VISUAL_TRANSITION_TYPE_NONE),
      mVisualTransitionDirection(VISUAL_TRANSITION_DIRECTION_NONE),
      mVisualFadeColorR(1.0f),
      mVisualFadeColorG(1.0f),
      mVisualFadeColorB(1.0f)
{
}

// 0x82DF2E60
TransitionPresentation::~TransitionPresentation()
{
}

// 0x82DF2E78
/**
  \brief Starts a visual transition: a black or white (also the paint drip) fade lasts one second
         and sets the fade colour; any other type keeps the current duration and colour.
  \param visualTransitionType       The kind of transition.
  \param visualTransitionDirection  Fading in (to the colour) or out (from it).
*/
void TransitionPresentation::StartTransition(eVisualTransitionType visualTransitionType, eVisualTransitionDirection visualTransitionDirection)
{
    mVisualTransitionType = visualTransitionType;
    mVisualTransitionDirection = visualTransitionDirection;
    mIsInTransition = true;

    switch (visualTransitionType)
    {
    case VISUAL_TRANSITION_TYPE_BLACK_FADE:
        mVisualTransitionDuration = 1.0f;
        mVisualFadeColorR = 0.0f;
        mVisualFadeColorG = 0.0f;
        mVisualFadeColorB = 0.0f;
        break;

    case VISUAL_TRANSITION_TYPE_WHITE_FADE:
        mVisualTransitionDuration = 1.0f;
        mVisualFadeColorR = 1.0f;
        mVisualFadeColorG = 1.0f;
        mVisualFadeColorB = 1.0f;
        break;

    case VISUAL_TRANSITION_TYPE_PAINT_DRIP:   // fades through white too
        mVisualTransitionDuration = 1.0f;
        mVisualFadeColorR = 1.0f;
        mVisualFadeColorG = 1.0f;
        mVisualFadeColorB = 1.0f;
        break;
    }

    mVisualTransitionTime = mVisualTransitionDuration;
}

// 0x82E105F0
/**
  \brief Counts the transition time down and writes the fade colour to the game post-FE post
         effects, its alpha ramping from 0 to 1 (in) or 1 to 0 (out). When the time is up it sets
         the final alpha, ends the transition and tells the simulation with a
         cMsgPresentationTransitionComplete message.
  \param dT  The frame time in seconds.
*/
void TransitionPresentation::Update(float dT)
#line 59
{
    PROFILE_FUNCTION();
    if (mIsInTransition)
    {
        float timeLeft = mVisualTransitionTime - dT;
        mVisualTransitionTime = timeLeft;

        if (timeLeft <= 0.0f)
        {
            Presentation::Get()->GetPostfxPresentation().SetGamePostFEScreenFadeColor(mVisualFadeColorR, mVisualFadeColorG, mVisualFadeColorB,
                (mVisualTransitionDirection == VISUAL_TRANSITION_DIRECTION_IN) ? 1.0f : 0.0f);

            mIsInTransition = false;
            cMsgPresentationTransitionComplete msg(mVisualTransitionType, mVisualTransitionDirection);
            TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        }
        else
        {
            float alpha;
            if (mVisualTransitionDirection == VISUAL_TRANSITION_DIRECTION_IN)
                alpha = (mVisualTransitionDuration - timeLeft) / mVisualTransitionDuration;
            else
                alpha = timeLeft / mVisualTransitionDuration;
            Presentation::Get()->GetPostfxPresentation().SetGamePostFEScreenFadeColor(mVisualFadeColorR, mVisualFadeColorG, mVisualFadeColorB, alpha);
        }
    }
}

} // namespace Sk8
