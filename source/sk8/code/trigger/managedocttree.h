// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cManagedOctTree, an octree of a fixed number of data entries with collision queries that also
/// report the entries entered and exited since a previous query.
///
/// The asserts and profile markers pass __LINE__: each member has a #line with its line in the
/// original source (the PDB's) before its opening brace.

#ifndef TRIGGER_MANAGEDOCTTREE_H
#define TRIGGER_MANAGEDOCTTREE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "debug/debugoverlay.h"
#include "EASTL/algorithm.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/sort.h"
#include "rw/collision/aabbox.h"
#include "rw/collision/octree.h"
#include "rw/collision/volume.h"
#include "rw/core/resource/resourceallocator.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"

#include <string.h>

namespace Sk8 {

/// Octree of at most NUMNODES entries of type T (a pointer or a small struct), each inserted with
/// its bounding box under an index; InvalidEntry marks unused slots and removed indices are reused.
/// The queries return the entries whose boxes overlap a box or a volume (CollisionValid may reject
/// them), sorted by index, and against a previous result the entries entered and exited. Used for
/// the audio emitter volumes, the challenge activities and living world spawns, and the trigger
/// volumes.
template <typename T, int NUMNODES>
class cManagedOctTree
{
public:
    enum
    {
        kMaxOctTreeNodes = NUMNODES
    };

    typedef eastl::fixed_vector<unsigned int, NUMNODES> tManagedOctTreeIndexVector;
    typedef eastl::fixed_vector<T, NUMNODES> tManagedOctTreeDataVector;

    /// The entries a query found: their data, and their indices in increasing order.
    struct tManagedOctTreeCollisionInfo
    {
        tManagedOctTreeDataVector Data;
        tManagedOctTreeIndexVector Indices;
    };

    // 0x828F7D20: <Audio::tEmitterVolume *,512>
    // 0x829C7D78: <ChallengeRuntime::cActivity *,256>
    // 0x829CC3C0: <Challenge::tLivingWorldSpawnData,256>
    // 0x83093E50: <const pegasus::tTriggerInstance *,256>
    cManagedOctTree(const T &invalidEntry) : OctTreeBase(0), EntryFillIndex(0), InvalidEntry(invalidEntry)
#line 34
    {
        Reset();
    }

    /// DeInit must have run: the octree's memory belongs to the allocator Init took it from.
    // 0x828F4818: <Audio::tEmitterVolume *,512>
    // 0x829C7AF0: <Challenge::tLivingWorldSpawnData,256>
    // 0x829C7FC8: <ChallengeRuntime::cActivity *,256>
    // 0x830932A0: <const pegasus::tTriggerInstance *,256>
    virtual ~cManagedOctTree()
#line 38
    {
        XCORE_ASSERT(this->OctTreeBase == 0);
    }

    virtual void Init(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, rw::IResourceAllocator &allocator);
    virtual void DeInit(rw::IResourceAllocator &allocator);
    void Reset();

    unsigned int Insert(const T &data, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox);

    // Removing an entry also takes its index out of the given previous query results (each a
    // sorted index list) and reports in removedFromPrevious which of them had it.
    void Remove(unsigned int index);
    void Remove(unsigned int index, tManagedOctTreeIndexVector &previousCollidingData, bool *removedFromPrevious);
    void Remove(unsigned int index, tManagedOctTreeIndexVector previousCollidingData[], unsigned int count, bool *removedFromPrevious);
    unsigned int Remove(const T &data);
    unsigned int Remove(const T &data, tManagedOctTreeIndexVector &previousCollidingData, bool *removedFromPrevious);
    unsigned int Remove(const T &data, tManagedOctTreeIndexVector previousCollidingData[], unsigned int count, bool *removedFromPrevious);

    bool HasEntry(const T &data) const;
    unsigned int GetEntryIndex(const T &data) const;
    bool IsValidEntry(const T &data) const;

