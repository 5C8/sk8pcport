// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Render types the attribute system reflects: the light data of the light_probes attributes (directional key,
/// secondary, fill and rim lights; simple lights) and the technique data of the material_model attributes.

#ifndef RENDER_RENDERREFLECTTYPES_H
#define RENDER_RENDERREFLECTTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RenderView.h"
#include "ext-include/maths/matrix.h"

namespace Sk8 {
namespace Render {

/// A directional light of a light probe: colours, direction, intensities, spreads, specular settings, whether it
/// is relative to the world or the camera, and whether it is on (132 bytes of attribute data).
class cDirectionalLightData
{
public:
    Attrib::Types::Vector4 mColor;
    Attrib::Types::Vector4 mSpecColor;
    Attrib::Types::Vector4 mShadowColor;
    Attrib::Types::Vector4 mShadowSpecColor;
    float mDirection_x;
    float mDirection_y;
    float mDirection_z;
    float mIntensity;
    float mShadowIntensity;
    float mLightSpread_x;
    float mLightSpread_y;
    float mSpecDirection_x;
    float mSpecDirection_y;
    float mSpecDirection_z;
    float mSpecPower;
    float mSpecIntensity;
    float mShadowSpecIntensity;
    float mSpecSpread_x;
    float mSpecSpread_y;
    eLightControl mControl;
    bool mEnable;

    // 0x82EDD148
    cDirectionalLightData()
    {
    }

    // 0x82EDD150
    ~cDirectionalLightData()
    {
    }
};

/// A simple light of a light probe: a direction given as azimuth and altitude in world or character space, its
/// magnitude and colour.
class cSimpleLightData
{
public:
    eLightSpace mSpace;
    float mAzimuth;
    float mAltitude;
    float mMagnitude;
    Attrib::Types::Vector4 mColour;
    bool mEdit;

    cSimpleLightData();

    // 0x82EDD140
    ~cSimpleLightData()
    {
    }
};

/// A render technique of a material model (the material_model "technique" attribute, reflected as
/// Attrib::Sk8_Render_tTechniqueData_TypeHandler): references to the technique and draw order attributes and the
/// effect name. Moved here from the generator's render_lib.h (game328): the codegen unit that reflects it lists
/// this header, as for the other render attribute types.
struct tTechniqueData
{
    Attrib::RefSpec technique;
    Attrib::RefSpec drawOrder;
    const char *effectName;
};

} // namespace Render
} // namespace Sk8

#endif // RENDER_RENDERREFLECTTYPES_H
