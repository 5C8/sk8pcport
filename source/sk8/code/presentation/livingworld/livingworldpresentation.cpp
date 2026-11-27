// (c) Electronic Arts. All Rights Reserved.
/// \file livingworldpresentation.cpp
/// Sk8::LivingWorldPresentation: records the living world's animation commands, entity transforms
/// and blend poses for replays, plays them back, and drives the presentation entities.

#include "livingworldpresentation.h"

#include "livingworldpresentitymanager.h"
#include "dataman/dataprovider.h"
#include "livingworld/livingworldmanager.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "sim/sim.h"
#include "util/WorldPainter/layerman.h"
#include "anim/animtree/blendposebuffer.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld/postadjust/livingworldpostadjust.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "animcmd/animcommandsystem.h"
#include "EASTL/algorithm.h"

static cVarBoolRef kNavMeshDebugger("Asset_NavMesh", "kNavMeshDebugger", "NavMesh Analyzer", false, NULL);
static cVarBoolRef kWorldPainterDebugger("Asset_WorldPainter", "kWorldPainterDebugger", "WorldPainter Analyzer", false, NULL);

namespace {

// Scales of the vehicle wheel angles packed into tVehicleReplayData: the spin angle (radians) to
// 16 bits per turn (65535 / 2pi), the turn angle (radians) to 127 per quarter turn (127 / (pi / 4)).
#define WHEEL_SPIN_ANGLE_TO_REPLAY 10430.219f
#define WHEEL_TURN_ANGLE_TO_REPLAY 161.70142f

/**
  \brief Reads a block of a recorded frame written as an element count (4-byte aligned) followed
         by the elements (aligned to alignment), and moves the cursor past it.
  \param cursor     Where the block starts; on return, where it ends.
  \param count      Receives the element count.
  \param alignment  The alignment the elements were submitted with.
  \return           The elements, or NULL when there are none.
*/
template <typename T, typename CountT>
inline const T *ReadReplayBlock(const char *&cursor, CountT &count, unsigned int alignment)
{
    const unsigned int *countPtr = reinterpret_cast<const unsigned int *>((reinterpret_cast<unsigned int>(cursor) + 3) & ~3u);
    count = (CountT)*countPtr;
    cursor = reinterpret_cast<const char *>(countPtr + 1);

    const T *elements;
    if (count != 0)
    {
        elements = reinterpret_cast<const T *>((reinterpret_cast<unsigned int>(cursor) + alignment - 1) & ~(alignment - 1));
        cursor = reinterpret_cast<const char *>(elements + count);
    }
    else
    {
        elements = NULL;
    }
    return elements;
}

} // namespace

