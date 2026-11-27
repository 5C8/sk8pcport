// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AttribSysUtils: collection lists of an attribute class (all, leaves, descendants of a
/// collection), descendant tests, key/string conversion and Attrib vector conversion.

#include "attribsysutils.h"

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/codegen.h"
#include "ext-include/maths/matrix.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/vector4.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"

namespace AttribSysUtils {

/**
  \brief Lists every collection of a class, in the class's iteration order.
  \param classKey   The class.
  \param keyVector  Receives the collection keys (cleared first).
*/
// 0x837484C0
#line 11
void GetCollections(unsigned __int64 classKey, eastl::vector<unsigned __int64,eastl::allocator> &keyVector)
{
    // keyVector is sized to the class's collection count once, then filled by index; the count
    // must match the keys the iteration visits.
    keyVector.clear();
    const Attrib::Class *baseClass = Attrib::Database::Get().GetClass(classKey);
    XCORE_ASSERT(baseClass);
    const int numCollections = baseClass->GetNumCollections();

    // An empty class leaves keyVector empty.
    if (numCollections == 0)
        return;

    // One allocation for all the keys.


    keyVector.resize(numCollections);

    unsigned __int64 key = baseClass->GetFirstCollection();
    int count = 0;
    while (key != 0)
    {
        keyVector[count++] = key;
        key = baseClass->GetNextCollection(key);
    }

    XCORE_ASSERT(count == numCollections);
}

/**
  \brief Lists the collections of a class that descend from a given collection of it.
  \param classKey          The class.
  \param descendantFilter  The ancestor collection (IsDescendantOf).
  \param keyVector         Receives the collection keys (cleared first).
*/
// 0x837485C0
#line 47
void GetCollections(unsigned __int64 classKey, unsigned __int64 descendantFilter, eastl::vector<unsigned __int64,eastl::allocator> &keyVector)
{
    // Every collection of the class, filtered by IsDescendantOf.

    keyVector.clear();
    const Attrib::Class *baseClass = Attrib::Database::Get().GetClass(classKey);
    XCORE_ASSERT(baseClass != 0);

    XCORE_ASSERT(baseClass->GetCollection( descendantFilter ));

    // All of the class's collections first.

    eastl::vector<unsigned __int64,eastl::allocator> collectionVector;

    GetCollections(classKey, collectionVector);

    // Then keep those under descendantFilter.


    for (eastl::vector<unsigned __int64,eastl::allocator>::iterator it = collectionVector.begin(); it != collectionVector.end(); ++it)
    {
        if (IsDescendantOf(*baseClass, *it, descendantFilter))
        {
            keyVector.push_back(*it);
        }
    }
}

/**
  \brief Lists the leaf collections of a class: those no collection of the class names as its
         parent.
  \param classKey   The class.
  \param keyVector  Receives the leaf collection keys, sorted (cleared first).
*/
// 0x837486F0
#line 75
void GetLeafCollections(unsigned __int64 classKey, eastl::vector<unsigned __int64,eastl::allocator> &keyVector)
{
    // The leaves are the class's keys minus the set of parent keys: both lists are gathered,
    // sorted, and their difference written to keyVector.
    keyVector.clear();
    const Attrib::Class *baseClass = Attrib::Database::Get().GetClass(classKey);
    XCORE_ASSERT(baseClass);
    const int numCollections = baseClass->GetNumCollections();

    // An empty class leaves keyVector empty.
    if (numCollections == 0)
        return;

    // Each collection's key and its parent's key (0 for a root), by index.

    eastl::vector<unsigned __int64,eastl::allocator> hashVector(numCollections);
    eastl::vector<unsigned __int64,eastl::allocator> parentVector(numCollections);

    // Room for the result: set_difference writes it from the start of keyVector.
    keyVector.resize(numCollections);



    unsigned __int64 key = baseClass->GetFirstCollection();
    int copyCount = 0;
    while (key != 0)
    {
        Attrib::Instance copyInstance(baseClass->GetCollection(key), 0);
        const unsigned __int64 parentKey = copyInstance.GetParent();

        hashVector[copyCount] = key;
        parentVector[copyCount] = parentKey;
        ++copyCount;

        key = baseClass->GetNextCollection(key);
    }

    XCORE_ASSERT(copyCount == numCollections);

    // set_difference needs both ranges sorted.
    eastl::quick_sort(hashVector.begin(), hashVector.end());
    eastl::quick_sort(parentVector.begin(), parentVector.end());

    // The keys no collection names as its parent are the leaves; keyVector is cut back to
    // them.


    unsigned __int64 *leafEnd = eastl::set_difference(hashVector.begin(), hashVector.end(), parentVector.begin(),
                                                     parentVector.end(), keyVector.begin());

    keyVector.erase(leafEnd, keyVector.end());
}

/**
  \brief Lists the leaf collections of a class that descend from a given collection of it.
  \param classKey          The class.
  \param descendantFilter  The ancestor collection (IsDescendantOf).
  \param keyVector         Receives the leaf collection keys (cleared first).
*/
// 0x837488D8
#line 128
void GetLeafCollections(unsigned __int64 classKey, unsigned __int64 descendantFilter, eastl::vector<unsigned __int64,eastl::allocator> &keyVector)
{
    // The class's leaf collections, filtered by IsDescendantOf.

    keyVector.clear();
    const Attrib::Class *baseClass = Attrib::Database::Get().GetClass(classKey);
    XCORE_ASSERT(baseClass != 0);

    XCORE_ASSERT(baseClass->GetCollection( descendantFilter ));

    // All of the class's leaves first.

    eastl::vector<unsigned __int64,eastl::allocator> leafVector;

    GetLeafCollections(classKey, leafVector);

    // Then keep those under descendantFilter.


    for (eastl::vector<unsigned __int64,eastl::allocator>::iterator it = leafVector.begin(); it != leafVector.end(); ++it)
    {
        if (IsDescendantOf(*baseClass, *it, descendantFilter))
        {
            keyVector.push_back(*it);
        }
    }
}

/**
  \brief Tests whether a collection of a class descends from another collection of it.
  \param classKey     The class.
  \param testKey      The collection tested.
  \param ancestorKey  The possible ancestor.
  \return             True when ancestorKey is on testKey's parent chain.
*/
// 0x8373A9E8
#line 156
bool IsDescendantOf(unsigned __int64 classKey, unsigned __int64 testKey, unsigned __int64 ancestorKey)
{
    const Attrib::Class *baseClass = Attrib::Database::Get().GetClass(classKey);
    XCORE_ASSERT(baseClass);

    return IsDescendantOf(*baseClass, testKey, ancestorKey);
}

/**
  \brief Tests whether a collection of a class descends from another collection of it.
  \param attribClass  The class.
  \param testKey      The collection tested.
  \param ancestorKey  The possible ancestor.
  \return             True when ancestorKey is on testKey's parent chain (or is 0, which every
                      chain reaches at its root).
*/
// 0x83733BE8
#line 164
bool IsDescendantOf(const Attrib::Class &attribClass, unsigned __int64 testKey, unsigned __int64 ancestorKey)
{
    // Walk up the parent chain from testKey until ancestorKey or a root (parent 0).
    XCORE_ASSERT(attribClass.GetCollection( testKey ));
    XCORE_ASSERT(attribClass.GetCollection( ancestorKey ));

    Attrib::Instance examineInstance(attribClass.GetCollection(testKey), 0);
    unsigned __int64 parentKey = examineInstance.GetParent();
    while (parentKey != ancestorKey && parentKey != 0)
    {
        Attrib::Instance nextInstance(attribClass.GetCollection(parentKey), 0);
        parentKey = nextInstance.GetParent();
    }

    if (parentKey == ancestorKey)
    {
        return true;
    }
    else
    {
        return false;
    }
}

/**
  \brief Writes a key as a decimal string.
  \param key        The key.
  \param bufferOut  Receives the string (21 characters with the terminator at most).
*/
// 0x83733D08
#line 188
void KeyToString(unsigned __int64 key, char *bufferOut)
{
    rw::core::stdc::ConvertI64ToA(key, bufferOut, 10);
}

/**
  \brief Reads a key from a decimal string.
  \param stringKey  The string.
  \param keyOut     Receives the key; all bits set when the string is empty.
*/
// 0x83733D10
#line 193
void StringToKey(const char *stringKey, unsigned __int64 &keyOut)
{
    if (*stringKey != '\0')
    {
        keyOut = rw::core::stdc::ConvertAToI64(stringKey);
    }
    else
    {
        keyOut = ~(unsigned __int64)0;
    }

}

/**
  \brief Converts an Attrib vector attribute to a vpu Vector4.
  \param colour  The attribute (x, y, z, w).
  \return        The same four values as a Vector4.
*/
// 0x83733D68
#line 207
rw::math::vpu::Vector4 ConvertAttribVector4(const Attrib::Types::Vector4 &colour)
{
    return rw::math::vpu::Vector4(colour.x, colour.y, colour.z, colour.w);
}

} // namespace AttribSysUtils
