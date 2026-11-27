// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FEManager: the Juice processor for front-end navigation (FeNav) automation.

#ifndef FE_JUICEFEMANAGER_H
#define FE_JUICEFEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juiceprocessor.h"

namespace Juice {

class cJuiceCom;

/// Singleton processor for the server's front-end navigation tool: reports the game's front-end
/// contexts and attribute values to the server, and plays the button presses the server sends
/// through JuicePad's script buttons.
class FEManager : public Processor
{
public:
    static FEManager *(*Instance)();

    static FEManager *InstanceFunction();

    virtual void SendAttributeValue(char *attribute, char *value);

    virtual void SetContext(char *category, char *name);

    virtual void ProcessMessage(const int message);

    virtual void Initialize(cJuiceCom *communicator);

    virtual void FeDefineContextCategory(char *contextCategory, char *relevantAttributes);

    virtual void FeDefineContext(char *context, char *relevantAttributes);

    virtual void Update();

    virtual void Disable();

private:
    FEManager();

    virtual ~FEManager()
    {
    }
};

} // namespace Juice

#endif // FE_JUICEFEMANAGER_H
