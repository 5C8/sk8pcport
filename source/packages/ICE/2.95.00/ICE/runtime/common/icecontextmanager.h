// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE contexts (the cinematic contexts the game registers, each with its camera groups) and their manager.

#ifndef ICE_RUNTIME_COMMON_ICECONTEXTMANAGER_H
#define ICE_RUNTIME_COMMON_ICECONTEXTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "icelist.h"

class ICEGroup;

/// Ids of the contexts the ICE core registers itself (the game's own ids are ICEContextIDs, iceusercontext.h):
/// eICE_SHAKE_DATA is the internal "Shake" context the ICEContextManager constructor creates, whose camera groups
/// hold the camera shake takes.
enum ICECoreContextIDs
{
    eICE_SHAKE_DATA = 1000,
};

/// A cinematic context registered with the ICE runtime (id, name, data chunk id, internal/scene-based/
/// scene-proxy flags) and its camera groups, one ICEGroup of takes per scene hash.
class ICEContext : public ICETNode<ICEContext>
{
    int mID;
    const char *mName;
    unsigned int mChunkID;
    bool mInternal;
    bool mSceneBased;
    bool mSceneProxy;
    int mNumGroups;
    ICETList<ICEGroup> mCameraGroups;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEContext");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEContext(int id, const char *n, unsigned int chunkId, bool internal, bool scenebased, bool proxy);

    ~ICEContext();

    int GetID()
    {
        return mID;
    }

    const char *GetName()
    {
        return mName;
    }

    unsigned int GetChunkID()
    {
        return mChunkID;
    }

    bool GetSceneBased()
    {
        return mSceneBased;
    }

    bool GetSceneProxy();

    bool GetInternal()
    {
        return mInternal;
    }

    int GetNumGroups()
    {
        return mNumGroups;
    }

    ICEGroup *GetCameraGroup(unsigned int scene_hash);

    ICEGroup *GetCameraGroupByIndex(int x);

    ICEGroup *AddCameraGroup(unsigned int sceneHash);

    void RemoveCameraGroup(unsigned int sceneHash);

    void RemoveAll();
};

/// Registry of the ICE contexts (TheICEContextManager): finds contexts by id, chunk id or index and
/// forwards camera group lookups, creation and removal to them.
class ICEContextManager
{
    int mNumContexts;
    ICETList<ICEContext> mContexts;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEContextManager();

    ~ICEContextManager();

    void RegisterContext(ICEContext *c);

    void Init();

    ICEGroup *GetCameraGroupByIndex(int index, int x);

    ICEGroup *GetCameraGroup(int contextID, unsigned int sceneHash);

    ICEGroup *AddCameraGroup(int contextID, unsigned int sceneHash);

    void RemoveCameraGroup(int contextID, unsigned int sceneHash);

    void RemoveAll(int contextID);

    ICEContext *GetContextByChunkID(unsigned int chunkID);

    ICEContext *GetContextByID(int id);

    ICEContext *GetContextByIndex(int x);

    int GetNumContexts()
    {
        return mNumContexts;
    }
};

extern ICEContextManager TheICEContextManager;

#endif // ICE_RUNTIME_COMMON_ICECONTEXTMANAGER_H
