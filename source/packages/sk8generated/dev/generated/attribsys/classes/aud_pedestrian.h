// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_pedestrian: generated accessors for the "aud_pedestrian" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_PEDESTRIAN_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_PEDESTRIAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of pedestrians: clothing and shoe types, the speech character context, marquee
/// (pro) speech type, speech type and number of speech types, speech distance, maximum speech
/// distance, speech timeout and the pedestrian and security speech volumes, footsteps (enable,
/// minimum speed), the walk, run, turn and stair sound timeouts, and the number of simultaneous
/// pedestrian SFX; created by Sk8::GlobalAttributeCollection (aud_pedestrian_default) and
/// Sk8::Audio::CSTATEMGR_Pedestrian::UpdateParams, read by CSTATEMGR_Pedestrian,
/// Sk8::Audio::CSTATE_Pedestrian and Sk8::Audio::SFXObj_PedestrianSpeech.
class aud_pedestrian : private Attrib::Instance
{
    typedef Sk8::Audio::ePedestrianClothType TypeOf_Clothing_Type;
    typedef SPCHLWType_Char_ID_Context TypeOf_Context;
    typedef bool TypeOf_Foot_Steps_Enabled;
    typedef SPCHLWType_Pro_ID_ TypeOf_Marquee_Speech_Type;
    typedef float TypeOf_Max_Speech_Distance;
    typedef float TypeOf_MinSpeedToPlayFootSound;
    typedef int TypeOf_Num_Simultaneous_Ped_SFX;
    typedef float TypeOf_Pedestrian_Speech_Volume;
    typedef float TypeOf_RunSound_Timeout;
    typedef float TypeOf_Security_Speech_Volume;
    typedef Sk8::Audio::ePedestrianShoeType TypeOf_Shoe_Type;
    typedef float TypeOf_Speech_Distance;
    typedef int TypeOf_Speech_Num_Types;
    typedef float TypeOf_Speech_Timeout;
    typedef SPCHLWType_CharType_Context TypeOf_Speech_Type;
    typedef float TypeOf_StairSound_Timeout;
    typedef float TypeOf_TurnSound_Timeout;
    typedef float TypeOf_WalkSound_Timeout;

public:
    // 0x82957D90
    static unsigned __int64 ClassKey()
    {
        return 0x2AAAAB336154DF15ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AC208
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_pedestrian");
    }

    static void operator delete(void *, void *);

