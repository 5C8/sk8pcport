// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::FilmReplayController: time controller of the film challenge replay.

#ifndef CHALLENGE_REPLAY_FILMREPLAYCONTROLLER_H
#define CHALLENGE_REPLAY_FILMREPLAYCONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/simpres/manualtimecontroller.h"
#include "main/simpres/datasysman.h"

namespace Sk8 {

class IDataSysClient;
namespace Input {

class InputSK8;

} // namespace Input

namespace Challenge {

/// Time controller of the film challenge's replay (a ManualTimeController, 20 bytes): starts in the Play state without
/// the replay cameras, cycles the film camera (mFilmCamera, 5 cameras) every kFilmChallengeCameraSwitchTimeout seconds
/// while playing and, once the controller has reached the Stop or None state, sends cMsgFilmReplayAutoplayFinished
/// (front end) and cMsgFilmReplayFinished (audio) once; ReadInput does nothing.
class FilmReplayController : public Sk8::ManualTimeController
{
    float switchCameraTimer;
    int mFilmCamera;
    bool mStoppedMessageSent;

public:
    FilmReplayController(const Sk8::IDataSysClient &datasys, unsigned int startframe, int id, bool startingStateIsPlay);

    virtual void Update(float dT);

    virtual void ReadInput(float dT, Sk8::Input::InputSK8 *input1, Sk8::Input::InputSK8 *input2);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_REPLAY_FILMREPLAYCONTROLLER_H
