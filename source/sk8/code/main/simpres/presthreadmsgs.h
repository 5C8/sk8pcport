// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PresThreadMsgMan: receives the messages addressed to the presentation thread.

#ifndef MAIN_SIMPRES_PRESTHREADMSGS_H
#define MAIN_SIMPRES_PRESTHREADMSGS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presthreadbroadcaster.h"
#include "assman/assetrefcounter.h"
#include "generated/eventsys/messages/cmsgassetprescallback.h"
#include "generated/eventsys/messages/cmsgassetpresdreglwschema.h"
#include "generated/eventsys/messages/cmsgassetpresdregschema.h"
#include "generated/eventsys/messages/cmsgassetpresreglwschema.h"
#include "generated/eventsys/messages/cmsgassetpresregschema.h"
#include "generated/eventsys/messages/cmsgbrightnessvalue.h"
#include "generated/eventsys/messages/cmsgcheatstate.h"
#include "generated/eventsys/messages/cmsgentercactime.h"
#include "generated/eventsys/messages/cmsgenterencodertime.h"
#include "generated/eventsys/messages/cmsgentermanualtime.h"
#include "generated/eventsys/messages/cmsgenterrealtime.h"
#include "generated/eventsys/messages/cmsgflushdefaultskaterpres.h"
#include "generated/eventsys/messages/cmsgflushskaterpres.h"
#include "generated/eventsys/messages/cmsgfunmetertoggle.h"
#include "generated/eventsys/messages/cmsgpresgameload.h"
#include "generated/eventsys/messages/cmsgpresgameunload.h"
class cMsgAssetDeferPresRegArena;
class cMsgAssetPresCallback;
class cMsgAssetPresCollection;
class cMsgAssetPresDRegArena;
class cMsgAssetPresDRegLWSchema;
class cMsgAssetPresDRegSchema;
class cMsgAssetPresRegArena;
class cMsgAssetPresRegLWSchema;
class cMsgAssetPresRegSchema;
class cMsgBrightnessValue;
class cMsgCheatState;
class cMsgEnterCaCTime;
class cMsgEnterEncoderTime;
class cMsgEnterManualTime;
class cMsgEnterRealTime;
class cMsgFlushDefaultSkaterPres;
class cMsgFlushSkaterPres;
class cMsgFunMeterToggle;
class cMsgPresGameLoad;
class cMsgPresGameUnload;
class cMsgProxyUpdate;

namespace Sk8 {

/// The presentation thread's message manager: owns its broadcaster and the Hermes handlers for the
/// time-controller switches, game load/unload, asset (arena, collection, schema) registration,
/// skater presentation flushes, cheat state, screen brightness and fun-meter messages, plus the
/// reference counts of the assets registered on the presentation side.
class PresThreadMsgMan
{
    Hermes::SmartHandle mEnterRealTimeHandle;
    Hermes::SmartHandle mEnterManualTimeHandle;
    Hermes::SmartHandle mEnterEncoderTimeHandle;
    Hermes::SmartHandle mEnterCaCTimeHandle;
    Hermes::SmartHandle mGameLoadHandle;
    Hermes::SmartHandle mGameUnloadHandle;
    Hermes::SmartHandle mDeferRegArenaHandle;
    Hermes::SmartHandle mRegArenaHandle;
    Hermes::SmartHandle mDRegArenaHandle;
    Hermes::SmartHandle mCollectionHandle;
    Hermes::SmartHandle mRegCollectionHandle;
    Hermes::SmartHandle mDRegCollectionHandle;
    Hermes::SmartHandle mProxyUpdateHandle;
    Hermes::SmartHandle mRegSchemaHandle;
    Hermes::SmartHandle mDRegSchemaHandle;
    Hermes::SmartHandle mRegLWSchemaHandle;
    Hermes::SmartHandle mDRegLWSchemaHandle;
    Hermes::SmartHandle mFlushSkaterPresHandle;
    Hermes::SmartHandle mFlushDefaultSkaterPresHandle;
    Hermes::SmartHandle mReceiveCheatStateHandle;
    Hermes::SmartHandle mScreenBrightnessStateHandle;
    Hermes::SmartHandle mFunMeterHandle;
    Hermes::SmartHandle mCallbackHandle;
    PresThreadBroadcaster mBroadcaster;
    assman::cAssetRefCounter<4096,2048> mAssetRefCounter;

public:
    PresThreadMsgMan();

    ~PresThreadMsgMan();

    PresThreadBroadcaster &GetBroadcaster() const
    {
        // A const member handing out a non-const reference (mangled QBA ... AAV).
        return const_cast<PresThreadBroadcaster &>(mBroadcaster);
    }

private:
    void ReceiveEnterRealTimeMsg(const cMsgEnterRealTime &msg);

    void ReceiveEnterManualTimeMsg(const cMsgEnterManualTime &msg);

    void ReceiveEnterEncoderTimeMsg(const cMsgEnterEncoderTime &msg);

    void ReceiveEnterCaCTimeMsg(const cMsgEnterCaCTime &msg);

    void ReceiveGameLoadMsg(const cMsgPresGameLoad &msg);

    void ReceiveGameUnloadMsg(const cMsgPresGameUnload &msg);

    void ReceiveDeferRegArenaMsg(const cMsgAssetDeferPresRegArena &msg);

    void ReceiveRegArenaMsg(const cMsgAssetPresRegArena &msg);

    void ReceiveDRegArenaMsg(const cMsgAssetPresDRegArena &msg);

    void ReceiveCollectionMsg(const cMsgAssetPresCollection &msg);

    void ReceiveProxyUpdateMsg(const cMsgProxyUpdate &msg);

    void ReceiveRegSchemaMsg(const cMsgAssetPresRegSchema &msg);

    void ReceiveDRegSchemaMsg(const cMsgAssetPresDRegSchema &msg);

    void ReceiveRegLWSchemaMsg(const cMsgAssetPresRegLWSchema &msg);

    void ReceiveDRegLWSchemaMsg(const cMsgAssetPresDRegLWSchema &msg);

    void ReceiveFlushSkaterPresMsg(const cMsgFlushSkaterPres &msg);

    void ReceiveFlushDefaultSkaterPresMsg(const cMsgFlushDefaultSkaterPres &msg);

    void ReceiveCheatStateMsg(const cMsgCheatState &msg);

    void ReceiveScreenBrightnessMsg(const cMsgBrightnessValue &msg);

    void ReceiveFunMeterToggleMsg(const cMsgFunMeterToggle &msg);

    void ReceiveCallbackMsg(const cMsgAssetPresCallback &msg);

    void ProcessCollection(assman::cAssetID assetID, int state, bool deferred);
};

} // namespace Sk8

#endif // MAIN_SIMPRES_PRESTHREADMSGS_H