    // 0x829BA658: <Challenge::tLivingWorldSpawnData,256> (the first)
    // 0x83090A18: <const pegasus::tTriggerInstance *,256> (the const one)
#line 88
    T &GetDataEntry(unsigned int index) { XCORE_ASSERT(index < this->GetFillCount()); return OctTreeDataEntries[index]; }
    const T &GetDataEntry(unsigned int index) const { XCORE_ASSERT(index < this->GetFillCount()); return OctTreeDataEntries[index]; }

    // 0x829B4750: <Challenge::tLivingWorldSpawnData,256>
    // 0x8308FB18: <const pegasus::tTriggerInstance *,256>
#line 91
    unsigned int GetFillCount() const { return EntryFillIndex; }

private:
    void FillDataVector(tManagedOctTreeIndexVector &filler, tManagedOctTreeDataVector &fillie) const;
    void GenerateEnterExitData(const tManagedOctTreeIndexVector &previousCollidingData, const tManagedOctTreeCollisionInfo &collidingData, tManagedOctTreeCollisionInfo &enteredData, tManagedOctTreeCollisionInfo &exitedData) const;

public:
    void GetCollisions(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, tManagedOctTreeCollisionInfo &collidingData) const;
    void GetCollisions(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const tManagedOctTreeIndexVector &previousCollidingData, tManagedOctTreeCollisionInfo &collidingData, tManagedOctTreeCollisionInfo &enteredData, tManagedOctTreeCollisionInfo &exitedData) const;
    void GetCollisions(const rw::collision::Volume &volume, const rw::math::vpu::Matrix44Affine &transform, tManagedOctTreeCollisionInfo &collidingData, bool tightAABBConversion) const;
    void GetCollisions(const rw::collision::Volume &volume, const rw::math::vpu::Matrix44Affine &transform, const tManagedOctTreeIndexVector &previousCollidingData, tManagedOctTreeCollisionInfo &collidingData, tManagedOctTreeCollisionInfo &enteredData, tManagedOctTreeCollisionInfo &exitedData, bool tightAABBConversion) const;

    virtual bool CollisionValid(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &testerBBox, const T &volume) const;
    virtual bool CollisionValid(const rw::collision::Volume &testerVolume, const rw::math::vpu::Matrix44Affine &transform, const T &volume) const;

