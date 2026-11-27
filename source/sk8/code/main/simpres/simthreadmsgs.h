// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SimThreadMsgMan: receives the messages addressed to the simulation thread.

#ifndef MAIN_SIMPRES_SIMTHREADMSGS_H
#define MAIN_SIMPRES_SIMTHREADMSGS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "simthreadbroadcaster.h"
#include "generated/eventsys/messages/cmsgassetsimcallback.h"
#include "generated/eventsys/messages/cmsgassetsimdregarena.h"
#include "generated/eventsys/messages/cmsgassetsimdregschema.h"
#include "generated/eventsys/messages/cmsgassetsimregarena.h"
#include "generated/eventsys/messages/cmsgassetsimregschema.h"
#include "generated/eventsys/messages/cmsgpausesim.h"
class cMsgAssetSimCallback;
class cMsgAssetSimDRegArena;
class cMsgAssetSimDRegCollection;
class cMsgAssetSimDRegSchema;
class cMsgAssetSimRegArena;
class cMsgAssetSimRegCollection;
class cMsgAssetSimRegSchema;
class cMsgPauseSim;

namespace Sk8 {

/// The simulation thread's message manager: owns its broadcaster and the Hermes handlers for asset
/// (arena, collection, schema) registration, sim pause and asset callback messages.
class SimThreadMsgMan
{
    Hermes::SmartHandle mRegArenaHandle;
    Hermes::SmartHandle mDRegArenaHandle;
    Hermes::SmartHandle mRegCollectionHandle;
    Hermes::SmartHandle mDRegCollectionHandle;
    Hermes::SmartHandle mRegSchemaHandle;
    Hermes::SmartHandle mDRegSchemaHandle;
    Hermes::SmartHandle mPauseSimHandle;
    Hermes::SmartHandle mCallbackHandle;
    SimThreadBroadcaster mBroadcaster;

public:
    SimThreadMsgMan();

    ~SimThreadMsgMan();

    SimThreadBroadcaster &GetBroadcaster() const
    {
        // A const member handing out a non-const reference (mangled QBA ... AAV).
        return const_cast<SimThreadBroadcaster &>(mBroadcaster);
    }

private:
    void ReceiveRegArenaMsg(const cMsgAssetSimRegArena &msg);

    void ReceiveDRegArenaMsg(const cMsgAssetSimDRegArena &msg);

    void ReceiveRegCollectionMsg(const cMsgAssetSimRegCollection &msg);

    void ReceiveDRegCollectionMsg(const cMsgAssetSimDRegCollection &msg);

    void ReceiveRegSchemaMsg(const cMsgAssetSimRegSchema &msg);

    void ReceiveDRegSchemaMsg(const cMsgAssetSimDRegSchema &msg);

    void ReceivePauseSimMsg(const cMsgPauseSim &msg);

    void ReceiveCallbackMsg(const cMsgAssetSimCallback &msg);
};

} // namespace Sk8

#endif // MAIN_SIMPRES_SIMTHREADMSGS_H
