// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Apt initialization parameters and the movie clip statistics of the Apt (Flash) interpreter.

#ifndef APT_H
#define APT_H

#if defined _MSC_VER
    #pragma once
#endif

/// The input device an input event comes from (keyboard, mouse or one of 8 gamepads). Not in the
/// Skate 1 PDB; enumerators from Apt 2.00.00 and 3.02.02 Apt.h (both 10 controllers, as the Skate 2
/// PDB's AptAnimationTarget stick arrays).
enum AptInputController
{
    AptInputController_Keyboard,
    AptInputController_Mouse,
    AptInputController_Gamepad0,
    AptInputController_Gamepad1,
    AptInputController_Gamepad2,
    AptInputController_Gamepad3,
    AptInputController_Gamepad4,
    AptInputController_Gamepad5,
    AptInputController_Gamepad6,
    AptInputController_Gamepad7,
    AptInputController_NumControllers
};

/// The pool and stack sizes Apt uses through its lifetime, given to its initialization (defaults set by the
/// constructor).
struct AptInitParmsT
{
    int iButtonSetSize;
    int iInputSetSize;
    int iListenerSetSize;
    int iActionPoolSize;
    int iMaxIntervalFunctions;
    int iMaxButtonInstances;
    int iMaxNewMovieClipsPerFrame;
    int iMaxQueuedInputs;
    int iStackSize;
    int iCallStackDepth;
    int iDeferedVectorSize;
    int iStringPoolSize;
    int iRegArraySize;
    int iLookupArraySize;
    int iZombieVectorSize;
    bool bDefaultMouseWheelFlag;
    bool bPrintZombieDump;
    bool bCustomControlUseZid;
    bool bUseNewClassInitOrder;
    bool bSkipTraceBytecodes;

    // 0x83830190
    AptInitParmsT()
    : iButtonSetSize(512),
          iInputSetSize(512),
          iListenerSetSize(64),
          iActionPoolSize(256),
          iMaxIntervalFunctions(64),
          iMaxButtonInstances(256),
          iMaxNewMovieClipsPerFrame(384),
          iMaxQueuedInputs(64),
          iStackSize(384),
          iCallStackDepth(32),
          iDeferedVectorSize(256),
          iStringPoolSize(1024),
          iRegArraySize(128),
          iLookupArraySize(128),
          iZombieVectorSize(8),
          bDefaultMouseWheelFlag(false),
          bPrintZombieDump(false),
          bCustomControlUseZid(false),
          bUseNewClassInitOrder(false),
          bSkipTraceBytecodes(false)
    {
    }
};

/// The part of the init parameters each AptTarget keeps (24 bytes; defaults set by the constructor).
/// Moved here from the former global PDB type header (Apt 3.02.02 Apt.h).
struct AptTargetInitParams
{
    int iMaxIntervalFunctions;
    int iMaxQueuedInputs;
    int iListenerSetSize;
    int iInputSetSize;
    int iButtonSetSize;
    int iActionPoolSize;

    AptTargetInitParams();

    void CopyAptInitParms(const AptInitParmsT *aptInitParms);
};

#if defined(APTLIBRARY)
// The library has these two out of line (map: f, not f i), emitted among this header's inlines: defined
// here with APT_INLINE, which was empty in the library build. The game never calls them.

/// Sets the defaults.
// 0x839E21B8
AptTargetInitParams::AptTargetInitParams()
    : iMaxIntervalFunctions(64),
      iMaxQueuedInputs(64),
      iListenerSetSize(64),
      iInputSetSize(512),
      iButtonSetSize(512),
      iActionPoolSize(256)
{
}

/**
  \brief Takes the target's parameters from the library's init parameters.
  \param aptInitParms  The init parameters.
*/
// 0x839E21E0
void AptTargetInitParams::CopyAptInitParms(const AptInitParmsT *aptInitParms)
{
    iMaxIntervalFunctions = aptInitParms->iMaxIntervalFunctions;
    iMaxQueuedInputs = aptInitParms->iMaxQueuedInputs;
    iListenerSetSize = aptInitParms->iListenerSetSize;
    iInputSetSize = aptInitParms->iInputSetSize;
    iButtonSetSize = aptInitParms->iButtonSetSize;
    iActionPoolSize = aptInitParms->iActionPoolSize;
}
#endif // APTLIBRARY

