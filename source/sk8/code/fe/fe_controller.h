// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::FEControllerManager: the front end's controller tracking (inserted and removed pads, the locked
/// controller port, the controller-pulled popup).

#ifndef FE_FE_CONTROLLER_H
#define FE_FE_CONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/list.h"
#include "eventsys/runtime/hermes.h"

// Only referenced here; the message headers are included by fe_controller.cpp (the PDB lists them in 3
// modules, this header in the 21 that include fe.h).
class cMsgControllerInserted;
class cMsgControllerRemoved;

namespace Sk8 {
namespace FE {

/// Front-end controller manager (48 bytes): listens for the controller inserted and removed messages, keeps
/// the status of the 4 pads and the ports removed while the controller-pulled popup is up
/// (mPopupPulledHandle, below 0 when none is shown), locks the front end to one controller port, registers
/// Apt's platform button enums and swaps the accept button on PS3.
class FEControllerManager
{
    int mPopupPulledHandle;
    eastl::list<int,eastl::allocator> mControllerRemoved;
    int mLockPort;
    int mControllerPort;
    int mLastControllerPort;
    bool mInitialized;
    bool mbUseCrossAccept;
    bool mControllerStatus[4];
    bool mNISRunning;
    Hermes::SmartHandle mReceiveControllerRemoveMsgListener;
    Hermes::SmartHandle mReceiveControllerInsertMsgListener;

public:
    FEControllerManager();

    ~FEControllerManager();

    void Initialize();

    void Shutdown();

    void Reset();

    // 0x82BF8408
    void ResetPulledControllers()
    {
        mControllerRemoved.clear();
    }

    void Update(unsigned int dT);

    void RegisterAptInputEnums();

    void ReceiveControllerInsertMsg(const cMsgControllerInserted &msg);

    void ReceiveControllerRemoveMsg(const cMsgControllerRemoved &msg);

    void LockControllerPort(int port);

    void LockControllerPort();

    void UnlockControllerPort();

    // 0x82BE94A8
    int GetLockedControllerPort() const
    {
        return mControllerPort;
    }

    int GetActivePlayerPort() const;

    // 0x83835230
    bool GetControllerStatus(int port) const
    {
        return mControllerStatus[port];
    }

    int GetControllerCount();

    void UpdatePS3AcceptButton();

    // 0x82C1F070
    bool IsControllerPulled() const
    {
        return mPopupPulledHandle >= 0;
    }

    // 0x83836828
    void SetNISState(bool state)
    {
        mNISRunning = state;
    }

    static void ControllerPullUpdate(int popupid, int index, void *pObject);

private:
    void HideControllerPulledMessage();

    void ShowControllerPulledMessage(int index);

    void UpdateControllerPulledMessage();
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_CONTROLLER_H
