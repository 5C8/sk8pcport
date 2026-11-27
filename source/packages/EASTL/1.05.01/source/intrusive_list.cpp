// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The out-of-line members of intrusive_list_base: reverse and validate.

#include "EASTL/intrusive_list.h"

namespace eastl {

/**
  \brief Reverses the list in place, so that front and back are swapped: every node's next and
         previous links (the anchor's included) are exchanged. O(n).
*/
// 0x8371C9E8
void intrusive_list_base::reverse()
{
    intrusive_list_node *pNode = &mAnchor;

    do
    {
        intrusive_list_node *const pTemp = pNode->mpNext;
        pNode->mpNext = pNode->mpPrev;
        pNode->mpPrev = pTemp;
        pNode         = pNode->mpPrev;
    }
    while (pNode != &mAnchor);
}


/**
  \brief Scans the list for linkage inconsistencies, such as loops or branching. O(n) time, O(1)
         space.
  \return  true if the list is consistent, false if an error was detected.
*/
// 0x8371CA10
bool intrusive_list_base::validate() const
{
    const intrusive_list_node *p = &mAnchor;
    const intrusive_list_node *q = p;

    // Two tests:
    //
    // 1) Prev and next pointers are symmetric. Checking (p->mpNext->mpPrev == p) for each node is
    //    enough to verify all links.
    //
    // 2) Loop check. q moves at half the rate of p; (p == q) only at the start (not checked) or if
    //    there is a loop somewhere in the list.

    do
    {
        // Validate the node (even phase).
        if (p->mpNext->mpPrev != p)
            return false; // Broken linkage.

        // Bump only the fast pointer.
        p = p->mpNext;
        if (p == &mAnchor)
            break;

        if (p == q)
            return false; // Loop.

        // Validate the node (odd phase).
        if (p->mpNext->mpPrev != p)
            return false; // Broken linkage.

        // Bump both pointers.
        p = p->mpNext;
        q = q->mpNext;

        if (p == q)
            return false; // Loop.
    }
    while (p != &mAnchor);

    return true;
}

} // namespace eastl
