// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Camera shot parameters: the ShotParameter interface, its value kinds (float, angle, toggle, discrete, shot choice,
/// quaternion) and one class per parameter of the list in shotparameterdefinitions.h.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTPARAMETER_H
#define CAMERA_CONTROLLERS_GAME_SHOTPARAMETER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdio.h>
#include <string.h>
#include "shotparameterid.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/quaternion_operation_platform_inline.h"
#include "rw/math/vpu/quaternion.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/math/interpolators.h"

namespace Sk8 {
namespace Camera {

class ShotDatabase;
class ShotDefinition;

/// How a shot parameter changes during the transition to another shot: interpolated over the transition time
/// (IS_DURATION), switched at once (IS_INSTANT) or not interpolated (IS_NONE).
enum InterpolationStyle
{
    IS_DURATION = 0,
    IS_INSTANT = 1,
    IS_NONE = 2,
    NUM_INTERPOLATION_STYLES = 3,
};

/// One parameter of a camera shot definition, constructed in place in a ShotParameterCollection's buffer (the
/// placement operator new; operator delete frees nothing).
class ShotParameter
{
public:
    /// The kind of value of a parameter.
    enum DataType
    {
        FLOATING_POINT = 0,
        ANGLE = 1,
        TOGGLE = 2,
        DISCRETE = 3,
        SHOT = 4,
        QUATERNION = 5,
    };

    // 0x829631B0
    virtual ~ShotParameter()
    {
    }

    static const int mMaxNameLength = 50;
    static const unsigned int mParameterBufferSize = 1136;

    // 0x829631C8
    static void *operator new(unsigned int nbytes, void *ptr)
    {
        return ptr;
    }

    // 0x829631D8
    static void operator delete(void *ptr)
    {
    }

    /// Sets the value amount (0 to 1) of the way from param1's value to param2's (parameters of the same class).
    virtual void Interpolate(const ShotParameter *param1, const ShotParameter *param2, float amount) = 0;

    /// Writes the value as text for the shot editor.
    virtual void GetValueString(char *valueString) const = 0;

    /// Takes the value of parameter (a parameter of the same class).
    virtual void Copy(const ShotParameter &parameter) = 0;

    virtual ShotParameter::DataType GetDataType() const = 0;

    virtual ShotParameterID GetID() const = 0;

    // 0x829631E0
    virtual InterpolationStyle GetInterpolationStyle() const
    {
        return IS_DURATION;
    }
};

/// A parameter naming another shot of the shot database (a blend shot); the shot is looked up by name on first use.
class ShotChoiceShotParameter : public ShotParameter
{
    char mName[mMaxNameLength];
    mutable ShotDefinition *mShotDefinition;
    ShotDatabase *mShotDatabase;

public:
    // 0x82972C00
    ShotChoiceShotParameter(ShotDatabase *shotDatabase)
    : mShotDefinition(NULL),
      mShotDatabase(shotDatabase)
    {
        mName[0] = 0;
    }

    // 0x82963208
    virtual ~ShotChoiceShotParameter()
    {
    }

    /// The chosen shot, looked up in the shot database the first time (NULL when no shot is chosen).
    // 0x82984250
    ShotDefinition *Get() const
    {
        // shotparameter.cpp's UpdateCachedPointer, inlined here in the binary by link-time code generation.
        UpdateCachedPointer();
        return mShotDefinition;
    }

    void Set(ShotDefinition *shot);

    void Set(const char *name);

    // 0x82972C28
    virtual ShotParameter::DataType GetDataType() const
    {
        return SHOT;
    }

    // 0x829842C0
    virtual void Interpolate(const ShotParameter *param1, const ShotParameter *param2, float amount)
    {
        // A shot choice cannot be blended: it takes the target's shot at once.
        const ShotChoiceShotParameter *target = static_cast<const ShotChoiceShotParameter *>(param2);
        mShotDefinition = target->Get();
    }

    // 0x82972C38
    virtual void GetValueString(char *valueString) const
    {
        valueString[0] = 0;
    }

    // 0x82984340
    virtual void Copy(const ShotParameter &parameter)
    {
        const ShotChoiceShotParameter &other = static_cast<const ShotChoiceShotParameter &>(parameter);
        strcpy(mName, other.mName);
        mShotDefinition = other.Get();
    }

