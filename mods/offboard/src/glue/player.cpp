// glue/player.cpp - the per-player registry (glue/player.h) and the sk83 PhysOut view lookup.

#include "glue/player.h"

#include "glue/access.h"
#include "physics/physicalplayer.h"

#include <string.h>

namespace Mods {
namespace OffBoard {

namespace {

Player gPlayers[kMaxPlayers];

/// The view handed out for a PhysOut the mod does not know: every block zero ("Skate 1 unchanged" answers).
struct EmptyView
{
    Player p;
    EmptyView() { WireViews(p); }
    static void WireViews(Player &p);
};

} // namespace

void WirePhysOutView(Player &p)
{
    OBP::PhysOut &v = p.physOut;
    memset(&v, 0, sizeof(v));
    v.mAir = &p.air;
    v.mGrinds = &p.grinds;
    v.mSkeleton = &p.skeleton;
    v.mCollision = &p.collision;
    v.mState = &p.state;
    v.mGround = &p.ground;
    v.mSystemReckoning = &p.systemReckoning;
    v.mAudio = &p.audio;
    v.mIntents = &p.intents;
    v.mAnimation = &p.animation;
    v.mScoring2 = &p.scoring2;
    v.mFiltered = &p.filtered;
    v.mOffBoard = &p.offBoard;
    v.mIsLockedForWrite = false;
}

void EmptyView::WireViews(Player &p)
{
    memset(&p, 0, sizeof(p));
    WirePhysOutView(p);
}

static EmptyView &Empty()
{
    static EmptyView e;
    return e;
}

Player *Players()
{
    return gPlayers;
}

Player *FindPlayer(const ::Sk8::Physics::PhysicalPlayerHiLOD *hilod)
{
    for (int i = 0; i < kMaxPlayers; ++i)
        if (gPlayers[i].used && gPlayers[i].hilod == hilod)
            return &gPlayers[i];
    return NULL;
}

Player *FindPlayerByPPI(const ::Sk8::Physics::ProcessedPhysIn *ppi)
{
    for (int i = 0; i < kMaxPlayers; ++i)
        if (gPlayers[i].used && gPlayers[i].s1Ppi == ppi)
            return &gPlayers[i];
    return NULL;
}

Player *FindPlayerByPhysOut(const ::Sk8::Physics::PhysOut *physOut)
{
    for (int i = 0; i < kMaxPlayers; ++i)
        if (gPlayers[i].used && gPlayers[i].s1PhysOut == physOut)
            return &gPlayers[i];
    return NULL;
}

Player *FindPlayerBySkeleton(const ::Sk8::Physics::Skeleton *skeleton)
{
    for (int i = 0; i < kMaxPlayers; ++i)
        if (gPlayers[i].used && gPlayers[i].s1Skeleton == skeleton)
            return &gPlayers[i];
    return NULL;
}

Player *FindPlayerByActor(const ::Sk8::Actor *actor)
{
    for (int i = 0; i < kMaxPlayers; ++i)
        if (gPlayers[i].used && gPlayers[i].actor == actor)
            return &gPlayers[i];
    return NULL;
}

Player *FindPlayerById(int playerId)
{
    for (int i = 0; i < kMaxPlayers; ++i)
        if (gPlayers[i].used && gPlayers[i].id == playerId)
            return &gPlayers[i];
    return NULL;
}

/// H07: a slot for the new player, its views wired. Returns NULL when the table is full (the player then stays
/// Skate 1's).
Player *AddPlayer(::Sk8::Physics::PhysicalPlayerHiLOD &hilod)
{
    for (int i = 0; i < kMaxPlayers; ++i)
    {
        if (gPlayers[i].used)
            continue;
        Player &p = gPlayers[i];
        memset(&p, 0, sizeof(p));
        WirePhysOutView(p);
        p.used = true;
        p.hilod = &hilod;
        p.actor = Access::Owner(hilod);
        p.id = hilod.GetPlayerID();
        p.s1Ppi = Access::PPI(hilod);
        p.s1PhysOut = hilod.GetPhysOut();
        p.s1Skeleton = hilod.GetSkeleton();
        p.s1Skateboard = hilod.GetSkateboard();
        return &p;
    }
    return NULL;
}

void RemovePlayer(Player *p)
{
    if (p)
        memset(p, 0, sizeof(*p));
}

} // namespace OffBoard
} // namespace Mods

namespace Sk8 {
namespace OB {
namespace Physics {

PhysOut *ViewOf(const ::Sk8::Physics::PhysOut *physOut)
{
    ::Mods::OffBoard::Player *p = ::Mods::OffBoard::FindPlayerByPhysOut(physOut);
    return p ? &p->physOut : &::Mods::OffBoard::Empty().p.physOut;
}

} // namespace Physics
} // namespace OB
} // namespace Sk8
