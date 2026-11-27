// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowOptionsImpl: the Play Now options implementation.

#ifndef FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "playnowoptionsruleimpl.h"
#include "playnowoptionsthresholdimpl.h"
#include "eastl/vector_map.h"
#include "fesl/gamebrowser/playnowoptions.h"
#include "fesl/internal/gamebrowser/playnowoptionsfilterimpl.h"
#include "fesl/internal/gamebrowser/playnowoptionspreferenceimpl.h"
#include "fesl/internal/heapstore.h"

namespace Fesl {

class PlayNowFilter;
class PlayNowFilterImpl;
class PlayNowIntegerPreferenceImpl;
class PlayNowStringPreferenceImpl;
class PlayNowThresholdPairList;

/// The options of a Play Now request: session type, host setup timeout, the player pool settings and
/// thresholds, the game protocol version (mFilterVersion), the filters and the string and integer
/// preferences (owned, keyed by name, each with the iterator of its GetNext* function), the server list
/// settings and the debug settings. Reads and writes itself as options text (PlayNowOptionsSerializer).
class PlayNowOptionsImpl : public PlayNowOptions, public HeapStore
{
    typedef plasma_eastl::vector_map<char const *,PlayNowFilterImpl *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<char const *,PlayNowFilterImpl *>,plasma_eastl::allocator> > FilterContainer;
    typedef plasma_eastl::vector_map<char const *,PlayNowStringPreferenceImpl *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<char const *,PlayNowStringPreferenceImpl *>,plasma_eastl::allocator> > StringPrefContainer;
    typedef plasma_eastl::vector_map<char const *,PlayNowIntegerPreferenceImpl *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<char const *,PlayNowIntegerPreferenceImpl *>,plasma_eastl::allocator> > IntPrefContainer;
protected:
    PlayNowOptions::SessionType mSessionType;
    PlayNowOptions::DebugThreshold mDebugThreshold;
    unsigned int mHostSetupTimeout;
    unsigned int mVersion;
    unsigned int mPoolMaxPlayers;
    unsigned int mPoolTimeout;
    PlayNowThresholdPairListImpl mPoolTargetPlayersThresholdList;
    PlayNowThresholdPairListImpl mPoolPlayerFitThresholdList;
    plasma_eastl::fixed_string<char,128,1> mFilterVersion;
    plasma_eastl::vector_map<char const *,PlayNowFilterImpl *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<char const *,PlayNowFilterImpl *>,plasma_eastl::allocator> > mFilters;
    const plasma_eastl::pair<char const *,PlayNowFilterImpl *> *mFilterIterator;
    plasma_eastl::vector_map<char const *,PlayNowStringPreferenceImpl *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<char const *,PlayNowStringPreferenceImpl *>,plasma_eastl::allocator> > mStringPrefs;
    const plasma_eastl::pair<char const *,PlayNowStringPreferenceImpl *> *mStringPrefIterator;
    plasma_eastl::vector_map<char const *,PlayNowIntegerPreferenceImpl *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<char const *,PlayNowIntegerPreferenceImpl *>,plasma_eastl::allocator> > mIntPrefs;
    plasma_eastl::pair<char const *,PlayNowIntegerPreferenceImpl *> *mIntPrefIterator;
    unsigned int mMaxServersToList;
    bool mReturnAvailableServerCount;
    __int64 mDebugHostOverrideId;

public:
    PlayNowOptionsImpl(PlayNowOptions::SessionType sessionType, const char *gameProtocolVersion, unsigned int playNowOptionsVersion);

    virtual ~PlayNowOptionsImpl();

    virtual bool ReadFromString(const char *buffer, const unsigned int bufferSize);

    virtual bool WriteToString(char *buffer, const unsigned int bufferSize);

    virtual unsigned int GetWriteToStringBufferSize();

    // 0x832CA628
    virtual unsigned int GetVersion() const
    {
        return mVersion;
    }

    virtual void SetVersion(unsigned int version);

    // 0x832CA658
    virtual void SetSessionType(PlayNowOptions::SessionType sessionType)
    {
        mSessionType = sessionType;
    }

    // 0x832CA688
    virtual PlayNowOptions::SessionType GetSessionType() const
    {
        return mSessionType;
    }

    // 0x832CA6B8
    virtual void SetHostSetupTimeout(unsigned int seconds)
    {
        mHostSetupTimeout = seconds;
    }

    // 0x832CA6E8
    virtual unsigned int GetHostSetupTimeout() const
    {
        return mHostSetupTimeout;
    }

    // 0x832CA718
    virtual void SetCountServersAvailableForReset(bool returnAvailableServerCount)
    {
        mReturnAvailableServerCount = returnAvailableServerCount;
    }

    // 0x832CA748
    virtual bool GetCountServersAvailableForReset() const
    {
        return mReturnAvailableServerCount;
    }

    // 0x832CA778
    virtual void SetListServersMaxCount(unsigned int max)
    {
        mMaxServersToList = max;
    }

