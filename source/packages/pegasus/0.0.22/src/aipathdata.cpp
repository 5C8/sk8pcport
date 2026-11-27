// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus AI path asset: arena type registration of tAIPathData and the pointer fixup (Fixup, Refix) and
/// unfixup (Unfix) of the paths, nodes and branch groups it holds.

#include "pegasus/aipathdata.h"

#include "rw/core/arena/typereg.h"

namespace pegasus {

/**
  \brief Registers the callbacks that unfix and refix tAIPathData objects when an arena is written.
*/
// 0x8376D3A8
void tAIPathData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->refixCB = Refix;
    typeReg->unfixCB = Unfix;
}

/**
  \brief Registers the callback that fixes up tAIPathData objects when an arena is read (no destructor).
*/
// 0x8376BFA0
void tAIPathData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->destructCB = NULL;
    typeReg->fixupCB = Fixup;
}

/**
  \brief Returns the arena object type of tAIPathData.
*/
// 0x8375F380
RwObjectType tAIPathData::GetRwType()
{
    return (RwObjectType)RWOBJECTTYPE_AIPATHDATA;
}

/**
  \brief Turns the pointers of the AI path data and of each of its paths into offsets, for saving.
  \param pV       The tAIPathData.
  \param pOffset  Passed through to the paths.
  \return         pOffset.
*/
// 0x8376B440
rw::core::arena::SizeAndAlignment *tAIPathData::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tAIPathData *pAIPathData = (tAIPathData *)pV;

    for (unsigned int pathIndex = 0; pathIndex < pAIPathData->m_uiNumOfPaths; ++pathIndex)
        tAIPath::Unfix(&pAIPathData->m_pPaths[pathIndex], pOffset);
    UnfixAddress(pAIPathData->m_pPaths, pV);

    return pOffset;
}

/**
  \brief Turns the offsets of unfixed AI path data back into pointers (as Fixup).
  \param pV         The tAIPathData.
  \param pIterator  Arena iterator, passed to Fixup.
*/
// 0x8376BFE0
void tAIPathData::Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator)
{
    Fixup(pV, pIterator);
}

/**
  \brief Turns the offsets of loaded AI path data, and of each of its paths, into pointers.
  \param pV         The tAIPathData.
  \param pIterator  Arena iterator, passed to the paths.
  \return           1 (success).
*/
// 0x8376B4B8
unsigned int tAIPathData::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tAIPathData *pAIPathData = (tAIPathData *)pV;

    FixupAddress(pAIPathData->m_pPaths, pV);
    for (unsigned int pathIndex = 0; pathIndex < pAIPathData->m_uiNumOfPaths; ++pathIndex)
        tAIPath::Fixup(&pAIPathData->m_pPaths[pathIndex], pIterator);

    return 1;
}

/**
  \brief Turns the pointers of a path, of its nodes and of its branch groups into offsets, for saving.
         The arrays become offsets from the path; each node's and group's pointer an offset from that
         node or group.
  \param pV       The tAIPath.
  \param pOffset  Passed through.
  \return         pOffset.
*/
// 0x8376A440
rw::core::arena::SizeAndAlignment *tAIPath::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tAIPath *pAIPath = (tAIPath *)pV;

    for (int nodeIndex = 0; nodeIndex < pAIPath->m_uiNumNodes; ++nodeIndex)
        tAIPathNode::Unfix(&pAIPath->m_pNodes[nodeIndex], pOffset);
    for (int groupIndex = 0; groupIndex < pAIPath->m_uiNumGroups; ++groupIndex)
        tAIPathBranchGroup::Unfix(&pAIPath->m_pBranchGroup[groupIndex], pOffset);

    UnfixAddress(pAIPath->m_pNodes, pV);
    UnfixAddress(pAIPath->m_pBranchGroup, pV);
    UnfixAddress(pAIPath->m_pExtra, pV);

    return pOffset;
}

/**
  \brief Turns the offsets of an unfixed path back into pointers (as Fixup).
  \param pV         The tAIPath.
  \param pIterator  Arena iterator, passed to Fixup.
*/
// 0x8376B528
void tAIPath::Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator)
{
    Fixup(pV, pIterator);
}

