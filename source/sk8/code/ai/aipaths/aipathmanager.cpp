// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path manager: the path database (paths by AIPathID, through path aliases), loading from XML files and
/// binary path packages, path recording, spatial path queries, preprocessing (branches between paths), unique
/// IDs and debug drawing.

#include "aipathmanager.h"

#include "aipath.h"
#include "aipathalias.h"
#include "aipathdebug.h"
#include "aipatheditor.h"
#include "aipathnode.h"
#include "aipathpreprocessor.h"
#include "aipathrecording.h"
#include "aipathxmlreader.h"
#include "ai/skater/aiskatermanager.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "assman/asset.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "fesl/date.h"
#include "input/inputsk8.h"
#include "main/sk8appman.h"
#include "pegasus/aipathdata.h"
#include "presentation/presentation.h"
#include "rw/core/filesys/directory.h"
#include "rw/math/random.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"

#include <stdio.h>
#include <string.h>
#include <winsockx.h>
#include <xtl.h>

// The attribute collection "default" (Attrib::StringToKey("default")).
#define AIPATH_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

// The data root the path file names are made under.
#define AIPATH_DATA_DIRECTORY "data\\"

namespace Sk8 {
namespace AIPath {

enum
{
    kMaxRecordedNodes = 256,        ///< Nodes the current recording holds.
    kMaxMatchingPaths = 40,         ///< Paths GetAIPathIDMatchingTrickPattern picks from.
};

#line 50
static cVarFloatRef kfMaxPathDrawDist("AI_Path", "kfMaxPathDrawDist", "Maximum draw distance for paths", 100.0, 0.0, 1000.0, NULL);
static cVarIntRef kMaxPathDrawCalls("AI_Path", "kMaxPathDrawCalls", "Maximum draw calls per frame for paths", 1800, 0, 10000, NULL);
static cVarBoolRef kbIsPathStatisticsDrawingEnabled("AI_Path", "kbIsPathStatisticsDrawingEnabled", "Show path statistics", false, NULL);
static cVarBoolRef kbAmbientPathStreaming("AI_Path", "kbAmbientPathStreaming", "Enable ambient path streaming", true, NULL);
static cVarBoolRef kbStaticPathBinaryLoading("AI_Path", "kbStaticPathBinaryLoading", "Enable static path binary loading", true, NULL);
static cVarBoolRef kbIsAiPathDrawingEnabled("AI_Path", "kbIsAiPathDrawingEnabled", "Enable Path Drawing", false, NULL);
static cVarBoolRef kbIsAiPathDebugInfoEnabled("AI_Path", "kbIsAiPathDebugInfoEnabled", "Enable Path Debug Info", false, NULL);

/**
    \brief Debug test of the AIPathID name parser: prints a name and the friendly string of the ID made from it.
    \param nameIn  The path name.
*/
// 0x8281ED90
#line 60
void TestAIPathIDConstructor(const char *nameIn)
{
    const AIPathID id(nameIn);
    char nameOut[64];
    id.GetFriendlyString(nameOut, sizeof(nameOut), false);
    XCORE_SPAM("AIPathID test:  in = %s, out = %s\n", nameIn, nameOut);
}

/**
    \brief Makes the manager: an empty path database, the universal (all wildcards) and ambient filters, the
           path editor, and the MAC address for unique IDs.
*/
// 0x828360C0
#line 79
PathManager::PathManager()
    : cSimAssetLoader(256)
    , mCurrentRecording(NULL)
    , mRecordingPlayerID(0)
    , mIsRecording(false)
    , mStartRecordingRequestMade(false)
    , mPathCount(0)
    , mUniversalFilterPathID(Sk8::Challenge::PP_WILDCARD, Sk8::Challenge::PR_WILDCARD, 0, Sk8::Challenge::CT_WILDCARD, 0, "*", 0xFFFF)
    // AIPathID(ProgressionPath) tests the ID's first byte before anything set it (binary bug, kept): when
    // it happens to be 0 (ambient) the rest is cleared, otherwise the temporary keeps its stack bytes.
    , mAmbientFilter(AIPathID(Sk8::Challenge::PP_WILDCARD_AMBIENT_ONLY))
    , mBinaryLoadCount(0)
    , mScoring2_states(AIPATH_COLLECTION_DEFAULT, 0)
#line 80
{
    mAmbientFilterPathID.SetProgressionPath(Sk8::Challenge::PP_WILDCARD_AMBIENT_ONLY);
    mPathCountIncludingAlias = 0;
    mCurrentSelectedPathIndex = 0;
    mStaticPathsAssetID = assman::kNullAssetID;
    mPathEditor = new (kMemCategory_AI, "AIPath::PathEditor", EA::Allocator::MEM_PERM) PathEditor;
    mSelectedDebugPlayerID = -1;
    mIsFullDebugInfoEnabled = false;
    mUseCurvedPathDrawing = false;
    mShowDebugInfoForAllActors = false;
    mUIDCounter = 0;
    mLastUNIXTime = 0;
    mMACAddressAssigned = false;
    UpdateMACAddress();
}

// 0x82835008
#line 98
PathManager::~PathManager()
{
    Shutdown();
    delete mPathEditor;
}

/**
    \brief Makes the recording buffer and loads the ambient paths (once).
*/
// 0x8283A480
#line 106
void PathManager::Initialize()
{
    if (mCurrentRecording == NULL)
    {
        mCurrentRecording = new (kMemCategory_AI, "AIPath::PathRecording", EA::Allocator::MEM_PERM) PathRecording(kMaxRecordedNodes, ePathRecordingDetailNormal);
        LoadAmbientPaths();
    }
}

/**
    \brief Frees the recording and every path alias. The map keeps its (dangling) entries, as in the binary.
*/
// 0x8282F0D8
#line 118
void PathManager::Shutdown()
{
    delete mCurrentRecording;
    mCurrentRecording = NULL;

    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        delete it->second;
    }

