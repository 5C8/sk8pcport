// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_reckoning: generated accessors for the "physics_reckoning" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_RECKONING_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_RECKONING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "physics/physdata.h"
#include "rw/math/vpu/vector3.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_wipeout.h"
namespace Attrib {
namespace Gen {

/// Skater physics reckoning tuning: up vector smoothing and limits (ground, air, grind), ground
/// normal blending, deck tilt against slope, rotation and distance to the target, flip and spin
/// speed smoothing, dynamic speed damping, vert jump alignment and the trajectory probe.
class physics_reckoning : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_Air_MaxUpVectAngleDelta;
    typedef Sk8::PointNegGraphData8 TypeOf_DeckAngleUsageVsSpeed;
    typedef float TypeOf_DynamicSpeedDamping;
    typedef float TypeOf_DynamicSpeedMaxDelta;
    typedef Sk8::PointGraphData8 TypeOf_DynamicSpeedMaxDeltaGraphZ;
    typedef float TypeOf_DynamicSpeedMaxDeltaXScale;
    typedef float TypeOf_DynamicUpVectorDamping;
    typedef Sk8::PointGraphData8 TypeOf_DynamicUpVsGroundY;
    typedef float TypeOf_ExtraSideDamping;
    typedef rw::math::vpu::Vector3 TypeOf_FlipAxisAdjustment;
    typedef float TypeOf_FlipBodySpinScalar;
    typedef float TypeOf_FlipMaxSpeed;
    typedef float TypeOf_FlipScalar;
    typedef float TypeOf_FlipSpeedSmoothingFactor;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_GroundNormalSmoothing;
    typedef float TypeOf_GroundTorqueMinSpeed;
    typedef Sk8::PointGraphData8 TypeOf_GroundVectorBlendGraph;
    typedef Sk8::PointGraphData8 TypeOf_GroundVectorBlendVsSpeed;
    typedef float TypeOf_GroundVMaxBlendDelta;
    typedef float TypeOf_MaxAllowedGroundNormalFromUp;
    typedef float TypeOf_MinAngleToUseGroundVector;
    typedef int TypeOf_MinTrajectorySize;
    typedef int TypeOf_MinWheelsToUseGroundVector;
    typedef Sk8::PointNegGraphData8 TypeOf_SpinSpeedMaxDelta;
    typedef float TypeOf_SpinSpeedSmoothingFactor;
    typedef Sk8::PointNegGraphData8 TypeOf_TiltBlendVsDistTowards;
    typedef float TypeOf_TiltMaxVelDelta;
    typedef float TypeOf_TiltProportianalBlend;
    typedef bool TypeOf_TiltUseUpVectDist;
    typedef bool TypeOf_TiltUseUpVectSpeed;
    typedef Sk8::PointNegGraphData8 TypeOf_TiltVsDistToTarget;
    typedef Sk8::PointGraphData8 TypeOf_TiltVsRotAir;
    typedef Sk8::PointGraphData8 TypeOf_TiltVsRotGround;
    typedef Sk8::PointGraphData8 TypeOf_TiltVsSlopeAir;
    typedef Sk8::PointGraphData8 TypeOf_TiltVsSlopeGround;
    typedef float TypeOf_TrajectoryDisplacement;
    typedef Sk8::PointGraphData8 TypeOf_TrajectoryDispVsGroundNorm;
    typedef Sk8::PointGraphData8 TypeOf_TrajectoryDispVsSpeed;
    typedef float TypeOf_TrajectoryRadius;
    typedef float TypeOf_UpVectAntiWobbleDamping;
    typedef float TypeOf_UpVectorMaxAcceleration;
    typedef Sk8::PointGraphData8 TypeOf_UpVectorMaxDeltaVsSpeed;
    typedef float TypeOf_UpVectorSmoothingAir;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_UpVectorSmoothingFast;
    typedef float TypeOf_UpVectorSmoothingGrind;
    typedef Sk8::Physics::PhysicsControllerData TypeOf_UpVectorSmoothingSlow;
    typedef Sk8::PointGraphData8 TypeOf_UpVectorSmoothingVsSpeed;
    typedef float TypeOf_UpVectorSpeedDamping;
    typedef float TypeOf_UpVectorSpeedFactor;
    typedef float TypeOf_UpVectorSpeedMax;
    typedef float TypeOf_VertJumpAlignFactor;
    typedef float TypeOf_VertJumpAlignMaxAngle;
    typedef float TypeOf_VertJumpAlignMaxGroundNormalY;
    typedef float TypeOf_VertJumpAlignMinJumpDirY;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        rw::math::vpu::Vector3 FlipAxisAdjustment;
        Sk8::PointNegGraphData8 DeckAngleUsageVsSpeed;
        Sk8::PointNegGraphData8 SpinSpeedMaxDelta;
        Sk8::PointNegGraphData8 TiltVsDistToTarget;
        Sk8::PointNegGraphData8 Air_MaxUpVectAngleDelta;
        Sk8::PointNegGraphData8 TiltBlendVsDistTowards;
        Sk8::PointGraphData8 TiltVsRotAir;
        Sk8::PointGraphData8 DynamicUpVsGroundY;
        Sk8::PointGraphData8 TiltVsRotGround;
        Sk8::PointGraphData8 UpVectorSmoothingVsSpeed;
        Sk8::PointGraphData8 UpVectorMaxDeltaVsSpeed;
        Sk8::PointGraphData8 GroundVectorBlendVsSpeed;
        Sk8::PointGraphData8 TrajectoryDispVsGroundNorm;
        Sk8::PointGraphData8 TiltVsSlopeGround;
        Sk8::PointGraphData8 GroundVectorBlendGraph;
        Sk8::PointGraphData8 DynamicSpeedMaxDeltaGraphZ;
        Sk8::PointGraphData8 TiltVsSlopeAir;
        Sk8::PointGraphData8 TrajectoryDispVsSpeed;
        Sk8::Physics::PhysicsControllerData UpVectorSmoothingFast;
        Sk8::Physics::PhysicsControllerData GroundNormalSmoothing;
        Sk8::Physics::PhysicsControllerData UpVectorSmoothingSlow;
        float DynamicSpeedDamping;
        float MaxAllowedGroundNormalFromUp;
        float UpVectorSmoothingGrind;
        float UpVectorMaxAcceleration;
        float FlipSpeedSmoothingFactor;
        float VertJumpAlignMaxAngle;
        bool TiltUseUpVectSpeed;
        float TrajectoryDisplacement;
        float GroundVMaxBlendDelta;
        int MinWheelsToUseGroundVector;
        float ExtraSideDamping;
        float DynamicSpeedMaxDelta;
        float UpVectorSpeedMax;
        float GroundTorqueMinSpeed;
        float FlipScalar;
        int MinTrajectorySize;
        float TiltMaxVelDelta;
        float UpVectAntiWobbleDamping;
        float UpVectorSpeedDamping;
        float TrajectoryRadius;
        float DynamicUpVectorDamping;
        float VertJumpAlignMinJumpDirY;
        float UpVectorSmoothingAir;
        float VertJumpAlignFactor;
        float FlipBodySpinScalar;
        float TiltProportianalBlend;
        float UpVectorSpeedFactor;
        float VertJumpAlignMaxGroundNormalY;
        bool TiltUseUpVectDist;
        float DynamicSpeedMaxDeltaXScale;
        float FlipMaxSpeed;
        float MinAngleToUseGroundVector;
        float SpinSpeedSmoothingFactor;

