// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::Passage: a way through an intersection from one lane to another.

#ifndef LIVINGWORLD_RAIN_PASSAGE_H
#define LIVINGWORLD_RAIN_PASSAGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "curve.h"
#include "EASTL/fixed_list.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// A way through an intersection from an origin pin and lane to a destination pin and lane (the
/// pegasus::tRAINPassage data), the curve vehicles follow along it and the vehicles on it.
class Passage
{
    typedef eastl::fixed_list<unsigned int,16,0,eastl::allocator> IndexList;
    pegasus::tRAINPassage *mpPegasusPassage;
    eastl::fixed_list<unsigned int,16,0,eastl::allocator> mVehicleList;
    Curve mCurve;
    bool mValid;

public:
    Passage(pegasus::tRAINPassage *pPegasusPassage);

    virtual ~Passage();

    void Init();

    void Deinit();

    void Update(float dT);

    bool IsValid();

    const Curve &GetCurve() const;

    // 0x82B20E10
    Curve &GetCurve()
    {
        return mCurve;
    }

    // 0x82AC85D0
    eastl::fixed_list<unsigned int,16,0,eastl::allocator> &GetVehicleList()
    {
        return mVehicleList;
    }

    const eastl::fixed_list<unsigned int,16,0,eastl::allocator> &GetVehicleList() const;

    // 0x82B5AD38
    float GetMaxPassageSpeed() const
    {
        return mpPegasusPassage->m_fMaxPassageSpeed;
    }

    // 0x82B5AD48
    unsigned int GetOriginPinIndex() const
    {
        return mpPegasusPassage->m_iOriginPinIndex;
    }

    // 0x82B20E20
    unsigned int GetOriginLane() const
    {
        return mpPegasusPassage->m_iOriginLane;
    }

    // 0x82B20E30
    unsigned int GetDestPinIndex() const
    {
        return mpPegasusPassage->m_iDestPinIndex;
    }

    // 0x82B20E40
    unsigned int GetDestLane() const
    {
        return mpPegasusPassage->m_iDestLane;
    }

    // 0x82B5AD58
    void SetValid(bool valid)
    {
        mValid = valid;
    }
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_PASSAGE_H
