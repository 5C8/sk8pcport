// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::camera_shake: generated accessors for the "camera_shake" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAMERA_SHAKE_H
#define GENERATED_ATTRIBSYS_CLASSES_CAMERA_SHAKE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"

namespace Attrib {
namespace Gen {

/// Tuning of the camera shake: the continuous shake's amplitude and frequency (ranges, curves, top
/// skater speed), the translation, rotation and dutch multipliers, the grind magnitude, the one-
/// shot shakes (magnitude, frequency, decay, velocity range) and debug switches; held by
/// Sk8::Camera::CameraAttribManager (mAttribsShake, built by Init, read by ReadAttribs).
class camera_shake : private Attrib::Instance
{
    typedef Attrib::Types::Matrix TypeOf_AmplitudeCurve;
    typedef float TypeOf_AmplitudeMax;
    typedef float TypeOf_AmplitudeMin;
    typedef float TypeOf_AmplitudeTopSkaterSpeed;
    typedef float TypeOf_DataFPS;
    typedef float TypeOf_DutchMultiplier;
    typedef Attrib::Types::Matrix TypeOf_FrequencyCurve;
    typedef float TypeOf_FrequencyMax;
    typedef float TypeOf_FrequencyMin;
    typedef float TypeOf_FrequencyTopSkaterSpeed;
    typedef float TypeOf_GrindMagnitude;
    typedef float TypeOf_OneShotDecay;
    typedef float TypeOf_OneShotFrequency;
    typedef float TypeOf_OneShotMagnitude;
    typedef float TypeOf_OneShotMaxVelocity;
    typedef float TypeOf_OneShotMinVelocity;
    typedef float TypeOf_RotationMultiplier;
    typedef bool TypeOf_ShowDebugInfo;
    typedef bool TypeOf_ShowOneShotDebugInfo;
    typedef float TypeOf_TranslationMultiplier;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Attrib::Types::Matrix AmplitudeCurve;
        Attrib::Types::Matrix FrequencyCurve;
        float FrequencyTopSkaterSpeed;
        float DataFPS;
        float TranslationMultiplier;
        float OneShotDecay;
        bool ShowDebugInfo;
        float RotationMultiplier;
        float FrequencyMax;
        float AmplitudeTopSkaterSpeed;
        bool ShowOneShotDebugInfo;
        float FrequencyMin;
        float AmplitudeMin;
        float AmplitudeMax;
    };

    // 0x82962590
    static unsigned __int64 ClassKey()
    {
        return 0x02CAF2D31EE96767ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82972138
    camera_shake(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    camera_shake(const Attrib::RefSpec &, unsigned int);

    camera_shake(const Attrib::Instance &);

    // 0x829720D8
    camera_shake(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82962538
    ~camera_shake()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82962548
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x82962540
    Attrib::Instance &GetBase()
    {
        return *this;
    }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    // 0x82962550
    const camera_shake &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x829721D8
    const camera_shake &operator=(const camera_shake &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const camera_shake &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const camera_shake &) const;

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

    // 0x82972218
    const Attrib::Types::Matrix &AmplitudeCurve() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AmplitudeCurve;
    }

    bool AmplitudeCurve(Attrib::Types::Matrix &) const;

    bool AmplitudeCurve(Attrib::TAttrib<Attrib::Types::Matrix> &) const;

    bool Set_AmplitudeCurve(const Attrib::Types::Matrix &);

    // 0x82972228
    const float &AmplitudeMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AmplitudeMax;
    }

    bool AmplitudeMax(float &) const;

    bool AmplitudeMax(Attrib::TAttrib<float> &) const;

    bool Set_AmplitudeMax(const float &);

    // 0x82972238
    const float &AmplitudeMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AmplitudeMin;
    }

    bool AmplitudeMin(float &) const;

    bool AmplitudeMin(Attrib::TAttrib<float> &) const;

    bool Set_AmplitudeMin(const float &);

    // 0x82972248
    const float &AmplitudeTopSkaterSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AmplitudeTopSkaterSpeed;
    }

    bool AmplitudeTopSkaterSpeed(float &) const;

    bool AmplitudeTopSkaterSpeed(Attrib::TAttrib<float> &) const;

    bool Set_AmplitudeTopSkaterSpeed(const float &);

