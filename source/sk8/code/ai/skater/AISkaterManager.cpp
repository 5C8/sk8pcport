// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AISkaterManager: spawns, updates and removes the ambient, challenge and test AI skaters and their skater models.

#include "aiskatermanager.h"

#include "aicontroller.h"
#include "ai/aipaths/aipath.h"
#include "ai/aipaths/aipathdebug.h"
#include "ai/aipaths/aipathfilter.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/pathcontroller.h"
#include "ai/skater/asset/skaterasset.h"
#include "ai/skater/behaviors/followpathbehavior.h"
#include "ai/skater/behaviors/wanderbehavior.h"
#include "ai/skater/output/data/aiout_audio.h"
#include "ai/skater/tests/testscenario.h"
#include "be/be.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "camera/cameramanager.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/stategraph/activity.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/scoring2_general.h"
#include "generated/eventsys/messages/cmsgplayerradiusenter.h"
#include "generated/eventsys/messages/cmsgplayerradiusexit.h"
#include "generated/eventsys/messages/cmsgspawnai.h"
#include "generated/eventsys/messages/cmsgunspawnai.h"
#include "interfaces/icamera.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_audio.h"
#include "physics/output/data/physout_scoring2.h"
#include "physics/phystypes.h"
#include "recipes/marqueeskaterloader.h"
#include "rw/core/stdc/string.h"
#include "sim/sim.h"
#include "netforwards.h"
#include "netmessages.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace AI {

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

// Ambient skater updates run on a cycle of this many updates; each step of it does one job (UpdateAmbientSkaters).
enum { kAmbientUpdateCycle = 60 };

// Updates between two swaps of an unused ambient skater model (30 seconds at 60 updates a second).
enum { kModelSwapInterval = 1800 };

// The ambient skaters allowed during an ambient skater challenge.
enum { kMaxAmbientSkatersInAmbientChallenge = 2 };

// AI skaters get the peer ID of their player ID plus this.
enum { kAIPeerIDOffset = 10 };

// The test skaters stand on a 3 x 3 grid around the local skater, this far apart.
#define AI_TEST_SKATER_SPACING 3.0f

// The circles DrawSpawnZones draws have this many segments.
enum { kSpawnZoneCircleSlices = 40 };

static cVarBoolRef kbEnableAmbientSkaters("AI_Skater_Ambient", "kbEnableAmbientSkaters", "Enable ambient skaters", true, NULL);
static cVarFloatRef kfSpawnMinDist("AI_Skater_Ambient", "kfSpawnMinDist", "Minimum spawn distance", 60.0, 0.0, 1000.0, NULL);
static cVarFloatRef kfSpawnMaxDist("AI_Skater_Ambient", "kfSpawnMaxDist", "Maximum spawn distance", 90.0, 0.0, 1000.0, NULL);
static cVarFloatRef kfUnspawnDist("AI_Skater_Ambient", "kfUnspawnDist", "Unspawn distance", 120.0, 0.0, 1000.0, NULL);
static cVarIntRef kMaxAmbientSkaters("AI_Skater_Ambient", "kMaxAmbientSkaters", "Maximum number of Ambient skaters active", 3, 0, 7, NULL);
static cVarIntRef kMaxAmbientSkaterModels("AI_Skater_Ambient", "kMaxAmbientSkaterModels", "Maximum number of Ambient skater models loaded", 3, 0, 7, NULL);
static cVarFloatRef kfSpawnMinDistBetweenActors("AI_Skater_Ambient", "kfSpawnMinDistBetweenActors", "Minimum spawn distance between actors", 15.0, 0.0, 100.0, NULL);
static cVarFloatRef kfSpawnMinDistBetweenActorsOnAmbientConversion("AI_Skater_Ambient", "kfSpawnMinDistBetweenActorsOnAmbientConversion", "kfSpawnMinDistBetweenActorsOnAmbientConversion", 2.0, 0.0, 100.0, NULL);
static cVarFloatRef kfSpawnMaxDistBetweenActorsOnAmbientConversion("AI_Skater_Ambient", "kfSpawnMaxDistBetweenActorsOnAmbientConversion", "kfSpawnMaxDistBetweenActorsOnAmbientConversion", 6.0, 0.0, 100.0, NULL);
static cVarFloatRef kMaxPathDistanceForAmbientConversion("AI_Skater_Ambient", "kMaxPathDistanceForAmbientConversion", "kMaxPathDistanceForAmbientConversion", 20.0, 0.0, 100.0, NULL);
static cVarFloatRef kWeightingForPathDistanceForAmbientConversion("AI_Skater_Ambient", "kWeightingForPathDistanceForAmbientConversion", "kWeightingForPathDistanceForAmbientConversion", 500.0, 0.0, 1000.0, NULL);
static cVarFloatRef kWeightingForSkaterDistanceForAmbientConversion("AI_Skater_Ambient", "kWeightingForSkaterDistanceForAmbientConversion", "kWeightingForSkaterDistanceForAmbientConversion", 200.0, 0.0, 1000.0, NULL);

/// \return The players back-end module.
static inline Sk8::BE::PlayersBackEnd *GetPlayersBackEnd()
{
    return static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
}

/// \return The game back-end module.
static inline Sk8::BE::GameBackEnd *GetGameBackEnd()
{
    return static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
}

/**
  \brief Creates the manager: no test scenario or test skaters, no challenge, no distance callbacks.
*/
// 0x82817BC0
AISkaterManager::AISkaterManager()
: mSkaterAssetManager()
, mRandom()
, mTestScenario(NULL)
, mTestAIPathID()
, mRequestedTestSkaterCount(0)
, mNumTestSkaters(0)
, mUpdateCount(0)
, mMinUpdateCountForNextModelSwap(0)
, mMaxAmbientSkatersInAmbientChallenge(0)
, mTestObstacleManager()
, mTestAIFollowsPath(false)
, mTestAIUpdated(true)
, mDrawSpawnZones(false)
, mInAnAiBasedChallege(false)
, mInAnAmbientSkaterChallenge(false)
, mInAnOnlineGame(false)
, mHasChallengeAssetRequestOccured(false)
#line 60
{
    // mTestAIFilter is left uninitialized, as in the binary.
    ResetDistanceCallbacks();
}

// 0x82817CB0
#line 65
AISkaterManager::~AISkaterManager()
{
    FreeUnloadGameElements();
}

/**
  \brief Clears the skater distance callbacks.
*/
// 0x82808410
#line 70
void AISkaterManager::Initialize()
{
    ResetDistanceCallbacks();
}

/**
  \brief Unregisters every skater distance callback.
*/
// 0x827F9B10
#line 76
void AISkaterManager::ResetDistanceCallbacks()
{
    for (unsigned int i = 0; i < mMaxSkaterDistanceCallbacks; ++i)
    {
        mSkaterDistanceCallbacks[i].skaterID = -1;
        mSkaterDistanceCallbacks[i].distSqrPrevious = -1.0f;
    }
}

/**
  \brief Ends the test scenario and frees the test filter.
*/
// 0x82808448
#line 86
void AISkaterManager::Shutdown()
{
    FreeUnloadGameElements();
}

/**
  \brief Ends and deletes the test scenario, deletes the test skaters' path filter.
*/
// 0x827F9B48
#line 92
void AISkaterManager::FreeUnloadGameElements()
{
    if (mTestScenario != NULL)
    {
        mTestScenario->End();
        delete mTestScenario;
        mTestScenario = NULL;
    }

    if (mTestAIFilter != NULL)
    {
        delete mTestAIFilter;
        mTestAIFilter = NULL;
    }
}

/**
  \brief Clears the AI output of every AI controlled skater before the update.
*/
// 0x82817CF8
#line 109
void AISkaterManager::PreUpdate()
{
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const int skaterCount = skaterManager.GetCount();

    for (int i = 0; i < skaterCount; ++i)
    {
        AIController *aiController = skaterManager.GetActor(i)->GetAIController();
        if (aiController != NULL)
        {
            aiController->PreUpdate();
        }
    }
}

/**
  \brief Whether the game was loaded as an online game (warns, or asserts, when the simulation disagrees).
  \return The online state LoadGame recorded.
*/
// 0x82817E20
#line 127
bool AISkaterManager::IsInAnOnlineGame() const
{
    AIPATH_WARNING((!mInAnOnlineGame) || ( TheSimulation::Get().IsNetworkGame()), "Game loaded as online, but now offline!?\n");
    XCORE_ASSERT_MSG(mInAnOnlineGame || !TheSimulation::Get().IsNetworkGame(), "Game loaded as offline, but now online!?\n");
    return mInAnOnlineGame;
}

/**
  \brief Updates the AI skaters (offline games only): the skater models, the ambient and test skaters, the test
         scenario, the skater distance callbacks and the audio events, then the debug displays.
*/
// 0x82832570
#line 136
void AISkaterManager::Update()
{
    if (IsInAnOnlineGame())
    {
        return;
    }

    PreUpdate();

    XCORE_ASSERT_MSG(mUpdateCount < 0xFFFFFFFF, "UpdateCount rollover - playing for 800+ days straight!?");
    ++mUpdateCount;

    mSkaterAssetManager.Update();
    UpdateAmbientSkaters();
    UpdateTestSkaters();
    UpdateTestScenarios();
    UpdateSkaterDistanceCallbackMessages();
    UpdateAudioEvents();
    DebugUpdate();
}

// 0x82808450
#line 159
unsigned int AISkaterManager::GetAmbientSkaterCount() const
{
    return GetPlayerTypeCount(Sk8::BE::PT_AI_Ambient);
}

// 0x82808460
#line 164
unsigned int AISkaterManager::GetChallengeSkaterCount() const
{
    return GetPlayerTypeCount(Sk8::BE::PT_AI_Challenge);
}

