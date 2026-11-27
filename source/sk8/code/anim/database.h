// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::DataBase: one loaded animation database file, its items (hierarchy, animations, clips,
/// poses, physics parameters) indexed by name.

#ifndef ANIM_DATABASE_H
#define ANIM_DATABASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/animtree/animation.h"
#include "anim/shared/animformats.h"
#include "EASTL/vector_map.h"
#include "anim/animcsmanager.h"
namespace xcore {
// Defined in xcore/containers/xfixed_map.h (GetAnimTree only takes a pointer to one).
template <typename Key, typename T, int categoryID, int variant, int nodeCount, int bEnableOverflow, typename Compare>
class xfixed_map;
} // namespace xcore

namespace Anim {

class DataBaseManager;
struct DataHeaderSt;
struct HierarchyData;
struct PhysicsParamData_;

/// An animation database: the buffer of one database file (a DataHeaderSt, then its items), with
/// name maps of its animations, clips, poses and physics parameters, and the mapping of its
/// hierarchy's part names to the DataBaseManager's part name indexes.
class DataBase
{
public:
    /// Whether the database deletes its buffer when cleared.
    enum DeletionPolicy
    {
        E_DELETE = 0,
        E_DONT_DELETE = 1,
    };

    typedef eastl::vector_map<Util::FastString<36>,DataHeaderSt *,eastl::less<Util::FastString<36> >,eastl::allocator,eastl::vector<eastl::pair<Util::FastString<36>,DataHeaderSt *>,eastl::allocator> > List;
    typedef eastl::pair<Util::FastString<36>,DataHeaderSt *> *ListIterator;
    typedef const eastl::pair<Util::FastString<36>,DataHeaderSt *> *ListConstIterator;
private:
    unsigned char mDBIndex;
    DataHeaderSt *mHierarchy;
    char *mBuffer;
    DataBase::DeletionPolicy mDeletionPolicy;
    DataBaseManager *mDatabaseManager;
    eastl::vector_map<Util::FastString<36>,DataHeaderSt *,eastl::less<Util::FastString<36> >,eastl::allocator,eastl::vector<eastl::pair<Util::FastString<36>,DataHeaderSt *>,eastl::allocator> > mAnimations;
    eastl::vector_map<Util::FastString<36>,DataHeaderSt *,eastl::less<Util::FastString<36> >,eastl::allocator,eastl::vector<eastl::pair<Util::FastString<36>,DataHeaderSt *>,eastl::allocator> > mClips;
    eastl::vector_map<Util::FastString<36>,DataHeaderSt *,eastl::less<Util::FastString<36> >,eastl::allocator,eastl::vector<eastl::pair<Util::FastString<36>,DataHeaderSt *>,eastl::allocator> > mPoses;
    eastl::vector_map<Util::FastString<36>,DataHeaderSt *,eastl::less<Util::FastString<36> >,eastl::allocator,eastl::vector<eastl::pair<Util::FastString<36>,DataHeaderSt *>,eastl::allocator> > mPhysicsParams;
    int mPartNameMapping[31];

public:
    DataBase(DataBaseManager &dbm);

    ~DataBase();

    // 0x8283D220
    const HierarchyData *GetHierarchy() const
    {
        return static_cast<const HierarchyData *>(mHierarchy->GetData());
    }

    unsigned int GetNbPoses() const;

    unsigned int GetNbAnimations() const;

    unsigned int GetNbPhysicsParam() const;

    AnimTree::Animation *GetAnimTree(PoolStack<AnimTree::Animation> &tree, const Util::FastString<36> &name, const xcore::xfixed_map<Util::FastString<30>,Util::FastString<30>,2,0,6,0,eastl::less<Util::FastString<30> > > *constructionMap) const;

    const DataHeaderSt *GetPose(const Util::FastString<36> &name) const;

    const PhysicsParamData_ *GetPhysicsParam(const Util::FastString<36> &name) const;

    const DataHeaderSt *GetPoseHeaderByIndex(unsigned int GUID) const;

    const DataHeaderSt *GetClipHeaderByIndex(unsigned int GUID) const;

    const DataHeaderSt *GetClipByName(const Util::FastString<36> &name) const;

    bool SetDBContent(const char *DBFilename);

    bool SetDBContent(void *buffer, DataBase::DeletionPolicy p);

    // 0x8283D238
    const Util::FastString<36> &GetName() const
    {
        // The buffer starts with the database file's own header, which names it.
        return reinterpret_cast<const DataHeaderSt *>(mBuffer)->GetName();
    }

    // 0x8283D248
    void SetPartNameIndex(int hirPartName, int DBManagerIndex)
    {
        mPartNameMapping[hirPartName] = DBManagerIndex;
    }

    void UpdatePartNames();

private:
    void Clear();
};

} // namespace Anim

#endif // ANIM_DATABASE_H
