// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowOptionsImpl: the Play Now options (session type, pool settings, filters, preferences).

#include "fesl/internal/gamebrowser/playnowoptionsimpl.h"
#include "fesl/internal/gamebrowser/playnowoptionsserializer.h"
#include "fesl/internal/servicehubimpl.h"

namespace Fesl {

// Names of the two PlayNowPreferenceMatchingOption values; nothing in the binary reads them.
const char *PNOWPREF_OPTION_NORMAL = "normal";
const char *PNOWPREF_OPTION_MATCHONLY = "matchunusedserver";

/// Creates options of the given session type, game protocol version and options version.
// 0x832BC6F0
PlayNowOptions *PlayNowOptions::Create(SessionType sessionType, const char *gameProtocolVersion, unsigned int playNowOptionsVersion)
{
    return new PlayNowOptionsImpl(sessionType, gameProtocolVersion, playNowOptionsVersion);
}

/// Creates options from their text form (bufSize bytes); NULL when the text does not parse.
// 0x832BC770
PlayNowOptions *PlayNowOptions::Create(const char *buffer, unsigned int bufSize)
{
    PlayNowOptions *options = new PlayNowOptionsImpl(SESSION_TYPE_FIND_SERVER, "", CURRENT_VERSION);
    if (options->ReadFromString(buffer, bufSize))
        return options;
    else
        delete options;
    return NULL;
}

/// Destroys options made by Create.
// 0x832BC888
void PlayNowOptions::Destroy(PlayNowOptions *options)
{
    delete options;
}

/**
  \brief Creates empty options (see Clear); a server list pool always targets one player.
*/
// 0x832BC908
PlayNowOptionsImpl::PlayNowOptionsImpl(PlayNowOptions::SessionType sessionType, const char *gameProtocolVersion, unsigned int playNowOptionsVersion)
{
    Clear();
    SetVersion(playNowOptionsVersion);
    SetSessionType(sessionType);
    SetGameProtocolVersion(gameProtocolVersion);
    if (mSessionType == SESSION_TYPE_LIST_SERVERS)
        mPoolTargetPlayersThresholdList.Add(0, 1);
}

/// Destroys the options with their filters and preferences.
// 0x832BCA00
PlayNowOptionsImpl::~PlayNowOptionsImpl()
{
    DeleteRules();
}

/**
  \brief Sets the options version; a version above CURRENT_VERSION asserts and is ignored.
*/
// 0x832BCA88
void PlayNowOptionsImpl::SetVersion(unsigned int version)
{
    FESL_ASSERT(version <= CURRENT_VERSION && "Error: trying to set the playNowOptionsVersion to an unknown version.");
    if (version <= CURRENT_VERSION)
        mVersion = version;
}

/**
  \brief Replaces the options with the ones the text in buffer describes, then validates them.
  \return  false when buffer is NULL or the text does not parse.
*/
// 0x832BCB38
bool PlayNowOptionsImpl::ReadFromString(const char *buffer, const unsigned int bufferSize)
{
    if (buffer == NULL)
    {
        FESL_ASSERT(false && "Can't Init PlayNowOptions object from NULL buffer");
        return false;
    }

    // The text sets only what it names; everything else keeps its default.
    Clear();

    if (!PlayNowOptionsSerializer::InitPlayNowOptionsFromBuffer(this, buffer, bufferSize))
    {
        FESL_VERIFY(false && "Problem initializing PlayNowOptions from a string...");
        return false;
    }

    Validate();  // only logs what is wrong; the options are kept either way
    return true;
}

/**
  \brief Writes the options as text into buffer (GetWriteToStringBufferSize gives the size needed).
  \return  false when buffer is NULL or too small.
*/
// 0x832BCC70
bool PlayNowOptionsImpl::WriteToString(char *buffer, const unsigned int bufferSize)
{
    if (buffer == NULL)
    {
        FESL_ASSERT(false && "Cannot write to a NULL buffer.\n");
        return false;
    }
    return PlayNowOptionsSerializer::WriteToBuffer(buffer, bufferSize, this);
}

// 0x832BCD20
unsigned int PlayNowOptionsImpl::GetWriteToStringBufferSize()
{
    return PlayNowOptionsSerializer::GetWriteToBufferSize(this);
}

// 0x832BCD50
void PlayNowOptionsImpl::SetGameProtocolVersion(const char *version)
{
    FESL_ASSERT(version != NULL);
    if (version != NULL)
        mFilterVersion = version;
}

/// Resets every setting to its default and deletes the filters and preferences.
// 0x832BCDF0
void PlayNowOptionsImpl::Clear()
{
    // The defaults (timeouts in seconds).
    enum { kDefaultPoolTimeout = 30, kDefaultPoolMaxPlayers = 1, kDefaultHostSetupTimeout = 60, kDefaultMaxServersToList = 20 };

    mVersion = CURRENT_VERSION;
    mDebugThreshold = DEBUG_THRESHOLD_OFF;
    mPoolTimeout = kDefaultPoolTimeout;
    mPoolMaxPlayers = kDefaultPoolMaxPlayers;
    mPoolTargetPlayersThresholdList.Clear();
    mPoolPlayerFitThresholdList.Clear();
    mHostSetupTimeout = kDefaultHostSetupTimeout;
    mReturnAvailableServerCount = false;
    mMaxServersToList = kDefaultMaxServersToList;
    mFilterVersion[0] = '\0';
    DeleteRules();
    ResetFilterIterator();
    ResetStringPreferenceIterator();
    ResetIntegerPreferenceIterator();
    mDebugHostOverrideId = 0;
}

/// Deletes every filter and preference and empties their maps.
// 0x832BCF10
void PlayNowOptionsImpl::DeleteRules()
{
    FilterContainer::iterator filterIter;
    FilterContainer::iterator filterEnd = mFilters.end();
    for (filterIter = mFilters.begin(); filterIter != filterEnd; ++filterIter)
    {
        PlayNowFilterImpl *filter = filterIter->second;
        delete filter;
    }
    mFilters.clear();

    StringPrefContainer::iterator stringPrefIter;
    StringPrefContainer::iterator stringPrefEnd = mStringPrefs.end();
    for (stringPrefIter = mStringPrefs.begin(); stringPrefIter != stringPrefEnd; ++stringPrefIter)
    {
        PlayNowStringPreferenceImpl *stringPref = stringPrefIter->second;
        delete stringPref;
    }
    mStringPrefs.clear();

    IntPrefContainer::iterator intPrefIter;
    IntPrefContainer::iterator intPrefEnd = mIntPrefs.end();
    for (intPrefIter = mIntPrefs.begin(); intPrefIter != intPrefEnd; ++intPrefIter)
    {
        PlayNowIntegerPreferenceImpl *intPref = intPrefIter->second;
        delete intPref;
    }
    mIntPrefs.clear();
}

/// Adds a pool size threshold: after seconds, playerCount players are enough (not 0; 1 for server lists).
// 0x832BD138
void PlayNowOptionsImpl::AddPoolPlayerCountThreshold(unsigned int seconds, unsigned int playerCount)
{
    if (playerCount == 0)
    {
        FESL_ASSERT(false && "Error: PlayNow cannot create an empty pool (0 is not a valid playerCount for PlayNowOptions::AddPoolTargetPlayersThreshold)...\n");
        return;
    }

    if (mSessionType == SESSION_TYPE_LIST_SERVERS && playerCount > 1)
    {
        FESL_ASSERT(false && "You cannot modify the poolTargetPlayerThresholdList for SESSION_TYPE_LIST_SERVERS...\n");
        return;
    }

    mPoolTargetPlayersThresholdList.Add(seconds, playerCount);
}

/**
  \brief Checks the general settings: the version, the pool size (against the title's
         GameManagerParameters) and the pool's threshold lists. Problems are logged; LIST_SERVERS
         and FIND_SERVER sessions only warn about the pool settings they ignore.
  \return  true when they are usable.
*/
// 0x832BD260
bool PlayNowOptionsImpl::ValidateGeneralSettings()
{
    if (mVersion > CURRENT_VERSION)
    {
        Debug::Instance()->Logf(128, "Error: PlayNowOptionsVersion should be between 0 and %d; but is set to %d...\n",
                                CURRENT_VERSION, mVersion);
        return false;
    }

    bool passedValidation = true;

    // A pool needs at least one player.
    if (mPoolMaxPlayers == 0)
    {
        Debug::Instance()->Log("Error: PlayNowOptions PoolMaxPlayers must be > 0...\n");
        passedValidation = false;
    }
    else if (mPoolMaxPlayers > 1
             && (mSessionType == SESSION_TYPE_LIST_SERVERS || mSessionType == SESSION_TYPE_FIND_SERVER))
    {
        // These session types look for one server, not a pool of players.
        Debug::Instance()->Log("Warning: LIST_SERVERS & FIND_SERVER search types override max pool players.  "
                               "Value ignored.\n");
    }

    // A pool cannot hold more players than a game.
    TitleParametersImpl *titleParams = ServiceHubImpl::Instance()->GetTitleParameters();
    if (titleParams != NULL)
    {
        unsigned int maxPossiblePlayers = titleParams->GetGameManagerParams()->GetMaxPossibleGamePlayerCount();
        if (mPoolMaxPlayers > maxPossiblePlayers)
        {
            Debug::Instance()->Log("Error: PlayNowOptions PoolMaxPlayers must be < the MaxPossibleGamePlayerCount "
                                   "specified in the GameManagerParameters.\n");
            passedValidation = false;
        }
    }

    // The player count thresholds must fit within the pool timeout and the pool size.
    if (!mPoolTargetPlayersThresholdList.Validate(mPoolTimeout, mPoolMaxPlayers,
                                                  "PoolPlayerCountThresholds", "PoolPlayerTimeout", "PoolMaxPlayers"))
    {
        passedValidation = false;
    }

    // Version 0 options rank players by fit score; the fit thresholds only exist there.
    if (mVersion == 0)
    {
        // A fit threshold is a score: at most the sum of the preference weights.
        if (!mPoolPlayerFitThresholdList.Validate(mPoolTimeout, (unsigned int)GetMaxFitScore(),
                                                  "PoolPlayerFitThresholds", "PoolPlayerTimeout", "'max fit score'"))
        {
            passedValidation = false;
        }
    }
    else if (mPoolPlayerFitThresholdList.GetCount() != 0)
    {
        Debug::Instance()->Logf(128, "Error: PlayNowOptions PoolPlayerFitThresholdList is only valid for PlayNowOptions "
                                     "version 0.  This object is version %d\n", mVersion);
        passedValidation = false;
    }

    // These session types use a fixed pool of one player ("0:1"); tell the caller when it set another.
    if (mSessionType == SESSION_TYPE_LIST_SERVERS || mSessionType == SESSION_TYPE_FIND_SERVER)
    {
        plasma_eastl::basic_string<char, plasma_eastl::allocator> temp;
        mPoolTargetPlayersThresholdList.GetThresholdPairListString(temp);
        if (temp.compare("0:1") != 0)
        {
            Debug::Instance()->Log("Warning: LIST_SERVER and FIND_SERVER search types override PlayerCountThresholds.  "
                                   "Values ignored.\n");
        }
    }

    return passedValidation;
}

/**
  \brief Checks the general settings, the filter permutations, every filter and every preference,
         logging what is wrong. From version 1 on, some preference must also have fit thresholds.
  \return  true when the options are usable.
*/
// 0x832BD5F0
bool PlayNowOptionsImpl::Validate()
{
    bool passedValidation = true;

    if (mVersion < CURRENT_VERSION)
    {
        Debug::Instance()->Logf(128, "Warning: the current playNowOptions version is %d, but this is only version %d.\n",
                                CURRENT_VERSION, mVersion);
    }

    // Without usable general settings nothing else is checked.
    if (!ValidateGeneralSettings())
        return false;

    if (!ValidateFilterPermutations())
        passedValidation = false;

    // Then every filter and preference checks its own settings.
    FilterContainer::iterator filterIter;
    FilterContainer::iterator filterEnd = mFilters.end();
    for (filterIter = mFilters.begin(); filterIter != filterEnd; ++filterIter)
    {
        if (!filterIter->second->Validate())
            passedValidation = false;
    }

    // From version 1 on, each preference brings its own fit thresholds.
    bool hasPerPreferenceFitThresholds = false;

    PlayNowStringPreferenceImpl *stringPref;
    StringPrefContainer::iterator stringPrefIter;
    StringPrefContainer::iterator stringPrefEnd = mStringPrefs.end();
    for (stringPrefIter = mStringPrefs.begin(); stringPrefIter != stringPrefEnd; ++stringPrefIter)
    {
        stringPref = stringPrefIter->second;
        if (!stringPref->Validate(mVersion, mPoolTimeout))
            passedValidation = false;
        // GetFitThresholdList returns the interface of the preference's PlayNowThresholdPairListImpl.
        if (static_cast<PlayNowThresholdPairListImpl *>(stringPref->GetFitThresholdList())->GetCount() != 0)
            hasPerPreferenceFitThresholds = true;
    }

    PlayNowIntegerPreferenceImpl *intPref;
    IntPrefContainer::iterator intPrefIter;
    IntPrefContainer::iterator intPrefEnd = mIntPrefs.end();
    for (intPrefIter = mIntPrefs.begin(); intPrefIter != intPrefEnd; ++intPrefIter)
    {
        intPref = intPrefIter->second;
        if (!intPref->Validate(mVersion, mPoolTimeout))
            passedValidation = false;
        if (static_cast<PlayNowThresholdPairListImpl *>(intPref->GetFitThresholdList())->GetCount() != 0)
            hasPerPreferenceFitThresholds = true;
    }

    // Without fit thresholds every player would match.
    if (mVersion > 0 && !hasPerPreferenceFitThresholds)
    {
        Debug::Instance()->Log("Warning: no preferences define a fitThreshold; each will default to 0:0, "
                               "causing you to match anybody...\n");
        passedValidation = false;
    }

    return passedValidation;
}

/**
  \brief Checks that name can name a new filter: not NULL, not empty, not taken.
  \param name  The new filter's name.
  \return      true when the name can be used.
*/
// 0x832BD8D0
bool PlayNowOptionsImpl::ValidateFilterName(const char *name)
{
    if (name == NULL || name[0] == '\0')
    {
        FESL_ASSERT(false && "Error: PlayNowFilter name cannot be NULL or \"\".");
        return false;
    }

    FilterContainer::iterator iter = mFilters.find(name);
    if (iter != mFilters.end())
    {
        Debug::Instance()->Logf(128, "Error: PlayNowFilter named '%.32s' already exists.\n", name);
        return false;
    }

    return true;
}

/// Most filter value combinations (the product the matchmaker searches) a request may have.
enum { kMaxFilterValuePermutations = 8 };

/**
  \brief Counts the filters' value permutations: more than kMaxFilterValuePermutations set values
         fail; more possible values only warn.
*/
// 0x832BD9E8
bool PlayNowOptionsImpl::ValidateFilterPermutations()
{
    const PlayNowFilterImpl *filter;
    FilterContainer::iterator iter;
    FilterContainer::iterator end = mFilters.end();
    unsigned int totalNumPossiblePermutations = 0;
    unsigned int totalNumValuePermutations = 0;
    for (iter = mFilters.begin(); iter != end; ++iter)
    {
        filter = iter->second;
        unsigned int numPossible = filter->GetPossibleValueCount();
        if (numPossible > 1)
            totalNumPossiblePermutations += numPossible;
        unsigned int numValues = filter->GetValueCount();
        if (numValues > 1)
            totalNumValuePermutations += numValues;
    }

    if (totalNumPossiblePermutations == 0)
        totalNumPossiblePermutations = 1;
    if (totalNumValuePermutations == 0)
        totalNumValuePermutations = 1;

    if (totalNumValuePermutations > kMaxFilterValuePermutations)
    {
        FESL_ASSERT(false && "Too many filterValue permutations!");
        Debug::Instance()->Logf(128, "Error: This PlayNowOptions object has %u actual filterValue permutations. (You can only have 8 actual filterValue permutations.)\n", totalNumValuePermutations);
        return false;
    }
    if (totalNumPossiblePermutations > kMaxFilterValuePermutations)
        Debug::Instance()->Logf(128, "Warning: This PlayNowOptions object has %u potential filterValue permutations. (This is ok, though, since you only have %u actual filterValue permutations.)\n", totalNumPossiblePermutations, totalNumValuePermutations);
    return true;
}

/**
  \brief Adds a filter named name on matchingGameAttrib with its numPossibleValues possible values.
  \param possibleValues      The values the game attribute may have (copied).
  \param matchingGameAttrib  The game attribute the filter applies to.
  \return                    The filter, or NULL when the name is taken or the values are invalid.
*/
// 0x832BDBD8
PlayNowFilter *PlayNowOptionsImpl::AddFilter(const char *name, const char *possibleValues[], const unsigned int numPossibleValues, const char *matchingGameAttrib)
{
    if (!ValidateFilterName(name))
    {
        ResetFilterIterator();
        return NULL;
    }

    PlayNowFilterImpl *filter = new PlayNowFilterImpl(name, possibleValues, numPossibleValues, matchingGameAttrib);
    if (!filter->IsInitialized())
    {
        delete filter;
        ResetFilterIterator();
        return NULL;
    }

    // The filter owns its name, so the map's key stays valid as long as the entry.
    mFilters[filter->GetName()] = filter;
    // Too many permutations only assert; the filter stays.
    ValidateFilterPermutations();
    ResetFilterIterator();
    return filter;
}

/// Returns the filter named name, or NULL.
// 0x832BDDA8
PlayNowFilter *PlayNowOptionsImpl::GetFilter(const char *name) const
{
    if (name == NULL)
    {
        FESL_ASSERT(name != NULL);
        return NULL;
    }

    FilterContainer::const_iterator iter = mFilters.find(name);
    if (iter == mFilters.end())
        return NULL;
    PlayNowFilterImpl *filter = iter->second;
    return filter;
}

/**
  \brief Removes and deletes the filter named name, if there is one.
*/
// 0x832BDEC0
void PlayNowOptionsImpl::RemoveFilter(const char *name)
{
    if (name == NULL)
    {
        FESL_ASSERT(name != NULL);
        ResetFilterIterator();
        return;
    }
    FilterContainer::iterator iter = mFilters.find(name);
    if (iter != mFilters.end())
    {
        PlayNowFilterImpl *filter = iter->second;
        mFilters.erase(iter);
        delete filter;
    }
    ResetFilterIterator();
}

/**
  \brief Checks that name can name a new preference: not NULL, not empty, not taken by any preference.
*/
// 0x832BE028
bool PlayNowOptionsImpl::ValidatePreferenceName(const char *name)
{
    if (name == NULL || name[0] == '\0')
    {
        FESL_ASSERT(false && "Error: PlayNowPreference name cannot be NULL or \"\".");
        return false;
    }

    // String and integer preferences share one name space.
    bool foundIntPref = mIntPrefs.find(name) != mIntPrefs.end();
    bool foundStrPref = mStringPrefs.find(name) != mStringPrefs.end();
    if (foundIntPref || foundStrPref)
    {
        const char *foundType = foundStrPref ? "String" : "Integer";
        Debug::Instance()->Logf(128, "Error: Cannot add a PlayNowPreference named \"%.32s\", a %sPreference already "
                                     "exists with that name.", name, foundType);
        return false;
    }

    return true;
}

/**
  \brief Adds a string preference.
  \param name                The preference's name.
  \param weight              Its weight in the fit score.
  \param labels              Its labelCount possible values.
  \param fitTable            The labelCount x labelCount fits between the labels (fitTableCount entries).
  \param matchingGameAttrib  The game attribute it is matched against.
  \param option              Whether it also matches unused servers.
  \param votingMethod        How the group's value is chosen.
  \return                    The preference, or NULL when the name is taken or the arguments are invalid.
*/
// 0x832BE1E0
PlayNowStringPreference *PlayNowOptionsImpl::AddStringPreference(const char *name, unsigned int weight, const char *labels[], unsigned int labelCount, const float fitTable[], unsigned int fitTableCount, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option, PlayNowStringPreference::VotingMethod votingMethod)
{
    if (!ValidatePreferenceName(name))
    {
        ResetStringPreferenceIterator();
        return NULL;
    }

    PlayNowStringPreferenceImpl *pref = new PlayNowStringPreferenceImpl(name, weight, labels, labelCount, fitTable, fitTableCount,
                                                                        matchingGameAttrib, option, votingMethod);
    if (!pref->IsInitialized())
    {
        delete pref;
        ResetStringPreferenceIterator();
        return NULL;
    }

    mStringPrefs[pref->GetName()] = pref;
    ResetStringPreferenceIterator();
    return pref;
}

/**
  \brief Removes and deletes the string preference named name, if there is one.
*/
// 0x832BE3D0
void PlayNowOptionsImpl::RemoveStringPreference(const char *name)
{
    if (name == NULL)
    {
        FESL_ASSERT(name != NULL);
        ResetStringPreferenceIterator();
        return;
    }
    StringPrefContainer::iterator iter = mStringPrefs.find(name);
    if (iter != mStringPrefs.end())
    {
        PlayNowStringPreferenceImpl *pref = iter->second;
        mStringPrefs.erase(iter);
        delete pref;
    }
    ResetStringPreferenceIterator();
}

/// Returns the string preference named name, or NULL.
// 0x832BE538
PlayNowStringPreference *PlayNowOptionsImpl::GetStringPreference(const char *name) const
{
    if (name == NULL)
    {
        FESL_ASSERT(name != NULL);
        return NULL;
    }

    StringPrefContainer::const_iterator iter = mStringPrefs.find(name);
    if (iter != mStringPrefs.end())
        return iter->second;
    else
        return NULL;
}

/**
  \brief Adds an integer preference.
  \param scale   The value difference that costs the whole weight (must not be 0).
  \return        The preference, or NULL when the name is taken or the settings are invalid.
*/
// 0x832BE648
PlayNowIntegerPreference *PlayNowOptionsImpl::AddIntegerPreference(const char *name, unsigned int weight, unsigned int scale, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option)
{
    if (!ValidatePreferenceName(name))
    {
        ResetIntegerPreferenceIterator();
        return NULL;
    }

    PlayNowIntegerPreferenceImpl *pref = new PlayNowIntegerPreferenceImpl(name, weight, scale, matchingGameAttrib, option);
    if (!pref->IsInitialized())
    {
        delete pref;
        ResetIntegerPreferenceIterator();
        return NULL;
    }

    mIntPrefs[pref->GetName()] = pref;
    ResetIntegerPreferenceIterator();
    return pref;
}

/**
  \brief Removes and deletes the integer preference named name, if there is one.
*/
// 0x832BE818
void PlayNowOptionsImpl::RemoveIntegerPreference(const char *name)
{
    if (name == NULL)
    {
        FESL_ASSERT(name != NULL);
        ResetIntegerPreferenceIterator();
        return;
    }
    IntPrefContainer::iterator iter = mIntPrefs.find(name);
    if (iter != mIntPrefs.end())
    {
        PlayNowIntegerPreferenceImpl *pref = iter->second;
        mIntPrefs.erase(iter);
        delete pref;
    }
    ResetIntegerPreferenceIterator();
}

/// Returns the integer preference named name, or NULL.
// 0x832BE980
PlayNowIntegerPreference *PlayNowOptionsImpl::GetIntegerPreference(const char *name) const
{
    if (name == NULL)
    {
        FESL_ASSERT(name != NULL);
        return NULL;
    }

    IntPrefContainer::const_iterator iter = mIntPrefs.find(name);
    if (iter != mIntPrefs.end())
        return iter->second;
    else
        return NULL;
}

/// Deletes every filter.
// 0x832BEA90
void PlayNowOptionsImpl::ClearFilters()
{
    FilterContainer::iterator iter = mFilters.begin();
    FilterContainer::iterator end = mFilters.end();
    while (iter != end)
    {
        delete iter->second;
        ++iter;
    }
    mFilters.clear();
    ResetFilterIterator();
}

/// Deletes every string preference.
// 0x832BEB80
void PlayNowOptionsImpl::ClearStringPreferences()
{
    StringPrefContainer::iterator iter = mStringPrefs.begin();
    StringPrefContainer::iterator end = mStringPrefs.end();
    while (iter != end)
    {
        delete iter->second;
        ++iter;
    }
    mStringPrefs.clear();
    ResetStringPreferenceIterator();
}

/// Deletes every integer preference.
// 0x832BEC70
void PlayNowOptionsImpl::ClearIntegerPreferences()
{
    IntPrefContainer::iterator iter = mIntPrefs.begin();
    IntPrefContainer::iterator end = mIntPrefs.end();
    while (iter != end)
    {
        delete iter->second;
        ++iter;
    }
    mIntPrefs.clear();
    ResetIntegerPreferenceIterator();
}

/**
  \brief The highest fit score a player can reach: the sum of the preferences' weights.
*/
// 0x832BED60
float PlayNowOptionsImpl::GetMaxFitScore()
{
    // Each preference adds at most its weight to a player's score.
    float fitScore = 0.0f;

    IntPrefContainer::iterator intPrefIter;
    IntPrefContainer::iterator intPrefEnd = mIntPrefs.end();
    for (intPrefIter = mIntPrefs.begin(); intPrefIter != intPrefEnd; ++intPrefIter)
        fitScore += intPrefIter->second->GetWeight();

    StringPrefContainer::iterator strPrefIter;
    StringPrefContainer::iterator strPrefEnd = mStringPrefs.end();
    for (strPrefIter = mStringPrefs.begin(); strPrefIter != strPrefEnd; ++strPrefIter)
        fitScore += strPrefIter->second->GetWeight();

    return fitScore;
}

/**
  \brief fitScore as a fraction of GetMaxFitScore, clamped to [0, 1] (1 when nothing has weight).
  \param fitScore  A player's fit score.
*/
// 0x832BEEC8
float PlayNowOptionsImpl::GetPercentMatch(float fitScore)
{
    FESL_ASSERT(fitScore >= 0);
    float max = GetMaxFitScore();
    if (max == 0.0f)
        return 1.0f;

    float percent = fitScore / max;
    if (percent > 1.0f)
        return 1.0f;
    if (percent < 0.0f)
        return 0.0f;
    return percent;
}

} // namespace Fesl
