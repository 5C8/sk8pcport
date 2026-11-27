// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::HUD::HUDManager2: creates, loads, updates and shows the in-game HUD components.

#ifndef FE_HUD2_HUDMANAGER_H
#define FE_HUD2_HUDMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "components/minimapiconmanager.h"
#include "hudfactory.h"

namespace Sk8 {
namespace HUD {

class IHUDComponent;

/// Manager of the four HUD components (48 bytes: eHUDComponent test, mini map, timer and objective), which its HUDFactory
/// creates. Load and Unload only record an eHUDRequest; Update carries the requests out (Load and Unload of the component)
/// and updates the loaded, visible components. Show shows or hides them, ExitToFE unloads those that are not preloaded.
class HUDManager2
{
public:
    /// What Update has to do with a component.
    enum eHUDRequest
    {
        eHUDRequest_None = 0,
        eHUDRequest_Load = 1,
        eHUDRequest_Unload = 2,
    };

private:
    HUDFactory mHUDFactory;
    IHUDComponent *mHUDComponents[4];
    HUDManager2::eHUDRequest mHUDRequests[4];
    bool mVisible;
    bool mIsInitialized;
    int mHUDBaseID;

public:
    HUDManager2();

    virtual ~HUDManager2();

    void Init();

    void ExitToFE();

    void Shutdown();

    const IHUDComponent &GetHUD(eHUDComponent hudComponent) const;

    IHUDComponent &GetHUD(eHUDComponent hudComponent);

    void Load(eHUDComponent hudComponent);

    void Unload(eHUDComponent hudComponent);

    void Update(unsigned int dT);

    void Show(bool show);
};

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_HUDMANAGER_H