// 0x82808470
#line 169
unsigned int AISkaterManager::GetTestSkaterCount() const
{
    return GetPlayerTypeCount(Sk8::BE::PT_AI_Test);
}

/**
  \brief Counts the player slots of one player type.
  \param playerType  The player type.
  \return            The number of players of that type.
*/
// 0x827F9C08
#line 174
unsigned int AISkaterManager::GetPlayerTypeCount(Sk8::BE::PlayerType playerType) const
{
    const Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();
    unsigned int count = 0;

    for (int playerID = 0; playerID < Sk8::PLAYER_COUNT; ++playerID)
    {
        if (playerType == players->GetPlayerType(playerID))
        {
            ++count;
        }
    }

    return count;
}

/**
  \brief Finds ambient skaters whose skater model became locked or unusable: a faded out one is unspawned, the others
         are asked to bail so that they fade out.
*/
// 0x8282A1F8
#line 192
void AISkaterManager::CheckForBannedAmbientSkaterUsage()
{
    const Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const unsigned int skaterCount = skaterManager.GetCount();

    for (unsigned int i = 0; i < skaterCount; ++i)
    {
        const Actor *actor = skaterManager.GetActor(i);
        const AIController *aiController = actor->GetAIController();

        if (aiController != NULL && aiController->GetClientType() == AC_AMBIENT)
        {
            const int playerID = actor->GetPlayerID();

            if (players->GetPlayerType(playerID) == Sk8::BE::PT_AI_Ambient)
            {
                const Schema::eMarqueeRecipe recipeId = aiController->GetRecipeId();

                if (!SkaterAssetManager::IsRecipeUsable(recipeId))
                {
                    PathController *pathController = const_cast<AIController *>(aiController)->GetPathController();
                    char recipeName[64];

                    Schema::MarqueeSkaterLoader::GetSkaterName(recipeName, sizeof(recipeName), recipeId);
#line 218
                    XCORE_PRINT("AiPath", "[AI] Warning ambient skater %d using recipe '%s' which is now locked or unusable!\n", playerID, recipeName);

                    if (pathController->IsFadingOut() && actor->GetOpacity() < 0.2f)
                    {
#line 223
                        XCORE_PRINT("AiPath", "[AI] As they're faded out we unspawn the potentially LW doppleganger\n");
                        UnspawnAISkater(playerID);
                    }
                    else
                    {
                        // Bailing fades the skater out; a later check unspawns it.
#line 229
                        XCORE_PRINT("AiPath", "[AI] Requesting AI skater %d bails so that we can fade out and unspawn them\n", playerID);
                        pathController->ExternalWipeoutRequest();
                    }
                }
            }
        }
    }
}

/**
  \brief Once all skater models are loaded and the swap interval has passed, replaces a loaded model no skater uses
         by another unlocked usable one (or loads one more when there are free model slots).
*/
// 0x82817F88
#line 240
void AISkaterManager::AttemptToSwapAnAmbientModel()
{
    if (mSkaterAssetManager.AreAllAssetsLoaded() && mUpdateCount >= mMinUpdateCountForNextModelSwap)
    {
        const Schema::eMarqueeRecipe unusedRecipeId = mSkaterAssetManager.GetUnusedUnloadableRecipeId();

        if (unusedRecipeId != Schema::eMarqueeRecipe_None)
        {
            const Schema::eMarqueeRecipe newRecipeId = mSkaterAssetManager.GetAnUnlockedUsableSkater(false);
            if (newRecipeId != Schema::eMarqueeRecipe_None)
            {
                mSkaterAssetManager.ReplaceSkaterRecipe(unusedRecipeId, newRecipeId);
                mMinUpdateCountForNextModelSwap = mUpdateCount + kModelSwapInterval;
            }
        }
        else if (mSkaterAssetManager.GetNumActiveAssets() < kMaxAmbientSkaterModels)
        {
            const Schema::eMarqueeRecipe newRecipeId = mSkaterAssetManager.GetAnUnlockedUsableSkater(false);
            if (newRecipeId != Schema::eMarqueeRecipe_None)
            {
                mSkaterAssetManager.LoadSkaterRecipe(newRecipeId);
            }
        }
    }
}

/**
  \brief Updates the ambient skaters on the update cycle: unspawning on step 0, model swaps on 15, spawning on 30,
         banned model checks on most other steps, behaviors every update. Ambient skaters are removed while they
         are not allowed.
*/
// 0x82830940
#line 276
void AISkaterManager::UpdateAmbientSkaters()
{
    if (ShouldPreventAmbientSkatersCurrently())
    {
        UnspawnAllAmbientSkaters();
        return;
    }

    const unsigned int cycleStep = mUpdateCount % kAmbientUpdateCycle;

    if (cycleStep == 0)
    {
        UpdateAmbientSkatersUnspawning();
    }

    if (kbEnableAmbientSkaters)
    {
        if (cycleStep == 15)
        {
            AttemptToSwapAnAmbientModel();
        }
        else if (cycleStep == 30)
        {
            UpdateAmbientSkatersSpawning();
        }
        else if ((cycleStep > 2 && cycleStep < 13) || (cycleStep > 17 && cycleStep < 28) || (cycleStep > 32 && cycleStep < 58))
        {
            CheckForBannedAmbientSkaterUsage();
        }

        UpdateAmbientSkatersBehaviors();
    }
}

/**
  \brief Picks the path to convert a challenge skater to an ambient one on.
  \param pathQueryResults  The candidate path nodes.
  \param resultCount       Their number.
  \param skaterID          The skater.
  \return                  The index of the result with the lowest score, or 0xFFFFFFFF.
*/
// 0x82822928
#line 317
unsigned int AISkaterManager::PickBestConvertToAmbientPath(const Sk8::AIPath::PathQueryResult *pathQueryResults, unsigned int resultCount, int skaterID) const
{
    unsigned int bestScore = 0xFFFFFFFF;
    unsigned int bestIndex = 0xFFFFFFFF;

    for (unsigned int i = 0; i < resultCount; ++i)
    {
        const unsigned int score = CalculateConvertToAmbientPathScore(pathQueryResults[i].path, pathQueryResults[i].nodeIndex, skaterID);
        if (score < bestScore)
        {
            bestIndex = i;
            bestScore = score;
        }
    }

    return bestIndex;
}

/**
  \brief Scores a path for converting a skater to an ambient one (lower is better): the distance from the skater to
         the path's start, plus a penalty for each other skater close to the start; 0xFFFFFFFF when one is too close.
  \param path       The path.
  \param nodeIndex  The node the query found (unused: the start node is scored).
  \param skaterID   The skater to convert.
  \return           The score.
*/
// 0x828180C8
#line 339
unsigned int AISkaterManager::CalculateConvertToAmbientPathScore(const Sk8::AIPath::Path *path, int nodeIndex, int skaterID) const
{
    const rw::math::vpu::Vector3 pathStartPos = path->GetNode(0)->GetPos();
    const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const unsigned int skaterCount = skaterManager.GetCount();
    const Actor *actorForReposition = skaterManager.FindByIndex(skaterID);

#line 354
    XCORE_ASSERT(actorForReposition != 0);

    const float pathDistance = rw::math::vpu::Magnitude(pathStartPos - actorForReposition->GetPosition());
    unsigned int pathScore = static_cast<unsigned int>(pathDistance / kMaxPathDistanceForAmbientConversion * kWeightingForPathDistanceForAmbientConversion);

    for (unsigned int i = 0; i < skaterCount; ++i)
    {
        const Actor *actor = skaterManager.GetActor(i);

        if (actor != NULL && actor != actorForReposition && IsPlayerIDInUse(actor->GetPlayerID()))
        {
            // A skater about to be reset stands where the reset puts it.
            rw::math::vpu::Vector3 actorPosition = actor->GetPosition();
            if (actor->IsExternalPlayerResetActive())
            {
                actorPosition = actor->GetExternalPlayerResetTransform().Pos();
            }

            const float minDistance = kfSpawnMinDistBetweenActorsOnAmbientConversion;
            const float skaterDistance = rw::math::vpu::Magnitude(pathStartPos - actorPosition);

            if (skaterDistance < minDistance)
            {
                return 0xFFFFFFFF;
            }

            if (skaterDistance < kfSpawnMaxDistBetweenActorsOnAmbientConversion)
            {
                pathScore += static_cast<unsigned int>((kfSpawnMaxDistBetweenActorsOnAmbientConversion - skaterDistance) / (kfSpawnMaxDistBetweenActorsOnAmbientConversion - minDistance) * kWeightingForSkaterDistanceForAmbientConversion);
            }
        }
    }

    return pathScore;
}

/**
  \brief Picks the path to spawn an ambient skater on.
  \param pathQueryResults  The candidate path nodes.
  \param resultCount       Their number.
  \return                  The index of the result with the lowest score, or 0xFFFFFFFF.
*/
// 0x828229B8
#line 398
unsigned int AISkaterManager::PickBestAmbientSpawnPath(const Sk8::AIPath::PathQueryResult *pathQueryResults, unsigned int resultCount) const
{
    unsigned int bestScore = 0xFFFFFFFF;
    unsigned int bestIndex = 0xFFFFFFFF;

    for (unsigned int i = 0; i < resultCount; ++i)
    {
        const unsigned int score = CalculateAmbientPathScore(pathQueryResults[i].path, pathQueryResults[i].nodeIndex);
        if (score < bestScore)
        {
            bestIndex = i;
            bestScore = score;
        }
    }

    return bestIndex;
}

