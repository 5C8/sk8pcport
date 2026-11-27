// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The global lighting of the world: irradiance built from the light_probes attributes (an ambient
/// colour and a list of directional lights).

#include "lightman.h"

#include "generated/attribsys/classes/light_probes.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"

/// Degrees to radians (with the double pi of 3.14159 the binary uses).
#define LIGHTMAN_DEG_TO_RAD(degrees) ((degrees) * (3.14159 / 180.0))

namespace Sk8 {
namespace Render {

/**
  \brief No light: the irradiance is cleared.
*/
// 0x82EDD550
cLightMan::cLightMan()
{
    mI.Clear();
}

/**
  \brief Rebuilds the irradiance from a light_probes collection: its ambient colour (scaled by
         ambient_magnitude) and each of its lights, a direction given as azimuth and altitude in
         degrees with a colour scaled by its magnitude and overall_directional_magnitude_scale.
  \param probe  The lighting attributes.
*/
// 0x82F04C80
void cLightMan::UpdateGlobalLighting(Attrib::Gen::light_probes &probe)
{
    mI.Clear();

    xcore::tRGBA ambient = reinterpret_cast<const xcore::tRGBA &>(probe.ambient());
    const float ambientMagnitude = probe.ambient_magnitude();

    ambient.Red() = ambient.Red() * ambientMagnitude;
    ambient.Green() = ambient.Green() * ambientMagnitude;
    ambient.Blue() = ambient.Blue() * ambientMagnitude;
    mI.UpdateByAmbientLight(ambient);

    const int numLights = probe.Num_lights();

    for (int i = 0; i < numLights; ++i)
    {
        rw::math::vpu::Vector3 lightDir(0.0f, 0.0f, 1.0f);
        const cSimpleLightData l = probe.lights(i);

        // Turn the light's forward direction (+z) by its altitude about x, then by its azimuth
        // about y.
        const rw::math::vpu::Vector3 rotVecY(0.0f, LIGHTMAN_DEG_TO_RAD(-l.mAzimuth), 0.0f);
        const rw::math::vpu::Matrix33 rotY = rw::math::vpu::Matrix33FromEulerXYZ(rotVecY);
        const rw::math::vpu::Vector3 rotVecX(LIGHTMAN_DEG_TO_RAD(-l.mAltitude), 0.0f, 0.0f);
        rw::math::vpu::Matrix33 rotX = rw::math::vpu::Matrix33FromEulerXYZ(rotVecX);

        rotX *= rotY;
        lightDir = lightDir * rotX;

        xcore::tRGBA lightColour = reinterpret_cast<const xcore::tRGBA &>(l.mColour);
        const float magnitude = probe.overall_directional_magnitude_scale() * l.mMagnitude;

        lightColour.Red() *= magnitude;
        lightColour.Green() *= magnitude;
        lightColour.Blue() *= magnitude;
        mI.UpdateByRGBADirectionalLight(lightDir, lightColour);
    }
}

/**
  \brief Whether the lighting has to be rebuilt (always).
*/
// 0x82EDD6C8
bool cLightMan::NeedsUpdate()
{
    return true;
}

/**
  \brief The irradiance coefficients (cIrradiance::coeffs, ten rows of four floats).
*/
// 0x82EDD6E0
float *cLightMan::GetIrradianceData()
{
    return mI.coeffs[0];
}

} // namespace Render
} // namespace Sk8

#undef LIGHTMAN_DEG_TO_RAD
