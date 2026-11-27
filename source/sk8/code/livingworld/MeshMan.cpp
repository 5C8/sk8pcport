// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MeshMan: owns the living world navigation mesh store, path solver and nav rig validator, and draws the nav mesh
/// debug views (cell scores, cell outlines, paths, the edges of the tile under the camera).
#include "meshman.h"

#include "camera/cameramanager.h"
#include "debug/debugoverlay.h"
#include "interfaces/icamera.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "livingworld_ai/pathogen/navrigvalidator.h"
#include "livingworld_ai/pathogen/solver.h"
#include "receffects/statedefinitions.h"
#include "receffects/stateman.h"
#include "render/debugobjects.h"
#include "render/graphicsman.h"
#include "render/postprocessor.h"
#include "render/renderman.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

namespace Sk8 {
namespace LivingWorld {

const float MeshMan::mDebugHeight = 5.0f;

#line 27
static cVarBoolRef kNavMeshAnalyzer("Asset_NavMesh", "kNavMeshAnalyzer", "ZZ NavMesh Memory Opt Analyzer", false, NULL);

static cVarBoolRef kShowNavMeshScoreLines("Asset_NavMesh", "kShowNavMeshScoreLines", "Show NavMesh Score Lines", false, NULL);
static cVarBoolRef kDebugAStarInstance("AI_Pathogen_AStar", "kDebugAStarInstance", "DebugAStarInstance", false, NULL);
static cVarBoolRef kNavTileEdgeAnalyzer("Asset_NavMesh", "kNavTileEdgeAnalyzer", "ZZ NavTileEdgeAnalyzer", false, NULL);

static cVarIntRef kDebugAStarInstanceDepth("AI_Pathogen_AStar", "kDebugAStarInstanceDepth", "DebugAStarInstance", 128, 0, 512, NULL);

/// Most score/outline lines one debug line list holds (score lines: 2 vertices per cell, outlines: 6).
static const unsigned int kMaxDebugLineListVertices = 3072;

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

/**
  \brief Creates the mesh store (also the solvers' shared store) and the nav rig validator.
*/
// 0x82ACABF0
#line 47
MeshMan::MeshMan()
{
    mMeshStore = new (kMemCategory_LivingWorld, "NavMeshStore", EA::Allocator::MEM_PERM) Pathogen::MeshStore();
    Pathogen::Solver::RegisterMeshStore(*mMeshStore);
    // Allocated under the mesh store's name (shipped).
    mNavRigValidator = new (kMemCategory_LivingWorld, "NavMeshStore", EA::Allocator::MEM_PERM) Pathogen::NavRigValidator();
}

/**
  \brief Deletes the mesh store and path solver (the nav rig validator is never deleted: shipped).
*/
// 0x82ACACE0
#line 56
MeshMan::~MeshMan()
{
    delete mMeshStore;
    delete mPathSolver;

    mMeshStore = NULL;
    mPathSolver = NULL;
}

/**
  \brief Does nothing.
  \param offset  Unused.
  \param width   Unused.
*/
// 0x82ACAD80
#line 66
void MeshMan::PreInit(rw::math::vpu::Vector2 offset, rw::math::vpu::Vector2 width)
{
}

/**
  \brief Frees the nav rig test batch and deletes the path solver.
*/
// 0x82ACAD88
#line 72
void MeshMan::DeInit()
{
    mNavRigValidator->DeInitializeBatch();
    delete mPathSolver;
    mPathSolver = NULL;
}

/**
  \brief Sets up the nav rig's ray transforms and creates the path solver.
*/
// 0x82ACADF8
#line 81
void MeshMan::Init()
{
    Pathogen::NavRig::InitializeRig();
    mPathSolver = new (kMemCategory_LivingWorld, "PathSolver", EA::Allocator::MEM_PERM) Pathogen::Solver();
}

/**
  \brief Starts a frame of nav rig test batches.
*/
// 0x82ACAE90
#line 93
void MeshMan::FrameBegin()
{
    mNavRigValidator->ResetNumBatches();
}

/**
  \brief Does nothing.
*/
// 0x82ACAEA0
#line 98
void MeshMan::FrameEnd()
{
}

/**
  \brief Runs the debug analyzers the console variables enable.
*/
// 0x82AF9070
#line 104
void MeshMan::Update()
{
    PROFILE_FUNCTION();

    if (kNavMeshAnalyzer)
    {
        mMeshStore->MeshMemoryAnalyzer();
    }

    if (kNavTileEdgeAnalyzer)
    {
        NavTileEdgeAnalyzer();
    }
#line 283
}

/**
  \brief Draws the loaded nav mesh tiles: each tile's cell outlines (blue) and, with kShowNavMeshScoreLines, a red
         line up from each cell's centroid as long as its cost (1000 for a cost of 1). The line lists are built the
         first time a tile is drawn and kept in its handle.
*/
// 0x82AF9130
#line 288
void MeshMan::PRESENTATIONSIDE_DEBUGRENDER()
{
    AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
    AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);
    if (mMeshStore != NULL)
    {
        mMeshStore->mTileMapMutex.Lock();
        for (Pathogen::MeshStore::tilemap_t::iterator it = mMeshStore->mTileMap.begin(); it != mMeshStore->mTileMap.end(); ++it)
        {
            Pathogen::NavTileHandle *tile = it->second;
            if (tile != NULL)
            {
                if (tile->mNumScoreLineLists == 0)
                {
                    const pegasus::tNavMeshData *mesh = tile->pMesh;
                    if (mesh != NULL)
                    {
                        // Score lines: one line (2 vertices) per cell.
                        const int numCells = mesh->GetNumCells();
                        const int numLineLists = numCells * 2 / kMaxDebugLineListVertices;
                        const int numVertices = numCells * 2 / numLineLists;
                        const int numCellsPerList = numCells / numLineLists;
                        tile->mpScoreLineLists = new Render::Debug::LineList *[numLineLists];
                        tile->mNumScoreLineLists = numLineLists;

                        int cellIndex = 0;
                        for (int i = 0; i < numLineLists; ++i)
                        {
                            tile->mpScoreLineLists[i] = new Render::Debug::LineList(numVertices);
                            tile->mpScoreLineLists[i]->SetWireColor(xcore::tRGBA::kRed);
                            for (int j = 0; j < numCellsPerList && cellIndex < numCells; ++j, ++cellIndex)
                            {
                                const rw::math::vpu::Vector3 p0(mesh->GetCell(cellIndex).GetCentroid(mesh));
                                float cost = mesh->GetCell(cellIndex).GetData(mesh).m_fCost;
                                if (cost == 1.0f)
                                {
                                    cost = 1000.0f;
                                }
                                const rw::math::vpu::Vector3 e0 = p0 + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f) * cost;
                                tile->mpScoreLineLists[i]->AddLine(p0, e0);
                            }
                        }
                    }
                }

                if (tile->mNumLineLists == 0)
                {
                    const pegasus::tNavMeshData *mesh = tile->pMesh;
                    if (mesh != NULL)
                    {
                        // Cell outlines: three lines (6 vertices) per cell.
                        const int numCells = mesh->GetNumCells();
                        const int numLineLists = numCells * 6 / kMaxDebugLineListVertices;
                        const int numVertices = numCells * 6 / numLineLists;
                        const int numCellsPerList = numCells / numLineLists;
                        tile->mpLineLists = new Render::Debug::LineList *[numLineLists];
                        tile->mNumLineLists = numLineLists;

                        int cellIndex = 0;
                        for (int i = 0; i < numLineLists; ++i)
                        {
                            tile->mpLineLists[i] = new Render::Debug::LineList(numVertices);
                            tile->mpLineLists[i]->SetWireColor(xcore::tRGBA::kBlue);
                            for (int j = 0; j < numCellsPerList && cellIndex < numCells; ++j, ++cellIndex)
                            {
                                const rw::math::vpu::Vector3 p0(mesh->GetCell(cellIndex).GetPoint(mesh, 0));
                                const rw::math::vpu::Vector3 p1(mesh->GetCell(cellIndex).GetPoint(mesh, 1));
                                const rw::math::vpu::Vector3 p2(mesh->GetCell(cellIndex).GetPoint(mesh, 2));
                                tile->mpLineLists[i]->AddLine(p0, p1);
                                tile->mpLineLists[i]->AddLine(p1, p2);
                                tile->mpLineLists[i]->AddLine(p2, p0);
                            }
                        }
                    }
                }

                for (unsigned int i = 0; i < tile->mNumLineLists; ++i)
                {
                    tile->mpLineLists[i]->Draw();
                }

                if (kShowNavMeshScoreLines)
                {
                    for (unsigned int i = 0; i < tile->mNumScoreLineLists; ++i)
                    {
                        tile->mpScoreLineLists[i]->Draw();
                    }
                }
            }
        }