/**
  \brief Scores a path for spawning an ambient skater (lower is better): random, or 0xFFFFFFFF when a skater is too
         close to the path's start.
  \param path       The path.
  \param nodeIndex  The node the query found (unused: the start node is checked).
  \return           The score.
*/
// 0x82818510
#line 420
unsigned int AISkaterManager::CalculateAmbientPathScore(const Sk8::AIPath::Path *path, int nodeIndex) const
{
    static unsigned int PATH_RANDOM_SCORE_SCALE = 400;

    const float minDistanceSquared = kfSpawnMinDistBetweenActors * kfSpawnMinDistBetweenActors;
    const rw::math::vpu::Vector3 pathStartPos = path->GetNode(0)->GetPos();
    const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const unsigned int skaterCount = skaterManager.GetCount();

    for (unsigned int i = 0; i < skaterCount; ++i)
    {
        const Actor *actor = skaterManager.GetActor(i);

        if (actor != NULL)
        {
            const float distanceSquared = rw::math::vpu::MagnitudeSquared(pathStartPos - actor->GetPosition());
            if (distanceSquared < minDistanceSquared)
            {
                return 0xFFFFFFFF;
            }
        }
    }

    return rw::math::Random() % PATH_RANDOM_SCORE_SCALE;
}

// 0x827F9C78
#line 458
bool AISkaterManager::IsInAnAIBasedChallenge() const
{
    return mInAnAiBasedChallege;
}

// 0x827F9C88
#line 464
bool AISkaterManager::IsInPartyPlayMode() const
{
    return GetGameBackEnd()->GetGameMode() == Sk8::BE::CommonBackEnd::GM_PartyPlay;
}

/**
  \brief Whether an activity is played against AI skaters: offline, outside party play, with competitors.
  \param activity  The activity.
  \return          Whether it is an AI challenge.
*/
// 0x828186F8
#line 471
bool AISkaterManager::IsActivityAnAiChallenge(const ChallengeRuntime::cActivity *activity) const
{
    return !IsInAnOnlineGame() && !IsInPartyPlayMode() && activity->Num_Competitors() != 0;
}

/**
  \brief Whether ambient skaters must not be around now: in party play, and while AI challenge skaters are around.
  \return Whether to prevent ambient skaters.
*/
// 0x82808480
#line 489
bool AISkaterManager::ShouldPreventAmbientSkatersCurrently() const
{
    return IsInPartyPlayMode() || mInAnAiBasedChallege || GetChallengeSkaterCount() != 0;
}

/**
  \brief The skater profile an AI skater with a character recipe uses: the pro or character name, or the skill
         profile of an ambient skater recipe.
  \param recipeId  The character recipe.
  \return          The profile name ("default" for other recipes).
*/
// 0x827F9CA8
#line 495
const char *GetProfileNameFromRecipeId(Schema::eMarqueeRecipe recipeId)
{
    switch (recipeId)
    {
        case Schema::eMarqueeRecipe_alex_chalmers:
            return "alex_chalmers";
        case Schema::eMarqueeRecipe_ali_boulala:
            return "ali_boulala";
        case Schema::eMarqueeRecipe_chris_cole:
            return "chris_cole";
        case Schema::eMarqueeRecipe_chris_haslam:
            return "chris_haslam";
        case Schema::eMarqueeRecipe_colin_mckay:
            return "colin_mackay";
        case Schema::eMarqueeRecipe_danny_way:
            return "danny_way";
        case Schema::eMarqueeRecipe_dennis_busenitz:
            return "dennis_busenitz";
        case Schema::eMarqueeRecipe_jason_dill:
            return "jason_dill";
        case Schema::eMarqueeRecipe_jerry_hsu:
            return "jerry_hsu";
        case Schema::eMarqueeRecipe_john_rattray:
            return "john_rattray";
        case Schema::eMarqueeRecipe_mark_gonzales:
            return "mark_gonzales";
        case Schema::eMarqueeRecipe_mike_carroll:
            return "mike_carroll";
        case Schema::eMarqueeRecipe_pat_duffy:
            return "pat_duffy";
        case Schema::eMarqueeRecipe_paul_rodriguez:
            return "paul_rodriguez";
        case Schema::eMarqueeRecipe_pj_ladd:
            return "pj_ladd";
        case Schema::eMarqueeRecipe_rhyan_gallant:
            return "ryan_gallant";
        case Schema::eMarqueeRecipe_rob_dyrdek:
            return "rob_dyrdek";
        case Schema::eMarqueeRecipe_ryan_smith:
            return "ryan_smith";
        case Schema::eMarqueeRecipe_terry_kennedy:
            return "terry_kennedy";
        case Schema::eMarqueeRecipe_ip_eric:
            return "eric";
        case Schema::eMarqueeRecipe_ip_fabio:
            return "fabio";
        case Schema::eMarqueeRecipe_ip_freeway:
            return "freeway";
        case Schema::eMarqueeRecipe_ip_mike1:
            return "mike";
        case Schema::eMarqueeRecipe_ip_sammy:
            return "sammy";
        case Schema::eMarqueeRecipe_ip_shingo:
            return "shingo";
        case Schema::eMarqueeRecipe_Ambient_Skater_01:
        case Schema::eMarqueeRecipe_Ambient_Skater_02:
            return "street_medium";
        case Schema::eMarqueeRecipe_Ambient_Skater_03:
        case Schema::eMarqueeRecipe_Ambient_Skater_09:
            return "street_easy";
        case Schema::eMarqueeRecipe_Ambient_Skater_04:
        case Schema::eMarqueeRecipe_Ambient_Skater_07:
        case Schema::eMarqueeRecipe_Ambient_Skater_12:
            return "vert_medium";
        case Schema::eMarqueeRecipe_Ambient_Skater_05:
            return "vert_easy";
        case Schema::eMarqueeRecipe_Ambient_Skater_06:
        case Schema::eMarqueeRecipe_Ambient_Skater_11:
            return "racing_medium";
        case Schema::eMarqueeRecipe_Ambient_Skater_08:
        case Schema::eMarqueeRecipe_Ambient_Skater_10:
            return "racing_easy";
        default:
#line 548
            XCORE_ASSERT_MSG(false, "Unexpected skater model used!\n");
            return "default";
    }
}

/**
  \brief Spawns an ambient skater with an unused skater model on the best path start in the spawn distance range
         of the camera, while there is room for one more.
*/
// 0x8282A470
#line 554
void AISkaterManager::UpdateAmbientSkatersSpawning()
{
    if (GetUnusedSkaterCount() != 0 && GetAmbientSkaterCount() < GetMaxAmbientSkaterCount())
    {
#line 562
        XCORE_ASSERT(ShouldPreventAmbientSkatersCurrently() == false);

        const Schema::eMarqueeRecipe recipeId = mSkaterAssetManager.GetCurrentlyUnusedRecipeId(false);
        if (recipeId != Schema::eMarqueeRecipe_None)
        {
            const rw::math::vpu::Vector3 cameraPos = GetCameraReferencePos();
            Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();
            Sk8::AIPath::PathQueryResult queryResults[10];
            const unsigned int resultCount = pathManager.GetPathsInDistanceRange(cameraPos, kfSpawnMinDist, kfSpawnMaxDist, queryResults, 10, Sk8::AIPath::ePathQueryTypeStart, pathManager.GetAmbientFilter());

            if (resultCount != 0)
            {
                const unsigned int bestIndex = PickBestAmbientSpawnPath(queryResults, resultCount);
                if (bestIndex < resultCount)
                {
                    const rw::math::vpu::Matrix44Affine spawnMatrix = queryResults[bestIndex].path->GetNode(queryResults[bestIndex].nodeIndex)->GetMatrix();
                    const int playerID = GetFirstUnusedPlayerIDForAI(0);

                    if (playerID != -1)
                    {
                        SpawnAISkater(spawnMatrix, playerID, AC_AMBIENT, GetProfileNameFromRecipeId(recipeId), recipeId);
                    }
                }
            }
        }
    }
}

/**
  \brief The first free player ID an AI skater can take.
  \param startFrom  The lowest ID to consider.
  \return           The ID, or -1 when none of the AI skater IDs is free.
*/
// 0x828084F0
#line 608
int AISkaterManager::GetFirstUnusedPlayerIDForAI(int startFrom) const
{
    int firstID = GetFirstPlayerIDForAI();
    if (startFrom > firstID)
    {
        firstID = startFrom;
    }

    int endID = firstID + mMaxAISkaters;
    if (endID > Sk8::Net::MAX_GAME_PLAYERS)
    {
        endID = Sk8::Net::MAX_GAME_PLAYERS;
    }

    for (int playerID = firstID; playerID < endID; ++playerID)
    {
        if (!IsPlayerIDInUse(playerID))
        {
            return playerID;
        }
    }

    return -1;
}

/**
  \brief Whether a player slot is taken.
  \param playerID  The player ID.
  \return          Whether the slot has a player.
*/
// 0x827FA2E8
#line 634
bool AISkaterManager::IsPlayerIDInUse(int playerID) const
{
    XCORE_ASSERT((playerID >= 0) && (playerID < Sk8::PLAYER_COUNT));
    return GetPlayersBackEnd()->GetPlayerType(playerID) != Sk8::BE::PT_None;
}

/**
  \brief Gives every ambient skater without a behavior the wander behavior.
*/
// 0x82818790
#line 644
void AISkaterManager::UpdateAmbientSkatersBehaviors()
{
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const int skaterCount = skaterManager.GetCount();

    for (int i = 0; i < skaterCount; ++i)
    {
        Actor *actor = skaterManager.GetActor(i);

        if (actor->GetAIController() != NULL && actor->GetAIController()->GetBehavior() == NULL
            && actor->GetAIController()->GetClientType() == AC_AMBIENT)
        {
            actor->GetAIController()->SetBehavior<WanderBehavior>();
        }
    }
}

