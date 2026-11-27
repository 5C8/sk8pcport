// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The attribute hash table of AttribSys: HashMap (open addressing, keyed by attribute key) of
/// Nodes, whose values are held in place, by pointer, as an offset into a layout or static data
/// block, or as an Array.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of locals are reconstructions; parameter names follow the Skate 2 PDB's AttribSys).
/// The types were in generated/attribsys/codegen.h (generator); they moved here unchanged.

#ifndef ATTRIBSYS_RUNTIME_COMMON_ATTRIBHASHMAP_H
#define ATTRIBSYS_RUNTIME_COMMON_ATTRIBHASHMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>
#include <new>

#include "attribsys/runtime/attribsys.h"
#include "attribsys/runtime/vechashmap.h"

namespace Attrib {

class Collection;
class Node;

// The static data block of a collection's class (attribcollection.cpp).
void *GetCollectionStaticData(const Collection *c);

/// Allocation, growth and indexing of the HashMap tables.
class HashMapTablePolicy
{
public:
    /// \return  A node table of bytes bytes from the attribute allocator ("Attrib::HashMapTable").
    // 0x830E52C8
    static void *Alloc(unsigned int bytes) { return Attrib::Alloc(bytes, "Attrib::HashMapTable"); }

    /// Frees a node table allocated with Alloc (bytes: its size).
    // 0x830E5328
    static void Free(void *ptr, unsigned int bytes) { Attrib::Free(ptr, bytes, "Attrib::HashMapTable"); }

    /// \return  The number of nodes of a table for count entries.
    // 0x830E5390
    static unsigned int TableSize(unsigned int count) { return AdjustHashTableSize(count); }

    /// \return  1 for a table not made yet, else a quarter more than tableSize, rounded up to a
    ///          multiple of 4.
    // 0x830E5398
    static unsigned int GrowRequest(unsigned int tableSize, bool)
    {
        if (tableSize == 0)
            return 1;
        return ((int)(tableSize * 20) / 16 + 3) & ~3;
    }

    /// \return  The home node of key: the low 32 bits of key rotated left by keyShift
    ///          (RotateNTo32), modulo tableSize.
    // 0x830E57D8
    static unsigned int KeyIndex(unsigned __int64 key, unsigned int tableSize, unsigned int keyShift)
    {
        return RotateNTo32(key, keyShift) % tableSize;
    }

    /// \return  index wrapped around the end of the table.
    // 0x830E53C8
    static unsigned int WrapIndex(unsigned int index, unsigned int tableSize, unsigned int)
    {
        return index % tableSize;
    }
};

/// A variable-length array attribute value: a header (allocated and used element counts, element
/// size, type index and padding) followed by the elements. Elements of a type with no size are
/// references: the array holds pointers that the type's handler retains and releases. Bit 15 of
/// mEncodedTypePad puts 8 bytes of padding after the header (16-byte aligned elements).
class Array
{
    class avoid_warning;
    unsigned short mAlloc;
    unsigned short mCount;
    unsigned short mSize;
    unsigned short mEncodedTypePad;

    /// \return  The first element (after the header and its padding).
    // 0x830EA7A0
    unsigned char *BasePointer() const
    {
        return (unsigned char *)this + GetPad() + sizeof(Array);
    }

    /// \return  The address byteOffset bytes into the elements.
    // 0x830EA7B8
    void *Data(unsigned int byteOffset) const
    {
        return BasePointer() + byteOffset;
    }

public:
    // 0x830F2A88
    void SetTypeIndex(unsigned short index)
    {
        mEncodedTypePad = (unsigned short)((mEncodedTypePad & 0x8000) | index);
    }

    /// \return  Whether the elements are references (a type with no size).
    // 0x830EA240
    bool IsReferences() const
    {
        return mSize == 0;
    }

    // 0x830EA250
    unsigned short GetTypeIndex() const
    {
        return (unsigned short)(mEncodedTypePad & 0x7FFF);
    }

    // 0x830EA260
    unsigned int GetTypeSize() const
    {
        return mSize;
    }

    /// \return  The bytes one element takes (a pointer for references).
    // 0x830F2AA0
    unsigned int GetElementSize() const
    {
        return mSize != 0 ? mSize : sizeof(void *);
    }

