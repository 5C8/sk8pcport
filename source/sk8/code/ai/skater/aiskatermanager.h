// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI skater manager: the ambient, challenge and test AI skaters, their assets and callbacks.

#ifndef AI_SKATER_AISKATERMANAGER_H
#define AI_SKATER_AISKATERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/aipaths/aipathid.h"
#include "ai/skater/aiclienttype.h"
#include "ai/skater/asset/skaterassetmanager.h"
#include "ai/skater/avoidance/testobstaclemanager.h"
#include "scaffold/core/memory/memcategories.h"
#include "be/be_online.h"   // BE::PlayerType
#include "scaffold/util/singletonholder.h"  // The singleton typedef at the end (on a free line: asserts keep their lines).
namespace ChallengeRuntime { class cActivity; }

namespace Sk8 {
namespace AI {

struct AIOut;
class TestScenario;

} // namespace AI

namespace AIPath {

class IFilter;
class Path;
struct PathQueryResult;

} // namespace AIPath

class Actor;

} // namespace Sk8

namespace Sk8 {
namespace AI {

/// Spawns, updates and removes the AI skaters (ambient skaters around the player, the skaters of
/// AI based challenges, debug test skaters), loads their assets, sends skater distance callbacks.
class AISkaterManager
{
    typedef int CallbackID;

public:
    AISkaterManager();
    ~AISkaterManager();

    void Initialize();
    void Shutdown();
    bool IsInAnOnlineGame() const;
    bool IsActivityAnAiChallenge(const ChallengeRuntime::cActivity *activity) const;
    void Update();
    float GetRandomFloatInRange(float, float);

    void SetTestAICount(int count);
    bool IsTestAIFollowingPath(const Sk8::AIPath::AIPathID &id);
    void SetTestAIToFollowPath(const Sk8::AIPath::AIPathID &id);
    void SetTestAIToIgnorePath();
    bool IsPlayerFollowingPath(int playerID, const Sk8::AIPath::AIPathID &id);
    void SetPlayerToFollowPath(int playerID, bool follow, const Sk8::AIPath::AIPathID &id);
    void SetPlayerToIgnorePath(int playerID);
    unsigned int GetRequestedTestSkaterCount() const;

    float GetDistanceBetweenSkaters(const int skaterID1, const int skaterID2) const;
    int RegisterSkaterDistanceCallbackMessage(int skaterID, float distance);
    void UnregisterSkaterDistanceCallbackMessage(int id);

    static bool AreAmbientSkatersEnabled();
    void ConvertSkaterToAmbient(const rw::math::vpu::Matrix44Affine &spawnMatrix, int skaterID);
    bool SpawnAISkater(const rw::math::vpu::Matrix44Affine &spawnMatrix, int skaterID, AIClientType clientType, const char *skaterProfileName, Schema::eMarqueeRecipe characterRecipeId);
    void UnspawnAISkater(int skaterID);
    bool ConvertToAmbientSkater(int skaterID);
    int GetFirstUnusedPlayerIDForAI(int startFrom) const;
    void UnspawnAllAmbientSkaters();
    void EnterAmbientSkaterChallenge();
    void ExitAmbientSkaterChallenge();
    void EnterAiBasedChallenge();
    void ConvertAllChallangeSkatersToAmbient();
    void UnloadExcessSkaterModels();
    void ExitAiBasedChallenge(bool isUnloadingGame);
    void LoadAIChallengeAssets(eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> skaterRecipeList);
    void UnregisterAllSkaters();
    bool AreAllAssetsLoaded();
    bool AreAllAssetsUnloaded();
    void FreeAllAssets();
    void LoadGame();
    void UnloadGame();
    bool IsInAnAIBasedChallenge() const;
    bool HasChallengeAssetRequestOccured() const;

    /**
      \brief Ends and deletes the running test scenario, if any, and starts a new T.
    */
    // 0x827FC4C8: StartTestScenario<MatchPatternTestScenario>
    template <typename T>
    void StartTestScenario()
    {
        if (mTestScenario != NULL)
        {
            mTestScenario->End();
            delete mTestScenario;
        }

        mTestScenario = new (kMemCategory_AI, "TestScenario", EA::Allocator::MEM_PERM) T();
        mTestScenario->Begin();
    }

    TestObstacleManager &GetTestObstacleManager() { return mTestObstacleManager; }      // 0x827F55F8

    void SetDrawSpawnZones(bool draw);
    void JuiceChangeSkaterModel(Schema::eMarqueeRecipe marqueeRecipeId);
    void JuiceFreeSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId);
    static __int64 GetPeerIDFromSkaterID(int skaterID);

private:
    int GetFurthestAmbientSkaterId(const rw::math::vpu::Vector3 &position) const;
    void ResetDistanceCallbacks();
    void FreeUnloadGameElements();
    void PreUpdate();
    unsigned int GetMaxAmbientSkaterCount() const;
    unsigned int GetPlayerTypeCount(Sk8::BE::PlayerType playerType) const;
    int GetFirstPlayerIDForAI() const;
    bool IsPlayerIDInUse(int playerID) const;