    // 0x82972C48
    virtual InterpolationStyle GetInterpolationStyle() const
    {
        return IS_NONE;
    }

private:
    void UpdateCachedPointer() const;
};

/// A parameter with one of a set of values (bool or an enum); it takes the target value at once when interpolated.
template <typename T>
class DiscreteShotParameter : public ShotParameter
{
    T mValue;

public:
    // 0x8296CB90: DiscreteShotParameter<bool>
    // 0x8296CC28: DiscreteShotParameter<ShotTypeID>
    // 0x8296CC90: DiscreteShotParameter<CollisionHint>
    // 0x8296CCF8: DiscreteShotParameter<SubjectList>
    // 0x8296CD60: DiscreteShotParameter<AnchorID>
    // 0x8296CDC8: DiscreteShotParameter<CompassNorthID>
    // 0x8296CE30: DiscreteShotParameter<BlendTypeID>
    DiscreteShotParameter()
    : mValue(static_cast<T>(0))
    {
    }

    // 0x8296CBB0: DiscreteShotParameter<bool>
    // 0x8296CC48: DiscreteShotParameter<ShotTypeID>
    // 0x8296CCB0: DiscreteShotParameter<CollisionHint>
    // 0x8296CD18: DiscreteShotParameter<SubjectList>
    // 0x8296CD80: DiscreteShotParameter<AnchorID>
    // 0x8296CDE8: DiscreteShotParameter<CompassNorthID>
    // 0x8296CE50: DiscreteShotParameter<BlendTypeID>
    virtual ~DiscreteShotParameter()
    {
    }

    // 0x8296CBC8: DiscreteShotParameter<bool>
    // 0x8296CE68: DiscreteShotParameter<BlendTypeID>
    // 0x8296DD30: DiscreteShotParameter<ShotTypeID>
    // 0x8296DD50: DiscreteShotParameter<CollisionHint>
    // 0x8296DD70: DiscreteShotParameter<SubjectList>
    // 0x8296DD80: DiscreteShotParameter<AnchorID>
    // 0x8296DDA0: DiscreteShotParameter<CompassNorthID>
    const T Get() const
    {
        return mValue;
    }

    // 0x8296CBD8: DiscreteShotParameter<bool>
    // 0x8296DD40: DiscreteShotParameter<ShotTypeID>
    // 0x8296DD60: DiscreteShotParameter<CollisionHint>
    // 0x8296DD90: DiscreteShotParameter<AnchorID>
    // 0x8296DDB0: DiscreteShotParameter<CompassNorthID>
    // 0x8296DDC0: DiscreteShotParameter<BlendTypeID>
    // 0x8296EA88: DiscreteShotParameter<SubjectList>
    void Set(T value)
    {
        mValue = value;
    }

    // 0x8296CBE8: DiscreteShotParameter<bool>
    // 0x8296CE78: DiscreteShotParameter<BlendTypeID>
    // 0x8297E638: DiscreteShotParameter<ShotTypeID>
    // 0x8297E648: DiscreteShotParameter<CollisionHint>
    // 0x8297E658: DiscreteShotParameter<SubjectList>
    // 0x8297E668: DiscreteShotParameter<AnchorID>
    // 0x8297E678: DiscreteShotParameter<CompassNorthID>
    virtual void Interpolate(const ShotParameter *param1, const ShotParameter *param2, float amount)
    {
        const DiscreteShotParameter<T> *target = static_cast<const DiscreteShotParameter<T> *>(param2);
        mValue = target->Get();
    }

    // 0x8296CBF8: DiscreteShotParameter<bool>
    // 0x8296CC60: DiscreteShotParameter<ShotTypeID>
    // 0x8296CCC8: DiscreteShotParameter<CollisionHint>
    // 0x8296CD30: DiscreteShotParameter<SubjectList>
    // 0x8296CD98: DiscreteShotParameter<AnchorID>
    // 0x8296CE00: DiscreteShotParameter<CompassNorthID>
    // 0x8296CE88: DiscreteShotParameter<BlendTypeID>
    virtual void GetValueString(char *valueString) const
    {
        valueString[0] = 0;
    }

