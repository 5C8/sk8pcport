// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The stream controllers (Sk8::IStreamerController implementations), which move the world
/// streamer's focus, and the functions that pick one for the game mode. The #line directives put
/// each assert and print on the line the binary passes.

#include "streamercontroller.h"

#include "assets/gameassetmanager.h"
#include "be/be_game.h"
#include "entity/actor.h"
#include "main/simpres/interfaces/idatasysclient.h"
#include "net/NetUtil.h"
#include "presentation/interfaces/itimecontroller.h"
#include "presentation/presentation.h"
#include "sim/sim.h"

namespace Sk8 {

static cVarFloatRef kMaxDistanceFromLockedStreamPosition("Stream", "kMaxDistanceFromLockedStreamPosition", "Max Distance From Locked Stream Position", 100.0, 0.0, 200.0, NULL);

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;
typedef SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > > TheSimulation;

/// The game's settings (network, replay, playback).
static inline BE::CommonBackEnd::GameInfo &GetGameInfo()    // not in the binary (inlined)
{
    return static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo();
}

/**
  \brief Starts at the network game's streamer position.
*/
// 0x82CB0258
OnlineStreamerController::OnlineStreamerController()
{
    mPos = Net::GetStreamerPosition();
#line 27
    XCORE_SPAM("Online Streamer Position to: (%f,%f,%f)\n", static_cast<float>(mPos.GetX()), static_cast<float>(mPos.GetY()), static_cast<float>(mPos.GetZ()));
}

/**
  \brief Moves the proxy (low detail) streaming position to the corner of the 100-unit grid cell
         the presentation camera is in.
*/
// 0x82CB3530
void OnlineStreamerController::UpdateStreamer()
{
#line 34
    XCORE_ASSERT(Presentation::Get());
    const rw::math::vpu::Matrix44Affine cameraMatrix = Presentation::Get()->GetCameraPresentation().GetMatrix();
    const rw::math::vpu::Vector3 &cameraPos = cameraMatrix.GetW();

    // The cell the camera is in (100 units square), and its far corner.
    const int cellX = static_cast<int>(cameraPos.GetX() * 0.01f);
    const int cellY = static_cast<int>(cameraPos.GetY() * 0.01f);
    const int cellZ = static_cast<int>(cameraPos.GetZ() * 0.01f);

    rw::math::vpu::Vector3 pos(cameraPos);
    pos.SetX(static_cast<float>(100 * (cellX + 1)));
    pos.SetY(static_cast<float>(100 * (cellY + 1)));
    pos.SetZ(static_cast<float>(100 * (cellZ + 1)));

    GameAssetManagerSingleton::Get().SetProxyPos(pos);
}

/**
  \brief In a replay, streams around the deck of the presented local skater.
*/
// 0x82CB3850
void Pres_LocalPlayerStreamerController::UpdateStreamer()
{
    Presentation *presentation = Presentation::Get();
#line 52
    XCORE_ASSERT_MSG(presentation != NULL, "Presentation is NULL?");

    if (presentation->GetDataSys().GetTimeController()->IsInReplay())
    {
        const SkaterPresentation &skaterPresentation = presentation->GetSkaterPresentation();
        const unsigned int localPlayerIndex = skaterPresentation.GetLocalPlayerIndex();
        if (localPlayerIndex < skaterPresentation.GetSkaterCount())
        {
            GameAssetManagerSingleton::Get().MoveStreamFocus(skaterPresentation.GetDeckPos(localPlayerIndex));
        }
    }
}

/**
  \brief Streams around the simulation's local skater, when there is one.
*/
// 0x82CB3968
void Sim_LocalPlayerStreamerController::UpdateStreamer()
{
    const Simulation &simulation = TheSimulation::Get();
    const Actor *localSkater = simulation.GetSkaterManager().GetLocal();
    if (localSkater != NULL)
    {
        const rw::math::vpu::Vector3 streamerPosition = localSkater->GetPosition();
        GameAssetManagerSingleton::Get().MoveStreamFocus(streamerPosition);
    }
}

/**
  \brief Streams around the presentation camera.
*/
// 0x82CB3A68
void CameraStreamerController::UpdateStreamer()
{
#line 103
    XCORE_ASSERT(Presentation::Get());
    const rw::math::vpu::Vector3 cameraPos = Presentation::Get()->GetCameraPresentation().GetMatrix().GetW();
    GameAssetManagerSingleton::Get().MoveStreamFocus(cameraPos);
}

// 0x82CAE6A8
void FrozenStreamerController::UpdateStreamer()
{
}

/**
  \brief The simulation's streamer controller: none in a replay, the online one in a network game
         (unless it is played back), otherwise the local skater's.
*/
// 0x82CB03B8
IStreamerController *CreateSimStreamerController()
{
    if (!GetGameInfo().isReplayGame)
    {
        if (GetGameInfo().isNetworkGame && !GetGameInfo().playbackGame)
        {
            return new (kMemCategory_System, "OnlineStreamerController", 0) OnlineStreamerController();
        }

        return new (kMemCategory_System, "Sim_LocalPlayerStreamerController", 0) Sim_LocalPlayerStreamerController();
    }

    return NULL;
}

/**
  \brief The presentation's streamer controller: the online one in a network game (unless it is
         played back), otherwise the presented local skater's.
*/
// 0x82CB04B8
IStreamerController *CreateGameStreamerController()
{
    if (GetGameInfo().isNetworkGame && !GetGameInfo().playbackGame)
    {
        return new (kMemCategory_System, "OnlineStreamerController", 0) OnlineStreamerController();
    }

    return new (kMemCategory_System, "Pres_LocalPlayerStreamerController", 0) Pres_LocalPlayerStreamerController();
}

/**
  \brief A camera streamer controller (the online one in a network game, unless it is played back).
*/
// 0x82CB05A8
IStreamerController *CreateCameraStreamerController()
{
    if (GetGameInfo().isNetworkGame && !GetGameInfo().playbackGame)
    {
        return new (kMemCategory_System, "OnlineStreamerController", 0) OnlineStreamerController();
    }

    return new (kMemCategory_System, "CameraStreamerController", 0) CameraStreamerController();
}

/**
  \brief A frozen streamer controller (the online one in a network game, unless it is played back).
*/
// 0x82CB0698
IStreamerController *CreateFrozenStreamerController()
{
    if (GetGameInfo().isNetworkGame && !GetGameInfo().playbackGame)
    {
        return new (kMemCategory_System, "OnlineStreamerController", 0) OnlineStreamerController();
    }

    return new (kMemCategory_System, "FrozenStreamerController", 0) FrozenStreamerController();
}

} // namespace Sk8
