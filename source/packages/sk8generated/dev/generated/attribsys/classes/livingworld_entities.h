// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_entities: generated accessors for the "livingworld_entities" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITIES_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITIES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/livingworld_census_hash.h"
namespace Attrib {
namespace Gen {

/// A Living World entity type (pedestrian, vehicle or prop): its model, animation, audio and state
/// graph, the spawn, no-spawn and cull radii, the velocity limits after a collision, whether it
/// recognizes amateur, pro and icon skaters, and its pedestrian group, prop, vehicle and driver
/// references; read by Sk8::LivingWorld::CensusMan::SpawnByType and Sk8::Pedestrian.
class livingworld_entities : private Attrib::Instance
{
    typedef Attrib::RefSpec TypeOf_AnimationInfo;
    typedef Attrib::RefSpec TypeOf_Audio_Characteristics;
    typedef bool TypeOf_AvailableInAnimViewer;
    typedef bool TypeOf_CanRecognizeAmature;
    typedef bool TypeOf_CanRecognizeIcon;
    typedef bool TypeOf_CanRecognizePro;
    typedef Attrib::RefSpec TypeOf_ContainedProp;
    typedef float TypeOf_Cull_Radius;
    typedef const char *TypeOf_EntityName;
    typedef bool TypeOf_HasModel;
    typedef Attrib::RefSpec TypeOf_HeadTracking;
    typedef float TypeOf_MaxAngularVelAfterCollision;
    typedef float TypeOf_MaxLinearVelAfterCollision;
    typedef Attrib::RefSpec TypeOf_Model;
    typedef float TypeOf_No_Spawn_Radius;
    typedef Attrib::RefSpec TypeOf_PedGroupMembers;
    typedef Attrib::RefSpec TypeOf_PostAdjust;
    typedef Attrib::RefSpec TypeOf_PropCharacteristic;
    typedef bool TypeOf_SlideableAfterCollision;
    typedef float TypeOf_Spawn_Radius;
    typedef const char *TypeOf_StateGraphFileName;
    typedef Attrib::RefSpec TypeOf_VehicleCharacteristic;
    typedef Attrib::RefSpec TypeOf_VehicleDriver;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float Cull_Radius;
        float No_Spawn_Radius;
        float Spawn_Radius;
    };

