// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::NISManager: runs and controls non-interactive sequences (NIS).

#ifndef SIM_NISMANAGER_H
#define SIM_NISMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"   // eTransitionType
#include "eventsys/runtime/hermes.h"

class cMsgNISMgrComplete;
class cMsgNISMgrICEMode;

namespace Sk8 {

/// Runs non-interactive sequences (NIS: cutscenes and replay playback). RunBasicNIS and RunReplayNIS start
/// one by posting the NIS enter messages, SkipNIS, KillNIS, FEGo, FEPreloaded, PhotoSelect, TimeSelect and
/// CameraInfoRequest control it, and the NIS manager complete and ICE mode messages end it; the sim is
/// paused while a sequence plays (PauseSim, ResumeSim).
class NISManager
{
    Hermes::SmartHandle mHandleNISMgrComplete;
    Hermes::SmartHandle mHandleNISMgrICEMode;
    bool mIsInNIS;
    eTransitionType mExitNISTransition;
    bool mIsInICE;
    bool mAddedReplayPauseState;

public:
    NISManager();

    ~NISManager();

    void Init();

    void Purge();

    void Reset();

    void Update();

    bool IsInNIS() const;

    bool IsInICE() const;

    void RunBasicNIS(const char *sceneName, eTransitionType completionTransitionType);

    void RunReplayNIS(const char *sceneName, unsigned int startFrameNumber, unsigned int endFrameNumber, eTransitionType completionTransitionType);

    void SkipNIS();

    void KillNIS();

    void FEGo();

    void FEPreloaded();

    void PhotoSelect(int photoIndex);

    void TimeSelect(float seconds);

    void CameraInfoRequest(const char *sceneName);

    void StartICEMode();

    void StopICEMode();

private:
    void ReceiveNISMgrCompleteMsg(const cMsgNISMgrComplete &msg);

    void ReceiveNISMgrICEModeMsg(const cMsgNISMgrICEMode &msg);

    void PauseSim();

    void ResumeSim();
};

} // namespace Sk8

#endif // SIM_NISMANAGER_H
