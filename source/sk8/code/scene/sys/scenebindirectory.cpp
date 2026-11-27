// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneBinDirectory: the scene directory read from data\scene\scene.bin.

#include "scenebindirectory.h"

#include "iaddentities.h"
#include "scenecharactermanager.h"
#include "scenemanagerimpl.h"
#include "ICE/runtime/common/icemath.h"
#include "scaffold/singletons/thexallocator.h"
#include "scene/scenemanager.h"

static cVarBoolRef kNISDumpInfo("NIS", "kNISDumpInfo", "NIS print all scene data", false, NULL);

/// Names of the eSceneType values (the scene bin's type strings), indexed by type.
static const char *smSceneTypeStringTable[18] = {
    "Invalid Type",
    "Flythrough",
    "ChallengeWin",
    "SkateIntroOffer",
    "SkateIntroAccept",
    "SkateIntroDecline",
    "SkateOutroWin",
    "SkateOutroLose",
    "SpotIntro",
    "SpotOutro",
    "ProIntro",
    "ProChallengeIntro",
    "ProChallengeOutro",
    "RightOfPassage",
    "TutorialIntro",
    "TutorialOutroSuccess",
    "TutorialOutroFailure",
    "ViewMode"
};

namespace Sk8 {
namespace Scene {

// 0x82F6D668
SceneBinDirectory::SceneBinDirectory() : mBuffer(NULL), mHeaderSize(0), mScenePropertiesSize(0), mSceneInfoSize(0)
{
    Init();
}

// 0x82F6AF68
SceneBinDirectory::~SceneBinDirectory()
{
    Purge();
}

// 0x82F56368
unsigned int SceneBinDirectory::GetSceneCount()
{
    return reinterpret_cast<const SceneBinFileHeader_t *>(mBuffer)->numScenes;
}

// 0x82F56378
unsigned int SceneBinDirectory::GetSceneInfoCount()
{
    return reinterpret_cast<const SceneBinFileHeader_t *>(mBuffer)->numSceneInfos;
}

/// The name hash of scene index (in file order).
// 0x82F56388
unsigned int SceneBinDirectory::GetSceneHashFromIndex(unsigned int index)
{
    rwASSERTM(index < GetSceneCount(), ("Scene index %d doesn't exist\n", index));
    return ((const SceneBinProperties_t *)(mBuffer + mHeaderSize + index * sizeof(SceneBinProperties_t)))->mNameHash;
}

/**
  \brief The properties of scene index (in file order): the records follow the file header.
*/
// 0x82F56470
SceneBinProperties_t *SceneBinDirectory::GetScenePropertiesFromIndex(unsigned int index)
{
    rwASSERTM(index < GetSceneCount(), ("Scene index %d doesn't exist\n", index));
    return (SceneBinProperties_t *)(mBuffer + mHeaderSize + index * sizeof(SceneBinProperties_t));
}

/**
  \brief Scene character record index: the records follow the scene properties.
*/
// 0x82F56558
SceneBinCharacterInfo_t *SceneBinDirectory::GetSceneCharacterInfoFromIndex(unsigned int index)
{
    rwASSERTM(index < GetSceneInfoCount(), ("Scene index %d doesn't exist\n", index));
    return (SceneBinCharacterInfo_t *)(mBuffer + mHeaderSize + mScenePropertiesSize + index * sizeof(SceneBinCharacterInfo_t));
}

/// The hash of a scene name (ICE's string hash, the key of the scene bin's records).
// 0x82F6D790
unsigned int SceneBinDirectory::ConvertStringToSceneHash(const char *nameStr)
{
    const eastl::basic_string<char, xcore::eastl_alloc<39> > name(nameStr);
    return ICE::StringHash(name.c_str());
}

/// Whether the scene bin has the scene.
// 0x82F668E0
bool SceneBinDirectory::IsSceneHashValid(unsigned int sceneHash)
{
    bool valid = false;
    if (mPropertiesMap.find(sceneHash) != mPropertiesMap.end())
    {
        valid = true;
    }
    return valid;
}

/// Whether the player may skip the scene: any known scene but a challenge-win scene.
// 0x82F66968
bool SceneBinDirectory::IsSceneSkippable(unsigned int sceneHash)
{
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(sceneHash);
    if (iter != mPropertiesMap.end())
    {
        return iter->second->mType != SCENE_TYPE_CHALLENGE_WIN;
    }
    return false;
}

/// Whether the scene plays the replay (Scene::Init then runs a SceneReplayTimeController); false
/// for an unknown scene.
// 0x82F66A20
bool SceneBinDirectory::IsSceneControllingReplay(unsigned int sceneHash)
{
    bool result = false;
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(sceneHash);
    if (iter != mPropertiesMap.end())
    {
        if (iter->second->mIsReplayOn != 0)
        {
            result = true;
        }
    }
    return result;
}

/// Whether the scene shows no visibility indicator: every scene but a flythrough (and an unknown
/// one).
// 0x82F66AC8
bool SceneBinDirectory::IsSceneNonVisIndicator(unsigned int sceneHash)
{
    bool result = true;
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(sceneHash);
    if (iter != mPropertiesMap.end())
    {
        if ((eSceneType)iter->second->mType == SCENE_TYPE_FLYTHROUGH)
        {
            result = false;
        }
    }
    else
    {
        XCORE_PRINT("Scene", "[Scene] Could not get scene from hash 0x%08x\n", sceneHash);
    }
    return result;
}

/**
  \brief Whether the scene has characters: the skate, spot and pro challenge and tutorial scenes
         (not a flythrough, challenge-win or spot outro scene), unless it plays the replay.
  \param sceneHash  The scene; an unknown scene has none.
  \return           Whether the scene loads characters.

  The scene loader asks it before it loads the scene's character assets.
*/
// 0x82F66BA0
bool SceneBinDirectory::IsSceneWithCharacters(unsigned int sceneHash)
{
    // An unknown scene has neither a type nor a replay.
    unsigned int sceneType = SCENE_TYPE_NONE;
    bool isReplayOn = false;

    // The scene's type and replay flag from the scene bin.
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(sceneHash);
    if (iter != mPropertiesMap.end())
    {
        sceneType = iter->second->mType;
        isReplayOn = iter->second->mIsReplayOn != 0;
    }
    else
    {
        // Not in the scene bin.
        XCORE_PRINT("Scene", "[Scene] Could not get scene from hash 0x%08x\n", sceneHash);
    }

    // Flythroughs, challenge wins and spot outros show no characters (the scene bin lists none
    // for them), and a replay scene shows the replay's skater instead of scene characters, so
    // the scene loader loads no character assets for either.
    bool result = true;
    if (sceneType < SCENE_TYPE_SKATE_INTRO_OFFER || sceneType == SCENE_TYPE_SPOT_OUTRO)
    {
        result = false;
    }
    if (isReplayOn)
    {
        return false;
    }
    return result;
}

/**
  \brief Copies the scene's name.
  \param sceneHash      The scene.
  \param nameStr        Receives the name ("SceneNotFound" for an unknown scene).
  \param maxNameLength  Size of nameStr.

  The name is the scene bin's (the scene's ICE name); the debug menus show it, and the
  subtitler (Scene::Init) uses GetSceneNamePtr for the same name.

  An unknown scene gets "SceneNotFound" (the text of gNoName).
*/
// 0x82F66CA0
void SceneBinDirectory::GetSceneName(unsigned int sceneHash, char *nameStr, unsigned int maxNameLength)
{
    // The name is copied, at most maxNameLength characters.
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(sceneHash);
    if (iter != mPropertiesMap.end())
    {
        rw::core::stdc::StringnCopy(nameStr, iter->second->mName, maxNameLength);
    }
    else
    {
        // Not in the scene bin.
        rw::core::stdc::StringnCopy(nameStr, "SceneNotFound", maxNameLength);
        XCORE_PRINT("Scene", "[Scene] Could not get scene from hash 0x%08x\n", sceneHash);
    }
}

/// The scene's name in the scene bin (gNoName for an unknown scene).
// 0x82F66D80
const char *SceneBinDirectory::GetSceneNamePtr(unsigned int sceneHash)
{
    static const char *gNoName = "SceneNotFound";
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(sceneHash);
    if (iter != mPropertiesMap.end())
    {
        return iter->second->mName;
    }
    XCORE_PRINT("Scene", "[Scene] Could not get scene from hash 0x%08x\n", sceneHash);
    return gNoName;
}

// 0x82F66E58
eSceneType SceneBinDirectory::GetSceneType(unsigned int sceneHash)
{
    eSceneType sceneType = SCENE_TYPE_NONE;
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(sceneHash);
    if (iter != mPropertiesMap.end())
    {
        sceneType = (eSceneType)iter->second->mType;
    }
    else
    {
        XCORE_PRINT("Scene", "[Scene] Could not get scene from hash 0x%08x\n", sceneHash);
    }
    return sceneType;
}

// 0x82F59430
void SceneBinDirectory::GetSceneTypeName(eSceneType type, char *nameStr, unsigned int maxNameLength)
{
    rw::core::stdc::StringnCopy(nameStr, smSceneTypeStringTable[type], maxNameLength);
}

// 0x82F66F18
int SceneBinDirectory::GetSceneCameraTrack(unsigned int sceneHash)
{
    int cameraTrack = 0;
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(sceneHash);
    if (iter != mPropertiesMap.end())
    {
        cameraTrack = iter->second->mCameraTrack;
    }
    else
    {
        XCORE_PRINT("Scene", "[Scene] Could not get scene from hash 0x%08x\n", sceneHash);
    }
    return cameraTrack;
}

/// Loads the scene bin (header, scene properties, character records) and indexes its scenes by
/// name hash; the directory keeps the file in memory until Purge.
// 0x82F6B008
void SceneBinDirectory::Init()
{
    Purge();
    char sceneBinFullPathname[256];
    BuildConsolePath("scene\\scene.bin", sceneBinFullPathname);
    mBuffer = (const char *)SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncLoad(sceneBinFullPathname, NULL, EA::Allocator::MEM_PERM, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Scene));
    if (mBuffer != NULL)
    {
        mHeaderSize = sizeof(SceneBinFileHeader_t);
        mScenePropertiesSize = GetSceneCount() * sizeof(SceneBinProperties_t);
        mSceneInfoSize = GetSceneInfoCount() * sizeof(SceneBinCharacterInfo_t);
        SceneBinProperties_t *sceneProperties = (SceneBinProperties_t *)(mBuffer + mHeaderSize);
        const unsigned int sceneCount = GetSceneCount();
        for (unsigned int i = 0; i < sceneCount; ++i)
        {
            mPropertiesMap.insert(PropertiesMap_t::value_type(sceneProperties->mNameHash, sceneProperties));
            ++sceneProperties;
        }
    }

