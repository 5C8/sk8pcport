// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::PlasmaApi::cPlasmaBase: the Juice debugging hook of the Plasma SDK.

#ifndef FESL_JUICE_JUICEPLASMAAPI_H
#define FESL_JUICE_JUICEPLASMAAPI_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

namespace Fesl { class ConnectionListener; class GameBrowserListener; class GameManagerListener; class Service; class Transaction; }

namespace Juice {
namespace PlasmaApi {

/// Juice hook of the Plasma SDK: the SDK reports to the installed instance (SetInstance; the game installs
/// Sk8::Net::JuicePlasma) channel checks, log text, game events, asset hits, asserts and connection start-up and
/// shut-down, and asks it for debug errors to inject into transactions and for debug game manager, game browser
/// and connection listeners. This base, also the default instance, does nothing.
class cPlasmaBase
{
public:
    virtual ~cPlasmaBase() {}                                                       // 0x82CBD060
    cPlasmaBase() {}                                                                // 0x82CBD078

    static cPlasmaBase *Instance()                                                  // 0x83260090
    {
        cPlasmaBase *activeInsance = cPlasmaBase::GetSetInstance(NULL);
        return activeInsance;
    }

    static void SetInstance(cPlasmaBase *newImplimentation)                         // 0x82CD6370
    {
        cPlasmaBase::GetSetInstance(newImplimentation);
    }

    // Logging and telemetry.
    virtual bool CheckChannel(int group, int channel, int level) { return false; }  // 0x82CBD090
    virtual void LogText(const char *text) {}                                       // 0x82CBD0A0
    virtual void LogPrintf(const char *format, ...) {}                              // 0x82CBD0A8
    virtual void GameEvent(const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, const char *coordinates) {}  // 0x82CBD0B0
    virtual void AssetHit(const char *category, const char *name) {}                // 0x82CBD0B8
    virtual void AssertLog(int lineNumber, const char *functionName, const char *fileName, const char *condition, const char *message) {}  // 0x82CBD0C0

    // Connection start-up and shut-down.
    virtual void OnConnInitialization(int err) {}                                   // 0x82CBD0C8
    virtual void OnConnDestruction() {}                                             // 0x82CBD0D0

    // Debug error to inject into a transaction (0: none).
    virtual int GetDebugError(Fesl::Transaction *ft, Fesl::Service *service) { return 0; }  // 0x82CBD0D8

    // Debug listeners.
    virtual Fesl::GameManagerListener *GetGameManagerDebugListener() { return NULL; }  // 0x82CBD0E8
    virtual Fesl::GameBrowserListener *GetGameBrowserDebugListener() { return NULL; }  // 0x82CBD0F8
    virtual Fesl::ConnectionListener *GetConnectionDebugListener() { return NULL; }    // 0x82CBD108

    // Shut-down.
    virtual void Shutdown() {}                                                      // 0x82CBD118

private:
    static cPlasmaBase *GetSetInstance(cPlasmaBase *newImplimentation)              // 0x82CCD728
    {
        static cPlasmaBase defaultInstance;     // until a hook is installed, the SDK talks to this do-nothing one
        static cPlasmaBase *pInstance = &defaultInstance;
        if (newImplimentation == NULL)
        {
            return pInstance;
        }
        pInstance = newImplimentation;
        return newImplimentation;
    }
};

} // namespace PlasmaApi
} // namespace Juice

#endif // FESL_JUICE_JUICEPLASMAAPI_H