    /// \return  The bytes of the whole array: header, padding and the allocated elements.
    // 0x830F2F10
    unsigned int GetAlloc() const
    {
        return GetPad() + mAlloc * GetElementSize() + sizeof(Array);
    }

    // 0x830E3C20
    unsigned int GetCount() const
    {
        return mCount;
    }

    /// \return  The padding after the header: 8 when bit 15 is set, else 0.
    // 0x830EA268
    unsigned int GetPad() const
    {
        return (mEncodedTypePad >> 12) & 8;
    }

    // 0x830EA278
    const TypeDesc &GetTypeDesc() const
    {
        return Database::Get().GetIndexedTypeDesc(GetTypeIndex());
    }

    /**
      \brief Changes the number of used elements; new reference elements start out NULL.
      \param count  The new count (at most the allocated count).
      \return       false when count is more than the array has room for.
    */
    // 0x830EAAC8
    bool SetCount(unsigned int count)
    {
        if (count > mAlloc)
            return false;
        if (IsReferences())
        {
            for (unsigned int i = mCount; i < count; ++i)
                SetData(i, NULL);
        }
        mCount = (unsigned short)count;
        return true;
    }

    /// \return  Element index (the pointer itself for references), or NULL past the count.
    // 0x830EA7D0
    void *GetData(unsigned int index) const
    {
        if (index >= mCount)
            return NULL;
        if (mSize != 0)
            return Data(index * mSize);
        return *static_cast<void **>(Data(index * sizeof(void *)));
    }

    /**
      \brief Sets element index: copies value in (zeroes it for NULL), or for references releases
      the old pointer and retains value through the type's handler.
    */
    // 0x830EA828
    void SetData(unsigned int index, void *value)
    {
        if (mSize != 0)
        {
            if (value != NULL)
                memcpy(GetData(index), value, mSize);
            else
                memset(GetData(index), 0, mSize);
        }
        else
        {
            const TypeDesc &typeDesc = GetTypeDesc();
            ITypeHandler *handler = typeDesc.GetHandler();
            handler->Release(GetData(index));
            reinterpret_cast<void **>(BasePointer())[index] = handler->Retain(value);
        }
    }

    /// Sets element index to a copy of value (references: a clone made by the type's handler).
    // 0x830F2F40
    void CopyData(unsigned int index, void *value)
    {
        void *element = GetData(index);
        if (mSize != 0)
        {
            if (value != NULL)
                memcpy(element, value, mSize);
            else
                memset(element, 0, mSize);
        }
        else
        {
            ITypeHandler *handler = GetTypeDesc().GetHandler();
            handler->Release(element);
            reinterpret_cast<void **>(BasePointer())[index] = handler->Clone(value);
        }
    }

    /**
      \brief Makes an array of type t in place, in a block the caller sized.
      \param ptr        The block (NULL: nothing is made).
      \param t          The element type.
      \param count      Used elements.
      \param allocSize  Allocated elements.
      \return           The array, or NULL.
    */
    // 0x830EB438
    static Array *CreateInPlace(void *ptr, unsigned __int64 t, unsigned int count, unsigned int allocSize)
    {
        const TypeDesc &typeDesc = Database::Get().GetTypeDesc(t);
        if (ptr != NULL)
            return new (ptr) Array(typeDesc.GetSize(), count, allocSize, typeDesc.GetIndex(), typeDesc.GetSize() >= 16);
        return NULL;
    }

    static Array *Create(Array *);

    /**
      \brief Allocates an array of count elements of type t; the block is rounded up to whole
      64-byte cache lines and the room that leaves becomes extra capacity.
      \return  The array, or NULL when the allocation failed.
    */
    // 0x830F3BE0
    static Array *Create(unsigned __int64 t, unsigned int count)
    {
        const TypeDesc &typeDesc = Database::Get().GetTypeDesc(t);
        const unsigned int typeSize = typeDesc.GetSize();
        const unsigned short typeIndex = typeDesc.GetIndex();
        const unsigned int elementSize = typeSize != 0 ? typeSize : sizeof(void *);
        const unsigned int headerSize = typeSize < 16 ? 8 : 16;
        const unsigned int dataBytes = ((elementSize * count + headerSize + 63) & ~63) - headerSize;
        const unsigned int allocSize = dataBytes / elementSize;
        void *block = Alloc(allocSize * elementSize + headerSize, "Attrib::Array");
        if (block != NULL)
            return new (block) Array(typeSize, count, allocSize, typeIndex, typeSize >= 16);
        return NULL;
    }