    // 0x829B2790
    static unsigned __int64 ClassKey()
    {
        return 0x60D703C77CAB1631ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x829B9520
    livingworld_entities(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x829B94C0
    livingworld_entities(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    livingworld_entities(const Attrib::Instance &);

    livingworld_entities(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x829B2788
    ~livingworld_entities()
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

    const livingworld_entities &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    // 0x829B95C0
    bool operator==(const livingworld_entities &rhs) const
    {
        return GetConstCollection() == rhs.GetConstCollection();
    }

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_entities &) const;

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

    // 0x82AC6EF0
    const Attrib::RefSpec &AnimationInfo() const
    {
        const TypeOf_AnimationInfo *value = static_cast<const TypeOf_AnimationInfo *>(GetAttributePointer(0x00367B8F33E79C43ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AnimationInfo *>(Attrib::DefaultDataArea(sizeof(TypeOf_AnimationInfo)));
    }

    bool AnimationInfo(Attrib::RefSpec &) const;

    bool AnimationInfo(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_AnimationInfo(const Attrib::RefSpec &);

    // 0x82B1F990
    const Attrib::RefSpec &Audio_Characteristics() const
    {
        const TypeOf_Audio_Characteristics *value = static_cast<const TypeOf_Audio_Characteristics *>(GetAttributePointer(0xBA2DDD830C731EE4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Audio_Characteristics *>(Attrib::DefaultDataArea(sizeof(TypeOf_Audio_Characteristics)));
    }

    bool Audio_Characteristics(Attrib::RefSpec &) const;

    bool Audio_Characteristics(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_Audio_Characteristics(const Attrib::RefSpec &);

    // 0x82AC6F50
    const bool &AvailableInAnimViewer() const
    {
        const TypeOf_AvailableInAnimViewer *value = static_cast<const TypeOf_AvailableInAnimViewer *>(GetAttributePointer(0xA577823970F47F4Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AvailableInAnimViewer *>(Attrib::DefaultDataArea(sizeof(TypeOf_AvailableInAnimViewer)));
    }

    bool AvailableInAnimViewer(bool &) const;

    bool AvailableInAnimViewer(Attrib::TAttrib<bool> &) const;

    bool Set_AvailableInAnimViewer(const bool &);

    // 0x82B1F9F0
    const bool &CanRecognizeAmature() const
    {
        const TypeOf_CanRecognizeAmature *value = static_cast<const TypeOf_CanRecognizeAmature *>(GetAttributePointer(0x2466B253F1C06FB4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_CanRecognizeAmature *>(Attrib::DefaultDataArea(sizeof(TypeOf_CanRecognizeAmature)));
    }

    bool CanRecognizeAmature(bool &) const;

    bool CanRecognizeAmature(Attrib::TAttrib<bool> &) const;

    bool Set_CanRecognizeAmature(const bool &);

    // 0x82B1FA50
    const bool &CanRecognizeIcon() const
    {
        const TypeOf_CanRecognizeIcon *value = static_cast<const TypeOf_CanRecognizeIcon *>(GetAttributePointer(0x664E1C9ED575BE14ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_CanRecognizeIcon *>(Attrib::DefaultDataArea(sizeof(TypeOf_CanRecognizeIcon)));
    }

    bool CanRecognizeIcon(bool &) const;

    bool CanRecognizeIcon(Attrib::TAttrib<bool> &) const;

    bool Set_CanRecognizeIcon(const bool &);

    // 0x82B1FAB0
    const bool &CanRecognizePro() const
    {
        const TypeOf_CanRecognizePro *value = static_cast<const TypeOf_CanRecognizePro *>(GetAttributePointer(0xF4FC0E887CEBA519ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_CanRecognizePro *>(Attrib::DefaultDataArea(sizeof(TypeOf_CanRecognizePro)));
    }

    bool CanRecognizePro(bool &) const;

    bool CanRecognizePro(Attrib::TAttrib<bool> &) const;

    bool Set_CanRecognizePro(const bool &);

    // 0x82B1FB10
    const Attrib::RefSpec &ContainedProp(unsigned int index) const
    {
        const TypeOf_ContainedProp *value = static_cast<const TypeOf_ContainedProp *>(GetAttributePointer(0x3EB77FB8CA81C99Bull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ContainedProp *>(Attrib::DefaultDataArea(sizeof(TypeOf_ContainedProp)));
    }

    bool ContainedProp(Attrib::RefSpec &, unsigned int) const;

    bool ContainedProp(Attrib::TAttrib<Attrib::RefSpec> &) const;

    // 0x82B1FB70
    unsigned int Num_ContainedProp() const
    {
        return Get(0x3EB77FB8CA81C99Bull).GetLength();
    }

    bool Set_ContainedProp(const Attrib::RefSpec &, unsigned int);

    // 0x829B95E0
    const float &Cull_Radius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Cull_Radius;
    }

    bool Cull_Radius(float &) const;

    bool Cull_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Cull_Radius(const float &);

    const char *const &EntityName() const;

    bool EntityName(const char *&) const;

    bool EntityName(Attrib::TAttrib<char const *> &) const;

    bool Set_EntityName(const char *const &);

    const bool &HasModel() const;

    bool HasModel(bool &) const;

    bool HasModel(Attrib::TAttrib<bool> &) const;

    bool Set_HasModel(const bool &);

    // 0x82B1FBE0
    const Attrib::RefSpec &HeadTracking() const
    {
        const TypeOf_HeadTracking *value = static_cast<const TypeOf_HeadTracking *>(GetAttributePointer(0x14227727EAD7F757ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HeadTracking *>(Attrib::DefaultDataArea(sizeof(TypeOf_HeadTracking)));
    }

    bool HeadTracking(Attrib::RefSpec &) const;

    bool HeadTracking(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_HeadTracking(const Attrib::RefSpec &);

    // 0x82B1FC40
    const float &MaxAngularVelAfterCollision() const
    {
        const TypeOf_MaxAngularVelAfterCollision *value = static_cast<const TypeOf_MaxAngularVelAfterCollision *>(GetAttributePointer(0x797AA1D5F828819Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxAngularVelAfterCollision *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxAngularVelAfterCollision)));
    }

    bool MaxAngularVelAfterCollision(float &) const;

    bool MaxAngularVelAfterCollision(Attrib::TAttrib<float> &) const;

    bool Set_MaxAngularVelAfterCollision(const float &);

    // 0x82B1FCA0
    const float &MaxLinearVelAfterCollision() const
    {
        const TypeOf_MaxLinearVelAfterCollision *value = static_cast<const TypeOf_MaxLinearVelAfterCollision *>(GetAttributePointer(0xC04236FB548697D0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxLinearVelAfterCollision *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxLinearVelAfterCollision)));
    }

    bool MaxLinearVelAfterCollision(float &) const;

    bool MaxLinearVelAfterCollision(Attrib::TAttrib<float> &) const;

    bool Set_MaxLinearVelAfterCollision(const float &);

    // 0x829B27B0
    const Attrib::RefSpec &Model() const
    {
        const TypeOf_Model *value = static_cast<const TypeOf_Model *>(GetAttributePointer(0x7DFFA6187E2DE132ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Model *>(Attrib::DefaultDataArea(sizeof(TypeOf_Model)));
    }

    bool Model(Attrib::RefSpec &) const;

    bool Model(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_Model(const Attrib::RefSpec &);

    // 0x82AD4058
    const float &No_Spawn_Radius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->No_Spawn_Radius;
    }

    bool No_Spawn_Radius(float &) const;

    bool No_Spawn_Radius(Attrib::TAttrib<float> &) const;

    bool Set_No_Spawn_Radius(const float &);

    // 0x82B1FD00
    const Attrib::RefSpec &PedGroupMembers(unsigned int index) const
    {
        const TypeOf_PedGroupMembers *value = static_cast<const TypeOf_PedGroupMembers *>(GetAttributePointer(0xC631B8A9E7D73BD5ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PedGroupMembers *>(Attrib::DefaultDataArea(sizeof(TypeOf_PedGroupMembers)));
    }

    bool PedGroupMembers(Attrib::RefSpec &, unsigned int) const;

    bool PedGroupMembers(Attrib::TAttrib<Attrib::RefSpec> &) const;

    unsigned int Num_PedGroupMembers() const;

    bool Set_PedGroupMembers(const Attrib::RefSpec &, unsigned int);

    // 0x82B1FD60
    const Attrib::RefSpec &PostAdjust() const
    {
        const TypeOf_PostAdjust *value = static_cast<const TypeOf_PostAdjust *>(GetAttributePointer(0x639545955147D889ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PostAdjust *>(Attrib::DefaultDataArea(sizeof(TypeOf_PostAdjust)));
    }

    bool PostAdjust(Attrib::RefSpec &) const;

    bool PostAdjust(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_PostAdjust(const Attrib::RefSpec &);

    // 0x82B1FDC0
    const Attrib::RefSpec &PropCharacteristic() const
    {
        const TypeOf_PropCharacteristic *value = static_cast<const TypeOf_PropCharacteristic *>(GetAttributePointer(0xA81526F5CF7BD9C1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PropCharacteristic *>(Attrib::DefaultDataArea(sizeof(TypeOf_PropCharacteristic)));
    }

    bool PropCharacteristic(Attrib::RefSpec &) const;

    bool PropCharacteristic(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_PropCharacteristic(const Attrib::RefSpec &);

    // 0x82B1FE20
    const bool &SlideableAfterCollision() const
    {
        const TypeOf_SlideableAfterCollision *value = static_cast<const TypeOf_SlideableAfterCollision *>(GetAttributePointer(0xB168050B3E6FC967ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SlideableAfterCollision *>(Attrib::DefaultDataArea(sizeof(TypeOf_SlideableAfterCollision)));
    }

    bool SlideableAfterCollision(bool &) const;

    bool SlideableAfterCollision(Attrib::TAttrib<bool> &) const;

    bool Set_SlideableAfterCollision(const bool &);

    // 0x82AD4068
    const float &Spawn_Radius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Spawn_Radius;
    }

    bool Spawn_Radius(float &) const;

    bool Spawn_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Spawn_Radius(const float &);

    // 0x82B1FE80
    const char *const &StateGraphFileName() const
    {
        const TypeOf_StateGraphFileName *value = static_cast<const TypeOf_StateGraphFileName *>(GetAttributePointer(0xCA4D0AD4EA45965Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_StateGraphFileName *>(Attrib::DefaultDataArea(sizeof(TypeOf_StateGraphFileName)));
    }

    bool StateGraphFileName(const char *&) const;

    bool StateGraphFileName(Attrib::TAttrib<char const *> &) const;

    bool Set_StateGraphFileName(const char *const &);

    // 0x82B1FEE0
    const Attrib::RefSpec &VehicleCharacteristic() const
    {
        const TypeOf_VehicleCharacteristic *value = static_cast<const TypeOf_VehicleCharacteristic *>(GetAttributePointer(0x92A043B4A11F1A2Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_VehicleCharacteristic *>(Attrib::DefaultDataArea(sizeof(TypeOf_VehicleCharacteristic)));
    }

    bool VehicleCharacteristic(Attrib::RefSpec &) const;

    bool VehicleCharacteristic(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_VehicleCharacteristic(const Attrib::RefSpec &);

    // 0x82B1FF40
    const Attrib::RefSpec &VehicleDriver() const
    {
        const TypeOf_VehicleDriver *value = static_cast<const TypeOf_VehicleDriver *>(GetAttributePointer(0x023EF929823A3C50ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_VehicleDriver *>(Attrib::DefaultDataArea(sizeof(TypeOf_VehicleDriver)));
    }

    bool VehicleDriver(Attrib::RefSpec &) const;

    bool VehicleDriver(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_VehicleDriver(const Attrib::RefSpec &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_entities &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_entities &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITIES_H
