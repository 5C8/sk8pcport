// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LightRigPresentation: the ICE (cutscene editor) light rig modifiers of the presentation.
#ifndef PRESENTATION_LIGHTRIG_LIGHTRIGPRESENTATION_H
#define PRESENTATION_LIGHTRIG_LIGHTRIGPRESENTATION_H
#if defined _MSC_VER
    #pragma once
#endif
#include "scaffold/core/confman/consolevar.h"
static cVarBoolRef kNISLightRigHacks("NIS", "kNISLightRigHacks", "NIS LightRigHacks", true, NULL);

namespace Sk8 {

/// The light rig modifiers ICE applies to the scene lights while active: key, secondary, fill and
/// rim light directions (u, v rotation) and intensity multipliers, with their defaults.
class LightRigPresentation
{
public:
    /// Light direction rotation and per-light intensity multipliers.
    struct LightRigMods_t
    {
        float dirU;
        float dirV;
        float keyIntensityMult;
        float secIntensityMult;
        float fillIntensityMult;
        float rimIntensityMult;
    };

private:
    bool mICELightRigActive;
    LightRigPresentation::LightRigMods_t mDefaultICELightRigData;
    LightRigPresentation::LightRigMods_t mICELightRigData;

public:
    LightRigPresentation();

    ~LightRigPresentation();

    void StartICELightRig() { mICELightRigActive = true; }     // 0x82F54620
    void EndICELightRig() { mICELightRigActive = false; }      // 0x82F54630
    bool IsICELightRig() const { return mICELightRigActive; }  // 0x82EE5BE8

    const LightRigPresentation::LightRigMods_t &GetICELightRigMods() const;

    void ResetICELightDirModifier();

    // 0x82A6A4C8
    void SetICELightDirModifier(float u, float v)
    {
        mICELightRigData.dirU = u;
        mICELightRigData.dirV = v;
    }

    void ResetICELightKeyIntensityMultiplier();

    // 0x82A6A4D8
    void SetICELightKeyIntensityMultiplier(float mult)
    {
        // NIS light rig hack: brighter key light.
        if (kNISLightRigHacks)
            mICELightRigData.keyIntensityMult = mult * 1.7;
        else
            mICELightRigData.keyIntensityMult = mult;
    }

    void ResetICELightSecIntensityMultiplier();

    // 0x82A6A520
    void SetICELightSecIntensityMultiplier(float mult)
    {
        mICELightRigData.secIntensityMult = mult;
    }

    void ResetICELightFillIntensityMultiplier();

    // 0x82A6A530
    void SetICELightFillIntensityMultiplier(float mult)
    {
        mICELightRigData.fillIntensityMult = mult;
    }

    void ResetICELightRimIntensityMultiplier();

    // 0x82A6A540
    void SetICELightRimIntensityMultiplier(float mult)
    {
        mICELightRigData.rimIntensityMult = mult;
    }

    void ApplyICEKeyLightMod(rw::math::vpu::Vector4 &light_dir) const;

    void ApplyICESecLightMod(rw::math::vpu::Vector4 &light_dir) const;

    void ApplyICEFillLightMod(rw::math::vpu::Vector4 &light_dir) const;

    void ApplyICERimLightMod(rw::math::vpu::Vector4 &light_dir) const;

    void ApplyICEShadowLightMod(rw::math::vpu::Vector3 &light_dir) const;

    void ApplyICELightIntensitiesMod(rw::math::vpu::Vector4 &intensity, rw::math::vpu::Vector4 &specIntensity, rw::math::vpu::Vector4 &shadowIntensity, rw::math::vpu::Vector4 &shadowSpecIntensity) const;

private:
    void SetDefaults();

    void ComputeTransform(rw::math::vpu::Matrix44 &transform, float u, float v) const;
};

} // namespace Sk8

#endif // PRESENTATION_LIGHTRIG_LIGHTRIGPRESENTATION_H