    // 0x82972258
    const float &DataFPS() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DataFPS;
    }

    bool DataFPS(float &) const;

    bool DataFPS(Attrib::TAttrib<float> &) const;

    bool Set_DataFPS(const float &);

    // 0x829625B0
    const float &DutchMultiplier() const
    {
        const TypeOf_DutchMultiplier *value = static_cast<const TypeOf_DutchMultiplier *>(GetAttributePointer(0xF09EBF4C6E2FF83Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DutchMultiplier *>(Attrib::DefaultDataArea(sizeof(TypeOf_DutchMultiplier)));
    }

    bool DutchMultiplier(float &) const;

    bool DutchMultiplier(Attrib::TAttrib<float> &) const;

    bool Set_DutchMultiplier(const float &);

    // 0x82972268
    const Attrib::Types::Matrix &FrequencyCurve() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrequencyCurve;
    }

    bool FrequencyCurve(Attrib::Types::Matrix &) const;

    bool FrequencyCurve(Attrib::TAttrib<Attrib::Types::Matrix> &) const;

    bool Set_FrequencyCurve(const Attrib::Types::Matrix &);

    // 0x82972278
    const float &FrequencyMax() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrequencyMax;
    }

    bool FrequencyMax(float &) const;

    bool FrequencyMax(Attrib::TAttrib<float> &) const;

    bool Set_FrequencyMax(const float &);

    // 0x82972288
    const float &FrequencyMin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrequencyMin;
    }

    bool FrequencyMin(float &) const;

    bool FrequencyMin(Attrib::TAttrib<float> &) const;

    bool Set_FrequencyMin(const float &);

    // 0x82972298
    const float &FrequencyTopSkaterSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FrequencyTopSkaterSpeed;
    }

    bool FrequencyTopSkaterSpeed(float &) const;

    bool FrequencyTopSkaterSpeed(Attrib::TAttrib<float> &) const;

    bool Set_FrequencyTopSkaterSpeed(const float &);

    // 0x82962610
    const float &GrindMagnitude() const
    {
        const TypeOf_GrindMagnitude *value = static_cast<const TypeOf_GrindMagnitude *>(GetAttributePointer(0x8E71CA2DC19C7250ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GrindMagnitude *>(Attrib::DefaultDataArea(sizeof(TypeOf_GrindMagnitude)));
    }

    bool GrindMagnitude(float &) const;

    bool GrindMagnitude(Attrib::TAttrib<float> &) const;

    bool Set_GrindMagnitude(const float &);

    // 0x829722A8
    const float &OneShotDecay() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->OneShotDecay;
    }

    bool OneShotDecay(float &) const;

    bool OneShotDecay(Attrib::TAttrib<float> &) const;

    bool Set_OneShotDecay(const float &);

    // 0x82962670
    const float &OneShotFrequency() const
    {
        const TypeOf_OneShotFrequency *value = static_cast<const TypeOf_OneShotFrequency *>(GetAttributePointer(0xADB970574DE44304ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OneShotFrequency *>(Attrib::DefaultDataArea(sizeof(TypeOf_OneShotFrequency)));
    }

    bool OneShotFrequency(float &) const;

    bool OneShotFrequency(Attrib::TAttrib<float> &) const;

    bool Set_OneShotFrequency(const float &);

    // 0x829626D0
    const float &OneShotMagnitude() const
    {
        const TypeOf_OneShotMagnitude *value = static_cast<const TypeOf_OneShotMagnitude *>(GetAttributePointer(0xEB2C6D41C03A4B9Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OneShotMagnitude *>(Attrib::DefaultDataArea(sizeof(TypeOf_OneShotMagnitude)));
    }

    bool OneShotMagnitude(float &) const;

    bool OneShotMagnitude(Attrib::TAttrib<float> &) const;

    bool Set_OneShotMagnitude(const float &);

    // 0x82962730
    const float &OneShotMaxVelocity() const
    {
        const TypeOf_OneShotMaxVelocity *value = static_cast<const TypeOf_OneShotMaxVelocity *>(GetAttributePointer(0x83E9879BB1D14F15ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OneShotMaxVelocity *>(Attrib::DefaultDataArea(sizeof(TypeOf_OneShotMaxVelocity)));
    }

    bool OneShotMaxVelocity(float &) const;

    bool OneShotMaxVelocity(Attrib::TAttrib<float> &) const;

    bool Set_OneShotMaxVelocity(const float &);

    // 0x82962790
    const float &OneShotMinVelocity() const
    {
        const TypeOf_OneShotMinVelocity *value = static_cast<const TypeOf_OneShotMinVelocity *>(GetAttributePointer(0x978F0D37DE3B5FA6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_OneShotMinVelocity *>(Attrib::DefaultDataArea(sizeof(TypeOf_OneShotMinVelocity)));
    }

    bool OneShotMinVelocity(float &) const;

    bool OneShotMinVelocity(Attrib::TAttrib<float> &) const;

    bool Set_OneShotMinVelocity(const float &);

    // 0x829722B8
    const float &RotationMultiplier() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RotationMultiplier;
    }

    bool RotationMultiplier(float &) const;

    bool RotationMultiplier(Attrib::TAttrib<float> &) const;

    bool Set_RotationMultiplier(const float &);

    const bool &ShowDebugInfo() const;

    bool ShowDebugInfo(bool &) const;

    bool ShowDebugInfo(Attrib::TAttrib<bool> &) const;

    bool Set_ShowDebugInfo(const bool &);

    const bool &ShowOneShotDebugInfo() const;

    bool ShowOneShotDebugInfo(bool &) const;

    bool ShowOneShotDebugInfo(Attrib::TAttrib<bool> &) const;

    bool Set_ShowOneShotDebugInfo(const bool &);

    // 0x829722C8
    const float &TranslationMultiplier() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TranslationMultiplier;
    }

    bool TranslationMultiplier(float &) const;

    bool TranslationMultiplier(Attrib::TAttrib<float> &) const;

    bool Set_TranslationMultiplier(const float &);

private:
    static unsigned int GetLayoutSize();

    static const camera_shake &ConvertFromInstance(const Attrib::Instance &);

    static camera_shake &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAMERA_SHAKE_H
