// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_LogBook: back-end state of the scrapbook log book screens.

#ifndef BE_BESTATES_SCRAPBOOK_BESTATE_LOGBOOK_H
#define BE_BESTATES_SCRAPBOOK_BESTATE_LOGBOOK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"
#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state of the log book (opens eSk8FEScreenState_Logbook_Front at the table of contents and
/// keeps the log book back end's coverage status): SetLogBookState/GotoPreviousLogBookState move between
/// its pages, LoadCoveragePhoto shows a Skater or Thrasher magazine cover.
class BackEndState_LogBook : public BackEndState
{
public:
    /// Log book page shown.
    enum eLogBookState
    {
        eLogBookState_TableOfContents = 0,
        eLogBookState_CoverageMenu = 1,
        eLogBookState_RecordsMenu = 2,
        eLogBookState_EventsMenu = 3,
        eLogBookState_Coverage = 4,
        eLogBookState_Statistics = 5,
        eLogBookState_PersonalBests = 6,
        eLogBookState_Milestones = 7,
        eLogBookState_Events = 8,
        eLogBookState_InjuryLog = 9,
        eLogBookState_Unknown = 10,
    };

    /// Magazine whose coverage the log book shows.
    enum eLogBookCoverageState
    {
        eLogBookCoverageState_Skater = 0,
        eLogBookCoverageState_Thrasher = 1,
    };

private:
    int mSelectedEventIndex;
    BackEndState_LogBook::eLogBookState mLogBookState;
    BackEndState_LogBook::eLogBookCoverageState mLogBookCoverageState;
    BE::eCoverageStatus mCoverageStatus;
    bool mActionDone;

public:
    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnOutroDone();

    virtual void OnLoaded();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    virtual bool OnMenuGetItemEnabled(int menuId, int index);

    void SetSelectedPastEventIndex(int index);

    void LoadCoveragePhoto(BackEndState_LogBook::eLogBookCoverageState path, int coverageIndex);

    void SetAllowInput(bool flag)
    {
        mbAllowInput = flag;
    }

private:
    void SetLogBookState(BackEndState_LogBook::eLogBookState logbookstate);

    void GotoPreviousLogBookState();

    static void ConfirmChallengeCallback(int popupid, int index, void *pObject);
};

} // namespace Sk8

#endif // BE_BESTATES_SCRAPBOOK_BESTATE_LOGBOOK_H
