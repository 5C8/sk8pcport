// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PlayerUI: the UI of a local player (input commands, simulation messages, session marker).

#ifndef UI_PLAYERUI_H
#define UI_PLAYERUI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "igameui.h"
#include "eventsys/runtime/hermes.h"
#include "generated/eventsys/messages/cmsgclearsessionmarker.h"
#include "generated/eventsys/messages/cmsgpinplayer.h"
#include "generated/eventsys/messages/cmsgrumble.h"
#include "generated/eventsys/messages/cmsgrumblechannel.h"
#include "generated/eventsys/messages/cmsgrumblereset.h"
#include "generated/eventsys/messages/cmsgrumblestate.h"
#include "generated/eventsys/messages/cmsgsetsessionmarker.h"
#include "generated/eventsys/messages/cmsgsetspawnstance.h"
#include "generated/eventsys/messages/cmsgspawnai.h"
#include "generated/eventsys/messages/cmsgspawnplayer.h"
#include "generated/eventsys/messages/cmsgunspawnai.h"
#include "generated/eventsys/messages/cmsgunspawnplayer.h"
namespace Sk8 {

class Actor;
class ICommandProxy;
class ILocationSpawner;
class ISessionMarker;

} // namespace Sk8

class cMsgClearSessionMarker;
class cMsgPinPlayer;
class cMsgRumble;
class cMsgRumbleChannel;
class cMsgRumbleReset;
class cMsgRumbleState;
class cMsgSetSessionMarker;
class cMsgSetSpawnStance;
class cMsgSpawnAi;
class cMsgSpawnPlayer;
class cMsgTeleport;
class cMsgUnspawnAi;
class cMsgUnspawnPlayer;

namespace Sk8 {

/// The UI of a local player: sends its controller's input to the simulation through a command
/// proxy, handles the simulation's spawn, teleport, pin, rumble and session marker messages and
/// spawns the player when reset (at the spawner, or where it would respawn).
class PlayerUI : public IGameUI
{
protected:
    int mPlayerIndex;
    int mControllerIndex;
    ICommandProxy *mProxy;
    ILocationSpawner *mSpawner;
    ISessionMarker *mSessionMarker;
    Hermes::SmartHandle mTeleportHandle;
    Hermes::SmartHandle mSpawnHandle;
    Hermes::SmartHandle mUnSpawnHandle;
    Hermes::SmartHandle mSpawnAiHandle;
    Hermes::SmartHandle mUnSpawnAiHandle;
    Hermes::SmartHandle mPinHandle;
    Hermes::SmartHandle mRumbleHandle;
    Hermes::SmartHandle mRumbleHandleChannel;
    Hermes::SmartHandle mRumbleHandleState;
    Hermes::SmartHandle mRumbleHandleReset;
    Hermes::SmartHandle mSetSessionMarkerHandle;
    Hermes::SmartHandle mClearSessionMarkerHandle;
    Hermes::SmartHandle mSetSpawnStanceHandle;
    rw::math::vpu::Matrix44Affine mLastLocation;
    Skater::FootForward mFootForward;
    bool mHasFocus;
    bool mResetPlayer;
    bool mUseLocationSpawner;
    bool mUseSessionMarker;
    bool mHasToldFESessionMarkerCantBeUsed;
    bool mGhostEnabled;
    int mExtraFramesOfSnow;
    float mUpdatesUseSessionMarkerHeld;

public:
    PlayerUI(int playerIndex, int controllerIndex, ICommandProxy *proxy, ILocationSpawner *spawner, ISessionMarker *sessionMarker);

    // 0x8309D960
    virtual int GetControllerIndex() const
    {
        return mControllerIndex;
    }

    // 0x8309D970
    virtual int GetPlayerIndex() const
    {
        return mPlayerIndex;
    }

    virtual void Update(bool canSimulate, bool hasFocus);

    virtual void OnReset(bool useLocationSpawner, int lastPlayerIndex);

    virtual SimulationFlags GetSubmitFlags() const;

private:
    void ReceiveTeleportMsg(const cMsgTeleport &msg);

    void ReceiveSpawnMsg(const cMsgSpawnPlayer &msg);

    void ReceiveUnspawnMsg(const cMsgUnspawnPlayer &msg);

    void ReceiveAiSpawnMsg(const cMsgSpawnAi &msg);

    void ReceiveAiUnspawnMsg(const cMsgUnspawnAi &msg);

    void ReceivePinMsg(const cMsgPinPlayer &msg);

    void ReceiveRumbleMsg(const cMsgRumble &msg);

    void ReceiveRumbleChannelMsg(const cMsgRumbleChannel &msg);

    void ReceiveRumbleResetMsg(const cMsgRumbleReset &msg);

    void ReceiveRumbleStateMsg(const cMsgRumbleState &msg);

    void ReceiveSetSessionMarkerMsg(const cMsgSetSessionMarker &msg);

    void ReceiveClearSessionMarkerMsg(const cMsgClearSessionMarker &msg);

    void ReceiveSetSpawnStanceMsg(const cMsgSetSpawnStance &msg);

    void ResetPlayer();

    void UpdateSessionMarker();

    ISessionMarker *GetSessionMarker() const;
};

} // namespace Sk8

#endif // UI_PLAYERUI_H
