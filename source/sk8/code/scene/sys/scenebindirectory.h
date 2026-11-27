// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Scene::SceneBinDirectory: scene directory read from the scene.bin file.

#ifndef SCENE_SYS_SCENEBINDIRECTORY_H
#define SCENE_SYS_SCENEBINDIRECTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sceneloader.h"
#include "scene/iscenedirectory.h"

namespace Sk8 {
namespace Scene {

class IAddEntities;
class IAddLoader;

/// Scene directory loaded from "data\scene\scene.bin" (52 bytes): the file buffer with its header, scene
/// properties and scene info sizes, and a hash map from scene hash to SceneBinProperties_t. Answers the scene
/// queries (name, type, camera track, skippable, controls replay, non-visible indicator, has characters), adds the
/// loaders and entities of a scene and dumps the directory.
class SceneBinDirectory : public ISceneDirectory
{
    typedef eastl::hash_map<unsigned int,SceneBinProperties_t *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> PropertiesMap_t;
    typedef eastl::pair<eastl::hashtable_iterator<eastl::pair<unsigned int const ,SceneBinProperties_t *>,0,0>,eastl::hashtable_iterator<eastl::pair<unsigned int const ,SceneBinProperties_t *>,0,0> > PropertiesMapRangePair_t;
    const char *mBuffer;
    unsigned int mHeaderSize;
    unsigned int mScenePropertiesSize;
    unsigned int mSceneInfoSize;
    eastl::hash_map<unsigned int,SceneBinProperties_t *,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> mPropertiesMap;

public:
    SceneBinDirectory();

    virtual ~SceneBinDirectory();

    virtual unsigned int GetSceneCount();

    virtual unsigned int GetSceneHashFromIndex(unsigned int index);

    SceneBinProperties_t *GetScenePropertiesFromIndex(unsigned int index);

    SceneBinCharacterInfo_t *GetSceneCharacterInfoFromIndex(unsigned int index);

    virtual unsigned int ConvertStringToSceneHash(const char *nameStr);

    virtual bool IsSceneHashValid(unsigned int sceneHash);

    virtual bool IsSceneSkippable(unsigned int sceneHash);

    virtual bool IsSceneControllingReplay(unsigned int sceneHash);

    virtual bool IsSceneNonVisIndicator(unsigned int sceneHash);

    virtual bool IsSceneWithCharacters(unsigned int sceneHash);

    virtual void GetSceneName(unsigned int sceneHash, char *nameStr, unsigned int maxNameLength);

    const char *GetSceneNamePtr(unsigned int sceneHash);

    virtual eSceneType GetSceneType(unsigned int sceneHash);

    virtual void GetSceneTypeName(eSceneType type, char *nameStr, unsigned int maxNameLength);

    virtual int GetSceneCameraTrack(unsigned int sceneHash);

    virtual void DumpScene(unsigned int hash);

    void Init();

    void Purge();

    void AddLoaders(unsigned int sceneHash, IAddLoader *addLoader);

    void AddEntities(unsigned int sceneHash, IAddEntities *addEntities);

    SceneBinProperties_t *GetSceneProperties(unsigned int sceneHash);

    SceneBinProperties_t *GetSceneProperties(const char *sceneName);

    SceneBinCharacterInfo_t *GetSceneCharacterInfo(unsigned int sceneHash, int characterIndex);

    SceneBinCharacterInfo_t *GetSceneCharacterInfo(const char *sceneName, int characterIndex);

    static const char *GetTypeName(eSceneType sceneType);

    static eSceneType ConvertTypeStringToEnum(const char *sceneTypeName);

    void Dump();

private:
    unsigned int GetSceneInfoCount();

    void DumpSceneProperties(SceneBinProperties_t *sceneProperties);

    void BuildConsolePath(const char *inName, char *outName);
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SYS_SCENEBINDIRECTORY_H
