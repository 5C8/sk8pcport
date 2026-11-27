// (c) Electronic Arts. All Rights Reserved.

/// \file
/// KDTree: the axis aligned binary space partition used as a spatial map by the collision
/// aggregates, with its line query, bounding box query and generic depth first traversal.
///
/// RenderWare Physics 5.01; the bodies follow the later rwcollision_volumes (kdtreebase.h,
/// kdtree.h, kdtreelinequerybase.h, kdtreelinequery.h, kdtreebboxquerybase.h), which split this
/// header. This version has no branch index offset, no far branch flags in the line clipper and no
/// fpu copy of the query box, and its queries update their members directly. The #line directives
/// give the asserts the line numbers the binary passes.

#ifndef RW_COLLISION_KDTREE_H
#define RW_COLLISION_KDTREE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aabbox.h"
#include "aalineclipper.h"
#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector3.h"

/// Alignment of a KDTree and of its branch node array.
#define rwcKDTREE_ALIGNMENT     16

/// Depth of the query and traversal stacks.
#define rwcKDTREE_STACK_SIZE    32

/// NodeRef::m_content of a reference to a branch node (a leaf has its entry count there).
#define rwcKDTREE_BRANCH_NODE   0xffffffff

/// NodeRef::m_index of no node (the traversal's current node before the first PopNode).
#define rwcKDTREE_INVALID_INDEX 0xffffffff

namespace rw {
namespace collision {

/// A KDTree in one block of memory: the branch nodes follow the header (aligned to
/// rwcKDTREE_ALIGNMENT). Each branch node splits its region on one axis into two children that may
/// overlap; a leaf is a slice of the entry array (first index and count), so the tree only stores
/// entry indices into a table its owner keeps (KDTreeMappedArray, ClusteredMesh,
/// TriangleKDTreeProcedural).
class KDTree
{
public:
    /// Reference to a child node: a branch node (m_content == rwcKDTREE_BRANCH_NODE, m_index its
    /// index in the branch node array) or a leaf (m_content entries from entry m_index).
    struct NodeRef
    {
        unsigned int m_content;
        unsigned int m_index;
    };

    /// Branch node: splits its region on axis m_axis; child 0 covers up to m_extents[0], child 1
    /// from m_extents[1].
    struct BranchNode
    {
        unsigned int m_parent;
        unsigned int m_axis;
        KDTree::NodeRef m_childRefs[2];
        float m_extents[2];
    };

    /// Query for the entries in the leaves a (fattened) line passes through, visited in order
    /// along the line (the nearer child first).
    class LineQuery
    {
    public:
        /// A node waiting on the query stack, with the parameter interval of the line inside it.
        struct StackElement
        {
            KDTree::NodeRef m_nodeRef;
            float m_pa;
            float m_pb;
        };

        const KDTree *m_kdtree;
        AALineClipper m_lineClipper;
        KDTree::LineQuery::StackElement m_stack[32];
        unsigned int m_top;
        unsigned int m_leafCount;
        unsigned int m_nextEntry;

        /**
          \brief Constructs a line query.
          \param kdtree   The KDTree to query.
          \param start    Start point of the line.
          \param end      End point of the line.
          \param fatness  Padding of the line on each axis.
        */
        // 0x83413088
        LineQuery(const KDTree *kdtree, const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const float fatness)
            : m_kdtree(kdtree),
              m_lineClipper(start, end, rw::math::vpu::Vector3(fatness, fatness, fatness), kdtree->m_bbox),
              m_leafCount(0),
              m_nextEntry(0)
        {
            m_stack[0].m_pa = 0.0f;
            m_stack[0].m_pb = 1.0f;

            if (!m_lineClipper.ClipToAABBox(m_stack[0].m_pa, m_stack[0].m_pb, m_kdtree->m_bbox))
            {
                // The line does not overlap the extent of the KDTree.
                m_top = 0;
            }
            else if (kdtree->m_numBranchNodes > 0)
            {
                // Start at the root.
                m_stack[0].m_nodeRef.m_content = rwcKDTREE_BRANCH_NODE;
                m_stack[0].m_nodeRef.m_index = 0;
                m_top = 1;
            }
            else
            {
                // The tree is a single leaf.
                m_leafCount = kdtree->m_numEntries;
                m_nextEntry = 0;
                m_top = 0;
            }
        }

