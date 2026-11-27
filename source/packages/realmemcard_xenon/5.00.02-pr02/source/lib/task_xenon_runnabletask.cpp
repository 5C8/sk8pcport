// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::XenonRunnableTask: the base of the Xbox 360 memory card tasks (device selection, signatures
/// and the helpers the tasks share).

#include "task_xenon_runnabletask.h"

#include "message_card_removed.h"
#include "xenon_util.h"
#include "eaassert/eaassert.h"
#include "realmemcard_core/core_utils.h"     // Crc32, AppendCrc32
#include "realmemcard_core/locale.h"         // kTrcOption*
#include "realmemcard_core/message_trc.h"
#include "realmemcard_core/response.h"

namespace RealmcIface {

// TRC message ids SelectDevice shows (locale.h names the others); named for how they are used.
enum
{
    kTrcNoDeviceSelected = 9,       ///< No storage device is selected: select one, or go on without saving?
    kTrcSelectedDeviceLost = 24     ///< The device selected before is gone: select one, or go on without saving?
};

/** \brief A task on \p messageQueue with the core state \p taskState and this user's Xbox 360 state \p xenonState. */
// 0x83A605C0
XenonRunnableTask::XenonRunnableTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState)
    : RealmcCore::IRunnableTask(messageQueue, taskState), mXenonState(xenonState)
{
}
// 0x83A60618
XenonRunnableTask::~XenonRunnableTask()
{
}

/**
  \brief Make sure a storage device is selected: while none is, show the device selector (after a
         failed attempt, first ask whether to select one or go on without one), falling back to the
         previously selected device if it still exists. Then refresh the device information.
  \param titleType  The title whose content the device is for.
  \return           STATUS_OK, STATUS_USER_NOT_SIGNED, STATUS_NO_CARD (the user chose not to select
                    one), STATUS_CARD_ERROR or STATUS_CARD_REMOVED.
*/
// 0x83A60BE8
CardStatus XenonRunnableTask::SelectDevice(TitleType titleType)
{
    CardStatus status = STATUS_OK;

    if (XenonUtil::CheckState(XenonState()) == CR_USER_NOT_SIGNED_IN)
        return STATUS_USER_NOT_SIGNED;

    const unsigned long contentFlags = XenonState().dwContentFlags;
    VerifyActiveCard();

    while (XenonState().activeCardData == CardData::Empty())
    {
        if (XenonState().deviceAttemptSelected)
        {
            RealmcCore::Trc noDeviceMessage(XenonState().deviceWasSelectedOnce ? kTrcSelectedDeviceLost : kTrcNoDeviceSelected,
                                            RealmcCore::Trc::PackMsgOptions(RealmcCore::kTrcOptionSelectDevice, RealmcCore::kTrcOptionDontSave, 0, 0));

            // Option 2: go on without a device.
            if (RealmcCore::Response::OPTION2 == SendMessage(new RealmcCore::MessageTrc(noDeviceMessage, STATUS_NO_CARD), NULL))
            {
                status = STATUS_NO_CARD;
                break;
            }

            // The user wants to select a device: show the selector even if only one device exists.
            XenonState().dwContentFlags = XCONTENTFLAG_FORCE_SHOW_UI;
        }

        if (XenonUtil::DeviceSelectorShow(XenonState(), XenonMemcardState::totalSizeToSave, titleType) == CR_USER_NOT_SIGNED_IN)
        {
            status = STATUS_USER_NOT_SIGNED;
            break;
        }

        XenonState().deviceAttemptSelected = true;

        if (!(XenonState().activeCardData == CardData::Empty()))
        {
            XenonState().deviceWasSelectedOnce = true;
        }
        else if (XenonState().deviceWasSelectedOnce)
        {
            // Nothing selected: go back to the device selected before, if it is still there.
            CardData previousSelected = XenonState().activeCardData.PreviousState();
            if (XenonUtil::CardExists(previousSelected) == CR_SUCCESS)
                XenonState().activeCardData = previousSelected;
        }
    }

    XenonState().dwContentFlags = contentFlags;

    ICardResult cardResult = XenonUtil::UpdateDeviceInfo(XenonState());
    if (cardResult != CR_SUCCESS)
    {
        status = cardResult != CR_NO_DEVICE ? STATUS_CARD_ERROR : STATUS_CARD_REMOVED;
    }

    return status;
}

/**
  \brief Forget the active device if it no longer exists.
  \return STATUS_OK, or STATUS_NO_CARD when it was forgotten.
*/
// 0x83A60628
CardStatus XenonRunnableTask::VerifyActiveCard()
{
    if (XenonUtil::CardExists(XenonState().activeCardData) != CR_SUCCESS)
    {
        XenonState().activeCardData = CardData::Empty();
        return STATUS_NO_CARD;
    }

    return STATUS_OK;
}

