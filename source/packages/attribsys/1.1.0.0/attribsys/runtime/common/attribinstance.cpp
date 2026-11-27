// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Instance: a view of one collection (referenced while the instance refers to it) with
/// its layout, made dynamic (a collection of its own, inheriting from the old one) to be changed.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of statics and locals are reconstructions; parameter, local and static names follow
/// the Skate 2 PDB's AttribSys where it has them).

#include "attribsys/runtime/attribsys.h"
#include "attribprivate.h"

namespace Attrib {

// The referrer key AddRef/Release take is not used; this file passes 0.

/**
  \brief An instance of collection.
  \param collection  The collection (NULL: an invalid instance); referenced.
  \param msgPort     Port of the change messages.
*/
// 0x830E9468
Instance::Instance(const Collection *collection, unsigned int msgPort)
    : mCollection(collection), mLayoutPtr(NULL), mMsgPort(msgPort), mFlags(0)
{
    if (collection != NULL)
    {
        if (collection->IsDynamic())
            mFlags = kDynamic;
        mLayoutPtr = collection->GetLayout();
        collection->AddRef(0);
    }
}

/// An instance of the collection refspec refers to.
// 0x830E94B0
Instance::Instance(const RefSpec &refspec, unsigned int msgPort)
    : mCollection(refspec.GetCollection()), mLayoutPtr(NULL), mMsgPort(msgPort), mFlags(0)
{
    if (mCollection != NULL)
    {
        if (mCollection->IsDynamic())
            mFlags = kDynamic;
        mLayoutPtr = mCollection->GetLayout();
        mCollection->AddRef(0);
    }
}

/// A copy of src (references its collection).
// 0x830E9538
Instance::Instance(const Instance &src)
    : mCollection(src.mCollection), mLayoutPtr(src.mLayoutPtr), mMsgPort(src.mMsgPort), mFlags(src.mFlags)
{
    if (mCollection != NULL)
    {
        if (mCollection->IsDynamic())
            mFlags |= kDynamic;
        mLayoutPtr = mCollection->GetLayout();
        mCollection->AddRef(0);
    }
}

// 0x830E9590
Instance::~Instance()
{
    if (mCollection != NULL)
        mCollection->Release(0);
}

/// \return  The key of the collection's class (0 without a collection).
// 0x830E95E0
unsigned __int64 Instance::GetClass() const
{
    if (mCollection != NULL)
        return mCollection->GetClass();
    return 0;
}

/// \return  The key of the collection (0 without one).
// 0x830E9608
unsigned __int64 Instance::GetCollection() const
{
    if (mCollection != NULL)
        return mCollection->GetKey();
    return 0;
}

/// Sets the parent of the instance's dynamic collection (nothing for a loaded one).
// 0x830E9628
void Instance::SetParent(unsigned __int64 parentKey)
{
    Collection *dynamicCollection = GetDynamicCollection();
    if (dynamicCollection != NULL)
        dynamicCollection->SetParent(parentKey);
}

/// \return  The attribute attributeKey (an invalid attribute when there is none).
// 0x830E9650
Attribute Instance::Get(unsigned __int64 attributeKey) const
{
    return mCollection != NULL ? mCollection->Get(*this, attributeKey) : Attribute();
}

/**
  \brief Looks attribute attributeKey up.
  \param attrib  Receives the attribute (unchanged without a collection).
  \return        Whether it exists.
*/
// 0x830E96F8
bool Instance::Lookup(unsigned __int64 attributeKey, Attribute &attrib) const
{
    if (mCollection != NULL)
    {
        attrib = mCollection->Get(*this, attributeKey);
        return attrib.IsValid();
    }
    return false;
}

// 0x830E9778
bool Instance::Contains(unsigned __int64 attributeKey) const
{
    if (mCollection != NULL)
        return mCollection->Contains(attributeKey);
    return false;
}

/// \return  An iterator over the attribute keys of the collection.
// 0x830E9790
AttributeIterator Instance::Iterator() const
{
    return AttributeIterator(mCollection);
}

/// \return  The number of attributes of the collection.
// 0x830E97C8
unsigned int Instance::LocalAttribCount() const
{
    if (mCollection != NULL)
        return mCollection->Count();
    return 0;
}

/// Adds attribute attributeKey (count elements) to the dynamic collection (false for a loaded one).
// 0x830E97E0
bool Instance::Add(unsigned __int64 attributeKey, unsigned int count)
{
    if (!IsDynamic())
        return false;
    return GetDynamicCollection()->AddAttribute(attributeKey, count) != false;
}

/// Removes attribute attributeKey from the dynamic collection (false for a loaded one).
// 0x830E9838
bool Instance::Remove(unsigned __int64 attributeKey)
{
    Collection *dynamicCollection = GetDynamicCollection();
    return dynamicCollection != NULL ? dynamicCollection->RemoveAttribute(attributeKey) : false;
}

/**
  \brief Makes the instance dynamic: a new collection dynamicCollectionKey of the class classKey
  with the current collection as its parent (nothing when the instance is dynamic already).
  \param reserve  Attributes to make room for beyond the parent's.
  \return         false when the class already has a collection dynamicCollectionKey.
*/
// 0x830E9868
bool Instance::ModifyInternal(unsigned __int64 classKey, unsigned __int64 dynamicCollectionKey, unsigned int reserve)
{
    if (!IsDynamic())
    {
        Class *aclass = Database::Get().GetClass(classKey);
        if (aclass->GetCollection(dynamicCollectionKey) != NULL)
            return false;

        const Collection *parent = mCollection;
        mCollection = new Collection(aclass, parent, dynamicCollectionKey,
                                     (parent != NULL ? parent->LocalCount() : 0) + reserve);
        if (parent != NULL)
            parent->Release(0);
        mLayoutPtr = mCollection->GetLayout();
        mFlags |= kDynamic;
    }
    return true;
}

/// Undoes Modify: the instance refers to the dynamic collection's parent again (the dynamic
/// collection is released).
// 0x830E9990
void Instance::Unmodify()
{
    if (IsDynamic())
    {
        const Collection *dynamicCollection = mCollection;
        mCollection = dynamicCollection->Parent();
        if (mCollection != NULL)
        {
            mLayoutPtr = mCollection->GetLayout();
            mCollection->AddRef(0);
        }
        else
            mLayoutPtr = NULL;
        dynamicCollection->Release(0);
        mFlags &= ~kDynamic;
    }
}

/// Makes room for count more attributes in the dynamic collection.
// 0x830E9A50
void Instance::Reserve(unsigned int count)
{
    Collection *dynamicCollection = GetDynamicCollection();
    dynamicCollection->Reserve(dynamicCollection->Count() + count);
}

/// \return  The lower-case hex digit of value (0..15).
static inline char HexDigit(unsigned int value)
{
    return (char)((value > 9 ? 'a' - 10 : '0') + value);
}

/**
  \brief A collection key of the class classKey no collection has: the key of name followed by
  '_' and a running number in 8 lower-case hex digits (the next number until the key is free).
  \param name  Base name (at most 54 characters: the buffer is 64 bytes).
*/
// 0x830E9AB8
unsigned __int64 Instance::GUKeyInternal(unsigned __int64 classKey, const char *name) const
{
    static unsigned int gGUKindexer = 1;

    Class *aclass = Database::Get().GetClass(classKey);
    unsigned __int64 key;
    do
    {
        const unsigned int index = gGUKindexer++;
        char namebuffer[64];
        char *end = namebuffer;
        // name itself is advanced: from the second try on only "_<number>" is hashed (as in the
        // binary).
        while (*name != '\0')
            *end++ = *name++;
        end[0] = '_';
        end[9] = '\0';
        for (int digit = 0; digit < 8; ++digit)
            end[8 - digit] = HexDigit((index >> (digit * 4)) & 0xF);
        key = StringToKey(namebuffer);
    }
    while (aclass->GetCollection(key) != NULL || key == 0);
    return key;
}

/// Refers to collection (referenced) in place of the current one (a dynamic collection is
/// dropped first).
// 0x830E9C58
void Instance::Change(const Collection *collection)
{
    if (collection == mCollection)
        return;

    Unmodify();
    if (mCollection != NULL)
        mCollection->Release(0);

    mCollection = collection;
    bool dynamic = false;
    if (collection != NULL)
    {
        collection->AddRef(0);
        mLayoutPtr = mCollection->GetLayout();
        dynamic = mCollection->IsDynamic();
    }
    if (dynamic)
        mFlags |= kDynamic;
    else
        mFlags &= ~kDynamic;
}

/// Refers to the collection refspec refers to.
// 0x830E9D40
void Instance::Change(const RefSpec &refspec)
{
    Change(refspec.GetCollection());
}

/// Refers to the collection refspec refers to, else its class's default collection.
// 0x830E9D80
void Instance::ChangeWithDefault(const RefSpec &refspec)
{
    Change(refspec.GetCollectionWithDefault());
}

/// \return  Element index of attribute attribkey, or NULL.
// 0x830E9DC0
const void *Instance::GetAttributePointer(unsigned __int64 attribkey, unsigned int index) const
{
    if (mCollection != NULL)
        return mCollection->GetData(attribkey, index);
    return NULL;
}

/**
  \brief Copies collection c's layout and attributes (seen through src) into dst, replacing
  attributes dst has already.
  \param recurse  Merge c's parents first (so nearer collections win).
*/
// 0x830E9DD8
void Instance::MergeCollection(Collection *dst, const Instance &src, const Collection *c, bool recurse)
{
    if (c == NULL)
        return;

    if (recurse)
        MergeCollection(dst, src, c->Parent(), recurse);

    c->ContainingClass()->CopyLayout(src.mLayoutPtr, dst->GetLayout());
    if (dst->Capacity() < c->Capacity())
        dst->Reserve(c->Capacity());

    bool inLayout;
    unsigned __int64 key = c->FirstKey(inLayout);
    while (key != 0)
    {
        Attribute attrib = c->Get(src, key);
        if (attrib.IsValid())
        {
            if (dst->Contains(key))
                dst->RemoveAttribute(key);
            dst->AddAttribute(key, attrib.GetLength());
            dst->CopyAttribute(key, *c);
        }
        key = c->NextKey(key, inLayout);
    }
}

/// Refers to rhs's collection and takes its message port and flags.
// 0x830E9F10
const Instance &Instance::operator=(const Instance &rhs)
{
    Change(rhs.mCollection);
    mMsgPort = rhs.mMsgPort;
    mFlags = rhs.mFlags;
    return *this;
}

/// \return  The key of the collection's parent (0 without one).
// 0x830E9F60
unsigned __int64 Instance::GetParent() const
{
    if (mCollection != NULL)
        return mCollection->GetParent();
    return 0;
}

/// Makes the instance dynamic (see ModifyInternal) with a collection dynamicCollectionKey of its
/// collection's class.
// 0x830E9F88
bool Instance::Modify(unsigned __int64 dynamicCollectionKey, unsigned int reserve)
{
    return ModifyInternal(mCollection->GetClass(), dynamicCollectionKey, reserve);
}

/// \return  A free collection key of the collection's class made from name (see GUKeyInternal).
// 0x830E9FB8
unsigned __int64 Instance::GenerateUniqueKey(const char *name) const
{
    return GUKeyInternal(mCollection->GetClass(), name);
}

/// Copies the attributes of every parent into the dynamic collection.
// 0x830E9FE0
void Instance::Flatten()
{
    Collection *dynamicCollection = GetDynamicCollection();
    Instance parent(dynamicCollection->Parent(), 0);
    MergeCollection(dynamicCollection, parent, parent.mCollection, true);
}

/// Makes the dynamic collection a copy of src's collection (not its parents) with src's parent.
// 0x830EA0C8
void Instance::Clone(const Instance &src)
{
    Collection *dynamicCollection = GetDynamicCollection();
    dynamicCollection->Clear();
    MergeCollection(dynamicCollection, src, src.mCollection, false);
    SetParent(src.GetParent());
}

/// Copies the attributes of src's collection and its parents into the dynamic collection.
// 0x830EA168
void Instance::Merge(const Instance &src)
{
    Collection *dynamicCollection = GetDynamicCollection();

    // Count the attributes the merge adds. The original never moves c on to its parent, so for an
    // src with a collection this loop does not end (the binary loops forever as well).
    unsigned int newAttributes = 0;
    for (const Collection *c = src.mCollection; c != NULL;)
    {
        bool inLayout;
        for (unsigned __int64 key = c->FirstKey(inLayout); key != 0; key = c->NextKey(key, inLayout))
        {
            if (!dynamicCollection->Contains(key))
                ++newAttributes;
        }
    }

    dynamicCollection->Reserve(dynamicCollection->Count() + newAttributes);
    MergeCollection(dynamicCollection, src, src.mCollection, true);
}

} // namespace Attrib
