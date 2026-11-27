// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ArenaSystem: opens the RenderWare arena system on a fixed buffer and registers the game's arena types.

#include "arenasystem.h"

#include "pegasus/pegasus.h"
#include "renderengine/meshhelper.h"
#include "rw/collision/clusteredmesh.h"
#include "rw/collision/trianglekdtreeprocedural.h"
#include "rw/graphics/core/types.h"
#include "scaffold/core/input/inputmap.h"
#include "scaffold/core/memory/memcategories.h"

/// Size in bytes of the buffer the arena system keeps its arena bookkeeping in.
enum { kArenaBufferSize = 16384 };

ArenaSystem *ArenaSystem::m_pInstance;

/**
  \brief Creates the singleton (which opens the arena system) unless it already exists.
*/
// 0x830C22F0
void ArenaSystem::InitInstance()
{
    if (m_pInstance == NULL)
    {
        m_pInstance = new (kMemCategory_System, "ArenaSystem", 1) ArenaSystem();
    }
}

/**
  \brief Destroys the singleton, closing the arena system and freeing its buffer.
*/
// 0x830BEA58
void ArenaSystem::PurgeInstance()
{
    if (m_pInstance != NULL)
    {
        delete m_pInstance;
        m_pInstance = NULL;
    }
}

/**
  \brief Opens the arena system (see Init).
*/
// 0x830BEAC8
ArenaSystem::ArenaSystem()
: m_pArenaBuffer(NULL)
{
    Init();
}

/**
  \brief Closes the arena system and frees its buffer (see Purge).
*/
// 0x830B1F58
ArenaSystem::~ArenaSystem()
{
    Purge();
}

/**
  \brief Allocates the arena buffer, opens the arena system on it with the default arena map and registers the arena types.
*/
// 0x830BADC8
void ArenaSystem::Init()
{
    m_pArenaBuffer = new (kMemCategory_System, "ArenaBuffer", 1) char[kArenaBufferSize];
    rw::core::arena::rwArenaOpen(m_pArenaBuffer, kArenaBufferSize, rw::core::arena::GetDefaultArenaMap());
    RegisterArenaTypes();
}

/**
  \brief Closes the arena system and frees the arena buffer.
*/
// 0x830A28E0
void ArenaSystem::Purge()
{
    rw::core::arena::rwArenaClose();
    delete[] m_pArenaBuffer;
}

/**
  \brief Registers the arena fixup and read callbacks of the collision, render engine and pegasus object types.
*/
// 0x830B1FA0
void ArenaSystem::RegisterArenaTypes()
{
    rw::collision::TriangleKDTreeProcedural::RegisterArenaReadCallbacks();
    rw::collision::ClusteredMesh::RegisterArenaReadCallbacks();
    rw::collision::Volume::RegisterArenaReadCallbacks();
    renderengine::RegisterArenaReadCallbacks();
    renderengine::MeshHelper::RegisterArenaReadCallbacks();
    pegasus::RegisterArenaTypes();
}
