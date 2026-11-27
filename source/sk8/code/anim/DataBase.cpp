// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DataBase: one loaded animation database file, its name maps of animations, clips, poses and
/// physics parameters, and the animation trees built from its items.

#include "database.h"

#include "databasemanager.h"
#include "xcore/containers/xfixed_map.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "anim/animtree/settableatt.h"
#include "EASTL/fixed_map.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "anim/shared/animationpart.h"
#include "anim/animtree/blendspace.h"
#include "anim/animtree/clip.h"
#include "anim/animtree/phaseblend.h"
#include "debug/debugoverlay.h"
#include "juice/juicehookmanager.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

namespace Anim {

enum
{
    /// The most clips or poses one database may hold (an index takes 11 bits of a GUID).
    MAX_ANIMS_PER_DB = 2048,
    /// A clip or pose GUID (the low 16 bits of its header's mPadding): the database slot in the
    /// low 5 bits, the item's index in its map above them.
    kGUIDDBIndexMask = 0x1F,
    kGUIDIndexShift = 5,
    kGUIDIndexMask = 0xFFE0
};

/**
  \brief Creates an empty database and takes a slot in the manager.
  \param dbm  The manager.
*/
// 0x8284F5E8
DataBase::DataBase(DataBaseManager &dbm)
: mBuffer(NULL)
{
    mDatabaseManager = &dbm;
    mDBIndex = dbm.AddDataBase(this);
}

/**
  \brief Releases the database's slot and, when it owns it, its buffer.
*/
// 0x8284E290
DataBase::~DataBase()
{
    Clear();
}

/**
  \brief Releases the slot and the buffer (when the deletion policy says so) and empties the maps.
*/
// 0x8284B6E8
void DataBase::Clear()
{
    mDatabaseManager->RemoveDataBase(mDBIndex);
    mDatabaseManager = NULL;

    if (mDeletionPolicy == E_DELETE)
        delete mBuffer;

    mAnimations.clear();
    mClips.clear();
    mPoses.clear();
    mPhysicsParams.clear();
}

/**
  \brief Loads a database file and takes its content (the database then owns the buffer).
  \param DBFilename  The file.
  \return            Whether the content was valid.
*/
// 0x8287E980
bool DataBase::SetDBContent(const char *DBFilename)
{
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader,DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    void *buffer = fileLoader.SyncLoad(DBFilename, NULL, 1, 16, &xallocator.GetCoreAllocator(kMemCategory_Anim));
    return SetDBContent(buffer, E_DELETE);
}

/**
  \brief Takes a database buffer: registers each of its items in the name maps, gives the clips and
         poses their GUIDs and has the manager map the hierarchy's part names. A NULL buffer clears
         the database.
  \param buffer  The database file's content (a DataHeaderSt list ended by a zero size).
  \param p       Whether the database deletes the buffer when cleared.
  \return        false when an item has an unknown type.
*/
// 0x8287E2A0 (#line: the asserts report lines 106, 118 and 131, as in the binary)
bool DataBase::SetDBContent(void *buffer, DataBase::DeletionPolicy p)
{
    if (buffer == NULL)
    {
        mDeletionPolicy = p;
        Clear();
        return true;
    }

    if (mBuffer != NULL)
        Clear();

    mBuffer = static_cast<char *>(buffer);
    bool firstUse = true;
    mDeletionPolicy = p;

    DataHeaderSt *hdr = reinterpret_cast<DataHeaderSt *>(mBuffer);
    if (hdr->GetType() == HT_DBINFO)
    {
        // The info header's mPadding marks a buffer that a database already took: its GUIDs
        // and part names are set, so the manager is not asked to update it again.
        if (hdr->mPadding == 0)
            hdr->mPadding = 1;
        else
            firstUse = false;

        hdr = static_cast<DataHeaderSt *>(hdr->GetData());
    }

    while (hdr->mSize != 0)
    {
        switch (hdr->GetType())
        {
            case HT_DBINFO:
                break;

            case HT_ANIMATION:
                // A clip is also an animation (a tree built from one item).
                mClips[hdr->mName] = hdr;
                // fall through
            case HT_BLENDSPACE:
            case HT_PHASEBLEND:
            case HT_SWITCHNODE:
                mAnimations[hdr->mName] = hdr;
                break;

            case HT_POSE:
                mPoses[hdr->mName] = hdr;
                break;

            case HT_HIERARCHY:
                mHierarchy = hdr;
                break;

            case HT_PHYSICSPARAMS:
                mPhysicsParams[hdr->mName] = hdr;
                break;

            default: SK8_MOD_offboard(if (Mods::OffBoard::IsAnimNodeType(hdr->GetType())) { mAnimations[hdr->mName] = hdr; break; })  // MOD(offboard): SelectionSpace (type 11)
                return false;
        }

#line 106
        XCORE_ASSERT(!(hdr->mSize & (sizeof(RwUInt128)-1)));
        hdr = reinterpret_cast<DataHeaderSt *>(reinterpret_cast<char *>(hdr) + hdr->mSize);
    }

    // The GUIDs: the database slot in the low bits, the index in the (sorted) map above them.
    int index_anim = 0;
    for (ListIterator it = mClips.begin(), itEnd = mClips.end(); it != itEnd; ++it)
    {
        DataHeaderSt *clip = it->second;
        clip->mPadding |= mDBIndex & kGUIDDBIndexMask;
#line 118
        XCORE_ASSERT(index_anim <= MAX_ANIMS_PER_DB);
        clip->mPadding |= (index_anim++ << kGUIDIndexShift) & kGUIDIndexMask;
    }

    int index_pose = 0;
    for (ListIterator it = mPoses.begin(), itEnd = mPoses.end(); it != itEnd; ++it)
    {
        DataHeaderSt *pose = it->second;
        pose->mPadding |= mDBIndex & kGUIDDBIndexMask;
#line 131
        XCORE_ASSERT(index_pose <= MAX_ANIMS_PER_DB);
        pose->mPadding |= (index_pose++ << kGUIDIndexShift) & kGUIDIndexMask;
    }

    if (firstUse)
        mDatabaseManager->UpdateDatabase(this);
    return true;
}

#line 142
static cVarBoolRef kShowConstructionAttrs("Animation", "kShowConstructionAttrs", "Show Construction Attributes", false, NULL);

/**
  \brief Builds the animation tree of an animation item: a clip, a blend space or phase blend over
         the trees of its children, or the tree of the switch node child that the construction
         attributes select.
  \param tree             Pool the tree's nodes are allocated from.
  \param name             The animation's name.
  \param constructionMap  Construction attributes (attribute name to value), or NULL.
  \return                 The tree's root, or NULL when the database has no such animation (or a
                          phase blend child is missing).
*/
// 0x8286AFF8
AnimTree::Animation *DataBase::GetAnimTree(PoolStack<AnimTree::Animation> &tree, const Util::FastString<36> &name, const xcore::xfixed_map<Util::FastString<30>,Util::FastString<30>,2,0,6,0,eastl::less<Util::FastString<30> > > *constructionMap) const
{
    typedef xcore::xfixed_map<Util::FastString<30>,Util::FastString<30>,2,0,6,0,eastl::less<Util::FastString<30> > > ConstructionMap;

    ListConstIterator it = mAnimations.find(name);
    if (it == mAnimations.end())
        return NULL;

    DataHeaderSt *hdr = it->second;
    switch (hdr->mType)
    {
        case HT_ANIMATION:
        {
            // Reports the animation to Juice's asset coverage.
            char animName[37];
            name.ToUpperString(animName);
            SingletonHolder<Juice::HookManager::JuiceHookManager,DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Get().JuiceDynamicAsset(
                Juice::HookManager::JuiceChannels::kANIM, Juice::HookManager::JuiceLevels::kLEVEL2, "Animation", animName,
                Juice::HookManager::JuiceGroups::kASSET_VERSION_COVERAGE);

            AnimTree::Clip *clip = tree.Push<AnimTree::Clip>();
            clip->Init(hdr, 1.0f, 0.0f);
            return clip;
        }

        case HT_PHASEBLEND:
        {
            const PhaseBlendData *phaseData = static_cast<const PhaseBlendData *>(hdr->GetData());
            AnimTree::PhaseBlend *phaseBlend = tree.Push<AnimTree::PhaseBlend>();
            phaseBlend->Init(phaseData);

            const int nbChildren = phaseData->mNbChildren;
            for (int childIdx = 0; childIdx < nbChildren; ++childIdx)
            {
                AnimTree::Animation *child = GetAnimTree(tree, phaseData->mChildren[childIdx], constructionMap);
                if (child == NULL)
                {
                    tree.Pop();
                    return NULL;
                }

                phaseBlend->AddChild(child);
            }

            return phaseBlend;
        }

        case HT_BLENDSPACE:
        {
            AnimTree::BlendSpace *blendSpace = tree.Push<AnimTree::BlendSpace>();
            blendSpace->Init(hdr);

            const BlendSpaceData *blendData = static_cast<const BlendSpaceData *>(hdr->GetData());
            const unsigned int nbAnimations = blendData->GetNbAnimations();
            const Util::FastString<36> *animNames = blendData->GetAnimationNames();
            for (unsigned int clipIdx = 0; clipIdx < nbAnimations; ++clipIdx)
            {
                blendSpace->SetClip(clipIdx, static_cast<AnimTree::Clip *>(GetAnimTree(tree, animNames[clipIdx], constructionMap)));
            }

            return blendSpace;
        }

        case HT_SWITCHNODE:
        {
            const SwitchNodeData *switchData = static_cast<const SwitchNodeData *>(hdr->GetData());
            const Util::FastString<36> *children = switchData->GetChildren();
            const Util::FastString<30> *attrValues = switchData->GetAttrValues();
            const unsigned int nbChildren = switchData->GetNbChildren();
            const Util::FastString<30> switchKey = switchData->GetSwitchKey();

            // The construction attribute named by the switch key selects the child whose value it
            // has; without one (or with an unknown value) the first child is built.
            if (constructionMap != NULL)
            {
                ConstructionMap::const_iterator attr = constructionMap->find(switchKey);
                if (attr != constructionMap->end())
                {
                    const Util::FastString<30> attrValue = attr->second;
                    for (unsigned int childIdx = 0; childIdx < nbChildren; ++childIdx)
                    {
                        if (attrValues[childIdx] == attrValue)
                        {
                            if (kShowConstructionAttrs)
                            {
                                char keyString[31];
                                char valueString[31];
                                switchKey.ToUpperString(keyString);
                                attrValues[childIdx].ToUpperString(valueString);
                                SingletonHolder<Sk8::Debug::DebugOverlay,DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().DrawText2DPersistent(
                                    500, 300, xcore::tRGBA::kGreen, false, 50, "%s : %s", keyString, valueString);
                            }

                            return GetAnimTree(tree, children[childIdx], constructionMap);
                        }
                    }
                }
            }

            return GetAnimTree(tree, children[0], constructionMap);
        }

        default: SK8_MOD_offboard(return Mods::OffBoard::BuildAnimNode(*this, &tree, hdr, constructionMap);)  // MOD(offboard): SelectionSpace node
            return NULL;
    }
}

/**
  \brief Rewrites the part name indexes of the hierarchy, poses and clips from the database's own
         part numbering to the DataBaseManager's (mPartNameMapping, set by the manager).
*/
// 0x82844F58
void DataBase::UpdatePartNames()
{
    HierarchyData *hierarchy = static_cast<HierarchyData *>(mHierarchy->GetData());
    const int nbHierarchyParts = hierarchy->GetNbParts();
    for (int partIdx = 0; partIdx < nbHierarchyParts; ++partIdx)
    {
        hierarchy->GetParts()[partIdx].mPartNameIndex = (unsigned short)mPartNameMapping[partIdx];
    }

    for (ListIterator it = mPoses.begin(); it != mPoses.end(); ++it)
    {
        PoseData *pose = static_cast<PoseData *>(it->second->GetData());
        const int nbParts = pose->GetNbParts();
        for (int partIdx = 0; partIdx < nbParts; ++partIdx)
        {
            AnimationPart *part = pose->GetPart(partIdx);
            const int localIndex = part->GetNameIndex();
            part->SetNameIndex(mPartNameMapping[localIndex]);
            pose->SetPartNameIndex(partIdx, mPartNameMapping[localIndex]);
        }
    }

    for (ListIterator it = mClips.begin(); it != mClips.end(); ++it)
    {
        AnimationData *anim = static_cast<AnimationData *>(it->second->GetData());
        const int nbParts = anim->GetNbParts();
        for (int partIdx = 0; partIdx < nbParts; ++partIdx)
        {
            AnimationPart *part = anim->GetPart(partIdx);
            const int localIndex = part->GetNameIndex();
            part->SetNameIndex(mPartNameMapping[localIndex]);
            anim->SetPartNameIndex(partIdx, mPartNameMapping[localIndex]);
        }
    }
}

/**
  \brief Finds a pose.
  \param name  The pose's name.
  \return      Its header, or NULL.
*/
// 0x8286BE10
const DataHeaderSt *DataBase::GetPose(const Util::FastString<36> &name) const
{
    ListConstIterator it = mPoses.find(name);
    const DataHeaderSt *pose = NULL;
    if (it != mPoses.end())
        pose = it->second;
    return pose;
}

/**
  \brief Finds physics parameters.
  \param name  Their name.
  \return      The parameters (the item's data), or NULL.
*/
// 0x8286BE98
const PhysicsParamData_ *DataBase::GetPhysicsParam(const Util::FastString<36> &name) const
{
    ListConstIterator it = mPhysicsParams.find(name);
    const PhysicsParamData_ *param = NULL;
    if (it != mPhysicsParams.end())
        param = static_cast<const PhysicsParamData_ *>(it->second->GetData());
    return param;
}

/**
  \brief The header of a clip from its GUID.
  \param GUID  The clip's GUID (its index in the low 16 bits, above the slot).
  \return      The header, or NULL past the last clip.
*/
// 0x82845118
const DataHeaderSt *DataBase::GetClipHeaderByIndex(unsigned int GUID) const
{
    ListConstIterator it = mClips.begin() + ((GUID & 0xFFFF) >> kGUIDIndexShift);
    if (it != mClips.end())
        return it->second;
    return NULL;
}

/**
  \brief The header of a pose from its GUID.
  \param GUID  The pose's GUID (its index in the low 16 bits, above the slot).
  \return      The header, or NULL past the last pose.
*/
// 0x82845150
const DataHeaderSt *DataBase::GetPoseHeaderByIndex(unsigned int GUID) const
{
    ListConstIterator it = mPoses.begin() + ((GUID & 0xFFFF) >> kGUIDIndexShift);
    if (it != mPoses.end())
        return it->second;
    return NULL;
}

/**
  \brief Finds an animation item by name.
  \param name  The animation's name.
  \return      Its header, or NULL.
*/
// 0x8286BF30
const DataHeaderSt *DataBase::GetClipByName(const Util::FastString<36> &name) const
{
    ListConstIterator it = mAnimations.find(name);
    if (it != mAnimations.end())
        return it->second;
    return NULL;
}

} // namespace Anim