    mPathCount = 0;
    mPathCountIncludingAlias = 0;
}

// 0x827F5668
#line 135
bool PathManager::IsPathDrawingEnabled() const
{
    return kbIsAiPathDrawingEnabled;
}

// 0x827F5688
#line 141
void PathManager::SetPathDrawingEnabled(bool isPathDrawingEnabled)
{
    kbIsAiPathDrawingEnabled.Set(isPathDrawingEnabled);
}

// 0x827F5698
#line 149
bool PathManager::IsDebugInfoEnabled() const
{
    return kbIsAiPathDebugInfoEnabled;
}

// 0x827F56B8
#line 155
void PathManager::SetDebugInfoEnabled(bool isDebugInfoEnabled)
{
    kbIsAiPathDebugInfoEnabled.Set(isDebugInfoEnabled);
}

// 0x827F56C8
#line 163
void PathManager::ResetPath()
{
    mCurrentRecording->Reset();
}

/**
    \brief Starts recording a path for a player (the recording starts empty).
*/
// 0x827F56F8
#line 169
void PathManager::StartRecording(int playerID)
{
    XCORE_ASSERT(!mIsRecording);
    ResetPath();
    mIsRecording = true;
    mRecordingPlayerID = playerID;
    mStartRecordingRequestMade = true;
}

/**
    \brief Stops recording (warns when another player asks).
*/
// 0x827F57A8
#line 180
void PathManager::StopRecording(int playerID)
{
    XCORE_ASSERT(mIsRecording);
    AIPATH_WARNING((playerID == mRecordingPlayerID), "StopRecording() - playerID mismatch (%d != %d)", playerID, mRecordingPlayerID);
    mIsRecording = false;
}

// 0x827F5890
#line 189
void PathManager::ClearRecording()
{
    mIsRecording = false;
    ResetPath();
}

// 0x827F58D0
#line 196
void PathManager::ToggleRecording(int playerID)
{
    if (mIsRecording)
    {
        StopRecording(playerID);
    }
    else
    {
        StartRecording(playerID);
    }
}

/**
    \brief Adds a path to the database and computes its bounding box.
*/
// 0x828364D0
#line 209
void PathManager::StorePath(Path *path)
{
    AddPathToDatabase(path);
    PathPreProcessor::ComputeBoundingVolume(path);
}

/**
    \brief Takes one path out of its alias; the alias goes with its last path.
*/
// 0x8282F2B8
#line 216
void PathManager::RemovePathFromDatabase(Path *path)
{
    const AIPathID &id = path->GetID();
    PathMap::iterator it = mPathMap.find(id);
    if (it != mPathMap.end())
    {
        AIPathAlias *pathAlias = it->second;
        if (pathAlias->RemoveAIPath(path))
        {
            // The assert does the erase (asserts are always on in this build).
#line 227
            XCORE_ASSERT(mPathMap.erase( id ));
            delete pathAlias;
            --mPathCount;
        }

        --mPathCountIncludingAlias;
    }
}

/**
    \brief Takes an ID out of the database with all the paths of its alias.
*/
// 0x8282F3F0
#line 237
void PathManager::RemovePathsFromDatabase(AIPathID id)
{
    PathMap::iterator it = mPathMap.find(id);
    if (it != mPathMap.end())
    {
        AIPathAlias *pathAlias = it->second;
        mPathCountIncludingAlias -= pathAlias->GetNumAIPaths();

        // The assert does the erase (asserts are always on in this build).
#line 247
        XCORE_ASSERT(mPathMap.erase( id ));
        delete pathAlias;
        --mPathCount;
    }
}

/**
    \brief Adds a path to the alias of its ID (a new alias for a new ID).
*/
// 0x828350D8
#line 255
void PathManager::AddPathToDatabase(Path *path)
{
    XCORE_ASSERT(path->GetID() != AIPathID::GetNullID());

    AIPathAlias *pathAlias;
    PathMap::iterator it = mPathMap.find(path->GetID());
    if (it == mPathMap.end())
    {
        pathAlias = new (kMemCategory_AI, "AIPathAlias", EA::Allocator::MEM_PERM) AIPathAlias;
        mPathMap[path->GetID()] = pathAlias;
        ++mPathCount;
    }
    else
    {
        pathAlias = it->second;
    }

    ++mPathCountIncludingAlias;
    pathAlias->AddAIPath(path);

#line 279
    XCORE_ASSERT_MSG(GetAIPath(path->GetID()) != NULL, "Error storing, no path!");
    XCORE_ASSERT_MSG(GetAIPath(path->GetID())->GetID() == path->GetID(), "Error storing, id mismatch!");
}

/**
    \brief Whether the recording can be stored: not recording, and more than one node.
*/
// 0x827F58F8
#line 284
bool PathManager::CanStorePath() const
{
    return !mIsRecording && (mCurrentRecording->GetNodeCount() > 1);
}

// 0x82831BB0
#line 294
void PathManager::DoUpdate()
{
    mPathEditor->Update();
    Draw();
}

/**
    \brief The first path of an ID's alias.
    \return  The path, or NULL for an unknown ID.
*/
// 0x8281EE90
#line 301
Path *PathManager::GetAIPath(const AIPathID &id)
{
    PathMap::iterator it = mPathMap.find(id);
    if (it == mPathMap.end())
    {
        return NULL;
    }

    return it->second->GetAIPath();
}

// 0x8281EF28
#line 312
const Path *PathManager::GetAIPath(const AIPathID &id) const
{
    PathMap::const_iterator it = mPathMap.find(id);
    if (it == mPathMap.end())
    {
        return NULL;
    }

    return it->second->GetAIPath();
}

/**
    \brief Finds the paths within a radius of a position: from each path (its first alias path) the start
           node or the node nearest the position.
    \param queryResults     Receives the paths found (path, node, squared distance).
    \param maxQueryResults  The size of queryResults; the search stops when it is full.
    \param pathQueryType    Whether the start node or the nearest node counts.
    \param ignorePath       A path to leave out (may be NULL).
    \param filter           Only the paths it includes count (may be NULL).
    \return                 The number of results.
*/
// 0x82827A70
#line 324
unsigned int PathManager::GetPathsInRadius(const rw::math::vpu::Vector3 &pos, float radius, PathQueryResult *queryResults, unsigned int maxQueryResults, EPathQueryType pathQueryType, const Path *ignorePath, const IFilter *filter)
{
    PROFILE_FUNCTION();

    const float radiusSquared = radius * radius;
    unsigned int resultCount = 0;
    const PathMap::iterator itEnd = mPathMap.end();
    for (PathMap::iterator it = mPathMap.begin(); it != itEnd; ++it)
    {
        const Path *path = it->second->GetAIPath();
        if ((path == ignorePath) || ((filter != NULL) && !filter->IsPathIDIncluded(path->GetID())))
        {
            continue;
        }

        const int nodeIndex = (pathQueryType == ePathQueryTypeStart) ? 0 : path->GetNearestNodeIndex(pos);
        const float distanceSquared = rw::math::vpu::MagnitudeSquared(path->GetNode(nodeIndex)->GetPos() - pos);
        if (distanceSquared <= radiusSquared)
        {
            PathQueryResult &queryResult = queryResults[resultCount++];
            queryResult.distSqr = distanceSquared;
            queryResult.path = path;
            queryResult.nodeIndex = nodeIndex;
            if (resultCount == maxQueryResults)
            {
                break;
            }
        }
    }

    return resultCount;
}

/**
    \brief Finds the path nearest a position (its start node or its nearest node, by pathQueryType).
    \param queryResult  Receives the path, node and squared distance.
    \return             Whether a path was found.
*/
// 0x82827DC8
#line 370
bool PathManager::GetNearestPath(const rw::math::vpu::Vector3 &pos, PathQueryResult *queryResult, EPathQueryType pathQueryType, const Path *ignorePath, const IFilter *filter)
{
    PROFILE_FUNCTION();

    float nearestDistanceSquared = rw::math::fpu::MAX_FLOAT;
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        const Path *path = it->second->GetAIPath();
        if ((path == ignorePath) || ((filter != NULL) && !filter->IsPathIDIncluded(path->GetID())))
        {
            continue;
        }

        const int nodeIndex = (pathQueryType == ePathQueryTypeStart) ? 0 : path->GetNearestNodeIndex(pos);
        const float distanceSquared = rw::math::vpu::MagnitudeSquared(path->GetNode(nodeIndex)->GetPos() - pos);
        if (distanceSquared <= nearestDistanceSquared)
        {
            queryResult->distSqr = distanceSquared;
            queryResult->path = path;
            queryResult->nodeIndex = nodeIndex;
            nearestDistanceSquared = distanceSquared;
        }
    }

