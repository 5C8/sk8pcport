// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The dynamic octree spatial map, with its line and bounding box queries.
///
/// Written as the reference (rwcollision_volumes 6.14.00 octree.h) where this version matches.

#ifndef RW_COLLISION_OCTREE_H
#define RW_COLLISION_OCTREE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aabbox.h"
#include "aalineclipper.h"
#include "rw/core/resource/resourcetarget.h"

/// The largest number of entries (0xffff is not a valid entry index: it ends the lists).
#define rwOCTREE_MAX_ENTRIES            0xffff
/// The number of branch nodes allocated for a number of entries.
#define rwOCTREE_MAX_NODES(maxEntries)  (1 + (maxEntries)/2)
/// The alignment of the octree memory block.
#define rwOCTREE_ALIGNMENT              32
/// The alignment of the node array in the octree memory block.
#define rwOCTREE_NODE_ALIGNMENT         32
/// The alignment of the entry bounding box array in the octree memory block.
#define rwOCTREE_BBOX_ALIGNMENT         32
/// The end of an entry list or of the node free list.
#define rwOCTREE_END_OF_LIST            0xffff
/// The Entry::m_child of an entry stuck in a branch node (not in a leaf).
#define rwOCTREE_NO_CHILD               0xff
/// The size of the node stack for the query traversals: allows a depth of 30.
#define rwOCTREE_NODE_STACK_SIZE        (1+7*30)
/// A leaf is split into a branch node when more than this many of its entries could be pushed deeper.
#define rwOCTREE_SPLIT_THRESHOLD        3
/// The size of a node's inner box, where its child octants overlap, relative to the node on each axis.
#define rwOCTREE_INBOX_SCALE            (0.2f)

namespace rw {
namespace collision {

/**
A dynamic octree based spatial map: entries (indices with bounding boxes) are stored in the lists of
the leaves of branch nodes, or "stuck" in a branch node when they cannot be pushed into one child.
*/
class Octree
{
public:
    /// An octree entry: its group, the next entry in its list, and the node (and child leaf) it is in.
    struct Entry
    {
        unsigned short m_group;
        unsigned short m_next;
        unsigned short m_node;
        unsigned char m_child;
        unsigned char m_corner;

        // 0x8340C440
        void Init(unsigned int node, unsigned int child, unsigned int inCorner)
        {
            m_group = 0;
            m_next = rwOCTREE_END_OF_LIST;
            m_node = (unsigned short)node;
            m_child = (unsigned char)child;
            m_corner = (unsigned char)inCorner;
        }

        // 0x8340C460
        void GetNode(unsigned int &node, unsigned int &child) const
        {
            node = m_node;
            child = m_child;
        }

        // 0x8340C478
        unsigned int CornerFlag() const
        {
            return m_corner;
        }

        // 0x8340C480
        void SetNext(const unsigned int next)
        {
            m_next = (unsigned short)next;
        }

        // 0x82880F78
        unsigned int Next() const
        {
            return m_next;
        }

        void SetGroup(const unsigned int);

        unsigned int Group() const;
    };

    /**
    An octree branch node (32 bytes). Children are numbered 0 to 7; bits 0, 1, 2 of the child index
    are set for the high X, Y, Z regions. Bit n of m_childTypes is set when child n is a leaf, whose
    m_childRefs entry then starts its entry list (else it is the index of the child node).
    */
    struct Node
    {
        unsigned short m_parent;
        unsigned short m_childOfParent;
        unsigned short m_stuckEntries;
        unsigned short m_childTypes;
        unsigned short m_childRefs[8];
        unsigned char m_pushCounts[8];

        // 0x8340C488
        void InitFree(unsigned int next)
        {
            m_parent = (unsigned short)next;
        }

        // 0x8340C490
        unsigned int NextFree() const
        {
            return m_parent;
        }

        // 0x8340C498
        void InitLeaf(unsigned int child)
        {
            m_childRefs[child] = rwOCTREE_END_OF_LIST;
            m_pushCounts[child] = 0;
            m_childTypes = static_cast<unsigned short>(m_childTypes | (1 << child));
        }

        // 0x8340C4D0
        void Init(unsigned int parent, unsigned int childOfParent)
        {
            m_parent = (unsigned short)parent;
            m_childOfParent = (unsigned char)childOfParent;
            m_stuckEntries = rwOCTREE_END_OF_LIST;
            m_childTypes = 0;
            for (unsigned int i = 0; i < 8; i++)
            {
                InitLeaf(i);
            }
        }

        // 0x8340C530
        unsigned int Parent() const
        {
            return m_parent;
        }

        // 0x8340C538
        unsigned int ChildOfParent() const
        {
            return m_childOfParent;
        }

