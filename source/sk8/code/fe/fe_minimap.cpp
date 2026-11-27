// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::FrontEndMiniMap: the HUD mini map. Streams the map tile textures around the local skater, draws them
/// (rotated with the skater's heading), the mini map icons, the north and marker arrows, and zooms with speed.
/// HUD_Base (hud/hudbase.swf, which imports hud/hud_minimap) draws it through its MiniMapComponent custom control
/// (AptRenderingIntegration::CustomControlRender); HudManager::ShowMiniMap / RefreshMiniMap drive that screen.
///
/// This is the code of the 10/11/2007 zd link (sk8_na_zd.xex, the binary that goes with the data) and of the final
/// build (sk8_na_f: fe_lib.obj, FrontEndMiniMap at 0x82442178). The 10/10 decomp had moved it into the HUD2
/// component fe/hud2/components/MiniMap.cpp, which is kept, unbuilt, under #if 0 in fe_lib.cpp. Comment addresses
/// are zd 10/11 image addresses.

#include "fe_minimap.h"

#include "fe/fe_thumbnail.h"
#include "fe/hud/hudmanager.h"

#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "be/be_game.h"
#include "be/map/be_map.h"
#include "challenge/progressionmanager.h"
#include "entity/actor.h"
#include "fe/apt/aptintegration.h"
#include "fe/apt/aptloadingintegration.h"
#include "fe/fe.h"
#include "presentation/presentation.h"
#include "renderengine/texture.h"
#include "renderengine/vertexiterator.h"
#include "rw/audio/core/private/pbase.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/xbox2/scalar_operation_platform_inline.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/math/math.h"
#include "util/hashname.h"

static const float MINIMAP_QUAD_WIDTH = 128.0f;     ///< World units (and screen pixels at scale 1) one map tile covers.
static const float MINIMAP_QUAD_HEIGHT = 128.0f;

