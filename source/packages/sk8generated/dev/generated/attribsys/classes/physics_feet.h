// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_feet: generated accessors for the "physics_feet" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FEET_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FEET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Tuning of the forces under the skater's feet: the minimum and maximum landing force and its
/// time, the anti-flip torque graphs, the centre-of-mass delta scalar and the wall-ride settings
/// (maximum time and wall angle, anti-gravity graph, foot force time, automatic jump); held by
/// Sk8::GlobalAttributeCollection (physics_feet_default), MaxTimeWallRidingForFootForce read by
/// Sk8::Physics::PhysState_PhysicsGround::UpdateSkateboard.
class physics_feet : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_AntiFlipTorqueX;
    typedef Sk8::PointNegGraphData8 TypeOf_AntiFlipTorqueZ;
    typedef float TypeOf_ComDeltaScalar;
    typedef float TypeOf_FootForceOffset;
    typedef float TypeOf_LandingForceTime;
    typedef float TypeOf_MaxLandingForce;
    typedef float TypeOf_MaxTimeWallRidingForFootForce;
    typedef float TypeOf_MinForce;
    typedef Sk8::PointNegGraphData8 TypeOf_WallRideAntiGravityVsTime;
    typedef float TypeOf_WallRideAutoJumpForce;
    typedef float TypeOf_WallRideAutoJumpHeight;
    typedef float TypeOf_WallRideAutoJumpYDownScalar;
    typedef float TypeOf_WallRideFootForceTime;
    typedef float TypeOf_WallRideMaxDotFloorWall;
    typedef float TypeOf_WallRideMaxTime;
    typedef float TypeOf_WallRideMaxWallY;
    typedef float TypeOf_WallRideVelTimeToConsider;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 WallRideAntiGravityVsTime;
        Sk8::PointNegGraphData8 AntiFlipTorqueX;
        Sk8::PointNegGraphData8 AntiFlipTorqueZ;
        float FootForceOffset;
        float WallRideAutoJumpYDownScalar;
        float WallRideVelTimeToConsider;
        float WallRideMaxWallY;
        float WallRideAutoJumpHeight;
        float LandingForceTime;
        float MaxLandingForce;
        float WallRideMaxTime;
        float MinForce;
        float WallRideMaxDotFloorWall;
        float WallRideFootForceTime;
        float WallRideAutoJumpForce;
        float ComDeltaScalar;
    };

    // 0x830A2240
    static unsigned __int64 ClassKey()
    {
        return 0x5338958C408B6009ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AA758
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_feet");
    }

    static void operator delete(void *, void *);

    // 0x830AA7D0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_feet");
    }

    // 0x830AA850
    physics_feet(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_feet(const Attrib::RefSpec &, unsigned int);

    physics_feet(const Attrib::Instance &);

    physics_feet(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2238
    ~physics_feet()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const physics_feet &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_feet &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_feet &) const;

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::GetParent;
    using Attrib::Instance::SetParent;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::IsDynamic;
    using Attrib::Instance::GetDynamicCollection;
    using Attrib::Instance::GetConstCollection;
    using Attrib::Instance::GetParentCollection;
    using Attrib::Instance::Get;
    using Attrib::Instance::Lookup;
    using Attrib::Instance::Contains;
    using Attrib::Instance::Iterator;
    using Attrib::Instance::LocalAttribCount;
    using Attrib::Instance::Add;
    using Attrib::Instance::Remove;
    using Attrib::Instance::Unmodify;
    using Attrib::Instance::Reserve;
    using Attrib::Instance::Flatten;
    using Attrib::Instance::Clone;
    using Attrib::Instance::Merge;
    using Attrib::Instance::GetMsgPort;
    using Attrib::Instance::SetMsgPort;

    // 0x82D70F70
    const Sk8::PointNegGraphData8 &AntiFlipTorqueX() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AntiFlipTorqueX;
    }

    bool AntiFlipTorqueX(Sk8::PointNegGraphData8 &) const;

    bool AntiFlipTorqueX(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_AntiFlipTorqueX(const Sk8::PointNegGraphData8 &);

    // 0x82D70F80
    const Sk8::PointNegGraphData8 &AntiFlipTorqueZ() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AntiFlipTorqueZ;
    }

    bool AntiFlipTorqueZ(Sk8::PointNegGraphData8 &) const;

    bool AntiFlipTorqueZ(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_AntiFlipTorqueZ(const Sk8::PointNegGraphData8 &);

    // 0x82DBEC70
    const float &ComDeltaScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ComDeltaScalar;
    }

    bool ComDeltaScalar(float &) const;

    bool ComDeltaScalar(Attrib::TAttrib<float> &) const;

    bool Set_ComDeltaScalar(const float &);

    // 0x82D70F90
    const float &FootForceOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FootForceOffset;
    }

    bool FootForceOffset(float &) const;

    bool FootForceOffset(Attrib::TAttrib<float> &) const;

    bool Set_FootForceOffset(const float &);

    // 0x82D70FA0
    const float &LandingForceTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LandingForceTime;
    }

    bool LandingForceTime(float &) const;

    bool LandingForceTime(Attrib::TAttrib<float> &) const;

    bool Set_LandingForceTime(const float &);

    // 0x82D70FB0
    const float &MaxLandingForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxLandingForce;
    }

    bool MaxLandingForce(float &) const;

    bool MaxLandingForce(Attrib::TAttrib<float> &) const;

    bool Set_MaxLandingForce(const float &);

    // 0x82DBDCC0
    const float &MaxTimeWallRidingForFootForce() const
    {
        const TypeOf_MaxTimeWallRidingForFootForce *value = static_cast<const TypeOf_MaxTimeWallRidingForFootForce *>(GetAttributePointer(0x21B212A085D31D3Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxTimeWallRidingForFootForce *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxTimeWallRidingForFootForce)));
    }

    bool MaxTimeWallRidingForFootForce(float &) const;

    bool MaxTimeWallRidingForFootForce(Attrib::TAttrib<float> &) const;

    bool Set_MaxTimeWallRidingForFootForce(const float &);

    // 0x82D70FC0
    const float &MinForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinForce;
    }

    bool MinForce(float &) const;

    bool MinForce(Attrib::TAttrib<float> &) const;

    bool Set_MinForce(const float &);

    // 0x82D70FD0
    const Sk8::PointNegGraphData8 &WallRideAntiGravityVsTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideAntiGravityVsTime;
    }

    bool WallRideAntiGravityVsTime(Sk8::PointNegGraphData8 &) const;

    bool WallRideAntiGravityVsTime(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_WallRideAntiGravityVsTime(const Sk8::PointNegGraphData8 &);

    // 0x82D70FE0
    const float &WallRideAutoJumpForce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideAutoJumpForce;
    }

    bool WallRideAutoJumpForce(float &) const;

    bool WallRideAutoJumpForce(Attrib::TAttrib<float> &) const;

    bool Set_WallRideAutoJumpForce(const float &);

    // 0x82D70FF0
    const float &WallRideAutoJumpHeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideAutoJumpHeight;
    }

    bool WallRideAutoJumpHeight(float &) const;

    bool WallRideAutoJumpHeight(Attrib::TAttrib<float> &) const;

    bool Set_WallRideAutoJumpHeight(const float &);

    // 0x82D71000
    const float &WallRideAutoJumpYDownScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideAutoJumpYDownScalar;
    }

    bool WallRideAutoJumpYDownScalar(float &) const;

    bool WallRideAutoJumpYDownScalar(Attrib::TAttrib<float> &) const;

    bool Set_WallRideAutoJumpYDownScalar(const float &);

    // 0x82D71010
    const float &WallRideFootForceTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideFootForceTime;
    }

    bool WallRideFootForceTime(float &) const;

    bool WallRideFootForceTime(Attrib::TAttrib<float> &) const;

    bool Set_WallRideFootForceTime(const float &);

    // 0x82D71020
    const float &WallRideMaxDotFloorWall() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideMaxDotFloorWall;
    }

    bool WallRideMaxDotFloorWall(float &) const;

    bool WallRideMaxDotFloorWall(Attrib::TAttrib<float> &) const;

    bool Set_WallRideMaxDotFloorWall(const float &);

    // 0x82D71030
    const float &WallRideMaxTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideMaxTime;
    }

    bool WallRideMaxTime(float &) const;

    bool WallRideMaxTime(Attrib::TAttrib<float> &) const;

    bool Set_WallRideMaxTime(const float &);

    // 0x82A40BF8
    const float &WallRideMaxWallY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideMaxWallY;
    }

    bool WallRideMaxWallY(float &) const;

    bool WallRideMaxWallY(Attrib::TAttrib<float> &) const;

    bool Set_WallRideMaxWallY(const float &);

    // 0x82D71040
    const float &WallRideVelTimeToConsider() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WallRideVelTimeToConsider;
    }

    bool WallRideVelTimeToConsider(float &) const;

    bool WallRideVelTimeToConsider(Attrib::TAttrib<float> &) const;

    bool Set_WallRideVelTimeToConsider(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_feet &ConvertFromInstance(const Attrib::Instance &);

    static physics_feet &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_FEET_H