/**
  \brief Unspawns every ambient skater.
*/
// 0x8282A678
#line 669
void AISkaterManager::UnspawnAllAmbientSkaters()
{
    const Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();

    for (int playerID = 0; playerID < Sk8::PLAYER_COUNT; ++playerID)
    {
        if (players->GetPlayerType(playerID) == Sk8::BE::PT_AI_Ambient)
        {
            UnspawnAISkater(playerID);
        }
    }
}

/**
  \brief The ambient skater furthest from a position.
  \param position  The position.
  \return          Its player ID, or -1 when there is no ambient skater.
*/
// 0x82818890
#line 684
int AISkaterManager::GetFurthestAmbientSkaterId(const rw::math::vpu::Vector3 &position) const
{
    const Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();
    const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    int furthestID = -1;
    float furthestDistanceSquared = 0.0f;
    const int skaterCount = skaterManager.GetCount();

    for (int i = 0; i < skaterCount; ++i)
    {
        const Actor *actor = skaterManager.GetActor(i);
        const AIController *aiController = actor->GetAIController();

        if (aiController != NULL && aiController->GetClientType() == AC_AMBIENT)
        {
            const int playerID = actor->GetPlayerID();

            if (players->GetPlayerType(playerID) == Sk8::BE::PT_AI_Ambient)
            {
                const float distanceSquared = rw::math::vpu::MagnitudeSquared(position - actor->GetPosition());
                if (distanceSquared > furthestDistanceSquared)
                {
                    furthestID = playerID;
                    furthestDistanceSquared = distanceSquared;
                }
            }
        }
    }

    return furthestID;
}

/**
  \brief Starts an ambient skater challenge: at most two ambient skaters, the ones furthest from the camera go.
*/
// 0x8282A6E8
#line 721
void AISkaterManager::EnterAmbientSkaterChallenge()
{
    XCORE_PRINT("AiPath", "[AI] AISkaterManager::EnterAmbientSkaterChallenge()\n");
    mInAnAmbientSkaterChallenge = true;
    mMaxAmbientSkatersInAmbientChallenge = kMaxAmbientSkatersInAmbientChallenge;

    const rw::math::vpu::Vector3 challengePos = GetCameraReferencePos();

    for (int excessCount = GetAmbientSkaterCount() - GetMaxAmbientSkaterCount(); excessCount > 0; --excessCount)
    {
        const int skaterId = GetFurthestAmbientSkaterId(challengePos);

#line 738
        XCORE_ASSERT(skaterId >= 0);
        if (skaterId >= 0)
        {
            UnspawnAISkater(skaterId);
        }
    }
}

// 0x827FA378
#line 750
void AISkaterManager::ExitAmbientSkaterChallenge()
{
    XCORE_PRINT("AiPath", "[AI] AISkaterManager::ExitAmbientSkaterChallenge()\n");
    mInAnAmbientSkaterChallenge = false;
}

/**
  \brief Starts an AI based challenge (offline, outside party play): its skater models are requested next, the
         ambient skaters go.
*/
// 0x8282A800
#line 758
void AISkaterManager::EnterAiBasedChallenge()
{
    if (!IsInAnOnlineGame() && !IsInPartyPlayMode())
    {
        if (mInAnAiBasedChallege)
        {
#line 764
            XCORE_PRINT("AiPath", "[AI] AISkaterManager::EnterAiBasedChallenge() (Duplicate call)\n");
        }
        else
        {
#line 771
            XCORE_PRINT("AiPath", "[AI] AISkaterManager::EnterAiBasedChallenge()\n");
            mHasChallengeAssetRequestOccured = false;
            mInAnAiBasedChallege = true;
        }

        UnspawnAllAmbientSkaters();
    }
}

/**
  \brief Turns every challenge skater into an ambient skater (or unspawns it).
*/
// 0x82830AB0
#line 780
void AISkaterManager::ConvertAllChallangeSkatersToAmbient()
{
    XCORE_PRINT("AiPath", "[AI] AISkaterManager::ConvertAllChallangeSkatersToAmbient()\n");

    const Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();

    for (int playerID = 0; playerID < Sk8::PLAYER_COUNT; ++playerID)
    {
        if (players->GetPlayerType(playerID) == Sk8::BE::PT_AI_Challenge)
        {
            ConvertToAmbientSkater(playerID);
        }
    }
}

/**
  \brief Brings the loaded skater models back to the ambient limit: frees unused ones (unspawning the furthest
         ambient skater when every model is in use), replaces locked unused ones, then loads models up to the limit.
*/
// 0x8282A8F0
#line 796
void AISkaterManager::UnloadExcessSkaterModels()
{
    Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();

    while (mSkaterAssetManager.GetNumActiveAssets() > kMaxAmbientSkaterModels)
    {
        Schema::eMarqueeRecipe recipeId = mSkaterAssetManager.GetUnusedUnloadableRecipeId();

        if (recipeId == Schema::eMarqueeRecipe_None)
        {
            recipeId = mSkaterAssetManager.GetCurrentlyUnusedRecipeId(true);

            if (recipeId == Schema::eMarqueeRecipe_None)
            {
                const int furthestSkaterId = GetFurthestAmbientSkaterId(GetCameraReferencePos());

#line 817
                XCORE_ASSERT(furthestSkaterId >= 0);
                recipeId = players->GetPlayerCharacter(furthestSkaterId);
                UnspawnAISkater(furthestSkaterId);
            }
        }

        mSkaterAssetManager.FreeSkaterRecipe(recipeId);
    }

    for (Schema::eMarqueeRecipe recipeId = mSkaterAssetManager.GetUnusedUnloadableRecipeId();
         recipeId != Schema::eMarqueeRecipe_None;
         recipeId = mSkaterAssetManager.GetUnusedUnloadableRecipeId())
    {
        const Schema::eMarqueeRecipe newRecipeId = mSkaterAssetManager.GetAnUnlockedUsableSkater(false);

        if (newRecipeId != Schema::eMarqueeRecipe_None)
        {
            mSkaterAssetManager.ReplaceSkaterRecipe(recipeId, newRecipeId);
        }
        else
        {
            mSkaterAssetManager.FreeSkaterRecipe(recipeId);
        }
    }

    const unsigned int numActiveAssets = mSkaterAssetManager.GetNumActiveAssets();
    const unsigned int maxModels = kMaxAmbientSkaterModels;

    for (unsigned int modelCount = numActiveAssets; modelCount < maxModels; ++modelCount)
    {
        const Schema::eMarqueeRecipe newRecipeId = mSkaterAssetManager.GetAnUnlockedUsableSkater(false);

        if (newRecipeId != Schema::eMarqueeRecipe_None)
        {
            mSkaterAssetManager.LoadSkaterRecipe(newRecipeId);
        }
    }
}

/**
  \brief Ends an AI based challenge: its skaters become ambient skaters and the models come back to the ambient
         limit (unless the game is being unloaded), and the ambient update cycle restarts.
  \param isUnloadingGame  Whether the game is being unloaded.
*/
// 0x82830B50
#line 860
void AISkaterManager::ExitAiBasedChallenge(bool isUnloadingGame)
{
    XCORE_PRINT("AiPath", "[AI] AISkaterManager::ExitAiBasedChallenge()\n");

    if (mInAnAiBasedChallege)
    {
        if (!isUnloadingGame)
        {
            ConvertAllChallangeSkatersToAmbient();
            UnloadExcessSkaterModels();
        }

        mUpdateCount -= mUpdateCount % kAmbientUpdateCycle;
    }

    mInAnAiBasedChallege = false;
    mHasChallengeAssetRequestOccured = false;
}

/**
  \brief Requests the skater models of an AI based challenge.
  \param skaterRecipeList  The challenge skaters' character recipes.
*/
// 0x8282AAE0
#line 882
void AISkaterManager::LoadAIChallengeAssets(eastl::vector<enum Schema::eMarqueeRecipe,eastl::allocator> skaterRecipeList)
{
    XCORE_PRINT("AiPath", "[AI] AISkaterManager::LoadAIChallengeAssets()\n");
    mSkaterAssetManager.LoadSkaterRecipes(skaterRecipeList);
    mHasChallengeAssetRequestOccured = true;
}

// 0x827FA3E8
#line 892
bool AISkaterManager::HasChallengeAssetRequestOccured() const
{
    return mHasChallengeAssetRequestOccured;
}

/**
  \brief Updates the skater models and checks whether all are loaded.
  \return Whether all skater models are loaded.
*/
// 0x82818A40
#line 898
bool AISkaterManager::AreAllAssetsLoaded()
{
    mSkaterAssetManager.Update();
    return mSkaterAssetManager.AreAllAssetsLoaded();
}

/**
  \brief Updates the skater models and checks whether all are unloaded.
  \return Whether all skater models are unloaded.
*/
// 0x82818AE0
#line 905
bool AISkaterManager::AreAllAssetsUnloaded()
{
    mSkaterAssetManager.Update();
    return mSkaterAssetManager.AreAllAssetsUnloaded();
}

/**
  \brief Removes every AI skater's player slot and unregisters its skater model.
*/
// 0x82822A40
#line 912
void AISkaterManager::UnregisterAllSkaters()
{
    Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();

    for (int playerID = 0; playerID < Sk8::PLAYER_COUNT; ++playerID)
    {
        if (Sk8::BE::IsAnAiPlayerType(players->GetPlayerType(playerID)))
        {
            const Schema::eMarqueeRecipe recipeId = players->GetPlayerCharacter(playerID);

            if (recipeId != Schema::eMarqueeRecipe_None)
            {
                mSkaterAssetManager.UnregisterSkaterRecipe(recipeId, players->GetPlayerPeerID(playerID));
                players->SetPlayerCharacter(playerID, Schema::eMarqueeRecipe_None);
            }

            players->RemovePlayer(playerID);
        }
    }
}

