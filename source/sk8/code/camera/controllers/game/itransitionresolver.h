// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The interface of the game camera's transition resolver.

#ifndef CAMERA_CONTROLLERS_GAME_ITRANSITIONRESOLVER_H
#define CAMERA_CONTROLLERS_GAME_ITRANSITIONRESOLVER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

class Actor;

namespace Camera {

/// Resolves camera transitions for the game camera controller (updated each frame, told the subject actor).
class ITransitionResolver
{
public:
    virtual void Update(float) = 0;

    virtual void Resolve(bool) = 0;

    virtual void SetActor(const Sk8::Actor *) = 0;

    // 0x82964018
    virtual ~ITransitionResolver()
    {
    }
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_ITRANSITIONRESOLVER_H
