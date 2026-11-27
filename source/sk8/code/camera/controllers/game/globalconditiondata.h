// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The subject state the camera graph conditions share: whether the skater is on a road and beside grind ledges.

#ifndef CAMERA_CONTROLLERS_GAME_GLOBALCONDITIONDATA_H
#define CAMERA_CONTROLLERS_GAME_GLOBALCONDITIONDATA_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {

class Actor;
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Camera {

/// Subject state read by the camera graph conditions, from the physics output: on a road, a grind ledge to the
/// left or right, grinding.
class GlobalConditionData
{
    const Sk8::Physics::PhysOut *mPhysOut;
    bool mSkaterIsOnRoad;
    bool mIsGrindLedgeLeft;
    bool mIsGrindLedgeRight;
    bool mIsGrinding;

public:
    GlobalConditionData();

    void Update();

    void SetActor(const Sk8::Actor *actor);

private:
    void UpdateRoadData();

    void UpdateGrindLedgeData();

public:
    // 0x82968588
    bool GetSkaterIsOnRoad() const
    {
        return mSkaterIsOnRoad;
    }

    // 0x829684A8
    bool GetIsGrindLedgeLeft() const
    {
        return mIsGrindLedgeLeft;
    }

    // 0x82968520
    bool GetIsGrindLedgeRight() const
    {
        return mIsGrindLedgeRight;
    }
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_GLOBALCONDITIONDATA_H