/// Counts of the objects of the loaded movies, by kind (animations, movie clips, buttons, texts, morphs, shapes,
/// custom controls).
struct AptMovieclipInformation
{
    int nAnimations;
    int nMovieClips;
    int nButtons;
    int nStaticText;
    int nDynamicText;
    int nMorph;
    int nShapes;
    int nCustomControls;

    // 0x83830090
    AptMovieclipInformation()
    : nAnimations(0),
          nMovieClips(0),
          nButtons(0),
          nStaticText(0),
          nDynamicText(0),
          nMorph(0),
          nShapes(0),
          nCustomControls(0)
    {
    }

    void Reset();
};

void AptAssertIsSimulationThread();
void AptAssertIsRenderThread();
bool AptIsSimulationThread();
bool AptIsRenderThread();
void AptFlushInputQueue();
void AptAllocatorInitialize(unsigned int, unsigned int, unsigned int, unsigned int);
void AptAllocatorShutdown();
void AptUpdateInitialize(const AptInitParmsT *pInitParms, bool);
void AptUpdateShutdown(int);

#include "aptinputkeycode.h"  // AptInputType
class AptValue;
struct AptCXForm;
struct AptMatrix;
class IAptMemoryLimitCallback;  // defined below AptUserFunctions
struct AptSavedInputRecord;     // source/Apt/_aptactions.h
struct AptFile;                 // source/Apt/_AptLoad.h
template <typename T> class AptSharedPtr;  // aptsharedptr.h

/// Apt (EA Flash UI library) types.
enum AptStringAlignment
{
    AptStringAlignment_Left = 0,
    AptStringAlignment_Right = 1,
    AptStringAlignment_Center = 2,
    AptStringAlignment_None = 3,
    AptStringAlignment_Justify = 4,
};

struct AptAllocateStringParameters
{
    const char *szFontName;
    float x0;
    float y0;
    float x1;
    float y1;
    AptStringAlignment eAlignment;
    AptStringAlignment eBoxAlignment;
    int bMultiline;
    int bWordWrap;
    unsigned int nColour;
    unsigned int nBackColor;
    unsigned int nBorderColor;
    int bBackground;
    int bBorder;
    float fFontHeight;
    unsigned int nLineOffset;
    int *pnNumLines;
    const char *szString;
    unsigned int eFlags;
    unsigned int nFontStyle;
    int nIndent;
    int nLeftMargin;
    int nRightMargin;
    float fTextWidth;
    float fTextHeight;
    float fStrLen;
    unsigned int nMaxScroll;
    void *pCurrString;
};

struct AptAnalogStickInfo
{
    float fXAxisValue;
    float fYAxisValue;
    unsigned char nController;
    AptInputType nSide;
};

enum AptAnimLevelE
{
    AptAnimLevel_NONE = 0,
    AptAnimLevel_0 = 1,
    AptAnimLevel_1 = 2,
    AptAnimLevel_2 = 4,
    AptAnimLevel_3 = 8,
    AptAnimLevel_4 = 16,
    AptAnimLevel_5 = 32,
    AptAnimLevel_6 = 64,
    AptAnimLevel_7 = 128,
    AptAnimLevel_8 = 256,
    AptAnimLevel_9 = 512,
    AptAnimLevel_10 = 1024,
    AptAnimLevel_11 = 2048,
    AptAnimLevel_12 = 4096,
    AptAnimLevel_13 = 8192,
    AptAnimLevel_14 = 16384,
    AptAnimLevel_15 = 32768,
    AptAnimLevel_16 = 65536,
    AptAnimLevel_17 = 131072,
    AptAnimLevel_18 = 262144,
    AptAnimLevel_19 = 524288,
    AptAnimLevel_20 = 1048576,
    AptAnimLevel_21 = 2097152,
    AptAnimLevel_22 = 4194304,
    AptAnimLevel_23 = 8388608,
    AptAnimLevel_24 = 16777216,
    AptAnimLevel_25 = 33554432,
    AptAnimLevel_26 = 67108864,
    AptAnimLevel_27 = 134217728,
    AptAnimLevel_28 = 268435456,
    AptAnimLevel_29 = 536870912,
    AptAnimLevel_30 = 1073741824,
    AptAnimLevel_31 = -2147483648,
    AptAnimLevel_ALL = -1,
};