    // 0x832CA7A8
    virtual unsigned int GetListServersMaxCount() const
    {
        return mMaxServersToList;
    }

    // 0x832CA7D8
    virtual void SetPoolMaxPlayers(unsigned int count)
    {
        mPoolMaxPlayers = count;
    }

    // 0x832CA808
    virtual unsigned int GetPoolMaxPlayers() const
    {
        return mPoolMaxPlayers;
    }

    // 0x832CA838
    virtual void SetPoolPlayerTimeout(unsigned int seconds)
    {
        mPoolTimeout = seconds;
    }

    // 0x832CA868
    virtual unsigned int GetPoolPlayerTimeout() const
    {
        return mPoolTimeout;
    }

    virtual void AddPoolPlayerCountThreshold(unsigned int seconds, unsigned int playerCount);

    // 0x832CA898
    virtual PlayNowThresholdPairList *GetPoolPlayerCountThresholdList()
    {
        return &mPoolTargetPlayersThresholdList;
    }

    // 0x832CA8C8
    virtual void AddPoolPlayerFitThreshold(unsigned int secs, unsigned int minPlayerFitThreshold)
    {
        mPoolPlayerFitThresholdList.Add(secs, minPlayerFitThreshold);
    }

    // 0x832CA918
    virtual PlayNowThresholdPairList *GetPoolPlayerFitThresholdList()
    {
        return &mPoolPlayerFitThresholdList;
    }

    virtual PlayNowFilter *AddFilter(const char *name, const char *possibleValues[], const unsigned int numPossibleValues, const char *matchingGameAttrib);

    virtual PlayNowFilter *GetFilter(const char *name) const;

    virtual void RemoveFilter(const char *name);

    virtual void ClearFilters();

    // 0x832CA948
    virtual void ResetFilterIterator()
    {
        mFilterIterator = mFilters.begin();
    }

    // 0x832CA980
    virtual PlayNowFilter *GetNextFilter()
    {
        if (mFilterIterator == mFilters.end())
            return NULL;

        PlayNowFilterImpl *filter = mFilterIterator->second;
        ++mFilterIterator;
        return filter;
    }

    virtual PlayNowStringPreference *AddStringPreference(const char *name, unsigned int weight, const char *labels[], unsigned int labelCount, const float fitTable[], unsigned int fitTableCount, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option, PlayNowStringPreference::VotingMethod votingMethod);

    virtual void RemoveStringPreference(const char *name);

    virtual PlayNowStringPreference *GetStringPreference(const char *name) const;

    virtual void ClearStringPreferences();

    // 0x832CAA30
    virtual void ResetStringPreferenceIterator()
    {
        mStringPrefIterator = mStringPrefs.begin();
    }

    // 0x832CAA68
    virtual PlayNowStringPreference *GetNextStringPreference()
    {
        if (mStringPrefIterator == mStringPrefs.end())
            return NULL;

        PlayNowStringPreference *stringPref = mStringPrefIterator->second;
        ++mStringPrefIterator;
        return stringPref;
    }

    virtual PlayNowIntegerPreference *AddIntegerPreference(const char *name, unsigned int weight, unsigned int scale, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option);

    virtual void RemoveIntegerPreference(const char *name);

    virtual PlayNowIntegerPreference *GetIntegerPreference(const char *name) const;

    virtual void ClearIntegerPreferences();

    // 0x832CAB20
    virtual void ResetIntegerPreferenceIterator()
    {
        mIntPrefIterator = mIntPrefs.begin();
    }

    // 0x832CAB58
    virtual PlayNowIntegerPreference *GetNextIntegerPreference()
    {
        if (mIntPrefIterator == mIntPrefs.end())
            return NULL;

        PlayNowIntegerPreference *intPref = mIntPrefIterator->second;
        ++mIntPrefIterator;
        return intPref;
    }

    virtual void SetGameProtocolVersion(const char *version);

    // 0x832CAC10
    virtual const char *GetGameProtocolVersion() const
    {
        return mFilterVersion.c_str();
    }

    // 0x832CAC48
    virtual void SetDebugThreshold(PlayNowOptions::DebugThreshold debugThreshold)
    {
        mDebugThreshold = debugThreshold;
    }

    // 0x832CAC78
    virtual PlayNowOptions::DebugThreshold GetDebugThreshold() const
    {
        return mDebugThreshold;
    }

    // 0x832CACA8
    virtual void SetDebugHostAssignOverride(__int64 id)
    {
        mDebugHostOverrideId = id;
    }

    // 0x832CACD8
    virtual __int64 GetDebugHostAssignOverride() const
    {
        return mDebugHostOverrideId;
    }

    virtual float GetMaxFitScore();

    virtual float GetPercentMatch(float fitScore);

    virtual bool Validate();

protected:
    bool ValidateFilterPermutations();

    bool ValidatePreferenceName(const char *name);

    bool ValidateFilterName(const char *name);

    bool ValidateNewFilter(const PlayNowFilterImpl *filter);

    bool ValidateGeneralSettings();

    void Clear();

    void DeleteRules();
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSIMPL_H
