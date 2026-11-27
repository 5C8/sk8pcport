// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Credits: back-end state of the credits screen.

#ifndef BE_BESTATES_EXTRAS_BESTATE_CREDITS_H
#define BE_BESTATES_EXTRAS_BESTATE_CREDITS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {
namespace FE {

class cCreditsManager;

} // namespace FE

/// Back-end state of the credits screen: owns the FE credits manager while the credits roll and
/// plays the credits movie.
class BackEndState_Credits : public BackEndState
{
    FE::cCreditsManager *mCreditsManager;

public:
    // 0x838EBCC8
    BackEndState_Credits()
    : mCreditsManager(NULL)
    {
    }

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnIntroDone();

    virtual void OnOutroDone();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    // 0x83836408
    FE::cCreditsManager *GetCreditsManager()
    {
        return mCreditsManager;
    }

    void PlayMovie();
};

} // namespace Sk8

#endif // BE_BESTATES_EXTRAS_BESTATE_CREDITS_H
