// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::cLuaStateManager: the challenge runtime's Lua state, its memory pool and heap snapshot.

#ifndef CHALLENGE_LUA_LUASTATEMANAGER_H
#define CHALLENGE_LUA_LUASTATEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "luaattributes.h"
#include "luastateholder.h"
#include "EASTL/fixed_list.h"

namespace ChallengeRuntime {

/// Told when cLuaStateManager::ResetHeap is about to restore the Lua heap from its snapshot, so that objects keeping data in
/// the Lua state (cActivity saves its variables) can save or drop it first.
class IFlushedStateNotifier
{
public:
    IFlushedStateNotifier()
    {
    }

    virtual ~IFlushedStateNotifier()
    {
    }

    virtual void NofityLuaStateFlushed() = 0;
};

/// Owner of the challenge Lua state. Lua allocates from a private memory pool (LuaRealloc: small-block free chains, a map of
/// large free blocks, emergency allocations when the pool runs out); TakeResetSnapshot copies the set-up heap (RefPack-compressed
/// when that pays) and ResetHeap restores it after telling the IFlushedStateNotifier listeners, postponed while messages are
/// being delivered (IMessageDeliveryUpdater). Also binds the activity and attribute-array metatables.
class cLuaStateManager : public ILuaStateHolder, public IMessageDeliveryUpdater
{
public:
    enum
    {
        kHeap_MinFreeSpace = 12288,
        kSmallBlock_NumChains = 16,
    };

    typedef eastl::map<unsigned int,unsigned char *,eastl::less<unsigned int>,eastl::allocator> tLargeFreeBlockMap;
    typedef eastl::list<unsigned char *,eastl::allocator> tEmergencyAllocList;
    typedef eastl::fixed_list<IFlushedStateNotifier *,16,1,eastl::allocator> tNotifyVector;
private:
    cLuaAttributes LuaActivityAttributes;
    lua_State *ChallengeLuaState;
    unsigned int MemPoolSize;
    unsigned int MemPoolUsed;
    unsigned char *MemPoolBlock;
    unsigned char *SmallFreeBlockChain[16];
    eastl::map<unsigned int,unsigned char *,eastl::less<unsigned int>,eastl::allocator> LargeFreeBlocks;
    eastl::list<unsigned char *,eastl::allocator> EmergencyBlocks;
    unsigned char *HeapSnapshot;
    unsigned int HeapSnapshotSize;
    unsigned int HeapSnapshotCompressedSize;
    bool HeapSnapshotCompressed;
    bool NeedToResetHeap;
    eastl::fixed_list<IFlushedStateNotifier *,16,1,eastl::allocator> NotifyVector;
    int MessagesBeingDelivered;

public:
    virtual lua_State *GetLuaState()
    {
        return ChallengeLuaState;
    }

    void TakeResetSnapshot();

    void FreeResetSnapshot();

    void AddNotifier(IFlushedStateNotifier *notifier);

    void RemoveNotifier(IFlushedStateNotifier *notifier);

    virtual void BeginDelivery();

    virtual void EndDelivery();

private:
    void BindActivityAcceessors(lua_State *state, const char *activityMetatableName);

    static int ActivityMetaTable__index(lua_State *luaState);

    static int ActivityMetaTable__len(lua_State *luaState);

    static int ActivityMetaTable__newindex(lua_State *luaState);

    static int ActivityMetaTable__eq(lua_State *luaState);

    static int LuaAttribArrayInfoMetaTable__index(lua_State *luaState);

    static int LuaAttribArrayInfoMetaTable__newindex(lua_State *luaState);

    static int LuaAttribArrayInfoMetaTable__eq(lua_State *luaState);

    // Only cChallengeSystem creates and deletes the Lua state manager (private constructor and destructor).
    friend class cChallengeSystem;

    cLuaStateManager(unsigned int memPoolSize, ILuaStateUtility &luaStateUtility);

    virtual ~cLuaStateManager();

    void InitializeInternalData();

    void CreateState(ILuaStateUtility &luaStateUtility);

public:
    void FreeEmergencyAllocations();

    void ResetHeap();

    void ResetHeapWhenSafe();

    bool CanResetHeap() const;

private:
    static void *LuaRealloc(void *ud, void *oldblock, unsigned int oldsize, unsigned int newsize);

    static int LuaPanic(lua_State *state);

    unsigned char *Alloc(unsigned int size);

    void Free(unsigned char *block, unsigned int size);

    unsigned char *Realloc(unsigned char *oldblock, unsigned int oldsize, unsigned int newsize);
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_LUA_LUASTATEMANAGER_H