    void DebugDraw(Debug::DebugOverlay &debugOverlay, const xcore::tRGBA &colour) const;
    virtual bool CustomDebugDraw(Debug::DebugOverlay &debugOverlay, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const T &entry, xcore::tRGBA &colour) const;

private:
    rw::collision::Octree *OctTreeBase;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> BoundingBox;
    T OctTreeDataEntries[NUMNODES];
    unsigned int EntryFillIndex;
    tManagedOctTreeIndexVector FreeDataEntryIndexices;
    T InvalidEntry;
};

/**
  \brief Whether an entry a box query found collides with the query box; derived trees can test
         more than the boxes' overlap. This one accepts every entry.
  \param testerBBox  The query box.
  \param volume      The entry.
  \return            true.
*/
// 0x828F48B0: <Audio::tEmitterVolume *,512>
// 0x829C7B88: <Challenge::tLivingWorldSpawnData,256>
// 0x829C7E10: <ChallengeRuntime::cActivity *,256>
// 0x83093338: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
bool cManagedOctTree<T, NUMNODES>::CollisionValid(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &testerBBox, const T &volume) const
#line 118
{
    return true;
}

/**
  \brief Whether an entry a volume query found collides with the volume; derived trees can test
         more than the boxes' overlap. This one accepts every entry.
  \param testerVolume  The query volume.
  \param transform     The volume's transform.
  \param volume        The entry.
  \return              true.
*/
// 0x828F48C0: <Audio::tEmitterVolume *,512>
// 0x829C7B98: <Challenge::tLivingWorldSpawnData,256>
// 0x829C7E20: <ChallengeRuntime::cActivity *,256>
// 0x83093348: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
bool cManagedOctTree<T, NUMNODES>::CollisionValid(const rw::collision::Volume &testerVolume, const rw::math::vpu::Matrix44Affine &transform, const T &volume) const
#line 140
{
    return true;
}

/**
  \brief Creates the octree for boundingBox, with memory from allocator. The tree must not be
         initialized (DeInit releases it).
  \param boundingBox  The extent of the octree; must be valid.
  \param allocator    Gives the octree's memory.
*/
// 0x828F48E0: <Audio::tEmitterVolume *,512>
// 0x829C7BB8: <Challenge::tLivingWorldSpawnData,256>
// 0x829C7ED8: <ChallengeRuntime::cActivity *,256>
// 0x83092580: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::Init(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, rw::IResourceAllocator &allocator)
#line 176
{
    XCORE_ASSERT(this->OctTreeBase == 0);
    XCORE_ASSERT(boundingBox.IsValid());
    BoundingBox = boundingBox;

    const rw::ResourceDescriptor descriptor = rw::collision::Octree::GetResourceDescriptor(NUMNODES, boundingBox);
    const rw::Resource resource = allocator.Allocate(descriptor);
    OctTreeBase = rw::collision::Octree::Initialize(resource, NUMNODES, boundingBox);
}

/**
  \brief Releases the octree, if there is one, gives its memory back to allocator and forgets
         every entry.
  \param allocator  The allocator Init took the memory from.
*/
// 0x828F49D0: <Audio::tEmitterVolume *,512>
// 0x829C7CA8: <Challenge::tLivingWorldSpawnData,256>
// 0x829C7E40: <ChallengeRuntime::cActivity *,256>
// 0x83092670: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::DeInit(rw::IResourceAllocator &allocator)
#line 191
{
    if (OctTreeBase != NULL)
    {
        OctTreeBase->Release();
        allocator.Free(OctTreeBase);
        OctTreeBase = NULL;
    }

    EntryFillIndex = 0;
    FreeDataEntryIndexices.clear();
}

/**
  \brief Removes every entry. An initialized octree is rebuilt empty in its own memory; without
         one, the bounding box becomes the default, 2000 units wide around the origin.
*/
// 0x828E7A58: <Audio::tEmitterVolume *,512>
// 0x829C3928: <Challenge::tLivingWorldSpawnData,256>
// 0x829C3B88: <ChallengeRuntime::cActivity *,256>
// 0x83092708: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::Reset()
#line 206
{
    if (OctTreeBase != NULL)
    {
        OctTreeBase->Release();
        OctTreeBase = rw::collision::Octree::Initialize(rw::Resource(OctTreeBase), NUMNODES, BoundingBox);
    }
    else
    {
        BoundingBox.Set(rw::math::vpu::Vector3(-1.0f, -1.0f, -1.0f), rw::math::vpu::Vector3(1.0f, 1.0f, 1.0f));
        BoundingBox = BoundingBox.Scale(1000.0f);
    }

    EntryFillIndex = 0;
    FreeDataEntryIndexices.clear();
    memset(OctTreeDataEntries, 0, sizeof(OctTreeDataEntries));
}

/**
  \brief Adds an entry. The octree must be initialized and data must not be InvalidEntry.
  \param data  The entry.
  \param bbox  Its bounding box.
  \return      Its index: the last removed one if any, else the next unused one.
*/
// 0x828D3E58: <Audio::tEmitterVolume *,512>
// 0x829BB1C8: <Challenge::tLivingWorldSpawnData,256>
// 0x829BB750: <ChallengeRuntime::cActivity *,256>
// 0x83090DD8: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
unsigned int cManagedOctTree<T, NUMNODES>::Insert(const T &data, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox)
#line 227
{
    XCORE_ASSERT(this->OctTreeBase != 0);
    XCORE_ASSERT(this->IsValidEntry( data ));

    unsigned int index;
    if (FreeDataEntryIndexices.size() > 0)
    {
        // Reuse the index removed last.
        index = FreeDataEntryIndexices[FreeDataEntryIndexices.size() - 1];
        FreeDataEntryIndexices.pop_back();
    }
    else
    {
        index = EntryFillIndex++;
    }

    XCORE_ASSERT(index < NUMNODES);
    OctTreeDataEntries[index] = data;
    OctTreeBase->Insert(index, bbox);
    return index;
}

/**
  \brief Removes the entry at index (from one previous query result).
  \param index                  The entry's index.
  \param previousCollidingData  The previous result to take the index out of.
  \param removedFromPrevious    Receives whether it had the index; may be NULL.
*/
// 0x829D6D00: <Challenge::tLivingWorldSpawnData,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::Remove(unsigned int index, tManagedOctTreeIndexVector &previousCollidingData, bool *removedFromPrevious)
#line 267
{
    Remove(index, &previousCollidingData, 1, removedFromPrevious);
}

/**
  \brief Removes the entry at index: its slot becomes InvalidEntry and the index is kept for the
         next Insert.
  \param index                  The entry's index; must be below the fill count.
  \param previousCollidingData  count previous query results to take the index out of.
  \param count                  Their number (may be 0).
  \param removedFromPrevious    Receives, for each of them, whether it had the index; may be NULL.
*/
// 0x828FF5B0: <Audio::tEmitterVolume *,512>
// 0x829D3630: <Challenge::tLivingWorldSpawnData,256>
// 0x829D4870: <ChallengeRuntime::cActivity *,256>
// 0x83095FB0: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::Remove(unsigned int index, tManagedOctTreeIndexVector previousCollidingData[], unsigned int count, bool *removedFromPrevious)
#line 275
{
    XCORE_ASSERT(this->OctTreeBase != 0);
    XCORE_ASSERT(index < this->EntryFillIndex);
    OctTreeDataEntries[index] = InvalidEntry;
    FreeDataEntryIndexices.push_back(index);
    OctTreeBase->Remove(index);

    for (unsigned int i = 0; i < count; ++i)
    {
        tManagedOctTreeIndexVector &previous = previousCollidingData[i];
        const typename tManagedOctTreeIndexVector::iterator it = eastl::find(previous.begin(), previous.end(), index);
        const bool found = (it != previous.end());
        if (found == true)
            previous.erase(it);

        if (removedFromPrevious != NULL)
            removedFromPrevious[i] = found;
    }
}

/**
  \brief Removes an entry.
  \param data  The entry.
  \return      Its index, or NUMNODES if the tree does not have it.
*/
// 0x829018B8: <Audio::tEmitterVolume *,512>
// 0x83096518: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
unsigned int cManagedOctTree<T, NUMNODES>::Remove(const T &data)
#line 304
{
    return Remove(data, NULL, 0, NULL);
}

/**
  \brief Removes an entry (from one previous query result).
  \param data                   The entry.
  \param previousCollidingData  The previous result to take its index out of.
  \param removedFromPrevious    Receives whether it had the index; may be NULL.
  \return                       Its index, or NUMNODES if the tree does not have it.
*/
// 0x829D9208: <ChallengeRuntime::cActivity *,256>
// 0x83096508: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
unsigned int cManagedOctTree<T, NUMNODES>::Remove(const T &data, tManagedOctTreeIndexVector &previousCollidingData, bool *removedFromPrevious)
#line 313
{
    return Remove(data, &previousCollidingData, 1, removedFromPrevious);
}

/**
  \brief Removes an entry (see Remove by index).
  \param data                   The entry.
  \param previousCollidingData  count previous query results to take its index out of.
  \param count                  Their number (may be 0).
  \param removedFromPrevious    Receives, for each of them, whether it had the index; may be NULL.
  \return                       Its index, or NUMNODES if the tree does not have it.
*/
// 0x829007A8: <Audio::tEmitterVolume *,512>
// 0x829D7380: <ChallengeRuntime::cActivity *,256>
// 0x83096468: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
unsigned int cManagedOctTree<T, NUMNODES>::Remove(const T &data, tManagedOctTreeIndexVector previousCollidingData[], unsigned int count, bool *removedFromPrevious)
#line 321
{
    for (unsigned int index = 0; index < EntryFillIndex; ++index)
    {
        if (OctTreeDataEntries[index] == data)
        {
            Remove(index, previousCollidingData, count, removedFromPrevious);
            return index;
        }
    }

    return NUMNODES;
}

/**
  \brief Whether the tree has an entry.
  \param data  The entry.
*/
// 0x829B5720: <Challenge::tLivingWorldSpawnData,256>
// 0x829B5A60: <ChallengeRuntime::cActivity *,256>
template <typename T, int NUMNODES>
bool cManagedOctTree<T, NUMNODES>::HasEntry(const T &data) const
#line 341
{
    for (unsigned int index = 0; index < EntryFillIndex; ++index)
    {
        if (OctTreeDataEntries[index] == data)
            return true;
    }

    return false;
}

/**
  \brief Finds an entry.
  \param data  The entry.
  \return      Its index, or NUMNODES if the tree does not have it.
*/
// 0x829B57A8: <Challenge::tLivingWorldSpawnData,256>
// 0x8308FC98: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
unsigned int cManagedOctTree<T, NUMNODES>::GetEntryIndex(const T &data) const
#line 358
{
    for (unsigned int index = 0; index < EntryFillIndex; ++index)
    {
        if (OctTreeDataEntries[index] == data)
            return index;
    }

    return NUMNODES;
}

/// Whether data is an entry, not the InvalidEntry that marks unused slots.
// 0x828CA288: <Audio::tEmitterVolume *,512>
// 0x829B5828: <Challenge::tLivingWorldSpawnData,256>
// 0x829B6658: <ChallengeRuntime::cActivity *,256>
// 0x8308FCF0: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
bool cManagedOctTree<T, NUMNODES>::IsValidEntry(const T &data) const
#line 374
{
    return data != InvalidEntry;
}

/**
  \brief Finds the entries whose boxes overlap a box and that CollisionValid accepts.
  \param bbox           The query box.
  \param collidingData  Receives the entries, sorted by index (appended to what it holds).
*/
// 0x829018D0: <Audio::tEmitterVolume *,512>
// 0x829D3848: <Challenge::tLivingWorldSpawnData,256>
// 0x829D7538: <ChallengeRuntime::cActivity *,256>
// 0x83096E08: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::GetCollisions(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, tManagedOctTreeCollisionInfo &collidingData) const
#line 381
{
    PROFILE_FUNCTION();

    if (OctTreeBase != NULL)
    {
        rw::collision::Octree::BBoxQuery query(OctTreeBase, bbox);
        unsigned int collisionIndex;
        while (query.GetNext(collisionIndex))
        {
            if (CollisionValid(bbox, OctTreeDataEntries[collisionIndex]))
                collidingData.Indices.push_back(collisionIndex);
        }

        eastl::quick_sort(collidingData.Indices.begin(), collidingData.Indices.end());
        FillDataVector(collidingData.Indices, collidingData.Data);
    }
}

/**
  \brief Finds the entries whose boxes overlap a box, and the entries entered and exited since
         the previous query.
  \param bbox                   The query box.
  \param previousCollidingData  The indices the previous query found, sorted.
  \param collidingData          Receives the entries found.
  \param enteredData            Receives the entries found that the previous query did not.
  \param exitedData             Receives the entries the previous query found that this one did not.
*/
// 0x829D8F88: <Challenge::tLivingWorldSpawnData,256>
// 0x829D9218: <ChallengeRuntime::cActivity *,256>
// 0x83097FE8: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::GetCollisions(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const tManagedOctTreeIndexVector &previousCollidingData, tManagedOctTreeCollisionInfo &collidingData, tManagedOctTreeCollisionInfo &enteredData, tManagedOctTreeCollisionInfo &exitedData) const
#line 416
{
    PROFILE_FUNCTION();
    GetCollisions(bbox, collidingData);
    GenerateEnterExitData(previousCollidingData, collidingData, enteredData, exitedData);
}

/**
  \brief Finds the entries whose boxes overlap the bounding box of a volume and that
         CollisionValid accepts.
  \param volume               The query volume.
  \param transform            Its transform.
  \param collidingData        Receives the entries, sorted by index (appended to what it holds).
  \param tightAABBConversion  Whether to fit the box around the transformed volume.
*/
// 0x83096778: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::GetCollisions(const rw::collision::Volume &volume, const rw::math::vpu::Matrix44Affine &transform, tManagedOctTreeCollisionInfo &collidingData, bool tightAABBConversion) const
#line 430
{
    PROFILE_FUNCTION();

    if (OctTreeBase != NULL)
    {
        AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> bbox;
        XCORE_ASSERT(volume.GetBBox( &transform, tightAABBConversion, bbox ));

        rw::collision::Octree::BBoxQuery query(OctTreeBase, bbox);
        unsigned int collisionIndex;
        while (query.GetNext(collisionIndex))
        {
            if (CollisionValid(volume, transform, OctTreeDataEntries[collisionIndex]))
                collidingData.Indices.push_back(collisionIndex);
        }

        eastl::quick_sort(collidingData.Indices.begin(), collidingData.Indices.end());
        FillDataVector(collidingData.Indices, collidingData.Data);
    }
}

/**
  \brief Finds the entries a volume collides with, and the entries entered and exited since the
         previous query.
  \param volume                 The query volume.
  \param transform              Its transform.
  \param previousCollidingData  The indices the previous query found, sorted.
  \param collidingData          Receives the entries found.
  \param enteredData            Receives the entries found that the previous query did not.
  \param exitedData             Receives the entries the previous query found that this one did not.
  \param tightAABBConversion    Whether to fit the box around the transformed volume.
*/
// 0x83096D50: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::GetCollisions(const rw::collision::Volume &volume, const rw::math::vpu::Matrix44Affine &transform, const tManagedOctTreeIndexVector &previousCollidingData, tManagedOctTreeCollisionInfo &collidingData, tManagedOctTreeCollisionInfo &enteredData, tManagedOctTreeCollisionInfo &exitedData, bool tightAABBConversion) const
#line 470
{
    PROFILE_FUNCTION();
    GetCollisions(volume, transform, collidingData, tightAABBConversion);
    GenerateEnterExitData(previousCollidingData, collidingData, enteredData, exitedData);
}

/**
  \brief Appends the data of the entries at the given indices.
  \param filler  The indices.
  \param fillie  Receives the entries.
*/
// 0x82900848: <Audio::tEmitterVolume *,512>
// 0x829D12C8: <Challenge::tLivingWorldSpawnData,256>
// 0x829D4A58: <ChallengeRuntime::cActivity *,256>
// 0x83096590: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::FillDataVector(tManagedOctTreeIndexVector &filler, tManagedOctTreeDataVector &fillie) const
#line 482
{
    typename tManagedOctTreeIndexVector::iterator it = filler.begin();
    const typename tManagedOctTreeIndexVector::iterator itEnd = filler.end();

    for (; it != itEnd; ++it)
    {
        const unsigned int index = *it;

        XCORE_ASSERT(index < this->EntryFillIndex);
        fillie.push_back(OctTreeDataEntries[index]);
    }
}

/**
  \brief Compares a query result with the previous one (both index lists sorted).
  \param previousCollidingData  The indices of the previous result.
  \param collidingData          The current result.
  \param enteredData            Receives the entries of the current result the previous one lacks.
  \param exitedData             Receives the entries of the previous result the current one lacks.
*/
// 0x829D71A8: <Challenge::tLivingWorldSpawnData,256>
// 0x829D7420: <ChallengeRuntime::cActivity *,256>
// 0x83096660: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::GenerateEnterExitData(const tManagedOctTreeIndexVector &previousCollidingData, const tManagedOctTreeCollisionInfo &collidingData, tManagedOctTreeCollisionInfo &enteredData, tManagedOctTreeCollisionInfo &exitedData) const
#line 501
{
    const int previousCount = (int)previousCollidingData.size();
    if (previousCount > 0)
    {
        exitedData.Indices.resize(previousCount);
        const typename tManagedOctTreeIndexVector::iterator itLast = eastl::set_difference(previousCollidingData.begin(), previousCollidingData.end(),
                                                                                           collidingData.Indices.begin(), collidingData.Indices.end(),
                                                                                           exitedData.Indices.begin());
        exitedData.Indices.erase(itLast, exitedData.Indices.end());
        FillDataVector(exitedData.Indices, exitedData.Data);
    }

    const int collidingCount = (int)collidingData.Indices.size();
    if (collidingCount > 0)
    {
        enteredData.Indices.resize(collidingCount);
        const typename tManagedOctTreeIndexVector::iterator itLast = eastl::set_difference(collidingData.Indices.begin(), collidingData.Indices.end(),
                                                                                           previousCollidingData.begin(), previousCollidingData.end(),
                                                                                           enteredData.Indices.begin());
        enteredData.Indices.erase(itLast, enteredData.Indices.end());
        FillDataVector(enteredData.Indices, enteredData.Data);
    }
}

/**
  \brief Draws the box of every entry that CustomDebugDraw lets through, in the colour it leaves.
  \param debugOverlay  Where to draw.
  \param colour        The colour CustomDebugDraw starts from.
*/
// 0x829BB380: <Challenge::tLivingWorldSpawnData,256>
// 0x829BB8B8: <ChallengeRuntime::cActivity *,256>
// 0x83090F40: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
void cManagedOctTree<T, NUMNODES>::DebugDraw(Debug::DebugOverlay &debugOverlay, const xcore::tRGBA &colour) const
#line 542
{
    // The octree holds the entries' boxes.
    XCORE_ASSERT(this->OctTreeBase != 0);

    for (unsigned int index = 0; index < EntryFillIndex; ++index)
    {
        if (!IsValidEntry(OctTreeDataEntries[index]))
            continue;

        const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox = *OctTreeBase->GetEntryBBox(index);
        xcore::tRGBA aabbColour = colour;
        if (CustomDebugDraw(debugOverlay, bbox, OctTreeDataEntries[index], aabbColour))
        {
            // DrawBox takes the box's centre (as the transform) and half its extent.
            const rw::math::vpu::Vector3 halfExtent = (bbox.Max() - bbox.Min()) * 0.5f;
            const rw::math::vpu::Vector3 centre = bbox.Min() + halfExtent;
            rw::math::vpu::Matrix44Affine mat(rw::math::vpu::GetMatrix44Affine_Identity());
            mat.WAxis() = centre;
            debugOverlay.DrawBox(mat, halfExtent, aabbColour, aabbColour, 1);
        }
    }
}

/**
  \brief Lets a derived tree skip an entry in DebugDraw or change its colour. This one draws every
         entry in the given colour.
  \param debugOverlay  Where DebugDraw draws.
  \param bbox          The entry's box.
  \param entry         The entry.
  \param colour        The colour to draw it in (may be changed).
  \return              Whether to draw the entry: true.
*/
// 0x828F48D0: <Audio::tEmitterVolume *,512>
// 0x829C7BA8: <Challenge::tLivingWorldSpawnData,256>
// 0x829C7E30: <ChallengeRuntime::cActivity *,256>
// 0x83093358: <const pegasus::tTriggerInstance *,256>
template <typename T, int NUMNODES>
bool cManagedOctTree<T, NUMNODES>::CustomDebugDraw(Debug::DebugOverlay &debugOverlay, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const T &entry, xcore::tRGBA &colour) const
#line 576
{
    return true;
}

} // namespace Sk8

#endif // TRIGGER_MANAGEDOCTTREE_H
