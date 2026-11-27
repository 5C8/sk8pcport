// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::DynPassage: a passage between two pins whose curve is built at run time.

#ifndef LIVINGWORLD_RAIN_DYNPASSAGE_H
#define LIVINGWORLD_RAIN_DYNPASSAGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dyncurve.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// Passage built at run time between a lane of an origin pin and a lane of a destination pin: a DynCurve with a
/// speed limit and the parameter range of the curve in use.
class DynPassage
{
    DynCurve mCurve;
    rw::math::vpu::VecFloat mMaxPassageSpeed;
    rw::math::vpu::VecFloat mParamStartPos;
    rw::math::vpu::VecFloat mParamEndPos;
    unsigned int mOriginPinIndex;
    unsigned int mOriginLane;
    unsigned int mDestPinIndex;
    unsigned int mDestLane;
    bool mInitialized;
    bool mValid;

public:
    DynPassage();

    virtual ~DynPassage();

    void Init();

    void Deinit();

    void Update(float dT);

    // 0x82B20E60
    bool IsInitialized()
    {
        return mInitialized;
    }

    // 0x82B20E70
    bool IsValid()
    {
        return mValid;
    }

    // 0x82B7B418
    const DynCurve &GetCurve() const
    {
        return mCurve;
    }

    // 0x82B20E80
    DynCurve &GetCurve()
    {
        return mCurve;
    }

    const rw::math::vpu::VecFloat &GetMaxPassageSpeed() const;

    // 0x82B20E90
    const rw::math::vpu::VecFloat &GetParamStartPos() const
    {
        return mParamStartPos;
    }

    // 0x82B20EA0
    const rw::math::vpu::VecFloat &GetParamEndPos() const
    {
        return mParamEndPos;
    }

    unsigned int GetOriginPinIndex() const;

    // 0x82B20EB0
    unsigned int GetOriginLane() const
    {
        return mOriginLane;
    }

    unsigned int GetDestPinIndex() const;

    // 0x82B20EC0
    unsigned int GetDestLane() const
    {
        return mDestLane;
    }

    // 0x82B20ED0
    void SetValid(bool valid)
    {
        mValid = valid;
    }

    // 0x82B5CBB8
    void SetMaxPassageSpeed(const rw::math::vpu::VecFloat &maxPassageSpeed)
    {
        mMaxPassageSpeed = maxPassageSpeed;
    }

    // 0x82B5CBD0
    void SetParamStartPos(const rw::math::vpu::VecFloat &paramStartPos)
    {
        mParamStartPos = paramStartPos;
    }

    // 0x82B5CBE8
    void SetParamEndPos(const rw::math::vpu::VecFloat &paramEndPos)
    {
        mParamEndPos = paramEndPos;
    }

    // 0x82B5AD68
    void SetOriginPinIndex(int originPinIndex)
    {
        mOriginPinIndex = originPinIndex;
    }

    // 0x82B5AD78
    void SetOriginLane(int originLane)
    {
        mOriginLane = originLane;
    }

    // 0x82B5AD88
    void SetDestPinIndex(int destPinIndex)
    {
        mDestPinIndex = destPinIndex;
    }

    // 0x82B5AD98
    void SetDestLane(int destLane)
    {
        mDestLane = destLane;
    }

private:
    // 0x82B5ADA8
    void SetInitialized(bool initialized)
    {
        mInitialized = initialized;
    }
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_DYNPASSAGE_H
