// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Camera::ShotParameterFactory: where each camera shot parameter lives in a parameter buffer, its construction
/// there and its editor texts, all built from the X-macro list in shotparameterdefinitions.h.
///
/// The #line directives put the XCORE_PRINT and XCORE_ASSERT calls on the lines the binary passes as __LINE__.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTPARAMETERFACTORY_H
#define CAMERA_CONTROLLERS_GAME_SHOTPARAMETERFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "shotparameter.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "camera/controllers/game/framingtechnique.h"
namespace Sk8 {
namespace Camera {

// The constructor arguments of a parameter class by kind (CreateShotParameter): only the ShotChoice parameters take
// one, the shot database they look their shot up in.
#define SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Float
#define SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Angle
#define SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Toggle
#define SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Discrete
#define SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_ShotChoice (shotDatabase)
#define SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Quaternion

/// The shot parameter singleton (SingletonHolder<ShotParameterFactory>): gives each ShotParameterID its offset in a
/// ShotParameterCollection's buffer, constructs the parameters there and gives the shot editor their names, units
/// and descriptions.
class ShotParameterFactory
{
    unsigned int mParameterOffsets[PARAMETERID_COUNT];

public:
    /**
      \brief Gives each parameter, in ShotParameterID order, the next free offset of the parameter buffer, and
             prints the buffer size that makes (1136 bytes, ShotParameter::mParameterBufferSize).
    */
    // 0x829736E8
    ShotParameterFactory()
    {
        unsigned int offset = 0;

#define SHOT_PARAMETER(name, kind, valueType, format, interpolationStyle, label, units, description) \
        mParameterOffsets[name] = offset;                                                            \
        offset += Align(sizeof(name##ShotParameter));
#include "shotparameterdefinitions.h"
#undef SHOT_PARAMETER

#line 38
        XCORE_PRINT("Camera", "Parameter data size %d\n", offset);
    }

    // 0x82973950
    virtual ~ShotParameterFactory()
    {
    }

    /**
      \brief Constructs parameter id at its offset in the parameter buffer ptr.
      \param ptr           The parameter buffer (ShotParameterCollection::mParameterData).
      \param id            The parameter.
      \param shotDatabase  The shot database of the ShotChoice parameters.
      \return              The parameter; NULL, after an assert, for an unknown id.
    */
    // 0x8299FC40
    ShotParameter *CreateShotParameter(void *ptr, const ShotParameterID id, ShotDatabase *shotDatabase)
    {
        switch (id)
        {
#define SHOT_PARAMETER(name, kind, valueType, format, interpolationStyle, label, units, description) \
        case name:                                                                                   \
            return new (static_cast<char *>(ptr) + GetOffset(name))                                  \
                name##ShotParameter SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_##kind;
#include "shotparameterdefinitions.h"
#undef SHOT_PARAMETER
        default:
#line 57
            XCORE_ASSERT(0);
            return NULL;
        }
    }

    /**
      \brief The name of parameter id in the shot editor.
      \param id  The parameter.
      \return    Its label; NULL, after an assert, for an unknown id.
    */
    // 0x829636A8
    const char *GetParameterName(const ShotParameterID id) const
    {
        switch (id)
        {
#define SHOT_PARAMETER(name, kind, valueType, format, interpolationStyle, label, units, description) \
        case name:                                                                                   \
            return label;
#include "shotparameterdefinitions.h"
#undef SHOT_PARAMETER
        default:
#line 82
            XCORE_ASSERT(0);
            return NULL;
        }
    }

    /**
      \brief The units of parameter id in the shot editor ("s", "m", "mm", "deg" or none).
      \param id  The parameter.
      \return    Its units; NULL, after an assert, for an unknown id.
    */
    // 0x82973968
    virtual const char *GetUnitsString(const ShotParameterID id) const
    {
        switch (id)
        {
#define SHOT_PARAMETER(name, kind, valueType, format, interpolationStyle, label, units, description) \
        case name:                                                                                   \
            return units;
#include "shotparameterdefinitions.h"
#undef SHOT_PARAMETER
        default:
#line 107
            XCORE_ASSERT(0);
            return NULL;
        }
    }

    /**
      \brief The description of parameter id in the shot editor.
      \param id  The parameter.
      \return    Its description; NULL, after an assert, for an unknown id.
    */
    // 0x82973B60
    virtual const char *GetDescription(const ShotParameterID id) const
    {
        switch (id)
        {
#define SHOT_PARAMETER(name, kind, valueType, format, interpolationStyle, label, units, description) \
        case name:                                                                                   \
            return description;
#include "shotparameterdefinitions.h"
#undef SHOT_PARAMETER
        default:
#line 132
            XCORE_ASSERT(0);
            return NULL;
        }
    }

    /**
      \brief The offset of parameter id in a parameter buffer.
    */
    // 0x82963D70
    unsigned int GetOffset(ShotParameterID id)
    {
        return mParameterOffsets[id];
    }

    /**
      \brief The room a parameter of size bytes takes in the parameter buffer: size rounded down to a multiple of
             16, plus 16 (the next multiple of 16 above size), so that every offset stays 16-byte aligned.
    */
    // 0x82963D88
    unsigned int Align(unsigned int size)
    {
        return (size & ~15) + 16;
    }
};

#undef SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Float
#undef SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Angle
#undef SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Toggle
#undef SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Discrete
#undef SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_ShotChoice
#undef SHOT_PARAMETER_CONSTRUCTOR_ARGUMENTS_Quaternion

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTPARAMETERFACTORY_H
