// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_grinds_air: generated accessors for the "physics_grinds_air" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_GRINDS_AIR_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_GRINDS_AIR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Physics tuning of grind entries from the air: per grind kind (5-0, 50-50, boardslide, tip slide)
/// the angle range, Y angle assist and maximum distance, plus the maximum angle and offset change
/// per frame, the maximum offset distance, the number of frames to test, the stomp acceleration
/// adjust and the tip offset fraction; held by Sk8::GlobalAttributeCollection
/// (physics_grinds_air_default); all its attributes are layout attributes.
class physics_grinds_air : private Attrib::Instance
{
    typedef float TypeOf_AngleRange5_0;
    typedef float TypeOf_AngleRange50_50;
    typedef float TypeOf_AngleRangeBoardSlide;
    typedef float TypeOf_AngleRangeTipSlide;
    typedef float TypeOf_AngleYAssist5_0;
    typedef float TypeOf_AngleYAssist50_50;
    typedef float TypeOf_AngleYAssistBoardSlide;
    typedef float TypeOf_AngleYAssistTipSlide;
    typedef float TypeOf_MaxAngleDeltaPerFrame;
    typedef float TypeOf_MaxDist5_0;
    typedef float TypeOf_MaxDist50_50;
    typedef float TypeOf_MaxDistBoardSlide;
    typedef float TypeOf_MaxDistTipSlide;
    typedef float TypeOf_MaxOffsetDeltaPerFrame;
    typedef float TypeOf_MaxOffsetDist;
    typedef int TypeOf_NumFramesToTest;
    typedef float TypeOf_StompAccelerationAdjust;
    typedef float TypeOf_TipOffsetFraction;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float AngleYAssist5_0;
        int NumFramesToTest;
        float AngleRangeTipSlide;
        float TipOffsetFraction;
        float AngleYAssistBoardSlide;
        float MaxDistTipSlide;
        float MaxDist50_50;
        float AngleRange5_0;
        float AngleYAssist50_50;
        float MaxAngleDeltaPerFrame;
        float StompAccelerationAdjust;
        float MaxDist5_0;
        float MaxOffsetDist;
        float AngleRangeBoardSlide;
        float AngleRange50_50;
        float MaxOffsetDeltaPerFrame;
        float AngleYAssistTipSlide;
        float MaxDistBoardSlide;
    };

    // 0x830A2178
    static unsigned __int64 ClassKey()
    {
        return 0x1CFB42E0240B5B72ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830A9F60
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_grinds_air");
    }

    static void operator delete(void *, void *);

    // 0x830A9FD8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_grinds_air");
    }

    // 0x830AA058
    physics_grinds_air(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_grinds_air(const Attrib::RefSpec &, unsigned int);

    physics_grinds_air(const Attrib::Instance &);

    physics_grinds_air(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2170
    ~physics_grinds_air()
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

    const physics_grinds_air &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_grinds_air &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_grinds_air &) const;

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

    // 0x82DD53E0
    const float &AngleRange5_0() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngleRange5_0;
    }

    bool AngleRange5_0(float &) const;

    bool AngleRange5_0(Attrib::TAttrib<float> &) const;

    bool Set_AngleRange5_0(const float &);

    // 0x82DD53F0
    const float &AngleRange50_50() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngleRange50_50;
    }

    bool AngleRange50_50(float &) const;

    bool AngleRange50_50(Attrib::TAttrib<float> &) const;

    bool Set_AngleRange50_50(const float &);

    // 0x82DD5400
    const float &AngleRangeBoardSlide() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngleRangeBoardSlide;
    }

    bool AngleRangeBoardSlide(float &) const;

    bool AngleRangeBoardSlide(Attrib::TAttrib<float> &) const;

    bool Set_AngleRangeBoardSlide(const float &);

    // 0x82DD5410
    const float &AngleRangeTipSlide() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngleRangeTipSlide;
    }

    bool AngleRangeTipSlide(float &) const;

    bool AngleRangeTipSlide(Attrib::TAttrib<float> &) const;

    bool Set_AngleRangeTipSlide(const float &);

    // 0x82DD5420
    const float &AngleYAssist5_0() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngleYAssist5_0;
    }

    bool AngleYAssist5_0(float &) const;

    bool AngleYAssist5_0(Attrib::TAttrib<float> &) const;

    bool Set_AngleYAssist5_0(const float &);

    // 0x82DD5430
    const float &AngleYAssist50_50() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngleYAssist50_50;
    }

    bool AngleYAssist50_50(float &) const;

    bool AngleYAssist50_50(Attrib::TAttrib<float> &) const;

    bool Set_AngleYAssist50_50(const float &);

    // 0x82DD5440
    const float &AngleYAssistBoardSlide() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngleYAssistBoardSlide;
    }

    bool AngleYAssistBoardSlide(float &) const;

    bool AngleYAssistBoardSlide(Attrib::TAttrib<float> &) const;

    bool Set_AngleYAssistBoardSlide(const float &);

    // 0x82DD5450
    const float &AngleYAssistTipSlide() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AngleYAssistTipSlide;
    }

    bool AngleYAssistTipSlide(float &) const;

    bool AngleYAssistTipSlide(Attrib::TAttrib<float> &) const;

    bool Set_AngleYAssistTipSlide(const float &);

    // 0x82DD5460
    const float &MaxAngleDeltaPerFrame() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAngleDeltaPerFrame;
    }

    bool MaxAngleDeltaPerFrame(float &) const;

    bool MaxAngleDeltaPerFrame(Attrib::TAttrib<float> &) const;

    bool Set_MaxAngleDeltaPerFrame(const float &);

    // 0x82DD5470
    const float &MaxDist5_0() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDist5_0;
    }

    bool MaxDist5_0(float &) const;

    bool MaxDist5_0(Attrib::TAttrib<float> &) const;

    bool Set_MaxDist5_0(const float &);

    // 0x82DD5480
    const float &MaxDist50_50() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDist50_50;
    }

    bool MaxDist50_50(float &) const;

    bool MaxDist50_50(Attrib::TAttrib<float> &) const;

    bool Set_MaxDist50_50(const float &);

    // 0x82DD5490
    const float &MaxDistBoardSlide() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDistBoardSlide;
    }

    bool MaxDistBoardSlide(float &) const;

    bool MaxDistBoardSlide(Attrib::TAttrib<float> &) const;

    bool Set_MaxDistBoardSlide(const float &);

    // 0x82DD54A0
    const float &MaxDistTipSlide() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDistTipSlide;
    }

    bool MaxDistTipSlide(float &) const;

    bool MaxDistTipSlide(Attrib::TAttrib<float> &) const;

    bool Set_MaxDistTipSlide(const float &);

    // 0x82DD54B0
    const float &MaxOffsetDeltaPerFrame() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxOffsetDeltaPerFrame;
    }

    bool MaxOffsetDeltaPerFrame(float &) const;

    bool MaxOffsetDeltaPerFrame(Attrib::TAttrib<float> &) const;

    bool Set_MaxOffsetDeltaPerFrame(const float &);

    // 0x82DD54C0
    const float &MaxOffsetDist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxOffsetDist;
    }

    bool MaxOffsetDist(float &) const;

    bool MaxOffsetDist(Attrib::TAttrib<float> &) const;

    bool Set_MaxOffsetDist(const float &);

    // 0x82DD54D0
    const int &NumFramesToTest() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NumFramesToTest;
    }

    bool NumFramesToTest(int &) const;

    bool NumFramesToTest(Attrib::TAttrib<int> &) const;

    bool Set_NumFramesToTest(const int &);

    // 0x82DD54E0
    const float &StompAccelerationAdjust() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->StompAccelerationAdjust;
    }

    bool StompAccelerationAdjust(float &) const;

    bool StompAccelerationAdjust(Attrib::TAttrib<float> &) const;

    bool Set_StompAccelerationAdjust(const float &);

    // 0x82DD54F0
    const float &TipOffsetFraction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TipOffsetFraction;
    }

    bool TipOffsetFraction(float &) const;

    bool TipOffsetFraction(Attrib::TAttrib<float> &) const;

    bool Set_TipOffsetFraction(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_grinds_air &ConvertFromInstance(const Attrib::Instance &);

    static physics_grinds_air &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_GRINDS_AIR_H
