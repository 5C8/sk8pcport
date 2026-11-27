// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EventSys pipes: building, searching and sorting trees of tagged groups and data items,
/// serializing them into one buffer and resolving a loaded buffer, and printing, comparing and
/// cloning them.
///
/// Asserts report __LINE__: the #line directives in front of them give them the line numbers of
/// the shipped file.

#include "eventsyspipe.h"

#include "eventsysinternal.h"
#include "user/eventsysuserinclude.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// The memory type SetGroupDataMemoryType was given (stored only).
static int gGroupDataMemoryType;

/**
  \brief memcpy that also copies correctly when the destination lies less than numbytes above
  the source (memcpy would overwrite source bytes before reading them).
  \param dest      Where to copy to.
  \param src       Where to copy from.
  \param numbytes  Number of bytes.
*/
// 0x837201D8
static void OverlappCopy(void *dest, const void *src, unsigned int numbytes)
{
    int distance = static_cast<char *>(dest) - static_cast<const char *>(src);
    if (distance > 0 && static_cast<int>(numbytes) > distance)
    {
        // Copy back to front in chunks of the distance, so no chunk overlaps its source; the
        // remainder at the front is copied last.
        int remaining = numbytes;
        do
        {
            remaining -= distance;
            memcpy(static_cast<char *>(dest) + remaining, static_cast<const char *>(src) + remaining, distance);
        }
        while (remaining >= distance);
        numbytes = remaining;
    }

    memcpy(dest, src, numbytes);
}

