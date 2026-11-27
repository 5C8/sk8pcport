// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_OnlineFootageSave: saving footage downloaded from the online browser.

#include "bestate_onlinefootagesave.h"

#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace Sk8 {

/**
  \brief Fills the slot screen with the downloaded replays.
*/
// 0x838D1688
void BackEndState_OnlineFootageSave::LoadMediaPictures()
{
    IMediaSaveBackEnd::LoadMediaPictures(BE::ProfileBackEnd::eBrowserMode_Download_Replays);
}

/**
  \brief Saves the downloaded footage to a memory card slot.
  \param slot  Index of the chosen slot.
*/
// 0x838D16B8
void BackEndState_OnlineFootageSave::SaveToSlot(int slot)
{
    IMediaSaveBackEnd::SaveToSlot(slot, EA::Memcard::MEMCARD_ONLINEFOOTAGE_SAVE);
}

/**
  \brief Cancelling the save goes back to media browsing.
*/
// 0x838D16F0
void BackEndState_OnlineFootageSave::ExecuteCancelImpl()
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage *phone = new (kMemCategory_System, "FlowMessage", 0) Flow::StateMessage_OpenMediaBrowsing();
    manager.SendMessage(phone);
}

} // namespace Sk8
