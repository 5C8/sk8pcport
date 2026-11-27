// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Apt: the library's entry points (initialization, update, input, loading, debugging) and its
/// global state.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (the Apt 3.02.02
/// Apt.cpp is the model; layout, names of statics and locals are reconstructions). Asserts sit on
/// the binary's lines (#line).

#include <string.h>

#include "AptValueGCAllocator.h"  // AptValueGC_PoolManager
#include "aptinputkeycode.h"  // AptInputType, AptInputType_LeftAnalogStick, AptInputType_RightAnalogStick
#include "aptdefine.h"
#include "aptextobject.h"
#include "aptstring/eastring.h"
#include "eathread/eathread.h"
#include "eathread/eathread_mutex.h"
#include "eathread/eathread_atomic.h"
#include "_Apt.h"
#include "_AptValue.h"
#include "_AptLoad.h"
#include "AptValue/AptValueVector.h"
#include "AptValue/aptarray.h"
#include "AptValue/aptstring.h"
#include "AptObject/AptMathObj.h"
#include "AptObject/AptKey.h"
#include "AptObject/AptError.h"
#include "AptValue/AptCIH.h"
#include "AptTarget.h"
#include "AptAnimationTarget.h"
#include "AptCharacterInst.h"
#include "Display/AptDisplayListState.h"
#include "AptObject/AptGlobalExtensionObject.h"
#include "AptStd/AptMath.h"
#include "string/StringPool.h"
#include "AptRenderTree.h"
#include "AptGC.h"
#include "AptObject/AptScriptFunction.h"
#include "AptValue/aptinteger.h"
#include "AptValue/aptfloat.h"

class IAptXmlImpl;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Globals
////////////////////////////////////////////////////////////////////////////////////////////////////

// Both are .bss of Apt-xenon-BulkBuild.obj in the Skate 1 map (0x8460B4E8, 0x8460B524; the
// compiler orders a unit's .bss by its own hashing, so the addresses say nothing about the
// definition order); Apt 3.02.02 defines them here, in this order. Created by AptAllocatorInitialize,
// deleted by AptAllocatorShutdown.

/// The pool manager of Apt's non-garbage-collected allocations (pooled integers, floats, strings...).
DOGMA_PoolManager *gpNonGCPoolManager;

/// The pool manager of Apt's garbage-collected values (AptValueGC).
AptValueGC_PoolManager *gpGCPoolManager;

// The library's other globals that Apt 3.02.02 defines in Apt.cpp, with the types and names of the
// Skate 1 map (all .bss of Apt-xenon-BulkBuild.obj, so zero until set).

/// The application's callbacks (memory, asserts, textures, debug output...), filled before AptInitialize.
AptUserFunctions gAptFuncs;
/// The empty input.
AptInput gNullInput = 0;
/// Nonzero while saved inputs are recorded (AptDebugEnableSavedInputs).
int gbSavedInputsEnabled = 0;
/// Ticks run since initialization.
unsigned int gnCurTick;
/// Set when this frame's update should end with a garbage collection.
bool gbGarbageCollectThisFrame = false;
/// Values whose release waits for the end of the update.
AptValueVector *gpValuesToRelease = NULL;
/// The background colour can only be set once.
bool gbBackgroundColorSet;

/// Like gnCurTick, but the update may skip frames with it; the render tick follows it.
int gnCurrUpdateTick = 0;
/// Tick of the frame being rendered.
int gnCurrRenderTick = 0;

/// The parameters AptInitialize was called with (kept for AptReset).
AptInitParmsT gAptInitParms;

/// (LEO) Animations in the zombie state (bug253 Flow broken on backward).
AptValueVector *gpZombieVector = NULL;

/// Optimization switches.
unsigned long gAptOptFlags = 0x00000000;
bool bDefaultMouseWheel = false;
/// Print who still references a zombie.
bool bPrintZombieReferences = false;

/// Saved-input playback state (AptDebugPlaySavedInputs).
SavedInputPlayback gSIPlayback;

/// The saved-input checkpoints (AptDebugEnableSavedInputs creates them).
AptSavedInputCheckpoints *gpSavedInputCheckpoints;

/// Movie clip counts gathered by AptGetMovieclipInfo.
AptMovieclipInformation gAptMovieclipInformation;

/// The application's XML implementation (AptSetXMLImplementor).
IAptXmlImpl *gpAptXmlImpl = NULL;

// The threads that may run Apt's update and its render (0x8460C23C and 0x8460C240, file statics: no
// public symbols; names reconstructed). AptIs*Thread read them before calling GetThreadId (a local copy
// gives the binary's order).
static EA::Thread::ThreadId sSimulationThreadId;
static EA::Thread::ThreadId sRenderThreadId;

/// The Flash version of the loaded movie data (0x8460C270, a file static: no public symbol; name
/// as Apt 3.02.02).
static int nSwfVersion = 0;

// Which parts of the library are initialized (file statics, names as Apt 3.02.02): the update
// (0x8460C248) and the render (0x8460C24C); the common part is below.
static int gbUpdateInitialized = 0;
static int gbRenderInitialized = 0;

// The objects with dynamic initializers, in the order of the unit's .CRT$XCU table (mutexParms,
// the two guards, the two mutexes, gbCommonInitialized, then gstrTempString's destructor).

/// Parameters of the library's mutexes (intra-process, unnamed).
EA::Thread::MutexParameters mutexParms(true, NULL);
/// Unused guards (nothing but their initializers refers to them).
EA::Thread::AtomicInt<unsigned int> gThreadCheckMutex = 0;
EA::Thread::AtomicInt<unsigned int> gGlobalExtensionObjectGuard = 0;
/// Unused in this version (only constructed and destroyed).
EA::Thread::Mutex gAptInitShutdownCheckMutex(&mutexParms, true);
/// Guards the queue of textures to free (gpFreeTextureArray).
EA::Thread::Mutex gAptFreeTextureMutex(&mutexParms, true);
/// Set by AptCommonInitialize (0x8460C428, file static), read by the update and render
/// initializations, which share the common part.
static EA::Thread::AtomicInt<int> gbCommonInitialized = 0;
/// Scratch string of the library.
EAStringC gstrTempString;

/// Textures the simulation released, freed by the render thread (_AptInternalRender) under
/// gAptFreeTextureMutex: gnCurrFreeTexture entries of gnMaxFreeTextureArrSize.
void **gpFreeTextureArray;
unsigned int gnMaxFreeTextureArrSize = 1024;
unsigned int gnCurrFreeTexture;

/// Input gremlins switch (0x8460B3E4, file static; Apt 3.02.02 removed it as unused: nothing
/// reads it).
static int gbInputGremlinsEnabled = 0;

/// Size of a saved input record as the recorder writes it (tick and input word).
#define APT_SAVEINPUTS_RECORD_SIZE_SAVER 8

////////////////////////////////////////////////////////////////////////////////////////////////////
// Threads
////////////////////////////////////////////////////////////////////////////////////////////////////

/// \return The thread that renders.
// 0x839EB5A8
void *AptGetRenderThreadID()
{
    return sRenderThreadId;
}

/// \return The thread that updates.
// 0x839EB5B8
void *AptGetSimulationThreadID()
{
    return sSimulationThreadId;
}

/// \return True on the render thread.
// 0x839EB5C8
bool AptIsRenderThread()
{
    EA::Thread::ThreadId renderThreadId = sRenderThreadId;
    return renderThreadId == EA::Thread::GetThreadId();
}

/// \return True on the update (simulation) thread.
// 0x839EB608
bool AptIsSimulationThread()
{
    EA::Thread::ThreadId simulationThreadId = sSimulationThreadId;
    return simulationThreadId == EA::Thread::GetThreadId();
}

/// Makes the calling thread Apt's render thread.
// 0x839EB648
void AptSetRenderThreadID()
{
    sRenderThreadId = EA::Thread::GetThreadId();
}

/// Makes the calling thread Apt's update (simulation) thread.
// 0x839EB670
void AptSetSimulationThreadID()
{
    sSimulationThreadId = EA::Thread::GetThreadId();
}

