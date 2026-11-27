// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Collection: one record of an attribute class, its attribute table (inheriting from a
/// parent collection and the class layout), and the iterator over its attribute keys.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of statics and locals are reconstructions; parameter, local and static names follow
/// the Skate 2 PDB's AttribSys where it has them).

#include "attribsys/runtime/attribsys.h"
#include "attribsys/runtime/attribloadandgo.h"
#include "attribprivate.h"

#include <string.h>

namespace Attrib {

// Load statistics of the collections read from vaults (see the CollectionLoadData constructor).
static unsigned int gSearchCacheLines;  ///< Cache lines touched to find every loaded attribute.
static unsigned int gTotalAttribNodes;  ///< Attributes loaded.
static unsigned int gByValueBytes;      ///< Bytes of the values held in their nodes (up to 4 each).

/**
  \brief The static data of a collection's class (where its static attributes live).
  \param c  The collection.
  \return   The class's static data block.
*/
// 0x830F2CC0
void *GetCollectionStaticData(const Collection *c)
{
    return c->ContainingClass()->mPrivates.mStaticData;
}

/// \return  The cache lines touched to find every attribute loaded so far.
// 0x830F2CD0
unsigned int CacheLineCount()
{
    return gSearchCacheLines;
}

/// \return  The number of attributes loaded so far.
// 0x830F2CE0
unsigned int TotalAttribNodes()
{
    return gTotalAttribNodes;
}

/// \return  The bytes of loaded values small enough to be held in their nodes.
// 0x830F2CF0
unsigned int ByValueBytes()
{
    return gByValueBytes;
}

/// \return  The number of attributes in the collection's own table.
// 0x830F2D00
unsigned int Collection::LocalCount() const
{
    return mTable.Size();
}

/// \return  The number of attributes of the class layout.
// 0x830F2D08
unsigned int Collection::LayoutCount() const
{
    return mClass->mPrivates.mLayoutTable.Size();
}

/// \return  The number of attributes of the collection: its own and the layout's.
// 0x830F2D18
unsigned int Collection::Count() const
{
    return LocalCount() + LayoutCount();
}

/**
  \brief Replaces the parent collection (the one missing attributes are inherited from).
  \param parent  Key of the new parent in the collection's class (no parent when not found).
*/
// 0x830F2D30
void Collection::SetParent(unsigned __int64 parent)
{
    if (mParent != NULL)
        mParent->Release(mKey);
    if (mClass != NULL)
        mParent = mClass->GetCollection(parent);
    else
        mParent = NULL;
    if (mParent != NULL)
        mParent->AddRef(mKey);
}

/**
  \brief Finds the node of an attribute: in this collection's table, then up the parents, then in
  the class layout.
  \param attributeKey  The attribute key.
  \param container     Set to the collection the node belongs to (NULL when not found).
  \return              The node, or NULL.
*/
// 0x830F3678
Node *Collection::GetNode(unsigned __int64 attributeKey, const Collection *&container) const
{
    for (const Collection *c = this; c != NULL; c = c->mParent)
    {
        Node *node = c->mTable.Find(attributeKey);
        if (node != NULL)
        {
            container = c;
            return node;
        }
    }
    if (mLayout != NULL)
    {
        Node *node = mClass->mPrivates.mLayoutTable.Find(attributeKey);
        if (node != NULL)
        {
            container = this;
            return node;
        }
    }
    container = NULL;
    return NULL;
}

/**
  \brief The attribute of the collection seen through an instance.
  \param instance      The instance asking.
  \param attributeKey  The attribute key.
  \return              The attribute, or an empty Attribute when the collection has none.
*/
// 0x830F3790
Attribute Collection::Get(const Instance &instance, unsigned __int64 attributeKey) const
{
    const Collection *c = NULL;
    Node *node = GetNode(attributeKey, c);
    return node != NULL ? Attribute(instance, c, node) : Attribute();
}

/**
  \brief The data of an attribute.
  \param attributeKey  The attribute key.
  \param index         Element of an array attribute (ignored for single values).
  \return              The data, or NULL when the collection has no such attribute (or the array
                       no such element).
*/
// 0x830F3848
void *Collection::GetData(unsigned __int64 attributeKey, unsigned int index) const
{
    const Collection *c;
    Node *node = GetNode(attributeKey, c);
    if (node == NULL)
        return NULL;
    if (!node->IsArray())
        return node->GetPointer(c->mLayout, c);
    return node->GetArray(c->mLayout, c)->GetData(index);
}

/**
  \brief Whether the collection's own table or its class layout has an attribute (parents are not
  searched).
  \param k  The attribute key.
*/
// 0x830F3950
bool Collection::Contains(unsigned __int64 k) const
{
    return mTable.Find(k) != NULL || mClass->mPrivates.mLayoutTable.Find(k) != NULL;
}

/**
  \brief The first attribute key: of the collection's own table, else of the class layout.
  \param inLayout  Set to whether the key is from the layout.
  \return          The key, or 0 when there is none.
*/
// 0x830F39D0
unsigned __int64 Collection::FirstKey(bool &inLayout) const
{
    unsigned __int64 key = ScanForValidKey(mTable, 0xFFFFFFFF);
    if (key == 0)
    {
        key = ScanForValidKey(mClass->mPrivates.mLayoutTable, 0xFFFFFFFF);
        inLayout = true;
    }
    else
    {
        inLayout = false;
    }
    return key;
}

/**
  \brief Steps through the attribute keys: the collection's own table, then the class layout.
  \param prev      The previous key.
  \param inLayout  Whether prev is from the layout; set when the step moves into the layout.
  \return          The next key, or 0 after the last one.
*/
// 0x830F3A30
unsigned __int64 Collection::NextKey(unsigned __int64 prev, bool &inLayout) const
{
    if (!inLayout)
    {
        unsigned int index = mTable.FindIndex(prev);
        if (mTable.ValidIndex(index))
        {
            unsigned __int64 key = ScanForValidKey(mTable, index);
            if (key != 0)
                return key;
        }
        inLayout = true;
        return ScanForValidKey(mClass->mPrivates.mLayoutTable, 0xFFFFFFFF);
    }

    const HashMap &layoutTable = mClass->mPrivates.mLayoutTable;
    unsigned int index = layoutTable.FindIndex(prev);
    if (layoutTable.ValidIndex(index))
        return ScanForValidKey(layoutTable, index);
    return 0;
}

/**
  \brief Starts an iteration over the attribute keys of a collection (see Collection::FirstKey).
  \param c  The collection.
*/
// 0x830F3B00
AttributeIterator::AttributeIterator(const Collection *c)
    : mCurrentKey(0), mCollection(c), mInLayout(false)
{
    mCurrentKey = c->FirstKey(mInLayout);
}

/// Moves to the next attribute key. \return  Whether there is one.
// 0x830F3B88
bool AttributeIterator::Advance()
{
    bool advanced = false;
    if (mCurrentKey != 0)
    {
        mCurrentKey = mCollection->NextKey(mCurrentKey, mInLayout);
        advanced = mCurrentKey != 0;
    }
    return advanced;
}

/**
  \brief Copies the value of an attribute from another collection into this one's (both must have
  it; an array gets the source's elements).
  \param attributeKey  The attribute key.
  \param src           The collection to copy from.
  \return              Whether both collections have the attribute.
*/
// 0x830F3EB0
bool Collection::CopyAttribute(unsigned __int64 attributeKey, const Collection &src)
{
    const Collection *container;
    Node *srcNode = src.GetNode(attributeKey, container);
    Node *dstNode = GetNode(attributeKey, container);
    if (srcNode == NULL || dstNode == NULL)
        return false;

    if (dstNode->IsArray())
    {
        const Array *srcArray = srcNode->GetArray(src.mLayout, &src);
        Array *dstArray = dstNode->GetArray(mLayout, this);
        dstArray->SetCount(srcArray->GetCount());
        for (unsigned int i = 0; i < srcArray->GetCount(); ++i)
            dstArray->CopyData(i, srcArray->GetData(i));
    }
    else
    {
        memcpy(dstNode->GetPointer(mLayout, this), srcNode->GetPointer(src.mLayout, &src),
               srcNode->GetSize(src.mLayout, &src));
    }
    return true;
}

/**
  \brief Makes room in the attribute table.
  \param count  The number of attributes the table must hold.
*/
// 0x830F4088
void Collection::Reserve(unsigned int count)
{
    mTable.Reserve(count);
}

/// Has the type handlers clean every value the collection holds itself (not the inherited ones):
/// the attributes of its table and the non-searchable fields of its layout.
// 0x830F40A0
void Collection::Clean() const
{
    AttributeIterator iterator(this);
    if (iterator.Valid())
    {
        do
        {
            const Collection *container = this;
            Node *node = GetNode(iterator.GetKey(), container);
            if (container == this)
            {
                const TypeDesc &typeDesc = node->GetTypeDesc();
                ITypeHandler *handler = typeDesc.GetHandler();
                if (handler != NULL)
                {
                    if (node->IsArray())
                    {
                        Array *array = node->GetArray(mLayout, this);
                        for (unsigned int i = 0; i < array->GetCount(); ++i)
                            handler->Clean(array->GetData(i));
                    }
                    else
                    {
                        handler->Clean(node->GetPointer(mLayout, this));
                    }
                }
            }
        } while (iterator.Advance());
    }

    // The iterator does not see the fields that live only in the layout (not searchable and not
    // static): clean those from the class definitions.
    if (mLayout != NULL)
    {
        const ClassPrivate &privates = mClass->mPrivates;
        const Definition *definitions = privates.mDefinitions;
        unsigned int count = privates.mNumDefinitions;
        for (unsigned int i = 0; i < count; ++i)
        {
            const Definition &definition = definitions[i];
            if (definition.IsNotSearchable() && !definition.IsStatic())
            {
                const TypeDesc &typeDesc = Database::Get().GetTypeDesc(definition.GetType());
                ITypeHandler *handler = typeDesc.GetHandler();
                if (handler != NULL)
                {
                    void *data = static_cast<unsigned char *>(mLayout) + definition.GetOffset();
                    if (definition.IsArray())
                    {
                        Array *array = static_cast<Array *>(data);
                        for (unsigned int element = 0; element < array->GetCount(); ++element)
                            handler->Clean(array->GetData(element));
                    }
                    else
                    {
                        handler->Clean(data);
                    }
                }
            }
        }
    }
}

/**
  \brief Releases the value of a node taken out of the table and frees what the node owned.
  \param isArray          Whether data is an Array.
  \param data             The value (Array or single value) the node held.
  \param requiresRelease  Whether the node owned the memory (Node::kRelease).
  \param typeDesc         The attribute type.
*/
// 0x830F43D8
void Collection::FreeNodeData(bool isArray, void *data, bool requiresRelease, const TypeDesc &typeDesc)
{
    ITypeHandler *handler = typeDesc.GetHandler();
    if (isArray)
    {
        Array *array = static_cast<Array *>(data);
        if (handler != NULL)
        {
            for (unsigned int i = 0; i < array->GetCount(); ++i)
                handler->Release(array->GetData(i));
        }
        if (requiresRelease)
            Array::Destroy(array);
    }
    else
    {
        if (handler != NULL)
            handler->Release(data);
        if (requiresRelease)
            Free(data, typeDesc.GetSize(), "Attrib::attribute_data");
    }
}

/**
  \brief Makes a dynamic collection (not loaded from a vault).
  \param aclass       The class; NULL takes the parent's class.
  \param parent       The collection to inherit from (may be NULL).
  \param k            The collection key.
  \param reserveSize  Initial capacity of the attribute table.
*/
// 0x830F4510
Collection::Collection(Class *aclass, const Collection *parent, unsigned __int64 k, unsigned int reserveSize)
    : mTable(reserveSize, 0, false), mParent(parent), mKey(k), mClass(aclass), mLayout(NULL), mSource(NULL)
{
    mTable.AddRef();
    if (parent != NULL && aclass == NULL)
        mClass = parent->mClass;
    mClass->AddCollection(this);
    mClass->AddRef(mKey);
    if (mParent != NULL)
    {
        mParent->AddRef(mKey);
        mLayout = mClass->CloneLayout(mParent->mLayout);
    }
    else
    {
        mLayout = mClass->AllocLayout();
    }
}

/**
  \brief Makes a collection from its record in a loaded vault.
  \param loadData  The record.
  \param v         The vault (referenced while the collection lives).
*/
// 0x830F45E8
Collection::Collection(const CollectionLoadData &loadData, Vault *v)
    : mTable(loadData.mTableReserve, loadData.mTableKeyShift, true), mParent(NULL), mKey(loadData.mKey),
      mClass(Database::Get().GetClass(loadData.mClass)), mLayout(loadData.mLayout), mSource(v)
{
    mTable.AddRef();
    mSource->AddRef(mKey);
    mClass->AddCollection(this);
    mClass->AddRef(mKey);
    if (loadData.mParent != 0)
    {
        mParent = mClass->GetCollection(loadData.mParent);
        mParent->AddRef(mKey);
    }

    const unsigned __int64 *types = loadData.GetTypes();
    const CollectionLoadData::AttribEntry *entries = loadData.GetEntries();
    for (unsigned int i = 0; i < loadData.mNumEntries; ++i)
    {
        const CollectionLoadData::AttribEntry &entry = entries[i];
        if (entry.mNodeFlags & Node::kByValue)
        {
            unsigned int size = Database::Get().GetTypeDesc(types[entry.mType]).GetSize();
            if (size <= 4)
                gByValueBytes += size;
        }
        mTable.Add(entry.mKey, types[entry.mType], entry.mData, false, entry.mNodeFlags, true, mLayout);
        gSearchCacheLines += mTable.CountSearchCacheLines(entry.mKey, 7);
        ++gTotalAttribNodes;
    }

    // The arrays the vault laid out carry no type index yet: give each its type's.
    bool inLayout;
    for (unsigned __int64 key = FirstKey(inLayout); key != 0; key = NextKey(key, inLayout))
    {
        const Collection *container = NULL;
        Node *node = GetNode(key, container);
        if (this == container && node != NULL && node->IsArray())
        {
            const TypeDesc &typeDesc = node->GetTypeDesc();
            node->GetArray(mLayout, this)->SetTypeIndex(typeDesc.GetIndex());
        }
    }
}

/**
  \brief Adds an attribute of the class to the collection's own table, zero-initialized.
  \param attributeKey  The attribute key.
  \param count         The element count, for an array attribute.
  \return              Whether it was added (false when the collection already has it, or the
                       class does not define it).
*/
// 0x830F4888
bool Collection::AddAttribute(unsigned __int64 attributeKey, unsigned int count)
{
    if (Contains(attributeKey))
        return false;

    bool added = false;
    const Definition *definition = mClass->GetDefinition(attributeKey);
    if (definition != NULL)
    {
        if (definition->IsArray())
        {
            Array *array = Array::Create(definition->GetType(), count);
            added = mTable.Add(attributeKey, definition->GetType(), array, true, Node::kRelease | Node::kArray,
                               false, mLayout);
            if (!added)
            {
                Array::Destroy(array);
                return added;
            }
        }
        else
        {
            // Values of up to 4 bytes live in the node itself.
            void *data;
            unsigned char nodeFlags;
            if (definition->GetSize() <= 4)
            {
                data = NULL;
                nodeFlags = Node::kByValue;
            }
            else
            {
                data = Alloc(definition->GetSize(), "Attrib::attribute_data");
                nodeFlags = Node::kRelease;
                if (data != NULL)
                    memset(data, 0, definition->GetSize());
            }
            added = mTable.Add(attributeKey, definition->GetType(), data, true, nodeFlags, false, mLayout);
            if (!added && (nodeFlags & Node::kRelease))
                Free(data, definition->GetSize(), "Attrib::attribute_data");
        }
    }
    return added;
}

/**
  \brief Removes an attribute from the collection's own table. A layout attribute cannot go: it is
  reset to the parent's value, or zeroed (an array emptied) when there is no parent.
  \param attributeKey  The attribute key.
  \return              Whether the collection itself held the attribute.
*/
// 0x830F4A00
bool Collection::RemoveAttribute(unsigned __int64 attributeKey)
{
    const Collection *container = this;
    Node *node = GetNode(attributeKey, container);
    if (node == NULL || container != this)
        return false;

    bool requiresRelease = node->RequiresRelease();
    bool isArray = node->IsArray();
    const TypeDesc &typeDesc = node->GetTypeDesc();
    if (node->IsLaidOut())
    {
        // A laid out attribute stays in the layout: reset it to the parent's value, else clear it.
        if (mParent != NULL)
        {
            const Collection *parentcontainer = this;
            Node *parentNode = mParent->GetNode(attributeKey, parentcontainer);
            if (isArray)
            {
                const Array *parentArray = parentNode->GetArray(parentcontainer->mLayout, parentcontainer);
                Array *array = node->GetArray(container->mLayout, container);
                unsigned int count = parentArray->GetCount();
                array->SetCount(count);
                for (unsigned int i = 0; i < count; ++i)
                    memcpy(array->GetData(i), parentArray->GetData(i), typeDesc.GetSize());
            }
            else
            {
                memcpy(node->GetPointer(container->mLayout, container),
                       parentNode->GetPointer(parentcontainer->mLayout, parentcontainer), typeDesc.GetSize());
            }
            return true;
        }

        if (isArray)
            node->GetArray(container->mLayout, container)->SetCount(0);
        else
            memset(node->GetPointer(container->mLayout, container), 0, typeDesc.GetSize());
        return true;
    }

    void *data = mTable.Remove(node, mLayout, this, true);
    if (data != NULL)
        FreeNodeData(isArray, data, requiresRelease, typeDesc);
    return true;
}

/// Removes every attribute of the collection's own table, releasing and freeing their values.
// 0x830F4C70
void Collection::Clear()
{
    for (unsigned int index = mTable.GetNextValidIndex(0xFFFFFFFF); mTable.ValidIndex(index);
         index = mTable.GetNextValidIndex(index))
    {
        Node *node = mTable.GetNodeAtIndex(index);
        bool requiresRelease = node->RequiresRelease();
        bool isArray = node->IsArray();
        const TypeDesc &typeDesc = node->GetTypeDesc();
        void *data = mTable.Remove(node, mLayout, this, false);
        if (data != NULL)
            FreeNodeData(isArray, data, requiresRelease, typeDesc);
    }
}

/**
  \brief Makes a dynamic copy of a collection under another key: same class and parent, a copy
  of its layout and of each attribute of its own table.
  \param src  The collection to copy.
  \param k    The key of the copy.
*/
// 0x830F4DE0
Collection::Collection(const Collection &src, unsigned __int64 k)
    : mTable(0, src.mTable.KeyShift(), false), mParent(src.mParent), mKey(k), mClass(src.mClass), mLayout(NULL),
      mSource(NULL)
{
    mTable.AddRef();
    mClass->AddCollection(this);
    mClass->AddRef(mKey);
    if (mParent != NULL)
        mParent->AddRef(mKey);
    mLayout = mClass->CloneLayout(src.mLayout);

    const HashMap &srcTable = src.mTable;
    for (unsigned int index = srcTable.GetNextValidIndex(0xFFFFFFFF); srcTable.ValidIndex(index);
         index = srcTable.GetNextValidIndex(index))
    {
        Node *node = srcTable.GetNodeAtIndex(index);
        if (AddAttribute(node->GetKey(), node->GetCount(src.mLayout, &src)))
            CopyAttribute(node->GetKey(), src);
    }
}

// 0x830F5058
Collection::~Collection()
{
    mClass->RemoveCollection(this);
    mClass->Release(mKey);
    if (mParent != NULL)
        mParent->Release(mKey);
    Clear();
    // A loaded collection's layout belongs to its vault.
    if (mSource != NULL)
        mSource->Release(mKey);
    else
        mClass->FreeLayout(mLayout);
}

/// Deletes the collection; the database calls it for a collection no longer referenced.
// 0x830F5128
void Collection::Delete() const
{
    delete this;
}

} // namespace Attrib
