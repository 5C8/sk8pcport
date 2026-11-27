// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TransitionStore and TreeStore, the fixed pools of transitions and animation trees an Animatable builds its
/// animation from.

#ifndef ANIM_ANIMATABLESTORE_H
#define ANIM_ANIMATABLESTORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/animtree/sequence.h"
#include "anim/animtree/transitionblend.h"
#include "EASTL/fixed_list.h"
#include "EASTL/algorithm.h"
#include "scaffold/core/memory/poolstack.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"

/// Capacities of the stores: animation trees, the transitions between consecutive trees, and the
/// TransitionBlends among those transitions.
#define MAX_TREES_CAPACITY 4
#define MAX_TRANSITIONS_CAPACITY 3
#define MAX_TRANSITIONBLENDS_CAPACITY 3

namespace Anim {
namespace AnimTree {

class Transition;

} // namespace AnimTree

/// Fixed pool of the transitions an Animatable plays between its trees: TransitionBlends and Sequences in
/// fixed stores, handed out from free lists; the transitions in use are kept in creation order (all of them,
/// and the TransitionBlends separately). mMaxNumTrees - 1 transitions can be in use at once.
class TransitionStore
{
public:
    /// Which child of its parent transition an animation is.
    enum eTransChild
    {
        FROM_ANIM = 0,
        TO_ANIM = 1,
    };

    typedef eastl::fixed_list<void *,3,0,eastl::allocator> TransPointerList;
private:
    int mMaxNumTrees;
    eastl::fixed_list<void *,3,0,eastl::allocator> mTransitionsTimeOrdered;
    int mMaxNumTransitionBlends;
    AnimTree::TransitionBlend mTransitionBlendStore[3];
    eastl::fixed_list<void *,3,0,eastl::allocator> mTransitionBlendFreeList;
    eastl::fixed_list<void *,3,0,eastl::allocator> mTransitionBlendsTimeOrdered;
    AnimTree::Sequence mSequenceStore[3];
    eastl::fixed_list<void *,3,0,eastl::allocator> mSequenceFreeList;

public:
    // 0x828678C0 (#line: the assert reports line 99, as in the binary)
    TransitionStore()
    : mMaxNumTrees(MAX_TREES_CAPACITY),
      mMaxNumTransitionBlends(MAX_TRANSITIONBLENDS_CAPACITY)
    {
#line 99
        XCORE_ASSERT(MAX_TRANSITIONBLENDS_CAPACITY <= MaxNumTransitions());
        Clear();
    }

    /**
      \brief Returns every transition to its free list: nothing in use, all stores free.
    */
    // 0x82863F80
    void Clear()
    {
        mTransitionsTimeOrdered.clear();
        mTransitionBlendsTimeOrdered.clear();

        mTransitionBlendFreeList.clear();
        for (int i = 0; i < mMaxNumTransitionBlends; ++i)
            mTransitionBlendFreeList.push_back(&mTransitionBlendStore[i]);

        mSequenceFreeList.clear();
        for (int i = 0; i < MaxNumTransitions(); ++i)
            mSequenceFreeList.push_back(&mSequenceStore[i]);
    }

    /**
      \brief Sets the store's limits, then clears it.
      \param numTrees             The number of trees (one transition fewer can be in use).
      \param numTransitionBlends  How many of those transitions can be TransitionBlends.
    */
    // 0x8286AD80 (#line: the asserts report lines 121 and 122, as in the binary)
    void Resize(int numTrees, int numTransitionBlends)
    {
        mMaxNumTrees = numTrees;
        mMaxNumTransitionBlends = numTransitionBlends;
#line 121
        XCORE_ASSERT(0 < MaxNumTransitions() && MaxNumTransitions() <= MAX_TRANSITIONS_CAPACITY);
        XCORE_ASSERT(0 < mMaxNumTransitionBlends && mMaxNumTransitionBlends <= MaxNumTransitions());

        // The lists are sized to the new limits (with null entries), which Clear then refills.
        mTransitionsTimeOrdered.resize(MaxNumTransitions());
        mTransitionBlendFreeList.resize(mMaxNumTransitionBlends);
        mTransitionBlendsTimeOrdered.resize(mMaxNumTransitionBlends);
        mSequenceFreeList.resize(MaxNumTransitions());
        Clear();
    }

    /**
      \brief Takes a free TransitionBlend; it becomes the youngest transition.
      \return The TransitionBlend (not initialized).
    */
    // 0x82864278 (#line: the asserts report lines 136 and 137, as in the binary)
    AnimTree::TransitionBlend *NewTransitionBlend()
    {
#line 136
        XCORE_ASSERT(!TransitionsFull());
        XCORE_ASSERT(!TransitionBlendsFull());
        void *p = mTransitionBlendFreeList.back();
        mTransitionBlendFreeList.pop_back();
        mTransitionBlendsTimeOrdered.push_back(p);
        mTransitionsTimeOrdered.push_back(p);
        return static_cast<AnimTree::TransitionBlend *>(p);
    }