    /// Releases the elements of an array made by Create and frees it.
    // 0x830F3CC0
    static void Destroy(Array *array)
    {
        const unsigned int bytes = array->GetAlloc();
        array->~Array();
        Free(array, bytes, "Attrib::Array");
    }

private:
    // not in the binary (inline)
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    /// The header; every element starts out zero (or NULL).
    // 0x830EAF18
    Array(unsigned int typesize, unsigned int count, unsigned int allocSize, unsigned int typeIndex, bool align16)
    {
        mAlloc = (unsigned short)allocSize;
        mCount = (unsigned short)count;
        mSize = (unsigned short)typesize;
        mEncodedTypePad = (unsigned short)(typeIndex | ((align16 && typesize != 0) ? 0x8000 : 0));
        for (unsigned int i = 0; i < count; ++i)
            SetData(i, NULL);
    }

    /// Releases reference elements through the type's handler.
    // 0x830F3050
    ~Array()
    {
        if (IsReferences())
        {
            ITypeHandler *handler = GetTypeDesc().GetHandler();
            void **elements = reinterpret_cast<void **>(BasePointer());
            for (unsigned int i = 0; i < mCount; ++i)
                handler->Release(elements[i]);
        }
    }
};

/// One attribute of a HashMap: key, value (in place, by pointer, as an Array or as an offset into
/// the class layout or static data), type index, search length and flags. An empty node points at
/// itself.
class Node
{
public:
    enum
    {
        kRelease = 1,
        kArray = 2,
        kInherited = 4,
        kLaidOut = 16,
        kStatic = 32,
        kByValue = 64,
    };

private:
    unsigned __int64 mKey;
    // the value, as its flags say: in place, by pointer, as an Array or as a layout offset
    // (the PDB puts all four at offset 8; the generator had written them one after another)
    union
    {
        void *mPtr;
        Array *mArray;
        unsigned int mValue;
        unsigned int mOffset;
    };
    unsigned short mTypeIndex;
    unsigned char mMax;
    unsigned char mFlags;

    // 0x830E5178
    bool GetFlag(unsigned int flag) const
    {
        return (mFlags & flag) != 0;
    }

    void SetFlag(unsigned int, bool);

public:
    // 0x830E5190
    static void *operator new(unsigned int, void *ptr)
    {
        return ptr;
    }

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    /**
      \brief An attribute node.
      \param key        Attribute key.
      \param type       Type key.
      \param ptr        The value (pointer, Array or in-place value).
      \param ptrIsRaw   ptr is an address: laid out and static values store it as an offset from
                        layoutptr.
      \param flags      Node flags.
      \param layoutptr  Base address of laid out / static values.
    */
    // 0x830E7770
    Node(unsigned __int64 key, unsigned __int64 type, void *ptr, bool ptrIsRaw, unsigned char flags, void *layoutptr)
        : mKey(key), mPtr(ptr)
    {
        mTypeIndex = Database::Get().GetTypeDesc(type).GetIndex();
        mFlags = flags;
        if (ptrIsRaw && ((flags & kLaidOut) != 0 || (flags & kStatic) != 0))
            mOffset = static_cast<unsigned char *>(ptr) - static_cast<unsigned char *>(layoutptr);
    }

    /// An empty node.
    // 0x830E5198
    Node() : mKey(0), mPtr(this), mTypeIndex(0), mMax(0), mFlags(0)
    {
    }

    bool operator==(unsigned __int64) const;

    bool operator==(const Node &) const;

    bool operator!=(unsigned __int64) const;

    bool operator!=(const Node &) const;

    bool operator<(unsigned __int64) const;

    bool operator<(const Node &) const;

    // 0x830F2AB8
    bool RequiresRelease() const { return GetFlag(kRelease); }

    // 0x830EA290
    bool IsArray() const { return GetFlag(kArray); }

    bool IsInherited() const;

    // 0x830E51B8
    bool IsLaidOut() const { return GetFlag(kLaidOut); }

    // 0x830E51C8
    bool IsStatic() const { return GetFlag(kStatic); }

    // 0x830EA2A0
    bool IsByValue() const { return GetFlag(kByValue); }

    /// Empties the node.
    // 0x830F2AC8
    void Invalidate()
    {
        mPtr = this;
        mKey = 0;
    }

