// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AptVariableIntegration: the game side of the Apt user functions (extern variables, commands, loads).

#ifndef FE_APT_APTVARIABLEINTEGRATION_H
#define FE_APT_APTVARIABLEINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_thumbnail.h"
#include "fe/apt/aptintegration.h"

class AptValue;
struct AptUserFunctions;

namespace Sk8 {
namespace FE {

struct tExtVariables;

/// Hooks of the Apt (ActionScript) front end into the game (4 bytes, vtable only): ApplyVariableCallbacks installs
/// the static Command, SetExternVariable, GetExternVariable, LoadVariables, LoadVariablesNULL and SendVariables
/// functions into the AptUserFunctions; Initialize registers the extern variables (mpExternVars, mNumExtern);
/// GetActionScriptCall gives the name of an eASCall; the Update* and ShowCentralMessage functions push online
/// players, event log, timer and central message texts to the front end.
class AptVariableIntegration
{
    static tExtVariables *mpExternVars;
    static int mNumExtern;
    static const char *gActionScriptCalls[98];

public:
    AptVariableIntegration();

    virtual ~AptVariableIntegration();

    void ApplyVariableCallbacks(AptUserFunctions *pUserFunctions);

    virtual void Initialize();

    static void RegisterExternVariable(const char *szVariable, const char *szValue);

    static void Command(const char *szCommand, const char *szParams);

    static void SetExternVariable(const char *szVar, const char *szValue);

    static AptValue *GetExternVariable(const char *szVar);

    static AptValue *LoadVariablesNULL();

    static void SendVariables(const char *szUrl, const char *szTarget, const char *szMethod, const char *szProp, int bIsSendAndLoad);

    static AptValue *LoadVariables(const char *szCommand);

    static void UpdateOnlinePlayersList();

    static void UpdateOnlineEventLog();

    static void UpdateOnlineTimer(const char *descriptionText, const char *timerText);

    static void ShowCentralMessage(const char *msg);

    static const char *GetActionScriptCall(const eASCall cmdIndex);

private:
    static bool SetExternal(const char *szVar, const char *szValue);
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTVARIABLEINTEGRATION_H
