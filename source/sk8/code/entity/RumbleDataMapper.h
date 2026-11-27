// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Input::RumbleDataMapper: the controller rumble settings for riding, braking and grinding surfaces.

#ifndef ENTITY_RUMBLEDATAMAPPER_H
#define ENTITY_RUMBLEDATAMAPPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/music/musictasks.h"   // the Sk8::Audio material and surface enums
#include "generated/attribsys/classes/aud_mapping.h"
#include "generated/attribsys/classes/rumble.h"
#include "sk8extern/input/rumbleinfo.h"
#include "pegasus/raindata.h"   // pegasus::tAudioSurfaceType, tPhysicsSurfaceType
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Input {

/// Maps the surface a skater rides, brakes or grinds on to a controller rumble setting (tRumbleInfo): holds the
/// rumble attributes of each situation and the audio surface mapping (sfx_map) that gives the rolling and grind
/// material of each audio material type.
class RumbleDataMapper
{
    Attrib::Gen::rumble grindTruckAtts;
    Attrib::Gen::rumble grindDeckAtts;
    Attrib::Gen::rumble brakeFootAtts;
    Attrib::Gen::rumble brakeDeckAtts;
    Attrib::Gen::rumble ridingAtts;
    Attrib::Gen::aud_mapping sfxMapping;

public:
    RumbleDataMapper();

    ~RumbleDataMapper();

    // 0x82A3A928
    const Attrib::Gen::rumble &GetGrindTruckAtts() const
    {
        return grindTruckAtts;
    }

    // 0x82A3A930
    const Attrib::Gen::rumble &GetGrindDeckAtts() const
    {
        return grindDeckAtts;
    }

    // 0x82A3A940
    const Attrib::Gen::rumble &GetBrakeFootAtts() const
    {
        return brakeFootAtts;
    }

    // 0x82A3A950
    const Attrib::Gen::rumble &GetBrakeDeckAtts() const
    {
        return brakeDeckAtts;
    }

    // 0x82A3A960
    const Attrib::Gen::rumble &GetRidingAtts() const
    {
        return ridingAtts;
    }

    tRumbleInfo GetAudioSurfaceRumble(const Attrib::Gen::rumble &rumbleAttributes, pegasus::tAudioSurfaceType surfaceType) const;

    tRumbleInfo GetPhysSurfaceRumble(const Attrib::Gen::rumble &rumbleAttributes, pegasus::tPhysicsSurfaceType surfaceType) const;

    tRumbleInfo GetGrindSurfaceRumble(const Attrib::Gen::rumble &rumbleAttributes, pegasus::tAudioSurfaceType surfaceType) const;

private:
    /**
      \brief Rolling surface of an audio material type, from the sfx_map entry of the material.
    */
    // 0x82A3A970
    Sk8::Audio::eSurfaceTypes GetRollingMaterial(Sk8::Audio::eAudioMaterialTypes material) const
    {
        using namespace Sk8::Audio;

        // The binary has the asserts of both material lookups on line 54 of the original header.
#line 54
        XCORE_ASSERT(material < eAudioMaterialType_Max);
        return sfxMapping.sfx_map(material).Type.vRollingMaterial;
    }
#line 89 // back to this file's own line numbers

    Sk8::Audio::eOLMaterial GetOllieAndLandMaterial(Sk8::Audio::eAudioMaterialTypes material) const;

    Sk8::Audio::ePSMaterial GetPowerSlideMaterial(Sk8::Audio::eAudioMaterialTypes material) const;

    /**
      \brief Grind material of an audio material type, from the sfx_map entry of the material.
    */
    // 0x82A3AA20
    Sk8::Audio::eGrindMaterial GetGrindMaterial(Sk8::Audio::eAudioMaterialTypes material) const
    {
        using namespace Sk8::Audio;

#line 54
        XCORE_ASSERT(material < eAudioMaterialType_Max);
        return sfxMapping.sfx_map(material).Type.vGrindMaterial;
    }
#line 107 // back to this file's own line numbers

    Sk8::Audio::eFootDragSurface GetStoppingMaterial(Sk8::Audio::eAudioMaterialTypes material) const;

    Sk8::Audio::eFootStepSurface GetFootStepMaterial(Sk8::Audio::eAudioMaterialTypes material) const;

    Sk8::Audio::eMaterialHardness GetMaterialHardness(Sk8::Audio::eAudioMaterialTypes material) const;

    Sk8::Audio::eSeamType GetSeamType(Sk8::Audio::eAudioMaterialTypes material) const;

    Sk8::Audio::eTransitionType GetTransitionType(Sk8::Audio::eAudioMaterialTypes material) const;
};

} // namespace Input
} // namespace Sk8

#endif // ENTITY_RUMBLEDATAMAPPER_H