        /**
          \brief Pops the node on top of the stack, which must be a branch node, and pushes the
          children the line passes through, the far one first so that the near one is processed
          first.
        */
        // 0x83411CE0
        void ProcessBranchNode()
        {
            KDTree::LineQuery::StackElement cur = m_stack[--m_top];

#line 462
            rwASSERT(cur.m_nodeRef.m_content == rwcKDTREE_BRANCH_NODE);
            const KDTree::BranchNode &node = m_kdtree->m_branchNodes[cur.m_nodeRef.m_index];

            // Line parameters at the child regions' boundaries on the split axis
            const float pad = m_lineClipper.m_padding.GetComponent(node.m_axis);
            const float origin = m_lineClipper.m_origin.GetComponent(node.m_axis);
            const float recip = m_lineClipper.m_recip.GetComponent(node.m_axis);
            float p[2];
            p[0] = (node.m_extents[0] + pad - origin) * recip;
            p[1] = (node.m_extents[1] - pad - origin) * recip;

            // A line going up the axis reaches child 1 last.
            const unsigned int farBranch = (recip > 0.0f) ? 1u : 0u;
            if (cur.m_pb > p[farBranch])
            {
                m_stack[m_top].m_nodeRef = node.m_childRefs[farBranch];
                m_stack[m_top].m_pa = rw::math::vpu::Max(cur.m_pa, p[farBranch]);
                m_stack[m_top].m_pb = cur.m_pb;
                m_top++;
            }

            const unsigned int nearBranch = !farBranch;
            if (cur.m_pa < p[nearBranch])
            {
                m_stack[m_top].m_nodeRef = node.m_childRefs[nearBranch];
                m_stack[m_top].m_pa = cur.m_pa;
                m_stack[m_top].m_pb = rw::math::vpu::Min(cur.m_pb, p[nearBranch]);
                m_top++;
            }
        }

        /**
          \brief Gets the first entry of the next leaf the line passes through, and the number of
          entries in that leaf.
          \param entry  Receives the index of the first entry.
          \param count  Receives the number of entries.
          \return       FALSE when there are no more results.
        */
        // 0x83412010
        unsigned int GetNext(unsigned int &entry, unsigned int &count)
        {
            if (!GetNext(entry))
            {
                return false;
            }

            count = m_leafCount + 1;
            m_leafCount = 0;
            return true;
        }

        /**
          \brief Gets the next entry in a leaf the line passes through (an entry the line may
          intersect; the leaves are visited nearest first, the entries of a leaf in index order).
          \param entry  Receives the entry index.
          \return       FALSE when there are no more results.
        */
        // 0x83411F40
        unsigned int GetNext(unsigned int &entry)
        {
            while (m_leafCount == 0)
            {
                for (;;)
                {
                    if (m_top == 0)
                    {
                        // No more nodes to process: end of the query.
                        return false;
                    }

                    if (m_stack[m_top - 1].m_nodeRef.m_content != rwcKDTREE_BRANCH_NODE)
                    {
                        break;
                    }

                    ProcessBranchNode();
                }

                // Pop the leaf.
                m_top--;
                m_leafCount = m_stack[m_top].m_nodeRef.m_content;
                m_nextEntry = m_stack[m_top].m_nodeRef.m_index;
            }

            entry = m_nextEntry;
            m_nextEntry++;
            m_leafCount--;
            return true;
        }