    /// \return  Whether the node holds an attribute (laid out and static values never point at
    ///          the node, other values point elsewhere).
    // 0x830E51D8
    bool IsValid() const
    {
        return IsLaidOut() || IsStatic() || mPtr != this;
    }

    void *GetPointer(const void *, const Collection *) const;

    /**
      \brief The value's address.
      \param layoutptr  The collection's layout block (for laid out values).
      \param c          The collection (for static values: its class's static data).
    */
    // 0x830EA2B0
    void *GetPointer(void *layoutptr, const Collection *c) const
    {
        if (IsByValue())
            return const_cast<unsigned int *>(&mValue);
        if (IsLaidOut())
            return static_cast<unsigned char *>(layoutptr) + mOffset;
        if (IsStatic())
            return static_cast<unsigned char *>(GetCollectionStaticData(c)) + mOffset;
        return mPtr;
    }

    /// The Array of an array attribute (see GetPointer).
    // 0x830EA360
    Array *GetArray(void *layoutptr, const Collection *c) const
    {
        if (IsLaidOut())
            return reinterpret_cast<Array *>(static_cast<unsigned char *>(layoutptr) + mOffset);
        if (IsStatic())
            return reinterpret_cast<Array *>(static_cast<unsigned char *>(GetCollectionStaticData(c)) + mOffset);
        return mArray;
    }

    /// \return  The attribute key, 0 for an empty node.
    // 0x830E5210
    unsigned __int64 GetKey() const
    {
        return IsValid() ? mKey : 0;
    }

    unsigned __int64 GetType() const;

    /// \return  The element size of the value (0 for an empty node).
    // 0x830EA948
    unsigned int GetSize(void *layoutptr, const Collection *c) const
    {
        if (!IsValid())
            return 0;
        if (IsArray())
            return GetArray(layoutptr, c)->GetTypeSize();
        return GetTypeDesc().GetSize();
    }

    /// \return  The element count of the value (0 for an empty node, 1 for a single value).
    // 0x830EA3E8
    unsigned int GetCount(void *layoutptr, const Collection *c) const
    {
        if (!IsValid())
            return 0;
        if (IsArray())
            return GetArray(layoutptr, c)->GetCount();
        return 1;
    }

    // 0x830EA480
    const TypeDesc &GetTypeDesc() const
    {
        return Database::Get().GetIndexedTypeDesc(mTypeIndex);
    }

    /// \return  How far past this node the keys whose home node it is lie.
    // 0x830F2AD8
    unsigned int MaxSearch() const
    {
        return mMax;
    }

    // 0x830E5260
    void ResetSearchLength(unsigned int searchLen)
    {
        mMax = (unsigned char)searchLen;
    }

    /// Lengthens the search length to searchLen (never shortens it).
    // 0x830E5268
    void SetSearchLength(unsigned int searchLen)
    {
        const unsigned char length = (unsigned char)searchLen;
        mMax = mMax > length ? mMax : length;
    }

    /// Takes over src's attribute (not its search length) and empties src.
    // 0x830E5290
    void Move(Node &src)
    {
        mKey = src.mKey;
        mTypeIndex = src.mTypeIndex;
        mValue = src.mValue;
        mFlags = src.mFlags;
        src.mPtr = &src;
        src.mFlags = 0;
        src.mKey = 0;
    }
};

/// Open-addressed table of attribute nodes keyed by attribute key, reference counted: the attribute
/// table of a collection and the layout table of a class. A key lies at most MaxSearch nodes past
/// its home node (KeyIndex of the key rotated by mKeyShift); removing a key closes the gap
/// (UpdateSearchLength) as VecHashMap does.
class HashMap
{
public:
    enum
    {
        kWorstCollisionLimit = 16,
    };

    typedef HashMapTablePolicy _tablePolicy;
private:
    Node *mTable;
    unsigned short mTableSize;
    unsigned short mNumEntries;
    unsigned short mRefCount;
    unsigned char mWorstCollision;
    unsigned char mKeyShift;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    /**
      \brief A table for reservationSize attributes.
      \param keyShift  Rotation of the keys before they are hashed.
      \param exactFit  Make the table for exactly reservationSize keys (else with room to grow).
    */
    // 0x830E77F8
    HashMap(unsigned int reservationSize, unsigned int keyShift, bool exactFit)
        : mTable(NULL), mTableSize(0), mNumEntries(0), mRefCount(0), mWorstCollision(0), mKeyShift((unsigned char)keyShift)
    {
        if (reservationSize != 0)
        {
            if (!exactFit)
                reservationSize = _tablePolicy::GrowRequest(reservationSize - 1, false);
            RebuildTable(reservationSize);
        }
    }

