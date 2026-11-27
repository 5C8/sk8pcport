// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_jump: generated accessors for the "physics_jump" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_JUMP_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_JUMP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_grinds.h"
namespace Attrib {
namespace Gen {

/// Physics tuning of jumps: minimum, maximum and absolute minimum heights (also against speed),
/// jump adjust X and Z factors, the speed scalar against angle, the Y bonus and the Y scalar
/// against the ground normal, the minimum scalar, the speed response, vertical jumps (enable,
/// response, speed), adjust on prepare and the frames end collision stays disabled; held by
/// Sk8::GlobalAttributeCollection (physics_jump_default); all its attributes are layout attributes.
class physics_jump : private Attrib::Instance
{
    typedef float TypeOf_AbsoluteMinHeight;
    typedef bool TypeOf_AdjustOnPrepare;
    typedef int TypeOf_FramesToDisableEndCollision;
    typedef float TypeOf_JumpAdjustXFactor;
    typedef float TypeOf_JumpAdjustZFactor;
    typedef Sk8::PointNegGraphData8 TypeOf_JumpSpeedScalarVsAngle;
    typedef float TypeOf_JumpYBonusMax;
    typedef Sk8::PointNegGraphData8 TypeOf_JumpYScalarVsGroundNormalY;
    typedef float TypeOf_MaxHeight;
    typedef Sk8::PointGraphData8 TypeOf_MaxHeightVsSpeed;
    typedef float TypeOf_MinHeight;
    typedef Sk8::PointGraphData8 TypeOf_MinHeightVsSpeed;
    typedef float TypeOf_MinScalar;
    typedef float TypeOf_SpeedResponseMaxSpeed;
    typedef bool TypeOf_VerticalEnable;
    typedef Sk8::PointGraphData16 TypeOf_VerticalResponse;
    typedef float TypeOf_VerticalSpeed;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData16 VerticalResponse;
        Sk8::PointNegGraphData8 JumpYScalarVsGroundNormalY;
        Sk8::PointNegGraphData8 JumpSpeedScalarVsAngle;
        Sk8::PointGraphData8 MinHeightVsSpeed;
        Sk8::PointGraphData8 MaxHeightVsSpeed;
        bool VerticalEnable;
        float JumpAdjustZFactor;
        float MinScalar;
        int FramesToDisableEndCollision;
        float MaxHeight;
        float VerticalSpeed;
        float SpeedResponseMaxSpeed;
        bool AdjustOnPrepare;
        float JumpYBonusMax;
        float JumpAdjustXFactor;
        float AbsoluteMinHeight;
        float MinHeight;
    };

    // 0x830A22E0
    static unsigned __int64 ClassKey()
    {
        return 0xC2E0A8B6C13990FDull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AAEB0
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_jump");
    }

    static void operator delete(void *, void *);

    // 0x830AAF28
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_jump");
    }

    // 0x830AAFA8
    physics_jump(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_jump(const Attrib::RefSpec &, unsigned int);

    physics_jump(const Attrib::Instance &);

    physics_jump(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A22D8
    ~physics_jump()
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

    const physics_jump &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_jump &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_jump &) const;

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

    // 0x82D71220
    const float &AbsoluteMinHeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AbsoluteMinHeight;
    }

    bool AbsoluteMinHeight(float &) const;

    bool AbsoluteMinHeight(Attrib::TAttrib<float> &) const;

    bool Set_AbsoluteMinHeight(const float &);

