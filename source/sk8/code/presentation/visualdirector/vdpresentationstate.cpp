// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::VisualDirector::VDPresentationState: reads the recorded visual director data and debug-draws it.
#include "vdpresentationstate.h"
#include "receffects/stateman.h"
#include "render/debugdraw.h"
#include "render/materials/gameeffects.h"
#include "render/renderman.h"

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

static cVarBoolRef kDebugDrawRaceGates("Render_VD", "kDebugDrawRaceGates", "Draw Race Gates", false, NULL);
static cVarBoolRef kDebugDrawSpotGates("Render_VD", "kDebugDrawSpotGates", "Draw Spot Gates", false, NULL);
static cVarBoolRef kDebugDrawSignups("Render_VD", "kDebugDrawSignups", "Draw Signups", false, NULL);
static cVarBoolRef kDebugDrawObstacles("Render_VD", "kDebugDrawObstacles", "Draw Obstacles", false, NULL);

namespace Sk8 {
namespace VisualDirector {

/// The implementation only holds the (stateless) VDReader.
// 0x82E84028
#line 25
VDPresentationState::Implementation::Implementation()
{
}

/**
  \brief Reads a restored frame's visual director data.
  \param data     The restored frame data.
  \param percent  Interpolation position within the frame.
  \param outData  Receives the decoded data.
*/
// 0x82E89440
#line 29
void VDPresentationState::Implementation::ReadData(const DataSystem::IRestoreable::RestoreData &data, float percent, VDReaderData &outData)
{
    mReader.ReadData(data, percent, outData);
}

/// Default-constructs the output data and allocates the implementation in the render memory category.
// 0x82E89448
#line 37
VDPresentationState::VDPresentationState()
{
    mpImpl = new (kMemCategory_Render, "VisualDirector::PresentationState::Implementation", EA::Allocator::MEM_PERM) VDPresentationState::Implementation;
}

/**
  \brief Reads a restored frame's visual director data into mOutData.
  \param data     The restored frame data.
  \param percent  Interpolation position within the frame.
*/
// 0x82E894B8
#line 42
void VDPresentationState::ReadData(const DataSystem::IRestoreable::RestoreData &data, float percent)
{
    // Calls the reader directly, not Implementation::ReadData.
    mpImpl->mReader.ReadData(data, percent, mOutData);
}

/// Clears the output data.
// 0x82E85400
#line 47
void VDPresentationState::Flush()
{
    mOutData.Reset();
}

/// Draws the sign-ups and obstacles as green spheres and the race and spot gates as boxes (first gate green,
/// finish line yellow, the others red), each set behind its console variable.
// 0x82E89948
#line 52
void VDPresentationState::DebugDraw()
{
    if (kDebugDrawSignups && mOutData.mNumSignUps > 0)
    {
        AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
        AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
        for (int signupIndex = 0; signupIndex < mOutData.mNumSignUps; ++signupIndex)
        {
            Render::Debug::WireSphere wiresphere(mOutData.sVDReader_Signups[signupIndex].mTransform, 1.0f, xcore::tRGBA::kGreen);
            wiresphere.Draw();
        }
    }

    if (kDebugDrawObstacles && mOutData.mNumObstacles > 0)
    {
        AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
        AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
        for (int obstacleIndex = 0; obstacleIndex < mOutData.mNumObstacles; ++obstacleIndex)
        {
            Render::Debug::WireSphere wiresphere(mOutData.sVDReader_Obstacles[obstacleIndex].mTransform, 1.0f, xcore::tRGBA::kGreen);
            wiresphere.Draw();
        }
    }

    if (kDebugDrawRaceGates)
    {
        for (int gateIndex = 0; gateIndex < VD_RaceGatesInfo::kVD_MaxRaceGates; ++gateIndex)
        {
            const VD_RaceGate &gate = mOutData.sRaceGates.mRaceGates[gateIndex];
            if (gate.IsValid())
            {
                xcore::tRGBA colour = xcore::tRGBA::kRed;
                if (gateIndex == 0)
                    colour = xcore::tRGBA::kGreen;
                if (gate.IsFinishLine())
                    colour = xcore::tRGBA::kYellow;

                AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
                AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
                Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
                rw::math::vpu::Matrix44 mat(gate.mFullTransform);
                Render::Debug::WireBox wirebox(mat, gate.mSize, colour);
                wirebox.Draw();
            }
        }
    }

    if (kDebugDrawSpotGates)
    {
        for (int gateIndex = 0; gateIndex < VD_SpotGatesInfo::kVD_MaxSpotGates; ++gateIndex)
        {
            const VD_Gate &gate = mOutData.sSpotGates.mSpotGates[gateIndex];
            if (gate.IsValid())
            {
                xcore::tRGBA colour = xcore::tRGBA::kRed;
                if (gateIndex == 0)
                    colour = xcore::tRGBA::kGreen;
                if (gate.IsFinishLine())
                    colour = xcore::tRGBA::kYellow;

                AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
                AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
                Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
                rw::math::vpu::Matrix44 mat(gate.mFullTransform);
                Render::Debug::WireBox wirebox(mat, gate.mSize, colour);
                wirebox.Draw();
            }
        }
    }
}

} // namespace VisualDirector
} // namespace Sk8
