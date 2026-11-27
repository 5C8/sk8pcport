// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::LogBookCmdTranslator: Apt command translator of the log book overlay: its chapters (SBM and Thrasher
/// coverage, records, challenge log, flashback), the items of each chapter and the coverage photos.

#include "logbookcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/scrapbook/bestate_logbook.h"
#include "be/map/be_logbook.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

enum
{
    kCoveragesPerType = 7   ///< Magazine covers of each kind (SBM, Thrasher) the player can earn.
};

AptNativeFunction *LogBookCmdTranslator::psMethod_GetChapterCount;
AptNativeFunction *LogBookCmdTranslator::psMethod_GetChapterItemCount;
AptNativeFunction *LogBookCmdTranslator::psMethod_GetCurrentChapter;
AptNativeFunction *LogBookCmdTranslator::psMethod_SetCurrentChapter;
AptNativeFunction *LogBookCmdTranslator::psMethod_GetCurrentItemIndex;
AptNativeFunction *LogBookCmdTranslator::psMethod_SetCurrentItemIndex;
AptNativeFunction *LogBookCmdTranslator::psMethod_GetChapterItemByIndex;
AptNativeFunction *LogBookCmdTranslator::psMethod_GetCoverageProgress;
AptNativeFunction *LogBookCmdTranslator::psMethod_LoadCoveragePhoto;
AptNativeFunction *LogBookCmdTranslator::psMethod_SetAllowInput;

// 0x837EC018
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void LogBookCmdTranslator::Initialize()
{





    APT_REGISTER_METHOD(GetChapterCount);
    APT_REGISTER_METHOD(GetChapterItemCount);
    APT_REGISTER_METHOD(GetCurrentChapter);
    APT_REGISTER_METHOD(SetCurrentChapter);
    APT_REGISTER_METHOD(GetCurrentItemIndex);
    APT_REGISTER_METHOD(SetCurrentItemIndex);
    APT_REGISTER_METHOD(GetChapterItemByIndex);
    APT_REGISTER_METHOD(GetCoverageProgress);
    APT_REGISTER_METHOD(LoadCoveragePhoto);
    APT_REGISTER_METHOD(SetAllowInput);
}

// 0x837EC240
/**
  \brief The number of log book chapters.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *LogBookCmdTranslator::sMethod_GetChapterCount(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(Sk8::BE::eLogBookChapters_MAX - 1);  // eLogBookChapters_None is not a chapter
}

// 0x837EC270
/**
  \brief The number of items in a chapter (covers, stats, challenge log entries; the flashback chapter has one).
  \param pThis    Unused.
  \param nParams  One: the chapter (eLogBookChapters, parameter 0).
  \return         The count as an integer; undefined for an unknown chapter.
*/
AptValue *LogBookCmdTranslator::sMethod_GetChapterItemCount(AptValue *pThis, int nParams)
{

    Sk8::BE::eLogBookChapters chapterID = static_cast<Sk8::BE::eLogBookChapters>(GetIntParam(0));
    Sk8::BE::LogBookBackend *pLbbe = static_cast<Sk8::BE::LogBookBackend *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_LOGBOOK));
    int numitems = -1;

    switch (chapterID)
    {
        // Unreachable: a break before the first case label (an unknown chapter leaves numitems at -1); the binary keeps it.

        break;
    case Sk8::BE::eLogBookChapters_Coverage_SBM:
        numitems = pLbbe->GetNumCoverages(Sk8::BE::eCoverageTypes_SBM);
        break;
    case Sk8::BE::eLogBookChapters_Coverage_Thrasher:
        numitems = pLbbe->GetNumCoverages(Sk8::BE::eCoverageTypes_Thrasher);
        break;
    case Sk8::BE::eLogBookChapters_Records:
        numitems = pLbbe->GetNumStatsData();
        break;
    case Sk8::BE::eLogBookChapters_ChallengeLog:
        numitems = pLbbe->GetNumChallengeLogEntries();
        break;
    case Sk8::BE::eLogBookChapters_Flashback:
        numitems = 1;
        break;
    }

    AptValue *retval = NULL;
    if (numitems >= 0)
    {
        retval = AptValueFactory::CreateInteger(numitems);
    }
    else
    {
        retval = AptValueFactory::CreateUndefined();
    }

    return retval;
}

// 0x837EC388
/**
  \brief The chapter the log book shows.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The chapter (eLogBookChapters) as an integer.
*/
AptValue *LogBookCmdTranslator::sMethod_GetCurrentChapter(AptValue *pThis, int nParams)
{
    Sk8::BE::LogBookBackend *pLbbe = static_cast<Sk8::BE::LogBookBackend *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_LOGBOOK));
    return AptValueFactory::CreateInteger(pLbbe->GetCurrentChapter());
}

