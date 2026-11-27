// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirectionIndicator: the on-screen arrow that points the player at a ped to follow (an AI
/// skater) or at a security guard who is warning or chasing them.

#ifndef FE_FE_INDICATOR_H
#define FE_FE_INDICATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"

class cMsgEnableDirectionIndicator;

namespace rw {
namespace math {
namespace vpu {

class Vector2;
class Vector4;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
namespace FE {

/// What the direction indicator points at (cMsgEnableDirectionIndicator carries it).
enum eDirectionIndicatorMode
{
    DIM_None = 0,                   ///< Hidden.
    DIM_AI = 1,                     ///< An AI ped the player is to follow.
    DIM_SecurityGuardWarn = 2,      ///< A security guard warning the player off.
    DIM_SecurityGuardChase = 3,     ///< A security guard chasing the player.
};

/**
  \brief Draws an arrow towards the indicated ped: over the ped while it is on screen, at the
         screen edge (inside the title-safe area) pointing towards it while it is off screen.

  Following an AI ped takes priority: guard messages are ignored while one is followed.
*/
class DirectionIndicator
{
    static float TEXTURE_WIDTH;             ///< Size of the arrow textures.
    static float TEXTURE_HEIGHT;

    eDirectionIndicatorMode mMode;
    unsigned int            mPedId;         ///< The ped pointed at.
    int                     mTick;
    assman::cAssetID        mArrowAsset;        ///< Arrow for following ("mini_icon_followarrow").
    assman::cAssetID        mChaseArrowAsset;   ///< Arrow for guards ("mini_icon_chaserarrow").
    float                   mTitleSafeFactor;   ///< Fraction of the screen the arrow stays within (0.85).

public:
    DirectionIndicator();

    ~DirectionIndicator();

    /// Draws the arrow for the current mode (nothing in DIM_None).
    void Render(unsigned int dT);

    /// Switches the mode and ped as cMsgEnableDirectionIndicator asks (see the class note).
    void ReceiveMessage(const cMsgEnableDirectionIndicator &msg);

    eDirectionIndicatorMode GetMode() const;

private:
    void SwitchMode(eDirectionIndicatorMode mode, unsigned int pedId);

    /// Draws the arrow at the screen edge, rotated by angle towards the ped.
    void RenderOffScreenArrow(const float angle, float distance);

    /// Draws the arrow at screen position (x, y), over the ped.
    void RenderOnScreenArrow(float x, float y, float distance);

    void RotatePoint(rw::math::vpu::Vector4 &point, float angle);

    /// The arrow's opacity at distance from the ped.
    float GetAlpha(float distance) const;

    bool IsInTitleSafe(float screenX, float screenY) const;
};

/// Texture coordinates of a whole texture, for the four corners of a quad.
extern const rw::math::vpu::Vector2 STANDARD_UV[4];

} // namespace FE
} // namespace Sk8

#endif // FE_FE_INDICATOR_H
