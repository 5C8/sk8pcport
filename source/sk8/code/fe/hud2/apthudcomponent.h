// (c) Electronic Arts. All Rights Reserved.
/// \file
/// AptHUDComponent, the base of HUD components drawn by an Apt (Flash) screen.

#ifndef FE_HUD2_APTHUDCOMPONENT_H
#define FE_HUD2_APTHUDCOMPONENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ihudcomponent.h"
#include "fe/fe_screens.h"
#include "fe/fe_thumbnail.h"
#include "fe/hud2/components/minimapiconmanager.h"

namespace rw {
namespace math {
namespace vpu {

class Matrix44;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
namespace HUD {

/// A HUD component backed by an Apt screen: loads and unloads the screen and tracks its load state and visibility.
class AptHUDComponent : public IHUDComponent
{
protected:
    Sk8::FE::eSk8FEScreenState mFlashScreen;
    eHUDLoadState mLoadState;
    int mScreenId;
    bool mVisible;
    Sk8::FE::sScreenCallBack mScreenCallBack;

public:
    AptHUDComponent(Sk8::FE::eSk8FEScreenState flashScreen);

    virtual ~AptHUDComponent()
    {
    }

    virtual void Show(bool show) = 0;

    virtual void Refresh() = 0;

    virtual void Clear() = 0;

    virtual void Load();

    virtual void Unload();

    virtual bool IsPreloaded()
    {
        return false;
    }

    virtual void Update(unsigned int dT);

    virtual void Render(unsigned int dT, const rw::math::vpu::Matrix44 &viewMatrix)
    {
    }

    virtual bool IsVisible() const
    {
        return mVisible;
    }

    virtual eHUDLoadState GetLoadState() const
    {
        return mLoadState;
    }

private:
    static void OnScreenLoadedCallBack(int screenId, void *pObject);
};

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_APTHUDCOMPONENT_H
