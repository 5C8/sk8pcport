// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Collection: the audio core's pool of items with handles.

#ifndef RW_AUDIO_CORE_PRIVATE_COLLECTION_H
#define RW_AUDIO_CORE_PRIVATE_COLLECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "generated/attribsys/codegen.h"
#include "rw/audio/core/private/linklist.h"

// Attrib::Collection, which the generator had put here (this is the only collection.h in the PDB's
// file list), is AttribSys's: attribsys/runtime/common/attribprivate.h.
#include "attribsys/runtime/common/attribprivate.h"

namespace rw {
namespace audio {
namespace core {

/// Pool of items that are tracked through handles (the audio System's and TimerManager's timer clients, the plug-ins'
/// instances). The items' nodes live in blocks allocated from the System's allocator ("rw::audio::core::Collection:
/// NodeBlock"), each node on the free or on the used list. AddItem takes a free node (growing the pool with AddCapacity when
/// none is left) and ties it to the handle in both directions; RemoveItem gives the node back; Clear releases every used
/// node, Release frees the blocks, Defragment moves the items out of the first block, when the other blocks have room, to
/// free it.
class Collection
{
public:
    struct ItemNode;

    /// What a client keeps for its item: the item's node, null while it is not in the pool.
    struct ItemHandle
    {
        Collection::ItemNode *pNode;

        // 0x83127A28
        ItemHandle() : pNode(0)
        {
        }
    };

    /// One slot of the pool (12 bytes): list links and the handle that owns it, null while the slot is free.
    struct ItemNode
    {
        ListDNode node;
        Collection::ItemHandle *pHandle;
    };

    /// Header of a block of nodes (link to the next block and the node count); the array of ItemNode follows it.
    struct NodeBlockHeader
    {
        ListNode node;
        int size;

        // 0x83127A68
        Collection::ItemNode *GetNodeArray()
        {
            // The block's nodes follow its header.
            return reinterpret_cast<Collection::ItemNode *>(this + 1);
        }
    };

private:
    ListQueue mNodeBlocks;
    ListDStack mFree;
    ListDStack mUsed;
    int mSize;
    int mCapacity;

public:
    // 0x83127A38
    Collection() : mSize(0), mCapacity(0)
    {
    }

    ~Collection();

    bool AddItem(Collection::ItemHandle *pHandle);

    void RemoveItem(Collection::ItemHandle *pHandle);

    Collection::ItemNode *RemoveItemDeferred(Collection::ItemHandle *pHandle);

    void RemoveNode(Collection::ItemNode *pNode);

    bool Contains(Collection::ItemNode *pNode);

    bool Contains(Collection::ItemHandle *pHandle);

    Collection::ItemNode *GetNodes();

    // not in the binary (inline, as in the rwaudiocore 2.11.00 reference)
    int GetSize()
    {
        return mSize;
    }

    // 0x83127A60
    int GetCapacity()
    {
        return mCapacity;
    }

    bool AddCapacity(int capacity);

    bool Defragment();

    void Clear();

    void Release();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_COLLECTION_H