    /**
      \brief Takes a free Sequence; it becomes the youngest transition.
      \return The Sequence (not initialized).
    */
    // 0x828643C0 (#line: the assert reports line 147, as in the binary)
    AnimTree::Sequence *NewSequence()
    {
#line 147
        XCORE_ASSERT(!TransitionsFull());
        void *p = mSequenceFreeList.back();
        mSequenceFreeList.pop_back();
        mTransitionsTimeOrdered.push_back(p);
        return static_cast<AnimTree::Sequence *>(p);
    }

    /**
      \brief Gives a transition in use back to its store's free list.
      \param t  A TransitionBlend or Sequence of this store.
    */
    // 0x828644B0 (#line: the asserts report lines 156 to 168, as in the binary)
    void Release(AnimTree::Transition *t)
    {
#line 156
        XCORE_ASSERT(IsTransition(t));
        XCORE_ASSERT((t >= mTransitionBlendStore && t < mTransitionBlendStore + mMaxNumTransitionBlends) || (t >= mSequenceStore && t < mSequenceStore + MaxNumTransitions()));
        if (t >= mTransitionBlendStore && t < mTransitionBlendStore + mMaxNumTransitionBlends)
        {
            XCORE_ASSERT((reinterpret_cast<unsigned int>(t) - reinterpret_cast<unsigned int>(mTransitionBlendStore)) % sizeof(AnimTree::TransitionBlend) == 0u);
            XCORE_ASSERT(eastl::find(mTransitionBlendFreeList.begin(), mTransitionBlendFreeList.end(), t) == mTransitionBlendFreeList.end());
            mTransitionBlendFreeList.push_back(t);
            mTransitionBlendsTimeOrdered.remove(t);
        }
        else
        {
            XCORE_ASSERT((reinterpret_cast<unsigned int>(t) - reinterpret_cast<unsigned int>(mSequenceStore)) % sizeof(AnimTree::Sequence) == 0u);
            XCORE_ASSERT(eastl::find(mSequenceFreeList.begin(), mSequenceFreeList.end(), t) == mSequenceFreeList.end());
            mSequenceFreeList.push_back(t);
        }
        mTransitionsTimeOrdered.remove(t);
    }

    // 0x8284AFA8
    bool TransitionsFull() const
    {
        return TransitionsSize() == MaxNumTransitions();
    }

    // 0x8284AFD0
    bool TransitionsEmpty() const
    {
        return TransitionsSize() == 0;
    }

    // 0x8284AFE8 (#line: the assert reports line 180, as in the binary)
    AnimTree::Transition *TransitionsOldest()
    {
#line 180
        XCORE_ASSERT(!TransitionsEmpty());
        return static_cast<AnimTree::Transition *>(mTransitionsTimeOrdered.front());
    }

    // 0x8284B058 (#line: the assert reports line 186, as in the binary)
    AnimTree::Transition *TransitionsYoungest()
    {
#line 186
        XCORE_ASSERT(!TransitionsEmpty());
        return static_cast<AnimTree::Transition *>(mTransitionsTimeOrdered.back());
    }

    // 0x8284B0C8
    bool TransitionBlendsFull() const
    {
        return TransitionBlendsSize() == mMaxNumTransitionBlends;
    }

    // 0x8284B0E8 (#line: the assert reports line 194, as in the binary)
    AnimTree::Transition *TransitionBlendsOldest()
    {
#line 194
        XCORE_ASSERT(TransitionBlendsSize() > 0);
        return static_cast<AnimTree::Transition *>(mTransitionBlendsTimeOrdered.front());
    }

    /**
      \brief Whether anim is a transition in use from this store.
    */
    // 0x8284B158
    bool IsTransition(const AnimTree::Animation *anim) const
    {
        return eastl::find(mTransitionsTimeOrdered.begin(), mTransitionsTimeOrdered.end(), anim) != mTransitionsTimeOrdered.end();
    }

    /**
      \brief The oldest transition in use that has completed.
      \return The transition, or NULL when none has.
    */
    // 0x8284B1A8
    AnimTree::Transition *GetAnExpiredTransition()
    {
        for (TransPointerList::iterator it = mTransitionsTimeOrdered.begin(); it != mTransitionsTimeOrdered.end(); ++it)
        {
            AnimTree::Transition *transition = static_cast<AnimTree::Transition *>(*it);
            if (transition->TransitionComplete())
                return transition;
        }
        return NULL;
    }

