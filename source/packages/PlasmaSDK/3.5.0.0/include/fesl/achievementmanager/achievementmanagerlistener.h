// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementManagerListener, the achievement manager's callback interface, and the error maps of its
/// batch results.

#ifndef FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTMANAGERLISTENER_H
#define FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTMANAGERLISTENER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class AchievementAward;
class AchievementAwardGroup;
class AchievementAwardList;
class AchievementLevelSequence;
class AchievementLevelSequenceList;

/// The per-sequence error codes of a batch promotion or demotion (OnPromoteInSequenceComplete,
/// OnDemoteInSequenceComplete); implemented by SequenceErrorMapImpl.
class SequenceErrorMap
{
public:
    // 0x832F4350
    virtual ~SequenceErrorMap()
    {
    }

    virtual int GetErrorCode(AchievementLevelSequence *sequence) const = 0;

    virtual int GetCount() const = 0;
};

/// The per-award error codes of a batch grant or removal (OnAwardsGranted, OnAwardsRemoved); implemented by
/// AwardErrorMapImpl.
class AwardErrorMap
{
public:
    // 0x832F3FA8
    virtual ~AwardErrorMap()
    {
    }

    virtual int GetErrorCode(AchievementAward *award) const = 0;

    virtual int GetCount() const = 0;
};

/// The callbacks of the achievement manager: the results of its promotions, demotions, grants, removals and
/// history lookups, each with its error code (implemented by the game, Sk8::Net::DefAchievementManagerListener).
class AchievementManagerListener
{
public:
    // 0x82CBDF30
    virtual ~AchievementManagerListener()
    {
    }

    virtual void OnPromote(AchievementLevelSequence *seq, int err) = 0;

    virtual void OnDemote(AchievementLevelSequence *seq, int err) = 0;

    virtual void OnLookUpSequenceHistoryComplete(AchievementLevelSequence *seq, int err) = 0;

    virtual void OnLookUpAwardHistoryComplete(AchievementAward *award, int err) = 0;

    virtual void OnGrant(AchievementAward *award, int err) = 0;

    virtual void OnRemove(AchievementAward *award, int err) = 0;

    virtual void OnLookUpAwardGroupHistoryComplete(AchievementAwardGroup *group, int err) = 0;

    virtual void OnLookUpAwardsComplete(int err) = 0;

    virtual void OnLookUpSequencesComplete(int err) = 0;

    virtual void OnAwardsGranted(AchievementAwardList *awardsGranted, int err, AwardErrorMap *map) = 0;

    virtual void OnAwardsRemoved(AchievementAwardList *awardsRemoved, int err, AwardErrorMap *map) = 0;

    virtual void OnPromoteInSequenceComplete(AchievementLevelSequenceList *seqList, int err, SequenceErrorMap *map) = 0;

    virtual void OnDemoteInSequenceComplete(AchievementLevelSequenceList *seqList, int err, SequenceErrorMap *map) = 0;
};

} // namespace Fesl

#endif // FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTMANAGERLISTENER_H
