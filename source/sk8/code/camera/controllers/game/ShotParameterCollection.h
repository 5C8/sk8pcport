// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Camera::ShotParameterCollection: the parameters of a camera shot, kept in one buffer at the offsets the
/// ShotParameterFactory gives them.
///
/// The inline accessors after the class keep their original lines (#line), so their XCORE_ASSERT calls pass the
/// binary's __LINE__.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTPARAMETERCOLLECTION_H
#define CAMERA_CONTROLLERS_GAME_SHOTPARAMETERCOLLECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "shotparameter.h"
#include "shotparameterfactory.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Camera {

class GameCameraController;
class ShotDatabase;
class ShotDefinition;

/// The parameters of a camera shot (base of ShotDefinition): one ShotParameter object per ShotParameterID,
/// constructed in mParameterData at the offsets of the ShotParameterFactory singleton, read and written through
/// typed accessors that assert the parameter's data type.
class ShotParameterCollection
{
public:
    ShotParameterCollection(ShotDatabase *shotDatabase);

    virtual ~ShotParameterCollection();

    /// The name of the shot.
    virtual const char *GetName() const = 0;

    /// Copies the value of parameter id from collection.
    void CloneParameter(const ShotParameterCollection *collection, ShotParameterID id);

    /// Copies the values of all parameters from collection.
    virtual void Clone(const ShotParameterCollection *collection);

    /// Parameter id (an object of its parameter class) in the buffer.
    // 0x82986438
    const ShotParameter *GetShotParameter(ShotParameterID id) const
    {
        ShotParameterFactory &factory = SingletonHolder<ShotParameterFactory, DynamicMemorySingletonTypeTraits<ShotParameterFactory> >::Get();
        return reinterpret_cast<const ShotParameter *>(&mParameterData[factory.GetOffset(id)]);
    }

    // 0x829864B0
    ShotParameter *GetShotParameter(ShotParameterID id)
    {
        ShotParameterFactory &factory = SingletonHolder<ShotParameterFactory, DynamicMemorySingletonTypeTraits<ShotParameterFactory> >::Get();
        return reinterpret_cast<ShotParameter *>(&mParameterData[factory.GetOffset(id)]);
    }

    /**
      \brief The value of parameter id, asserting its data type (ShotParameter::DataType): the chosen shot of a
             SHOT parameter (NULL when none), the value of a FLOATING_POINT, ANGLE (radians), TOGGLE, DISCRETE (an
             enum T) or QUATERNION parameter.
    */
    ShotDefinition *GetShotChoiceParameterValue(ShotParameterID id) const;

    float GetFloatParameterValue(ShotParameterID id) const;

    float GetAngleParameterValue(ShotParameterID id) const;

    bool GetToggleParameterValue(ShotParameterID id) const;

    template <typename T>
    T GetDiscreteParameterValue(ShotParameterID id) const;

    rw::math::vpu::Quaternion GetQuaternionParameterValue(ShotParameterID id) const;

    /**
      \brief Sets the value of parameter id, asserting its data type as the Get functions do. A SHOT parameter takes
             a shot (or a shot name, looked up on first use); an ANGLE value is wrapped to [-PI, PI).
    */
    void SetShotChoiceParameterValue(ShotParameterID id, ShotDefinition *shot);

    void SetShotChoiceParameterValue(ShotParameterID id, const char *name);

    void SetFloatParameterValue(ShotParameterID id, const float value);

    void SetAngleParameterValue(ShotParameterID id, const float value);

    void SetToggleParameterValue(ShotParameterID id, const bool value);

    template <typename T>
    void SetDiscreteParameterValue(ShotParameterID id, const T value);

    void SetQuaternionParameterValue(ShotParameterID id, const rw::math::vpu::Quaternion &value);

    /// The heading the camera takes as north, by the CompassNorth parameter.
    Math::Angle GetCompassNorth(GameCameraController *controller, bool useTrajectory);

    /// The TransitionTime parameter, without the type assert; a transition time of 0 is returned as 1 ms.
    float GetTransitionDuration() const;

    /// The ShotType parameter: a normal or a blended shot.
    // 0x82997D88
    ShotTypeID GetType() const
    {
        return GetDiscreteParameterValue<ShotTypeID>(ShotType);
    }

    /// The name of a blend type.
    static const char *GetBlendTypeIDString(BlendTypeID id);

    static const int mMaxBlendShots = 5;

protected:
    __declspec(align(16)) char mParameterData[ShotParameter::mParameterBufferSize];
};