    // 0x8296CC08: DiscreteShotParameter<bool>
    // 0x8296CC70: DiscreteShotParameter<ShotTypeID>
    // 0x8296CCD8: DiscreteShotParameter<CollisionHint>
    // 0x8296CD40: DiscreteShotParameter<SubjectList>
    // 0x8296CDA8: DiscreteShotParameter<AnchorID>
    // 0x8296CE10: DiscreteShotParameter<CompassNorthID>
    // 0x8296CE98: DiscreteShotParameter<BlendTypeID>
    virtual void Copy(const ShotParameter &parameter)
    {
        const DiscreteShotParameter<T> &other = static_cast<const DiscreteShotParameter<T> &>(parameter);
        mValue = other.Get();
    }

    // 0x8296CC18: DiscreteShotParameter<bool>
    // 0x8296CC80: DiscreteShotParameter<ShotTypeID>
    // 0x8296CCE8: DiscreteShotParameter<CollisionHint>
    // 0x8296CD50: DiscreteShotParameter<SubjectList>
    // 0x8296CDB8: DiscreteShotParameter<AnchorID>
    // 0x8296CE20: DiscreteShotParameter<CompassNorthID>
    // 0x8296CEA8: DiscreteShotParameter<BlendTypeID>
    virtual ShotParameter::DataType GetDataType() const
    {
        return DISCRETE;
    }
};

/// An on/off parameter, shown as "On" or "Off".
class ToggleShotParameter : public DiscreteShotParameter<bool>
{
public:
    // 0x82974490
    virtual void GetValueString(char *valueString) const
    {
        sprintf(valueString, "%s", Get() ? "On" : "Off");
    }

    // FLOATING_POINT, as in the binary; the toggle parameters of the list return TOGGLE.
    // 0x82974470
    virtual ShotParameter::DataType GetDataType() const
    {
        return FLOATING_POINT;
    }

    // 0x82974480
    virtual InterpolationStyle GetInterpolationStyle() const
    {
        return IS_INSTANT;
    }

    // 0x82972C70
    virtual ~ToggleShotParameter()
    {
    }
};

/// Base of the parameters whose values are interpolated (float, angle, quaternion).
class ContinuousShotParameter : public ShotParameter
{
protected:
    Math::LinearInterpolator mInterpolator;

public:
    // 0x829843E8
    ContinuousShotParameter()
    {
    }

    // 0x82972C88
    virtual ~ContinuousShotParameter()
    {
    }

    bool IsContinuous();
};

/// A float parameter, interpolated linearly and shown with three decimals unless the parameter class formats it.
class FloatShotParameter : public ContinuousShotParameter
{
protected:
    float mValue;

public:
    // 0x82984438
    FloatShotParameter()
    : mValue(0.0f)
    {
    }

    // 0x82972D38
    virtual ~FloatShotParameter()
    {
    }

    // 0x82963238
    const float Get() const
    {
        return mValue;
    }

    // 0x82984470
    virtual void Set(const float value)
    {
        mValue = value;
    }

    // 0x82984480
    virtual void Interpolate(const ShotParameter *param1, const ShotParameter *param2, float amount)
    {
        const FloatShotParameter *from = static_cast<const FloatShotParameter *>(param1);
        const FloatShotParameter *to = static_cast<const FloatShotParameter *>(param2);
        mValue = mInterpolator.Interpolate(from->Get(), to->Get(), amount);
    }

    // 0x829844E0
    virtual void GetValueString(char *valueString) const
    {
        sprintf(valueString, "%0.3f", mValue);
    }

    // 0x82984530
    virtual void Copy(const ShotParameter &parameter)
    {
        const FloatShotParameter &other = static_cast<const FloatShotParameter &>(parameter);
        mValue = other.Get();
    }

    // 0x82984540
    virtual ShotParameter::DataType GetDataType() const
    {
        return FLOATING_POINT;
    }
};

/// An orientation parameter, interpolated by spherical linear interpolation; the identity rotation by default.
class QuaternionShotParameter : public ContinuousShotParameter
{
protected:
    rw::math::vpu::Quaternion mValue;

public:
    // 0x82984578
    QuaternionShotParameter()
    {
        mValue = rw::math::vpu::GetQuaternion_Identity();
    }

    // 0x82972D60
    virtual ~QuaternionShotParameter()
    {
    }

    // 0x82972D88
    const rw::math::vpu::Quaternion Get() const
    {
        return mValue;
    }

    // 0x829845C8
    virtual void Set(const rw::math::vpu::Quaternion &value)
    {
        mValue = value;
    }