        /**
          \brief Shortens the query line to the parameter endVal (initially 1, the whole line):
          nodes beyond it are dropped from the stack and the others clipped to it.
          \param endVal  End clip parameter (between 0 and 1).
        */
        // 0x83412068
        void ClipEnd(float endVal)
        {
            unsigned int i, iKeep;

            for (i = 0, iKeep = 0; i < m_top; i++)
            {
                if (m_stack[i].m_pa <= endVal)
                {
                    m_stack[iKeep] = m_stack[i];
                    m_stack[iKeep].m_pb = rw::math::vpu::Min(m_stack[iKeep].m_pb, endVal);
                    iKeep++;
                }
            }

            m_top = iKeep;
        }
    };

    /// Query for the entries in the leaves that overlap an axis aligned box. Two adjacent leaves
    /// (left then right child) come back as one slice of the entry array.
    class BBoxQuery
    {
    public:
        const KDTree *m_kdtree;
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> m_bbox;
        unsigned int m_stack[32];
        unsigned int m_top;
        unsigned int m_resultCount;
        unsigned int m_nextEntry;

        /**
          \brief Constructs a bounding box query.
          \param kdtree  The KDTree to query.
          \param bbox    The query box.
        */
        // 0x82D12B68
        BBoxQuery(const KDTree *kdtree, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox)
            : m_kdtree(kdtree),
              m_bbox(bbox),
              m_resultCount(0),
              m_nextEntry(0)
        {
            if (kdtree->m_numBranchNodes > 0)
            {
                // Start at the root.
                m_stack[0] = 0;
                m_top = 1;
            }
            else
            {
                // The tree is a single leaf.
                m_resultCount = kdtree->m_numEntries;
                m_nextEntry = 0;
                m_top = 0;
            }
        }

        /**
          \brief Pops the branch node on top of the stack and processes its children that overlap
          the box: branch nodes are pushed, leaves become the result slice.
        */
        // 0x82D05768
        void ProcessBranchNode()
        {
#line 726
            rwASSERT(m_top > 0);
            const KDTree::BranchNode &node = m_kdtree->m_branchNodes[m_stack[--m_top]];
            m_resultCount = 0;

            // Right child
            const float maxAxis = m_bbox.m_max.GetComponent(node.m_axis);
            if (maxAxis >= node.m_extents[1])
            {
                if (node.m_childRefs[1].m_content == rwcKDTREE_BRANCH_NODE)
                {
#line 736
                    rwASSERT(m_top < rwcKDTREE_STACK_SIZE);
                    m_stack[m_top++] = node.m_childRefs[1].m_index;
                }
                else
                {
                    m_resultCount += node.m_childRefs[1].m_content;
                    m_nextEntry = node.m_childRefs[1].m_index;
                }
            }

            // Left child: when both children are leaves, the left one's entries come just before
            // the right one's, so the two make one slice.
            const float minAxis = m_bbox.m_min.GetComponent(node.m_axis);
            if (minAxis <= node.m_extents[0])
            {
                if (node.m_childRefs[0].m_content == rwcKDTREE_BRANCH_NODE)
                {
#line 751
                    rwASSERT(m_top < rwcKDTREE_STACK_SIZE);
                    m_stack[m_top++] = node.m_childRefs[0].m_index;
                }
                else
                {
                    m_resultCount += node.m_childRefs[0].m_content;
                    m_nextEntry = node.m_childRefs[0].m_index;
                }
            }
        }

        /**
          \brief Gets the first entry of the next leaf slice that overlaps the box, and the number
          of entries in it.
          \param entry  Receives the index of the first entry.
          \param count  Receives the number of entries.
          \return       FALSE when there are no more results.
        */
        // 0x82D05AA8
        unsigned int GetNext(unsigned int &entry, unsigned int &count)
        {
            if (!GetNext(entry))
            {
                return false;
            }

            count = m_resultCount + 1;
            m_resultCount = 0;
            return true;
        }

        /**
          \brief Gets the next entry in a leaf that overlaps the box.
          \param entry  Receives the entry index.
          \return       FALSE when there are no more results.
        */
        // 0x82D059F8
        unsigned int GetNext(unsigned int &entry)
        {
            while (m_resultCount == 0)
            {
                if (m_top == 0)
                {
                    // No more nodes to process: end of the query.
                    return false;
                }

                ProcessBranchNode();
            }

            entry = m_nextEntry;
            m_nextEntry++;
            m_resultCount--;
            return true;
        }
    };

