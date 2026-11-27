// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::cLightMan: the global lighting of the world.

#ifndef RENDER_LIGHTING_LIGHTMAN_H
#define RENDER_LIGHTING_LIGHTMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "irradiance.h"

namespace Attrib {
namespace Gen {

class light_probes;

} // namespace Gen
} // namespace Attrib

namespace Sk8 {
namespace Render {

/// Global lighting of the world (160 bytes): holds the irradiance (cIrradiance mI, whose ten coefficient vectors the
/// constructor clears). UpdateGlobalLighting recomputes it from a light_probes attribute collection, NeedsUpdate always
/// answers true and GetIrradianceData returns the coefficients (the address of mI).
class cLightMan
{
    cIrradiance mI;

public:
    cLightMan();

    void UpdateGlobalLighting(Attrib::Gen::light_probes &probe);

    bool NeedsUpdate();

    float *GetIrradianceData();
};

} // namespace Render
} // namespace Sk8

#endif // RENDER_LIGHTING_LIGHTMAN_H
