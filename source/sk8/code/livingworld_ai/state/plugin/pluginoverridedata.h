// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::tPluginOverrideData: flags by which an AI state plugin overrides external steering.

#ifndef LIVINGWORLD_AI_STATE_PLUGIN_PLUGINOVERRIDEDATA_H
#define LIVINGWORLD_AI_STATE_PLUGIN_PLUGINOVERRIDEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace LivingWorld {

/// Pedestrian AI flags (tPedestrianStateStorage::mPluginOverrideData): the running state plugin overrides
/// the external collision and avoidance handling. Both start false and Reset clears them.
struct tPluginOverrideData
{
    bool OverrideExternalCollision;
    bool OverrideExternalAvoid;

    // 0x82B287E0
    tPluginOverrideData()
    : OverrideExternalCollision(false),
      OverrideExternalAvoid(false)
    {
    }

    // 0x82B225B0
    void Reset()
    {
        OverrideExternalCollision = false;
        OverrideExternalAvoid = false;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_AI_STATE_PLUGIN_PLUGINOVERRIDEDATA_H
