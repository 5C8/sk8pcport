// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::SaveCheckTask: checks that the files of a save fit on the selected device, asking before
/// existing entries are overwritten, and reports each file's result and the space missing.

#include "task_save_check.h"

#include "message_savecheckdone.h"
#include "xenon_util.h"
#include "realmemcard/game_interface.h"
#include "realmemcard_core/file_header.h"
#include "realmemcard_core/locale.h"
#include "realmemcard_core/message_trc.h"

#include <string.h>

namespace RealmcIface {




// 0x83A5AFE0
SaveCheckTask::SaveCheckTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, const SaveCheckParams &saveCheckData)
    : XenonRunnableTask(messageQueue, taskState, xenonState), mGameInfo(gameInfo), mSaveCheckData(saveCheckData), mSaveCheckResult(RESULT_UNKNOWN), mCardStatus(STATUS_OK)
{
}
// 0x83A5B048
SaveCheckTask::~SaveCheckTask()
{
}

/** \brief Select the device, check each file to save against what the device has, report the results. */


// 0x83A5BCC8
void SaveCheckTask::Execute()
{
    // The game gets one SaveCheckInfo per file (its result, the status of the entry it replaces), the free
    // bytes of the device and the bytes missing for the save (0 when it fits).

    TaskResult result = RESULT_UNKNOWN;
    unsigned __int64 freeBytes = 0;
    unsigned int requiredBytes = 0;
    eastl::vector<SaveCheckInfo *, RealmcCore::allocator> saveCheckInfos;

    // The size of the whole save, for the device selector.

    XenonMemcardState::totalSizeToSave = GetTotalSaveSize();

    CardStatus err = SelectDevice(TITLE_DEFAULT);


    if (err == STATUS_NO_CARD)
        result = RESULT_CANCELLED;

    else if (err == STATUS_OK)
    {
        // The bytes the save adds to the device: each file's size less that of the entry it replaces.
        __int64 bytesNeeded = 0;
        for (int i = 0; i < mSaveCheckData.GetNumFiles(); ++i)
        {
            CardStatus status = STATUS_OK;
            unsigned int size = 0;

            TaskResult fileResult = CheckFileExists(mSaveCheckData.GetFilesToCheck()[i]->GetTitleInfo().GetTitleType(), mSaveCheckData.GetFilesToCheck()[i]->GetEntryName(), status, size);

            saveCheckInfos.push_back(new (RealmcCore::AllocateMem("SaveCheckInfo", sizeof(SaveCheckInfo)))
                                    SaveCheckInfo(fileResult, status, *mSaveCheckData.GetFilesToCheck()[i],
                                                  i, size));
            // A file the player chose not to overwrite is not saved.
            if (fileResult == RESULT_CANCELLED)
                continue;

            // Only an existing entry or none can take the file; any other status ends the check.

            if (status != STATUS_OK && status != STATUS_ENTRY_NOT_FOUND)
            {
                err = status;
                break;
            }






            bytesNeeded += XenonUtil::UserSizeToFileSize(XenonState().activeCardData, mSaveCheckData.GetFilesToCheck()[i]->GetUserHeaderBytes() + mSaveCheckData.GetFilesToCheck()[i]->GetUserBodyBytes() + sizeof(RealmcCore::FileHeader))
                         - XenonUtil::UserSizeToFileSize(XenonState().activeCardData, size);
        }

        freeBytes = XenonState().activeCardData.deviceData.ulDeviceFreeBytes;
        __int64 spaceLeft = freeBytes - bytesNeeded;
        requiredBytes = (unsigned int)(spaceLeft < 0 ? -spaceLeft : 0);
        result = RESULT_SUCCESS;

        if (err != STATUS_OK)
        {
            // A failure on a device that is no longer there is reported as its removal.
            if (XenonUtil::CardExists(XenonState().activeCardData) != CR_SUCCESS)
            {
                err = STATUS_CARD_REMOVED;
            }

        }
        // The save does not fit.
        else if (requiredBytes != 0)
        {
            err = STATUS_INSUFFICIENT_SPACE;
        }
    }






    if (err != STATUS_OK && result != RESULT_CANCELLED)
    {
        result = RESULT_FAILED;
    }

    mSaveCheckResult = result;
    mCardStatus = err;

    SendMessage(new MessageSaveCheckDone(result, err, saveCheckInfos, (unsigned int)freeBytes, requiredBytes), NULL);

    // The message holds its own copy of the list; the infos themselves are freed here.
    for (eastl::vector<SaveCheckInfo *, RealmcCore::allocator>::iterator it = saveCheckInfos.begin(); it != saveCheckInfos.end(); ++it)
    {
        if (*it != NULL) RealmcCore::FreeMemSize(*it, sizeof(SaveCheckInfo));
    }
}