    // 0x82984620
    virtual void Interpolate(const ShotParameter *param1, const ShotParameter *param2, float amount)
    {
        const QuaternionShotParameter *from = static_cast<const QuaternionShotParameter *>(param1);
        const QuaternionShotParameter *to = static_cast<const QuaternionShotParameter *>(param2);
        mValue = rw::math::vpu::SLerp(from->Get(), to->Get(), rw::math::vpu::VecFloat(amount));
    }

    // 0x829846D0
    virtual void GetValueString(char *valueString) const
    {
        sprintf(valueString, "%0.3f %0.3f %0.3f %0.3f", static_cast<float>(mValue.GetX()), static_cast<float>(mValue.GetY()),
                static_cast<float>(mValue.GetZ()), static_cast<float>(mValue.GetW()));
    }

    // 0x829845E0
    virtual void Copy(const ShotParameter &parameter)
    {
        const QuaternionShotParameter &other = static_cast<const QuaternionShotParameter &>(parameter);
        mValue = other.mValue;
    }

    // 0x829845B8
    virtual ShotParameter::DataType GetDataType() const
    {
        return QUATERNION;
    }
};

/// An angle parameter in radians, kept in [-PI, PI), interpolated the short way round and shown in degrees.
class AngleShotParameter : public FloatShotParameter
{
public:
    // 0x82972DA0
    virtual ~AngleShotParameter()
    {
    }

    // 0x82986258
    virtual void GetValueString(char *valueString) const
    {
        sprintf(valueString, "%0.1f", mValue * rw::math::fpu::RADIANS_TO_DEGREES);
    }

    // 0x829862F0
    virtual void Set(const float value)
    {
        mValue = Math::Angle::Normalize(value);
    }

    // 0x829862B8
    virtual ShotParameter::DataType GetDataType() const
    {
        return ANGLE;
    }