    // 0x830AC280
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_pedestrian");
    }

    // 0x830AC300
    aud_pedestrian(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_pedestrian(const Attrib::RefSpec &, unsigned int);

    aud_pedestrian(const Attrib::Instance &);

    // 0x82957D40
    aud_pedestrian(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x82957D80
    ~aud_pedestrian()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x8295B490
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x82957D88
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_pedestrian &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_pedestrian &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_pedestrian &) const;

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

    // 0x82957DB0
    const Sk8::Audio::ePedestrianClothType &Clothing_Type() const
    {
        const TypeOf_Clothing_Type *value = static_cast<const TypeOf_Clothing_Type *>(GetAttributePointer(0x1F0C67A84D2D721Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Clothing_Type *>(Attrib::DefaultDataArea(sizeof(TypeOf_Clothing_Type)));
    }

    bool Clothing_Type(Sk8::Audio::ePedestrianClothType &) const;

    bool Clothing_Type(Attrib::TAttrib<enum Sk8::Audio::ePedestrianClothType> &) const;

    bool Set_Clothing_Type(const Sk8::Audio::ePedestrianClothType &);

    // 0x82957E10
    const SPCHLWType_Char_ID_Context &Context() const
    {
        const TypeOf_Context *value = static_cast<const TypeOf_Context *>(GetAttributePointer(0x30E4ED0707AF0909ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Context *>(Attrib::DefaultDataArea(sizeof(TypeOf_Context)));
    }

    bool Context(SPCHLWType_Char_ID_Context &) const;

    bool Context(Attrib::TAttrib<enum SPCHLWType_Char_ID_Context> &) const;

    bool Set_Context(const SPCHLWType_Char_ID_Context &);

    const bool &Foot_Steps_Enabled() const;

    bool Foot_Steps_Enabled(bool &) const;

    bool Foot_Steps_Enabled(Attrib::TAttrib<bool> &) const;

    bool Set_Foot_Steps_Enabled(const bool &);

    // 0x82957E70
    const SPCHLWType_Pro_ID_ &Marquee_Speech_Type() const
    {
        const TypeOf_Marquee_Speech_Type *value = static_cast<const TypeOf_Marquee_Speech_Type *>(GetAttributePointer(0xA03DD812EF0678D9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Marquee_Speech_Type *>(Attrib::DefaultDataArea(sizeof(TypeOf_Marquee_Speech_Type)));
    }

    bool Marquee_Speech_Type(SPCHLWType_Pro_ID_ &) const;

    bool Marquee_Speech_Type(Attrib::TAttrib<enum SPCHLWType_Pro_ID_> &) const;

    bool Set_Marquee_Speech_Type(const SPCHLWType_Pro_ID_ &);

    // 0x82957ED0
    const float &Max_Speech_Distance() const
    {
        const TypeOf_Max_Speech_Distance *value = static_cast<const TypeOf_Max_Speech_Distance *>(GetAttributePointer(0x7F0FFDF7A90577C6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Speech_Distance *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Speech_Distance)));
    }

    bool Max_Speech_Distance(float &) const;

    bool Max_Speech_Distance(Attrib::TAttrib<float> &) const;

    bool Set_Max_Speech_Distance(const float &);

    const float &MinSpeedToPlayFootSound() const;

    bool MinSpeedToPlayFootSound(float &) const;

    bool MinSpeedToPlayFootSound(Attrib::TAttrib<float> &) const;

    bool Set_MinSpeedToPlayFootSound(const float &);

    // 0x82957F30
    const int &Num_Simultaneous_Ped_SFX() const
    {
        const TypeOf_Num_Simultaneous_Ped_SFX *value = static_cast<const TypeOf_Num_Simultaneous_Ped_SFX *>(GetAttributePointer(0x53364DFA09A499DDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Num_Simultaneous_Ped_SFX *>(Attrib::DefaultDataArea(sizeof(TypeOf_Num_Simultaneous_Ped_SFX)));
    }

    bool Num_Simultaneous_Ped_SFX(int &) const;

    bool Num_Simultaneous_Ped_SFX(Attrib::TAttrib<int> &) const;

    bool Set_Num_Simultaneous_Ped_SFX(const int &);

    // 0x8290D6D8
    const float &Pedestrian_Speech_Volume() const
    {
        const TypeOf_Pedestrian_Speech_Volume *value = static_cast<const TypeOf_Pedestrian_Speech_Volume *>(GetAttributePointer(0x3139AAC6C30C0D7Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Pedestrian_Speech_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Pedestrian_Speech_Volume)));
    }

    bool Pedestrian_Speech_Volume(float &) const;

    bool Pedestrian_Speech_Volume(Attrib::TAttrib<float> &) const;

    bool Set_Pedestrian_Speech_Volume(const float &);

    const float &RunSound_Timeout() const;

    bool RunSound_Timeout(float &) const;

    bool RunSound_Timeout(Attrib::TAttrib<float> &) const;

    bool Set_RunSound_Timeout(const float &);

    // 0x8290D738
    const float &Security_Speech_Volume() const
    {
        const TypeOf_Security_Speech_Volume *value = static_cast<const TypeOf_Security_Speech_Volume *>(GetAttributePointer(0x5E0BDB05BABDC997ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Security_Speech_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Security_Speech_Volume)));
    }

    bool Security_Speech_Volume(float &) const;

    bool Security_Speech_Volume(Attrib::TAttrib<float> &) const;

    bool Set_Security_Speech_Volume(const float &);

    // 0x82957F90
    const Sk8::Audio::ePedestrianShoeType &Shoe_Type() const
    {
        const TypeOf_Shoe_Type *value = static_cast<const TypeOf_Shoe_Type *>(GetAttributePointer(0xECA3A2494AE2BBC1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Shoe_Type *>(Attrib::DefaultDataArea(sizeof(TypeOf_Shoe_Type)));
    }

    bool Shoe_Type(Sk8::Audio::ePedestrianShoeType &) const;

    bool Shoe_Type(Attrib::TAttrib<enum Sk8::Audio::ePedestrianShoeType> &) const;

    bool Set_Shoe_Type(const Sk8::Audio::ePedestrianShoeType &);

    // 0x8290D798
    const float &Speech_Distance() const
    {
        const TypeOf_Speech_Distance *value = static_cast<const TypeOf_Speech_Distance *>(GetAttributePointer(0xA27215A909135B62ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Speech_Distance *>(Attrib::DefaultDataArea(sizeof(TypeOf_Speech_Distance)));
    }

    bool Speech_Distance(float &) const;

    bool Speech_Distance(Attrib::TAttrib<float> &) const;

    bool Set_Speech_Distance(const float &);

    // 0x82957FF0
    const int &Speech_Num_Types() const
    {
        const TypeOf_Speech_Num_Types *value = static_cast<const TypeOf_Speech_Num_Types *>(GetAttributePointer(0x66B5F90294EA9BE5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Speech_Num_Types *>(Attrib::DefaultDataArea(sizeof(TypeOf_Speech_Num_Types)));
    }

    bool Speech_Num_Types(int &) const;

    bool Speech_Num_Types(Attrib::TAttrib<int> &) const;

    bool Set_Speech_Num_Types(const int &);

    const float &Speech_Timeout() const;

    bool Speech_Timeout(float &) const;

    bool Speech_Timeout(Attrib::TAttrib<float> &) const;

    bool Set_Speech_Timeout(const float &);

    // 0x82958050
    const SPCHLWType_CharType_Context &Speech_Type() const
    {
        const TypeOf_Speech_Type *value = static_cast<const TypeOf_Speech_Type *>(GetAttributePointer(0x83A8C1BBD2BCC5B6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Speech_Type *>(Attrib::DefaultDataArea(sizeof(TypeOf_Speech_Type)));
    }

    bool Speech_Type(SPCHLWType_CharType_Context &) const;

    bool Speech_Type(Attrib::TAttrib<enum SPCHLWType_CharType_Context> &) const;

    bool Set_Speech_Type(const SPCHLWType_CharType_Context &);

    const float &StairSound_Timeout() const;

    bool StairSound_Timeout(float &) const;

    bool StairSound_Timeout(Attrib::TAttrib<float> &) const;

    bool Set_StairSound_Timeout(const float &);

    const float &TurnSound_Timeout() const;

    bool TurnSound_Timeout(float &) const;

    bool TurnSound_Timeout(Attrib::TAttrib<float> &) const;

    bool Set_TurnSound_Timeout(const float &);

    const float &WalkSound_Timeout() const;

    bool WalkSound_Timeout(float &) const;

    bool WalkSound_Timeout(Attrib::TAttrib<float> &) const;

    bool Set_WalkSound_Timeout(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_pedestrian &ConvertFromInstance(const Attrib::Instance &);

    static aud_pedestrian &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_PEDESTRIAN_H
