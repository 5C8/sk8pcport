// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptDisplayListState: a sprite's display list (its child instances in depth order), and the
/// pseudo display list a gotoAndX builds from the place/remove controls before it is merged into it.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (Apt 2.07.01) and the Apt 3.02.02 AptDisplayListState.h. Skate 1 has one pseudo-data type,
/// AptPseudoData_t (later split into AptPseudoData2T and AptPseudoData3T), and the
/// AptPseudoCIH_t destructor still inline (3.02.02 moved it to AptDisplayList.cpp).

#ifndef APT_DISPLAY_APTDISPLAYLISTSTATE_H
#define APT_DISPLAY_APTDISPLAYLISTSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"
#include "DogmaAllocator.h"

class AptCIH;
struct AptCharacter;
struct AptControl;
struct AptEventActionSet;
struct AptMatrix;
struct AptMovieclipInformation;
struct AptUint32CXForm;

/// The children of a sprite (or of the root movie), a list of character instances sorted by depth
/// (4 bytes, from the non-GC pool).
struct AptDisplayListState
{
    /**
      \brief Allocates a display list state from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A01600
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a display list state to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A01610
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptDisplayListState();

    ~AptDisplayListState();

    AptCIH *insert(AptCIH *pPrev, AptCIH *pNewItem);

    AptCIH *insert(int nDepth, AptCharacter *pCharacter, AptCIH *pParent, AptCIH *pPrev, AptCIH *pItemAtDepth);

    AptCIH *insert(int nDepth, AptCharacter *pCharacter, AptCIH *pParent);

    AptCIH *insert(int nDepth, AptCIH *pParent, AptCIH *pItem, AptCIH *pPrev, AptCIH *pItemAtDepth);

    AptCIH *insert(int nDepth, AptCIH *pItem);

    AptCIH *remove(int nDepth);

    void swapDepths(AptCIH *p0, AptCIH *p1);

    AptCIH *removeItem(AptCIH *pItem);

    static AptCIH *remove(AptCIH *pItem);

    AptCIH *ChangeDepth(int nDepth, AptCIH *pItem);

    void findInst(int nDepth, const EAStringC *pName, AptCIH **ppItem);

    int getLength();

    AptCIH *getValue(int nIndex);

    bool HasRenderData() const;

    void GetMovieclipInfo(AptMovieclipInformation *pMCInfo) const;

    void AddToDelayReleaseList(AptCIH *pItem, const bool bDestroyGC);

    void RegisterReferences(const AptValue *pFrom);

    // 0x839E3DE8
    AptCIH *GetFirstItem()
    {
        return pHead;
    }

    // 0x839E3DF0
    const AptCIH *GetFirstItem() const
    {
        return pHead;
    }

protected:
    void findInst(int nDepth, const EAStringC *pName, AptCIH **ppPrev, AptCIH **ppItem);

    AptCIH *pHead;
};

/// What a pseudo display list entry keeps of a PlaceObject2 control: the character and the
/// optional matrix, colour transform, clip actions and ratio (28 bytes, from the non-GC pool).
struct AptPseudoData_t
{
    /**
      \brief Allocates pseudo data from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A01678
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns pseudo data to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A01688
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptPseudoData_t(AptControl *pControl, int nFrame, AptCharacter *pNewCharacter);

    // 0x839E3DF8
    ~AptPseudoData_t()
    {
        pCharacter = NULL;
        matrix = NULL;
        ncxform = NULL;
    }

    AptCharacter *pCharacter;
    AptMatrix *matrix;
    AptUint32CXForm *ncxform;
    AptEventActionSet *pActions;
    float fRatio;
    int eFlags;
    int nFrameCreated : 16;
    int nClipDepth : 16;
};

/// An entry of a pseudo display list: a PlaceObject2 or RemoveObject2 control at a depth, doubly
/// linked (20 bytes, from the non-GC pool). Only PlaceObject2 entries have pseudo data.
typedef struct AptPseudoCIH_t
{
    /**
      \brief Allocates an entry from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A016F0
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns an entry to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A01700
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    AptPseudoCIH_t(AptControl *pNewControl, int nFrame, int nDpth, AptCharacter *pNewCharacter);

    // 0x83A082F8
    ~AptPseudoCIH_t()
    {
        pControl = NULL;
        pNext = NULL;
        pPrev = NULL;
        if (pControlInfo)
        {
            delete pControlInfo;
            pControlInfo = NULL;
        }
    }

    AptControl *pControl;
    AptPseudoData_t *pControlInfo;
    int nDepth;

    // 0x839E3E10
    AptPseudoCIH_t *GetDisplayListNext()
    {
        return pNext;
    }

    // 0x839E3E18
    AptPseudoCIH_t *GetDisplayListPrevious()
    {
        return pPrev;
    }

    // 0x839E3E20
    void SetDisplayListNext(AptPseudoCIH_t *pNewNext)
    {
        pNext = pNewNext;
    }

    // 0x839E3E28
    void SetDisplayListPrevious(AptPseudoCIH_t *pNewPrev)
    {
        pPrev = pNewPrev;
    }

private:
    AptPseudoCIH_t *pNext;
    AptPseudoCIH_t *pPrev;
} AptPseudoCIHT;

/// The display list of a sprite as a gotoAndX rebuilds it from the frame controls; merged into the
/// sprite's real display list afterwards (8 bytes, from the non-GC pool). pHead is an empty
/// sentinel entry.
class AptPseudoDisplayList
{
public:
    /**
      \brief Allocates a pseudo display list from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A017B8
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a pseudo display list to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A017C8
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /**
      \brief Makes an empty list (just the sentinel entry).
      \param pParent  The sprite whose display list this rebuilds.
    */
    // 0x83A08360
    explicit AptPseudoDisplayList(AptCIH *pParent)
    {
        pHead = new AptPseudoCIHT(NULL, 0, 0, NULL);
        pParentCIH = pParent;
    }

    // 0x83A10B18
    ~AptPseudoDisplayList()
    {
        ClearList();
        delete pHead;
    }

    void ClearList();

    void Insert(AptPseudoCIHT *pItem);

    void Insert(AptPseudoCIHT *pNewItem, AptPseudoCIHT *pPrev, AptPseudoCIHT *pOldItem);

    void Remove(AptPseudoCIHT *pItem);

    void FindInst(int nDepth, AptPseudoCIHT **ppPrev, AptPseudoCIHT **ppItem);

    /// \return  The first real entry (the one after the sentinel).
    // 0x839E3E30
    AptPseudoCIHT *GetFirstItem()
    {
        return pHead->GetDisplayListNext();
    }

    // 0x839E3E40
    AptCIH *GetParentSprite()
    {
        return pParentCIH;
    }

private:
    void Insert(AptPseudoCIHT *pPrev, AptPseudoCIHT *pNewItem);

    void Remove(int nDepth);

    AptPseudoCIHT *pHead;
    AptCIH *pParentCIH;
};

#endif // APT_DISPLAY_APTDISPLAYLISTSTATE_H
