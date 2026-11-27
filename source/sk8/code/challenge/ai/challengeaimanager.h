// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The challenge AI manager: AI paths and AI characters of the running challenge.

#ifndef CHALLENGE_AI_CHALLENGEAIMANAGER_H
#define CHALLENGE_AI_CHALLENGEAIMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/aipaths/aipathfilter.h"
#include "generated/attribsys/classes/ai_characters.h"
#include "ai/aipaths/aipathmanager.h"
namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {

class Actor;

namespace Challenge {

/// The challenge system's AI part: loads and filters the challenge's AI paths, picks the AI characters of a
/// challenge and answers the scripts' questions about them (names, models, megaramp and announcer data).
class ChallengeAIManager : private Sk8::ISkaterObserver
{
    Sk8::AIPath::AIPathID mAIPathID;
    Sk8::AIPath::MultipleFilter mMultiFilter;
    tRoundPaths mRoundPathFilter;
    bool mIgnoreFilter;

public:
    ChallengeAIManager();

    // 0x829B2038
    virtual ~ChallengeAIManager()
    {
    }

    void Init();

    void Deinit();

    int GetPathCount();

    void LoadPaths(ChallengeRuntime::cActivity *activity, bool SKATEProPaths);

    void UnloadPaths();

    void IgnoreFilter();

    Sk8::AIPath::MultipleFilter *GetFilter();

    void SetFilter(tRoundPaths *roundPathFilter);

    bool isFilterActive();

    bool isDynamicTrickSelection();

    void SelectCharacters(ChallengeRuntime::cActivity *activity, bool boolNoAssetLoad);

    void ShuffleCharacters(ChallengeRuntime::cActivity *activity);

    // 0x829B2098
    const Sk8::AIPath::AIPathID &GetAIPathID()
    {
        return mAIPathID;
    }

    void GetAllCharacters(eastl::vector<unsigned __int64,eastl::allocator> &keyVector);

    void GetAllCharacterGroups(eastl::vector<unsigned __int64,eastl::allocator> &keyVector);

    const char *GetCharacterName(int intAIID);

    bool CheckGenericPlayerName(int intAIID);

    const char *GetCharacterLongHAL(int intAIID);

    const char *GetCharacterShortHAL(int intAIID);

    const char *GetCharacterModel(int intAIID);

    Schema::eMarqueeRecipe GetCharacterRecipe(int intAIID);

    const char *GetCharacterProfile(int intAIID);

    int GetCharacterMegarampWipeoutChance(int intAIID);

    float GetCharacterMegarampScoreMax(int intAIID);

    float GetCharacterMegarampScoreMin(int intAIID);

    int GetCharacterAnnounceWinning(int intAIID);

    Sk8::Audio::eSk8Spch_Announcer_ID GetAnnouncerCharacterWinningId(int intAIID);

    int GetCharacterXGamesWinning(int intAIID);

    int GetPercentageWillDoABDTrick(int intAIID);

    eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> GetChallengeRecipeVector();

    void CAIBackToAmbient();

    void RepositionAI(int aiID, const tLocationID *locationID, int posID, bool repositionMarker);

    void SetAIBreadCrumbLocation(int intAIID, tLocationID *locationID);

    Sk8::Audio::eSk8Characters GetAudioCharacter(int intAIID);

    virtual void OnSkaterCreated(const Sk8::Actor *actor);

    virtual void OnSkaterDestroyed(const Sk8::Actor *actor);

    virtual void OnLocalSkaterChanged(const Sk8::Actor *actor);

private:
    unsigned __int64 GetCharacterID(eastl::vector<unsigned __int64,eastl::allocator> &allCharacters, const char *ProfileName);

    bool CheckCharacterValidity(ChallengeRuntime::cActivity *activity, Attrib::Gen::ai_characters groupCharacter);

    void GetCharactersFromGroup(ChallengeRuntime::cActivity *activity, eastl::vector<unsigned __int64,eastl::allocator> &allCharacterGroups, const char *ProfileName, eastl::vector<unsigned __int64,eastl::allocator> &groupCharacters);

    void GetCharactersFromDefaultGroup(eastl::vector<unsigned __int64,eastl::allocator> &allCharacterGroups, eastl::vector<unsigned __int64,eastl::allocator> &groupCharacters);

    unsigned __int64 GetRandomCharacterID(ChallengeRuntime::cActivity *activity, eastl::vector<unsigned __int64,eastl::allocator> &allCharacters, eastl::vector<unsigned __int64,eastl::allocator> &allCharacterGroups, const char *ProfileName);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_AI_CHALLENGEAIMANAGER_H