/**
  \brief Turns the offsets of a loaded path, of its nodes and of its branch groups into pointers.
  \param pV         The tAIPath.
  \param pIterator  Arena iterator, passed to the nodes and groups.
  \return           1 (success).
*/
// 0x8376A510
unsigned int tAIPath::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tAIPath *pAIPath = (tAIPath *)pV;

    FixupAddress(pAIPath->m_pNodes, pV);
    FixupAddress(pAIPath->m_pBranchGroup, pV);
    FixupAddress(pAIPath->m_pExtra, pV);

    for (int nodeIndex = 0; nodeIndex < pAIPath->m_uiNumNodes; ++nodeIndex)
        tAIPathNode::Fixup(&pAIPath->m_pNodes[nodeIndex], pIterator);
    for (int groupIndex = 0; groupIndex < pAIPath->m_uiNumGroups; ++groupIndex)
        tAIPathBranchGroup::Fixup(&pAIPath->m_pBranchGroup[groupIndex], pIterator);

    return 1;
}

/**
  \brief Turns a node's extension data pointer into an offset from the node, for saving.
  \param pV       The tAIPathNode.
  \param pOffset  Passed through.
  \return         pOffset.
*/
// 0x837695E0
rw::core::arena::SizeAndAlignment *tAIPathNode::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tAIPathNode *pAIPathNode = (tAIPathNode *)pV;

    UnfixAddress(pAIPathNode->m_pExtData, pV);
    return pOffset;
}

/**
  \brief Turns an unfixed node's extension data offset back into a pointer (as Fixup).
  \param pV         The tAIPathNode.
  \param pIterator  Arena iterator, passed to Fixup.
*/
// 0x8376A600
void tAIPathNode::Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator)
{
    Fixup(pV, pIterator);
}

/**
  \brief Turns a loaded node's extension data offset (from the node) into a pointer.
  \param pV         The tAIPathNode.
  \param pIterator  Arena iterator (not used).
  \return           1 (success).
*/
// 0x83769600
unsigned int tAIPathNode::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tAIPathNode *pAIPathNode = (tAIPathNode *)pV;

    FixupAddress(pAIPathNode->m_pExtData, pV);
    return 1;
}

/**
  \brief Turns a branch group's branch array pointer into an offset from the group, for saving.
  \param pV       The tAIPathBranchGroup.
  \param pOffset  Passed through.
  \return         pOffset.
*/
// 0x83769638
rw::core::arena::SizeAndAlignment *tAIPathBranchGroup::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    tAIPathBranchGroup *pAIPathBranchGroup = (tAIPathBranchGroup *)pV;

    UnfixAddress(pAIPathBranchGroup->m_Branch, pV);
    return pOffset;
}

/**
  \brief Turns a loaded branch group's branch array offset (from the group) into a pointer.
  \param pV         The tAIPathBranchGroup.
  \param pIterator  Arena iterator (not used).
  \return           1 (success).
*/
// 0x83769658
unsigned int tAIPathBranchGroup::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    tAIPathBranchGroup *pAIPathBranchGroup = (tAIPathBranchGroup *)pV;

    FixupAddress(pAIPathBranchGroup->m_Branch, pV);
    return 1;
}

/**
  \brief A branch holds no pointers: nothing to unfix.
  \return  pOffset.
*/
// 0x8375F390
rw::core::arena::SizeAndAlignment *tAIPathBranch::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    return pOffset;
}

/**
  \brief A branch holds no pointers: nothing to fix up.
  \return  1 (success).
*/
// 0x8375F398
unsigned int tAIPathBranch::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    return 1;
}

/**
  \brief Node extension data holds no pointers: nothing to unfix.
  \return  pOffset.
*/
// 0x8375F3A0
rw::core::arena::SizeAndAlignment *tAIPathNodeExtData::Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset)
{
    return pOffset;
}

/**
  \brief Node extension data holds no pointers: nothing to fix up.
  \return  1 (success).
*/
// 0x8375F3A8
unsigned int tAIPathNodeExtData::Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator)
{
    return 1;
}

} // namespace pegasus
