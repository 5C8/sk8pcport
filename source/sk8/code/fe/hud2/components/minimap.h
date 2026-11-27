// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MiniMap, the HUD component that draws the tiled district map, its icons and the marker and north arrows.

#ifndef FE_HUD2_COMPONENTS_MINIMAP_H
#define FE_HUD2_COMPONENTS_MINIMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/hud2/apthudcomponent.h"

class cInstanceScope;
namespace renderengine {

class VertexDescriptor;

} // namespace renderengine

struct tGameTextureAsset;

namespace Sk8 {
namespace HUD {
namespace {

cVarBoolRef kFEMiniMapRotate("FE_MiniMap", "kFEMiniMapRotate", "-Rotate Map", true, NULL);

}

/// The HUD mini map: streams the map tile textures of the current district, draws them around the
/// player (rotated with the heading when kFEMiniMapRotate is set) and the icons of its MiniMapIconManager.
class MiniMap : public AptHUDComponent
{
    typedef eastl::hash_map<unsigned int,assman::cAssetID,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> TileAssetMap;
    assman::cAssetID mTextureID;
    MiniMapIconManager mIconManager;
    float mCurrentZoom;
    int mCurrentLocationId;
    char *mCurrentLocationName;
    int mBoarderRingAsset;
    int mChallengeType;
    float mBaseZoom;
    eastl::hash_map<unsigned int,assman::cAssetID,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> mTileAssetMap;
    rw::math::vpu::Vector3 mMiniMapDirection;
    Sk8::BE::eMapDistrict mCurrentMiniMapDistrict;
    cInstanceScope *mMinimapScope;
    renderengine::VertexDescriptor *mVertexDescriptor;
    const renderengine::VertexProgramState *mVertexProgramState;
    rw::Resource mVertexDescriptorRes;
    bool mInitialized;
    bool mbRefreshMiniMap;
    unsigned int mMapTileHash[128][128];

public:
    MiniMap();

    virtual ~MiniMap();

    void Initialize();

    void Shutdown();

    virtual void Render(unsigned int dT, const rw::math::vpu::Matrix44 &viewMatrix);

    virtual void Update(unsigned int dT);

    void SetupForChallenge(int challenge_type);

    const FrontEndMiniMapIcons &GetMiniMapIcons() const;

    void AddTileAsset(assman::cAssetID asset_id, int x, int y);

    void RemoveTileAsset(int x, int y);

    void SetMiniMapDistrict(Sk8::BE::eMapDistrict district);

    Sk8::BE::eMapDistrict GetMiniMapDistrict();

    void UpdateMiniMapLook(unsigned __int64);

    void InitializeMiniMapDistrict(Sk8::BE::eMapDistrict district);

    virtual void Show(bool show);

    virtual void Refresh();

    virtual void Clear()
    {
    }

    virtual void Load();

    virtual void Unload();

    virtual bool IsPreloaded()
    {
        return true;
    }

private:
    void GenerateAssetHashTable();

    int GetMapTileDim();

    tGameTextureAsset *GetTileAsset(int x, int y);

    void GrabVerts(rw::math::vpu::Vector4 *verts, float left, float top, float width, float heigh);

    void PositionVertsOnScreen(rw::math::vpu::Vector4 *verts, float screen_x, float screen_y, float rot, float rot_offset_x, float rot_offset_y, float zoom);

    void RenderMap(const rw::math::vpu::Vector3 &heading, float player_x, float player_z, const rw::math::vpu::Vector2 &minimap_center);

    void RenderIcons(unsigned int dT, const rw::math::vpu::Vector3 &heading, float player_x, float player_z, const rw::math::vpu::Vector2 &minimap_center);

    void RenderMarkerArrow(unsigned int dT, const rw::math::vpu::Vector3 &map_dir, float player_x, float player_z, const rw::math::vpu::Vector2 &minimap_center);

    void RenderNorthArrow(unsigned int dT, const rw::math::vpu::Vector3 &map_dir, float player_x, float player_z, const rw::math::vpu::Vector2 &minimap_center);

    xcore::tRGBA GetMarkerArrowColorTreatment(float dist);

    void SetBaseZoom(float zoom);

    float GetMiniMapZoom();

    void UpdateZoom(float dT, float speed);

    void Debug_RenderMap_Outline(int count, const rw::math::vpu::Vector4 *verts);

    void Debug_MinimapViewPort(const rw::math::vpu::Vector2 &minimap_center);

    unsigned int GetTileAssetHash(int x, int y);
};

namespace {

float GetMiniMapRenderWidth();

float GetMiniMapRenderHeight();

float GetMiniMapScale();

xcore::tRGBA GetColorTreatment();

}

float FEMINIMAP_GetZoomBasedOnPlayerSpeed(float base_zoom, float player_speed);

} // namespace HUD
} // namespace Sk8

#endif // FE_HUD2_COMPONENTS_MINIMAP_H
