// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::EnumTask: enumerates the title's save entries on the selected device and reports each one to the game.

#include "task_enum.h"

#include "message_clearentries.h"
#include "message_entryfound.h"
#include "message_enumdone.h"
#include "xenon_util.h"
#include "realmemcard_core/locale.h"
#include "realmemcard_core/message_trc.h"

#include <string.h>
#include <winbase.h>

namespace RealmcIface {




// 0x83A5FCE8
EnumTask::EnumTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, const eastl::basic_string<char,RealmcCore::allocator> &entryName, const TitleInfo &titleInfo, ContentStringFilter *contentFilter, bool fast)
    : XenonRunnableTask(messageQueue, taskState, xenonState), mGameInfo(gameInfo), mEntryName(entryName), mTitleInfo(titleInfo), mContentFilter(contentFilter), mFastEnum(fast)
{
}
// 0x83A5FC70
EnumTask::~EnumTask()
{
}
// 0x83A5FFC8
void EnumTask::Execute()
{
    // Clear the game's entry list, select the device, then report every entry (MessageEntryFound) that passes the
    // content filter: in fast mode with its name and content name only, otherwise with the status, size and times
    // of its save file. Finally show the TRC message for the status and send the result (MessageEnumDone).

    TaskResult result = RESULT_UNKNOWN;
    int numEntries = 0;

    SendMessage(new MessageClearEntries(), NULL);



    CardStatus err = SelectDevice(mTitleInfo.GetTitleType());


    if (err == STATUS_NO_CARD)
        result = RESULT_CANCELLED;

    else if (err == STATUS_OK)
    {
        FileInfoEx fileInfo;
        memset(&fileInfo, 0, sizeof(fileInfo));

        ICardResult cr = XenonUtil::FindFirstEntry(XenonState(), mTitleInfo.GetTitleType(), fileInfo);

        while (cr == CR_FOUNDENTRY)
        {
            if (mContentFilter == NULL || (*mContentFilter)(fileInfo.xContentData.szFileName))
            {




                if (mFastEnum)
                {
                    // Fast: no file is opened, so no status, size or times.
                    DateTime noTime;
                    memset(&noTime, 0, sizeof(noTime));

                    EntryInfo entryInfo(fileInfo.xContentData.szFileName, EntryContentName(fileInfo.xContentData.szDisplayName), false, STATUS_OK, 0, 0, TimeInfo(noTime, noTime, noTime));

                    SendMessage(new MessageEntryFound(entryInfo), NULL);

                    ++numEntries;
                }
                else
                {
                    // Find the save file (mEntryName) in the content.

                    cr = XenonUtil::FindFirstFileA(XenonState(), mEntryName, mTitleInfo.GetTitleType(), fileInfo);

                    if (cr != CR_NOENTRY)
                    {

                        DateTime created = XenonUtil::FileTimeToDateTime(fileInfo.findData.ftCreationTime);
                        DateTime modified = XenonUtil::FileTimeToDateTime(fileInfo.findData.ftLastWriteTime);
                        DateTime accessed = XenonUtil::FileTimeToDateTime(fileInfo.findData.ftLastAccessTime);

                        TimeInfo timeInfo(created, modified, accessed);

                        unsigned int numBlocks = (unsigned int)(XenonUtil::UserSizeToFileSize(XenonState().activeCardData, fileInfo.findData.nFileSizeLow)
                            / XenonUtil::GetClusterSize(XenonState().activeCardData));


                        EntryInfo entryInfo(fileInfo.xContentData.szFileName, EntryContentName(fileInfo.xContentData.szDisplayName),
                                            fileInfo.isUserCreator, XenonUtil::CardResultToCardStatus(cr, XenonState()), numBlocks,
                                            fileInfo.findData.nFileSizeLow, timeInfo);

                        SendMessage(new MessageEntryFound(entryInfo), NULL);



                        ++numEntries;
                        cr = XenonUtil::FindNextFileA(XenonState(), fileInfo);

                        EA_ASSERT_MSG(CR_NOENTRY == cr, "XContent entry consists always one file. FindNext file should return CR_NOENTRY and close handle");
                        EA_ASSERT(fileInfo.fEnumHandle == INVALID_HANDLE_VALUE);
                    }
                }
            }
            cr = XenonUtil::FindNextEntry(fileInfo);
        }

        ICardResult closeResult = XenonUtil::CloseEnum(fileInfo);

        if (cr == CR_NOENTRY)
            cr = closeResult;
        err = XenonUtil::CardResultToCardStatus(cr, XenonState());

        // A failure on a device that is no longer there is reported as its removal.
        if (err != STATUS_OK)
        {
            if (XenonUtil::CardExists(XenonState().activeCardData) != CR_SUCCESS)
                err = STATUS_CARD_REMOVED;
        }
        else if (numEntries == 0)
        {
            err = STATUS_ENTRY_NOT_FOUND;
        }
    }

    if (result != RESULT_CANCELLED)
    {




        result = err != STATUS_OK ? RESULT_FAILED : RESULT_SUCCESS;
        DisplayTcrMessages(err);
    }
    SendMessage(new MessageEnumDone(result, err), NULL);
}
// 0x83A5FDE0
void EnumTask::DisplayTcrMessages(CardStatus &err)
{
    switch (err)
    {
        case STATUS_USER_NOT_SIGNED:
        {
            RealmcCore::Trc message_tcr(RealmcCore::kTrcNotSignedIn, RealmcCore::kTrcOptionOk);

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
        }
        break;

        // The device is missing, changed or gone.
        case STATUS_CARD_CHANGED:
        case STATUS_NO_CARD:
        case STATUS_CARD_REMOVED:
        {


            RealmcCore::Trc message_tcr(RealmcCore::kTrcLoadCardError, RealmcCore::kTrcOptionOk, GetCardName());

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
        }
        break;

        // Nothing to show: no error, or one the game reports itself.
        case STATUS_OK:
        case STATUS_CARD_ERROR:
        case STATUS_ENTRY_CORRUPTED:
        case STATUS_ENTRY_NOT_FOUND:
            break;




        default:
            // STATUS_INSUFFICIENT_SPACE cannot happen here.
            EA_FAIL_MSG("Shouldn't be here during load");
            break;
    }

}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of task_enum.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/task_enum.cpp (which holds the unit's
// source). Nothing to write here: the PDB attributes only compiler output to it, the scalar/vector
// deleting destructors of MessageEnumDone (0x83A5FA28), MessageEntryFound (0x83A5FB28),
// MessageClearEntries (0x83A5FC10) and EnumTask (0x83A5FD50).
