// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EventSys pipes: trees of tagged groups and data items that serialize into one buffer (the
/// form EventSys data is loaded in), and the processors that walk them.

#ifndef EVENTSYS_RUNTIME_COMMON_EVENTSYSPIPE_H
#define EVENTSYS_RUNTIME_COMMON_EVENTSYSPIPE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"

namespace EventSys {
namespace Pipe {

class GroupResolverData;

/// Tags are four-character codes; an indexed tag holds a 16-bit index in place of the last two
/// characters, which are two spaces in the type's code.
enum
{
    kNoIndex = -1,          ///< Index() of an unindexed tag; "no index" for DataGroupTag and the Locate functions.
    kTagPadding = 0x2020    ///< The two spaces that end an unindexed tag.
};

/**
  \brief One data item of a group: a tagged block of fCount units (fSize bytes) that is embedded
  in the serialized buffer or held by pointer, and written to serialization section fSection.
*/
class Data
{
    // Group builds, embeds and resolves its data items through the private members.
    friend class Group;

    unsigned int fTag;
    unsigned int fIndexed : 1;
    unsigned int fEmbedded : 1;
    unsigned int fAllocated : 1;
    unsigned int fSection : 5;
    unsigned int fSize : 24;
    unsigned int fCount;

    // The data: by pointer, or (embedded) fOffset bytes after this item.
    union
    {
        void *fPointer;
        unsigned int fOffset;
    };

    /// An embedded item whose data starts \a offset bytes after it.
    Data(unsigned int offset)
    {
        fOffset = offset;
        fEmbedded = 1;
    }

    Data(const Data &src, void *srcData);

public:
    Data(const void *data, unsigned int size, unsigned int count, unsigned int type, unsigned int index, unsigned int section);

    Data(const Data &src);

    ~Data();

    Data *ConstCast() const;

    bool IsIndexed() const;

    bool IsConst() const;

    unsigned int Tag() const;

    unsigned int Type() const;

    unsigned int Index() const;

    void EndianPrepareMembers();

    void EndianUnprepareMembers();

    unsigned int DataSize() const;

    unsigned int DataCount() const;

    unsigned int DataUnitSize() const;

    const void *GetDataConst() const;

    void *GetDataMutable() const;

    void SetDataSection(unsigned int);

    unsigned int GetDataSection() const
    {
        return fSection;
    }

    void ReplaceData(const void *data, unsigned int size, unsigned int count);

    void AdoptData(void *data, unsigned int size, unsigned int count, bool isConst);

    void SetDataCount(unsigned int newCount);

    bool operator==(const Data &d) const
    {
        return fTag == d.fTag;
    }

    bool operator<(unsigned int) const;

    bool operator<(const Data &d) const
    {
        return fTag < d.fTag;
    }

private:
    static void *operator new(unsigned int size, void *location)
    {
        return location;
    }

public:
    static void *operator new(unsigned int);

private:
    void ResolveOffsets(const GroupResolverData &resolverData) const;
};

/**
  \brief A node of a pipe: a tagged container of child groups and data items. They share one
  array, the groups first and the data after them, that is allocated or (embedded) sits fOffset
  16-byte entries after the group in the serialized buffer.
*/
class Group
{
public:
    /// Options for Serialize.
    struct SerializationControls
    {
        unsigned int fSuppressDuplicates;
        unsigned int fAlign[2];
    };

    /**
      \brief Visitor for ProcessDepthFirst / ProcessBreadthFirst: called for every group and data
      item; it can have the walk skip a group's data or its child groups.
    */
    class Processor
    {
        bool mSkipData;
        bool mSkipGroups;

    public:
        Processor()
            : mSkipData(false),
              mSkipGroups(false)
        {
        }

        virtual ~Processor()
        {
        }

        /// Called when the walk enters \a g. \return  true.
        virtual bool StartGroup(const Group *g)
        {
            return true;
        }

        /// Called for each data item \a d of \a g. \return  true.
        virtual bool ProcessData(const Group *g, const Data *d)
        {
            return true;
        }

        /// Called when the walk leaves \a g.
        virtual void EndGroup(const Group *g)
        {
        }

        /// Skips the data of the group being started.
        void SkipData()
        {
            mSkipData = true;
        }

        void SkipGroups();

        /// \return  Whether SkipData was called since the last check (and clears the request).
        bool CheckSkipData()
        {
            bool skip = mSkipData;
            mSkipData = false;
            return skip;
        }

        /// \return  Whether SkipGroups was called since the last check (and clears the request).
        bool CheckSkipGroups()
        {
            bool skip = mSkipGroups;
            mSkipGroups = false;
            return skip;
        }
    };

private:
    unsigned int fTag;
    unsigned int fIndexed : 1;
    unsigned int fEmbedded : 1;
    unsigned int fAllocated : 1;
    unsigned int fDataSorted : 1;
    unsigned int fGroupSorted : 1;
    unsigned int fGroupCount : 27;
    unsigned int fDataCount;

