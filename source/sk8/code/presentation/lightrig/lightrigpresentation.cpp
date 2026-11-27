// (c) Electronic Arts. All Rights Reserved.
/// \file lightrigpresentation.cpp
/// Sk8::LightRigPresentation: the ICE light rig's light direction and intensity modifiers.

#include "lightrigpresentation.h"

#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/matrix44_operation_platform_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"

namespace Sk8 {

/**
  \brief Starts with the ICE light rig inactive and the modifiers at their defaults.
*/
// 0x82E4CD68
LightRigPresentation::LightRigPresentation()
    : mICELightRigActive(false)
{
    SetDefaults();
    mICELightRigData = mDefaultICELightRigData;
}

// 0x82E49710
LightRigPresentation::~LightRigPresentation()
{
}

/**
  \brief Sets the default modifiers: no rotation, every intensity multiplier 1.
*/
// 0x82E49718
void LightRigPresentation::SetDefaults()
{
    mDefaultICELightRigData.dirU = 0.0f;
    mDefaultICELightRigData.dirV = 0.0f;
    mDefaultICELightRigData.keyIntensityMult = 1.0f;
    mDefaultICELightRigData.secIntensityMult = 1.0f;
    mDefaultICELightRigData.fillIntensityMult = 1.0f;
    mDefaultICELightRigData.rimIntensityMult = 1.0f;
}

/**
  \brief Builds the light rig rotation: a look-at frame from the origin along the forward axis
         (0, 0, -1) turned by v degrees about x and u degrees about y, stored transposed.
  \param transform  Receives the rotation.
  \param u          Rotation about the y axis, in degrees.
  \param v          Rotation about the x axis, in degrees.
*/
// 0x82E4CDE0
void LightRigPresentation::ComputeTransform(rw::math::vpu::Matrix44 &transform, float u, float v) const
{
    const rw::math::vpu::Matrix33 rotMat = rw::math::vpu::Matrix33FromEulerXYZ(
        rw::math::vpu::Vector3(rw::math::vpu::DegToRad(v).GetFloat(), rw::math::vpu::DegToRad(u).GetFloat(), 0.0f));

    const rw::math::vpu::Vector3 zaxis = rw::math::vpu::Normalize(
        rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f) - rw::math::vpu::Mult(rw::math::vpu::Vector3(0.0f, 0.0f, -1.0f), rotMat));
    const rw::math::vpu::Vector3 xaxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), zaxis));
    const rw::math::vpu::Vector3 yaxis = rw::math::vpu::Cross(zaxis, xaxis);

    const rw::math::vpu::VecFloat zero(0.0f);
    transform = rw::math::vpu::Matrix44(
        rw::math::vpu::Vector4(xaxis.GetX().GetFloat(), yaxis.GetX().GetFloat(), zaxis.GetX().GetFloat(), zero.GetFloat()),
        rw::math::vpu::Vector4(xaxis.GetY().GetFloat(), yaxis.GetY().GetFloat(), zaxis.GetY().GetFloat(), zero.GetFloat()),
        rw::math::vpu::Vector4(xaxis.GetZ().GetFloat(), yaxis.GetZ().GetFloat(), zaxis.GetZ().GetFloat(), zero.GetFloat()),
        rw::math::vpu::Vector4(zero.GetFloat(), zero.GetFloat(), zero.GetFloat(), rw::math::vpu::VecFloat(1.0f).GetFloat()));
}

/**
  \brief Turns the key light direction by the ICE light rig rotation.
  \param light_dir  The light direction, rotated in place.
*/
// 0x82E4D1E8
void LightRigPresentation::ApplyICEKeyLightMod(rw::math::vpu::Vector4 &light_dir) const
{
    rw::math::vpu::Matrix44 rotMat;
    ComputeTransform(rotMat, mICELightRigData.dirU, mICELightRigData.dirV);
    light_dir = rw::math::vpu::Mult(light_dir, rotMat);
}

/**
  \brief Turns the secondary light direction by the ICE light rig rotation.
  \param light_dir  The light direction, rotated in place.
*/
// 0x82E4D288
void LightRigPresentation::ApplyICESecLightMod(rw::math::vpu::Vector4 &light_dir) const
{
    rw::math::vpu::Matrix44 rotMat;
    ComputeTransform(rotMat, mICELightRigData.dirU, mICELightRigData.dirV);
    light_dir = rw::math::vpu::Mult(light_dir, rotMat);
}

/**
  \brief Turns the fill light direction by the ICE light rig rotation.
  \param light_dir  The light direction, rotated in place.
*/
// 0x82E4D328
void LightRigPresentation::ApplyICEFillLightMod(rw::math::vpu::Vector4 &light_dir) const
{
    rw::math::vpu::Matrix44 rotMat;
    ComputeTransform(rotMat, mICELightRigData.dirU, mICELightRigData.dirV);
    light_dir = rw::math::vpu::Mult(light_dir, rotMat);
}

/**
  \brief Turns the rim light direction by the ICE light rig rotation.
  \param light_dir  The light direction, rotated in place.
*/
// 0x82E4D3C8
void LightRigPresentation::ApplyICERimLightMod(rw::math::vpu::Vector4 &light_dir) const
{
    rw::math::vpu::Matrix44 rotMat;
    ComputeTransform(rotMat, mICELightRigData.dirU, mICELightRigData.dirV);
    light_dir = rw::math::vpu::Mult(light_dir, rotMat);
}

/**
  \brief Turns the shadow light direction by the ICE light rig rotation (as a point, w = 1).
  \param light_dir  The light direction, rotated in place.
*/
// 0x82E4D468
void LightRigPresentation::ApplyICEShadowLightMod(rw::math::vpu::Vector3 &light_dir) const
{
    const rw::math::vpu::Vector4 vec4(light_dir, 1.0f);
    rw::math::vpu::Matrix44 rotMat;
    ComputeTransform(rotMat, mICELightRigData.dirU, mICELightRigData.dirV);
    const rw::math::vpu::Vector4 rotated = rw::math::vpu::Mult(vec4, rotMat);
    light_dir = rw::math::vpu::Vector3(rotated.GetX(), rotated.GetY(), rotated.GetZ());
}

/**
  \brief Scales the light intensities by the ICE light rig's key, secondary, fill and rim
         multipliers (one per component).
  \param intensity            The diffuse intensities, scaled in place.
  \param specIntensity        The specular intensities, scaled in place.
  \param shadowIntensity      The shadow light diffuse intensities, scaled in place.
  \param shadowSpecIntensity  The shadow light specular intensities, scaled in place.
*/
// 0x82E49750
void LightRigPresentation::ApplyICELightIntensitiesMod(rw::math::vpu::Vector4 &intensity, rw::math::vpu::Vector4 &specIntensity, rw::math::vpu::Vector4 &shadowIntensity, rw::math::vpu::Vector4 &shadowSpecIntensity) const
{
    const rw::math::vpu::Vector4 multipliers(mICELightRigData.keyIntensityMult, mICELightRigData.secIntensityMult,
                                             mICELightRigData.fillIntensityMult, mICELightRigData.rimIntensityMult);
    intensity = rw::math::vpu::Mult(intensity, multipliers);
    specIntensity = rw::math::vpu::Mult(specIntensity, multipliers);
    shadowIntensity = rw::math::vpu::Mult(shadowIntensity, multipliers);
    shadowSpecIntensity = rw::math::vpu::Mult(shadowSpecIntensity, multipliers);
}

} // namespace Sk8
