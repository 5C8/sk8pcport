// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Class: an attribute class's definitions, its table of collections and the layout block
/// every collection of the class carries.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of locals are reconstructions; parameter names follow the Skate 2 PDB's AttribSys).

#include "attribsys/runtime/attribsys.h"
#include "attribprivate.h"

#include <string.h>

#include "EASTL/algorithm.h"

namespace Attrib {

/// Key of the collection "default" (StringToKey("default")): what GetCollectionWithDefault falls
/// back to.
static const unsigned __int64 kDefaultCollectionKey = 0xD7EDBD362D7D2152ull;

/**
  \brief Makes the class object of a loaded class.
  \param k         The class key.
  \param privates  The class data (the ClassPrivate this Class is the base of).
*/
// 0x830EACB8
Class::Class(unsigned __int64 k, ClassPrivate &privates)
    : mKey(k), mPrivates(privates)
{
}

// 0x830EACC8
Class::~Class()
{
}

/**
  \brief Adds a reference to the class.
  \param who  Key of the referrer (not used).
*/
// 0x830EACD0
void Class::AddRef(unsigned __int64 who) const
{
    mPrivates.AddRef();
}

/**
  \brief Drops a reference to the class; the database deletes it with the last one.
  \param who  Key of the referrer (not used).
*/
// 0x830EACE8
void Class::Release(unsigned __int64 who) const
{
    ClassPrivate &privates = mPrivates;
    if (privates.mLayoutTable.Release())
        Database::Get().Delete(&privates);
}

/// \return  Whether anything still references the class.
// 0x830EAD38
bool Class::IsReferenced() const
{
    return mPrivates.IsReferenced();
}

/// \return  The number of field definitions of the class.
// 0x830EAD50
unsigned int Class::GetNumDefinitions() const
{
    return mPrivates.mNumDefinitions;
}

/// \return  The key of the first definition (the definitions are sorted by key), or 0 when the
///          class has none.
// 0x830EAD60
unsigned __int64 Class::GetFirstDefinition() const
{
    if (mPrivates.mNumDefinitions != 0)
        return mPrivates.mDefinitions[0].GetKey();
    return 0;
}

/**
  \brief Copies a layout block of this class.
  \param srcLayout  The block to copy.
  \param dstLayout  The block to copy it to.
*/
// 0x830EAD88
void Class::CopyLayout(void *srcLayout, void *dstLayout) const
{
    if (mPrivates.mLayoutSize != 0)
        memcpy(dstLayout, srcLayout, mPrivates.mLayoutSize);
}

/**
  \brief Frees a layout block made by AllocLayout or CloneLayout.
  \param layout  The block (may be NULL).
*/
// 0x830EADA8
void Class::FreeLayout(void *layout) const
{
    if (layout != NULL)
        Free(layout, mPrivates.mLayoutSize, "Attrib::layout");
}

/// \return  The number of collections of the class.
// 0x830EAF98
unsigned int Class::GetNumCollections() const
{
    return mPrivates.mCollections.Size();
}

/// \return  The size of one node of the collection table (for SetTableBuffer).
// 0x830EAFA8
unsigned int Class::GetTableNodeSize() const
{
    return mPrivates.mCollections.GetTableNodeSize();
}

/**
  \brief Finds a collection of the class.
  \param key  The collection key.
  \return     The collection, or NULL when the class has none with that key.
*/
// 0x830EB4A8
const Collection *Class::GetCollection(unsigned __int64 key) const
{
    return mPrivates.mCollections.Find(key);
}

/**
  \brief Finds a collection of the class, falling back to its "default" collection.
  \param key  The collection key.
  \return     The collection, else the "default" collection, else NULL.
*/
// 0x830EB4B8
const Collection *Class::GetCollectionWithDefault(unsigned __int64 key) const
{
    const Collection *collection = mPrivates.mCollections.Find(key);
    if (collection == NULL)
        collection = mPrivates.mCollections.Find(kDefaultCollectionKey);
    return collection;
}

/// \return  The key of the first collection in table order, or 0 when the class has none.
// 0x830EB510
unsigned __int64 Class::GetFirstCollection() const
{
    // The scan starts after the given index: -1 starts at the first node.
    return ScanForValidKey(mPrivates.mCollections, 0xFFFFFFFF);
}

/**
  \brief Steps through the collections of the class in table order.
  \param prev  Key of the previous collection.
  \return      The key of the next collection, or 0 after the last one (or when prev is not in
               the table).
*/
// 0x830EB520
unsigned __int64 Class::GetNextCollection(unsigned __int64 prev) const
{
    const ClassPrivate::CollectionHashMap &collections = mPrivates.mCollections;
    unsigned int index = collections.FindIndex(prev);
    if (collections.ValidIndex(index))
        return ScanForValidKey(collections, index);
    return 0;
}

/**
  \brief Allocates a zero-filled layout block for a collection of the class, with the array
  headers of the class's layout arrays set up (no elements used yet).
  \return  The block, or NULL when the class has no layout.
*/
// 0x830EB5B0
void *Class::AllocLayout() const
{
    if (mPrivates.mLayoutSize == 0)
        return NULL;

    void *layout = Alloc(mPrivates.mLayoutSize, "Attrib::layout");
    memset(layout, 0, mPrivates.mLayoutSize);

    const Definition *definitions = mPrivates.mDefinitions;
    for (unsigned int i = 0; i < mPrivates.mNumDefinitions; ++i)
    {
        const Definition &definition = definitions[i];
        if (definition.IsArray() && definition.InLayout())
        {
            Array::CreateInPlace(static_cast<unsigned char *>(layout) + definition.GetOffset(),
                                 definition.GetType(), 0, definition.GetMaxCount());
        }
    }
    return layout;
}

/**
  \brief Makes a copy of a layout block of this class.
  \param srcLayout  The block to copy; NULL makes a fresh block (AllocLayout).
  \return           The new block, or NULL when the class has no layout.
*/
// 0x830EB6F0
void *Class::CloneLayout(void *srcLayout) const
{
    if (mPrivates.mLayoutSize == 0)
        return NULL;
    if (srcLayout == NULL)
        return AllocLayout();

    void *layout = Alloc(mPrivates.mLayoutSize, "Attrib::layout");
    CopyLayout(srcLayout, layout);
    return layout;
}

/**
  \brief Finds a field definition of the class.
  \param key  The attribute key.
  \return     The definition with the lowest key not below key (the definitions are sorted), or
              NULL when every key is below it.
*/
// 0x830EBA38
const Definition *Class::GetDefinition(unsigned __int64 key) const
{
    Definition target(key);
    const Definition *definitions = mPrivates.mDefinitions;
    const Definition *end = definitions + mPrivates.mNumDefinitions;
    const Definition *definition = eastl::lower_bound(definitions, end, target);
    if (definition < end)
        return definition;
    return NULL;
}

/**
  \brief Steps through the field definitions of the class in key order.
  \param prev  Key of the previous definition.
  \return      The key of the next definition, or 0 after the last one.
*/
// 0x830EBA98
unsigned __int64 Class::GetNextDefinition(unsigned __int64 prev) const
{
    Definition prevTarget(prev);
    const Definition *definitions = mPrivates.mDefinitions;
    const Definition *found = eastl::lower_bound(definitions, definitions + mPrivates.mNumDefinitions,
                                                 prevTarget);
    unsigned int next = (unsigned int)(found - definitions) + 1;
    if (next < mPrivates.mNumDefinitions)
        return mPrivates.mDefinitions[next].GetKey();
    return 0;
}

/**
  \brief Makes room in the collection table for more collections.
  \param count  The number of collections to be added.
*/
// 0x830EBB40
void Class::Reserve(unsigned int count)
{
    mPrivates.mCollections.Reserve(mPrivates.mCollections.Size() + count);
}

/**
  \brief Gives the collection table a buffer for its nodes.
  \param buffer  The buffer.
  \param bytes   Its size (see GetTableNodeSize).
*/
// 0x830EBB58
void Class::SetTableBuffer(void *buffer, unsigned int bytes)
{
    mPrivates.mCollections.SetTableBuffer(buffer, bytes);
}

/**
  \brief Adds a collection to the class's table.
  \param c  The collection.
  \return   Whether it was added.
*/
// 0x830EBB68
bool Class::AddCollection(Collection *c)
{
    return mPrivates.mCollections.Add(c->GetKey(), c);
}

/**
  \brief Removes a collection from the class's table.
  \param c  The collection.
  \return   Whether it was in the table.
*/
// 0x830EBCD0
bool Class::RemoveCollection(Collection *c)
{
    return mPrivates.mCollections.Remove(c->GetKey()) != NULL;
}

/// Deletes the class (its ClassPrivate); the database calls it for a class no longer referenced.
// 0x830EBD20
void Class::Delete() const
{
    delete &mPrivates;
}

} // namespace Attrib