    // The child array: by pointer, or (embedded) fOffset 16-byte entries after this group.
    union
    {
        void *fPointer;
        unsigned int fOffset;
    };

    Group(const Group &src, unsigned int offset);

public:
    Group(unsigned int type, unsigned int index);

    Group(const Group &src);

    ~Group();

    Group *ConstCast() const;

    void Reset();

    unsigned int Serialize(void *buffer, unsigned int &headerSize, unsigned int sectionSizes[32], const Group::SerializationControls &sc) const;

    unsigned int SerializedMaximumSize() const;

    static const Group *Deserialize(unsigned int numParts, const unsigned int *dataLengths, const void **serializedData, unsigned int deltaAddress);

    static const Group *Deserialize(const void *serializedData, bool resolveOffsets, unsigned int deltaAddress);

    bool IsIndexed() const;

    bool IsConst() const;

    bool IsDataSorted() const;

    bool IsGroupSorted() const;

    unsigned int Tag() const;

    unsigned int Type() const;

    unsigned int Index() const;

    void EndianPrepareMembers();

    void EndianUnprepareMembers();

    unsigned int GroupCount() const;

    unsigned int GroupCountType(unsigned int type) const;

    unsigned int GroupFindFirstUnusedIndex(unsigned int type) const;

    unsigned int GroupFindLastUnusedIndex(unsigned int type) const;

    const Group *GroupBegin() const;

    const Group *GroupEnd() const;

    const Group *GroupLocate(unsigned int type, unsigned int index) const;

    const Group *GroupLocateFirst(unsigned int type, unsigned int baseIndex, unsigned int maxIndex) const;

    const Group *GroupLocateTag(unsigned int typeIndexTag) const;

    Group *GroupLocateMutable(unsigned int type, unsigned int index);

    Group *GroupLocateFirstMutable(unsigned int type, unsigned int baseIndex, unsigned int maxIndex);

    const Group *GroupAdd(const Group *addGroup);

    Group *GroupAdd(unsigned int newGroupType, unsigned int newGroupIndex);

    const Group *GroupAddClone(const Group *addGroup);

    void GroupReindex(const Group *g, unsigned int newIndex);

    void GroupSort();

    void GroupErase(const Group *);

    void GroupErase(const Group *first, const Group *last);

    unsigned int DataCount() const;

    unsigned int DataCountType(unsigned int type) const;

    unsigned int DataFindFirstUnusedIndex(unsigned int type) const;

    unsigned int DataFindLastUnusedIndex(unsigned int type) const;

    const Data *DataBegin() const;

    const Data *DataEnd() const;

    const Data *DataLocate(unsigned int type, unsigned int index) const;

    const Data *DataLocateFirst(unsigned int type, unsigned int baseIndex, unsigned int maxIndex) const;

    const Data *DataLocateTag(unsigned int typeIndexTag) const;

    Data *DataLocateMutable(unsigned int type, unsigned int index);

    Data *DataLocateFirstMutable(unsigned int type, unsigned int baseIndex, unsigned int maxIndex);

    const Data *DataAdd(const Data *addData);

    Data *DataAdd(const void *data, unsigned int size, unsigned int count, unsigned int type, unsigned int index, unsigned int section);

    const Data *DataAddClone(const Data *addData);

    void DataReindex(const Data *d, unsigned int newIndex);

    void DataSort();

    void DataErase(const Data *);

    void DataErase(const Data *first, const Data *last);

    void ProcessDepthFirst(Group::Processor &p) const;

    void ProcessBreadthFirst(Group::Processor &p) const;

    static void *operator new(unsigned int size, void *location)
    {
        return location;
    }

    static void *operator new(unsigned int size)
    {
        return ::operator new(size);
    }

    bool operator==(const Group &g) const
    {
        return fTag == g.fTag;
    }

    bool operator<(unsigned int) const;

    bool operator<(const Group &g) const
    {
        return fTag < g.fTag;
    }

    const void *FetchContentBuffer(unsigned int &bytes) const;

    void ReplaceContentBuffer(const void *buffer) const;

private:
    unsigned int MeasureSerialized(unsigned int &dataBytes) const;

    unsigned int InternalSerializeHeaders(Group *header, unsigned int offset, const Group::SerializationControls &sc) const;

    unsigned int InternalSerializeData(char *secstart, char *datastart, unsigned int section, unsigned int alignTo, bool shared) const;

    void ResolveOffsets(const GroupResolverData &resolverData) const;

    Group *AllocGroup();

    Data *AllocData();

    void CleanArray();