    return nearestDistanceSquared < rw::math::fpu::MAX_FLOAT;
}

/**
    \brief Finds the paths whose start node or nearest node (by pathQueryType) lies between two distances of
           a position.
    \param queryResults     Receives the paths found.
    \param maxQueryResults  The size of queryResults; the search stops when it is full.
    \return                 The number of results.
*/
// 0x82828138
#line 411
unsigned int PathManager::GetPathsInDistanceRange(const rw::math::vpu::Vector3 &pos, float minDistance, float maxDistance, PathQueryResult *queryResults, unsigned int maxQueryResults, EPathQueryType pathQueryType, const IFilter *filter)
{
    PROFILE_FUNCTION();

    const float minDistanceSquared = minDistance * minDistance;
    unsigned int resultCount = 0;
    const float maxDistanceSquared = maxDistance * maxDistance;
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        const Path *path = it->second->GetAIPath();
        if ((filter != NULL) && !filter->IsPathIDIncluded(path->GetID()))
        {
            continue;
        }

        const int nodeIndex = (pathQueryType == ePathQueryTypeStart) ? 0 : path->GetNearestNodeIndex(pos);
        const float distanceSquared = rw::math::vpu::MagnitudeSquared(path->GetNode(nodeIndex)->GetPos() - pos);
        if ((distanceSquared <= maxDistanceSquared) && (distanceSquared >= minDistanceSquared))
        {
            PathQueryResult &queryResult = queryResults[resultCount++];
            queryResult.distSqr = distanceSquared;
            queryResult.path = path;
            queryResult.nodeIndex = nodeIndex;
            if (resultCount == maxQueryResults)
            {
                break;
            }
        }
    }

    return resultCount;
}

/**
    \brief Loads every path file of data\aipaths\ that matches a file pattern (files of 128 bytes or less are
           skipped; paths already in memory are dropped), then preprocesses the progression path(s) loaded.
    \param fileSpec  The file pattern (e.g. "am_*.xml").
*/
// 0x82836518
#line 454
void PathManager::LoadPathsUsingWildcards(const char *fileSpec)
{
    char filename[128];
    Path::GetFullFilename(filename, sizeof(filename), NULL, NULL, ePathDiskLocationRead);
    rw::core::filesys::DirectoryEntry directoryEntry(filename, fileSpec);

    // How many progression paths the loaded paths belong to (one: preprocess only that one).
    int progressionPathCount = 0;
    Sk8::Challenge::ProgressionPath lastProgressionPath = Sk8::Challenge::PP_COUNT;
    const int pathCountBefore = mPathCount;
    while (directoryEntry.IsValid())
    {
        if (directoryEntry.GetSize() > 128)
        {
            char fullFilename[128];
            Path::GetFullFilename(fullFilename, sizeof(fullFilename), directoryEntry.GetName(), NULL, ePathDiskLocationRead);

            XmlReader xmlReader;
            Path *path = xmlReader.Parse(fullFilename);
            if (path != NULL)
            {
                if (GetAIPath(path->GetID()) != NULL)
                {
#line 495
                    XCORE_PRINT("AiPath", "Path '%s' skipped as it's already in memory\n", fullFilename);
                    delete path;
                }
                else
                {
                    StorePath(path);
                    if ((progressionPathCount == 0) || (path->GetID().GetProgressionPath() != lastProgressionPath))
                    {
                        lastProgressionPath = path->GetID().GetProgressionPath();
                        ++progressionPathCount;
                    }
                }
            }
        }

        directoryEntry.GetNextFile();
    }

    DebugPrintPaths();
#line 508
    XCORE_PRINT("AiPath", "[AiPaths] Loaded %d paths matching '%s'\n", mPathCount - pathCountBefore, fileSpec);

    if (progressionPathCount == 1)
    {
        PreProcessPaths(lastProgressionPath);
    }
    else if (progressionPathCount > 1)
    {
        PreProcessPaths(Sk8::Challenge::PP_WILDCARD);
    }
}

