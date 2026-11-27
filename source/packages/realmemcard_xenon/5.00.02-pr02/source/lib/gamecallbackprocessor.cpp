// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GameCallbackProcessor: hands the memory card tasks' messages to the game's IGameInterface.

#include "gamecallbackprocessor.h"

#include "message_bootupdone.h"
#include "message_card_removed.h"
#include "message_check_loadeddata.h"
#include "message_checkcarddone.h"
#include "message_clearentries.h"
#include "message_deletedone.h"
#include "message_entryfound.h"
#include "message_enumdone.h"
#include "message_load_ready.h"
#include "message_loaddone.h"
#include "message_save_ready.h"
#include "message_savecheckdone.h"
#include "message_savedone.h"
#include "message_setactivecarddone.h"
#include "message_setautosavedone.h"
#include "realmemcard_core/message_clear.h"
#include "realmemcard_core/message_trc.h"
#include "realmemcard_core/messagequeue.h"

namespace RealmcIface {

/// Id of the last TRC message shown to the game.
unsigned int gLastTcrMessageId;

/**
  \brief Turns the game's answer to a load or save chunk into the response the task waits for.
*/
// 0x83A58F70
static RealmcCore::Response::Value TaskStatusToResponseOption(TaskStatus status)
{
    // NONE: go on with the next chunk, OPTION1: cancel the task, OPTION2: the game is done.

    switch (status)
    {
        case TASK_CONTINUE:
            return RealmcCore::Response::NONE;

        case TASK_CANCEL:
            break;

        case TASK_DONE:
            return RealmcCore::Response::OPTION2;

        default:
            EA_FAIL_MSG("Invalid TaskStatus value");
    }
    return RealmcCore::Response::OPTION1;
}

/**
  \brief Sets up the processor for the game's callbacks \p igame and the response queue \p iQueue.
*/
// 0x83A596E0
GameCallbackProcessor::GameCallbackProcessor(IGameInterface *igame, RealmcCore::MessageQueue *iQueue)
    : mIGame(igame), mMessageQueue(iQueue), mDisplayedMessage(RealmcCore::MessagePtr::EMPTY_MESSAGE())
{
    EA_ASSERT(mIGame != NULL);
    EA_ASSERT(mMessageQueue != NULL);
}
// 0x83A59010
GameCallbackProcessor::~GameCallbackProcessor()
{
}
// 0x83A59060
void GameCallbackProcessor::ProcessMessage(const RealmcCore::Message *m)
{
    // Only the empty message has no more specific type.
    EA_ASSERT(RealmcCore::MessagePtr::EMPTY_MESSAGE() == m);
}
// 0x83A590E0
void GameCallbackProcessor::ProcessMessage(const RealmcCore::MessageString *m)
{
    // Every string message the game gets has its own type.
    EA_FAIL_MSG("none");
}
// 0x83A59140
void GameCallbackProcessor::ProcessMessage(const RealmcCore::Response *m)
{
    // The game's answer to the message on display (see the MessageTrc overload): post it to the
    // task waiting for that message and take the message off display.

    EA_ASSERT_MSG(mDisplayedMessage != RealmcCore::MessagePtr::EMPTY_MESSAGE(), "There must be nonempty message matching every response");

    mMessageQueue->PostResponse(mDisplayedMessage, m);


    mDisplayedMessage = RealmcCore::MessagePtr::EMPTY_MESSAGE();
}
// 0x83A59840
void GameCallbackProcessor::ProcessMessage(const RealmcCore::MessageTrc *m)
{
    EA_ASSERT_MSG(mDisplayedMessage == RealmcCore::MessagePtr::EMPTY_MESSAGE(), "Displayed message must be cleared before the next one is called");

    // The message stays on display until the game answers it (a Response, posted back to the task
    // that sent this message).

    gLastTcrMessageId = m->GetTrc().msgId;
    mDisplayedMessage = m;

    // The texts of the options; GetTrc().numOptions of them are used.
    const wchar_t *options[4] =
    {
        m->GetTrc().options[0].msg.c_str(), m->GetTrc().options[1].msg.c_str(),
        m->GetTrc().options[2].msg.c_str(), m->GetTrc().options[3].msg.c_str()
    };
    mIGame->ShowMessage(m->GetTrc().msg.c_str(), m->GetTrc().numOptions, options);

    if (m->GetTrc().numOptions == 0)
    {
        // A message without options needs no answer from the game: answer it at once with the empty
        // response, which reaches the Response overload.
        RealmcCore::ResponsePtr::EMPTY_RESPONSE().Apply(this);
    }
}

/**
  \brief Takes the message on display off the screen and releases the task waiting for it.
  \param m  The clear request.
*/
// 0x83A591F0
void GameCallbackProcessor::ProcessMessage(const RealmcCore::MessageClear *m)
{
    mIGame->ClearMessage();
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

// The task-done and entry messages below are passed on to the game; the empty response then
// releases the task waiting for the message in MessageQueue::SendMessage.

/**
  \brief Passes the bootup check results to the game.
  \param m  The bootup check task's results.
*/
// 0x83A59260
void GameCallbackProcessor::ProcessMessage(const MessageBootupDone *m)
{
    mIGame->BootupCheckDone(m->GetResults());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Passes the save check result and the per-save information to the game.
  \param m  The save check task's results.
*/
// 0x83A59950
void GameCallbackProcessor::ProcessMessage(const MessageSaveCheckDone *m)
{
    const eastl::vector<SaveCheckInfo *,RealmcCore::allocator> &saveInfos = m->GetSaveInfos();
    const SaveCheckInfo *const *saveInfoArray = saveInfos.empty() ? NULL : &saveInfos[0];

    mIGame->SaveCheckDone(m->GetResult(), m->GetErrorCode(), m->GetFreeBytes(), m->GetRequiredBytes(), saveInfoArray,
                          (int)saveInfos.size());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Passes the save result and the entry name to the game.
  \param m  The save task's result.
*/
// 0x83A599F8
void GameCallbackProcessor::ProcessMessage(const MessageSaveDone *m)
{
    mIGame->SaveDone(m->GetResult(), m->GetErrorCode(), m->GetString().c_str());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Passes the load result and the loaded entry's information to the game.
  \param m  The load task's result.
*/
// 0x83A592D8
void GameCallbackProcessor::ProcessMessage(const MessageLoadDone *m)
{
    mIGame->LoadDone(m->GetResult(), m->GetErrorCode(), m->GetLoadInfo());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Passes the delete result and the entry name to the game.
  \param m  The delete task's result.
*/
// 0x83A59A78
void GameCallbackProcessor::ProcessMessage(const MessageDeleteDone *m)
{
    mIGame->DeleteDone(m->GetResult(), m->GetErrorCode(), m->GetString().c_str());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Tells the game that the entry enumeration is finished.
  \param m  The enumeration task's result.
*/
// 0x83A59358
void GameCallbackProcessor::ProcessMessage(const MessageEnumDone *m)
{
    mIGame->FindEntriesDone(m->GetResult(), m->GetErrorCode());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Passes one entry the enumeration found to the game.
  \param m  The entry's information.
*/
// 0x83A593D0
void GameCallbackProcessor::ProcessMessage(const MessageEntryFound *m)
{
    mIGame->FoundEntry(m->GetEntryInfo());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Passes the card check result and the card's information to the game.
  \param m  The card check task's result.
*/
// 0x83A59448
void GameCallbackProcessor::ProcessMessage(const MessageCheckCardDone *m)
{
    mIGame->CardChecked(m->GetResult(), m->GetErrorCode(), m->GetCardInfo());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Passes the result of selecting the active card to the game.
  \param m  The set active card task's result.
*/
// 0x83A594C8
void GameCallbackProcessor::ProcessMessage(const MessageSetActiveCardDone *m)
{
    mIGame->SetActiveCardDone(m->GetResult(), m->GetErrorCode());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Lets the game validate loaded data and answers the load task with its verdict.
  \param m  The entry name and the loaded header and body.
*/
// 0x83A59BA0
void GameCallbackProcessor::ProcessMessage(const MessageCheckLoadedData *m)
{
    DataStatus dataStatus = mIGame->CheckLoadedData(m->GetEntryName().c_str(), m->HeaderData(), m->BodyData());

    // OPTION1 tells the load task that the data is corrupt. The explicit temporaries keep the
    // binary's order: the response is allocated before the MessagePtr is constructed.
    // (The binary computes the value with an extra `addi r11,r30,0` no form tried reproduces.)
    mMessageQueue->PostResponse(RealmcCore::MessagePtr(m),
        RealmcCore::ResponsePtr(new RealmcCore::Response(dataStatus == DATA_OK ? RealmcCore::Response::NONE
                                                                                 : RealmcCore::Response::OPTION1)));
}

/**
  \brief Hands one loaded chunk to the game and answers the load task with the game's TaskStatus.
  \param m  The entry name, the chunk and its data.
*/
// 0x83A59C88
void GameCallbackProcessor::ProcessMessage(const MessageLoadReady *m)
{
    // GetData is not const: the game gets the buffer to read the chunk from.
    TaskStatus taskStatus = mIGame->LoadReady(m->GetEntryName().c_str(), m->GetChunkNumber(), m->GetDataType(),
                                              m->GetBytesLeft(), const_cast<MessageLoadReady *>(m)->GetData());
    RealmcCore::Response::Value option = TaskStatusToResponseOption(taskStatus);
    mMessageQueue->PostResponse(RealmcCore::MessagePtr(m),
        RealmcCore::ResponsePtr(new RealmcCore::Response(option)));
}

/**
  \brief Asks the game for the data of one chunk to save and answers the save task with its TaskStatus.
  \param m  The entry name, the chunk and the buffer to fill.
*/
// 0x83A59D88
void GameCallbackProcessor::ProcessMessage(const MessageSaveReady *m)
{
    TaskStatus taskStatus = mIGame->SaveReady(m->GetEntryName().c_str(), m->GetChunkNumber(), m->GetDataType(),
                                              const_cast<MessageSaveReady *>(m)->GetData());
    RealmcCore::Response::Value option = TaskStatusToResponseOption(taskStatus);
    mMessageQueue->PostResponse(RealmcCore::MessagePtr(m),
        RealmcCore::ResponsePtr(new RealmcCore::Response(option)));
}

/**
  \brief Passes the autosave setting result and the new autosave state to the game.
  \param m  The set autosave task's result.
*/
// 0x83A59540
void GameCallbackProcessor::ProcessMessage(const MessageSetAutosaveDone *m)
{
    mIGame->SetAutosaveDone(m->GetResult(), m->GetErrorCode(), m->GetAutosaveState());
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Tells the game to drop the entries it was given.
  \param m  The clear entries request.
*/
// 0x83A595C0
void GameCallbackProcessor::ProcessMessage(const MessageClearEntries *m)
{
    mIGame->ClearEntries();
    mMessageQueue->PostResponse(m, RealmcCore::ResponsePtr::EMPTY_RESPONSE());
}

/**
  \brief Tells the game that the card was removed; nothing waits for an answer.
  \param m  The card removed notice.
*/
// 0x83A59630
void GameCallbackProcessor::ProcessMessage(const MessageCardRemoved *m)
{
    mIGame->CardRemoved();
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of gamecallbackprocessor.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/gamecallbackprocessor.cpp (which holds the
// unit's source). Nothing to write here: the PDB attributes only compiler output to it, the scalar
// deleting destructor of RealmcIface::GameCallbackProcessor (0x83A597D0).