// 0x82822B18
#line 938
void AISkaterManager::FreeAllAssets()
{
    UnregisterAllSkaters();
    mSkaterAssetManager.FreeAllRecipees();
}

/**
  \brief Starts a game: records whether it is online and resets the update cycle, challenges and test skaters.
*/
// 0x82818B70
#line 946
void AISkaterManager::LoadGame()
{
    mInAnOnlineGame = TheSimulation::Get().IsNetworkGame();
    mUpdateCount = 0;
    mMinUpdateCountForNextModelSwap = 0;
    mInAnAiBasedChallege = false;
    mInAnAmbientSkaterChallenge = false;
    mHasChallengeAssetRequestOccured = false;
    mRequestedTestSkaterCount = 0;
    mNumTestSkaters = 0;

#line 958
    XCORE_ASSERT(mSkaterAssetManager.GetNumActiveAssets() == 0);
}

/**
  \brief Ends a game: unregisters the AI skaters, frees the skater models and the test elements, resets the state.
*/
// 0x82822B60
#line 984
void AISkaterManager::UnloadGame()
{
    FreeAllAssets();
    FreeUnloadGameElements();

    mUpdateCount = 0;
    mMinUpdateCountForNextModelSwap = 0;
    mInAnAiBasedChallege = false;
    mInAnAmbientSkaterChallenge = false;
    mRequestedTestSkaterCount = 0;
    mNumTestSkaters = 0;

    ResetDistanceCallbacks();
}

/**
  \return The ambient skater limit: the challenge's during an ambient skater challenge, else AI_Skater_Ambient
          kMaxAmbientSkaters.
*/
// 0x827FA3F8
#line 1000
unsigned int AISkaterManager::GetMaxAmbientSkaterCount() const
{
    if (mInAnAmbientSkaterChallenge)
    {
        return mMaxAmbientSkatersInAmbientChallenge;
    }

    return kMaxAmbientSkaters;
}

/**
  \brief Unspawns the ambient skaters beyond the unspawn distance from the camera, those over the limit, and all of
         them when ambient skaters are disabled.
*/
// 0x8282AB80
#line 1011
void AISkaterManager::UpdateAmbientSkatersUnspawning()
{
    int excessCount = GetAmbientSkaterCount() - GetMaxAmbientSkaterCount();
    const rw::math::vpu::Vector3 cameraPos = GetCameraReferencePos();
    const float unspawnDistanceSquared = kfUnspawnDist * kfUnspawnDist;
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const int skaterCount = skaterManager.GetCount();

    for (int i = 0; i < skaterCount; ++i)
    {
        Actor *actor = skaterManager.GetActor(i);

        if (actor->GetAIController() != NULL && actor->GetAIController()->GetClientType() == AC_AMBIENT)
        {
            const float distanceSquared = rw::math::vpu::MagnitudeSquared(cameraPos - actor->GetPosition());

            if (!kbEnableAmbientSkaters || distanceSquared > unspawnDistanceSquared || excessCount > 0)
            {
                UnspawnAISkater(actor->GetPlayerID());
                --excessCount;
            }
        }
    }
}

/**
  \brief The network peer ID of an AI skater.
  \param skaterID  The skater's player ID.
  \return          The peer ID.
*/
// 0x827FA430
#line 1051
__int64 AISkaterManager::GetPeerIDFromSkaterID(int skaterID)
{
    XCORE_ASSERT(skaterID > 0);
    const __int64 peerID = skaterID + kAIPeerIDOffset;
    XCORE_ASSERT(peerID != Sk8::Net::INVALID_PEERID);
    return peerID;
}

/**
  \brief Picks and registers the skater model of a new AI skater: a challenge skater gets the one its challenge
         requested, the others an unused loaded one.
  \param skaterID           The skater's player ID.
  \param peerID             Its peer ID.
  \param clientType         What the skater is used for.
  \param characterRecipeId  The model to use, or eMarqueeRecipe_None to pick one.
  \return                   The model.
*/
// 0x82822C08
#line 1061
Schema::eMarqueeRecipe AISkaterManager::SetupAssetForSkater(int skaterID, __int64 peerID, AIClientType clientType, Schema::eMarqueeRecipe characterRecipeId)
{
    if (characterRecipeId == Schema::eMarqueeRecipe_None)
    {
        if (clientType == AC_CHALLENGE)
        {
            characterRecipeId = TheSimulation::Get().GetChallengeSys().GetAIManager().GetCharacterRecipe(skaterID);

#line 1070
            XCORE_ASSERT_MSG(characterRecipeId != Schema::eMarqueeRecipe_None, "Challenge skater %d is requesting eMarqueeRecipe_None!\n", skaterID);
            XCORE_ASSERT_MSG(mSkaterAssetManager.HasRecipeBeenRequested(characterRecipeId), "Challenge skater %d attempting to use unrequested recipe %d!\n", skaterID, characterRecipeId);
        }
        else
        {
            characterRecipeId = mSkaterAssetManager.GetCurrentlyUnusedRecipeId(false);

#line 1078
            XCORE_ASSERT_MSG(characterRecipeId != Schema::eMarqueeRecipe_None, "%s skater has no free recipe!", (clientType == AC_AMBIENT) ? "Ambient" : "Test");
        }
    }

    char messageString[64];
    rw::core::stdc::Snprintf(messageString, sizeof(messageString), "[AI] Asset ID requested for skater %d: ", skaterID);
    SkaterAsset::OutputRecipeMessage(messageString, characterRecipeId);

    mSkaterAssetManager.RegisterSkaterRecipe(characterRecipeId, peerID, skaterID);
    return characterRecipeId;
}

/**
  \brief The index in the skater manager of the skater with a player ID.
  \param playerID  The player ID.
  \return          The index, or -1.
*/
// 0x82818C48
#line 1092
int GetSkaterArrayIndexFromPlayerID(int playerID)
{
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const int skaterCount = skaterManager.GetCount();

    for (int i = 0; i < skaterCount; ++i)
    {
        if (skaterManager.GetActor(i)->GetPlayerID() == playerID)
        {
            return i;
        }
    }

    return -1;
}

/**
  \brief Turns a challenge skater into an ambient skater on the best nearby ambient path; the skater is unspawned
         when that fails (locked model, too many ambient skaters, no path).
  \param skaterID  The skater's player ID.
  \return          Whether it was converted.
*/
// 0x8282AD90
#line 1111
bool AISkaterManager::ConvertToAmbientSkater(int skaterID)
{
    const Sk8::BE::PlayerType playerType = GetPlayersBackEnd()->GetPlayerType(skaterID);

#line 1116
    XCORE_ASSERT_MSG(playerType == Sk8::BE::PT_AI_Challenge, "Converting non-challenge (pt=%d) skater to ambient!?\n", playerType);

    const int skaterArrayIndex = GetSkaterArrayIndexFromPlayerID(skaterID);
    AIPATH_WARNING(skaterArrayIndex >= 0, "Couldn't find skater %d!?\n", skaterID);

    if (skaterArrayIndex >= 0)
    {
        Actor *actor = TheSimulation::Get().GetSkaterManager().GetActor(skaterArrayIndex);
        XCORE_ASSERT(actor != 0);
        AIController *aiController = (actor != NULL) ? actor->GetAIController() : NULL;
        XCORE_ASSERT(aiController != 0);

        if (aiController != NULL)
        {
            if (SkaterAssetManager::IsRecipeUnlocked(aiController->GetRecipeId()))
            {
                if (GetAmbientSkaterCount() < GetMaxAmbientSkaterCount())
                {
                    Sk8::AIPath::PathManager &pathManager = Sk8::AIPath::ThePathManager::Get();
                    Sk8::AIPath::PathQueryResult queryResults[10];
                    const unsigned int resultCount = pathManager.GetPathsInRadius(actor->GetPosition(), kMaxPathDistanceForAmbientConversion, queryResults, 10, Sk8::AIPath::ePathQueryTypeStart, NULL, pathManager.GetAmbientFilter());

                    if (resultCount != 0)
                    {
                        const unsigned int bestIndex = PickBestConvertToAmbientPath(queryResults, resultCount, skaterID);

                        if (bestIndex < resultCount)
                        {
                            const rw::math::vpu::Matrix44Affine spawnMatrix = queryResults[bestIndex].path->GetNode(queryResults[bestIndex].nodeIndex)->GetMatrix();

#line 1155
                            XCORE_PRINT("AiPath", "[AI] Convert to ambient on '%s' succeeded\n", aiController->GetSkaterProfileName());
                            ConvertSkaterToAmbient(spawnMatrix, skaterID);
                            return true;
                        }
                        else
                        {
#line 1163
                            XCORE_PRINT("AiPath", "[AI] Convert to ambient on '%s' failed - no appropriate path\n", aiController->GetSkaterProfileName());
                        }
                    }
                    else
                    {
#line 1168
                        XCORE_PRINT("AiPath", "[AI] Convert to ambient on '%s' failed - no nearby paths\n", aiController->GetSkaterProfileName());
                    }
                }
                else
                {
#line 1173
                    XCORE_PRINT("AiPath", "[AI] Convert to ambient on '%s' failed - too many ambient skaters already\n", aiController->GetSkaterProfileName());
                }
            }
            else
            {
#line 1178
                XCORE_PRINT("AiPath", "[AI] Convert to ambient on '%s' failed - skater isn't unlocked by progression yet\n", aiController->GetSkaterProfileName());
            }
        }
    }

    UnspawnAISkater(skaterID);
    return false;
}

