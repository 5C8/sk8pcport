// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE context manager: the registry of the cinematic contexts and the camera groups (one per scene) each holds.

#include "icecontextmanager.h"

#include "icedata.h"
#include "ICE/runtime/user/plugins/iceusercontext.h"
#include "xcore/impl/assert.h"

ICEContextManager TheICEContextManager;

/**
  \brief Creates the context manager: registers the game's contexts (ICE::RegisterContext) and then the internal
         Shake context, whose camera groups hold the camera shake takes.
*/
// 0x83941318
ICEContextManager::ICEContextManager()
: mNumContexts(0)
{
    ICE::RegisterContext();
    // Registered through the global, as ICE::RegisterContext does.
    TheICEContextManager.RegisterContext(new ICEContext(eICE_SHAKE_DATA, "Shake", 0x80000002, true, false, false));
}

/**
  \brief Deletes all contexts with their camera groups.
*/
// 0x83941410
ICEContextManager::~ICEContextManager()
{
    while (!mContexts.IsEmpty())
        delete mContexts.RemoveHead();
    mNumContexts = 0;
}

/**
  \brief Adds a context at the end of the context list.
  \param c  The context; must not be NULL.
*/
// RegisterContext sits on its line in the original ICEContextManager.cpp: its assert passes __LINE__ (36).
#line 33
// 0x8393A190
void ICEContextManager::RegisterContext(ICEContext *c)
{
    XCORE_ASSERT(c);
    if (c != NULL)
    {
        mContexts.AddTail(c);
        mNumContexts++;
    }
}

/**
  \brief Does nothing: the contexts are registered by the constructor.
*/
// 0x83936190
void ICEContextManager::Init()
{
}

/**
  \brief Finds the camera group of a scene in a context.
  \param contextID  Id of the context.
  \param sceneHash  Hash of the scene.
  \return           The camera group, or NULL when the context or its group for the scene does not exist.
*/
// 0x8393D490
ICEGroup *ICEContextManager::GetCameraGroup(int contextID, unsigned int sceneHash)
{
    ICEContext *context = GetContextByID(contextID);
    if (context != NULL)
        return context->GetCameraGroup(sceneHash);
    return NULL;
}

/**
  \brief Finds a camera group by position.
  \param index  Position of the context in the context list.
  \param x      Position of the camera group in the context's group list.
  \return       The camera group, or NULL when either position is past the end of its list.
*/
// 0x8393D4F8
ICEGroup *ICEContextManager::GetCameraGroupByIndex(int index, int x)
{
    ICEContext *context = GetContextByIndex(index);
    if (context != NULL)
        return context->GetCameraGroupByIndex(x);
    return NULL;
}

/**
  \brief Returns the camera group of a scene in a context, creating it when the context has none for the scene yet.
  \param contextID  Id of the context.
  \param sceneHash  Hash of the scene.
  \return           The camera group, or NULL when no context has the id.
*/
// 0x8393E780
ICEGroup *ICEContextManager::AddCameraGroup(int contextID, unsigned int sceneHash)
{
    ICEContext *context = GetContextByID(contextID);
    if (context != NULL)
        return context->AddCameraGroup(sceneHash);
    return NULL;
}

/**
  \brief Removes and deletes the camera group of a scene, with its takes, from every context with the id.
  \param contextID  Id of the context.
  \param sceneHash  Hash of the scene.
*/
// 0x8393F6C0
void ICEContextManager::RemoveCameraGroup(int contextID, unsigned int sceneHash)
{
    for (ICEContext *context = mContexts.GetHead(); context != mContexts.EndOfList(); context = context->GetNext())
    {
        if (context->GetID() == contextID)
            context->RemoveCameraGroup(sceneHash);
    }
}

/**
  \brief Removes and deletes all camera groups, with their takes, of every context with the id.
  \param contextID  Id of the context.
*/
// 0x8393E7C0
void ICEContextManager::RemoveAll(int contextID)
{
    for (ICEContext *context = mContexts.GetHead(); context != mContexts.EndOfList(); context = context->GetNext())
    {
        if (context->GetID() == contextID)
            context->RemoveAll();
    }
}

/**
  \brief Finds a context by the id of its data chunk.
  \param chunkID  Chunk id of the context.
  \return         The first context with the chunk id, or NULL.
*/
// 0x8393A200
ICEContext *ICEContextManager::GetContextByChunkID(unsigned int chunkID)
{
    for (ICEContext *context = mContexts.GetHead(); context != mContexts.EndOfList(); context = context->GetNext())
    {
        if (context->GetChunkID() == chunkID)
            return context;
    }
    return NULL;
}

