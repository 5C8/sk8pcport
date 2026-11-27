// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path manager: loads, stores and queries the AI skater paths (recorded paths that AI skaters
/// follow), records new ones and drives the path debug/editing tools.

#ifndef AI_AIPATHS_AIPATHMANAGER_H
#define AI_AIPATHS_AIPATHMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aipathfilter.h"
#include "aipathstatistics.h"
#include "assets/simassetloader.h"
#include "generated/attribsys/classes/scoring2_states.h"
#include "scaffold/util/singletonholder.h"  // The singleton typedef at the end (on a free line: asserts keep their lines).
#include "ai/aipaths/aipathalias.h"
#include "xcore/containers/xfixed_hash_map.h"
namespace Sk8 {
namespace AIPath {
class AIPathAlias;
class PathEditor;
class PathRecording;
} // namespace AIPath

namespace Input {

class InputSK8;

} // namespace Input
} // namespace Sk8

namespace assman {

class cAsset;

} // namespace assman

namespace Sk8 {
namespace AIPath {

/// The AI path manager (a sim asset loader for AI path packages): the path database keyed by
/// AIPathID, path recording for a player, spatial path queries, and the debug drawing/editor state.
class PathManager : public cSimAssetLoader
{
    typedef xcore::xfixed_hash_map<AIPathID,AIPathAlias *,1,1,512,4,1,AIPathID_hash,eastl::equal_to<AIPathID>,0> PathMap;
    PathRecording *mCurrentRecording;
    int mRecordingPlayerID;
    bool mIsRecording;
    bool mStartRecordingRequestMade;
    static const unsigned int MAX_AI_PATHS;
    xcore::xfixed_hash_map<AIPathID,AIPathAlias *,1,1,512,4,1,AIPathID_hash,eastl::equal_to<AIPathID>,0> mPathMap;
    int mPathCount;
    AIPathID mUniversalFilterPathID;
    AIPathID mAmbientFilterPathID;
    SingleFilter mAmbientFilter;
    int mBinaryLoadCount;
    assman::cAssetID mStaticPathsAssetID;
    Attrib::Gen::scoring2_states mScoring2_states;
    int mPathCountIncludingAlias;
    int mCurrentSelectedPathIndex;
    PathEditor *mPathEditor;
    PathStatistics mPathStatistics;
    unsigned char mMACAddress[6];
    bool mMACAddressAssigned;
    unsigned char mUIDCounter;
    __int64 mLastUNIXTime;
    int mSelectedDebugPlayerID;
    bool mIsFullDebugInfoEnabled;
    bool mUseCurvedPathDrawing;
    bool mShowDebugInfoForAllActors;

public:
    PathManager();

    virtual ~PathManager();

    void Initialize();

    void Shutdown();

    bool IsPathDrawingEnabled() const;

    bool IsDebugInfoEnabled() const;

    void SetPathDrawingEnabled(bool isPathDrawingEnabled);

    void SetDebugInfoEnabled(bool isDebugInfoEnabled);

    void StartRecording(int playerID);

    void StopRecording(int playerID);

    void ClearRecording();

    void ToggleRecording(int playerID);

    bool CanStorePath() const;

    void ToggleCurvedPathDrawing();

    void DoUpdate();

    void LoadBinaryPathPackage(const char *filename);

    void AddAsset(assman::cAssetID assetID);

    void RemoveAsset(assman::cAssetID assetID);

    Path *GetAIPath(const AIPathID &id);

    const Path *GetAIPath(const AIPathID &id) const;

    unsigned int GetPathsInRadius(const rw::math::vpu::Vector3 &pos, float radius, PathQueryResult *queryResults, unsigned int maxQueryResults, EPathQueryType pathQueryType, const Path *ignorePath, const IFilter *filter);

    bool GetNearestPath(const rw::math::vpu::Vector3 &pos, PathQueryResult *queryResult, EPathQueryType pathQueryType, const Path *ignorePath, const IFilter *filter);

    unsigned int GetPathsInDistanceRange(const rw::math::vpu::Vector3 &pos, float minDistance, float maxDistance, PathQueryResult *queryResults, unsigned int maxQueryResults, EPathQueryType pathQueryType, const IFilter *filter);

    unsigned short GenerateUniquePathIDSuffix(const AIPathID &id) const;

    void LoadStaticChallengePaths(Sk8::Challenge::ProgressionPath path, Sk8::Challenge::ProgressionRank rank, unsigned char step, Sk8::Challenge::ChallengeType type, unsigned char challengeIndex);

    void UnloadStaticPaths();

    void UnloadAmbientPaths();

    bool GetAmbientPathStreamingEnabled() const;

    void SetAmbientPathStreamingEnabled(bool enabled);

    bool GetStaticPathBinaryLoadingEnabled() const;

    void SetStaticPathBinaryLoadingEnabled(bool enabled);

    bool EnableFrontendMenu() const;

    bool DoesMacAddressMatchLocalOne(const unsigned char *macAddress) const;

    bool IsActorCrouching(int playerId) const;

private:
    void StorePath(Path *path);

public:
    void StorePath(const AIPathID &id);

    static bool IsAiPathMenuShortcutSequenceSet(Sk8::Input::InputSK8 *input);