/**
    \brief The first suffix that gives an ID no path file uses yet (in data\aipaths\ or data\aipaths\out\).
    \param id  The ID (its suffix is ignored).
    \return    The suffix.
*/
// 0x827F5960
#line 521
unsigned short PathManager::GenerateUniquePathIDSuffix(const AIPathID &id) const
{
    AIPathID newID(id);
    unsigned short suffix = 0;
    do
    {
        newID.SetSuffix(suffix);
        char friendlyString[64];
        newID.GetFriendlyString(friendlyString, sizeof(friendlyString), false);

        char filename[160];
        sprintf(filename, "%saipaths\\%s.xml", AIPATH_DATA_DIRECTORY, friendlyString);
        const bool readFileExists = rw::core::filesys::Exists(filename);
        sprintf(filename, "%saipaths\\out\\%s.xml", AIPATH_DATA_DIRECTORY, friendlyString);
        if (!rw::core::filesys::Exists(filename) && !readFileExists)
        {
            break;
        }

        ++suffix;
    }
    while (suffix < 0xFFFF);

#line 550
    XCORE_ASSERT_MSG(suffix != 0xFFFF, "Could not generate unique path ID suffix.");
    return suffix;
}

/**
    \brief Replaces the static paths with those of one challenge (its binary package, or its XML files).
*/
// 0x82836838
#line 560
void PathManager::LoadStaticChallengePaths(Sk8::Challenge::ProgressionPath progressionPath, Sk8::Challenge::ProgressionRank progressionRank, unsigned char progressionStep, Sk8::Challenge::ChallengeType challengeType, unsigned char challengeIndex)
{
    XCORE_PRINT("AiPath", "[AI] PathManager::LoadStaticChallengePaths()\n");
    UnloadStaticPaths();

    AIPathID id;
    id.SetProgressionPath(progressionPath);
    id.SetProgressionRank(progressionRank);
    id.SetProgressionStep(progressionStep);
    id.SetChallengeType(challengeType);
    id.SetChallengeIndex(challengeIndex);

    char filespec[128];
    id.GetFriendlyString(filespec, 64, true);
    if (kbStaticPathBinaryLoading)
    {
        LoadBinaryPathPackage(filespec);
    }
    else
    {
        strcat(filespec, "*.xml");
        LoadPathsUsingWildcards(filespec);
    }
}

/**
    \brief Unloads the static (non-ambient) paths: the binary package, or each XML path.
*/
// 0x8282F510
#line 591
void PathManager::UnloadStaticPaths()
{
    if (kbStaticPathBinaryLoading)
    {
        if (mStaticPathsAssetID != assman::kNullAssetID)
        {
            UnloadArenaAsset(mStaticPathsAssetID, NULL);
            mStaticPathsAssetID = assman::kNullAssetID;
        }
    }
    else
    {
        for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end();)
        {
            // Step on first: the removal erases the entry.
            const Path *path = it->second->GetAIPath();
            ++it;
            if ((path->GetID().GetProgressionPath() != Sk8::Challenge::PP_AMBIENT) && !IsBinaryPath(path->GetID()))
            {
                RemovePathsFromDatabase(path->GetID());
            }
        }
    }
}

/**
    \brief Starts loading a challenge's binary path package (content\aipaths\AIPATH_Challenge_<name>.rx2); the
           paths come in through DoAddAsset.
    \param filename  The challenge name.
*/
// 0x82812818
#line 621
void PathManager::LoadBinaryPathPackage(const char *filename)
{
    char szTempBuffer[304];
    sprintf(szTempBuffer, AIPATH_DATA_DIRECTORY "%s%s" ASSMANEX_ARENA_EXT, "content\\aipaths\\AIPATH_Challenge_", filename);
    char szFileName[256];
    xcore::ConvertSlashes(szTempBuffer, szFileName);

#if defined(SK8_PC)
    // PC: a package the data does not have never arrives, so mBinaryLoadCount never returned to 0 and the challenge
    // load waited for its AI paths forever (loading screen hang). The online death races (ol_deathrace_*, also
    // deathrace_artgallery) ask for AIPATH_Challenge_he_u1_deathrace01, which is in neither the shipped nor the
    // dev aipaths.big. Without the package the challenge has no static AI paths.
    if (!rw::core::filesys::Exists(szFileName))
    {
        XCORE_PRINT("Default", "[AiPaths] binary path package '%s' (%s) is not in the data: none loaded\n", filename, szFileName);
        return;
    }
#endif

    mStaticPathsAssetID = LoadArenaAsset(szFileName, &TheXAllocator::Get().GetResourceAllocator(kMemCategory_AI), NULL);
#line 629
    XCORE_ASSERT(mStaticPathsAssetID != assman::kNullAssetID);

    XCORE_PRINT("AiPath", "[AiPaths] Loading binary path package '%s' (%s)\n", filename, szFileName);
    ++mBinaryLoadCount;
}

// 0x82836A60
#line 637
void PathManager::AddAsset(assman::cAssetID assetID)
{
    DoAddAsset(assetID);
}

// 0x82831C00
#line 645
void PathManager::RemoveAsset(assman::cAssetID assetID)
{
    DoRemoveAsset(assetID);
}

/// A binary path package has been added.
// 0x827F5AA0
#line 653
void PathManager::AssetAdded(assman::cAssetID assetID)
{


    XCORE_ASSERT(mBinaryLoadCount > 0);
    --mBinaryLoadCount;
}

// 0x827F5B18
#line 662
void PathManager::AssetRemoved(assman::cAssetID assetID)
{
}