/// Clears all counts.
// 0x839EB698
void AptMovieclipInformation::Reset()
{
    memset((void *)this, 0, sizeof(AptMovieclipInformation));
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Debugging and saved inputs
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Formats a message and passes it to the application's debug print.
  \param nMsgLvl   The message level (unused in this version).
  \param szFormat  printf format, followed by its arguments.
*/
// 0x839EB6A8
void AptDebuggerPrint(int nMsgLvl, const char *szFormat, ...)
{
    va_list args;
    char szBuf[4096];

    va_start(args, szFormat);
    vsprintf(szBuf, szFormat, args);
    va_end(args);

    gAptFuncs.pfnDebugPrint("%s", szBuf);
}

/**
  \brief The default pfnMemFreeSize (AptUpdateInitialize): frees through pfnMemFree.
  \param p     The memory.
  \param size  Its size (unused).
*/
// 0x839EB718 (a file static, no stripped.tsv row; name as Apt 3.02.02)
static void _passthruToMemFree(void *p, size_t size)
{
    gAptFuncs.pfnMemFree(p);
}

/// Clears every callback (the application fills them before AptInitialize).
// 0x839EB730
AptUserFunctions::AptUserFunctions()
{
    pfnMemAlloc = NULL;
    pfnMemFree = NULL;
    pfnMemFreeSize = NULL;
    pfnAssertFail = NULL;
    pfnSetBackgroundColour = NULL;
    pfnDebugPrint = NULL;
    pfnDebugAddSavedInput = NULL;
    pfnDebugSetScreenGrabPending = NULL;
    pfnLoadAnimation = NULL;
    pfnFreeAnimation = NULL;
    pfnFreeConstantTable = NULL;
    pfnLoadAnimationCompleted = NULL;
    pfnCommand = NULL;
    pfnLoadVariables = NULL;
    pfnLoadVariablesNULL = NULL;
    pfnSetExternVariable = NULL;
    pfnGetExternVariable = NULL;
    pfnSendVariables = NULL;
    pfnAllocateString = NULL;
    pfnDeallocateString = NULL;
    pfnDrawString = NULL;
    pfnLoadTexture = NULL;
    pfnFreeTexture = NULL;
    pfnBindTexture = NULL;
    pfnLoadRenderingUnit = NULL;
    pfnFreeRenderingUnit = NULL;
    pfnSetVertexMatrix = NULL;
    pfnSetColourTransform = NULL;
    pfnDrawRenderingUnit = NULL;
    pfnCustomControlRender = NULL;
    pfnOnUnload = NULL;
    pfnPointHitTest = NULL;
    pfnGetRealTimeClock = NULL;
    pfnGetBytesTotal = NULL;
    pfnGetBytesLoaded = NULL;
    pfnUninitializedVarAccess = NULL;
    pfnGetStageHeight = NULL;
    pfnGetStageWidth = NULL;
    pfnCustomControlUpdate = NULL;
    pfnPlaySavedInputsDone = NULL;
    pfnCustomSavedInputHandler = NULL;
    pfnCreateCustomControlZid = NULL;
    pfnDestroyCustomControlZid = NULL;
    pfnCustomControlRenderWithZid = NULL;
    pfnHandleZombieState = NULL;
}

/// Releases the native function objects of the built-in classes.
// 0x839EB7F0
void CleanAllNativeFunctions()
{
    AptArray::CleanNativeFunctions();
    AptMathObj::CleanNativeFunctions();
    AptKey::CleanNativeFunctions();
    AptCIH::CleanNativeFunctions();
    AptString::CleanNativeFunctions();
    AptError::CleanNativeFunctions();
}

/// Validation of the movie tree: disabled (always true).
// 0x839EB850
bool _AptValidate()
{
    return true;
}

/// While saved inputs are recorded, records a screen grab at the current tick (named for the tick).
// 0x839EB858
static void _addScreenGrabToSavedInputs()
{
    if (gbSavedInputsEnabled)
    {
        char szBuf[16];
        sprintf(szBuf, "%06d", gnCurTick);
        gAptFuncs.pfnDebugSetScreenGrabPending(szBuf);

        AptSavedInputRecordInput inputRecord;
        inputRecord.nTick = gnCurTick;
        inputRecord.nInput = SET_SCREENGRAB_INPUT();
        // Big endian: the type byte goes first in the stream.
        inputRecord.nInput = APT_SAVEDINPUT_TYPE_WORD(inputRecord.nInput);
        gAptFuncs.pfnDebugAddSavedInput(&inputRecord, APT_SAVEINPUTS_RECORD_SIZE_SAVER);
    }
}

/**
  \brief Starts playing back recorded inputs.
  \param aSavedInputs          The records.
  \param nSavedInputsFileSize  Size of the record data in bytes.
*/
// 0x839EB8E8
void AptDebugPlaySavedInputs(AptSavedInputRecord *aSavedInputs, int nSavedInputsFileSize)
{
    gSIPlayback.pSavedInputs = (unsigned char *)aSavedInputs;
    gSIPlayback.pCurSavedInput = gSIPlayback.pSavedInputs;
    gSIPlayback.nInputFileSize = nSavedInputsFileSize;
    gSIPlayback.nCurTick = 0;
}

/// Stops the playback of saved inputs (and their recording) and tells the application.
// 0x839EB908
void AptDebugStopSavedInputs()
{
    AptDebuggerPrint(0, "Playing of saved inputs stopped before completion\n");
    gSIPlayback.pSavedInputs = NULL;
    gbSavedInputsEnabled = 0;
    gAptFuncs.pfnPlaySavedInputsDone(true, "Playback Stopped.");
}

/**
  \brief Converts text to a float (atof rounded to single precision).
  \param s  The text.
  \return   Its value.
*/
// 0x839EB970
float Apt_atoff(const char *s)
{
    return (float)atof(s);
}

/**
  \brief Turns skipping of 'trace' bytecodes on or off.
  \param bSkipTraces  True to skip them.
*/
// 0x839EB998
void AptSetSkipTracesFlag(bool bSkipTraces)
{
    gAptActionInterpreter.mbSkipTraceBytecodes = bSkipTraces;
}

/**
  \brief Deprecated: only prints that the application's assert handler should break instead.
  \param bBreakAfterAssert  Nonzero to ask for breaking.
*/
// 0x839EB9A8
void AptBreakAfterAssert(int bBreakAfterAssert)
{
    if (bBreakAfterAssert != 0)
    {
        AptDebuggerPrint(0, "AptBreakAfterAssert function is deprecated break in Aux library Assert Fail call if desired.\n");
    }
}

/**
  \brief Records the Flash version of the movie data.
  \param nVersion  The version.
*/
// 0x839EB9E0
void AptSetSwfVersion(int nVersion)
{
    nSwfVersion = nVersion;
}

/// \return The Flash version of the movie data.
// 0x839EB9F0
int AptGetSwfVersion()
{
    return nSwfVersion;
}

/// Asserts that the caller runs on the simulation thread (inlined by the unity build almost everywhere).
// 0x839EBA00
void AptAssertIsSimulationThread()
{
#line 3412
    APT_ASSERT(AptIsSimulationThread());
}

/// Asserts that the caller runs on the render thread (inlined by the unity build almost everywhere).
// 0x839EBA60
void AptAssertIsRenderThread()
{
#line 3439
    APT_ASSERT(AptIsRenderThread());
}

#include "Apt.inl"

/**
  \brief Makes \a pTarget the calling thread's target.
  \param pTarget  The target.
*/
// 0x839EBAE0
void SetTLSTarget(AptTarget *pTarget)
{
    gTLSCurrentTarget.SetValue(pTarget);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Allocator, animations, input
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Creates the two pool managers; must run before the update is initialized.
  \param nGCMainPoolSize         Main pool size of the garbage-collected values.
  \param nGCOverflowPoolSize     Overflow pool size of the garbage-collected values.
  \param nNonGCMainPoolSize      Main pool size of the other allocations.
  \param nNonGCOverflowPoolSize  Overflow pool size of the other allocations.
*/
// 0x839F5C88
void AptAllocatorInitialize(unsigned int nGCMainPoolSize, unsigned int nGCOverflowPoolSize,
                            unsigned int nNonGCMainPoolSize, unsigned int nNonGCOverflowPoolSize)
{
#line 1045
    APT_ASSERT(gbUpdateInitialized == 0 && "Apt Allocator must be initialized before Apt Core!");
    AptValueGC_PoolManager::StaticInitialize();
    gpNonGCPoolManager = new DOGMA_PoolManager(nNonGCMainPoolSize, nNonGCOverflowPoolSize, 4, 256, 0, false, 0, true);
    gpGCPoolManager = new AptValueGC_PoolManager(nGCMainPoolSize, nGCOverflowPoolSize);
}

/// Nothing to do in this version.
// 0x839F5E18
void AptInitializeGC()
{
}

/**
  \brief The size of the animation loaded at the root, or 0 x 0 when the root is not an animation.
  \param pnWidth   Receives the width, or NULL.
  \param pnHeight  Receives the height, or NULL.
*/
// 0x839F5E20
void AptGetAnimationSize(int *pnWidth, int *pnHeight)
{
    AptAssertIsSimulationThread();

#line 1307
    APT_ASSERT(gbUpdateInitialized);
    if (!GetTarget()->GetAnimationTarget() || !GetTarget()->GetAnimationTarget()->GetDisplayList()->pState)
    {
        return;
    }

    AptCIH *pNext = GetTarget()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem();

    if (pNext != NULL && pNext->GetCharacterInst() && pNext->IsAnimationInst())
    {
        AptCharacterAnimationInst *pAnimInst = pNext->GetAnimationInst();

        if (pnWidth)
            *pnWidth = pAnimInst->GetCharacterConst()->animation.nWidth;

        if (pnHeight)
            *pnHeight = pAnimInst->GetCharacterConst()->animation.nHeight;
    }
    else
    {
        if (pnWidth)
            *pnWidth = 0;
        if (pnHeight)
            *pnHeight = 0;
    }
}

/// Buttons are compiled out of this library: asserts.
// 0x839F5F70
void AptSetValidFocusButton()
{
    AptAssertIsSimulationThread();
#line 1341
    APT_ASSERT(0 && "DEFINE APT_USE_BUTTONS TO USE THIS");
}

/**
  \brief Records a game-defined event in the saved inputs (when recording): a custom record
  header, then the game's buffer.
  \param pBuffer  The event data.
  \param nSize    Its size (at most 0xFFFF).
*/
// 0x839F5FF0
void AptAddCustomSavedInput(void *pBuffer, unsigned int nSize)
{
    AptAssertIsSimulationThread();

    if (gbSavedInputsEnabled)
    {
        AptSavedInputRecordCustom inputRecord;
        inputRecord.nTick = gnCurTick;
        inputRecord.nInputType = INPUT_CUSTOM;
#line 1388
        APT_ASSERT(nSize <= 0xFFFF && "Saved Custom Event handler cannot handle a buffer of this size!");
        inputRecord.nInputBufferSize = (unsigned short)nSize;

        gAptFuncs.pfnDebugAddSavedInput(&inputRecord, sizeof(AptSavedInputRecordCustom));
        gAptFuncs.pfnDebugAddSavedInput((AptSavedInputRecord *)pBuffer, nSize);
    }
}

/**
  \brief True when the file has loaded and all its imports are resolved.
  \param file  The file (from AptPreloadAnimation).
*/
// 0x839F60B8
bool AptIsFileLoaded(AptFilePtr file)
{
    AptAssertIsSimulationThread();
    return file.pData != NULL && file->GetState() == AptFile::Resolved;
}

/// The mouse is compiled out of this library: asserts.
// 0x839F6180
void AptSetMousePosition(int nX, int nY)
{
    AptAssertIsSimulationThread();
#line 2087
    APT_ASSERT(false && "MOUSE NOT SUPPORTED, define APT_USE_MOUSE to use the mouse");
}

/**
  \brief Queues a controller input for the current animation (ignored while saved inputs play).
  \param eInput       The button or key.
  \param eState       Pressed or released.
  \param eController  The controller.
*/
// 0x839F6200
void AptAddToInputQueue(AptInputType eInput, AptInputState eState, AptInputController eController)
{
    AptAssertIsSimulationThread();

    if (!gbUpdateInitialized)
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "WARNING: trying to add input when Apt not initalized\n");
        return;
    }

    if (gSIPlayback.pSavedInputs)
        return;

    if (GetTargetSim()->GetAnimationTarget())
    {
        GetTargetSim()->GetAnimationTarget()->AddInput(eInput, eState, eController);
    }
}

/**
  \brief Starts or stops recording the saved inputs; restarts the tick count.
  \param bEnabled  Nonzero to record.
*/
// 0x839F62B8
void AptDebugEnableSavedInputs(int bEnabled)
{
    AptAssertIsSimulationThread();
    gbSavedInputsEnabled = bEnabled;
    gnCurTick = 0;
}

/**
  \brief Sets the input gremlins switch (nothing reads it in this version).
  \param bEnabled  Nonzero to enable.
*/
// 0x839F6338
void AptDebugEnableInputGremlins(int bEnabled)
{
    AptAssertIsSimulationThread();
    gbInputGremlinsEnabled = bEnabled;
}

/**
  \brief Sets the application's XML implementation (NULL keeps the current one).
  \param pIAptXmlImpl  The implementation.
*/
// 0x839F6390
void AptSetXMLImplementor(IAptXmlImpl *pIAptXmlImpl)
{
    AptAssertIsSimulationThread();

    if (pIAptXmlImpl)
    {
        gpAptXmlImpl = pIAptXmlImpl;
    }
}

/// Drops the queued inputs of the current animation (not while saved inputs play).
// 0x839F6408
void AptFlushInputQueue()
{
    AptAssertIsSimulationThread();

#line 2625
    APT_ASSERT(gbUpdateInitialized);

    if (gSIPlayback.pSavedInputs)
        return;

    if (!GetTargetSim()->GetAnimationTarget())
        return;

    GetTargetSim()->GetAnimationTarget()->SetQueuedInputsSize(0);
}

/// The mouse is compiled out of this library: asserts and returns false.
// 0x839F64B0
bool AptIsMouseOverButton()
{
    AptAssertIsSimulationThread();
#line 2646
    APT_ASSERT(false && "MOUSE NOT SUPPORTED, define APT_USE_MOUSE to use the mouse");
    return false;
}

/// Asks for a garbage collection at the end of this frame's update.
// 0x839F6538
void AptPartialGarbageCollection()
{
    AptAssertIsSimulationThread();
    gbGarbageCollectThisFrame = true;
}