        _LayoutStruct();
    };

    // 0x82D0C158
    static unsigned __int64 ClassKey()
    {
        return 0x7CE1B6B581709C6Full;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AB048
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_reckoning");
    }

    static void operator delete(void *, void *);

    // 0x830AB0C0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_reckoning");
    }

    // 0x82D14F68
    physics_reckoning(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_reckoning(const Attrib::RefSpec &, unsigned int);

    physics_reckoning(const Attrib::Instance &);

    physics_reckoning(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D0C150
    ~physics_reckoning()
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

    const physics_reckoning &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_reckoning &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_reckoning &) const;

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

    // 0x82DD17D8
    const Sk8::PointNegGraphData8 &Air_MaxUpVectAngleDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Air_MaxUpVectAngleDelta;
    }

    bool Air_MaxUpVectAngleDelta(Sk8::PointNegGraphData8 &) const;

    bool Air_MaxUpVectAngleDelta(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_Air_MaxUpVectAngleDelta(const Sk8::PointNegGraphData8 &);

    // 0x82DD17E8
    const Sk8::PointNegGraphData8 &DeckAngleUsageVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckAngleUsageVsSpeed;
    }

    bool DeckAngleUsageVsSpeed(Sk8::PointNegGraphData8 &) const;

    bool DeckAngleUsageVsSpeed(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_DeckAngleUsageVsSpeed(const Sk8::PointNegGraphData8 &);

    // 0x82D718A0
    const float &DynamicSpeedDamping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DynamicSpeedDamping;
    }

    bool DynamicSpeedDamping(float &) const;

    bool DynamicSpeedDamping(Attrib::TAttrib<float> &) const;

    bool Set_DynamicSpeedDamping(const float &);

    // 0x82D718B0
    const float &DynamicSpeedMaxDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DynamicSpeedMaxDelta;
    }

    bool DynamicSpeedMaxDelta(float &) const;

    bool DynamicSpeedMaxDelta(Attrib::TAttrib<float> &) const;

    bool Set_DynamicSpeedMaxDelta(const float &);

    // 0x82D718C0
    const Sk8::PointGraphData8 &DynamicSpeedMaxDeltaGraphZ() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DynamicSpeedMaxDeltaGraphZ;
    }

    bool DynamicSpeedMaxDeltaGraphZ(Sk8::PointGraphData8 &) const;

    bool DynamicSpeedMaxDeltaGraphZ(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_DynamicSpeedMaxDeltaGraphZ(const Sk8::PointGraphData8 &);

    // 0x82D718D0
    const float &DynamicSpeedMaxDeltaXScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DynamicSpeedMaxDeltaXScale;
    }

    bool DynamicSpeedMaxDeltaXScale(float &) const;

    bool DynamicSpeedMaxDeltaXScale(Attrib::TAttrib<float> &) const;

    bool Set_DynamicSpeedMaxDeltaXScale(const float &);

    // 0x82D718E0
    const float &DynamicUpVectorDamping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DynamicUpVectorDamping;
    }

    bool DynamicUpVectorDamping(float &) const;

    bool DynamicUpVectorDamping(Attrib::TAttrib<float> &) const;

    bool Set_DynamicUpVectorDamping(const float &);

    // 0x82DD17F8
    const Sk8::PointGraphData8 &DynamicUpVsGroundY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DynamicUpVsGroundY;
    }

    bool DynamicUpVsGroundY(Sk8::PointGraphData8 &) const;

    bool DynamicUpVsGroundY(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_DynamicUpVsGroundY(const Sk8::PointGraphData8 &);

    // 0x82DD1808
    const float &ExtraSideDamping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ExtraSideDamping;
    }

    bool ExtraSideDamping(float &) const;

    bool ExtraSideDamping(Attrib::TAttrib<float> &) const;

    bool Set_ExtraSideDamping(const float &);

    // 0x82DD1818
    const rw::math::vpu::Vector3 &FlipAxisAdjustment() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FlipAxisAdjustment;
    }

    bool FlipAxisAdjustment(rw::math::vpu::Vector3 &) const;

    bool FlipAxisAdjustment(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_FlipAxisAdjustment(const rw::math::vpu::Vector3 &);

    // 0x82DD1828
    const float &FlipBodySpinScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FlipBodySpinScalar;
    }

    bool FlipBodySpinScalar(float &) const;

    bool FlipBodySpinScalar(Attrib::TAttrib<float> &) const;

    bool Set_FlipBodySpinScalar(const float &);

    // 0x82DD1838
    const float &FlipMaxSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FlipMaxSpeed;
    }

    bool FlipMaxSpeed(float &) const;

    bool FlipMaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_FlipMaxSpeed(const float &);

    // 0x82DBF198
    const float &FlipScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FlipScalar;
    }

    bool FlipScalar(float &) const;

    bool FlipScalar(Attrib::TAttrib<float> &) const;

    bool Set_FlipScalar(const float &);

    // 0x82DD1848
    const float &FlipSpeedSmoothingFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FlipSpeedSmoothingFactor;
    }

    bool FlipSpeedSmoothingFactor(float &) const;

    bool FlipSpeedSmoothingFactor(Attrib::TAttrib<float> &) const;

    bool Set_FlipSpeedSmoothingFactor(const float &);

    // 0x82DD1858
    const Sk8::Physics::PhysicsControllerData &GroundNormalSmoothing() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundNormalSmoothing;
    }

    bool GroundNormalSmoothing(Sk8::Physics::PhysicsControllerData &) const;

    bool GroundNormalSmoothing(Attrib::TAttrib<Sk8::Physics::PhysicsControllerData> &) const;

    bool Set_GroundNormalSmoothing(const Sk8::Physics::PhysicsControllerData &);

    const float &GroundTorqueMinSpeed() const;

    bool GroundTorqueMinSpeed(float &) const;

    bool GroundTorqueMinSpeed(Attrib::TAttrib<float> &) const;

    bool Set_GroundTorqueMinSpeed(const float &);

    // 0x82DD1868
    const Sk8::PointGraphData8 &GroundVectorBlendGraph() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundVectorBlendGraph;
    }

    bool GroundVectorBlendGraph(Sk8::PointGraphData8 &) const;

    bool GroundVectorBlendGraph(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_GroundVectorBlendGraph(const Sk8::PointGraphData8 &);

    // 0x82DD1878
    const Sk8::PointGraphData8 &GroundVectorBlendVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundVectorBlendVsSpeed;
    }

    bool GroundVectorBlendVsSpeed(Sk8::PointGraphData8 &) const;

    bool GroundVectorBlendVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_GroundVectorBlendVsSpeed(const Sk8::PointGraphData8 &);

    // 0x82DD1888
    const float &GroundVMaxBlendDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundVMaxBlendDelta;
    }

    bool GroundVMaxBlendDelta(float &) const;

    bool GroundVMaxBlendDelta(Attrib::TAttrib<float> &) const;

    bool Set_GroundVMaxBlendDelta(const float &);

    // 0x82D718F0
    const float &MaxAllowedGroundNormalFromUp() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAllowedGroundNormalFromUp;
    }

    bool MaxAllowedGroundNormalFromUp(float &) const;

    bool MaxAllowedGroundNormalFromUp(Attrib::TAttrib<float> &) const;

    bool Set_MaxAllowedGroundNormalFromUp(const float &);

    // 0x82DD1898
    const float &MinAngleToUseGroundVector() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinAngleToUseGroundVector;
    }

    bool MinAngleToUseGroundVector(float &) const;

    bool MinAngleToUseGroundVector(Attrib::TAttrib<float> &) const;

    bool Set_MinAngleToUseGroundVector(const float &);

    // 0x82DD18A8
    const int &MinTrajectorySize() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinTrajectorySize;
    }

    bool MinTrajectorySize(int &) const;

    bool MinTrajectorySize(Attrib::TAttrib<int> &) const;

    bool Set_MinTrajectorySize(const int &);

    // 0x82DD18B8
    const int &MinWheelsToUseGroundVector() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinWheelsToUseGroundVector;
    }

    bool MinWheelsToUseGroundVector(int &) const;

    bool MinWheelsToUseGroundVector(Attrib::TAttrib<int> &) const;

    bool Set_MinWheelsToUseGroundVector(const int &);

    // 0x82DD18C8
    const Sk8::PointNegGraphData8 &SpinSpeedMaxDelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpinSpeedMaxDelta;
    }

    bool SpinSpeedMaxDelta(Sk8::PointNegGraphData8 &) const;

    bool SpinSpeedMaxDelta(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_SpinSpeedMaxDelta(const Sk8::PointNegGraphData8 &);

    // 0x82DD18D8
    const float &SpinSpeedSmoothingFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpinSpeedSmoothingFactor;
    }

    bool SpinSpeedSmoothingFactor(float &) const;

    bool SpinSpeedSmoothingFactor(Attrib::TAttrib<float> &) const;

    bool Set_SpinSpeedSmoothingFactor(const float &);

    const Sk8::PointNegGraphData8 &TiltBlendVsDistTowards() const;

    bool TiltBlendVsDistTowards(Sk8::PointNegGraphData8 &) const;

    bool TiltBlendVsDistTowards(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_TiltBlendVsDistTowards(const Sk8::PointNegGraphData8 &);

    const float &TiltMaxVelDelta() const;

    bool TiltMaxVelDelta(float &) const;

    bool TiltMaxVelDelta(Attrib::TAttrib<float> &) const;

    bool Set_TiltMaxVelDelta(const float &);

    const float &TiltProportianalBlend() const;

    bool TiltProportianalBlend(float &) const;

    bool TiltProportianalBlend(Attrib::TAttrib<float> &) const;

    bool Set_TiltProportianalBlend(const float &);

    const bool &TiltUseUpVectDist() const;

    bool TiltUseUpVectDist(bool &) const;

    bool TiltUseUpVectDist(Attrib::TAttrib<bool> &) const;

    bool Set_TiltUseUpVectDist(const bool &);

    const bool &TiltUseUpVectSpeed() const;

    bool TiltUseUpVectSpeed(bool &) const;

    bool TiltUseUpVectSpeed(Attrib::TAttrib<bool> &) const;

    bool Set_TiltUseUpVectSpeed(const bool &);

    const Sk8::PointNegGraphData8 &TiltVsDistToTarget() const;

    bool TiltVsDistToTarget(Sk8::PointNegGraphData8 &) const;

    bool TiltVsDistToTarget(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_TiltVsDistToTarget(const Sk8::PointNegGraphData8 &);

    // 0x82DD18E8
    const Sk8::PointGraphData8 &TiltVsRotAir() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TiltVsRotAir;
    }

    bool TiltVsRotAir(Sk8::PointGraphData8 &) const;

    bool TiltVsRotAir(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_TiltVsRotAir(const Sk8::PointGraphData8 &);

    // 0x82DD18F8
    const Sk8::PointGraphData8 &TiltVsRotGround() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TiltVsRotGround;
    }

    bool TiltVsRotGround(Sk8::PointGraphData8 &) const;

    bool TiltVsRotGround(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_TiltVsRotGround(const Sk8::PointGraphData8 &);

    // 0x82DD1908
    const Sk8::PointGraphData8 &TiltVsSlopeAir() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TiltVsSlopeAir;
    }

    bool TiltVsSlopeAir(Sk8::PointGraphData8 &) const;

    bool TiltVsSlopeAir(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_TiltVsSlopeAir(const Sk8::PointGraphData8 &);

    // 0x82DD1918
    const Sk8::PointGraphData8 &TiltVsSlopeGround() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TiltVsSlopeGround;
    }

    bool TiltVsSlopeGround(Sk8::PointGraphData8 &) const;

    bool TiltVsSlopeGround(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_TiltVsSlopeGround(const Sk8::PointGraphData8 &);

    // 0x82DD1928
    const float &TrajectoryDisplacement() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrajectoryDisplacement;
    }

    bool TrajectoryDisplacement(float &) const;

    bool TrajectoryDisplacement(Attrib::TAttrib<float> &) const;

    bool Set_TrajectoryDisplacement(const float &);

    // 0x82DD1938
    const Sk8::PointGraphData8 &TrajectoryDispVsGroundNorm() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrajectoryDispVsGroundNorm;
    }

    bool TrajectoryDispVsGroundNorm(Sk8::PointGraphData8 &) const;

    bool TrajectoryDispVsGroundNorm(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_TrajectoryDispVsGroundNorm(const Sk8::PointGraphData8 &);

    // 0x82DD1948
    const Sk8::PointGraphData8 &TrajectoryDispVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrajectoryDispVsSpeed;
    }

    bool TrajectoryDispVsSpeed(Sk8::PointGraphData8 &) const;

    bool TrajectoryDispVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_TrajectoryDispVsSpeed(const Sk8::PointGraphData8 &);

    // 0x82DD1958
    const float &TrajectoryRadius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrajectoryRadius;
    }

    bool TrajectoryRadius(float &) const;

    bool TrajectoryRadius(Attrib::TAttrib<float> &) const;

    bool Set_TrajectoryRadius(const float &);

    // 0x82DD1968
    const float &UpVectAntiWobbleDamping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UpVectAntiWobbleDamping;
    }

    bool UpVectAntiWobbleDamping(float &) const;

    bool UpVectAntiWobbleDamping(Attrib::TAttrib<float> &) const;

    bool Set_UpVectAntiWobbleDamping(const float &);

    // 0x82DD1978
    const float &UpVectorMaxAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UpVectorMaxAcceleration;
    }

    bool UpVectorMaxAcceleration(float &) const;

    bool UpVectorMaxAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_UpVectorMaxAcceleration(const float &);

    // 0x82DD1988
    const Sk8::PointGraphData8 &UpVectorMaxDeltaVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UpVectorMaxDeltaVsSpeed;
    }

    bool UpVectorMaxDeltaVsSpeed(Sk8::PointGraphData8 &) const;

    bool UpVectorMaxDeltaVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_UpVectorMaxDeltaVsSpeed(const Sk8::PointGraphData8 &);

    const float &UpVectorSmoothingAir() const;

    bool UpVectorSmoothingAir(float &) const;

    bool UpVectorSmoothingAir(Attrib::TAttrib<float> &) const;

    bool Set_UpVectorSmoothingAir(const float &);

    // 0x82DD1998
    const Sk8::Physics::PhysicsControllerData &UpVectorSmoothingFast() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UpVectorSmoothingFast;
    }

    bool UpVectorSmoothingFast(Sk8::Physics::PhysicsControllerData &) const;

    bool UpVectorSmoothingFast(Attrib::TAttrib<Sk8::Physics::PhysicsControllerData> &) const;

    bool Set_UpVectorSmoothingFast(const Sk8::Physics::PhysicsControllerData &);

    const float &UpVectorSmoothingGrind() const;

    bool UpVectorSmoothingGrind(float &) const;

    bool UpVectorSmoothingGrind(Attrib::TAttrib<float> &) const;

    bool Set_UpVectorSmoothingGrind(const float &);

    // 0x82DD19A8
    const Sk8::Physics::PhysicsControllerData &UpVectorSmoothingSlow() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UpVectorSmoothingSlow;
    }

    bool UpVectorSmoothingSlow(Sk8::Physics::PhysicsControllerData &) const;

    bool UpVectorSmoothingSlow(Attrib::TAttrib<Sk8::Physics::PhysicsControllerData> &) const;

    bool Set_UpVectorSmoothingSlow(const Sk8::Physics::PhysicsControllerData &);

    // 0x82DD19B8
    const Sk8::PointGraphData8 &UpVectorSmoothingVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UpVectorSmoothingVsSpeed;
    }

    bool UpVectorSmoothingVsSpeed(Sk8::PointGraphData8 &) const;

    bool UpVectorSmoothingVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_UpVectorSmoothingVsSpeed(const Sk8::PointGraphData8 &);

    const float &UpVectorSpeedDamping() const;

    bool UpVectorSpeedDamping(float &) const;

    bool UpVectorSpeedDamping(Attrib::TAttrib<float> &) const;

    bool Set_UpVectorSpeedDamping(const float &);

    const float &UpVectorSpeedFactor() const;

    bool UpVectorSpeedFactor(float &) const;

    bool UpVectorSpeedFactor(Attrib::TAttrib<float> &) const;

    bool Set_UpVectorSpeedFactor(const float &);

    const float &UpVectorSpeedMax() const;

    bool UpVectorSpeedMax(float &) const;

    bool UpVectorSpeedMax(Attrib::TAttrib<float> &) const;

    bool Set_UpVectorSpeedMax(const float &);

    // 0x82DD19C8
    const float &VertJumpAlignFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->VertJumpAlignFactor;
    }

    bool VertJumpAlignFactor(float &) const;

    bool VertJumpAlignFactor(Attrib::TAttrib<float> &) const;

    bool Set_VertJumpAlignFactor(const float &);

    // 0x82DD19D8
    const float &VertJumpAlignMaxAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->VertJumpAlignMaxAngle;
    }

    bool VertJumpAlignMaxAngle(float &) const;

    bool VertJumpAlignMaxAngle(Attrib::TAttrib<float> &) const;

    bool Set_VertJumpAlignMaxAngle(const float &);

    // 0x82DD19E8
    const float &VertJumpAlignMaxGroundNormalY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->VertJumpAlignMaxGroundNormalY;
    }

    bool VertJumpAlignMaxGroundNormalY(float &) const;

    bool VertJumpAlignMaxGroundNormalY(Attrib::TAttrib<float> &) const;

    bool Set_VertJumpAlignMaxGroundNormalY(const float &);

    // 0x82DD19F8
    const float &VertJumpAlignMinJumpDirY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->VertJumpAlignMinJumpDirY;
    }

    bool VertJumpAlignMinJumpDirY(float &) const;

    bool VertJumpAlignMinJumpDirY(Attrib::TAttrib<float> &) const;

    bool Set_VertJumpAlignMinJumpDirY(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_reckoning &ConvertFromInstance(const Attrib::Instance &);

    static physics_reckoning &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_RECKONING_H
