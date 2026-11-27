// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld: generated accessors for the "livingworld" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/debugmanager_hash.h"
#include "livingworld/livingworldreflecttypes.h"
#include "reflect/livingworldreflect.h"
namespace Attrib {
namespace Gen {

/// Living World (traffic and pedestrian) tuning: traffic light green and yellow times, road lane
/// width, the tangent factors and parameter counts of the intersection and lane change passage
/// paths, the road segment parameter count, the no-passage lag time, the share of a pedestrian walk
/// spent walking briskly, and which collisions (with the skater, the world, the world only in hi-
/// fi) entities do.
class livingworld : private Attrib::Instance
{
    typedef bool TypeOf_DoSkaterCollisions;
    typedef bool TypeOf_DoWorldCollisions;
    typedef bool TypeOf_DoWorldCollisionsOnlyInHiFi;
    typedef float TypeOf_GreenLightTime;
    typedef float TypeOf_IntersectionPassageTangentFactor;
    typedef float TypeOf_LaneChangePassageTangentFactor;
    typedef float TypeOf_NoPassageLagTime;
    typedef signed char TypeOf_NumIntersectionPassageParameters;
    typedef signed char TypeOf_NumLaneChangePassageParameters;
    typedef signed char TypeOf_NumRoadSegmentParameters;
    typedef float TypeOf_PedBriskWalkDurationPercentage;
    typedef float TypeOf_RoadLaneWidth;
    typedef float TypeOf_YellowLightTime;

public:
    // 0x82AC74E0
    static unsigned __int64 ClassKey()
    {
        return 0xF97B9086CAA50C53ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82AD43A8
    livingworld(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    livingworld(const Attrib::RefSpec &, unsigned int);

    livingworld(const Attrib::Instance &);

    livingworld(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82AC74D8
    ~livingworld()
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

    const livingworld &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld &) const;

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

    // 0x82B22780
    const bool &DoSkaterCollisions() const
    {
        const TypeOf_DoSkaterCollisions *value = static_cast<const TypeOf_DoSkaterCollisions *>(GetAttributePointer(0x3BCAC7A14C4EBF5Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DoSkaterCollisions *>(Attrib::DefaultDataArea(sizeof(TypeOf_DoSkaterCollisions)));
    }

    bool DoSkaterCollisions(bool &) const;

    bool DoSkaterCollisions(Attrib::TAttrib<bool> &) const;

    bool Set_DoSkaterCollisions(const bool &);

    // 0x82B227E0
    const bool &DoWorldCollisions() const
    {
        const TypeOf_DoWorldCollisions *value = static_cast<const TypeOf_DoWorldCollisions *>(GetAttributePointer(0xAF6DEE43DCF73377ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DoWorldCollisions *>(Attrib::DefaultDataArea(sizeof(TypeOf_DoWorldCollisions)));
    }

    bool DoWorldCollisions(bool &) const;

    bool DoWorldCollisions(Attrib::TAttrib<bool> &) const;

    bool Set_DoWorldCollisions(const bool &);

    // 0x82B22840
    const bool &DoWorldCollisionsOnlyInHiFi() const
    {
        const TypeOf_DoWorldCollisionsOnlyInHiFi *value = static_cast<const TypeOf_DoWorldCollisionsOnlyInHiFi *>(GetAttributePointer(0x64D008557785F9B6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DoWorldCollisionsOnlyInHiFi *>(Attrib::DefaultDataArea(sizeof(TypeOf_DoWorldCollisionsOnlyInHiFi)));
    }

    bool DoWorldCollisionsOnlyInHiFi(bool &) const;

    bool DoWorldCollisionsOnlyInHiFi(Attrib::TAttrib<bool> &) const;

    bool Set_DoWorldCollisionsOnlyInHiFi(const bool &);

    // 0x82AC7500
    const float &GreenLightTime() const
    {
        const TypeOf_GreenLightTime *value = static_cast<const TypeOf_GreenLightTime *>(GetAttributePointer(0x3836077DEFB6F008ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GreenLightTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_GreenLightTime)));
    }

    bool GreenLightTime(float &) const;

    bool GreenLightTime(Attrib::TAttrib<float> &) const;

    bool Set_GreenLightTime(const float &);

    const float &IntersectionPassageTangentFactor() const;

    bool IntersectionPassageTangentFactor(float &) const;

    bool IntersectionPassageTangentFactor(Attrib::TAttrib<float> &) const;

    bool Set_IntersectionPassageTangentFactor(const float &);

    // 0x82B1F8D0
    const float &LaneChangePassageTangentFactor() const
    {
        const TypeOf_LaneChangePassageTangentFactor *value = static_cast<const TypeOf_LaneChangePassageTangentFactor *>(GetAttributePointer(0xD2C11CC10C9E0E49ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LaneChangePassageTangentFactor *>(Attrib::DefaultDataArea(sizeof(TypeOf_LaneChangePassageTangentFactor)));
    }

    bool LaneChangePassageTangentFactor(float &) const;

    bool LaneChangePassageTangentFactor(Attrib::TAttrib<float> &) const;

    bool Set_LaneChangePassageTangentFactor(const float &);

    // 0x82AC7560
    const float &NoPassageLagTime() const
    {
        const TypeOf_NoPassageLagTime *value = static_cast<const TypeOf_NoPassageLagTime *>(GetAttributePointer(0x2C0CE3766A0074CDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_NoPassageLagTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_NoPassageLagTime)));
    }

    bool NoPassageLagTime(float &) const;

    bool NoPassageLagTime(Attrib::TAttrib<float> &) const;

    bool Set_NoPassageLagTime(const float &);

    const signed char &NumIntersectionPassageParameters() const;

    bool NumIntersectionPassageParameters(signed char &) const;

    bool NumIntersectionPassageParameters(Attrib::TAttrib<signed char> &) const;

    bool Set_NumIntersectionPassageParameters(const signed char &);

    // 0x82B1F930
    const signed char &NumLaneChangePassageParameters() const
    {
        const TypeOf_NumLaneChangePassageParameters *value = static_cast<const TypeOf_NumLaneChangePassageParameters *>(GetAttributePointer(0xE35079BDD5BAE286ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_NumLaneChangePassageParameters *>(Attrib::DefaultDataArea(sizeof(TypeOf_NumLaneChangePassageParameters)));
    }

    bool NumLaneChangePassageParameters(signed char &) const;

    bool NumLaneChangePassageParameters(Attrib::TAttrib<signed char> &) const;

    bool Set_NumLaneChangePassageParameters(const signed char &);

    const signed char &NumRoadSegmentParameters() const;

    bool NumRoadSegmentParameters(signed char &) const;

    bool NumRoadSegmentParameters(Attrib::TAttrib<signed char> &) const;

    bool Set_NumRoadSegmentParameters(const signed char &);

    // 0x82AC75C0
    const float &PedBriskWalkDurationPercentage() const
    {
        const TypeOf_PedBriskWalkDurationPercentage *value = static_cast<const TypeOf_PedBriskWalkDurationPercentage *>(GetAttributePointer(0x5E41C959D17527CCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PedBriskWalkDurationPercentage *>(Attrib::DefaultDataArea(sizeof(TypeOf_PedBriskWalkDurationPercentage)));
    }

    bool PedBriskWalkDurationPercentage(float &) const;

    bool PedBriskWalkDurationPercentage(Attrib::TAttrib<float> &) const;

    bool Set_PedBriskWalkDurationPercentage(const float &);

    const float &RoadLaneWidth() const;

    bool RoadLaneWidth(float &) const;

    bool RoadLaneWidth(Attrib::TAttrib<float> &) const;

    bool Set_RoadLaneWidth(const float &);

    // 0x82AC7620
    const float &YellowLightTime() const
    {
        const TypeOf_YellowLightTime *value = static_cast<const TypeOf_YellowLightTime *>(GetAttributePointer(0xCFCA94D67E0B234Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_YellowLightTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_YellowLightTime)));
    }

    bool YellowLightTime(float &) const;

    bool YellowLightTime(Attrib::TAttrib<float> &) const;

    bool Set_YellowLightTime(const float &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld &ConvertFromInstance(const Attrib::Instance &);

    static livingworld &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_H