enum AptGetBytesEnum
{
    AptGetBytesEnum_MovieClip = 0,
    AptGetBytesEnum_Sound = 1,
    AptGetBytesEnum_XML = 2,
    AptGetBytesEnum_LoadVars = 3,
};

enum AptInputState
{
    AptInputState_Pressed = 0,
    AptInputState_Released = 1,
    AptInputState_NumStates = 2,
    AptInputState_WheelUp = 3,
    AptInputState_WheelDown = 4,
    AptInputState_MouseMove = 5,
};

enum AptMaskRenderOperation
{
    AptMaskRenderOperation_Subtract = -1,
    AptMaskRenderOperation_None = 0,
    AptMaskRenderOperation_Add = 1,
};

class AptMemoryMetrics
{
    static AptMemoryMetrics *spHead;
    static IAptMemoryLimitCallback *spCallback;
    static bool sInitialized;
    unsigned int muTotalAllocationCount;
    unsigned int muCurrentAllocationCount;
    unsigned int muBytesCurrentlyAllocated;
    unsigned int muMaxBytesAllocatedAtAnyOneTime;
    unsigned int muMemoryLimit;
    const char *mszName;
    AptMemoryMetrics *mpParent;
    AptMemoryMetrics *mpNextSibling;
    AptMemoryMetrics *mpFirstChild;

public:
    static AptMemoryMetrics *GetFirstInstance();

    static AptMemoryMetrics *GetSiblingInstance(AptMemoryMetrics *);

    static AptMemoryMetrics *GetChildInstance(AptMemoryMetrics *);

    static void SetLimitCallback(const IAptMemoryLimitCallback *);

    static void Initialize();

    static void ResetAll();

    unsigned int GetTotalAllocationCount();

    unsigned int GetCurrentAllocationCount();

    unsigned int GetBytesCurrentlyAllocated();

    unsigned int GetMaxBytesAllocatedAtAnyOneTime();

    const char *GetClassName();

    void SetClassMemoryLimit(unsigned int);

private:
    AptMemoryMetrics();

public:
    AptMemoryMetrics(const char *, AptMemoryMetrics *);

    void OnMemoryAllocated(unsigned int);

    void OnMemoryDeallocated(unsigned int);

private:
    void Reset();
};

struct AptSysClock
{
    int Second;
    int Minute;
    int Hour;
    int Day;
    int Date;
    int Month;
    int Year;
    int Hundredths;
};

