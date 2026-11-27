// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The audio microphones (listeners): the camera microphone and the player microphone, updated from
/// the presentation each frame.

#include "microphone.hpp"

#include "presentation/presentation.h"

namespace Sk8 {
namespace Audio {

/**
  \brief Creates the microphones; their vectors are set by the first UpdateCameras.
*/
// 0x828CED10
MicrophoneMan::MicrophoneMan()
: mLastFrame(0x7FFF)    // no restored frame seen yet
{
}

/**
  \brief Does nothing (the microphones need no setup).
*/
// 0x828C1388
void MicrophoneMan::InitializeCameras()
{
}

/**
  \brief Moves the camera microphone to the presentation camera (position, heading and, on a new
         frame, velocity over t) and the player microphone to the local skater.
  \param t  Time step of the frame (seconds); the camera velocity is zero when it is 0.
*/
// 0x828D9468
void MicrophoneMan::UpdateCameras(float t)
{
    Presentation *presentation = Presentation::Get();
    CameraPresentation &camera = presentation->GetCameraPresentation();
    const AudioPresentation &audio = presentation->GetAudioPresentation();

    // The camera velocity is only recomputed when the presentation restored a new frame.
    const unsigned int frame = presentation->GetDataSys().GetCurrentRestoredFrame();
    const bool newFrame = frame != mLastFrame;
    mLastFrame = frame;

    if (audio.GetSkaterCount() != 0 && audio.GetLocalSkater() != NULL)
    {
        Microphone &cameraMic = mMicrophones[eMIC_CAMERA];
        cameraMic.v3PrevPosition = cameraMic.v3CurPosition;
        cameraMic.v3CurPosition = camera.GetPosition();
        cameraMic.v3Direction = rw::math::vpu::Normalize(camera.GetHeading());

        if (newFrame)
        {
            cameraMic.v3Velocity = cameraMic.v3CurPosition - cameraMic.v3PrevPosition;
            if (t == 0.0f)
                cameraMic.v3Velocity = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
            else
                cameraMic.v3Velocity = cameraMic.v3Velocity * (1.0f / t);
        }

        Microphone &playerMic = mMicrophones[eMIC_PLAYER];
        playerMic.v3PrevPosition = playerMic.v3CurPosition;
        playerMic.v3CurPosition = audio.GetLocalSkater()->skaterPos;
        playerMic.v3Direction = audio.GetLocalSkater()->skaterLook;
        playerMic.v3Velocity = audio.GetLocalSkater()->skaterVel;
    }
}

} // namespace Audio
} // namespace Sk8
