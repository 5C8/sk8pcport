// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_AdidasPromotion: the adidas promotion code screen (Gonz follow challenge and
/// Busenitz pro challenge rewards).

#include "bestate_adidaspromotion.h"

#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgprogressactiondone.h"
#include "sim/sim.h"

#include <string.h>

namespace Sk8 {

Challenge::eChallengeTypes BackEndState_AdidasPromotion::mChallengeType = Challenge::eChallengeTypes_Unknown;
bool BackEndState_AdidasPromotion::mCodeReady;

enum
{
    // How long (ms) the screen ignores input after it opens.
    kAdidasInputDelay = 3000,

    // Size of the copy of the promotion code kept for the profile.
    kAdidasCodeBufferSize = 50
};

// 0x838D5670
void BackEndState_AdidasPromotion::OnEnter()
{
    mProceedeTimeout = 0;
    mScreenState = eAdidasState_InputDisabled;
    OpenScreen(FE::eSk8FEScreenState_AdidasPromotion, NULL);
    SetInternalState(eAdidasState_InputDisabled);
}

// 0x838D56D8
/**
  \brief Enables the input kAdidasInputDelay ms after the screen opened.
*/
void BackEndState_AdidasPromotion::OnUpdate(unsigned int dT)
{
    if (mScreenState == eAdidasState_InputDisabled)
    {
        mProceedeTimeout += dT;
        if (mProceedeTimeout > kAdidasInputDelay)
            SetInternalState(eAdidasState_InputEnabled);
    }
}

// 0x838D5740
void BackEndState_AdidasPromotion::OnLeave()
{
    CloseScreen(false);
}

// 0x838D5780
/**
  \brief Tells the progression the promotion action is done once the screen has closed.
*/
void BackEndState_AdidasPromotion::OnOutroDone()
{
    cMsgProgressActionDone msgActionDone(3);
    SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get()
        .GetBroadcaster().SendMsg(msgActionDone);
}

// 0x838D57D8
/**
  \brief Moves the screen to an input disabled or enabled state (the e-mail confirmation state is
         set by OpenConfirmationOverlay only).
*/
void BackEndState_AdidasPromotion::SetInternalState(BackEndState_AdidasPromotion::eAdidasScreenState state)
{
    if (state == eAdidasState_InputDisabled || state == eAdidasState_InputEnabled)
    {
        mScreenState = state;
        SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance()
            .SetScreenState(mScreenId, state);
    }
}

// 0x838D5850
/**
  \brief A, once the input is enabled: confirms the e-mail of an available code, or leaves.
  \return  false: the input is never consumed.
*/
bool BackEndState_AdidasPromotion::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (mScreenState == eAdidasState_InputEnabled && keycode == FE::eAptInput_AptNext)
    {
        if (mCodeReady)
        {
            OpenConfirmationOverlay();
        }
        else
        {
            StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
            be.PopState();
        }
    }

    return false;
}

// 0x838D58D0
void BackEndState_AdidasPromotion::OpenConfirmationOverlay()
{
    mScreenState = eAdidasState_EmailConfirmation;
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.OpenPopup(FE::eSk8FEPopup_SkateShop_AdidasEmail, EmailConfirmCallback, NULL);
}

// 0x838D5920
/**
  \brief E-mail confirmation popup callback: queues the phone call that hands over the code, then
         leaves the state.
*/
void BackEndState_AdidasPromotion::EmailConfirmCallback(int popupid, int index, void *pObject)
{
    switch (mChallengeType)
    {
    case Challenge::eChallengeTypes_Follow:
        FE::MarkReceiveIncomingCall("adidascode_gonz");
        break;
    case Challenge::eChallengeTypes_Pro:
        FE::MarkReceiveIncomingCall("adidascode_pro");
        break;
    }

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    be.PopState();
}

// 0x838D59A0
void BackEndState_AdidasPromotion::OnScreenLoaded(int screenId)
{
}

