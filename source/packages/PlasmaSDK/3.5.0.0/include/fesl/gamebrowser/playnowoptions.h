// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowOptions: the matchmaking options of a game browser Play Now request.

#ifndef FESL_GAMEBROWSER_PLAYNOWOPTIONS_H
#define FESL_GAMEBROWSER_PLAYNOWOPTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "playnowoptionspreference.h"

namespace Fesl {

class PlayNowFilter;
class PlayNowThresholdPairList;

/// Options of a Play Now request (GameBrowser::StartPlayNow): session type, player pool size, timeout
/// and thresholds, filters (game attributes that must match), string and integer preferences (weighted
/// fit scores), host setup timeout and debug settings; read from and written to the options text
/// format (ReadFromString/WriteToString). Created and destroyed through Create/Destroy.
class PlayNowOptions
{
public:
    /// What the Play Now request asks the server for.
    enum SessionType
    {
        SESSION_TYPE_FIND_SERVER = 0,
        SESSION_TYPE_ASSIGN_HOST = 1,
        SESSION_TYPE_RESET_SERVER = 2,
        SESSION_TYPE_LIST_SERVERS = 3,
    };

    /// How much matchmaking debug output the server produces.
    enum DebugThreshold
    {
        DEBUG_THRESHOLD_OFF = 0,
        DEBUG_THRESHOLD_HIGH = 1,
        DEBUG_THRESHOLD_MED = 2,
        DEBUG_THRESHOLD_LOW = 3,
    };

    static const unsigned int NO_POOL_TIMEOUT = 0x7FFFFFFF;
    static const unsigned int CURRENT_VERSION = 1;

    static PlayNowOptions *Create(const char *buffer, unsigned int bufSize);

    static PlayNowOptions *Create(PlayNowOptions::SessionType sessionType, const char *gameProtocolVersion, unsigned int playNowOptionsVersion);

    static void Destroy(PlayNowOptions *options);

    virtual bool ReadFromString(const char *buffer, const unsigned int bufferSize) = 0;

    virtual bool WriteToString(char *buffer, const unsigned int bufferSize) = 0;

    virtual unsigned int GetWriteToStringBufferSize() = 0;

    virtual unsigned int GetVersion() const = 0;

    virtual void SetVersion(unsigned int version) = 0;

    virtual void SetPoolMaxPlayers(unsigned int count) = 0;

    virtual unsigned int GetPoolMaxPlayers() const = 0;

    virtual void SetPoolPlayerTimeout(unsigned int seconds) = 0;

    virtual unsigned int GetPoolPlayerTimeout() const = 0;

    virtual void AddPoolPlayerCountThreshold(unsigned int seconds, unsigned int playerCount) = 0;

    virtual PlayNowThresholdPairList *GetPoolPlayerCountThresholdList() = 0;

    virtual void AddPoolPlayerFitThreshold(unsigned int secs, unsigned int minPlayerFitThreshold) = 0;

    virtual PlayNowThresholdPairList *GetPoolPlayerFitThresholdList() = 0;

    virtual PlayNowFilter *AddFilter(const char *name, const char **possibleValues, const unsigned int numPossibleValues, const char *matchingGameAttrib) = 0;

    virtual PlayNowFilter *GetFilter(const char *name) const = 0;

    virtual void RemoveFilter(const char *name) = 0;

    virtual void ClearFilters() = 0;

    virtual void ResetFilterIterator() = 0;

    virtual PlayNowFilter *GetNextFilter() = 0;

    virtual PlayNowStringPreference *AddStringPreference(const char *name, unsigned int weight, const char **labels, unsigned int labelCount, const float *fitTable, unsigned int fitTableCount, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option, PlayNowStringPreference::VotingMethod votingMethod) = 0;

    virtual PlayNowStringPreference *GetStringPreference(const char *name) const = 0;

    virtual void RemoveStringPreference(const char *name) = 0;

    virtual void ClearStringPreferences() = 0;

    virtual void ResetStringPreferenceIterator() = 0;

    virtual PlayNowStringPreference *GetNextStringPreference() = 0;

    virtual PlayNowIntegerPreference *AddIntegerPreference(const char *name, unsigned int weight, unsigned int scale, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option) = 0;

    virtual PlayNowIntegerPreference *GetIntegerPreference(const char *name) const = 0;

    virtual void RemoveIntegerPreference(const char *name) = 0;

    virtual void ClearIntegerPreferences() = 0;

    virtual void ResetIntegerPreferenceIterator() = 0;

    virtual PlayNowIntegerPreference *GetNextIntegerPreference() = 0;

    virtual void SetSessionType(PlayNowOptions::SessionType sessionType) = 0;

    virtual PlayNowOptions::SessionType GetSessionType() const = 0;

    virtual void SetGameProtocolVersion(const char *version) = 0;

    virtual const char *GetGameProtocolVersion() const = 0;

    virtual void SetHostSetupTimeout(unsigned int seconds) = 0;

    virtual unsigned int GetHostSetupTimeout() const = 0;

    virtual void SetCountServersAvailableForReset(bool returnAvailableServerCount) = 0;

    virtual bool GetCountServersAvailableForReset() const = 0;

    virtual void SetListServersMaxCount(unsigned int max) = 0;

    virtual unsigned int GetListServersMaxCount() const = 0;

    virtual float GetMaxFitScore() = 0;

    virtual float GetPercentMatch(float fitScore) = 0;

    virtual bool Validate() = 0;

    virtual void SetDebugThreshold(PlayNowOptions::DebugThreshold debugThreshold) = 0;

    virtual PlayNowOptions::DebugThreshold GetDebugThreshold() const = 0;

    virtual void SetDebugHostAssignOverride(__int64 hostId) = 0;

    virtual __int64 GetDebugHostAssignOverride() const = 0;

protected:
    // 0x832CA378
    PlayNowOptions()
    {
    }

    // 0x832CA408
    virtual ~PlayNowOptions()
    {
    }

    // Declared only (the PDB records a protected, user-declared copy assignment; not in the binary).
    PlayNowOptions &operator=(const PlayNowOptions &that);
};

} // namespace Fesl

#endif // FESL_GAMEBROWSER_PLAYNOWOPTIONS_H