struct AptUserFunctions
{
    void *(*pfnMemAlloc)(unsigned int);
    void (*pfnMemFree)(void *);
    void (*pfnMemFreeSize)(void *, unsigned int);
    void (*pfnAssertFail)(const char *, const char *, unsigned int);
    void (*pfnSetBackgroundColour)(unsigned int);
    void (*pfnDebugPrint)(const char *, ...);
    void (*pfnDebugAddSavedInput)(AptSavedInputRecord *, int);
    void (*pfnDebugSetScreenGrabPending)(const char *);
    void (*pfnLoadAnimation)(const char *, AptSharedPtr<AptFile>);
    void (*pfnFreeAnimation)(void *);
    void (*pfnFreeConstantTable)(void *);
    void (*pfnLoadAnimationCompleted)(const char *, const char *);
    void (*pfnCommand)(const char *, const char *);
    AptValue *(*pfnLoadVariables)(const char *);
    AptValue *(*pfnLoadVariablesNULL)();
    void (*pfnSetExternVariable)(const char *, const char *);
    AptValue *(*pfnGetExternVariable)(const char *);
    void (*pfnSendVariables)(const char *, const char *, const char *, const char *, int);
    void *(*pfnAllocateString)(AptAllocateStringParameters *);
    void (*pfnDeallocateString)(void *, unsigned int);
    void (*pfnDrawString)(void *, AptMaskRenderOperation, int);
    void *(*pfnLoadTexture)(void *, int);
    void (*pfnFreeTexture)(void *);
    void (*pfnBindTexture)(void *, int, void *);
    void *(*pfnLoadRenderingUnit)(void *, int);
    void (*pfnFreeRenderingUnit)(void *);
    void (*pfnSetVertexMatrix)(AptMatrix *);
    void (*pfnSetColourTransform)(AptCXForm *);
    void (*pfnDrawRenderingUnit)(void *, AptMaskRenderOperation, int);
    void (*pfnDrawPrerasterizedTexture)(void **, float, float, float, unsigned short, unsigned short);
    void (*pfnClearPrerasterizedTexture)(void **);
    void (*pfnBeginPrerasterizedTexture)(void **, float, float, unsigned short, unsigned short);
    bool (*pfnEndPrerasterizedTexture)(void **);
    void (*pfnCustomControlRender)(char *, char *, void *, const char *, AptMaskRenderOperation, int);
    bool (*pfnCustomControlUpdate)(void *);
    void *(*pfnCreateCustomControlZid)(void *, const char *, AptValue *, void *, bool);
    void (*pfnDestroyCustomControlZid)(void *);
    void (*pfnCustomControlRenderWithZid)(void *, void *, AptMaskRenderOperation, int);
    void (*pfnOnUnload)(AptValue *);
    int (*pfnPointHitTest)(float, float, void *);
    void (*pfnGetRealTimeClock)(AptSysClock *, bool);
    int (*pfnGetBytesTotal)(const char *, AptGetBytesEnum);
    int (*pfnGetBytesLoaded)(const char *, AptGetBytesEnum);
    void (*pfnUninitializedVarAccess)(const char *);
    float (*pfnGetStageHeight)();
    float (*pfnGetStageWidth)();
    void (*pfnCustomSavedInputHandler)(void *, unsigned int);
    void (*pfnPlaySavedInputsDone)(bool, const char *);
    void (*pfnHandleZombieState)(bool, bool, const char *, const char *);

    AptUserFunctions();
};

class IAptMemoryLimitCallback
{
public:
    virtual ~IAptMemoryLimitCallback();

    virtual void ClassMemoryLimitExceeded(AptMemoryMetrics *) = 0;

    IAptMemoryLimitCallback();
};

void AptUpdate(unsigned int dT, enum AptAnimLevelE eAnimLevel, int);
void AptRenderInitialize();
void AptRenderShutdown();
void AptRender(unsigned int dT, enum AptAnimLevelE eAnimLevel);
void AptSetRenderThreadID();
void AptSetSimulationThreadID();
void AptGetMovieclipInfo(AptMovieclipInformation *pInfo, bool);
void AptCallFunctionV(const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, char *&args);
void AptPartialGarbageCollection();
void AptDeallocateAllStrings();
#if defined(SK8_PC)
// PC port: calls szMethod(this.<szMember>) on every movie clip holding the string member szMember (Apt.cpp);
// returns the number of calls. Simulation thread.
int AptPCCallMethodWithMember(const char *szMethod, const char *szMember);
#endif
struct AptFile;
template <typename T> class AptSharedPtr;
void AptCompleteAnimationAsyncLoad(AptSharedPtr<AptFile> pAsyncLoadContext, void *pAptData, void *pConstData, void *pUserHandle);

struct AptSavedInputRecord;
void AptDebugPlaySavedInputs(AptSavedInputRecord *aSavedInputs, int nSavedInputsFileSize);
void AptDebugStopSavedInputs();
void AptSetSkipTracesFlag(bool bSkipTraces);
void AptBreakAfterAssert(int bBreakAfterAssert);
void AptRegisterExtension(class AptExtObject *pExtObject);
// strip50: the API the AptTarget wrappers forward to (signatures from the map's mangled names).
void AptGetAnimationSize(int *pnWidth, int *pnHeight);
bool AptIsFileLoaded(AptSharedPtr<AptFile> file);
void AptSetMousePosition(int nX, int nY);
void AptAddToInputQueue(enum AptInputType eType, enum AptInputState eState, AptInputController eController);
void AptAddToInputAnalogQueue(struct AptAnalogStickInfo stickInfo);
AptSharedPtr<AptFile> AptPreloadAnimation(const char *szBaseName);
void AptCancelPreloadedAnimation(const char *szBaseName);
void AptLoadAnimation(const char *szBaseName, const char *szTarget);
void AptSetInternalVariable(const char *szVariable, const char *szValue);
void AptGetInternalVariable(const char *szVariable, char *szValue);
void AptCallFunctionVOpti(const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, char *&args);
void AptUpdateZombieVector(bool bForce);