    /// Depth first traversal of a KDTree with a push-down stack instead of recursion: the
    /// traversal pops a node (PopNode), and for a branch pushes the children it wants to visit
    /// (PushChildNode), each with user data of type NODEDATA (ClusteredMesh's validity check pushes
    /// the parent and box of each child).
    template <typename NODEDATA>
    class Traversal
    {
    public:
        /// A record on the traversal stack: a node and the user data that goes with it.
        class StackValue
        {
        public:
            KDTree::NodeRef m_nodeRef;
            NODEDATA m_data;
        };

        const KDTree *m_kdtree;
        StackValue m_stack[32];
        unsigned int m_top;
        KDTree::NodeRef m_cur;

        Traversal(const KDTree *tree, const NODEDATA &data);

        void Reset(const NODEDATA &data);

        unsigned int PopNode(NODEDATA &data);

        void PushChildNode(unsigned int idx, const NODEDATA &data);

        unsigned int CurrentNodeIsBranch() const;

        unsigned int GetBranchIndex() const;

        void GetLeafNodeEntries(unsigned int &first, unsigned int &count) const;
    };

    KDTree::BranchNode *m_branchNodes;
    unsigned int m_numBranchNodes;
    unsigned int m_numEntries;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> m_bbox;

private:
    KDTree();

public:
    /**
      \brief Gets the resource requirements of a KDTree.
      \param numBranchNodes  Number of branch nodes.
      \param numEntries      Number of entries referenced by the leaves (not needed).
      \param bbox            Extent of the tree contents (not needed).
      \return                The size and alignment of the KDTree and its branch nodes.
    */
    // 0x834150C0
    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int numBranchNodes, unsigned int numEntries, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox)
    {
        unsigned int size = rw::SizeAlign(sizeof(KDTree), rwcKDTREE_ALIGNMENT) + numBranchNodes * sizeof(BranchNode);
        return rw::ResourceDescriptor(size, rwcKDTREE_ALIGNMENT);
    }

    /**
      \brief Initializes a KDTree in the given memory. The branch nodes are not initialized; the
      conditioning code that built the tree fills them in.
      \param resource        Memory for the KDTree (see GetResourceDescriptor).
      \param numBranchNodes  Number of branch nodes.
      \param numEntries      Number of entries referenced by the leaves.
      \param bbox            Extent of the tree contents.
      \return                The KDTree.
    */
    // 0x83412FC8
    static KDTree *Initialize(const rw::Resource &resource, unsigned int numBranchNodes, unsigned int numEntries, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox)
    {
#line 217
        rwASSERTALIGN(resource.GetMemoryResource(), rwcKDTREE_ALIGNMENT);
        KDTree *kdtree = static_cast<KDTree *>(resource.GetMemoryResource());

        kdtree->m_numBranchNodes = numBranchNodes;
        kdtree->m_numEntries = numEntries;
        kdtree->m_bbox = bbox;
        if (numBranchNodes > 0)
        {
            // The branch nodes follow the header.
            kdtree->m_branchNodes = reinterpret_cast<BranchNode *>(rw::MemAlign(kdtree + 1, rwcKDTREE_ALIGNMENT));
        }
        else
        {
            kdtree->m_branchNodes = NULL;
        }

        return kdtree;
    }

    /**
      \brief Releases the KDTree (it owns nothing).
    */
    // 0x83425F10
    void Release()
    {
    }

    unsigned int IsValid() const;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    // 0x83425F18
    unsigned int GetNumBranchNodes() const
    {
        return m_numBranchNodes;
    }

    // 0x83428350
    unsigned int GetNumEntries() const
    {
        return m_numEntries;
    }

