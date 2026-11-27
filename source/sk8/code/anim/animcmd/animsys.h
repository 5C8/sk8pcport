// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::AnimCmd::FetchSys: the animation command system's frame fetcher (poses and animations from the database).

#ifndef ANIM_ANIMCMD_ANIMSYS_H
#define ANIM_ANIMCMD_ANIMSYS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "user/acsuserinclude.h"
#include "generated/attribsys/classes/aud_mapping_hash.h"
#include "anim/animcmd/extractpacked.h"
namespace Anim {
namespace AnimCmd {

struct ExtractType;

} // namespace AnimCmd

class DataBaseManager;
struct DataHeaderSt;
struct HierarchyData;
struct SQTData;   // defined in anim/animcmd/extractpacked.h

namespace AnimCmd {

/// AnimCmdSys::IFetchFrame implementation over the game's animation database: decodes a pose or
/// an animation's frames (between two times, with loops and frame blending) into SQT arrays, directly
/// or batched through extract buffers for the animation jobs.
class FetchSys : public AnimCmdSys::IFetchFrame
{
    const Anim::HierarchyData *mSkel;
    float mTruncationOffset;
    bool mHasTrajectoryBone;
    unsigned int mMaxFetches;
    Anim::DataBaseManager *mDataBaseManager;
    float mFetchTimeCmdError;

public:
    FetchSys(Anim::DataBaseManager &dbm, const Anim::HierarchyData *skel, unsigned int numChars, unsigned int maxFetchNodes, float truncationOffset, bool hasTrajectoryBone);

    virtual ~FetchSys();

    void Fetch(const Anim::DataHeaderSt *hdr, float prevTime, float currTime, unsigned int nbLoops, bool blendframes, xcore::XVectorPtr<Anim::SQTData> output);

    void Fetch(const Anim::DataHeaderSt *hdr, xcore::XVectorPtr<Anim::SQTData> output);

    unsigned int BatchFetch(const Anim::DataHeaderSt *hdr, xcore::XVectorPtr<Anim::SQTData> output, ExtractType *ExtractBuffer, int MaxSize);

    unsigned int BatchFetch(const Anim::DataHeaderSt *hdr, float prevTime, float currTime, unsigned int nbLoops, bool blendframes, xcore::XVectorPtr<Anim::SQTData> output, ExtractType *ExtractBuffer, int MaxSize);

    const unsigned int GetPoseGuid(const Anim::DataHeaderSt *hdr);

    const unsigned int GetAnimGuid(const Anim::DataHeaderSt *hdr);

    void SetHasTrajectoryBone(bool hasit)
    {
        mHasTrajectoryBone = hasit;
    }

    void SetFetchTimeCmdError(float error)
    {
        mFetchTimeCmdError = error;
    }

    virtual unsigned int FillExtractBuffers(bool IsPose, const unsigned int GUID, float prevtime, float currtime, unsigned int loops, bool blendframes, xcore::XVectorPtr<AnimCmdSys::SQTExt> output, unsigned int extraoutput, unsigned int ExtractBuffer);

    virtual void ExecuteBatchedFetch(unsigned int ExtractBuffer, unsigned int numExtractRecords);

    virtual void InitFetchSysForACS(unsigned int &MaxExtractRecords, unsigned int &ExtractRecordSize, unsigned int &MaxExtractsPerJob, unsigned int &MaxExtractsPerFetch, void *&pJobCode, bool useJob);

    virtual void GetSQTsForPose(const unsigned int PoseGUID, xcore::XVectorPtr<AnimCmdSys::SQTExt> output);

    virtual void GetSQTs(const unsigned int AnimGUID, float prevtime, float currtime, unsigned int loops, bool blendframes, xcore::XVectorPtr<AnimCmdSys::SQTExt> output);
};

bool CheckFloat(float f);

void rwMatrixToSQT(const rw::math::vpu::Matrix44Affine &mat, Anim::SQTData &sqt);

} // namespace AnimCmd
} // namespace Anim

#endif // ANIM_ANIMCMD_ANIMSYS_H
