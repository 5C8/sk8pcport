// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::SetAutosaveTask: turns autosave on or off and reports the resulting state to the game.

#include "task_setautosave.h"

#include "message_setautosavedone.h"
#include "task_save_check.h"
#include "xenon_util.h"   // XenonMemcardState

namespace RealmcIface {

/**
  \brief A change of the autosave state to \p state; turning it on first checks that the files
         \p saveCheckData describes can be saved.
*/
// 0x83A5C268
SetAutosaveTask::SetAutosaveTask(RealmcCore::MessageQueue *messageQueue, RealmcCore::MemcardState *taskState, XenonMemcardState &xenonState, const GameInfo &gameInfo, AutosaveState state, const SaveCheckParams &saveCheckData)
    : XenonRunnableTask(messageQueue, taskState, xenonState), mGameInfo(gameInfo), mAutosaveState(state), mSaveCheckData(saveCheckData)
{
}
// 0x83A5C2C8
SetAutosaveTask::~SetAutosaveTask()
{
}

/**
  \brief Set the autosave state. Enabling it runs a save check of the autosave files (if any) and
         verifies the active device; autosave stays off when the check fails. Sends the game the
         result and the state now in effect (MessageSetAutosaveDone).
*/
// 0x83A5C310
void SetAutosaveTask::Execute()
{
    TaskResult result = RESULT_SUCCESS;
    CardStatus status = STATUS_OK;
    AutosaveState autosaveState = mAutosaveState;

    State().SetAutosaveState(mAutosaveState == AUTOSAVE_ENABLE);

    if (mAutosaveState == AUTOSAVE_ENABLE)
    {
        if (mSaveCheckData.GetNumFiles() > 0)
        {
            SaveCheckTask task(Queue(), &State(), XenonState(), mGameInfo, mSaveCheckData);
            task.InvokeSynchronously();
            result = task.GetSaveCheckResult();
            status = task.GetCardStatus();
        }

        // Files that do not exist yet are fine; any other error leaves autosave off.
        if (status == STATUS_OK || status == STATUS_ENTRY_NOT_FOUND)
            status = STATUS_OK;
        else
            autosaveState = AUTOSAVE_DISABLE;

        State().SetAutosaveState(autosaveState == AUTOSAVE_ENABLE);

        CardStatus cardStatus = VerifyActiveCard();
        if (cardStatus != STATUS_OK)
            status = cardStatus;
    }

    // The request failed when the state in effect is not the one asked for.
    AutosaveState newState = State().GetAutosaveState() ? AUTOSAVE_ENABLE : AUTOSAVE_DISABLE;
    if (mAutosaveState != newState)
        result = RESULT_FAILED;

    XenonState().autoSave = State().GetAutosaveState();

    RealmcCore::MessagePtr message(new MessageSetAutosaveDone(result, status, newState));
    SendMessage(message, NULL);
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of task_setautosave.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/task_setautosave.cpp (which holds the unit's
// source). Nothing to write here: the PDB attributes only compiler output to it, the scalar/vector
// deleting destructors of MessageSetAutosaveDone (0x83A5C208) and SetAutosaveTask (0x83A5C488).
