// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::Scripting::JuiceScriptingManager: owner of the game's Juice script command sets.

#ifndef JUICE_JUICESCRIPTINGMANAGER_H
#define JUICE_JUICESCRIPTINGMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "commonrpc.h"
#include "juicedebugrpc.h"
#include "juicegamescripting.h"
#include "juiceutilscripting.h"

namespace Juice {
namespace Scripting {

/// Owns the four sets of script commands of the game (Cmn: CommonScripting, the utils, Debug and Skate: JuiceGameScripting)
/// and gives out pointers to them.
class JuiceScriptingManager
{
    CommonScripting theCommonScriptingInstance;
    JuiceUtilScripting theJuiceUtilsScriptingInstance;
    Debug theDebugInstance;
    JuiceGameScripting theJuiceGameScriptingInstance;

public:
    JuiceScriptingManager();

    virtual ~JuiceScriptingManager();

    CommonScripting *GetJuiceCommonInstance();

    JuiceUtilScripting *GetJuiceUtilsInstance();

    Debug *GetJuiceDebugInstance();

    JuiceGameScripting *GetJuiceGameInstance();
};

} // namespace Scripting
} // namespace Juice

#endif // JUICE_JUICESCRIPTINGMANAGER_H