#line 69
// 0x82986528
inline void ShotParameterCollection::CloneParameter(const ShotParameterCollection *collection, ShotParameterID id)
{
    GetShotParameter(id)->Copy(*collection->GetShotParameter(id));
}
// 0x82986608
inline ShotDefinition *ShotParameterCollection::GetShotChoiceParameterValue(ShotParameterID id) const
{
    const ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::SHOT);

    const ShotChoiceShotParameter *shotChoiceParam = static_cast<const ShotChoiceShotParameter *>(param);

    return shotChoiceParam->Get();
}
// 0x82986700
inline float ShotParameterCollection::GetFloatParameterValue(ShotParameterID id) const
{
    const ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::FLOATING_POINT);

    const FloatShotParameter *floatParam = static_cast<const FloatShotParameter *>(param);

    return floatParam->Get();
}
// 0x829867C8
inline float ShotParameterCollection::GetAngleParameterValue(ShotParameterID id) const
{
    const ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::ANGLE);

    const AngleShotParameter *angleParam = static_cast<const AngleShotParameter *>(param);

    return angleParam->Get();
}
// 0x82986890
inline bool ShotParameterCollection::GetToggleParameterValue(ShotParameterID id) const
{
    const ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::TOGGLE);

    const ToggleShotParameter *toggleParam = static_cast<const ToggleShotParameter *>(param);

    return toggleParam->Get();
}
// 0x82995608: GetDiscreteParameterValue<BlendTypeID>
// 0x82995730: GetDiscreteParameterValue<CompassNorthID>
// 0x829957F8: GetDiscreteParameterValue<CollisionHint>
// 0x829958C0: GetDiscreteParameterValue<AnchorID>
// 0x829963B0: GetDiscreteParameterValue<ShotTypeID>
// 0x82996AB8: GetDiscreteParameterValue<SubjectList>
#line 119
template <typename T>
inline T ShotParameterCollection::GetDiscreteParameterValue(ShotParameterID id) const
{
    const ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::DISCRETE);

    const DiscreteShotParameter<T> *discreteParam = static_cast<const DiscreteShotParameter<T> *>(param);

    return discreteParam->Get();
}
// 0x82986958
inline rw::math::vpu::Quaternion ShotParameterCollection::GetQuaternionParameterValue(ShotParameterID id) const
{
    const ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::QUATERNION);

    const QuaternionShotParameter *quaternionParam = static_cast<const QuaternionShotParameter *>(param);

    return quaternionParam->Get();
}
// SetShotChoiceParameterValue(ShotParameterID, ShotDefinition *) was defined here; nothing used it and no copy of it
// is in the binary.
#line 152
// 0x82986A30
inline void ShotParameterCollection::SetShotChoiceParameterValue(ShotParameterID id, const char *name)
{
    ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::SHOT);

    ShotChoiceShotParameter *shotChoiceParam = static_cast<ShotChoiceShotParameter *>(param);

    shotChoiceParam->Set(name);
}
// 0x82986B28
inline void ShotParameterCollection::SetFloatParameterValue(ShotParameterID id, const float value)
{
    ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::FLOATING_POINT);

    FloatShotParameter *floatParam = static_cast<FloatShotParameter *>(param);

    floatParam->Set(value);
}
// 0x82986C18
inline void ShotParameterCollection::SetAngleParameterValue(ShotParameterID id, const float value)
{
    ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::ANGLE);

    AngleShotParameter *angleParam = static_cast<AngleShotParameter *>(param);

    angleParam->Set(value);
}
// 0x82986D08
inline void ShotParameterCollection::SetToggleParameterValue(ShotParameterID id, const bool value)
{
    ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::TOGGLE);

    ToggleShotParameter *toggleParam = static_cast<ToggleShotParameter *>(param);

    toggleParam->Set(value);
}
// 0x829964D8: SetDiscreteParameterValue<SubjectList>
// 0x829965A0: SetDiscreteParameterValue<CompassNorthID>
// 0x82996668: SetDiscreteParameterValue<AnchorID>
// 0x82996730: SetDiscreteParameterValue<CollisionHint>
// 0x829967F8: SetDiscreteParameterValue<BlendTypeID>
// 0x829968C0: SetDiscreteParameterValue<ShotTypeID>
#line 197
template <typename T>
inline void ShotParameterCollection::SetDiscreteParameterValue(ShotParameterID id, const T value)
{
    ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::DISCRETE);

    DiscreteShotParameter<T> *discreteParam = static_cast<DiscreteShotParameter<T> *>(param);

    discreteParam->Set(value);
}
// 0x82986DD0
inline void ShotParameterCollection::SetQuaternionParameterValue(ShotParameterID id, const rw::math::vpu::Quaternion &value)
{
    ShotParameter *param = GetShotParameter(id);

    XCORE_ASSERT(param->GetDataType() == ShotParameter::QUATERNION);

    QuaternionShotParameter *quaternionParam = static_cast<QuaternionShotParameter *>(param);

    quaternionParam->Set(value);
}
// 0x82986EB8
inline float ShotParameterCollection::GetTransitionDuration() const
{
    float duration = static_cast<const FloatShotParameter *>(GetShotParameter(TransitionTime))->Get();

    if (duration == 0.0f)
    {
        duration = 0.001f;
    }

    return duration;
}

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTPARAMETERCOLLECTION_H
