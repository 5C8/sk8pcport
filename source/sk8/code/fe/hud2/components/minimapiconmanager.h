// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Mini map icons: the icon record, the fixed icon list and the manager that hands icons from the sim to the renderer.

#ifndef FE_HUD2_COMPONENTS_MINIMAPICONMANAGER_H
#define FE_HUD2_COMPONENTS_MINIMAPICONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "eathread/eathread_mutex.h"
#include "rw/math/vpu/detail/vector2_type_inline.h"
#include "rw/math/vpu/vector2.h"
#include "xcore/impl/colour.h"

namespace Sk8 {
namespace HUD {

/// One icon on the mini map (type, map position, rotation, scale); mState -1 marks a free slot.
struct MiniMapIcon
{
    unsigned int mType;
    bool mPinchPoint;
    rw::math::vpu::Vector2 mPos;
    float mRot;
    float mScale;
    int mState;
    int mPath;

    MiniMapIcon(unsigned int type, bool pinchPoint, rw::math::vpu::Vector2 pos, float rot, int state, int path)
    : mType(type),
          mPinchPoint(pinchPoint),
          mPos(pos),
          mRot(rot),
          mScale(1.0),
          mState(state),
          mPath(path)
    {
    }

    MiniMapIcon()
    : mType(0),
          mPinchPoint(false),
          mPos(0.0, 0.0),
          mRot(0.0),
          mScale(1.0),
          mState(-1)
    {
    }

    bool IsValid() const
    {
        return mState != -1;
    }

    void Reset()
    {
        mState = -1;
    }

    assman::cAssetID GetAssetID() const;
};

/// A fixed list of 50 mini map icons.
class FrontEndMiniMapIcons
{
    MiniMapIcon mIcons[50];

public:
    FrontEndMiniMapIcons()
    {
        Clear();
    }

    const MiniMapIcon &GetMinimapIcon(int index) const;

    bool AddIcon(unsigned int type, const rw::math::vpu::Vector2 &pos, float rot, float scale, int state, int path, bool pinchPoint);

    void Clear();
};

/// Collects the mini map icons on the sim side and copies them, under a mutex, to the list the HUD renders.
class MiniMapIconManager
{
    static const int ONLINE_PLAYER_ICON_FILTER_INDEX = 31;
    unsigned int mVisibleIconTypes;
    unsigned int mVisibleIconZones;
    unsigned int mCurrentDestination;
    FrontEndMiniMapIcons mSimIcons;
    FrontEndMiniMapIcons mCopyIcons;
    FrontEndMiniMapIcons mRenderIcons;
    EA::Thread::Mutex mIconsMutex;

public:
    MiniMapIconManager();

    ~MiniMapIconManager();

    void Initialize();

    void Shutdown();

    void Update(unsigned int dT, float player_x, float player_z);

    void Render(unsigned int dT, float player_x, float player_z, float rotation, float screen_x, float screen_y, float zoom, float scale);

    const FrontEndMiniMapIcons &GetMiniMapIcons() const;

private:
    xcore::tRGBA GetIconColorTreatment(const MiniMapIcon &icon, float distance, float zoom);

    void RenderIconOnScreen(const MiniMapIcon &icon, float player_x, float player_z, int dim, float screen_x, float screen_y, float rot, float zoom, float scale);

    void WriteMiniMapIcons();

    void ReadMiniMapIcons();
};

/// The HUD components HUDFactory can create.
enum eHUDComponent
{
    eHUDComponent_Test = 0,
    eHUDComponent_MiniMap = 1,
    eHUDComponent_Timer = 2,
    eHUDComponent_Objective = 3,
    eHUDComponent_Count = 4,
};

/// Load state of a HUD component's Apt screen.
enum eHUDLoadState
{
    eHUDLoadState_NotLoaded = 0,
    eHUDLoadState_Loading = 1,
    eHUDLoadState_Loaded = 2,
    eHUDLoadState_Unloading = 3,
};

/// Colour of the HUD challenge timer.
enum eTimerColour
{
    eTimerColour_Red = 0,
    eTimerColour_White = 1,
};

/// What the HUD challenge timer shows: time or distance.
enum eTimerMode
{
    eTimerMode_Time = 0,
    eTimerMode_Distance = 1,
};

extern MiniMapIcon dummy_events[24];

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_COMPONENTS_MINIMAPICONMANAGER_H
