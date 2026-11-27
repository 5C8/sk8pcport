// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The state graph's allocation functions and StateHierarchyList (chains of states up to an ancestor).

#include "StateCommon.h"

#include "StateState.h"
#include "scaffold/singletons/thexallocator.h"

namespace StateGraph {

/**
  \brief Allocates state graph memory (category StateGraph).
  \param size        Bytes to allocate.
  \param debug_name  Name of the allocation.
  \param alignment   Alignment of the block.
  \return            The block.
*/
// 0x82FECCC0
void *StateGraphAlloc(unsigned int size, const char *debug_name, unsigned int alignment)
{
    return TheXAllocator::Get().GetCoreAllocator(kMemCategory_StateGraph).Alloc(size, debug_name, 0, alignment, 0);
}

/**
  \brief Frees memory StateGraphAlloc returned.
  \param ptr  The block.
*/
// 0x82FECD60
void StateGraphFree(void *ptr)
{
    TheXAllocator::Get().GetCoreAllocator(kMemCategory_StateGraph).Free(ptr, 0);
}

/**
  \brief Appends the chain of states from ancestorState (excluded) down to descendantState: the outermost
         state first.
  \param descendantState  The innermost state of the chain.
  \param ancestorState    The ancestor the chain stops below (NULL: up to the root).
*/
// 0x82FFA178
void StateHierarchyList::PushStack(State *descendantState, State *ancestorState)
{
    if (descendantState != ancestorState && descendantState != NULL)
    {
        PushStack(descendantState->GetParentState(), ancestorState);
#line 22
        XCORE_ASSERT(GetCount() < MAX_STATE);
        mStack.push_back(descendantState);
    }
}

/**
  \brief Fills the list with the states the chains of A and B (from their roots) share, and returns the
         innermost of them.
  \param A  A state.
  \param B  Another state.
  \return   The deepest common ancestor of A and B (one of them when it contains the other), or NULL.
*/
// 0x83082DD0
State *StateHierarchyList::FillCommon(State *A, State *B)
{
    StateHierarchyList aList(A, NULL);
    StateHierarchyList bList(B, NULL);
    State *youngestCommon = NULL;
    mStack.clear();
    while (GetCount() < aList.GetCount() && GetCount() < bList.GetCount() && aList.GetState(GetCount()) == bList.GetState(GetCount()))
    {
        youngestCommon = aList.GetState(GetCount());
        mStack.push_back(youngestCommon);
    }
    return youngestCommon;
}

} // namespace StateGraph
