// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The front end's Apt integration: owns the loading, rendering, sound, string, variable, input, font
/// and movie integrations and drives the Apt runtime (update, render, screen preloads, ActionScript calls).

#ifndef FE_APT_APTINTEGRATION_H
#define FE_APT_APTINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "apt.h"
#include "EASTL/fixed_string.h"
#include "fe/fe_thumbnail.h"
#include "eathread/eathread_mutex.h"
#include "xcore/impl/colour.h"
#include "be/beMemoryCard/dev/include/sk8memcardinterface.hpp"
#include "fe/apt/aptconstants.h"
#include "reflect/audioreflect.h"
#include "fe/hud/hudtypes.h"
struct AptMatrix;
namespace Sk8 {
namespace FE {

class AptFontIntegration;
class AptInputIntegration;
class AptLoadingIntegration;
class AptMovieIntegration;
class AptRenderingIntegration;
class AptSoundIntegration;
class AptStringIntegration;
class AptVariableIntegration;
struct tAsyncLoads;

/// The Apt front end singleton: creates the per-subsystem Apt integrations, runs the Apt update and
/// render each frame under mAptMutex, and lets screen flow be overridden by a named screen.
class AptIntegration
{
public:
    EA::Thread::Mutex mAptMutex;
private:
    AptLoadingIntegration *m_aptLoadingInt;
    AptRenderingIntegration *m_aptRenderingInt;
    AptSoundIntegration *m_aptSoundInt;
    AptStringIntegration *m_aptStringInt;
    AptVariableIntegration *m_aptVariableInt;
    AptInputIntegration *m_aptInputInt;
    AptFontIntegration *m_aptFontInt;
    AptMovieIntegration *m_AptMovieInt;
    AptMovieclipInformation mcInfo;
    unsigned int mAptMetricCounter;
    bool m_initialized;
    bool m_overrideScreenFlow;
    eScreenComplete m_screenComplete;
    eastl::fixed_string<char,128,1,eastl::allocator> m_overrideScreenName;

public:
    AptIntegration();

    virtual ~AptIntegration();

    void Render(unsigned int dT, bool renderBackground, bool renderForeground);

    void Update(unsigned int dT, bool allowInput);

    AptLoadingIntegration *getAptLoadingInt()
    {
        return m_aptLoadingInt;
    }

    AptRenderingIntegration *getAptRenderingInt();

    AptStringIntegration *getAptStringInt();

    AptVariableIntegration *getAptVariableInt();

    AptInputIntegration *getAptInputInt();

    AptFontIntegration *getAptFontInt()
    {
        return m_aptFontInt;
    }

    AptMovieIntegration *getAptMovieInt()
    {
        return m_AptMovieInt;
    }

    bool IsInitialized();

    static void Assert(const char *szExpression, const char *szFile, unsigned int nLine);

    static void DebugPrint(const char *msg, ...);

    static void DebugSetScreenGrabPending(const char *szScreenGrabName);

    static void DebugAddSavedInput(AptSavedInputRecord *pRecord, int nSize);

    static int GetBytesTotal(const char *szFileName, AptGetBytesEnum eGetBytes);

    static int GetBytesLoaded(const char *szFileName, AptGetBytesEnum eGetBytes);

    static void GetRealTimeClock(AptSysClock *pClock, bool bLocal);

    static void UninitializedVarAccess(const char *pszVarName);

    static void PushRenderFlags(const char *);

    static void PopRenderFlags(const char *);

    bool IsOverridingFlow();

    void SetOverrideScreen(const char *fileName);

    void SetScreenComplete(const eScreenComplete screenStatus)
    {
        m_screenComplete = screenStatus;
    }

    const char *GetOverrideScreen();

    tAsyncLoads *PreloadAptScreen(const char *fileName, ePreloadState state, bool allowCancel);

    void UnloadAptScreen(const char *fileName);

    void CancelPreload(tAsyncLoads *Handle);

    void CancelAllLoads();

    bool IsPreloadComplete(tAsyncLoads *Handle);

    void CallFunction(eASCall ascall, bool bUseMutex, char *szReturnValue, const char *szThisObject, int nNumParams, ...);
    SK8_ONLINE(void CallMethod(const char *szObject, const char *szMethod, int nNumParams, int nParam);)   // PC: a movie object's method, with no argument or one number
    static void SetAptMatrix(rw::math::vpu::Matrix44 &matrix, AptMatrix *pMatrix);

    static xcore::tRGBA ConvertColour(unsigned int result);

    void Initialize();

    void DeInit();

private:
    void SetupCustomCallbacks();
};

} // namespace FE
} // namespace Sk8

extern AptUserFunctions gAptFuncs;

#endif // FE_APT_APTINTEGRATION_H