        mMeshStore->mTileMapMutex.Unlock();
    }
#line 453
}

/**
  \brief Draws a path at height yOffset: lines between the centroids of its cells (orange), its edges (purple) and
         spheres at the centroids of its start (green) and end (red) cells. Nothing unless both are valid.
  \param navClient  The path.
  \param overlay    The debug overlay to draw with.
  \param yOffset    The height to draw at.
*/
// 0x82AD73F8
#line 459
void MeshMan::DEBUGDRAW_PATH(Pathogen::tNavPath &navClient, Sk8::Debug::DebugOverlay &overlay, float yOffset)
{
    if (navClient.pStart.IsValid() && navClient.pEnd.IsValid())
    {
        rw::math::vpu::Vector3 centroidStart = navClient.pStart.GetCentroid();
        rw::math::vpu::Vector3 centroidEnd = navClient.pEnd.GetCentroid();
        centroidStart.SetY(yOffset);
        centroidEnd.SetY(yOffset);

        Pathogen::tMeshCell cell = navClient.pStart;
        for (unsigned int i = 0; i < navClient.numCells; ++i)
        {
            const Pathogen::tMeshCell nextCell = navClient.mCellList[i];
            if (cell.IsValid() && nextCell.IsValid())
            {
                rw::math::vpu::Vector3 centroid0 = cell.GetCentroid();
                rw::math::vpu::Vector3 centroid1 = nextCell.GetCentroid();
                centroid0.SetY(yOffset);
                centroid1.SetY(yOffset);
                overlay.DrawLine3D(centroid0, centroid1, 1, xcore::tRGBA::kOrange, 20);
            }
            cell = nextCell;
        }

        for (unsigned int i = 0; i < navClient.numEdges; ++i)
        {
            const Pathogen::tMeshEdge edge = navClient.mEdgeList[i];
            rw::math::vpu::Vector3 point0 = edge.GetPoint(0);
            rw::math::vpu::Vector3 point1 = edge.GetPoint(1);
            point0.SetY(yOffset);
            point1.SetY(yOffset);
            overlay.DrawLine3D(point0, point1, 1, xcore::tRGBA::kPurple, 20);
        }

        overlay.DrawSphere(centroidStart, 0.03f, xcore::tRGBA::kGreen, xcore::tRGBA::kGreen, 6);
        overlay.DrawSphere(centroidEnd, 0.03f, xcore::tRGBA::kRed, xcore::tRGBA::kRed, 6);
    }
}

