// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_PhotoSave: saving a photo taken in the game.

#include "bestate_photosave.h"

#include "fe/fe.h"

namespace Sk8 {

/**
  \brief Opens the slot selection screen with the saved photos and hides the HUD if it is visible.
*/
// 0x838D12E0
void BackEndState_PhotoSave::OnEnterImpl()
{
    OpenScreen(FE::eSk8FEScreenState_MediaSaveSlotSelectionFromSidekick, NULL);
    LoadMediaPictures();

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    mHUDVisible = fe.GetHudManager().IsVisible();
    if (mHUDVisible)
    {
        fe.GetHudManager().Show(false);
    }
}

/**
  \brief Closes the slot selection screen and shows the HUD again if OnEnterImpl hid it.
*/
// 0x838D1378
void BackEndState_PhotoSave::OnLeaveImpl()
{
    CloseScreen(false);
    if (mHUDVisible)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe.GetHudManager().Show(true);
    }
}

/**
  \brief Fills the slot screen with the photos on the memory card.
*/
// 0x838D13E0
void BackEndState_PhotoSave::LoadMediaPictures()
{
    IMediaSaveBackEnd::LoadMediaPictures(BE::ProfileBackEnd::eBrowserMode_Photos);
}

/**
  \brief Saves the photo to a memory card slot.
  \param slot  Index of the chosen slot.
*/
// 0x838D1410
void BackEndState_PhotoSave::SaveToSlot(int slot)
{
    IMediaSaveBackEnd::SaveToSlot(slot, EA::Memcard::MEMCARD_PHOTO_SAVE);
}

} // namespace Sk8
