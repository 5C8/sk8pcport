// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::HUD::IHUDComponent: interface of the front-end HUD components.

#ifndef FE_HUD2_IHUDCOMPONENT_H
#define FE_HUD2_IHUDCOMPONENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "components/minimapiconmanager.h"

namespace rw {
namespace math {
namespace vpu {

class Matrix44;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
namespace HUD {

/// Interface of a HUD component (mini map, timer, objective): show, refresh and clear it, load and
/// unload its assets, update and render it, and query its visibility and load state.
class IHUDComponent
{
public:
    virtual void Show(bool) = 0;

    virtual void Refresh() = 0;

    virtual void Clear() = 0;

    virtual void Load() = 0;

    virtual void Unload() = 0;

    virtual bool IsPreloaded() = 0;

    virtual void Update(unsigned int) = 0;

    virtual void Render(unsigned int, const rw::math::vpu::Matrix44 &) = 0;

    virtual bool IsVisible() const = 0;

    virtual eHUDLoadState GetLoadState() const = 0;

    // (default constructor: compiler-generated, as the PDB has it)
};

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_IHUDCOMPONENT_H