    // 0x830E53E0
    ~HashMap()
    {
        if (mTable != NULL)
            _tablePolicy::Free(mTable, mTableSize * sizeof(Node));
    }

    // 0x830F2AE0
    bool ValidIndex(unsigned int index) const
    {
        return index < mTableSize && mTable[index].IsValid();
    }

    // 0x830F2B48
    unsigned __int64 GetKeyAtIndex(unsigned int index) const
    {
        return mTable[index].GetKey();
    }

    // 0x830F2BA0
    Node *GetNodeAtIndex(unsigned int index) const
    {
        return ValidIndex(index) ? &mTable[index] : NULL;
    }

    bool IsArrayAtIndex(unsigned int) const;

    // 0x830F2C20
    unsigned int Size() const
    {
        return mNumEntries;
    }

    /**
      \brief Adds an attribute (growing the table when it is full, and after the add when a chain
      got longer than kWorstCollisionLimit, unless exactFit).
      \return  false when the key is already in the table.
    */
    // 0x830E7890
    bool Add(unsigned __int64 key, unsigned __int64 type, void *ptr, bool ptrIsRaw, unsigned char flags, bool exactFit,
             void *layoutptr)
    {
        if (mNumEntries == mTableSize)
            RebuildTable(_tablePolicy::GrowRequest(mTableSize, false));

        const unsigned int tableSize = mTableSize;
        unsigned int searchLen = 0;
        const unsigned int targetIndex = _tablePolicy::KeyIndex(key, tableSize, mKeyShift);
        const unsigned int actualIndex = PreFlightAdd(key, targetIndex, searchLen);
        if (actualIndex >= tableSize)
            return false;

        new (&mTable[actualIndex]) Node(key, type, ptr, ptrIsRaw, flags, layoutptr);
        PostFlightAdd(targetIndex, searchLen);

        if (mWorstCollision > kWorstCollisionLimit && !exactFit)
            RebuildTable(_tablePolicy::GrowRequest(mTableSize, false));
        return true;
    }

    /**
      \brief Takes node's attribute out of the table.
      \param node                    The node (in this table).
      \param layoutptr               The collection's layout block.
      \param c                       The collection.
      \param maintainTableInvariant  Close the gap (keep every key within MaxSearch of its home
                                     node); false only resets the node's search length.
      \return                        The value's address (as GetPointer gave it).
    */
    // 0x830F3D48
    void *Remove(Node *node, void *layoutptr, const Collection *c, bool maintainTableInvariant)
    {
        const unsigned __int64 key = node->GetKey();
        void *data = node->GetPointer(layoutptr, c);
        node->Invalidate();
        --mNumEntries;
        if (maintainTableInvariant)
        {
            const unsigned int freeIndex = node - mTable;
            unsigned int index = UpdateSearchLength(_tablePolicy::KeyIndex(key, mTableSize, mKeyShift), freeIndex);
            while (index < mTableSize)
                index = UpdateSearchLength(index, index);
        }
        else
            node->ResetSearchLength(0);
        return data;
    }

    void *RemoveIndex(unsigned int, void *, const Collection *, bool &);

    /// \return  The node index of key, or the table size when it is not in the table.
    // 0x830F3128
    unsigned int FindIndex(unsigned __int64 key) const
    {
        if (mNumEntries == 0 || key == 0)
            return mTableSize;

        const unsigned int tableSize = mTableSize;
        unsigned int index = _tablePolicy::KeyIndex(key, tableSize, mKeyShift);
        const unsigned int maxSearch = mTable[index].MaxSearch();
        for (unsigned int i = 0; i < maxSearch; ++i)
        {
            if (mTable[index].GetKey() == key)
                break;
            index = _tablePolicy::WrapIndex(index + 1, tableSize, 0);
        }
        if (mTable[index].GetKey() != key)
            index = mTableSize;
        return index;
    }