namespace Sk8 {

// 0x82E8D660
LivingWorldPresentation::LivingWorldPresentation()
    : AnimCommandBufferSize(0), AnimCommandBufferData(NULL), EntityManager(NULL)
{
}

// 0x82E8D6A0
LivingWorldPresentation::~LivingWorldPresentation()
{
}

/**
  \brief Creates the presentation entity manager.
*/
// 0x82EB6468
void LivingWorldPresentation::Init()
{
    EntityManager = new (kMemCategory_LivingWorld, "LivingWorld::PresEntityMan", EA::Allocator::MEM_PERM) cLivingWorldPresEntityManager;
}

/**
  \brief Destroys the presentation entity manager.
*/
// 0x82E8D6B8
void LivingWorldPresentation::DeInit()
{
    if (EntityManager != NULL)
    {
        delete EntityManager;
        EntityManager = NULL;
    }
}

/**
  \brief Records a frame of the living world: the animation command buffer, one replay record per
         serializable entity (at most kMaxLivingWorldEntities), then the right hand, left hand and
         face blend pose tokens of the pedestrians that have a valid blend pose buffer.
  \param provider  The data provider recording the frame.
  \param obj_      The living world manager.
*/
// 0x82EA93D0 (#line: PROFILE_FUNCTION and the asserts report lines 51, 53, 65, 76 and 85, as in the binary)
void LivingWorldPresentation::DoSubmit(DataSystem::DataProvider *provider, const LivingWorld::Manager *obj_) const
#line 50
{
    PROFILE_FUNCTION();

    XCORE_ASSERT(obj_);

    eastl::fixed_vector<const ILivingEntity *, 340, false> serialize;
    obj_->GetSerializable(serialize);

    // The animation command buffer, as bytes.
    unsigned int animBufferSize = obj_->GetLivingWorldAnimManager().GetAnimCommandBufferSize();
    const char *animBuffer = obj_->GetLivingWorldAnimManager().GetAnimCommandBuffer();
    provider->SubmitData(&animBufferSize, sizeof(animBufferSize), 4);
    provider->SubmitData(animBuffer, animBufferSize, 1);

    // The entity replay records.
    XCORE_ASSERT(serialize.size() <= LivingWorld::kMaxLivingWorldEntities);
    unsigned int count = eastl::min_alt(static_cast<unsigned int>(serialize.size()), static_cast<unsigned int>(LivingWorld::kMaxLivingWorldEntities));
    provider->SubmitData(&count, sizeof(count), 4);

    // The pedestrians whose blend poses are recorded below, in the order of their
    // BlendPoseBufferIndex.
    eastl::fixed_vector<const Pedestrian *, 10, false> blendPosePedestrians;

    {
        // The records of the entities.

        PROFILE_SCOPE(Submitting_Peds);

        for (unsigned int i = 0; i < count; ++i)
        {
            const ILivingEntity *entity = serialize[i];

            // Each record: id, transform, model, recipe and colours, then the pedestrian
            // post-adjustments and blend pose buffer index, or the vehicle wheels and lights.

            XCORE_ASSERT(entity != 0);
            LivingWorld::tLivingWorldReplayData replayData(entity->GetID(), rw::math::vpu::QuatPosFromMatrix44Affine(entity->GetTransform()),
                                                           entity->GetModelKey(), entity->GetRecipeID(),
                                                           entity->GetCoreData()->mColorIndex1, entity->GetCoreData()->mColorIndex2);

            switch (entity->GetID().Type)
            {
            case LivingWorld::eBaseEntityType_PEDESTRIANTYPE:
            {
                const Pedestrian *ped = static_cast<const Pedestrian *>(entity);
                const LivingWorld::cLivingWorldPostAdjust &postAdjust = ped->GetLivingWorldPostAdjust();
                for (int adjust = 0; adjust < postAdjust.GetNumPostAdjustment(); ++adjust)
                {
                    replayData.PedestrianData.BoneAdjusts[adjust] = postAdjust.GetBonePostAdjustment(adjust);
                }

                if (ped->HasValidBlendPoseBuffer())
                {
                    replayData.PedestrianData.BlendPoseBufferIndex = (char)blendPosePedestrians.size();
                    blendPosePedestrians.push_back(ped);
                }
                else
                {
                    replayData.PedestrianData.BlendPoseBufferIndex = -1;
                }
                break;
            }

            case LivingWorld::eBaseEntityType_VEHICLETYPE:
            {
                const Vehicle *vehicle = static_cast<const Vehicle *>(entity);
                // float -> unsigned is fctidz + the low word on the console (negative angles wrap); through
                // a 64-bit integer for the same, defined result.
                replayData.VehicleData.WheelSpinAngle = (unsigned int)(long long)(vehicle->GetWheelSpinAngle() * WHEEL_SPIN_ANGLE_TO_REPLAY);
                replayData.VehicleData.WheelTurnAngle = (unsigned int)(long long)(vehicle->GetWheelTurnAngle() * WHEEL_TURN_ANGLE_TO_REPLAY);
                replayData.VehicleData.LightsStatus = vehicle->GetLightsStatus();
                break;
            }

            default:
                break;
            }

            provider->SubmitData(&replayData, sizeof(replayData), 16);
        }
    }

    // The blend pose groups (token offsets per stream) of the recorded pedestrians, then the tokens.
    provider->SubmitValue(static_cast<unsigned int>(blendPosePedestrians.size()));

    static const Util::FastString<36> kRightHandAnimName("RightHand");
    static const Util::FastString<36> kLeftHandAnimName("LeftHand");
    static const Util::FastString<36> kFaceAnimName("Face");

    unsigned int currentTokenCount = 0;
    tBlendPoseTokenArray blendPoseTokenArray;
    for (eastl::fixed_vector<const Pedestrian *, 10, false>::const_iterator it = blendPosePedestrians.begin(); it != blendPosePedestrians.end(); ++it)
    {
        LivingWorld::tLivingWorldReplayBlendPoseBufferGroup replayBlendPoseBufferGroup;
        const Anim::AnimTree::BlendPoseBuffer &blendPoseBuffer = (*it)->GetBlendPoseBuffer();
        currentTokenCount += FillBlendPoseStream(blendPoseBuffer, kRightHandAnimName, currentTokenCount, replayBlendPoseBufferGroup.RightHand, blendPoseTokenArray);
        currentTokenCount += FillBlendPoseStream(blendPoseBuffer, kLeftHandAnimName, currentTokenCount, replayBlendPoseBufferGroup.LeftHand, blendPoseTokenArray);
        currentTokenCount += FillBlendPoseStream(blendPoseBuffer, kFaceAnimName, currentTokenCount, replayBlendPoseBufferGroup.Face, blendPoseTokenArray);
        provider->SubmitData(&replayBlendPoseBufferGroup, sizeof(replayBlendPoseBufferGroup), 2);
    }

    provider->SubmitData(&currentTokenCount, sizeof(currentTokenCount), 4);
    provider->SubmitData(&blendPoseTokenArray, sizeof(unsigned int) * currentTokenCount, 4);
}

/**
  \brief Copies the tokens of one blend pose stream to the token array, if they all fit.
  \param blendPoseBuffer         The pedestrian's blend pose buffer.
  \param streamName              The stream (part) name.
  \param currentTokenCount       The tokens already in the array (where this stream's go).
  \param blendPoseBufferOffsets  Receives where the stream's tokens start and how many there are.
  \param tokenArray              The token array.
  \return                        The tokens added (0 when the buffer has no such stream, it is
                                 empty or it does not fit).
*/
// 0x82E9AB50
unsigned int LivingWorldPresentation::FillBlendPoseStream(const Anim::AnimTree::BlendPoseBuffer &blendPoseBuffer, const Util::FastString<36> &streamName, const unsigned int currentTokenCount, LivingWorld::tLivingWorldReplayBlendPoseTokenOffsets &blendPoseBufferOffsets, eastl::array<unsigned int,300> &tokenArray)
{
    blendPoseBufferOffsets.BlendPoseTokenStartOffset = (unsigned short)currentTokenCount;

    const int streamIndex = blendPoseBuffer.GetStreamIndex(streamName);
    if (streamIndex >= 0)
    {
        const int nbTokens = blendPoseBuffer.GetNbTokens(streamIndex);
        if (nbTokens > 0 && nbTokens + currentTokenCount < kMaxLivingWorldReplayTokens)
        {
            const unsigned int *stream = blendPoseBuffer.GetStream(streamIndex);
            unsigned int *tokens = tokenArray.begin() + currentTokenCount;
            for (int token = 0; token < nbTokens; ++token)
            {
                tokens[token] = stream[token];
            }

            blendPoseBufferOffsets.NumBlendPoseTokens = (unsigned short)nbTokens;
            return blendPoseBufferOffsets.NumBlendPoseTokens;
        }
    }

    blendPoseBufferOffsets.NumBlendPoseTokens = 0;
    return 0;
}

/**
  \brief Plays back a recorded frame (see DoSubmit): the animation command buffer, the blend pose
         data and the entity records of this frame, and the entity records of the next one, which
         the entity manager interpolates between.
  \param restoredata  The recorded frames: [0] this frame, [1] the next.
  \param percent      The position between the two frames.
*/
// 0x82EB22C8
void LivingWorldPresentation::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
    unsigned int byteCount;

