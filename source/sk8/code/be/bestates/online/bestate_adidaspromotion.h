// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_AdidasPromotion: back-end state of the adidas promotion code screen.

#ifndef BE_BESTATES_ONLINE_BESTATE_ADIDASPROMOTION_H
#define BE_BESTATES_ONLINE_BESTATE_ADIDASPROMOTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "challenge/challengestatus.h"

namespace Sk8 {

/// Back-end state of the adidas promotion screen: shown for a promotion challenge, it asks the
/// online service for a promotion code and confirms the e-mail that sends it.
class BackEndState_AdidasPromotion : public BackEndState
{
public:
    enum eAdidasScreenState
    {
        eAdidasState_InputDisabled = 0,
        eAdidasState_InputEnabled = 1,
        eAdidasState_EmailConfirmation = 2,
    };

    static const int kASCallMax = 256;
private:
    BackEndState_AdidasPromotion::eAdidasScreenState mScreenState;
    static Challenge::eChallengeTypes mChallengeType;
    unsigned int mProceedeTimeout;
    static bool mCodeReady;
    char asCall_ReadyToProceede[kASCallMax];

public:
    BackEndState_AdidasPromotion()
    {
    }

    virtual void OnEnter();

    virtual void OnUpdate(unsigned int dT);

    virtual void OnLeave();

    void OnScreenLoaded(int screenId);

    void SetInternalState(BackEndState_AdidasPromotion::eAdidasScreenState state);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnOutroDone();

    void SetChallengeType(Challenge::eChallengeTypes type);

    eastl::basic_string<char,eastl::allocator> GetTitle();

    void GetMessage(eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> &messages);

    bool GetCodeReady();

    void OpenConfirmationOverlay();

    static void EmailConfirmCallback(int popupid, int index, void *pObject);

    static void CodeAvailableCallback(const char *code);

    static void CodeNotAvailableCallback();

    Challenge::eChallengeTypes GetCurrentChallengeType();
};

} // namespace Sk8

#endif // BE_BESTATES_ONLINE_BESTATE_ADIDASPROMOTION_H
