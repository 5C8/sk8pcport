// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Instance: the per-run data a behaviour creates when its state is entered.

#ifndef STATE_STATEINSTANCE_H
#define STATE_STATEINSTANCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "state/StateCommon.h"

namespace Sk8 {
class SyncLog;
} // namespace Sk8

namespace StateGraph {

/// Reference-counted data of one run of a behaviour (Behaviour::CreateInstance); the controller passes
/// it to the behaviour in the context and writes it to sync logs.
class Instance : public RefMemBase
{
public:
    virtual ~Instance() {}                                      // 0x82B93F08
    virtual void GetSyncLog(Sk8::SyncLog &log) const {}         // 0x82B93F20
};

} // namespace StateGraph

#endif // STATE_STATEINSTANCE_H