namespace Sk8 {
namespace FE {

/// Texture coordinates of the four corners of a map tile quad, in the corner order GrabVerts uses. The final map
/// has one Sk8::FE::STANDARD_UV in fe_lib.obj (0x831CCE50); fe_minimap.cpp comes before fe_indicator.cpp in the
/// unit, so the 10/11 definition is taken to be this one and fe_indicator.cpp uses it (the 10/10 decomp, whose
/// mini map was in namespace HUD, defined it in fe_indicator.cpp).
const rw::math::vpu::Vector2 STANDARD_UV[4] =
{
    rw::math::vpu::Vector2(0.0f, 0.0f),
    rw::math::vpu::Vector2(1.0f, 0.0f),
    rw::math::vpu::Vector2(1.0f, 1.0f),
    rw::math::vpu::Vector2(0.0f, 1.0f)
};

static const int MINIMAP_QUAD_WIDTH_INT = (int)MINIMAP_QUAD_WIDTH;
static const int MINIMAP_QUAD_HEIGHT_INT = (int)MINIMAP_QUAD_HEIGHT;

/// The front-end manager singleton (the HUD manager, the direction indicator).
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;
/// The Apt integration singleton (loads the mini map arena).
typedef SingletonHolder<Sk8::FE::AptIntegration, DynamicMemorySingletonTypeTraits<Sk8::FE::AptIntegration> > TheAptIntegration;
/// The game allocator singleton (resource allocator of the vertex descriptor).
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;
/// The simulation singleton (the local skater).
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;
/// The progression manager singleton (tutorial completion).
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;
/// The game asset manager singleton (tile and arrow textures).
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

namespace {

cVarBoolRef kFEMiniMapRenderTiles("FE_MiniMap", "kFEMiniMapRenderTiles", "-Enable Tiles", true, NULL);
cVarFloatRef kFEMiniMapScale("FE_MiniMap", "kFEMiniMapScale", "Map Scale", 1.0562f, 0.1f, 5.0f, NULL);
cVarFloatRef kFEMiniMapFeatherPixels("FE_MiniMap", "kFEMiniMapFeatherPixels", "Map Feather Pixels", 5.0f, 0.0f, 60.0f, NULL);
cVarFloatRef kFEMiniMapAlpha("FE_MiniMap", "kFEMiniMapAlpha", "Map Alpha", 1.0f, 0.0f, 1.0f, NULL);
cVarBoolRef kFEMiniMapDebug("FE_MiniMap", "kFEMiniMapDebug", "zDebug Info", false, NULL);
cVarBoolRef kFEMiniMapUseStreamingTiles("FE_MiniMap", "kFEMiniMapUseStreamingTiles", "zUse Streaming Tiles", true, NULL);

cVarFloatRef kMinimapSpeedThresh("FE_MiniMap", "kMinimapSpeedThresh", "Minimap speed threshold [m/s]", 1.0f, 0.0f, 20.0f, NULL);
cVarFloatRef kMinimapSmoothness("FE_MiniMap", "kMinimapSmoothness", "Minimap smoothness", 0.85f, 0.0f, 1.0f, NULL);

cVarFloatRef kFEMiniMapNorthRotation("FE_MiniMap", "kFEMiniMapNorthRotation", "North Local Rotation", 2.1627f, 0.0f, 3.157f, NULL);
cVarFloatRef kFEMiniMapNorthDistance("FE_MiniMap", "kFEMiniMapNorthDistance", "North Distance", 46.0f, 0.0f, 128.0f, NULL);
cVarFloatRef kFEMiniMapNorthArrowSize("FE_MiniMap", "kFEMiniMapNorthArrowSize", "North Arrow Size", 32.0f, 1.0f, 48.0f, NULL);

cVarFloatRef kFEMiniMapZoomSpeed("FE_MiniMap_Zoom", "kFEMiniMapZoomSpeed", "Map Zoom Speed", 0.8f, 0.001f, 10.0f, NULL);
cVarFloatRef kFEMiniMapZoom("FE_MiniMap_Zoom", "kFEMiniMapZoom", "Base Zoom", 1.0f, 0.1f, 5.0f, NULL);
cVarFloatRef kFEMiniMapSpeedZoomStart("FE_MiniMap_Zoom", "kFEMiniMapSpeedZoomStart", "Speed-Sensitive Zoom - Start Speed", 2.8f, 0.0f, 100.0f, NULL);
cVarFloatRef kFEMiniMapSpeedZoomEnd("FE_MiniMap_Zoom", "kFEMiniMapSpeedZoomEnd", "Speed-Sensitive Zoom - End Speed", 7.5f, 0.0f, 100.0f, NULL);
cVarFloatRef kFEMiniMapSpeedZoomExtraAmount("FE_MiniMap_Zoom", "kFEMiniMapSpeedZoomExtraAmount", "Speed-Sensitive Zoom - Extra Amount", 0.4f, 0.0f, 2.0f, NULL);

cVarBoolRef kFEMiniMapMarkerArrowDebugForceOn("FE_MiniMap_DestPointer", "kFEMiniMapMarkerArrowDebugForceOn", "Debug Force On", false, NULL);
cVarFloatRef kFEMiniMapMarkerArrowAlphaStart("FE_MiniMap_DestPointer", "kFEMiniMapMarkerArrowAlphaStart", "Fade Start", 50.0f, 2.0f, 600.0f, NULL);
cVarFloatRef kFEMiniMapMarkerArrowAlphaDisappear("FE_MiniMap_DestPointer", "kFEMiniMapMarkerArrowAlphaDisappear", "Fade End", 5.0f, 1.0f, 500.0f, NULL);
cVarFloatRef kFEMiniMapMarkerArrowSize("FE_MiniMap_DestPointer", "kFEMiniMapMarkerArrowSize", "Size", 16.0f, 2.0f, 32.0f, NULL);

cVarBoolRef kFEMiniMapDistrictEnableDebug("FE_MiniMap_District", "kFEMiniMapDistrictEnableDebug", "District - Debug", true, NULL);

// Inline (the final map marks them "f i").
// f 0x82442120
inline float GetMiniMapRenderWidth() { return kFEMiniMapScale * MINIMAP_QUAD_WIDTH; }
// f 0x82442130: binary quirk, kept: the height uses MINIMAP_QUAD_WIDTH too (both are 128).
inline float GetMiniMapRenderHeight() { return kFEMiniMapScale * MINIMAP_QUAD_WIDTH; }
// f 0x82442140
inline float GetMiniMapScale() { return kFEMiniMapScale; }
// f 0x82442150
inline xcore::tRGBA GetColorTreatment() { return xcore::tRGBA(1.0f, 1.0f, 1.0f, kFEMiniMapAlpha); }

}

// f 0x82442178
/**
  \brief Creates the mini map; the map resources are created by Initialize.
*/
FrontEndMiniMap::FrontEndMiniMap()
: mTextureID(), mIconManager(), mMiniMapDirection(0.0f, 0.0f, 0.0f), mVertexDescriptorRes(NULL), mInitialized(false)
{
}

// f 0x82442248
/**
  \brief Destroys the mini map.
*/
FrontEndMiniMap::~FrontEndMiniMap()
{
}

// f 0x82442250
/**
  \brief Creates the map resources: the minimap.rx2 arena, the "minimap" effect scope, the tile vertex
         descriptor and program state, and the tile name hash table.
*/
void FrontEndMiniMap::Initialize()
{
    char fileName[256];
    rw::core::stdc::Snprintf(fileName, sizeof(fileName), "data\\maps\\minimap" ASSMANEX_ARENA_EXT);
    xcore::ConvertSlashes(fileName, fileName);
    mTextureID = TheAptIntegration::Get().getAptLoadingInt()->LoadSyncArena(fileName);

    mCurrentMiniMapDistrict = Sk8::BE::eMapDistrict_Industry;
    mCurrentZoom = kFEMiniMapZoom;

    mMinimapScope = Sk8::Render::GfxMan->CreateScopeFromEffectName("minimap");

    // Tile vertices: a position (float4) and a texture coordinate (float2).
    renderengine::VertexDescriptor::Parameters vertexDescriptorParams;
    vertexDescriptorParams.SetElementStream(0, 0);
    vertexDescriptorParams.SetElementOffset(0, 0);
    vertexDescriptorParams.SetElementFormat(0, renderengine::VERTEXFORMAT_FLOAT4);
    vertexDescriptorParams.SetElementType(0, renderengine::VertexDescriptor::ELEMENTTYPE_XYZ);

    vertexDescriptorParams.SetElementStream(1, 0);
    vertexDescriptorParams.SetElementOffset(1, 16);
    vertexDescriptorParams.SetElementFormat(1, renderengine::VERTEXFORMAT_FLOAT2);
    vertexDescriptorParams.SetElementType(1, renderengine::VertexDescriptor::ELEMENTTYPE_TEX0);

    rw::ResourceDescriptor vertexDescriptorResDesc = renderengine::VertexDescriptor::GetResourceDescriptor(vertexDescriptorParams);
    mVertexDescriptorRes = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Allocate(vertexDescriptorResDesc, NULL);
    mVertexDescriptor = renderengine::VertexDescriptor::Initialize(mVertexDescriptorRes, vertexDescriptorParams);

    renderengine::ProgramBuffer *vertexProgramBuffer = mMinimapScope->GetEffectScope()->GetEffectResolver()->GetEffectHandle()->GetVertexShaderHandle().GetProgramBuffer();

    mVertexProgramState = StateShadow::GetStateFactoryInstance()->GetVertexProgramState(mVertexDescriptor, vertexProgramBuffer);

    GenerateAssetHashTable();

    mInitialized = true;
}

// The #line directives put the functions with asserts on their PDB lines, so the asserts pass the binary's
// __LINE__.

// f 0x82442420, zd 0x82B16788 (asserts on lines 158, 159)
/**
  \brief Fills mMapTileHash with the name hashes of the 128 x 128 map tiles around the origin.
*/
#line 148
void FrontEndMiniMap::GenerateAssetHashTable()
{
    const int ASSET_NAME_LENG = 20;
    char tile_name[ASSET_NAME_LENG];

    for (int y = -64; y < 64; ++y)
    {
        for (int x = -64; x < 64; ++x)
        {
            // Tile names are their world position in units, "<x>x<y>".
            XCORE_ASSERT(x+64>=0 && x+64<128);
            XCORE_ASSERT(y+64>=0 && y+64<128);
            rw::core::stdc::Snprintf(tile_name, ASSET_NAME_LENG, "%dx%d", x * MINIMAP_QUAD_WIDTH_INT, y * MINIMAP_QUAD_HEIGHT_INT);
            mMapTileHash[x + 64][y + 64] = GetHashValue32(tile_name);
        }
    }
}

// f 0x824424C0
/**
  \brief Releases the map resources Initialize created.
*/
void FrontEndMiniMap::Shutdown()
{
    if (mInitialized)
    {
        mInitialized = false;

        Sk8::Render::GfxMan->GetMaterialMan().Destroy(mMinimapScope);
        mMinimapScope = NULL;

        TheAptIntegration::Get().getAptLoadingInt()->UnloadArena(mTextureID);
        mVertexDescriptor->Release();
        TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Free(mVertexDescriptorRes);
    }
}

// f 0x82442588
/**
  \brief Updates the icons around the local skater.
  \param dT  Frame time.
*/
void FrontEndMiniMap::Update(unsigned int dT)
{
    if (!TheSimulation::IsValid())
        return;

    Sk8::SkaterManager &skate_man = TheSimulation::Get().GetSkaterManager();
    const Sk8::Actor *skater = skate_man.GetLocal();

    if (skater == NULL)
        return;

    rw::math::vpu::Vector3 skater_pos = skater->GetPosition();
    mIconManager.Update(dT, skater_pos.GetX(), skater_pos.GetZ());
}

// f 0x82442610
/**
  \brief Draws the mini map around the local skater: smooths the map direction towards the skater's
         direction of travel (or board direction when slow), updates the zoom, then draws the tiles, the
         marker and north arrows, the icons and the direction indicator.
  \param dT          Frame time.
  \param viewMatrix  The HUD view matrix; its translation is the mini map's centre on screen.
*/
void FrontEndMiniMap::Render(unsigned int dT, const rw::math::vpu::Matrix44 &viewMatrix)
{
    const Sk8::SkaterPresentation &skater_pres = Sk8::Presentation::Get()->GetSkaterPresentation();
    unsigned int local_player_index = skater_pres.GetLocalPlayerIndex();

    if (local_player_index == -1)
        return;

    const Sk8::AudioPresentation &audio_pres = Sk8::Presentation::Get()->GetAudioPresentation();
    const Sk8::AudioPresentation::SkaterData *plocalskater = audio_pres.GetLocalSkater();

    const float condition_speed = plocalskater->playerSpeed;
    if (condition_speed > kMinimapSpeedThresh)
    {
        // Moving: turn the map towards the horizontal velocity.
        rw::math::vpu::Vector3 condition_vel(plocalskater->skaterVel);
        condition_vel.SetY(0.0f);
        float levelSpeed = rw::math::vpu::Magnitude(condition_vel);

        if (levelSpeed > 0.001f)
        {
            condition_vel /= levelSpeed;
            rw::math::vpu::Vector3 newMapDir = kMinimapSmoothness * mMiniMapDirection + (1.0f - kMinimapSmoothness) * condition_vel;
            float newMapDirLen = rw::math::vpu::Magnitude(newMapDir);

            if (newMapDirLen > 0.001f)
            {
                newMapDir /= newMapDirLen;
                mMiniMapDirection = newMapDir;
            }
        }
    }
    else if (!plocalskater->isWipingOut)
    {
        // Slow: turn the map towards the board's direction.
        mMiniMapDirection = kMinimapSmoothness * mMiniMapDirection + (1.0f - kMinimapSmoothness) * plocalskater->boardLook;
    }

    cStateHandle<cRasterizerStateDefinition, renderengine::RasterizerState>::AutoSetAndRestore currRastState(States::RasterizerState_Solid);

    cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore currDepthState(States::ZTestDisable_ZWriteDisable);

    SetBaseZoom(kFEMiniMapZoom);

    UpdateZoom(dT, condition_speed);

    const rw::math::vpu::Vector3 skater_pos = skater_pres.GetHipsPos(local_player_index);
    rw::math::vpu::Vector2 minimap_center_point(viewMatrix.GetW().GetX(), viewMatrix.GetW().GetY());

    RenderMap(mMiniMapDirection, skater_pos.GetX(), skater_pos.GetZ(), minimap_center_point);
    RenderMarkerArrow(dT, mMiniMapDirection, skater_pos.GetX(), skater_pos.GetZ(), minimap_center_point);
    RenderNorthArrow(dT, mMiniMapDirection, skater_pos.GetX(), skater_pos.GetZ(), minimap_center_point);
    RenderIcons(dT, mMiniMapDirection, skater_pos.GetX(), skater_pos.GetZ(), minimap_center_point);
    Debug_MinimapViewPort(minimap_center_point);

    TheFrontEndManager::Instance().GetDirectionIndicator().Render(dT);
}

// f 0x82442A80
/**
  \brief Draws the map tiles around the skater with the "minimap" effect (feathered to a circle).
  \param heading         Direction the map is turned to (used when kFEMiniMapRotate is set).
  \param player_x        Skater's world x.
  \param player_z        Skater's world z.
  \param minimap_center  Centre of the mini map on screen.
*/
void FrontEndMiniMap::RenderMap(const rw::math::vpu::Vector3 &heading, float player_x, float player_z, const rw::math::vpu::Vector2 &minimap_center)
{
    if (!kFEMiniMapRenderTiles)
        return;

    int half_tile_dim = (int)rw::math::vpu::Floor(GetMapTileDim() / 2.0f);

    float rotation = 0.0f;

    if (kFEMiniMapRotate)
        rotation = Math::Angle::GetHeading(-heading);

    // The skater's position in tiles, the tile under the skater, and the skater's offset in it (in pixels).
    float skater_minimap_x = player_x / MINIMAP_QUAD_WIDTH;
    float skater_minimap_y = player_z / MINIMAP_QUAD_HEIGHT;

    int top_left_x = (int)rw::math::vpu::Floor(skater_minimap_x);
    int top_left_y = (int)rw::math::vpu::Floor(skater_minimap_y);

    float map_pos_skater_offset_x = (top_left_x - skater_minimap_x) * GetMiniMapRenderWidth() + MINIMAP_QUAD_WIDTH;
    float map_pos_skater_offset_y = (top_left_y - skater_minimap_y) * GetMiniMapRenderHeight() + MINIMAP_QUAD_HEIGHT;

    const float radius = GetMiniMapRenderWidth() / 2.0;

    rw::math::vpu::Vector4 params(minimap_center.GetX(), minimap_center.GetY(), radius, radius - kFEMiniMapFeatherPixels);
    xcore::tRGBA colour = GetColorTreatment();
    // The colour is passed as the Vector4 shader parameter it is laid out as.
    mMinimapScope->SetParamPointer<rw::math::vpu::Vector4>(gPixelParam, "colour", reinterpret_cast<const rw::math::vpu::Vector4 *>(&colour), 1);
    mMinimapScope->SetParamPointer<rw::math::vpu::Vector4>(gPixelParam, "params", &params, 1);

    for (int y = -half_tile_dim; y <= half_tile_dim; ++y)
    {
        for (int x = -half_tile_dim; x <= half_tile_dim; ++x)
        {
            tGameTextureAsset *asset = GetTileAsset(top_left_x + x, top_left_y + y);

            if (asset == NULL)
                continue;

            // The sampler parameter is given the texture pointer itself as its reference (as in lionrec).
            mMinimapScope->SetParamPointer<renderengine::Texture *>(gPixelParam, "textureSampler", reinterpret_cast<renderengine::Texture *const *>(asset->mTexture), 1);
            Sk8::Render::GfxMan->GetMaterialMan().Dispatch(mMinimapScope, cMaterialManager::DISPATCHFLAG_FORCEINSTANCE);

            rw::math::vpu::Vector4 verts[4];
            GrabVerts(verts, GetMiniMapRenderWidth() * (x - 1.0f), GetMiniMapRenderHeight() * (y - 1.0f), GetMiniMapRenderWidth(), GetMiniMapRenderHeight());
            PositionVertsOnScreen(verts, minimap_center.GetX(), minimap_center.GetY(), rotation, map_pos_skater_offset_x, map_pos_skater_offset_y, GetMiniMapZoom());

            StateShadow::SetVertexProgramState(mVertexProgramState);

            renderengine::Device::DirectDraw::Parameters directDrawParams;
            directDrawParams.SetPrimitiveType(renderengine::PRIMITIVETYPE_QUADS);

            renderengine::Device::DirectDraw::BatchIterator directDrawBatchIterator;
            renderengine::VertexIterator2<renderengine::VertexTypeFloat4, renderengine::VertexTypeFloat2> vertexIterator;

            renderengine::Device::BeginDirectDraw(directDrawParams, directDrawBatchIterator);

            if (directDrawBatchIterator.BeginBatch(4, vertexIterator))
            {
                vertexIterator.Write(verts[0], STANDARD_UV[0]);
                vertexIterator.Write(verts[1], STANDARD_UV[1]);
                vertexIterator.Write(verts[2], STANDARD_UV[2]);
                vertexIterator.Write(verts[3], STANDARD_UV[3]);

                directDrawBatchIterator.EndBatch(vertexIterator);
            }

            renderengine::Device::EndDirectDraw(directDrawBatchIterator);

            Debug_RenderMap_Outline(4, verts);
        }
    }
}

// f 0x82443110
/**
  \brief Draws the mini map icons.
  \param dT              Frame time.
  \param heading         Direction the map is turned to (used when kFEMiniMapRotate is set).
  \param player_x        Skater's world x.
  \param player_z        Skater's world z.
  \param minimap_center  Centre of the mini map on screen.
*/
void FrontEndMiniMap::RenderIcons(unsigned int dT, const rw::math::vpu::Vector3 &heading, float player_x, float player_z, const rw::math::vpu::Vector2 &minimap_center)
{
    float rotation = kFEMiniMapRotate ? Math::Angle::GetHeading(-heading).Radians() : 0.0f;

    mIconManager.Render(dT, player_x, player_z, rotation, minimap_center.GetX(), minimap_center.GetY(), GetMiniMapZoom(), GetMiniMapScale());
}

// f 0x824431C8
/**
  \brief Draws the north arrow on the mini map's rim, pointing at a point far to the north.
  \param dT              Frame time.
  \param map_dir         Direction the map is turned to (used when kFEMiniMapRotate is set).
  \param player_x        Skater's world x.
  \param player_z        Skater's world z.
  \param minimap_center  Centre of the mini map on screen.
*/
void FrontEndMiniMap::RenderNorthArrow(unsigned int dT, const rw::math::vpu::Vector3 &map_dir, float player_x, float player_z, const rw::math::vpu::Vector2 &minimap_center)
{
    rw::math::vpu::Vector3 marker(0.0f, 0.0f, -4500.0f);

    rw::math::vpu::Vector3 heading = rw::math::vpu::Vector3(marker.GetX(), 0.0f, marker.GetZ()) - rw::math::vpu::Vector3(player_x, 0.0f, player_z);

    float minimap_marker_distance = rw::math::vpu::Magnitude(heading) * GetMiniMapZoom();

    heading = Math::NormalizeXZ(heading);

    if (kFEMiniMapRotate)
    {
        // Turn the direction into the rotated map's frame.
        float rot = Math::Angle::GetHeading(-map_dir).Radians();
        float x = rw::math::vpu::Cos(rot) * heading.GetX() - rw::math::vpu::Sin(rot) * heading.GetZ();
        float z = rw::math::vpu::Sin(rot) * heading.GetX() + rw::math::vpu::Cos(rot) * heading.GetZ();

        heading.SetX(x);
        heading.SetZ(z);
    }

    float rotation = Math::Angle::GetHeading(rw::math::vpu::Vector3(heading.GetX(), heading.GetY(), -heading.GetZ())).Radians();

    assman::cAssetID asset_id("minimap\\minimap_icons\\mini_icon_north.Texture");
    tGameTextureAsset *asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(asset_id);

    if (asset == NULL)
        asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(assman::cAssetID("missingtexture.Texture"));

    if (asset != NULL)
    {
        rw::math::vpu::Vector4 verts[4];
        GrabVerts(verts, -(kFEMiniMapNorthArrowSize * 0.66f), -(kFEMiniMapNorthArrowSize * 0.66f), kFEMiniMapNorthArrowSize * 0.66f, kFEMiniMapNorthArrowSize * 0.66f);
        // Turn the arrow image about its own centre, then place it on the rim in the north direction.
        PositionVertsOnScreen(verts, 0.0f, 0.0f, kFEMiniMapNorthRotation, 0.0f, 0.0f, 1.0f);
        PositionVertsOnScreen(verts, minimap_center.GetX(), minimap_center.GetY(), rotation + rw::math::fpu::PI, kFEMiniMapNorthDistance, kFEMiniMapNorthDistance, 1.0f);

        Sk8::Render::SimpleDraw::Draw_QuadListTextured(4, verts, STANDARD_UV, asset->mTexture, GetMarkerArrowColorTreatment(minimap_marker_distance));
    }
}

// f 0x824435A8
/**
  \brief Draws the arrow at the mini map's centre pointing at the placed map marker (faded by distance).
  \param dT              Frame time.
  \param map_dir         Direction the map is turned to (used when kFEMiniMapRotate is set).
  \param player_x        Skater's world x.
  \param player_z        Skater's world z.
  \param minimap_center  Centre of the mini map on screen.
*/
void FrontEndMiniMap::RenderMarkerArrow(unsigned int dT, const rw::math::vpu::Vector3 &map_dir, float player_x, float player_z, const rw::math::vpu::Vector2 &minimap_center)
{
    if (!Sk8::BE::MapBackend::GetMarkerPlaced() && !kFEMiniMapMarkerArrowDebugForceOn)
        return;

    rw::math::vpu::Vector3 marker = Sk8::BE::MapBackend::GetMarkerWorldPosition();

    rw::math::vpu::Vector3 heading = rw::math::vpu::Vector3(marker.GetX(), 0.0f, marker.GetZ()) - rw::math::vpu::Vector3(player_x, 0.0f, player_z);

    float minimap_marker_distance = rw::math::vpu::Magnitude(heading) * GetMiniMapZoom();

    heading = Math::NormalizeXZ(heading);

    if (kFEMiniMapRotate)
    {
        // Turn the direction into the rotated map's frame.
        float rot = Math::Angle::GetHeading(-map_dir).Radians();
        float x = rw::math::vpu::Cos(rot) * heading.GetX() - rw::math::vpu::Sin(rot) * heading.GetZ();
        float z = rw::math::vpu::Sin(rot) * heading.GetX() + rw::math::vpu::Cos(rot) * heading.GetZ();

        heading.SetX(x);
        heading.SetZ(z);
    }

    float rotation = Math::Angle::GetHeading(rw::math::vpu::Vector3(heading.GetX(), heading.GetY(), -heading.GetZ())).Radians();

    assman::cAssetID asset_id("minimap\\minimap_icons\\mini_icon_waypoint.Texture");
    tGameTextureAsset *asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(asset_id);

    if (asset == NULL)
        asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(assman::cAssetID("missingtexture.Texture"));

    if (asset != NULL)
    {
        rw::math::vpu::Vector4 verts[4];
        GrabVerts(verts, -kFEMiniMapMarkerArrowSize / 2.0f, -kFEMiniMapMarkerArrowSize / 2.0f, kFEMiniMapMarkerArrowSize, kFEMiniMapMarkerArrowSize);
        PositionVertsOnScreen(verts, minimap_center.GetX(), minimap_center.GetY(), rotation, 0.0f, 0.0f, 1.0f);

        Sk8::Render::SimpleDraw::Draw_QuadListTextured(4, verts, STANDARD_UV, asset->mTexture, GetMarkerArrowColorTreatment(minimap_marker_distance));
    }
}

// f 0x82443958
/**
  \brief Colour of the marker and north arrows: opaque beyond kFEMiniMapMarkerArrowAlphaStart, fading out
         to kFEMiniMapMarkerArrowAlphaDisappear, scaled by kFEMiniMapAlpha.
  \param dist  Distance to the target on the mini map.
  \return      White with that alpha.
*/
xcore::tRGBA FrontEndMiniMap::GetMarkerArrowColorTreatment(float dist)
{
    float alpha = 1.0f;

    if (dist <= kFEMiniMapMarkerArrowAlphaDisappear)
        alpha = 0.0f;
    else if (dist <= kFEMiniMapMarkerArrowAlphaStart)
        alpha = 1.0f - (dist - kFEMiniMapMarkerArrowAlphaStart) / (kFEMiniMapMarkerArrowAlphaDisappear - kFEMiniMapMarkerArrowAlphaStart);

    alpha *= kFEMiniMapAlpha;

    return xcore::tRGBA(1.0f, 1.0f, 1.0f, alpha);
}

// f 0x824439C0
/**
  \brief Sets four vertices to the corners of a rectangle (z 0.5, w 1).
  \param verts   The four vertices.
  \param left    Left edge.
  \param top     Top edge.
  \param width   Width.
  \param heigh   Height (the PDB's spelling).
*/
void FrontEndMiniMap::GrabVerts(rw::math::vpu::Vector4 *verts, float left, float top, float width, float heigh)
{
    for (int i = 0; i < 4; ++i)
    {
        // Bits 1 and 0 of 12 >> i give the corner: (0,0), (1,0), (1,1), (0,1).
        int c = 12 >> i;
        float ix = (float)((c & 2) >> 1);
        float iy = (float)(c & 1);

        verts[i].SetX(left + width * ix);
        verts[i].SetY(top + heigh * iy);
        verts[i].SetZ(0.5f);
        verts[i].SetW(1.0f);
    }
}

// f 0x82443B88
/**
  \brief Offsets, scales and rotates four vertices and moves them to a screen position.
  \param verts         The four vertices.
  \param screen_x      Screen x to move them to.
  \param screen_y      Screen y to move them to.
  \param rot           Rotation in radians.
  \param rot_offset_x  x offset added before scaling and rotating.
  \param rot_offset_y  y offset added before scaling and rotating.
  \param zoom          Scale.
*/
void FrontEndMiniMap::PositionVertsOnScreen(rw::math::vpu::Vector4 *verts, float screen_x, float screen_y, float rot, float rot_offset_x, float rot_offset_y, float zoom)
{
    for (int i = 0; i < 4; ++i)
    {
        float x = rw::math::vpu::Cos(rot) * ((verts[i].GetX() + rot_offset_x) * zoom) - rw::math::vpu::Sin(rot) * ((verts[i].GetY() + rot_offset_y) * zoom) + screen_x;
        float y = rw::math::vpu::Sin(rot) * ((verts[i].GetX() + rot_offset_x) * zoom) + rw::math::vpu::Cos(rot) * ((verts[i].GetY() + rot_offset_y) * zoom) + screen_y;

        verts[i].SetX(x);
        verts[i].SetY(y);
    }
}

// f 0x82443E18
/**
  \brief The current zoom.
  \return The zoom.
*/
float FrontEndMiniMap::GetMiniMapZoom()
{
    return mCurrentZoom;
}

// f 0x82443E20
/**
  \brief Sets the zoom the speed-sensitive zoom starts from.
  \param zoom  The base zoom.
*/
void FrontEndMiniMap::SetBaseZoom(float zoom)
{
    mBaseZoom = zoom;
}

// f 0x82443E30
/**
  \brief The zoom for a skater speed: the base zoom less up to kFEMiniMapSpeedZoomExtraAmount, eased in
         between kFEMiniMapSpeedZoomStart and kFEMiniMapSpeedZoomEnd.
  \param base_zoom     Zoom at rest.
  \param player_speed  Skater speed.
  \return              The zoom, at least 0.01.
*/
float FEMINIMAP_GetZoomBasedOnPlayerSpeed(float base_zoom, float player_speed)
{
    float speed_mod = player_speed;

    if (speed_mod <= kFEMiniMapSpeedZoomStart)
        speed_mod = 0.0f;
    else if (speed_mod >= kFEMiniMapSpeedZoomEnd)
        speed_mod = 1.0f;
    else
        // Binary quirk, kept: the divisor is Start - End, so the fraction is negative; the ease below is even
        // in it, so the result is the intended one.
        speed_mod = (speed_mod - kFEMiniMapSpeedZoomStart) / (kFEMiniMapSpeedZoomStart - kFEMiniMapSpeedZoomEnd);

    // Ease in and out: (1 + sin(t * pi - pi / 2)) / 2 goes from 0 to 1 as t does.
    speed_mod = (1.0f + rw::math::vpu::Sin(speed_mod * rw::math::fpu::PI - rw::math::fpu::HALF_PI)) / 2.0f * kFEMiniMapSpeedZoomExtraAmount;

    float zoom = base_zoom - speed_mod;

    if (zoom < 0.01f)
        zoom = 0.01f;

    return zoom;
}

// f 0x82443F78
/**
  \brief Moves the zoom towards the speed-sensitive target zoom at kFEMiniMapZoomSpeed.
  \param dT     Frame time in milliseconds.
  \param speed  Skater speed.
*/
void FrontEndMiniMap::UpdateZoom(float dT, float speed)
{
    float zoom_target = FEMINIMAP_GetZoomBasedOnPlayerSpeed(mBaseZoom, speed);

    if (mCurrentZoom == zoom_target)
        return;

    float delta = (zoom_target - mCurrentZoom) * (kFEMiniMapZoomSpeed * (dT / 1000.0f));

    float zoom = mCurrentZoom + delta;

    if (rw::math::vpu::Abs(zoom - zoom_target) <= rw::math::vpu::Abs(delta))
        mCurrentZoom = zoom_target;
    else
        mCurrentZoom = zoom;
}

// f 0x82444008
/**
  \brief Prepares the mini map for a challenge: stores its type and resets the base zoom.
  \param challenge_type  The challenge type.
*/
void FrontEndMiniMap::SetupForChallenge(int challenge_type)
{
    mChallengeType = challenge_type;

    mBaseZoom = kFEMiniMapZoom;
}

// f 0x82444020, zd 0x82B16E48 (asserts on lines 587, 588)
/**
  \brief The name hash of a map tile.
  \param x  Tile column, -64 to 63.
  \param y  Tile row, -64 to 63.
  \return   The hash GenerateAssetHashTable stored.
*/
#line 585
unsigned int FrontEndMiniMap::GetTileAssetHash(int x, int y)
{
    XCORE_ASSERT(x+64>=0 && x+64<128);
    XCORE_ASSERT(y+64>=0 && y+64<128);
    return mMapTileHash[x + 64][y + 64];
}

// f 0x82444038
/**
  \brief Registers a streamed-in tile texture.
  \param asset_id  The tile texture.
  \param x         Tile world x.
  \param y         Tile world z.
*/
void FrontEndMiniMap::AddTileAsset(assman::cAssetID asset_id, int x, int y)
{
    // Binary quirk, kept: y is divided by MINIMAP_QUAD_WIDTH_INT too (both are 128).
    unsigned int tile_hash = GetTileAssetHash(x / MINIMAP_QUAD_WIDTH_INT, y / MINIMAP_QUAD_WIDTH_INT);

    TileAssetMap::iterator itr = mTileAssetMap.find(tile_hash);
    if (itr == mTileAssetMap.end())
        mTileAssetMap.insert(eastl::make_pair(tile_hash, asset_id));
}

// f 0x82444100
/**
  \brief Forgets a streamed-out tile texture.
  \param x  Tile world x.
  \param y  Tile world z.
*/
void FrontEndMiniMap::RemoveTileAsset(int x, int y)
{
    // Binary quirk, kept: y is divided by MINIMAP_QUAD_WIDTH_INT too (both are 128).
    unsigned int tile_hash = GetTileAssetHash(x / MINIMAP_QUAD_WIDTH_INT, y / MINIMAP_QUAD_WIDTH_INT);

    TileAssetMap::iterator itr = mTileAssetMap.find(tile_hash);
    if (itr != mTileAssetMap.end())
        mTileAssetMap.erase(itr);
}

// f 0x824441C8
/**
  \brief The texture of a map tile: the streamed tile registered by AddTileAsset, or (without streaming
         tiles) the Financial tile texture of that name.
  \param x  Tile column.
  \param y  Tile row.
  \return   The texture asset, NULL if there is none.
*/
tGameTextureAsset *FrontEndMiniMap::GetTileAsset(int x, int y)
{
    tGameTextureAsset *tile_asset = NULL;

    if (kFEMiniMapUseStreamingTiles)
    {
        unsigned int tile_hash = GetTileAssetHash(x, y);

        TileAssetMap::const_iterator itr = mTileAssetMap.find(tile_hash);
        if (itr != mTileAssetMap.end())
        {
            assman::cAssetID asset_id = itr->second;
            tile_asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(asset_id);
        }
    }
    else
    {
        const int ASSET_NAME_LENG = 100;
        char asset_name[ASSET_NAME_LENG];
        rw::core::stdc::Snprintf(asset_name, ASSET_NAME_LENG, "minimap\\Financial_%dx%d_%dx%d.Texture", x, y, x + MINIMAP_QUAD_WIDTH_INT, y - MINIMAP_QUAD_HEIGHT_INT);

        assman::cAssetID asset_id(asset_name);
        tile_asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(asset_id);
    }

    return tile_asset;
}

// f 0x82444278
/**
  \brief Debug: outlines a tile quad (kFEMiniMapDebug).
  \param count  Number of vertices.
  \param verts  The vertices.
*/
void FrontEndMiniMap::Debug_RenderMap_Outline(int count, const rw::math::vpu::Vector4 *verts)
{
    if (!kFEMiniMapDebug)
        return;

    Sk8::Render::SimpleDraw::Draw_LineStrip(count, verts, xcore::tRGBA::kOrange);
}

// f 0x824442D8
/**
  \brief Debug: outlines the mini map's view port (kFEMiniMapDebug).
  \param minimap_center  Centre of the mini map on screen.
*/
void FrontEndMiniMap::Debug_MinimapViewPort(const rw::math::vpu::Vector2 &minimap_center)
{
    if (!kFEMiniMapDebug)
        return;

    rw::math::vpu::Vector4 verts[4];
    GrabVerts(verts, -GetMiniMapRenderWidth() / 2.0f, -GetMiniMapRenderHeight() / 2.0f, GetMiniMapRenderWidth(), GetMiniMapRenderHeight());
    PositionVertsOnScreen(verts, minimap_center.GetX(), minimap_center.GetY(), 0.0f, 0.0f, 0.0f, 1.0f);

    Sk8::Render::SimpleDraw::Draw_LineStrip(4, verts, xcore::tRGBA::kGreen);
}

// f 0x824442E0
/**
  \brief Number of tiles across the mini map at the current zoom.
  \return The tile count, at least 2.
*/
int FrontEndMiniMap::GetMapTileDim()
{
    int dim = (int)rw::math::vpu::Ceil(2.0f / GetMiniMapZoom());
    return dim < 2 ? 2 : dim;
}

// f 0x82444368
/**
  \brief Sets the district the mini map shows.
  \param district  The district.
*/
void FrontEndMiniMap::SetMiniMapDistrict(Sk8::BE::eMapDistrict district)
{
    mCurrentMiniMapDistrict = district;
}

// f 0x82444370
/**
  \brief The district the mini map shows.
  \return The district.
*/
Sk8::BE::eMapDistrict FrontEndMiniMap::GetMiniMapDistrict()
{
    return mCurrentMiniMapDistrict;
}

// WorldPainter district keys (Attrib::StringToKey of the palette names), as in net/NetUtil.cpp. At namespace
// scope: as function-local consts they would be stored to the stack at /Od, which the binary does not do.
static const unsigned __int64 kDistrictFinancial = 0xAED1D446015163DAull;     // "district_financial"
static const unsigned __int64 kDistrictUrbanRes = 0x4909317811E08CC5ull;      // "district_urbanres"
static const unsigned __int64 kDistrictOldTown = 0x2F0EF20009AD80ADull;       // "district_oldtown"
static const unsigned __int64 kDistrictSuburbs = 0x74A358CA39273F27ull;       // "district_suburbs"
static const unsigned __int64 kDistrictXGames = 0xFD6A3E6BFCFEFA6Aull;        // "district_xgames"
static const unsigned __int64 kDistrictPlanB = 0x4923413B578BD562ull;         // "district_planb"

// f 0x82444378
/**
  \brief Sets the mini map district from a WorldPainter district key and has the HUD refresh the mini map.
  \param key  The district key (Attrib::StringToKey of the district palette name).
*/
void FrontEndMiniMap::UpdateMiniMapLook(unsigned __int64 key)
{
    switch (key)
    {
        case kDistrictSuburbs:
            SetMiniMapDistrict(Sk8::BE::eMapDistrict_Suburbs);
            break;

        case kDistrictOldTown:
        case kDistrictPlanB:
            SetMiniMapDistrict(Sk8::BE::eMapDistrict_OldTown);
            break;

        case kDistrictUrbanRes:
            SetMiniMapDistrict(Sk8::BE::eMapDistrict_UrbanResidential);
            break;

        case kDistrictFinancial:
        case kDistrictXGames:
            SetMiniMapDistrict(Sk8::BE::eMapDistrict_Financial);
            break;

        default:
            SetMiniMapDistrict(Sk8::BE::eMapDistrict_Outskirts);
            break;
    }

    TheFrontEndManager::Instance().GetHudManager().RefreshMiniMap();
}

// f 0x824444A0
/**
  \brief Sets the starting district and has the HUD refresh the mini map.
  \param district  The district.
*/
void FrontEndMiniMap::InitializeMiniMapDistrict(Sk8::BE::eMapDistrict district)
{
    SetMiniMapDistrict(district);
    TheFrontEndManager::Instance().GetHudManager().RefreshMiniMap();
}

} // namespace FE
} // namespace Sk8
