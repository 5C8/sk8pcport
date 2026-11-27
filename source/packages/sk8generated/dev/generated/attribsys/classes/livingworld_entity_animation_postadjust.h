// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_entity_animation_postadjust: generated accessors for the "livingworld_entity_animation_postadjust" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_ANIMATION_POSTADJUST_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_ANIMATION_POSTADJUST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "livingworld/datatypes.h"

namespace Attrib {
namespace Gen {

/// Limits and speeds of the pedestrian head and bone post-adjustment: the maximum bone yaws, the
/// maximum head pitch (with its up and down factors) and the pitch and yaw adjust speeds; read by
/// Sk8::LivingWorld::cLivingWorldPostAdjust (constructor, Update).
class livingworld_entity_animation_postadjust : private Attrib::Instance
{
    typedef Sk8::LivingWorld::tPedestrianBoneAdjustMap TypeOf_MaxBoneYaws;
    typedef float TypeOf_MaxHeadPitch;
    typedef float TypeOf_MaxHeadPitch_DownFactor;
    typedef float TypeOf_MaxHeadPitch_UpFactor;
    typedef float TypeOf_PitchAdjustSpeed;
    typedef float TypeOf_YawAdjustSpeed;
    typedef float TypeOf_YawAdjustSpeed_Reverse;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float PitchAdjustSpeed;
        float MaxHeadPitch_UpFactor;
        float MaxHeadPitch_DownFactor;
    };

    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    livingworld_entity_animation_postadjust(unsigned __int64, unsigned int);

    // 0x82AC9CF0
    livingworld_entity_animation_postadjust(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    livingworld_entity_animation_postadjust(const Attrib::Instance &);

    livingworld_entity_animation_postadjust(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82AC9D50
    ~livingworld_entity_animation_postadjust()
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

    const livingworld_entity_animation_postadjust &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_entity_animation_postadjust &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_entity_animation_postadjust &) const;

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

    // 0x82AC9D58
    const Sk8::LivingWorld::tPedestrianBoneAdjustMap &MaxBoneYaws(unsigned int index) const
    {
        const TypeOf_MaxBoneYaws *value = static_cast<const TypeOf_MaxBoneYaws *>(GetAttributePointer(0x43A2B449378045FBull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxBoneYaws *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxBoneYaws)));
    }

    bool MaxBoneYaws(Sk8::LivingWorld::tPedestrianBoneAdjustMap &, unsigned int) const;

    bool MaxBoneYaws(Attrib::TAttrib<Sk8::LivingWorld::tPedestrianBoneAdjustMap> &) const;

    // 0x82AC9DB8
    unsigned int Num_MaxBoneYaws() const
    {
        return Get(0x43A2B449378045FBull).GetLength();
    }

    bool Set_MaxBoneYaws(const Sk8::LivingWorld::tPedestrianBoneAdjustMap &, unsigned int);

    // 0x82AC9E28
    const float &MaxHeadPitch() const
    {
        const TypeOf_MaxHeadPitch *value = static_cast<const TypeOf_MaxHeadPitch *>(GetAttributePointer(0x803744CFB614F57Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxHeadPitch *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxHeadPitch)));
    }

    bool MaxHeadPitch(float &) const;

    bool MaxHeadPitch(Attrib::TAttrib<float> &) const;

    bool Set_MaxHeadPitch(const float &);

    // 0x82AC9E88
    const float &MaxHeadPitch_DownFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxHeadPitch_DownFactor;
    }

    bool MaxHeadPitch_DownFactor(float &) const;

    bool MaxHeadPitch_DownFactor(Attrib::TAttrib<float> &) const;

    bool Set_MaxHeadPitch_DownFactor(const float &);

    // 0x82AC9E98
    const float &MaxHeadPitch_UpFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxHeadPitch_UpFactor;
    }

    bool MaxHeadPitch_UpFactor(float &) const;

    bool MaxHeadPitch_UpFactor(Attrib::TAttrib<float> &) const;

    bool Set_MaxHeadPitch_UpFactor(const float &);

    // 0x82AC9EA8
    const float &PitchAdjustSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PitchAdjustSpeed;
    }

    bool PitchAdjustSpeed(float &) const;

    bool PitchAdjustSpeed(Attrib::TAttrib<float> &) const;

    bool Set_PitchAdjustSpeed(const float &);

    // 0x82AC9EB8
    const float &YawAdjustSpeed() const
    {
        const TypeOf_YawAdjustSpeed *value = static_cast<const TypeOf_YawAdjustSpeed *>(GetAttributePointer(0xFCB1908C9C97607Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_YawAdjustSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_YawAdjustSpeed)));
    }

    bool YawAdjustSpeed(float &) const;

    bool YawAdjustSpeed(Attrib::TAttrib<float> &) const;

    bool Set_YawAdjustSpeed(const float &);

    // 0x82AC9F18
    const float &YawAdjustSpeed_Reverse() const
    {
        const TypeOf_YawAdjustSpeed_Reverse *value = static_cast<const TypeOf_YawAdjustSpeed_Reverse *>(GetAttributePointer(0xF23888EC33EAEFB9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_YawAdjustSpeed_Reverse *>(Attrib::DefaultDataArea(sizeof(TypeOf_YawAdjustSpeed_Reverse)));
    }

    bool YawAdjustSpeed_Reverse(float &) const;

    bool YawAdjustSpeed_Reverse(Attrib::TAttrib<float> &) const;

    bool Set_YawAdjustSpeed_Reverse(const float &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_entity_animation_postadjust &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_entity_animation_postadjust &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_ANIMATION_POSTADJUST_H
