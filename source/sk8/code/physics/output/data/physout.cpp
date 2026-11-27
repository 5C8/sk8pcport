// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOut: creates, deletes and resets a skater's physics output blocks, and opens their table in
/// the sync log.

#include "physout.h"

#include "physout_air.h"
#include "physout_animation.h"
#include "physout_audio.h"
#include "physout_camera.h"
#include "physout_collision.h"
#include "physout_filtered.h"
#include "physout_grinds.h"
#include "physout_ground.h"
#include "physout_intents.h"
#include "physout_pathrecording.h"
#include "physout_physics.h"
#include "physout_scoring.h"
#include "physout_scoring2.h"
#include "physout_skateboardmotion.h"
#include "physout_skateboardreckoning.h"
#include "physout_skeleton.h"
#include "physout_state.h"
#include "physout_systemreckoning.h"
#include "physout_trick.h"
#include "util/synclog.h"

namespace Sk8 {
namespace Physics {

// The per-block statements of the constructor, destructor and Reset, expanded over the block list
// PHYSOUT_BLOCKS (physout.h): each function's code sits on the one line of its expansion. The
// blocks are created, deleted and reset in member order.
// Every block type's constructor and Reset set its reset values (physics/output/data/implementation.h),
// so a new block and a reset block are alike; PhysOut_Scoring and PhysOut_PathRecording have their
// own constructors and Reset (physout_scoring.h, physout_pathrecording.h).

/// Allocates the block (physics memory, named after its type) and constructs it in its reset state.
#define PHYSOUT_NEW_BLOCK(name) \
    m##name = new (kMemCategory_Physics, "PhysOut_" #name, EA::Allocator::MEM_PERM) PhysOut_##name;

/// Deletes the block and clears its pointer.
#define PHYSOUT_DELETE_BLOCK(name) \
    delete m##name; \
    m##name = NULL;

/// Restores the block's reset values.
#define PHYSOUT_RESET_BLOCK(name) \
    m##name->Reset();

/**
  \brief Creates every output block, each in its reset state.

  Private: the physics system that owns the skater's output creates it (a PhysOut is never
  copied or created elsewhere).
*/
// 0x82D6C7C0
PhysOut::PhysOut()
{

    PHYSOUT_BLOCKS(PHYSOUT_NEW_BLOCK)

}

/** \brief Deletes every output block. */
// 0x82D627E8
PhysOut::~PhysOut()
{

    PHYSOUT_BLOCKS(PHYSOUT_DELETE_BLOCK)

}

/** \brief Restores the reset values of every output block. */
// 0x82D6CDF0
void PhysOut::Reset()
{

    PHYSOUT_BLOCKS(PHYSOUT_RESET_BLOCK)

}

/** \brief Logs the physics output for sync checks: an empty "PhysOut" table (opened, then closed).
    \param log  The sync log. */
// 0x82D5B428
void PhysOut::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "PhysOut", TableSyncToken::PUSH));




    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

#undef PHYSOUT_NEW_BLOCK
#undef PHYSOUT_DELETE_BLOCK
#undef PHYSOUT_RESET_BLOCK

} // namespace Physics
} // namespace Sk8
