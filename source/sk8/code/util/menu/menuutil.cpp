// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MenuUtil: builds debug menu enum items whose entries are files, attribute collections or locations.

#include "menuutil.h"

#include "enumtagparser.h"
#include "util/menu/menuitem/alphabetenum.h"
#include "util/menu/menuitem/enum.h"
#include "attribsys/runtime/attribsys.h"
#include "rw/core/filesys/directory.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

#include <stdio.h>
#include <string.h>











namespace Sk8 {
namespace MenuUtil {

/**
  \brief Lists the files of data.directory_path matching data.wild_card (and accepted by
         data.validCallback, when set) into data.enum_tags: one tag per file, named after it
         (without its last endTruncation characters), valued by its index.
  \param data           The file enum data.
  \param endTruncation  How many characters to cut off the end of each name (an extension).
*/
// 0x830A8C48
void FillFileEnumDataStruct(tCreateFileEnumMenuData &data, int endTruncation)
{
    data.enum_value = 0;
    data.num_files = 0;

    // Count the files first.
    {
        rw::core::filesys::DirectoryEntry directory_entry;
        directory_entry.OpenDirectory(data.directory_path, data.wild_card);
        while (directory_entry.IsValid())
        {
            if (data.validCallback == NULL || data.validCallback(data, directory_entry))
                ++data.num_files;
            directory_entry.GetNextFile();
        }
    }

    data.enum_tags = new (kMemCategory_Debug, "enum items", 1) tCFMEnumTag[data.num_files];

    int index = 0;
    rw::core::filesys::DirectoryEntry directory_entry;
    directory_entry.OpenDirectory(data.directory_path, data.wild_card);
    while (directory_entry.IsValid())
    {
        const char *fileName = directory_entry.GetName();
        if (data.validCallback == NULL || data.validCallback(data, directory_entry))
        {
#line 55
            XCORE_PRINT("Default", "found filename = %s\n", fileName);
            char *name = new (kMemCategory_Debug, "Enum name", 1) char[strlen(fileName) + 1];
            strcpy(name, fileName);
            if (endTruncation > 0)
                name[strlen(name) - endTruncation] = '\0';

            data.enum_tags[index].Text = name;
            data.enum_tags[index].Value = index;
            ++index;
        }
        directory_entry.GetNextFile();
    }
}

/**
  \brief Fills data with the files (FillFileEnumDataStruct) and creates the enum item showing them.
  \param caption        The item's caption.
  \param data           The file enum data; receives the item (data.enum_menu_item).
  \param endTruncation  How many characters to cut off the end of each file name.
  \return               true.
*/
// 0x830A8F00
bool CreateFileEnumMenuItem(const char *caption, tCreateFileEnumMenuData &data, int endTruncation)
{
    FillFileEnumDataStruct(data, endTruncation);
    data.enum_menu_item = new (kMemCategory_Debug, "Enum Menu", 1) cEnumMenuItem(data.menu_id, &data.enum_value, caption, data.num_files, data.enum_tags);
    return true;
}

/**
  \brief Destroys the file enum item and its tags.
  \param data  The file enum data.
*/
// 0x830A1E88
void DestroyFileEnumMenuItem(tCreateFileEnumMenuData &data)
{
    delete data.enum_menu_item;
    data.enum_menu_item = NULL;

    for (int i = data.num_files - 1; i >= 0; --i)
        delete[] data.enum_tags[i].Text;

    // A scalar delete of the new[] array (as the binary does; the tags are plain data).
    delete data.enum_tags;
    data.enum_tags = NULL;
}

/**
  \brief Lists the files again and hands the new tags to the existing enum item.
  \param data           The file enum data.
  \param endTruncation  How many characters to cut off the end of each file name.
*/
// 0x830A8FE8
void RebuildFileEnumMenuItem(tCreateFileEnumMenuData &data, int endTruncation)
{
    for (int i = data.num_files - 1; i >= 0; --i)
        delete[] data.enum_tags[i].Text;

    delete data.enum_tags;
    data.enum_tags = NULL;

    FillFileEnumDataStruct(data, endTruncation);
    data.enum_menu_item->setEnumTags(data.num_files, data.enum_tags);
}

/**
  \brief Creates an alphabetical enum item listing attribute collections of class data.ClassKey
         (collected once into data.CollectionKeyVector, filtered and sorted by the callbacks): each
         tag is named by the collection's data.NameKey text attribute, else data.NameString plus
         its index.
  \param caption  The item's caption.
  \param data     The collection enum data; receives the item (data.EnumMenuItem).
  \return         false when there are no collections, else true.
*/
// 0x830B94E8
bool CreateCollectionEnumMenuItem(const char *caption, tCollectionEnumMenuData &data)
{
#line 111
    XCORE_ASSERT(data.ClassKey != 0);
    const Attrib::Class *baseClass = Attrib::Database::Get().GetClass(data.ClassKey);
#line 114
    XCORE_ASSERT(baseClass);

    if (data.CollectionKeyVector.size() == 0)
    {
        if (data.DescendantKey != 0)
        {
            if (data.LeafCollectionsOnly)
                AttribSysUtils::GetLeafCollections(data.ClassKey, data.DescendantKey, data.CollectionKeyVector);
            else
                AttribSysUtils::GetCollections(data.ClassKey, data.DescendantKey, data.CollectionKeyVector);
        }
        else
        {
            if (data.LeafCollectionsOnly)
                AttribSysUtils::GetLeafCollections(data.ClassKey, data.CollectionKeyVector);
            else
                AttribSysUtils::GetCollections(data.ClassKey, data.CollectionKeyVector);
        }

        if (data.FilterCallback != NULL)
            data.FilterCallback(data.CollectionKeyVector);
        if (data.SortCallback != NULL)
            data.SortCallback(data.CollectionKeyVector);
    }

    const int size = (int)data.CollectionKeyVector.size();
    if (size == 0)
        return false;

    data.EnumValue = 0;
    data.EnumTags = new (kMemCategory_Debug, "Collection enum items", 1) tCFMEnumTag[size];

    for (int i = 0; i < size; ++i)
    {
        Attrib::Instance examineInstance(baseClass->GetCollection(data.CollectionKeyVector[i]), 0);
        char *name = NULL;

        if (data.NameKey != 0 && examineInstance.Contains(data.NameKey))
        {
            Attrib::Attribute attribute = examineInstance.Get(data.NameKey);
#line 178
            XCORE_ASSERT(attribute.GetType() == Attrib::TypeName::EA_Reflection_Text);
            const char *const *text = static_cast<const char *const *>(attribute.GetDataAddress());
            if (text != NULL)
            {
                const char *collectionName = *text;
                if (collectionName != NULL)
                {
                    name = new (kMemCategory_Debug, "Collection enum name", 1) char[strlen(collectionName) + 1];
                    strcpy(name, collectionName);
                }
            }
        }

        // No name attribute: the base name and the index.
        if (name == NULL)
        {
#line 195
            XCORE_ASSERT(size < 1000);
            name = new (kMemCategory_Debug, "Collection enum name", 1) char[data.NameString.size() + 4];
            sprintf(name, "%s%03d", data.NameString.c_str(), i);
        }

        data.EnumTags[i].Text = name;
        data.EnumTags[i].Value = i;
    }

    data.EnumMenuItem = new (kMemCategory_Debug, "Enum Menu", 1) cAlphabetEnumMenuItem(data.MenuID, &data.EnumValue, caption, size, data.EnumTags);
    data.NumEnums = size;
    return true;
}

/**
  \brief Destroys the collection enum item and its tags, and forgets the collections.
  \param data  The collection enum data.
*/
// 0x830B9990
void DestroyCollectionEnumMenuItem(tCollectionEnumMenuData &data)
{
    delete data.EnumMenuItem;
    data.EnumMenuItem = NULL;

    for (int i = 0; i < data.NumEnums; ++i)
        delete[] data.EnumTags[i].Text;

    // A scalar delete of the new[] array (as the binary does).
    delete data.EnumTags;
    data.EnumTags = NULL;
    data.CollectionKeyVector.clear();
}

/**
  \brief Reads the locations (FillLocationEnumDataStruct) and creates the alphabetical enum item
         showing them.
  \param caption  The item's caption.
  \param data     The location enum data; receives the item (data.EnumMenuItem).
  \return         true.
*/
// 0x830C5C20
bool CreateLocationEnumMenuItem(const char *caption, tCreateLocationEnumMenuData &data)
{
    FillLocationEnumDataStruct(data);
    data.EnumMenuItem = new (kMemCategory_Debug, "Enum Menu", 1) cAlphabetEnumMenuItem(data.MenuID, &data.EnumValue, caption, data.NumEnums, data.EnumTags);
    return true;
}

/**
  \brief Destroys the location enum item, its tags and the locations read from the file.
  \param data  The location enum data.
*/
// 0x830C5018
void DestroyLocationEnumMenuItem(tCreateLocationEnumMenuData &data)
{
    delete data.EnumMenuItem;
    data.EnumMenuItem = NULL;

    for (int i = 0; i < data.NumEnums; ++i)
        delete[] data.EnumTags[i].Text;

    // A scalar delete of the new[] array (as the binary does).
    delete data.EnumTags;
    data.EnumTags = NULL;

    const unsigned int count = data.TagVector.size();
    for (unsigned int i = 0; i < count; ++i)
        delete data.TagVector[i];
    data.TagVector.clear();
}

/**
  \brief Reads the locations again and hands the new tags to the existing enum item.
  \param data  The location enum data.
*/
// 0x830C5D08
void RebuildLocationEnumMenuItem(tCreateLocationEnumMenuData &data)
{
    for (int i = 0; i < data.NumEnums; ++i)
        delete[] data.EnumTags[i].Text;

    delete data.EnumTags;
    data.EnumTags = NULL;

    const unsigned int count = data.TagVector.size();
    for (unsigned int i = 0; i < count; ++i)
        delete data.TagVector[i];
    data.TagVector.clear();

    FillLocationEnumDataStruct(data);
    data.EnumMenuItem->setEnumTags(data.NumEnums, data.EnumTags);
}

/**
  \brief Reads the "Location" entries of the "LocationTable" in data.FileName into data.TagVector
         and makes one tag per location (its name, or "Xml Tag" plus its index), valued by its
         index; with no locations a single "No Locations" tag valued kInvalidLocation.
  \param data  The location enum data (its tags must have been destroyed).
*/
// 0x830C5178
void FillLocationEnumDataStruct(tCreateLocationEnumMenuData &data)
{
#line 276
    XCORE_ASSERT(data.EnumTags == 0);
    cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData> parser(data.FileName.c_str(), "LocationTable", "Location", data.TagVector);

    unsigned int count = data.TagVector.size();
    int enumValue;
    if (count != 0)
    {
        data.EnumTags = new (kMemCategory_Debug, "Xml enum items", 1) tCFMEnumTag[count];
        for (unsigned int i = 0; i < count; ++i)
        {
            const tCreateLocationEnumMenuData::tLocationTagData *location = data.TagVector[i];
            const int length = (int)location->Name.size();
            char *name;
            if (length > 0)
            {
                name = new (kMemCategory_Debug, "Xml enum name", 1) char[length + 1];
                strcpy(name, location->Name.c_str());
            }
            else
            {
                // An unnamed location: a base name and the index.
                const char *const baseName = "Xml Tag";
                name = new (kMemCategory_Debug, "Collection enum name", 1) char[strlen(baseName) + 4];
                sprintf(name, "%s%03d", baseName, i);
            }

            data.EnumTags[i].Text = name;
            data.EnumTags[i].Value = i;
        }

        enumValue = 0;
    }
    else
    {
        // No locations: one placeholder tag with the invalid value.
        count = 1;
        const char *const noLocations = "No Locations";
        data.EnumTags = new (kMemCategory_Debug, "xml enum items", 1) tCFMEnumTag[1];
        char *name = new (kMemCategory_Debug, "Collection enum name", 1) char[strlen(noLocations) + 1];
        strcpy(name, noLocations);
        data.EnumTags[0].Text = name;
        data.EnumTags[0].Value = tCreateLocationEnumMenuData::kInvalidLocation;
        enumValue = tCreateLocationEnumMenuData::kInvalidLocation;
    }

    data.EnumValue = enumValue;
    data.NumEnums = count;
}

/**
  \brief Takes a location's name from its "Name" element.
  \param tag          The location being read.
  \param elementName  The element the text belongs to.
  \param data         The text (not terminated).
  \param datalen      Its length.
*/
// 0x830C1F50
template <>
void cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>::FillTag(tCreateLocationEnumMenuData::tLocationTagData *tag, const char *elementName, const char *data, unsigned int datalen)
{
    if (strcmp(elementName, "Name") == 0)
        tag->Name.assign(data, data + datalen);
}

} // namespace MenuUtil
} // namespace Sk8
