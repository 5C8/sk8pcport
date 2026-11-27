// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::XenonMessageFilter: the Xbox 360 rules for answering memory card messages without asking
/// the game (hidden messages, autosave, the bootup check's guidelines).

#include "xenon_message_filter.h"

#include "eaassert/eaassert.h"
#include "realmemcard_core/locale.h"   // kTrc* message ids
#include "realmemcard_core/message_trc.h"
#include "realmemcard_core/response.h"
#include "realmemcard/interface.h"   // MemcardTask, MessageIds, CardStatus

namespace RealmcIface {

/** \brief A filter of the given state's messages; no guidelines warning shown yet. */
// 0x83A59E88
XenonMessageFilter::XenonMessageFilter(RealmcCore::MemcardState *state)
    : RealmcCore::MessageFilter(state), mWarningMsgShown(false)
{
}
// 0x83A59ED8
XenonMessageFilter::~XenonMessageFilter()
{
}
// 0x83A59EE8
void XenonMessageFilter::Reset()
{
    mWarningMsgShown = false;
}

/**
  \brief Answer a request to clear a message for the game when it is not to wait for it: during the
         bootup check (its loads, and its own message until the guidelines warning was shown), and
         while saving or loading with the warning message hidden.
  \param m  The message (unused).
*/
// 0x83A5A078
void XenonMessageFilter::ProcessMessage(const RealmcCore::MessageClear * /*m*/)
{
    if (mState->GetMainTask() == TASK_BOOTUPCHECK)
    {
        if (mState->GetCurrentTask() == TASK_LOAD)
        {
            RealmcCore::ResponsePtr response(new RealmcCore::Response(RealmcCore::Response::OPTION1));
            mResponse = response;
        }
        else if (mState->GetCurrentTask() == TASK_BOOTUPCHECK && !mWarningMsgShown)
        {
            RealmcCore::ResponsePtr response(new RealmcCore::Response(RealmcCore::Response::OPTION1));
            mResponse = response;
        }
    }

    if (mState->GetMainTask() == TASK_SAVE && (mState->GetHiddenMessages() & ID_SAVE_WARNING) != 0)
    {
        RealmcCore::ResponsePtr response(new RealmcCore::Response(RealmcCore::Response::OPTION1));
        mResponse = response;
    }

    if (mState->GetMainTask() == TASK_LOAD && (mState->GetHiddenMessages() & ID_LOAD_WARNING) != 0)
    {
        RealmcCore::ResponsePtr response(new RealmcCore::Response(RealmcCore::Response::OPTION1));
        mResponse = response;
    }
}

/**
  \brief Answer a TRC message for the game when its message id is hidden: the game's hidden messages,
         the save confirmation under autosave and the guidelines' own hidden messages, less the forced
         ones. A hidden message is answered with the option it would most likely get.
  \param m  The message.
*/
// 0x83A5A248
void XenonMessageFilter::ProcessMessage(const RealmcCore::MessageTrc *m)
{
    RealmcCore::Response::Value option = RealmcCore::Response::NONE;
    unsigned int hiddenMessages = mState->GetHiddenMessages();
    unsigned int forcedMessages = mState->GetForcedMessages();

    // Autosave never asks before saving.
    if (mState->GetAutosaveState() == AUTOSAVE_ENABLE)
        hiddenMessages |= ID_SAVE_READY;

    hiddenMessages |= FilterGuidelinesMessage(m);
    if (forcedMessages != 0)
        hiddenMessages &= ~forcedMessages;

    bool show;

    switch (m->GetId())
    {
    case 13:    // the save confirmation (no kTrc name: no task sends it)
    case RealmcCore::kTrcConfirmOverwrite:
    case RealmcCore::kTrcConfirmOverwriteCorrupt:
        option = RealmcCore::Response::OPTION2;
        show = (hiddenMessages & ID_SAVE_READY) == 0;
        break;
    case RealmcCore::kTrcSaving:
        show = (hiddenMessages & ID_SAVE_WARNING) == 0;
        break;
    case RealmcCore::kTrcSaveFailed:
    case RealmcCore::kTrcSaveCardError:
        option = RealmcCore::Response::OPTION1;
        show = (hiddenMessages & ID_SAVE_FAILED) == 0;
        break;
    case RealmcCore::kTrcLoading:
        show = (hiddenMessages & ID_LOAD_WARNING) == 0;
        break;
    case RealmcCore::kTrcLoadFailed:
    case RealmcCore::kTrcLoadCardError:
        option = RealmcCore::Response::OPTION1;
        show = (hiddenMessages & ID_LOAD_FAILED) == 0;
        break;
    case RealmcCore::kTrcConfirmDelete:
        option = RealmcCore::Response::OPTION2;
        show = (hiddenMessages & ID_DELETE_READY) == 0;
        break;
    case RealmcCore::kTrcDeleting:
        show = (hiddenMessages & ID_DELETE_WARNING) == 0;
        break;
    case RealmcCore::kTrcDeleteFailed:
    case RealmcCore::kTrcCardError:
        option = RealmcCore::Response::OPTION1;
        show = (hiddenMessages & ID_DELETE_FAILED) == 0;
        break;
    default:
        show = true;
        break;
    }

    if (!show)

    {
        RealmcCore::ResponsePtr response(new RealmcCore::Response(option));
        mResponse = response;
    }
}

/**
  \brief The messages the guidelines hide in the current task. Only the bootup check hides any: a
         missing file's load failure, and its loading message after the first one (remembered in
         mWarningMsgShown).
  \param m  The TRC message.
  \return   The hidden message ids (MessageIds bits).
*/
// 0x83A59EF8
unsigned int XenonMessageFilter::FilterGuidelinesMessage(const RealmcCore::MessageTrc *m)
{
    unsigned int hiddenMessages = 0;

    switch (mState->GetMainTask())
    {
    case TASK_NONE:
    case TASK_CHECKCARD:
    case TASK_SAVECHECK:
    case TASK_SAVE:
    case TASK_LOAD:
    case TASK_DELETE:
    case TASK_FINDENTRIES:
    case TASK_SETAUTOSAVE:
    case TASK_SET_ACTIVE_CARD:
        break;

    case TASK_BOOTUPCHECK:
        if (m->GetCardStatus() == STATUS_ENTRY_NOT_FOUND)
            hiddenMessages = ID_LOAD_FAILED;

        if (!mWarningMsgShown && m->GetId() == RealmcCore::kTrcLoading)
            mWarningMsgShown = true;
        break;

    default:
#line 194
        EA_FAIL_MSG("TaskManager::FilterGuidelinesMessage Error! Unknown task!");
        break;
    }

    return hiddenMessages;
}

} // namespace RealmcIface

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of xenon_message_filter.cpp.obj, the unit of
// packages/realmemcard_xenon/5.00.02-pr02/source/lib/xenon_message_filter.cpp (which holds the
// unit's source). Nothing to write here: the PDB attributes only compiler output to it, the scalar
// deleting destructor of XenonMessageFilter (0x83A5A018).
