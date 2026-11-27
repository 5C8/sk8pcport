// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The packed-animation decoders: extraction records (ExtractType) and the scalar/VMX decoders.

#ifndef ANIM_ANIMCMD_EXTRACTPACKED_H
#define ANIM_ANIMCMD_EXTRACTPACKED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/xvectorallocator.h"

namespace Anim {

struct AnimationPart;
/// A joint's pose: scale, rotation and translation (the animation fetch output, Animatable::mTrajectory).
struct SQTData
{
    rw::math::vpu::Vector3 mScale;
    rw::math::vpu::Quaternion mQuat;
    rw::math::vpu::Vector3 mTrans;
};

namespace AnimCmd {

/// One extraction record for the packed-animation decoders (Vector_/Scalar_/Test_ExtractPackedN):
/// which frames of one animation part to decode, blended how, into which bones of which SQT
/// buffer, and optionally the trajectory delta to apply (64 bytes, filled by FetchSys::BatchFetch).
struct ExtractType
{
    rw::math::vpu::Quaternion deltaQ;
    float deltaT[3];
    const Anim::AnimationPart *header;
    Anim::SQTData *sqtBuff;
    Anim::SQTData *extraOut;
    unsigned short doTraj;
    unsigned short channelAnim;
    unsigned short headersize;
    unsigned short currblend;
    unsigned short prevblend;
    unsigned short totalBones;
    unsigned short data[2];
    unsigned short prev[2];
    unsigned short sqtSize;
    unsigned short sqtOffset;

    /**
      \brief Sets up decoding of frames _currFrame0 and _currFrame1 of a part, blended by _currblend
             (stored in 1/65535 units), without trajectory.
    */
    // 0x82842B18
    void Set(const Anim::AnimationPart *_header, bool _channelAnim, unsigned int _totalBones, unsigned int _currFrame0, unsigned int _currFrame1, float _currblend, xcore::XVectorPtr<Anim::SQTData> _output, unsigned int _outputoffset, unsigned int _outputsize)
    {
        header = _header;
        headersize = 288;
        prevblend = 0xFFFF;
        data[0] = _currFrame0;
        data[1] = _currFrame1;
        sqtBuff = _output.GetPtr();
        extraOut = NULL;
        totalBones = _totalBones;
        doTraj = 0;
        prev[1] = 0;
        prev[0] = 0;
        channelAnim = _channelAnim != 0;
        sqtSize = _outputsize;
        sqtOffset = _outputoffset;
        currblend = (unsigned short)(_currblend * 65535.0f);
    }

    /**
      \brief As Set, and also decodes the previous frames (_prevFrame0, _prevFrame1 blended by
             _prevblend) to apply the trajectory delta (_deltaT, _deltaQ).
    */
    // 0x8284AD48
    void SetWithTraj(const Anim::AnimationPart *_header, bool _channelAnim, unsigned int _totalBones, const rw::math::vpu::Vector3 &_deltaT, const rw::math::vpu::Quaternion &_deltaQ, unsigned int _currFrame0, unsigned int _currFrame1, float _currblend, unsigned int _prevFrame0, unsigned int _prevFrame1, float _prevblend, xcore::XVectorPtr<Anim::SQTData> _output, unsigned int _outputoffset, unsigned int _outputsize)
    {
        deltaT[0] = _deltaT.GetX();
        deltaT[1] = _deltaT.GetY();
        deltaT[2] = _deltaT.GetZ();
        deltaQ = _deltaQ;
        header = _header;
        headersize = 288;
        extraOut = NULL;
        totalBones = _totalBones;
        doTraj = 1;
        channelAnim = _channelAnim != 0;
        sqtBuff = _output.GetPtr();
        data[0] = _currFrame0;
        data[1] = _currFrame1;
        prev[0] = _prevFrame0;
        prev[1] = _prevFrame1;
        sqtSize = _outputsize;
        sqtOffset = _outputoffset;
        currblend = (unsigned short)(_currblend * 65535.0f);
        prevblend = (unsigned short)(_prevblend * 65535.0f);
    }

    /**
      \brief Sets up a record without animation data, which resets the bones to the identity.
    */
    // 0x82842BC0
    void SetForClearToIdentity(bool _channelAnim, unsigned int _totalBones, xcore::XVectorPtr<Anim::SQTData> _output, unsigned int _outputoffset, unsigned int _outputsize)
    {
        header = NULL;
        extraOut = NULL;
        totalBones = _totalBones;
        doTraj = 0;
        channelAnim = _channelAnim != 0;
        currblend = 0xFFFF;
        prevblend = 0xFFFF;
        sqtBuff = _output.GetPtr();
        data[1] = 0;
        data[0] = 0;
        prev[1] = 0;
        prev[0] = 0;
        sqtSize = _outputsize;
        sqtOffset = _outputoffset;
    }

    // 0x8283C2D8
    void SetExtraOutput(Anim::SQTData *extraOutput)
    {
        extraOut = extraOutput;
    }
};

void rwMatrixToSQT2(const rw::math::vpu::Matrix44Affine &mat, Anim::SQTData &sqt);

void TrajectoryCalculation(Anim::SQTData *trajBone, bool channelAnim, float channelCoef, const rw::math::vpu::Quaternion &prevTrajQuat, const rw::math::vpu::Vector3 &prevTrajTrans, const rw::math::vpu::Quaternion &deltaQ, const rw::math::vpu::Vector3 &deltaT);

void vec_nlerp(__vector4 t, __vector4 zero, __vector4 one, __vector4 half, __vector4 vRotCorrection, __vector4 q0x, __vector4 q0y, __vector4 q0z, __vector4 q0w, __vector4 q1x, __vector4 q1y, __vector4 q1z, __vector4 q1w, __vector4 &rx, __vector4 &ry, __vector4 &rz, __vector4 &rw);

void vec_trigclamp(__vector4 A, __vector4 vPi, __vector4 vPosFactors, __vector4 vNegFactors, __vector4 &signcosA, __vector4 &invertA, __vector4 &result);

void vec_sincos(__vector4 A, __vector4 vPosFactors, __vector4 vNegFactors, __vector4 vfac3to6, __vector4 vfac7to10, __vector4 vfac11to13, __vector4 &sinA, __vector4 &cosA);

void vec_unpack4quat32(__vector4 pq, __vector4 twoPow10minus1, __vector4 twoPow11minus1, __vector4 invTwoPow11minus1, __vector4 invTwoPow10minus1TimesPi, __vector4 invTwoPow11minus1Times2Pi, __vector4 vPosFactors, __vector4 vNegFactors, __vector4 vfac3to6, __vector4 vfac7to10, __vector4 vfac11to13, __vector4 &qx, __vector4 &qy, __vector4 &qz, __vector4 &qw);

void Vector_ExtractPackedN(ExtractType *ExtractBuffer, unsigned int ExtractBuffSize);

void Scalar_ExtractPackedN(ExtractType *ExtractBuffer, unsigned int ExtractBuffSize);

void Test_ExtractPackedN(ExtractType *ExtractBuffer, unsigned int ExtractBuffSize);

void ExtractPackedN(ExtractType *ExtractBuffer, unsigned int ExtractBuffSize);

void FetchJob(unsigned int spuID, unsigned int data, unsigned int dataSize, unsigned int numExtractRecords);

/// The values of extractpacked.cpp's kFetchVectorized: which decoder ExtractPackedN (and FetchSys) runs.
enum
{
    kFetchScalar = 0,
    kFetchVector = 1,
    kFetchTest = 2
};

} // namespace AnimCmd
} // namespace Anim

#endif // ANIM_ANIMCMD_EXTRACTPACKED_H
