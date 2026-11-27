// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::LogBookBackend: back-end module of the log book (challenge log, stats, magazine coverage,
/// past missions).

#ifndef BE_MAP_BE_LOGBOOK_H
#define BE_MAP_BE_LOGBOOK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be.h"
#include "be/be_online.h"
#include "challenge/challengestatus.h"

struct cImportedChallengeWrapper;

namespace Sk8 {
namespace BE {
const int kMaxStatsData = 100; ///< Size of the log book's stats list.
/// Back-end module of the log book menus: the challenge log (completed challenges by id), the stats list,
/// the SBM and Thrasher magazine coverages and the past missions of a challenge type, each with the entry
/// the menu is showing.
class LogBookBackend : public IBackEndModule
{
public:
    /// Challenge log entry as stored: challenge id and whether it was completed.
    struct sChallengeData
    {
        unsigned __int64 mChallengeId;
        bool mbIsCompleted;

        // 0x838E6AA8
        void Default()
        {
            mChallengeId = 0;
            mbIsCompleted = false;
        }
    };

    /// Challenge log entry as GetChallengeLogEntryDetail returns it (name and type looked up by id).
    struct sChallengeLogEntry
    {
        unsigned __int64 mChallengeId;
        eastl::basic_string<char,eastl::allocator> mChallengeName;
        Sk8::Challenge::eChallengeTypes mChallengeType;
        bool mbIsCompleted;
    };

    /// One line of the stats list: title, value and unit string id.
    struct sStatsData
    {
        int mId;
        eastl::basic_string<char,eastl::allocator> mTitle;
        float mValue;
        eastl::basic_string<char,eastl::allocator> mUnit;

        // 0x838E6AC8
        void Default()
        {
            mId = -1;
            mTitle = "Unknown stats";
            mValue = -1.0f;
            mUnit = "ID_COMMON_METER";
        }
    };

    /// One magazine coverage (SBM or Thrasher): title, description and number of pages.
    struct sCoverageData
    {
        int mId;
        eastl::basic_string<char,eastl::allocator> mTitle;
        eastl::basic_string<char,eastl::allocator> mDescription;
        int mNumPages;
    };

    static const int kMaxThrasherCoverages = 7;
    static const int kMaxSkaterCoverages = 7;
private:
    Sk8::Challenge::eChallengeTypes mPastMissionType;
    eastl::vector<cImportedChallengeWrapper *,eastl::allocator> mPastMissionList;
    int mCompletedMissionStartIndex;
    eLogBookChapters mCurrentChapter;
    LogBookBackend::sChallengeData mChallengeLogEntryList[100];
    int mNumChallengeLogEntries;
    int mCurrentChallengLogEntry;
    LogBookBackend::sStatsData mStatsDataList[100];
    int mCurrentStatsDataIndex;
    int mNumStatsData;
    eastl::vector<LogBookBackend::sCoverageData,eastl::allocator> mSBMCoverages;
    eastl::vector<LogBookBackend::sCoverageData,eastl::allocator> mThrasherCoverages;
    int mCurrentSBMCoverageIndex;
    int mCurrentThrasherCoverageIndex;
    LogBookBackend::sChallengeLogEntry mRetChallengeLogEntry;

public:
    // 0x838E5658
    LogBookBackend()
        : IBackEndModule(BE_MODULE_LOGBOOK)
    {
    }

    // 0x838E5768
    virtual ~LogBookBackend()
    {
    }

    virtual void Init();

    virtual void Purge();

    void ReloadChallangeData();

    void ReloadStatsData();

    void ReloadCoverageData();

    eLogBookChapters GetCurrentChapter();

    void SetCurrentChapter(eLogBookChapters chapter);

    int AddChallengeLogEntry(unsigned __int64 id, bool isCompleted);

    void SetCurrentChallengLogEntryIndex(int index);

    int GetCurrentChallengeLogEntryIndex();

    int GetNumChallengeLogEntries();

    const LogBookBackend::sChallengeLogEntry *GetChallengeLogEntryDetail(int index);

    int AddStatsData(eastl::basic_string<char,eastl::allocator> dataTitle, float dataValue, eastl::basic_string<char,eastl::allocator> dataUnit);

    void SetCurrentStatsDataIndex(int index);

    int GetCurrentStatsDataIndex();

    int GetNumStatsData();

    const LogBookBackend::sStatsData *GetStatsData(int index);

    int AddCoverage(eCoverageTypes type, int id, eastl::basic_string<char,eastl::allocator> title, eastl::basic_string<char,eastl::allocator> desc, int pages);

    void SetCurrentCoverageIndex(eCoverageTypes type, int index);

    int GetCurrentCoverageIndex(eCoverageTypes type);

    int GetNumCoverages(eCoverageTypes type);

    const LogBookBackend::sCoverageData *GetCoverageData(eCoverageTypes type, int index);

    int GetPastMissionCount(Sk8::Challenge::eChallengeTypes missionType);

    const char *GetMissionTitle(Sk8::Challenge::eChallengeTypes missionType, int index);

    bool GetMissionStatus(Sk8::Challenge::eChallengeTypes missionType, int index);

    eastl::basic_string<char,eastl::allocator> GetMissionBestScore(Sk8::Challenge::eChallengeTypes missionType, int index);

    unsigned __int64 GetMissionChallengeId(Sk8::Challenge::eChallengeTypes missionType, int index);

    // 0x838F0670
    Sk8::Challenge::eChallengeTypes GetMissionType() const
    {
        return mPastMissionType;
    }

    MissionPathType GetMissionPath(Sk8::Challenge::eChallengeTypes missionType, int index);

    eCoverageStatus GetCoverageStatus();

private:
    void RefreshPastMissionList(Sk8::Challenge::eChallengeTypes missionType);
};

} // namespace BE
} // namespace Sk8

#endif // BE_MAP_BE_LOGBOOK_H
