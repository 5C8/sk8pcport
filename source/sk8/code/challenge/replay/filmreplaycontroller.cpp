// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::FilmReplayController: time controller of the film challenge's replay.

#include "filmreplaycontroller.h"

#include "audio/audiosystem.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgfilmreplayautoplayfinished.h"
#include "generated/eventsys/messages/cmsgfilmreplayfinished.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "presentation/presentation.h"

namespace Sk8 {
namespace Challenge {

static cVarIntRef kFilmChallengeInitCamera("FE", "kFilmChallengeInitCamera", "FilmChallenge - InitCamera", 1, 0, 4, NULL);
static cVarFloatRef kFilmChallengeCameraSwitchTimeout("FE", "kFilmChallengeCameraSwitchTimeout", "FilmChallenge - CameraSwitch Timeout (sec)", 14.0f, 1.0f, 30.0f, NULL);

// the film cameras the replay cycles through
enum { kFilmCameraCount = 5 };

/**
  \brief Starts the replay playing from a frame, on the first film camera (kFilmChallengeInitCamera)
         and without the replay cameras.
  \param datasys              The data system the replay reads.
  \param startframe           The first frame of the replay.
  \param id                   The auto time ID (unused).
  \param startingStateIsPlay  Unused: the replay always starts playing.
*/
// 0x829EB0A0
FilmReplayController::FilmReplayController(const Sk8::IDataSysClient &datasys, unsigned int startframe, int id, bool startingStateIsPlay)
    : Sk8::ManualTimeController(datasys, startframe)
    , switchCameraTimer(kFilmChallengeCameraSwitchTimeout)
    , mFilmCamera(kFilmChallengeInitCamera)
{
    Sk8::Presentation *presentation = Sk8::Presentation::Get();
    SetState(kManualTimeControlState_Play);
    SetUseReplayCameras(false);
    presentation->GetCameraPresentation().SetCurrentCamera(mFilmCamera);
    mStoppedMessageSent = false;
}

/**
  \brief Advances the replay; while playing, switches to the next film camera every
         kFilmChallengeCameraSwitchTimeout seconds; once the replay has stopped, tells the front end
         and the audio (once).
  \param dT  The frame time in seconds.
*/
// 0x829F65F0
void FilmReplayController::Update(float dT)
{
    Sk8::ManualTimeController::Update(dT);

    if (GetState() == kManualTimeControlState_Play)
    {
        switchCameraTimer -= dT;
        if (switchCameraTimer <= 0.0f)
        {
            if (++mFilmCamera >= kFilmCameraCount)
                mFilmCamera = 0;
            Sk8::Presentation::Get()->GetCameraPresentation().SetCurrentCamera(mFilmCamera);
            switchCameraTimer = kFilmChallengeCameraSwitchTimeout;
        }
    }
    else
    {
        switchCameraTimer = kFilmChallengeCameraSwitchTimeout;
    }

    if (!mStoppedMessageSent && (GetState() == kManualTimeControlState_Stop || GetState() == kManualTimeControlState_None))
    {
        mStoppedMessageSent = true;

        cMsgFilmReplayAutoplayFinished msg(true);
        SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> >::Instance().GetBroadcaster().SendMsg(msg);

        cMsgFilmReplayFinished audiomsg;
        SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> >::Get().GetBroadcaster().SendMsg(audiomsg);
    }
}

// 0x829E75C8
void FilmReplayController::ReadInput(float dT, Sk8::Input::InputSK8 *input1, Sk8::Input::InputSK8 *input2)
{
}

} // namespace Challenge
} // namespace Sk8
