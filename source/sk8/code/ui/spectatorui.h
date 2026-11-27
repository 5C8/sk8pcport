// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SpectatorUI: the UI of a spectator of an online game.

#ifndef UI_SPECTATORUI_H
#define UI_SPECTATORUI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "igameui.h"
#include "net/netinterfaces.h"
#include "util/debugstringref.h"

namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

namespace Net {

class OutputEvent;

} // namespace Net

/// The UI of a spectator: follows one human player with the camera (or none: free camera), cycling
/// with the spectator next/previous buttons; listens to the network for players leaving.
class SpectatorUI : public IGameUI, private Net::IEventListener
{
    int mControllerIndex;
    int mSpectatingPlayer;
    Input::InputSK8 *mInput;
    DebugStringRef mDebugString;

public:
    SpectatorUI(int controllerIndex, int defaultPlayerIndex);

    virtual ~SpectatorUI();

    // 0x8309BBE8
    virtual int GetControllerIndex() const
    {
        return mControllerIndex;
    }

    // 0x8309BBF8
    virtual int GetPlayerIndex() const
    {
        return mSpectatingPlayer;
    }

    virtual void Update(bool canSimulate, bool hasFocus);

    // 0x8309BC08
    virtual void OnReset(bool useLocationSpawner, int lastPlayerIndex)
    {
    }

    // 0x8309BC10
    virtual SimulationFlags GetSubmitFlags() const
    {
        return FLAG_Simulation;
    }

private:
    virtual void OnEvent(const Net::OutputEvent &event);

    // 0x8309BC20
    virtual void OnMessage(const Net::Ptr<Net::Message> &message, __int64 srcId)
    {
    }

    void FollowNext();

    void FollowPrev();

    void FreeCam();

    void OnCamChange();
};

} // namespace Sk8

#endif // UI_SPECTATORUI_H
