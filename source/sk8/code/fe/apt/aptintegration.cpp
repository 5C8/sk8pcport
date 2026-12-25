// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptIntegration: creates the front end's Apt integrations, installs Apt's user callbacks and
/// drives the Apt runtime (update, render, screen preloads, ActionScript calls).

#include "aptintegration.h"

#include "aptfontintegration.h"
#include "aptloadingintegration.h"
#include "aptmovieintegration.h"
#include "aptrenderingintegration.h"
#include "aptstringintegration.h"
#include "fe/localize/languagemanager.h"
#include "fe/sk8aptvariableintegration.h"
#include "render/font/font.h"
#include "scaffold/profiling/Profile.h"

#include <string.h>
#if defined(SK8_ONLINE_ON)
#include "aptvaluefactory.h"
void AptCallFunctionOpti(const char *szName, char *szReturnValue, const char *szThisObject, int nNumParams, ...);
#endif

// The #line directives put each assert and print on the line the binary passes as __LINE__.

// gAptFuncs, Apt's table of user callbacks, is defined by Apt (Apt.cpp); SetupCustomCallbacks fills it.

// 0x841FCEA8: dynamic initializer
/// Apt skips the ActionScript trace() byte codes (AptInitParmsT::bSkipTraceBytecodes).
static cVarBoolRef kbIgnoreTraceStatements("FE", "kbIgnoreTraceStatements", "Ignore Trace Statements", true, NULL);
// 0x841FCF00: dynamic initializer
/// Collect Apt's movie clip counts every 60 updates and print them over the front end.
static cVarBoolRef kbEnableAptMetrics("FE", "kbEnableAptMetrics", "Enable Apt Metrics", false, NULL);

