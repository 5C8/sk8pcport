// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The library's master header: what every Apt source includes (the public headers, the value
/// types, the action interpreter), the undefined and extern values, and the library's globals.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the linker map
/// (the globals and their types), the Skate 2 PDB (Apt 2.07.01, source\apt\_apt.h) and the
/// Apt 3.02.02 _Apt.h. It holds what the rebuilt sources need so far.

#ifndef APT__APT_H
#define APT__APT_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>

#include "apt.h"
#include "aptdefine.h"
#include "_AptValue.h"
#include "_aptactions.h"
#include "aptextobject.h"
#include "AptStd/aptmatrix.h"
#include "aptsharedptr.h"  // AptSharedPtr<AptFile> by value in AptImport

class AptGlobal;
class AptTarget;
struct AptRenderingContext;

/// The undefined value (8 bytes, AptVFT_None): one shared instance, gpUndefinedValue, never
/// deleted (reference count pinned at MAX_REFCOUNT; AddRef and Release do nothing).
class AptNone : public AptValueNoGC
{
public:
    /**
      \brief Allocates the value from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A025A0
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns the value to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A026B8
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes the undefined value: not defined, with a reference count that never drops to zero.
    // 0x83A025B0
    AptNone()
        : AptValueNoGC(AptVFT_None)
    {
        setIsDefined(0);
        setRefCount(MAX_REFCOUNT);
    }

    /// Does nothing: the value is shared and never deleted.
    // 0x83A02660
    virtual void AddRef()
    {
    }

    /// Does nothing: the value is shared and never deleted.
    // 0x83A02668
    virtual void Release()
    {
    }

protected:
    // 0x83A02670
    virtual ~AptNone()
    {
    }
};

/// The extern value (8 bytes, AptVFT_Extern): one shared instance, gpExternValue, never deleted
/// (a GC root with its reference count pinned); setting a member on it passes the name and the
/// value as text to the game's pfnSetExternVariable.
class AptExtern : public AptValueNoGC
{
public:
    /**
      \brief Allocates the value from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A027B8
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns the value to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A028C8
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes the extern value: a GC root whose reference count never drops to zero.
    // 0x83A027C8
    AptExtern()
        : AptValueNoGC(AptVFT_Extern)
    {
        setGCRoot(1);
        setRefCount(MAX_REFCOUNT);
    }

    virtual bool objectMemberSet(AptValue *const, const EAStringC *const, AptValue *const);

    /// Does nothing: the value is shared and never deleted.
    // 0x83A02870
    virtual void AddRef()
    {
    }

    /// Does nothing: the value is shared and never deleted.
    // 0x83A02878
    virtual void Release()
    {
    }

    // 0x83A02880
    virtual ~AptExtern()
    {
    }
};

extern AptRenderingContext *gpRenderingContext;
/// The extern value (see AptExtern).
extern AptExtern *gpExternValue;
extern AptNativeHash *gpObjRegistrationHash;
extern AptNativeFunction *gpObjRegistrationFunc;
extern AptGlobal *gpGlobalGlobalObject;
extern AptTarget *gpDefualtTarget;
extern AptTarget *gpCurrentTargetSim;
extern AptTarget *gpCurrentTargetRender;

struct AptCharacter;

// The movie data (frames, their controls, static text records, button records): direct memory
// images written by swfc, offsets until AptMovie::resolve / AptCharacterAnimation::Fixup turn them
// into pointers. Layouts as the Skate 2 PDB and Apt 3.02.02 _Apt.h, offsets checked against
// AptMovie::resolve and the AptAnimation.cpp functions. This version has no PlaceObject3 control
// (AptMovie::resolve and ExecuteInitActions handle DoAction, FrameLabel, PlaceObject2 and
// DoInitAction only), so AptControl is 64 bytes, and no filters.

/// The flags of a PlaceObject2 control: which of its fields are present.
enum AptPlaceObjectFlags
{
    AptPlaceObjectFlag_None          = 0x00,
    AptPlaceObjectFlag_Move          = 0x01, // this place moves an existing object
    AptPlaceObjectFlag_Character     = 0x02, // there is a character tag (if no tag, must be a move)
    AptPlaceObjectFlag_Matrix        = 0x04, // there is a matrix (matrix)
    AptPlaceObjectFlag_CXForm        = 0x08, // there is a color transform (cxform with alpha)
    AptPlaceObjectFlag_Ratio         = 0x10, // there is a blend ratio (word)
    AptPlaceObjectFlag_Name          = 0x20, // there is an object name (string)
    AptPlaceObjectFlag_DefineClip    = 0x40, // this shape should open or close a clipping bracket (character != 0 to open, character == 0 to close)
    AptPlaceObjectFlag_Actions       = 0x80, // has actions associated with it
};

/// The kind of a frame control; these values match what is output by swfc.
enum AptControlType
{
    AptControlType_DoAction = 1,
    AptControlType_FrameLabel = 2,
    AptControlType_PlaceObject2 = 3,
    AptControlType_RemoveObject2 = 4,
    AptControlType_BackgroundColour = 5,
    AptControlType_StartSound = 6,
    AptControlType_StartSoundStream = 7,
    AptControlType_DoInitAction = 8,
};

/// A frame's actions.
struct AptControlDoAction
{
    AptActionBlock actions;
};

/// The #initclip actions of a sprite; nSpriteID is negated once they have run.
struct AptControlDoInitAction
{
    int nSpriteID;
    AptActionBlock actions;
};

/// A frame label.
struct AptControlFrameLabel
{
    char *szLabel;
};

/// A colour transform as floats (multiply, then add, per channel).
struct AptFloatArrayCXForm
{
    float scale[4];
    float translate[4];
};

/// A colour transform packed into two words (one byte per channel).
struct AptUint32CXForm
{
    unsigned int nScale;
    unsigned int nBias;
};

/// Places or moves an object on the display list (60 bytes).
struct AptControlPlaceObject2
{
    AptPlaceObjectFlags eFlags;     // could be char
    int nDepth;                     // could be short
    int nCharacterID;               // could be short
    AptMatrix matrix;
    AptUint32CXForm ncxform;
    float fRatio;                   // for morphs, could be short
    char *szName;                   // ptr
    int nClipDepth;                 // could be short
    AptEventActionSet *pActions;    // ptr
};

/// Removes the object at a depth.
struct AptControlRemoveObject2
{
    int nDepth;
};

/// Sets the background colour.
struct AptControlBackgroundColour
{
    unsigned int nColour;
};

/// Starts a sound (no members: Apt was built without APT_USE_SOUND_OBJECT).
struct AptControlSound
{
#if defined(APT_USE_SOUND_OBJECT)
    int nID;
#endif
};

/// One control of a frame: its kind and the data of that kind.
struct AptControl
{
    AptControlType eType;
    union
    {
        AptControlDoAction action;
        AptControlDoInitAction initAction;
        AptControlFrameLabel frameLabel;
        AptControlPlaceObject2 placeObject2;
        AptControlRemoveObject2 removeObject2;
        AptControlBackgroundColour backgroundColour;
#if defined(APT_USE_SOUND_OBJECT)
        AptControlSound startSound;
        AptControlSound startSoundStream;
#endif
    };
};

/// One frame of a movie: its controls, run in order.
struct AptFrame
{
    int nControls;
    AptControl **apControls;
};

/// The states a button record is shown in (Apt 3.02.02 values).
enum AptCharacterButtonRecordState
{
    AptCharacterButtonRecordState_None = 0,
    AptCharacterButtonRecordState_Up = 1,
    AptCharacterButtonRecordState_Over = 2,
    AptCharacterButtonRecordState_Down = 4,
    AptCharacterButtonRecordState_HitTest = 8,
};

/// A character of a button and the states it is shown in (no members: Apt was built without
/// APT_USE_BUTTONS).
struct AptCharacterButtonRecord
{
#if defined APT_USE_BUTTONS
    AptCharacterButtonRecordState eStates;
    AptCharacter *pCharacter;
    int nLayer;
    AptMatrix matrix;
    AptFloatArrayCXForm cxform;
#endif
};

/// The sounds of a button's state transitions (no members: Apt was built without APT_USE_BUTTONS).
struct AptCharacterButtonSound
{
#if defined APT_USE_BUTTONS
    AptCharacter *pOverUpToIdle;
    AptCharacter *pIdleToOverUp;
    AptCharacter *pOverUpToOverDown;
    AptCharacter *pOverDownToOverUp;
#endif
};

/// One glyph of a static text: its index in the font and the advance to the next glyph.
struct AptCharacterGlyphEntry
{
    short nIndex;
    short nAdvance;
};

/// One run of a static text in one font (56 bytes): colour, position, scale and glyphs.
struct AptCharacterStaticTextRecords
{
    int nFontID;
    AptFloatArrayCXForm cxform;
    float fXOffset;
    float fYOffset;
    float fScale;
    int nGlyphs;
    AptCharacterGlyphEntry *aGlyphs;
};

/// An import of an animation (16 bytes, in the movie data): the file and the name of the symbol
/// it comes from, the character id it takes, and the file once loaded. Layout as the Skate 2 PDB
/// and Apt 3.02.02 _Apt.h (AptCharacterAnimation::IsImport, AptLoader::AllImportsAvailable).
struct AptImport
{
    char *szFile;
    char *szName;
    int nID;
    AptSharedPtr<AptFile> file;
};

/// An export of an animation (8 bytes): the symbol name and its character id (AptFile::FindExport).
struct AptExport
{
    char *szName;
    int nID;
};

/// The state of saved-input playback (20 bytes; the debug input recorder): the loaded records,
/// the next record to play, the size of the record data, the animations loaded since playback
/// started, and the playback tick. Layout as the Skate 2 PDB and Apt 3.02.02 _Apt.h.
struct SavedInputPlayback
{
    unsigned char *pSavedInputs;
    unsigned char *pCurSavedInput;
    int nInputFileSize;
    int nLoadedAnims;
    unsigned int nCurTick;
};

/// The saved-input playback state (Apt.cpp).
extern SavedInputPlayback gSIPlayback;

namespace EA { namespace Thread { class Mutex; struct MutexParameters; } }
/// Apt.cpp: the parameters of the library's mutexes, and the queue of textures the render thread
/// frees (gnCurrFreeTexture of gnMaxFreeTextureArrSize entries, under gAptFreeTextureMutex).
extern EA::Thread::MutexParameters mutexParms;
extern EA::Thread::Mutex gAptFreeTextureMutex;
extern void **gpFreeTextureArray;
extern unsigned int gnMaxFreeTextureArrSize;
extern unsigned int gnCurrFreeTexture;

/// Apt.cpp: ticks run since initialization, and whether saved inputs are being recorded.
extern unsigned int gnCurTick;
extern int gbSavedInputsEnabled;
/// Apt.cpp: the scratch string PushStringGetVar puts its name in (AptActionInterpreter.cpp).
extern EAStringC gstrTempString;

// AptDebuggerPrint message levels of this version (Apt 3.02.02 numbers them differently).
enum
{
    kAptDebugMsgDefaultLvl = 0,  ///< notices
    kAptDebugMsgWarningLvl = 3,  ///< warnings (zombie removal)
    kAptDebugMsgDebugLvl = 4     ///< debug reports (zombie vector, missing exports, load targets)
};

/**
  \brief Turns an offset in loaded movie data into a pointer (NULL stays NULL).
  \param ptr    The offset from \a pBase, typed as the pointer it becomes.
  \param pBase  The start of the movie data.
  \return       The pointer.
*/
template <class T>
static inline T *AptResolve(T *ptr, void *pBase)
{
    if (ptr != 0)
    {
        return (T *)((uintptr_t)ptr + (uintptr_t)pBase);
    }
    return ptr;
}

/**
  \brief Turns a pointer into loaded movie data back into its offset (NULL stays NULL).
  \param ptr    The pointer.
  \param pBase  The start of the movie data.
  \return       The offset, typed as the pointer.
*/
template <class T>
static inline T *AptUnResolve(T *ptr, void *pBase)
{
    if (ptr != 0)
    {
        return (T *)((uintptr_t)ptr - (uintptr_t)pBase);
    }
    return ptr;
}

// Resolve / unresolve a pointer member of movie data against the local pBase (Apt 3.02.02 _Apt.h).
#define APT_RESOLVE(_)      { _ = AptResolve(_, pBase); }
#define APT_UNRESOLVE(_)    { _ = AptUnResolve(_, pBase); }

// strip50: library-internal functions of Apt.cpp (signatures from the map's mangled names).
void AptDebuggerPrint(int nMsgLvl, const char *szFormat, ...);
void CleanAllNativeFunctions();
bool _AptValidate();
float Apt_atoff(const char *s);
void AptSetSwfVersion(int nVersion);
void SetTLSTarget(AptTarget *pTarget);
const char *AptGetTypeOfAptValue(const AptValue *pValue);
void AptRegisterGlobalReferences();
unsigned int AptGetSizeOfAptValue(const AptValue *pValue);

/// The current simulation / render target (Apt.inl, included by Apt.cpp).
AptTarget *GetTargetSim();
AptTarget *GetTargetRender();

/// The target of the calling thread (gTLSCurrentTarget; AptTarget.cpp).
AptTarget *GetTarget();

class AptRenderItem;
struct AptRenderingContext;
/// Draws a render item tree for a render tick (AptDecoupledRender.cpp).
void AptDecoupleTreeTraversal(AptRenderItem *pItem, int nCurrentRenderTick, AptRenderingContext *pContext,
                              AptMaskRenderOperation eMaskOp, int nMaskDepth, AptAnimLevelE eAnimLevels, bool bRoot);

/// Mask and clipper traversals of the render item tree (AptBCRender.cpp).
void AptDecoupleMaskedTreeTraversal(const AptRenderItem *pCur, int nCurrRenderTick, AptRenderingContext *pRenderingContext,
                                    AptMaskRenderOperation eMaskOperation, int nMaskDepth, AptAnimLevelE eAnimLevels, bool bUseDepthCompare);
void AptDecoupleTreeTraversalClipper(const AptRenderItem *pRenderItemBegin, int nCurrRenderTick, AptRenderingContext *pRenderingContext,
                                     AptMaskRenderOperation eMaskOperation, int nMaskDepth, AptAnimLevelE eAnimLevels, bool bUseDepthCompare,
                                     const AptRenderItem *pRenderItemEnd);
AptRenderItem *AptDecoupleClippedTreeTraversal(AptRenderItem *pCur, int nCurrRenderTick, AptRenderingContext *pRenderingContext,
                                               AptMaskRenderOperation eMaskOperation, int nMaskDepth, AptAnimLevelE eAnimLevels, bool bUseDepthCompare);

/// Pushes a render item's vertex matrix and colour transform (or its clip transform, with
/// APT_OPT_SPRTREE) onto the rendering context (AptRenderItem.cpp).
void PushMatrices(AptRenderingContext *pRenderingContext, const AptRenderItem *pItem);

/// Push a render item's (or a matrix and colour transform's) clip transform onto the AptMath clip
/// stack, combined with the top one; the absolute one pushes a mask's own matrix (AptDisplayList.cpp;
/// free functions in this version, AptDisplayList statics in Apt 3.02.02).
void _drawCharacterInstOpti(const AptRenderItem *pRI);
void _drawCharacterInstOpti(const AptMatrix *pCurrMatrix, const AptCXForm *pCurrCXForm);
void _drawCharacterInstAbsoluteOpti(const AptRenderItem *pRI);

/// The render thread's current tick (Apt.cpp).
extern int gnCurrRenderTick;

/// The counts of the loaded movies' instances by kind (Apt.cpp; AptGetMovieclipInformation).
extern AptMovieclipInformation gAptMovieclipInformation;

/// Whether zombie animations print their external references (AptInitParmsT::bPrintZombieDump; Apt.cpp).
extern bool bPrintZombieReferences;

/// The parameters Apt was initialized with (Apt.cpp).
extern AptInitParmsT gAptInitParms;

/// Whether a movie's background colour was set (once per loaded animation; Apt.cpp).
extern bool gbBackgroundColorSet;

class AptCIH;

/// \return  The animation (root movie clip) loaded at the level, or NULL (Apt.cpp).
AptCIH *_AptGetAnimationAtLevel(int);

/// \return  The Flash version of the movie data (6 or 7; Apt.cpp).
int AptGetSwfVersion();

/// \return  The next pseudo-random number (AptRand.cpp).
unsigned int AptRand();

/// Seeds AptRand (AptRand.cpp).
void AptSeedRand(unsigned int nSeed);

/// \return  The id of the thread Apt's simulation runs on (set by AptSetSimulationThreadID).
void *AptGetSimulationThreadID();

/// \return  The id of the thread Apt renders on (set by AptSetRenderThreadID).
void *AptGetRenderThreadID();

#include "string/StringPool.h"

/// A clip event: its AptEventActionFlag and the name of its handler (Skate 2 PDB, 8 bytes).
struct ClipEventType
{
    int nFlag;
    StringCode eName;
};

/// The clip events of movie clips (AptCIH.cpp).
extern ClipEventType _aClipEvents[];

/// The change flags of a dynamic text field's render state (what the auxiliary library must
/// re-create; Apt 3.02.02 Apt.h TextFieldChangeE values, unnamed here: no 2.03 type is known).
enum
{
    APT_TEXTFIELD_NONE          = 0x00001,  // no change
    APT_TEXTFIELD_FUPDATE       = 0x00002,  // force update
    APT_TEXTFIELD_DIRTY         = 0x00004,  // dirty
    APT_TEXTFIELD_AUTOSIZE      = 0x00008,  // autoSize set
    APT_TEXTFIELD_ASCHANGE      = 0x00010,  // autoSize changed
    APT_TEXTFIELD_BACKGROUND    = 0x00020,  // background flag set
    APT_TEXTFIELD_BGCOLOR       = 0x00040,  // background colour changed
    APT_TEXTFIELD_BORDER        = 0x00080,  // border flag set
    APT_TEXTFIELD_BORDERCOLOR   = 0x00100,  // border colour changed
    APT_TEXTFIELD_TEXTCHANGE    = 0x00200,  // text changed
    APT_TEXTFIELD_TEXTCOLOR     = 0x00400,  // text colour changed
    APT_TEXTFIELD_TEXTWIDTH     = 0x00800,  // _textWidth changed
    APT_TEXTFIELD_WORDWRAP      = 0x01000,  // wordWrap set
    APT_TEXTFIELD_HEIGHT        = 0x02000,  // _height changed
    APT_TEXTFIELD_WIDTH         = 0x04000,  // _width changed
    APT_TEXTFIELD_FONTCHANGE    = 0x08000,  // font name changed
    APT_TEXTFIELD_FONTSIZE      = 0x10000,  // font size changed
    APT_TEXTFIELD_ALIGNCHANGE   = 0x20000,  // alignment changed
    APT_TEXTFIELD_ALL           = 0xfffff   // everything changed
};

/// The font style flags of a text format (Apt 3.02.02 Apt.h AptFontStyle values, unnamed here).
enum
{
    AptFontStyle_Normal         = 0x00000000,
    AptFontStyle_Bold           = 0x00000001,
    AptFontStyle_Italic         = 0x00000010,
    AptFontStyle_Underline      = 0x00000100,
    AptFontStyle_StrikeThrough  = 0x00001000,
    AptFontStyle_isBoldSet      = 0x00010000,
    AptFontStyle_isItalicSet    = 0x00100000,
    AptFontStyle_isUnderlineSet = 0x01000000,
    AptFontStyle_None           = 0x00000002
};

// Reference counting inside the runtime (Apt 3.02.02 AptDefine.h, without the debug messages).
#define _APT_INC(_)     (_)->AddRef();
#define _APT_DEC(_)     (_)->Release();

// The native methods of a class: sMethod_<name> and the function object psMethod_<name> that
// objectMemberLookup hands out, created on first use (a GC root) and released at shutdown
// (Apt 3.02.02 AptDefine.h / _AptInternalDefines.h).
#define NATIVE_MEMBER_FUNCTION(_class_, _name_) \
    AptNativeFunction *_class_::psMethod_##_name_ = 0; \
    AptValue *_class_::sMethod_##_name_(AptValue *pThis, int nParams)

#define NATIVE_MEMBER_FUNCTION_DISPATCH(_name_) \
    if (!psMethod_##_name_) { \
    psMethod_##_name_ = new AptNativeFunction(sMethod_##_name_); \
    psMethod_##_name_->setGCRoot(1); \
    _APT_INC(psMethod_##_name_); \
    } \
    return psMethod_##_name_;

#define NATIVE_MEMBER_FUNCTION_DESTROY(_name_) \
    if (psMethod_##_name_) { _APT_DEC(psMethod_##_name_); \
    psMethod_##_name_ = 0; }

/// Number of elements of an array, as an int (Apt 3.02.02 _AptInternalDefines.h; the asserts
/// compare signed).
#define APT_ARRAYSIZE(_) ((int)(sizeof(_) / sizeof(_[0])))

#endif // APT__APT_H