// 0x837EC3C8
/**
  \brief Turns the log book to a chapter.
  \param pThis    Unused.
  \param nParams  One: the chapter (eLogBookChapters, parameter 0).
  \return         Undefined.
*/
AptValue *LogBookCmdTranslator::sMethod_SetCurrentChapter(AptValue *pThis, int nParams)
{
    Sk8::BE::LogBookBackend *pLbbe = static_cast<Sk8::BE::LogBookBackend *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_LOGBOOK));

    int id = GetIntParam(0);

    if (pLbbe->GetCurrentChapter() != id)
    {
        pLbbe->SetCurrentChapter(static_cast<Sk8::BE::eLogBookChapters>(id));
    }

    return AptValueFactory::CreateUndefined();
}

// 0x837EC428
/**
  \brief The item selected in a chapter.
  \param pThis    Unused.
  \param nParams  One: the chapter (eLogBookChapters, parameter 0).
  \return         The item index as an integer; -1 for the flashback chapter or an unknown one.
*/
AptValue *LogBookCmdTranslator::sMethod_GetCurrentItemIndex(AptValue *pThis, int nParams)
{
    Sk8::BE::LogBookBackend *pLbbe = static_cast<Sk8::BE::LogBookBackend *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_LOGBOOK));
    Sk8::BE::eLogBookChapters chapter = static_cast<Sk8::BE::eLogBookChapters>(GetIntParam(0));
    int index = -1;

    switch (chapter)
    {

    case Sk8::BE::eLogBookChapters_Coverage_SBM:
        index = pLbbe->GetCurrentCoverageIndex(Sk8::BE::eCoverageTypes_SBM);
        break;
    case Sk8::BE::eLogBookChapters_Coverage_Thrasher:
        index = pLbbe->GetCurrentCoverageIndex(Sk8::BE::eCoverageTypes_Thrasher);
        break;
    case Sk8::BE::eLogBookChapters_Records:
        index = pLbbe->GetCurrentStatsDataIndex();
        break;
    case Sk8::BE::eLogBookChapters_ChallengeLog:
        index = pLbbe->GetCurrentChallengeLogEntryIndex();
        break;
    case Sk8::BE::eLogBookChapters_Flashback:
        index = -1;
        break;
    }




    return AptValueFactory::CreateInteger(index);
}

// 0x837EC518
/**
  \brief Selects an item in a chapter.
  \param pThis    Unused.
  \param nParams  Two: the chapter (eLogBookChapters, parameter 0) and the item index (parameter 1).
  \return         Undefined.
*/
AptValue *LogBookCmdTranslator::sMethod_SetCurrentItemIndex(AptValue *pThis, int nParams)
{

    Sk8::BE::LogBookBackend *pLbbe = static_cast<Sk8::BE::LogBookBackend *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_LOGBOOK));
    Sk8::BE::eLogBookChapters chapter = static_cast<Sk8::BE::eLogBookChapters>(GetIntParam(0));
    int index = GetIntParam(1);

    switch (chapter)
    {

    case Sk8::BE::eLogBookChapters_Coverage_SBM:
        pLbbe->SetCurrentCoverageIndex(Sk8::BE::eCoverageTypes_SBM, index);
        break;
    case Sk8::BE::eLogBookChapters_Coverage_Thrasher:
        pLbbe->SetCurrentCoverageIndex(Sk8::BE::eCoverageTypes_Thrasher, index);
        break;
    case Sk8::BE::eLogBookChapters_Records:
        pLbbe->SetCurrentStatsDataIndex(index);
        break;
    case Sk8::BE::eLogBookChapters_ChallengeLog:
        pLbbe->SetCurrentChallengLogEntryIndex(index);
        break;
    }






    return AptValueFactory::CreateUndefined();
}

