// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGodIntro: the career intro flow state: plays the intro movie, runs create-a-skater for the new skater
/// and plays the outro movie.

#include "stategodintro.h"

#include "statecac.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "main/flow/FlowFactory.h"
#include "main/flow/flowman.h"
#include "main/pauseman.h"

namespace Sk8 {
namespace Flow {

// Registers the state with the flow factory at static initialization.
#line 25
static StateRegObject sRegStateGodIntro(STATE_GodIntro, CreateHelper<StateGodIntro>);

/**
  \brief Makes the career intro state.
  \param manager  The flow manager.
*/
// 0x82C20B38
#line 30
StateGodIntro::StateGodIntro(Manager *manager) : State(manager)
{
    // mMovieInitialized is set when a movie starts.
}

/**
  \brief The career intro is entered through DoGodIntro only, never by a message.
  \param msg  The message.
  \return     False.
*/
// 0x82C20BB8
#line 37
bool StateGodIntro::AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return false;
}

/**
  \brief Filters no message.
  \param msg  The message.
  \return     FR_NotFiltered.
*/
// 0x82C20BC8
#line 44
FilterResult StateGodIntro::FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    return FR_NotFiltered;
}

/** \brief The career intro is never entered by a message (AcceptImpl takes none): fails. */
// 0x82C52BC8
#line 51
void StateGodIntro::EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg)
{
    XCORE_ASSERT(xFAIL);
    TransitionToFail();
}

/** \brief Starts the career intro with the intro movie. */
// 0x82C980B8
#line 59
void StateGodIntro::DoGodIntro()
{
    TransitionTo(&StateGodIntro::GotIntroMovie);
}

/** \brief Entering the career intro: the game pauses and the front end renders its background. */
// 0x82C42520
#line 66
void StateGodIntro::OnEnterState()
{
    ThePauseMan::Get().Push(kPAUSE_STATE_CAREER_INTRO);

    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().EnableRenderBackground(true);
}

/** \brief Leaving the career intro: unpauses the game and turns the front end background off. */
// 0x82C425C8
#line 76
void StateGodIntro::OnLeaveState()
{
    ThePauseMan::Get().Pull(kPAUSE_STATE_CAREER_INTRO);

    SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().EnableRenderBackground(false);
}

/**
  \brief State function of the intro movie: replaces the top back-end screen with the movie player; once the
         movie has started and finished, create-a-skater runs for the new skater as the sub state.
  \param event  The flow event.
*/
// 0x82C974C8
#line 86
void StateGodIntro::GotIntroMovie(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 92
            StatePrintHelper(this).Print("FLOW: StateGodIntro:: enter GotIntroMovie\n");

            // The beInfo player takes the place of the top screen.
#line 97
            TheBackEndStateManager::Instance().PopState();

            sBEStateInfo beInfo;
#line 102
            beInfo.mSubState = FE::eMovie_God_Intro1;
            mMovieInitialized = false;
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
#line 105
            break;
        }

        case Event_Update:
        {
#line 112
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
            // The beInfo counts as finished only once it was seen to start.
            if (fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Initialized)
            {
                mMovieInitialized = true;
            }
            if (mMovieInitialized && fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Done)
            {
                StateCAC *state = GetState<StateCAC>();
                XCORE_ASSERT(state);
                state->DoCAC(FE::eCACFlowCommands_InitialCAC);

                TransitionToSubState(&StateGodIntro::DoNewSkaterCAC, state);
            }
#line 127
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:
#line 135
            StatePrintHelper(this).Print("FLOW: StateGodIntro:: exit GotIntroMovie\n");
            break;
    }
#line 139
}

/**
  \brief State function that waits for create-a-skater (the sub state) to finish, then plays the outro beInfo.
  \param event  The flow event.
*/
// 0x82C634F0
#line 144
void StateGodIntro::DoNewSkaterCAC(EventType event)
{
    switch (event)
    {
        case Event_Enter:
#line 150
            StatePrintHelper(this).Print("FLOW: StateGodIntro:: enter StateCAC\n");
            break;

        case Event_SubstateExit:
            // Create-a-skater is done.
#line 156
            TransitionTo(&StateGodIntro::GotOutroMovie);
            break;

        case Event_RequestExit:
#line 166
            TransitionToExit();
            break;
    }
#line 174
}

/**
  \brief State function of the outro movie: plays it, and exits the career intro once it has started and
         finished.
  \param event  The flow event.
*/
// 0x82C52C38
#line 178
void StateGodIntro::GotOutroMovie(EventType event)
{
    switch (event)
    {
        case Event_Enter:
        {
#line 184
            StatePrintHelper(this).Print("FLOW: StateGodIntro:: enter GotOutroMovie\n");

            sBEStateInfo beInfo;
#line 189
            beInfo.mSubState = FE::eMovie_God_Intro3;
            mMovieInitialized = false;
            TheBackEndStateManager::Instance().PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;
        }

        case Event_Update:
        {
#line 199
            FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();

            if (fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Initialized)
            {
                mMovieInitialized = true;
            }
            if (mMovieInitialized && fe.GetMoviePlayer().GetMovieState() == FE::FEMoviePlayer::eMovieState_Done)
            {
                // The beInfo counts as finished only once it was seen to start.
                TransitionToExit();
            }
            break;
        }

        case Event_RequestExit:
            TransitionToExit();
            break;

        case Event_Exit:
#line 219
            StatePrintHelper(this).Print("FLOW: StateGodIntro:: exit GotOutroMovie\n");
            break;
    }
#line 223
}

} // namespace Flow
} // namespace Sk8
