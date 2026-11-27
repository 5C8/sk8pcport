// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementLevelSequence: the public interface of an achievement level sequence.
///
/// Recreated (files1): the PDB names it in the file lists of 6 modules
/// (BB_runtime.PlasmaSDK_achievementmanager.cpp.7kvpjimi+UHG3zJjMNtAgQ.obj, be_lib.obj, ...); no line record
/// of the binary comes from it. plasma50: AchievementLevelSequence moved here from the generator's
/// achievementmanager unit header (by name, as AchievementAward lives in achievementaward.h; its destructor
/// is in source/achievementmanager/achievementlevel.cpp).

#ifndef PLASMASDK_ACHIEVEMENTMANAGER_ACHIEVEMENTLEVEL_H
#define PLASMASDK_ACHIEVEMENTMANAGER_ACHIEVEMENTLEVEL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class FeslDateRange;
class LevelHistoryList;
class Owner;

/// A sequence of achievement levels of an owner: current level, level and sequence attributes,
/// promotion and demotion, and the level history.
class AchievementLevelSequence
{
public:
    virtual ~AchievementLevelSequence();

    virtual const char *GetId() const = 0;

    virtual int GetLevelCount() const = 0;

    virtual int GetCurrentLevel() = 0;

    virtual const Owner *GetOwner() const = 0;

    virtual bool GetCurrentLevelAttributeValue(const char *, char *, unsigned int) = 0;

    virtual bool GetLevelAttributeValueAtIndex(int, const char *, char *, unsigned int) const = 0;

    virtual bool GetSequenceAttributeValue(const char *, char *, unsigned int) const = 0;

    virtual void Evaluate() = 0;

    virtual void Promote() = 0;

    virtual void Demote() = 0;

    virtual void LookUpHistory(FeslDateRange *) = 0;

    virtual LevelHistoryList *GetHistoryList() = 0;

    virtual void DropHistoryList() = 0;
};

} // namespace Fesl

#endif // PLASMASDK_ACHIEVEMENTMANAGER_ACHIEVEMENTLEVEL_H