namespace Sk8 {
namespace FE {

/**
  \brief Creates the rendering, string, loading and movie integrations (Initialize creates the variable and font
         ones).
*/
// 0x837B44B0
AptIntegration::AptIntegration()
    : mAptMutex(NULL, true), mcInfo()
{
#line 32
    m_aptRenderingInt = new (kMemCategory_FE, "AptInt-Rendering", EA::Allocator::MEM_PERM) AptRenderingIntegration;
    XCORE_ASSERT(this->m_aptRenderingInt);

    m_aptStringInt = new (kMemCategory_FE, "AptInt-String", EA::Allocator::MEM_PERM) AptStringIntegration;
    XCORE_ASSERT(this->m_aptStringInt);

    m_aptLoadingInt = new (kMemCategory_FE, "AptInt-Loading", EA::Allocator::MEM_PERM) AptLoadingIntegration;
    XCORE_ASSERT(this->m_aptLoadingInt);

    m_AptMovieInt = new (kMemCategory_FE, "AptInt-Movie", EA::Allocator::MEM_PERM) AptMovieIntegration;
    XCORE_ASSERT(this->m_AptMovieInt);

    m_initialized = false;
    mAptMetricCounter = 0;
}

/**
  \brief Deletes the integrations (DeInit must have run).
*/
// 0x837B4728
AptIntegration::~AptIntegration()
{
#line 54
    XCORE_ASSERT_MSG(!m_initialized, "We need to deinitialize this module before we destroy it");

    if (m_aptRenderingInt != NULL)
    {
        delete m_aptRenderingInt;
        m_aptRenderingInt = NULL;
    }

    if (m_aptStringInt != NULL)
    {
        delete m_aptStringInt;
        m_aptStringInt = NULL;
    }

    if (m_aptFontInt != NULL)
    {
        delete m_aptFontInt;
        m_aptFontInt = NULL;
    }

    if (m_AptMovieInt != NULL)
    {
        delete m_AptMovieInt;
        m_AptMovieInt = NULL;
    }

    if (m_aptLoadingInt != NULL)
    {
        delete m_aptLoadingInt;
        m_aptLoadingInt = NULL;
    }
}

/**
  \brief Apt's assert callback: fails an xcore assert with Apt's message; failures in EAString.cpp are only
         printed, and the one at line 1164 is ignored with the German text.
  \param szExpression  The failed expression.
  \param szFile        Its file.
  \param nLine         Its line.
*/
// 0x837B49A8
void AptIntegration::Assert(const char *szExpression, const char *szFile, unsigned int nLine)
{
    // Known to fail with the German strings; harmless.
    if (LanguageManager::GetCurrentLanguage() == LanguageManager::eLANGUAGE_GERMAN && nLine == 1164)
    {
        return;
    }

    if (strstr(szFile, "EAString.cpp") == NULL)
    {
#line 104
        XCORE_ASSERT_MSG(false, "AptIntegration::Assert Expression:%s File:%s Line:%d\n", szExpression, szFile, nLine);
    }
    else
    {
#line 108
        XCORE_SPAM("AptIntegration::Assert Expression:%s File:%s Line:%d\n", szExpression, szFile, nLine);
    }
}

/**
  \brief Fills gAptFuncs: the debug callbacks of this class, then the callbacks of each integration.
*/
// 0x837B4A70
void AptIntegration::SetupCustomCallbacks()
{
    gAptFuncs.pfnAssertFail = AptIntegration::Assert;
    gAptFuncs.pfnDebugPrint = AptIntegration::DebugPrint;
    gAptFuncs.pfnDebugSetScreenGrabPending = AptIntegration::DebugSetScreenGrabPending;
    gAptFuncs.pfnDebugAddSavedInput = AptIntegration::DebugAddSavedInput;
    gAptFuncs.pfnGetRealTimeClock = AptIntegration::GetRealTimeClock;
    gAptFuncs.pfnUninitializedVarAccess = AptIntegration::UninitializedVarAccess;

    m_aptRenderingInt->ApplyRenderingCallbacks(&gAptFuncs);
    m_aptStringInt->ApplyStringCallbacks(&gAptFuncs);
    m_aptLoadingInt->ApplyLoadingCallbacks(&gAptFuncs);
    m_aptVariableInt->ApplyVariableCallbacks(&gAptFuncs);
    m_aptFontInt->ApplyFontCallbacks(&gAptFuncs);
}

/**
  \brief Starts the Apt runtime: callbacks, allocator, update and render, then the variable and font
         integrations.
*/
// 0x837B4B70
void AptIntegration::Initialize()
{
#line 141
    XCORE_ASSERT_MSG(!m_initialized, "AptIntegration has already been initialized");

    SetupCustomCallbacks();

    AptAllocatorInitialize(0x10000, 0x4000, 0x10000, 0x4000);

    AptInitParmsT params;


    params.bPrintZombieDump = true;
    params.iZombieVectorSize = 8;




    params.iCallStackDepth = 80;
    params.iMaxNewMovieClipsPerFrame = 384;
    params.iButtonSetSize = 0;
    params.iMaxButtonInstances = 0;
    params.iStringPoolSize = 512;
    params.bSkipTraceBytecodes = kbIgnoreTraceStatements;
    params.bDefaultMouseWheelFlag = false;

    AptUpdateInitialize(&params, true);
    AptRenderInitialize();

#line 169
    m_aptVariableInt = new (kMemCategory_FE, "AptInt-Variable", EA::Allocator::MEM_PERM) SkateAptVariableIntegration;
    XCORE_ASSERT(this->m_aptVariableInt);

    m_aptFontInt = new (kMemCategory_FE, "AptInt-Font", EA::Allocator::MEM_PERM) AptFontIntegration;
    XCORE_ASSERT(this->m_aptFontInt);

    m_initialized = true;
}

/**
  \brief Shuts the Apt runtime down and deletes the variable and font integrations.
*/
// 0x837B4D60
void AptIntegration::DeInit()
{
    if (!m_initialized)
    {
#line 184
        XCORE_ASSERT_MSG(false, "AptIntegration cannot be deinitialized without first being initialized\n");
        return;
    }

    AptUpdateShutdown(1);
    AptRenderShutdown();
    AptAllocatorShutdown();

    if (m_aptVariableInt != NULL)
    {
        delete m_aptVariableInt;
        m_aptVariableInt = NULL;
    }

    if (m_aptFontInt != NULL)
    {
        delete m_aptFontInt;
        m_aptFontInt = NULL;
    }

    m_initialized = false;
}

/**
  \brief Renders the Apt movies (under mAptMutex), and with kbEnableAptMetrics the movie clip counts.
  \param dT                The frame time.
  \param renderBackground  Render the background layer first.
  \param renderForeground  Render it again afterwards.
*/
// 0x837B4EB0
void AptIntegration::Render(unsigned int dT, bool renderBackground, bool renderForeground)
{
    if (!m_initialized)
    {
        return;
    }

    Sk8::Render::GfxMan->fontMan->UpdateConfManFontMapping();

#line 224
    XCORE_ASSERT(this->m_aptRenderingInt);

    Profile::AutoMutexTemplate<EA::Thread::Mutex> lock(mAptMutex);
    AptSetRenderThreadID();

    if (renderBackground)
    {
        m_aptRenderingInt->RenderBackground();
    }

    m_AptMovieInt->Render(dT);
    m_aptRenderingInt->Render(dT);

    if (renderForeground)
    {
        m_aptRenderingInt->RenderBackground();
    }

    if (kbEnableAptMetrics)
    {
        Sk8::Render::cFont *pDebugFont = Sk8::Render::GfxMan->fontMan->GetDebugFont();
        pDebugFont->SetColor(xcore::tRGBA::kWhite);

        int xcoord = 50;
        int ycoord = 60;

        pDebugFont->Printf((float)xcoord, (float)ycoord, "MOVIECLIPS:\t%d", mcInfo.nMovieClips);
        ycoord += 10;
        pDebugFont->Printf((float)xcoord, (float)ycoord, "ANIMATIONS:\t%d", mcInfo.nAnimations);
        ycoord += 10;
        pDebugFont->Printf((float)xcoord, (float)ycoord, "BUTTONS:\t\t%d", mcInfo.nButtons);
        ycoord += 10;
        pDebugFont->Printf((float)xcoord, (float)ycoord, "DYNAMIC TEXT:\t%d", mcInfo.nDynamicText);
        ycoord += 10;
        pDebugFont->Printf((float)xcoord, (float)ycoord, "SHAPES:\t\t%d", mcInfo.nShapes);
        ycoord += 10;
        pDebugFont->Printf((float)xcoord, (float)ycoord, "STATIC TEXT:\t%d", mcInfo.nStaticText);
    }
}

/**
  \brief Updates the Apt runtime (under mAptMutex) and completes finished screen loads; with kbEnableAptMetrics
         refreshes mcInfo every 60 updates.
  \param dT          The frame time.
  \param allowInput  Unused.
*/
// 0x837B5248
void AptIntegration::Update(unsigned int dT, bool allowInput)
{
    if (!m_initialized)
    {
        return;
    }

    {
        Profile::AutoMutexTemplate<EA::Thread::Mutex> lock(mAptMutex);
        AptSetSimulationThreadID();
        AptUpdate(dT, AptAnimLevel_ALL, 16);
        m_aptLoadingInt->CheckAndCompleteAsyncLoad();

        if (kbEnableAptMetrics)
        {
            mAptMetricCounter++;

            if (mAptMetricCounter > 60)
            {
                mAptMetricCounter = 0;
                memset(&mcInfo, 0, sizeof(mcInfo));
                AptGetMovieclipInfo(&mcInfo, true);
            }
        }
    }
}

/**
  \brief Apt's debug print callback: prints the formatted message on the APT channel.
  \param msg  printf format of the message.
*/
// 0x837B5328
void AptIntegration::DebugPrint(const char *msg, ...)
{
    char buff[2048];
    va_list arglist;
    va_start(arglist, msg);

    vsprintf(buff, msg, arglist);
#line 310
    XCORE_PRINT("APT", buff);
    va_end(arglist);
}

/**
  \brief Apt's screen grab callback: not supported (asserts).
*/
// 0x837B53B8
void AptIntegration::DebugSetScreenGrabPending(const char *szScreenGrabName)
{
#line 317
    XCORE_ASSERT(0);
}

/**
  \brief Apt's saved input callback: not supported (asserts).
*/
// 0x837B53F8
void AptIntegration::DebugAddSavedInput(AptSavedInputRecord *pRecord, int nSize)
{
#line 322
    XCORE_ASSERT(0);
}

/**
  \brief Apt's real time clock callback: not supported (asserts).
*/
// 0x837B5438
void AptIntegration::GetRealTimeClock(AptSysClock *pClock, bool bLocal)
{
#line 327
    XCORE_ASSERT(0);
}

/**
  \brief Starts loading an Apt screen.
  \param fileName     The screen's base name.
  \param state        What the preload is for (not ePreloadState_NotPreloaded).
  \param allowCancel  Whether CancelPreload may cancel it.
  \return             The load's handle.
*/
// 0x837B5478
tAsyncLoads *AptIntegration::PreloadAptScreen(const char *fileName, ePreloadState state, bool allowCancel)
{
#line 333
    XCORE_ASSERT(m_aptLoadingInt);
    XCORE_ASSERT(state != ePreloadState_NotPreloaded);

    char fullFileName[xcore::kMaxFilenameSize];
    AptLoadingIntegration::GenerateFullFilename(fileName, fullFileName);

    return m_aptLoadingInt->LoadAnimation(fullFileName, AptSharedPtr<AptFile>(NULL), state, allowCancel);
}

/**
  \brief Unloads an Apt screen.
  \param fileName  The screen's base name.
*/
// 0x837B5550
void AptIntegration::UnloadAptScreen(const char *fileName)
{
#line 346
    XCORE_ASSERT(m_aptLoadingInt);

    char fullFileName[xcore::kMaxFilenameSize];
    AptLoadingIntegration::GenerateFullFilename(fileName, fullFileName);

    m_aptLoadingInt->UnloadAptScreen(fullFileName);
}

// 0x837B55C0
void AptIntegration::CancelPreload(tAsyncLoads *Handle)
{
    m_aptLoadingInt->CancelLoad(Handle);
}

// 0x837B55F8
void AptIntegration::CancelAllLoads()
{
    m_aptLoadingInt->CancelAllLoads();
}

/**
  \brief Whether a screen load has finished (loaded or resolved).
*/
// 0x837B5628
bool AptIntegration::IsPreloadComplete(tAsyncLoads *Handle)
{
    return Handle->Status == eLoadStatus_LoadComplete || Handle->Status == eLoadStatus_Resolved;
}

/**
  \brief Apt's getBytesTotal callback: prints the request; sizes are not supported (always 0).
*/
// 0x837B5670
int AptIntegration::GetBytesTotal(const char *szFileName, AptGetBytesEnum eGetBytes)
{
    gAptFuncs.pfnDebugPrint("getBytesTotal - '%s' '%d\n", szFileName, eGetBytes);
    int size = 0;
    switch (eGetBytes)
    {
    }
    return size;
}

/**
  \brief Apt's getBytesLoaded callback: prints the request; not supported for movie clips (asserts), always 0.
*/
// 0x837B56D0
int AptIntegration::GetBytesLoaded(const char *szFileName, AptGetBytesEnum eGetBytes)
{
    gAptFuncs.pfnDebugPrint("getBytesLoaded - '%s' '%d\n", szFileName, eGetBytes);
    int size = 0;
    switch (eGetBytes)
    {
    case AptGetBytesEnum_MovieClip:
#line 408
        XCORE_ASSERT_MSG(false, "We dont currently support getting the status of an async load");
        break;
    }
    return size;
}

/**
  \brief Apt's callback for a read of an uninitialized ActionScript variable: prints its name.
*/
// 0x837B5768
void AptIntegration::UninitializedVarAccess(const char *pszVarName)
{
#line 421
    XCORE_PRINT("APT", "Uninitialized Variable Access %s\n", pszVarName);
}

/**
  \brief Converts an Apt colour (0xAARRGGBB) to an xcore colour.
*/
// 0x837B57D0
xcore::tRGBA AptIntegration::ConvertColour(unsigned int colour)
{
    float a = (float)(colour >> 24) / 255.0f;
    float r = (float)((colour >> 16) & 0xFF) / 255.0f;
    float g = (float)((colour >> 8) & 0xFF) / 255.0f;
    float b = (float)(colour & 0xFF) / 255.0f;
    return xcore::tRGBA(r, g, b, a);
}

/**
  \brief Sets a 4x4 matrix from an Apt 2D matrix (a, b, c, d and the translation tx, ty).
*/
// 0x837B58D8
void AptIntegration::SetAptMatrix(rw::math::vpu::Matrix44 &matrix, AptMatrix *pMatrix)
{
#line 436
    XCORE_ASSERT(pMatrix != NULL);

    matrix.Set(pMatrix->a,  pMatrix->b,  0.0f, 0.0f,
               pMatrix->c,  pMatrix->d,  0.0f, 0.0f,
               0.0f,        0.0f,        1.0f, 0.0f,
               pMatrix->tx, pMatrix->ty, 0.0f, 1.0f);
}

/**
  \brief Makes the screen flow start at a named screen (before Initialize).
*/
// 0x837B59E0
void AptIntegration::SetOverrideScreen(const char *fileName)
{
#line 446
    XCORE_ASSERT(!this->m_initialized);

    m_overrideScreenFlow = true;
    m_screenComplete = eScreenComplete_NotComplete;
    m_overrideScreenName = fileName;
}

/**
  \brief Calls an ActionScript function (under mAptMutex, whatever bUseMutex says).
  \param ascall         The function.
  \param bUseMutex      Unused: the mutex is always taken.
  \param szReturnValue  Receives the function's return value.
  \param szThisObject   The object it is called on.
  \param nNumParams     Number of the variable arguments (the parameters).
*/
// 0x837B5A58
void AptIntegration::CallFunction(eASCall ascall, bool bUseMutex, char *szReturnValue, const char *szThisObject, int nNumParams, ...)
{
    Profile::AutoMutexTemplate<EA::Thread::Mutex> lock(mAptMutex);

    va_list varargs;
    va_start(varargs, nNumParams);
    AptCallFunctionV(AptVariableIntegration::GetActionScriptCall(ascall), szReturnValue, szThisObject, nNumParams, varargs);
    va_end(varargs);
}

#if defined(SK8_ONLINE_ON)
/**
  \brief PC online (port/online/game/browser.cpp): calls a method of a movie's object. CallFunction's arguments are
         ActionScript strings, which a script that adds to them joins; this one's is a number.
  \param szObject    The path of the object.
  \param szMethod    The method.
  \param nNumParams  0 or 1.
  \param nParam      The argument.
*/
void AptIntegration::CallMethod(const char *szObject, const char *szMethod, int nNumParams, int nParam)
{
    Profile::AutoMutexTemplate<EA::Thread::Mutex> lock(mAptMutex);

    if (nNumParams == 0)
        AptCallFunctionOpti(szMethod, NULL, szObject, 0);
    else
        AptCallFunctionOpti(szMethod, NULL, szObject, 1, AptValueFactory::CreateInteger(nParam));
}
#endif

} // namespace FE
} // namespace Sk8
