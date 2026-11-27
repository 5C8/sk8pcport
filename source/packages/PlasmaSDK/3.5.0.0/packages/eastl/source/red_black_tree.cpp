// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): the red-black tree algorithms behind rbtree (set,
/// map, multiset, multimap): node increment and decrement, rotations, and insertion and erasure with
/// rebalancing.
///
/// The tree is the conventional red-black tree (as described in most algorithm books), with an
/// anchor node whose mpNodeParent is the root, mpNodeLeft the leftmost (begin) node and
/// mpNodeRight the rightmost node. The anchor is told apart from other nodes by being red with a
/// grandparent equal to itself (see RBTreeDecrement).

#include "eastl/internal/red_black_tree.h"

#include <stddef.h>

namespace plasma_eastl {























/**
  \brief Returns the next node in sorted order (the anchor after the last node).
  \param pNode  The current node.
  \return       The next node.
*/
// 0x83252A50
rbtree_node_base *RBTreeIncrement(const rbtree_node_base *pNode)
{
    if (pNode->mpNodeRight)
    {
        pNode = pNode->mpNodeRight;

        while (pNode->mpNodeLeft)
            pNode = pNode->mpNodeLeft;
    }
    else
    {
        rbtree_node_base *pNodeTemp = pNode->mpNodeParent;

        while (pNode == pNodeTemp->mpNodeRight)
        {
            pNode     = pNodeTemp;
            pNodeTemp = pNodeTemp->mpNodeParent;
        }
        // At the anchor (the walk came up from a one-node tree's root), pNode is the result already.
        if (pNode->mpNodeRight != pNodeTemp)
            pNode = pNodeTemp;
    }

    return const_cast<rbtree_node_base *>(pNode);
}
/**
  \brief Returns the previous node in sorted order (the anchor, end(): the rightmost node).
  \param pNode  The current node (the anchor is the only red node whose grandparent is itself).
  \return       The previous node.
*/
// 0x83252B20
rbtree_node_base *RBTreeDecrement(const rbtree_node_base *pNode)
{
    if ((pNode->mpNodeParent->mpNodeParent == pNode) && (pNode->mColor == kRBTreeColorRed))
        return pNode->mpNodeRight;
    else if (pNode->mpNodeLeft)
    {
        rbtree_node_base *pNodeTemp = pNode->mpNodeLeft;

        while (pNodeTemp->mpNodeRight)
            pNodeTemp = pNodeTemp->mpNodeRight;

        return pNodeTemp;
    }

    rbtree_node_base *pNodeTemp = pNode->mpNodeParent;

    while (pNode == pNodeTemp->mpNodeLeft)
    {
        pNode     = pNodeTemp;
        pNodeTemp = pNodeTemp->mpNodeParent;
    }

    return const_cast<rbtree_node_base *>(pNodeTemp);
}

/**
  \brief Counts the black nodes from pNodeBottom up to pNodeTop (both included). Red nodes are not
         counted: black node counts are what keeps a red-black tree balanced.
  \param pNodeTop     The top node of the path.
  \param pNodeBottom  The bottom node of the path.
  \return             The number of black nodes on the path.
*/
// 0x83252C10
size_t RBTreeGetBlackCount(const rbtree_node_base *pNodeTop, const rbtree_node_base *pNodeBottom)
{
    size_t nCount = 0;

    for (; pNodeBottom; pNodeBottom = pNodeBottom->mpNodeParent)
    {
        if (pNodeBottom->mColor == kRBTreeColorBlack)
            ++nCount;

        if (pNodeBottom == pNodeTop)
            break;
    }

    return nCount;
}

/** \brief Rotates the tree left about pNode (its right child takes its place, with pNode as its
           left child) and returns the tree's root after the rotation.
    \param pNode      The node to rotate about.
    \param pNodeRoot  The tree's root. */
// 0x83252CA8
rbtree_node_base *RBTreeRotateLeft(rbtree_node_base *pNode, rbtree_node_base *pNodeRoot)
{
    rbtree_node_base *const pNodeTemp = pNode->mpNodeRight;

    pNode->mpNodeRight = pNodeTemp->mpNodeLeft;

    if (pNodeTemp->mpNodeLeft)
        pNodeTemp->mpNodeLeft->mpNodeParent = pNode;
    pNodeTemp->mpNodeParent = pNode->mpNodeParent;

    if (pNode == pNodeRoot)
        pNodeRoot = pNodeTemp;
    else if (pNode == pNode->mpNodeParent->mpNodeLeft)
        pNode->mpNodeParent->mpNodeLeft = pNodeTemp;
    else
        pNode->mpNodeParent->mpNodeRight = pNodeTemp;

    pNodeTemp->mpNodeLeft = pNode;
    pNode->mpNodeParent   = pNodeTemp;

    return pNodeRoot;
}


/** \brief Rotates the tree right about pNode (its left child takes its place, with pNode as its
           right child) and returns the tree's root after the rotation.
    \param pNode      The node to rotate about.
    \param pNodeRoot  The tree's root. */
// 0x83252DA0
rbtree_node_base *RBTreeRotateRight(rbtree_node_base *pNode, rbtree_node_base *pNodeRoot)
{
    rbtree_node_base *const pNodeTemp = pNode->mpNodeLeft;

    pNode->mpNodeLeft = pNodeTemp->mpNodeRight;

    if (pNodeTemp->mpNodeRight)
        pNodeTemp->mpNodeRight->mpNodeParent = pNode;
    pNodeTemp->mpNodeParent = pNode->mpNodeParent;

    if (pNode == pNodeRoot)
        pNodeRoot = pNodeTemp;
    else if (pNode == pNode->mpNodeParent->mpNodeRight)
        pNode->mpNodeParent->mpNodeRight = pNodeTemp;
    else
        pNode->mpNodeParent->mpNodeLeft = pNodeTemp;

    pNodeTemp->mpNodeRight = pNode;
    pNode->mpNodeParent    = pNodeTemp;

    return pNodeRoot;
}


/**
  \brief Inserts a node into the tree as the given child of pNodeParent, then rebalances the tree.
  \param pNode          The new node.
  \param pNodeParent    The node to insert it under (the anchor for the first node).
  \param pNodeAnchor    The tree's anchor (root, leftmost and rightmost links).
  \param insertionSide  Which child of pNodeParent the new node becomes.
*/
// 0x83252E98
void RBTreeInsert(rbtree_node_base *pNode, rbtree_node_base *pNodeParent,
                  rbtree_node_base *pNodeAnchor, RBTreeSide insertionSide)
{
    rbtree_node_base *&pNodeRootRef = pNodeAnchor->mpNodeParent;

    // Initialize fields in the new node.
    pNode->mpNodeParent = pNodeParent;
    pNode->mpNodeRight  = NULL;
    pNode->mpNodeLeft   = NULL;
    pNode->mColor       = kRBTreeColorRed;

    // Insert the node.
    if (insertionSide == kRBTreeSideLeft)
    {
        pNodeParent->mpNodeLeft = pNode; // Also makes (leftmost = pNode) when (pNodeParent == pNodeAnchor).

        if (pNodeParent == pNodeAnchor)
        {
            pNodeAnchor->mpNodeParent = pNode;
            pNodeAnchor->mpNodeRight  = pNode;
        }
        else if (pNodeParent == pNodeAnchor->mpNodeLeft)
            pNodeAnchor->mpNodeLeft = pNode; // Maintain leftmost pointing to the min node.
    }
    else
    {
        pNodeParent->mpNodeRight = pNode;

        if (pNodeParent == pNodeAnchor->mpNodeRight)
            pNodeAnchor->mpNodeRight = pNode; // Maintain rightmost pointing to the max node.
    }

    // Rebalance the tree.
    while ((pNode != pNodeRootRef) && (pNode->mpNodeParent->mColor == kRBTreeColorRed))
    {
        rbtree_node_base *const pNodeParentParent = pNode->mpNodeParent->mpNodeParent;

        if (pNode->mpNodeParent == pNodeParentParent->mpNodeLeft)
        {
            rbtree_node_base *const pNodeTemp = pNodeParentParent->mpNodeRight;

            if (pNodeTemp && (pNodeTemp->mColor == kRBTreeColorRed))
            {
                pNode->mpNodeParent->mColor = kRBTreeColorBlack;
                pNodeTemp->mColor           = kRBTreeColorBlack;
                pNodeParentParent->mColor   = kRBTreeColorRed;
                pNode = pNodeParentParent;
            }
            else
            {
                if (pNode == pNode->mpNodeParent->mpNodeRight)
                {
                    pNode = pNode->mpNodeParent;
                    pNodeRootRef = RBTreeRotateLeft(pNode, pNodeRootRef);
                }

                pNode->mpNodeParent->mColor = kRBTreeColorBlack;
                pNodeParentParent->mColor   = kRBTreeColorRed;
                pNodeRootRef = RBTreeRotateRight(pNodeParentParent, pNodeRootRef);
            }
        }
        else
        {
            rbtree_node_base *const pNodeTemp = pNodeParentParent->mpNodeLeft;

            if (pNodeTemp && (pNodeTemp->mColor == kRBTreeColorRed))
            {
                pNode->mpNodeParent->mColor = kRBTreeColorBlack;
                pNodeTemp->mColor           = kRBTreeColorBlack;
                pNodeParentParent->mColor   = kRBTreeColorRed;
                pNode = pNodeParentParent;
            }
            else
            {
                if (pNode == pNode->mpNodeParent->mpNodeLeft)
                {
                    pNode = pNode->mpNodeParent;
                    pNodeRootRef = RBTreeRotateRight(pNode, pNodeRootRef);
                }

                pNode->mpNodeParent->mColor = kRBTreeColorBlack;
                pNodeParentParent->mColor   = kRBTreeColorRed;
                pNodeRootRef = RBTreeRotateLeft(pNodeParentParent, pNodeRootRef);
            }
        }
    }

    pNodeRootRef->mColor = kRBTreeColorBlack;

} // RBTreeInsert

/**
  \brief Unlinks a node from the tree and rebalances the tree. The node itself is not freed.
  \param pNode        The node to erase.
  \param pNodeAnchor  The tree's anchor (root, leftmost and rightmost links).
*/
// 0x832531B0
void RBTreeErase(rbtree_node_base *pNode, rbtree_node_base *pNodeAnchor)
{
    rbtree_node_base *&pNodeRootRef      = pNodeAnchor->mpNodeParent;
    rbtree_node_base *&pNodeLeftmostRef  = pNodeAnchor->mpNodeLeft;
    rbtree_node_base *&pNodeRightmostRef = pNodeAnchor->mpNodeRight;
    rbtree_node_base  *pNodeSuccessor    = pNode;
    rbtree_node_base  *pNodeChild        = NULL;
    rbtree_node_base  *pNodeChildParent  = NULL;

    if (pNodeSuccessor->mpNodeLeft == NULL)        // pNode has at most one non-NULL child.
        pNodeChild = pNodeSuccessor->mpNodeRight;  // pNodeChild might be NULL.
    else if (pNodeSuccessor->mpNodeRight == NULL)  // pNode has exactly one non-NULL child.
        pNodeChild = pNodeSuccessor->mpNodeLeft;   // pNodeChild is not NULL.
    else
    {
        // pNode has two non-NULL children: pNodeSuccessor becomes its successor (pNodeChild may be NULL).
        pNodeSuccessor = pNodeSuccessor->mpNodeRight;

        while (pNodeSuccessor->mpNodeLeft)
            pNodeSuccessor = pNodeSuccessor->mpNodeLeft;

        pNodeChild = pNodeSuccessor->mpNodeRight;
    }

    // Remove pNode from the tree and fix up the node pointers around it.
    if (pNodeSuccessor == pNode) // pNode has at most one child...
    {
        pNodeChildParent = pNodeSuccessor->mpNodeParent;

        if (pNodeChild)
            pNodeChild->mpNodeParent = pNodeSuccessor->mpNodeParent;

        if (pNode == pNodeRootRef) // If the node being erased is the root, its child is the new root.
            pNodeRootRef = pNodeChild;
        else
        {
            if (pNode == pNode->mpNodeParent->mpNodeLeft) // Put the child on pNode's side of its parent.
                pNode->mpNodeParent->mpNodeLeft  = pNodeChild;
            else
                pNode->mpNodeParent->mpNodeRight = pNodeChild;
        }


        if (pNode == pNodeLeftmostRef) // If pNode is the tree's begin() node...
        {
            // pNode->mpNodeLeft is NULL here, so the new begin() is the leftmost node under the
            // right child, or else pNode's parent (the anchor, end(), if pNode was the root).
            if (pNode->mpNodeRight)
                pNodeLeftmostRef = RBTreeGetMinChild(pNodeChild);
            else
                pNodeLeftmostRef = pNode->mpNodeParent;
        }

        if (pNode == pNodeRightmostRef) // If pNode is the tree's last (rbegin()) node...
        {
            // pNode->mpNodeRight is NULL here, so the new last node is the rightmost node under
            // the left child, or else pNode's parent (the anchor if pNode was the root).
            if (pNode->mpNodeLeft)
                pNodeRightmostRef = RBTreeGetMaxChild(pNodeChild);
            else
                pNodeRightmostRef = pNode->mpNodeParent;
        }
    }
    else // pNodeSuccessor != pNode
    {
        // Relink pNodeSuccessor (pNode's successor, from pNode's right subtree) in place of pNode,
        // starting with pNode's left child.
        pNode->mpNodeLeft->mpNodeParent = pNodeSuccessor;
        pNodeSuccessor->mpNodeLeft = pNode->mpNodeLeft;

        if (pNodeSuccessor == pNode->mpNodeRight) // pNode's successor is its right child.
            pNodeChildParent = pNodeSuccessor;
        else
        {
            pNodeChildParent = pNodeSuccessor->mpNodeParent;

            if (pNodeChild)
                pNodeChild->mpNodeParent = pNodeChildParent;

            pNodeChildParent->mpNodeLeft = pNodeChild;

            pNodeSuccessor->mpNodeRight = pNode->mpNodeRight;
            pNode->mpNodeRight->mpNodeParent = pNodeSuccessor;
        }

        if (pNode == pNodeRootRef)
            pNodeRootRef = pNodeSuccessor;
        else if (pNode == pNode->mpNodeParent->mpNodeLeft)
            pNode->mpNodeParent->mpNodeLeft = pNodeSuccessor;
        else
            pNode->mpNodeParent->mpNodeRight = pNodeSuccessor;

        // Now pNode is disconnected from the tree.

        pNodeSuccessor->mpNodeParent = pNode->mpNodeParent;
        plasma_eastl::swap(pNodeSuccessor->mColor, pNode->mColor);
    }

    // Rebalance the tree as in the conventional red-black tree algorithm.
    if (pNode->mColor == kRBTreeColorBlack)
    {
        while ((pNodeChild != pNodeRootRef) && ((pNodeChild == NULL) || (pNodeChild->mColor == kRBTreeColorBlack)))
        {
            if (pNodeChild == pNodeChildParent->mpNodeLeft)
            {
                rbtree_node_base *pNodeTemp = pNodeChildParent->mpNodeRight;

                if (pNodeTemp->mColor == kRBTreeColorRed)
                {
                    pNodeTemp->mColor        = kRBTreeColorBlack;
                    pNodeChildParent->mColor = kRBTreeColorRed;
                    pNodeRootRef = RBTreeRotateLeft(pNodeChildParent, pNodeRootRef);
                    pNodeTemp = pNodeChildParent->mpNodeRight;
                }

                if (((pNodeTemp->mpNodeLeft  == NULL) || (pNodeTemp->mpNodeLeft->mColor  == kRBTreeColorBlack)) &&
                    ((pNodeTemp->mpNodeRight == NULL) || (pNodeTemp->mpNodeRight->mColor == kRBTreeColorBlack)))
                {
                    pNodeTemp->mColor = kRBTreeColorRed;
                    pNodeChild        = pNodeChildParent;
                    pNodeChildParent  = pNodeChildParent->mpNodeParent;
                }
                else
                {
                    if ((pNodeTemp->mpNodeRight == NULL) || (pNodeTemp->mpNodeRight->mColor == kRBTreeColorBlack))
                    {
                        pNodeTemp->mpNodeLeft->mColor = kRBTreeColorBlack;
                        pNodeTemp->mColor             = kRBTreeColorRed;
                        pNodeRootRef = RBTreeRotateRight(pNodeTemp, pNodeRootRef);
                        pNodeTemp = pNodeChildParent->mpNodeRight;
                    }

                    pNodeTemp->mColor        = pNodeChildParent->mColor;
                    pNodeChildParent->mColor = kRBTreeColorBlack;

                    if (pNodeTemp->mpNodeRight)
                        pNodeTemp->mpNodeRight->mColor = kRBTreeColorBlack;

                    pNodeRootRef = RBTreeRotateLeft(pNodeChildParent, pNodeRootRef);
                    break;
                }
            }
            else
            {
                // The same as above, with mpNodeRight <-> mpNodeLeft.
                rbtree_node_base *pNodeTemp = pNodeChildParent->mpNodeLeft;

                if (pNodeTemp->mColor == kRBTreeColorRed)
                {
                    pNodeTemp->mColor        = kRBTreeColorBlack;
                    pNodeChildParent->mColor = kRBTreeColorRed;

                    pNodeRootRef = RBTreeRotateRight(pNodeChildParent, pNodeRootRef);
                    pNodeTemp = pNodeChildParent->mpNodeLeft;
                }

                if (((pNodeTemp->mpNodeRight == NULL) || (pNodeTemp->mpNodeRight->mColor == kRBTreeColorBlack)) &&
                    ((pNodeTemp->mpNodeLeft  == NULL) || (pNodeTemp->mpNodeLeft->mColor  == kRBTreeColorBlack)))
                {
                    pNodeTemp->mColor = kRBTreeColorRed;
                    pNodeChild        = pNodeChildParent;
                    pNodeChildParent  = pNodeChildParent->mpNodeParent;
                }
                else
                {
                    if ((pNodeTemp->mpNodeLeft == NULL) || (pNodeTemp->mpNodeLeft->mColor == kRBTreeColorBlack))
                    {
                        pNodeTemp->mpNodeRight->mColor = kRBTreeColorBlack;
                        pNodeTemp->mColor              = kRBTreeColorRed;

                        pNodeRootRef = RBTreeRotateLeft(pNodeTemp, pNodeRootRef);
                        pNodeTemp = pNodeChildParent->mpNodeLeft;
                    }

                    pNodeTemp->mColor        = pNodeChildParent->mColor;
                    pNodeChildParent->mColor = kRBTreeColorBlack;

                    if (pNodeTemp->mpNodeLeft)
                        pNodeTemp->mpNodeLeft->mColor = kRBTreeColorBlack;

                    pNodeRootRef = RBTreeRotateRight(pNodeChildParent, pNodeRootRef);
                    break;
                }
            }
        }

        if (pNodeChild)
            pNodeChild->mColor = kRBTreeColorBlack;
    }

} // RBTreeErase

} // namespace plasma_eastl
