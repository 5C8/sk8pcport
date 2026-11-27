// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ReplaySave: saving a replay recorded in the game.

#include "bestate_replaysave.h"

#include "fe/fe.h"

namespace Sk8 {

/**
  \brief Opens the slot selection screen and fills it with the replays on the memory card.
*/
// 0x838D15C8
void BackEndState_ReplaySave::OnEnterImpl()
{
    OpenScreen(FE::eSk8FEScreenState_MediaSaveSlotSelectionFromSidekick, NULL);
    LoadMediaPictures();
}

/**
  \brief Fills the slot screen with the replays on the memory card.
*/
// 0x838D1620
void BackEndState_ReplaySave::LoadMediaPictures()
{
    IMediaSaveBackEnd::LoadMediaPictures(BE::ProfileBackEnd::eBrowserMode_Replays);
}

/**
  \brief Saves the replay to a memory card slot.
  \param slot  Index of the chosen slot.
*/
// 0x838D1650
void BackEndState_ReplaySave::SaveToSlot(int slot)
{
    IMediaSaveBackEnd::SaveToSlot(slot, EA::Memcard::MEMCARD_REPLAY_SAVE);
}

} // namespace Sk8