/**
  \brief The player type of an AI client type.
  \param clientType  The client type.
  \return            The player type (PT_None for unknown types).
*/
// 0x827FA4D0
#line 1191
Sk8::BE::PlayerType PlayerTypeFromClientType(AIClientType clientType)
{
    switch (clientType)
    {
        case AC_AMBIENT:
            return Sk8::BE::PT_AI_Ambient;
        case AC_CHALLENGE:
            return Sk8::BE::PT_AI_Challenge;
        case AC_TEST:
        case AC_TEST_SCENARIO:
            return Sk8::BE::PT_AI_Test;
        case AC_PLAYER:
            return Sk8::BE::PT_Human;
        default:
#line 1209
            XCORE_ASSERT(0);
            return Sk8::BE::PT_None;
    }
}

/**
  \brief Makes a skater an ambient skater: new player type and AI controller (same model), teleported to a spawn
         matrix.
  \param spawnMatrix  Where the skater goes.
  \param skaterID     The skater's player ID.
*/
// 0x82818D50
#line 1216
void AISkaterManager::ConvertSkaterToAmbient(const rw::math::vpu::Matrix44Affine &spawnMatrix, int skaterID)
{
    Actor *actor = TheSimulation::Get().GetSkaterManager().FindByIndex(skaterID);

#line 1221
    XCORE_ASSERT(actor != 0);

    Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();
    const Schema::eMarqueeRecipe recipeId = actor->GetAIController()->GetRecipeId();
    const char *profileName = GetProfileNameFromRecipeId(recipeId);

    players->ConvertAiPlayerType(skaterID, Sk8::BE::PT_AI_Ambient);
    actor->CreateAiController(AC_AMBIENT, profileName);
    actor->GetAIController()->SetRecipeId(recipeId);
    actor->Teleport(spawnMatrix);
    actor->ReleaseForceBrake();
}

/**
  \brief Spawns an AI skater: takes the player slot (replacing an AI skater there), sets up its skater model and
         sends the spawn message.
  \param spawnMatrix        Where the skater appears.
  \param skaterID           The player ID.
  \param clientType         What the skater is used for.
  \param skaterProfileName  Its skater profile.
  \param characterRecipeId  Its model, or eMarqueeRecipe_None to pick one.
  \return                   Whether the skater was spawned (false when a human or another AI skater has the slot).
*/
// 0x82822DC0
#line 1235
bool AISkaterManager::SpawnAISkater(const rw::math::vpu::Matrix44Affine &spawnMatrix, int skaterID, AIClientType clientType, const char *skaterProfileName, Schema::eMarqueeRecipe characterRecipeId)
{
    XCORE_ASSERT((skaterID >= 0) && (skaterID < Sk8::PLAYER_COUNT));

    Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();
    Sk8::BE::PlayerType playerType = players->GetPlayerType(skaterID);

    if (Sk8::BE::IsAnAiPlayerType(playerType))
    {
#line 1244
        AIPATH_WARNING(0, "Spawning an AI Skater with a playerID (%d) - replacing existing AI Skater\n", skaterID);
        const Schema::eMarqueeRecipe oldRecipeId = players->GetPlayerCharacter(skaterID);
        mSkaterAssetManager.UnregisterSkaterRecipe(oldRecipeId, players->GetPlayerPeerID(skaterID));
        players->RemovePlayer(skaterID);
        playerType = players->GetPlayerType(skaterID);
    }

    if (playerType == Sk8::BE::PT_None)
    {
        const __int64 peerID = GetPeerIDFromSkaterID(skaterID);
        players->CreatePlayer(skaterID, PlayerTypeFromClientType(clientType), peerID);

        const Schema::eMarqueeRecipe recipeId = SetupAssetForSkater(skaterID, peerID, clientType, characterRecipeId);
        players->SetPlayerCharacter(skaterID, recipeId);

        cMsgSpawnAi msg(spawnMatrix, skaterID, clientType, recipeId, skaterProfileName);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);
        return true;
    }

#line 1272
    XCORE_ASSERT_MSG(!Sk8::BE::IsAnAiPlayerType(playerType), "Spawn request for AI Skater (playerID = %d) IGNORED as an AI skater already exists with this id!\n", skaterID);
    XCORE_ASSERT_MSG(playerType != Sk8::BE::PT_Human, "Spawn request for AI Skater (playerID = %d) IGNORED as a HUMAN skater already exists with this id!\n", skaterID);
    return false;
}

/**
  \brief Unspawns an AI skater: sends the unspawn message, unregisters its skater model and frees its player slot.
  \param skaterID  The player ID.
*/
// 0x82823128
#line 1281
void AISkaterManager::UnspawnAISkater(int skaterID)
{
    Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();
    const Sk8::BE::PlayerType playerType = players->GetPlayerType(skaterID);

    if (Sk8::BE::IsAnAiPlayerType(playerType))
    {
        cMsgUnspawnAi msg(skaterID);
        TheSimulation::Get().GetBroadcaster().SendMsg(msg);

        const Schema::eMarqueeRecipe recipeId = players->GetPlayerCharacter(skaterID);
        mSkaterAssetManager.UnregisterSkaterRecipe(recipeId, players->GetPlayerPeerID(skaterID));
        players->SetPlayerCharacter(skaterID, Schema::eMarqueeRecipe_None);
        players->RemovePlayer(skaterID);
    }
    else
    {
#line 1298
        AIPATH_WARNING((playerType != Sk8::BE::PT_None), "Unspawn request for AI Skater (playerID = %d) IGNORED as no skater with this id exists!\n", skaterID);
        XCORE_ASSERT_MSG(playerType != Sk8::BE::PT_Human, "Unspawn request for AI Skater (playerID = %d) IGNORED as this is a human skater!\n", skaterID);
    }
}

/**
  \brief Updates the test skaters: spawning, then behaviors.
*/
// 0x82830C38
#line 1304
void AISkaterManager::UpdateTestSkaters()
{
    UpdateTestSkatersSpawning();
    UpdateTestSkatersBehaviors();
}

/**
  \brief Brings the test skaters to the requested count: unspawns the extra ones at once, spawns one more per update
         once all skater models are loaded.
*/
// 0x8282B1A0
#line 1311
void AISkaterManager::UpdateTestSkatersSpawning()
{
    const unsigned int numTestSkaters = GetTestSkaterCount();

    XCORE_ASSERT(numTestSkaters == mNumTestSkaters);

    if (mRequestedTestSkaterCount < mNumTestSkaters)
    {
        UnspawnAITestSkaters(mNumTestSkaters - mRequestedTestSkaterCount);
        mNumTestSkaters = mRequestedTestSkaterCount;
    }

    if (mSkaterAssetManager.AreAllAssetsLoaded() && mRequestedTestSkaterCount > mNumTestSkaters
        && mSkaterAssetManager.GetCurrentlyUnusedRecipeId(false) != Schema::eMarqueeRecipe_None
        && SpawnAITestSkater(mNumTestSkaters))
    {
        ++mNumTestSkaters;
    }
}

/**
  \brief Spawns a test skater next to the local skater, on a 3 x 3 grid by its index.
  \param testIndex  The test skater's index.
  \return           Whether it was spawned.
*/
// 0x82823348
#line 1342
bool AISkaterManager::SpawnAITestSkater(int testIndex)
{
    const Actor *localActor = TheSimulation::Get().GetSkaterManager().GetLocal();
    rw::math::vpu::Vector3 spawnPos = localActor->GetPosition();
    float xOffset = 0.0f;
    float zOffset = 0.0f;

    if (testIndex < 3)
    {
        xOffset = -AI_TEST_SKATER_SPACING;
    }
    else if (testIndex < 6)
    {
        xOffset = AI_TEST_SKATER_SPACING;
    }

    if (testIndex % 3 == 0)
    {
        zOffset = -AI_TEST_SKATER_SPACING;
    }
    else if (testIndex % 3 == 1)
    {
        zOffset = AI_TEST_SKATER_SPACING;
    }

    spawnPos += rw::math::vpu::Vector3(xOffset, 0.0f, zOffset);

    rw::math::vpu::Matrix44Affine spawnMatrix = localActor->GetEffectiveTransform();
    spawnMatrix.Pos() = spawnPos;

    const int playerID = GetFirstUnusedPlayerIDForAI(0);
    if (playerID != -1)
    {
        const Schema::eMarqueeRecipe recipeId = mSkaterAssetManager.GetCurrentlyUnusedRecipeId(false);
        return SpawnAISkater(spawnMatrix, playerID, AC_TEST, GetProfileNameFromRecipeId(recipeId), recipeId);
    }

    return false;
}

/**
  \brief Unspawns test skaters.
  \param unspawnCount  How many.
*/
// 0x82823560
#line 1387
void AISkaterManager::UnspawnAITestSkaters(unsigned int unspawnCount)
{
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const int skaterCount = skaterManager.GetCount();

    for (int i = 0; i < skaterCount; ++i)
    {
        Actor *actor = skaterManager.GetActor(i);

        if (actor->GetAIController() != NULL && actor->GetAIController()->GetClientType() == AC_TEST)
        {
            UnspawnAISkater(actor->GetPlayerID());

            if (--unspawnCount == 0)
            {
                return;
            }
        }
    }

#line 1410
    XCORE_ASSERT_MSG(false, "No AI Test Skater found to unspawn!");
}

