// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The KD-tree spatial map: its validity check (a traversal of the whole tree that checks the
/// branch nodes and leaf entries) and its arena callbacks (unfix, refix and fixup of the branch
/// node array pointer and the bounding box).
///
/// RenderWare Physics 5.01, in the form of the later rwcollision_volumes 6.14.00 rwckdtree.cpp
/// where this version matches (no KDSubTree root check, messages only, no printf). Each
/// function's opening brace is on its line in the original source, which puts the messages and
/// asserts on the lines the binary passes.

#include "rw/collision/aabbox.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw {
namespace collision {

/// The per-node data of the walk in KDTree::IsValid: the index of the parent branch node and the
/// node's bounding box (the union of the bounding boxes of all its children).
struct ValidityCheckNodeData
{
    unsigned int parent;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> bbox;
};

} // namespace collision
} // namespace rw
#line 14
#include "rw/collision/kdtree.h"
#include "rw/core/arena/arena.h"
#include "rw/core/base/rwptr/ptrnative.h"
#include "rw/math/vpu/vector3.h"

namespace rw {
namespace collision {






















































/**
  \brief Checks the validity of a KD-tree.

  The tree is traversed and each branch node is checked to:
  \li have the right parent index;
  \li be sorted in left-to-right depth first traversal order;
  \li have a valid split axis;
  \li have child extents within the split region of the branch.
  The leaf entry indices must be sorted in left-to-right traversal order and the leaf entry
  counts must add up to the number of entries.

  \return TRUE if the KD-tree is internally consistent.
*/
// 0x83428840
unsigned int KDTree::IsValid() const
{
    unsigned int isValid = TRUE;

    ValidityCheckNodeData curData;
    curData.parent = 0;
    curData.bbox = m_bbox;

    // Walk the tree from the root, with the tree's bounding box
    KDTree::Traversal<ValidityCheckNodeData> traversal(this, curData);

    // The running checks of the leaf entries and the branch indices
    unsigned int leafEntryCountCheck = 0;
    unsigned int lastLeafEntryIndex = 0;
    unsigned int branchIndexCheck = 0;

    // Each popped node comes with its parent's index and its bounding box
    while (traversal.PopNode(curData))
    {
        if (traversal.CurrentNodeIsBranch())
        {
            unsigned int branchIndex = traversal.GetBranchIndex();
            const KDTree::BranchNode &branch = m_branchNodes[branchIndex];

            // Check the branch index
            if (branchIndex != branchIndexCheck)
            {
                rwMESSAGE(("Branch node index %d is invalid (referenced from node %d).", branchIndex, curData.parent));
                return FALSE;
            }
            branchIndexCheck++;

            // Parent
            if (branch.m_parent != curData.parent)
            {
                rwMESSAGE(("Branch node %d has invalid parent index.", branchIndex));
                isValid = FALSE;
            }

            // Axis
            if (branch.m_axis > 2)
            {
                rwMESSAGE(("Branch node %d has invalid split axis %d.", branchIndex, branch.m_axis));
                isValid = FALSE;
            }
            else
            {
                // Check that the child extents are contained
                if (static_cast<float>(curData.bbox.Min().GetComponent(branch.m_axis)) >
                    rw::math::fpu::Min(branch.m_extents[0], branch.m_extents[1]))
                {
                    rwMESSAGE(("Branch node %d does not completely enclose its left child extent.", branchIndex));
                    isValid = FALSE;
                }

                if (static_cast<float>(curData.bbox.Max().GetComponent(branch.m_axis)) <
                    rw::math::fpu::Max(branch.m_extents[0], branch.m_extents[1]))
                {
                    rwMESSAGE(("Branch node %d does not completely enclose its right child extent.", branchIndex));
                    isValid = FALSE;
                }
            }

            ValidityCheckNodeData childData;
            childData.parent = branchIndex;

            // Push right
            childData.bbox = curData.bbox;
            childData.bbox.m_min.SetComponent(branch.m_axis, branch.m_extents[1]);
            traversal.PushChildNode(1, childData);

            // Push left
            childData.bbox = curData.bbox;
            childData.bbox.m_max.SetComponent(branch.m_axis, branch.m_extents[0]);
            traversal.PushChildNode(0, childData);
        }
        else
        {
            // A leaf node: its range of entries
            unsigned int first, count;

            traversal.GetLeafNodeEntries(first, count);
            if (count > 0)
            {
                if (!(first >= lastLeafEntryIndex))
                {
                    rwMESSAGE(("Invalid leaf entry index (referenced from node %d).", curData.parent));
                    isValid = FALSE;
                }

                // For increasing but non-contiguous indices (as in ClusteredMesh) the last entry
                // index will be greater than this, hence the >= test above
                lastLeafEntryIndex = first + count;
                leafEntryCountCheck += count;
            }
        }
    }

    if (leafEntryCountCheck != GetNumEntries())
    {
        rwMESSAGE(("Sum of leaf entry counts does not match actual number of entries"));
        isValid = FALSE;
    }

    return isValid;
}

/**
  \brief Arena unfix callback: makes the branch node array pointer relative to the start of the
         arena (offset->base) before it is written, and unfixes the bounding box.
  \param ptr     The KD-tree.
  \param offset  The size and alignment of the memory dumped so far; returned.
*/
// 0x834286E8
rw::core::arena::SizeAndAlignment *KDTree::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    KDTree *kdtree = reinterpret_cast<KDTree *>(ptr);
    rwASSERT(ptr);
    rwASSERT(offset);

