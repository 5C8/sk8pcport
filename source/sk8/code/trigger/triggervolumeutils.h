// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::TriggerVolumeUtils: trigger volume tests and conversions (trigger id to float volume id, actor
/// bounding box and volume, collision of an actor box or volume with a trigger instance).

#ifndef TRIGGER_TRIGGERVOLUMEUTILS_H
#define TRIGGER_TRIGGERVOLUMEUTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/collision/aabbox.h"
#include "rw/collision/box.h"
#include "rw/math/vpu/matrix44affine.h"
#include "pegasus/raindata.h"

namespace Sk8 {

class Actor;

} // namespace Sk8

namespace rw {
namespace collision {

class Volume;

} // namespace collision
} // namespace rw

namespace Sk8 {
namespace TriggerVolumeUtils {

bool IsTriggerVolume(const pegasus::tTriggerInstance &triggerVolume, float volumeID);

bool IsTriggerVolume(const pegasus::tTriggerInstance &triggerVolume, unsigned __int64 volumeID);

const float ConvertTriggerIDtoVolumeID(const unsigned __int64 triggerID);

void GenerateActorBBox(const Sk8::Actor *actor, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox);

void GenerateActorBBox(const rw::math::vpu::Vector3 &location, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox);

void GenerateActorVolume(const Sk8::Actor *actor, rw::collision::Volume &volume, rw::math::vpu::Matrix44Affine &transform);

void GenerateBoxVolumeData(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox, rw::collision::BoxVolume &boxVoume, rw::math::vpu::Matrix44Affine &boxMatrix);

bool IsColldingWithTriggerVolume(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox, const pegasus::tTriggerInstance &instance, bool valueWithoutCModel, rw::collision::BoxVolume *cacheCollisionBox);

bool IsColldingWithTriggerVolume(const rw::collision::Volume &volume, const rw::math::vpu::Matrix44Affine &transform, const pegasus::tTriggerInstance &instance, bool valueWithoutCModel);

rw::math::vpu::Vector3 ComputeTriggerVolumeCenter(const pegasus::tTriggerInstance &instance);

} // namespace TriggerVolumeUtils
} // namespace Sk8

#endif // TRIGGER_TRIGGERVOLUMEUTILS_H