/**
  \brief Debug (kNavTileEdgeAnalyzer): for every cell of the nav mesh tile under the game camera, outlines each far
         neighbour across its edges, coloured by which edge of the tile it lies across (top red, bottom orange,
         right purple, left green), and the cell's own edges 0, 1 and 2 in white, black and gray.
*/
// 0x82AE3CC0
#line 509
void MeshMan::NavTileEdgeAnalyzer()
{
    if (kNavTileEdgeAnalyzer)
    {
        Camera::ICamera *camera = TheSimulation::Get().GetCameraManager().GetCamera(Camera::CameraManager::eCameraID_Game);
        if (camera != NULL)
        {
            const Pathogen::tMeshCell meshcell = mMeshStore->GetMeshCell(camera->GetPosition());
            if (meshcell.IsValid())
            {
                const pegasus::tNavMeshData *mesh = meshcell.pMeshHandle->pMesh;
                for (unsigned int cellIndex = 0; cellIndex < mesh->GetNumCells(); ++cellIndex)
                {
                    const Pathogen::tMeshCell cell(&mesh->GetCell(cellIndex), meshcell.pMeshHandle);
#line 529
                    XCORE_ASSERT(cell.IsValid());
                    for (unsigned int edgeId = 0; edgeId < 3; ++edgeId)
                    {
                        Pathogen::MeshStore::eCellDesc desc;
                        const Pathogen::tMeshCell neighborCell = mMeshStore->GetFarNeighbor(cell, edgeId, desc);
                        if (neighborCell.IsValid())
                        {
                            xcore::tRGBA colour = xcore::tRGBA::kGreen;
                            switch (desc)
                            {
                                case Pathogen::MeshStore::eBottom:
                                    colour = xcore::tRGBA::kOrange;
                                    break;

                                case Pathogen::MeshStore::eRight:
                                    colour = xcore::tRGBA::kPurple;
                                    break;

                                case Pathogen::MeshStore::eTop:
                                    colour = xcore::tRGBA::kRed;
                                    break;
                            }

                            Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                            debugOverlay.DrawLine3D(neighborCell.GetPoint(0), neighborCell.GetPoint(1), 1, colour, 1);
                            debugOverlay.DrawLine3D(neighborCell.GetPoint(1), neighborCell.GetPoint(2), 1, colour, 1);
                            debugOverlay.DrawLine3D(neighborCell.GetPoint(2), neighborCell.GetPoint(0), 1, colour, 1);

                            debugOverlay.DrawLine3D(cell.GetEdge(0).GetPoint(0), cell.GetEdge(0).GetPoint(1), 1, xcore::tRGBA::kWhite, 1);
                            debugOverlay.DrawLine3D(cell.GetEdge(1).GetPoint(0), cell.GetEdge(1).GetPoint(1), 1, xcore::tRGBA::kBlack, 1);
                            debugOverlay.DrawLine3D(cell.GetEdge(2).GetPoint(0), cell.GetEdge(2).GetPoint(1), 1, xcore::tRGBA::kGray, 1);
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Runs the mesh store's memory analyzer.
*/
// 0x82ACAEA8
#line 571
void MeshMan::NavMeshAnalyzer()
{
    mMeshStore->MeshMemoryAnalyzer();
}

} // namespace LivingWorld
} // namespace Sk8
