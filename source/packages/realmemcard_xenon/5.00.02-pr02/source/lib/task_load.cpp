// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::LoadTask: reads a save entry chunk by chunk into the game's buffers, verifies its signatures and
/// reports the result.

#include "task_load.h"

#include "message_check_loadeddata.h"
#include "message_load_ready.h"
#include "message_loaddone.h"
#include "xenon_util.h"
#include "eathread/eathread.h"
#include "realmemcard_core/file_header.h"
#include "realmemcard_core/locale.h"
#include "realmemcard_core/message_clear.h"
#include "realmemcard_core/message_trc.h"

#include <string.h>

namespace RealmcIface {

// 0x83A5C568
LoadTask::LoadTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, LoadEntryInfo &loadInfo, unsigned int loadFlags, const TitleInfo &titleInfo)
    : XenonRunnableTask(messageQueue, taskState, xenonState), mLoadInfo(loadInfo), mGameInfo(gameInfo), mLoadFlags(loadFlags), mTitleInfo(titleInfo)
{
}
// 0x83A5C5D8
LoadTask::~LoadTask()
{
}
// 0x83A5D310
void LoadTask::Execute()
{
    // Select the device, show the "loading" message, read and verify the entry, let the game check it, report.
    // The minimum time the "loading" message stays on screen, in milliseconds.
    enum { kMinLoadingMessageTime = 3000 };

    TaskResult result = RESULT_UNKNOWN;
    unsigned int fileSize = 0;

    CardStatus err = SelectDevice(mTitleInfo.GetTitleType());


    if (err == STATUS_NO_CARD)
        result = RESULT_CANCELLED;

    else if (err == STATUS_OK)
    {
        // Look the entry up: its size and its content data.

        FileInfo fileInfo;
        memset(&fileInfo, 0, sizeof(fileInfo));

        ICardResult cr = XenonUtil::GetEntrySize(XenonState(), mTitleInfo.GetTitleType(), mLoadInfo.GetEntryName(), &fileSize, fileInfo);

        EA_ASSERT(CR_SUCCESS != cr);

        // Only an entry that exists is loaded; any other result (no entry, corrupt, no device) goes straight
        // to the status.
        if (cr == CR_FOUNDENTRY)
        {
            // The "loading" message names the content by its own display name, if it has one. SendMessage
            // gives the time the message went up (it stays 0xFFFFFFFF when the message was not shown).


            if (fileInfo.xContentData.szDisplayName[0] != L'\0')
            {

                mLoadInfo.GetEntryContentName().SetTitle(fileInfo.xContentData.szDisplayName);
            }


            unsigned int loadWarningStarted = 0xFFFFFFFF;
            SendMessage(new RealmcCore::MessageTrc(RealmcCore::Trc(RealmcCore::kTrcLoading, 0, mLoadInfo.GetEntryContentName().GetTitle()), 0), &loadWarningStarted);

            cr = XenonUtil::OpenFile(XenonState(), mLoadInfo.GetEntryName(), mLoadInfo.GetEntryContentName().GetTitle(), FOM_READ | FOM_NO_PROFILE_TRANSFER, mTitleInfo.GetTitleType(), fileInfo);

            if (cr == CR_SUCCESS)
            {
                cr = ReadFileLayer2(fileInfo, fileSize, result);

                // The file is closed even after a failed read; the close result only counts when the read
                // succeeded.
                ICardResult closeResult = XenonUtil::CloseFile(XenonState(), fileInfo, DataBuffer(0, NULL));



                if (cr == CR_SUCCESS)
                    cr = closeResult;
            }


            if (loadWarningStarted != 0xFFFFFFFF)
            {
                // Keep the "loading" message up for at least kMinLoadingMessageTime.







                EA::Thread::ThreadTime now = EA::Thread::GetThreadTime();

                if (now < loadWarningStarted + kMinLoadingMessageTime)
                {
                    EA::Thread::ThreadSleep(loadWarningStarted + kMinLoadingMessageTime - now);
                }
            }



            SendMessage(new RealmcCore::MessageClear(), NULL);

            mLoadInfo.GetEntryContentName().SetTitle(fileInfo.xContentData.szDisplayName);

            if (cr == CR_SUCCESS)
            {
                RealmcCore::ResponsePtr resp = SendMessage(new MessageCheckLoadedData(mLoadInfo.GetEntryName(), mLoadInfo.GetHeaderBuffer(), mLoadInfo.GetBodyBuffer()), NULL);
                // The game checks the data it got; any answer other than NONE means it is corrupt.
                RealmcCore::Response::Value answer = resp.GetValue();
                cr = answer == RealmcCore::Response::NONE ? CR_SUCCESS : CR_CORRUPTFILE;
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
    SendMessage(new MessageLoadDone(result, err, mLoadInfo), NULL);
}
// 0x83A5CC28
ICardResult LoadTask::ReadFileLayer2(FileInfo &fileInfo, unsigned int fileSize, TaskResult &result)
{
    // Read the file header, then the user header and the user body chunk by chunk into the buffers the game
    // gives for each chunk (MessageLoadReady), keeping the signature of each part. The game cancels by
    // answering a chunk with anything but NONE.
    unsigned int bytesRead = 0;

    RealmcCore::FileHeader fileHeader;

    unsigned int headerBytesRead = 0;
    unsigned int bodyBytesRead = 0;

    result = RESULT_SUCCESS;
    ICardResult cr = XenonUtil::ReadFile(fileInfo.fhandle, &fileHeader, sizeof(fileHeader), &bytesRead);

    unsigned int totalBytesRead = bytesRead;

    if (cr != CR_SUCCESS)
        return cr;
    cr = VerifyFileHeader(fileHeader, fileSize);

    if (cr != CR_SUCCESS)
        return cr;

    DataType dataType = DATA_HEADER;
    int chunkNo = 0;
    unsigned int headerSignature = 0;
    unsigned int bodySignature = 0;

    unsigned int bytesLeft = fileHeader.mUserHeaderSize;


    DataBuffer data(mLoadInfo.GetHeaderBuffer());

    if (bytesLeft == 0)
    {
        // No user header: start with the body (in the header buffer, as the original does).
        dataType = DATA_BODY;
        bytesLeft = fileHeader.mUserBodySize;
        data = mLoadInfo.GetHeaderBuffer();
    }

    while (bytesLeft != 0 && result == RESULT_SUCCESS)
    {
        // No buffer left: ask the game for the next one.
        if (data.length == 0)
        {
            RealmcCore::ResponsePtr response = SendMessage(new MessageLoadReady(mLoadInfo.GetEntryName(), chunkNo, dataType, bytesLeft, data), NULL);

            if (response.GetValue() != RealmcCore::Response::NONE)
            {
                result = RESULT_CANCELLED;
            }
        }

        if (result == RESULT_SUCCESS && data.length != 0)
        {
            EA_ASSERT(data.buffer != NULL);
            EA_ASSERT_MSG((chunkNo == 0 && data.length >= 4)|| chunkNo > 0, "Because of signature calculation algorithm requirements the chunk size shouldn't be less than 4 bytes");



            cr = XenonUtil::ReadFile(fileInfo.fhandle, data.buffer, eastl::min_alt(data.length, bytesLeft), &bytesRead);

            if (cr != CR_SUCCESS)
                return cr;

            bytesLeft -= bytesRead;
            totalBytesRead += bytesRead;
            // Give the game back the chunk read and add it to the signature of its part.
            if (dataType == DATA_HEADER)
            {
                headerBytesRead += bytesRead;
                mLoadInfo.GetHeaderBuffer() = data;
                headerSignature = XenonRunnableTask::CalcChunkSignature(headerSignature, chunkNo, data);
            }
            else
            {
                bodyBytesRead += bytesRead;
                mLoadInfo.GetBodyBuffer() = data;
                bodySignature = XenonRunnableTask::CalcChunkSignature(bodySignature, chunkNo, data);
            }

            ++chunkNo;
        }

        data.length = 0;
        data.buffer = NULL;
        // The header is read: continue with the body.
        if (bytesLeft == 0 && dataType == DATA_HEADER)
        {
            dataType = DATA_BODY;
            chunkNo = 0;
            bytesLeft = fileHeader.mUserBodySize;

            data = mLoadInfo.GetBodyBuffer();
        }
    }

    if (result != RESULT_CANCELLED)
    {

        EA_ASSERT(sizeof(fileHeader) + headerBytesRead + bodyBytesRead == totalBytesRead);
        cr = VerifyDataIntegrity(fileHeader, headerBytesRead, bodyBytesRead, headerSignature, bodySignature);
    }
    else if (headerBytesRead == fileHeader.mUserHeaderSize)
    {
        // Cancelled after the whole user header: check only the header.
        cr = VerifyDataIntegrity(fileHeader, headerBytesRead, 0, headerSignature, 0);
    }

    return cr;
}
/** \brief CR_SUCCESS when the file header is of this format, matches the file size and its signature is right. */
// 0x83A5C5E8
ICardResult LoadTask::VerifyFileHeader(const RealmcCore::FileHeader &fileHeader, unsigned int fileSize) const
{
    // The signature covers the header up to the signature itself.
    if (fileHeader.mFileSize == fileSize && fileHeader.mFileHeaderVersion == 0x4D433032) // 'MC02'
    {

        unsigned int signature = XenonRunnableTask::CalcSignature(&fileHeader, sizeof(fileHeader) - sizeof(fileHeader.mFileHeaderSignature));

        if (memcmp(&fileHeader.mFileHeaderSignature, &signature, sizeof(signature)) == 0)
        {
            return CR_SUCCESS;
        }
    }
    return CR_CORRUPTFILE;
}
/** \brief CR_SUCCESS when the user header and body read match the file header's sizes and signatures (0: unchecked). */
// 0x83A5C680
ICardResult LoadTask::VerifyDataIntegrity(const RealmcCore::FileHeader &fileHeader, unsigned int userHeaderLen, unsigned int userBodyLen, unsigned int headerSignature, unsigned int bodySignature) const
{
    if (userHeaderLen != 0)
    {

        if (userHeaderLen != fileHeader.mUserHeaderSize)
        {
            return CR_CORRUPTFILE;
        }

        if (memcmp(&fileHeader.mUserHeaderSignature, &headerSignature,
                   sizeof(headerSignature)) != 0)
        {
            return CR_CORRUPTFILE;
        }
    }


    if (userBodyLen != 0)
    {
        if (userBodyLen != fileHeader.mUserBodySize)
        {
            return CR_CORRUPTFILE;
        }


        if (memcmp(&fileHeader.mUserBodySignature, &bodySignature,
                   sizeof(bodySignature)) != 0)
        {
            return CR_CORRUPTFILE;
        }
    }
    return CR_SUCCESS;
}

// 0x83A5D058
void LoadTask::DisplayTcrMessages(CardStatus &err)
{
    switch (err)
    {
        case STATUS_USER_NOT_SIGNED:
        {
            RealmcCore::Trc message_tcr(RealmcCore::kTrcNotSignedIn, RealmcCore::kTrcOptionOk);

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
            break;
        }

        // The device is missing, changed or gone, or there is no such entry.
        case STATUS_ENTRY_NOT_FOUND:
        case STATUS_CARD_CHANGED:
        case STATUS_NO_CARD:
        case STATUS_CARD_REMOVED:
        {


            RealmcCore::Trc message_tcr(RealmcCore::kTrcLoadCardError, RealmcCore::kTrcOptionOk, GetCardName());

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
            break;
        }

        // The entry could not be read or is corrupt.
        case STATUS_CARD_ERROR:
        case STATUS_ENTRY_CORRUPTED:
        {


            RealmcCore::Trc message_tcr(RealmcCore::kTrcLoadFailed, RealmcCore::kTrcOptionOk, mLoadInfo.GetEntryContentName().GetTitle());

            SendMessage(new RealmcCore::MessageTrc(message_tcr, err), NULL);
            break;
        }

        case STATUS_OK:
            break;


        default:
            // STATUS_INSUFFICIENT_SPACE cannot happen here.
            EA_FAIL_MSG("Shouldn't be here during load");
            break;
    }

}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of task_load.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/task_load.cpp (which holds the unit's
// source). Nothing to write here: the PDB attributes only compiler output to it, the scalar/vector
// deleting destructors of LoadTask (0x83A5C758), MessageLoadReady (0x83A5C8C8),
// MessageCheckLoadedData (0x83A5CA58) and MessageLoadDone (0x83A5CBC8).