        // 0x8340C540
        void SetStuckEntries(unsigned int firstEntry)
        {
            m_stuckEntries = (unsigned short)firstEntry;
        }

        // 0x8340C548
        unsigned int StuckEntries() const
        {
            return m_stuckEntries;
        }

        // 0x8340C550
        void SetLeafEntries(unsigned int child, unsigned int entry)
        {
            m_childRefs[child] = (unsigned short)entry;
        }

        // 0x8340C560
        unsigned int LeafEntries(unsigned int child) const
        {
            return m_childRefs[child];
        }

        // 0x8340C570
        unsigned int PushCount(unsigned int child) const
        {
            return m_pushCounts[child];
        }

        // 0x8340C580
        void IncPushCount(unsigned int child)
        {
            if (m_pushCounts[child] < 255)
            {
                m_pushCounts[child]++;
            }
        }

        /**
        \brief Decrement the count of the leaf entries that could be pushed into child nodes.
        \param child  The child leaf.
        \param tree   The octree owning the entries.
        */
        // 0x8340C5A0
        void DecPushCount(unsigned int child, Octree *tree)
        {
            if (m_pushCounts[child] != 255)
            {
                m_pushCounts[child]--;
                return;
            }

            // Saturated, so do a fresh count
            unsigned int count = 0;
            unsigned int i = m_childRefs[child];
            while (i != rwOCTREE_END_OF_LIST && count < 255)
            {
                if (tree->m_entries[i].CornerFlag())
                {
                    count++;
                }
                i = tree->m_entries[i].Next();
            }

            m_pushCounts[child] = (unsigned char)count;
        }

        // 0x8340C610
        void SetChildNode(unsigned int child, unsigned int node)
        {
            m_childRefs[child] = (unsigned short)node;
            m_childTypes = static_cast<unsigned short>(m_childTypes & ~(1 << child));
        }

        // 0x8340C638
        unsigned int ChildNode(unsigned int child) const
        {
            return m_childRefs[child];
        }

        // 0x8340C648
        unsigned int ChildIsLeaf(unsigned int child) const
        {
            return (m_childTypes >> child) & 1;
        }
    };

    /// Query object to find all entries in an octree whose bounding box intersects a line.
    class LineQuery
    {
    public:
        /// A node to visit: its bounding box, the pair of line clip parameters in it, and its index.
        struct StackElement
        {
            AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> m_bb;
            float m_p[2];
            unsigned short m_node;
        };

        /// A list of entries to return: the line clip parameters of its node and the list's first entry.
        struct Result
        {
            float m_p[2];
            unsigned short m_node;
        };

    private:
        const Octree *m_octree;
        AALineClipper m_clipper;
        rw::math::vpu::Vector3 m_recipPad;
        unsigned int m_swap;
        Octree::LineQuery::StackElement m_stack[rwOCTREE_NODE_STACK_SIZE];
        unsigned int m_top;
        Octree::LineQuery::Result m_results[9];
        int m_curResult;
        unsigned int m_nextEntry;

        void ProcessNode();

    public:
        LineQuery(const Octree *octree, const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const float fatness);

        /**
        \brief Find the next octree entry from the leaf nodes intersected by the line. This returns
               more results than GetNext, which goes on to test the entry's bounding box.
        \param entry  Receives the next entry index.
        \return       False if there are no more results.
        */
        // 0x82D05ED0
        unsigned int GetNextInIntersectedNodes(unsigned int &entry)
        {
            entry = m_nextEntry;
            if (entry == rwOCTREE_END_OF_LIST)
            {
                m_curResult--;
                while (m_curResult < 0)
                {
                    if (m_top == 0)
                    {
                        // No more nodes to process - end of query
                        return 0;
                    }
                    else
                    {
                        // Process node at top of stack to fill results
                        ProcessNode();
                    }
                }

                // Results never contain empty lists
                entry = m_results[m_curResult].m_node;
            }

            m_nextEntry = m_octree->m_entries[entry].Next();

            return 1;
        }

        /**
        \brief Find the next octree entry whose bounding box intersects the query line.
        \param entry  Receives the next entry index.
        \return       False if there are no more results.
        */
        // 0x82D1DD60
        unsigned int GetNext(unsigned int &entry)
        {
            while (GetNextInIntersectedNodes(entry))
            {
                float pa = m_results[m_curResult].m_p[0];
                float pb = m_results[m_curResult].m_p[1];
                if (m_clipper.ClipToAABBox(pa, pb, m_octree->m_bboxes[entry]))
                {
                    return 1;
                }
            }

            return 0;
        }

        void ClipEnd(float);
    };

