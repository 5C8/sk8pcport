// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_PhotoSave: back-end state of the photo save screen.

#ifndef BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_PHOTOSAVE_H
#define BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_PHOTOSAVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "imediasavebackend.h"

namespace Sk8 {

/// Media save state for photos (opened from the sidekick): hides the HUD while the slot selection screen is
/// open and shows it again on leaving if it was visible on entry (mHUDVisible).
class BackEndState_PhotoSave : public IMediaSaveBackEnd
{
    bool mHUDVisible;

public:
    // 0x838EB4A0
    BackEndState_PhotoSave()
    : mHUDVisible(false)
    {
    }

    // 0x838EB800
    virtual ~BackEndState_PhotoSave()
    {
    }

    // 0x838354A8
    bool IsReadyToOpen()
    {
        return GetScreenState() == FE::eScreenState_None;
    }

protected:
    virtual void OnEnterImpl();

    virtual void OnLeaveImpl();

    virtual void LoadMediaPictures();

    virtual void SaveToSlot(int slot);
};

} // namespace Sk8

#endif // BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_PHOTOSAVE_H