    Path *GetAIPathByIndex(const int index);

    int GetAIPathIndex(const Path *path);

    void ChangeAIPathID(const AIPathID &oldID, const AIPathID &newID);

    bool IsBinaryPath(const AIPathID &pathID) const;

    void PreProcessPaths(Sk8::Challenge::ProgressionPath progressionPath);

    void SavePath();

    void SaveAllChangedPaths();

    void DeletePath(const AIPathID &id);

    void DeletePathFromDisk(const AIPathID &id);

    const AIPathID &LoadPath(const char *filename);

    void LoadAllPaths();

    void LoadAmbientPaths();

    void LoadStaticTestPaths(int testIndex);

    bool GetUnsavedChangesExist();

    void Generate15byteUID(unsigned char *out);

    void Draw() const;

    void ListDeadEndPaths();

    void TeleportToWorstDeadEndPath();

    bool GetAIPathIDMatchingTrickPattern(const Sk8::Score::TrickPattern &pattern, int numSpins, AIPathID &pathID, const AIPathID *filterID, bool allowTrickSubstitution);

    bool CanLoadPath() const
    {
        return true;
    }

    PathRecording *GetCurrentRecording(int playerID)
    {
        if (IsRecording(playerID))
            return mCurrentRecording;
        return NULL;
    }

    bool IsFollowing() const;

    bool IsRecording(int playerID) const
    {
        return mIsRecording && playerID == mRecordingPlayerID;
    }

    bool IsRecording() const
    {
        return mIsRecording;
    }

    /// Takes (clears) the pending start-recording request of the recording player, if there is one.
    bool PopStartRecordingRequest(int playerID)
    {
        if (playerID == mRecordingPlayerID && mStartRecordingRequestMade)
        {
            mStartRecordingRequestMade = false;
            return true;
        }
        return false;
    }

    bool IsFullDebugInfoEnabled() const
    {
        return mIsFullDebugInfoEnabled;
    }

    bool UseCurvedPathDrawing() const
    {
        return mUseCurvedPathDrawing;
    }

    int GetSelectedDebugPlayerID() const
    {
        return mSelectedDebugPlayerID;
    }

    bool ShowDebugInfoForAllActors() const
    {
        return mShowDebugInfoForAllActors;
    }

    bool AreStaticAIPathsLoaded() const
    {
        return mBinaryLoadCount == 0;
    }

    int GetPathCount() const
    {
        return mPathCount;
    }

    const AIPathID &GetUniversalFilterPathID() const
    {
        return mUniversalFilterPathID;
    }

    const AIPathID &GetAmbientFilterPathID() const;

    const IFilter *GetAmbientFilter() const
    {
        return &mAmbientFilter;
    }

    int GetPathCountIncludingAlias() const
    {
        return mPathCountIncludingAlias;
    }

    const PathEditor *GetPathEditor() const;

    PathEditor *GetPathEditor()
    {
        return mPathEditor;
    }

    const PathStatistics *GetPathStatistics() const;

    PathStatistics *GetPathStatistics()
    {
        return &mPathStatistics;
    }

    void SetCurvedPathDrawing(bool useCurvedPathDrawing)
    {
        mUseCurvedPathDrawing = useCurvedPathDrawing;
    }

    void SetFullDebugInfo(bool isFullDebugInfoEnabled)
    {
        mIsFullDebugInfoEnabled = isFullDebugInfoEnabled;
    }

    void SetShowDebugInfoForAllActors(bool showDebugInfoForAllActors)
    {
        mShowDebugInfoForAllActors = showDebugInfoForAllActors;
    }

    void SetSelectedDebugPlayerID(int selectedDebugPlayerID)
    {
        mSelectedDebugPlayerID = selectedDebugPlayerID;
    }

    int GetCurrentSelectedPathIndex() const
    {
        return mCurrentSelectedPathIndex;
    }

    void SetCurrentSelectedPathIndex(int selectedPathIndex)
    {
        mCurrentSelectedPathIndex = selectedPathIndex;
    }

protected:
    virtual void AssetLoaded(assman::cAssetID assetID);

    virtual void AssetUnloaded(assman::cAssetID assetID);

    virtual void AssetAdded(assman::cAssetID assetID);

    virtual void AssetRemoved(assman::cAssetID assetID);

private:
    assman::cAsset *ProcessAIPathData(assman::cAssetID assetID, rw::Resource assetResource, void *userdata);

    rw::Resource UnprocessAIPathData(assman::cAsset *asset, void *userdata);

    void LoadPathsUsingWildcards(const char *fileSpec);

    void AddPathToDatabase(Path *path);

    void RemovePathsFromDatabase(AIPathID id);

    void RemovePathFromDatabase(Path *path);

    void SetAIFollowBehaviours();

    void ResetPath();

    void DoAddAsset(assman::cAssetID assetID);

    void DoRemoveAsset(assman::cAssetID assetID);

    void DebugPrintPaths();

    void UpdateMACAddress();
};

void TestAIPathIDConstructor(const char *nameIn);

/// The path manager singleton (Sk8::AIPath::ThePathManager, a name the binary's strings keep).
typedef SingletonHolder<PathManager, DynamicMemorySingletonTypeTraits<PathManager> > ThePathManager;

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHMANAGER_H
