// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The world painter layer manager: registers the streamed world painter tiles, looks a layer's
/// data up by world position through the tile's quad tree, sends key change messages for the
/// local skater's position, and draws a layer's quad tree for debugging.

#include "layerman.h"

#include "worldpainterpalette.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/eventsys/messages/cmsgworldpainter_keychange.h"
#include "livingworld/util/geotests.h"
#include "pegasus/wpdictionarydata.h"
#include "pegasus/wplayerdata.h"
#include "render/debugdraw.h"
#include "render/debugobjects.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"

#include <math.h>

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerHolder;

/// Edge length of a world painter tile in metres.
static const float kfTileWidth = 128.0f;

namespace WorldPainter {

// The layers in eLayerID order: whether the layer sends key change messages, its palette and the
// GUID of its layer type (the layer type's index in the high word).
LayerHandle LayerMan::sLayerData[14] = {
    { false, Palette::kaTOC, 0x0000000003E387C2 },  // TestLayerType
    { false, Palette::kaTOC, 0x0000000103E387C2 },  // AnotherTestLayerType
    { false, Palette::kaTOC, 0x0000000203E387C2 },  // NPC_Census
    { false, Palette::kaTOC, 0x0000000303E387C2 },  // NPC_ClassProbabilities
    { false, Palette::kaTOC, 0x0000000403E387C2 },  // Vehicle_ClassProbabilities
    { true,  Palette::kaTOC, 0x0000000503E387C2 },  // Vehicle_Census
    { true,  Palette::kaTOC, 0x0000000D03E387C2 },  // Districts
    { true,  Palette::kaTOC, 0x0000000E03E387C2 },  // FE_LocationTriggers
    { true,  Palette::kaTOC, 0x0000000603E387C2 },  // SecurityGuardAreas
    { false, Palette::kaTOC, 0x0000000F03E387C2 },  // Audio_Ambience
    { false, Palette::kaTOC, 0x0000001003E387C2 },  // Audio_Emitters
    { false, Palette::kaTOC, 0x0000001103E387C2 },  // ChallengeZone_Races
    { false, Palette::kaTOC, 0x0000001203E387C2 },  // Audio_Reverb
    { false, Palette::kaTOC, 0x0000001303E387C2 }   // ColourCube
};

} // namespace WorldPainter

static cVarIntRef kWorldPainterDebuggerLayer("Asset_WorldPainter", "kWorldPainterDebuggerLayer", "Worldpainter layer to Analyze", 0, 0, 32, NULL);
static cVarFloatRef kWorldPainterDebuggerLayerY("Asset_WorldPainter", "kWorldPainterDebuggerLayerY", "Worldpainter Analyze Y", 14.0f, -600.0f, 600.0f, NULL);
static cVarBoolRef kWorldPainterDebuggerFlatShade("Asset_WorldPainter", "kWorldPainterDebuggerFlatShade", "Colorize Worldpainter dictionary", false, NULL);

