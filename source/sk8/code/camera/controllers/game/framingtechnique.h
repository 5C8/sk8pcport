// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Framing technique interface of the game camera and the relative framing technique.

#ifndef CAMERA_CONTROLLERS_GAME_FRAMINGTECHNIQUE_H
#define CAMERA_CONTROLLERS_GAME_FRAMINGTECHNIQUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/quaternion.h"
#include "camera/controllers/game/framecomposer.h"
namespace Sk8 {
namespace Camera {

class FrameComposer;
class ShotInstance;

/// A way of turning a shot's framing parameters into the camera rotation.
class IFramingTechnique
{
public:
    virtual rw::math::vpu::Quaternion Apply(const float, const ShotInstance &, const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, float, float, float) const = 0;

protected:
    friend class FrameComposer; // owns the techniques and deletes them (the destructor is protected)

    virtual ~IFramingTechnique()
    {
    }
};

/// Frames the reference point at the shot's FramingX/FramingY angles from the view centre.
class RelativeFramingTechnique : public IFramingTechnique
{
public:
    /// The skater body point the framing anchors to.
    enum AnchorID
    {
        CENTRE = 0,
        HEAD = 1,
        CHEST = 2,
        FEET = 3,
    };

private:
    rw::math::vpu::Vector2 mAnchorPos;
    RelativeFramingTechnique::AnchorID mAnchorID;

public:
    virtual rw::math::vpu::Quaternion Apply(const float dT, const ShotInstance &shot, const rw::math::vpu::Vector3 &referencePoint, const rw::math::vpu::Vector3 &cameraPos, float roll, float aspectRatio, float mirroring) const;

    void SetAnchorPos(const rw::math::vpu::Vector2 &);

    void SetAnchorID(RelativeFramingTechnique::AnchorID);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_FRAMINGTECHNIQUE_H
