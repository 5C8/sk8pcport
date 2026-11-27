// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengeReplayManager: starts the photo and film challenge replays on request.

#ifndef CHALLENGE_REPLAY_CHALLENGEREPLAYMANAGER_H
#define CHALLENGE_REPLAY_CHALLENGEREPLAYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/eventsys/messages/cmsgenterphotoreplay.h"
#include "generated/eventsys/messages/cmsgentersecurityreplay.h"
class cMsgEnterFilmReplay;
class cMsgEnterPhotoReplay;
class cMsgEnterSecurityReplay;

namespace Sk8 {
namespace Challenge {

/// Listens for the enter photo/film/security replay messages once their handlers are added; installs the photo or film
/// replay time controller (the security replay message is ignored).
class ChallengeReplayManager
{
    Hermes::SmartHandle mEnterPhotoReplayHandle;
    Hermes::SmartHandle mEnterFilmReplayHandle;
    Hermes::SmartHandle mEnterSecurityReplayHandle;

public:
    ChallengeReplayManager();

    // 0x82DF7990
    ~ChallengeReplayManager()
    {
    }

    void AddPhotoReplayHandler();

    void AddFilmReplayHandler();

    void AddSecurityReplayHandler();

private:
    void ReceiveEnterPhotoReplayMsg(const cMsgEnterPhotoReplay &msg);

    void ReceiveEnterFilmReplayMsg(const cMsgEnterFilmReplay &msg);

    void ReceiveEnterSecurityReplayMsg(const cMsgEnterSecurityReplay &msg);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_REPLAY_CHALLENGEREPLAYMANAGER_H
