// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptRenderTreeManager: the double-buffered render tree of one Apt target. The simulation
/// creates and updates AptRenderItem revisions for its tick; the render thread walks the
/// revisions valid for the tick it draws.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01 aptbcrendertree.h) and the Apt 3.02.02 AptBCRenderTree.h. In this version the
/// class is AptRenderTreeManager and its source AptRenderTree.cpp (the binary's __FILE__ strings),
/// so the header is named AptRenderTree.h (UNPROVEN: no assert of the header itself names it).
/// It also differs from the later versions in a raster CIH (SetRasterCIH), the invisible-item
/// traversal (Render_Get*Invisible), and GetRootForTick.

#ifndef APT_APTRENDERTREE_H
#define APT_APTRENDERTREE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptRenderItem.h"
#include "DogmaAllocator.h"

class AptCIH;
struct AptCharacter;

/// The render tree manager of one AptTarget (8 bytes, from the non-GC pool): the list of root
/// items, one per tick the root changed on, and the CIH of the raster (render-to-texture) item.
class AptRenderTreeManager
{
public:
    // 0x83A034E8
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    // 0x83A034F8
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    // 0x839E6AA8
    AptRenderTreeManager() :
        mpRootListHead(NULL),
        mpRasterCIH(NULL)
    {
    }

    AptRenderItem *Update_CreateItem(AptCIH *pItemOwner, AptCharacter *pCharacter, int nCurrentUpdateTick);

    // These use the CIH's next and previous links, so the CIH must be set up before they are
    // called. A writable item at this tick is updated in place; otherwise a new revision is made.
    void Update_ItemInserted(AptCIH *pItemOwner, int nCurrentUpdateTick);
    void Update_ItemMoved(AptCIH *pItemOwner, int nCurrentUpdateTick);
    void Update_ItemRemoved(AptRenderItem *pItem, int nCurrentUpdateTick);
    void Update_ItemNextSiblingChanged(AptCIH *pItemOwner, int nCurrentUpdateTick);
    void Update_ItemFirstChildChanged(AptCIH *pItemOwner, int nCurrentUpdateTick);
    void Update_ItemSetMaskState(AptCIH *pItemOwner, int nCurrentUpdateTick, bool bIsMask);

    void Update_CloneItem(const AptCIH *pCIH, AptCIH *pNeedsCIHRenderState, int nCurrentUpdateTick);
    void Update_SetRootItem(AptCIH *pRoot, int nCurrentUpdateTick);
    AptRenderItem *Update_GetTickItemWritable(const AptRenderItem *pItem, int nCurrentUpdateTick);

    // Render traversal: the revision of the root, child, sibling or mask valid at the tick.
    AptRenderItem *Render_GetRoot(int nCurrentRenderTick) const;
    AptRenderItem *Render_GetChild(const AptRenderItem *pCurrent, int nCurrentRenderTick) const;
    AptRenderItem *Render_GetChildInvisible(const AptRenderItem *pCurrent, int nCurrentRenderTick) const;
    AptRenderItem *Render_GetSibling(const AptRenderItem *pCurrent, int nCurrentRenderTick) const;
    AptRenderItem *Render_GetSiblingInvisible(const AptRenderItem *pCurrent, int nCurrentRenderTick) const;
    AptRenderItem *Render_GetMask(const AptRenderItem *pCurrent, int nCurrentRenderTick) const;
    AptRenderItem *Render_GetMaskInvisible(const AptRenderItem *pCurrent, int nCurrentRenderTick) const;

    void Render_Shutdown();

    // 0x839E6AB8
    void SetRasterCIH(AptCIH *pRasterCIH)
    {
        mpRasterCIH = pRasterCIH;
    }

protected:
    /// One entry of the root list (8 bytes, from the non-GC pool): a root item and the next,
    /// newer root. When the root changes a new entry is appended; once the render tick reaches
    /// it, the older entries are dropped (GetRootForTick).
    typedef struct _AptRenderItemRootList
    {
        // 0x83A03560
        static void *operator new(unsigned int size)
        {
            return gpNonGCPoolManager->SizeVerifyAllocate(size);
        }

        // 0x83A03570
        static void operator delete(void *p, unsigned int size)
        {
            gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
        }

        AptRenderItem *mpRoot;

        /**
          \brief Releases every root of the list, from this entry on, and frees the entries.
        */
        // 0x83A035D8
        void Shutdown()
        {
            struct _AptRenderItemRootList *pCurrent = this;
            struct _AptRenderItemRootList *pNext = this->mpNextRoot;

            while (pCurrent != NULL)
            {
                pNext = pCurrent->mpNextRoot;
                APT_RI_DEC(pCurrent->mpRoot, pCurrent, "RootItem");
                delete pCurrent;
                pCurrent = pNext;
            }
        }

        /**
          \brief Drops the entries the render thread no longer needs: while the next root is
          renderable at \a nCurrentRenderTick, this one is released and freed.
          \param nCurrentRenderTick  The tick being rendered.
          \return                    The entry whose root is valid for the tick (the new head).
        */
        // 0x83A03668
        struct _AptRenderItemRootList *GetRootForTick(int nCurrentRenderTick)
        {
            struct _AptRenderItemRootList *pCurrent = this;
            struct _AptRenderItemRootList *pNext = this->mpNextRoot;

            while (pNext != NULL)
            {
                if (!pNext->mpRoot->IsRenderableForThisTick(nCurrentRenderTick))
                {
                    break;
                }

                APT_RI_DEC(pCurrent->mpRoot, pCurrent, "RootItem");
                delete pCurrent;
                pCurrent = pNext;
                pNext = pCurrent->mpNextRoot;
            }
            return pCurrent;
        }

        /**
          \brief Appends a new root to the end of the list (unless it is already the root of
          this entry).
          \param pNewRoot  The new root item.
        */
        // 0x83A03768
        void InsertNewRoot(AptRenderItem *pNewRoot)
        {
            if (mpRoot != pNewRoot)
            {
                struct _AptRenderItemRootList *pCurrent = this;
                struct _AptRenderItemRootList *pNext = this->mpNextRoot;

                // Find the end of the list.
                while (pNext != NULL)
                {
                    pCurrent = pNext;
                    pNext = pCurrent->mpNextRoot;
                }

                pNext = new _AptRenderItemRootList();

                APT_RI_INC(pNewRoot, pNext, "RootItem");

                pNext->mpRoot = pNewRoot;
                pNext->mpNextRoot = NULL;

                pCurrent->mpNextRoot = pNext;
            }
        }

        /**
          \brief Starts a root list with one entry.
          \param pNewRoot  The root item.
          \return          The new list.
        */
        // 0x83A037F0
        static struct _AptRenderItemRootList *StartTree(AptRenderItem *pNewRoot)
        {
            struct _AptRenderItemRootList *pNew = new _AptRenderItemRootList();

            APT_RI_INC(pNewRoot, pNew, "RootItem");

            pNew->mpRoot = pNewRoot;
            pNew->mpNextRoot = NULL;
            return pNew;
        }

    private:
        struct _AptRenderItemRootList *mpNextRoot;
    } AptRenderItemRootList;

    // Mutable: the render thread advances the head to a later root without changing the tree.
    mutable AptRenderItemRootList *mpRootListHead;
    AptCIH *mpRasterCIH;
};

#endif // APT_APTRENDERTREE_H
