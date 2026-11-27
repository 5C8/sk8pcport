// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_cracks: generated accessors for the "aud_cracks" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_CRACKS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_CRACKS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of the sidewalk crack and slat sounds the wheels roll over
/// (Sk8::Audio::SFXObj_Cracks): AEMS id, rattle and transition volumes, fade on speed, minimum
/// speed, the crack grid (width, length, angle, slat width, pattern style, test pattern), the
/// frames between left and right hits, the wood/sidewalk multiplier and the pattern volume ducker;
/// read by Sk8::Audio::SFXObj_Cracks and Sk8::Audio::SFXObj_SkateBoard (pattern scaling, spider
/// cracks).
class aud_cracks : private Attrib::Instance
{
    typedef int TypeOf_AEMS_ID;
    typedef bool TypeOf_FadeOnSpeed;
    typedef float TypeOf_Grid_Length;
    typedef float TypeOf_Grid_Width;
    typedef int TypeOf_GridAngle;
    typedef int TypeOf_MinFramesBetweenLeftRight;
    typedef Sk8::Audio::eSurfacePatternStyle TypeOf_Pattern_Style;
    typedef float TypeOf_RattleVol;
    typedef float TypeOf_Slat_Width;
    typedef float TypeOf_Speed_Minimum;
    typedef int TypeOf_Test_Pattern;
    typedef float TypeOf_TransitionVol;
    typedef float TypeOf_Volume_Ducker_Max;
    typedef float TypeOf_Volume_Ducker_Min;
    typedef int TypeOf_Volume_Ducker_Time_Max;
    typedef int TypeOf_Volume_Ducker_Time_Min;
    typedef float TypeOf_Wood_Sidewalk_Mult;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float Speed_Minimum;
        float Grid_Width;
        float Grid_Length;
    };

    // 0x82915060
    static unsigned __int64 ClassKey()
    {
        return 0x7242F32831ED3332ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_cracks(unsigned __int64, unsigned int);

    aud_cracks(const Attrib::RefSpec &, unsigned int);

    aud_cracks(const Attrib::Instance &);

    // 0x82914FF0
    aud_cracks(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82915050
    ~aud_cracks()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82925AA8
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x82915058
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_cracks &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_cracks &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_cracks &) const;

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

    // 0x82915080
    const int &AEMS_ID() const
    {
        const TypeOf_AEMS_ID *value = static_cast<const TypeOf_AEMS_ID *>(GetAttributePointer(0x5FAD918A2DE5459Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AEMS_ID *>(Attrib::DefaultDataArea(sizeof(TypeOf_AEMS_ID)));
    }

    bool AEMS_ID(int &) const;

    bool AEMS_ID(Attrib::TAttrib<int> &) const;

    bool Set_AEMS_ID(const int &);

    // 0x829150E0
    const bool &FadeOnSpeed() const
    {
        const TypeOf_FadeOnSpeed *value = static_cast<const TypeOf_FadeOnSpeed *>(GetAttributePointer(0x5F75F9952EBA482Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FadeOnSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_FadeOnSpeed)));
    }

    bool FadeOnSpeed(bool &) const;

    bool FadeOnSpeed(Attrib::TAttrib<bool> &) const;

    bool Set_FadeOnSpeed(const bool &);

    // 0x82915140
    const float &Grid_Length() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Grid_Length;
    }

    bool Grid_Length(float &) const;

    bool Grid_Length(Attrib::TAttrib<float> &) const;

    bool Set_Grid_Length(const float &);

    // 0x82915150
    const float &Grid_Width() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Grid_Width;
    }

    bool Grid_Width(float &) const;

    bool Grid_Width(Attrib::TAttrib<float> &) const;

    bool Set_Grid_Width(const float &);

    // 0x82915160
    const int &GridAngle() const
    {
        const TypeOf_GridAngle *value = static_cast<const TypeOf_GridAngle *>(GetAttributePointer(0xD18F436B5764F260ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GridAngle *>(Attrib::DefaultDataArea(sizeof(TypeOf_GridAngle)));
    }

    bool GridAngle(int &) const;

    bool GridAngle(Attrib::TAttrib<int> &) const;

    bool Set_GridAngle(const int &);

    // 0x829151C0
    const int &MinFramesBetweenLeftRight() const
    {
        const TypeOf_MinFramesBetweenLeftRight *value = static_cast<const TypeOf_MinFramesBetweenLeftRight *>(GetAttributePointer(0xDAE803A0CBD286D1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinFramesBetweenLeftRight *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinFramesBetweenLeftRight)));
    }

    bool MinFramesBetweenLeftRight(int &) const;

    bool MinFramesBetweenLeftRight(Attrib::TAttrib<int> &) const;

    bool Set_MinFramesBetweenLeftRight(const int &);

    // 0x82915220
    const Sk8::Audio::eSurfacePatternStyle &Pattern_Style() const
    {
        const TypeOf_Pattern_Style *value = static_cast<const TypeOf_Pattern_Style *>(GetAttributePointer(0xCA81764BF5A85E34ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Pattern_Style *>(Attrib::DefaultDataArea(sizeof(TypeOf_Pattern_Style)));
    }

    bool Pattern_Style(Sk8::Audio::eSurfacePatternStyle &) const;

    bool Pattern_Style(Attrib::TAttrib<enum Sk8::Audio::eSurfacePatternStyle> &) const;

    bool Set_Pattern_Style(const Sk8::Audio::eSurfacePatternStyle &);

    // 0x82915280
    const float &RattleVol() const
    {
        const TypeOf_RattleVol *value = static_cast<const TypeOf_RattleVol *>(GetAttributePointer(0x199170BB1C52EE64ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RattleVol *>(Attrib::DefaultDataArea(sizeof(TypeOf_RattleVol)));
    }

    bool RattleVol(float &) const;

    bool RattleVol(Attrib::TAttrib<float> &) const;

    bool Set_RattleVol(const float &);

    // 0x829152E0
    const float &Slat_Width() const
    {
        const TypeOf_Slat_Width *value = static_cast<const TypeOf_Slat_Width *>(GetAttributePointer(0xA3BC1976039FA00Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Slat_Width *>(Attrib::DefaultDataArea(sizeof(TypeOf_Slat_Width)));
    }

    bool Slat_Width(float &) const;

    bool Slat_Width(Attrib::TAttrib<float> &) const;

    bool Set_Slat_Width(const float &);

    // 0x82915340
    const float &Speed_Minimum() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Speed_Minimum;
    }

    bool Speed_Minimum(float &) const;

    bool Speed_Minimum(Attrib::TAttrib<float> &) const;

    bool Set_Speed_Minimum(const float &);

    // 0x82915350
    const int &Test_Pattern() const
    {
        const TypeOf_Test_Pattern *value = static_cast<const TypeOf_Test_Pattern *>(GetAttributePointer(0x2314D2C0724AC82Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Test_Pattern *>(Attrib::DefaultDataArea(sizeof(TypeOf_Test_Pattern)));
    }

    bool Test_Pattern(int &) const;

    bool Test_Pattern(Attrib::TAttrib<int> &) const;

    bool Set_Test_Pattern(const int &);

    // 0x829153B0
    const float &TransitionVol() const
    {
        const TypeOf_TransitionVol *value = static_cast<const TypeOf_TransitionVol *>(GetAttributePointer(0x2F29F40384863C8Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TransitionVol *>(Attrib::DefaultDataArea(sizeof(TypeOf_TransitionVol)));
    }

    bool TransitionVol(float &) const;

    bool TransitionVol(Attrib::TAttrib<float> &) const;

    bool Set_TransitionVol(const float &);

    // 0x82915410
    const float &Volume_Ducker_Max() const
    {
        const TypeOf_Volume_Ducker_Max *value = static_cast<const TypeOf_Volume_Ducker_Max *>(GetAttributePointer(0x32A9692F1B826274ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Volume_Ducker_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_Volume_Ducker_Max)));
    }

    bool Volume_Ducker_Max(float &) const;

    bool Volume_Ducker_Max(Attrib::TAttrib<float> &) const;

    bool Set_Volume_Ducker_Max(const float &);

    // 0x82915470
    const float &Volume_Ducker_Min() const
    {
        const TypeOf_Volume_Ducker_Min *value = static_cast<const TypeOf_Volume_Ducker_Min *>(GetAttributePointer(0xFA3A57801765A2F8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Volume_Ducker_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_Volume_Ducker_Min)));
    }

    bool Volume_Ducker_Min(float &) const;

    bool Volume_Ducker_Min(Attrib::TAttrib<float> &) const;

    bool Set_Volume_Ducker_Min(const float &);

    // 0x829154D0
    const int &Volume_Ducker_Time_Max() const
    {
        const TypeOf_Volume_Ducker_Time_Max *value = static_cast<const TypeOf_Volume_Ducker_Time_Max *>(GetAttributePointer(0x0608B3129FF81F12ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Volume_Ducker_Time_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_Volume_Ducker_Time_Max)));
    }

    bool Volume_Ducker_Time_Max(int &) const;

    bool Volume_Ducker_Time_Max(Attrib::TAttrib<int> &) const;

    bool Set_Volume_Ducker_Time_Max(const int &);

    // 0x82915530
    const int &Volume_Ducker_Time_Min() const
    {
        const TypeOf_Volume_Ducker_Time_Min *value = static_cast<const TypeOf_Volume_Ducker_Time_Min *>(GetAttributePointer(0xF713CB547B1DF920ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Volume_Ducker_Time_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_Volume_Ducker_Time_Min)));
    }

    bool Volume_Ducker_Time_Min(int &) const;

    bool Volume_Ducker_Time_Min(Attrib::TAttrib<int> &) const;

    bool Set_Volume_Ducker_Time_Min(const int &);

    // 0x82915590
    const float &Wood_Sidewalk_Mult() const
    {
        const TypeOf_Wood_Sidewalk_Mult *value = static_cast<const TypeOf_Wood_Sidewalk_Mult *>(GetAttributePointer(0x1911176187FB9B1Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wood_Sidewalk_Mult *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wood_Sidewalk_Mult)));
    }

    bool Wood_Sidewalk_Mult(float &) const;

    bool Wood_Sidewalk_Mult(Attrib::TAttrib<float> &) const;

    bool Set_Wood_Sidewalk_Mult(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_cracks &ConvertFromInstance(const Attrib::Instance &);

    static aud_cracks &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_CRACKS_H
