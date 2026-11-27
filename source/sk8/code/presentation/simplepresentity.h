// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SimplePresEntity: a static presentation entity lit by the world shadow map.

#ifndef PRESENTATION_SIMPLEPRESENTITY_H
#define PRESENTATION_SIMPLEPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "PresentationEntity.h"
#include "presentation/skater/skaterpresentity.h"
namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {

/// A static entity (eEntTypStatic) built from a recipe, lit by the world shadow map (sun matrix
/// rows and lighting texture); poseBuffer is never set by this class.
class SimplePresEntity : public PresentationEntity
{
public:
    rw::math::vpu::Matrix44 *poseBuffer;

    SimplePresEntity();

    virtual ~SimplePresEntity();

    virtual void BindConstants();

    virtual void Update();

    virtual void Init(Schema::CharacterSchema *recipe);

    virtual bool IsCACPresEntity()
    {
        return false;
    }

    virtual void DebugRender();
};

} // namespace Sk8

#endif // PRESENTATION_SIMPLEPRESENTITY_H
