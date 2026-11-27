// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_OnlinePhotoSave: back-end state that saves photos downloaded from the online browser.

#ifndef BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_ONLINEPHOTOSAVE_H
#define BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_ONLINEPHOTOSAVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "imediasavebackend.h"

namespace Sk8 {

/// Media save state for photos downloaded from the online browser: saves the downloaded item to a
/// memory card slot and returns to media browsing on cancel.
class BackEndState_OnlinePhotoSave : public IMediaSaveBackEnd
{
public:
    // 0x838EB8F8
    BackEndState_OnlinePhotoSave()
    {
    }

    // 0x838EB980
    virtual ~BackEndState_OnlinePhotoSave()
    {
    }

protected:
    virtual void LoadMediaPictures();

    virtual void SaveToSlot(int slot);

    virtual void ExecuteCancelImpl();
};

} // namespace Sk8

#endif // BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_ONLINEPHOTOSAVE_H