    // 0x82D8DE88
    const bool &AdjustOnPrepare() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AdjustOnPrepare;
    }

    bool AdjustOnPrepare(bool &) const;

    bool AdjustOnPrepare(Attrib::TAttrib<bool> &) const;

    bool Set_AdjustOnPrepare(const bool &);

    // 0x82D71230
    const int &FramesToDisableEndCollision() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FramesToDisableEndCollision;
    }

    bool FramesToDisableEndCollision(int &) const;

    bool FramesToDisableEndCollision(Attrib::TAttrib<int> &) const;

    bool Set_FramesToDisableEndCollision(const int &);

    // 0x82D71240
    const float &JumpAdjustXFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JumpAdjustXFactor;
    }

    bool JumpAdjustXFactor(float &) const;

    bool JumpAdjustXFactor(Attrib::TAttrib<float> &) const;

    bool Set_JumpAdjustXFactor(const float &);

    // 0x82D71250
    const float &JumpAdjustZFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JumpAdjustZFactor;
    }

    bool JumpAdjustZFactor(float &) const;

    bool JumpAdjustZFactor(Attrib::TAttrib<float> &) const;

    bool Set_JumpAdjustZFactor(const float &);

    // 0x82D71260
    const Sk8::PointNegGraphData8 &JumpSpeedScalarVsAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JumpSpeedScalarVsAngle;
    }

    bool JumpSpeedScalarVsAngle(Sk8::PointNegGraphData8 &) const;

    bool JumpSpeedScalarVsAngle(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_JumpSpeedScalarVsAngle(const Sk8::PointNegGraphData8 &);

    // 0x82D71270
    const float &JumpYBonusMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JumpYBonusMax;
    }

    bool JumpYBonusMax(float &) const;

    bool JumpYBonusMax(Attrib::TAttrib<float> &) const;

    bool Set_JumpYBonusMax(const float &);

    // 0x82D71280
    const Sk8::PointNegGraphData8 &JumpYScalarVsGroundNormalY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->JumpYScalarVsGroundNormalY;
    }

    bool JumpYScalarVsGroundNormalY(Sk8::PointNegGraphData8 &) const;

    bool JumpYScalarVsGroundNormalY(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_JumpYScalarVsGroundNormalY(const Sk8::PointNegGraphData8 &);

    // 0x82D71290
    const float &MaxHeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxHeight;
    }

    bool MaxHeight(float &) const;

    bool MaxHeight(Attrib::TAttrib<float> &) const;

    bool Set_MaxHeight(const float &);

    // 0x82D712A0
    const Sk8::PointGraphData8 &MaxHeightVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxHeightVsSpeed;
    }

    bool MaxHeightVsSpeed(Sk8::PointGraphData8 &) const;

    bool MaxHeightVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_MaxHeightVsSpeed(const Sk8::PointGraphData8 &);

    // 0x82D712B0
    const float &MinHeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinHeight;
    }

    bool MinHeight(float &) const;

    bool MinHeight(Attrib::TAttrib<float> &) const;

    bool Set_MinHeight(const float &);

    // 0x82D712C0
    const Sk8::PointGraphData8 &MinHeightVsSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinHeightVsSpeed;
    }

    bool MinHeightVsSpeed(Sk8::PointGraphData8 &) const;

    bool MinHeightVsSpeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_MinHeightVsSpeed(const Sk8::PointGraphData8 &);

    // 0x82D712D0
    const float &MinScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinScalar;
    }

    bool MinScalar(float &) const;

    bool MinScalar(Attrib::TAttrib<float> &) const;

    bool Set_MinScalar(const float &);

    // 0x82D712E0
    const float &SpeedResponseMaxSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SpeedResponseMaxSpeed;
    }

    bool SpeedResponseMaxSpeed(float &) const;

    bool SpeedResponseMaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_SpeedResponseMaxSpeed(const float &);

    // 0x82D712F0
    const bool &VerticalEnable() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->VerticalEnable;
    }

    bool VerticalEnable(bool &) const;

    bool VerticalEnable(Attrib::TAttrib<bool> &) const;

    bool Set_VerticalEnable(const bool &);

    // 0x82D71300
    const Sk8::PointGraphData16 &VerticalResponse() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->VerticalResponse;
    }

    bool VerticalResponse(Sk8::PointGraphData16 &) const;

    bool VerticalResponse(Attrib::TAttrib<Sk8::PointGraphData16> &) const;

    bool Set_VerticalResponse(const Sk8::PointGraphData16 &);

    const float &VerticalSpeed() const;

    bool VerticalSpeed(float &) const;

    bool VerticalSpeed(Attrib::TAttrib<float> &) const;

    bool Set_VerticalSpeed(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_jump &ConvertFromInstance(const Attrib::Instance &);

    static physics_jump &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_JUMP_H
