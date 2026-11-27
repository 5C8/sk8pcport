// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptDisplayList: the display list of a sprite or movie: placing, removing, ticking and
/// rendering its child instances (the state itself is an AptDisplayListState).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary's symbols, the
/// Skate 2 PDB (Apt 2.07.01) and the Apt 3.02.02 AptDisplayList.h (default arguments from there;
/// Skate 1 has no PlaceObject3, blend modes or filters, and getState is still out of line).

#ifndef APT_DISPLAY_APTDISPLAYLIST_H
#define APT_DISPLAY_APTDISPLAYLIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "apt.h"
#include "Display/AptDisplayListState.h"

struct AptRenderingContext;
struct AptControlPlaceObject2;
struct AptControlRemoveObject2;
struct AptCharacter;
struct AptCXForm;
struct AptEventActionSet;
struct AptRect;

class AptValue;
class AptNativeHash;
class AptCIH;

/// The display list of a sprite (4 bytes): a pointer to its state, which the gotoAndX merge can swap.
struct AptDisplayList
{
    static const int BASE_MOVIE_DEPTH = 16384;

public:
    AptDisplayList();

    ~AptDisplayList();

    void render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth,
                AptAnimLevelE eAnimLevels = AptAnimLevel_ALL, bool bUseDepthCompare = false);

    void DeallocAssetStringRecursive();

    void GetBoundingRect(AptRenderingContext *pRenderingContext, const AptMatrix *pCurrentTransform, AptRect *pRect) const;

    AptCIH *placeObject(AptCIH *pItem,
                        int nTargetDepth,
                        AptCharacter *pCharacter,
                        const EAStringC *szName,
                        AptCIH *pParent = NULL,
                        int bForceNewInstance = 0,
                        int nClipDepth = -1,
                        AptCXForm *pCXForm = NULL,
                        AptMatrix *pMatrix = NULL,
                        AptEventActionSet *pActions = NULL,
                        float fRatio = 0.f,
                        AptValue *pInitObject = NULL);

    AptCIH *placeObjectNCXForm(AptCIH *pItem,
                               int nTargetDepth,
                               AptCharacter *pCharacter,
                               const EAStringC *szName,
                               AptCIH *pParent = NULL,
                               int bForceNewInstance = 0,
                               int nClipDepth = -1,
                               AptUint32CXForm *pnCXForm = NULL,
                               AptMatrix *pMatrix = NULL,
                               AptEventActionSet *pActions = NULL,
                               float fRatio = 0.f);

    AptCIH *placeObject(AptControlPlaceObject2 *pPlaceObject2, AptCIH *pParent);

    AptCIH *placeObject(AptPseudoCIHT *pNewItem, AptCIH *pParentSprite);

    void removeObject(AptCIH *pItem);

    void removeObject(int nRemovalDepth);

    void removeObject(AptControlRemoveObject2 *pRemoveObject2);

    void removeClonedObject(AptCIH *pCIH);

    void clear(bool bClean = false);

    unsigned int tick(AptAnimLevelE eAnimLevels = AptAnimLevel_ALL, bool bUseDepthCompare = false);

    void PreDestroy();

    static unsigned int GeneralisedProcess(AptDisplayList *pDL, void *pVoid, AptAnimLevelE eAnimLevels = AptAnimLevel_ALL,
                                           bool bUseDepthCompare = false);

    AptDisplayListState *getState() const;

    void useState(AptDisplayListState *pNewState);

    void mergeState(AptPseudoDisplayList *pNewState, AptNativeHash *pOrigObject, bool bJumpAhead);

    void validate(AptCIH *pParent);

    AptDisplayListState *pState;

    static void _addToSetCaches(AptCIH *pItem, int bQueueClipEvents = 1);

private:
    void instantiateCharacter(int nTargetDepth,
                              AptCharacter *pCharacter,
                              const EAStringC *pName,
                              AptCIH *pParent,
                              int bForceNewInstance,
                              int nClipDepth,
                              AptCIH **pItem,
                              int *pbNeedNewInst);

    AptCIH *AddToDisplayList(AptNativeHash *pHash, AptPseudoCIHT *pNewControl, AptCIH *pParentCIH);

    void RemoveFromDisplayList(AptNativeHash *pHash, AptCIH *pTmp);

    void ReplaceDisplyListItem(AptNativeHash *pHash, AptCIH *pOriginalItem, AptPseudoCIHT *pNewItem, AptCIH *pParent);
};

#endif // APT_DISPLAY_APTDISPLAYLIST_H
