// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::SaveTask: writes a save entry (file header, user header and body, at once or chunk by chunk from
/// the game), checking first that it may replace an existing entry and that it fits, and reports the result.

#include "task_save.h"

#include "message_save_ready.h"
#include "message_savedone.h"
#include "xenon_util.h"
#include "eathread/eathread.h"
#include "realmemcard_core/file_header.h"
#include "realmemcard_core/locale.h"
#include "realmemcard_core/message_clear.h"
#include "realmemcard_core/message_string.h"
#include "realmemcard_core/message_trc.h"

#include <string.h>
#include <xtl.h>

namespace RealmcIface {

// mTotalDataSize when the data is all in the header and body buffers (not passed chunk by chunk).
const unsigned int SaveTask::TOTAL_DATA_SIZE_INVALID = 0xffffffffu;









// 0x83A5DCE8
SaveTask::SaveTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, const eastl::basic_string<char,RealmcCore::allocator> &entryName, const DataBuffer &header, const DataBuffer &body, const SaveInfo &saveInfo, const TitleInfo &titleInfo, unsigned int totalDataSize)
    : XenonRunnableTask(messageQueue, taskState, xenonState), mGameInfo(gameInfo), mEntryName(entryName), mHeaderBuffer(header), mBodyBuffer(body), mSaveInfo(saveInfo), mTitleInfo(titleInfo), mTotalDataSize(totalDataSize)
{
}
// 0x83A5DAD8
SaveTask::~SaveTask()
{
}

/** \brief Select the device, check the entry and the space, show the "saving" message, write the file, report. */