    AABBoxMemoryDumpPolicy::Unfix(&kdtree->m_bbox, offset);

    unsigned int relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(offset->base);
    kdtree->m_branchNodes = RwPtrSubtractOffset(kdtree->m_branchNodes, relocation);

    return offset;
}











/**
  \brief Arena refix callback: restores the branch node array pointer after the arena was
         written, and refixes the bounding box.
  \param ptr       The KD-tree.
  \param offset    The address the pointer was made relative to.
  \param iterator  The arena iterator.
*/
// 0x834287B0
void KDTree::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
    KDTree *kdtree = reinterpret_cast<KDTree *>(ptr);

    unsigned int relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(offset);
    kdtree->m_branchNodes = RwPtrAddOffset(kdtree->m_branchNodes, relocation);

    AABBoxMemoryDumpPolicy::Refix(&kdtree->m_bbox, offset, iterator);
}












/**
  \brief Arena fixup callback: turns the branch node array pointer of a KD-tree read from an
         arena back into a pointer, fixes up the bounding box and checks the tree.
  \param ptr       The KD-tree.
  \param iterator  The arena iterator; its offset is the address the pointer was made relative
                   to.
  \return          TRUE.
*/
// 0x83428CA8
unsigned int KDTree::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    KDTree *kdtree = reinterpret_cast<KDTree *>(ptr);
    rwASSERT(ptr);

    unsigned int relocation = reinterpret_cast<rw::HostPtr>(ptr) - reinterpret_cast<rw::HostPtr>(iterator->offset);
    kdtree->m_branchNodes = RwPtrAddOffset(kdtree->m_branchNodes, relocation);

    AABBoxMemoryDumpPolicy::Fixup(&kdtree->m_bbox, iterator);

#line 287
    rwASSERT(kdtree->IsValid());

    return TRUE;
}

} // namespace collision
} // namespace rw

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x834284F8: rw::collision::ValidityCheckNodeData::operator=(const rw::collision::ValidityCheckNodeData &) (compiler-generated)
// 0x834285A8: rw::collision::ValidityCheckNodeData::ValidityCheckNodeData (compiler-generated)
// 0x834286D0: rw::collision::KDTree::Traversal<rw::collision::ValidityCheckNodeData>::StackValue::StackValue (compiler-generated)