    /// \return  The node of key, or NULL.
    // 0x830F3270
    Node *Find(unsigned __int64 key) const
    {
        if (key != 0)
        {
            const unsigned int index = FindIndex(key);
            if (ValidIndex(index))
                return &mTable[index];
        }
        return NULL;
    }

    /// \return  The first node index after startPoint that holds an attribute (the table size
    ///          when there is none).
    // 0x830F2C28
    unsigned int GetNextValidIndex(unsigned int startPoint) const
    {
        unsigned int index = startPoint + 1;
        while (index < mTableSize && !mTable[index].IsValid())
            ++index;
        return index;
    }

    /// Rehashes the attributes into a new table for requestedCount keys (0: nothing).
    // 0x830E6C28
    void RebuildTable(unsigned int requestedCount)
    {
        if (requestedCount == 0)
            return;

        const unsigned short tableSize = (unsigned short)_tablePolicy::TableSize(requestedCount);
        const unsigned int oldTableSize = mTableSize;
        Node *oldTable = mTable;
        mTableSize = tableSize;
        mNumEntries = 0;
        mWorstCollision = 0;

        mTable = new (_tablePolicy::Alloc(tableSize * sizeof(Node))) Node();
        for (unsigned int i = 1; i < mTableSize; ++i)
            new (&mTable[i]) Node();

        if (oldTable != NULL)
        {
            for (unsigned int i = 0; i < oldTableSize; ++i)
            {
                if (oldTable[i].IsValid())
                {
                    oldTable[i].ResetSearchLength(0);
                    Transfer(oldTable[i]);
                }
            }
            _tablePolicy::Free(oldTable, oldTableSize * sizeof(Node));
        }
    }

    // not in the binary (inline)
    void Reserve(unsigned int count)
    {
        if (mNumEntries < count)
            RebuildTable(count);
    }

    // 0x830E9440
    unsigned int Capacity() const
    {
        return mTableSize;
    }

    unsigned int Count() const;

    unsigned int WorstCollision() const;

    // 0x830F2C98
    unsigned int KeyShift() const
    {
        return mKeyShift;
    }

    /**
      \brief Counts the cache lines a lookup of key touches.
      \param key       The key.
      \param lineSize  log2 of the cache line size.
      \return          The number of distinct lines the probe for key reads (0 for an empty
                       table or key 0).
    */
    // 0x830F32E0
    unsigned int CountSearchCacheLines(unsigned __int64 key, unsigned int lineSize) const
    {
        unsigned int lineCount = 0;
        if (mNumEntries == 0 || key == 0)
            return 0;

        const unsigned int tableSize = mTableSize;
        unsigned int index = _tablePolicy::KeyIndex(key, tableSize, mKeyShift);
        unsigned int lastLine = 0;
        const unsigned int maxSearch = mTable[index].MaxSearch();
        unsigned int line = reinterpret_cast<unsigned int>(&mTable[index]) >> lineSize;
        if (line != lastLine)
        {
            lastLine = line;
            lineCount = 1;
        }
        for (unsigned int i = 0; i < maxSearch; ++i)
        {
            if (mTable[index].GetKey() == key)
                break;
            index = _tablePolicy::WrapIndex(index + 1, tableSize, 0);
            line = reinterpret_cast<unsigned int>(&mTable[index]) >> lineSize;
            if (line != lastLine)
            {
                lastLine = line;
                ++lineCount;
            }
        }
        return lineCount;
    }

    /// Forgets the entries before the table's last release (their data is released elsewhere).
    // 0x830EAC10
    void ClearForRelease()
    {
        mNumEntries = 0;
    }

    // 0x830E3C28
    void AddRef() const
    {
        ++const_cast<HashMap *>(this)->mRefCount;
    }

    /// Drops a reference. \return  true for the last one (the count is then 0).
    // 0x830E3C38
    bool Release() const
    {
        HashMap *self = const_cast<HashMap *>(this);
        if (mRefCount > 1)
        {
            --self->mRefCount;
            return false;
        }
        self->mRefCount = 0;
        return true;
    }

    // 0x830E5400
    unsigned int GetRefs() const
    {
        return mRefCount;
    }

    // 0x830E43B8
    bool IsReferenced() const
    {
        return mRefCount > 0;
    }

private:
    /// Adds src's attribute to the (rebuilt) table and empties src.
    // 0x830E5810
    void Transfer(Node &src)
    {
        unsigned int searchLen = 0;
        const unsigned int targetIndex = _tablePolicy::KeyIndex(src.GetKey(), mTableSize, mKeyShift);
        const unsigned int actualIndex = PreFlightAdd(src.GetKey(), targetIndex, searchLen);
        mTable[actualIndex].Move(src);
        PostFlightAdd(targetIndex, searchLen);
    }

