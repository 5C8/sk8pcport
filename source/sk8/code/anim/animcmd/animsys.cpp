// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FetchSys: decodes poses and animation frames from the animation database into SQT buffers for
/// the animation command system, directly or batched into extraction records for its jobs.

#include "animsys.h"

#include "extractpacked.h"
#include "anim/databasemanager.h"
#include "anim/shared/animationpart.h"
#include "anim/shared/animformats.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "anim/animtree/settableatt.h"
#include "EASTL/fixed_map.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#line 14
#include "job/jobmanager.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include <float.h>

namespace Anim {
namespace AnimCmd {

// extractpacked.cpp's file static (it follows this file in anim_lib; its values are in extractpacked.h).
extern cVarEnumRef kFetchVectorized;

enum
{
    /// Room for extraction records in the direct (non-batched) fetches.
    kMaxFetchExtracts = 100,
    /// The most extraction records one fetch job takes.
    kMaxExtractsPerJob = 512
};

typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > JobManagerHolder;

/**
  \brief Tells whether a float is not a number or infinite.
  \param f  The value.
  \return   true for a NaN or an infinity.
*/
// 0x8283FA08
bool CheckFloat(float f)
{
    const int fpClass = _fpclass(f);
    return fpClass == _FPCLASS_SNAN || fpClass == _FPCLASS_QNAN || fpClass == _FPCLASS_NINF || fpClass == _FPCLASS_PINF;
}

/**
  \brief Fills extraction records for a pose or for an animation's frames (batched fetch of the
         command system).
  \param IsPose         Whether GUID names a pose (else an animation).
  \param GUID           The pose's or the animation's id in the database.
  \param prevtime       The animation's previous time.
  \param currtime       The animation's current time.
  \param loops          The number of loops between the two times.
  \param blendframes    Whether to blend between frames.
  \param output         The SQT buffer to decode into.
  \param extraoutput    An extra SQT output for the last record (SQTData *), or 0.
  \param ExtractBuffer  The extraction records (ExtractType *).
  \return               The number of records filled.
*/
// 0x82861C00
unsigned int FetchSys::FillExtractBuffers(bool IsPose, const unsigned int GUID, float prevtime, float currtime, unsigned int loops, bool blendframes, xcore::XVectorPtr<AnimCmdSys::SQTExt> output, unsigned int extraoutput, unsigned int ExtractBuffer)
{
    ExtractType *extracts = reinterpret_cast<ExtractType *>(ExtractBuffer);
    unsigned int nbExtracts;

    if (!IsPose)
    {
        const Anim::DataHeaderSt *clipHeader = mDataBaseManager->GetClipHeader(GUID);
        nbExtracts = BatchFetch(clipHeader, prevtime, currtime, loops, blendframes, reinterpret_cast<xcore::XVectorPtr<Anim::SQTData> &>(output), extracts, -1);
    }
    else
    {
        const Anim::DataHeaderSt *poseHeader = mDataBaseManager->GetPoseHeader(GUID);
        nbExtracts = BatchFetch(poseHeader, reinterpret_cast<xcore::XVectorPtr<Anim::SQTData> &>(output), extracts, -1);
    }

    if (extraoutput != 0)
        extracts[nbExtracts - 1].SetExtraOutput(reinterpret_cast<Anim::SQTData *>(extraoutput));
    return nbExtracts;
}

/**
  \brief Gives the command system the sizes of the batched fetch, and loads the fetch job code.
  \param MaxExtractRecords    Receives the most extraction records (fetches of all parts).
  \param ExtractRecordSize    Receives the size of one record.
  \param MaxExtractsPerJob    Receives the most records one job takes.
  \param MaxExtractsPerFetch  Receives the most records one fetch fills (one per part).
  \param pJobCode             Receives the fetch job code handle when useJob is set.
  \param useJob               Whether fetches run as jobs.
*/
// 0x82861D08
void FetchSys::InitFetchSysForACS(unsigned int &MaxExtractRecords, unsigned int &ExtractRecordSize, unsigned int &MaxExtractsPerJob, unsigned int &MaxExtractsPerFetch, void *&pJobCode, bool useJob)
{
    MaxExtractRecords = mMaxFetches * mSkel->GetNbParts();
    ExtractRecordSize = sizeof(ExtractType);
    MaxExtractsPerJob = kMaxExtractsPerJob;
    MaxExtractsPerFetch = mSkel->GetNbParts();

    if (useJob)
        pJobCode = JobManagerHolder::Get().LoadJobCode(FetchJob, "AnimFetch");
}

/**
  \brief Decodes filled extraction records with the decoder kFetchVectorized selects.
  \param ExtractBuffer      The records (ExtractType *).
  \param numExtractRecords  The number of records.
*/
// 0x82861DF0
void FetchSys::ExecuteBatchedFetch(unsigned int ExtractBuffer, unsigned int numExtractRecords)
{
    const int fetchImpl = kFetchVectorized;
    if (fetchImpl == kFetchVector)
        Vector_ExtractPackedN(reinterpret_cast<ExtractType *>(ExtractBuffer), numExtractRecords);
    else if (fetchImpl == kFetchTest)
        Test_ExtractPackedN(reinterpret_cast<ExtractType *>(ExtractBuffer), numExtractRecords);
    else
        Scalar_ExtractPackedN(reinterpret_cast<ExtractType *>(ExtractBuffer), numExtractRecords);
}

/**
  \brief Decodes an animation's frames into an SQT buffer.
  \param AnimGUID     The animation's id in the database.
  \param prevtime     The previous time.
  \param currtime     The current time.
  \param loops        The number of loops between the two times.
  \param blendframes  Whether to blend between frames.
  \param output       The SQT buffer.
*/
// 0x82866AB8
void FetchSys::GetSQTs(const unsigned int AnimGUID, float prevtime, float currtime, unsigned int loops, bool blendframes, xcore::XVectorPtr<AnimCmdSys::SQTExt> output)
{
    const Anim::DataHeaderSt *clipHeader = mDataBaseManager->GetClipHeader(AnimGUID);
    Fetch(clipHeader, prevtime, currtime, loops, blendframes, reinterpret_cast<xcore::XVectorPtr<Anim::SQTData> &>(output));
}

/**
  \brief Decodes a pose into an SQT buffer.
  \param PoseGUID  The pose's id in the database.
  \param output    The SQT buffer.
*/
// 0x82866B40
void FetchSys::GetSQTsForPose(const unsigned int PoseGUID, xcore::XVectorPtr<AnimCmdSys::SQTExt> output)
{
    const Anim::DataHeaderSt *poseHeader = mDataBaseManager->GetPoseHeader(PoseGUID);
    Fetch(poseHeader, reinterpret_cast<xcore::XVectorPtr<Anim::SQTData> &>(output));
}

/**
  \brief The id of a pose (kept in its header's padding word).
*/
// 0x8283FA68
const unsigned int FetchSys::GetPoseGuid(const Anim::DataHeaderSt *hdr)
{
    return hdr->mPadding;
}

/**
  \brief The id of an animation (kept in its header's padding word).
*/
// 0x8283FA78
const unsigned int FetchSys::GetAnimGuid(const Anim::DataHeaderSt *hdr)
{
    return hdr->mPadding;
}

/**
  \brief Creates the fetch system of a command system.
  \param dbm                The database the animations come from.
  \param skel               The skeleton.
  \param numChars           The number of animated characters.
  \param maxFetchNodes      The most fetches per character.
  \param truncationOffset   Added to a frame before it is truncated, when frames are not blended.
  \param hasTrajectoryBone  Whether the skeleton's first part holds the trajectory bone.
*/
// 0x828478D8
FetchSys::FetchSys(Anim::DataBaseManager &dbm, const Anim::HierarchyData *skel, unsigned int numChars, unsigned int maxFetchNodes, float truncationOffset, bool hasTrajectoryBone)
: mSkel(skel),
  mTruncationOffset(truncationOffset),
  mHasTrajectoryBone(hasTrajectoryBone),
  mMaxFetches(numChars * maxFetchNodes),
  mDataBaseManager(&dbm),
  mFetchTimeCmdError(0.0f)
{
}

// 0x8283FAA0
FetchSys::~FetchSys()
{
}

/**
  \brief Splits an affine matrix into scale (the axis lengths), rotation and translation.
  \param mat     The matrix.
  \param sqt     Receives the scale, rotation and translation.
*/
// 0x82847980 (#line: the assert reports line 147, as in the binary)
void rwMatrixToSQT(const rw::math::vpu::Matrix44Affine &mat, Anim::SQTData &sqt)
{
    rw::math::vpu::Matrix44Affine localmat(mat);

    // Only the x axis is checked before the axes are divided by their lengths.
    const rw::math::vpu::Vector3 xAxis = mat.XAxis();
    const float scaleX = rw::math::vpu::Magnitude(xAxis);
#line 147
    XCORE_ASSERT_MSG(scaleX != 0.0f, "AnimCommandSystem::rwMatrixToSQT - Division by 0");
    sqt.mScale.SetX(scaleX);
    localmat.XAxis() = xAxis / scaleX;

    const rw::math::vpu::Vector3 yAxis = mat.YAxis();
    const float scaleY = rw::math::vpu::Magnitude(yAxis);
    sqt.mScale.SetY(scaleY);
    localmat.YAxis() = yAxis / scaleY;

    const rw::math::vpu::Vector3 zAxis = mat.ZAxis();
    const float scaleZ = rw::math::vpu::Magnitude(zAxis);
    sqt.mScale.SetZ(scaleZ);
    localmat.ZAxis() = zAxis / scaleZ;

    sqt.mQuat = rw::math::vpu::QuaternionFromMatrix44Affine(localmat, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    sqt.mTrans = localmat.Pos();
}

/**
  \brief Fills one extraction record per pose part that the skeleton has (in skeleton part order),
         or one that resets the bones when there is none.
  \param hdr            The pose.
  \param output         The SQT buffer to decode into.
  \param ExtractBuffer  The records.
  \param MaxSize        The number of records (negative: no limit).
  \return               The number of records filled.
*/
// 0x82853368 (#line: the asserts and the profile marker report lines 172, 177 and 197)
unsigned int FetchSys::BatchFetch(const Anim::DataHeaderSt *hdr, xcore::XVectorPtr<Anim::SQTData> output, ExtractType *ExtractBuffer, int MaxSize)
{
#line 172
    XCORE_ASSERT(output.GetPtr() != NULL);
    __dcbt(0, hdr);
    __dcbt(0, ExtractBuffer);
#line 177
    PROFILE_FUNCTION();

    const PoseData *pose = static_cast<const PoseData *>(hdr->GetData());
    const unsigned int nbBones = mSkel->GetNbBones();
    const unsigned int nbParts = mSkel->GetNbParts();
    const unsigned int nbPoseParts = pose->GetNbParts();
    const HierarchyPart *parts = mSkel->GetParts();
    unsigned int nbExtracts = 0;
    ExtractType *extract = ExtractBuffer;

    // The pose's parts are in skeleton part order, a subset of them.
    for (unsigned int partIdx = 0; partIdx < nbParts; ++partIdx)
    {
        if (nbExtracts >= nbPoseParts)
            break;

        __dcbt(128, extract);
        if (parts[partIdx].mPartNameIndex == pose->GetPartNameIndex(nbExtracts))
        {
            // A pose part: one frame, no blending (both blends 0xFFFF), no trajectory.
            const AnimationPart *posePart = pose->GetPart(nbExtracts);
            const unsigned int partOffset = mSkel->GetPartOffset(partIdx);
            const unsigned int partBones = mSkel->GetNbPartBones(partIdx);
            Anim::SQTData *sqtBuff = output.GetPtr();
            ExtractType &record = *extract++;
            record.header = posePart;
            record.headersize = 288;
            record.sqtBuff = sqtBuff;
            record.extraOut = NULL;
            record.currblend = 0xFFFF;
            record.prevblend = 0xFFFF;
            record.doTraj = 0;
            record.channelAnim = 0;
            record.data[0] = 0;
            record.data[1] = 0;
            record.prev[1] = 0;
            record.prev[0] = 0;
            record.sqtSize = nbBones;
            record.sqtOffset = partOffset;
            record.totalBones = partBones;
            ++nbExtracts;
#line 197
            XCORE_ASSERT_MSG(MaxSize < 0 || (int)nbExtracts < MaxSize, "Fetch extract buffer has exceed MaxSize\n");
        }
    }

    if (nbExtracts == 0)
    {
        ExtractBuffer->SetForClearToIdentity(false, nbBones, output, 0, nbBones);
        nbExtracts = 1;
    }

    return nbExtracts;
}

/**
  \brief Decodes a pose into an SQT buffer.
  \param hdr     The pose.
  \param output  The SQT buffer.
*/
// 0x82861E38 (#line: the profile marker reports line 213)
void FetchSys::Fetch(const Anim::DataHeaderSt *hdr, xcore::XVectorPtr<Anim::SQTData> output)
{
#line 213
    PROFILE_SCOPE(FetchPose);
    ExtractType extracts[kMaxFetchExtracts];
    const unsigned int nbExtracts = BatchFetch(hdr, output, extracts, kMaxFetchExtracts);

    const int fetchImpl = kFetchVectorized;
    if (fetchImpl == kFetchVector)
        Vector_ExtractPackedN(extracts, nbExtracts);
    else if (fetchImpl == kFetchTest)
        Test_ExtractPackedN(extracts, nbExtracts);
    else
        Scalar_ExtractPackedN(extracts, nbExtracts);
}

/**
  \brief Fills one extraction record per animation part that the skeleton has (in skeleton part
         order), or one that resets the bones when there is none. Each record decodes the frame
         pair around currTime; the trajectory part also decodes the pair around prevTime, so the
         decoder can apply the trajectory moved between the two (plus the animation's loop delta
         when it looped).
  \param hdr            The animation.
  \param prevTime       The previous time.
  \param currTime       The current time.
  \param nbLoops        The number of loops between the two times.
  \param blendframes    Whether to blend between frames (else frame 0 of each pair is used, after
                        mTruncationOffset is added).
  \param output         The SQT buffer to decode into.
  \param ExtractBuffer  The records.
  \param MaxSize        The number of records (negative: no limit).
  \return               The number of records filled.
*/
// 0x8284C440 (#line: the asserts report lines 268, 284, 287, 289, 290 and 340)
unsigned int FetchSys::BatchFetch(const Anim::DataHeaderSt *hdr, float prevTime, float currTime, unsigned int nbLoops, bool blendframes, xcore::XVectorPtr<Anim::SQTData> output, ExtractType *ExtractBuffer, int MaxSize)
{
#line 268
    XCORE_ASSERT(output.GetPtr() != NULL);
    __dcbt(0, hdr);
    __dcbt(0, ExtractBuffer);

    const AnimationData *anim = static_cast<const AnimationData *>(hdr->GetData());
    const unsigned int nbBones = mSkel->GetNbBones();
    const float nbFrames = anim->GetNbFrames();
    const float lastFrame = nbFrames - 1.0f;
    const unsigned int lastFrameIndex = (unsigned int)lastFrame;
#line 284
    XCORE_ASSERT_MSG(nbFrames >= 1.0f, "FetchSys::Fetch - Data Error animation with less than 1 frame");
    const float fps = anim->GetFPS();
#line 287
    XCORE_ASSERT_MSG(fps > 0.0f, "FetchSys::Fetch - Data Error invalid fps in animation");
#line 289
    XCORE_ASSERT_MSG(prevTime >= 0.0f && prevTime <= lastFrame / fps + mFetchTimeCmdError, "FetchSys::Fetch - time invalid");
    XCORE_ASSERT_MSG(currTime >= 0.0f && currTime <= lastFrame / fps + mFetchTimeCmdError, "FetchSys::Fetch - time invalid");

    // The frame pair around currTime, clamped to the last frame.
    float currFrame = fps * currTime;
    currFrame = (currFrame - lastFrame >= 0.0f) ? lastFrame : currFrame;
    const unsigned int currFrame0 = (unsigned int)((blendframes ? 0.0f : mTruncationOffset) + currFrame);
    unsigned int currFrame1 = currFrame0 + 1;
    if (currFrame1 > lastFrameIndex)
        currFrame1 = lastFrameIndex;

    float currBlend = 1.0f;
    if (blendframes)
        currBlend = currFrame - (float)currFrame0;

    const unsigned int nbAnimParts = anim->GetNbParts();
    const unsigned int nbParts = mSkel->GetNbParts();
    const HierarchyPart *parts = mSkel->GetParts();
    unsigned int animPartIdx = 0;
    unsigned int nbExtracts = 0;
    ExtractType *extract = ExtractBuffer;

    // The animation's parts are in skeleton part order, a subset of them.
    for (unsigned int partIdx = 0; partIdx < nbParts; ++partIdx)
    {
        if (animPartIdx >= nbAnimParts)
            break;

        __dcbt(128, extract);
        if (parts[partIdx].mPartNameIndex == anim->GetPartNameIndex(animPartIdx))
        {
            const AnimationPart *animPart = anim->GetPart(animPartIdx);
            ++animPartIdx;

            // The part at offset 0 holds the trajectory bone.
            if (mHasTrajectoryBone && mSkel->GetPartOffset(partIdx) == 0)
            {
                float prevFrame = fps * prevTime;
                prevFrame = (prevFrame - lastFrame >= 0.0f) ? lastFrame : prevFrame;
                const unsigned int prevFrame0 = (unsigned int)((blendframes ? 0.0f : mTruncationOffset) + prevFrame);
                unsigned int prevFrame1 = prevFrame0 + 1;
                if (prevFrame1 > lastFrameIndex)
                    prevFrame1 = lastFrameIndex;
                const float prevBlend = prevFrame - (float)prevFrame0;

                unsigned int frame1 = currFrame1;
                if (!blendframes)
                {
                    prevFrame1 = prevFrame0;
                    frame1 = currFrame0;
                }

                const rw::math::vpu::Vector3 &deltaT = (nbLoops != 0) ? anim->mTrajTransDelta : rw::math::vpu::GetVector3_Zero();
                const rw::math::vpu::Quaternion &deltaQ = (nbLoops != 0) ? anim->mTrajQuatDelta : rw::math::vpu::GetQuaternion_Identity();
                extract->SetWithTraj(animPart, anim->HasChannel(), mSkel->GetNbPartBones(partIdx), deltaT, deltaQ, currFrame0, frame1, currBlend, prevFrame0, prevFrame1, prevBlend, output, mSkel->GetPartOffset(partIdx), nbBones);
            }
            else
            {
                extract->Set(animPart, anim->HasChannel(), mSkel->GetNbPartBones(partIdx), currFrame0, blendframes ? currFrame1 : currFrame0, currBlend, output, mSkel->GetPartOffset(partIdx), nbBones);
            }

            ++extract;
            ++nbExtracts;
#line 340
            XCORE_ASSERT_MSG(MaxSize < 0 || (int)nbExtracts < MaxSize, "Fetch extract buffer has exceed MaxSize\n");
        }
    }

    if (nbExtracts == 0)
    {
        ExtractBuffer->SetForClearToIdentity(anim->HasChannel(), nbBones, output, 0, nbBones);
        return 1;
    }

    return nbExtracts;
}

/**
  \brief Decodes an animation's frames into an SQT buffer.
  \param hdr          The animation.
  \param prevTime     The previous time.
  \param currTime     The current time.
  \param nbLoops      The number of loops between the two times.
  \param blendframes  Whether to blend between frames.
  \param output       The SQT buffer.
*/
// 0x82861F30 (#line: the profile marker reports line 352)
void FetchSys::Fetch(const Anim::DataHeaderSt *hdr, float prevTime, float currTime, unsigned int nbLoops, bool blendframes, xcore::XVectorPtr<Anim::SQTData> output)
{
#line 352
    PROFILE_FUNCTION();
    ExtractType extracts[kMaxFetchExtracts];
    const unsigned int nbExtracts = BatchFetch(hdr, prevTime, currTime, nbLoops, blendframes, output, extracts, kMaxFetchExtracts);

    const int fetchImpl = kFetchVectorized;
    if (fetchImpl == kFetchVector)
        Vector_ExtractPackedN(extracts, nbExtracts);
    else if (fetchImpl == kFetchTest)
        Test_ExtractPackedN(extracts, nbExtracts);
    else
        Scalar_ExtractPackedN(extracts, nbExtracts);
}

} // namespace AnimCmd
} // namespace Anim