// 0x837EC5F8
/**
  \brief The details of one item of a chapter: a cover (id, title, description, pages), a stat (id, title, value, unit) or a challenge log entry.
  \param pThis    Unused.
  \param nParams  Two: the chapter (eLogBookChapters, parameter 0) and the item index (parameter 1).
  \return         An object with the details; undefined when there is no such item.
*/
AptValue *LogBookCmdTranslator::sMethod_GetChapterItemByIndex(AptValue *pThis, int nParams)
{
    Sk8::BE::LogBookBackend *pLbbe = static_cast<Sk8::BE::LogBookBackend *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_LOGBOOK));
    Sk8::BE::eLogBookChapters chapter = static_cast<Sk8::BE::eLogBookChapters>(GetIntParam(0));
    int index = GetIntParam(1);

    AptValue *pRetVal = NULL;

    switch (chapter)
    {
    case Sk8::BE::eLogBookChapters_Coverage_SBM:
        {
            const Sk8::BE::LogBookBackend::sCoverageData *entry = pLbbe->GetCoverageData(Sk8::BE::eCoverageTypes_SBM, index);
            if (entry != NULL)
            {
                pRetVal = AptExtObject::CreateNewAptObject(4);
                AddReturnParam(pRetVal, "id", entry->mId);
                AddReturnParam(pRetVal, "title", entry->mTitle.c_str());
                AddReturnParam(pRetVal, "description", entry->mDescription.c_str());
                AddReturnParam(pRetVal, "numPages", entry->mNumPages);
            }
        }
        break;
    case Sk8::BE::eLogBookChapters_Coverage_Thrasher:
        {
            const Sk8::BE::LogBookBackend::sCoverageData *entry = pLbbe->GetCoverageData(Sk8::BE::eCoverageTypes_Thrasher, index);
            if (entry != NULL)
            {
                pRetVal = AptExtObject::CreateNewAptObject(4);
                AddReturnParam(pRetVal, "id", entry->mId);
                AddReturnParam(pRetVal, "title", entry->mTitle.c_str());
                AddReturnParam(pRetVal, "description", entry->mDescription.c_str());
                AddReturnParam(pRetVal, "numPages", entry->mNumPages);
            }
        }
        break;

    case Sk8::BE::eLogBookChapters_Records:
        {
            const Sk8::BE::LogBookBackend::sStatsData *entry = pLbbe->GetStatsData(index);
            pRetVal = AptExtObject::CreateNewAptObject(4);
            AddReturnParam(pRetVal, "id", entry->mId);
            AddReturnParam(pRetVal, "title", entry->mTitle.c_str());
            AddReturnParam(pRetVal, "value", entry->mValue);
            AddReturnParam(pRetVal, "unit", entry->mUnit.c_str());
        }
        break;

    case Sk8::BE::eLogBookChapters_ChallengeLog:
        {
            const Sk8::BE::LogBookBackend::sChallengeLogEntry *entry = pLbbe->GetChallengeLogEntryDetail(index);
            pRetVal = AptExtObject::CreateNewAptObject(4);
            AddReturnParam(pRetVal, "challengeId", static_cast<int>(entry->mChallengeId));
            AddReturnParam(pRetVal, "challengeName", entry->mChallengeName.c_str());
            AddReturnParam(pRetVal, "challengeStatus", entry->mbIsCompleted);
            AddReturnParam(pRetVal, "challengeType", Sk8::Challenge::gChallengeTemplate[entry->mChallengeType].mTitle);
        }
        break;
    }






    if (pRetVal != NULL)
        return pRetVal;
    return AptValueFactory::CreateUndefined();
}

// 0x837EC918
/**
  \brief How much of one kind of coverage the player has earned.
  \param pThis    Unused.
  \param nParams  One: the coverage type (eCoverageTypes, parameter 0).
  \return         The percentage as a float.
*/
#line 354
AptValue *LogBookCmdTranslator::sMethod_GetCoverageProgress(AptValue *pThis, int nParams)
{
    Sk8::BE::LogBookBackend *pLbbe = static_cast<Sk8::BE::LogBookBackend *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_LOGBOOK));
    Sk8::BE::eCoverageTypes type = static_cast<Sk8::BE::eCoverageTypes>(GetIntParam(0));
    XCORE_ASSERT(type >= 0 && type < Sk8::BE::eCoverageTypes_MAX);

    float progress = pLbbe->GetNumCoverages(type) / static_cast<float>(kCoveragesPerType) * 100.0f;

    return AptValueFactory::CreateFloat(progress);
}

// 0x837EC9D8
/**
  \brief Shows a coverage photo (a Skater or Thrasher magazine cover).
  \param pThis    Unused.
  \param nParams  Two: the magazine (eLogBookCoverageState, parameter 0) and the cover index (parameter 1).
  \return         Undefined.
*/
AptValue *LogBookCmdTranslator::sMethod_LoadCoveragePhoto(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_LogBook *logbook = static_cast<Sk8::BackEndState_LogBook *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_LogBookFront));
    Sk8::BackEndState_LogBook::eLogBookCoverageState path = static_cast<Sk8::BackEndState_LogBook::eLogBookCoverageState>(GetIntParam(0));
    int coverageIndex = GetIntParam(1);

    logbook->LoadCoveragePhoto(path, coverageIndex);

    return AptValueFactory::CreateUndefined();
}

// 0x837ECA38
/**
  \brief Lets the log book state take controller input or not.
  \param pThis    Unused.
  \param nParams  One: whether input is allowed (parameter 0).
  \return         Undefined.
*/
AptValue *LogBookCmdTranslator::sMethod_SetAllowInput(AptValue *pThis, int nParams)
{
    bool flag = GetBoolParam(0);
    Sk8::BackEndState_LogBook *logbook = static_cast<Sk8::BackEndState_LogBook *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_LogBookFront));
    logbook->SetAllowInput(flag);
    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