/// Prints the animations waiting in the zombie vector, their files and sizes, and how many outside
/// references keep each one alive.
// 0x839F65A0
void AptDebugPrintZombieVector()
{
    AptAssertIsSimulationThread();

    if (gpZombieVector == NULL)
    {
        return;
    }

    int nNumVals = gpZombieVector->GetNumValues() - 1;
    AptDebuggerPrint(kAptDebugMsgDebugLvl, "ZOMBIE VECTOR HAS %d ITEMS IN IT\n", nNumVals + 1);
    for (int i = nNumVals; i >= 0; i--)
    {
        AptCIH *pCIH = gpZombieVector->GetAt(i)->c_cih(false);
        AptCharacterAnimationInst *pAnimation = pCIH->GetAnimationInst();
        AptDebuggerPrint(kAptDebugMsgDebugLvl,
                         "%d :: ZOMBIE SPRITE[name %s  file = %s.swf  size = %d bytes] HAS %d EXTERNAL REFERENCES\n",
                         i + 1,
                         pCIH->GetInstanceName().c_str(),
                         pAnimation->mpFile.Get()->GetName().c_str(),
                         pAnimation->mpFile.Get()->GetFileSize(),
                         pCIH->GetZombieCount());
        AptDebuggerPrint(kAptDebugMsgDebugLvl,
                         "      REFER TO THIS LINK FOR MORE INFORMATION [http://globaltechdocs.ea.com/MediaWiki/index.php?title=Apt:External_function_references].  EVALUATION OF YOUR SWF FILES IS HIGHLY RECOMMENDED\n");
    }
}

/**
  \brief The mouse is compiled out of this library: asserts and returns an empty name.
  \param szName  Receives the name.
*/
// 0x839F66B8
void AptGetMouseOverSpriteName(char *szName)
{
    AptAssertIsSimulationThread();
#line 3027
    APT_ASSERT(false && "MOUSE NOT SUPPORTED, define APT_USE_MOUSE to use the mouse");
    szName[0] = 0;
}

/// The names of the AptValue types, by virtual function table index (the memory dump's names).
const char *gVFTNameStrings[] =
{
    "xxx",
    "StringValue",
    "Property",
    "None",
    "Register",
    "Boolean",
    "Float",
    "Integer",
    "Lookup",
    "NativeFunction",
    "FrameStack",
    "Extern",
    "CharacterInstHandle",
    "Sound",
    "Array",
    "Math",
    "Key",
    "Global",
    "ScriptColour",
    "Object",
    "Prototype",
    "Date",
    "MovieClip",
    "Mouse",
    "XmlNode",
    "Xml",
    "XmlAttributes",
    "LoadVars",
    "TextFormat",
    "Extension",
    "GlobalExtension",
    "Stage",
    "Error",
    "StringObject",
    "ScriptFunction1",
    "ScriptFunction2",
    "ScriptFunctionByteCodeBlock",
    "CIHNone",
};

/**
  \brief The name of a value's type.
  \param pValue  The value.
  \return        The name, or "INVALID" for a bad type index.
*/
// 0x839F6730
const char *AptGetTypeOfAptValue(const AptValue *pValue)
{
    AptAssertIsSimulationThread();

    AptVirtualFunctionTable_Indices eType = pValue->getVtblIndex();
    if (eType < AptVFT_NumVFTs)
    {
        return gVFTNameStrings[eType];
    }
#line 3233
    APT_ASSERT(eType < AptVFT_NumVFTs);
    return "INVALID";
}

/// The object size of each AptValue type, by virtual function table index (Apt 3.02.02 writes
/// sizeof(class); these are the binary's values, most of the classes are not rebuilt yet). An
/// extension object reports its own size. The trailing 0 is Apt 3.02.02's (the binary has two zero
/// bytes after the 38 entries).
const unsigned char AptValueSizesByVType[] =
{
    0,   // xxx
    4,   // AptVFT_StringValue (EAStringC)
    0,   // AptVFT_Property
    8,   // AptVFT_None
    12,  // AptVFT_Register
    12,  // AptVFT_Boolean
    12,  // AptVFT_Float
    12,  // AptVFT_Integer
    12,  // AptVFT_Lookup
    36,  // AptVFT_NativeFunction
    32,  // AptVFT_FrameStack
    8,   // AptVFT_Extern
    72,  // AptVFT_CharacterInstHandle (AptCIH)
    32,  // AptVFT_Sound
    44,  // AptVFT_Array
    32,  // AptVFT_Math
    32,  // AptVFT_Key
    32,  // AptVFT_Global
    32,  // AptVFT_ScriptColour
    32,  // AptVFT_Object
    32,  // AptVFT_Prototype
    32,  // AptVFT_Date
    32,  // AptVFT_MovieClip
    32,  // AptVFT_Mouse
    32,  // AptVFT_XmlNode
    32,  // AptVFT_Xml
    32,  // AptVFT_XmlAttributes
    32,  // AptVFT_LoadVars
    64,  // AptVFT_TextFormat
    16,  // AptVFT_Extension (AptExtObject; its real size comes from GetSize)
    32,  // AptVFT_GlobalExtension
    32,  // AptVFT_Stage
    40,  // AptVFT_Error
    36,  // AptVFT_StringObject
    52,  // AptVFT_ScriptFunction1
    52,  // AptVFT_ScriptFunction2
    68,  // AptVFT_ScriptFunctionByteCodeBlock
    72,  // AptVFT_CIHNone
    0
};

/**
  \brief The size of a value in bytes (an extension object's from the object itself).
  \param pValue  The value.
*/
// 0x839F67D0
unsigned int AptGetSizeOfAptValue(const AptValue *pValue)
{
    AptAssertIsSimulationThread();

    AptVirtualFunctionTable_Indices eType = pValue->getVtblIndex();
#line 3315
    APT_ASSERT(eType < AptVFT_NumVFTs);

    if (eType == AptVFT_Extension)
    {
        return static_cast<const AptExtObject *>(pValue)->GetSize();
    }
    return AptValueSizesByVType[eType];
}

/**
  \brief Queues an analog stick input for the current animation (ignored while saved inputs play).
  \param pAnalogInput  The stick state.
*/
// 0x839FD7E8
void AptAddToInputAnalogQueue(AptAnalogStickInfo pAnalogInput)
{
    AptAssertIsSimulationThread();

    if (!gbUpdateInitialized)
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "WARNING: trying to add input when Apt not initalized\n");
        return;
    }

    if (gSIPlayback.pSavedInputs)
        return;

    if (GetTargetSim()->GetAnimationTarget())
        GetTargetSim()->GetAnimationTarget()->AddAnalogInput(pAnalogInput);
}

/**
  \brief Prints every dynamic text field of the given levels (AptCIH::ProcessTextInstPrint over the
  display list).
  \param eAnimLevels  The levels to walk.
*/
// 0x839FD898
void AptPrintAllDynamicText(AptAnimLevelE eAnimLevels)
{
    AptAssertIsSimulationThread();

    if (GetTargetSim()->GetAnimationTarget())
    {
        unsigned int (*pOldValue)(AptCIH *pCIH, void *pVoid) = AptCIH::sCIHProcessCb;
        bool bOldEarlyReturn = AptCIH::bEarlyReturn;
        AptCIH::bEarlyReturn = false;
        AptCIH::sCIHProcessCb = AptCIH::ProcessTextInstPrint;
        AptDisplayList::GeneralisedProcess(GetTargetSim()->GetAnimationTarget()->GetDisplayList(), NULL, eAnimLevels, true);
        AptCIH::sCIHProcessCb = pOldValue;
        AptCIH::bEarlyReturn = bOldEarlyReturn;
    }
}

/**
  \brief Prints the movie clip tree of the given levels as XML, after the counts last gathered by
  AptGetMovieclipInfo.
  \param eAnimLevels  The levels to walk.
*/
// 0x839FD940
void AptPrintMovieclipTree(AptAnimLevelE eAnimLevels)
{
    AptAssertIsSimulationThread();

    if (GetTargetSim()->GetAnimationTarget())
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\n");
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<Apt_MovieclipTree Animations=\"%d\" Movieclips=\"%d\" DynamicText=\"%d\" Shapes=\"%d\" CustomControls=\"%d\" StaticText=\"%d\" Buttons=\"%d\">\n",
                         gAptMovieclipInformation.nAnimations,
                         gAptMovieclipInformation.nMovieClips,
                         gAptMovieclipInformation.nDynamicText,
                         gAptMovieclipInformation.nShapes,
                         gAptMovieclipInformation.nCustomControls,
                         gAptMovieclipInformation.nStaticText,
                         gAptMovieclipInformation.nButtons);
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<Message Note=\"Please look in AptCharacter.h file to see the enums for movieclip types\"/>\n");
        unsigned int (*pOldValue)(AptCIH *pCIH, void *pVoid) = AptCIH::sCIHProcessCb;
        bool bOldEarlyReturn = AptCIH::bEarlyReturn;
        AptCIH::bEarlyReturn = false;
        AptCIH::sCIHProcessCb = AptCIH::PrintMovieclipTree;
        AptDisplayList::GeneralisedProcess(GetTargetSim()->GetAnimationTarget()->GetDisplayList(), NULL, eAnimLevels, true);
        AptCIH::sCIHProcessCb = pOldValue;
        AptCIH::bEarlyReturn = bOldEarlyReturn;
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "</TreeDepth0>\n");
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "</Apt_MovieclipTree>\n");
    }
}

/**
  \brief Counts the movie clips by kind.
  \param pMCInfo       Receives the counts (added to its current values when counting anew).
  \param bGenerateNew  True to count over every target's display list now; false to copy the
                       counts kept in gAptMovieclipInformation.
*/
// 0x839FDA58
void AptGetMovieclipInfo(AptMovieclipInformation *pMCInfo, bool bGenerateNew)
{
    AptAssertIsSimulationThread();

#line 3103
    APT_ASSERT(pMCInfo);

    if (bGenerateNew)
    {
        AptTarget *pTmp = gpDefualtTarget;
        while (pTmp)
        {
            pTmp->GetAnimationTarget()->GetDisplayList()->pState->GetMovieclipInfo(pMCInfo);
            pTmp = pTmp->GetNext();
        }
    }
    else
    {
        *pMCInfo = gAptMovieclipInformation;
    }
}

/// \return True when the current animation's display list has anything to render.
// 0x839FDB58
bool AptHasRenderData()
{
    AptAssertIsSimulationThread();
    return GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->HasRenderData();
}

