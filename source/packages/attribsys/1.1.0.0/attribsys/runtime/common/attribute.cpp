// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Attribute: one attribute of an instance's collection (its node, and the value itself
/// when it is a single value), with its key, type, size, length and elements.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of locals are reconstructions; parameter names follow the Skate 2 PDB's AttribSys).

#include "attribsys/runtime/attribsys.h"
#include "attribprivate.h"

namespace Attrib {

/// An invalid attribute.
// 0x830EA498
Attribute::Attribute()
    : mInstance(NULL), mCollection(NULL), mInternal(NULL), mDataPointer(NULL)
{
}

// 0x830EA4B0
Attribute::Attribute(const Attribute &src)
    : mInstance(src.mInstance), mCollection(src.mCollection), mInternal(src.mInternal), mDataPointer(src.mDataPointer)
{
}

/**
  \brief The attribute of node in collection, seen through instance.
  \param instance    The instance (its layout holds laid out values).
  \param collection  The collection the node was found in.
  \param node        The node (NULL: an invalid attribute).
*/
// 0x830EA4D8
Attribute::Attribute(const Instance &instance, const Collection *collection, Node *node)
    : mInstance(&instance), mCollection(collection), mInternal(node), mDataPointer(NULL)
{
    // A single value is reached directly from then on.
    if (node != NULL && !node->IsArray())
        mDataPointer = node->GetPointer(instance.mLayoutPtr, collection);
}

// 0x830EA548
Attribute::~Attribute()
{
}

// 0x830EA550
const Attribute &Attribute::operator=(const Attribute &rhs)
{
    mInstance = rhs.mInstance;
    mCollection = rhs.mCollection;
    mInternal = rhs.mInternal;
    mDataPointer = rhs.mDataPointer;
    return *this;
}

/// \return  Whether both are the same attribute of the same instance and collection.
// 0x830EA578
bool Attribute::operator==(const Attribute &rhs) const
{
    return mInstance == rhs.mInstance && mCollection == rhs.mCollection && mInternal == rhs.mInternal &&
           mDataPointer == rhs.mDataPointer;
}

/// \return  Whether the attribute exists.
// 0x830EA5C8
bool Attribute::IsValid() const
{
    return mInternal != NULL;
}

/// \return  Whether the attribute comes from another collection than the instance's (a parent);
///          laid out attributes are the instance's own; an invalid attribute counts as inherited.
// 0x830EA5E0
bool Attribute::IsInherited() const
{
    if (mInternal == NULL || mCollection == NULL)
        return true;
    if (mInternal->IsLaidOut())
        return false;
    return mCollection != (mInstance->IsDynamic() ? mInstance->GetDynamicCollection() : mInstance->GetConstCollection());
}

/// \return  Whether the attribute can be changed: it is in a dynamic collection (made at run
///          time, not loaded from a vault).
// 0x830EA688
bool Attribute::IsMutable() const
{
    if (mCollection == NULL || mInternal == NULL)
        return false;
    return mCollection->IsDynamic();
}

/// \return  The attribute key (0 for an invalid attribute).
// 0x830EA6B8
unsigned __int64 Attribute::GetKey() const
{
    if (mInternal != NULL)
        return mInternal->GetKey();
    return 0;
}

/// \return  The type key (0 for an invalid attribute).
// 0x830EA710
unsigned __int64 Attribute::GetType() const
{
    if (mInternal != NULL)
        return mInternal->GetTypeDesc().GetType();
    return 0;
}

// 0x830EA760
const Instance *Attribute::GetInstance() const
{
    return mInstance;
}

// 0x830EA768
const Collection *Attribute::GetCollection() const
{
    return mCollection;
}

/// \return  The element count (0 for an invalid attribute, 1 for a single value).
// 0x830EA770
unsigned int Attribute::GetLength() const
{
    if (mInternal != NULL)
        return mInternal->GetCount(mInstance->mLayoutPtr, mInstance->mCollection);
    return 0;
}

/// Tells the live link an attribute changed: nothing in this build.
// 0x830EA798
void Attribute::SendChangeMsg() const
{
}

/// \return  The element size (0 for an invalid attribute).
// 0x830EA9F8
unsigned int Attribute::GetSize() const
{
    if (mInternal != NULL)
        return mInternal->GetSize(mInstance->mLayoutPtr, mInstance->mCollection);
    return 0;
}

/// \return  Element index of the attribute's node, or NULL (an invalid attribute, past the
///          length, or an index other than 0 for a single value).
// 0x830EAA20
void *Attribute::GetInternalPointer(unsigned int index) const
{
    if (mInternal == NULL)
        return NULL;
    if (mInternal->IsArray())
        return mInternal->GetArray(mInstance->mLayoutPtr, mInstance->mCollection)->GetData(index);
    if (index != 0)
        return NULL;
    return mInternal->GetPointer(mInstance->mLayoutPtr, mInstance->mCollection);
}

/**
  \brief Changes the element count of a mutable array attribute.
  \param length  The new count (more than the array has room for leaves it unchanged).
  \return        false when the attribute is not a mutable array.
*/
// 0x830EAB38
bool Attribute::SetLength(unsigned int length)
{
    if (mInternal == NULL)
        return false;
    if (!IsMutable() || !mInternal->IsArray())
        return false;
    mInternal->GetArray(mInstance->mLayoutPtr, mInstance->mCollection)->SetCount(length);
    return true;
}

} // namespace Attrib
