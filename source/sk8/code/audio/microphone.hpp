// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The audio microphones (listeners): one at the camera, one at the player.

#ifndef AUDIO_MICROPHONE_HPP
#define AUDIO_MICROPHONE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "audio/music/musictasks.h"

namespace Sk8 {
namespace Audio {

/// Owns the audio microphones (eMIC_CAMERA, eMIC_PLAYER), updated each frame from the camera and
/// the player skater.
class MicrophoneMan
{
public:
    /// One microphone: position, previous position, facing and velocity in world space.
    struct Microphone
    {
        rw::math::vpu::Vector3 v3CurPosition;
        rw::math::vpu::Vector3 v3PrevPosition;
        rw::math::vpu::Vector3 v3Direction;
        rw::math::vpu::Vector3 v3Velocity;

        // 0x82948C48
        const rw::math::vpu::Vector2 Get2dCurPosition()
        {
            return Flatten(v3CurPosition);
        }

        const rw::math::vpu::Vector2 Get2dPrevPosition()
        {
            return Flatten(v3PrevPosition);
        }

        // 0x82948C70
        const rw::math::vpu::Vector2 Get2dDirection()
        {
            return Flatten(v3Direction);
        }

        const rw::math::vpu::Vector2 Get2dVelocity()
        {
            return Flatten(v3Velocity);
        }

        // 0x828BD830
        const rw::math::vpu::Vector3 Get3dCurPosition()
        {
            return v3CurPosition;
        }

        const rw::math::vpu::Vector3 Get3dPrevPosition()
        {
            return v3PrevPosition;
        }

        // 0x828BD840
        const rw::math::vpu::Vector3 Get3dDirection()
        {
            return v3Direction;
        }

        const rw::math::vpu::Vector3 Get3dVelocity()
        {
            return v3Velocity;
        }

        /**
          \brief Projects a world-space vector onto the ground plane.
          \param input  The vector.
          \return       (x, z) of the vector.
        */
        // 0x82929110
        const rw::math::vpu::Vector2 Flatten(rw::math::vpu::Vector3 &input)
        {
            return rw::math::vpu::Vector2(input.GetX(), input.GetZ());
        }
    };

private:
    MicrophoneMan::Microphone mMicrophones[2];
    unsigned int mLastFrame;

public:
    MicrophoneMan();

    void InitializeCameras();

    void UpdateCameras(float t);

    // 0x828BD858
    MicrophoneMan::Microphone &GetMicrophone(eMIC_POSITIONS micpos)
    {
        return mMicrophones[micpos];
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_MICROPHONE_HPP
