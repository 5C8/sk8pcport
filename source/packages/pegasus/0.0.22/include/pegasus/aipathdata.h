// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus AI path asset: the paths, nodes, node extension data and branches of the AI skater paths.

#ifndef PEGASUS_AIPATHDATA_H
#define PEGASUS_AIPATHDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/pegasus.h"
#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

struct tAIPathBranchGroup;
struct tAIPathNode;
struct tAIPathNodeExtData;

/// One AI skater path: its id, the nodes the skater passes (m_pNodes), their bounding box, the extension data of the
/// nodes and the branch groups where it can continue on another path.
struct tAIPath
{
    enum eAIPathType
    {
        ePathTypeInvalid = 0,
        ePathTypeTrick = 1,
        ePathTypeRace = 2,
        ePathTypeAmbient = 3,
        ePathTypeMax = 4,
    };

    unsigned char m_ID[16];
    tAIPathNode *m_pNodes;
    int m_uiNumNodes;
    tAIPath::eAIPathType m_PathType;
    tAABB m_BBox;
    tAIPathNodeExtData *m_pExtra;
    tAIPathBranchGroup *m_pBranchGroup;
    int m_uiNumGroups;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tAIPath();

    static tAIPath *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// A way from a path node onto another path: the id of that path, the node to continue at and a ratio.
struct tAIPathBranch
{
    unsigned char m_PathID[16];
    int m_NodeIx;
    float m_fRatio;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tAIPathBranch();

    static tAIPathBranch *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// The branches that leave one node (m_iSourceNode) of a path.
struct tAIPathBranchGroup
{
    tAIPathBranch *m_Branch;
    unsigned int m_iCount;
    int m_iSourceNode;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tAIPathBranchGroup();

    static tAIPathBranchGroup *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// The AI path asset: an array of m_uiNumOfPaths paths; Parameters gives the size and alignment of its resource.
struct tAIPathData
{
    struct Parameters
    {
        unsigned int m_uiSize;
        unsigned int m_uiAlignment;

        Parameters(unsigned int);
    };

    unsigned int m_uiNumOfPaths;
    tAIPath *m_pPaths;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tAIPathData();

    static tAIPathData *Initialize(const rw::Resource &, const tAIPathData::Parameters &);

    static tAIPathData *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(const tAIPathData::Parameters &);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// One node of an AI path: position, direction, packed board and skater orientation, the frames since the previous
/// node, the node width, an event type, flags (board flipped, crouched) and optional extension data.
struct tAIPathNode
{
    enum eFlags
    {
        bIsBoardFlipped = 1,
        bIsCrouched = 2,
    };

    float m_Position[3];
    float m_Direction[3];
    unsigned char m_BoardOrientation[4];
    unsigned char m_SkaterOrientation[4];
    tAIPathNodeExtData *m_pExtData;
    unsigned char m_uiFramesSinceLastNode;
    unsigned char m_uiNodeWidth;
    unsigned char m_uiEventType;
    unsigned char m_i8Flags;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tAIPathNode();

    static tAIPathNode *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// Extension data of an air node: the start position, velocity, gravity and offset of its recorded trajectory, the
/// trick metric yaw and pitch of the player, the trick index and type, and whether the trajectory is valid.
struct tAIPathNodeExtData
{
    float m_TrajectoryStartPos[3];
    float m_TrajectoryStartVel[3];
    float m_TrajectoryGravity[3];
    float m_TrajectoryOffset[3];
    short m_fTrickMetricPlayerYaw;
    short m_fTrickMetricPlayerPitch;
    short m_iTrickIndex;
    unsigned char m_iTrickType;
    unsigned char m_bHasValidTrajectory;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tAIPathNodeExtData();

    static tAIPathNodeExtData *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

namespace Sk8 {
namespace AIPath {

/// AI path asset as the game registers it (24 bytes, allocated in the AI memory category by
/// PathManager::ProcessAIPathData): the pegasus tAIPathData it loaded (mData) and the resource that holds it.
struct AIPathData
{
    void *mData;
    rw::Resource mAssetResource;
};

} // namespace AIPath
} // namespace Sk8

#endif // PEGASUS_AIPATHDATA_H
