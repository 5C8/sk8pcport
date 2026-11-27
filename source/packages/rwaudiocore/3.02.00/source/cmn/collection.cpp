// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Collection: the pool of handle-tracked items (node blocks, free and used lists).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's collection.cpp (a later version of the same code, with asserts and a disabled list this
/// version lacks), whose names and definition order it follows.

#include "rw/audio/core/system.h"
#include "rw/audio/core/private/collection.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Does nothing: the owner frees the node blocks with Release.
*/
// 0x8313DBF8
Collection::~Collection()
{
}

/**
  \brief Adds an item: takes a node off the free list (growing the pool first when none is left), ties it to the
         handle and puts it on the used list.
  \param pHandle  The item's handle; receives its node.
  \return         true when the pool had to grow and the allocation failed (nothing added), false on success.
*/
// 0x8317DF98
bool Collection::AddItem(Collection::ItemHandle *pHandle)
{
    bool isFailure = false;

    // allocate space if needed
    if (mFree.IsEmpty())
    {
        // we add one to ensure that mSize is non-zero
        isFailure = AddCapacity(mSize + 1);
    }

    if (!isFailure)
    {
        // take a node off the empty list and use it
        ListDNode *pLinkNode = mFree.Pop();
        Collection::ItemNode *pNode = RWAUDIOCORE_GETOBJECTFROMMEMBER(pLinkNode, Collection::ItemNode, node);
        pNode->pHandle = pHandle;
        pHandle->pNode = pNode;
        mUsed.Push(&pNode->node);
        mSize++;
    }
    return isFailure;
}

/**
  \brief Removes an item and gives its node back to the free list.
  \param pHandle  The item's handle (its node is cleared).
*/
// 0x8316B4A8
void Collection::RemoveItem(Collection::ItemHandle *pHandle)
{
    Collection::ItemNode *pNode = RemoveItemDeferred(pHandle);
    RemoveNode(pNode);
}

/**
  \brief Unties an item's node from its handle but leaves the node on the used list; RemoveNode finishes the removal
         later (TimerManager removes a running timer client this way).
  \param pHandle  The item's handle (its node is cleared).
  \return         The node, still on the used list.
*/
// 0x8313DC00
Collection::ItemNode *Collection::RemoveItemDeferred(Collection::ItemHandle *pHandle)
{
    Collection::ItemNode *pNode = pHandle->pNode;
    pHandle->pNode = 0;
    pNode->pHandle = 0;
    return pNode;
}

/**
  \brief Moves a node from the used list to the free list.
  \param pNode  The node.
*/
// 0x8313DC18
void Collection::RemoveNode(Collection::ItemNode *pNode)
{
    mUsed.Remove(&pNode->node);
    mFree.Push(&pNode->node);
    mSize--;
}

/**
  \brief Grows the pool by one block of nodes, all put on the free list. The block holds the requested count plus the
         current capacity, so the capacity at least doubles.
  \param capacity  Nodes asked for.
  \return          true when the block could not be allocated, false on success.
*/
// 0x8316B528
bool Collection::AddCapacity(int capacity)
{
    bool isError = true;
    int newBlockSize = mCapacity + capacity;
    unsigned int bufferSize = sizeof(Collection::NodeBlockHeader) + newBlockSize * sizeof(Collection::ItemNode);
    Collection::NodeBlockHeader *pHeader = static_cast<Collection::NodeBlockHeader *>(
        System::GetInstance()->Alloc(bufferSize, "rw::audio::core::Collection: NodeBlock"));
    if (pHeader)
    {
        pHeader->size = newBlockSize;
        mNodeBlocks.PushTail(&pHeader->node);

        Collection::ItemNode *pNodes = pHeader->GetNodeArray();
        for (int i = 0; i < newBlockSize; i++)
        {
            pNodes[i].pHandle = 0;
            mFree.Push(&pNodes[i].node);
        }
        mCapacity += newBlockSize;
        isError = false;
    }
    return isError;
}