    /**
      \brief Finds the transition in use whose from or to animation is transIn.
      \param transIn        A transition in use.
      \param transChildOut  Set to which child of the parent transIn is.
      \return               The parent transition, or NULL when transIn has none.
    */
    // 0x8284B228 (#line: the assert reports line 219, as in the binary)
    AnimTree::Transition *GetParentTransition(AnimTree::Transition *transIn, TransitionStore::eTransChild &transChildOut)
    {
#line 219
        XCORE_ASSERT(IsTransition(transIn));
        for (TransPointerList::iterator it = mTransitionsTimeOrdered.begin(); it != mTransitionsTimeOrdered.end(); ++it)
        {
            AnimTree::Transition *transition = static_cast<AnimTree::Transition *>(*it);
            if (transition->GetFromAnim() == transIn)
            {
                transChildOut = FROM_ANIM;
                return transition;
            }
            if (transition->GetToAnim() == transIn)
            {
                transChildOut = TO_ANIM;
                return transition;
            }
        }
        return NULL;
    }

private:
    // 0x8283D4B8
    int MaxNumTransitions() const
    {
        return mMaxNumTrees - 1;
    }

    // 0x82843E70
    int TransitionsSize() const
    {
        return mTransitionsTimeOrdered.size();
    }

    // 0x82843E80
    int TransitionBlendsSize() const
    {
        return mTransitionBlendsTimeOrdered.size();
    }
};

/// Fixed pool of the animation trees of an Animatable: each tree is a PoolStack its nodes are built in;
/// mMaxNumTrees of them (at most MAX_TREES_CAPACITY) are handed out from a free list.
class TreeStore
{
    typedef eastl::fixed_list<PoolStack<AnimTree::Animation> *,4,0,eastl::allocator> TreePointerList;
    PoolStack<AnimTree::Animation> mCurrTrees[4];
    eastl::fixed_list<PoolStack<AnimTree::Animation> *,4,0,eastl::allocator> mFreeList;
    int mMaxNumTrees;

public:
    // 0x828677E8
    TreeStore()
    : mMaxNumTrees(MAX_TREES_CAPACITY)
    {
        Clear();
    }

    /**
      \brief Puts every tree back on the free list.
    */
    // 0x82863C58
    void Clear()
    {
        mFreeList.clear();
        for (int i = 0; i < mMaxNumTrees; ++i)
            mFreeList.push_back(&mCurrTrees[i]);
    }

    /**
      \brief Sets the number of trees and gives each a new buffer; the trees beyond it free theirs.
      \param treeSize  The size of each tree's buffer in bytes (also its element count limit).
      \param numTrees  The number of trees, 1 to MAX_TREES_CAPACITY.
      \param memFlags  Allocation flags for the buffers.
    */
    // 0x8286ABF8 (#line: the asserts report lines 34 and 35, as in the binary)
    void Resize(int treeSize, int numTrees, unsigned int memFlags)
    {
#line 34
        XCORE_ASSERT(0 < numTrees && numTrees <= MAX_TREES_CAPACITY);
        XCORE_ASSERT(0 < treeSize);
        mMaxNumTrees = numTrees;

        int i;
        for (i = 0; i < mMaxNumTrees; ++i)
            mCurrTrees[i].Resize(treeSize, treeSize, kMemCategory_Anim, memFlags, "Anim Tree");
        for (; i < MAX_TREES_CAPACITY; ++i)
            mCurrTrees[i].Release();

        mFreeList.resize(mMaxNumTrees);
        Clear();
    }

    /**
      \brief Takes a free tree, emptied.
    */
    // 0x8284F3D0 (#line: the assert reports line 54, as in the binary)
    PoolStack<AnimTree::Animation> *NewTree()
    {
#line 54
        XCORE_ASSERT(!Full());
        PoolStack<AnimTree::Animation> *tree = mFreeList.back();
        mFreeList.pop_back();
        tree->Clear();
        return tree;
    }

    /**
      \brief Puts the tree that anim was built in back on the free list.
      \param anim  A node of one of the trees in use.
    */
    // 0x82863D80 (#line: the asserts report lines 68 to 70, as in the binary)
    void Release(AnimTree::Animation *anim)
    {
        int i = 0;
        bool found = false;
        for (; i < mMaxNumTrees && !found; ++i)
            found = mCurrTrees[i].ContainsFast(anim);
        --i;
#line 68
        XCORE_ASSERT(found);
        XCORE_ASSERT(0 <= i && i < mMaxNumTrees);
        XCORE_ASSERT(eastl::find(mFreeList.begin(), mFreeList.end(), &(mCurrTrees[i])) == mFreeList.end());
        mFreeList.push_back(&mCurrTrees[i]);
    }

    // 0x8284AF80
    bool Full() const
    {
        return Size() == mMaxNumTrees;
    }

    bool Empty() const;

private:
    // 0x82843E58
    int Size() const
    {
        return mMaxNumTrees - mFreeList.size();
    }
};

} // namespace Anim

#endif // ANIM_ANIMATABLESTORE_H