/// An Apt instance as the application sees it (an AptTarget).
typedef void *AptTargetInstance;

/// The game's handles of a rendered string and of a custom control (render items keep them).
typedef void *AptAssetString;
typedef void *AptAssetCustomControlZId;

// The multiple-instance API (AptTarget.cpp): each call runs the plain API on the given target.
struct AptTargetInitParams;
AptTargetInstance AptCreateTargetInstance(const AptTargetInitParams *aptInitParms);
void AptDestroyTargetInstance(AptTargetInstance Target);
void AptChangeTargetInstance(AptTargetInstance Target);
void AptChangeSimTargetInstance(AptTargetInstance Target);
void AptChangeRenderTargetInstance(AptTargetInstance Target);
void AptResetTargetInstance(AptTargetInstance Target);
void AptSetDefaultTargetInstance();
void AptTargetCompleteAnimationAsyncLoad(AptTargetInstance Target, AptSharedPtr<AptFile> file, void *pData, void *pConstTable, void *pUserData);
void AptTargetGetAnimationSize(AptTargetInstance Target, int *pnWidth, int *pnHeight);
void AptTargetLoadAnimation(AptTargetInstance Target, const char *szBaseName, const char *szTarget);
AptSharedPtr<AptFile> AptTargetPreloadAnimation(AptTargetInstance Target, const char *szBaseName);
void AptTargetCancelPreloadedAnimation(AptTargetInstance Target, const char *szBaseName);
bool AptTargetIsFileLoaded(AptTargetInstance Target, AptSharedPtr<AptFile> file);
void AptUpdateTarget(AptTargetInstance Target, unsigned int nDeltaTimeMS, enum AptAnimLevelE eAnimLevels, int nParam);
void AptRenderTarget(AptTargetInstance Target, unsigned int nDeltaTimeMS, enum AptAnimLevelE eAnimLevels);
void AptTargetSetMousePosition(AptTargetInstance Target, int nX, int nY);
void AptTargetAddToInputQueue(AptTargetInstance Target, enum AptInputType eType, enum AptInputState eState, AptInputController eController);
void AptTargetAddToInputAnalogQueue(AptTargetInstance Target, struct AptAnalogStickInfo stickInfo);
void AptTargetSetInternalVariable(AptTargetInstance Target, const char *szVariable, const char *szValue);
void AptTargetGetInternalVariable(AptTargetInstance Target, const char *szVariable, char *szValue);
void AptTargetCallFunction(AptTargetInstance Target, const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, ...);
void AptTargetCallFunctionOpti(AptTargetInstance Target, const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, ...);
void AptTargetCallFunctionV(AptTargetInstance Target, const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, char *&args);
void AptTargetCallFunctionVOpti(AptTargetInstance Target, const char *szFunction, char *szReturnValue, const char *szThisObject, int nNumParams, char *&args);

// Apt optimization flags (values as Apt 3.02.02 Apt.h).
#define APT_OPT_SPRSTACK        (0x00000001)
#define APT_OPT_NO_ONENTER      (0x00000002)    ///< no onEnterFrame queued for every movie clip
#define APT_OPT_SPRTREE         (0x00000004)    ///< clip transforms on the AptMath clip stack

/// The enabled optimizations (APT_OPT_*; Apt.cpp).
extern unsigned long gAptOptFlags;

#define AptOptEnable(x)        (gAptOptFlags |= x)
#define AptOptDisable(x)       (gAptOptFlags &= ~x)
#define AptOptIsEnabled(x)     (gAptOptFlags & x)

#endif // APT_H