    // The next frame: skip its animation command buffer, take its entity records.
    const char *nextCursor = static_cast<const char *>(restoredata.mRestoreDataContainer[1].pdata);
    ReadReplayBlock<char>(nextCursor, byteCount, 1);
    unsigned int nextEntityCount;
    const LivingWorld::tLivingWorldReplayData *nextReplayData = ReadReplayBlock<LivingWorld::tLivingWorldReplayData>(nextCursor, nextEntityCount, 16);

    // This frame: everything.
    const char *cursor = static_cast<const char *>(restoredata.mRestoreDataContainer[0].pdata);
    AnimCommandBufferData = ReadReplayBlock<char>(cursor, AnimCommandBufferSize, 1);
    unsigned int entityCount;
    const LivingWorld::tLivingWorldReplayData *replayData = ReadReplayBlock<LivingWorld::tLivingWorldReplayData>(cursor, entityCount, 16);
    BlendPoseData.BlendPoseGroupData = ReadReplayBlock<LivingWorld::tLivingWorldReplayBlendPoseBufferGroup>(cursor, BlendPoseData.BlendPoseGroupCount, 2);
    BlendPoseData.BlendPoseTokenArray = ReadReplayBlock<unsigned int>(cursor, BlendPoseData.BlendPoseTokenCount, 4);