/**
  \brief Incrementally defragments the node blocks: when the capacity of the oldest block is no longer needed, its
         items migrate to a newer block and its memory is freed.
  \return  true when a block was freed.
*/
// 0x8317E038
bool Collection::Defragment()
{
    bool hasReclaimed = false;

    // find the last block of nodes, it will also be the smallest block since the collection capacity only grows
    Collection::NodeBlockHeader *pOldestBlock =
        RWAUDIOCORE_GETOBJECTFROMMEMBER(mNodeBlocks.GetHead(), Collection::NodeBlockHeader, node);

    // if there is a block, and it is not the only block
    if (pOldestBlock != 0 && pOldestBlock->node.GetNext() != 0)
    {
        // then see if it can be reclaimed by defragmenting
        int excessCapacity = mCapacity - mSize;
        if (pOldestBlock->size <= excessCapacity)
        {
            // reclaim all of its free nodes first so that items are not shuffled back into this block
            Collection::ItemNode *pNodes = pOldestBlock->GetNodeArray();
            for (int i = 0; i < pOldestBlock->size; i++)
            {
                if (pNodes[i].pHandle == 0)
                    mFree.Remove(&pNodes[i].node);
            }

            // migrate the handles of the used nodes to nodes of a larger block
            for (int i = 0; i < pOldestBlock->size; i++)
            {
                Collection::ItemHandle *pHandle = pNodes[i].pHandle;
                if (pHandle != 0)
                {
                    RemoveItem(pHandle);
                    mFree.Remove(&pNodes[i].node);
                    AddItem(pHandle);
                }
            }

            mNodeBlocks.Pop();
            mCapacity -= pOldestBlock->size;
            System::GetInstance()->Free(pOldestBlock);
            hasReclaimed = true;
        }
    }
    return hasReclaimed;
}

/**
  \brief Tells whether a handle's item is in this pool.
  \param pHandle  The handle; may be NULL.
  \return         true when the handle has a node that points back to it and the node is in one of the blocks.
*/
// 0x8316B630
bool Collection::Contains(Collection::ItemHandle *pHandle)
{
    bool isContained = false;
    if (pHandle != 0 && pHandle->pNode != 0 && pHandle == pHandle->pNode->pHandle)
        isContained = Contains(pHandle->pNode);
    return isContained;
}

/**
  \brief Tells whether a node lies in one of the pool's blocks.
  \param pNode  The node.
  \return       true when a block holds it.
*/
// 0x8313DC88
bool Collection::Contains(Collection::ItemNode *pNode)
{
    bool isContained = false;

    // check if this node belongs to any of the node blocks
    Collection::NodeBlockHeader *pBlock = RWAUDIOCORE_GETOBJECTFROMMEMBER(mNodeBlocks.GetHead(), Collection::NodeBlockHeader, node);
    while (pBlock)
    {
        Collection::ItemNode *pNodeArray = pBlock->GetNodeArray();
        if (&pNodeArray[0] <= pNode && pNode < &pNodeArray[pBlock->size])
        {
            isContained = true;
            break;
        }
        ListNode *pListNode = pBlock->node.GetNext();
        pBlock = RWAUDIOCORE_GETOBJECTFROMMEMBER(pListNode, Collection::NodeBlockHeader, node);
    }
    return isContained;
}

/**
  \brief Returns the first used node; the others follow through the node links.
  \return  The node, or NULL when the pool holds no item.
*/
// 0x8313DCD8
Collection::ItemNode *Collection::GetNodes()
{
    return RWAUDIOCORE_GETOBJECTFROMMEMBER(mUsed.GetHead(), Collection::ItemNode, node);
}

/**
  \brief Removes every item: clears each handle and gives each node back to the free list.
*/
// 0x8316B668
void Collection::Clear()
{
    while (!mUsed.IsEmpty())
    {
        ListDNode *pLinkNode = mUsed.GetHead();
        Collection::ItemNode *pNode = RWAUDIOCORE_GETOBJECTFROMMEMBER(pLinkNode, Collection::ItemNode, node);
        if (pNode->pHandle)
            RemoveItem(pNode->pHandle);
        else
            RemoveNode(pNode);
        // Binary bug, kept: RemoveNode already counted the removal, so mSize drops by two per item.
        mSize--;
    }
}

/**
  \brief Frees every node block and empties the pool.
*/
// 0x8316B718
void Collection::Release()
{
    // forcibly remove any remaining data blocks
    ListNode *pNode = mNodeBlocks.Pop();
    while (pNode)
    {
        Collection::NodeBlockHeader *pBlock = RWAUDIOCORE_GETOBJECTFROMMEMBER(pNode, Collection::NodeBlockHeader, node);
        System::GetInstance()->Free(pBlock);
        pNode = mNodeBlocks.Pop();
    }

    mFree.Reset();
    mUsed.Reset();
    mNodeBlocks.Reset();
    mSize = 0;
    mCapacity = 0;
}

} // namespace core
} // namespace audio
} // namespace rw
