// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::BootupCheckTask: the bootup check, a save check followed by the automatic loads.

#include "task_bootupcheck.h"

#include "message_bootupdone.h"
#include "task_load.h"
#include "task_save_check.h"
#include "realmemcard_core/message_clear.h"
namespace RealmcIface {

/**
  \brief A bootup check of the save check and automatic loads \p parameters describes.
*/
// 0x83A5AB60
BootupCheckTask::BootupCheckTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, const BootupCheckParams &parameters)
    : XenonRunnableTask(messageQueue, taskState, xenonState), mGameInfo(gameInfo), mParams(parameters)
{
}
// 0x83A5ABB8
BootupCheckTask::~BootupCheckTask()
{
}
/**
  \brief Run the save check, then the automatic loads, each synchronously on this thread, and report the end.
*/
// 0x83A5ACE0
void BootupCheckTask::Execute()
{
    // The save check runs first; its messages go to the game as usual. The automatic loads follow
    // unless the check found no storage device and the player cancelled it.



    SaveCheckTask task(Queue(), &State(), XenonState(), mGameInfo, mParams.GetSaveCheckParams());

    task.InvokeSynchronously();





    if (task.GetCardStatus() != STATUS_NO_CARD || task.GetSaveCheckResult() != RESULT_CANCELLED)
    {
        // Each file is loaded as an autoload.

        for (int i = 0; i < mParams.GetNumFiles(); ++i)
        {


            LoadTask loadTask(Queue(), &State(), XenonState(), mGameInfo, mParams.GetLoadInfo(i), FLAG_AUTOLOAD, mParams.GetTitleInfo());

            loadTask.InvokeSynchronously();
        }

        // Take the last load message off the screen.
        RealmcCore::MessagePtr clearMessage(new RealmcCore::MessageClear());
        SendMessage(clearMessage, NULL);
    }
    // Report the end. (Own block: the binary reuses clearMessage's stack slot for this message.)
    {
        RealmcCore::MessagePtr doneMessage(new MessageBootupDone(BootupCheckResults()));
        SendMessage(doneMessage, NULL);
    }
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x83A5AC00: RealmcCore::MessageClear::MessageClear (compiler-generated)
// 0x83A5AC68: RealmcCore::MessageClear::~MessageClear (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of MessageBootupDone
// (0x83A5AAF0), BootupCheckTask (0x83A5AC70) and MessageClear (0x83A5AE78).