/**
  \brief Reports what is still allocated in both pools (leaks) and deletes the pool managers;
  must run after the update is shut down.
*/
// 0x83A05148
void AptAllocatorShutdown()
{
#line 1097
    APT_ASSERT(gbUpdateInitialized == 0 && "Apt Allocator must be shutdown after Apt Core!");

    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "--+-Apt NonGC Items Pool Shutdown\n");
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Items In Free Lists:0x%X\n", gpNonGCPoolManager->mnItemsFreed);
    if (gpNonGCPoolManager->mnItemsAllocated != 0)
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Items Allocated    :0x%X   <-- !Warning! Shutting down with items allocated!!!\n", gpNonGCPoolManager->mnItemsAllocated);
        if (gpNonGCPoolManager->mnItemsAllocated != 0 && gpNonGCPoolManager->GetFirstOutsideAllocation() != NULL)
        {
            // Only the blocks too big for the pools are tracked.
            void *pCurrent = gpNonGCPoolManager->GetFirstOutsideAllocation();
            while (pCurrent != NULL)
            {
                AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Apt Non-GC Still Allocated! p:0x%p\n", pCurrent);
                pCurrent = gpNonGCPoolManager->GetNextOutsideAllocation(pCurrent);
            }
        }
    }
    if (gpNonGCPoolManager->mnBytesAllocated != 0)
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Bytes Allocated    :0x%X\n", gpNonGCPoolManager->mnBytesAllocated);
    }
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Bytes In Free Lists:0x%X\n", gpNonGCPoolManager->mnBytesInFreeLists);
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Total Bytes Used   :0x%X\n", gpNonGCPoolManager->GetTotalBytesUsed());

    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "--+-Apt Garbage Collected Items Pool Shutdown\n");
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Items In Free Lists:0x%X\n", gpGCPoolManager->mnItemsFreed);
    if (gpGCPoolManager->mnItemsAllocated != 0 && gpGCPoolManager->GetFirstOutsideAllocation() != NULL)
    {
        AptValue *pCurrent = gpGCPoolManager->GetFirstAptValue();
        int count = 1;
        while (pCurrent != NULL)
        {
            AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- AptValue Still Allocated! this:0x%p Type:0x%X Size:0x%X\n",
                             pCurrent, pCurrent->getVtblIndex(), AptGetSizeOfAptValue(pCurrent));
            pCurrent = gpGCPoolManager->GetNextAptValue(pCurrent);
            count++;
        }
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Total Items Allocated    :0x%X   <-- !Warning! Shutting down with items allocated!!!\n", count);
    }
    if (gpGCPoolManager->mnBytesAllocated != 0)
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Bytes Allocated    :0x%X\n", gpGCPoolManager->mnBytesAllocated);
    }
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Bytes In Free Lists:0x%X\n", gpGCPoolManager->mnBytesInFreeLists);
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  +- Total Bytes Used   :0x%X\n", gpGCPoolManager->GetTotalBytesUsed());

    delete gpNonGCPoolManager;
    delete gpGCPoolManager;
}

/**
  \brief Prints the loaded SWF files of the current target as XML.
  \param bPrintImports  Also list each file's imports.
  \param bPrintExports  Also list each file's exports.
*/
// 0x83A05420
void AptPrintLoadedSWFFiles(bool bPrintImports, bool bPrintExports)
{
    AptAssertIsSimulationThread();

    if (GetTargetSim()->GetLinker())
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\n");
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<Apt_SWF_Loaded>\n");
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<Message Note=\"FileState enums are 0:Invalid, 1:Queued, 2:WaitingForData, 3:WaitingForImports, 4:Resolved, 5:Zombie, 6:Unloaded\"/>\n");
        GetTargetSim()->GetLinker()->PrintLoadedFiles(bPrintImports, bPrintExports);
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "</Apt_SWF_Loaded>\n");
    }
}

/**
  \brief Allocates from the non-GC pool and keeps the size in front of the block, so the block can
  be freed without it.
  \param size  Bytes wanted.
  \return      The block.
*/
// 0x83A054D0
void *AptNonGCAllocSaveSize(unsigned int size)
{
    unsigned int *x = (unsigned int *)gpNonGCPoolManager->SizeVerifyAllocate(size + 4);
    x[0] = size;
    return &x[1];
}