// 0x83A5B5B8
TaskResult SaveCheckTask::CheckFileExists(TitleType titleType, const eastl::basic_string<char,RealmcCore::allocator> &entryName, CardStatus &err, unsigned int &size)
{
    TaskResult result = RESULT_UNKNOWN;
    FileInfo fileInfo;
    // Look the file up; when an entry exists (or is corrupt), ask the player whether to overwrite it. err
    // gets the entry's status, size the size of the existing entry (0 when there is none).
    size = 0;
    memset(&fileInfo, 0, sizeof(fileInfo));

    ICardResult cr = XenonUtil::GetEntrySize(XenonState(), titleType, entryName, &size, fileInfo);

    EA_ASSERT(CR_SUCCESS != cr);

    if (cr == CR_FOUNDENTRY || cr == CR_CORRUPTFILE)
    {
        int messageId = cr == CR_FOUNDENTRY ? RealmcCore::kTrcConfirmOverwrite : RealmcCore::kTrcConfirmOverwriteCorrupt;

        // Ask the player whether to overwrite the entry (by its display name) on the device. The second
        // option (kTrcOptionYes) overwrites it.


        RealmcCore::Trc trc_message(messageId, RealmcCore::Trc::PackMsgOptions(RealmcCore::kTrcOptionNo, RealmcCore::kTrcOptionYes, 0, 0), fileInfo.xContentData.szDisplayName, GetCardName());

        if (SendMessage(new RealmcCore::MessageTrc(trc_message, 0), NULL).GetValue() == RealmcCore::Response::OPTION2)
        {

            if (VerifyActiveCard() == STATUS_OK)
            {
                if (cr == CR_CORRUPTFILE)
                {
                    // A corrupt entry is deleted now; the space it frees counts for the save.
                    XenonUtil::Delete(XenonState(), entryName, L"", titleType);

                    cr = XenonUtil::UpdateDeviceInfo(XenonState());
                    result = cr != CR_SUCCESS ? RESULT_FAILED : RESULT_SUCCESS;






                }
                else
                {
                    result = RESULT_SUCCESS;
                    cr = CR_SUCCESS;
                }
            }
            else
            {
                result = RESULT_FAILED;  // A device that fails verification counts as gone.
                cr = CR_NOCARD;
            }
        }
        else
        {
            result = RESULT_CANCELLED;
        }
    }
    else if (cr == CR_NOENTRY)
    {
        result = RESULT_SUCCESS;  // No entry: the file will be created.
    }

    else
        result = RESULT_FAILED;


    EA_ASSERT(result != RESULT_UNKNOWN);

    err = XenonUtil::CardResultToCardStatus(cr, XenonState());

    return result;
}
// 0x83A5B090
unsigned __int64 SaveCheckTask::GetTotalSaveSize() const
{
    // The bytes the whole save takes on the device: the extra bytes plus each file with its header.
    unsigned __int64 totalSize = mSaveCheckData.GetExtraBytes();
    for (int i = 0; i < mSaveCheckData.GetNumFiles(); ++i)
    {



        const SaveReq *saveReq = mSaveCheckData.GetFilesToCheck()[i];


        totalSize += XenonUtil::UserSizeToFileSize(XenonState().activeCardData, saveReq->GetUserHeaderBytes() + saveReq->GetUserBodyBytes() + sizeof(RealmcCore::FileHeader));
    }

    return totalSize;
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of task_save_check.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/task_save_check.cpp (which holds the unit's
// source). Nothing to write here: the PDB attributes only compiler output to it, the scalar/vector
// deleting destructors of SaveCheckTask (0x83A5B238) and MessageSaveCheckDone (0x83A5BC00).