/**
    \brief Registers a loaded AI path resource as an AIPathData asset.
    \return  The registered asset.
*/
// 0x82812968
#line 678
assman::cAsset *PathManager::ProcessAIPathData(assman::cAssetID assetID, rw::Resource assetResource, void *userdata)
{
    AIPathData *pathData = new (kMemCategory_AI, "AIPath::AIPathData", EA::Allocator::MEM_PERM) AIPathData;
    pathData->mData = assetResource.GetMemoryResource();
    pathData->mAssetResource = assetResource;
    return SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().AddRegistryAsset(assetID, kAssetType_AIPathData, pathData);
}

/**
    \brief Frees an AIPathData asset.
    \return  The resource it held.
*/
// 0x828038E0
#line 691
rw::Resource PathManager::UnprocessAIPathData(assman::cAsset *asset, void *userdata)
{
    AIPathData *pathData = asset->AssetObject<AIPathData>();
    const rw::Resource assetResource = pathData->mAssetResource;
    delete pathData;
    return assetResource;
}

// 0x827F5B20
#line 702
void PathManager::AssetLoaded(assman::cAssetID assetID)
{
}

// 0x827F5B28
#line 707
void PathManager::AssetUnloaded(assman::cAssetID assetID)
{
}

/**
    \brief Picks a random path (of up to the first 40 that qualify) that matches a trick pattern and spin count.
    \param pattern                 The trick pattern.
    \param numSpins                The spins (half turns) to match.
    \param pathID                  Receives the ID of the path picked.
    \param filterID                Only paths matching this filter ID qualify (may be NULL).
    \param allowTrickSubstitution  Whether similar tricks match.
    \return                        Whether a path was found.
*/
// 0x8281EFC0
#line 712
bool PathManager::GetAIPathIDMatchingTrickPattern(const Sk8::Score::TrickPattern &pattern, int numSpins, AIPathID &pathID, const AIPathID *filterID, bool allowTrickSubstitution)
{
    const Path *pathResults[kMaxMatchingPaths];
    unsigned int matchingPathCount = 0;
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        const Path *path = it->second->GetAIPath();
        if (((filterID == NULL) || path->GetID().CompareAgainstFilter(*filterID))
            && path->MatchesPattern(pattern, allowTrickSubstitution)
            && path->MatchesSpinCount(numSpins, mScoring2_states.AirThresholdFor180Spins()))
        {
            pathResults[matchingPathCount++] = path;
            if (matchingPathCount == kMaxMatchingPaths)
            {
                break;
            }
        }
    }

    if (matchingPathCount == 0)
    {
        return false;
    }

    pathID = pathResults[rw::math::Random() % matchingPathCount]->GetID();
    return true;
}

// 0x827F5B30
#line 750
bool PathManager::GetAmbientPathStreamingEnabled() const
{
    return kbAmbientPathStreaming;
}

// 0x827F5B50
#line 756
void PathManager::SetAmbientPathStreamingEnabled(bool enabled)
{
    kbAmbientPathStreaming.Set(enabled);
}

// 0x827F5B60
#line 764
bool PathManager::GetStaticPathBinaryLoadingEnabled() const
{
    return kbStaticPathBinaryLoading;
}

// 0x827F5B80
#line 770
void PathManager::SetStaticPathBinaryLoadingEnabled(bool enabled)
{
    kbStaticPathBinaryLoading.Set(enabled);
}

/**
    \brief Adds the paths of a loaded binary path package to the database (and the statistics).
*/
// 0x82835328
#line 778
void PathManager::DoAddAsset(assman::cAssetID assetID)
{
    pegasus::tAIPathData *pathData = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<pegasus::tAIPathData>(assetID);
    if ((pathData != NULL) && (pathData->m_uiNumOfPaths != 0))
    {
        // The package's paths are Path objects laid out in place.
        Path *paths = reinterpret_cast<Path *>(pathData->m_pPaths);
        const unsigned int pathCount = pathData->m_uiNumOfPaths;
        if (IsBinaryPath(paths[0].GetID()))
        {
            for (unsigned int pathIndex = 0; pathIndex < pathCount; ++pathIndex)
            {
                AddPathToDatabase(&paths[pathIndex]);
                mPathStatistics.AddPath(&paths[pathIndex]);
            }
        }
    }
}

/**
    \brief Takes the paths of a binary path package out of the database (and the statistics).
*/
// 0x8282F6D8
#line 816
void PathManager::DoRemoveAsset(assman::cAssetID assetID)
{
    pegasus::tAIPathData *pathData = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<pegasus::tAIPathData>(assetID);
    if ((pathData != NULL) && (pathData->m_uiNumOfPaths != 0))
    {
        Path *paths = reinterpret_cast<Path *>(pathData->m_pPaths);
        const unsigned int pathCount = pathData->m_uiNumOfPaths;
        if (IsBinaryPath(paths[0].GetID()))
        {
            for (unsigned int pathIndex = 0; pathIndex < pathCount; ++pathIndex)
            {
                mPathStatistics.RemovePath(&paths[pathIndex]);
                RemovePathFromDatabase(&paths[pathIndex]);
            }
        }
    }
}

/**
    \brief Whether the front end menu may open: not while the AI path menu shortcut is held.
*/
// 0x82803950
#line 853
bool PathManager::EnableFrontendMenu() const
{
    return !IsAiPathMenuShortcutSequenceSet(SK8App->GetSimInput(0));
}

/**
    \brief Whether a player's skater crouches (crouch intent above one half).
*/
// 0x82812A80
#line 874
bool PathManager::IsActorCrouching(int playerId) const
{
    const Actor *actor = TheSimulation::Get().GetSkaterManager().FindByIndex(playerId);
    if (actor != NULL)
    {
        float crouchIntentValue = 0.0f;
        if (actor->GetCrouchIntent(crouchIntentValue) && (crouchIntentValue > 0.5f))
        {
            return true;
        }
    }

    return false;
}

/**
    \brief Loads the ambient paths from their XML files, unless they stream (or ambient skaters are off).
*/
// 0x82836A68
#line 895
void PathManager::LoadAmbientPaths()
{
    if (!kbAmbientPathStreaming && AI::AISkaterManager::AreAmbientSkatersEnabled())
    {
        char filespec[16];
        rw::core::stdc::Snprintf(filespec, sizeof(filespec), "am_*.xml");
        LoadPathsUsingWildcards(filespec);
    }
}