    EntityManager->UpdateLivingWorldPresentationEntities(nextReplayData, nextEntityCount, replayData, entityCount, percent);
}

/**
  \brief Updates the presentation entities with the current animation commands and blend poses.
  \param dT  The time step.
*/
// 0x82EB24D0 (#line: PROFILE_FUNCTION and the assert report lines 271 and 273, as in the binary)
void LivingWorldPresentation::Update(float dT)
#line 270
{
    PROFILE_FUNCTION();

    XCORE_ASSERT(this->EntityManager != 0);
    EntityManager->Update(dT, AnimCommandBufferSize, AnimCommandBufferData, BlendPoseData);
}

/**
  \brief Synchronizes the presentation entities' animation poses.
*/
// 0x82E944C0 (#line: the assert reports line 279, as in the binary)
void LivingWorldPresentation::SyncAnim()
#line 278
{
    XCORE_ASSERT(this->EntityManager != 0);
    EntityManager->SyncAnimationPoses(AnimCommandBufferSize);
}

/**
  \brief Draws the debug views the console variables turn on, and the entities' debug data.
*/
// 0x82E96E10
void LivingWorldPresentation::DebugDraw()
{
    if (kNavMeshDebugger)
        DebugDraw_NavMesh();
    if (kWorldPainterDebugger)
        DebugDraw_WorldPainter();
    EntityManager->DebugDraw(BlendPoseData);
}

/**
  \brief Flushes the presentation entities.
*/
// 0x82EA89C8 (#line: the assert reports line 302, as in the binary)
void LivingWorldPresentation::Flush()
#line 301
{
    XCORE_ASSERT(this->EntityManager != 0);
    EntityManager->Flush();
}

/**
  \brief Draws the living world navigation mesh debug view.
*/
// 0x82E94530
void LivingWorldPresentation::DebugDraw_NavMesh()
{
    TheSimulation::Get().GetLivingWorldManager().GetMeshMan().PRESENTATIONSIDE_DEBUGRENDER();
}

/**
  \brief Draws the world painter debug view.
*/
// 0x82E945F0
void LivingWorldPresentation::DebugDraw_WorldPainter()
{
    TheSimulation::Get().GetWorldPainter().PRESENTATIONSIDE_DEBUGRENDER();
}

} // namespace Sk8