namespace WorldPainter {

/**
  \brief Frees the tile's debug meshes.
*/
// 0x830A2E28
#line 52
TileHandle::~TileHandle()
{
    delete mGoraudMesh;
    delete mLineList;
}

/**
  \brief Whether a region key is one of the no-skate zones (a high alert or a no skate zone area).
  \param key  The region key (an attribute key of the region name).
*/
// 0x830A2EC8
#line 66
bool LayerMan::KeyIsNoSkateZoneKey(unsigned __int64 key)
{
    return key == Attrib::StringToKey("HighAlert_Area") || key == Attrib::StringToKey("NoSkateZone_Area");
}

/**
  \brief Sets whether a layer sends key change messages when the local skater's key changes.
*/
// 0x830A2F48
#line 76
void LayerMan::SetLayerActive(eLayerID layerId, bool bActive)
{
    XCORE_ASSERT(layerId < eNUMLAYERTYPES);
    sLayerData[layerId].bShouldFireEvents = bActive;
}

/**
  \brief Creates the manager with no tiles; the key caches have no hint node.
*/
// 0x830C5F00
#line 84
LayerMan::LayerMan()
    : mloadInProgressMutex(NULL, true)
{
    for (int layerId = 0; layerId < eNUMLAYERTYPES; ++layerId)
        mKeyCache[layerId].mpHintNode = NULL;
}

/**
  \brief Looks the local skater's position up in every layer that sends events and sends a key
         change message for each layer whose key differs from the cached one.
*/
// 0x830C28C0
#line 93
void LayerMan::Update()
{
    Sk8::Actor *pSkater = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(Sk8::TheSimulation::Get().GetSkaterManager().GetLocalIndex());
    if (pSkater != NULL)
    {
        const rw::math::vpu::Vector2 xzPos(pSkater->GetPosition().GetX(), pSkater->GetPosition().GetZ());

        for (unsigned int layerId = 0; layerId < eNUMLAYERTYPES; ++layerId)
        {
            if (sLayerData[layerId].bShouldFireEvents)
            {
                tKeyCache &keyCache = mKeyCache[layerId];
                const unsigned __int64 key = Sk8::TheSimulation::Get().GetWorldPainter().GetAttribData(static_cast<eLayerID>(layerId), xzPos, keyCache.mpHintNode);
                if (key != keyCache.mCachedKey)
                {
                    keyCache.mCachedKey = key;
                    cMsgWorldPainter_KeyChange msg(static_cast<eLayerID>(layerId), key);
                    mBroadCaster.SendMsg(msg);
                }
            }
        }

        mBroadCaster.Dispatch();
    }
}

/**
  \brief The name of the region of a layer at a world position.
  \return The region name, or NULL where the layer has no data.
*/
// 0x830C2B68
#line 122
const char *LayerMan::GetRegionName(eLayerID layerId, const rw::math::vpu::Vector2 &pos, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode)
{
    const Palette::TOC *pTOC = GetTOCEntry(layerId, pos, pHintNode);
    if (pTOC != NULL)
        return pTOC->m_szRegionName;
    return NULL;
}

/**
  \brief The palette entry of the region of a layer at a world position: the quad tree gives the
         dictionary entry, whose region ID is looked up in the layer's palette.
  \return The palette entry, or NULL where the layer has no data or the region is not in the palette.
*/
// 0x830BEC28
#line 136
const Palette::TOC *LayerMan::GetTOCEntry(eLayerID layerId, const rw::math::vpu::Vector2 &pos, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode)
{
    const TileHandle *pHandle = GetTileHandle(pos);
    if (pHandle == NULL)
        return NULL;

    const short id = GetDataID(pos, *pHandle, layerId, pHintNode);
    if (id == Node::eID_INVALID)
        return NULL;

#line 149
    XCORE_ASSERT(id < pHandle->pLayer[ layerId ]->m_pDictionary->m_NumTotalEntries);
    const Palette::TOC *pTOC = sLayerData[layerId].pTOC;
    const int regionId = *static_cast<const int *>(pHandle->pLayer[layerId]->m_pDictionary->m_pEntryTable[id].m_pEntry);
    for (unsigned int entry = 0; entry < Palette::kNumTOCEntries; ++entry)
    {
        if (Palette::RegionGuidToID(pTOC[entry].m_iRegionGuid) == regionId)
            return &pTOC[entry];
    }
    return NULL;
}

/**
  \brief The attribute key of the region of a layer at a world position (as GetTOCEntry, the key
         of the region's name).
  \return The key, or 0 where the layer has no data or the region is not in the palette.
*/
// 0x830BED98
#line 173
unsigned __int64 LayerMan::GetAttribData(eLayerID layerId, const rw::math::vpu::Vector2 &pos, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode)
{
    const TileHandle *pHandle = GetTileHandle(pos);
    if (pHandle == NULL)
        return 0;

    const short id = GetDataID(pos, *pHandle, layerId, pHintNode);
    if (id == Node::eID_INVALID)
        return 0;

#line 190
    XCORE_ASSERT(id < pHandle->pLayer[ layerId ]->m_pDictionary->m_NumTotalEntries);
    const Palette::TOC *pTOC = sLayerData[layerId].pTOC;
    const int regionId = *static_cast<const int *>(pHandle->pLayer[layerId]->m_pDictionary->m_pEntryTable[id].m_pEntry);
    for (unsigned int entry = 0; entry < Palette::kNumTOCEntries; ++entry)
    {
        if (Palette::RegionGuidToID(pTOC[entry].m_iRegionGuid) == regionId)
            return Attrib::StringToKey(pTOC[entry].m_szRegionName);
    }
    return 0;
}

/**
  \brief Takes an unloaded layer asset out of its tile; the tile is deleted once it has no layer left.
  \param assetID  The world painter layer asset.
*/
// 0x830C2BB8
#line 215
void LayerMan::UnRegisterStreamedTile(assman::cAssetID assetID)
{
    pegasus::tWorldPainterLayerData *pWPLayerData = GameAssetManagerHolder::Get().GetRegistryObject<pegasus::tWorldPainterLayerData>(assetID);
    if (pWPLayerData == NULL)
        return;

    // The quad tree's root square: its corner and its edge lengths.
    const rw::math::vpu::Vector2 halfWidth = pWPLayerData->m_pQuadTree->m_RootNodeHalfWidth;
    rw::math::vpu::Vector2 position = pWPLayerData->m_pQuadTree->m_RootNodeTestSubtractor - halfWidth;
    rw::math::vpu::Vector2 width = halfWidth * 2.0f;
    unsigned int id = GenTileId(position, width);

    tileMap_t::iterator it = mTileMap.find(id);
    if (it == mTileMap.end())
        return;
    TileHandle *pHandle = it->second;
    if (pHandle == NULL)
        return;

    const unsigned int layerId = GetLayerIDFromGUID(pWPLayerData->m_iLayerTypeGuid);
    if (layerId == static_cast<unsigned int>(-1))
        return;

#line 274
    XCORE_ASSERT(layerId < TileHandle::eMaxLayers);
    pHandle->pLayer[layerId] = NULL;

    for (unsigned int layer = 0; layer < TileHandle::eMaxLayers; ++layer)
    {
        if (pHandle->pLayer[layer] != NULL)
            return;
    }

    mTileMap.erase(id);
    delete pHandle;
}

/**
  \brief Adds a loaded layer asset to its tile, creating the tile on its first layer.
  \param assetID  The world painter layer asset.
*/
// 0x830C74E0
#line 300
void LayerMan::RegisterStreamedTile(assman::cAssetID assetID)
{
    pegasus::tWorldPainterLayerData *pWPLayerData = GameAssetManagerHolder::Get().GetRegistryObject<pegasus::tWorldPainterLayerData>(assetID);
    if (pWPLayerData == NULL)
        return;

    // The quad tree's root square: its corner and its edge lengths.
    const rw::math::vpu::Vector2 halfWidth = pWPLayerData->m_pQuadTree->m_RootNodeHalfWidth;
    rw::math::vpu::Vector2 position = pWPLayerData->m_pQuadTree->m_RootNodeTestSubtractor - halfWidth;
    rw::math::vpu::Vector2 width = halfWidth * 2.0f;
    unsigned int id = GenTileId(position, width);

    TileHandle *pHandle;
    tileMap_t::iterator it = mTileMap.find(id);
    if (it != mTileMap.end())
    {
        pHandle = it->second;
    }
    else
    {
        pHandle = new (kMemCategory_LivingWorld, "TileHandle", EA::Allocator::MEM_PERM) TileHandle;
        pHandle->offset = position;
        pHandle->pLayerMan = this;
        mTileMap[id] = pHandle;
    }

    const unsigned int layerId = GetLayerIDFromGUID(pWPLayerData->m_iLayerTypeGuid);
    if (layerId != static_cast<unsigned int>(-1))
    {
#line 381
        XCORE_ASSERT(layerId < TileHandle::eMaxLayers);
        pHandle->pLayer[layerId] = pWPLayerData;
    }
}

/**
  \brief The layer of a layer type GUID.
  \return The eLayerID, or -1 for a GUID no layer has.
*/
// 0x830A2FC8
#line 393
unsigned int LayerMan::GetLayerIDFromGUID(__int64 guid)
{
    for (unsigned int layerId = 0; layerId < eNUMLAYERTYPES; ++layerId)
    {
        if (sLayerData[layerId].layerGuid == guid)
            return layerId;
    }
    return static_cast<unsigned int>(-1);
}

/**
  \brief The ID of the tile at a position: the tile's corner in grid units, x scaled by 100000
         (plus one row, so the ID is never 0) plus z.
  \param pos2   The world position (x, z).
  \param width  The tile's edge lengths.
*/
// 0x830B3240
#line 410
unsigned int LayerMan::GenTileId(const rw::math::vpu::Vector2 &pos2, const rw::math::vpu::Vector2 &width) const
{
    XCORE_ASSERT(!Math::IsAnyNaN(pos2));
    const float gridX = static_cast<float>(pos2.GetX()) / static_cast<float>(width.GetX());
    const float gridZ = static_cast<float>(pos2.GetY()) / static_cast<float>(width.GetY());
    const float tileX = static_cast<float>(floor(gridX));
    const float tileZ = static_cast<float>(floor(gridZ));
    const float cornerX = width.GetX() * tileX;
    const float cornerZ = width.GetY() * tileZ;
    // float -> unsigned: the console's code is fctidz (truncate to 64 bits) and the low word, so a
    // negative or large value wraps; in C++ an out-of-range conversion is undefined. Same result,
    // defined: through a 64-bit integer.
    unsigned int uiOffsetx = static_cast<unsigned int>(static_cast<long long>((cornerX + 1.0f) * 100000.0f));
    unsigned int uiOffsetz = static_cast<unsigned int>(static_cast<long long>(cornerZ));
    return uiOffsetx + uiOffsetz;
}

/**
  \brief The raw data of a layer at a world position: the palette region GUID of the quad tree's
         dictionary ID.
  \return The data, or 0 where the layer has no data.
*/
// 0x830BEF10
#line 446
unsigned int LayerMan::GetData(eLayerID layerId, const rw::math::vpu::Vector2 &pos, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode)
{
    const TileHandle *pHandle = GetTileHandle(pos);
    if (pHandle == NULL)
        return 0;

    const short id = GetDataID(pos, *pHandle, layerId, pHintNode);
    const Palette::TOC *pTOC = sLayerData[layerId].pTOC;
    if (pTOC == NULL || id == Node::eID_INVALID)
        return 0;
    // Indexes the palette with the dictionary ID itself (GetTOCEntry looks the region up instead).
    return static_cast<unsigned int>(pTOC[id].m_iRegionGuid);
}

/**
  \brief The loaded tile that holds a world position.
  \return The tile, or NULL when no tile there is registered.
*/
// 0x830BB408
#line 469
const TileHandle *LayerMan::GetTileHandle(const rw::math::vpu::Vector2 &pos)
{
    static const rw::math::vpu::VecFloat tileWidth(kfTileWidth);
    static const rw::math::vpu::VecFloat tileWidthRecip(1.0f / kfTileWidth);

    unsigned int tileId = GenTileId(pos, rw::math::vpu::Vector2(tileWidth, tileWidth));
#line 480
    XCORE_ASSERT_MSG(tileId != 0, "TileId != 0 failed, TilePos: %f %f, TileWidth: %f", static_cast<float>(pos.GetX()), static_cast<float>(pos.GetY()), static_cast<float>(tileWidth));

    tileMap_t::iterator it = mTileMap.find(tileId);
    if (it != mTileMap.end())
        return it->second;
    return NULL;
}

/**
  \brief Adds a loaded tile to the tile list (under the load list lock).
*/
// 0x830C6D28
#line 564
void LayerMan::AddHandleToTileList(TileHandle *pHandle)
{
    mloadInProgressMutex.Lock();
    mTileList.push_back(pHandle);
    mloadInProgressMutex.Unlock();
}

/**
  \brief Adds a tile to the list of tiles being loaded.
*/
// 0x830C6808
#line 571
void LayerMan::AddTileHandleToLoadList(TileHandle *pHandle)
{
    mloadInProgressMutex.Lock();
    mloadInProgressList.push_back(pHandle);
    mloadInProgressMutex.Unlock();
}

/**
  \brief Takes a tile out of the list of tiles being loaded.
*/
// 0x830C2DD0
#line 580
void LayerMan::RemoveTileHandleFromLoadList(TileHandle *pHandle)
{
    mloadInProgressMutex.Lock();
    mloadInProgressList.remove(pHandle);
    mloadInProgressMutex.Unlock();
}

/**
  \brief Whether a tile at an offset is being loaded.
  \param offset  The tile's offset.
*/
// 0x830BB5B0
#line 589
bool LayerMan::TileHandleIsBeingLoaded(const rw::math::vpu::Vector2 &offset)
{
    bool bLoading = false;
    mloadInProgressMutex.Lock();
    for (loadInProgressList_t::iterator it = mloadInProgressList.begin(); it != mloadInProgressList.end(); ++it)
    {
        TileHandle *pHandle = *it;
        if (pHandle != NULL && offset == pHandle->offset)
        {
            bLoading = true;
            break;
        }
    }
    mloadInProgressMutex.Unlock();
    return bLoading;
}

/**
  \brief The tile's arena has loaded: stores each world painter layer of the arena in the tile's
         layer slot and moves the tile from the load list to the tile list (once per layer).
  \param assetID  The tile's arena asset.
*/
// 0x830C6DC8
#line 609
void TileHandle::OnComplete(assman::cAssetID assetID)
{
    cArena *arena = GameAssetManagerHolder::Get().GetRegistryObject<cArena>(assetID);

    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_WorldPainterLayer); it.Asset() != NULL; it.Next(kAssetType_WorldPainterLayer))
    {
        pegasus::tWorldPainterLayerData *pLayerData = static_cast<pegasus::tWorldPainterLayerData *>(it.Asset()->AssetDataPtr());
        for (unsigned int layerId = 0; layerId < eNUMLAYERTYPES; ++layerId)
        {
            if (LayerMan::sLayerData[layerId].layerGuid == pLayerData->m_iLayerTypeGuid)
            {
                pLayer[layerId] = pLayerData;
                break;
            }
        }

        pLayerMan->RemoveTileHandleFromLoadList(this);
        pLayerMan->AddHandleToTileList(this);
    }
}