/**
    \brief Stores the current recording as a new path with an ID: added to the database, saved to its file and
           preprocessed with its progression path.
*/
// 0x82836B00
#line 909
void PathManager::StorePath(const AIPathID &id)
{
    XCORE_ASSERT(!mIsRecording);

    mCurrentRecording->TrimStrayNodes();
    if (mCurrentRecording->GetNodeCount() > 1)
    {
        Path *path = new (kMemCategory_AI, "AIPath::Path", EA::Allocator::MEM_PERM) Path(id, mCurrentRecording);
        StorePath(path);
        ResetPath();
        path->Save();
        PreProcessPaths(path->GetID().GetProgressionPath());
    }
    else
    {
#line 929
        XCORE_PRINT("AiPath", "Could not store path.\n");
    }
}

/**
    \brief Whether the AI path menu shortcut is held (top left shoulder).
*/
// 0x827F5B90
#line 934
bool PathManager::IsAiPathMenuShortcutSequenceSet(Sk8::Input::InputSK8 *input)
{
    return (input != NULL) && (input->getTopLeftShoulderHeldValue() > 0.5f);
}

/**
    \brief The path at an index of the database order.
    \return  The path, or NULL past the end.
*/
// 0x8281F230
#line 940
Path *PathManager::GetAIPathByIndex(const int index)
{
    int pathIndex = 0;
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it, ++pathIndex)
    {
        if (pathIndex == index)
        {
            return it->second->GetAIPath();
        }
    }

    return NULL;
}

/**
    \brief The index of a path in the database order.
    \return  The index, or -1 when the path is not the first of an alias.
*/
// 0x8281F3B8
#line 957
int PathManager::GetAIPathIndex(const Path *path)
{
    int pathIndex = 0;
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it, ++pathIndex)
    {
        if (it->second->GetAIPath() == path)
        {
            return pathIndex;
        }
    }

    return -1;
}

/**
    \brief Gives a path a new ID: the old file is marked deleted, the path saved under the new one and the
           progression paths of both IDs preprocessed again.
*/
// 0x82835468
#line 974
void PathManager::ChangeAIPathID(const AIPathID &oldID, const AIPathID &newID)
{
    if (oldID != newID)
    {
        PathMap::iterator it = mPathMap.find(oldID);
        if (it != mPathMap.end())
        {
            AIPathAlias *pathAlias = it->second;
            const Sk8::Challenge::ProgressionPath oldProgressionPath = oldID.GetProgressionPath();
            const Sk8::Challenge::ProgressionPath newProgressionPath = newID.GetProgressionPath();
#line 990
            XCORE_ASSERT_MSG(pathAlias != NULL, "Could not find path alias");

            Path *path = pathAlias->GetAIPath();
#line 993
            XCORE_ASSERT_MSG(path != NULL, "Could not find path");

            Path::MarkDeleted(oldID);
            path->SetID(newID);

            // The assert does the erase (asserts are always on in this build).
#line 999
            XCORE_ASSERT(mPathMap.erase( oldID ));
            mPathMap[newID] = pathAlias;
            path->Save();

            PreProcessPaths(oldProgressionPath);
            if (newProgressionPath != oldProgressionPath)
            {
                PreProcessPaths(newProgressionPath);
            }
        }
    }
}

/**
    \brief Whether a path comes from a binary package (ambient paths while they stream, static paths while
           they load as binary): such paths are not edited, saved or deleted.
*/
// 0x827F5C08
#line 1014
bool PathManager::IsBinaryPath(const AIPathID &pathID) const
{
    const bool isAmbientPath = pathID.GetProgressionPath() == Sk8::Challenge::PP_AMBIENT;
    const bool isStaticPath = !isAmbientPath;
    return (isAmbientPath && kbAmbientPathStreaming) || (isStaticPath && kbStaticPathBinaryLoading);
}

/**
    \brief Finds the branches between the (non-binary) paths of a progression path: the preprocessed data is
           cleared, then each path is intersected with every path after it of its progression path.
    \param progressionPath  The progression path, or PP_WILDCARD for all.
*/
// 0x828332B0
#line 1024
void PathManager::PreProcessPaths(Sk8::Challenge::ProgressionPath progressionPath)
{
    XCORE_PRINT("AiPath", "AI Path Preprocessing: Begin\n");
    const bool allProgressionPaths = (progressionPath == Sk8::Challenge::PP_WILDCARD);

    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        Path *path = it->second->GetAIPath();
        if ((allProgressionPaths || (path->GetID().GetProgressionPath() == progressionPath)) && !IsBinaryPath(path->GetID()))
        {
            path->ClearPreProcessedData();
        }
    }

    int pathIndex = 0;
    float lastPrintedPercentComplete = 0.0f;
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        Path *path = it->second->GetAIPath();
        const Sk8::Challenge::ProgressionPath pathProgressionPath = path->GetID().GetProgressionPath();
        if ((allProgressionPaths || (pathProgressionPath == progressionPath)) && !IsBinaryPath(path->GetID()))
        {
            // Each pair of paths once: the path against itself and every path after it.
            for (PathMap::iterator otherIt = it; otherIt != mPathMap.end(); ++otherIt)
            {
                Path *otherPath = otherIt->second->GetAIPath();
                if (otherPath->GetID().GetProgressionPath() == pathProgressionPath)
                {
                    PathPreProcessor::FindIntersections(path, otherPath);
                }
            }

            mPathStatistics.AddBranches(path);
        }

        ++pathIndex;
        const float percentComplete = static_cast<float>(pathIndex) * (1.0f / static_cast<float>(mPathCount)) * 100.0f;
        if (percentComplete > lastPrintedPercentComplete + 10.0f)
        {
#line 1082
            XCORE_PRINT("AiPath", "AI Path Preprocessing: %2.2f%% complete\n", percentComplete);
            lastPrintedPercentComplete = percentComplete;
        }
    }

