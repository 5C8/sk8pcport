// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The octree spatial map: entries (bounding boxes) sorted into a tree of overlapping octants,
/// with insertion, removal and the bounding box and line queries.
///
/// Written as the reference (rwcollision_volumes 6.14.00 rwcoctree.cpp) where this version
/// matches. Here the octant helpers work on whole vectors with VMX selects and compares through
/// the constant masks below (the reference compares component by component). Each function's
/// opening brace is on its line in the original source (blank stretches keep that layout).

#include <new>

#include "rw/collision/aalineclipper.h"
#include "rw/collision/octree.h"
#include "rw/math/vpu/matrix44affine.h"

/// The zero vector the octant helpers select and compare with.
static const __vector4 kVectorZero = { 0.0f, 0.0f, 0.0f, 0.0f };

namespace rw {
namespace collision {

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> AABBox;


/**
  \brief Builds a vector from four unsigned integers.
  \param u1  The x element.
  \param u2  The y element.
  \param u3  The z element.
  \param u4  The w element.
  \return    The vector (u1, u2, u3, u4).
*/
// 0x8340C728
__vector4 SetVector4UInt(unsigned int u1, unsigned int u2, unsigned int u3, unsigned int u4)
{
    __vector4 result;
    result.u[0] = u1;
    result.u[1] = u2;
    result.u[2] = u3;
    result.u[3] = u4;
    return result;
}

/// The change of a node's half extent that gives its inner box (negative: the inner box is smaller).
#define OCTREE_INBOX_GENERATION_COMPONENT ((rwOCTREE_INBOX_SCALE - 1.0f) * 0.5f)
/// The scale of a node's extent that gives the offset from the node's box to its inner box.
// 0x841FB5A0: dynamic initializer
static rw::math::vpu::Vector3 rwc_OctreeInboxGenerationVector(OCTREE_INBOX_GENERATION_COMPONENT, OCTREE_INBOX_GENERATION_COMPONENT, OCTREE_INBOX_GENERATION_COMPONENT);





































/// The x, y, z bits of a child index (Vector3Gt ors the selected elements together).
// 0x841FB5D8: dynamic initializer
static __vector4 kVector4GtMask = SetVector4UInt(1, 2, 4, 0);
/// Compares two vectors on x, y and z: bits 0, 1 and 2 of the result set where v0 is greater than v1.
// 0x8340C748
static unsigned int Vector3Gt(const rw::math::vpu::Vector3 &v0, const rw::math::vpu::Vector3 &v1)
{
    __vector4 resultV = __vsel(kVectorZero, kVector4GtMask, __vcmpgtfp(v0.GetVector(), v1.GetVector()));

    return resultV.u[0] | resultV.u[1] | resultV.u[2];
}



















































/// The child overlap masks: per axis, the children left when a box is above the inner box on that
/// axis (kLoMask: the low children removed, 10101010, 11001100, 11110000), when it is below it
/// (kHiMask: the high children removed, 01010101, 00110011, 00001111), and all eight (kAllMask).
static __vector4 kLoMask = SetVector4UInt(0xAA, 0xCC, 0xF0, 0xFF);  // 0x841FB610: dynamic initializer
static __vector4 kHiMask = SetVector4UInt(0x55, 0x33, 0x0F, 0xFF);  // 0x841FB648: dynamic initializer
static __vector4 kAllMask = SetVector4UInt(0xFF, 0xFF, 0xFF, 0xFF); // 0x841FB680: dynamic initializer

/// Finds the children of an octree node (inner box inBox) that box overlaps: bits 0 to 7 of the result.
// 0x8340C790
static unsigned int NodeBBoxGetChildOverlaps(const AABBox &box, const AABBox &inBox)
{
    // Each axis removes the low children when the box is above the inner box and the high ones
    // when it is below; the three axes' masks are anded together.
    __vector4 result = kAllMask;
    result = __vand(result, __vsel(kAllMask, kLoMask, __vcmpgtfp(box.m_min.GetVector(), inBox.m_max.GetVector())));
    result = __vand(result, __vsel(kAllMask, kHiMask, __vcmpgtfp(inBox.m_min.GetVector(), box.m_max.GetVector())));

    return result.u[0] & result.u[1] & result.u[2];
}





































































/// Per child index, the select masks of its box: all ones on the axes where the child is the high
/// octant (child bits 0, 1, 2 for x, y, z).
// 0x841FB6B0: dynamic initializer
static const __vector4 kChildBBoxControl[8] = {
    SetVector4UInt(0x00000000, 0x00000000, 0x00000000, 0),
    SetVector4UInt(0xFFFFFFFF, 0x00000000, 0x00000000, 0),
    SetVector4UInt(0x00000000, 0xFFFFFFFF, 0x00000000, 0),
    SetVector4UInt(0xFFFFFFFF, 0xFFFFFFFF, 0x00000000, 0),
    SetVector4UInt(0x00000000, 0x00000000, 0xFFFFFFFF, 0),
    SetVector4UInt(0xFFFFFFFF, 0x00000000, 0xFFFFFFFF, 0),
    SetVector4UInt(0x00000000, 0xFFFFFFFF, 0xFFFFFFFF, 0),
    SetVector4UInt(0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0) };
/// Gets the box of child (bits 0, 1, 2 set for the high x, y, z octants) of a node with inner box inBox.
// 0x8340C808
static void NodeBBoxGetChildBBox(AABBox &childBox, const AABBox &nodeBox, const AABBox &inBox, const unsigned int child)
{
    // A high octant runs from the inner box's minimum to the node's maximum, a low one from the
    // node's minimum to the inner box's maximum.
    __vector4 control = kChildBBoxControl[child];

    childBox.m_min = rw::math::vpu::Vector3(__vsel(nodeBox.m_min.GetVector(), inBox.m_min.GetVector(), control));
    childBox.m_max = rw::math::vpu::Vector3(__vsel(inBox.m_max.GetVector(), nodeBox.m_max.GetVector(), control));
}




















































/**
  \brief Generates the inner box of an octree node, the extent where its child octants overlap.
  \param bbox  The node's box.
  \return      The inner box.
*/
// 0x8340CA90
static AABBox GenerateInBox(const AABBox &bbox)
{
    rw::math::vpu::Vector3 offset = rw::math::vpu::Mult(bbox.m_max - bbox.m_min, rwc_OctreeInboxGenerationVector);
    AABBox inBox(bbox.m_min - offset, bbox.m_max + offset);

    return inBox;
}











/**
  \brief Finds the child of an octree node that contains a box.
  \param childBox  Receives the child's box.
  \param nodeBox   The node's box.
  \param bbox      The box to find a child for.
  \return          The child index (bits 0, 1, 2 set for the high x, y, z octants), or
                   rwOCTREE_NO_CHILD when no child contains the box.
*/
// 0x8340CAC8
static unsigned int FindChildContainingBBox(AABBox &childBox, const AABBox &nodeBox, const AABBox &bbox)
{
    AABBox inBox = GenerateInBox(nodeBox);

    // Amounts by which the box is inside the high and low octants
    rw::math::vpu::Vector3 inHi(bbox.m_min - inBox.m_min);
    rw::math::vpu::Vector3 inLo(inBox.m_max - bbox.m_max);

    // No child if the box sticks out of both the high and the low octant on any axis
    __vector4 zero = kVectorZero;
    __vector4 outOfBoth = __vand(__vand(__vcmpgefp(zero, inLo.GetVector()), __vcmpgefp(zero, inHi.GetVector())),
                                 rw::math::vpu::detail::gXYZMask);
    if (!(static_cast<rw::math::vpu::Vector4>(outOfBoth) == static_cast<rw::math::vpu::Vector4>(zero)))
    {
        return rwOCTREE_NO_CHILD;
    }

    // Identify the child. The box can be inside several octants on an axis; this takes the one
    // its center is in.
    unsigned int child = Vector3Gt(inHi, inLo);
    NodeBBoxGetChildBBox(childBox, nodeBox, inBox, child);
    return child;
}
















































/**
  \brief Tests whether a box is inside one of the child octants of an octree node (the octants
  overlap, so a box can be inside several).
  \param bbox     The box to test.
  \param nodeBox  The node's box.
  \return         TRUE if a child octant contains the box.
*/
// 0x8340CBA8
static unsigned int BBoxInCorner(const AABBox &bbox, const AABBox &nodeBox)
{
    AABBox inBox = GenerateInBox(nodeBox);

    // Whether the box is inside the high and the low octant on each axis
    unsigned int inHi = Vector3Gt(bbox.m_min, inBox.m_min);
    unsigned int inLo = Vector3Gt(inBox.m_max, bbox.m_max);

    return (inHi | inLo) == 7;
}



















/**
  \brief Splits a leaf into a new branch node and moves the leaf's entries to the new node's
  children.
  \param iParent         The node holding the leaf.
  \param iChildOfParent  The child of iParent that is the leaf.
  \param nodeBBox        The box of the leaf.
*/
// 0x8340CC60
void Octree::SplitLeaf(unsigned int iParent, unsigned int iChildOfParent, const AABBox &nodeBBox)
{
    Octree::Node *parent = &m_nodes[iParent];

    // Grab the list of entries before the child node reference overwrites it
    unsigned int iEntry = parent->LeafEntries(iChildOfParent);



    // Allocate the new node
    rwASSERT(m_nodeFreeList != rwOCTREE_END_OF_LIST);
    unsigned int iNode = m_nodeFreeList;
    Octree::Node *node = &m_nodes[iNode];
    m_nodeFreeList = node->NextFree();

    node->Init(iParent, iChildOfParent);
    parent->SetChildNode(iChildOfParent, iNode);

    // Redistribute the entries
    while (iEntry != rwOCTREE_END_OF_LIST)
    {
        Octree::Entry *entry = &m_entries[iEntry];

        // Grab the next entry before this one goes into a new list
        unsigned int iNextEntry = entry->Next();

        // Can the entry be pushed into a child octant?
        if (entry->CornerFlag())
        {
            AABBox childBBox;

            unsigned int iChild = FindChildContainingBBox(childBBox, nodeBBox, m_bboxes[iEntry]);



            rwASSERT(iChild != rwOCTREE_NO_CHILD);
            unsigned int inCorner = BBoxInCorner(m_bboxes[iEntry], childBBox);
            AddEntryToLeaf(iEntry, iNode, iChild, inCorner);
        }
        else
        {
            AddEntryToNode(iEntry, iNode);
        }

        iEntry = iNextEntry;
    }
}









/**
  \brief Inserts an entry into the octree. The index must not be in use already; the caller
  manages which indices are free.
  \param iEntry  The index of the entry.
  \param bbox    The bounding box of the entry.
*/
// 0x8340CF00
void Octree::Insert(unsigned int iEntry, const AABBox &bbox)
{

    rwASSERT(iEntry < m_maxEntries);

    m_bboxes[iEntry] = bbox;

    // Walk down the tree to the node the entry belongs in
    unsigned int iNode = 0;
    unsigned int iChild = rwOCTREE_NO_CHILD;
    AABBox curBox = m_extent;
    Octree::Node *node = &m_nodes[iNode];

    if (curBox.Contains(m_bboxes[iEntry]))
    {
        AABBox childBox;

        while ((iChild = FindChildContainingBBox(childBox, curBox, m_bboxes[iEntry])) != rwOCTREE_NO_CHILD)
        {
            curBox = childBox;
            if (node->ChildIsLeaf(iChild))
            {
                break;
            }

            iNode = node->ChildNode(iChild);
            node = &m_nodes[iNode];
        }
    }
    else
    {
        // Only the first warnings are printed
        static unsigned int mc = 0;
        if (++mc < 20)
        {

            rwMESSAGE(("Performance Warning: Object %u is outside octree bounding box.", iEntry));
        }
    }

    if (iChild == rwOCTREE_NO_CHILD)
    {
        AddEntryToNode(iEntry, iNode);
    }
    else
    {
        unsigned int inCorner = BBoxInCorner(m_bboxes[iEntry], curBox);
        AddEntryToLeaf(iEntry, iNode, iChild, inCorner);

        if (node->PushCount(iChild) > rwOCTREE_SPLIT_THRESHOLD && m_nodeFreeList != rwOCTREE_END_OF_LIST)
        {
            SplitLeaf(iNode, iChild, curBox);
        }
    }
}








/**
  \brief Removes an entry from the octree. A branch node (other than the root) left empty is freed.
  \param iEntry  The index of the entry.
*/
// 0x8340C840
void Octree::Remove(unsigned int iEntry)
{

    rwASSERT(iEntry < m_maxEntries);

    unsigned int iNode, iChild;
    unsigned short *ref;

    Octree::Entry *entry = &m_entries[iEntry];
    entry->GetNode(iNode, iChild);
    Octree::Node *node = &m_nodes[iNode];

    // The list the entry is in
    if (iChild == rwOCTREE_NO_CHILD)
    {
        ref = &node->m_stuckEntries;
    }
    else
    {
        ref = &node->m_childRefs[iChild];
        if (entry->CornerFlag())
        {
            node->DecPushCount(iChild, this);
        }
    }

    // Search the list for the entry
    while (*ref != iEntry)
    {



        rwASSERT(*ref != rwOCTREE_END_OF_LIST);
        ref = &m_entries[*ref].m_next;
    }

    // Unlink it
    *ref = (unsigned short)m_entries[*ref].Next();

    // Free the node (not the root) if it is now empty
    if (iNode != 0 && node->StuckEntries() == rwOCTREE_END_OF_LIST)
    {
        for (unsigned int i = 0; i < 8; i++)
        {
            if (!node->ChildIsLeaf(i) || node->LeafEntries(i) != rwOCTREE_END_OF_LIST)
            {
                return;
            }
        }

        m_nodes[node->Parent()].InitLeaf(node->ChildOfParent());
        node->InitFree(m_nodeFreeList);
        m_nodeFreeList = iNode;
    }
}








/**
  \brief Gets the size and alignment of the memory for an octree.
  \param maxEntries  The largest number of entries.
  \param extent      The extent of the octree (unused: the size does not depend on it).
  \return            The resource descriptor.
*/
// 0x8340D728
rw::ResourceDescriptor Octree::GetResourceDescriptor(unsigned int maxEntries, const AABBox & /*extent*/)
{

    rwASSERT(maxEntries <= rwOCTREE_MAX_ENTRIES);

    unsigned int size = 0;

    // Base struct
    size += sizeof(Octree);

    // Entry bounding boxes
    size = rw::SizeAlign(size, rwOCTREE_BBOX_ALIGNMENT);
    size += maxEntries * sizeof(AABBox);

    // Nodes
    size = rw::SizeAlign(size, rwOCTREE_NODE_ALIGNMENT);
    size += rwOCTREE_MAX_NODES(maxEntries) * sizeof(Octree::Node);

    // Entries
    size += maxEntries * sizeof(Octree::Entry);

    return rw::ResourceDescriptor(size, rwOCTREE_ALIGNMENT);
}













/**
  \brief Constructs an octree in a resource.
  \param resource    The memory (see GetResourceDescriptor).
  \param maxEntries  The largest number of entries.
  \param extent      The extent of the octree (made a cube internally).
  \return            The octree, or NULL when the resource has no memory.
*/
// 0x8340DFA8
Octree *Octree::Initialize(const rw::Resource &resource, unsigned int maxEntries, const AABBox &extent)
{
    Octree *octree = new (resource.GetMemoryResource()) Octree(maxEntries, extent);
    return octree;
}





/**
  \brief Destroys the octree (it owns nothing to release).
*/
// 0x8340CA28
void Octree::Release()
{
}









/**
  \brief Constructs the octree: lays out the bounding box, node and entry arrays after it, makes
  the extent a cube, initializes the root and puts the other nodes on the free list.
  \param maxEntries  The largest number of entries (as passed to GetResourceDescriptor).
  \param extent      The extent of the octree.
*/
// 0x8340D7D8
Octree::Octree(unsigned int maxEntries, const AABBox &extent)
{


    rwASSERT(maxEntries <= rwOCTREE_MAX_ENTRIES);

    m_maxEntries = maxEntries;
    m_maxNodes = rwOCTREE_MAX_NODES(maxEntries);

    // The entry bounding boxes, the nodes and the entries follow the octree
    unsigned int addr = (unsigned int)this;
    addr += sizeof(Octree);
    addr = rw::SizeAlign(addr, rwOCTREE_BBOX_ALIGNMENT);
    m_bboxes = reinterpret_cast<AABBox *>(addr);
    addr += m_maxEntries * sizeof(AABBox);
    addr = rw::SizeAlign(addr, rwOCTREE_NODE_ALIGNMENT);
    m_nodes = reinterpret_cast<Octree::Node *>(addr);
    addr += m_maxNodes * sizeof(Octree::Node);
    m_entries = reinterpret_cast<Octree::Entry *>(addr);

    // Make the extent a cube. This makes entries less likely to fit no octant of a node (despite
    // the overlaps) and get stuck high up in the tree.
    rw::math::vpu::Vector3 center = (extent.m_max + extent.m_min) * rw::math::vpu::VecFloat(0.5f);
    rw::math::vpu::Vector3 diag = (extent.m_max - extent.m_min) * rw::math::vpu::VecFloat(0.5f);
    float maxDiag = rw::math::fpu::Max(rw::math::fpu::Max((float)diag.GetX(), (float)diag.GetY()), (float)diag.GetZ());
    diag.Set(maxDiag, maxDiag, maxDiag);
    m_extent.m_min = center - diag;
    m_extent.m_max = center + diag;

    // The root of the tree
    m_nodes[0].Init(0, 0);

    // The unused nodes
    unsigned int i;
    for (i = 1; i < m_maxNodes - 1; i++)
    {
        m_nodes[i].InitFree(i + 1);
    }
    m_nodes[m_maxNodes - 1].InitFree(rwOCTREE_END_OF_LIST);
    m_nodeFreeList = 1;
}















/**
  \brief Starts a bounding box query, which finds the entries whose boxes overlap a box. GetNext
  iterates over the results.
  \param octree  The octree.
  \param bbox    The box.
*/
// 0x8340D988
Octree::BBoxQuery::BBoxQuery(const Octree *octree, const AABBox &bbox)
:   m_octree(octree),
    m_bbox(bbox)
{
    // The root of the tree is the first node on the stack
    m_stack[0].m_bb = m_octree->m_extent;
    m_stack[0].m_node = 0;
    m_top = 1;

    // The iterator starts finished, ready to pop the node off the stack
    m_curResult = -1;
    m_nextEntry = rwOCTREE_END_OF_LIST;
}








/**
  \brief Processes the node at the top of the stack: its stuck entries and the entry lists of the
  leaves the query box overlaps go into the results, the overlapped branch children onto the stack.
*/
// 0x8340D178
void Octree::BBoxQuery::ProcessNode()
{

    rwASSERT(m_top > 0);

    unsigned int entryList;

    // Pop the stack
    Octree::BBoxQuery::StackElement cur = m_stack[--m_top];
    Octree::Node *node = &m_octree->m_nodes[cur.m_node];
    m_curResult = -1;

    // Entries stuck in the node
    if ((entryList = node->StuckEntries()) != rwOCTREE_END_OF_LIST)
    {
        m_results[++m_curResult] = (unsigned short)entryList;
    }

    // Overlaps with the children
    AABBox inBox;
    inBox = GenerateInBox(cur.m_bb);
    unsigned int overlaps = NodeBBoxGetChildOverlaps(m_bbox, inBox);
    for (unsigned int i = 0; overlaps; i++, overlaps >>= 1)
    {
        if (overlaps & 1)
        {
            if (node->ChildIsLeaf(i))
            {
                if ((entryList = node->LeafEntries(i)) != rwOCTREE_END_OF_LIST)
                {
                    m_results[++m_curResult] = (unsigned short)entryList;
                }
            }
            else
            {



                // A branch child goes onto the stack
                rwASSERT(m_top < rwOCTREE_NODE_STACK_SIZE);
                NodeBBoxGetChildBBox(m_stack[m_top].m_bb, cur.m_bb, inBox, i);
                m_stack[m_top].m_node = (unsigned short)node->ChildNode(i);
                m_top++;
            }
        }
    }
}

















/**
  \brief Starts a line query, which finds the entries whose boxes the line touches. GetNext
  iterates over the results.
  \param octree   The octree.
  \param start    The start of the line.
  \param end      The end of the line.
  \param fatness  The fatness of the line (as a swept box).
*/
// 0x8340D9E8
Octree::LineQuery::LineQuery(const Octree *octree, const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, const float fatness)
:   m_octree(octree),
    m_clipper(start, end, rw::math::vpu::Vector3(fatness, fatness, fatness), octree->m_extent),
    m_recipPad(rw::math::vpu::Abs(rw::math::vpu::Mult(m_clipper.m_padding, m_clipper.m_recip))),
    m_swap((unsigned int)((float)m_clipper.m_delta.GetX() < 0)
           | (((float)m_clipper.m_delta.GetY() < 0) << 1)
           | (((float)m_clipper.m_delta.GetZ() < 0) << 2))
{
    // The root's box in line space, where the line runs from (0,0,0) to (1,1,1): only whether a
    // box touches the line matters, and child boxes are the same fraction of their parent in both
    // spaces. The transformation flips the octants of the axes the line runs down: child i in line
    // space is child i ^ m_swap of the node.
    AABBox bb;
    bb.m_min = rw::math::vpu::Mult(m_octree->m_extent.m_min - rw::math::vpu::Vector3(m_clipper.m_origin), rw::math::vpu::Vector3(m_clipper.m_recip));
    bb.m_max = rw::math::vpu::Mult(m_octree->m_extent.m_max - rw::math::vpu::Vector3(m_clipper.m_origin), rw::math::vpu::Vector3(m_clipper.m_recip));
    m_stack[0].m_bb.m_min = rw::math::vpu::Min(bb.m_min, bb.m_max);
    m_stack[0].m_bb.m_max = rw::math::vpu::Max(bb.m_min, bb.m_max);
    m_stack[0].m_p[0] = 0.0f;
    m_stack[0].m_p[1] = 1.0f;
    m_stack[0].m_node = 0;
    m_top = 1;

    // The iterator starts finished, ready to pop the node off the stack
    m_curResult = -1;
    m_nextEntry = rwOCTREE_END_OF_LIST;
}












/**
  \brief Processes the node at the top of the line query stack: its stuck entries and the entry
  lists of the leaves the line touches go into the results with the line's parameter interval in
  them, the touched branch children onto the stack.
*/
// 0x8340DBA8
void Octree::LineQuery::ProcessNode()
{

    rwASSERT(m_top > 0);

    unsigned int entryList;

    // Pop the stack
    Octree::LineQuery::StackElement cur = m_stack[--m_top];
    Octree::Node *node = &m_octree->m_nodes[cur.m_node];
    m_curResult = -1;

    // Entries stuck in the node
    if ((entryList = node->StuckEntries()) != rwOCTREE_END_OF_LIST)
    {
        m_results[++m_curResult].m_node = (unsigned short)entryList;
        m_results[m_curResult].m_p[0] = cur.m_p[0];
        m_results[m_curResult].m_p[1] = cur.m_p[1];
    }

    // The parameter interval of the line in each child octant (in line space the line runs up
    // every axis, so each child's interval follows from its neighbours')
    AABBox inBox = GenerateInBox(cur.m_bb);
    rw::math::vpu::Vector3 padMin = inBox.m_min - m_recipPad;
    rw::math::vpu::Vector3 padMax = inBox.m_max + m_recipPad;
    float pc[8][2];

    pc[0][0] = cur.m_p[0];
    pc[1][0] = rw::math::fpu::Max(cur.m_p[0], (float)padMin.GetX());
    pc[2][0] = rw::math::fpu::Max(cur.m_p[0], (float)padMin.GetY());
    pc[4][0] = rw::math::fpu::Max(cur.m_p[0], (float)padMin.GetZ());
    pc[3][0] = rw::math::fpu::Max(pc[1][0], (float)padMin.GetY());
    pc[6][0] = rw::math::fpu::Max(pc[2][0], (float)padMin.GetZ());
    pc[5][0] = rw::math::fpu::Max(pc[4][0], (float)padMin.GetX());
    pc[7][0] = rw::math::fpu::Max(pc[3][0], (float)padMin.GetZ());

    pc[7][1] = cur.m_p[1];
    pc[6][1] = rw::math::fpu::Min(cur.m_p[1], (float)padMax.GetX());
    pc[5][1] = rw::math::fpu::Min(cur.m_p[1], (float)padMax.GetY());
    pc[3][1] = rw::math::fpu::Min(cur.m_p[1], (float)padMax.GetZ());
    pc[4][1] = rw::math::fpu::Min(pc[6][1], (float)padMax.GetY());
    pc[1][1] = rw::math::fpu::Min(pc[5][1], (float)padMax.GetZ());
    pc[2][1] = rw::math::fpu::Min(pc[3][1], (float)padMax.GetX());
    pc[0][1] = rw::math::fpu::Min(pc[4][1], (float)padMax.GetZ());

    for (unsigned int i = 0; i < 8; i++)
    {
        // The child in the node's own space
        unsigned int child = i ^ m_swap;

        if (pc[i][0] <= pc[i][1])
        {
            if (node->ChildIsLeaf(child))
            {
                if ((entryList = node->LeafEntries(child)) != rwOCTREE_END_OF_LIST)
                {
                    m_results[++m_curResult].m_node = (unsigned short)entryList;
                    m_results[m_curResult].m_p[0] = pc[i][0];
                    m_results[m_curResult].m_p[1] = pc[i][1];
                }
            }
            else
            {


                // A branch child goes onto the stack
                rwASSERT(m_top < rwOCTREE_NODE_STACK_SIZE);
                NodeBBoxGetChildBBox(m_stack[m_top].m_bb, cur.m_bb, inBox, i);
                m_stack[m_top].m_p[0] = pc[i][0];
                m_stack[m_top].m_p[1] = pc[i][1];
                m_stack[m_top].m_node = (unsigned short)node->ChildNode(child);
                m_top++;
            }
        }
    }
}

} // namespace collision
} // namespace rw

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x8340CA30: rw::collision::Octree::BBoxQuery::StackElement::StackElement(const rw::collision::Octree::BBoxQuery::StackElement &) (compiler-generated)
// 0x8340CA50: rw::collision::Octree::LineQuery::StackElement::StackElement(const rw::collision::Octree::LineQuery::StackElement &) (compiler-generated)
// 0x8340D170: rw::collision::Octree::BBoxQuery::StackElement::StackElement (compiler-generated)
// 0x8340D3F8: rw::collision::Octree::LineQuery::StackElement::StackElement (compiler-generated)