    // 0x82986358
    virtual void Interpolate(const ShotParameter *param1, const ShotParameter *param2, float amount)
    {
        Math::Angle current(static_cast<const AngleShotParameter *>(param1)->Get());
        Math::Angle target(static_cast<const AngleShotParameter *>(param2)->Get());
        mValue = current.InterpolateTo(target, amount).Radians();
    }
};

/// What the camera shot is: a normal shot or a blend of up to five shots (ShotType parameter).
enum ShotTypeID
{
    ST_NORMAL = 0,
    ST_BLENDED = 1,
    NUM_SHOT_TYPES = 2,
};

/// How much of the camera collision applies (Collision parameter).
enum CollisionHint
{
    FULL_COLLISION = 0,
    ARM_COLLISION_ONLY = 1,
    NO_COLLISION = 2,
    NUM_COLLISION_HINTS = 3,
};

/// Who the camera frames (Subjects parameter).
enum SubjectList
{
    PLAYER = 0,
    PLAYER_AND_RIVAL = 1,
    PLAYER_AND_CONTEXT = 2,
    NUM_SUBJECT_TYPES = 3,
};

/// What the camera rig is attached to (Anchor parameter).
enum AnchorID
{
    AN_SKATEBOARD = 0,
    AN_PLAYER = 1,
    AN_WORLD = 2,
    NUM_ANCHOR_IDS = 3,
};

/// Where the camera takes north, the 0 heading, from (CompassNorth parameter).
enum CompassNorthID
{
    CN_SUBJECT_VELOCITY = 0,
    CN_UPHILL = 1,
    CN_LOCKED = 2,
    NUM_COMPASS_NORTH_IDS = 3,
};

/// The input that drives the blend value of a blended shot (BlendType parameter; BT_STATIC uses the BlendValue
/// parameter itself).
enum BlendTypeID
{
    BT_STATIC = 0,
    BT_SPEED = 1,
    BT_ACCELERATION = 2,
    BT_TURNING = 3,
    BT_HEIGHT = 4,
    BT_TRAJECTORY = 5,
    BT_INCLINE = 6,
    BT_ARM_LENGTH = 7,
    BT_TRAJECTORY_WARPED = 8,
    BT_INCLINE_ABS = 9,
    BT_INCLINE_LANDING_ABS = 10,
    BT_ANIMATION_TURN = 11,
    BT_ANIMATION_TARGET_LEAN = 12,
    BT_ANIMATION_INPUT_LEAN = 13,
    BT_UPCOMING_GRIND_TIME = 14,
    BT_FRONTSIDE_ANGLE = 15,
    BT_TRAJECTORY_DURATION = 16,
    NUM_BLEND_TYPES = 17,
};

// The parameter classes: one per SHOT_PARAMETER line of shotparameterdefinitions.h, <name>ShotParameter, derived
// from <kind>ShotParameter (SHOT_PARAMETER_CLASS_<kind>); each returns its ShotParameterID and, where its kind
// leaves them open, its value format and interpolation style. A Toggle parameter returns the TOGGLE data type
// (ToggleShotParameter itself says FLOATING_POINT).
#define SHOT_PARAMETER_CLASS_Float(name, valueType, format, interpolationStyle)                                        \
    class name##ShotParameter : public FloatShotParameter                                                              \
    {                                                                                                                  \
    public:                                                                                                            \
        virtual void GetValueString(char *valueString) const { sprintf(valueString, format, mValue); }                 \
        virtual ShotParameterID GetID() const { return name; }                                                         \
        virtual InterpolationStyle GetInterpolationStyle() const { return interpolationStyle; }                        \
        virtual ~name##ShotParameter() {}                                                                              \
    };

#define SHOT_PARAMETER_CLASS_Angle(name, valueType, format, interpolationStyle)                                        \
    class name##ShotParameter : public AngleShotParameter                                                              \
    {                                                                                                                  \
    public:                                                                                                            \
        virtual ShotParameterID GetID() const { return name; }                                                         \
        virtual InterpolationStyle GetInterpolationStyle() const { return interpolationStyle; }                        \
        virtual ~name##ShotParameter() {}                                                                              \
    };

#define SHOT_PARAMETER_CLASS_Toggle(name, valueType, format, interpolationStyle)                                       \
    class name##ShotParameter : public ToggleShotParameter                                                             \
    {                                                                                                                  \
    public:                                                                                                            \
        virtual ShotParameter::DataType GetDataType() const { return TOGGLE; }                                         \
        virtual ShotParameterID GetID() const { return name; }                                                         \
        virtual ~name##ShotParameter() {}                                                                              \
    };

#define SHOT_PARAMETER_CLASS_Discrete(name, valueType, format, interpolationStyle)                                     \
    class name##ShotParameter : public DiscreteShotParameter<valueType>                                                \
    {                                                                                                                  \
    public:                                                                                                            \
        virtual ShotParameterID GetID() const { return name; }                                                         \
        virtual InterpolationStyle GetInterpolationStyle() const { return interpolationStyle; }                        \
        virtual ~name##ShotParameter() {}                                                                              \
    };

#define SHOT_PARAMETER_CLASS_ShotChoice(name, valueType, format, interpolationStyle)                                   \
    class name##ShotParameter : public ShotChoiceShotParameter                                                         \
    {                                                                                                                  \
    public:                                                                                                            \
        name##ShotParameter(ShotDatabase *shotDatabase) : ShotChoiceShotParameter(shotDatabase) {}                     \
        virtual ShotParameterID GetID() const { return name; }                                                         \
        virtual ~name##ShotParameter() {}                                                                              \
    };

#define SHOT_PARAMETER_CLASS_Quaternion(name, valueType, format, interpolationStyle)                                   \
    class name##ShotParameter : public QuaternionShotParameter                                                         \
    {                                                                                                                  \
    public:                                                                                                            \
        virtual ShotParameterID GetID() const { return name; }                                                         \
        virtual InterpolationStyle GetInterpolationStyle() const { return interpolationStyle; }                        \
        virtual ~name##ShotParameter() {}                                                                              \
    };

#define SHOT_PARAMETER(name, kind, valueType, format, interpolationStyle, label, units, description)                   \
    SHOT_PARAMETER_CLASS_##kind(name, valueType, format, interpolationStyle)
#include "shotparameterdefinitions.h"
#undef SHOT_PARAMETER

#undef SHOT_PARAMETER_CLASS_Float
#undef SHOT_PARAMETER_CLASS_Angle
#undef SHOT_PARAMETER_CLASS_Toggle
#undef SHOT_PARAMETER_CLASS_Discrete
#undef SHOT_PARAMETER_CLASS_ShotChoice
#undef SHOT_PARAMETER_CLASS_Quaternion

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTPARAMETER_H