#line 1088
    XCORE_PRINT("AiPath", "AI Path Preprocessing: Complete.\n");
}

/**
    \brief Loads one path file of data\aipaths\ (unless its path is in memory already).
    \return  The ID of the path loaded or found, or the null ID when the file did not parse.
*/
// 0x82836C58
#line 1092
const AIPathID &PathManager::LoadPath(const char *filename)
{
    char fullFilename[128];
    Path::GetFullFilename(fullFilename, sizeof(fullFilename), filename, NULL, ePathDiskLocationRead);

    XmlReader xmlReader;
    Path *path = xmlReader.Parse(fullFilename);
    if (path == NULL)
    {
        return AIPathID::GetNullID();
    }

    const Path *pathInMemory = GetAIPath(path->GetID());
    if (pathInMemory != NULL)
    {
#line 1113
        XCORE_PRINT("AiPath", "Path '%s' skipped as it's already in memory\n", filename);
        delete path;
        return pathInMemory->GetID();
    }

    StorePath(path);
    return path->GetID();
}

// 0x82836DC0
#line 1126
void PathManager::LoadAllPaths()
{
    LoadPathsUsingWildcards("*.xml");
}

/**
    \brief Replaces the static paths with those of a test (te_<testIndex>).
*/
// 0x82836DD0
#line 1132
void PathManager::LoadStaticTestPaths(int testIndex)
{
    char filespec[24];

    UnloadStaticPaths();
    if (kbStaticPathBinaryLoading)
    {
        rw::core::stdc::Snprintf(filespec, 16, "te_%d", testIndex);
        LoadBinaryPathPackage(filespec);
    }
    else
    {
        rw::core::stdc::Snprintf(filespec, 16, "te_%d_*.xml", testIndex);
        LoadPathsUsingWildcards(filespec);
    }
}

/**
    \brief Unloads the ambient paths loaded from XML files.
*/
// 0x8282F7D8
#line 1159
void PathManager::UnloadAmbientPaths()
{
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end();)
    {
        // Step on first: the removal erases the entry.
        const Path *path = it->second->GetAIPath();
        ++it;
        if ((path->GetID().GetProgressionPath() == Sk8::Challenge::PP_AMBIENT) && !IsBinaryPath(path->GetID()))
        {
            RemovePathsFromDatabase(path->GetID());
        }
    }
}

/**
    \brief Saves the changed paths: the binary only walks the paths (nothing is saved in this build).
*/
// 0x828284B8
#line 1178
void PathManager::SaveAllChangedPaths()
{
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        it->second->GetAIPath();
    }
}

/**
    \brief Takes a path out of the database; binary paths cannot be deleted (a warning names the console
           variable to turn off).
*/
// 0x8282F980
#line 1192
void PathManager::DeletePath(const AIPathID &id)
{
    if (IsBinaryPath(id))
    {
#line 1200
        AIPATH_WARNING(0, "Can't delete binary paths! Put '%s' in your startup.ini!", (id.GetProgressionPath() == Sk8::Challenge::PP_AMBIENT) ? "kbAmbientPathStreaming=0" : "kbStaticPathBinaryLoading=0");
    }
    else
    {
        RemovePathsFromDatabase(id);
    }
}

/**
    \brief Marks a path's files deleted and takes it out of the database.
*/
// 0x8282FAE0
#line 1205
void PathManager::DeletePathFromDisk(const AIPathID &id)
{
    PathMap::iterator it = mPathMap.find(id);
    XCORE_ASSERT_MSG(it != mPathMap.end(), "Could not find AI path to delete from disk");
    if (it != mPathMap.end())
    {
        Path::MarkDeleted(id);
        DeletePath(id);
    }
}

/**
    \brief Whether a path has unsaved changes: the binary only walks the paths and answers false.
*/
// 0x8281F540
#line 1217
bool PathManager::GetUnsavedChangesExist()
{
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        it->second->GetAIPath();
    }

    return false;
}

/**
    \brief Whether a MAC address is the one of this console.
*/
// 0x827F5C90
#line 1233
bool PathManager::DoesMacAddressMatchLocalOne(const unsigned char *macAddress) const
{
    for (unsigned int byteIndex = 0; byteIndex < sizeof(mMACAddress); ++byteIndex)
    {
        if (mMACAddress[byteIndex] != macAddress[byteIndex])
        {
            return false;
        }
    }

    return true;
}

/**
    \brief Takes the console's MAC address (for unique ambient path IDs).
*/
// 0x827F5CD8
#line 1247
void PathManager::UpdateMACAddress()
{
    XNADDR XNAddr;
    XNetGetTitleXnAddr(&XNAddr);
    memcpy(mMACAddress, XNAddr.abEnet, sizeof(mMACAddress));

    mMACAddressAssigned = true;
}

/**
    \brief Makes a 15-byte unique ID: the MAC address (6 bytes), the UNIX time in seconds (8 bytes) and a
           counter of the IDs made in that second (1 byte).
    \param out  Receives the 15 bytes.
*/
// 0x827F5D60
#line 1271
void PathManager::Generate15byteUID(unsigned char *out)
{
    XCORE_ASSERT_MSG(mMACAddressAssigned, "MAC address must be assigned before UID generation.");

    memcpy(out, mMACAddress, sizeof(mMACAddress));

    Fesl::FeslDateTime date;
    date.SetToNow();
    const __int64 unixTime = date.ConvertToSeconds();
    *reinterpret_cast<__int64 *>(&out[6]) = unixTime;

    if (mLastUNIXTime == unixTime)
    {
#line 1289
        XCORE_ASSERT_MSG(mUIDCounter < 255, "Cannot generate UID.  Can only generate 256 per second.");
        ++mUIDCounter;
    }
    else
    {
        mUIDCounter = 0;
    }

    out[14] = mUIDCounter;
    mLastUNIXTime = unixTime;
}

