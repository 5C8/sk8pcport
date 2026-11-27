// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_OnlinePhotoSave: saving photos downloaded from the online browser.

#include "bestate_onlinephotosave.h"

#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace Sk8 {

/**
  \brief Fills the slot screen with the downloaded photos.
*/
// 0x838D1448
void BackEndState_OnlinePhotoSave::LoadMediaPictures()
{
    IMediaSaveBackEnd::LoadMediaPictures(BE::ProfileBackEnd::eBrowserMode_Download_Photos);
}

/**
  \brief Saves the downloaded photo to a memory card slot.
  \param slot  Index of the chosen slot.
*/
// 0x838D1478
void BackEndState_OnlinePhotoSave::SaveToSlot(int slot)
{
    IMediaSaveBackEnd::SaveToSlot(slot, EA::Memcard::MEMCARD_ONLINEPHOTO_SAVE);
}

/**
  \brief Cancelling the save reopens media browsing, then goes back one front-end screen.
*/
// 0x838D14B0
void BackEndState_OnlinePhotoSave::ExecuteCancelImpl()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OpenMediaBrowsing();
    manager.SendMessage(phone);
    Flow::StateMessage *goback = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_FE_GoBack();
    manager.SendMessage(goback);
}

} // namespace Sk8