/**
  \brief The dictionary ID of a tile's layer at a point.
  \return The ID, or eID_INVALID where the layer has no quad tree data.
*/
// 0x830B3418
#line 636
short LayerMan::GetDataID(const rw::math::vpu::Vector2 &point, const TileHandle &pHandle, eLayerID layerId, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode)
{
    const pegasus::tWorldPainterLayerData *pWPLayerData = pHandle.pLayer[layerId];
    if (pWPLayerData != NULL && pWPLayerData->m_pQuadTree != NULL && pWPLayerData->m_pQuadTree->m_uiNumNodes != 0)
        return DoQuadTreeLookup(point, pWPLayerData->m_pQuadTree, pHintNode);
    return Node::eID_INVALID;
}

/// The directions from a quad tree square's corner to its four children, in child order.
#line 655
rw::math::vpu::Vector2 quad[4] = {
    rw::math::vpu::Vector2(-1.0f, -1.0f),
    rw::math::vpu::Vector2(-1.0f, 1.0f),
    rw::math::vpu::Vector2(1.0f, -1.0f),
    rw::math::vpu::Vector2(1.0f, 1.0f)
};

#line 662
static rw::math::vpu::Vector2 half(0.5f, 0.5f);

/**
  \brief Draws the quad tree of the debugger's layer (kWorldPainterDebuggerLayer) for every tile:
         the leaf squares coloured by dictionary ID (with kWorldPainterDebuggerFlatShade), their
         outlines and the region names. The meshes are built the first time a layer is shown.
*/
// 0x830C2E30
#line 669
void LayerMan::PRESENTATIONSIDE_DEBUGRENDER()
{
    States::ZTestEnable_ZWriteEnable->DispatchNoSave();
    States::CSrcSrcAlpha_CDestInvSrcAlpha_Add->DispatchNoSave();
    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_GAMEVIEWPORT1);

    const int layerId = kWorldPainterDebuggerLayer;
    for (tileMap_t::iterator it = mTileMap.begin(); it != mTileMap.end(); ++it)
    {
        TileHandle *pHandle = it->second;
        if (pHandle == NULL || pHandle->pLayer[layerId] == NULL || pHandle->pLayer[layerId]->m_pQuadTree == NULL)
            continue;

        // Another layer was shown: its meshes are rebuilt for this one.
        if (pHandle->mGoraudMesh != NULL && pHandle->mDebugLayerId != layerId)
        {
            delete pHandle->mGoraudMesh;
            pHandle->mGoraudMesh = NULL;
            delete pHandle->mLineList;
            pHandle->mLineList = NULL;
        }

        // Only the text is drawn again once the meshes hold the squares.
        bool bTextOnly = true;
        if (pHandle->mGoraudMesh == NULL && pHandle->pLayer[layerId] != NULL && pHandle->pLayer[layerId]->m_pQuadTree != NULL)
        {
            pHandle->mDebugLayerId = static_cast<eLayerID>(layerId);
            bTextOnly = false;
            pHandle->mGoraudMesh = new Sk8::Render::Debug::GoraudMesh(0x1800, 0x800);
            pHandle->mLineList = new Sk8::Render::Debug::LineList(0x1800);
        }

        const rw::math::vpu::Vector2 sub2 = pHandle->pLayer[layerId]->m_pQuadTree->m_RootNodeTestSubtractor;
        const rw::math::vpu::Vector2 hw2 = pHandle->pLayer[layerId]->m_pQuadTree->m_RootNodeHalfWidth;
        PRESENTATION_DebugDrawQuadTree(sLayerData[layerId].pTOC, pHandle->pLayer[layerId]->m_pDictionary, bTextOnly,
                                       pHandle->mLineList, pHandle->mGoraudMesh, pHandle->pLayer[layerId]->m_pQuadTree->m_pRootNode,
                                       0, hw2, sub2, rw::math::vpu::VecFloat(static_cast<float>(kWorldPainterDebuggerLayerY)));

        if (kWorldPainterDebuggerFlatShade && pHandle->mGoraudMesh != NULL)
            pHandle->mGoraudMesh->Draw();
        if (pHandle->mLineList != NULL)
            pHandle->mLineList->Draw();
    }

    cStateHandle<cBlendStateDefinition, renderengine::BlendState>::Restore();
    cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::Restore();
}