/**
  \brief Frees a block from AptNonGCAllocSaveSize (the size is in front of it).
  \param p  The block.
*/
// 0x83A05510
void AptNonGCFreeSavedSize(void *p)
{
    unsigned int *x = (unsigned int *)p;
    gpNonGCPoolManager->SizeVerifyDeallocate(x - 1, *(x - 1) + 4);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Initialization, extensions
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief The initialization the update and the render share (whichever runs first does it): the
  animation target's static data, the string callbacks and pool, the vector of deferred releases.
  \param pAptInitParms  The initialization parameters.
*/
// 0x83A0C6B0
void AptCommonInitialize(const AptInitParmsT *pAptInitParms)
{
    gbCommonInitialized = 1;

    AptAnimationTarget::SetupStaticData(*pAptInitParms);
    EAStringC::MemInitialize(&gAptFuncs);
    StringPool::Initialize(pAptInitParms->iStringPoolSize);
    gpValuesToRelease = new AptValueVector(pAptInitParms->iDeferedVectorSize);
}

/// Frees the game's string assets of every text field of the current animation.
// 0x83A0C778
void AptDeallocateAllStrings()
{
    AptAssertIsSimulationThread();

    if (GetTargetSim()->GetAnimationTarget())
    {
        GetTargetSim()->GetAnimationTarget()->GetDisplayList()->DeallocAssetStringRecursive();
    }
}

/// Initializes the render side, on the render thread: the common part if the update has not done
/// it, the clip stack, the render thread id and the queue of textures to free.
// 0x83A12000
void AptRenderInitialize()
{
#line 649
    APT_ASSERT(!gbRenderInitialized);

    if (!gbCommonInitialized)
    {
        AptCommonInitialize(&gAptInitParms);
    }

    AptMath::ClipStackInit(128);
    gbRenderInitialized = 1;
    AptSetRenderThreadID();

    gpFreeTextureArray = (void **)gpNonGCPoolManager->SizeVerifyAllocate(sizeof(void *) * gnMaxFreeTextureArrSize);
}

/**
  \brief Removes an extension object from the global extension object.
  \param pExtObject  The object (registered by AptRegisterExtension).
*/
// 0x83A120D8
void AptUnRegisterExtension(AptExtObject *pExtObject)
{
    AptAssertIsSimulationThread();

#line 2710
    APT_ASSERT(pExtObject != NULL);
    EAStringC sObjName(pExtObject->GetName());

    // Keep the object alive while the hash lets go of it.
    pExtObject->AddRef();
#line 2719
    APT_ASSERT(NULL != gpGlobalExtensionObject->Lookup(&sObjName));
    gpGlobalExtensionObject->UnSet(&sObjName);
    pExtObject->Release();
}

/**
  \brief Removes the extension object of that name from the global extension object.
  \param pExtObjectName  The name it was registered under.
*/
// 0x83A121E8
void AptUnRegisterExtension(const char *pExtObjectName)
{
    AptAssertIsSimulationThread();

#line 2748
    APT_ASSERT(pExtObjectName != NULL);
    EAStringC sObjName(pExtObjectName);

    // Keep the object alive while the hash lets go of it.
    AptValue *pExtObject = gpGlobalExtensionObject->Lookup(&sObjName);
    pExtObject->AddRef();
#line 2756
    APT_ASSERT(NULL != gpGlobalExtensionObject->Lookup(&sObjName));
    gpGlobalExtensionObject->UnSet(&sObjName);
    pExtObject->Release();
}

/// Marks everything the library references for the garbage collector: every target's animation
/// target, and the classes registered with Object.registerClass.
// 0x83A122F8
void AptRegisterGlobalReferences()
{
    AptAssertIsSimulationThread();

    AptTarget *pTmp = gpDefualtTarget;
    while (pTmp)
    {
        pTmp->GetAnimationTarget()->RegisterReferences();
        pTmp = pTmp->GetNext();
    }

    // gpObjRegistrationHash only exists once a class has been registered.
    if (gpObjRegistrationHash)
    {
        gpObjRegistrationHash->RegisterReferences(NULL, "Object.registerClass::");
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Loading, rendering
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Starts loading an animation file without showing it (AptIsFileLoaded tells when it is in).
  \param szBaseName  The file name.
  \return            The file.
*/
// 0x83A19F28
AptFilePtr AptPreloadAnimation(const char *szBaseName)
{
    AptAssertIsSimulationThread();
    return GetTargetSim()->GetLoader()->Load(EAStringC(szBaseName));
}

/**
  \brief Renders the current render target (render thread): frees the textures the simulation
  released, cleans the render tree managers queued for it, then draws the render tree of the
  render tick, which advances by \a nDeltaTime but stays behind the update tick.
  \param nDeltaTime   Ticks since the last render.
  \param eAnimLevels  The levels to draw.
*/
// 0x83A19FB8
static void _AptInternalRender(unsigned int nDeltaTime, AptAnimLevelE eAnimLevels)
{
#line 1901
    APT_ASSERT(gbRenderInitialized);

    if (!GetTargetRender()->GetAnimationTarget())
        return;

    if (gnCurrFreeTexture)
    {
        gAptFreeTextureMutex.Lock();
        for (unsigned int i = 0; i < gnCurrFreeTexture; i++)
        {
            gAptFuncs.pfnFreeTexture(gpFreeTextureArray[i]);
            gpFreeTextureArray[i] = NULL;
        }
        gnCurrFreeTexture = 0;
        gAptFreeTextureMutex.Unlock();
    }

    if (!gRenderManagerQueue.IsEmpty())
    {
        gRenderManagerQueue.Clean();
    }

    AptMath::ClipStackPushUnit();

    // The render may only draw ticks the update has finished (compared as a difference, safe
    // across wrap-around).
    int nRenderTick = gnCurrRenderTick + nDeltaTime;
    if (nRenderTick - gnCurrUpdateTick >= 0)
    {
        nRenderTick = gnCurrUpdateTick - 1;
    }
    gnCurrRenderTick = nRenderTick;

    AptRenderItem *pRoot = GetTargetRender()->GetRenderManager()->Render_GetRoot(nRenderTick);
    if (pRoot)
    {
        AptDecoupleTreeTraversal(pRoot, nRenderTick, gpRenderingContext, AptMaskRenderOperation_None, 0, eAnimLevels, true);
    }

    AptMath::ClipStackPop();
#line 1992
    APT_ASSERT(AptMath::ClipStackIsEmpty());
}

/**
  \brief Renders the current render target on the render thread.
  \param nDeltaTime   Ticks since the last render.
  \param eAnimLevels  The levels to draw.
*/
// 0x83A1A148
void AptRender(unsigned int nDeltaTime, AptAnimLevelE eAnimLevels)
{
    AptAssertIsRenderThread();
    SetTLSTarget(GetTargetRender());
    _AptInternalRender(nDeltaTime, eAnimLevels);
}

/**
  \brief Adds a C++ extension object to the global extension object under its name (its members
  are set up by its Initialize).
  \param pExtObject  The object.
*/
// 0x83A1F270
void AptRegisterExtension(AptExtObject *pExtObject)
{
#line 2673
    APT_ASSERT(pExtObject != NULL);
    EAStringC sObjName(pExtObject->GetName());
    pExtObject->Initialize();
#line 2681
    APT_ASSERT(NULL == gpGlobalExtensionObject->Lookup(&sObjName));
    gpGlobalExtensionObject->Set(&sObjName, pExtObject);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Zombies, loading, levels
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Releases the zombie animations nothing references from outside any more (or all of them
  when cleaning): the animation leaves the zombie vector, its file is released (also its character,
  when this was the file's last reference), and the garbage collector takes the rest.
  \param bClean  True to release every zombie, referenced or not.
*/
// 0x83A289D8
void AptUpdateZombieVector(bool bClean)
{
    AptAssertIsSimulationThread();

    if (gpZombieVector == NULL)
    {
        return;
    }

    int nNumVals = gpZombieVector->GetNumValues() - 1;
    for (int i = nNumVals; i >= 0; i--)
    {
        // A previous iteration may have freed elements of the zombie vector.
        if (gpZombieVector->GetNumValues() <= i)
        {
            break;
        }
        AptCIH *pCIH = gpZombieVector->GetAt(i)->c_cih(true);
        if (pCIH->GetCIHState() == AptCIH::AptCIHState_Zombie && (bClean || pCIH->GetZombieCount() == 0))
        {
            gpZombieVector->RemoveAt(i);
            if (pCIH->GetCharacterInst() == NULL)
            {
                // The CIH is cleared out already.
                continue;
            }
            AptCharacterAnimationInst *pAnimation = pCIH->GetAnimationInst();
            pCIH->SetCIHState(AptCIH::AptCIHState_Normal);
            pAnimation->mpFile.Get()->setState(AptFile::Resolved);

            // The handler gets the address of the instance name string object, not its text
            // (binary bug, kept).
            if (bClean == false && pAnimation->mpFile.Get()->mRefCount > 2)
            {
                // Something else holds the animation's file (it was loaded again): only the
                // zombie sprite goes.
                AptDebuggerPrint(kAptDebugMsgWarningLvl, "WARNING :: ZOMBIE SPRITE[%x  name = %s  file = %s.swf  size = %d bytes] NO LONGER HAS EXTERNAL FUNCTION REFERENCES, REMOVING SPRITE FROM MEMORY NOW\n",
                                 pCIH,
                                 pCIH->GetInstanceName().c_str(),
                                 pAnimation->mpFile.Get()->GetName().c_str(),
                                 pAnimation->mpFile.Get()->GetFileSize());
                if (gAptFuncs.pfnHandleZombieState != NULL)
                    gAptFuncs.pfnHandleZombieState(false, true, (const char *)&pCIH->GetInstanceName(), pAnimation->mpFile.Get()->GetName().c_str());
                pAnimation->mpFile = AptFilePtr(0);
            }
            else
            {
                // The zombie animation and its file can go.
                AptDebuggerPrint(kAptDebugMsgWarningLvl, "WARNING :: ANIMATION[%x  name = %s  file = %s.swf  size = %d bytes] NO LONGER HAS EXTERNAL FUNCTION REFERENCES, REMOVING FILE FROM MEMORY NOW\n",
                                 pCIH,
                                 pCIH->GetInstanceName().c_str(),
                                 pAnimation->mpFile.Get()->GetName().c_str(),
                                 pAnimation->mpFile.Get()->GetFileSize());
                if (gAptFuncs.pfnHandleZombieState != NULL)
                    gAptFuncs.pfnHandleZombieState(false, true, (const char *)&pCIH->GetInstanceName(), pAnimation->mpFile.Get()->GetName().c_str());

                // The last reference to the file frees it and its characters: the render item
                // must not keep pointing at the character.
                bool bLastRef = pAnimation->mpFile.Get()->mRefCount == 1;
                pAnimation->mpFile = AptFilePtr(0);
                if (bLastRef)
                {
                    pAnimation->GetRenderItemWritable()->SetCharacter(NULL);
                }
            }
            AptDebuggerPrint(kAptDebugMsgWarningLvl,
                             "           REFER TO THIS LINK FOR MORE INFORMATION [http://globaltechdocs.ea.com/MediaWiki/index.php?title=Apt:External_function_references].  EVALUATION OF YOUR SWF FILES IS HIGHLY RECOMMENDED\n");

            pCIH->setGCRoot(0);
            pCIH->DestroyGCPointers();

            // The garbage collector removes the zombie sprite cleanly.
            AptPartialGarbageCollection();
        }
    }
}

/**
  \brief Cancels the preload of an animation (AptPreloadAnimation).
  \param szBaseName  The file name.
*/
// 0x83A2A1F8
void AptCancelPreloadedAnimation(const char *szBaseName)
{
    AptAssertIsSimulationThread();
    GetTargetSim()->GetLoader()->CancelPreloadedAnimation(EAStringC(szBaseName));
}

/**
  \brief Hands the loader the data of an animation file the game has loaded asynchronously.
  \param file         The file.
  \param pData        The file's data.
  \param pConstTable  Its constant table.
  \param pUserData    The game's data for it.
*/
// 0x83A2BD38
void AptCompleteAnimationAsyncLoad(AptFilePtr file, void *pData, void *pConstTable, void *pUserData)
{
    AptAssertIsSimulationThread();
    GetTargetSim()->GetLoader()->CompleteLoad(file, pData, pConstTable, pUserData);
}

/**
  \brief The animation at a level of the root display list; an empty one is created when the level
  has none.
  \param nLevel  The level (depth in the root display list).
  \return        The animation's CIH, or NULL when there is no animation target.
*/
// 0x83A2FC28
AptCIH *_AptGetAnimationAtLevel(int nLevel)
{
    AptAssertIsSimulationThread();

    if (GetTargetSim() == NULL || (!GetTargetSim()->GetAnimationTarget() || !GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState))
    {
        return NULL;
    }

    AptCIH *pCur = GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem();

    while (pCur)
    {
        if (pCur->GetDepth() == nLevel)
        {
            return pCur;
        }
        pCur = pCur->GetDisplayListNext();
    }

    AptCIH *pEmpty = new AptCIH(NULL, NULL);

    pEmpty->SetDepth(nLevel);
    pEmpty->setGCRoot(1);
    GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->insert(nLevel, pEmpty);

    return pEmpty;
}

/**
  \brief The current frame of the animation at a level.
  \param nLevel  The level.
  \return        The frame, or -1 when the level holds no animation.
*/
// 0x83A2FD40
int AptDebugGetCurrentFrame(int nLevel)
{
    AptAssertIsSimulationThread();

    AptCIH *pCIH = _AptGetAnimationAtLevel(nLevel);
    if (pCIH && pCIH->IsAnimationInst())
    {
        return pCIH->GetAnimationInst()->mnFrame;
    }
    else
    {
        return -1;
    }
}

/**
  \brief The number of frames of the animation at a level.
  \param nLevel  The level.
  \return        The frame count, or 0 when the level is empty.
*/
// 0x83A2FDE0
int AptDebugGetNumFrames(int nLevel)
{
    AptAssertIsSimulationThread();

    AptCIH *pCIH = _AptGetAnimationAtLevel(nLevel);
    if (pCIH)
    {
        return pCIH->GetAnimationInst()->GetCharacterConst()->sprite.movie.nFrames;
    }
    else
    {
        return 0;
    }
}

/**
  \brief Whether the animation at a level is playing.
  \param nLevel  The level.
  \return        Nonzero when playing, -1 when the level holds no animation.
*/
// 0x83A2FE70
int AptDebugIsPlaying(int nLevel)
{
    AptAssertIsSimulationThread();

    AptCIH *pCIH = _AptGetAnimationAtLevel(nLevel);
    if (pCIH && pCIH->IsAnimationInst())
    {
        return pCIH->GetIsPlaying();
    }
    else
    {
        return -1;
    }
}

/**
  \brief Initializes Apt: the update side, then the render side (both on the calling thread).
  \param pAptInitParms         The initialization parameters, or NULL for the defaults.
  \param bCreateDefaultTarget  Whether to create the default target.
*/
// 0x83A396E0
void AptInitialize(const AptInitParmsT *pAptInitParms, bool bCreateDefaultTarget)
{
    AptUpdateInitialize(pAptInitParms, bCreateDefaultTarget);
    AptRenderInitialize();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Update initialization, reset
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Initializes the update side, on the simulation thread: takes the parameters (the defaults
  when none are given), checks the application's callbacks, sets up the common part if the render
  has not, the zombie vector, the values, the action interpreter, the saved-input checkpoints
  and, if asked, the default target.
  \param pAptInitParms         The initialization parameters, or NULL for the defaults.
  \param bCreateDefaultTarget  Whether to create the default target (else the application creates
                               its targets with AptCreateTargetInstance).
*/
// 0x83A326D0
void AptUpdateInitialize(const AptInitParmsT *pAptInitParms, bool bCreateDefaultTarget)
{
#line 459
    APT_ASSERT(!gbUpdateInitialized);
    AptSetSimulationThreadID();

    AptInitParmsT defParms;
    const AptInitParmsT &initParms = (pAptInitParms) ? (*pAptInitParms) : defParms;
    gAptInitParms = initParms;

#line 467
    APT_ASSERT((initParms.iRegArraySize > 4) && "Register Array Size must be at least 4. Flash regularly uses these");

    if (gstrTempString.IsValid() == false)
    {
        gstrTempString.Validate();
    }
    bDefaultMouseWheel = false;
    bPrintZombieReferences = initParms.bPrintZombieDump;

#line 481
    APT_ASSERT(gAptFuncs.pfnMemAlloc);
    APT_ASSERT(gAptFuncs.pfnMemFree);
    if (gAptFuncs.pfnMemFreeSize == 0)
    {
        gAptFuncs.pfnMemFreeSize = _passthruToMemFree;
    }
    APT_ASSERT(gAptFuncs.pfnSetBackgroundColour);
    APT_ASSERT(gAptFuncs.pfnDebugPrint);
    APT_ASSERT(gAptFuncs.pfnDebugAddSavedInput);
    APT_ASSERT(gAptFuncs.pfnDebugSetScreenGrabPending);
    APT_ASSERT(gAptFuncs.pfnLoadAnimation);
    APT_ASSERT(gAptFuncs.pfnFreeConstantTable);
    APT_ASSERT(gAptFuncs.pfnFreeAnimation);
    APT_ASSERT(gAptFuncs.pfnCommand);
    APT_ASSERT(gAptFuncs.pfnLoadVariables);
    APT_ASSERT(gAptFuncs.pfnSetExternVariable);
    APT_ASSERT(gAptFuncs.pfnGetExternVariable);
    APT_ASSERT(gAptFuncs.pfnAllocateString);
    APT_ASSERT(gAptFuncs.pfnDeallocateString);
    APT_ASSERT(gAptFuncs.pfnDrawString);
#if defined(APT_USE_SOUND_OBJECT)
    APT_ASSERT(gAptFuncs.pfnLoadSound);
    APT_ASSERT(gAptFuncs.pfnFreeSound);
    APT_ASSERT(gAptFuncs.pfnStartSound);
    APT_ASSERT(gAptFuncs.pfnStartSoundStream);
#endif
    APT_ASSERT(gAptFuncs.pfnLoadTexture);
    APT_ASSERT(gAptFuncs.pfnFreeTexture);
    APT_ASSERT(gAptFuncs.pfnBindTexture);
    APT_ASSERT(gAptFuncs.pfnSetVertexMatrix);
    APT_ASSERT(gAptFuncs.pfnSetColourTransform);
    APT_ASSERT(gAptFuncs.pfnLoadRenderingUnit);
    APT_ASSERT(gAptFuncs.pfnFreeRenderingUnit);
    APT_ASSERT(gAptFuncs.pfnDrawRenderingUnit);
    APT_ASSERT(gAptFuncs.pfnCustomControlRender);
    APT_ASSERT(gAptFuncs.pfnGetStageHeight);
    APT_ASSERT(gAptFuncs.pfnGetStageWidth);

    AptInitializeGC();

    if (!gbCommonInitialized)
    {
        AptCommonInitialize(&gAptInitParms);
    }

    if (initParms.iZombieVectorSize == 0)
    {
        gpZombieVector = NULL;
    }
    else
    {
        gpZombieVector = new AptValueVector(initParms.iZombieVectorSize);
    }

    // The values (gpUndefinedValue and the other shared ones) before any CIH is created.
    AptValueInitialize();
    gAptActionInterpreter.initialize(initParms);

    gpSavedInputCheckpoints = new AptSavedInputCheckpoints();

    if (bCreateDefaultTarget)
    {
        // The binary passes the caller's pointer here, not &gAptInitParms (NULL when the defaults
        // are used).
        gpDefualtTarget = new AptTarget(pAptInitParms);
        gpCurrentTargetSim = gpDefualtTarget;
        gpCurrentTargetRender = gpDefualtTarget;
        SetTLSTarget(gpDefualtTarget);
    }
    else
    {
        gpDefualtTarget = NULL;
        gpCurrentTargetSim = NULL;
        gpCurrentTargetRender = NULL;
    }

    gbUpdateInitialized = 1;
}

/**
  \brief A soft shutdown: clears the display list, the globals and the values and makes Apt as if
  it had just started, without AptInitialize. The pools keep their sizes; a new default target is
  created with the parameters of the initialization.
*/
// 0x83A32DB0
void AptReset()
{
#line 730
    APT_ASSERT(GetTarget()->GetAnimationTarget());

    gAptActionInterpreter.bShutDown = true;
    AptScriptFunctionBase::ShutdownStaticData();
    GetTarget()->GetAnimationTarget()->PreDestroy();

    AptUpdateZombieVector(true);

    GetTarget()->Shutdown();
    delete gpSavedInputCheckpoints;

    AptValueShutdown(true);
    CleanAllNativeFunctions();

    AptGC::CleanAll();
    AptValueShutdownRemaining();

    // Only after the garbage collection.
    gpValuesToRelease->ReleaseValues();

    gpDefualtTarget = new AptTarget(&gAptInitParms);
    gpCurrentTargetSim = gpDefualtTarget;
    gpCurrentTargetRender = gpDefualtTarget;
    SetTLSTarget(gpDefualtTarget);

    GetTarget()->GetAnimationTarget()->GetDisplayList()->pState = new AptDisplayListState();
    AptValueInitialize();
    AptScriptFunctionBase::InitializeStaticData(gAptInitParms);

    GetTarget()->Reset();
    gpSavedInputCheckpoints = new AptSavedInputCheckpoints();

    GetTarget()->GetAnimationTarget()->Reset();
    gAptActionInterpreter.bShutDown = false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Shutdown, internal variables
////////////////////////////////////////////////////////////////////////////////////////////////////

/// The shutdown the update and the render share, done by whichever shuts down last: the calling
/// thread takes over both thread ids; the default target, the remaining values, strings and
/// pools go.
// 0x83A33070
void AptCommonShutdown()
{
    AptSetRenderThreadID();
    AptSetSimulationThreadID();

    gbRenderInitialized = 0;

    AptAnimationTarget::CleanupStaticData();

    if (gpDefualtTarget)
    {
        delete gpDefualtTarget;
    }
    gpDefualtTarget = NULL;
    gpCurrentTargetSim = NULL;
    gpCurrentTargetRender = NULL;

#line 971
    APT_ASSERT(nTargetsCreated == 0 && "Forgot to remove some AptTargetInstance's");
    SetTLSTarget(gpDefualtTarget);

    AptValueShutdownRemaining();

    gstrTempString.Clear();
    StringPool::Teardown();

    gpValuesToRelease->ReleaseValues();
    delete gpValuesToRelease;
    gpValuesToRelease = NULL;

    AptInteger::ClearPool();
    AptFloat::ClearPool();
    StringPool::ClearTemporaryPool();
    EAStringC::MemUninitialize();

    gbCommonInitialized = 0;
}

/**
  \brief Shuts Apt down: the update side, then the render side, and clears the common
         initialization flag.
  \param bQuiet  Nonzero to skip the leak report.
*/
// 0x83A3D588
void AptShutdown(int bQuiet)
{
    AptUpdateShutdown(bQuiet);
    AptRenderShutdown();
    gbCommonInitialized = 0;
}

/**
  \brief Shuts the update down: the native functions, the default target's movies, the values,
  the zombies, the saved-input checkpoints, every garbage-collected value, the action
  interpreter, and the common part when the render is shut down already.
  \param bQuiet  Nonzero to skip the leak report of AptValueShutdown.
*/
// 0x83A39708
void AptUpdateShutdown(int bQuiet)
{
#line 823
    APT_ASSERT(gbUpdateInitialized);

    gAptActionInterpreter.bShutDown = true;
    gbUpdateInitialized = 0;

    // The native functions go before the garbage collection.
    CleanAllNativeFunctions();

    gpCurrentTargetSim = gpDefualtTarget;
    gpCurrentTargetRender = gpDefualtTarget;

    if (gpDefualtTarget)
    {
        APT_SETUP_SIM_TARGET_STATES(gpDefualtTarget);
        APT_SETUP_RENDER_TARGET_STATES(gpDefualtTarget);
        gpDefualtTarget->GetAnimationTarget()->PreDestroy();
        gpDefualtTarget->GetAnimationTarget()->CleanRemList();
        APT_TEARDOWN_RENDER_TARGET_STATES;
        APT_TEARDOWN_SIM_TARGET_STATES;
    }

    AptValueShutdown(bQuiet);
    AptUpdateZombieVector(true);

    delete gpSavedInputCheckpoints;
    gpSavedInputCheckpoints = NULL;

    AptGC::CleanAll();

    // Only after the garbage collection.
    gpValuesToRelease->ReleaseValues();

    if (gpZombieVector != NULL)
    {
        delete gpZombieVector;
    }
    gpZombieVector = NULL;

    gAptActionInterpreter.shutdown();

    if (gbRenderInitialized == 0)
    {
        // The render is shut down already: the update is the last, it cleans up the rest.
        AptCommonShutdown();
    }
}

/// Shuts the render down: the clip stack, the common part when the update is shut down already,
/// and the queue of textures to free (freeing those still queued).
// 0x83A398D8
void AptRenderShutdown()
{
#line 901
    APT_ASSERT(gbRenderInitialized);

    gbRenderInitialized = 0;
    AptMath::ClipStackShutdown();

    if (gbUpdateInitialized == 0)
    {
        AptCommonShutdown();
    }

    if (gnCurrFreeTexture)
    {
        gAptFreeTextureMutex.Lock();
        for (unsigned int i = 0; i < gnCurrFreeTexture; i++)
        {
            gAptFuncs.pfnFreeTexture(gpFreeTextureArray[i]);
            gpFreeTextureArray[i] = NULL;
        }
        gnCurrFreeTexture = 0;
        gAptFreeTextureMutex.Unlock();
    }

    gpNonGCPoolManager->SizeVerifyDeallocate(gpFreeTextureArray, sizeof(void *) * gnMaxFreeTextureArrSize);
    gpFreeTextureArray = NULL;
    gnCurrFreeTexture = 0;
}

/**
  \brief Loads an animation into a target (a level "_levelN" or a movie clip path); ".swf" is
  appended to the name when missing.
  \param szBaseName  The file name.
  \param szTarget    Where to load it.
*/
// 0x83A39A28
void AptLoadAnimation(const char *szBaseName, const char *szTarget)
{
    AptAssertIsSimulationThread();

#line 1359
    APT_ASSERT(gbUpdateInitialized);

    EAStringC sTarget(szTarget);
#line 1362
    APT_ASSERT(sTarget != AptNativeString("#import") && "Please use AptPreloadFile instead of a target of '#import' now.");

    // Each animation can only have one background colour; a new animation may set it again.
    gbBackgroundColorSet = false;

    EAStringC fileName(szBaseName);
    fileName.EndWithRemoveIgnoreCase(".swf");

    GetTargetSim()->GetLinker()->Load(fileName, sTarget);
}

/**
  \brief Sets an ActionScript variable of the root animation (level 0) to a string.
  \param szName   The variable.
  \param szValue  The value.
*/
// 0x83A39B80
void AptSetInternalVariable(const char *szName, const char *szValue)
{
    AptAssertIsSimulationThread();

    AptString *pStr = AptString::Create();
    pStr->AddRef();
    pStr->cpy(szValue);
    EAStringC strName(szName);
    gAptActionInterpreter.setVariable(_AptGetAnimationAtLevel(0), NULL, &strName, pStr);
    pStr->Release();
}

/**
  \brief Reads an ActionScript variable of the root animation (level 0) as text.
  \param szName   The variable.
  \param szValue  Receives the value.
*/
// 0x83A39C88
void AptGetInternalVariable(const char *szName, char *szValue)
{
    AptAssertIsSimulationThread();

    EAStringC strName(szName);
    AptValue *pVal = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &strName);
    pVal->AddRef();
    pVal->toString(szValue);
    pVal->Release();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Calling ActionScript
////////////////////////////////////////////////////////////////////////////////////////////////////

// APT_ARRAYSIZE (number of elements of an array, as an int) is in _Apt.h: AptNativeHash.cpp
// uses it too.


/**
  \brief Calls an ActionScript function as a member of an object: pushes the arguments (last
  first), looks the function up on the object, calls it with the script functions' static state
  saved, and pops the result.
  \param szName         The function's name.
  \param szReturnValue  Receives the result as text, or NULL.
  \param pThis          The object, or NULL for the root animation (level 0).
  \param nNumParams     Number of arguments.
  \param apArguments    The arguments.
*/
// 0x83A39D60
void AptCallMemberFunctionInternal(const char *szName, char *szReturnValue, AptValue *pThis, int nNumParams, AptValue **apArguments)
{
    if (!pThis)
    {
        pThis = _AptGetAnimationAtLevel(0);
#line 2168
        APT_ASSERT(pThis);
    }

    for (int i = nNumParams - 1; i >= 0; i--)
    {
        gAptActionInterpreter.stackPush(apArguments[i]);
    }
    AptNativeString strName(szName);
    AptValue *pFuncValue = gAptActionInterpreter.getVariable(pThis, 0, &strName, 1);

    // Save the script functions' state over the call.
    void *pFuncState = AptScriptFunctionBase::PushStaticData();
    gAptActionInterpreter.callFunction(pThis, pFuncValue, nNumParams, NULL, NULL);
    AptScriptFunctionBase::PopStaticData(pFuncState);

    if (szReturnValue)
    {
        AptValue *pVal = gAptActionInterpreter.stackAt(0);
        pVal->toString(szReturnValue);
    }
    gAptActionInterpreter.stackPop();
}

/**
  \brief Calls an ActionScript function as a member of the object a path names.
  \param szName         The function's name.
  \param szReturnValue  Receives the result as text, or NULL.
  \param szThisObject   The path of the object, or NULL for the root animation.
  \param nNumParams     Number of arguments.
  \param apArguments    The arguments.
*/
// 0x83A39EC8
void AptCallFunctionInternal(const char *szName, char *szReturnValue, const char *szThisObject, int nNumParams, AptValue **apArguments)
{
    AptValue *pThis = 0;
    if (szThisObject != 0)
    {
        AptNativeString strObject(szThisObject);
        pThis = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), 0, &strObject, 1);
    }
    AptCallMemberFunctionInternal(szName, szReturnValue, pThis, nNumParams, apArguments);
}

/**
  \brief AptCallFunction with the arguments in a va_list: each is a C string, passed as an
  ActionScript string.
  \param szName         The function's name.
  \param szReturnValue  Receives the result as text, or NULL.
  \param szThisObject   The path of the object, or NULL for the root animation.
  \param nNumParams     Number of arguments (fewer than 32).
  \param varargs        The arguments (const char *).
*/
// 0x83A39F60
void AptCallFunctionV(const char *szName, char *szReturnValue, const char *szThisObject, int nNumParams, va_list &varargs)
{
    AptAssertIsSimulationThread();

    AptValue *apStrings[32];
#line 2218
    APT_ASSERT(nNumParams >= 0 && nNumParams < APT_ARRAYSIZE(apStrings));
    for (int i = 0; i < nNumParams; i++)
    {
        apStrings[i] = AptString::Create(va_arg(varargs, char *));
    }
    AptCallFunctionInternal(szName, szReturnValue, szThisObject, nNumParams, apStrings);
}

/**
  \brief Calls an ActionScript function with C string arguments.
  \param szName         The function's name.
  \param szReturnValue  Receives the result as text, or NULL.
  \param szThisObject   The path of the object, or NULL for the root animation.
  \param nNumParams     Number of arguments (fewer than 32), then the arguments (const char *).
*/
// 0x83A3A0A0
void AptCallFunction(const char *szName, char *szReturnValue, const char *szThisObject, int nNumParams, ...)
{
    AptAssertIsSimulationThread();

    va_list varargs;
    va_start(varargs, nNumParams);
    AptCallFunctionV(szName, szReturnValue, szThisObject, nNumParams, varargs);
    va_end(varargs);
}

#if defined(SK8_PC)
// PC port: calls a method on every movie clip that holds a string member, with that member as the argument
// (the button prompts' live switch, sk8/code/fe/pc_prompts.cpp: button_item.SetButtonType(this.mButtonImage)
// attaches the Xbox_ or PS3_ symbol of _global.PlatformCurrent again). The clips are collected over the display
// lists first and called afterwards, because the calls change the display lists.
namespace {

enum { kPCMaxMemberCalls = 512 };

struct PCMemberCalls
{
    const EAStringC *pMember;
    AptCIH *apFound[kPCMaxMemberCalls];
    int nFound;
};

PCMemberCalls *gpPCMemberCalls;

unsigned int PCCollectMemberHolders(AptCIH *pCIH, void *)
{
    PCMemberCalls &c = *gpPCMemberCalls;
    if (c.nFound < kPCMaxMemberCalls && pCIH->IsSpriteInstBase())
    {
        AptNativeHash *pHash = pCIH->GetSpriteInstBase()->GetNativeHash();
        AptValue *pValue = pHash ? pHash->Lookup(c.pMember) : NULL;
        if (pValue && pValue->isString())
        {
            pCIH->AddRef();
            c.apFound[c.nFound++] = pCIH;
        }
    }
    return 1;   // as the print walks: the clips' generalised-process flags are set, not cleared
}

} // namespace

int AptPCCallMethodWithMember(const char *szMethod, const char *szMember)
{
    AptAssertIsSimulationThread();

    if (GetTargetSim() == NULL || !GetTargetSim()->GetAnimationTarget())
        return 0;

    EAStringC strMember(szMember);
    PCMemberCalls *pCalls = new PCMemberCalls;
    pCalls->pMember = &strMember;
    pCalls->nFound = 0;
    gpPCMemberCalls = pCalls;

    unsigned int (*pOldValue)(AptCIH *pCIH, void *pVoid) = AptCIH::sCIHProcessCb;
    bool bOldEarlyReturn = AptCIH::bEarlyReturn;
    AptCIH::bEarlyReturn = false;
    AptCIH::sCIHProcessCb = PCCollectMemberHolders;
    AptDisplayList::GeneralisedProcess(GetTargetSim()->GetAnimationTarget()->GetDisplayList(), NULL, AptAnimLevel_ALL, true);
    AptCIH::sCIHProcessCb = pOldValue;
    AptCIH::bEarlyReturn = bOldEarlyReturn;
    gpPCMemberCalls = NULL;

    int nCalled = 0;
    AptNativeString strMethod(szMethod);
    for (int i = 0; i < pCalls->nFound; ++i)
    {
        AptCIH *pCIH = pCalls->apFound[i];
        AptNativeHash *pHash = pCIH->IsSpriteInstBase() ? pCIH->GetSpriteInstBase()->GetNativeHash() : NULL;
        AptValue *pValue = pHash ? pHash->Lookup(&strMember) : NULL;
        AptValue *pFunc = pValue && pValue->isString() ? gAptActionInterpreter.getVariable(pCIH, 0, &strMethod, 1) : NULL;
        if (pFunc && (pFunc->isScriptFunction() || pFunc->isNativeFunction()))
        {
            char szArg[256];
            pValue->toString(szArg);
            AptValue *apArgs[1] = {AptString::Create(szArg)};
            AptCallMemberFunctionInternal(szMethod, NULL, pCIH, 1, apArgs);
            ++nCalled;
        }
        pCIH->Release();
    }
    delete pCalls;
    return nCalled;
}
#endif

/**
  \brief AptCallFunctionOpti with the arguments in a va_list: each is an AptValue.
  \param szName         The function's name.
  \param szReturnValue  Receives the result as text, or NULL.
  \param szThisObject   The path of the object, or NULL for the root animation.
  \param nNumParams     Number of arguments (fewer than 32).
  \param varargs        The arguments (AptValue *).
*/
// 0x83A3A130
void AptCallFunctionVOpti(const char *szName, char *szReturnValue, const char *szThisObject, int nNumParams, va_list &varargs)
{
    AptAssertIsSimulationThread();

    AptValue *apValues[32];
#line 2242
    APT_ASSERT(nNumParams >= 0 && nNumParams < APT_ARRAYSIZE(apValues));
    for (int i = 0; i < nNumParams; i++)
    {
        apValues[i] = va_arg(varargs, AptValue *);
    }
    AptCallFunctionInternal(szName, szReturnValue, szThisObject, nNumParams, apValues);
}

/**
  \brief Calls an ActionScript function with AptValue arguments.
  \param szName         The function's name.
  \param szReturnValue  Receives the result as text, or NULL.
  \param szThisObject   The path of the object, or NULL for the root animation.
  \param nNumParams     Number of arguments (fewer than 32), then the arguments (AptValue *).
*/
// 0x83A3A270
void AptCallFunctionOpti(const char *szName, char *szReturnValue, const char *szThisObject, int nNumParams, ...)
{
    AptAssertIsSimulationThread();

    va_list varargs;
    va_start(varargs, nNumParams);
    AptCallFunctionVOpti(szName, szReturnValue, szThisObject, nNumParams, varargs);
    va_end(varargs);
}

/**
  \brief AptCallMemberFunction with the arguments in a va_list.
  \param szName         The function's name.
  \param szReturnValue  Receives the result as text, or NULL.
  \param pThis          The object, or NULL for the root animation.
  \param nNumParams     Number of arguments (fewer than 32).
  \param varargs        The arguments (AptValue *).
*/
// 0x83A3A300
void AptCallMemberFunctionV(const char *szName, char *szReturnValue, AptValue *pThis, int nNumParams, va_list &varargs)
{
    AptAssertIsSimulationThread();

    AptValue *apValues[32];
#line 2265
    APT_ASSERT(nNumParams >= 0 && nNumParams < APT_ARRAYSIZE(apValues));
    for (int i = 0; i < nNumParams; i++)
    {
        apValues[i] = va_arg(varargs, AptValue *);
    }
    AptCallMemberFunctionInternal(szName, szReturnValue, pThis, nNumParams, apValues);
}

/**
  \brief Calls an ActionScript function as a member of an object, with AptValue arguments.
  \param szName         The function's name.
  \param szReturnValue  Receives the result as text, or NULL.
  \param pThis          The object, or NULL for the root animation.
  \param nNumParams     Number of arguments (fewer than 32), then the arguments (AptValue *).
*/
// 0x83A3A3E0
void AptCallMemberFunction(const char *szName, char *szReturnValue, AptValue *pThis, int nNumParams, ...)
{
    AptAssertIsSimulationThread();

    va_list varargs;
    va_start(varargs, nNumParams);
    AptCallMemberFunctionV(szName, szReturnValue, pThis, nNumParams, varargs);
    va_end(varargs);
}

/**
  \brief Restricts input to the movie clip a path names and its children.
  \param szRoot  The path, or NULL to remove the restriction.
  \return        False when the path names no movie clip.
*/
// 0x83A3A470
bool AptSetInputRoot(const char *szRoot)
{
    AptAssertIsSimulationThread();

    if (szRoot == 0)
    {
        GetTargetSim()->GetAnimationTarget()->SetInputMask(0);
        return true;
    }

    // Find the CIH the path names; fail when there is none.
    AptNativeString strRoot(szRoot);
    AptValue *pTarget = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &strRoot);
    if (pTarget == 0 || !(pTarget->isCIH(false)))
    {
        return false;
    }

    GetTargetSim()->GetAnimationTarget()->SetInputMask(pTarget->c_cih(false));
    return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Update
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Runs the frames of the root animation that \a nDeltaTime (plus the time left over from the
  last update) covers: interval timers, the display list, the actions, the inputs and the linker
  for each frame; then, if a frame ran, the text, custom control and mask passes over the display
  list, and the update tick advances while it is less than \a nMaxFramesAhead frames ahead of the
  render tick.
  \param nDeltaTime       Milliseconds since the last update.
  \param eAnimLevels      The levels to update.
  \param nMaxFramesAhead  How many frames the update may run ahead of the render.
  \return                 Nonzero when at least one frame ran.
*/
// 0x83A40FC8 (a file static; name as Skate 2 apt.cpp)
static int _tick(unsigned int nDeltaTime, AptAnimLevelE eAnimLevels, int nMaxFramesAhead)
{
    int bAdvancedFrame = 0;

    AptAnimationTarget *pAnimTarget = GetTargetSim()->GetAnimationTarget();
    AptCIH *pRootItem = GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem();

    if (!pRootItem->IsAnimationInst())
    {
        return bAdvancedFrame;
    }

    AptCharacterAnimationInst *pAnimInst = pRootItem->GetAnimationInst();

    nDeltaTime += pAnimInst->mnLeftoverTime;
    unsigned int nMillisecondsPerFrame = pAnimInst->GetCharacterConst()->animation.nMillisecondsPerFrame;

    while (nDeltaTime >= nMillisecondsPerFrame)
    {
#line 1472
        APT_ASSERT(gAptActionInterpreter.stack.GetSize() == 0);

        pAnimTarget->TickIntervalTimers(nMillisecondsPerFrame);
        pAnimTarget->GetDisplayList()->tick(eAnimLevels, true);       // only the given levels
        pAnimTarget->RunActions();
        pAnimTarget->ProcessInputs();

        GetTargetSim()->GetLinker()->Update();

#line 1481
        APT_ASSERT(gAptActionInterpreter.stack.GetSize() == 0);

        nDeltaTime -= nMillisecondsPerFrame;
        gnCurTick += nMillisecondsPerFrame;

        bAdvancedFrame = 1;

        if (!pAnimTarget->GetDisplayList()->pState->GetFirstItem()->IsAnimationInst())
        {
            return bAdvancedFrame;
        }

        // Saved inputs are recorded one frame per update.
        if (gbSavedInputsEnabled)
            break;
    }

    // Check again: the root animation may have been unloaded.
    if (GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem()->IsAnimationInst())
    {
        AptCharacterAnimationInst *pRootAnimInst = GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem()->GetAnimationInst();
        pRootAnimInst->mnLeftoverTime = nDeltaTime;
    }

    if (bAdvancedFrame)
    {
        unsigned int (*pOldValue)(AptCIH *pCIH, void *pVoid) = AptCIH::sCIHProcessCb;
        AptCIH::sCIHProcessCb = AptCIH::ProcessTextInst;
        unsigned int (*pOldValue1)(AptCIH *pCIH, void *pVoid) = AptCIH::sCIHProcessCb1;
        unsigned int (*pOldValue2)(AptCIH *pCIH, void *pVoid) = AptCIH::sCIHProcessCb2;
        AptCIH::sCIHProcessCb1 = AptCIH::ProcessCustomControls;
        AptCIH::sCIHProcessCb2 = AptCIH::ProcessMaskMatricies;
        AptDisplayList::GeneralisedProcess(GetTargetSim()->GetAnimationTarget()->GetDisplayList(), NULL, eAnimLevels, true);
        AptCIH::sCIHProcessCb = pOldValue;
        AptCIH::sCIHProcessCb1 = pOldValue1;
        AptCIH::sCIHProcessCb2 = pOldValue2;

        // The render draws the ticks the update has finished: the update tick advances by a frame
        // while the render is less than nMaxFramesAhead frames behind (a signed difference, safe
        // across wrap-around).
        if ((gnCurrUpdateTick - gnCurrRenderTick) / (int)nMillisecondsPerFrame < nMaxFramesAhead)
        {
            gnCurrUpdateTick += nMillisecondsPerFrame;
        }
    }

    return bAdvancedFrame;
}

/**
  \brief Plays the recorded inputs back up to the playback tick plus \a nDeltaTime, one tick per
  frame: feeds each tick's records (inputs, checkpoints, screen grabs, custom and trigger records)
  while the animations the checkpoints wait for are loaded, then runs the frame. Stops at the end
  of the records.
  \param nDeltaTime   Ticks to play.
  \param eAnimLevels  The levels to update.
*/
// 0x83A41248 (a file static; name as Skate 2 apt.cpp)
static void _playbackSavedInputs(unsigned int nDeltaTime, AptAnimLevelE eAnimLevels = AptAnimLevel_ALL)
{
    unsigned int nTargetTime = gSIPlayback.nCurTick + nDeltaTime;
    unsigned int nTick;

    for (; gSIPlayback.pSavedInputs;)
    {
#line 1589
        APT_ASSERT(gSIPlayback.nCurTick <= nTargetTime);
        if (gSIPlayback.nCurTick == nTargetTime)
            break;

        // Make sure all the necessary animations are loaded before continuing.
        if (gpSavedInputCheckpoints->CanContinueSavedInputs())
        {
            while ((nTick = GET_UNALIGNED_U32(gSIPlayback.pCurSavedInput)) <= gSIPlayback.nCurTick)
            {
#line 1599
                APT_ASSERT(nTick == gSIPlayback.nCurTick);
                gSIPlayback.pCurSavedInput += sizeof(unsigned int);

                switch (GET_TYPE_INPUT(gSIPlayback.pCurSavedInput))
                {
                case INPUT_MOUSE:
                case INPUT_KEYBOARD:
                    {
                        unsigned int nInput = GET_UNALIGNED_U32(gSIPlayback.pCurSavedInput);
                        gSIPlayback.pCurSavedInput += 4;

                        // Re-encode the input: swap the bytes of each half, then the halves.
                        char *buf = (char *)&nInput;
                        for (int i = 0; APT_SAVEDINPUT_REVERSE_WORDS && i < 4; i += 2)
                        {
                            buf[i]     ^= buf[i + 1];
                            buf[i + 1] ^= buf[i];
                            buf[i]     ^= buf[i + 1];
                        }
                        short *buf2 = (short *)buf;
                        for (int i = 0; APT_SAVEDINPUT_REVERSE_WORDS && i < 2; i += 2)
                        {
                            buf2[i]     ^= buf2[i + 1];
                            buf2[i + 1] ^= buf2[i];
                            buf2[i]     ^= buf2[i + 1];
                        }

                        unsigned int nKeyCode = 0;
                        GET_ACTION_TYPE(nInput, nKeyCode);
                        switch (nKeyCode)
                        {
                        case AptInputType_LeftAnalogStick:
                        case AptInputType_RightAnalogStick:
                            GetTargetSim()->GetAnimationTarget()->AddAnalogInput(*((AptAnalogStickInfo *)gSIPlayback.pCurSavedInput));
                            gSIPlayback.pCurSavedInput += sizeof(AptAnalogStickInfo);
                            break;
                        default:
                            GetTargetSim()->GetAnimationTarget()->AddInput(nInput);
                            break;
                        }
                        break;
                    }
                case INPUT_CHECKPOINT:
                    {
                        char *szName = (char *)++gSIPlayback.pCurSavedInput;
                        gSIPlayback.pCurSavedInput += strlen(szName) + 1;

                        // The next record starts on a 4-byte boundary.
                        uintptr_t nTmp = (uintptr_t)gSIPlayback.pCurSavedInput;
                        if (nTmp & 0x03)
                        {
                            nTmp += 4;
                            nTmp &= ~0x03;
                        }
                        gSIPlayback.pCurSavedInput = (unsigned char *)nTmp;

                        gpSavedInputCheckpoints->Checkpoint(AptNativeString(szName));
                        break;
                    }
                case INPUT_OTHER:
                    {
                        switch (GET_OTHER_INPUT_TYPE(gSIPlayback.pCurSavedInput))
                        {
                        case INPUT_SCREENGRAB:
                            {
                                gSIPlayback.pCurSavedInput += 4;
                                // While inputs are recorded the grab happens at the normal time.
                                if (!gbSavedInputsEnabled)
                                {
                                    char szBuf[16];
                                    sprintf(szBuf, "%06d", gSIPlayback.nCurTick);
                                    gAptFuncs.pfnDebugSetScreenGrabPending(szBuf);
                                }
                                break;
                            }
                        case INPUT_CUSTOM:
                            {
                                gSIPlayback.pCurSavedInput += 2;
                                unsigned int nCustomMessageBytes = GET_UNALIGNED_U16(gSIPlayback.pCurSavedInput);
                                gSIPlayback.pCurSavedInput += 2;

#line 1691
                                APT_ASSERT(gAptFuncs.pfnCustomSavedInputHandler && "Custom Input handler found but not handler present!");

                                if (gAptFuncs.pfnCustomSavedInputHandler)
                                {
                                    gAptFuncs.pfnCustomSavedInputHandler(gSIPlayback.pCurSavedInput, nCustomMessageBytes);
                                }

                                gSIPlayback.pCurSavedInput += nCustomMessageBytes;
                                break;
                            }
                        case INPUT_TRIGGER:
                            {
                                // The analog trigger values (the key up/down inputs are records of
                                // their own).
                                AptSavedInputRecordTriggers *pTriggerInfo = (AptSavedInputRecordTriggers *)(gSIPlayback.pCurSavedInput - sizeof(unsigned int));
                                GetTargetSim()->GetAnimationTarget()->AddAnalogInput(pTriggerInfo->mAnalogTriggerInfo);
                                gSIPlayback.pCurSavedInput += (sizeof(AptSavedInputRecordTriggers) - sizeof(unsigned int));
                                break;
                            }
                        default:
#line 1715
                            APT_ASSERT(false && "Unknown Saved Input Type Reached!!!");
                        }
                        break;
                    }
                default:
#line 1721
                    APT_ASSERT(false && "Unknown Saved Input Type Reached!!!");
                    break;
                }

#line 1725
                APT_ASSERT((gSIPlayback.pCurSavedInput - gSIPlayback.pSavedInputs) <= gSIPlayback.nInputFileSize);
            }
        }
        else
        {
            // The files are not loaded yet: at least run the interval timers (one of them may be
            // what loads the file waited for).
            nTick = GET_UNALIGNED_U32(gSIPlayback.pCurSavedInput);

            int timeToSkip = nTick - gSIPlayback.nCurTick;
            timeToSkip--;

            if (timeToSkip > 0)
            {
                GetTargetSim()->GetAnimationTarget()->TickIntervalTimers(16);
            }
        }

        if ((gSIPlayback.pCurSavedInput - gSIPlayback.pSavedInputs) >= gSIPlayback.nInputFileSize)
        {
            AptDebuggerPrint(kAptDebugMsgDefaultLvl, "Playback of inputs completed.\n");
            gSIPlayback.pSavedInputs = NULL;    // the application owns this memory
            gSIPlayback.pCurSavedInput = NULL;

            if (gAptFuncs.pfnPlaySavedInputsDone != NULL)
            {
                gAptFuncs.pfnPlaySavedInputsDone(true, NULL);
            }

            if (gbSavedInputsEnabled)
            {
                AptDebuggerPrint(kAptDebugMsgDefaultLvl, "  Turning off saved inputs too.\n");
                gbSavedInputsEnabled = 0;
            }
            break;
        }

        int bCorrectAnimsLoaded = gpSavedInputCheckpoints->CanContinueSavedInputs();

        if (bCorrectAnimsLoaded
            && GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem()
            && GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem()->IsAnimationInst())
        {
            // One tick per frame; in playback the update may run far ahead of the render.
            if (_tick(1, eAnimLevels, 1024))
            {
                _addScreenGrabToSavedInputs();
            }
            gSIPlayback.nCurTick++;
        }
        else
        {
            GetTargetSim()->GetLinker()->Update();
            break;
        }
    }
}

/**
  \brief The update of the current simulation target: plays saved inputs back, or runs the root
  animation's frames (only the linker when nothing is loaded), then releases the deferred values
  and collects garbage when asked.
  \param nDeltaTime       Milliseconds since the last update.
  \param eAnimLevels      The levels to update.
  \param nMaxFramesAhead  How many frames the update may run ahead of the render.
*/
// 0x83A41710 (a file static; name as Skate 2 apt.cpp)
static void _AptInternalUpdate(unsigned int nDeltaTime, AptAnimLevelE eAnimLevels, int nMaxFramesAhead)
{
#line 1814
    APT_ASSERT(gbUpdateInitialized);

    if (gSIPlayback.pSavedInputs)
    {
        _playbackSavedInputs(nDeltaTime, eAnimLevels);
    }
    else
    {
        if (GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem() != NULL && GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem()->IsAnimationInst())
        {
            if (_tick(nDeltaTime, eAnimLevels, nMaxFramesAhead))
            {
                _addScreenGrabToSavedInputs();
            }
        }
        else
        {
            GetTargetSim()->GetLinker()->Update();

            // Nothing to run: advance the tick anyway (the first movie and the files it loads
            // need it) and drop the inputs, which have nowhere to go.
            gnCurTick++;
            GetTargetSim()->GetAnimationTarget()->SetQueuedInputsSize(0);
        }
    }

    // Release the values queued for release.
    gpValuesToRelease->ReleaseValues();

    if (gbGarbageCollectThisFrame)
    {
        AptGC::CleanUnreachable();
        gbGarbageCollectThisFrame = false;
    }

#line 1876
    APT_ASSERT(gAptActionInterpreter.stack.GetSize() == 0);
}

/**
  \brief Updates the current simulation target on the simulation thread.
  \param nDeltaTime       Milliseconds since the last update.
  \param eAnimLevels      The levels to update.
  \param nMaxFramesAhead  How many frames the update may run ahead of the render.
*/
// 0x83A41850
void AptUpdate(unsigned int nDeltaTime, AptAnimLevelE eAnimLevels, int nMaxFramesAhead)
{
    AptAssertIsSimulationThread();
    SetTLSTarget(GetTargetSim());
    _AptInternalUpdate(nDeltaTime, eAnimLevels, nMaxFramesAhead);
}