/**
  \brief Sets the test skaters' behavior: following the test path (branching at random on the universal filter
         path) or nothing.
*/
// 0x828236B0
#line 1413
void AISkaterManager::UpdateTestSkatersBehaviors()
{
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const int localIndex = skaterManager.GetLocalIndex();
    const int skaterCount = skaterManager.GetCount();

    for (int i = 0; i < skaterCount; ++i)
    {
        Actor *actor = skaterManager.GetActor(i);

        if (i != localIndex)
        {
            if (actor->GetAIController() != NULL && actor->GetAIController()->GetClientType() == AC_TEST)
            {
                AIController *aiController = actor->GetAIController();

                if (mTestAIFollowsPath)
                {
                    if (aiController->GetBehavior() == NULL)
                    {
                        FollowPathBehavior *behavior = static_cast<FollowPathBehavior *>(aiController->SetBehavior<FollowPathBehavior>());

                        if (mTestAIFilter == NULL)
                        {
                            mTestAIFilter = new (kMemCategory_AI, "AIPath::SingleFilter", EA::Allocator::MEM_PERM) Sk8::AIPath::SingleFilter(mTestAIPathID);
                        }

                        behavior->SetFilter(mTestAIFilter);

                        if (mTestAIPathID == Sk8::AIPath::ThePathManager::Get().GetUniversalFilterPathID())
                        {
                            behavior->SetBranchMode(PathFollowing::eBranchMode_BranchRandom);
                        }
                        else
                        {
                            behavior->SetBranchMode(PathFollowing::eBranchMode_DoNotBranch);
                        }
                    }
                }
                else
                {
                    aiController->ClearBehavior();
                }
            }
        }
    }

    mTestAIUpdated = true;
}

/**
  \brief Sets how many test skaters to have.
  \param count  The count.
*/
// 0x827FA5C0
#line 1477
void AISkaterManager::SetTestAICount(int count)
{
    XCORE_ASSERT(((count >= 0) && (count < Net::MAX_GAME_PLAYERS)));
    mRequestedTestSkaterCount = count;
}

/**
  \brief Whether the test skaters follow a path.
  \param id  The path.
  \return    Whether they follow that path.
*/
// 0x827FA638
#line 1483
bool AISkaterManager::IsTestAIFollowingPath(const Sk8::AIPath::AIPathID &id)
{
    return mTestAIFollowsPath && id == mTestAIPathID;
}

/**
  \brief Makes the test skaters follow a path (their behaviors are set on the next update).
  \param id  The path.
*/
// 0x827FA6B8
#line 1488
void AISkaterManager::SetTestAIToFollowPath(const Sk8::AIPath::AIPathID &id)
{
    mTestAIFollowsPath = true;
    mTestAIUpdated = false;
    mTestAIPathID = id;
}

// 0x827FA6E0
#line 1495
void AISkaterManager::SetTestAIToIgnorePath()
{
    mTestAIFollowsPath = false;
}

/**
  \brief Whether a skater's AI follows a path.
  \param playerID  The skater.
  \param id        The path (a filter ID).
  \return          Whether its behavior is a follow path behavior on a path matching id.
*/
// 0x82818EA8
#line 1500
bool AISkaterManager::IsPlayerFollowingPath(int playerID, const Sk8::AIPath::AIPathID &id)
{
    Actor *actor = TheSimulation::Get().GetSkaterManager().GetActor(playerID);

    if (actor != NULL)
    {
        AIController *aiController = actor->GetAIController();

        if (aiController != NULL)
        {
            Behavior *behavior = aiController->GetBehavior();

            if (behavior != NULL && behavior->GetID() == FollowPathBehavior::GetIDStatic())
            {
                return aiController->GetPathController()->GetPathID().CompareAgainstFilter(id);
            }
        }
    }

    return false;
}

/**
  \brief Makes a skater follow a path with a follow path behavior (creating its AI controller if it has none).
  \param playerID  The skater.
  \param follow    Unused.
  \param id        The path.
*/
// 0x828238E0
#line 1522
void AISkaterManager::SetPlayerToFollowPath(int playerID, bool follow, const Sk8::AIPath::AIPathID &id)
{
    Actor *actor = TheSimulation::Get().GetSkaterManager().GetActor(playerID);

    if (actor != NULL)
    {
        if (actor->GetAIController() == NULL)
        {
            actor->CreateAiController(AC_PLAYER, NULL);
        }

        FollowPathBehavior *behavior = static_cast<FollowPathBehavior *>(actor->GetAIController()->SetBehavior<FollowPathBehavior>());
        behavior->SetPathID(id);
        // The universal filter path stands for every path: branch at random.
        if (id == Sk8::AIPath::ThePathManager::Get().GetUniversalFilterPathID())
        {
            behavior->SetBranchMode(PathFollowing::eBranchMode_BranchRandom);
        }
        else
        {
            behavior->SetBranchMode(PathFollowing::eBranchMode_DoNotBranch);
        }
    }
}

/**
  \brief Removes a skater's AI controller.
  \param playerID  The skater.
*/
// 0x82818FC8
#line 1551
void AISkaterManager::SetPlayerToIgnorePath(int playerID)
{
    Actor *actor = TheSimulation::Get().GetSkaterManager().GetActor(playerID);

    if (actor != NULL && actor->GetAIController() != NULL)
    {
        actor->DestroyAiController();
    }
}

/**
  \return The first free player ID, or -1.
*/
// 0x827FA6F0
#line 1564
int AISkaterManager::GetFirstPlayerIDForAI() const
{
    const Sk8::BE::PlayersBackEnd *players = GetPlayersBackEnd();

    for (int playerID = 0; playerID < Sk8::PLAYER_COUNT; ++playerID)
    {
        if (players->GetPlayerType(playerID) == Sk8::BE::PT_None)
        {
            return playerID;
        }
    }

    return -1;
}

/**
  \return The number of skaters other than the local one that have an AI controller.
*/
// 0x82819088
#line 1580
unsigned int AISkaterManager::GetTotalAISkaterCount() const
{
    unsigned int count = 0;
    const int localIndex = TheSimulation::Get().GetSkaterManager().GetLocalIndex();

    for (int i = 0; i < static_cast<int>(TheSimulation::Get().GetSkaterManager().GetCount()); ++i)
    {
        const Actor *actor = TheSimulation::Get().GetSkaterManager().GetActor(i);

        if (actor->GetPlayerID() != localIndex && actor->GetAIController() != NULL)
        {
            ++count;
        }
    }

    return count;
}

/**
  \return How many more AI skaters there can be.
*/
// 0x82819260
#line 1606
unsigned int AISkaterManager::GetUnusedSkaterCount() const
{
    const unsigned int numAISkaters = GetTotalAISkaterCount();

#line 1609
    XCORE_ASSERT(numAISkaters <= mMaxAISkaters);
    return mMaxAISkaters - numAISkaters;
}

/**
  \return The game camera's position, where ambient skaters spawn and unspawn around.
*/
// 0x828192C8
#line 1613
rw::math::vpu::Vector3 AISkaterManager::GetCameraReferencePos() const
{
    return TheSimulation::Get().GetCameraManager().GetCamera(Camera::CameraManager::eCameraID_Game)->GetPosition();
}

/**
  \brief Whether a skater's AI is on a path.
  \param id  The path.
  \return    Whether a path controller follows that path.
*/
// 0x82819388
#line 1620
bool AISkaterManager::IsAIPathBeingUsed(const Sk8::AIPath::AIPathID &id)
{
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const int skaterCount = skaterManager.GetCount();

    for (int i = 0; i < skaterCount; ++i)
    {
        Actor *actor = skaterManager.GetActor(i);

        if (actor->GetAIController() != NULL && id == actor->GetAIController()->GetPathController()->GetPathID())
        {
            return true;
        }
    }

    return false;
}

/**
  \brief Updates the test scenario.
*/
// 0x827FA778
#line 1645
void AISkaterManager::UpdateTestScenarios()
{
    if (mTestScenario != NULL)
    {
        mTestScenario->Update(kUpdateTime);
    }
}

/**
  \brief Registers a callback: a cMsgPlayerRadiusEnter/Exit message when a skater comes within or leaves a
         distance of the local skater.
  \param skaterID  The skater.
  \param distance  The distance.
  \return          The callback's ID (for UnregisterSkaterDistanceCallbackMessage).
*/
// 0x827FA7B0
#line 1653
int AISkaterManager::RegisterSkaterDistanceCallbackMessage(int skaterID, float distance)
{
    CallbackID id = 0;

    while (mSkaterDistanceCallbacks[id].skaterID != -1)
    {
        ++id;

        if (id >= mMaxSkaterDistanceCallbacks)
        {
#line 1665
            XCORE_ASSERT_MSG(false, "Increase mMaxSkaterDistanceCallbacks.");
            break;
        }
    }

    mSkaterDistanceCallbacks[id].boundaryDistSqr = distance * distance;
    mSkaterDistanceCallbacks[id].skaterID = skaterID;
    mSkaterDistanceCallbacks[id].distSqrPrevious = -1.0f;
    return id;
}

/**
  \brief Unregisters a skater distance callback.
  \param id  The callback's ID.
*/
// 0x827FA880
#line 1674
void AISkaterManager::UnregisterSkaterDistanceCallbackMessage(int id)
{
    mSkaterDistanceCallbacks[id].skaterID = -1;
}