    // 0x83411CD8
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &GetBBox() const
    {
        return m_bbox;
    }
};

/**
  \brief Starts a traversal at the root of the tree.
  \param tree  The KDTree to traverse.
  \param data  User data of the root.
*/
// 0x83415CE8: Traversal<ClusteredMeshValidityCheckNodeData>
template <typename NODEDATA>
inline KDTree::Traversal<NODEDATA>::Traversal(const KDTree *tree, const NODEDATA &data)
    : m_kdtree(tree),
      m_top(0)
{
    Reset(data);
}

/**
  \brief Empties the stack and pushes the root with the given data. The current node becomes
  invalid until the next PopNode.
  \param data  User data of the root.
*/
// 0x83412DC0: Traversal<ClusteredMeshValidityCheckNodeData>
template <typename NODEDATA>
inline void KDTree::Traversal<NODEDATA>::Reset(const NODEDATA &data)
{
    m_stack[0].m_nodeRef.m_content = (m_kdtree->m_numBranchNodes > 0) ? rwcKDTREE_BRANCH_NODE : m_kdtree->m_numEntries;
    m_stack[0].m_nodeRef.m_index = 0;
    m_stack[0].m_data = data;
    m_top = 1;
    m_cur.m_content = 0;
    m_cur.m_index = rwcKDTREE_INVALID_INDEX;
}

/**
  \brief Pops a node (branch or leaf) from the stack; it becomes the current node the other
  methods work on.
  \param data  Receives the user data of the node.
  \return      FALSE when the stack is empty.
*/
// 0x83414F88: Traversal<ClusteredMeshValidityCheckNodeData>
template <typename NODEDATA>
inline unsigned int KDTree::Traversal<NODEDATA>::PopNode(NODEDATA &data)
{
    if (m_top > 0)
    {
        data = m_stack[--m_top].m_data;
        m_cur = m_stack[m_top].m_nodeRef;
        return true;
    }

    return false;
}

/**
  \brief Pushes a child of the current node (which must be a branch node). The current node does
  not change.
  \param idx   The child (0 left, 1 right).
  \param data  User data of the child.
*/
// 0x83415008: Traversal<ClusteredMeshValidityCheckNodeData>
template <typename NODEDATA>
inline void KDTree::Traversal<NODEDATA>::PushChildNode(unsigned int idx, const NODEDATA &data)
{
    m_stack[m_top].m_nodeRef = m_kdtree->m_branchNodes[GetBranchIndex()].m_childRefs[idx];
    m_stack[m_top++].m_data = data;
}

/**
  \brief Tests whether the current node (the one PopNode returned last) is a branch node.
  \return TRUE for a branch node.
*/
// 0x83412BF8: Traversal<ClusteredMeshValidityCheckNodeData>
template <typename NODEDATA>
inline unsigned int KDTree::Traversal<NODEDATA>::CurrentNodeIsBranch() const
{
#line 1021
    rwASSERTM(m_cur.m_index != 0xffffffff, ("Current node is not valid.  You must call PopNode."));
    return m_cur.m_content == rwcKDTREE_BRANCH_NODE;
}

/**
  \brief Gets the index of the current node, which must be a branch node, in the branch node
  array.
  \return The branch node index.
*/
// 0x83412CA0: Traversal<ClusteredMeshValidityCheckNodeData>
template <typename NODEDATA>
inline unsigned int KDTree::Traversal<NODEDATA>::GetBranchIndex() const
{
#line 1041
    rwASSERT(CurrentNodeIsBranch());
    return m_cur.m_index;
}

/**
  \brief Gets the slice of the entry array in the current node, which must be a leaf.
  \param first  Receives the index of the first entry.
  \param count  Receives the number of entries.
*/
// 0x83412D20: Traversal<ClusteredMeshValidityCheckNodeData>
template <typename NODEDATA>
inline void KDTree::Traversal<NODEDATA>::GetLeafNodeEntries(unsigned int &first, unsigned int &count) const
{
#line 1063
    rwASSERT(!CurrentNodeIsBranch());
    first = m_cur.m_index;
    count = m_cur.m_content;
}

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_KDTREE_H