    /**
      \brief One step of closing the gap a removal left at freeIndex: moves the last key of the
      chain of targetIndex (the chain running through freeIndex when the two are equal) into the
      gap and shortens that chain's MaxSearch.
      \return  The node the moved key left (the next gap), or an index past the table when no
               chain runs through the gap.
    */
    // 0x830F3410
    unsigned int UpdateSearchLength(unsigned int targetIndex, unsigned int freeIndex)
    {
        if (targetIndex == freeIndex)
        {
            if (mTable[freeIndex].MaxSearch() != 0)
                targetIndex = freeIndex;
            else
            {
                // Find the chain running through the free node: the first home node at most
                // mWorstCollision nodes back whose chain reaches it (none: nothing to close up).
                const unsigned int tableSize = mTableSize;
                unsigned int searchLen = mWorstCollision;
                targetIndex = _tablePolicy::WrapIndex(tableSize - searchLen + freeIndex, tableSize, 0);
                while (mTable[targetIndex].MaxSearch() < searchLen && searchLen != 0)
                {
                    --searchLen;
                    targetIndex = _tablePolicy::WrapIndex(targetIndex + 1, tableSize, 0);
                }
                if (searchLen == 0)
                    return (unsigned int)-1;
            }
        }

        // Move the last key of targetIndex's chain into the free node (lastIndex == freeIndex:
        // the free node was the chain's last).
        const unsigned int maxSearch = mTable[targetIndex].MaxSearch();
        const unsigned int lastIndex = _tablePolicy::WrapIndex(targetIndex + maxSearch, mTableSize, 0);
        if (freeIndex != lastIndex)
            mTable[freeIndex].Move(mTable[lastIndex]);

        // The chain now ends at its last remaining key.
        unsigned int newMaxSearch = 0;
        for (unsigned int i = 1; i < maxSearch; ++i)
        {
            const unsigned int index = _tablePolicy::WrapIndex(targetIndex + i, mTableSize, 0);
            if (_tablePolicy::KeyIndex(mTable[index].GetKey(), mTableSize, mKeyShift) == targetIndex)
                newMaxSearch = i;
        }
        mTable[targetIndex].ResetSearchLength(newMaxSearch);

        // One of the longest chains got shorter: the longest may now be shorter (never longer).
        const unsigned int oldWorstCollision = mWorstCollision;
        if (maxSearch == oldWorstCollision && mTable[freeIndex].MaxSearch() < oldWorstCollision && newMaxSearch < maxSearch)
        {
            const Node *node = mTable;
            mWorstCollision = 0;
            for (unsigned int i = 0; i < mTableSize && mWorstCollision < oldWorstCollision; ++i, ++node)
            {
                if (node->MaxSearch() > mWorstCollision)
                    mWorstCollision = (unsigned char)node->MaxSearch();
            }
        }
        return lastIndex;
    }

    /**
      \brief Probes from targetIndex to the first empty node.
      \param searchLen  Set to the number of nodes probed past targetIndex.
      \return           The empty node, or (unsigned int)-1 when key is already in the table.
    */
    // 0x830E5408
    unsigned int PreFlightAdd(unsigned __int64 key, unsigned int targetIndex, unsigned int &searchLen)
    {
        unsigned int index = targetIndex;
        for (searchLen = 0; mTable[index].IsValid(); ++searchLen)
        {
            if (mTable[index].GetKey() == key)
                return (unsigned int)-1;
            index = _tablePolicy::WrapIndex(index + 1, mTableSize, 0);
        }
        return index;
    }

    /// Records an add: targetIndex's chain reaches searchLen, one more entry.
    // 0x830E54E0
    void PostFlightAdd(unsigned int targetIndex, unsigned int searchLen)
    {
        mTable[targetIndex].SetSearchLength(searchLen);
        if (searchLen > mWorstCollision)
            mWorstCollision = (unsigned char)searchLen;
        ++mNumEntries;
    }
};

} // namespace Attrib

#endif // ATTRIBSYS_RUNTIME_COMMON_ATTRIBHASHMAP_H