/**
  \brief Shorten a string to newLength characters plus a suffix (e.g. "...") if it is longer.
  \param newLength  The most characters kept.
  \param str        The string.
  \param suffix     Appended when the string was cut.
  \return           The string, cut or whole.
*/
// 0x83A60E08
eastl::basic_string<wchar_t,RealmcCore::allocator> XenonRunnableTask::StrTruncate(unsigned int newLength, const eastl::basic_string<wchar_t,RealmcCore::allocator> &str, const eastl::basic_string<wchar_t,RealmcCore::allocator> &suffix)
{
    return newLength < str.length() ? str.substr(0, newLength) + suffix : str;
}

/**
  \brief The name of the active device.
  \return Its friendly name, or an empty string when no device is active.
*/
// 0x83A60EF8
eastl::basic_string<wchar_t,RealmcCore::allocator> XenonRunnableTask::GetCardName() const
{
    eastl::basic_string<wchar_t,RealmcCore::allocator> name;

    const XenonMemcardState &xenonState = XenonState();
    if (xenonState.activeCardData.deviceData.DeviceID != 0)
        name = eastl::basic_string<wchar_t,RealmcCore::allocator>(xenonState.activeCardData.deviceData.wszFriendlyName);

    return name;
}

/** \brief CRC-32 signature of a data buffer. */
// 0x83A60698
unsigned int XenonRunnableTask::CalcSignature(const DataBuffer &data)
{
    return Crc32(data.buffer, data.length);
}

/** \brief CRC-32 signature of \p size bytes at \p buf. */
// 0x83A606A8
unsigned int XenonRunnableTask::CalcSignature(const void *buf, unsigned int size)
{
    return Crc32(buf, size);
}

/**
  \brief Signature of data written in chunks: the first chunk starts a CRC-32, the others continue it.
  \param signature  The signature of the chunks so far.
  \param chunkNo    The chunk's number (0: the first).
  \param data       The chunk.
  \return           The signature including this chunk.
*/
// 0x83A606B0
unsigned int XenonRunnableTask::CalcChunkSignature(unsigned int signature, int chunkNo, const DataBuffer &data)
{
    if (chunkNo != 0)
        return AppendCrc32(signature, data.buffer, data.length);
    else
        return Crc32(data.buffer, data.length);
}

/**
  \brief The check-only flag of a set of operation flags (at most one may be set).
  \param flags  Operation flags.
  \return       FLAG_SAVECHECK_ONLY, FLAG_LOADCHECK_ONLY or FLAG_NONE.
*/
// 0x83A606D8
OperationFlags XenonRunnableTask::GetCheckOnlyFlag(unsigned int flags)
{
    OperationFlags checkOnlyFlag = (OperationFlags)(flags & (FLAG_SAVECHECK_ONLY | FLAG_LOADCHECK_ONLY));

    if (checkOnlyFlag != FLAG_NONE && checkOnlyFlag != FLAG_SAVECHECK_ONLY && checkOnlyFlag != FLAG_LOADCHECK_ONLY)
    {
#line 177
        EA_FAIL_MSG("Invalid flags value");
    }

    return checkOnlyFlag;
}

/**
  \brief Turn autosave off when the device was lost during this task's autosave: tell the game the card
         was removed and show the save confirmation again from now on.
  \param err  The task's error.
*/
// 0x83A60760
void XenonRunnableTask::ResetAutosaveOnError(CardStatus err)
{
    if (State().GetMainTask() == GetTaskId() && State().GetAutosaveState() &&
        (err == STATUS_NO_CARD || err == STATUS_CARD_CHANGED || err == STATUS_CARD_REMOVED))
    {
        State().SetAutosaveState(false);
        XenonState().autoSave = false;
        State().SetMessage(RealmcCore::MemcardState::MESSAGE_SHOW, ID_SAVE_READY);

        SendMessage(new MessageCardRemoved(), NULL);
    }
}

/**
  \brief The task status a response to a TRC message asks for.
  \param rsp  The response.
  \return     TASK_CONTINUE (no answer), TASK_CANCEL (option 1) or TASK_DONE (option 2).
*/
// 0x83A60860
TaskStatus XenonRunnableTask::ResponseToTaskStatus(const RealmcCore::ResponsePtr &rsp)
{
    switch (rsp.GetValue())
    {
    case RealmcCore::Response::NONE:
        return TASK_CONTINUE;
    case RealmcCore::Response::OPTION1:
        return TASK_CANCEL;
    case RealmcCore::Response::OPTION2:
        return TASK_DONE;
    default:
#line 215
        EA_FAIL_MSG("Invalid Response value");
        return TASK_CANCEL;
    }
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of task_xenon_runnabletask.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/task_xenon_runnabletask.cpp (which holds the
// unit's source). Nothing to write here: the PDB attributes only compiler output to it, the vector
// deleting destructor of XenonRunnableTask (0x83A60920).
