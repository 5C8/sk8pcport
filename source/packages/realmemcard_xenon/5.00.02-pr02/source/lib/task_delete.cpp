// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::DeleteTask: deletes a save entry after the player confirms it, and reports the result.

#include "task_delete.h"

#include "message_deletedone.h"
#include "xenon_util.h"
#include "eathread/eathread.h"
#include "realmemcard_core/locale.h"
#include "realmemcard_core/message_clear.h"
#include "realmemcard_core/message_trc.h"
#include <string.h>

namespace RealmcIface {
// 0x83A5F070
DeleteTask::DeleteTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const eastl::basic_string<char,RealmcCore::allocator> &entryName, const EntryContentName &contentName, const TitleInfo &titleInfo)
    : XenonRunnableTask(messageQueue, taskState, xenonState), mEntryName(entryName), mContentName(contentName.GetTitle()), mTitleInfo(titleInfo)
{
}
// 0x83A5EFF8
DeleteTask::~DeleteTask()
{
}

/** \brief Select the device, ask the player to confirm, delete the entry and send the game the result. */
// 0x83A5F420
void DeleteTask::Execute()
{
    typedef eastl::basic_string<wchar_t, RealmcCore::allocator> WString;

    // The minimum time the "deleting" message stays on screen, in milliseconds.
    enum { kMinDeletingMessageTime = 3000 };

    TaskResult result = RESULT_UNKNOWN;
    unsigned int fileSize = 0;
    CardStatus err = SelectDevice(mTitleInfo.GetTitleType());


    if (err == STATUS_NO_CARD)
        result = RESULT_CANCELLED;

    else if (err == STATUS_OK)
    {

        // Look the entry up (its size and file info are not used here).
        FileInfo fileInfo;
        memset(&fileInfo, 0, sizeof(fileInfo));

        ICardResult cr = XenonUtil::GetEntrySize(XenonState(), mTitleInfo.GetTitleType(), mEntryName, &fileSize, fileInfo);

        EA_ASSERT(CR_SUCCESS != cr);

        // The entry exists (possibly corrupt): ask the player before deleting it. Any other result
        // (no entry, no device) goes straight to the status.
        if (cr == CR_FOUNDENTRY || cr == CR_CORRUPTFILE)
        {



            RealmcCore::Trc trc_message(RealmcCore::kTrcConfirmDelete, RealmcCore::Trc::PackMsgOptions(RealmcCore::kTrcOptionNo, RealmcCore::kTrcOptionYes, 0, 0), mContentName.GetTitle(), GetCardName());

            bool deleteConfirmed = SendMessage(new RealmcCore::MessageTrc(trc_message, 0), NULL).GetValue() == RealmcCore::Response::OPTION2;

            if (deleteConfirmed)
            {
                // A device that fails verification counts as gone.
                cr = CR_NOCARD;
                if (VerifyActiveCard() == STATUS_OK)
                {


                    // Show the "deleting" message. SendMessage gives the time it went up (it stays
                    // 0xFFFFFFFF when the message was not shown), so that it can stay up for
                    // kMinDeletingMessageTime.






                    unsigned int deleteWarningStarted = 0xFFFFFFFF;
                    SendMessage(new RealmcCore::MessageTrc(RealmcCore::Trc(RealmcCore::kTrcDeleting, 0, mContentName.GetTitle()), 0), &deleteWarningStarted);
                    cr = XenonUtil::Delete(XenonState(), mEntryName, WString(L""), mTitleInfo.GetTitleType());


                    if (deleteWarningStarted != 0xFFFFFFFF)
                    {








                        EA::Thread::ThreadTime now = EA::Thread::GetThreadTime();

                        if (now < deleteWarningStarted + kMinDeletingMessageTime)
                        {
                            EA::Thread::ThreadSleep(deleteWarningStarted + kMinDeletingMessageTime - now);
                        }
                    }


                    SendMessage(new RealmcCore::MessageClear(), NULL);
                }
            }
            else
            {
                result = RESULT_CANCELLED;
                cr = CR_SUCCESS;
            }
        }

        err = XenonUtil::CardResultToCardStatus(cr, XenonState());

        // A failure on a device that is no longer there is reported as its removal.
        if (err != STATUS_OK && XenonUtil::CardExists(XenonState().activeCardData) != CR_SUCCESS)
        {
            err = STATUS_CARD_REMOVED;
        }
    }

    if (result != RESULT_CANCELLED)
    {



        result = err != STATUS_OK ? RESULT_FAILED : RESULT_SUCCESS;
        DisplayTcrMessages(err);
    }

    SendMessage(new MessageDeleteDone(result, err, mEntryName), NULL);
}
// 0x83A5F160
void DeleteTask::DisplayTcrMessages(CardStatus &err)
{
    switch (err)
    {
        // Show the player the TRC message for the status (none for STATUS_OK).
        case STATUS_OK:
            break;

        case STATUS_USER_NOT_SIGNED:
        {
            RealmcCore::Trc message_tcr(RealmcCore::kTrcNotSignedIn, RealmcCore::kTrcOptionOk);

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
            break;
        }






        case STATUS_ENTRY_NOT_FOUND:
        case STATUS_CARD_CHANGED:
        case STATUS_NO_CARD:
        case STATUS_CARD_REMOVED:
        {
            RealmcCore::Trc message_tcr(RealmcCore::kTrcCardError, RealmcCore::kTrcOptionOk, GetCardName());
            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
            break;
        }
        case STATUS_INSUFFICIENT_SPACE:
            EA_FAIL_MSG("Shouldn't be here during load");
            break;





        default:
        {
            // The delete failed.
            RealmcCore::Trc message_tcr(RealmcCore::kTrcDeleteFailed, RealmcCore::kTrcOptionOk, eastl::basic_string<wchar_t, RealmcCore::allocator>(mContentName.GetTitle()));

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
            break;
        }
    }
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of task_delete.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/task_delete.cpp (which holds the unit's
// source). Nothing to write here: the PDB attributes only compiler output to it, the scalar/vector
// deleting destructors of MessageDeleteDone (0x83A5EF98) and DeleteTask (0x83A5F0D0).