// 0x838D59B0
/**
  \brief A promotion code was received: keeps a copy in the profile (Gonz or Busenitz code by the
         challenge type) and shows the promotion screen.
  \param code  The promotion code.
*/
void BackEndState_AdidasPromotion::CodeAvailableCallback(const char *code)
{
    mCodeReady = true;
    const char *promotionCode = code;
    char *str = new ("BE", "BackendState_Adidas", 1) char[kAdidasCodeBufferSize];
    strcpy(str, promotionCode);
    switch (mChallengeType)
    {
    case Challenge::eChallengeTypes_Follow:
    {
        BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
        profileBackEnd->SetGonzAdidasCode(str);
        break;
    }
    case Challenge::eChallengeTypes_Pro:
    {
        BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
        profileBackEnd->SetProAdidasCode(str);
        break;
    }
    }

    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    be.PushState(FE::eSk8HUDState_AdidasPromotion);
}

// 0x838D5AB8
/**
  \brief No promotion code is left: shows the promotion screen with the expired text.
*/
void BackEndState_AdidasPromotion::CodeNotAvailableCallback()
{
    mCodeReady = false;
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    be.PushState(FE::eSk8HUDState_AdidasPromotion);
}

// 0x838D5AF8
void BackEndState_AdidasPromotion::SetChallengeType(Challenge::eChallengeTypes type)
{
    mChallengeType = type;
}

// 0x838D5B18
/**
  \brief String id of the screen's title for the current challenge type (empty for other types).
*/
eastl::basic_string<char, eastl::allocator> BackEndState_AdidasPromotion::GetTitle()
{
    eastl::basic_string<char, eastl::allocator> title;
    switch (mChallengeType)
    {
    case Challenge::eChallengeTypes_Follow:
        title = "ID_ADIDASPROMOTION_GONZ_TITLE";
        break;
    case Challenge::eChallengeTypes_Pro:
        title = "ID_ADIDASPROMOTION_BUSENITZ_TITLE";
        break;
    }

    return title;
}

// 0x838D5BC0
/**
  \brief Appends the string ids of the screen's text lines: two when a code is available, one
         (expired) otherwise.
  \param messages  Receives the lines.
*/
void BackEndState_AdidasPromotion::GetMessage(eastl::vector<eastl::basic_string<char, eastl::allocator>, eastl::allocator> &messages)
{
    eastl::basic_string<char, eastl::allocator> msg1;
    eastl::basic_string<char, eastl::allocator> msg2;
    switch (mChallengeType)
    {
    case Challenge::eChallengeTypes_Follow:
        if (mCodeReady)
        {
            msg1 = "ID_ADIDASPROMOTION_GONZ_AVAIL_TEXT0";
            msg2 = "ID_ADIDASPROMOTION_GONZ_AVAIL_TEXT1";
        }
        else
        {
            msg1 = "ID_ADIDASPROMOTION_GONZ_EXP_TEXT0";
        }
        break;
    case Challenge::eChallengeTypes_Pro:
        if (mCodeReady)
        {
            msg1 = "ID_ADIDASPROMOTION_BUSENITZ_AVAIL_TEXT0";
            msg2 = "ID_ADIDASPROMOTION_BUSENITZ_AVAIL_TEXT1";
        }
        else
        {
            msg1 = "ID_ADIDASPROMOTION_BUSENITZ_EXP_TEXT0";
        }
        break;
    }

    if (msg1.size() != 0)
        messages.push_back(msg1);
    if (msg2.size() != 0)
        messages.push_back(msg2);
}

// 0x838D5D28
bool BackEndState_AdidasPromotion::GetCodeReady()
{
    return mCodeReady;
}

// 0x838D5D40
Challenge::eChallengeTypes BackEndState_AdidasPromotion::GetCurrentChallengeType()
{
    return mChallengeType;
}

} // namespace Sk8
