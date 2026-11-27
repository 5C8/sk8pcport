// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCIH: the character instance handle, ActionScript's window on a character instance (a movie
/// clip, button, text field or shape on the stage) and the node of the display list tree.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (the layout from
/// the member accesses, the in-class members from the map's inline flags), the Skate 2 PDB
/// (Apt 2.07.01, source\apt\aptvalue\aptcih.h) and the Apt 3.02.02 AptCIH.h. Names of members the
/// newer versions do not have (the prerasterization fields) are reconstructions from their
/// accessors' names. The asserts of the in-class members sit on the lines the binary passes (#line).

#ifndef APTVALUE_APTCIH_H
#define APTVALUE_APTCIH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "_AptValue.h"

struct AptCharacter;
struct AptCXForm;
struct AptDisplayListState;
struct AptMatrix;
struct AptMovieclipInformation;
struct AptRect;
struct AptRenderingContext;
class AptCharacterAnimationInst;
class AptCharacterButtonInst;
class AptCharacterInst;
class AptCharacterMorphInst;
class AptCharacterShapeInst;
class AptCharacterSpriteInst;
class AptCharacterSpriteInstBase;
class AptCharacterStaticTextInst;
class AptCharacterTextInst;
class AptRenderItem;

/// The native methods of movie clips (gotoAndPlay, attachMovie, getBounds ...): AptCIH's
/// objectMemberLookup hands out psMethod_<name>, a function object wrapping sMethod_<name>,
/// created on first use; CleanNativeFunctions releases them.
class AptCIHNativeFunctionHelper
{
public:
    static AptValue *sMethod_gotoAndStop(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_gotoAndStop;
    static AptValue *sMethod_gotoAndPlay(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_gotoAndPlay;
    static AptValue *sMethod_prevFrame(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_prevFrame;
    static AptValue *sMethod_nextFrame(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_nextFrame;
    static AptValue *sMethod_stop(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_stop;
    static AptValue *sMethod_play(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_play;
    static AptValue *sMethod_loadVariables(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_loadVariables;
    static AptValue *sMethod_attachMovie(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_attachMovie;
    static AptValue *sMethod_loadMovie(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_loadMovie;
    static AptValue *sMethod_unloadMovie(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_unloadMovie;
    static AptValue *sMethod_duplicateMovieClip(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_duplicateMovieClip;
    static AptValue *sMethod_removeMovieClip(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_removeMovieClip;
    static AptValue *sMethod_createTextField(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_createTextField;
    static AptValue *sMethod_removeTextField(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_removeTextField;
    static AptValue *sMethod_getDepth(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getDepth;
    static AptValue *sMethod_getBounds(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getBounds;
    static AptValue *sMethod_hitTest(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_hitTest;
    static AptValue *sMethod_createEmptyMovieClip(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_createEmptyMovieClip;
    static AptValue *sMethod_getNewTextFormat(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getNewTextFormat;
    static AptValue *sMethod_getTextFormat(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getTextFormat;
    static AptValue *sMethod_setTextFormat(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_setTextFormat;
    static AptValue *sMethod_getBytesTotal(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getBytesTotal;
    static AptValue *sMethod_getBytesLoaded(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_getBytesLoaded;
    static AptValue *sMethod_swapDepths(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_swapDepths;
    static AptValue *sMethod_setMask(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_setMask;
    static AptValue *sMethod_startDrag(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_startDrag;
    static AptValue *sMethod_localToGlobal(AptValue *pThis, int nParams);
    static AptNativeFunction *psMethod_localToGlobal;
};

// The movie clip natives are members of AptCIHNativeFunctionHelper (Apt 3.02.02 AptCIH.h, the
// APT_USE_CIH_NATIVEFUNC_HELPER variant this library was built with).
#define APT_CIH_NATIVE_MEMBER_FUNCTION(_class_, _name_) NATIVE_MEMBER_FUNCTION(AptCIHNativeFunctionHelper, _name_)
#define APT_CIH_NATIVE_MEMBER_FUNCTION_DISPATCH(_name_) \
    if (!AptCIHNativeFunctionHelper::psMethod_##_name_) { \
    AptCIHNativeFunctionHelper::psMethod_##_name_ = new AptNativeFunction(AptCIHNativeFunctionHelper::sMethod_##_name_); \
    AptCIHNativeFunctionHelper::psMethod_##_name_->setGCRoot(1); \
    _APT_INC(AptCIHNativeFunctionHelper::psMethod_##_name_); \
    } \
    return AptCIHNativeFunctionHelper::psMethod_##_name_;
#define APT_CIH_NATIVE_MEMBER_FUNCTION_DESTROY(_name_) \
    if (AptCIHNativeFunctionHelper::psMethod_##_name_) { _APT_DEC(AptCIHNativeFunctionHelper::psMethod_##_name_); \
    AptCIHNativeFunctionHelper::psMethod_##_name_ = 0; }

/// The names under which the mask relationship is kept in the native hashes (rarely used, so
/// not a member): the masked item stores its mask, the mask its masked item.
#define APTCIH_MASK_HASHNAME            ("#!MASKMASTER!#")
#define APTCIH_MASKEDITEM_HASHNAME      ("#!MASKSLAVE!#")

/// Character instance handle (72 bytes, AptVFT_CharacterInstHandle, garbage collected): the
/// ActionScript object of a placed character (its instance name, the movie clip properties and
/// methods through objectMemberLookup/objectMemberSet), the display list links (previous, next,
/// parent), the character instance holding the render data, and in Apt 2.03 the state of a
/// prerasterized copy of the instance (a texture the game renders it into once, see
/// AptUserFunctions::pfn*PrerasterizedTexture).
class AptCIH : public AptValueGC
{
public:
    /**
      \brief Allocates a character instance handle from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A018A0
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a character instance handle to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A09C30
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// What became of a handle whose character was removed while references to it remain.
    enum AptCIHState
    {
        AptCIHState_Normal = 0,   ///< In use.
        AptCIHState_Zombie = 1,   ///< Kept alive so its file is not unloaded.
        AptCIHState_Deleted = 2,  ///< Would have been a zombie, but the zombie vector was full.
        AptCIHState_Unloaded = 3,
    };

    // 0x83A2FA60
    explicit AptCIH(AptCharacter *pCharacter, AptCIH *_pParent);

    // 0x83A2D350
    void Remove(const bool bDestroyGC);

    // 0x83A2C630
    void ClearCIH(const bool bDestroyGC);

    // 0x83A1E058
    void ForceCleanNativeHash();

    // 0x83A3EF98
    void jumpToFrame(int nTargetFrame);

    // 0x83A3F1A8
    unsigned int tick();

    // 0x83A2B7F8
    bool queueClipEvents(int nEventFlags, AptInput input = gNullInput, int bQueuedClipEvent = true);

    // 0x83A38EB0
    void AssociateInstToClass();

    // 0x83A387C0
    void EnsureStringAllocated(AptCIH *pParent);

    // 0x83A039F0
    void DeallocAssetStringRecursive();

    // 0x839F3AC0
    static unsigned int GeneralisedProcess(AptCIH *pCIH, void *pVoid);

    static unsigned int (*sCIHProcessCb)(AptCIH *pCIH, void *pVoid);
    static unsigned int (*sCIHProcessCb1)(AptCIH *pCIH, void *pVoid);
    static unsigned int (*sCIHProcessCb2)(AptCIH *pCIH, void *pVoid);

    // 0x83A391D0
    static unsigned int ProcessTextInst(AptCIH *pCIH, void *pVoid);

    // 0x83A39290
    static unsigned int ProcessCustomControls(AptCIH *pCIH, void *pVoid);

    // 0x83A18F48
    static unsigned int ProcessMaskMatricies(AptCIH *pCIH, void *pVoid);

    // 0x839F3C48
    static unsigned int ProcessTextInstPrint(AptCIH *pCIH, void *pVoid);

    // 0x839F3CE8
    static unsigned int PrintMovieclipTree(AptCIH *pCIH, void *pVoid);

    /// Lets GeneralisedProcess stop walking the tree early.
    static bool bEarlyReturn;
    /// The tree depth GeneralisedProcess is at (for the printing callbacks).
    static int nTreeDepth;

    // 0x83A2D448
    void ClearDepends();

    // 0x839F3828
    void ResetInitActions();

    // 0x839E80D8
    virtual void SetHasClass(int bHasClass);

    // 0x839E80F8
    virtual bool GetHasClass() const;

    // 0x83A1DF88
    virtual void DestroyGCPointers();

    // 0x839F3970
    virtual void RegisterReferences();

    // 0x839E81B8
    virtual void PreDestroy();

    // 0x839E8240
    virtual AptNativeHash *GetNativeHashVirtual();

    // 0x839E8260
    virtual bool ContainsNativeHashVirtual() const;

    // 0x83A41D10
    virtual AptValue *objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const;

    // 0x83A3C120
    virtual bool objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue);

    // 0x83A03930
    virtual void Release();

    /// \return  The instance name of the handle.
    // 0x839E43D0
    const EAStringC &GetInstanceName() const
    {
        return mMyName;
    }

    /// Sets the instance name of the handle.
    // 0x83A08458
    void SetInstanceName(const EAStringC &newName)
    {
        mMyName = newName;
    }

    /// Marks the handle as changed by ActionScript (which matters when the frame actions of a
    /// gotoAndX are merged).
    // 0x839E43D8
    void SetASChanged(int bASChanged)
    {
        mbASChange = bASChanged ? 1 : 0;
    }

    /// \return  Whether ActionScript changed the handle.
    // 0x839E43F8
    bool GetASChanged() const
    {
        return mbASChange != 0;
    }

    /// \return  Whether the handle's class constructor is running (for super).
    // 0x839E4408
    bool IsInCtor() const
    {
        return mbInCtor;
    }

    // 0x839E4418
    void SetInCtor(unsigned int bInCtor)
    {
        mbInCtor = bInCtor;
    }

    // 0x839E4428
    void SetCIHState(AptCIHState eState)
    {
        mbCIHState = 0x3 & (int)eState;
    }

    // 0x839E4438
    AptCIHState GetCIHState() const
    {
        return static_cast<AptCIHState>(mbCIHState);
    }

    /// Counts one more reference that keeps the handle a zombie.
    // 0x839E4448
    void IncZombieCount()
    {
        // The counter has 16 bits.
#line 306
        APT_ASSERT(mnZombieCounter < 65536);
        mnZombieCounter = mnZombieCounter + 1;
    }

    // 0x83A2A1C8
    void DecZombieCount();

    // 0x839E44C8
    int GetZombieCount()
    {
        return mnZombieCounter;
    }

    // 0x839E79A0
    void SetEventHandler(int nEvent);

    // 0x839E7A38
    void RemoveEventHandler(int nEvent);

    // 0x839F3A60
    int HasEvent(int nEvent);

    // 0x839E8298
    int HasClipEvent(int nEvent);

    // 0x839E8310
    int HasEventMember(int nEvent);

    // 0x839FD0C0
    int HasMouseEvent();

    // 0x83A32020
    int FindAndSetEvents();

    // 0x839E7458
    bool IsSpriteInst() const;

    // 0x839E74D8
    bool IsSpriteInstBase() const;

    // 0x839E7558
    bool IsButtonInst() const;

    // 0x839E75D0
    bool IsShapeInst() const;

    // 0x839E7648
    bool IsDynamicTextInst() const;

    // 0x839E76C0
    bool IsStaticTextInst() const;

    // 0x839E7738
    bool IsMorphInst() const;

    // 0x839E77B0
    bool IsAnimationInst() const;

    // 0x839E7828
    bool IsLevelInst() const;

    // 0x839E7908
    bool IsCustomControlInst() const;

    // 0x839E78A0
    bool IsNone() const;

    // 0x839E73C8
    const AptCharacterInst *GetCharacterInst() const;

    // 0x839E6F48
    const AptCharacterSpriteInst *GetSpriteInst() const;

    // 0x839E6FA8
    const AptCharacterSpriteInstBase *GetSpriteInstBase() const;

    // 0x839E7008
    const AptCharacterTextInst *GetDynamicTextInst() const;

    // 0x839E70A8
    const AptCharacterStaticTextInst *GetStaticTextInst() const;

    // 0x839E7148
    const AptCharacterMorphInst *GetMorphInst() const;

    // 0x839E71E8
    const AptCharacterButtonInst *GetButtonInst() const;

    // 0x839E7288
    const AptCharacterAnimationInst *GetAnimationInst() const;

    // 0x839E7328
    const AptCharacterShapeInst *GetShapeInst() const;

    // 0x839E6F40
    AptCharacterInst *GetCharacterInst();

    // 0x839E6AC0
    AptCharacterSpriteInst *GetSpriteInst();

    // 0x839E6B20
    AptCharacterSpriteInstBase *GetSpriteInstBase();

    // 0x839E6B80
    AptCharacterTextInst *GetDynamicTextInst();

    // 0x839E6C20
    AptCharacterStaticTextInst *GetStaticTextInst();

    // 0x839E6CC0
    AptCharacterMorphInst *GetMorphInst();

    // 0x839E6D60
    AptCharacterButtonInst *GetButtonInst();

    // 0x839E6E00
    AptCharacterAnimationInst *GetAnimationInst();

    // 0x839E6EA0
    AptCharacterShapeInst *GetShapeInst();

    // 0x83A10E08
    AptMatrix *GetPositionMatrixWritable();

    // 0x839FD120
    const AptMatrix *GetPositionMatrixConst() const;

    // 0x83A10E70
    AptCXForm *GetColorMatrixWritable();

    // 0x839FD180
    const AptCXForm *GetColorMatrixConst() const;

    // 0x83A11260
    void SetProceduralProperty(AptProceduralProperty eProperty, float fValue, bool bASFlag = false);

    // 0x83A03E98
    float GetProceduralProperty(AptProceduralProperty eProperty) const;

    // 0x83A03AF8
    void GetBoundingRect(AptRenderingContext *pRenderingContext, const AptMatrix *pCurrentTransform, AptRect *pRect) const;

    // 0x83A03C60
    void GetBoundingRect(AptRect *pRect) const;

    // 0x83A03D58
    void GetGlobalBoundingRect(AptRect *pRect) const;

    // 0x839FD340
    void GetGlobalTranslation(float *pfX, float *pfY) const;

    // 0x839E7980
    AptNativeHash *GetNativeHash() const;

    // 0x83A1E138
    void SetMask(AptCIH *pMask);

    // 0x83A09F88
    AptCIH *GetMask() const;

    // 0x839F3698
    bool IsMask() const;

    // 0x839F3730
    bool HasMask() const;

    // 0x83A18C28
    void SetIsMask(bool bNew, AptMatrix *pMatrix);

    // 0x83A03850
    void SetHasMask(bool bNew, AptRenderItem *pMask);

    // 0x839F3790
    int GetDepth() const;

    // 0x83A038B8
    void SetDepth(unsigned int nDepth);

    // 0x83A2F930
    void SetCharacterInst(AptCharacterInst *pData, bool bMoveDataFromCurrent);

    /// \return  The next item in the display list.
    // 0x839E44D8
    AptCIH *GetDisplayListNext() const
    {
        return mpNext;
    }

    /// \return  The previous item in the display list.
    // 0x839E44E0
    AptCIH *GetDisplayListPrevious() const
    {
        return mpPrev;
    }

    /// Marks the handle as on (or off) the list of removed items; only an unlinked handle can be.
    // 0x839E44E8
    void SetInRemList(bool bInRemList)
    {
#line 401
        APT_ASSERT(mpPrev == NULL && mpNext == NULL);
        mbInRemList = bInRemList;
    }

    // 0x839E4570
    bool GetInRemList() const
    {
        return mbInRemList;
    }

    /// \return  The parent of the handle in the display list tree.
    // 0x839E4580
    AptCIH *GetDisplayListParent() const
    {
        return mpParent;
    }

    // 0x83A2E138
    void ReplaceChild(AptCIH *pNew, AptCIH *pOld);

    // 0x83A2E250
    void ReplaceZombieChild(AptCIH *pNew, AptCIH *pOld);

    // 0x83A3BEC0
    AptCIH *InsertChild(AptCIH *pSourceCIH, AptCharacter *pNew, int nDepth, EAStringC *sInstanceName, AptValue *pInitObject);

    // 0x83A111D8
    void RemoveChild(AptCIH *pToRemove);

    // 0x83A1E0B8
    void SwapChildrenDepths(AptCIH *p0, AptCIH *p1);

    // 0x839E81E0
    AptDisplayListState *GetDisplayListState();

    // 0x83A18BD0
    void SetIsInserted();

    // 0x839E7AD0
    void SetDisplayListNext(AptCIH *pNew);

    // 0x839E7B40
    void SetDisplayListPrevious(AptCIH *pNew);

    // 0x839E7BB0
    void SetDisplayListParent(AptCIH *pNew);

    /// \return  The frame the handle was created on (for merging states in gotoAndX).
    // 0x839E4588
    int GetCreatedOnFrame() const
    {
        return mnCreatedOnFrame;
    }

    // 0x839E4598
    void SetCreatedOnFrame(int newValue)
    {
        mnCreatedOnFrame = newValue;
    }

    // 0x839E8148
    static float GetCosAngle(const AptMatrix *const matrix);

    // 0x839E8108
    static float GetVectorLength(const AptMatrix *const matrix);

    // 0x839E83A0
    int GetParentCount() const;

    // 0x839F3ED0
    int GetDepthOfParentAt(int nLvl) const;

    // 0x839FD448
    bool CheckIfHigher(const AptCIH *pTmp) const;

    // 0x83A041D8
    bool IsVisible() const;

    // 0x839E83C8
    bool IsParent(AptCIH *pParentTmp) const;

    // 0x839F3F88
    bool HasRenderData() const;

    // 0x839E8470
    AptCIH *GetRootAnimation();

    // 0x839F4068
    void GetMovieclipInfo(AptMovieclipInformation *pMCInfo, bool bRecurse = true) const;

    // 0x839E7BB8
    bool GetIsPlaying() const;

    // 0x839F4218
    void SetIsPlaying(bool bFlag);

    // 0x839E8558
    void SetDirtyState(bool bFlag, bool bTraverse);

    // 0x839E7C20
    bool GetDirtyState() const;

    // 0x839F42B8
    void SetGeneralizedProcessDirtyState(bool bFlag);

    // 0x839E7C30
    bool GetGeneralizedProcessDirtyState() const;

    // 0x839E45A8
    void SetSkipEval(bool bSkipEval)
    {
        mbSkipEval = bSkipEval ? 1 : 0;
    }

    // 0x839E45C8
    bool IsSkipEval() const
    {
        return mbSkipEval == 1;
    }

    /// Marks the instance as drawn from its prerasterized texture.
    // 0x839E45D8
    void SetRasterized(bool bRasterized)
    {
        mbRasterized = bRasterized ? 1 : 0;
    }

    /// Marks the prerasterized texture as being rendered again (the renderer finishes it once
    /// the raster ticks pass the threshold).
    // 0x839E45F8
    void SetRasterInvalid(bool bRasterInvalid)
    {
        mbRasterInvalid = bRasterInvalid ? 1 : 0;
    }

    // 0x839E4618
    bool IsRasterized() const
    {
        return mbRasterized;
    }

    // 0x839E4628
    bool IsRasterInvalid() const
    {
        return mbRasterInvalid;
    }

    // 0x839E4638
    void SetRasterThreshold(unsigned short nThreshold)
    {
        mnRasterThreshold = nThreshold;
    }

    // 0x839E4640
    unsigned short GetRasterThreshold() const
    {
        return mnRasterThreshold;
    }

    /// \return  The raster tick count after counting one more render tick.
    // 0x839E4648
    unsigned short IncrementRasterTicks()
    {
        return ++mnRasterTicks;
    }

    // 0x839E4660
    float GetRasterX()
    {
        return mfRasterX;
    }

    // 0x839E4668
    float GetRasterY()
    {
        return mfRasterY;
    }

    // 0x839E4670
    float GetRasterZ()
    {
        return mfRasterZ;
    }

    // 0x839E4678
    unsigned short GetRasterWidth()
    {
        return mnRasterWidth;
    }

    // 0x839E4680
    unsigned short GetRasterHeight()
    {
        return mnRasterHeight;
    }

    /// \return  The game's handle of the prerasterized texture (passed to the pfn*PrerasterizedTexture callbacks).
    // 0x839E4688
    void **GetRaster()
    {
        return &mpRaster;
    }

    // 0x839F3908
    const AptCIH *GetFirstChild() const;

    // 0x839E7C78
    static void CleanNativeFunctions();

    static int sEmptyAssetString;

protected:
    // 0x83A09AF0
    virtual ~AptCIH();

public:
    // 0x83A40A10
    static AptValue *_gotoAndX(AptValue *pThis, int nParams, int bPlay);

private:
    EAStringC mMyName;
    unsigned int mbASChange : 1;        // SetProceduralProperty was called from ActionScript.
    unsigned int mbCIHState : 2;        // AptCIHState.
    unsigned int mbHasClass : 1;        // An ActionScript class is associated (AssociateInstToClass).
    unsigned int mbInCtor : 1;          // The class constructor is running (for super).
    unsigned int mbInRemList : 1;       // On the list of removed items.
    unsigned int mbDirty : 1;           // Needs ticking.
    unsigned int mbSkipEval : 1;
    unsigned int mbRasterized : 1;
    unsigned int mbRasterInvalid : 1;
    unsigned int mbGPDirty : 1;         // Needs the generalised process.
    unsigned int mbChildGPDirty : 1;    // A child needs the generalised process.
    int mnZombieCounter : 16;
    int mnCreatedOnFrame : 14;
    // Two more floats AptCIH's constructor sets to 65535 like the raster position; no Apt 2.03
    // code reads them (names reconstructed).
    float mfRasterReserved0;
    float mfRasterReserved1;
    float mfRasterX;
    float mfRasterY;
    float mfRasterZ;
    unsigned short mnRasterWidth;
    unsigned short mnRasterHeight;
    void *mpRaster;
    unsigned short mnRasterTicks;
    unsigned short mnRasterThreshold;

    // The display list tree.
    AptCIH *mpPrev;
    AptCIH *mpNext;
    AptCIH *mpParent;

    // The character instance: the render and update data of the character.
    AptCharacterInst *mpCharacterInst;

    float *fRot;

    friend struct AptDisplayListState;
};

/// The handle that replaces deleted character instance handles that still have references
/// (gpUndefinedCIH; AptVFT_CIHNone): never counted, never deleted.
class AptCIHNone : public AptCIH
{
public:
    // 0x83A303B0
    AptCIHNone()
        : AptCIH(NULL, NULL)
    {
        // Overwrite the value type.
        mValueBitfield.meValueType = AptVFT_CIHNone;
        setIsDefined(1);
        setRefCount(MAX_REFCOUNT);
    }

    /// Does nothing (the shared object is not reference counted).
    // 0x83A30410
    virtual void AddRef()
    {
    }

    /// Does nothing (the shared object is not reference counted).
    // 0x83A30418
    virtual void Release()
    {
    }

protected:
    // 0x83A30420
    virtual ~AptCIHNone()
    {
    }
};

/// Creates the characters of dynamically created text fields and movie clips
/// (createTextField, createEmptyMovieClip) on first use and frees them at shutdown.
class AptCharacterHelper
{
public:
    // 0x839E8640
    static void Initialize();

    // 0x83A04348
    static void Shutdown();

    // 0x83A309C0
    static AptCharacter *GetAptTextCharacter();

    // 0x83A30A00
    static AptCharacter *GetAptMovieCharacter();

    // 0x83A30720
    static void CreateTextCharacterInst();

    // 0x83A308E0
    static void CreateMovieCharacterInst();

    static AptCharacter *pDynamicText;
    static AptCharacter *pDynamicMovie;
};

#endif // APTVALUE_APTCIH_H
