// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengeReplayManager: starts the photo and film challenge replays on the enter replay messages.

#include "challengereplaymanager.h"

#include "filmreplaycontroller.h"
#include "photoreplaycontroller.h"
#include "generated/eventsys/messages/cmsgenterfilmreplay.h"
#include "generated/eventsys/messages/cmsgenterphotoreplay.h"
#include "generated/eventsys/messages/cmsgentersecurityreplay.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "presentation/presentation.h"

namespace Sk8 {
namespace Challenge {

// 0x829EB1D8
ChallengeReplayManager::ChallengeReplayManager()
{
}

/**
  \brief Starts the photo challenge replay: installs a PhotoReplayController for the message's frames.
  \param msg  The enter photo replay message.
*/
// 0x829FEBF8
void ChallengeReplayManager::ReceiveEnterPhotoReplayMsg(const cMsgEnterPhotoReplay &msg)
{
    tReplayFrameList frameList = msg.GetReplayFrames();
    ITimeController *controller = new PhotoReplayController(Presentation::Get()->GetDataSys(), msg.GetStartFrameNumber(), msg.GetEndFrameNumber(), msg.GetAutoTimeID(), frameList, msg.GetFreezeFrameDelay());
    Presentation::Get()->GetDataSys().SetTimeController(controller);
}

/**
  \brief Starts the film challenge replay: installs a FilmReplayController from the message's start frame.
  \param msg  The enter film replay message.
*/
// 0x829EB1F8
void ChallengeReplayManager::ReceiveEnterFilmReplayMsg(const cMsgEnterFilmReplay &msg)
{
    ITimeController *controller = new FilmReplayController(Presentation::Get()->GetDataSys(), msg.GetStartFrameNumber(), msg.GetAutoTimeID(), true);
    Presentation::Get()->GetDataSys().SetTimeController(controller);
}

/**
  \brief Security replays need nothing from the challenges.
*/
// 0x829E75D0
void ChallengeReplayManager::ReceiveEnterSecurityReplayMsg(const cMsgEnterSecurityReplay &msg)
{
}

/**
  \brief Listens for cMsgEnterPhotoReplay on the presentation broadcaster.
*/
// 0x829FECE8
void ChallengeReplayManager::AddPhotoReplayHandler()
{
    mEnterPhotoReplayHandle = Presentation::Get()->GetBroadcaster().AddHandler(this, &ChallengeReplayManager::ReceiveEnterPhotoReplayMsg, 0);
}

/**
  \brief Listens for cMsgEnterFilmReplay on the presentation broadcaster.
*/
// 0x829FED98
void ChallengeReplayManager::AddFilmReplayHandler()
{
    mEnterFilmReplayHandle = Presentation::Get()->GetBroadcaster().AddHandler(this, &ChallengeReplayManager::ReceiveEnterFilmReplayMsg, 0);
}

/**
  \brief The security replay message is not listened for.
*/
// 0x829E75D8
void ChallengeReplayManager::AddSecurityReplayHandler()
{
}

} // namespace Challenge
} // namespace Sk8