    unsigned int PickBestConvertToAmbientPath(const Sk8::AIPath::PathQueryResult *pathQueryResults, unsigned int resultCount, int skaterID) const;
    unsigned int CalculateConvertToAmbientPathScore(const Sk8::AIPath::Path *path, int nodeIndex, int skaterID) const;
    unsigned int PickBestAmbientSpawnPath(const Sk8::AIPath::PathQueryResult *pathQueryResults, unsigned int resultCount) const;
    unsigned int CalculateAmbientPathScore(const Sk8::AIPath::Path *path, int nodeIndex) const;

    Schema::eMarqueeRecipe SetupAssetForSkater(int skaterID, __int64 peerID, AIClientType characterRecipeId, Schema::eMarqueeRecipe);
    bool IsInPartyPlayMode() const;
    bool ShouldPreventAmbientSkatersCurrently() const;
    void CheckForBannedAmbientSkaterUsage();
    void AttemptToSwapAnAmbientModel();

    void UpdateAmbientSkaters();
    void UpdateAmbientSkatersUnspawning();
    void UpdateAmbientSkatersSpawning();
    void UpdateAmbientSkatersBehaviors();
    void UpdateTestSkaters();
    void UpdateTestSkatersSpawning();
    void UpdateTestSkatersBehaviors();
    void UpdateSkaterDistanceCallbackMessages();

    static void WipeoutObservedEvent(AIOut *aiOut, unsigned int observedActorIndex, void *eventData);
    static void RespawnObservedEvent(AIOut *aiOut, unsigned int observedActorIndex, void *eventData);
    static void TrickObservedEvent(AIOut *aiOut, unsigned int observedActorIndex, void *eventData);
    void CheckForAiObservingEvent(unsigned int observedActorIndex, Sk8::Actor *observedActor, void (*eventFunction)(AIOut *, unsigned int, void *), void *eventData);
    void UpdateAudioEvents();

    unsigned int GetAmbientSkaterCount() const;
    unsigned int GetChallengeSkaterCount() const;
    unsigned int GetTestSkaterCount() const;
    unsigned int GetTotalAISkaterCount() const;
    unsigned int GetUnusedSkaterCount() const;
    int GetFirstUnusedSkaterIndex() const;
    rw::math::vpu::Vector3 GetCameraReferencePos() const;
    bool IsAIPathBeingUsed(const Sk8::AIPath::AIPathID &id);
    bool SpawnAITestSkater(int testIndex);
    void UnspawnAITestSkaters(unsigned int unspawnCount);
    void UpdateTestScenarios();
    void DebugUpdate();
    void DrawSpawnZones();

public:
    /// A registered skater distance callback (RegisterSkaterDistanceCallbackMessage): the skater,
    /// the squared distance that triggers it and the squared distance of the last update.
    struct SkaterDistanceCallbackRecord
    {
        int skaterID;
        float boundaryDistSqr;
        float distSqrPrevious;
    };

private:
    static const unsigned int mMaxSkaterDistanceCallbacks = 5;
    AISkaterManager::SkaterDistanceCallbackRecord mSkaterDistanceCallbacks[mMaxSkaterDistanceCallbacks];
    SkaterAssetManager mSkaterAssetManager;
    Sk8::Random mRandom;
    TestScenario *mTestScenario;
    Sk8::AIPath::IFilter *mTestAIFilter;
    Sk8::AIPath::AIPathID mTestAIPathID;
    unsigned int mRequestedTestSkaterCount;
    unsigned int mNumTestSkaters;
    unsigned int mUpdateCount;
    unsigned int mMinUpdateCountForNextModelSwap;
    unsigned int mMaxAmbientSkatersInAmbientChallenge;
    TestObstacleManager mTestObstacleManager;
    bool mTestAIFollowsPath;
    bool mTestAIUpdated;
    bool mDrawSpawnZones;
    bool mInAnAiBasedChallege;
    bool mInAnAmbientSkaterChallenge;
    bool mInAnOnlineGame;
    bool mHasChallengeAssetRequestOccured;
    static const unsigned int mMaxAISkaters = 5;
};

/// The event data TrickObservedEvent gets: the score of the observed trick.
struct TrickObservedEventData
{
    int mTrickScore;

    TrickObservedEventData(int trickScore);
};

const char *GetProfileNameFromRecipeId(Schema::eMarqueeRecipe recipeId);

int GetSkaterArrayIndexFromPlayerID(int playerID);

Sk8::BE::PlayerType PlayerTypeFromClientType(AIClientType clientType);

// 0x827F5608
inline unsigned int AISkaterManager::GetRequestedTestSkaterCount() const
{
    return mRequestedTestSkaterCount;
}

/// The AI skater manager singleton (Sk8::AI::TheAISkaterManager, a name the binary's strings keep).
typedef SingletonHolder<AISkaterManager, DynamicMemorySingletonTypeTraits<AISkaterManager> > TheAISkaterManager;

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_AISKATERMANAGER_H