    if (kNISDumpInfo)
    {
        Dump();
    }
}

/// Forgets the scenes and frees the scene bin.
// 0x82F66FD8
void SceneBinDirectory::Purge()
{
    mPropertiesMap.erase(mPropertiesMap.begin(), mPropertiesMap.end());
    if (mBuffer != NULL)
    {
        TheXAllocator::Get().GetCoreAllocator(kMemCategory_Scene).Free((void *)mBuffer, 0);
        mBuffer = NULL;
    }
}

// 0x82F6D830
SceneBinProperties_t *SceneBinDirectory::GetSceneProperties(const char *sceneName)
{
    const unsigned int hash_code = ICE::StringHash(eastl::basic_string<char, xcore::eastl_alloc<39> >(sceneName).c_str());
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(hash_code);
    if (iter != mPropertiesMap.end())
        return iter->second;

    XCORE_PRINT("Scene", "[Scene] Could not find scene properties for scene %s\n", sceneName);
    return NULL;
}

// 0x82F67130
SceneBinProperties_t *SceneBinDirectory::GetSceneProperties(unsigned int sceneHash)
{
    PropertiesMap_t::iterator iter;
    iter = mPropertiesMap.find(sceneHash);
    if (iter != mPropertiesMap.end())
        return iter->second;
    XCORE_PRINT("Scene", "[Scene] Could not find scene properties for scene 0x%08x\n", sceneHash);
    return NULL;
}

// 0x82F6D948
SceneBinCharacterInfo_t *SceneBinDirectory::GetSceneCharacterInfo(const char *sceneName, int characterIndex)
{
    SceneBinCharacterInfo_t *characterInfo = NULL;
    SceneBinProperties_t *sceneProperties = GetSceneProperties(sceneName);
    if (sceneProperties != NULL)
        characterInfo = GetSceneCharacterInfoFromIndex(sceneProperties->mPosSceneInfoStart + characterIndex);
    else
    {
        // Not in the scene bin.
        XCORE_PRINT("Scene", "[Scene] Could not find scene info for scene %s\n", sceneName);
    }
    return characterInfo;
}

/// Character characterIndex of the scene (NULL for an unknown scene).
// 0x82F67200
SceneBinCharacterInfo_t *SceneBinDirectory::GetSceneCharacterInfo(unsigned int sceneHash, int characterIndex)
{
    SceneBinCharacterInfo_t *characterInfo = NULL;
    SceneBinProperties_t *sceneProperties = GetSceneProperties(sceneHash);
    if (sceneProperties != NULL)
        characterInfo = GetSceneCharacterInfoFromIndex(sceneProperties->mPosSceneInfoStart + characterIndex);
    else
    {
        // Not in the scene bin.
        XCORE_PRINT("Scene", "[Scene] Could not find scene info for scene 0x%08x\n", sceneHash);
    }
    return characterInfo;
}

// 0x82F67298
void SceneBinDirectory::DumpScene(unsigned int hash)
{
    SceneBinProperties_t *sceneProperties = GetSceneProperties(hash);
    if (sceneProperties != NULL)
    {
        DumpSceneProperties(sceneProperties);
    }
}

// 0x82F56640
void SceneBinDirectory::DumpSceneProperties(SceneBinProperties_t *sceneProperties)
{
    XCORE_PRINT("Scene", "\n[Scene] Scene Bin Properties\n");

    XCORE_PRINT("Scene", "[Scene] mName = %s\n", sceneProperties->mName);
    XCORE_PRINT("Scene", "[Scene] mNameHash = 0x%08x\n", sceneProperties->mNameHash);
    XCORE_PRINT("Scene", "[Scene] mType = %d\n", sceneProperties->mType);
    XCORE_PRINT("Scene", "[Scene] mIsInGame = %s\n", sceneProperties->mIsInGame ? "true" : "false");
    XCORE_PRINT("Scene", "[Scene] mIsReplayOn = %s\n", sceneProperties->mIsReplayOn ? "true" : "false");
    XCORE_PRINT("Scene", "[Scene] mCameraTrack = %d\n", sceneProperties->mCameraTrack);
    XCORE_PRINT("Scene", "[Scene] mLocation = %f %f %f\n", sceneProperties->mLocationX, sceneProperties->mLocationY, sceneProperties->mLocationZ);
    XCORE_PRINT("Scene", "[Scene] mOrientation = %f %f %f\n", sceneProperties->mOrientationX, sceneProperties->mOrientationY, sceneProperties->mOrientationZ);
    XCORE_PRINT("Scene", "[Scene] mLength = %f\n", sceneProperties->mLength);
    XCORE_PRINT("Scene", "[Scene] mNumSceneInfoCharacters = %d\n", sceneProperties->mNumSceneInfoCharacters);
    XCORE_PRINT("Scene", "[Scene] mPosSceneInfoStart = %d\n", sceneProperties->mPosSceneInfoStart);

    for (int i = 0; i < sceneProperties->mNumSceneInfoCharacters; ++i)
    {
        // The scene's records are consecutive from mPosSceneInfoStart.
        SceneBinCharacterInfo_t *characterInfo = GetSceneCharacterInfoFromIndex(sceneProperties->mPosSceneInfoStart + i);
        XCORE_PRINT("Scene", "\n[Scene] EntityBinInfoSceneCharacter\n");

        XCORE_PRINT("Scene", "[Scene] mName = %s\n", characterInfo->mName);
        XCORE_PRINT("Scene", "[Scene] mCategory = %s\n", characterInfo->mCategory);
        XCORE_PRINT("Scene", "[Scene] mStartAnimDB = %s\n", characterInfo->mStartAnimDB);
        XCORE_PRINT("Scene", "[Scene] mStartAnimName = %s\n", characterInfo->mStartAnimName);
    }
}

/// Prints the scene bin's header, then every scene (DumpSceneProperties).
// 0x82F56A78
void SceneBinDirectory::Dump()
{
    const SceneBinFileHeader_t *header = reinterpret_cast<const SceneBinFileHeader_t *>(mBuffer);
    XCORE_PRINT("Scene", "\n[Scene] Scene Bin FileHeader\n");
    XCORE_PRINT("Scene", "[Scene] hdr fileIDA = 0x%08x\n", header->fileIDA);
    XCORE_PRINT("Scene", "[Scene] hdr fileIDB = 0x%08x\n", header->fileIDB);
    XCORE_PRINT("Scene", "[Scene] hdr numScenes = 0x%08x\n", header->numScenes);
    XCORE_PRINT("Scene", "[Scene] hdr numSceneInfo = 0x%08x\n", header->numSceneInfos);

    const unsigned int sceneCount = GetSceneCount();
    for (unsigned int i = 0; i < sceneCount; ++i)
    {
        DumpSceneProperties(GetScenePropertiesFromIndex(i));
    }
}

/**
  \brief Asks addLoader for the loaders of the scene's characters: each character's schema
         (with its category) and its start animation database.
  \param sceneHash  The scene; nothing for an unknown scene.
  \param addLoader  Receives the loaders (the scene loader).
*/
// 0x82F672E8
void SceneBinDirectory::AddLoaders(unsigned int sceneHash, IAddLoader *addLoader)
{
    SceneBinProperties_t *sceneProperties = GetSceneProperties(sceneHash);
    if (sceneProperties != NULL)
    {
        for (int i = 0; i < sceneProperties->mNumSceneInfoCharacters; ++i)
        {
            SceneBinCharacterInfo_t *characterInfo = GetSceneCharacterInfoFromIndex(sceneProperties->mPosSceneInfoStart + i);
            const Schema::CharacterSchema::Category category = Schema::CharacterSchema::GetCategory(characterInfo->mCategory);
            addLoader->AddSceneCharacterLoader(sceneHash, characterInfo->mName, category);
            addLoader->AddSceneCharacterAnimLoader(sceneHash, characterInfo->mStartAnimDB);
        }
    }
}

/**
  \brief Instances the scene's characters (scene character manager) and adds each one created to
         addEntities (the scene).
  \param sceneHash    The scene; must be known (no check).
  \param addEntities  Receives the entities.
*/
// 0x82F7E5A8
void SceneBinDirectory::AddEntities(unsigned int sceneHash, IAddEntities *addEntities)
{
    SceneCharacterManager *characterManager = SingletonHolder<SceneManager, DynamicMemorySingletonTypeTraits<SceneManager> >::Get().GetImpl()->CharacterManager();
    SceneBinProperties_t *sceneProperties = GetSceneProperties(sceneHash);
    for (int i = 0; i < sceneProperties->mNumSceneInfoCharacters; ++i)
    {
        SceneBinCharacterInfo_t *characterInfo = GetSceneCharacterInfoFromIndex(sceneProperties->mPosSceneInfoStart + i);
        IEntity *entity = characterManager->InstanceCharacter(sceneHash, characterInfo->mName, characterInfo->mStartAnimDB, characterInfo->mStartAnimName);
        if (entity != NULL)
        {
            addEntities->AddEntity(entity);
        }
    }
}

/// The name of a scene type (smSceneTypeStringTable).
// 0x82F56BF8
const char *SceneBinDirectory::GetTypeName(eSceneType sceneType)
{
    return smSceneTypeStringTable[sceneType];
}

/// The scene type named sceneTypeName (SCENE_TYPE_NONE for an unknown name).
// 0x82F56C18
eSceneType SceneBinDirectory::ConvertTypeStringToEnum(const char *sceneTypeName)
{
    eSceneType sceneType = SCENE_TYPE_NONE;
    const char **typeName = smSceneTypeStringTable;
    int i = SCENE_TYPE_NONE;
    do
    {
        if (rw::core::stdc::StringCompare(sceneTypeName, *typeName) == 0)
        {
            sceneType = (eSceneType)i;
            break;
        }
        ++i;
        ++typeName;
    }
    while (i < SCENE_TYPE_COUNT);
    return sceneType;
}

/// The console path of a data file: "data\" + inName with the console's slashes.
// 0x82F56C90
void SceneBinDirectory::BuildConsolePath(const char *inName, char *outName)
{
    char fullFileName[256];
    rw::core::stdc::Sprintf(fullFileName, "%s%s", "data\\", inName);
    xcore::ConvertSlashes(fullFileName, outName);
}

} // namespace Scene
} // namespace Sk8