    /// Query object to find all entries in an octree whose bounding boxes overlap a query box.
    class BBoxQuery
    {
    public:
        /// A node to visit: its bounding box and index.
        struct StackElement
        {
            AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> m_bb;
            unsigned short m_node;
        };

    private:
        const Octree *m_octree;
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> m_bbox;
        Octree::BBoxQuery::StackElement m_stack[rwOCTREE_NODE_STACK_SIZE];
        unsigned int m_top;
        unsigned short m_results[9];
        int m_curResult;
        unsigned int m_nextEntry;

        void ProcessNode();

    public:
        BBoxQuery(const Octree *octree, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox);

        /**
        \brief Find the next octree entry from the leaf nodes intersected by the query box. This is
               cheaper but returns more results than GetNext, which goes on to test the entry's
               bounding box.
        \param entry  Receives the next entry index.
        \return       False if there are no more results.
        */
        // 0x82880F88
        unsigned int GetNextInIntersectedNodes(unsigned int &entry)
        {
            entry = m_nextEntry;
            if (entry == rwOCTREE_END_OF_LIST)
            {
                m_curResult--;
                while (m_curResult < 0)
                {
                    if (m_top == 0)
                    {
                        // No more nodes to process - end of query
                        return 0;
                    }
                    else
                    {
                        // Process node at top of stack, filling results.
                        ProcessNode();
                    }
                }

                // Results never contain empty lists
                entry = m_results[m_curResult];
            }

            m_nextEntry = m_octree->m_entries[entry].Next();

            return 1;
        }

        /**
        \brief Find the next octree entry whose bounding box overlaps the query box.
        \param entry  Receives the next entry index.
        \return       False if there are no more results.
        */
        // 0x82881068
        unsigned int GetNext(unsigned int &entry)
        {
            while (GetNextInIntersectedNodes(entry))
            {
                if (m_bbox.Overlaps(m_octree->m_bboxes[entry]))
                {
                    return 1;
                }
            }

            return 0;
        }
    };

    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> m_extent;
    unsigned int m_maxEntries;
    unsigned int m_maxNodes;
    unsigned int m_nodeFreeList;
    Octree::Node *m_nodes;
    Octree::Entry *m_entries;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> *m_bboxes;

private:
    void SplitLeaf(unsigned int iParent, unsigned int iChildOfParent, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &nodeBBox);

    /**
    \brief Prepend an entry to the list of a leaf.
    \param iEntry    The entry.
    \param iNode     The branch node.
    \param iChild    The child leaf of the node.
    \param inCorner  Whether the entry could be pushed deeper into a child node of the leaf.
    */
    // 0x8340C660
    void AddEntryToLeaf(unsigned int iEntry, unsigned int iNode, unsigned int iChild, unsigned int inCorner)
    {
        Octree::Node *node = &m_nodes[iNode];
        Octree::Entry *entry = &m_entries[iEntry];

        // Prepend to list
        entry->Init(iNode, iChild, inCorner);
        entry->SetNext(node->LeafEntries(iChild));
        node->SetLeafEntries(iChild, iEntry);

        // Can the object be pushed deeper?
        if (inCorner)
        {
            node->IncPushCount(iChild);
        }
    }

    /**
    \brief Prepend an entry to the list of the entries stuck in a branch node.
    \param iEntry  The entry.
    \param iNode   The branch node.
    */
    // 0x8340C6E0
    void AddEntryToNode(unsigned int iEntry, unsigned int iNode)
    {
        Octree::Node *node = &m_nodes[iNode];
        Octree::Entry *entry = &m_entries[iEntry];

        // Prepend to list
        entry->Init(iNode, rwOCTREE_NO_CHILD, 0);
        entry->SetNext(node->StuckEntries());
        node->SetStuckEntries(iEntry);
    }

    Octree(unsigned int maxEntries, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &extent);

public:
    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int maxEntries, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &extent);

    static Octree *Initialize(const rw::Resource &resource, unsigned int maxEntries, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &extent);

    void Release();

    void Insert(unsigned int iEntry, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox);

    /**
    \brief Update an octree entry's bounding box.
    \param index  The index of the octree entry.
    \param bbox   The new bounding box.
    */
    // 0x82D05E88
    void Update(unsigned int index, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &bbox)
    {
        Remove(index);
        Insert(index, bbox);
    }

    void Remove(unsigned int iEntry);

    /**
    \brief Retrieve an octree entry's bounding box.
    \param index  The index of the octree entry.
    \return       The bounding box (not to be modified).
    */
    // 0x829B2958
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> *GetEntryBBox(unsigned int index) const
    {
        return &m_bboxes[index];
    }
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_OCTREE_H