/**
    \brief Draws the path editor, the recording, the paths near the camera (up to the draw call limit; the
           selected path at any distance) and the path statistics.
*/
// 0x8282FBA8
#line 1303
void PathManager::Draw() const
{
    Sk8::Debug::DebugOverlayScope scopedOverLay(this, Sk8::Debug::DebugOverlayScope::ET_Always);
    Sk8::Debug::DebugOverlay &debugOverlay = SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get();

    mPathEditor->Draw(debugOverlay, kbIsAiPathDrawingEnabled);

    if (mIsRecording)
    {
        debugOverlay.DrawText2DOutlined(550, 600, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, "Recording Path: %d/%d nodes", mCurrentRecording->GetNodeCount(), kMaxRecordedNodes);
    }

    if (kbIsAiPathDrawingEnabled)
    {
        mCurrentRecording->Draw(debugOverlay);

        int pathIndex = 0;
        int drawCallCount = 0;
        const rw::math::vpu::Vector3 cameraPos = Presentation::Get()->GetCameraPresentation().GetMatrix().GetW();
        PathMap::const_iterator it = mPathMap.begin();
        const float maxPathDrawDistanceSquared = kfMaxPathDrawDist * kfMaxPathDrawDist;
        const int maxPathDrawCalls = kMaxPathDrawCalls;
        for (; (it != mPathMap.end()) && (drawCallCount < maxPathDrawCalls); ++it, ++pathIndex)
        {
            const Path *path = it->second->GetAIPath();
            const bool isSelectedPath = (pathIndex == mCurrentSelectedPathIndex);
            if (isSelectedPath || (path->DistanceFromBoundingBoxSquared(cameraPos) < maxPathDrawDistanceSquared))
            {
                drawCallCount += path->Draw(debugOverlay, cameraPos, isSelectedPath);
            }
        }

        if (drawCallCount >= maxPathDrawCalls)
        {
            debugOverlay.DrawText2DOutlined(450, 350, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "Warning: Path Draw call limit (%d) exceeded (%d draw calls made)", maxPathDrawCalls, drawCallCount);
        }
    }

    if (kbIsPathStatisticsDrawingEnabled)
    {
        mPathStatistics.Draw(debugOverlay, 50, 160);
    }
}

/**
    \brief Prints the paths whose end has no path start within 5 m (dead ends).
*/
// 0x82828608
#line 1363
void PathManager::ListDeadEndPaths()
{
    XCORE_PRINT("AiPath", "[AIPATH] ListDeadEndPaths:\n");

    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        const Path *path = it->second->GetAIPath();
        char pathName[64];
        path->GetID().GetFriendlyString(pathName, sizeof(pathName), false);

        const rw::math::vpu::Vector3 endNodePos = path->GetNode(path->GetNodeCount() - 1)->GetPos();
        PathQueryResult queryResult;
        if (GetNearestPath(endNodePos, &queryResult, ePathQueryTypeStart, path, NULL))
        {
            const float distance = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(queryResult.distSqr));
            if (distance > 5.0f)
            {
#line 1388
                XCORE_PRINT("AiPath", "[AIPATH] Closest path found from end of path '%s' at <%f, %f, %f> is %f meters away!\n", pathName, static_cast<float>(endNodePos.GetX()), static_cast<float>(endNodePos.GetY()), static_cast<float>(endNodePos.GetZ()), distance);
            }
        }
        else
        {
#line 1393
            XCORE_PRINT("AiPath", "[AIPATH] No paths found from end of path '%s' at <%f, %f, %f>!\n", pathName, static_cast<float>(endNodePos.GetX()), static_cast<float>(endNodePos.GetY()), static_cast<float>(endNodePos.GetZ()));
        }
    }
}

/**
    \brief Teleports the local player to the end of the path whose end is farthest from any path start.
*/
// 0x82828A28
#line 1399
void PathManager::TeleportToWorstDeadEndPath()
{
    const Path *worstPath = NULL;
    float worstDistance = 0.0f;
    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        const Path *path = it->second->GetAIPath();
        const rw::math::vpu::Vector3 endNodePos = path->GetNode(path->GetNodeCount() - 1)->GetPos();

        // No path start at all counts as infinitely far.
        float distance = rw::math::fpu::MAX_FLOAT;
        PathQueryResult queryResult;
        if (GetNearestPath(endNodePos, &queryResult, ePathQueryTypeStart, path, NULL))
        {
            distance = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(queryResult.distSqr));
        }

        if (distance > worstDistance)
        {
            worstPath = path;
            worstDistance = distance;
        }
    }

    if (worstPath != NULL)
    {
        char pathName[64];
        worstPath->GetID().GetFriendlyString(pathName, sizeof(pathName), false);

        const Node *endNode = worstPath->GetNode(worstPath->GetNodeCount() - 1);
        const rw::math::vpu::Vector3 endNodePos = endNode->GetPos();
#line 1436
        XCORE_PRINT("AiPath", "[AIPATH] Teleporting player to worst dead end path '%s' at <%f, %f, %f> (nearest path = %f)!\n", pathName, static_cast<float>(endNodePos.GetX()), static_cast<float>(endNodePos.GetY()), static_cast<float>(endNodePos.GetZ()), worstDistance);

        SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
        Actor *actor = skaterManager.FindByIndex(skaterManager.GetLocalIndex());
        if (actor != NULL)
        {
            actor->Teleport(endNode->GetMatrix());
        }
    }
}

/**
    \brief Prints the IDs of all the paths.
*/
// 0x8281F690
#line 1450
void PathManager::DebugPrintPaths()
{
    int pathCount = 0;
#line 1455
    XCORE_PRINT("AiPath", "AI Paths------------------------------------------\n");

    for (PathMap::iterator it = mPathMap.begin(); it != mPathMap.end(); ++it)
    {
        char friendlyName[160];
        it->second->GetAIPath()->GetID().GetFriendlyString(friendlyName, 64, false);
#line 1464
        XCORE_PRINT("AiPath", "%s\n", friendlyName);
        ++pathCount;
    }

#line 1469
    XCORE_PRINT("AiPath", "\nThere are %d paths.\n\n", pathCount);

    XCORE_PRINT("AiPath", "End AI Paths--------------------------------------\n\n");
}

} // namespace AIPath
} // namespace Sk8