namespace EventSys {
namespace Pipe {

/**
  \brief Sets up the resolution of a loaded pipe.
  \param numParts      Number of parts the pipe was loaded in.
  \param sizes         Size of each part in bytes.
  \param pointers      Where each part was loaded.
  \param deltaAddress  Relocation of a pipe whose offsets are already pointers (0: resolve
                       offsets through the parts).
*/
// 0x83720248
GroupResolverData::GroupResolverData(unsigned int numParts, const unsigned int *sizes, const void **pointers, unsigned int deltaAddress)
    : fNumParts(numParts),
      fSizes(sizes),
      fPointers(pointers),
      fDeltaAddress(deltaAddress)
{
}

/**
  \brief Turns a stored offset back into a pointer.
  \param basePtr  The item the offset counts from.
  \param offset   The offset, in bytes.
  \param pointer  The stored value read as a pointer (used when relocating by fDeltaAddress).
  \return         The pointer.
*/
// 0x83720260
void *GroupResolverData::ConvertOffsetToPointer(const void *basePtr, unsigned int offset, void *pointer) const
{
    if (fDeltaAddress == 0)
    {
        // The offset counts from basePtr through the parts as if they were laid end to end: find
        // the part it falls in.
        unsigned int position = static_cast<const char *>(basePtr) - static_cast<const char *>(fPointers[0]) + offset;
        unsigned int p;
        for (p = 0; p + 1 < fNumParts; ++p)
        {
            if (position < fSizes[p])
                break;
            position -= fSizes[p];
        }
#line 71
        XCORE_ASSERT(fPointers[p] != 0);
        return const_cast<char *>(static_cast<const char *>(fPointers[p])) + position;
    }

    // A pipe relocated as a whole: its pointers move by the delta.
    return (pointer != NULL) ? static_cast<char *>(pointer) + fDeltaAddress : NULL;
}

/**
  \brief Records the memory type for group data.
  \param memtype  The memory type.
*/
// 0x83720320
void SetGroupDataMemoryType(int memtype)
{
    gGroupDataMemoryType = memtype;
}

/**
  \brief qsort comparison of two groups by tag.
  \return  -1, 0 or 1 as the first tag is less than, equal to or greater than the second.
*/
// 0x83720330
static int GroupCompare(const void *a, const void *b)
{
    const Group &groupA = *static_cast<const Group *>(a);
    const Group &groupB = *static_cast<const Group *>(b);
    if (groupA < groupB)
        return -1;
    return (groupA == groupB) ? 0 : 1;
}

/**
  \brief qsort comparison of two data items by tag.
  \return  -1, 0 or 1 as the first tag is less than, equal to or greater than the second.
*/
// 0x83720360
static int DataCompare(const void *a, const void *b)
{
    const Data &dataA = *static_cast<const Data *>(a);
    const Data &dataB = *static_cast<const Data *>(b);
    if (dataA < dataB)
        return -1;
    return (dataA == dataB) ? 0 : 1;
}

/**
  \brief Writes a tag as text: "{tttt}", or "{tt####}" for an indexed tag (its two type
  characters and its index in four hex digits).
  \param tag      The tag.
  \param indexed  Whether the tag is indexed.
  \param str      The buffer (at least 9 characters).
*/
// 0x83720390
void DataGroupEncodeTag(unsigned int tag, bool indexed, char *str)
{
    *str++ = '{';

    unsigned int value;
    unsigned int numChars;
    if (indexed)
    {
        value = tag >> 16;
        numChars = 2;
    }
    else
    {
        value = tag;
        numChars = 4;
    }

    // Most significant character first.
    do
    {
        --numChars;
        *str++ = static_cast<char>(value >> (numChars * 8));
    }
    while (numChars != 0);

    if (indexed)
    {
        sprintf(str, "%04x", DataGroupIndex(tag));
        str += 4;
    }

    str[0] = '}';
    str[1] = '\0';
}

/**
  \brief Reads a tag written by DataGroupEncodeTag ("{tttt}", "{tt####}"; "{tttt####}" puts the
  index in place of the last two characters).
  \param str  The text.
  \return     The tag, 0 if the text is not a tag.
*/
// 0x83720430
unsigned int DataGroupDecodeTag(const char *str)
{
    unsigned int tag = 0;
    if (strlen(str) > 5 && str[0] == '{' && (str[5] == '}' || str[7] == '}' || str[9] == '}'))
    {
        const char *p = str + 1;
        unsigned int type = *p++ << 24;
        type |= *p++ << 16;
        if (str[7] != '}')
        {
            type |= *p++ << 8;
            type |= *p++;
        }
        else
        {
            // Two characters and an index: the type ends in the two spaces.
            type |= kTagPadding;
        }

        unsigned int index = 0;
        while (*p != '}')
        {
            const char c = *p++;
#line 176
            XCORE_ASSERT_MSG((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'), "Invalid tag index `%s`\n", str);
            index = index * 16 + ((c > '9') ? c - 'a' + 10 : c - '0');
        }

        // No index digits after the type: an unindexed tag.
        if (p - str <= 6)
            index = kNoIndex;
        tag = DataGroupTag(type, index);
    }

    return tag;
}

/**
  \brief Binary search of an array of groups or data items sorted by tag.
  \param tagarray  In: the array. Out: the first entry with the tag; when there is none, the
                   first entry with a greater tag (or the end of the array).
  \param length    Number of entries.
  \param tag       The tag to find.
  \return          The tag of the entry tagarray is left at, 0 at the end of the array.
*/
// 0x837205B8
static unsigned int SearchTagArray(const TagStruct *&tagarray, unsigned int length, unsigned int tag)
{
    if (length != 0)
    {
        const TagStruct *first = tagarray;
        unsigned int count = length;
        do
        {
            unsigned int half = count >> 1;
            const TagStruct *pivot = first + half;
            const unsigned int pivotTag = pivot->tag;
            if (pivotTag > tag)
            {
                count = half;
            }
            else if (pivotTag < tag)
            {
                first = pivot + 1;
                count -= half + 1;
            }
            else
            {
#line 225
                XCORE_ASSERT(pivotTag == tag);

                // Several entries can have the tag: back up to the first of them.
                while (half != 0 && first[half - 1].tag == tag)
                    --half;
                tagarray = first + half;
                return tagarray->tag;
            }
        }
        while (count != 0);

        unsigned int index = first - tagarray;
        if (index < length)
        {
            if (first->tag < tag)
                ++index;
            tagarray += index;
            if (index < length)
            {
#line 246
                XCORE_ASSERT(tagarray->tag > tag);
                return tagarray->tag;
            }
        }
        else
        {
            tagarray = first;
        }
    }

    return 0;
}

/// SearchTagArray over data items.
// 0x83720700
static unsigned int SearchTagArray(const Data *&dataarray, unsigned int length, unsigned int tag)
{
    return SearchTagArray(reinterpret_cast<const TagStruct *&>(dataarray), length, tag);
}

/// SearchTagArray over groups.
// 0x83720708
static unsigned int SearchTagArray(const Group *&grouparray, unsigned int length, unsigned int tag)
{
    return SearchTagArray(reinterpret_cast<const TagStruct *&>(grouparray), length, tag);
}

/**
  \brief Copies a data item: an allocated item's copy allocates its own copy of the data, a
  constant item's copy points at the same data.
  \param src  The item to copy.
*/
// 0x83720710
Data::Data(const Data &src)
    : fTag(src.fTag),
      fIndexed(src.fIndexed),
      fEmbedded(0),
      fAllocated(src.fAllocated),
      fSection(src.fSection),
      fSize(src.fSize),
      fCount(src.fCount)
{
    fPointer = NULL;
    if (fAllocated)
    {
        fPointer = Internal::Allocator->Alloc(fSize, "Data");
        memcpy(fPointer, src.fPointer, fSize);
    }
    else
    {
        fPointer = const_cast<void *>(src.GetDataConst());
    }
}

/**
  \brief Creates an allocated data item holding a copy of the data.
  \param data     The data (NULL: left uninitialized).
  \param size     Its size in bytes (less than 2^24).
  \param count    Number of units in it.
  \param type     The item's type: four characters; an indexed type starts with a lower case
                  letter and ends in two spaces.
  \param index    The index (kNoIndex: unindexed; less than 0x10000).
  \param section  The serialization section to write it to (0-31).
*/
// 0x83720810
Data::Data(const void *data, unsigned int size, unsigned int count, unsigned int type, unsigned int index, unsigned int section)
    : fTag(DataGroupTag(type, index)),
      fIndexed(index != kNoIndex),
      fEmbedded(0),
      fAllocated(1),
      fSection(section),
      fSize(size),
      fCount(count)
{
    fPointer = NULL;
#line 303
    XCORE_ASSERT(size < (1<<24));

    const char firstChar = static_cast<char>(type >> 24);
    if (fIndexed)
    {
#line 311
        XCORE_ASSERT_MSG(type != 0, "Data type must not be zero.");
        XCORE_ASSERT_MSG((type & 0xFFFF) == kTagPadding, "Indexed Data types must have two spaces in the least significant 16-bits.");
        XCORE_ASSERT_MSG(firstChar >= 'a' && firstChar <= 'z', "Indexed Data types must start with a lower case letter.");
        XCORE_ASSERT_MSG(index < 0x10000, "Index for indexed Data is too large.");
    }
    else
    {
#line 318
        XCORE_ASSERT_MSG(type != 0, "Data type must not be zero.");
        XCORE_ASSERT_MSG((type & 0xFFFF) != kTagPadding, "Non-indexed Data types must not have two spaces in the least significant 16-bits.");
        XCORE_ASSERT_MSG(firstChar < 'a' || firstChar > 'z', "Non-indexed Data types must not start with a lower case letter.");
    }

    fPointer = Internal::Allocator->Alloc(fSize, "Data");
    if (data != NULL)
        memcpy(fPointer, data, fSize);
}

/**
  \brief Frees the data of an allocated item.
*/
// 0x83720A28
Data::~Data()
{
    if (fAllocated && fPointer != NULL)
        Internal::Allocator->Free(fPointer, fSize, "Data");
}

/**
  \brief Gives write access to an item that may be modified.
  \return  This item, NULL if it is constant.
*/
// 0x83720A70
Data *Data::ConstCast() const
{
    if (IsConst())
        return NULL;
    return const_cast<Data *>(this);
}

/**
  \brief Replaces the item's data with a copy of new data, reallocating when the new data is
  larger or more than 256 bytes smaller than the old.
  \param data   The new data.
  \param size   Its size in bytes.
  \param count  Number of units in it.
*/
// 0x83720A90
void Data::ReplaceData(const void *data, unsigned int size, unsigned int count)
{
#line 354
    XCORE_ASSERT(!fEmbedded);
    if (fSize < size || fSize - size > 0x100)
    {
        if (fAllocated && fPointer != NULL)
            Internal::Allocator->Free(fPointer, fSize, "Data");
        fAllocated = 1;
        fPointer = Internal::Allocator->Alloc(size, "Data");
    }

    memcpy(fPointer, data, size);
    fCount = count;
    fSize = size;
}

/**
  \brief Points the item at a buffer, freeing its previous data.
  \param data     The buffer.
  \param size     Its size in bytes.
  \param count    Number of units in it.
  \param isConst  Stored as fAllocated, so true makes the item own (and free) the buffer, the
                  opposite of what the name says (as shipped; nothing calls this).
*/
// 0x83720B80
void Data::AdoptData(void *data, unsigned int size, unsigned int count, bool isConst)
{
    if (fAllocated && fPointer != NULL)
        Internal::Allocator->Free(fPointer, fSize, "Data");

    fPointer = data;
    fCount = count;
    fEmbedded = 0;
    fAllocated = isConst;
    fSize = size;
}

/**
  \brief Sets the number of units in the data.
  \param newCount  The count.
*/
// 0x83720C10
void Data::SetDataCount(unsigned int newCount)
{
    fCount = newCount;
}

/**
  \brief Serialization: the header of an item whose data is written elsewhere.
  \param src      The item.
  \param srcData  Its data (stored only when the item has data).
*/
// 0x83720C18
Data::Data(const Data &src, void *srcData)
    : fTag(src.fTag),
      fIndexed(src.fIndexed),
      fEmbedded(0),
      fAllocated(0),
      fSection(src.fSection),
      fSize(src.fSize),
      fCount(src.fCount)
{
    if (fSize != 0)
        fPointer = srcData;
    else
        fPointer = NULL;
}

/**
  \brief Turns the item's stored data offset into a pointer.
  \param resolverData  The loaded parts.
*/
// 0x83720C88
void Data::ResolveOffsets(const GroupResolverData &resolverData) const
{
    Data *self = const_cast<Data *>(this);
    self->fPointer = resolverData.ConvertOffsetToPointer(this, fOffset, fPointer);
    self->fEmbedded = 0;
}

/**
  \brief Copies a constant group: the copy refers to the same array of children.
  \param src  The group (must be constant).
*/
// 0x83723948
Group::Group(const Group &src)
    : fTag(src.fTag),
      fIndexed(src.fIndexed),
      fEmbedded(0),
      fAllocated(src.fAllocated),
      fDataSorted(src.fDataSorted),
      fGroupSorted(src.fGroupSorted),
      fGroupCount(src.fGroupCount),
      fDataCount(src.fDataCount)
{
    fPointer = NULL;
#line 427
    XCORE_ASSERT(!fAllocated);
    fPointer = const_cast<Group *>(src.GroupBegin());
}

/**
  \brief Creates an empty allocated group.
  \param type   The group's type (see Data's constructor).
  \param index  The index (kNoIndex: unindexed; less than 0x10000).
*/
// 0x83720CD8
Group::Group(unsigned int type, unsigned int index)
    : fTag(DataGroupTag(type, index)),
      fIndexed(index != kNoIndex),
      fEmbedded(0),
      fAllocated(1),
      fDataSorted(1),
      fGroupSorted(1),
      fGroupCount(0),
      fDataCount(0)
{
    fPointer = NULL;
#line 441
    XCORE_ASSERT_MSG(!fIndexed || index < 0x10000, "Index for indexed Group is too large.");
}

/**
  \brief Destroys the children and frees the array of an allocated group.
*/
// 0x837278A8
void Group::Reset()
{
    if (fAllocated && fPointer != NULL)
    {
        const unsigned int arrayBytes = (fGroupCount + fDataCount) * sizeof(Group);
        DataErase(DataBegin(), DataEnd());
        GroupErase(GroupBegin(), GroupEnd());
        Internal::Allocator->Free(fPointer, arrayBytes, "Group");
#line 451
        XCORE_ASSERT(fGroupCount==0);
        XCORE_ASSERT(fDataCount==0);
        fPointer = NULL;
    }
}

/**
  \brief Destroys the children and frees the array of an allocated group.
*/
// 0x837279F0
Group::~Group()
{
    if (fAllocated && fPointer != NULL)
    {
        const unsigned int arrayBytes = (fGroupCount + fDataCount) * sizeof(Group);
        DataErase(DataBegin(), DataEnd());
        GroupErase(GroupBegin(), GroupEnd());
        Internal::Allocator->Free(fPointer, arrayBytes, "Group");
    }
}

/**
  \brief Gives write access to a group that may be modified.
  \return  This group, NULL if it is constant.
*/
// 0x83720D88
Group *Group::ConstCast() const
{
    if (IsConst())
        return NULL;
    return const_cast<Group *>(this);
}

/**
  \brief The size of a buffer Serialize can write this group into.
  \return  Bytes.
*/
// 0x83727B18
unsigned int Group::SerializedMaximumSize() const
{
    // 480 bytes of slack on top of the measured (256-byte rounded) data.
    unsigned int dataBytes = 480;
    const unsigned int headerCount = MeasureSerialized(dataBytes);
    return ((headerCount + 15) & ~15u) * sizeof(Group) + dataBytes;
}

/**
  \brief Writes the group tree into one buffer: the headers of all groups and data items
  (padded to 256 bytes), then the data, section by section.
  \param buffer        The buffer (SerializedMaximumSize bytes).
  \param headerSize    Out: bytes of headers.
  \param sectionSizes  Out: bytes of each of the 32 sections (padded to the next section's
                       alignment).
  \param sc            The options: per section, two alignment bits (fAlign[0], fAlign[1]) and
                       whether duplicates may be shared (fSuppressDuplicates).
  \return              Bytes written.
*/
// 0x83727B58
unsigned int Group::Serialize(void *buffer, unsigned int &headerSize, unsigned int sectionSizes[32], const Group::SerializationControls &sc) const
{
    // Section alignment by the section's bits in fAlign[0] and fAlign[1].
    static const unsigned int alignments[2][2] = { { 4, 16 }, { 32, 64 } };

    // The root header first, its array at entry 1.
    Group *headers = static_cast<Group *>(buffer);
    headerSize = ((InternalSerializeHeaders(headers, 1, sc) + 15) & ~15u) * sizeof(Group);

    char *sectionStart = static_cast<char *>(buffer) + headerSize;
    for (unsigned int section = 0; section < 32; ++section)
    {
        const unsigned int alignTo = alignments[(sc.fAlign[0] >> section) & 1][(sc.fAlign[1] >> section) & 1];
        sectionSizes[section] = headers->InternalSerializeData(sectionStart, sectionStart, section, alignTo,
                                                               ((1 << section) & sc.fSuppressDuplicates) != 0);
        if (section < 31)
        {
            const unsigned int nextAlignment = alignments[(sc.fAlign[0] >> (section + 1)) & 1][(sc.fAlign[1] >> (section + 1)) & 1];
            sectionSizes[section] = (sectionSizes[section] + nextAlignment - 1) & ~(nextAlignment - 1);
        }
        sectionStart += sectionSizes[section];
    }

    return sectionStart - static_cast<char *>(buffer);
}

/**
  \brief Gets the root of a pipe loaded in one piece.
  \param serializedData  The loaded buffer.
  \param resolveOffsets  Whether its offsets still have to be turned into pointers.
  \param deltaAddress    Relocation, for a buffer whose offsets are already pointers.
  \return                The root group.
*/
// 0x8372A628
const Group *Group::Deserialize(const void *serializedData, bool resolveOffsets, unsigned int deltaAddress)
{
    if (resolveOffsets)
    {
        // One part, larger than any offset.
        const unsigned int kLargeNumberOfBytes = 0x40000000;
        GroupResolverData resolverData(1, &kLargeNumberOfBytes, &serializedData, deltaAddress);
        const Group *root = static_cast<const Group *>(serializedData);
        root->ResolveOffsets(resolverData);
        return root;
    }

    return static_cast<const Group *>(serializedData);
}

/**
  \brief Resolves a pipe loaded in parts and gets its root.
  \param numParts        Number of parts.
  \param dataLengths     Size of each part.
  \param serializedData  Where each part was loaded (the root is at the start of the first).
  \param deltaAddress    Relocation, for parts whose offsets are already pointers.
  \return                The root group.
*/
// 0x83727C60
const Group *Group::Deserialize(unsigned int numParts, const unsigned int *dataLengths, const void **serializedData, unsigned int deltaAddress)
{
#line 542
    XCORE_ASSERT(numParts > 0);
    const Group *root = static_cast<const Group *>(serializedData[0]);
    GroupResolverData resolverData(numParts, dataLengths, serializedData, deltaAddress);
    root->ResolveOffsets(resolverData);
    return root;
}

/**
  \brief Counts the child groups of a type.
  \param type  The type.
  \return      Number of child groups with that type (any index).
*/
// 0x83723A38
unsigned int Group::GroupCountType(unsigned int type) const
{
    unsigned int count = 0;
    for (const Group *g = GroupBegin(); g != GroupEnd(); ++g)
    {
        if (g->Type() == type)
            ++count;
    }
    return count;
}

/**
  \brief Finds the lowest index from 1 up that no child group of a type has.
  \param type  The type.
  \return      The index.
*/
// 0x83727CC8
unsigned int Group::GroupFindFirstUnusedIndex(unsigned int type) const
{
    unsigned int index = 1;
    while (GroupLocate(type, index) != GroupEnd())
        ++index;
    return index;
}

/**
  \brief Finds the highest index from 0xFFFF down that no child group of a type has.
  \param type  The type.
  \return      The index.
*/
// 0x83727D28
unsigned int Group::GroupFindLastUnusedIndex(unsigned int type) const
{
    unsigned int index = 0xFFFF;
    while (GroupLocate(type, index) != GroupEnd())
        --index;
    return index;
}

/**
  \brief Finds the first child group of a type in an index range (the groups must be sorted).
  \param type       The type.
  \param baseIndex  Lowest index (kNoIndex: the unindexed group of the type).
  \param maxIndex   Highest index.
  \return           The group, GroupEnd() if there is none.
*/
// 0x83723AC0
const Group *Group::GroupLocateFirst(unsigned int type, unsigned int baseIndex, unsigned int maxIndex) const
{
#line 583
    XCORE_ASSERT(fGroupSorted);
    const Group *result = GroupBegin();
    if (result != NULL)
    {
        if (baseIndex == kNoIndex)
        {
            if (SearchTagArray(result, fGroupCount, type) != type)
                return GroupEnd();
        }
        else
        {
            const unsigned int tag = SearchTagArray(result, fGroupCount, DataGroupTag(type, baseIndex));
            if (DataGroupType(tag) != type || DataGroupIndex(tag) > maxIndex)
                return GroupEnd();
        }
    }
    return result;
}

/**
  \brief Finds the child group with a tag (binary search when sorted, else linear).
  \param typeIndexTag  The tag (type and index).
  \return              The group, GroupEnd() if there is none.
*/
// 0x83723BB8
const Group *Group::GroupLocateTag(unsigned int typeIndexTag) const
{
    const Group *result = GroupBegin();
    if (result != NULL)
    {
        if (fGroupSorted)
        {
            if (SearchTagArray(result, fGroupCount, typeIndexTag) != typeIndexTag)
                return GroupEnd();
        }
        else
        {
            for (const Group *end = GroupEnd(); result < end; ++result)
            {
                if (result->fTag == typeIndexTag)
                    break;
            }
        }
    }
    return result;
}

/**
  \brief Finds a child group to modify.
  \param type   The type.
  \param index  The index (kNoIndex: unindexed).
  \return       The group (NULL if it is constant), GroupEnd() if there is none.
*/
// 0x83727D90
Group *Group::GroupLocateMutable(unsigned int type, unsigned int index)
{
#line 632
    XCORE_ASSERT(!this->IsConst());
    const Group *g = GroupLocate(type, index);
    if (g != GroupEnd())
        return g->ConstCast();
    return const_cast<Group *>(GroupEnd());
}

/**
  \brief GroupLocateFirst for a group to modify.
  \return  The group (NULL if it is constant), GroupEnd() if there is none.
*/
// 0x83723CA8
Group *Group::GroupLocateFirstMutable(unsigned int type, unsigned int baseIndex, unsigned int maxIndex)
{
#line 641
    XCORE_ASSERT(!this->IsConst());
    const Group *g = GroupLocateFirst(type, baseIndex, maxIndex);
    if (g != GroupEnd())
        return g->ConstCast();
    return const_cast<Group *>(GroupEnd());
}

/**
  \brief Adds an empty child group.
  \param newGroupType   Its type.
  \param newGroupIndex  Its index (kNoIndex: unindexed).
  \return               The new group.
*/
// 0x83723D78
Group *Group::GroupAdd(unsigned int newGroupType, unsigned int newGroupIndex)
{
#line 651
    XCORE_ASSERT(!this->IsConst());
    return new (AllocGroup()) Group(newGroupType, newGroupIndex);
}

/**
  \brief Adds a reference to a constant group as a child (its children are not copied).
  \param addGroup  The group.
  \return          The new child.
*/
// 0x83723DF0
const Group *Group::GroupAdd(const Group *addGroup)
{
#line 660
    XCORE_ASSERT(!this->IsConst());
    XCORE_ASSERT(addGroup->IsConst());
    return new (AllocGroup()) Group(*addGroup);
}

/**
  \brief Adds a deep copy of a group (all its children and data copied) as a child.
  \param addGroup  The group (may be a child of this group).
  \return          The new child.
*/
// 0x83727E68
const Group *Group::GroupAddClone(const Group *addGroup)
{
#line 670
    XCORE_ASSERT(!this->IsConst());
    const unsigned int tag = addGroup->Tag();
    const unsigned int index = addGroup->Index();

    // AllocGroup reallocates the array: remember where a child of this group sits in it.
    int childIndex = -1;
    if (GroupBegin() <= addGroup && addGroup < GroupEnd())
        childIndex = addGroup - GroupBegin();

    Group *clone = new (AllocGroup()) Group(tag, index);
    if (childIndex >= 0)
        addGroup = GroupBegin() + childIndex;

    for (const Group *g = addGroup->GroupBegin(); g != addGroup->GroupEnd(); ++g)
        clone->GroupAddClone(g);
    for (const Data *d = addGroup->DataBegin(); d != addGroup->DataEnd(); ++d)
        clone->DataAddClone(d);
    return clone;
}

/**
  \brief Changes the index of an indexed child group (the groups are then no longer sorted).
  \param g         The group.
  \param newIndex  Its new index.
*/
// 0x83723E88
void Group::GroupReindex(const Group *g, unsigned int newIndex)
{
#line 699
    XCORE_ASSERT(!this->IsConst() && !g->IsConst());
    XCORE_ASSERT((g >= this->GroupBegin()) && (g <= this->GroupEnd()));
    XCORE_ASSERT(g->fIndexed);
    Group *child = g->ConstCast();
    child->fTag = DataGroupTag(DataGroupType(child->fTag), newIndex);
    fGroupSorted = 0;
}

/**
  \brief Sorts the child groups by tag, unless they are sorted.
*/
// 0x83723FB8
void Group::GroupSort()
{
#line 711
    XCORE_ASSERT(!this->IsConst());
    if (!fGroupSorted)
    {
        if (fGroupCount > 1)
            qsort(const_cast<Group *>(GroupBegin()), fGroupCount, sizeof(Group), GroupCompare);
        fGroupSorted = 1;
    }
}

/**
  \brief Destroys a range of child groups and closes the gap in the array.
  \param first  The first group (NULL: nothing is erased).
  \param last   The group after the last.
*/
// 0x83724068
void Group::GroupErase(const Group *first, const Group *last)
{
#line 727
    XCORE_ASSERT(!this->IsConst());
    if (first != NULL)
    {
        for (const Group *g = first; g < last; ++g)
            const_cast<Group *>(g)->~Group();

        // Move the following groups and the data down.
        const unsigned int bytesAfter = reinterpret_cast<const char *>(GroupBegin() + fGroupCount + fDataCount) - reinterpret_cast<const char *>(last);
        if (bytesAfter != 0)
            OverlappCopy(const_cast<Group *>(first), last, bytesAfter);
        fGroupCount -= last - first;
    }
}

/**
  \brief Counts the data items of a type.
  \param type  The type.
  \return      Number of items with that type (any index).
*/
// 0x83724148
unsigned int Group::DataCountType(unsigned int type) const
{
    unsigned int count = 0;
    for (const Data *d = DataBegin(); d != DataEnd(); ++d)
    {
        if (d->Type() == type)
            ++count;
    }
    return count;
}

/**
  \brief Finds the lowest index from 1 up that no data item of a type has.
  \param type  The type.
  \return      The index.
*/
// 0x83728090
unsigned int Group::DataFindFirstUnusedIndex(unsigned int type) const
{
    unsigned int index = 1;
    while (DataLocate(type, index) != DataEnd())
        ++index;
    return index;
}

/**
  \brief Finds the highest index from 0xFFFF down that no data item of a type has.
  \param type  The type.
  \return      The index.
*/
// 0x837280F0
unsigned int Group::DataFindLastUnusedIndex(unsigned int type) const
{
    unsigned int index = 0xFFFF;
    while (DataLocate(type, index) != DataEnd())
        --index;
    return index;
}

/**
  \brief Finds the first data item of a type in an index range (the data must be sorted).
  \param type       The type.
  \param baseIndex  Lowest index (kNoIndex: the unindexed item of the type).
  \param maxIndex   Highest index.
  \return           The item, DataEnd() if there is none.
*/
// 0x837241D0
const Data *Group::DataLocateFirst(unsigned int type, unsigned int baseIndex, unsigned int maxIndex) const
{
#line 781
    XCORE_ASSERT(fDataSorted);
    const Data *result = DataBegin();
    if (result != NULL)
    {
        if (baseIndex == kNoIndex)
        {
            if (SearchTagArray(result, fDataCount, type) != type)
                return DataEnd();
        }
        else
        {
            const unsigned int tag = SearchTagArray(result, fDataCount, DataGroupTag(type, baseIndex));
            if (DataGroupType(tag) != type || DataGroupIndex(tag) > maxIndex)
                return DataEnd();
        }
    }
    return result;
}

/**
  \brief Finds the data item with a tag (binary search when sorted, else linear).
  \param typeIndexTag  The tag (type and index).
  \return              The item, DataEnd() if there is none.
*/
// 0x837242E0
const Data *Group::DataLocateTag(unsigned int typeIndexTag) const
{
    const Data *result = DataBegin();
    if (result != NULL)
    {
        if (fDataSorted)
        {
            if (SearchTagArray(result, fDataCount, typeIndexTag) != typeIndexTag)
                return DataEnd();
        }
        else
        {
            for (const Data *end = DataEnd(); result < end; ++result)
            {
                if (result->fTag == typeIndexTag)
                    break;
            }
        }
    }
    return result;
}

/**
  \brief Finds a data item to modify.
  \param type   The type.
  \param index  The index (kNoIndex: unindexed).
  \return       The item (NULL if it is constant), DataEnd() if there is none.
*/
// 0x83728158
Data *Group::DataLocateMutable(unsigned int type, unsigned int index)
{
#line 828
    XCORE_ASSERT(!this->IsConst());
    const Data *d = DataLocate(type, index);
    if (d != DataEnd())
        return d->ConstCast();
    return const_cast<Data *>(DataEnd());
}

/**
  \brief DataLocateFirst for an item to modify.
  \return  The item (NULL if it is constant), DataEnd() if there is none.
*/
// 0x837243F8
Data *Group::DataLocateFirstMutable(unsigned int type, unsigned int baseIndex, unsigned int maxIndex)
{
#line 836
    XCORE_ASSERT(!this->IsConst());
    const Data *d = DataLocateFirst(type, baseIndex, maxIndex);
    if (d != DataEnd())
        return d->ConstCast();
    return const_cast<Data *>(DataEnd());
}

/**
  \brief Adds an allocated data item holding a copy of the data (see Data's constructor).
  \return  The new item.
*/
// 0x837244D0
Data *Group::DataAdd(const void *data, unsigned int size, unsigned int count, unsigned int type, unsigned int index, unsigned int section)
{
#line 846
    XCORE_ASSERT(!this->IsConst());
    return new (AllocData()) Data(data, size, count, type, index, section);
}

/**
  \brief Adds a reference to a constant data item (its data is not copied).
  \param addData  The item.
  \return         The new item.
*/
// 0x83724568
const Data *Group::DataAdd(const Data *addData)
{
#line 855
    XCORE_ASSERT(!this->IsConst());
    XCORE_ASSERT(addData->IsConst());
    return new (AllocData()) Data(*addData);
}

/**
  \brief Adds an allocated copy of a data item.
  \param addData  The item.
  \return         The new item.
*/
// 0x83724600
const Data *Group::DataAddClone(const Data *addData)
{
#line 865
    XCORE_ASSERT(!this->IsConst());
    const void *data = addData->GetDataConst();
    const unsigned int size = addData->DataSize();
    const unsigned int count = addData->DataCount();
    const unsigned int type = addData->Type();
    const unsigned int index = addData->Index();
    const unsigned int section = addData->GetDataSection();
    return new (AllocData()) Data(data, size, count, type, index, section);
}

/**
  \brief Changes the index of an indexed data item (the data is then no longer sorted).
  \param d         The item.
  \param newIndex  Its new index.
*/
// 0x837246E0
void Group::DataReindex(const Data *d, unsigned int newIndex)
{
#line 881
    XCORE_ASSERT(!this->IsConst() && !d->IsConst());
    XCORE_ASSERT((d >= this->DataBegin()) && (d <= this->DataEnd()));
    XCORE_ASSERT(d->fIndexed);
    Data *item = d->ConstCast();
    item->fTag = DataGroupTag(DataGroupType(item->fTag), newIndex);
    fDataSorted = 0;
}

/**
  \brief Sorts the data items by tag, unless they are sorted.
*/
// 0x83724828
void Group::DataSort()
{
    if (!fDataSorted)
    {
        if (fDataCount > 1)
            qsort(const_cast<Data *>(DataBegin()), fDataCount, sizeof(Data), DataCompare);
        fDataSorted = 1;
    }
}

/**
  \brief Destroys a range of data items and closes the gap in the array.
  \param first  The first item (NULL: nothing is erased).
  \param last   The item after the last.
*/
// 0x837248A8
void Group::DataErase(const Data *first, const Data *last)
{
#line 906
    XCORE_ASSERT(!this->IsConst());
    if (first != NULL)
    {
        for (const Data *d = first; d < last; ++d)
            const_cast<Data *>(d)->~Data();

        // Move the following items down (the data is the end of the array).
        const unsigned int bytesAfter = reinterpret_cast<const char *>(GroupBegin() + fGroupCount + fDataCount) - reinterpret_cast<const char *>(last);
        if (bytesAfter != 0)
            memcpy(const_cast<Data *>(first), last, bytesAfter);
        fDataCount -= last - first;
    }
}

/**
  \brief Walks the tree depth first: StartGroup, the child groups (recursively), the data, then
  EndGroup; the processor can stop the walk of the groups or the data.
  \param p  The processor.
*/
// 0x837249D0
void Group::ProcessDepthFirst(Group::Processor &p) const
{
    bool proceed = p.StartGroup(this);
    if (proceed)
    {
        for (unsigned int i = 0; i < GroupCount() && !p.CheckSkipGroups(); ++i)
            GroupBegin()[i].ProcessDepthFirst(p);
    }

    for (unsigned int i = 0; proceed && !p.CheckSkipData() && i < DataCount(); ++i)
        proceed = p.ProcessData(this, DataBegin() + i);

    p.EndGroup(this);
}

/**
  \brief Walks the tree breadth first: StartGroup, the data, the child groups (recursively),
  then EndGroup; the processor can stop the walk of the data or the groups.
  \param p  The processor.
*/
// 0x83724AE8
void Group::ProcessBreadthFirst(Group::Processor &p) const
{
    bool proceed = p.StartGroup(this);
    for (unsigned int i = 0; proceed && !p.CheckSkipData() && i < DataCount(); ++i)
        proceed = p.ProcessData(this, DataBegin() + i);

    if (proceed)
    {
        for (unsigned int i = 0; !p.CheckSkipGroups() && i < GroupCount(); ++i)
            GroupBegin()[i].ProcessBreadthFirst(p);
    }

    p.EndGroup(this);
}

/**
  \brief Gets the array of child groups and data items.
  \param bytes  Out: its size.
  \return       The array (or, for an embedded group, its offset).
*/
// 0x83720E38
const void *Group::FetchContentBuffer(unsigned int &bytes) const
{
    bytes = (fGroupCount + fDataCount) * sizeof(Group);
    return fPointer;
}

/**
  \brief Replaces the pointer to the array of child groups and data items.
  \param buffer  The new array.
*/
// 0x83720E58
void Group::ReplaceContentBuffer(const void *buffer) const
{
    const_cast<Group *>(this)->fPointer = const_cast<void *>(buffer);
}

/**
  \brief Turns the stored offsets of this group and everything below it into pointers.
  \param resolverData  The loaded parts.
*/
// 0x83724C00
void Group::ResolveOffsets(const GroupResolverData &resolverData) const
{
    // The array offset counts 16-byte entries.
    Group *self = const_cast<Group *>(this);
    self->fPointer = resolverData.ConvertOffsetToPointer(this, fOffset * sizeof(Group), fPointer);
    self->fEmbedded = 0;

    for (const Group *g = GroupBegin(); g != GroupEnd(); ++g)
        g->ResolveOffsets(resolverData);
    for (const Data *d = DataBegin(); d != DataEnd(); ++d)
        d->ResolveOffsets(resolverData);
}

/**
  \brief Measures the tree for SerializedMaximumSize.
  \param dataBytes  In/out: the data bytes, each item rounded up to 256 bytes, are added to it.
  \return           Number of headers (with some slack for every child group).
*/
// 0x83724D08
unsigned int Group::MeasureSerialized(unsigned int &dataBytes) const
{
    unsigned int headerCount = fDataCount + 1;
    for (const Group *g = GroupBegin(); g != GroupEnd(); ++g)
        headerCount += g->MeasureSerialized(dataBytes) + 14;
    for (const Data *d = DataBegin(); d != DataEnd(); ++d)
        dataBytes += (d->DataSize() + 255) & ~255u;
    return headerCount;
}

/**
  \brief Writes the headers of this group and everything below it: the group's own header, the
  headers of its data items after those of its child groups, then each child group's subtree.
  \param header  Where this group's header goes.
  \param offset  Entries from the header to its array of children.
  \param sc      The serialization options.
  \return        Entries from the header to the end of what was written.
*/
// 0x83724DF8
unsigned int Group::InternalSerializeHeaders(Group *header, unsigned int offset, const Group::SerializationControls &sc) const
{
    new (header) Group(*this, offset);

    // The data items' headers follow those of the child groups; until InternalSerializeData
    // writes the data, they point at the items' own data.
    unsigned int dataEntry = offset + fGroupCount;
    for (const Data *d = DataBegin(); d < DataEnd(); ++d, ++dataEntry)
        new (reinterpret_cast<Data *>(&header[dataEntry])) Data(*d, d->ConstCast()->GetDataMutable());

    // Each child's subtree goes after everything written so far; its offset counts from its
    // own header.
    unsigned int end = offset + fGroupCount + fDataCount;
    unsigned int childEntry = offset;
    for (const Group *g = GroupBegin(); g < GroupEnd(); ++g, ++childEntry)
        end = g->InternalSerializeHeaders(header + childEntry, end - childEntry, sc) + childEntry;
    return end;
}

/**
  \brief Writes the data of one section for this group and everything below it, and stores in
  each data header the offset from the header to its data.
  \param secstart   Start of the section.
  \param datastart  Where to write.
  \param section    The section.
  \param alignTo    Alignment of each item (a power of 2).
  \param shared     Whether duplicates may be shared (not used).
  \return           Bytes written.
*/
// 0x83725030
unsigned int Group::InternalSerializeData(char *secstart, char *datastart, unsigned int section, unsigned int alignTo, bool shared) const
{
    char *dataPointer = datastart;
    const Group *groupBegin = GroupBegin();
    const Group *groupEnd = groupBegin + fGroupCount;
    const Data *dataBegin = DataBegin();
    const Data *dataEnd = dataBegin + fDataCount;
    for (const Data *d = dataBegin; d < dataEnd; ++d)
    {
        if (d->GetDataSection() == section && d->DataSize() != 0)
        {
            dataPointer = reinterpret_cast<char *>((reinterpret_cast<unsigned int>(dataPointer) + alignTo - 1) & ~(alignTo - 1));
            memcpy(dataPointer, d->GetDataConst(), d->DataSize());

            // The header now holds its data embedded, fOffset bytes after itself.
            Data *item = const_cast<Data *>(d);
            item->fOffset = dataPointer - reinterpret_cast<const char *>(d);
            item->fEmbedded = 1;
            dataPointer += d->DataSize();
        }
    }

    for (const Group *g = groupBegin; g < groupEnd; ++g)
        dataPointer += g->InternalSerializeData(secstart, dataPointer, section, alignTo, shared);
    return dataPointer - datastart;
}

/**
  \brief Serialization: the header of a group whose array is written offset entries after it.
  \param src     The group.
  \param offset  Entries from the header to the array.
*/
// 0x83720E60
Group::Group(const Group &src, unsigned int offset)
    : fTag(src.fTag),
      fIndexed(src.fIndexed),
      fEmbedded(1),
      fAllocated(0),
      fDataSorted(src.fDataSorted),
      fGroupSorted(src.fGroupSorted),
      fGroupCount(src.fGroupCount),
      fDataCount(src.fDataCount)
{
    fOffset = offset;
}

/**
  \brief Makes room for one more child group after the others (the data moves up one entry);
  the groups are then no longer sorted.
  \return  Where the new group goes.
*/
// 0x83720EC8
Group *Group::AllocGroup()
{
#line 1074
    XCORE_ASSERT(!this->IsConst());
    if (fPointer == NULL)
    {
        fPointer = Internal::Allocator->Alloc(sizeof(Group), "Group");
    }
    else
    {
        const unsigned int arrayBytes = (fGroupCount + fDataCount) * sizeof(Group);
        void *newArray = Internal::Allocator->Alloc(arrayBytes + sizeof(Group), "Group");
        memcpy(newArray, fPointer, arrayBytes);
        Internal::Allocator->Free(fPointer, arrayBytes, "Group");
        fPointer = newArray;
    }

    Group *newGroup = static_cast<Group *>(fPointer) + fGroupCount;
    if (fDataCount != 0)
        OverlappCopy(newGroup + 1, newGroup, fDataCount * sizeof(Data));
    fGroupSorted = 0;
    ++fGroupCount;
    return newGroup;
}

/**
  \brief Makes room for one more data item at the end of the array; the data is then no longer
  sorted.
  \return  Where the new item goes.
*/
// 0x83720FF0
Data *Group::AllocData()
{
#line 1104
    XCORE_ASSERT(!this->IsConst());
    const unsigned int arrayBytes = (fGroupCount + fDataCount) * sizeof(Group);
    if (fPointer == NULL)
    {
        fPointer = Internal::Allocator->Alloc(sizeof(Data), "Group");
    }
    else
    {
        void *newArray = Internal::Allocator->Alloc(arrayBytes + sizeof(Data), "Group");
        memcpy(newArray, fPointer, arrayBytes);
        Internal::Allocator->Free(fPointer, arrayBytes, "Group");
        fPointer = newArray;
    }

    fDataSorted = 0;
    ++fDataCount;
    return reinterpret_cast<Data *>(static_cast<char *>(fPointer) + arrayBytes);
}

/**
  \brief Does nothing.
*/
// 0x837210F8
void Group::CleanArray()
{
}

/**
  \return  The array of child groups and data items.
*/
// 0x83721100
const void *Group::GetArray() const
{
    return GroupBegin();
}

/**
  \brief Prints a data item: its type, index, count, size and a hash of its data.
  \param d      The item.
  \param depth  Indentation.
*/
// 0x83721128
void PrintData(const Data *d, int depth)
{
    char prefix[32];
    int i;
    for (i = 0; i < depth; ++i)
        prefix[i] = ' ';
    prefix[i] = '\0';

    // The type's characters, least significant first, control characters as spaces.
    char c[4];
    unsigned int type = d->Type();
    for (i = 0; i < 4; ++i)
    {
        c[i] = static_cast<char>(type);
        if (c[i] < ' ')
            c[i] = ' ';
        type >>= 8;
    }

    const Hash32 crc(d->GetDataConst(), d->DataSize());
    Sk8::EventSysPrint("%s Data<<`%c%c%c%c`, idx=%5d, cnt=%8d, indexed=%1d, size=%8d, crc=0x%4x>>\n",
                       prefix, c[3], c[2], c[1], c[0], d->Index(), d->DataCount(), d->IsIndexed(), d->DataSize(), crc.Value);
}

/**
  \brief Prints a group: its type, index and numbers of data items and child groups.
  \param g      The group.
  \param depth  Indentation.
*/
// 0x83721278
void PrintGroup(const Group *g, int depth)
{
    char prefix[32];
    int i;
    for (i = 0; i < depth; ++i)
        prefix[i] = ' ';
    prefix[i] = '\0';

    // The type's characters, least significant first, control characters as spaces.
    char c[4];
    unsigned int type = g->Type();
    for (i = 0; i < 4; ++i)
    {
        c[i] = static_cast<char>(type);
        if (c[i] < ' ')
            c[i] = ' ';
        type >>= 8;
    }

    Sk8::EventSysPrint("%sGroup[`%c%c%c%c`, idx=%5d, indexed=%1d, #data=%5d, #groups=%5d]\n",
                       prefix, c[3], c[2], c[1], c[0], g->Index(), g->IsIndexed(), g->DataCount(), g->GroupCount());
}

/**
  \brief Prints a group, its data items and, one level deeper, its child groups.
  \param group  The group.
  \param depth  Indentation.
*/
// 0x83725180
void RecursivePrintGroup(const Group *group, int depth)
{
    PrintGroup(group, depth);
    for (const Data *d = group->DataBegin(); d < group->DataEnd(); ++d)
        PrintData(d, depth);
    for (const Group *g = group->GroupBegin(); g < group->GroupEnd(); ++g)
        RecursivePrintGroup(g, depth + 1);
}

// Each difference RecursiveCompareGroup can find prints the two groups (and the two data items)
// and ends the comparison.
#define PIPE_GROUP_DIFFERENCE(condition)                        \
    if (condition)                                              \
    {                                                           \
        Sk8::EventSysPrint("Groups are different:\n");          \
        PrintGroup(a, 0);                                       \
        PrintGroup(b, 0);                                       \
        return false;                                           \
    }

#define PIPE_DATA_DIFFERENCE(condition)                         \
    if (condition)                                              \
    {                                                           \
        Sk8::EventSysPrint("Groups are different:\n");          \
        PrintGroup(a, 0);                                       \
        PrintData(dataA, 1);                                    \
        PrintGroup(b, 0);                                       \
        PrintData(dataB, 1);                                    \
        return false;                                           \
    }

/**
  \brief Compares two group trees: tags, counts, data items (tags, counts, sizes and bytes) and
  child groups, printing the first difference.
  \param a  One tree.
  \param b  The other.
  \return   Whether they are equal.
*/
// 0x83725250
bool RecursiveCompareGroup(const Group *a, const Group *b)
{
    PIPE_GROUP_DIFFERENCE(a->IsIndexed() != b->IsIndexed())
    PIPE_GROUP_DIFFERENCE(a->Type() != b->Type())
    PIPE_GROUP_DIFFERENCE(a->Index() != b->Index())
    PIPE_GROUP_DIFFERENCE(a->GroupCount() != b->GroupCount())
    PIPE_GROUP_DIFFERENCE(a->DataCount() != b->DataCount())

    // The data counts are equal, so the end of a is reached first (b's bound is checked with
    // <= as shipped).
    for (const Data *dataA = a->DataBegin(), *dataB = b->DataBegin(); dataA < a->DataEnd() && dataB <= b->DataEnd(); ++dataA, ++dataB)
    {
        PIPE_DATA_DIFFERENCE(dataA->IsIndexed() != dataB->IsIndexed())
        PIPE_DATA_DIFFERENCE(dataA->Type() != dataB->Type())
        PIPE_DATA_DIFFERENCE(dataA->Index() != dataB->Index())
        PIPE_DATA_DIFFERENCE(dataA->DataCount() != dataB->DataCount())
        PIPE_DATA_DIFFERENCE(dataA->DataSize() != dataB->DataSize())
        PIPE_DATA_DIFFERENCE(memcmp(dataA->GetDataConst(), dataB->GetDataConst(), dataA->DataSize()) != 0)
    }

    for (const Group *groupA = a->GroupBegin(), *groupB = b->GroupBegin(); groupA < a->GroupEnd() && groupB < b->GroupEnd(); ++groupA, ++groupB)
    {
        if (!RecursiveCompareGroup(groupA, groupB))
            return false;
    }
    return true;
}

#undef PIPE_GROUP_DIFFERENCE
#undef PIPE_DATA_DIFFERENCE

/**
  \brief Sorts the child groups and the data of a group that may be modified.
  \param g  The group.
  \return   true: the walk goes on.
*/
// 0x837257D0
bool GroupRecursiveSort::StartGroup(const Group *g)
{
    Group *sortable = g->ConstCast();
    if (sortable != NULL)
    {
        sortable->GroupSort();
        sortable->DataSort();
    }
    return true;
}

/**
  \brief Makes an allocated deep copy of a group tree.
  \param src  The tree.
  \return     The copy (new).
*/
// 0x83728238
Group *RecursiveCloneGroup(const Group *src)
{
    Group *clone = new Group(src->Type(), src->Index());
    for (const Group *g = src->GroupBegin(); g != src->GroupEnd(); ++g)
        clone->GroupAddClone(g);
    for (const Data *d = src->DataBegin(); d != src->DataEnd(); ++d)
        clone->DataAddClone(d);
    return clone;
}

} // namespace Pipe
} // namespace EventSys
