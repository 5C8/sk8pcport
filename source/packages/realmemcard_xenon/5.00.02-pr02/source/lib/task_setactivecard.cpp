// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::SetActiveCardTask: selects the storage device to use and reports the result to the game.

#include "task_setactivecard.h"

#include "message_setactivecarddone.h"
#include "xenon_util.h"

namespace RealmcIface {

/**
  \brief A selection of the storage device \p cardId names, for titles of type \p titleType; \p selectorFlag
         and \p displayNow decide whether and how the device selector is shown.
*/
// 0x83A5A4D8
SetActiveCardTask::SetActiveCardTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, CardId cardId, TitleType titleType, DeviceSelectorFlag selectorFlag, bool displayNow)
    : XenonRunnableTask(messageQueue, taskState, xenonState), mGameInfo(gameInfo), mCardId(cardId), mTitleType(titleType), mSelectorFlag(selectorFlag), mDisplayNow(displayNow)
{
}
// 0x83A5A540
SetActiveCardTask::~SetActiveCardTask()
{
}

/**
  \brief Forget the active device when any device may be used (or none is active), show the device
         selector when asked to, and send the game the result (MessageSetActiveCardDone).
*/
// 0x83A5A550
void SetActiveCardTask::Execute()
{
    TaskResult result = RESULT_SUCCESS;
    CardStatus status = STATUS_OK;

    if (mCardId == CARD_ANY || XenonState().activeCardData == CardData::Empty())
        XenonState().activeCardData = CardData::Empty();

    if (mDisplayNow)
    {
        // The selector flag is passed to the device selector as content flags for this one call.
        switch (mSelectorFlag)
        {
        case DEVICE_SELECTOR_MANAGESTORAGE:
            XenonState().dwContentFlags = XCONTENTFLAG_MANAGESTORAGE;
            break;
        case DEVICE_SELECTOR_FORCE_SHOW_UI:
            XenonState().dwContentFlags = XCONTENTFLAG_FORCE_SHOW_UI;
            break;
        default:
            XenonState().dwContentFlags = 0;
            break;
        }

        // Select afresh, but keep the record that a selection was attempted before.
        bool deviceAttemptSelected = XenonState().deviceAttemptSelected;
        XenonState().deviceAttemptSelected = false;

        status = SelectDevice(mTitleType);
        if (status == STATUS_NO_CARD)
            result = RESULT_CANCELLED;

        XenonState().dwContentFlags = XenonState().dwDefaultContentFlags;
        if (deviceAttemptSelected)
            XenonState().deviceAttemptSelected = true;
    }

    RealmcCore::MessagePtr message(new MessageSetActiveCardDone(result, status));
    SendMessage(message, NULL);
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of task_setactivecard.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/task_setactivecard.cpp (which holds the
// unit's source). Nothing to write here: the PDB attributes only compiler output to it, the
// scalar/vector deleting destructors of MessageSetActiveCardDone (0x83A5A478) and
// SetActiveCardTask (0x83A5A6B0).