/**
  \brief Draws a quad tree node: a leaf as a square at height yPos coloured by its dictionary ID
         (unless bTextOnly) with its outline, a line down from its centre and its region name; an
         inner node through its four children.
  \param pToc         The layer's palette.
  \param pDictionary  The layer's dictionary.
  \param bTextOnly    Only the region names (the meshes are already built).
  \param halfWidth    Half the node's edge lengths.
  \param centroid     The node's centre (x, z).
  \param yPos         The height to draw at.
*/
// 0x830B3478
#line 752
void PRESENTATION_DebugDrawQuadTree(const Palette::TOC *pToc, pegasus::tWorldPainterDictionaryData *pDictionary, bool bTextOnly, Sk8::Render::Debug::LineList *pLineList, Sk8::Render::Debug::GoraudMesh *pMesh, const pegasus::tWorldPainterQuadTreeData::tNode *pNodeList, short nodeId, const rw::math::vpu::Vector2 &halfWidth, const rw::math::vpu::Vector2 &centroid, const rw::math::vpu::VecFloat &yPos)
{
    const pegasus::tWorldPainterQuadTreeData::tNode &node = pNodeList[nodeId];
    if (node.m_Children[0] == Node::eID_INVALID)
    {
        const rw::math::vpu::Vector3 center(centroid.GetX(), yPos, centroid.GetY());
        if (!bTextOnly)
        {
            rw::math::vpu::Vector3 corner[4];
            corner[0] = rw::math::vpu::Vector3(centroid.GetX() - halfWidth.GetX(), yPos, centroid.GetY() - halfWidth.GetY());
            corner[1] = rw::math::vpu::Vector3(centroid.GetX() + halfWidth.GetX(), yPos, centroid.GetY() - halfWidth.GetY());
            corner[2] = rw::math::vpu::Vector3(centroid.GetX() + halfWidth.GetX(), yPos, centroid.GetY() + halfWidth.GetY());
            corner[3] = rw::math::vpu::Vector3(centroid.GetX() - halfWidth.GetX(), yPos, centroid.GetY() + halfWidth.GetY());

            // Half transparent white unless the dictionary ID has a colour.
            xcore::tRGBA color = xcore::tRGBA::kWhite;
            color.SetW(0.5f);
            switch (node.m_DictionaryLookup)
            {
            case Node::eID_INVALID:     // never matches the unsigned ID
                color = xcore::tRGBA::kTransparent;
                break;
            case 0:
            case 6:
            case 7:
                color = xcore::tRGBA::kBlue;
                break;
            case 1:
                color = xcore::tRGBA::kGreen;
                break;
            case 2:
                color = xcore::tRGBA::kYellow;
                break;
            case 3:
                color = xcore::tRGBA::kOrange;
                break;
            case 4:
                color = xcore::tRGBA::kPurple;
                break;
            case 5:
                color = xcore::tRGBA::kBlack;
                break;
            }

            const unsigned int vertex0 = pMesh->AddVertex(corner[0], color);
            const unsigned int vertex1 = pMesh->AddVertex(corner[1], color);
            const unsigned int vertex2 = pMesh->AddVertex(corner[2], color);
            const unsigned int vertex3 = pMesh->AddVertex(corner[3], color);
            pLineList->AddLine(corner[0], corner[1]);
            pLineList->AddLine(corner[1], corner[2]);
            pLineList->AddLine(corner[2], corner[3]);
            pLineList->AddLine(corner[3], corner[0]);
            pLineList->AddLine(center, center - rw::math::vpu::Vector3(0.0f, 6.0f, 0.0f));
            pMesh->AddTriangle(vertex0, vertex1, vertex2);
            pMesh->AddTriangle(vertex0, vertex2, vertex3);
        }

        Sk8::Render::Debug::Text3D text;
        const unsigned int id = node.m_DictionaryLookup;
        if (id != Node::eID_INVALID)     // always true for the unsigned ID
        {
#line 817
            XCORE_ASSERT(id < pDictionary->m_NumTotalEntries);
            const int regionId = *static_cast<const int *>(pDictionary->m_pEntryTable[id].m_pEntry);
            for (unsigned int entry = 0; entry < Palette::kNumTOCEntries; ++entry)
            {
                if (Palette::RegionGuidToID(pToc[entry].m_iRegionGuid) == regionId)
                {
                    // The region name is passed as the format string.
                    text.DrawText3D(center - rw::math::vpu::Vector3(0.0f, 6.0f, 0.0f), 400.0f, xcore::tRGBA::kRed, pToc[entry].m_szRegionName);
                    break;
                }
            }
        }
    }
    else
    {
        // The children's centres: a quarter of the square towards each corner.
        const rw::math::vpu::Vector2 newhalfWidth = halfWidth * half;
        rw::math::vpu::Vector2 centroids[4];
        centroids[0] = quad[0] * newhalfWidth + centroid;
        centroids[1] = quad[1] * newhalfWidth + centroid;
        centroids[2] = quad[2] * newhalfWidth + centroid;
        centroids[3] = quad[3] * newhalfWidth + centroid;

        PRESENTATION_DebugDrawQuadTree(pToc, pDictionary, bTextOnly, pLineList, pMesh, pNodeList, node.m_Children[0], newhalfWidth, centroids[0], yPos);
        PRESENTATION_DebugDrawQuadTree(pToc, pDictionary, bTextOnly, pLineList, pMesh, pNodeList, node.m_Children[1], newhalfWidth, centroids[1], yPos);
        PRESENTATION_DebugDrawQuadTree(pToc, pDictionary, bTextOnly, pLineList, pMesh, pNodeList, node.m_Children[2], newhalfWidth, centroids[2], yPos);
        PRESENTATION_DebugDrawQuadTree(pToc, pDictionary, bTextOnly, pLineList, pMesh, pNodeList, node.m_Children[3], newhalfWidth, centroids[3], yPos);
    }
}

