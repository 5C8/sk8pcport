// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_OnlineFootageSave: back-end state that saves footage (replays) downloaded from the online browser.

#ifndef BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_ONLINEFOOTAGESAVE_H
#define BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_ONLINEFOOTAGESAVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "imediasavebackend.h"

namespace Sk8 {

/// Media save state for footage (replays) downloaded from the online browser: saves the downloaded item to a
/// memory card slot and returns to media browsing on cancel.
class BackEndState_OnlineFootageSave : public IMediaSaveBackEnd
{
public:
    // 0x838EB9B8
    BackEndState_OnlineFootageSave()
    {
    }

    // 0x838EBA40
    virtual ~BackEndState_OnlineFootageSave()
    {
    }

protected:
    virtual void LoadMediaPictures();

    virtual void SaveToSlot(int slot);

    virtual void ExecuteCancelImpl();
};

} // namespace Sk8

#endif // BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_ONLINEFOOTAGESAVE_H