/**
  \brief Finds a context by id.
  \param id  Id of the context (ICEContextIDs or ICECoreContextIDs).
  \return    The first context with the id, or NULL.
*/
// 0x8393A230
ICEContext *ICEContextManager::GetContextByID(int id)
{
    for (ICEContext *context = mContexts.GetHead(); context != mContexts.EndOfList(); context = context->GetNext())
    {
        if (context->GetID() == id)
            return context;
    }
    return NULL;
}

/**
  \brief Finds a context by position.
  \param x  Position of the context in the context list.
  \return   The context, or NULL when x is past the end of the list.
*/
// 0x8393A260
ICEContext *ICEContextManager::GetContextByIndex(int x)
{
    int index = 0;
    for (ICEContext *context = mContexts.GetHead(); context != mContexts.EndOfList(); context = context->GetNext())
    {
        if (x == index)
            return context;
        index++;
    }
    return NULL;
}

/**
  \brief Creates a context with no camera groups.
  \param id          Id of the context.
  \param n           Name of the context.
  \param chunkId     Id of the context's data chunk.
  \param internal    Whether the context is internal to ICE (not one of the game's).
  \param scenebased  Whether the context has one camera group per scene.
  \param proxy       Whether the context is a scene proxy.
*/
// 0x8393E808
ICEContext::ICEContext(int id, const char *n, unsigned int chunkId, bool internal, bool scenebased, bool proxy)
: mID(id),
  mName(n),
  mChunkID(chunkId),
  mInternal(internal),
  mSceneBased(scenebased),
  mSceneProxy(proxy),
  mNumGroups(0)
{
}

/**
  \brief Deletes the context's camera groups with their takes.
*/
// 0x8393E838
ICEContext::~ICEContext()
{
    RemoveAll();
}

/**
  \brief Finds the camera group of a scene.
  \param scene_hash  Hash of the scene.
  \return            The camera group, or NULL.
*/
// 0x8393A298
ICEGroup *ICEContext::GetCameraGroup(unsigned int scene_hash)
{
    for (ICEGroup *group = mCameraGroups.GetHead(); group != mCameraGroups.EndOfList(); group = group->GetNext())
    {
        if (scene_hash == group->GetHandle())
            return group;
    }
    return NULL;
}

/**
  \brief Finds a camera group by position.
  \param x  Position of the camera group in the group list.
  \return   The camera group, or NULL when x is past the end of the list.
*/
// 0x8393A2C8
ICEGroup *ICEContext::GetCameraGroupByIndex(int x)
{
    int index = 0;
    for (ICEGroup *group = mCameraGroups.GetHead(); group != mCameraGroups.EndOfList(); group = group->GetNext())
    {
        if (index == x)
            return group;
        index++;
    }
    return NULL;
}

/**
  \brief Returns the camera group of a scene, creating it (empty, at the end of the group list) when there is none.
  \param sceneHash  Hash of the scene.
  \return           The camera group.
*/
// 0x8393D570
ICEGroup *ICEContext::AddCameraGroup(unsigned int sceneHash)
{
    ICEGroup *group = GetCameraGroup(sceneHash);
    if (group == NULL)
    {
        // As in the binary, the allocation is not checked.
        group = new ICEGroup;
        group->SetHandle(sceneHash);
        group->SetContext(mID);
        mCameraGroups.AddTail(group);
        mNumGroups++;
    }
    return group;
}

/**
  \brief Removes and deletes the camera group of a scene with its takes and assembly takes.
  \param sceneHash  Hash of the scene.
*/
// 0x8393E870
void ICEContext::RemoveCameraGroup(unsigned int sceneHash)
{
    ICEGroup *group = GetCameraGroup(sceneHash);
    if (group != NULL)
    {
        group->FlushTakes();
        group->FlushAssemblyTakes();
        mCameraGroups.Remove(group);
        mNumGroups--;
        delete group;
    }
}

/**
  \brief Removes and deletes all camera groups with their takes and assembly takes.
*/
// 0x8393D690
void ICEContext::RemoveAll()
{
    while (!mCameraGroups.IsEmpty())
    {
        ICEGroup *group = mCameraGroups.RemoveHead();
        group->FlushTakes();
        group->FlushAssemblyTakes();
        delete group;
    }
    mNumGroups = 0;
}
