// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Meta: the metadata of an image, a list of named Elements (name, data type, size, data); clones of
/// elements and of whole Meta containers are allocated in one block each.
///
/// The asserts pass __LINE__: the functions sit on their lines of the original source (the PDB's), so
/// the line numbers are the ones the game passes.

#include "eabase/eabase.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourceallocator.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/detail/meta_inl.h"
#include "rw/graphics/imageoperate/manager.h"
#include "rw/graphics/imageoperate/meta.h"

#include <string.h>

namespace rw {
namespace graphics {
namespace imageoperate {

namespace {

/// The longest element name Clone accepts (longer ones mean the element is garbage).
enum { MAX_EXPECTED_NAMELEN = 1024 };

} // namespace

/// The alignment of each element in a cloned Meta.
const unsigned int Meta::METAELEMENT_ALIGNMENT = 4;
/// The names of the standard meta elements.
const char *Meta::METANAME_UNKNOWN = "unknown";
const char *Meta::METANAME_COMMENT = "comment";
const char *Meta::METANAME_NAME = "name";
const char *Meta::METANAME_COMPRESSION = "compression";
const char *Meta::METANAME_HOTSPOTS = "hotspots";
const char *Meta::METANAME_IMAGEOFFSET = "imageoffset";
const char *Meta::METANAME_QUALITY = "quality";
const char *Meta::METANAME_DPI = "dpi";
const char *Meta::METANAME_FPS = "fps";

// 0x83448E90: constructs an empty element (no name, data or flags).
Meta::Element::Element()
: mName(NULL), mDataType(0), mFlags(0), mSize(0), mData(NULL), mNext(NULL)
{
}

/// \brief Copies the element (header, data, name) into one allocation; the copy is in no list and not MUSTFREE.
// 0x83470310
Meta::Element *Meta::Element::Clone(unsigned int alignment) const
{
    const unsigned int nameLen = strlen(mName) + 1;
    // A name this long means the element is not valid.




    rwASSERTM(nameLen < MAX_EXPECTED_NAMELEN, ("Meta element name is larger than %u bytes. Data is probably invalid.", MAX_EXPECTED_NAMELEN));
    rwASSERT(mSize >= sizeof(Meta::Element));

    rw::ResourceDescriptor descriptor(mSize + nameLen, alignment);
    rw::Resource resource = Manager::GetAllocator()->Allocate(descriptor, "imageoperate");
    Meta::Element *newElement = static_cast<Meta::Element *>(resource.GetMemoryResource());

    // The header, then the data right after it.



    RwMemcpy(newElement, this, sizeof(Meta::Element));
    if (mData != NULL)
    {
        newElement->mData = reinterpret_cast<uint8_t *>(newElement) + sizeof(Meta::Element);



        RwMemcpy(newElement->mData, mData, mSize - sizeof(Meta::Element));
    }

    // The name after the data.
    if (mName != NULL)
    {
        char *nameData = static_cast<char *>(newElement->mData) + newElement->mSize - sizeof(Meta::Element);
        newElement->mName = nameData;

        RwMemcpy(nameData, mName, nameLen);
    }

    newElement->mNext = NULL;
    newElement->TurnFlagOff(MUSTFREE);
    return newElement;
}





/// \brief Sets the element's name, data type, size (header included) and data pointer.
// 0x83448EB0
void Meta::Element::Initialize(const char *name, Meta::Element::DataType dataType, unsigned int size, void *metadata)
{
    mName = name;
    mDataType = static_cast<unsigned short>(dataType);
    mSize = size;
    mData = metadata;
}









// 0x83448EC8: constructs an empty container.
Meta::Meta()
: mElements(NULL), mElementsToFree(NULL)
{
}

/// \brief Destroys the container: frees the elements it owns (RemoveAll).
// 0x834705C8
Meta::~Meta()
{
    RemoveAll();
}






// 0x83448ED8: gets the first element of the list.
Meta::Element *Meta::GetFirstElement() const
{
    return mElements;
}

/// \brief Finds an element by name; NULL when there is none.
// 0x83448EE0
Meta::Element *Meta::GetMetaElement(const char *name) const
{
    // The name to find must be given.

    rwASSERTM(name != 0, ("Cannot search for a meta element with a NULL name"));
    for (Meta::Element *current = mElements; current != NULL; current = current->mNext)
    {
        if (strcmp(current->mName, name) == 0)
        {
            return current;
        }
    }

    return NULL;
}




/// \brief Adds an element at the head of the list (it must have a name and a full header).
// 0x83448FC0
void Meta::SetMetaElement(Meta::Element *element)
{



    rwASSERTM(element != 0, ("Cannot insert a NULL Meta element into Meta container."));
    rwASSERTM(element->mSize >= sizeof(Meta::Element), ("Reported size of element is smaller than the element header."));
    rwASSERTM(element->mName != 0, ("Cannot insert a Meta element with a NULL name into Meta container."));
    Meta::Element *head = mElements;
    mElements = element;
    element->mNext = head;
}




/// \brief Takes the element of a name out of the list (one it owns, MUSTFREE, goes to the list to free); true if found.
// 0x834490F0
bool Meta::RemoveMetaElement(const char *name)
{
    // The name to find must be given.

    rwASSERTM(name != 0, ("Cannot search for a meta element with a NULL name"));
    Meta::Element **link = &mElements;
    for (Meta::Element *current = mElements; current != NULL; current = current->mNext)
    {
        if (strcmp(current->mName, name) == 0)
        {
            *link = current->mNext;
            if (current->IsFlagOn(Meta::Element::MUSTFREE))
            {
                current->mNext = mElementsToFree;
                mElementsToFree = current;
            }
            else
            {
                current->mNext = NULL;
            }

            return true;
        }

        link = &current->mNext;
    }

    return false;
}



/// \brief Empties the list and frees the elements the container owns.
// 0x8345DBA0
void Meta::RemoveAll()
{
    while (mElements != NULL)
    {
        Meta::Element *current = mElements;
        mElements = mElements->mNext;
        if (current->IsFlagOn(Meta::Element::MUSTFREE))
        {
            current->mNext = mElementsToFree;
            mElementsToFree = current;
        }
        else
        {
            current->mNext = NULL;
        }
    }

    while (mElementsToFree != NULL)
    {
        Meta::Element *current = mElementsToFree;
        mElementsToFree = current->mNext;






        rwASSERT(current->IsFlagOn(Meta::Element::MUSTFREE));
        rw::IResourceAllocator *allocator = Manager::GetAllocator();
        allocator->Free(rw::Resource(current));
    }
}

/// \brief Copies the container and its elements (each header, data, name, aligned) into one allocation.
// 0x834705D0
Meta *Meta::Clone() const
{
    // The size of the block.
    unsigned int totalSize = sizeof(Meta);
    for (const Meta::Element *temp = mElements; temp != NULL; temp = temp->mNext)
    {



        rwASSERT(temp->mSize >= sizeof(Meta::Element));
        rwASSERT(temp->mName != NULL);
        const unsigned int nameSize = strlen(temp->mName) + 1;
        totalSize += (temp->mSize + nameSize + METAELEMENT_ALIGNMENT - 1) & ~(METAELEMENT_ALIGNMENT - 1);
    }

    rw::ResourceDescriptor descriptor(totalSize, METAELEMENT_ALIGNMENT);
    rw::Resource resource = Manager::GetAllocator()->Allocate(descriptor, "imageoperate");
    Meta *newMeta = static_cast<Meta *>(resource.GetMemoryResource());
    uint8_t *curLoc = reinterpret_cast<uint8_t *>(newMeta);




    RwMemcpy(curLoc, this, sizeof(Meta));
    curLoc += sizeof(Meta);
    newMeta->mElementsToFree = NULL;
    newMeta->mElements = reinterpret_cast<Meta::Element *>(curLoc);

    for (const Meta::Element *temp = mElements; temp != NULL; temp = temp->mNext)
    {
        const unsigned int dataSize = temp->mSize - sizeof(Meta::Element);
        const unsigned int nameSize = strlen(temp->mName) + 1;
        Meta::Element *newElement = reinterpret_cast<Meta::Element *>(curLoc);
        uint8_t *next = curLoc + ((sizeof(Meta::Element) + dataSize + nameSize + METAELEMENT_ALIGNMENT - 1) &
                                  ~(METAELEMENT_ALIGNMENT - 1));

        // The header, the data, the name.




        RwMemcpy(curLoc, temp, sizeof(Meta::Element));
        curLoc += sizeof(Meta::Element);
        newElement->mData = curLoc;


        RwMemcpy(curLoc, temp->mData, dataSize);
        curLoc += dataSize;
        newElement->mName = reinterpret_cast<const char *>(curLoc);


        RwMemcpy(curLoc, temp->mName, nameSize);
        if (temp->mNext != NULL)
        {
            newElement->mNext = reinterpret_cast<Meta::Element *>(next);
        }
        else
        {
            newElement->mNext = NULL;
        }

        newElement->TurnFlagOff(Meta::Element::MUSTFREE);
        curLoc = reinterpret_cast<uint8_t *>(newElement->mNext);
    }

    return newMeta;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
