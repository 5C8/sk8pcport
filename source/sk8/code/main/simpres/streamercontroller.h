// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Streamer controllers: what the world streamer loads around (local skater, camera, nothing)
/// and the functions that pick one for the game mode.

#ifndef MAIN_SIMPRES_STREAMERCONTROLLER_H
#define MAIN_SIMPRES_STREAMERCONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"

namespace Sk8 {

/// Moves the world streamer's focus: UpdateStreamer() hands cGameAssetManager the position to
/// stream around. The Create functions below pick the implementation for the game mode.
class IStreamerController
{
public:
    // 0x82CACDC8
    virtual ~IStreamerController()
    {
    }

    virtual void UpdateStreamer() = 0;
};

/// Streams around the camera.
class CameraStreamerController : public IStreamerController
{
    friend IStreamerController *CreateCameraStreamerController();

    // 0x82CACE88
    CameraStreamerController()
    {
    }

public:
    virtual void UpdateStreamer();
};

/// Leaves the stream position where it is (UpdateStreamer does nothing).
class FrozenStreamerController : public IStreamerController
{
    friend IStreamerController *CreateFrozenStreamerController();

    // 0x82CACEB8
    FrozenStreamerController()
    {
    }

public:
    virtual void UpdateStreamer();
};

/// Network games (every Create function picks it there, except in playback): streams around the
/// presentation camera's position snapped to a 100-unit grid, so the stream position changes only
/// when the camera crosses a cell.
class OnlineStreamerController : public IStreamerController
{
    friend IStreamerController *CreateSimStreamerController();
    friend IStreamerController *CreateGameStreamerController();
    friend IStreamerController *CreateCameraStreamerController();
    friend IStreamerController *CreateFrozenStreamerController();

    rw::math::vpu::Vector3 mPos;

    OnlineStreamerController();

public:
    virtual void UpdateStreamer();
};

/// Streams around the presented local skater's deck.
class Pres_LocalPlayerStreamerController : public IStreamerController
{
    friend IStreamerController *CreateGameStreamerController();

    // 0x82CAF190
    Pres_LocalPlayerStreamerController()
    {
    }

public:
    virtual void UpdateStreamer();
};

/// Streams around the simulation's local skater.
class Sim_LocalPlayerStreamerController : public IStreamerController
{
    friend IStreamerController *CreateSimStreamerController();

    // 0x82CACE58
    Sim_LocalPlayerStreamerController()
    {
    }

public:
    virtual void UpdateStreamer();
};

IStreamerController *CreateSimStreamerController();

IStreamerController *CreateGameStreamerController();

IStreamerController *CreateCameraStreamerController();

IStreamerController *CreateFrozenStreamerController();

} // namespace Sk8

#endif // MAIN_SIMPRES_STREAMERCONTROLLER_H
