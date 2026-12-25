// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::cLuaStateManager: the challenge Lua state, its private memory pool and the heap snapshot it is reset to.
#include "luastatemanager.h"

#include "luabindutil.h"
#include "luastateutility.h"
#include "challenge/stategraph/activity.h"
#include "user/challengeuserinclude.h"
#include "scaffold/core/confman/consolevar.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/compress.h"
#include "xcore/impl/print.h"
#include <string.h>
extern "C" {
#include "lauxlib.h"
#include "lualib.h"
#include "lstate.h"
}

namespace ChallengeRuntime {

#line 17
static cVarBoolRef kLuaStateManagerVerbose("Challenge_ChallengeRuntime_LuaStateManager", "kLuaStateManagerVerbose", "Verbose", false, NULL);
static cVarBoolRef kLuaStateManagerTraceLuaIndex("Challenge_ChallengeRuntime_LuaStateManager", "kLuaStateManagerTraceLuaIndex", "Trace Lua Index", false, NULL);
static cVarBoolRef kLuaStateManagerPrintGlobalsOnPanic("Challenge_ChallengeRuntime_LuaStateManager", "kLuaStateManagerPrintGlobalsOnPanic", "Print Global On Panic", false, NULL);

// The #line directives put the __LINE__ of the asserts and prints (and each function) on the original lines.

/**
  \brief Creates the memory pool and the Lua state, with the libraries, the game's bindings and the activity metatables.
  \param memPoolSize      Size of the pool the Lua state allocates from.
  \param luaStateUtility  The game's Lua bindings.
*/
// 0x83784CF0
cLuaStateManager::cLuaStateManager(unsigned int memPoolSize, ILuaStateUtility &luaStateUtility)
: LuaActivityAttributes(Attrib::Gen::challenges::ClassKey(), luaStateUtility)
, MemPoolSize(memPoolSize)
, MemPoolUsed(0)
, MemPoolBlock(NULL)
, HeapSnapshot(NULL)
, HeapSnapshotSize(0)
, HeapSnapshotCompressedSize(0)
, HeapSnapshotCompressed(false)
, NeedToResetHeap(false)
, MessagesBeingDelivered(0)
#line 33
{
    InitializeInternalData();
    CreateState(luaStateUtility);
}

/**
  \brief Closes the Lua state and frees the pool, the snapshot and the emergency allocations.
*/
// 0x83781A70
cLuaStateManager::~cLuaStateManager()
#line 39
{
    if (ChallengeLuaState != NULL)
    {
        lua_close(ChallengeLuaState);
    }

    if (MemPoolBlock != NULL)
    {
        delete[] MemPoolBlock;
    }
    MemPoolBlock = NULL;
    MemPoolSize = 0;


    FreeResetSnapshot();
    FreeEmergencyAllocations();

    LargeFreeBlocks.clear();
}

/**
  \brief Creates the Lua state on the pool allocator, opens the standard libraries and binds the game's functions, the
         activity metatables and the message exporters. The garbage collector is left stopped.
  \param luaStateUtility  The game's Lua bindings.
*/
// 0x83784818
void cLuaStateManager::CreateState(ILuaStateUtility &luaStateUtility)
#line 62
{
    ChallengeLuaState = lua_newstate(cLuaStateManager::LuaRealloc, this);
    XCORE_ASSERT(this->ChallengeLuaState);

    lua_atpanic(ChallengeLuaState, cLuaStateManager::LuaPanic);


    luaL_openlibs(ChallengeLuaState);

    luaStateUtility.PerformLuaCBinding(ChallengeLuaState);
    luaStateUtility.PerformLuaGlobalBinding(ChallengeLuaState);
    luaStateUtility.PerformChallengeBinding(ChallengeLuaState);

    BindActivityAcceessors(ChallengeLuaState, "cActivity");

    BindAllMessageExportersToLua(ChallengeLuaState);

    // The heap is reset to its snapshot instead of being collected.
    lua_gc(ChallengeLuaState, LUA_GCSTOP, 0);
}

/**
  \brief Allocates and clears the memory pool and empties the small-block free chains.
*/
// 0x83779EC8
void cLuaStateManager::InitializeInternalData()
#line 85
{
    MemPoolBlock = new ("cLuaStateManager::MemPoolBlock", EA::Allocator::MEM_PERM) unsigned char[MemPoolSize];

    memset(MemPoolBlock, 0, MemPoolSize);
    memset(SmallFreeBlockChain, 0, sizeof(SmallFreeBlockChain));
}

/**
  \brief Frees the blocks allocated outside the pool when it ran out.
*/
// 0x8377DC70
void cLuaStateManager::FreeEmergencyAllocations()
#line 94
{
    for (tEmergencyAllocList::iterator it = EmergencyBlocks.begin(); it != EmergencyBlocks.end(); ++it)
    {
        delete[] *it;
    }

    EmergencyBlocks.clear();
}

/**
  \brief Restores the Lua heap from the snapshot TakeResetSnapshot took, after telling the notifiers; does nothing while
         messages are being delivered.
*/
// 0x8377DCF0
void cLuaStateManager::ResetHeap()
#line 105
{

    XCORE_ASSERT_MSG(MessagesBeingDelivered == 0, "ERROR: Can't reset the Lua heap with messages in flight");
    if (MessagesBeingDelivered <= 0)
    {
        // Let the objects that keep data in the Lua state save or drop it before it is overwritten.
#line 115
        for (tNotifyVector::iterator it = NotifyVector.begin(); it != NotifyVector.end(); ++it)
        {
            IFlushedStateNotifier *notifier = *it;
            notifier->NofityLuaStateFlushed();
        }

        // The pool goes back to its state at snapshot time: no emergency blocks, no free blocks.
        FreeEmergencyAllocations();

        memset(SmallFreeBlockChain, 0, sizeof(SmallFreeBlockChain));
        LargeFreeBlocks.clear();


        if (HeapSnapshotCompressed)
        {
            xcore::RefPackCompression decompressor;
            unsigned int decompressedSize = decompressor.DecompressBuffer(HeapSnapshot, HeapSnapshotCompressedSize, MemPoolBlock);
            XCORE_ASSERT_MSG(decompressedSize == HeapSnapshotSize, "Lua heap snapshot decompressed to a different size... memory stomp?");
        }
        else
        {
            memcpy(MemPoolBlock, HeapSnapshot, HeapSnapshotSize);
        }

        MemPoolUsed = HeapSnapshotSize;
        NeedToResetHeap = false;
        XCORE_PRINT("Default", "[challenge] Lua heap reset: the activities' variables were saved and are restored\n");   // PC: logged

        if (kLuaStateManagerVerbose)
        {
            XCORE_PRINT("Challenge", "LUAMEM [%2dk]: %-7s\n", MemPoolUsed >> 10, "RESET");
        }
    }
}

/**
  \brief Resets the heap now if no message is being delivered, otherwise when the last delivery ends (EndDelivery).
*/
// 0x8377DE78
void cLuaStateManager::ResetHeapWhenSafe()
#line 152
{



    if (CanResetHeap())
    {
        ResetHeap();
    }
    else
    {
        NeedToResetHeap = true;
    }
}

/**
  \brief Tells whether the heap can be reset now (no message is being delivered).
  \return  True when no delivery is in progress.
*/
// 0x83779F40
bool cLuaStateManager::CanResetHeap() const
#line 168
{
    return MessagesBeingDelivered < 1;
}

/**
  \brief Adds an object to tell before the heap is reset.
  \param notifier  The object.
*/
// 0x83782DD8
void cLuaStateManager::AddNotifier(IFlushedStateNotifier *notifier)
#line 174
{
    NotifyVector.push_back(notifier);
}

/**
  \brief Removes an object added with AddNotifier.
  \param notifier  The object.
*/
// 0x83780030
void cLuaStateManager::RemoveNotifier(IFlushedStateNotifier *notifier)
#line 180
{
    NotifyVector.remove(notifier);
}

/**
  \brief A message delivery begins: heap resets wait until it ends.
*/
// 0x83779F60
void cLuaStateManager::BeginDelivery()
#line 186
{
    ++MessagesBeingDelivered;
}

/**
  \brief A message delivery ends: does the heap reset requested during the delivery once none is left.
*/
// 0x8377DEA8
void cLuaStateManager::EndDelivery()
#line 192
{
    --MessagesBeingDelivered;
    XCORE_ASSERT(this->MessagesBeingDelivered >= 0);

    if (NeedToResetHeap)
    {
        if (MessagesBeingDelivered < 1)
        {
            ResetHeap();
        }
    }
}

/**
  \brief Lua allocator function (lua_Alloc) of the state: forwards to the manager's pool.
  \param ud        The cLuaStateManager (lua_newstate's userdata).
  \param oldblock  Block to resize or free, or NULL.
  \param oldsize   Its size.
  \param newsize   Size wanted; 0 frees the block.
  \return          The new block (NULL when freed).
*/
// 0x83783D38
void *cLuaStateManager::LuaRealloc(void *ud, void *oldblock, unsigned int oldsize, unsigned int newsize)
#line 207
{
    cLuaStateManager *instance = static_cast<cLuaStateManager *>(ud);
    XCORE_ASSERT(instance);
    return instance->Realloc(static_cast<unsigned char *>(oldblock), oldsize, newsize);
}

/**
  \brief Lua panic function: prints the error message and the stack (and the globals if asked to), then asserts.
  \param state  The Lua state.
  \return       0 (not reached).
*/
// 0x8377BE70
int cLuaStateManager::LuaPanic(lua_State *state)
#line 214
{
    if (lua_isstring(state, 1))
    {
        XCORE_PRINT("Challenge", "LUA PANIC: %s\n", lua_tostring(state, 1));
#if defined(SK8_PC)
        XCORE_PRINT("Default", "LUA PANIC: %s\n", lua_tostring(state, 1));  // PC: the Challenge channel is off by default
#endif
    }

    LuaBindUtil::DumpStack(state, 1);
    if (kLuaStateManagerPrintGlobalsOnPanic)
    {
        LuaBindUtil::DebugPrintGlobals(state);
    }

    XCORE_ASSERT(0);
    return 0;
}

/**
  \brief Allocates, resizes or frees a block of the Lua heap (lua_Alloc semantics).
  \param oldblock  Block to resize or free, or NULL.
  \param oldsize   Its size.
  \param newsize   Size wanted; 0 frees the block.
  \return          The new block (NULL when freed).
*/
// 0x83783538
unsigned char *cLuaStateManager::Realloc(unsigned char *oldblock, unsigned int oldsize, unsigned int newsize)
#line 231
{
    unsigned char *newblock = NULL;

    if (newsize != 0)
    {
        newblock = Alloc(newsize);

        if (oldblock != NULL)
        {
            memcpy(newblock, oldblock, oldsize < newsize ? oldsize : newsize);
        }
    }

    if (oldblock != NULL)
    {
        Free(oldblock, oldsize);
    }


    if (kLuaStateManagerVerbose)
    {
#line 256
        XCORE_PRINT("Challenge", "LUAMEM [%2dk]: %-7s %4d bytes (%08X)\n", MemPoolUsed >> 10, newsize > 0 ? (oldsize > 0 ? "REALLOC" : "ALLOC") : "FREE", newsize != 0 ? newsize : oldsize, newblock != NULL ? newblock : oldblock);
    }


    return newblock;
}

/**
  \brief Allocates a block of the Lua heap: from the free chain of its 8-byte size class (small blocks) or the large
         free block map, else from the end of the pool; when the pool is full, outside it (an emergency allocation,
         freed by the next heap reset).
  \param size  Size in bytes.
  \return      The block (8-byte aligned in the pool).
*/
// 0x83782E08
unsigned char *cLuaStateManager::Alloc(unsigned int size)
#line 264
{
    // Size class: the number of 8-byte units. A free block's first word links it to the next free block of its class.
    unsigned int blockIdx = (size + 7) >> 3;


    if (blockIdx != 0)
    {
        if (blockIdx < kSmallBlock_NumChains)
        {

            unsigned char *block = SmallFreeBlockChain[blockIdx];

            if (block != NULL)
            {
                SmallFreeBlockChain[blockIdx] = *reinterpret_cast<unsigned char **>(block);
                return block;
            }
        }
        else
        {
#line 288
            tLargeFreeBlockMap::iterator it = LargeFreeBlocks.find(blockIdx);

            if (it != LargeFreeBlocks.end())
            {
                unsigned char *block = it->second;
                unsigned char *nextBlock = *reinterpret_cast<unsigned char **>(block);

                if (nextBlock != NULL)
                {
                    LargeFreeBlocks[blockIdx] = nextBlock;
                }
                else
                {
                    LargeFreeBlocks.erase(it);
                }

                return block;
            }
        }
    }


    if (MemPoolUsed + size < MemPoolSize)
    {
        unsigned char *block = &MemPoolBlock[MemPoolUsed];

        MemPoolUsed = (MemPoolUsed + size + 7) & ~7u;

        // Ask for a reset (at the next safe point) before the pool runs out.
        if (MemPoolUsed + kHeap_MinFreeSpace > MemPoolSize)
        {
            NeedToResetHeap = true;
        }

        return block;
    }

    NeedToResetHeap = true;


    XCORE_PRINT("Challenge", "WARNING: Lua heap overflow, making emergency allocation of %d bytes\n", size);

    unsigned char *block = new ("cLuaStateManager::MemPoolBlock", EA::Allocator::MEM_PERM) unsigned char[size];

    EmergencyBlocks.push_back(block);

    return block;
}

/**
  \brief Frees a block of the Lua heap: an emergency block is deleted, a pool block goes on the free chain of its size
         class (small) or into the large free block map.
  \param block  The block.
  \param size   Its size in bytes.
*/
// 0x83782F90
void cLuaStateManager::Free(unsigned char *block, unsigned int size)
#line 338
{
    if (!EmergencyBlocks.empty())
    {

        for (tEmergencyAllocList::iterator it = EmergencyBlocks.begin(); it != EmergencyBlocks.end(); ++it)
        {
            if (*it == block)
            {
                delete[] block;
                EmergencyBlocks.erase(it);
                return;
            }
        }
    }


    XCORE_ASSERT(block >= this->MemPoolBlock);
    XCORE_ASSERT(block < ( this->MemPoolBlock + this->MemPoolUsed ));
    XCORE_ASSERT(((int) block & 0x7) == 0);

    // Size class as in Alloc; the block's first word links it to the previous head of its free list.
    unsigned int blockIdx = (size + 7) >> 3;


    if (blockIdx != 0)
    {
        if (blockIdx < kSmallBlock_NumChains)
        {
            *reinterpret_cast<unsigned char **>(block) = SmallFreeBlockChain[blockIdx];
            SmallFreeBlockChain[blockIdx] = block;
        }
        else
        {
            *reinterpret_cast<unsigned char **>(block) = LargeFreeBlocks[blockIdx];
            LargeFreeBlocks[blockIdx] = block;
        }
    }
}

/**
  \brief Copies the used part of the pool as the heap snapshot ResetHeap restores, RefPack-compressed when there is
         room to compress (the free end of the pool, or a temporary buffer when that is too small).
*/
// 0x8377BF38
void cLuaStateManager::TakeResetSnapshot()
#line 379
{
    FreeResetSnapshot();





    xcore::RefPackCompression compressor;
    unsigned int poolFreeSpace = MemPoolSize - MemPoolUsed;
    unsigned int maxCompressedSize = compressor.GetMaxCompressionSize(MemPoolUsed);

    // Compress into the free end of the pool when it is big enough, else into a temporary buffer.
    unsigned char *compressionBuffer = NULL;
    unsigned char *compressedData;
#line 392
    if (maxCompressedSize <= poolFreeSpace)
    {
        compressedData = &MemPoolBlock[MemPoolUsed];
    }
    else
    {
        compressionBuffer = new ("cLuaStateManager:Snapshot Compression Buffer", EA::Allocator::MEM_PERM) unsigned char[maxCompressedSize];
        compressedData = compressionBuffer;
    }

    // The snapshot is the compressed data, or a plain copy of the pool when there is no buffer.
    unsigned char *snapshotData = MemPoolBlock;

    unsigned int snapshotSize = MemPoolUsed;

    if (compressedData != NULL)
    {
        HeapSnapshotCompressed = true;
        snapshotData = compressedData;

        snapshotSize = compressor.CompressBuffer(MemPoolBlock, MemPoolUsed, compressedData, maxCompressedSize);
        HeapSnapshotCompressedSize = snapshotSize;
    }
    else
    {
        HeapSnapshotCompressed = false;
    }



#line 421
    HeapSnapshotSize = MemPoolUsed;
    HeapSnapshot = new ("cLuaStateManager::HeapSnapshot", EA::Allocator::MEM_PERM) unsigned char[snapshotSize];

    memcpy(HeapSnapshot, snapshotData, snapshotSize);


    if (compressionBuffer != NULL)
    {
        delete[] compressionBuffer;
    }
}

/**
  \brief Frees the heap snapshot.
*/
// 0x83779F70
void cLuaStateManager::FreeResetSnapshot()
#line 435
{
    if (HeapSnapshot != NULL)
    {
        delete[] HeapSnapshot;
    }

    HeapSnapshot = NULL;
    HeapSnapshotSize = 0;
    HeapSnapshotCompressed = false;
}

/**
  \brief Sets up the metatables of the activity userdata (attribute access by field name) and of the attribute array
         userdata tLuaAttribArrayInfo (element access by index, "Count").
  \param state                   The Lua state.
  \param activityMetatableName  Registry name of the activity metatable.
*/
// 0x83780060
void cLuaStateManager::BindActivityAcceessors(lua_State *state, const char *activityMetatableName)
#line 448
{

    LuaBindUtil::LoadMetatable(state, activityMetatableName);

    lua_pushstring(state, "__index");
    lua_pushcfunction(state, cLuaStateManager::ActivityMetaTable__index);
    lua_settable(state, -3);

    lua_pushstring(state, "__len");
    lua_pushcfunction(state, cLuaStateManager::ActivityMetaTable__len);
    lua_settable(state, -3);

    lua_pushstring(state, "__newindex");
    lua_pushcfunction(state, cLuaStateManager::ActivityMetaTable__newindex);
    lua_settable(state, -3);

    lua_pushstring(state, "__eq");
    lua_pushcfunction(state, cLuaStateManager::ActivityMetaTable__eq);
    lua_settable(state, -3);

    lua_pop(state, 1);



    LuaBindUtil::LoadMetatable(state, "tLuaAttribArrayInfo");

    lua_pushstring(state, "__index");
    lua_pushcfunction(state, cLuaStateManager::LuaAttribArrayInfoMetaTable__index);
    lua_settable(state, -3);

    lua_pushstring(state, "__newindex");
    lua_pushcfunction(state, cLuaStateManager::LuaAttribArrayInfoMetaTable__newindex);
    lua_settable(state, -3);

    lua_pushstring(state, "__eq");
    lua_pushcfunction(state, cLuaStateManager::LuaAttribArrayInfoMetaTable__eq);
    lua_settable(state, -3);

    lua_pop(state, 1);
}

/**
  \brief __index of an activity: pushes the value of the activity's attribute named by the key.
  \param luaState  Lua state (1: the activity userdata, 2: the field name).
  \return          1 (the value).
*/
// 0x8377F338
int cLuaStateManager::ActivityMetaTable__index(lua_State *luaState)
#line 491
{
    void *activityData = luaL_checkudata(luaState, 1, "cActivity");
    luaL_argcheck(luaState, activityData != NULL, 1, "cActivity expected");


    cActivity *activity = *static_cast<cActivity **>(activityData);
    const char *fieldName = lua_tostring(luaState, 2);
    unsigned __int64 fieldKey = Attrib::StringToKey(fieldName);
    Attrib::Attribute attribute = activity->GetBase().Get(fieldKey);

    if (kLuaStateManagerTraceLuaIndex)
    {
        XCORE_PRINT("Challenge", "Lua __index: %s\n", fieldName);
    }

    // The activity pointer itself goes in as the attribute instance (no conversion to its Attrib::Instance base): an
    // array attribute becomes a tLuaAttribArrayInfo userdata that keeps it, and LuaAttribArrayInfoMetaTable__index
    // reads it back as the activity.
    tLuaAttribAccessInfo accessInfo;
    accessInfo.LuaState = luaState;
    accessInfo.FieldKey = fieldKey;
    accessInfo.AttribInstance = reinterpret_cast<Attrib::Instance *>(activity);
    accessInfo.Attribute = &attribute;
    accessInfo.AttributeIndex = 0;
    cLuaStateManager *instance = static_cast<cLuaStateManager *>(G(luaState)->ud);
    XCORE_ASSERT(instance != 0);

    instance->LuaActivityAttributes.PushAttributeValue(accessInfo, false);
    SK8_ONLINE(Sk8Online::ScriptAttribute(activity, fieldName, luaState);)   // PC: online, a Spot Battle's rounds (Infinite Rounds)
    return 1;
}

/**
  \brief __len of an activity: pushes nothing.
  \param luaState  Lua state.
  \return          0.
*/
// 0x83779FB8
int cLuaStateManager::ActivityMetaTable__len(lua_State *luaState)
#line 523
{
    return 0;
}

/**
  \brief __newindex of an activity: stores the value (stack index 3) in the activity's attribute named by the key.
  \param luaState  Lua state (1: the activity userdata, 2: the field name, 3: the value).
  \return          0.
*/
// 0x8377F450
int cLuaStateManager::ActivityMetaTable__newindex(lua_State *luaState)
#line 529
{
    void *activityData = luaL_checkudata(luaState, 1, "cActivity");
    luaL_argcheck(luaState, activityData != NULL, 1, "cActivity expected");


    cActivity *activity = *static_cast<cActivity **>(activityData);
    const char *fieldName = lua_tostring(luaState, 2);
    unsigned __int64 fieldKey = Attrib::StringToKey(fieldName);
    Attrib::Attribute attribute = activity->GetBase().Get(fieldKey);

    // The activity pointer goes in as the attribute instance, as in ActivityMetaTable__index.
    tLuaAttribAccessInfo accessInfo;
    accessInfo.LuaState = luaState;
    accessInfo.FieldKey = fieldKey;
    accessInfo.AttribInstance = reinterpret_cast<Attrib::Instance *>(activity);
    accessInfo.Attribute = &attribute;
    accessInfo.AttributeIndex = 0;
    accessInfo.SourcercStackIndex = 3;
    cLuaStateManager *instance = static_cast<cLuaStateManager *>(G(luaState)->ud);
    XCORE_ASSERT(instance != 0);

    instance->LuaActivityAttributes.SetAttributeValue(accessInfo);
    return 0;
}

/**
  \brief __eq of activities: pushes whether both userdata hold the same activity.
  \param luaState  Lua state (1, 2: the activity userdata).
  \return          0: the original returns no result, so the pushed boolean is not used.
*/
// 0x83779FC0
int cLuaStateManager::ActivityMetaTable__eq(lua_State *luaState)
#line 554
{
    void *lhsData = luaL_checkudata(luaState, 1, "cActivity");
    void *rhsData = luaL_checkudata(luaState, 2, "cActivity");

    luaL_argcheck(luaState, lhsData != NULL, 1, "cActivity expected");
    luaL_argcheck(luaState, rhsData != NULL, 2, "cActivity expected");




    lua_pushboolean(luaState, *static_cast<cActivity **>(lhsData) == *static_cast<cActivity **>(rhsData));

    return 0;
}

/**
  \brief __index of an attribute array userdata: pushes the element at a 1-based index, or the element count for "Count".
  \param luaState  Lua state (1: the tLuaAttribArrayInfo userdata, 2: the index or "Count").
  \return          1, or 0 for any other key.
*/
// 0x8377F528
int cLuaStateManager::LuaAttribArrayInfoMetaTable__index(lua_State *luaState)
#line 570
{
    tLuaAttribArrayInfo *arrayInfo = static_cast<tLuaAttribArrayInfo *>(luaL_checkudata(luaState, 1, "tLuaAttribArrayInfo"));
    luaL_argcheck(luaState, arrayInfo != NULL, 1, "tLuaAttribArrayInfo expected");



    // AttribInstance holds the activity (see ActivityMetaTable__index).
    cActivity *activity = reinterpret_cast<cActivity *>(arrayInfo->AttribInstance);
#line 576
    Attrib::Attribute attribute = activity->GetBase().Get(arrayInfo->AttributeKey);


    if (lua_isnumber(luaState, 2))
    {
        XCORE_ASSERT(attribute.IsValid());



        int attributeIndex = static_cast<int>(lua_tonumber(luaState, 2)) - 1;

        XCORE_ASSERT_MSG(attributeIndex >= 0, "Script error - attribute array indices start at 1");

        tLuaAttribAccessInfo accessInfo;
        accessInfo.LuaState = luaState;
        accessInfo.FieldKey = 0;
        accessInfo.AttribInstance = arrayInfo->AttribInstance;
        accessInfo.Attribute = &attribute;
        accessInfo.AttributeIndex = attributeIndex;


        cLuaStateManager *instance = static_cast<cLuaStateManager *>(G(luaState)->ud);
        XCORE_ASSERT(instance != 0);

        instance->LuaActivityAttributes.PushAttributeValue(accessInfo, true);
        return 1;
    }
    else if (lua_isstring(luaState, 2))
    {
        const char *key = lua_tostring(luaState, 2);

        if (strcmp(key, "Count") == 0)
        {
            lua_pushnumber(luaState, static_cast<lua_Number>(attribute.GetLength()));
            return 1;
        }
    }

    return 0;
}

/**
  \brief __newindex of an attribute array userdata: arrays cannot be written from script.
  \param luaState  Lua state.
  \return          0.
*/
// 0x8377A058
int cLuaStateManager::LuaAttribArrayInfoMetaTable__newindex(lua_State *luaState)
#line 618
{
    XCORE_ASSERT(0);
    return 0;
}

/**
  \brief __eq of attribute array userdata: not supported.
  \param luaState  Lua state.
  \return          0.
*/
// 0x8377A090
int cLuaStateManager::LuaAttribArrayInfoMetaTable__eq(lua_State *luaState)
#line 624
{
    XCORE_ASSERT(0);
    return 0;
}

} // namespace ChallengeRuntime