// 0x83A5EB00
void SaveTask::Execute()
{
    // The minimum time the "saving" message stays on screen, in milliseconds.
    enum { kMinSavingMessageTime = 3000 };

    TaskResult result = RESULT_UNKNOWN;
    unsigned int existingSize = 0;

    CardStatus err = SelectDevice(mTitleInfo.GetTitleType());


    if (err == STATUS_NO_CARD)
        result = RESULT_CANCELLED;

    else if (err == STATUS_OK)
    {
        // Check the entry the file replaces and the free space. VerifyFreeSpace gives RESULT_RETRY when the
        // player picked another device: check again on that one.
        do
        {

            existingSize = 0;
            result = CheckFileExists(err, existingSize);

            if (result == RESULT_SUCCESS)
            {
                result = VerifyFreeSpace(err, existingSize);
            }
        }
        while (result == RESULT_RETRY);



        if (result == RESULT_SUCCESS)
        {
            // Show the "saving" message. SendMessage gives the time it went up (it stays 0xFFFFFFFF when the
            // message was not shown), so that it can stay up for kMinSavingMessageTime.
            FileInfo fileInfo;

            unsigned int shownTime = 0xFFFFFFFF;
            SendMessage(new RealmcCore::MessageTrc(RealmcCore::Trc(RealmcCore::kTrcSaving, 0, mSaveInfo.GetEntryContentName().GetTitle()), err), &shownTime);

            ICardResult cr = XenonUtil::OpenFile(XenonState(), mEntryName, mSaveInfo.GetEntryContentName().GetTitle(), FOM_READ_WRITE | FOM_CREATE | FOM_NO_PROFILE_TRANSFER, mTitleInfo.GetTitleType(), fileInfo);

            if (cr == CR_SUCCESS)
            {
                // Until the file is closed with its own icon the content shows the corrupt icon, so a save
                // that does not finish shows as corrupt.





                XenonUtil::SetThumbnail(XenonState(), fileInfo, mGameInfo.GetCorruptIcon());


                // With a total data size the game hands the data over chunk by chunk.
                if (mTotalDataSize == TOTAL_DATA_SIZE_INVALID)
                {
                    cr = SaveDataRegular(fileInfo);
                }
                else
                {
                    cr = SaveDataChunked(fileInfo);
                }


                // The file gets its static icon only when it was written completely.


                DataBuffer icon = cr == CR_SUCCESS ? mSaveInfo.GetStaticIconData() : DataBuffer(0, NULL);

                ICardResult closeResult = XenonUtil::CloseFile(XenonState(), fileInfo, icon);
                if (cr == CR_SUCCESS)
                {
                    cr = closeResult;
                }
            }





            if (shownTime != 0xFFFFFFFF)
            {
                // Keep the "saving" message up for at least kMinSavingMessageTime.









                EA::Thread::ThreadTime now = EA::Thread::GetThreadTime();

                if (now < shownTime + kMinSavingMessageTime)
                {
                    EA::Thread::ThreadSleep(shownTime + kMinSavingMessageTime - now);
                }
            }


            SendMessage(new RealmcCore::MessageClear(), NULL);

            err = XenonUtil::CardResultToCardStatus(cr, XenonState());
        }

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

    SendMessage(new MessageSaveDone(result, err, mEntryName), NULL);
}

// 0x83A5D998
void SaveTask::ComputeFileHeader(RealmcCore::FileHeader &fileHeader)
{
    // The header gives the sizes and signatures of the user header and body, and its own signature over the
    // rest of it.



    fileHeader.Init(mHeaderBuffer.length, mBodyBuffer.length, mHeaderBuffer.length + mBodyBuffer.length + sizeof(fileHeader), XenonRunnableTask::CalcSignature(mHeaderBuffer), XenonRunnableTask::CalcSignature(mBodyBuffer));

    fileHeader.mFileHeaderSignature = XenonRunnableTask::CalcSignature(&fileHeader, sizeof(fileHeader) - sizeof(fileHeader.mFileHeaderSignature));
}

/** \brief Look the entry up and, when one exists (or is corrupt), ask the player whether to overwrite it. */
// 0x83A5E530
TaskResult SaveTask::CheckFileExists(CardStatus &err, unsigned int &size)
{
    TaskResult result = RESULT_UNKNOWN;
    FileInfo fileInfo;
    // err gets the entry's status, size the size of the existing entry (0 when there is none).

    size = 0;
    memset(&fileInfo, 0, sizeof(fileInfo));

    ICardResult cr = XenonUtil::GetEntrySize(XenonState(), mTitleInfo.GetTitleType(), mEntryName, &size, fileInfo);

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
                    XenonUtil::Delete(XenonState(), mEntryName, L"", mTitleInfo.GetTitleType());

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
// 0x83A5DE00
TaskResult SaveTask::VerifyFreeSpace(CardStatus &err, unsigned int savedSize)
{
    // When the file does not fit (it replaces savedSize bytes), the player may pick another device
    // (RESULT_RETRY, STATUS_CARD_CHANGED) or give up the save (RESULT_CANCELLED, STATUS_INSUFFICIENT_SPACE).

    TaskResult result = RESULT_SUCCESS;
    unsigned int dataSize = mTotalDataSize;
    if (mTotalDataSize == TOTAL_DATA_SIZE_INVALID)
    {

        dataSize = mHeaderBuffer.length + mBodyBuffer.length;
    }

    // The bytes the save adds to the device.




    __int64 neededBytes = XenonUtil::UserSizeToFileSize(XenonState().activeCardData, dataSize + sizeof(RealmcCore::FileHeader))
                        - XenonUtil::UserSizeToFileSize(XenonState().activeCardData, savedSize);

    if ((__int64)(XenonState().activeCardData.deviceData.ulDeviceFreeBytes - neededBytes) < 0)
    {
        // Not enough space: offer another device (option 1) or going on without saving (option 2).


        RealmcCore::Trc trc_nospace(RealmcCore::kTrcNotEnoughSpace, RealmcCore::Trc::PackMsgOptions(RealmcCore::kTrcOptionSelectDevice, RealmcCore::kTrcOptionDontSave, 0, 0), GetCardName());

        if (SendMessage(new RealmcCore::MessageTrc(trc_nospace, STATUS_INSUFFICIENT_SPACE), NULL).GetValue() == RealmcCore::Response::OPTION1)
        {
            // Forget the device and show the device selector, whatever the default flags say.
            XenonState().activeCardData = CardData::Empty();


            bool deviceAttemptSelected = XenonState().deviceAttemptSelected;
            XenonState().deviceAttemptSelected = false;

            unsigned long contentFlags = XenonState().dwContentFlags;
            XenonState().dwContentFlags = DEVICE_SELECTOR_FORCE_SHOW_UI;


            err = SelectDevice(mTitleInfo.GetTitleType());


            XenonState().deviceAttemptSelected = deviceAttemptSelected;
            XenonState().dwContentFlags = contentFlags;

            if (err == STATUS_OK || err == STATUS_CARD_CHANGED)
            {
                // A device was selected: the save starts over on it.
                err = STATUS_CARD_CHANGED;
                result = RESULT_RETRY;
            }
            else
            {
                result = RESULT_FAILED;
            }
        }
        else
        {
            err = STATUS_INSUFFICIENT_SPACE;
            result = RESULT_CANCELLED;
        }
    }
    return result;
}





// 0x83A5DA18
ICardResult SaveTask::SaveDataRegular(FileInfo &fileInfo)
{
    // Write the file header, then the user header and body, each in one piece.
    enum { kNumBuffers = 3 };

    unsigned int bytesWritten = 0;
    RealmcCore::FileHeader fileHeader;
    DataBuffer buffers[kNumBuffers] = { DataBuffer(sizeof(fileHeader), (char *)&fileHeader), mHeaderBuffer, mBodyBuffer };
    ICardResult cr = CR_SUCCESS;


    ComputeFileHeader(fileHeader);



    for (int i = 0; i < kNumBuffers && cr == CR_SUCCESS; ++i)
    {
        cr = XenonUtil::WriteFile(fileInfo.fhandle, buffers[i].buffer, buffers[i].length, &bytesWritten);
    }


    return cr;
}



// 0x83A5DFF8
ICardResult SaveTask::SaveDataChunked(FileInfo &fileInfo)
{
    // The game hands the data over chunk by chunk (MessageSaveReady fills data), the user header first, then
    // the body; it answers TASK_DONE after the last chunk of a part and TASK_CANCEL to give up. A blank file
    // header is written first and overwritten at the end, when the sizes and signatures are known.

    unsigned int bytesWritten = 0;
    unsigned int userHeaderLength = 0;
    unsigned int userBodyLength = 0;




    RealmcCore::FileHeader fileHeader;
    ICardResult cr = XenonUtil::WriteFile(fileInfo.fhandle, &fileHeader, sizeof(fileHeader), &bytesWritten);

    unsigned int headerSignature = 0;
    unsigned int bodySignature = 0;
    DataType dataType = DATA_HEADER;
    unsigned int chunkNo = 0;
    TaskStatus status = TASK_CONTINUE;


    unsigned int totalBytesWritten = bytesWritten;

    while (status == TASK_CONTINUE && cr == CR_SUCCESS)
    {

        DataBuffer data(0, NULL);
        RealmcCore::ResponsePtr response = SendMessage(new MessageSaveReady(mEntryName, chunkNo, dataType, data), NULL);

        status = ResponseToTaskStatus(response);

        if (status != TASK_CANCEL && data.length != 0)
        {
            EA_ASSERT(data.buffer != NULL);
            EA_ASSERT_MSG((chunkNo == 0 && data.length >= 4)|| chunkNo > 0, "Because of the signature calculation algorithm requirements the chunk size shouldn't be less than 4 bytes");

            cr = XenonUtil::WriteFile(fileInfo.fhandle, data.buffer, data.length, &bytesWritten);

            totalBytesWritten += bytesWritten;

            if (dataType == DATA_HEADER)
            {
                userHeaderLength += bytesWritten;
                headerSignature = XenonRunnableTask::CalcChunkSignature(headerSignature, chunkNo, data);
            }
            else if (dataType == DATA_BODY)
            {
                userBodyLength += bytesWritten;
                bodySignature = XenonRunnableTask::CalcChunkSignature(bodySignature, chunkNo, data);
            }

            ++chunkNo;
        }
        else if (status == TASK_CANCEL)
        {
            cr = CR_ERROR;
        }

        // The header is done: continue with the body.
        if (status == TASK_DONE && dataType == DATA_HEADER)
        {

            status = TASK_CONTINUE;
            dataType = DATA_BODY;
            chunkNo = 0;
        }
    }


    if (cr == CR_SUCCESS)
    {
        EA_ASSERT(totalBytesWritten == sizeof(fileHeader) + userHeaderLength + userBodyLength);




        EA_ASSERT(mTotalDataSize == userHeaderLength + userBodyLength);

        DWORD filePosition = SetFilePointer(fileInfo.fhandle, 0, NULL, FILE_BEGIN);

        if (filePosition == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR)
        {
            return CR_ERROR;
        }

        // Overwrite the blank header with the real one.
        fileHeader.Init(userHeaderLength, userBodyLength, totalBytesWritten, headerSignature, bodySignature);
        fileHeader.mFileHeaderSignature = XenonRunnableTask::CalcSignature(&fileHeader, sizeof(fileHeader) - sizeof(fileHeader.mFileHeaderSignature));

        return XenonUtil::WriteFile(fileInfo.fhandle, &fileHeader, sizeof(fileHeader), &bytesWritten);
    }



    return cr;
}
// 0x83A5E848
void SaveTask::DisplayTcrMessages(CardStatus &err)
{
    switch (err)
    {
        case STATUS_USER_NOT_SIGNED:
        {
            RealmcCore::Trc message_tcr(RealmcCore::kTrcNotSignedIn, RealmcCore::kTrcOptionDontSave);

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
        }
        break;

        // The device is missing, changed or gone, or the entry is not there.
        case STATUS_ENTRY_NOT_FOUND:
        case STATUS_CARD_CHANGED:
        case STATUS_NO_CARD:
        case STATUS_CARD_REMOVED:
        {


            RealmcCore::Trc message_tcr(RealmcCore::kTrcSaveCardError, RealmcCore::kTrcOptionDontSave, GetCardName());

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
        }
        break;

        // The entry could not be written.
        case STATUS_CARD_ERROR:
        case STATUS_ENTRY_CORRUPTED:
        {


            RealmcCore::Trc message_tcr(RealmcCore::kTrcSaveFailed, RealmcCore::kTrcOptionOk, mSaveInfo.GetEntryContentName().GetTitle());

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
        }
        break;

        case STATUS_OK:
            break;



        default:
            EA_FAIL_MSG("Shouldn't be here during save. There is a check to ensure correct device with enough space was selected");
            break;
    }


}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of task_save.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/task_save.cpp (which holds the unit's
// source). Nothing to write here: the PDB attributes only compiler output to it, the scalar/vector
// deleting destructors of MessageSaveDone (0x83A5D928), MessageSaveReady (0x83A5DC58) and SaveTask
// (0x83A5DD70).
