// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_census: generated accessors for the "livingworld_census" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_CENSUS_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_CENSUS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "livingworld/livingworldreflecttypes.h"
#include "generated/attribsys/classes/livingworld_categorygroups.h"
namespace Attrib {
namespace Gen {

/// Living-world census targets: a census entry each for pedestrians, pedestrian groups and
/// vehicles, the minimum vehicle target and the conversation and gathering percentages; read by
/// Sk8::LivingWorld::CensusMan (constructor, GetPointCensusInfo,
/// WorldPainterKeyChangeMessageHandler).
class livingworld_census : private Attrib::Instance
{
    typedef float TypeOf_ConversationPercentage;
    typedef float TypeOf_GatheringPercentage;
    typedef int TypeOf_MinVehicleTarget;
    typedef Sk8::LivingWorld::tLWCensusEntry TypeOf_Pedestrians;
    typedef Sk8::LivingWorld::tLWCensusEntry TypeOf_PedGroups;
    typedef Sk8::LivingWorld::tLWCensusEntry TypeOf_Vehicles;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::LivingWorld::tLWCensusEntry Vehicles;
        Sk8::LivingWorld::tLWCensusEntry PedGroups;
        Sk8::LivingWorld::tLWCensusEntry Pedestrians;

        _LayoutStruct();

        ~_LayoutStruct();
    };

    // 0x82AC7688
    static unsigned __int64 ClassKey()
    {
        return 0x1B7BA2772F011BCDull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82AD4420
    livingworld_census(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    livingworld_census(const Attrib::RefSpec &, unsigned int);

    livingworld_census(const Attrib::Instance &);

    livingworld_census(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82AC7680
    ~livingworld_census()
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

    const livingworld_census &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_census &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_census &) const;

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

    const float &ConversationPercentage() const;

    bool ConversationPercentage(float &) const;

    bool ConversationPercentage(Attrib::TAttrib<float> &) const;

    bool Set_ConversationPercentage(const float &);

    const float &GatheringPercentage() const;

    bool GatheringPercentage(float &) const;

    bool GatheringPercentage(Attrib::TAttrib<float> &) const;

    bool Set_GatheringPercentage(const float &);

    // 0x82AC76A8
    const int &MinVehicleTarget() const
    {
        const TypeOf_MinVehicleTarget *value = static_cast<const TypeOf_MinVehicleTarget *>(GetAttributePointer(0xFFE5E258BD468196ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinVehicleTarget *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinVehicleTarget)));
    }

    bool MinVehicleTarget(int &) const;

    bool MinVehicleTarget(Attrib::TAttrib<int> &) const;

    bool Set_MinVehicleTarget(const int &);

    // 0x82AD44C0
    const Sk8::LivingWorld::tLWCensusEntry &Pedestrians() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Pedestrians;
    }

    // 0x82AD44D0
    bool Pedestrians(Sk8::LivingWorld::tLWCensusEntry &result) const
    {
        result = static_cast<const _LayoutStruct *>(GetLayoutPointer())->Pedestrians;
        return true;
    }

    bool Pedestrians(Attrib::TAttrib<Sk8::LivingWorld::tLWCensusEntry> &) const;

    bool Set_Pedestrians(const Sk8::LivingWorld::tLWCensusEntry &);

    // 0x82AD4538
    const Sk8::LivingWorld::tLWCensusEntry &PedGroups() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PedGroups;
    }

    // 0x82AD4548
    bool PedGroups(Sk8::LivingWorld::tLWCensusEntry &result) const
    {
        result = static_cast<const _LayoutStruct *>(GetLayoutPointer())->PedGroups;
        return true;
    }

    bool PedGroups(Attrib::TAttrib<Sk8::LivingWorld::tLWCensusEntry> &) const;

    bool Set_PedGroups(const Sk8::LivingWorld::tLWCensusEntry &);

    // 0x82AD45B0
    const Sk8::LivingWorld::tLWCensusEntry &Vehicles() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Vehicles;
    }

    // 0x82AD45C0
    bool Vehicles(Sk8::LivingWorld::tLWCensusEntry &result) const
    {
        result = static_cast<const _LayoutStruct *>(GetLayoutPointer())->Vehicles;
        return true;
    }

    bool Vehicles(Attrib::TAttrib<Sk8::LivingWorld::tLWCensusEntry> &) const;

    bool Set_Vehicles(const Sk8::LivingWorld::tLWCensusEntry &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_census &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_census &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_CENSUS_H