    const void *GetArray() const;
};

/// Processor that sorts the child groups and the data of every group it visits.
class GroupRecursiveSort : public Group::Processor
{
public:
    virtual bool StartGroup(const Group *g);
};

/// Turns the offsets of a deserialized pipe (numParts sections, relocated by fDeltaAddress) back
/// into pointers.
class GroupResolverData
{
    unsigned int fNumParts;
    const unsigned int *fSizes;
    const void **fPointers;
    unsigned int fDeltaAddress;

public:
    GroupResolverData(unsigned int numParts, const unsigned int *sizes, const void **pointers, unsigned int deltaAddress);

    void *ConvertOffsetToPointer(const void *basePtr, unsigned int offset, void *pointer) const;
};

/// The shape Data and Group share (a tag and three words), to search either array by tag.
struct TagStruct
{
    unsigned int tag;
    unsigned int data[3];
};

void SetGroupDataMemoryType(int memtype);

void DataGroupEncodeTag(unsigned int tag, bool indexed, char *str);

unsigned int DataGroupDecodeTag(const char *str);

void PrintData(const Data *d, int depth);

void PrintGroup(const Group *g, int depth);

void RecursivePrintGroup(const Group *group, int depth);

bool RecursiveCompareGroup(const Group *a, const Group *b);

Group *RecursiveCloneGroup(const Group *src);

/// \return  The tag of \a type with \a index in its last two characters (\a type for kNoIndex).
// 0x8371EA58
inline unsigned int DataGroupTag(unsigned int type, unsigned int index)
{
    return (index == kNoIndex) ? type : ((type & 0xFFFF0000) | index);
}

/// \return  The index of an indexed tag.
// 0x8371EA70
inline unsigned int DataGroupIndex(unsigned int tag)
{
    return tag & 0xFFFF;
}

/// \return  The type of an indexed tag (its index replaced by the two spaces).
// 0x8371EA78
inline unsigned int DataGroupType(unsigned int tag)
{
    return (tag & 0xFFFF0000) | kTagPadding;
}

// 0x8371EA88
inline bool Data::IsIndexed() const
{
    return fIndexed;
}

// 0x8371EA98
inline bool Data::IsConst() const
{
    return !fAllocated;
}

// 0x8371EAA8
inline unsigned int Data::Tag() const
{
    return fTag;
}

// 0x8371EAB0
inline unsigned int Data::Type() const
{
    return fIndexed ? DataGroupType(fTag) : fTag;
}

// 0x8371EAD0
inline unsigned int Data::Index() const
{
    return fIndexed ? DataGroupIndex(fTag) : kNoIndex;
}

// 0x8371EAF0
inline unsigned int Data::DataSize() const
{
    return fSize;
}

// 0x8371EB00
inline unsigned int Data::DataCount() const
{
    return fCount;
}

// 0x8371EB08
inline const void *Data::GetDataConst() const
{
    if (fEmbedded)
        return reinterpret_cast<const char *>(this) + fOffset;
    return fPointer;
}

// 0x8371EB30 (#line: the original header has this function on line 589, its assert on 591)
#line 589
inline void *Data::GetDataMutable() const
{
    XCORE_ASSERT(fAllocated && !fEmbedded);
    return fPointer;
}

// 0x8371EB98
inline bool Group::IsIndexed() const
{
    return fIndexed;
}

// 0x8371EBA8
inline bool Group::IsConst() const
{
    return !fAllocated;
}

// 0x8371EBB8
inline unsigned int Group::Tag() const
{
    return fTag;
}

// 0x8371EBC0
inline unsigned int Group::Type() const
{
    return fIndexed ? DataGroupType(fTag) : fTag;
}

// 0x8371EBE0
inline unsigned int Group::Index() const
{
    return fIndexed ? DataGroupIndex(fTag) : kNoIndex;
}

// 0x8371EC00
inline unsigned int Group::GroupCount() const
{
    return fGroupCount;
}

// 0x83723510
inline const Group *Group::GroupBegin() const
{
    if (fEmbedded)
        return this + fOffset;
    return static_cast<const Group *>(fPointer);
}

// 0x83723538
inline const Group *Group::GroupEnd() const
{
    return GroupBegin() + fGroupCount;
}

// 0x83727538
inline const Group *Group::GroupLocate(unsigned int type, unsigned int index) const
{
    return GroupLocateTag(DataGroupTag(type, index));
}

// 0x8371EC10
inline unsigned int Group::DataCount() const
{
    return fDataCount;
}

// 0x83723570
inline const Data *Group::DataBegin() const
{
    // The data items follow the child groups in the same array.
    return reinterpret_cast<const Data *>(GroupEnd());
}

// 0x837235A8
inline const Data *Group::DataEnd() const
{
    return DataBegin() + fDataCount;
}

// 0x83727550
inline const Data *Group::DataLocate(unsigned int type, unsigned int index) const
{
    return DataLocateTag(DataGroupTag(type, index));
}

} // namespace Pipe
} // namespace EventSys

#endif // EVENTSYS_RUNTIME_COMMON_EVENTSYSPIPE_H