/**
  \brief Finds the leaf of a quad tree that holds a point.
  \param point      The point (x, z).
  \param pData      The quad tree.
  \param pHintNode  Unused.
  \return           The leaf's dictionary ID, or eID_INVALID when the point is outside the tree.
*/
// 0x830A3010
#line 861
short DoQuadTreeLookup(const rw::math::vpu::Vector2 &point, const pegasus::tWorldPainterQuadTreeData *pData, pegasus::tWorldPainterQuadTreeData::tNode *pHintNode)
{
    const pegasus::tWorldPainterQuadTreeData::tNode *pNodeList = pData->m_pRootNode;
    short currentNode = 0;
    rw::math::vpu::Vector2 centroid = pData->m_RootNodeTestSubtractor;
    rw::math::vpu::Vector2 halfWidth = pData->m_RootNodeHalfWidth;

    // bFound is never set: the loop ends through its returns (the flag shapes the binary's loop).
    bool bFound = false;
    while (!bFound)
    {
        const pegasus::tWorldPainterQuadTreeData::tNode &node = pNodeList[currentNode];
        const bool bHasChildren = node.m_Children[0] != Node::eID_INVALID;
        if (!Sk8::geotest::InBounds(point, centroid, halfWidth))
            return Node::eID_INVALID;
        if (!bHasChildren)
            return node.m_DictionaryLookup;

        // Descends into the child square that holds the point.
        halfWidth = halfWidth * half;
        rw::math::vpu::Vector2 centroids[4];
        centroids[0] = centroid + quad[0] * halfWidth;
        centroids[1] = centroid + quad[1] * halfWidth;
        centroids[2] = centroid + quad[2] * halfWidth;
        centroids[3] = centroid + quad[3] * halfWidth;

        bool bTest[4];
        Sk8::geotest::InBounds4Way(point, centroids, halfWidth, bTest);
        if (!bTest[0] && !bTest[1] && !bTest[2] && !bTest[3])
            return Node::eID_INVALID;

        if (bTest[0])
        {
            centroid = centroids[0];
            currentNode = node.m_Children[0];
        }
        else if (bTest[1])
        {
            centroid = centroids[1];
            currentNode = node.m_Children[1];
        }
        else if (bTest[2])
        {
            centroid = centroids[2];
            currentNode = node.m_Children[2];
        }
        else if (bTest[3])
        {
            centroid = centroids[3];
            currentNode = node.m_Children[3];
        }
        else
        {
#line 961
            XCORE_ASSERT(0);
        }
    }
    // Not reached (bFound is never set; the loop ends through its returns). A return here keeps
    // -Werror=return-type quiet; the binary has no code after the loop.
    return Node::eID_INVALID;
}

} // namespace WorldPainter
