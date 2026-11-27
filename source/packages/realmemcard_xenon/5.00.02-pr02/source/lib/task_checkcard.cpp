// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::CheckCardTask: selects the storage device and reports its status and space to the game.

#include "task_checkcard.h"

#include "message_checkcarddone.h"
#include "xenon_util.h"

namespace RealmcIface {

/** \brief A check of the storage device \p cardId names, for titles of type \p titleType. */
// 0x83A5A820
CheckCardTask::CheckCardTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, CardId cardId, TitleType titleType)
    : XenonRunnableTask(messageQueue, taskState, xenonState), mGameInfo(gameInfo), mCardId(cardId), mTitleType(titleType)
{
}
// 0x83A5A878
CheckCardTask::~CheckCardTask()
{
}

/**
  \brief Select the storage device and send the game its status, type, name and space (MessageCheckCardDone).
*/
// 0x83A5A888
void CheckCardTask::Execute()
{


    TaskResult result = RESULT_SUCCESS;
    CardStatus status = SelectDevice(mTitleType);

    if (status == STATUS_NO_CARD)
    {
        // No storage device was selected: the check ends as cancelled, not failed.
        result = RESULT_CANCELLED;
    }
    else if (status == STATUS_OK)
        status = XenonUtil::CardResultToCardStatus(XenonState().cardResult, XenonState());

    CardInfo info;
    info.status = status;
    info.deviceType = XenonState().activeCardData.deviceData.DeviceType == XCONTENTDEVICETYPE_HDD ? CardInfo::HDD : CardInfo::MU;
    info.freeSpace = XenonUtil::GetClusters(XenonState().activeCardData, XenonState().activeCardData.deviceData.ulDeviceFreeBytes);
    info.totalSpace = XenonUtil::GetClusters(XenonState().activeCardData, XenonState().activeCardData.deviceData.ulDeviceBytes);
    info.deviceFriendlyName = XenonState().activeCardData.deviceData.wszFriendlyName;

    if (result != RESULT_CANCELLED)
    {
        result = XenonState().cardResult != CR_SUCCESS ? RESULT_FAILED : RESULT_SUCCESS;
    }

    RealmcCore::MessagePtr message(new MessageCheckCardDone(result, status, info));
    SendMessage(message, NULL);
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of task_checkcard.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/task_checkcard.cpp (which holds the unit's
// source). Nothing to write here: the PDB attributes only compiler output to it, the scalar/vector
// deleting destructors of MessageCheckCardDone (0x83A5A7C0) and CheckCardTask (0x83A5A9D0).