/**
  \brief Sends the skater distance callbacks: cMsgPlayerRadiusEnter when a skater came within its distance of the
         local skater since the last update, cMsgPlayerRadiusExit when it left.
*/
// 0x82823A78
#line 1681
void AISkaterManager::UpdateSkaterDistanceCallbackMessages()
{
    Simulation &simulation = TheSimulation::Get();
    SkaterManager &skaterManager = simulation.GetSkaterManager();
    const int localIndex = skaterManager.GetLocalIndex();
    const int skaterCount = skaterManager.GetCount();

    if ((localIndex >= 0) && (localIndex < Net::MAX_GAME_PLAYERS))
    {
        const Actor *localActor = simulation.GetSkaterManager().FindByIndex(localIndex);

        if (localActor != NULL)
        {
            const rw::math::vpu::Vector3 playerPos = localActor->GetPosition();

            for (unsigned int i = 0; i < mMaxSkaterDistanceCallbacks; ++i)
            {
                SkaterDistanceCallbackRecord &record = mSkaterDistanceCallbacks[i];
                const int skaterID = record.skaterID;

                if (skaterID < skaterCount && skaterID != -1)
                {
                    const float boundaryDistSqr = record.boundaryDistSqr;
                    const Actor *actor = skaterManager.FindByIndex(skaterID);

                    if (actor != NULL)
                    {
                        const rw::math::vpu::Vector3 actorPos = actor->GetPosition();
                        const float distSqr = rw::math::vpu::MagnitudeSquared(actorPos - playerPos);
                        const float distSqrPrevious = record.distSqrPrevious;

                        // The first update after registering only records the distance.
                        if (distSqrPrevious != -1.0f)
                        {
                            if (distSqr > boundaryDistSqr && distSqrPrevious <= boundaryDistSqr)
                            {
                                cMsgPlayerRadiusExit msg(boundaryDistSqr, skaterID);
                                TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                            }
                            else if (distSqr <= boundaryDistSqr && distSqrPrevious > boundaryDistSqr)
                            {
                                cMsgPlayerRadiusEnter msg(boundaryDistSqr, skaterID);
                                TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(msg);
                            }
                        }

                        record.distSqrPrevious = distSqr;
                    }
                }
            }
        }
    }
}

/**
  \brief The distance between two skaters.
  \param skaterID1  The first skater's index.
  \param skaterID2  The second skater's index.
  \return           The distance, or -1 when a skater is missing.
*/
// 0x828194E0
#line 1753
float AISkaterManager::GetDistanceBetweenSkaters(const int skaterID1, const int skaterID2) const
{
    const SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const Actor *actor1 = skaterManager.GetActor(skaterID1);
    const Actor *actor2 = skaterManager.GetActor(skaterID2);

#line 1760
    XCORE_ASSERT(actor1 != 0);
    XCORE_ASSERT(actor2 != 0);

    if (actor1 == NULL || actor2 == NULL)
    {
        return -1.0f;
    }

    return rw::math::vpu::Magnitude(actor1->GetPosition() - actor2->GetPosition());
}

// 0x827FA8A0
#line 1774
bool AISkaterManager::AreAmbientSkatersEnabled()
{
    return kbEnableAmbientSkaters;
}

/**
  \brief CheckForAiObservingEvent callback: the AI skater saw a skater wipe out.
  \param aiOut               The observer's AI output.
  \param observedActorIndex  The skater that wiped out.
  \param eventData           Unused.
*/
// 0x827FA8C0
#line 1780
void AISkaterManager::WipeoutObservedEvent(AIOut *aiOut, unsigned int observedActorIndex, void *eventData)
{
    aiOut->GetAudio()->SetWipeoutSeen(true);
    aiOut->GetAudio()->SetWipeoutSeenActorIndex(observedActorIndex);
}

/**
  \brief CheckForAiObservingEvent callback: the AI skater saw a skater respawn.
  \param aiOut               The observer's AI output.
  \param observedActorIndex  The skater that respawned.
  \param eventData           Unused.
*/
// 0x827FA908
#line 1787
void AISkaterManager::RespawnObservedEvent(AIOut *aiOut, unsigned int observedActorIndex, void *eventData)
{
    aiOut->GetAudio()->SetRespawnSeen(true);
    aiOut->GetAudio()->SetRespawnSeenActorIndex(observedActorIndex);
}

// 0x827FA950
#line 1797
TrickObservedEventData::TrickObservedEventData(int trickScore)
: mTrickScore(trickScore)
{
}

/**
  \brief CheckForAiObservingEvent callback: the AI skater saw a skater land a big trick.
  \param aiOut               The observer's AI output.
  \param observedActorIndex  The skater that did the trick.
  \param eventData           The TrickObservedEventData with the trick's score.
*/
// 0x827FA960
#line 1805
void AISkaterManager::TrickObservedEvent(AIOut *aiOut, unsigned int observedActorIndex, void *eventData)
{
    aiOut->GetAudio()->SetBigTrickSeen(true);
    aiOut->GetAudio()->SetBigTrickSeenActorIndex(observedActorIndex);
    aiOut->GetAudio()->SetBigTrickSeenScore(static_cast<TrickObservedEventData *>(eventData)->mTrickScore);
}

/**
  \brief Calls an event callback for every AI skater that can see a skater.
  \param observedActorIndex  The observed skater's index.
  \param observedActor       The observed skater.
  \param eventFunction       The callback.
  \param eventData           Its data.
*/
// 0x828196D0
#line 1815
void AISkaterManager::CheckForAiObservingEvent(unsigned int observedActorIndex, Sk8::Actor *observedActor, void (*eventFunction)(AIOut *, unsigned int, void *), void *eventData)
{
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();

    for (unsigned int i = 0; i < skaterManager.GetCount(); ++i)
    {
        if (i != observedActorIndex)
        {
            Actor *actor = skaterManager.GetActor(i);
            AIController *aiController = actor->GetAIController();

            if (aiController != NULL && actor->CanSeeSkater(observedActor))
            {
                eventFunction(aiController->GetWriteableAIOut(), observedActorIndex, eventData);
            }
        }
    }
}

/**
  \brief Tells the AI skaters who saw a skater wipe out, respawn or bank a big trick (one of at least scoring2_general
         MinimumBankedPointsForBigTrick points); an AI skater that banked one records it as completed.
*/
// 0x82819810
#line 1840
void AISkaterManager::UpdateAudioEvents()
{
    const int minimumBankedPointsForBigTrick = TheGlobalAttributeCollection::Get().scoring2_general_default->MinimumBankedPointsForBigTrick();
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const unsigned int skaterCount = skaterManager.GetCount();

    for (unsigned int i = 0; i < skaterCount; ++i)
    {
        Actor *actor = skaterManager.GetActor(i);

        if (actor != NULL)
        {
            AIController *aiController = actor->GetAIController();
            AIOut *aiOut = (aiController != NULL) ? aiController->GetWriteableAIOut() : NULL;
            const Sk8::Physics::PhysOut *physOut = actor->GetPhysOut();

            if (GetPhysOutVar(physOut, Audio, JustWipedOut))
            {
                CheckForAiObservingEvent(i, actor, WipeoutObservedEvent, NULL);
            }

            if (GetPhysOutVar(physOut, Audio, JustRespawned))
            {
                CheckForAiObservingEvent(i, actor, RespawnObservedEvent, NULL);
            }

            const int bankedPoints = GetPhysOutVar(physOut, Scoring2, BankedPointChangeThisFrame);
            if (bankedPoints > minimumBankedPointsForBigTrick)
            {
                TrickObservedEventData trickObservedEventData(bankedPoints);
                CheckForAiObservingEvent(i, actor, TrickObservedEvent, &trickObservedEventData);

                if (aiOut != NULL)
                {
                    aiOut->GetAudio()->SetBigTrickCompleted(true);
                    aiOut->GetAudio()->SetBigTrickScore(bankedPoints);
                }
            }
        }
    }
}

/**
  \brief Updates the debug displays: test obstacles, spawn zones, skater models.
*/
// 0x82823D48
#line 1887
void AISkaterManager::DebugUpdate()
{
    mTestObstacleManager.Update();
    DrawSpawnZones();
    mSkaterAssetManager.DebugDraw();
}

// 0x827FA9C0
#line 1894
void AISkaterManager::SetDrawSpawnZones(bool draw)
{
    mDrawSpawnZones = draw;
}

/**
  \brief Draws the spawn (green) and unspawn (red) distances around the local skater, when switched on.
*/
// 0x82819A68
#line 1899
void AISkaterManager::DrawSpawnZones()
{
    if (mDrawSpawnZones)
    {
        Sk8::Debug::DebugOverlayScope scoped(this, Sk8::Debug::DebugOverlayScope::ET_Always);
        const int localIndex = TheSimulation::Get().GetSkaterManager().GetLocalIndex();
        const Actor *localActor = TheSimulation::Get().GetSkaterManager().GetActor(localIndex);
        Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();

        debugOverlay.DrawCircle(localActor->GetPosition(), kfSpawnMinDist, kSpawnZoneCircleSlices, xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
        debugOverlay.DrawCircle(localActor->GetPosition(), kfSpawnMaxDist, kSpawnZoneCircleSlices, xcore::tRGBA::kGreen, xcore::tRGBA::kTransparent, 1);
        debugOverlay.DrawCircle(localActor->GetPosition(), kfUnspawnDist, kSpawnZoneCircleSlices, xcore::tRGBA::kRed, xcore::tRGBA::kTransparent, 1);
    }
}

/**
  \brief Juice command: loads a skater model at once (waiting for it) and registers it so that it stays loaded.
  \param marqueeRecipeId  The model.
*/
// 0x82823D98
#line 1920
void AISkaterManager::JuiceChangeSkaterModel(Schema::eMarqueeRecipe marqueeRecipeId)
{
    mSkaterAssetManager.LoadSkaterRecipe(marqueeRecipeId);

    while (!mSkaterAssetManager.AreAllAssetsLoaded())
    {
        mSkaterAssetManager.Update();
    }

    mSkaterAssetManager.RegisterSkaterRecipe(marqueeRecipeId, Sk8::Net::INVALID_PEERID, 0);
}

/**
  \brief Juice command: frees a skater model.
  \param marqueeRecipeId  The model, or eMarqueeRecipe_None for none.
*/
// 0x828085C8
#line 1933
void AISkaterManager::JuiceFreeSkaterRecipe(Schema::eMarqueeRecipe marqueeRecipeId)
{
    if (marqueeRecipeId != Schema::eMarqueeRecipe_None)
    {
        mSkaterAssetManager.FreeSkaterRecipe(marqueeRecipeId);
    }
}

} // namespace AI
} // namespace Sk8
